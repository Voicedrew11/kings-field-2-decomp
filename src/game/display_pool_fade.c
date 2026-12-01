#include <kf/lib/address.h>
#include <kf/game/map_placed.h>
#include <psyq/pad.h>
#include <kf/lib/null.h>
#include <kf/game/animation.h>
#include <psyq/libc.h>
#include <psyq/sdk.h>
#include <kf/game/graphics.h>
#include <kf/game/player.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>
#include <kf/game/tmd_packets.h>
#include <kf/lib/math.h>
#include <kf/game/callback.h>
#include <kf/game/map_cell.h>
#include <kf/game/memory.h>
#include <kf/game/asset.h>
#include <kf/game/render_model.h>
#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <kf/game/menu.h>
#include <kf/game/notification_quad.h>
#include <kf/game/notify.h>

enum {
    KF_MENU_FADE_NEUTRAL_SHADE = 0x80
};

/*
 * The twelve-entry pool that caches per-instance vertex allocations across
 * frames. Records advance free -> live and are marked stale each frame so the
 * render pass can revalidate them before pool_release_stale frees the rest.
 */
ADDRESS(0x8003537c, 0x30)
void pool_reset(void)
{
    KfPoolRecord *cache_slot = scene_display_sys.pool_records;
    u16 records_left = KF_ANIMATION_CACHE_CAPACITY;

    do {
        cache_slot->state = KF_ANIMATION_CACHE_FREE;
        cache_slot->cached_vertices = NULL;
        cache_slot++;
    } while (--records_left != 0);
}

ADDRESS(0x800353ac, 0x3c)
void pool_mark_allocated(void)
{
    KfPoolRecord *cache_slot = scene_display_sys.pool_records;
    u16 records_left = KF_ANIMATION_CACHE_CAPACITY;

    do {
        if (cache_slot->state != KF_ANIMATION_CACHE_FREE) {
            cache_slot->state = KF_ANIMATION_CACHE_STALE;
        }
        cache_slot++;
    } while (--records_left != 0);
}

ADDRESS(0x800353e8, 0x48)
void pool_record_release(KfPoolRecord *cache_slot)
{
    cache_slot->state = KF_ANIMATION_CACHE_FREE;
    *cache_slot->owner_slot = NULL;
    if (cache_slot->cached_vertices != NULL) {
        free((void *)cache_slot->cached_vertices);
        cache_slot->cached_vertices = NULL;
    }
}

ADDRESS(0x80035430, 0x6c)
void pool_release_all(void)
{
    KfPoolRecord *cache_slot = scene_display_sys.pool_records;
    s16 records_left;

    for (records_left = KF_ANIMATION_CACHE_CAPACITY - 1; records_left != -1; records_left--) {
        if (cache_slot->state != KF_ANIMATION_CACHE_FREE) {
            pool_record_release(cache_slot);
        }
        cache_slot++;
    }
}

ADDRESS(0x8003549c, 0x6c)
void pool_release_stale(void)
{
    KfPoolRecord *cache_slot = scene_display_sys.pool_records;
    u16 records_left = KF_ANIMATION_CACHE_CAPACITY;

    do {
        if (cache_slot->state == KF_ANIMATION_CACHE_STALE) {
            pool_record_release(cache_slot);
        }
        cache_slot++;
    } while (--records_left != 0);
}

ADDRESS(0x80035508, 0x48)
KfPoolRecord *pool_allocate(void)
{
    KfPoolRecord *cache_slot = scene_display_sys.pool_records;
    u16 records_left = KF_ANIMATION_CACHE_CAPACITY;

    do {
        if (cache_slot->state == KF_ANIMATION_CACHE_FREE) {
            cache_slot->clip_index = KF_ANIMATION_CLIP_NONE;
            return cache_slot;
        }
        cache_slot++;
    } while (--records_left != 0);
    return NULL;
}

enum { KF_MAP_PLACED_RANDOM_SHIFT = 15 };

ADDRESS(0x80035550, 0x134)
void map_placed_expand_sources(const KfMapPlacedSource *sources)
{
    KfMapPlacedEntry *placed_entry = scene_display_sys.map_placed_entries;
    s32 remaining;

    for (remaining = KF_MAP_PLACED_ENTRY_COUNT - 1; remaining != -1; --remaining) {
        if (sources->model_index != KF_MAP_PLACED_NONE) {
            placed_entry->model_index = sources->model_index;
            placed_entry->layer_mask = sources->layer_mask;
            placed_entry->frame_count = sources->frame_count;
            placed_entry->frame_period = sources->frame_period;
            placed_entry->position.vx = (sources->region_x << KF_MAP_CELL_POSITION_SHIFT) + sources->local_x;
            placed_entry->position.vz = (sources->region_z << KF_MAP_CELL_POSITION_SHIFT) + sources->local_z;
            placed_entry->position.vy = collision_sample_map_layer_height(placed_entry->layer_mask, placed_entry->position.vx, placed_entry->position.vz, 0, 0)
                + sources->height_offset;
            placed_entry->frame_index = (rand() * placed_entry->frame_count) >> KF_MAP_PLACED_RANDOM_SHIFT;
        } else {
            placed_entry->model_index = KF_MAP_PLACED_NONE;
        }
        placed_entry++;
        sources++;
    }
}

ADDRESS(0x80035684, 0x70)
void tim_upload_images(u8 *tim_data)
{
    TIM_IMAGE image;

    OpenTIM((u_long *)tim_data);
    while (ReadTIM(&image) != NULL) {
        if (image.caddr != NULL) {
            LoadImage(image.crect, image.caddr);
        }
        if (image.paddr != NULL) {
            LoadImage(image.prect, image.paddr);
        }
    }
}

#define MENU_FADE_NEXT_QUAD() { \
    quad = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor; \
    scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4); \
    if (scene_display_sys.display_state.primitive_buffer->cursor > \
        scene_display_sys.display_state.primitive_buffer->end) \
        break; \
    SetPolyFT4(quad); \
}

enum {
    KF_MENU_FADE_WAIT_FOR_RELEASE = -1,
    KF_MENU_FADE_WAIT_FOR_PRESS = -2,
    KF_MENU_FADE_FIRST_VRAM_SLICE_WIDTH = 192
};

ADDRESS(0x800356f4, 0x454)
s32 menu_fade_transition(s32 level, s32 step)
{
    POLY_FT4 *quad;
    s32 state = KF_MENU_FADE_WAIT_FOR_RELEASE;
    s32 shade;
    u32 buttons;

    for (;;) {
        display_begin_frame();
        shade = KF_MENU_FADE_NEUTRAL_SHADE - (level >> 1);

        do {
            MENU_FADE_NEXT_QUAD();
            setXYWH(quad, 0, 0, KF_MENU_FADE_FIRST_VRAM_SLICE_WIDTH, KF_DISPLAY_HEIGHT);
            setUVWH(quad, 0, 0, KF_MENU_FADE_FIRST_VRAM_SLICE_WIDTH, KF_DISPLAY_HEIGHT);
            quad->clut = 0;
            setTPage(quad, 2, 0, 320, 0);
            setRGB0(quad, shade, shade, shade);
            AddPrim((void *)(scene_display_sys.display_state.ordering_table + 2), (void *)quad);

            MENU_FADE_NEXT_QUAD();
            setXYWH(quad, KF_MENU_FADE_FIRST_VRAM_SLICE_WIDTH, 0,
                KF_DISPLAY_WIDTH - KF_MENU_FADE_FIRST_VRAM_SLICE_WIDTH, KF_DISPLAY_HEIGHT);
            setUVWH(quad, 0, 0,
                KF_DISPLAY_WIDTH - KF_MENU_FADE_FIRST_VRAM_SLICE_WIDTH, KF_DISPLAY_HEIGHT);
            quad->clut = 0;
            setTPage(quad, 2, 0, 512, 0);
            setRGB0(quad, shade, shade, shade);
            AddPrim((void *)(scene_display_sys.display_state.ordering_table + 2), (void *)quad);

            MENU_FADE_NEXT_QUAD();
            SetSemiTrans((void *)quad, 1);
            setXYWH(quad, 32, 10, 255, 255);
            setUVWH(quad, 0, 0, 255, 255);
            setClut(quad, 576, 511);
            setTPage(quad, 0, 1, 960, 256);
            setRGB0(quad, level, level, level);
            AddPrim((void *)scene_display_sys.display_state.ordering_table, (void *)quad);

            MENU_FADE_NEXT_QUAD();
            SetSemiTrans((void *)quad, 1);
            setXYWH(quad, 32, 10, 255, 255);
            setUVWH(quad, 0, 0, 255, 255);
            setClut(quad, 576, 511);
            setTPage(quad, 0, 2, 960, 256);
            setRGB0(quad, level, level, level);
            AddPrim((void *)(scene_display_sys.display_state.ordering_table + 1), (void *)quad);
        } while (0);

        DrawSync(0);
        display_present_frame();
        level += step;
        if (level <= 0 || level >= 120) {
            break;
        }
        buttons = PadRead(1);
        if (state == KF_MENU_FADE_WAIT_FOR_RELEASE) {
            if (buttons == 0) {
                state = KF_MENU_FADE_WAIT_FOR_PRESS;
            }
        } else if (buttons != 0) {
            DrawSync(0);
            return level;
        }
    }
    DrawSync(0);
    return state;
}

#undef MENU_FADE_NEXT_QUAD

enum {
    KF_MENU_TRANSITION_FADE_STEP = 12,
    KF_MENU_TRANSITION_REVERSE_START_LEVEL = 80,
    KF_MENU_TRANSITION_IMAGE_BYTES = KF_DISPLAY_WIDTH * KF_DISPLAY_HEIGHT * sizeof(u16),
    KF_MENU_TRANSITION_PRIMITIVE_BUFFER_BYTES =
        (KF_DISPLAY_BUFFER_COUNT * KF_GAME_PRIMITIVE_BUFFER_BYTES -
         KF_MENU_TRANSITION_IMAGE_BYTES) / KF_DISPLAY_BUFFER_COUNT
};

ADDRESS(0x80035b48, 0x180)
void menu_show_transition_image(u16 archive_slot, u16 archive_entry)
{
    s32 frame;
    u32 buttons;
    u8 *scratch;

    DrawSync(0);
    cd_archive_read(archive_slot, archive_entry,
        (u_long *)scene_display_sys.display_state.asset_load_buffer);
    tim_upload_images(scene_display_sys.display_state.asset_load_buffer);
    DrawSync(0);

    scratch = scene_display_sys.display_state.primitive_buffers[0].start;
    scratch += KF_MENU_TRANSITION_PRIMITIVE_BUFFER_BYTES;
    scene_display_sys.display_state.primitive_buffers[0].end = scratch;
    scene_display_sys.display_state.primitive_buffers[1].start = scratch;
    scratch += KF_MENU_TRANSITION_PRIMITIVE_BUFFER_BYTES;
    scene_display_sys.display_state.primitive_buffers[1].end = scratch;
    StoreImage(&menu_transition_rect, (u_long *)scratch);
    DrawSync(0);
    MoveImage(&scene_display_sys.display_draw_environments[
            KF_ENUM_ENCODE(u8, scene_display_sys.display_state.buffer_index)].clip,
        menu_transition_rect.x, menu_transition_rect.y);
    DrawSync(0);

    frame = menu_fade_transition(0, KF_MENU_TRANSITION_FADE_STEP);
    if (frame < 0) {
        for (;;) {
            buttons = PadRead(1);
            if (frame == KF_MENU_FADE_WAIT_FOR_RELEASE) {
                if (buttons != 0) {
                    continue;
                }
                frame = KF_MENU_FADE_WAIT_FOR_PRESS;
                continue;
            }
            if (buttons == 0) {
                continue;
            }
            frame = KF_MENU_TRANSITION_REVERSE_START_LEVEL;
            break;
        }
    }
    menu_fade_transition(frame, -KF_MENU_TRANSITION_FADE_STEP);
    LoadImage(&menu_transition_rect,
        (u_long *)scene_display_sys.display_state.primitive_buffers[1].end);
    scene_display_sys.display_state.primitive_buffers[0].end =
        scene_display_sys.display_state.primitive_buffers[0].start
        + KF_GAME_PRIMITIVE_BUFFER_BYTES;
    scene_display_sys.display_state.primitive_buffers[1].start =
        scene_display_sys.display_state.primitive_buffers[0].end;
    scene_display_sys.display_state.primitive_buffers[1].end =
        scene_display_sys.display_state.primitive_buffers[1].start
        + KF_GAME_PRIMITIVE_BUFFER_BYTES;
}
