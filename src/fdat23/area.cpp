#include <kf/area/fdat23.h>
#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/game.h>
#include <kf/game/graphics.h>
#include <kf/game/magic.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>
#include <psyq/audio.h>

s16 bite_vertex_lists[1][8] = {
    {20, 39, 79, 87, 141, 155, 163, 171},
};

static EffectRecord *glow_record;

void func_8019f0fc(void)
{
}

void func_8019f104(Actor *actor, ActorFlags flags)
{
    TargetGroup *group = &actor_status.target_groups[actor->group_index];

    actor->flags = (actor->flags & ~ACTOR_FLAG_BLOCK_PLAYER_TARGETING) | flags;
    group->initial_actor_flags =
        (group->initial_actor_flags & ~ACTOR_FLAG_BLOCK_PLAYER_TARGETING) | flags;
}

void func_8019f14c(ActorFlags flags)
{
    s32 remaining;
    Actor *actor;

    func_8019f104(&actor_status.actors[0], flags);
    remaining = 5;
    actor = &actor_status.actors[1];
    do {
        func_8019f104(actor, flags);
        remaining--;
        actor++;
    } while (remaining != 0);
}

void func_8019f1b0(void)
{
    if (cur_evt_state.control.bytes[0x1e] == 0) {
        event_target_stream_execute(&actor_status.actors[0]);
        cur_evt_state.control.bytes[0x1e] = 1;
        func_8019f14c(ACTOR_FLAGS_NONE);
    }
}

s32 func_8019f204(VECTOR *out, s32 x, s32 z, s32 step, s32 prev_angle)
{
    struct VecXZi local;
    s32 dx = x - cur_avatar_status.camera_position.vx;
    s32 dz = z - cur_avatar_status.camera_position.vz;
    s32 angle = vector_xz_to_angle(dx, dz);
    s32 dist;
    s32 phase;
    s32 turn;

    if (dx < 0) {
        dx = -dx;
    }
    if (dz < 0) {
        dz = -dz;
    }
    dist = dx + dz;
    if (prev_angle != -1 && dist < 301) {
        if (!angle_within_tolerance(angle, prev_angle, 800)) {
            return -1;
        }
    }
    angle_to_forward_xz(angle, &local);
    vector2i_scale_shift11(step, &local);
    cur_avatar_status.camera_position.vx += local.x;
    cur_avatar_status.camera_position.vz += local.z;
    phase = (cur_avatar_status.walking_bob_phase + step) & 0xfff;
    cur_avatar_status.walking_bob_phase = phase;
    turn = rsin(phase) >> 5;
    if (turn < 0) {
        turn = -turn;
    }
    cur_avatar_status.camera_vertical_offset = turn - (turn >> 2);
    out->vx = cur_avatar_status.camera_position.vx;
    out->vz = cur_avatar_status.camera_position.vz;
    out->vy = cur_avatar_status.camera_vertical_offset +
              cur_avatar_status.camera_position.vy +
              cur_avatar_status.landing_vertical_offset - PLAYER_CAMERA_EYE_OFFSET;
    return angle;
}

void func_8019f388(s32 x, s32 z, s32 speed, s32 approach_step)
{
    VECTOR position;
    s32 unused_stack[2];
    s32 state = -1;

    for (;;) {
        state = func_8019f204(&position, x, z, speed, state);
        if (state == -1) {
            return;
        }
        cur_avatar_status.camera_rotation.angles[1] = angle_approach(
            cur_avatar_status.camera_rotation.angles[1],
            vector_xz_to_angle(51200 - cur_avatar_status.camera_position.vx,
                               112640 - cur_avatar_status.camera_position.vz),
            approach_step);
        map_object_update_actions();
        cd_request_service_vab();
        cd_request_service_stream();
        render_game_frame(&position,
                          (const SVECTOR *)&cur_avatar_status.camera_rotation);
    }
}

void func_8019f474(void)
{
    actor_status.actors[0].animation_id = enum_decode<AnimationClip>(4);
    actor_status.actors[0].animation_phase = 0;
    glow_record = effect_pool_find_free();
    if (glow_record == NULL) {
        glow_record = &effect_status.records[0];
    }
    glow_record->type = EFFECT_TYPE_NONE;
    glow_record->kind = (EffectKind)200;
    glow_record->position = actor_status.actors[0].position;
    glow_record->map_layer_mask = MAP_LAYER_BOTH;
    glow_record->scale_z = 0;
    glow_record->scale_y = 0;
    glow_record->scale_x = 0;
    glow_record->rotation.vz = 0;
    glow_record->rotation.vy = 0;
    glow_record->rotation.vx = 0;
    glow_record->animation_phase_q12 = 0;
    glow_record->zeroed_on_construct = 0;
    glow_record->cooldown = 1;
    glow_record->updates_remaining = -1;
    glow_record->render_flags = EFFECT_RENDER_VISIBLE;
    glow_record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
    glow_record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
    glow_record->base_render_id = (EffectRenderId)17;
    glow_record->render_id = (EffectRenderId)17;
    glow_record->lighting_override_index = (LightingIndex)68;
    glow_record->lighting_blend_q12 = 4096;
    glow_record->scale_z = 0;
    glow_record->scale_y = 0;
    glow_record->scale_x = 0;
    cur_evt_state.control.bytes[0x1a] = 1;
    cur_avatar_status.weapon_attack_phase = -1;
    reset_collision_rows_and_overlay();
}

void func_8019f5f8(void)
{
    s32 frame = 0;
    s32 level;
    VECTOR position;
    PlayerViewRotation angles;

    do {
        level = (frame * frame) >> 16;
        if (level >= 256) {
            level = 255;
        }
        render_set_color_overlay(COLOR_OVERLAY_FRONT | COLOR_OVERLAY_ADD, level, level, level);
        cd_request_service_vab();
        cd_request_service_stream();
        player_get_camera_pose(&position, (SVECTOR *)&angles);
        render_game_frame(&position, (const SVECTOR *)&angles);
        frame += 128;
    } while (frame < 4096);
}

void func_8019f688(void)
{
    PlayerViewRotation angles;
    VECTOR position;
    s32 state = -1;
    s32 descent = -30;
    s32 fade = 127;
    Actor *eye = &actor_status.actors[0];
    s32 sweep;
    Actor *actor;
    s32 remaining;

    audio_play_sound(206, 120);
    for (;;) {
        if (state != -2) {
            state = func_8019f204(&position, 38912, 112640, 50, state);
            if (state == -1) {
                state = -2;
            }
        }
        eye->position.vy += descent;
        glow_record->position.vy = eye->position.vy;
        actor = &actor_status.actors[1];
        remaining = 5;
        do {
            actor->position.vy += descent;
            remaining--;
            actor++;
        } while (remaining != 0);

        eye->animation_phase += 64;
        if (eye->animation_phase >= 4096) {
            eye->animation_phase = 4095;
            cur_avatar_status.camera_rotation = angles;
            descent -= 10;
            if (fade >= 0) {
                fade -= 2;
                if (fade > 0) {
                    SsSetMVol(fade, fade);
                } else {
                    SsSetMVol(0, 0);
                    fade = -1;
                    if (sound_status.sequence_active == 1) {
                        SsSeqSetVol(sound_status.sequence_id, 0, 0);
                        SsSeqStop(sound_status.sequence_id);
                        SsSeqClose(sound_status.sequence_id);
                        sound_status.sequence_active = FALSE;
                    }
                }
            }
        } else {
            cur_avatar_status.camera_rotation.angles[0] = angle_lerp_shortest_q12(
                cur_avatar_status.camera_rotation.angles[0], angles.angles[0],
                eye->animation_phase);
            cur_avatar_status.camera_rotation.angles[1] = angle_lerp_shortest_q12(
                cur_avatar_status.camera_rotation.angles[1], angles.angles[1],
                eye->animation_phase);
            cur_avatar_status.camera_rotation.angles[2] = 0;
        }
        vector_displacement_to_pitch_yaw(
            eye->position.vx - cur_avatar_status.camera_position.vx,
            eye->position.vy - cur_avatar_status.camera_position.vy,
            eye->position.vz - cur_avatar_status.camera_position.vz,
            (struct EulerAngles *)&angles);

        glow_record->scale_x += 32;
        if (glow_record->scale_x >= 1025) {
            glow_record->scale_x = 1024;
        }
        glow_record->scale_z = glow_record->scale_x;
        glow_record->scale_y = glow_record->scale_x;

        if (eye->position.vy < -45000) {
            break;
        }
        effect_pool_sweep();
        cd_request_service_vab();
        cd_request_service_stream();
        render_game_frame(&position, (const SVECTOR *)&cur_avatar_status.camera_rotation);
    }

    eye->group_index = 255;
    actor = &actor_status.actors[6];
    remaining = 5;
    do {
        actor->group_index = 255;
        remaining--;
        actor++;
    } while (remaining != 0);

    for (sweep = 0;; ) {
        if (state != -2) {
            state = func_8019f204(&position, 38912, 112640, 50, state);
            if (state == -1) {
                state = -2;
            }
        }
        cur_avatar_status.camera_rotation.angles[0] =
            angle_approach(cur_avatar_status.camera_rotation.angles[0], 0, 16);
        if (cur_avatar_status.camera_rotation.angles[0] == 0) {
            break;
        }
        effect_pool_sweep();
        sweep += 64;
        map_object_update_actions();
        cd_request_service_vab();
        cd_request_service_stream();
        render_game_frame(&position, (const SVECTOR *)&cur_avatar_status.camera_rotation);
        if (sweep >= 4095) {
            break;
        }
    }

    func_8019f388(40960, 112640, 50, 32);
    func_8019f388(49152, 112640, 50, 32);
    func_8019f5f8();
    main_end_flag = GAME_MAIN_EXIT_REQUESTED;
}

void func_8019fa2c(Actor *actor, s32 amount)
{
    if (actor - actor_status.actors != 0) {
        return;
    }
    if (cur_evt_state.control.bytes[0x1a] != 0) {
        return;
    }
    if (cur_evt_state.control.bytes[0x1e] == 0) {
        actor->health += amount;
        func_8019f1b0();
    }
    if (amount < actor->health) {
        return;
    }
    func_8019f474();
    func_8019f688();
}

s32 func_8019faf8(TargetCandidate *target, s32 player_distance)
{
    Actor *current = actor_status.current;
    VECTOR home;

    (void)player_distance;
    switch (target->type) {
    case AREA_TARGET_FLY_HOME:
        home.vx = (current->home_cell_x << 11) + current->anchor.home.local_x;
        home.vz = (current->home_cell_z << 11) + current->anchor.home.local_z;
        home.vy = collision_sample_map_layer_height(current->home_map_layer, home.vx, home.vz,
                                                    current->collision_radius,
                                                    current->collision_height)
                  + current->vertical_anchor_offset;
        if (fixed_vector3_length(home.vx - current->position.vx,
                                 home.vy - current->position.vy,
                                 home.vz - current->position.vz)
            < ((AreaTarget *)target)->params.home.arrive_distance) {
            return 0;
        }
        break;
    case AREA_TARGET_FACE_PLAYER:
        if (angle_within_tolerance(
                current->rotation.y,
                vector_xz_to_angle(cur_avatar_status.camera_position.vx - current->position.vx,
                                   cur_avatar_status.camera_position.vz - current->position.vz),
                80)) {
            return 0;
        }
        break;
    }
    return 1;
}

void func_8019fc20(void)
{
    Actor *actor = actor_status.current;
    TargetGroup *group = actor_status.active_group;
    TargetCandidate *target = actor->target;
    EffectRecord *record;
    EffectRecord *nearest;
    s16 *vertex;
    VECTOR point;
    SVECTOR delta;
    SVECTOR step;
    s32 best;
    s32 best_distance;
    s32 distance;
    s32 reach;
    s32 length;
    s32 remaining;
    s32 vertex_index;
    u16 saved_phase;

    switch (actor->target_type) {
    case AREA_TARGET_FLY_HOME:
        if (actor->target_action_state == ACTOR_TARGET_ACTION_ENTRY) {
            actor->target_action_state = ACTOR_TARGET_ACTION_RETARGET_ALLOWED;
            actor_set_animation(target->animation_id);
        }
        point.vx = (actor->home_cell_x << 11) + actor->anchor.home.local_x;
        point.vz = (actor->home_cell_z << 11) + actor->anchor.home.local_z;
        point.vy = collision_sample_map_layer_height(actor->home_map_layer, point.vx, point.vz,
                                                     actor->collision_radius,
                                                     actor->collision_height)
                   + actor->vertical_anchor_offset;
        delta.vx = point.vx - actor->position.vx;
        delta.vy = point.vy - actor->position.vy;
        delta.vz = point.vz - actor->position.vz;
        length = fixed_vector3_length(delta.vx, delta.vy, delta.vz);
        if (length <= 16) {
            length = 16;
        }
        step.vx = (delta.vx << 12) / length;
        step.vy = (delta.vy << 12) / length;
        step.vz = (delta.vz << 12) / length;
        vector3s_scale_shift12(((AreaTarget *)target)->params.home.acceleration, &step);
        actor->motion.vector.vx += step.vx;
        actor->motion.vector.vy += step.vy;
        actor->motion.vector.vz += step.vz;
        length = fixed_vector3_length(actor->motion.vector.vx, actor->motion.vector.vy,
                                      actor->motion.vector.vz);
        if (length > ((AreaTarget *)target)->params.home.max_speed) {
            actor->motion.vector.vx = actor->motion.vector.vx * ((AreaTarget *)target)->params.home.max_speed / length;
            actor->motion.vector.vy = actor->motion.vector.vy * ((AreaTarget *)target)->params.home.max_speed / length;
            actor->motion.vector.vz = actor->motion.vector.vz * ((AreaTarget *)target)->params.home.max_speed / length;
        }
        actor_move_with_collision(&actor->motion.vector);
        break;
    case AREA_TARGET_EAT_EFFECT:
        best_distance = 999999999;
        nearest = NULL;
        if (actor->target_action_state == ACTOR_TARGET_ACTION_ENTRY) {
            actor->target_action_state = ACTOR_TARGET_ACTION_RETARGET_BLOCKED;
            actor_set_animation(target->animation_id);
        }
        point.vx = (actor->home_cell_x << 11) + actor->anchor.home.local_x;
        point.vz = (actor->home_cell_z << 11) + actor->anchor.home.local_z;
        record = &effect_status.records[0];
        remaining = EFFECT_CAPACITY;
        point.vy = collision_sample_map_layer_height(actor->home_map_layer, point.vx, point.vz,
                                                     actor->collision_radius,
                                                     actor->collision_height)
                   + actor->vertical_anchor_offset;
        actor->model_scale_y.value = 1024;
        do {
            if (record->type != EFFECT_SLOT_FREE && (record->type & EFFECT_USE_PLAYER_MAGIC) != EFFECT_TYPE_NONE) {
                reach = vector_distance_between_with_reach(&point, 25000, &record->position, 0, 0);
                distance = vector_distance_between_with_reach(&actor->position, 20000,
                                                              &record->position, 0, 0);
                if (distance >= 0 && distance <= ((AreaTarget *)target)->params.seek.reach && record->kind != EFFECT_KIND_HOLDING_TRAIL
                    && record->kind != EFFECT_KIND_RING_WAVE_BURST
                    && record->kind != EFFECT_KIND_VERTEX_SWARM) {
                    record->type = EFFECT_SLOT_FREE;
                    actor->model_scale_y.value = 1600;
                }
                if (reach != -9999999 && distance != -9999999) {
                    distance += reach >> 1;
                    if (distance < best_distance) {
                        best = distance;
                        best_distance = distance;
                        nearest = record;
                    }
                }
            }
            remaining--;
            record++;
        } while (remaining != 0);
        if (nearest == NULL) {
            actor_reset_target_and_reselect();
            actor->model_scale_y.value = 1024;
            break;
        }
        point.vx = nearest->position.vx - actor->position.vx;
        point.vy = nearest->position.vy - actor->position.vy;
        point.vz = nearest->position.vz - actor->position.vz;
        if (best == 0) {
            best = 1;
        }
        if (best < ((AreaTarget *)target)->params.seek.reach) {
            actor->motion.vector.vx = point.vx;
            actor->motion.vector.vy = point.vy;
            actor->motion.vector.vz = point.vz;
        } else {
            actor->motion.vector.vx = ((AreaTarget *)target)->params.seek.reach * point.vx / best;
            actor->motion.vector.vy = ((AreaTarget *)target)->params.seek.reach * point.vy / best;
            actor->motion.vector.vz = ((AreaTarget *)target)->params.seek.reach * point.vz / best;
        }
        actor_move_with_collision(&actor->motion.vector);
        break;
    case AREA_TARGET_FACE_PLAYER:
        if (actor->target_action_state == ACTOR_TARGET_ACTION_ENTRY) {
            actor->target_action_state = ACTOR_TARGET_ACTION_RETARGET_ALLOWED;
        }
        actor->movement_yaw = vector_xz_to_angle(
            cur_avatar_status.camera_position.vx - actor->position.vx,
            cur_avatar_status.camera_position.vz - actor->position.vz);
        if (angle_mod_delta_le_half_turn(actor->movement_yaw, actor->rotation.y) != 0) {
            actor_set_animation(((AreaTarget *)target)->params.face.turn_right);
        } else {
            actor_set_animation(((AreaTarget *)target)->params.face.turn_left);
        }
        actor_turn_toward_angle(actor, actor->movement_yaw, ((AreaTarget *)target)->params.face.turn_speed,
                                group->turn_acceleration);
        actor_advance_animation_wrapped(actor, target->animation_step);
        break;
    case AREA_TARGET_BITE:
        remaining = 8;
        if (actor->target_action_state == ACTOR_TARGET_ACTION_ENTRY) {
            actor->target_action_state = ACTOR_TARGET_ACTION_RETARGET_BLOCKED;
            actor_set_animation(target->animation_id);
        }
        actor_advance_animation_clamped(actor, target->animation_step);
        vertex = bite_vertex_lists[((AreaTarget *)target)->params.bite.vertex_list];
        do {
            vertex_index = *vertex++;
            if (vertex_index == -1) {
                break;
            }
            actor_sample_rotated_animation_vertex(actor, vertex_index, &point);
            point.vx += actor->position.vx;
            point.vy += actor->position.vy + ((AreaTarget *)target)->params.bite.height_32nds * 16;
            point.vz += actor->position.vz;
            if (vector_distance_to_point(&point, cur_avatar_status.camera_position.vx,
                                         cur_avatar_status.camera_position.vy,
                                         cur_avatar_status.camera_position.vz,
                                         ((AreaTarget *)target)->params.bite.reach_64ths << 6,
                                         ((AreaTarget *)target)->params.bite.height_32nds << 5, 1700) != -1) {
                saved_phase = actor->animation_phase;
                actor->animation_phase -= actor->animation_step * 4;
                if ((s16)actor->animation_phase < 0) {
                    actor->animation_phase = 0;
                }
                actor_sample_rotated_animation_vertex(actor, vertex_index, &point);
                point.vx += actor->position.vx;
                point.vy += actor->position.vy + ((AreaTarget *)target)->params.bite.height_32nds * 16;
                point.vz += actor->position.vz;
                player_apply_damage(((AreaTarget *)target)->params.bite.damage[0], ((AreaTarget *)target)->params.bite.damage[1],
                                    ((AreaTarget *)target)->params.bite.damage[2], ((AreaTarget *)target)->params.bite.damage_flags, 0, 0, 0,
                                    0, 0, 4096, 10, &point);
                actor->animation_phase = saved_phase;
                break;
            }
            remaining--;
        } while (remaining != 0);
        if (actor->animation_phase >= 4095) {
            actor_reset_target_and_reselect();
        }
        actor_damp_horizontal_motion(((AreaTarget *)target)->params.bite.motion_decay,
                                     ACTOR_MOVE_SLIDE | ACTOR_MOVE_STORE_MOTION);
        break;
    }
}

void func_801a051c(MapObject *object)
{
    if (object->tail.params.fields.linked_object.bytes.high == 0) {
        func_8019f1b0();
    }
}

void func_801a054c(void)
{
    if (cur_evt_state.control.bytes[0x1e] == 0) {
        func_8019f14c(ACTOR_FLAG_BLOCK_PLAYER_TARGETING);
    } else {
        func_8019f14c(ACTOR_FLAGS_NONE);
    }
}
