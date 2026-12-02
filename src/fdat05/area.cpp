#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/collision_cache.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/item.h>
#include <kf/game/map_object.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

void func_8019f110(void)
{
}

s32 func_8019f118(const VECTOR *position, const PlayerViewRotation *rotation)
{
    s32 index;

    collision_probe_floor_height(position->vx, position->vy, position->vz, 800, 1700);
    switch (pl_ext_7540.collision_cache.shape->object_index) {
    case 253:
        if ((cur_evt_state.control.bytes[1] & 1) == 0) {
            break;
        }
        return 1;
    case 252:
        if ((cur_evt_state.control.bytes[1] & 2) == 0) {
            break;
        }
        return 2;
    case 251:
        if ((cur_evt_state.control.bytes[1] & 4) == 0) {
            break;
        }
        return 3;
    default:
        index = map_object_find_interaction_target(0, position, 800, 1700,
                                                   rotation->angles[1], 512);
        if (index == -1) {
            break;
        }
        if (map_objects_slots.objects[index].object_id != enum_decode<ObjectId>(190)) {
            return 0;
        }
        if ((cur_evt_state.control.bytes[1] & 8) == 0) {
            break;
        }
        return 4;
    }
    return 0;
}

void func_8019f274(const VECTOR *position, const PlayerViewRotation *rotation)
{
    switch (func_8019f118(position, rotation)) {
    case 1:
        color_overlay_transition(1024, 0, 0, 0, 128, 160, 255);
        cur_avatar_status.vitals.current_hp = cur_avatar_status.vitals.maximum_hp;
        color_overlay_transition(1024, 128, 160, 255, 0, 0, 0);
        break;
    case 2:
        color_overlay_transition(1024, 0, 0, 0, 128, 255, 160);
        cur_avatar_status.poison_timer = 0;
        cur_avatar_status.curse_phase_limit = 0;
        cur_avatar_status.darkness_phase_limit = 0;
        cur_avatar_status.slow_timer = 0;
        cur_avatar_status.paralysis_timer = 0;
        color_overlay_transition(1024, 128, 255, 160, 0, 0, 0);
        break;
    case 3:
        color_overlay_transition(1024, 0, 0, 0, 255, 128, 160);
        cur_avatar_status.vitals.current_mp = cur_avatar_status.vitals.maximum_mp;
        color_overlay_transition(1024, 255, 128, 160, 0, 0, 0);
        break;
    case 4:
        color_overlay_transition(1024, 0, 0, 0, 128, 160, 255);
        cur_avatar_status.vitals.current_hp = cur_avatar_status.vitals.maximum_hp;
        color_overlay_transition(1024, 128, 160, 255, 128, 255, 160);
        cur_avatar_status.vitals.current_mp = cur_avatar_status.vitals.maximum_mp;
        color_overlay_transition(1024, 128, 255, 160, 255, 128, 160);
        cur_avatar_status.poison_timer = 0;
        cur_avatar_status.curse_phase_limit = 0;
        cur_avatar_status.darkness_phase_limit = 0;
        cur_avatar_status.slow_timer = 0;
        cur_avatar_status.paralysis_timer = 0;
        color_overlay_transition(1024, 255, 128, 160, 0, 0, 0);
        break;
    }
}

void func_8019f4fc(void)
{
}

void func_8019f504(const VECTOR *position, const PlayerViewRotation *rotation,
                   ObjectId command)
{
    u32 count;
    s32 chest;
    MapObject *object;
    s32 index;
    s32 accepted;

    switch (command) {
    case enum_decode<ObjectId>(105):
        chest = map_object_find_interaction_target(0, position, 800, 1700,
                                                   rotation->angles[1], 512);
        if (chest == -1) {
            return;
        }
        object = &map_objects_slots.objects[chest];
        if (object->object_id != enum_decode<ObjectId>(187)) {
            return;
        }
        if (object->tail.params.fields.event_mask == 0xff) {
            return;
        }
        object->tail.params.fields.event_mask = 0xff;
        cur_evt_state.interaction_handled = TRUE;
        game_counter_decrement(enum_decode<ObjectId>(105));
        return;
    case ITEM_EMPTY_CONTAINER:
        switch (func_8019f118(position, rotation)) {
        case 0:
            count = 3;
            if (cur_evt_state.control.bytes[16] != 1 && cur_evt_state.control.bytes[16] != 2) {
                return;
            }
            goto offer;
        case 1:
            if (game_counter_increment(ITEM_RESTORE_HP_100) != 0) {
                cur_evt_state.interaction_handled = TRUE;
                return;
            }
            goto refuse;
        case 2:
            accepted = game_counter_increment(ITEM_CLEAR_AILMENTS);
            break;
        case 3:
            accepted = game_counter_increment(ITEM_RESTORE_MP_50);
            break;
        case 4:
            accepted = game_counter_increment(ITEM_MIXED_RESTORE);
            break;
        default:
            return;
        }
        if (accepted != 0) {
            return;
        }
    refuse:
        notify_enqueue(NOTIFICATION_REFILL_REFUSED);
        game_counter_decrement(ITEM_EMPTY_CONTAINER);
        cur_evt_state.interaction_handled = TRUE;
        return;
    case ITEM_FALL_SURVIVAL_CONSUMABLE:
        count = 1;
        if (cur_evt_state.control.bytes[16] != 0) {
            return;
        }
    offer:
        if (event_item_counters_table[enum_encode<s32>(command)] < count) {
            return;
        }
        index = actor_find_overlap_excluding_target_type3(position->vx, position->vy,
                                                          position->vz, 1400, 1700);
        if (index == -1) {
            return;
        }
        if (actor_status.actors[index].group_index != 19) {
            return;
        }
        cur_evt_state.control.bytes[16]++;
        while (count-- != 0) {
            game_counter_decrement(command);
        }
        event_target_stream_execute(&actor_status.actors[index]);
        cur_evt_state.interaction_handled = TRUE;
        return;
    }
}

void func_8019f78c(Actor *actor, s32 world_x, s32 world_z, s32 speed, s32 range,
                   s32 animation, s32 phase_step)
{
    s32 reference_angle = -1;

    actor_bind_current(actor);
    actor->animation_id = enum_decode<AnimationClip>(animation);
    for (;;) {
        reference_angle = actor_turn_and_move_toward_point(world_x, world_z, speed, range,
                                                           reference_angle, 32, 32,
                                                           ACTOR_MOVE_SLIDE_KEEP_SPEED | ACTOR_MOVE_AVOID_LEDGE);
        if (reference_angle == -1) {
            break;
        }
        render_game_frame(NULL, NULL);
        actor->animation_phase = (actor->animation_phase + phase_step) & 4095;
    }
    actor_bind_current(NULL);
}

void func_8019f874(Actor *actor, s32 animation, s32 step)
{
    actor->animation_phase = step;
    actor->animation_id = enum_decode<AnimationClip>(animation);
    while (actor->animation_phase < 4095) {
        render_game_frame(NULL, NULL);
        actor->animation_phase += step;
    }
    actor->animation_phase = 4095;
    render_game_frame(NULL, NULL);
}

void func_8019f8fc(void)
{
    Actor *leader = &actor_status.actors[0];
    TargetGroup *group;
    TargetCandidate *first;
    TargetCandidate *second;
    TargetCandidate *third;

    leader->slot_state = ACTOR_SLOT_PERSISTENT;
    if (cur_evt_state.control.bytes[9] != 0) {
        leader->slot_state = ACTOR_SLOT_AREA_INACTIVE;
        group = &actor_status.target_groups[leader->group_index];
        first = group->targets[1].pointer;
        second = group->targets[2].pointer;
        third = group->targets[3].pointer;
        third->animation_id = enum_decode<AnimationClip>(3);
        second->animation_id = enum_decode<AnimationClip>(3);
        first->animation_id = enum_decode<AnimationClip>(3);
        leader->animation_id = enum_decode<AnimationClip>(3);
        group->collision_radius = 700;
        leader->collision_radius = 700;
        group->collision_height = 1800;
        leader->collision_height = 1800;
    }
    if (cur_evt_state.control.bytes[70] != 0) {
        leader->slot_state = ACTOR_SLOT_AREA_INACTIVE;
    }
}

void func_8019f9a0(MapObject *object)
{
    MapObject *slot;
    Actor *actor;
    s32 remaining;
    s32 woken;

    switch (object->tail.params.region_action.operand) {
    case 0:
        slot = &map_objects_slots.objects[object->tail.params.region_action.assigned_value];
        woken = 0;
        if (cur_evt_state.control.bytes[8] == 0) {
            cur_evt_state.control.bytes[8] = 1;
            slot->tail.params.fields.event_mask = 103;
            slot->action_timer = 0;
            event_spawn_effect_object(slot, enum_decode<ObjectId>(103))->tail.params.fields.event_mask = 0xff;
        }
        remaining = 2;
        actor = &actor_status.actors[180];
        do {
            remaining--;
            if (actor->lifecycle != ACTOR_LIFECYCLE_DISABLED && actor->target_type == ACTOR_TARGET_AMBUSH
                && actor->action_state.signed_state == 0) {
                actor->action_state.signed_state = 1;
                woken = 1;
            }
            actor++;
        } while (remaining != 0);
        if (woken) {
            map_objects_slots.objects[slot->tail.params.event_effect.linked_object_index].action_timer = 1;
        }
        break;
    case 1:
        if (cur_evt_state.control.bytes[9] != 0) {
            break;
        }
        actor = &actor_status.actors[0];
        func_8019f874(actor, 1, 128);
        func_8019f78c(actor, 121344, 4096, 32, 32, 2, 128);
        event_target_stream_execute(actor);
        cur_evt_state.control.bytes[9] = 1;
        cur_evt_state.control.bytes[84] = 1;
        func_8019f8fc();
        event_map_object_interact(NULL, 105);
        player_clear_motion();
        break;
    }
}

void func_8019fb60(MapObject *object, const MapObjectTemplate *object_template)
{
    switch (object_template->collision_kind) {
    case enum_decode<MapObjectOperation>(161):
        object->action = enum_decode<MapObjectOperation>(161);
        break;
    case enum_decode<MapObjectOperation>(162):
        object->asset_clip_selector = ANIMATION_CLIP_FIRST;
        object->action = enum_decode<MapObjectOperation>(162);
        break;
    case enum_decode<MapObjectOperation>(163):
        object->asset_clip_selector = ANIMATION_CLIP_FIRST;
        object->action = enum_decode<MapObjectOperation>(163);
        if ((cur_evt_state.control.bytes[1] & 8) != 0) {
            object->phase_q12 = 4095;
        }
        break;
    }
}

void func_8019fbe0(void)
{
    MapObject *object = map_objects_slots.current_collision_object;
    MapObject *gate;
    MapObject *lowered_gate;

    switch (object->action) {
    case enum_decode<MapObjectOperation>(161):
        switch (object->action_timer) {
        case 0:
            if (object->tail.params.fields.event_mask != 0xff) {
                return;
            }
            lowered_gate = &map_objects_slots.objects[object->tail.params.fields.unused_39];
            lowered_gate->tail.params.fields.event_mask = 0;
            lowered_gate->position.vx = object->position.vx;
            lowered_gate->position.vy = object->position.vy - 1680;
            lowered_gate->position.vz = object->position.vz;
            object->action_scratch.hinge.progress_ticks = 0;
            object->action_timer = 1;
            return;
        case 1:
            gate = &map_objects_slots.objects[object->tail.params.fields.unused_39];
            object->action_scratch.hinge.progress_ticks += 512;
            gate->position.vx = fixed_lerp_q12(0, 0, object->action_scratch.hinge.progress_ticks)
                                + object->position.vx;
            gate->position.vy = fixed_lerp_q12(-1680, -1280,
                                               object->action_scratch.hinge.progress_ticks)
                                + object->position.vy;
            gate->position.vz = fixed_lerp_q12(0, 0, object->action_scratch.hinge.progress_ticks)
                                + object->position.vz;
            if (object->action_scratch.hinge.progress_ticks < 4096) {
                return;
            }
            object->action_timer = 99;
            map_object_apply_marker_signal(object->tail.params.fields.linked_object.bytes.low);
            map_object_play_spatial_sound(gate, 65);
            return;
        default:
            return;
        }
        break;
    case enum_decode<MapObjectOperation>(162):
        switch (object->action_timer) {
        case 0:
            if (object->tail.params.fields.event_mask != 0xff) {
                return;
            }
            if ((cur_evt_state.control.bytes[1] & object->tail.params.fields.unused_39) == 0) {
                object->action_timer = 1;
                audio_play_sound(242, 90);
                return;
            }
            object->phase_q12 = 4095;
            object->action_timer = 99;
            cur_evt_state.control.bytes[1] |= object->tail.params.fields.unused_39;
            object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
            return;
        case 1:
            object->phase_q12 += 64;
            if (object->phase_q12 < 4095) {
                return;
            }
            object->phase_q12 = 4095;
            object->action_timer = 99;
            cur_evt_state.control.bytes[1] |= object->tail.params.fields.unused_39;
            object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
            return;
        case 99:
            if ((s32)(object->action_scratch.next_sound_frame - cdrom_ctl.state.frame_count) >= 0) {
                return;
            }
            object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
            audio_play_spatial_range(240, &object->position, 60, 11000, 15000, 0);
            return;
        default:
            return;
        }
    case enum_decode<MapObjectOperation>(163):
        switch (object->action_timer) {
        case 0:
            if ((cur_evt_state.control.bytes[1] & 7) != 7) {
                return;
            }
            object->action_timer = 1;
            return;
        case 1:
            object->phase_q12 += 4095;
            if (object->phase_q12 < 4095) {
                return;
            }
            object->phase_q12 = 4095;
            object->action_timer = 99;
            cur_evt_state.control.bytes[66] = 1;
            cur_evt_state.control.bytes[1] |= 8;
            map_object_apply_marker_signal(200);
            object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
            return;
        case 99:
            if ((s32)(object->action_scratch.next_sound_frame - cdrom_ctl.state.frame_count) >= 0) {
                return;
            }
            object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
            map_object_play_spatial_sound(object, 238);
            return;
        default:
            return;
        }
        break;
    default:
        return;
    }
}

void func_8019ffa0(Actor *actor, s32 mode)
{
    (void)actor;
    switch (mode) {
    case 0:
        event_map_object_interact(NULL, 111);
        break;
    case 1:
        event_map_object_interact(NULL, 88);
        break;
    case 2:
        event_map_object_interact(NULL, 69);
        break;
    case 3:
        event_map_object_interact(NULL, 94);
        break;
    }
}

void func_801a0038(void)
{
    func_8019f8fc();
    if (cur_evt_state.control.bytes[15] == 0) {
        cur_evt_state.control.fields.object_slots[0].object_index = 0;
        cur_evt_state.control.fields.object_slots[0].resource_id = 1;
        map_objects_slots.objects[0].tail.params.fields.event_mask = 114;
        map_objects_slots.objects[0].action_timer = 0;
        map_objects_slots.objects[0].action_scratch.trigger_latch = 0;
        event_spawn_effect_object(&map_objects_slots.objects[0], ITEM_MOON_KEY);
        cur_evt_state.control.bytes[15] = 1;
    }
}
