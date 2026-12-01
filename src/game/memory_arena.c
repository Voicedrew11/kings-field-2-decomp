#include <kf/lib/memory_layout.h>
#include <kf/lib/null.h>
#include <kf/game/cd.h>
#include <kf/game/memory.h>
#include <kf/game/menu.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <psyq/pad.h>
#include <psyq/sdk.h>

/* KSEG0 base of main RAM, which malloc results must fall within. */
#define MEMORY_RAM_BASE 0x80000000u

#define NEXT_BLOCK(block) ((MemoryBlock *)((u8 *)((block) + 1) + (block)->size))
#define MEMORY_BLOCK(data) ((MemoryBlock *)(data) - 1)

enum {
    MEMORY_ARENA_END_MARKER_BYTES = sizeof(u32)
};

const u32 *resource_copy_words(u32 *destination, const u32 *source, u32 word_count)
{
    while (word_count-- != 0) {
        *destination++ = *source++;
    }
    return source;
}

const u16 *resource_copy_halfwords(u16 *destination, const u16 *source, u32 halfword_count)
{
    while (halfword_count-- != 0) {
        *destination++ = *source++;
    }
    return source;
}

u32 *repeat_store_word(u32 *destination, u32 fill_value, s32 count)
{
    while (count-- != 0) {
        *destination++ = fill_value;
    }
    return destination;
}

u16 *repeat_store_halfword(u16 *destination, u16 fill_value, s32 count)
{
    while (count-- != 0) {
        *destination++ = fill_value;
    }
    return destination;
}

void memory_arena_coalesce_free(MemoryBlock *block)
{
    MemoryBlock *first = block;

    if (block->kind == MEMORY_BLOCK_END) {
        return;
    }
    do {
        if (block->kind == MEMORY_BLOCK_FREE) {
            block = NEXT_BLOCK(block);
            if (block->kind != MEMORY_BLOCK_FREE) {
                return;
            }
            first->size += sizeof(MemoryBlock) + block->size;
        } else {
            block = NEXT_BLOCK(block);
        }
    } while (block->kind != MEMORY_BLOCK_END);
}

void memory_arena_free(MemoryBlock *block)
{
    u8 **owner = block->owner;

    block->kind = MEMORY_BLOCK_FREE;
    if (owner != NULL) {
        *owner = NULL;
        block->owner = NULL;
    }
}

MemoryBlock *memory_arena_find_block(MemoryBlock *arena, u32 size)
{
    MemoryBlock *block = arena;
    MemoryBlock *first;

    while (block->kind != MEMORY_BLOCK_END) {
        if (block->kind == MEMORY_BLOCK_FREE && block->size >= size) {
            return block;
        }
        block = NEXT_BLOCK(block);
    }

    block = arena;
    while (block->kind != MEMORY_BLOCK_END) {
        if (block->kind == MEMORY_BLOCK_RECLAIMABLE) {
            first = block;
            while (block->kind == MEMORY_BLOCK_RECLAIMABLE) {
                block = NEXT_BLOCK(block);
            }
            if ((u32)((u8 *)block - (u8 *)first - sizeof(MemoryBlock)) >= size) {
                block = first;
                while (block->kind == MEMORY_BLOCK_RECLAIMABLE) {
                    memory_arena_free(block);
                    block = NEXT_BLOCK(block);
                }
                memory_arena_coalesce_free(first);
                return first;
            }
        } else {
            block = NEXT_BLOCK(block);
        }
    }
    return NULL;
}

void memory_arena_wait_pending(MemoryBlock *arena)
{
    MemoryBlock *block = arena;

    while (block->kind != MEMORY_BLOCK_END) {
        while (block->kind == MEMORY_BLOCK_PENDING) {
            cd_request_wait_idle();
        }
        block = NEXT_BLOCK(block);
    }
}

void memory_arena_compact(MemoryBlock *arena)
{
    MemoryBlock *read_block = arena;
    MemoryBlock *write_block = arena;

    memory_arena_wait_pending(arena);
    while (read_block->kind != MEMORY_BLOCK_END) {
        MemoryBlock *next = (MemoryBlock *)((u8 *)read_block + read_block->size + sizeof(MemoryBlock));

        if (read_block->kind == MEMORY_BLOCK_RECLAIMABLE) {
            memory_arena_free(read_block);
        }
        if (read_block->kind == MEMORY_BLOCK_OWNED) {
            if (read_block != write_block) {
                u32 *source = (u32 *)read_block;
                u32 *destination = (u32 *)write_block;
                u32 word_count = (read_block->size + sizeof(MemoryBlock)) >> 2;

                do {
                    *destination++ = *source++;
                } while (--word_count != 0);
                *write_block->owner = (u8 *)(write_block + 1);
                write_block = (MemoryBlock *)destination;
            } else {
                write_block = next;
            }
        }
        read_block = next;
    }
    write_block->kind = MEMORY_BLOCK_FREE;
    write_block->size = (u8 *)read_block - (u8 *)write_block - sizeof(MemoryBlock);
}

void memory_arena_initialize_blocks(MemoryBlock *arena, u32 capacity)
{
    arena->kind = MEMORY_BLOCK_FREE;
    arena->size = capacity - sizeof(MemoryBlock) - MEMORY_ARENA_END_MARKER_BYTES;
    capacity -= MEMORY_ARENA_END_MARKER_BYTES;
    arena = (MemoryBlock *)((u8 *)arena + capacity);
    arena->kind = MEMORY_BLOCK_END;
}

u8 *memory_arena_allocate_block(MemoryBlock *arena, u32 size, u8 **owner)
{
    MemoryBlock *block = memory_arena_find_block(arena, size);
    u32 remainder;
    u32 usable;
    u32 available;
    u8 *payload;

    if (block == NULL) {
        memory_arena_compact(arena);
        block = memory_arena_find_block(arena, size);
        if (block == NULL) {
            return NULL;
        }
    }
    available = block->size;
    usable = available - sizeof(MemoryBlock);
    remainder = usable - size;
    if ((s32)remainder >= 2060) {
        MemoryBlock *payload_end = (MemoryBlock *)((u8 *)block + size);
        payload_end[1].kind = MEMORY_BLOCK_FREE;
        payload_end[1].size = remainder;
        payload_end[1].owner = NULL;
    } else {
        size = available;
    }
    block->kind = MEMORY_BLOCK_OWNED;
    block->size = size;
    block->owner = owner;
    payload = (u8 *)(block + 1);
    if (owner != NULL) {
        *owner = payload;
    }
    return payload;
}

void memory_block_release(u8 *block)
{
    memory_arena_free(MEMORY_BLOCK(block));
}

void memory_block_set_kind(u8 *block, MemoryBlockKind kind)
{
    MEMORY_BLOCK(block)->kind = kind;
}

MemoryBlockKind memory_block_kind(u8 *block)
{
    return MEMORY_BLOCK(block)->kind;
}

void memory_block_set_flags(u8 *block, u8 flags)
{
    MEMORY_BLOCK(block)->flags = flags;
}

u8 memory_block_flags(u8 *block)
{
    return MEMORY_BLOCK(block)->flags;
}

void memory_block_set_tag(u8 *block, u16 tag)
{
    MEMORY_BLOCK(block)->tag = tag;
}

u16 memory_block_tag(u8 *block)
{
    return MEMORY_BLOCK(block)->tag;
}

u8 *memory_malloc_checked(u32 size)
{
    u8 *block = (u8 *)malloc(size);

    if ((u32)block + MEMORY_RAM_BASE >= MAIN_RAM_BYTES) {
        return NULL;
    }
    return block;
}

u8 *memory_allocate(u32 size)
{
    return memory_malloc_checked((size + 3) & ~3);
}

void memory_free(u8 *block)
{
    free((void *)block);
}
