#include <kf/area/fdat11.h>
#include <kf/game/actor.h>
#include <kf/lib/audio.h>
#include <kf/game/callback.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/item.h>
#include <kf/game/map_cell_pattern.h>
#include <kf/game/map_object.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

static FdatSaveBytes saved_rotation;
static FdatSaveWords saved_position;

s32 func_8019f120(const VECTOR *position, const PlayerViewRotation *rotation);
void func_8019f2c0(void);
void func_8019f3e4(void);

void func_8019f118(void)
{
}

s32 func_8019f120(const VECTOR *position, const PlayerViewRotation *rotation)
{
    s32 index = map_object_find_interaction_target(0, position, 800, 1700,
                                                   rotation->angles[1], 512);
    s32 result = 0;

    if (index != -1) {
        index = enum_encode<s32>(map_objects_slots.objects[index].object_id);
        if (index == 190  ) {
            result = (cur_evt_state.control.bytes[1] >> 1) & 4;
        }
    }
    return result;
}

void func_8019f1ac(const VECTOR *position, const PlayerViewRotation *rotation)
{
    if (func_8019f120(position, rotation) != 4) {
        return;
    }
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
}

void func_8019f2c0(void)
{
    Actor *actor = &actor_status.actors[180];

    actor_status.actors[182].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor_status.actors[181].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor_status.actors[183].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor->slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor_status.target_groups[19].deactivation_range_cells = 10;
    actor_status.target_groups[18].deactivation_range_cells = 10;
    actor_status.target_groups[17].deactivation_range_cells = 10;
    actor_status.target_groups[16].deactivation_range_cells = 10;
    map_objects_slots.objects[280].object_id = OBJECT_NONE;

    switch (cur_evt_state.control.bytes[17]) {
    case 0:
        actor->slot_state = ACTOR_SLOT_PERSISTENT;
        actor_status.target_groups[16].deactivation_range_cells = 14;
        break;
    case 1:
        actor_status.actors[181].slot_state = ACTOR_SLOT_PERSISTENT;
        actor_status.target_groups[18].deactivation_range_cells = 14;
        break;
    case 2:
        actor_status.actors[183].slot_state = ACTOR_SLOT_PERSISTENT;
        actor_status.actors[182].slot_state = ACTOR_SLOT_PERSISTENT;
        actor_status.target_groups[17].deactivation_range_cells = 14;
        actor_status.target_groups[19].deactivation_range_cells = 14;
        break;
    default:
        break;
    }
    if (cur_evt_state.control.bytes[21] == 1) {
        actor_status.actors[184].slot_state = ACTOR_SLOT_AREA_INACTIVE;
        map_objects_slots.objects[280].object_id = enum_decode<ObjectId>(151);
    }
}

void func_8019f3e4(void)
{
    MapObject *object = &map_objects_slots.objects[295];

    object->layer_mask = MAP_LAYER_NONE;
    object->tail.params.fields.event_mask = 0;
    if (cur_evt_state.control.bytes[25] == 1) {
        object->layer_mask = MAP_LAYER_BOTH;
        object->tail.params.fields.event_mask = 0xff;
    }
}

void func_8019f424(void)
{
    if (cur_evt_state.control.bytes[12] == 1
        && enum_value(actor_status.actors[2].lifecycle) == cur_evt_state.control.bytes[12]
        && !angle_within_tolerance(
               cur_avatar_status.camera_rotation.angles[1],
               vector_xz_to_angle(
                   actor_status.actors[2].position.vx - cur_avatar_status.camera_position.vx,
                   actor_status.actors[2].position.vz - cur_avatar_status.camera_position.vz),
               600)) {
        actor_status.actors[2].lifecycle = ACTOR_LIFECYCLE_DISABLED;
        actor_status.actors[2].slot_state = ACTOR_SLOT_AREA_INACTIVE;
        actor_status.actors[1].lifecycle = ACTOR_LIFECYCLE_DORMANT;
        actor_status.actors[1].slot_state = ACTOR_SLOT_RESPAWNING;
    }
}

void func_8019f4d4(const VECTOR *position, const PlayerViewRotation *rotation,
                   ObjectId command)
{
    s32 index;
    Actor *actor;

    switch (command) {
    case enum_decode<ObjectId>(95):
        index = actor_find_overlap_excluding_target_type3(position->vx, position->vy, position->vz,
                                                          1400, 1700);
        if (index == -1) {
            break;
        }
        actor = &actor_status.actors[index];
        if (actor->group_index != 22) {
            break;
        }
        if (cur_evt_state.control.bytes[20] != 1) {
            break;
        }
        game_counter_decrement(enum_decode<ObjectId>(95));
        cur_evt_state.control.bytes[20] = 2;
        event_target_stream_execute(actor);
        cur_evt_state.interaction_handled = TRUE;
        break;
    case ITEM_EMPTY_CONTAINER:
        if (func_8019f120(position, rotation) != 4) {
            break;
        }
        if (!game_counter_increment(ITEM_MIXED_RESTORE)) {
            notify_enqueue(NOTIFICATION_REFILL_REFUSED);
            game_counter_decrement(ITEM_EMPTY_CONTAINER);
        }
        cur_evt_state.interaction_handled = TRUE;
        break;
    }
}

void func_8019f5e4(Actor *actor, s32 mode)
{
    switch (mode) {
    case 0:
        cur_evt_state.control.bytes[12] = 1;
        cur_evt_state.control.bytes[83] = 1;
        actor->slot_state = ACTOR_SLOT_AREA_INACTIVE;
        actor_status.actors[1].slot_state = ACTOR_SLOT_PERSISTENT;
        break;
    case 1:
        event_map_object_interact(NULL, 54);
        cur_evt_state.control.bytes[17] = 2;
        func_8019f2c0();
        break;
    case 2:
        cur_evt_state.control.bytes[19] = cur_avatar_status.level;
        break;
    case 3:
        if (cur_evt_state.control.bytes[19] < cur_avatar_status.level) {
            cur_evt_state.control.bytes[78] = 1;
        }
        break;
    case 4:
        event_map_object_interact(NULL, 89);
        break;
    case 5:
        cur_evt_state.control.bytes[21] = 1;
        func_8019f2c0();
        break;
    case 6:
        cur_evt_state.control.bytes[25] = 1;
        func_8019f3e4();
        break;
    }
}

void func_8019f70c(Actor *actor)
{
}

void func_8019f714(MapObject *object)
{
    MapObject *first;

    if (object->tail.params.fields.linked_object.bytes.high != 0) {
        return;
    }
    first = &map_objects_slots.objects[0];
    if (map_objects_slots.objects[1].object_id == OBJECT_NONE
        && event_item_counters_table[enum_encode<s32>(ITEM_FALL_SURVIVAL_CONSUMABLE)] == 0
        && actor_status.actors[0].slot_state == ACTOR_SLOT_PERSISTENT
        && actor_status.actors[0].lifecycle != ACTOR_LIFECYCLE_DISABLED
        && cur_evt_state.control.bytes[28] == 0) {
        first->object_id = ITEM_FALL_SURVIVAL_CONSUMABLE;
        first->layer_mask = MAP_LAYER_FIRST;
        first->tail.params.fields.event_mask = 0xff;
        *(FdatSaveWords *)&first->position = saved_position;
        *(FdatSaveBytes *)&first->rotation = saved_rotation;
    } else {
        first->layer_mask = MAP_LAYER_NONE;
        first->tail.params.fields.event_mask = 0;
    }
}

void func_8019f824(void)
{
    if (event_item_counters_table[enum_encode<s32>(ITEM_ELFS_KEY)] != 0) {
        cur_evt_state.control.bytes[77] = 1;
    }
    if (event_item_counters_table[68] != 0) {
        cur_evt_state.control.bytes[79] = 1;
    }
    if (_svm_vab_pg[0x27] != 0) {
        cur_evt_state.control.bytes[82] = 1;
    }
}

void func_8019f880(void)
{
    Actor *first = &actor_status.actors[0];

    saved_position = *(const FdatSaveWords *)&map_objects_slots.objects[0].position;
    saved_rotation = *(const FdatSaveBytes *)&map_objects_slots.objects[0].rotation;
    actor_status.actors[0].lifecycle = ACTOR_LIFECYCLE_DORMANT;
    if (cur_evt_state.control.bytes[11] == 0) {
        first->slot_state = ACTOR_SLOT_AREA_INACTIVE;
        if (cur_evt_state.control.bytes[12] == 0) {
            actor_status.actors[1].slot_state = ACTOR_SLOT_AREA_INACTIVE;
            actor_status.actors[2].slot_state = ACTOR_SLOT_PERSISTENT;
        } else {
            actor_status.actors[1].slot_state = ACTOR_SLOT_PERSISTENT;
            actor_status.actors[2].slot_state = ACTOR_SLOT_AREA_INACTIVE;
        }
    } else {
        first->slot_state = ACTOR_SLOT_PERSISTENT;
        map_cell_copy_rotated_fields(MAP_LAYER_FIRST, 78, 0, 76, 38, 2, 2, 0,
                                 MAP_CELL_COPY_OBJECT_INDEX | MAP_CELL_COPY_ROTATED_ORIENTATION
                                     | MAP_CELL_COPY_COLLISION_SHAPE);
        actor_status.actors[1].slot_state = ACTOR_SLOT_PERSISTENT;
        actor_status.actors[2].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    }
    func_8019f2c0();
    if (cur_evt_state.control.bytes[1] & 8) {
        map_object_apply_marker_signal(200  );
    }
    func_8019f3e4();
    cur_evt_state.control.bytes[72] = 1;
    if (event_item_counters_table[enum_encode<s32>(ITEM_ELFS_KEY)] != 0) {
        cur_evt_state.control.bytes[77] = 1;
    }
    if (event_item_counters_table[68] != 0) {
        cur_evt_state.control.bytes[79] = 1;
    }
    if (_svm_vab_pg[0x27] != 0) {
        cur_evt_state.control.bytes[82] = 1;
    }
}

s32 func_8019fa34(TargetCandidate *target, s32 player_distance)
{
    return 1;
}

void func_8019fa3c(void)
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

void func_8019fd34(MapObject *object, const MapObjectTemplate *object_template)
{
    if (object_template->collision_kind == MAP_OBJECT_OP_EVENT_BIT_ACTIVATED) {
        object->asset_clip_selector = ANIMATION_CLIP_FIRST;
        object->action = MAP_OBJECT_OP_EVENT_BIT_ACTIVATED;
    }
}

void func_8019fd54(void)
{
    MapObject *object = map_objects_slots.current_collision_object;

    if (object->action != MAP_OBJECT_OP_EVENT_BIT_ACTIVATED) {
        return;
    }
    switch (object->action_timer) {
    case 0:
        if (!(cur_evt_state.control.bytes[1] & EVENT_POST_DEATH_RELOAD_ENABLED)) {
            break;
        }
        object->phase_q12 = 0xfff;
        object->action_timer = 1;
        object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
        break;
    case 1:
        if ((s32)(object->action_scratch.next_sound_frame - cdrom_ctl.state.frame_count) >= 0) {
            break;
        }
        object->action_scratch.next_sound_frame = cdrom_ctl.state.frame_count + 30;
        map_object_play_spatial_sound(object, 238);
        break;
    }
}
