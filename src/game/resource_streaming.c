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

AssetHeader *resource_registry_get(u16 index)
{
    AssetHeader *asset = scene_display_sys.asset_registry_entries[index];

    if (index < 104) {
        return asset;
    }
    /* Encoded range test: RECLAIMABLE or OWNED. */
    if (asset != NULL && (u8)(KF_ENUM_ENCODE(u8, memory_block_kind((u8 *)asset)) - 1) < 2) {
        return asset;
    }
    return NULL;
}

void resource_tmd_read_complete(u8 *block)
{
    AssetHeader *asset = (AssetHeader *)block;

    tmd_prepare_primitive_indices(ASSET_TMD(asset));
    memory_block_set_kind(block, MEMORY_BLOCK_OWNED);
}

KF_ENUM_PARAM(MapLayerMask, u32) map_cell_layer_mask(const VECTOR *position)
{
    s32 z = (position->vz >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_z;
    s32 x;

    if ((u32)z >= MAP_CELL_GRID_SIDE) {
        return MAP_LAYER_NONE;
    }
    x = (position->vx >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_x;
    if ((u32)x >= MAP_CELL_GRID_SIDE) {
        return MAP_LAYER_NONE;
    }
    return scene_display_sys.render_grid.map_cell_layer_masks[z][x];
}

KF_ENUM_PARAM(MapLayerMask, u32) map_cell_layer_mask_radius(
    const VECTOR *position, s32 radius)
{
    MapLayerMask mask = MAP_LAYER_NONE;
    s32 z = (position->vz >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_z - radius;
    s32 x0 = (position->vx >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_x - radius;
    s32 x;
    s32 rows;
    s32 columns;

    radius *= 2;
    rows = radius;
    do {
        if (z >= 0 && (u32)z < MAP_CELL_GRID_SIDE) {
            x = x0;
            columns = radius;
            do {
                if (x >= 0 && (u32)x < MAP_CELL_GRID_SIDE) {
                    mask |= scene_display_sys.render_grid.map_cell_layer_masks[z][x];
                }
                x++;
                columns--;
            } while (columns != -1);
        }
        z++;
        rows--;
    } while (rows != -1);
    return mask;
}

b32 map_cell_visible(const VECTOR *position, s32 radius_x, s32 radius_z)
{
    s32 z = position->vz >> MAP_CELL_POSITION_SHIFT;
    s32 x;

    if (z - radius_z <= scene_display_sys.render_state.view_cell_z &&
        scene_display_sys.render_state.view_cell_z <= z + radius_z) {
        x = position->vx >> MAP_CELL_POSITION_SHIFT;
        if (x - radius_x <= scene_display_sys.render_state.view_cell_x &&
            scene_display_sys.render_state.view_cell_x <= x + radius_x) {
            return TRUE;
        }
    }
    return FALSE;
}

void resource_tmd_queue_read(s32 archive_slot, s32 archive_entry, s32 registry_index)
{
    u32 size = cd_archive_entry_size(archive_slot, archive_entry);
    u8 *block;

    block = memory_arena_allocate_block(GAME_RESOURCE_ARENA_BASE, size,
                                        (u8 **)&scene_display_sys.asset_registry_entries[registry_index]);
    if (block != NULL) {
        memory_block_set_kind(block, MEMORY_BLOCK_PENDING);
        memory_block_set_tag(block, registry_index);
        /* Kind 0x10 completion passes the destination, not the request. */
        cd_archive_queue_read(archive_slot, archive_entry, (u_long *)block,
                              (CdRequestCallback)resource_tmd_read_complete);
    }
}

void resource_vab_update_range(s32 archive_slot, s32 archive_entry, s32 vab_slot,
                               s32 count, b8 *flags)
{
    s32 end = count + archive_entry;

    while (archive_entry < end) {
        AudioVabSlot *slot = &sound_status.vab_slots[vab_slot];
        AudioVabStreamSlot *state = slot->stream_slot;

        if (*flags++) {
            if (state == NULL) {
                audio_queue_vab_stream(archive_slot, archive_entry, vab_slot);
            } else if (state->state == AUDIO_VAB_STREAM_RECLAIMABLE) {
                state->state = AUDIO_VAB_STREAM_IN_USE;
            }
        } else if (state != NULL && state->state == AUDIO_VAB_STREAM_IN_USE) {
            state->state = AUDIO_VAB_STREAM_RECLAIMABLE;
        }
        archive_entry++;
        vab_slot++;
    }
}

void resource_tmd_update_range(s32 archive_slot, s32 archive_entry, s32 registry_index,
                               s32 count, b8 *flags)
{
    s32 end = count + archive_entry;

    while (archive_entry < end) {
        u8 *block;

        if (*flags++) {
            block = (u8 *)scene_display_sys.asset_registry_entries[registry_index];
            if (block == NULL) {
                resource_tmd_queue_read(archive_slot, archive_entry, registry_index);
            } else if (memory_block_kind(block) == MEMORY_BLOCK_RECLAIMABLE) {
                memory_block_set_kind(block, MEMORY_BLOCK_OWNED);
            }
        } else {
            block = (u8 *)scene_display_sys.asset_registry_entries[registry_index];
            if (block != NULL && memory_block_kind(block) != MEMORY_BLOCK_PENDING) {
                memory_block_set_kind(block, MEMORY_BLOCK_RECLAIMABLE);
            }
        }
        archive_entry++;
        registry_index++;
    }
}
