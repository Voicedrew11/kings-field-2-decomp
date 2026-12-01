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
    ACTOR_MODEL_COUNT = 0x80,
    ACTOR_MODEL_REGISTRY_BASE = 0x80,
    ACTOR_VAB_COUNT = 0x40,
    ACTOR_VAB_ENTRY = 0x20,
    AMBIENT_VAB_FLAG_ENTRY = 0x60,
    AMBIENT_VAB_SLOT_COUNT = 0x40,
    AMBIENT_VAB_SLOT_FIRST = 0x42,
    AMBIENT_VAB_SLOT_LIMIT = 0x82,
    EFFECT_MODEL_REGISTRY_BASE = 0x28,
    EFFECT_SCREEN_SPACE_DEPTH = 0x14,
    MAP_OBJECT_MODEL_COUNT = 0x140,
    MAP_OBJECT_MODEL_REGISTRY_BASE = 0x100,
    MAP_OBJECT_TMD_FLAG_ENTRY = 0x80,
    ORDERING_TABLE_LAST_INDEX = MAP_OT_DEPTH_LIMIT - 1
};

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

/* The two flag ranges are consumed as byte arrays by the resource updaters. */
void render_scene_and_update_resources(void)
{
    struct EulerAngles rotation;
    /* Unreferenced 8-byte slot between rotation and actor_position. */
    SVECTOR unused;
    VECTOR actor_position;
    b8 tmd_flags[320];
    /* The second stack region spans 320 bytes; the VAB updater reads 64. */
    b8 vab_flags[320];
    Actor *actor;
    MapObject *object;
    EffectRecord *effect;
    MapPlacedEntry *placed;
    s32 frame;
    s16 remaining;

    repeat_store_word((u32 *)tmd_flags, 0, 32);
    repeat_store_word((u32 *)vab_flags, 0, 16);
    for (actor = actor_status.actors, remaining = ACTOR_CAPACITY - 1; remaining != -1;
         actor++, remaining--) {
        KF_ENUM_STORAGE(MapLayerMask, u32) layer;
        TargetGroup *group;
        const VECTOR *position;

        if (actor->lifecycle != ACTOR_LIFECYCLE_ACTIVE) {
            continue;
        }
        if ((actor->flags & ACTOR_FLAG_RENDER_INCLUDE_LAYER_0X20) != ACTOR_FLAGS_NONE) {
            layer = actor->current_map_layer | MAP_LAYER_IN_VIEW;
        } else {
            layer = actor->current_map_layer;
        }
        if ((actor->flags & ACTOR_FLAG_RENDER_RADIUS_VISIBILITY) != ACTOR_FLAGS_NONE) {
            goto actor_radius_check;
        }
        if ((map_cell_layer_mask(&actor->position) & layer) == MAP_LAYER_NONE) {
            continue;
        }
actor_visible:
        if (resource_registry_get(actor->definition_id + ACTOR_MODEL_REGISTRY_BASE) != NULL) {
            position = actor_resolve_group_position(actor, &actor_position);
            if ((actor->flags & ACTOR_FLAG_RENDER_WITH_IDENTITY_MATRIX) != ACTOR_FLAGS_NONE) {
                rotation.z = 0;
                rotation.y = 0;
                rotation.x = 0;
                render_world_model(actor->current_map_layer, actor->definition_id + ACTOR_MODEL_REGISTRY_BASE,
                               &actor->position, &rotation, (SVECTOR *)&actor->model_scale_x,
                               &actor->animation_cache, &render_world_identity_matrix,
                               actor->animation_id, actor->animation_phase,
                               actor->lighting_override, actor->lighting_blend,
                               actor->render_mode, (s8)actor->render_depth);
            } else {
                rotation.x = actor->rotation.x;
                rotation.y = actor->rotation.y + ANGLE_HALF_TURN;
                rotation.z = actor->rotation.z;
                render_world_model(actor->current_map_layer, actor->definition_id + ACTOR_MODEL_REGISTRY_BASE,
                               position, &rotation, (SVECTOR *)&actor->model_scale_x,
                               &actor->animation_cache,
                               &scene_display_sys.render_state.view_matrix,
                               actor->animation_id, actor->animation_phase,
                               actor->lighting_override, actor->lighting_blend,
                               actor->render_mode, (s8)actor->render_depth);
            }
        }
        group = &actor_status.target_groups[actor->group_index];
        vab_flags[group->vab_resource_indices[0]] = TRUE;
        vab_flags[group->vab_resource_indices[1]] = TRUE;
        tmd_flags[actor->definition_id] = TRUE;
        continue;
actor_radius_check:
        if ((map_cell_layer_mask_radius(&actor->position, 3) &
             actor->current_map_layer) != MAP_LAYER_NONE) {
            goto actor_visible;
        }
    }
    resource_tmd_update_range(RESOURCE_ARCHIVE_MO, 0, ACTOR_MODEL_REGISTRY_BASE, ACTOR_MODEL_COUNT, tmd_flags);
    resource_vab_update_range(RESOURCE_ARCHIVE_VAB, ACTOR_VAB_ENTRY, 2, ACTOR_VAB_COUNT, vab_flags);

    frame = cdrom_ctl.state.frame_count;
    repeat_store_word((u32 *)tmd_flags, 0, 80);
    repeat_store_word((u32 *)vab_flags, 0, 16);
    for (object = map_objects_slots.objects, remaining = MAP_OBJECT_CAPACITY - 1; remaining != -1;
         object++, remaining--) {
        KF_ENUM_STORAGE(MapLayerMask, u32) visibility;

        if (object->object_id == OBJECT_NONE) {
            continue;
        }
        object->collision_flags &= ~MAP_OBJECT_FLAG_RENDERED;
        switch (object->action) {
        case MAP_OBJECT_OP_ANIMATED_MODEL:
            if (map_cell_visible(&object->position,
                                 object->tail.params.animated.radius_x,
                                 object->tail.params.animated.radius_z) &&
                (object->layer_mask & render_masks_scan_state.first_layer_mask) != MAP_LAYER_NONE) {
                if (resource_registry_get(KF_ENUM_ENCODE(u16, object->object_id) + MAP_OBJECT_MODEL_REGISTRY_BASE) != NULL) {
                    render_animated_object(KF_ENUM_ENCODE(u16, object->object_id) + MAP_OBJECT_MODEL_REGISTRY_BASE,
                                           (const struct EulerAngles *)&object->rotation,
                                   &object->tail.animation_cache,
                                   object->asset_clip_selector, object->phase_q12,
                                   object->tail.params.animated.blend_mode,
                                   object->tail.params.animated.lighting_flags,
                                   ORDERING_TABLE_LAST_INDEX - object->tail.params.animated.depth_code);
                    object->collision_flags |= MAP_OBJECT_FLAG_RENDERED;
                }
                tmd_flags[KF_ENUM_ENCODE(u16, object->object_id)] = TRUE;
            }
            break;
        case MAP_OBJECT_OP_AMBIENT_SOUND:
        {
            s32 sound;
            s32 distance;
            s32 nearest;
            s32 volume;

            if (player_camera_within_map_region(object->position.vx >> MAP_CELL_POSITION_SHIFT,
                              object->position.vz >> MAP_CELL_POSITION_SHIFT,
                              object->tail.params.ambient_sound.region_width,
                              object->tail.params.ambient_sound.region_depth, MAP_REGION_HEIGHT_ANY) != 0) {
                sound = object->tail.params.ambient_sound.sound_id;
                if (sound_status.voices.params[sound].vab_slot_index >= AMBIENT_VAB_SLOT_FIRST
                   && sound_status.voices.params[sound].vab_slot_index < AMBIENT_VAB_SLOT_LIMIT) {
                    /* This update starts at the first ambient VAB slot. */
                    vab_flags[sound_status.voices.params[sound].vab_slot_index - AMBIENT_VAB_SLOT_FIRST] = TRUE;
                }
                if ((s32)(object->action_scratch.next_sound_frame - frame) < 0) {
                    object->action_scratch.next_sound_frame = frame +
                        object->tail.params.ambient_sound.repeat_delay_units * 6;
                    /* One local carries each half extent, the audible radius and finally the volume. */
                    volume = object->tail.params.ambient_sound.region_width * (MAP_CELL_SIZE / 2);
                    nearest = cur_avatar_status.camera_position.vx - (volume + object->position.vx);
                    if (nearest < 0) {
                        nearest = -nearest;
                    }
                    nearest = volume - nearest;
                    volume = object->tail.params.ambient_sound.region_depth * (MAP_CELL_SIZE / 2);
                    distance = cur_avatar_status.camera_position.vz - (volume + object->position.vz);
                    if (distance < 0) {
                        distance = -distance;
                    }
                    distance = volume - distance;
                    if (distance < nearest) {
                        nearest = distance;
                    }
                    volume = object->tail.params.ambient_sound.audible_radius_code << 11;
                    if (nearest >= volume) {
                        volume = object->tail.params.ambient_sound.maximum_volume;
                    } else {
                        if (volume == 0) {
                            continue;
                        }
                        volume = object->tail.params.ambient_sound.maximum_volume * nearest / volume;
                    }
                    if (object->tail.params.ambient_sound.vertical_attenuation_flags & 1) {
                        distance = cur_avatar_status.camera_position.vy - object->position.vy;
                        if (distance < 0) {
                            distance = -distance;
                        }
                        distance = object->tail.params.ambient_sound.maximum_volume * distance >> 13;
                        volume -= distance;
                    }
                    if (volume > 19) {
                        audio_play_sound(object->tail.params.ambient_sound.sound_id, volume);
                    }
                }
            } else {
                object->action_scratch.next_sound_frame = frame +
                    object->tail.params.ambient_sound.repeat_delay_units * 6;
            }
            break;
        }
        default:
        {
            RenderQueueMode render_mode;
            MapObjectTemplate *object_template;
            SVECTOR *scale;
            if ((object->collision_flags & MAP_OBJECT_FLAG_RADIUS_VISIBLE) != MAP_OBJECT_FLAGS_NONE) {
                goto map_radius_check;
            }
            visibility = map_cell_layer_mask(&object->position);
            if ((visibility & object->layer_mask) == MAP_LAYER_NONE) {
                continue;
            }
            object_template = &map_objects_slots.templates[KF_ENUM_ENCODE(u16, object->object_id)];
map_ordinary_visible:
            tmd_flags[KF_ENUM_ENCODE(u16, object->object_id)] = TRUE;
            vab_flags[object_template->vab_resource_index] = TRUE;
            scale = &object->scale;
            if (resource_registry_get(KF_ENUM_ENCODE(u16, object->object_id) + MAP_OBJECT_MODEL_REGISTRY_BASE) != NULL) {
                rotation.x = object->rotation.vx;
                rotation.y = object->rotation.vy + ANGLE_HALF_TURN;
                rotation.z = object->rotation.vz;
                render_mode = object->render_queue_mode;
                if ((object->collision_flags & MAP_OBJECT_FLAG_NEAR_CLIP) != MAP_OBJECT_FLAGS_NONE) {
                    render_mode = (visibility & MAP_LAYER_NEAR_CLIPPED) != MAP_LAYER_NONE
                        ? RENDER_QUEUE_CLIPPED : RENDER_QUEUE_TEXTURED;
                }
                render_world_model(object->layer_mask, KF_ENUM_ENCODE(u16, object->object_id) + MAP_OBJECT_MODEL_REGISTRY_BASE,
                               &object->position, &rotation, scale,
                               &object->tail.animation_cache,
                               &scene_display_sys.render_state.view_matrix,
                               object->asset_clip_selector, object->phase_q12,
                               object->lighting_override_index, object->lighting_blend_q12,
                               render_mode,
                               object->render_depth_offset);
                object->collision_flags |= MAP_OBJECT_FLAG_RENDERED;
            }
            continue;
map_radius_check:
            object_template = &map_objects_slots.templates[KF_ENUM_ENCODE(u16, object->object_id)];
            visibility = map_cell_layer_mask_radius(&object->position,
                object_template->params.marker.action_05_cell_marker);
            if ((visibility & object->layer_mask) != MAP_LAYER_NONE) {
                goto map_ordinary_visible;
            }
            break;
        }
        }
    }
    resource_tmd_update_range(RESOURCE_ARCHIVE_MO, MAP_OBJECT_TMD_FLAG_ENTRY, MAP_OBJECT_MODEL_REGISTRY_BASE, MAP_OBJECT_MODEL_COUNT, tmd_flags);
    resource_vab_update_range(RESOURCE_ARCHIVE_VAB, AMBIENT_VAB_FLAG_ENTRY, AMBIENT_VAB_SLOT_FIRST, AMBIENT_VAB_SLOT_COUNT, vab_flags);

    for (effect = effect_status.records, remaining = EFFECT_CAPACITY - 1; remaining != -1;
         effect++, remaining--) {
        if (effect->type == EFFECT_SLOT_FREE ||
            (effect->render_flags & EFFECT_RENDER_VISIBILITY_MASK) == EFFECT_RENDER_HIDDEN) {
            continue;
        }
        if ((effect->render_flags & EFFECT_RENDER_VISIBILITY_MASK) != EFFECT_RENDER_ALWAYS_VISIBLE &&
            (map_cell_layer_mask(&effect->position) & effect->map_layer_mask) == MAP_LAYER_NONE) {
            continue;
        }
        switch (effect->render_flags & EFFECT_RENDER_TRANSFORM_MASK) {
        case EFFECT_RENDER_WORLD_TRANSFORM:
            rotation.x = effect->rotation.vx;
            rotation.y = effect->rotation.vy + ANGLE_HALF_TURN;
            rotation.z = effect->rotation.vz;
            render_world_model(effect->map_layer_mask, KF_ENUM_ENCODE(u8, effect->render_id) + EFFECT_MODEL_REGISTRY_BASE,
                           &effect->position, &rotation, (SVECTOR *)&effect->scale_x,
                           &effect->cache_tail.animation_cache,
                           &scene_display_sys.render_state.view_matrix,
                           effect->animation_clip, effect->animation_phase_q12,
                           effect->lighting_override_index, effect->lighting_blend_q12,
                           effect->render_queue_mode, -60);
            break;
        case EFFECT_RENDER_IDENTITY_TRANSFORM:
            render_world_model(effect->map_layer_mask, KF_ENUM_ENCODE(u8, effect->render_id) + EFFECT_MODEL_REGISTRY_BASE,
                           &effect->position, (const struct EulerAngles *)&effect->rotation,
                               (SVECTOR *)&effect->scale_x, &effect->cache_tail.animation_cache,
                           &render_world_identity_matrix,
                           effect->animation_clip, effect->animation_phase_q12,
                           effect->lighting_override_index, effect->lighting_blend_q12,
                           effect->render_queue_mode, -60);
            break;
        case EFFECT_RENDER_PITCH_TRANSFORM:
            render_world_model(effect->map_layer_mask, KF_ENUM_ENCODE(u8, effect->render_id) + EFFECT_MODEL_REGISTRY_BASE,
                           &effect->position, (const struct EulerAngles *)&effect->rotation,
                               (SVECTOR *)&effect->scale_x, &effect->cache_tail.animation_cache,
                           &scene_display_sys.render_state.pitch_matrix,
                           effect->animation_clip, effect->animation_phase_q12,
                           effect->lighting_override_index, effect->lighting_blend_q12,
                           effect->render_queue_mode, -60);
            break;
        case EFFECT_RENDER_SCREEN_SPACE:
            render_world_model(effect->map_layer_mask, KF_ENUM_ENCODE(u8, effect->render_id) + EFFECT_MODEL_REGISTRY_BASE,
                           &effect->position,
                               (const struct EulerAngles *)&effect->rotation,
                               (SVECTOR *)&effect->scale_x,
                           &effect->cache_tail.animation_cache, NULL,
                           effect->animation_clip, effect->animation_phase_q12,
                           effect->lighting_override_index, effect->lighting_blend_q12,
                           effect->render_queue_mode, EFFECT_SCREEN_SPACE_DEPTH);
            break;
        default:
            break;
        }
    }

    placed = scene_display_sys.map_placed_entries;
    rotation.z = 0;
    rotation.y = 0;
    rotation.x = 0;
    remaining = MAP_PLACED_ENTRY_COUNT - 1;
    while (remaining != -1) {
        KF_ENUM_STORAGE(MapLayerMask, u32) visibility;
        if (placed->model_index != MAP_PLACED_NONE) {
            visibility = map_cell_layer_mask(&placed->position);
            if ((visibility & placed->layer_mask) != MAP_LAYER_NONE) {
                render_world_model(placed->layer_mask,
                               placed->model_index + MAP_PLACED_ASSET_BASE,
                               &placed->position, &rotation, NULL, NULL,
                               &scene_display_sys.render_state.pitch_matrix,
                               KF_ENUM_DECODE(KF_ENUM_PROMOTED(AnimationClip),
                                              placed->frame_index + MAP_PLACED_CLIP_BASE),
                               0, LIGHTING_MAP_PLACED,
                               FIXED12_ONE, RENDER_QUEUE_BLEND_ADD, 0);
            }
            if (placed->frame_period != MAP_PLACED_ANIMATION_DISABLED &&
                scene_display_sys.map_placed_frame_counter % placed->frame_period == 0) {
                placed->frame_index++;
                if (placed->frame_index >= placed->frame_count) {
                    placed->frame_index = 0;
                }
            }
        }
        placed++;
        remaining--;
    }
    scene_display_sys.map_placed_frame_counter++;
}
