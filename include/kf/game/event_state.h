#ifndef GAME_EVENT_STATE_H
#define GAME_EVENT_STATE_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/item.h>
#include <kf/game/memory.h>
#include <psyq/sdk.h>

struct PlayerViewRotation;

enum {
    EVENT_SAVED_SLOT_COUNT = 10,
    EVENT_SAVED_OFFSET_NONE = 0xffff,
    EVENT_CONTROL_OBJECT_NONE = 0xffff
};

enum {
    EVENT_POST_DEATH_RELOAD_ENABLED = 0x08
};

/* The startup clear and the event initializer bound one BSS object. The
 * control bytes are still mostly unclassified; the arena and saved offset
 * table are used together by the save/restore routines. */
typedef struct EventControlObjectSlot {
    u16 object_index;
    u8 resource_id;
} EventControlObjectSlot;
typedef char event_control_object_slot_size[
        sizeof(EventControlObjectSlot) == 4 ? 1 : -1];
typedef char event_control_object_slot_resource_offset[
        offsetof(EventControlObjectSlot, resource_id) == 2 ? 1 : -1];

typedef struct EventControlFields {
    u8 highest_requested_map_region_id;
    u8 post_death_reload_flags;
    u8 script_control_before_fall[0x1a];
    u8 fall_survival_consumable_decreased;
    u8 script_control_after_fall[0x0b];
    EventControlObjectSlot object_slots[3];
    u8 script_control_after_slots[0x0b];
    u8 stream_actor_definition_id;
} EventControlFields;
typedef char event_control_fields_size[
        sizeof(EventControlFields) == 0x40 ? 1 : -1];
typedef char event_control_post_death_reload_offset[
        offsetof(EventControlFields, post_death_reload_flags) == 1 ? 1 : -1];
typedef char event_control_object_slots_offset[
        offsetof(EventControlFields, object_slots) == 0x28 ? 1 : -1];
typedef char event_control_fall_survival_consumable_decreased_offset[
        offsetof(EventControlFields, fall_survival_consumable_decreased) == 0x1c ? 1 : -1];
typedef char event_control_last_slot_resource_offset[
        offsetof(EventControlFields, object_slots[2].resource_id) == 0x32 ? 1 : -1];
typedef char event_control_stream_actor_definition_offset[
        offsetof(EventControlFields, stream_actor_definition_id) == 0x3f ? 1 : -1];

typedef union EventControl {
    u32 clear_words[0x40];
    u8 bytes[0x100];
    EventControlFields fields;
} EventControl;

typedef union EventArena {
    u32 clear_words[0xe00];
    MemoryBlock first_block;
    u8 bytes[0x3800];
} EventArena;

typedef struct EventState {
    BoolU32 interaction_handled;
    EventControl control;
    EventArena arena;
    u16 saved_offsets[EVENT_SAVED_SLOT_COUNT];
} EventState;

typedef char event_state_size[sizeof(EventState) == 0x3918 ? 1 : -1];
typedef char event_state_control_offset[
        offsetof(EventState, control) == 0x04 ? 1 : -1];
typedef char event_state_arena_offset[
        offsetof(EventState, arena) == 0x104 ? 1 : -1];
typedef char event_state_saved_offsets_offset[
        offsetof(EventState, saved_offsets) == 0x3904 ? 1 : -1];

extern EventState cur_evt_state;

void event_scene_command_dispatch(const VECTOR *position,
                                  const struct PlayerViewRotation *rotation,
                                  KF_ENUM_PARAM(ObjectId, s32) command);
void event_world_dispatch_interaction(const VECTOR *position,
                                      const struct PlayerViewRotation *rotation);
void event_state_initialize(void);
void event_saved_offsets_decode(u8 **pointers);
void event_arena_owner_pointers_add_delta(s32 delta);
void event_saved_offsets_encode(u8 **pointers);
void event_arena_owner_pointers_subtract_delta(s32 delta);
void event_world_state_save_slot(s32 save_slot);
void event_world_state_restore_slot(s32 save_slot);

#endif
