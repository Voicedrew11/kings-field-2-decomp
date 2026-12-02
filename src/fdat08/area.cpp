#include <kf/game/actor.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/lib/null.h>
#include <kf/game/map_object.h>

enum {
    AREA_STAGE_START = 0,
    AREA_STAGE_GROUP_12_SEEN = 1,
    AREA_STAGE_GROUPS_SWAPPED = 2,
};

enum {
    AREA_STREAM_SWAP_GROUPS = 0,
    AREA_STREAM_ARM_AMBUSH = 1,
};

void func_8019f0fc(void)
{
    map_objects_slots.objects[284].tail.params.fields.event_mask = 254;
}

void func_8019f110(void)
{
    if (cur_evt_state.control.fields.script_control_before_fall[25] >= 4) {
        u8 group_index = actor_status.actors[184].group_index;

        actor_status.actors[184].health =
            actor_status.target_groups[group_index].health_or_vertex.initial_health;
    }
}

void func_8019f164(void)
{
    actor_status.actors[0].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor_status.actors[2].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor_status.actors[4].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    actor_status.actors[1].slot_state = ACTOR_SLOT_PERSISTENT;
    actor_status.actors[3].slot_state = ACTOR_SLOT_PERSISTENT;
    actor_status.actors[5].slot_state = ACTOR_SLOT_PERSISTENT;
}

void func_8019f1a4(void)
{
    Actor *actor = &actor_status.actors[10];
    s32 remaining = 4;

    do {
        actor->slot_state = ACTOR_SLOT_AREA_INACTIVE;
        actor++;
        remaining--;
    } while (remaining != 0);
}

void func_8019f1cc(void)
{
}

void func_8019f1d4(void)
{
    Actor *actor = &actor_status.actors[180];
    MapObject *object = &map_objects_slots.objects[280];
    s32 remaining = 4;

    do {
        remaining--;
        if (actor->target_type == ACTOR_TARGET_AMBUSH &&
            actor->action_state.signed_state == ACTOR_AMBUSH_STATE_WAIT_FOR_PLAYER) {
            actor->action_state.signed_state = ACTOR_AMBUSH_STATE_EMERGE;
            if (object->action_timer == 0) {
                object->action_timer = 1;
            }
        }
        actor++;
        object++;
    } while (remaining != 0);
}

void event_stream_callback(Actor *actor, s32 mode)
{
    switch (mode) {
    case AREA_STREAM_SWAP_GROUPS:
        cur_evt_state.control.fields.script_control_tail[7] = 1;
        cur_evt_state.control.fields.script_control_before_fall[8] = AREA_STAGE_GROUPS_SWAPPED;
        func_8019f164();
        event_map_object_interact(NULL, 100);
        break;
    case AREA_STREAM_ARM_AMBUSH:
        func_8019f1d4();
        cur_evt_state.control.fields.script_control_after_fall[3] = 1;
        break;
    }
}

void func_8019f2b4(Actor *actor)
{
    if (actor->group_index == 12 &&
        cur_evt_state.control.fields.script_control_before_fall[8] == AREA_STAGE_START) {
        cur_evt_state.control.fields.script_control_tail[10] = 1;
        cur_evt_state.control.fields.script_control_before_fall[8]++;
        func_8019f1a4();
    }
    if (actor->group_index == 24) {
        func_8019f0fc();
    }
    if (actor->group_index == 30) {
        if (cur_evt_state.control.fields.script_control_before_fall[25] < 4) {
            cur_evt_state.control.fields.script_control_before_fall[25]++;
            func_8019f110();
        }
    }
}

void magic_recipient_callback(Actor *actor, s32 amount)
{
    if (cur_evt_state.control.fields.script_control_before_fall[25] < 4) {
        if (actor - actor_status.actors == 184) {
            actor->health += amount;
        }
    }
}

void map_object_region_callback(MapObject *object)
{

    if (object->tail.params.fields.linked_object.bytes.high == 0
        && cur_evt_state.control.fields.script_control_after_fall[3] == 1) {
        func_8019f1d4();
    }
}

void func_8019f428(void)
{
    if (event_item_counters_table[88] != 0) {
        cur_evt_state.control.fields.script_control_tail[4] = 1;
    }
    if (event_item_counters_table[111] != 0) {
        cur_evt_state.control.fields.script_control_tail[11] = 1;
    }
}

void func_8019f468(void)
{
    actor_status.actors[0].lifecycle = ACTOR_LIFECYCLE_DORMANT;
    actor_status.actors[2].lifecycle = ACTOR_LIFECYCLE_DORMANT;
    actor_status.actors[4].lifecycle = ACTOR_LIFECYCLE_DORMANT;
    actor_status.actors[1].lifecycle = ACTOR_LIFECYCLE_DORMANT;
    actor_status.actors[3].lifecycle = ACTOR_LIFECYCLE_DORMANT;
    actor_status.actors[5].lifecycle = ACTOR_LIFECYCLE_DORMANT;

    {
        u8 stage = cur_evt_state.control.fields.script_control_before_fall[8];

        switch (stage) {
        case AREA_STAGE_GROUPS_SWAPPED:
            func_8019f164();
            func_8019f1a4();
            break;
        case AREA_STAGE_GROUP_12_SEEN:
            func_8019f1a4();

        default:
            actor_status.actors[0].slot_state = ACTOR_SLOT_PERSISTENT;
            actor_status.actors[2].slot_state = ACTOR_SLOT_PERSISTENT;
            actor_status.actors[4].slot_state = ACTOR_SLOT_PERSISTENT;
            actor_status.actors[1].slot_state = ACTOR_SLOT_AREA_INACTIVE;
            actor_status.actors[3].slot_state = ACTOR_SLOT_AREA_INACTIVE;
            actor_status.actors[5].slot_state = ACTOR_SLOT_AREA_INACTIVE;
            break;
        }
    }

    if (cur_evt_state.control.fields.script_control_before_fall[16] == 1) {
        actor_status.actors[185].slot_state = ACTOR_SLOT_AREA_INACTIVE;
    }
    if (event_item_counters_table[88] != 0) {
        cur_evt_state.control.fields.script_control_tail[4] = 1;
    }
    if (event_item_counters_table[111] != 0) {
        cur_evt_state.control.fields.script_control_tail[11] = 1;
    }
    func_8019f110();
}
