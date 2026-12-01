#include <stdarg.h>
#include <kf/lib/null.h>
#include <kf/game/callback.h>
#include <kf/game/cd.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_cell_pattern.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <psyq/libc.h>
#include <kf/lib/math.h>
#include <kf/game/animation.h>

AudioPlaybackResult map_object_play_spatial_sound(MapObject *object, s32 sound)
{
    return audio_play_spatial_default_range(sound, &object->position, 120, 0);
}

void map_object_pool_reset(void)
{
    MapObject *object;
    u16 remaining;

    object = map_objects_slots.objects;
    remaining = MAP_OBJECT_CAPACITY - 1;
    do {
        object->object_id = OBJECT_NONE;
        object->action = MAP_OBJECT_OP_NONE;
        object->tail.params.reset_words[1] = 0;
        object->tail.params.reset_words[0] = 0;
        object->tail.animation_cache = NULL;
        object++;
    } while (remaining-- != 0);

    map_objects_slots.placement_drop_sequence = 0;
    map_objects_slots.definition_drop_sequence = 0;
    map_objects_slots.next_spawn_sequence = 0;
}

void map_object_reset(MapObject *object)
{
    object->asset_clip_selector = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
    object->phase_q12 = 0;
    object->render_queue_mode = RENDER_QUEUE_TEXTURED;
    object->layer_mask = MAP_LAYER_NONE;
    object->rotation.vz = 0;
    object->rotation.vx = 0;
    object->rotation.vy = 0;
    object->scale.vx = object->scale.vy = object->scale.vz = FIXED12_ONE;
    object->action = MAP_OBJECT_OP_NONE;
    object->render_depth_offset = 0;
    object->lighting_override_index = LIGHTING_NONE;
    object->lighting_blend_q12 = 0;
}

void map_object_set_property(s32 index, MapObjectProperty property, ...)
{
    MapObject *object;
    MapObjectTemplate *object_template;
    va_list arguments;

    if (index == MAP_OBJECT_INDEX_NONE) {
        return;
    }

    object = &map_objects_slots.objects[index];
    object_template = &map_objects_slots.templates[KF_ENUM_ENCODE(u16, object->object_id)];
    va_start(arguments, property);
    switch (property) {
    case MAP_OBJECT_PROPERTY_CLEAR_LAYER_AND_STATE:
        object->layer_mask = MAP_LAYER_NONE;
        object->tail.params.fields.event_mask = MAP_OBJECT_EVENT_DISARMED;
        if (object_template->kind == MAP_OBJECT_KIND_WEAPON) {
            object->rotation.vz = ANGLE_QUARTER_TURN;
        }
        break;
    case MAP_OBJECT_PROPERTY_SET_LAYER_MASK:
        object->layer_mask = KF_ENUM_DECODE(MapLayerMask, va_arg(arguments, u8));
        break;
    case MAP_OBJECT_PROPERTY_ARM_EVENT:
        object->tail.params.fields.event_mask = MAP_OBJECT_EVENT_ARMED;
        break;
    case MAP_OBJECT_PROPERTY_SET_RENDER_DEPTH:
        object->render_depth_offset = va_arg(arguments, u16);
        break;
    }
    va_end(arguments);
}

void map_object_set_cell_marker(MapObject *object, MapCellMarkerMode mode, u8 marker)
{
    MapOccupancyCell *cell;
    u8 *cell_marker;

    if (mode == MAP_CELL_MARKER_PLACE && cur_avatar_status.map_marker_visual_effect_timer == 0) {
        s32 cell_z = object->position.vz >> MAP_CELL_POSITION_SHIFT;
        s32 cell_x = object->position.vx >> MAP_CELL_POSITION_SHIFT;
        MapOccupancyCell *row = pl_ext_7540.map_cells[cell_z];
        cell = &row[cell_x];
        cell_marker = &cell->layer[0].object_index;
        if (object->layer_mask != MAP_LAYER_FIRST) {
            cell_marker = &cell->layer[1].object_index;
        }
        *cell_marker = marker;
        object->scale.vx = object->scale.vy = object->scale.vz = 0;
    } else {
        s32 cell_z = object->position.vz >> MAP_CELL_POSITION_SHIFT;
        s32 cell_x = object->position.vx >> MAP_CELL_POSITION_SHIFT;
        MapOccupancyCell *row = pl_ext_7540.map_cells[cell_z];
        cell = &row[cell_x];
        cell_marker = &cell->layer[0].object_index;
        if (object->layer_mask != MAP_LAYER_FIRST) {
            cell_marker = &cell->layer[1].object_index;
        }
        *cell_marker = MAP_CELL_MARKER_CLEARED;
        object->scale.vx = object->scale.vy = object->scale.vz = FIXED12_ONE;
    }
}

void map_object_refresh_cell_markers(MapCellMarkerMode mode)
{
    MapObject *object;
    MapObjectTemplate *object_template;
    s32 index;

    object = map_objects_slots.objects;
    for (index = MAP_OBJECT_CAPACITY; index != 0; object++, index--) {
        if (object->action != MAP_OBJECT_OP_ANIMATED_CONTAINER) {
            if (object->action != MAP_OBJECT_OP_ANIMATED_HAZARD) {
                continue;
            }
            if (object->tail.params.collision_probe.camera_region_width == MAP_OBJECT_REGION_ALWAYS) {
                continue;
            }
            object_template = &map_objects_slots.templates[KF_ENUM_ENCODE(u16, object->object_id)];
            map_object_set_cell_marker(object, mode,
                                       object_template->params.marker.action_51_cell_marker);
        } else {
            if (object->tail.params.marker.marker_id == MAP_OBJECT_MARKER_TRIGGERED) {
                continue;
            }
            /* The marker mode doubles as hide (0) / restore-layer (1). */
            map_object_set_property(object->tail.params.linked_property.linked_object_index,
                                    KF_ENUM_DECODE(MapObjectProperty, KF_ENUM_VALUE(mode)),
                                    object->layer_mask);
            object_template = &map_objects_slots.templates[KF_ENUM_ENCODE(u16, object->object_id)];
            map_object_set_cell_marker(object, mode,
                                       object_template->params.marker.action_05_cell_marker);
        }
    }
}
