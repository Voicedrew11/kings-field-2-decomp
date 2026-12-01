#ifndef GAME_CALLBACK_H
#define GAME_CALLBACK_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>

/* The initialized table has 32 function-pointer rows; the BSS table's extent remains open. */
typedef void (*Callback)();

enum {
    RESOURCE_SLOT_MAP_REGION = 0,
    RESOURCE_SLOT_TMD = 1,
    RESOURCE_SLOT_TIM = 2,
    RESOURCE_SLOT_VAB = 3,
    RESOURCE_SLOT_SEQUENCE = 4,
    RESOURCE_SLOT_COUNT = 5
};

typedef struct ResourceTransitionOffset {
    s8 x;
    s8 z;
    s8 y;
} ResourceTransitionOffset;
typedef char resource_transition_offset_size[
    sizeof(ResourceTransitionOffset) == 3 ? 1 : -1];

/* resource_advance_transition steps; each CD completion callback advances the phase and PENDING_IO waits for the queued read. */
KF_ENUM_BEGIN(ResourceTransitionPhase, s16)
    RESOURCE_TRANSITION_BEGIN_MAP = 0,
    RESOURCE_TRANSITION_LOAD_MAP_CELLS = 1,
    RESOURCE_TRANSITION_QUEUE_MAP_ACTORS = 2,
    RESOURCE_TRANSITION_LOAD_MAP_ACTORS = 3,
    RESOURCE_TRANSITION_QUEUE_TIM = 4,
    RESOURCE_TRANSITION_FADE_AUDIO = 5,
    RESOURCE_TRANSITION_FINISH_AUDIO = 6,
    RESOURCE_TRANSITION_PENDING_IO = 0xf0
KF_ENUM_END(ResourceTransitionPhase)

/* Startup clears this 0x1c-byte runtime state. Its active table pointer is
 * replaced by both an initialized table and a BSS table. */
typedef struct ResourceState {
    BoolS16 transition_active;
    ResourceTransitionPhase transition_phase;
    u8 active_resource_ids[RESOURCE_SLOT_COUNT];
    u8 current_map_region_id;
    Callback *active_table;
    u8 requested_resource_ids[RESOURCE_SLOT_COUNT];
    b8 world_shift_applied;
    b8 tmd_object_limit_active;
    ResourceTransitionOffset transition_offset;
    s16 sequence_fade_volume;
} ResourceState;

typedef char resource_state_size[sizeof(ResourceState) == 0x1c ? 1 : -1];
typedef char resource_state_table_offset[offsetof(ResourceState, active_table) == 0xc ? 1 : -1];
typedef char resource_state_active_resource_ids_offset[offsetof(ResourceState, active_resource_ids) == 0x04 ? 1 : -1];
typedef char resource_state_current_map_region_id_offset[offsetof(ResourceState, current_map_region_id) == 0x09 ? 1 : -1];
typedef char resource_state_requested_resource_ids_offset[offsetof(ResourceState, requested_resource_ids) == 0x10 ? 1 : -1];
typedef char resource_state_world_shift_applied_offset[offsetof(ResourceState, world_shift_applied) == 0x15 ? 1 : -1];
typedef char resource_state_tmd_object_limit_active_offset[offsetof(ResourceState, tmd_object_limit_active) == 0x16 ? 1 : -1];
typedef char resource_state_transition_offset_offset[offsetof(ResourceState, transition_offset) == 0x17 ? 1 : -1];
typedef char resource_state_sequence_fade_volume_offset[offsetof(ResourceState, sequence_fade_volume) == 0x1a ? 1 : -1];

extern ResourceState asset_status;
extern Callback callback_default_table[32];

void callback_invoke_slot_04_zero(void);
void resource_noop_callback();
/* CD request completion callbacks; the finished request is unused. */
struct CdRequest;
void resource_transition_set_load_map_cells(struct CdRequest *request);
void resource_transition_set_queue_map_actors(struct CdRequest *request);
void resource_transition_set_load_map_actors(struct CdRequest *request);
void resource_transition_set_queue_tim(struct CdRequest *request);
void resource_transition_set_finish_audio(struct CdRequest *request);

#endif
