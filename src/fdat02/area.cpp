#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/map_cell_pattern.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

#include <kf/game/callback.h>

void func_8019f0fc(void)
{
}

void func_8019f104(const VECTOR *probe, const PlayerViewRotation *rotation)
{
}

void func_8019f10c(s32 value)
{
}

void func_8019f114(const VECTOR *position, const PlayerViewRotation *rotation,
                    ObjectId command)
{
    s32 index;
    MapObject *object;

    if (command != ITEM_SKULL_KEY) {
        return;
    }
    index = map_object_find_interaction_target(0, position, 800, 1700,
                                               rotation->angles[1], 512);
    if (index == -1) {
        return;
    }
    object = &map_objects_slots.objects[index];
    if (object->object_id != enum_decode<ObjectId>(185)) {
        return;
    }
    object->tail.params.fields.event_mask = 255;
    cur_evt_state.interaction_handled = TRUE;
    game_counter_decrement(ITEM_SKULL_KEY);
}

void func_8019f1a8(Actor *actor)
{
    if (actor->group_index == 0) {
        cur_evt_state.control.bytes[65] = 1;
    }
}

void func_8019f1c8(MapObject *object, const MapObjectTemplate *object_template)
{
    switch (object_template->collision_kind) {
    case MAP_OBJECT_OP_REGION0_ITEM_SOCKET:
        object->render_queue_mode = enum_decode<RenderQueueMode>(254);
        object->action = MAP_OBJECT_OP_REGION0_ITEM_SOCKET;
        break;
    case MAP_OBJECT_OP_SIGNAL_CELL_COPY:
        object->asset_clip_selector = ANIMATION_CLIP_FIRST;
        object->action = MAP_OBJECT_OP_SIGNAL_CELL_COPY;
        object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 48;
        break;
    default:
        break;
    }
}

void func_8019f218(void)
{
    MapObject *object = map_objects_slots.current_collision_object;
    MapObject *linked;
    s32 volume;
    s32 index;

    switch (object->action) {
    case MAP_OBJECT_OP_REGION0_ITEM_SOCKET:
        switch (object->action_timer) {
        case 0:
            if (object->tail.params.fields.event_mask == 255) {
                MapObject *spawn = &map_objects_slots.objects[object->tail.params.fields.unused_39];

                spawn->tail.params.fields.event_mask = 0;
                spawn->position.vx = object->position.vx;
                spawn->position.vy = object->position.vy - 1800;
                spawn->position.vz = object->position.vz;
                object->action_scratch.movement_frames_left = 0;
                object->action_timer = 1;
            }
            break;
        case 1:
            index = object->tail.params.fields.unused_39;
            linked = &map_objects_slots.objects[index];
            object->action_scratch.movement_frames_left += 128;
            linked->position.vx = object->position.vx
                + fixed_lerp_q12(0, 576, object->action_scratch.movement_frames_left);
            linked->position.vy = fixed_lerp_q12(-1800, -1408, object->action_scratch.movement_frames_left)
                + object->position.vy;
            linked->position.vz = fixed_lerp_q12(0, 0, object->action_scratch.movement_frames_left)
                + object->position.vz;
            if (object->action_scratch.movement_frames_left >= 4096) {
                map_object_apply_marker_signal(240);
                map_object_play_spatial_sound(linked, 65);
                object->action_timer = 99;
            }
            break;
        default:
            break;
        }
        break;
    case MAP_OBJECT_OP_SIGNAL_CELL_COPY:
        switch (object->action_timer) {
        case 0:
            if (object->tail.params.fields.event_mask == 255) {
                object->action_timer = 1;
            }
            volume = 100;
        play_sound:
            if ((s32)(object->action_scratch.next_sound_frame - cdrom_ctl.state.frame_count) < 0) {
                object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 48;
                audio_play_spatial_default_range(237, &object->position, volume, 0);
            }
            break;
        case 1:
            object->phase_q12 += 32;
            if (object->phase_q12 == 2048) {
                map_cell_copy_rotated_fields(object->layer_mask,
                                             object->tail.params.cell_copy.source_x,
                                             object->tail.params.cell_copy.source_z,
                                             object->tail.params.cell_copy.destination_x,
                                             object->tail.params.cell_copy.destination_z,
                                             object->tail.params.cell_copy.linked_object_index,
                                             (u8)object->tail.params.cell_copy.unused_3e,
                                             0, 45);
            } else if (object->phase_q12 >= 4096) {
                object->phase_q12 = 4095;
                object->action_timer = 99;
            }
            volume = (4096 - object->phase_q12) * 25 >> 10;
            goto play_sound;
        default:
            break;
        }
        break;
    default:
        break;
    }
}

s32 func_8019f4a4(TargetCandidate *target, s32 player_distance)
{
    return 1;
}

void func_8019f4ac(void)
{
    Actor *actor = actor_status.current;
    TargetCandidate *target = actor->target;
    TargetGroup *group = actor_status.active_group;
    TargetConeHit *cone = &target->params.attack.hit;
    s16 angle;
    s32 speed;

    if (actor->target_type != ACTOR_TARGET_MAP_CALLBACK_FIRST) {
        return;
    }
    if (actor->target_action_state == ACTOR_TARGET_ACTION_ENTRY) {
        actor->target_action_state = ACTOR_TARGET_ACTION_RETARGET_BLOCKED;

        *(u8 *)&actor->action_tail = 0;
        actor->action_state.signed_state = 0;
        actor->flags |= ACTOR_FLAG_NO_STEP_UP;
        actor_set_animation(target->animation_id);
    }
    switch (actor->action_state.signed_state) {
    case 0:
        angle = (s16)vector_xz_to_angle(cur_avatar_status.camera_position.vx - actor->position.vx,
                                   cur_avatar_status.camera_position.vz - actor->position.vz);
        actor->movement_yaw = angle;
        if (actor_turn_and_move_along_heading(angle, 200, 64, 10, 16, ACTOR_MOVE_SLIDE | ACTOR_MOVE_STORE_MOTION | ACTOR_MOVE_NO_STEP_UP) != COLLISION_HIT_NONE) {
            actor_reset_target_and_reselect();
            break;
        }
        effect_spawn_at_lower_bound(&actor->position, 14000, 18000, 1000);
        if (actor->rotation.y != actor->movement_yaw) {
            break;
        }
        if (actor_start_ballistic_motion(TRAJECTORY_SHORTER_TIME, cur_avatar_status.camera_position.vx,
                                         cur_avatar_status.camera_position.vy - 800,
                                         cur_avatar_status.camera_position.vz,
                                         (u8)target->params.attack.follow_up.pursuit.turn_speed,
                                         target->params.attack.follow_up.pursuit.move_speed) <= 0) {
            actor_reset_target_and_reselect();
            break;
        }
        actor->action_state.signed_state = 1;
        actor->motion.vector.vz = 0;
        actor->motion.vector.vx = 0;
        actor->flags &= ~ACTOR_FLAG_NO_STEP_UP;
        break;
    case 1:
        actor_turn_and_move_along_heading(actor->rotation.y,
                                          (s16)(u16)actor->ballistic_horizontal_speed >> 1, 0,
                                          (s16)(u16)actor->ballistic_horizontal_speed >> 1,
                                          group->turn_acceleration, ACTOR_MOVE_SLIDE | ACTOR_MOVE_STORE_MOTION | ACTOR_MOVE_NO_STEP_UP);
        actor_advance_animation_wrapped(actor, target->animation_step);
        effect_spawn_at_lower_bound(&actor->position, 16384, 24000, 800);
        if (*(u8 *)&actor->action_tail == 0) {
            *(u8 *)&actor->action_tail = actor_try_damage_player_in_cone(
                0, cone->maximum_distance, cone->y_offset, cone->angle_tolerance,
                cone->damage[0], cone->damage[1], cone->damage[2], cone->damage_flags);
        }
        if (actor->position.vy > pl_ext_7540.collision_cache.heights.lower_bound + 3000 ||
            actor->vertical_motion_state != ACTOR_VERTICAL_MOTION_BALLISTIC) {
            actor->action_state.signed_state = 2;
        }
        break;
    case 2:
        actor_advance_animation_wrapped(actor, target->animation_step);
        actor_move_horizontal_with_collision(&actor->motion.vector, ACTOR_MOVE_SLIDE_KEEP_SPEED | ACTOR_MOVE_STORE_MOTION | ACTOR_MOVE_NO_STEP_UP);
        speed = fixed_vector2_length(actor->motion.vector.vx, actor->motion.vector.vz);
        if (speed >= 100) {
            effect_spawn_at_lower_bound(&actor->position, 16384, speed << 5, 800);
        }
        if (actor->position.vy > pl_ext_7540.collision_cache.heights.lower_bound + 3000 ||
            (actor->motion.vector.vx == 0 && actor->motion.vector.vz == 0)) {
            actor->flags |= ACTOR_FLAG_NO_STEP_UP;
            actor_reset_target_and_reselect();
        }
        break;
    default:
        break;
    }
}

void func_8019f7a4(void)
{
    if (cur_evt_state.control.bytes[0] != 0) {
        cur_evt_state.control.bytes[64] = 1;
    }
}
