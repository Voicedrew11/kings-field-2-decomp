#ifndef GAME_MEMORY_H
#define GAME_MEMORY_H
#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/* Arena block state. */
KF_ENUM_BEGIN(MemoryBlockKind, u8)
    MEMORY_BLOCK_FREE = 0,
    MEMORY_BLOCK_RECLAIMABLE = 1,
    MEMORY_BLOCK_OWNED = 2,
    MEMORY_BLOCK_PENDING = 3,
    MEMORY_BLOCK_KIND_COUNT = 4,
    MEMORY_BLOCK_END = 0xff
KF_ENUM_END(MemoryBlockKind)

/* Header in front of every block handed out by the GAME arena allocator. */
typedef struct MemoryBlock {
    MemoryBlockKind kind;
    u8 flags;
    u16 tag;
    u32 size;
    u8 **owner;
} MemoryBlock;

typedef char memory_block_size[sizeof(MemoryBlock) == 12 ? 1 : -1];

#define GAME_RESOURCE_ARENA_CAPACITY 0x5f000
extern u8 g_resource_space[GAME_RESOURCE_ARENA_CAPACITY];
#define GAME_RESOURCE_ARENA_BASE ((MemoryBlock *)g_resource_space)

void memory_arena_free(MemoryBlock *block);
void memory_arena_coalesce_free(MemoryBlock *block);
MemoryBlock *memory_arena_find_block(MemoryBlock *arena, u32 size);
void memory_arena_wait_pending(MemoryBlock *arena);
void memory_arena_compact(MemoryBlock *arena);
void memory_arena_initialize_blocks(MemoryBlock *arena, u32 capacity);
u8 *memory_arena_allocate_block(MemoryBlock *arena, u32 size, u8 **owner);
void memory_block_release(u8 *data);
void memory_block_set_kind(u8 *data, MemoryBlockKind kind);
MemoryBlockKind memory_block_kind(u8 *data);
void memory_block_set_flags(u8 *data, u8 flags);
u8 memory_block_flags(u8 *data);
void memory_block_set_tag(u8 *data, u16 tag);
u16 memory_block_tag(u8 *data);
/* malloc, or NULL outside the 2 MiB RAM window. */
u8 *memory_malloc_checked(u32 size);
/* Word-rounded allocation through memory_malloc_checked. */
u8 *memory_allocate(u32 size);
void memory_free(u8 *data);

/* Both return the first source element not copied. */
const u32 *resource_copy_words(u32 *destination, const u32 *source, u32 word_count);
const u16 *resource_copy_halfwords(u16 *destination, const u16 *source, u32 halfword_count);
u32 *repeat_store_word(u32 *destination, u32 value, s32 count);
u16 *repeat_store_halfword(u16 *destination, u16 value, s32 count);

#endif
