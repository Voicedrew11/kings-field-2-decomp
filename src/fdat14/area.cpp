#include <kf/game/actor.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/item.h>
#include <kf/game/map_cell_pattern.h>
#include <kf/game/map_object.h>
#include <kf/game/memory.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

CollisionDefaultRow area_lighting_dark = {
    {{{3800, -2800, 1024}, {-3000, -3600, -3400}, {-1300, 2700, 1024}}, 0},
    {{1088, 1088, 1088, 1088, 1088, 1088, 1088, 1088, 1088}},
    {{{30, 30, 30}, 0}, 15000},
};

CollisionDefaultRow area_lighting_lit = {
    {{{3800, -2800, 1024}, {-3000, -3600, -3400}, {-1300, 2700, 1024}}, 0},
    {{2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048}},
    {{{100, 100, 80}, 0}, 23000},
};

u8 sweep_step = 0xff;

SVECTOR lid_hinge_offset = {0, 0, -250, 0};

static u8 sweep_cell[2];

void func_8019f118(CollisionDefaultRow *start, CollisionDefaultRow *end,
                   CollisionDefaultRow *output, s32 fraction)
{
    fixed_lerp_nine_halfwords_q12(start->motion.values, end->motion.values,
                                  output->motion.values, fraction);
    fixed_lerp_nine_halfwords_q12(start->rotation.m[0], end->rotation.m[0],
                                  output->rotation.m[0], fraction);
    output->filter.kinds.types[0] = fixed_lerp_q12(start->filter.kinds.types[0],
                                                   end->filter.kinds.types[0], fraction);
    output->filter.kinds.types[1] = fixed_lerp_q12(start->filter.kinds.types[1],
                                                   end->filter.kinds.types[1], fraction);
    output->filter.kinds.types[2] = fixed_lerp_q12(start->filter.kinds.types[2],
                                                   end->filter.kinds.types[2], fraction);

    output->filter.angle = fixed_lerp_q12((s16)start->filter.angle,
                                          (s16)end->filter.angle, fraction);
}

void func_8019f1d0(void)
{
    s32 index;
    Actor *actor;
    MapPlacedEntry *entry;
    s32 low_fraction;
    s32 high_fraction;
    u32 lit;

    index = 0;
    high_fraction = 0;
    low_fraction = 0;
    entry = &scene_display_sys.map_placed_entries[0];
    lit = cur_evt_state.control.bytes[13];
    actor = &actor_status.actors[10];
    do {
        if ((lit & 1) != 0) {
            entry->layer_mask = actor->current_map_layer;
            if (index < 4) {
                low_fraction += 1024;
            } else {
                high_fraction += 1024;
            }
        } else {
            entry->layer_mask = MAP_LAYER_NONE;
        }
        entry++;
        actor++;
        index++;
        lit >>= 1;
    } while (index < 8);
    func_8019f118(&area_lighting_dark, &area_lighting_lit, &collision_default_rows[62],
                  low_fraction);
    func_8019f118(&area_lighting_dark, &area_lighting_lit, &collision_default_rows[63],
                  high_fraction);
    reset_collision_rows_and_overlay();
    scene_display_sys.collision_rotation_dirty = TRUE;
}

void func_8019f2b8(void)
{
}

void func_8019f2c0(const VECTOR *probe, const PlayerViewRotation *rotation)
{
    s32 index = map_object_find_interaction_target(0, probe, 800, 2724, rotation->angles[1], 512);
    MapObject *dial;
    s32 position;

    if (index == -1) {
        return;
    }
    if ((u32)(index - 280) < 2) {
        dial = &map_objects_slots.objects[index];
        if (dial->action_timer == 0) {
            notify_enqueue(NOTIFICATION_NOTHING_HAPPENS);
            return;
        }
        if (dial->action_timer != 2) {
            return;
        }
        position = (u32)(((dial->rotation.vz & 0xfff) + 170) * 3) >> 10;
        if (position != dial->tail.params.fields.event_mask) {
            return;
        }
        dial->tail.params.fields.event_mask = (position + 1) % 12;
        map_object_play_spatial_sound(dial, 230);
        return;
    }
    if (index == 284 && map_objects_slots.objects[284].tail.params.fields.event_mask != 0xff
        && map_objects_slots.objects[284].action_timer == 0) {
        map_cell_copy_rotated_fields(MAP_LAYER_BOTH, 0, 70, 32, 53, 3, 4, 0, MAP_CELL_COPY_OBJECT_INDEX | MAP_CELL_COPY_ELEVATION | MAP_CELL_COPY_ROTATED_ORIENTATION | MAP_CELL_COPY_COLLISION_SHAPE | MAP_CELL_COPY_LIGHTING_BIT_80);
    }
}

void func_8019f42c(u8 *cell, s32 dx, s32 dz, s32 count)
{
    MapOccupancyLayer *layer;

    do {
        if (cell[0] < MAP_WORLD_GRID_SIDE && cell[1] < MAP_WORLD_GRID_SIDE) {
            layer = &pl_ext_7540.map_cells[cell[1]][cell[0]].layer[0];
            switch (layer->object_index) {
            case '2':
            case '7':
                layer->object_index = 0;
                layer->collision_shape_id = 0;
                layer->lighting_index = 15;
                break;
            case '3':
            case '6':
            case '8':
                layer->object_index = 1;
                layer->collision_shape_id = 1;
                layer->lighting_index = 15;
                break;
            case '4':
                layer->object_index = 42;
                layer->collision_shape_id = 2;
                layer->lighting_index = 15;
                break;
            case '5':
                layer->object_index = 43;
                layer->collision_shape_id = 3;
                layer->lighting_index = 15;
                break;
            }
        }
        count--;
        cell[0] += dx;
        cell[1] += dz;
    } while (count != 0);
}

void func_8019f524(void)
{
    actor_retarget_or_disable_group_members(17);
}

void func_8019f544(void)
{
    map_cell_copy_rotated_fields(MAP_LAYER_FIRST, 18, 41, 22, 46, 3, 2, 0, MAP_CELL_COPY_OBJECT_INDEX | MAP_CELL_COPY_ROTATED_ORIENTATION | MAP_CELL_COPY_COLLISION_SHAPE | MAP_CELL_COPY_LIGHTING_INDEX);
    map_cell_copy_rotated_fields(MAP_LAYER_SECOND, 46, 39, 46, 45, 6, 5, 0, MAP_CELL_COPY_OBJECT_INDEX | MAP_CELL_COPY_ROTATED_ORIENTATION | MAP_CELL_COPY_COLLISION_SHAPE | MAP_CELL_COPY_LIGHTING_INDEX);
}

void func_8019f5cc(s32 mode)
{
    (void)mode;
    if ((cur_evt_state.control.bytes[13] & 0xf0) == 0xf0
        && map_objects_slots.objects[0].object_id != OBJECT_NONE
        && map_objects_slots.objects[0].action == MAP_OBJECT_OP_NONE) {
        map_objects_slots.objects[0].position.vy += 32;
        map_objects_slots.objects[0].rotation.vy += 128;
        if (map_objects_slots.objects[0].position.vy >= -10304) {
            map_objects_slots.objects[0].position.vy = -10304;
            map_objects_slots.objects[0].action_scratch.bob_base_y = -10304;
            map_objects_slots.objects[0].action = MAP_OBJECT_OP_BOB;
        }
    }
    if (sweep_step != 0xff) {
        sweep_cell[0] += 0xff;
        sweep_cell[1] += 0xff;
        func_8019f42c(sweep_cell, 1, 0, sweep_step);
        func_8019f42c(sweep_cell, 0, 1, sweep_step);
        func_8019f42c(sweep_cell, -1, 0, sweep_step);
        func_8019f42c(sweep_cell, 0, -1, sweep_step);
        sweep_step += 2;
        if (sweep_step >= 160) {
            sweep_step = 0xff;
        }
        func_8019f524();
        func_8019f544();
    }
    map_objects_slots.objects[284].tail.params.fields.event_mask = 188;
    if (map_objects_slots.objects[280].action_timer == 2
        && map_objects_slots.objects[281].action_timer == 2
        && (u32)(((map_objects_slots.objects[280].rotation.vz & 0xfff) + 170) * 3) >> 10 == 2
        && (u32)(((map_objects_slots.objects[281].rotation.vz & 0xfff) + 170) * 3) >> 10 == 1) {
        map_objects_slots.objects[284].tail.params.fields.event_mask = 0xff;
    }
    if (event_item_counters_table[51] != 0) {
        map_objects_slots.objects[207].object_id = OBJECT_NONE;
    }
}

void func_8019f7f0(const VECTOR *position, const PlayerViewRotation *rotation,
                   ObjectId command)
{
    s32 index;
    MapObject *dial;
    MapObject *source;
    MapObject *spawned;
    s32 fraction;
    VECTOR from;
    VECTOR to;

    switch (command) {
    case ITEM_SHRINE_KEY:
        index = map_object_find_interaction_target(0, position, 800, 2724,
                                                   rotation->angles[1], 512);
        if (index == -1 || (u32)(index - 280) >= 2) {
            break;
        }
        dial = &map_objects_slots.objects[index];
        if (dial->tail.params.fields.event_mask == 0xff) {
            dial->tail.params.fields.event_mask = 0;
            cur_evt_state.interaction_handled = TRUE;
            game_counter_decrement(ITEM_SHRINE_KEY);
        }
        break;
    case ITEM_ELFS_KEY:
        index = map_object_find_interaction_target(0, position, 800, 2724,
                                                   rotation->angles[1], 512);
        source = &map_objects_slots.objects[287];
        if (index == -1 || index != 286 || source->object_id != enum_decode<ObjectId>(95)) {
            break;
        }
        fraction = 0;
        spawned = map_object_effect_pool_acquire(
            350, 10, map_objects_slots.next_spawn_sequence);
        resource_copy_words((u32 *)spawned, (const u32 *)source, 17);
        source->object_id = ITEM_ELFS_KEY;
        scene_position_from_camera_offset(-500, 500, 0, cur_avatar_status.camera_rotation.angles[0],
                                          cur_avatar_status.camera_rotation.angles[1], 0, 0,
                                          &source->position);
        from = spawned->position;
        to = source->position;
        do {
            scene_pose_interpolate(spawned, &from, &to, NULL, NULL, fraction);
            scene_pose_interpolate(source, &to, &from, NULL, NULL,
                                   fraction);
            render_game_frame(NULL, NULL);
            fraction += 64;
        } while (fraction < 4096);
        spawned->object_id = OBJECT_NONE;
        game_counter_decrement(ITEM_ELFS_KEY);
        game_counter_increment(enum_decode<ObjectId>(95));
        cur_evt_state.control.bytes[33] = 1;
        cur_evt_state.interaction_handled = TRUE;
        break;
    }
}

void func_8019fa3c(Actor *actor, s32 mode)
{
    switch (mode) {
    case 0:
        cur_evt_state.control.bytes[11] = 1;
        cur_evt_state.control.bytes[76] = 1;
        actor->slot_state = ACTOR_SLOT_AREA_INACTIVE;
        break;
    case 1:
        cur_evt_state.control.bytes[22] = 1;
        actor->slot_state = ACTOR_SLOT_AREA_INACTIVE;
        break;
    case 2:
        map_objects_slots.objects[285].tail.params.fields.event_mask = 0xff;
        break;
    }
}

void func_8019fab4(Actor *actor)
{
    if (actor->group_index == 16) {
        cur_evt_state.control.bytes[14] = 1;
        cur_evt_state.control.bytes[69] = 1;
        sweep_step = 2;
        sweep_cell[0] = actor->position.vx >> 11;
        sweep_cell[1] = actor->position.vz >> 11;
        func_8019f42c(sweep_cell, 0, 0, 1);
    }
}

void func_8019fb30(Actor *actor, s32 amount, s32 damage_component_0, s32 damage_component_1,
                   s32 damage_component_2, s32 damage_component_3, s32 damage_component_4)
{
    s32 index = actor - actor_status.actors;

    if (damage_component_4 != 0 && (u32)(index - 10) < 8) {
        cur_evt_state.control.bytes[13] |= 1 << (index - 10);
        func_8019f1d0();
    }
}

void func_8019fbbc(void)
{
    if (event_item_counters_table[13] != 0) {
        cur_evt_state.control.bytes[80] = 1;
    }
    if (event_item_counters_table[15] != 0) {
        cur_evt_state.control.bytes[81] = 1;
    }
}

void func_8019fbfc(void)
{
    actor_status.actors[180].slot_state = ACTOR_SLOT_PERSISTENT;
}

void func_8019fc10(MapObject *object)
{
    switch (object->tail.params.fields.linked_object.bytes.high) {
    case 0:
        cur_evt_state.control.bytes[18] = 1;
        cur_evt_state.control.bytes[67] = 1;
        func_8019fbfc();
        break;
    case 1:
        map_cell_copy_rotated_fields(MAP_LAYER_BOTH, 0, 66, 32, 53, 3, 4, 0, MAP_CELL_COPY_OBJECT_INDEX | MAP_CELL_COPY_ELEVATION | MAP_CELL_COPY_ROTATED_ORIENTATION | MAP_CELL_COPY_COLLISION_SHAPE | MAP_CELL_COPY_LIGHTING_BIT_80);
        break;
    }
}

void func_8019fca0(MapObject *object, const MapObjectTemplate *object_template)
{
    if (object_template->collision_kind == MAP_OBJECT_OP_ITEM_DIAL) {
        object->action = MAP_OBJECT_OP_ITEM_DIAL;
    }
}

void func_8019fcbc(const MapObject *object, SVECTOR *offset, VECTOR *out)
{
    struct EulerAngles angles;

    angles.x = object->rotation.vx;
    angles.y = object->rotation.vy + 2048;
    angles.z = object->rotation.vz;
    vector_rotate_yxz(&angles, offset, out);
    out->vx += object->position.vx;
    out->vy += object->position.vy;
    out->vz += object->position.vz;
}

void func_8019fd48(void)
{
    MapObject *linked;
    MapObject *object = map_objects_slots.current_collision_object;
    VECTOR hinge;
    s16 angle;
    s16 target;

    if (object->action != MAP_OBJECT_OP_ITEM_DIAL) {
        return;
    }
    switch (object->action_timer) {
    case 0:
        if (object->tail.params.fields.event_mask == 0xff) {
            break;
        }
        linked = &map_objects_slots.objects[object->tail.params.fields.unused_39 + 282];
        linked->tail.params.fields.event_mask = 0;
        func_8019fcbc(object, &lid_hinge_offset, &linked->position);
        linked->rotation = object->rotation;
        linked->layer_mask = object->layer_mask;
        linked->render_depth_offset = object->render_depth_offset - 50;
        object->action_scratch.hinge.progress_ticks = 0;
        object->action_timer = 1;
        break;
    case 1:
        linked = &map_objects_slots.objects[object->tail.params.fields.unused_39 + 282];
        object->action_scratch.hinge.progress_ticks += 512;
        func_8019fcbc(object, &lid_hinge_offset, &hinge);
        linked->position.vx = fixed_lerp_q12(hinge.vx, object->position.vx,
                                             object->action_scratch.hinge.progress_ticks);
        linked->position.vy = fixed_lerp_q12(hinge.vy, object->position.vy,
                                             object->action_scratch.hinge.progress_ticks);
        linked->position.vz = fixed_lerp_q12(hinge.vz, object->position.vz,
                                             object->action_scratch.hinge.progress_ticks);
        if (object->action_scratch.hinge.progress_ticks >= 4096) {
            object->action_timer = 2;
            object->action_scratch.hinge.base_yaw = 0;
            map_object_play_spatial_sound(linked, 65);
        }
        break;
    case 2:
        angle = object->rotation.vz;
        linked = &map_objects_slots.objects[object->tail.params.fields.unused_39 + 282];
        target = (object->tail.params.fields.event_mask << 12) / 12;
        object->rotation.vz = angle_approach(angle, target, 20);
        linked->rotation.vz = object->rotation.vz;
        if (angle != target && object->rotation.vz == target) {
            map_object_play_spatial_sound(linked, 231);
        }
        break;
    }
}

void func_8019ffa0(void)
{
    Actor *guard = &actor_status.actors[32];
    s32 row;

    guard->lifecycle = ACTOR_LIFECYCLE_DORMANT;
    guard->slot_state = cur_evt_state.control.bytes[11] != 0
        ? ACTOR_SLOT_AREA_INACTIVE : ACTOR_SLOT_PERSISTENT;
    actor_status.actors[0].slot_state = cur_evt_state.control.bytes[9] != 0
        ? ACTOR_SLOT_PERSISTENT : ACTOR_SLOT_AREA_INACTIVE;
    if (cur_evt_state.control.bytes[70] != 0 || cur_evt_state.control.bytes[22] != 0) {
        actor_status.actors[0].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    }
    func_8019f1d0();
    refresh_collision_row_rotations();
    if (cur_evt_state.control.bytes[14] != 0) {
        row = MAP_WORLD_GRID_SIDE;
        sweep_cell[1] = 0;
        do {
            sweep_cell[0] = 0;
            func_8019f42c(sweep_cell, 1, 0, MAP_WORLD_GRID_SIDE);
            row--;
            sweep_cell[1]++;
        } while (row != 0);
        func_8019f524();
        func_8019f544();
    }
    if (event_item_counters_table[13] != 0) {
        cur_evt_state.control.bytes[80] = 1;
    }
    if (event_item_counters_table[15] != 0) {
        cur_evt_state.control.bytes[81] = 1;
    }
    if (cur_evt_state.control.bytes[33] != 0) {
        map_objects_slots.objects[287].object_id = ITEM_ELFS_KEY;
    }
    func_8019fbfc();
}
