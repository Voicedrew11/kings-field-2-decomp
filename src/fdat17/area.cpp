#include <kf/game/actor.h>
#include <kf/game/map_cell.h>
#include <kf/game/collision_cache.h>
#include <kf/game/audio.h>
#include <kf/lib/audio.h>
#include <kf/game/animation.h>
#include <kf/game/callback.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/item.h>
#include <kf/game/map_object.h>
#include <kf/game/memory.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>
#include <kf/lib/quarter_turn.h>
#include <psyq/libc.h>

SVECTOR grid_probe_steps[4] = {
    {0, 0, 1, 0},
    {1, 0, 0, 0},
    {0, 0, -1, 0},
    {-1, 0, 0, 0},
};

SVECTOR grid_probe_vectors[10] = {
    {0, 0, 0, 0},
    {0, -192, 0, 0},
    {0, -384, 0, 0},
    {0, -576, 0, 0},
    {0, -832, 0, 0},
    {448, 0, 448, 0},
    {0, 0, -256, 0},
    {-640, 0, -640, 0},
    {-640, 0, -640, 0},
    {-256, 0, 0, 0},
};

void func_8019f148(void)
{
}

void func_8019f150(void)
{
}

void func_8019f158(void)
{
}

void func_8019f160(void)
{
    Actor *actor = &actor_status.actors[180];
    TargetGroup *group = &actor_status.target_groups[actor->group_index];

    group->targets[0].pointer->animation_id = ANIMATION_CLIP_NONE;
    actor->slot_state = enum_decode<ActorSlotState>(8);
    actor->animation_id = ANIMATION_CLIP_FIRST;
    actor->animation_phase = 4095;
    group->collision_height = 1800;
    actor->collision_height = 1800;
}

void func_8019f1c4(const VECTOR *position, const PlayerViewRotation *rotation,
                   ObjectId command)
{
    Actor *actor;
    s32 actor_slot;

    if (command != ITEM_FALL_SURVIVAL_CONSUMABLE) {
        return;
    }
    if (cur_evt_state.control.bytes[17] != 0) {
        return;
    }
    actor_slot = actor_find_overlap_excluding_target_type3(position->vx, position->vy,
                                                           position->vz, 1400, 1700);
    if (actor_slot == -1) {
        return;
    }
    actor = &actor_status.actors[actor_slot];
    if (actor->group_index != 19) {
        return;
    }
    cur_evt_state.control.bytes[17] = 1;
    game_counter_decrement(ITEM_FALL_SURVIVAL_CONSUMABLE);
    actor_status.target_groups[19].targets[0].pointer->animation_id = ANIMATION_CLIP_FIRST;
    event_target_stream_execute(actor);
    func_8019f160();
    cur_evt_state.interaction_handled = TRUE;
    cur_evt_state.control.bytes[73] = 1;
}

void func_8019f29c(void)
{
    if (_svm_vab_pg[0x27] != 0) {
        cur_evt_state.control.bytes[82] = 1;
    }
}

void func_8019f2c0(MapObject *object)
{
    if (object->tail.params.fields.linked_object.bytes.high == 0
        && rand() < 300) {
        player_apply_damage(0, 0, 0, 3, 0, 0, 0, 0, 0, 0, 0, NULL);
    }
}

void func_8019f32c(void)
{
    if (cur_evt_state.control.bytes[17] != 0) {
        func_8019f160();
    }
    if (_svm_vab_pg[0x27] != 0) {
        cur_evt_state.control.bytes[82] = 1;
    }
}

s32 func_8019f374(s32 layer_offset, const VECTOR *from, const VECTOR *to, VECTOR *out)
{
    s32 from_cell_x = from->vx >> 11;
    s32 from_cell_z = from->vz >> 11;
    s32 to_cell_x = to->vx >> 11;
    s32 to_cell_z = to->vz >> 11;
    s32 flag = 1;
    s32 probe;

    for (probe = 0; probe < 4; probe++) {
        s32 cell_x = from_cell_x + grid_probe_steps[probe].vx;
        s32 cell_z = from_cell_z + grid_probe_steps[probe].vz;
        const MapOccupancyLayer *layer;
        s32 shape_index;
        s32 vector_index;
        SVECTOR rotated;

        if ((u32)cell_z >= MAP_WORLD_GRID_SIDE || (u32)cell_x >= MAP_WORLD_GRID_SIDE) {
            continue;
        }
        if (cell_x == to_cell_x && cell_z == to_cell_z) {
            continue;
        }
        layer = (const MapOccupancyLayer *)((const u8 *)&pl_ext_7540.map_cells[cell_z][cell_x]
                                            + layer_offset);
        shape_index = (s32)layer->collision_shape_id - 180;
        if ((u32)shape_index > 13) {
            continue;
        }
        switch (shape_index) {
        case 0:
            vector_index = 0;
            break;
        case 1:
            vector_index = 1;
            break;
        case 2:
            vector_index = 2;
            break;
        case 3:
            vector_index = 3;
            break;
        case 4:
            vector_index = 4;
            break;
        case 5:
            vector_index = 5;
            break;
        case 6:
            vector_index = 0;
            break;
        case 7:
            flag = 2;
            vector_index = 0;
            break;
        case 8:
            vector_index = 0;
            break;
        case 9:
            vector_index = 6;
            break;
        case 10:
            vector_index = 7;
            break;
        case 11:
            vector_index = 8;
            break;
        case 12:
            vector_index = 9;
            break;
        default:
            flag = 4;
            vector_index = 0;
            break;
        }
        svector_rotate_quarter_turns(&grid_probe_vectors[vector_index], &rotated,
                                     enum_decode<QuarterTurn>((-layer->quarter_turns) & 3));
        out->vx = rotated.vx + 1024 + (cell_x << 11);
        out->vy = rotated.vy - (layer->elevation << 7);
        out->vz = rotated.vz + 1024 + (cell_z << 11);
        return flag;
    }
    return 0;
}

s32 func_8019f5a4(u8 flag, const VECTOR *from, const VECTOR *to, VECTOR *out)
{
    s32 result;
    s32 mask;

    mask = (flag != TRUE) ? 5 : 0;
    result = func_8019f374(mask, from, to, out);
    if (result != 0) {
        return result;
    }
    mask = (mask == 0) ? 5 : 0;
    result = func_8019f374(mask, from, to, out);
    if (result != 0) {
        return result;
    }
    return 0;
}

enum {
    CART_ROLLING = MAP_OBJECT_REACTION_ROTATE,
    CART_WAITING = MAP_OBJECT_REACTION_ARMED,
    CART_BRAKING_FORWARD = 2,
    CART_PAUSED = 3,
    CART_BRAKING_BACK = 4,
    CART_STARTING = MAP_OBJECT_REACTION_TRIGGERED
};

void func_8019f62c(void)
{
    MapObject *object = map_objects_slots.current_collision_object;
    MapObjectTemplate *object_template = map_objects_slots.current_template;
    MapObjectRecord40 *cart = object->action_scratch.record;
    struct VecXZi offset;
    VECTOR from;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 length;

    switch (cart->reaction_mode) {
    case CART_WAITING:
        return;
    case CART_BRAKING_FORWARD:
    case CART_BRAKING_BACK:
        cart->reaction_rotation_scale_q15 -= 1024;
        break;
    case CART_PAUSED:
        if (cart->reaction_delay_frames == 0) {
            cart->reaction_mode = CART_ROLLING;
            cart->reaction_rotation_scale_q15 = object->tail.params.fields.unused_39 << 8;
            break;
        }
        cart->reaction_delay_frames--;
        return;
    case CART_STARTING:
        cart->reaction_mode = CART_ROLLING;
        cart->reaction_rotation_scale_q15 = object->tail.params.fields.event_mask << 8;
        cart->waypoint = object->position;
        angle_to_forward_xz(object->rotation.vy + 2048, &offset);
        vector2i_scale_shift11(1024, &offset);
        cart->previous_waypoint.vx = object->position.vx + offset.x;
        cart->travel_direction = 1;
        cart->waypoint_heading = -1;
        cart->previous_waypoint.vz = object->position.vz + offset.z;
        break;
    }
    map_cell_add_layer_occupancy(object->position.vx, object->position.vz,
                                 object_template->collision_radius, -1);
    if (cart->waypoint_heading != -1) {
        goto roll;
    }
next_waypoint:
    from = cart->waypoint;
    switch (func_8019f5a4(enum_value(object->layer_mask), &cart->waypoint, &cart->previous_waypoint,
                          &cart->waypoint)) {
    case 0:
    reverse:
        cart->travel_direction = (cart->travel_direction > 0) ? -1 : 1;
        cart->waypoint = cart->previous_waypoint;
        break;
    case 2:
        if (cart->travel_direction > 0) {
            cart->reaction_mode = CART_BRAKING_FORWARD;
        }
        break;
    case 4:
        if (cart->travel_direction < 0) {
            cart->reaction_mode = CART_BRAKING_BACK;
        }
        break;
    }
    cart->previous_waypoint = from;
    dx = cart->waypoint.vx - object->position.vx;
    dy = cart->waypoint.vy - object->position.vy;
    dz = cart->waypoint.vz - object->position.vz;
    length = SquareRoot0((dx >> 3) * (dx >> 3) + (dy >> 3) * (dy >> 3) + (dz >> 3) * (dz >> 3));
    if (length == 0) {
        goto next_waypoint;
    }
    cart->reaction_rotation_vector.vx = (dx << 8) / length;
    cart->reaction_rotation_vector.vy = (dy << 8) / length;
    cart->reaction_rotation_vector.vz = (dz << 8) / length;
    if (cart->travel_direction == 1) {
        cart->yaw = vector_xz_to_angle(dx, dz);
        cart->pitch = -vector_xz_to_angle(dy, fixed_vector2_length(dx, dz));
    } else {
        cart->yaw = vector_xz_to_angle(dx, dz) + 2048;
        cart->pitch = vector_xz_to_angle(dy, fixed_vector2_length(dx, dz));
    }
    cart->waypoint_heading = vector_xz_to_angle(cart->waypoint.vx - object->position.vx,
                                                cart->waypoint.vz - object->position.vz);
roll:
    cart->reaction_rotation_scale_q15 += cart->reaction_rotation_vector.vy >> 2;
    if (cart->reaction_rotation_scale_q15 < 0) {
        cart->reaction_rotation_scale_q15 = 0;
        from = cart->waypoint;
        if (cart->reaction_mode == CART_BRAKING_FORWARD) {
            player_apply_map_object_reaction(object);
            cart->reaction_mode = CART_PAUSED;
            cart->reaction_delay_frames = object->tail.params.fields.linked_object.bytes.low;
            goto reverse;
        }
        if (cart->reaction_mode == CART_BRAKING_BACK) {
            player_apply_map_object_reaction(object);
            cart->reaction_mode = CART_WAITING;
            goto reverse;
        }
        if (cart->reaction_rotation_vector.vy != 0) {
            goto reverse;
        }
    }
    cart->waypoint.pad -= cart->reaction_rotation_scale_q15;
    if (cart->waypoint.pad <= 0) {
        if (cart->rumble_phase == 0) {
            audio_play_spatial_default_range(228, &object->position, 110, 0);
            cart->rumble_phase = 1;
            cart->waypoint.pad = 0x2580;
        } else {
            audio_play_spatial_default_range(229, &object->position, 110, 0);
            cart->rumble_phase = 0;
            cart->waypoint.pad = 0x6000;
        }
    }
    object->position.vx += cart->reaction_rotation_vector.vx * cart->reaction_rotation_scale_q15 >> 15;
    object->position.vy += cart->reaction_rotation_vector.vy * cart->reaction_rotation_scale_q15 >> 15;
    object->position.vz += cart->reaction_rotation_vector.vz * cart->reaction_rotation_scale_q15 >> 15;
    object->rotation.vx = angle_approach(object->rotation.vx, cart->pitch,
                                         cart->reaction_rotation_scale_q15 >> 9);
    object->rotation.vy = angle_approach(object->rotation.vy, cart->yaw,
                                         cart->reaction_rotation_scale_q15 >> 7);
    if (!angle_within_tolerance(vector_xz_to_angle(cart->waypoint.vx - object->position.vx,
                                                   cart->waypoint.vz - object->position.vz),
                                cart->waypoint_heading, 0x600)) {
        cart->waypoint_heading = -1;
    }
    collision_sample_map_cell_layer(object->position.vx, object->position.vy,
                                    object->position.vz);
    object->layer_mask = (pl_ext_7540.collision_cache.layer != 0) ? MAP_LAYER_SECOND
                                                                   : MAP_LAYER_FIRST;
    map_cell_add_layer_occupancy(object->position.vx, object->position.vz,
                                 object_template->collision_radius, 1);
}

void func_8019fc70(MapObject *object, const MapObjectTemplate *object_template)
{
    MapObjectRecord40 *record;

    if (object_template->collision_kind != MAP_OBJECT_OP_PLAYER_REACTION) {
        return;
    }
    object->action = MAP_OBJECT_OP_PLAYER_REACTION;
    object->action_scratch.record = (MapObjectRecord40 *)memory_allocate(60);
    record = object->action_scratch.record;
    if (object->tail.params.fields.linked_object.bytes.low == 255) {
        record->reaction_mode = MAP_OBJECT_REACTION_TRIGGERED;
    } else {
        record->reaction_mode = MAP_OBJECT_REACTION_ARMED;
    }
    record->rumble_phase = 0;
    record->previous_waypoint.pad = 24576;
}

void func_8019fcd8(void)
{
    MapObject *object = map_objects_slots.current_collision_object;

    if (object->action == MAP_OBJECT_OP_PLAYER_REACTION) {
        func_8019f62c();
    }
}
