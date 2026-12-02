#ifndef GAME_EFFECT_H
#define GAME_EFFECT_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/lib/math.h>
#include <kf/game/audio.h>
#include <kf/game/render_types.h>
#include <kf/game/collision_flags.h>
#include <kf/game/magic.h>
#include <kf/game/pool.h>
#include <psyq/sdk.h>

struct PoolRecord;

enum {
    EFFECT_CAPACITY = 128,
    MAGIC_RECORD_COUNT = 64
};

enum class EffectType:u8 {
EFFECT_TYPE_NONE = 0,
EFFECT_TARGET_PLAYER = 1,
EFFECT_TARGET_ACTORS = 2,
EFFECT_TARGET_ACTORS_AND_PLAYER = 3,
EFFECT_TARGET_SHAPES_ONLY = 4,
EFFECT_TARGET_MASK = 7,
EFFECT_USE_PLAYER_MAGIC = 0x10,
EFFECT_SOURCE_HAZARD = 0x20,
EFFECT_SOURCE_MASK = 0x30,
EFFECT_SLOT_FREE = 0xff
    }; using enum EffectType;
    constexpr EffectType operator|(EffectType lhs, EffectType rhs)
    { return static_cast<EffectType>(static_cast<u8>(lhs) | static_cast<u8>(rhs)); }
        constexpr EffectType operator&(EffectType lhs, EffectType rhs)
    { return static_cast<EffectType>(static_cast<u8>(lhs) & static_cast<u8>(rhs)); }
        constexpr EffectType operator^(EffectType lhs, EffectType rhs)
    { return static_cast<EffectType>(static_cast<u8>(lhs) ^ static_cast<u8>(rhs)); }
        constexpr EffectType operator~(EffectType value)
    { return static_cast<EffectType>(~static_cast<u8>(value)); }
        inline EffectType &operator|=(EffectType &lhs, EffectType rhs) { return lhs = lhs | rhs; }
        inline EffectType &operator&=(EffectType &lhs, EffectType rhs) { return lhs = lhs & rhs; }
        inline EffectType &operator^=(EffectType &lhs, EffectType rhs) { return lhs = lhs ^ rhs; }

    enum class EffectRenderId:u8 {
    EFFECT_MODEL_HOLDING_TRAIL = 0,
EFFECT_MODEL_PROJECTILE = 8,
EFFECT_MODEL_EXPANDING_RING = 9,
EFFECT_MODEL_FLAT_SHOT = 10,
EFFECT_MODEL_RADIAL_BURST = 11,
EFFECT_MODEL_LOWER_BOUND_RIPPLE = 12,
EFFECT_MODEL_IMPACT_ORB = 13,
EFFECT_MODEL_PARTICLE = 14,
EFFECT_MODEL_DROP_THEN_SHRINK = 15,
EFFECT_MODEL_COLUMN = 16,
EFFECT_MODEL_STEPPED_BURST = 17,
EFFECT_MODEL_IMPACT_BURST = 19,
EFFECT_MODEL_RING_WAVE_SPREAD = 20,
EFFECT_MODEL_ACTOR_TURRET = 21,
EFFECT_MODEL_HOLDING_TRAIL_HOLD = 22,
EFFECT_MODEL_HOLDING_TRAIL_HEAD = 23,
EFFECT_MODEL_HOLDING_TRAIL_TAIL = 24,
EFFECT_MODEL_DEFENSE_BOOST = 25,
EFFECT_MODEL_ATTACK_BOOST = 26,
EFFECT_MODEL_ARROW = 28,
EFFECT_MODEL_BOLT = 29,
EFFECT_MODEL_GRAVITY_SHOT = 30,
EFFECT_MODEL_SPINNING_PROJECTILE = 31,
EFFECT_MODEL_BOUNCE_FADE = 32,
EFFECT_MODEL_PLAYER_HOMING = 33,
EFFECT_MODEL_AIMED_MISSILE = 34,
EFFECT_MODEL_HOLDING_TRAIL_SEGMENT = 35,
EFFECT_MODEL_RADIAL_HAZARD = 36,
EFFECT_MODEL_RADIAL_PULSE = 37,
EFFECT_MODEL_DROP_FROM_ABOVE = 38,
EFFECT_MODEL_SPINNING_LEVEL = 40,
EFFECT_MODEL_SPINNING_LEVEL_ALT = 41,
EFFECT_MODEL_ARROW_VARIANT = 42,
EFFECT_MODEL_BOLT_VARIANT = 43,
EFFECT_MODEL_SPRAY = 44,
EFFECT_MODEL_GROUND_GROWTH_SCATTER = 45,
EFFECT_MODEL_DROP_THEN_SHRINK_ALT = 46,
EFFECT_MODEL_PULSE_COLUMN_ALT = 47,
EFFECT_MODEL_STEPPED_BURST_ALT = 48,
EFFECT_MODEL_ACTOR_SEEK_GROWTH = 49,
EFFECT_MODEL_FALLING_DROP_BURST = 50
    }; using enum EffectRenderId;

    enum class EffectRenderFlags:u8 {
    EFFECT_RENDER_HIDDEN = 0,
EFFECT_RENDER_VISIBLE = 1,
EFFECT_RENDER_ALWAYS_VISIBLE = 2,
EFFECT_RENDER_VISIBILITY_MASK = 3,
EFFECT_RENDER_WORLD_TRANSFORM = 0,
EFFECT_RENDER_IDENTITY_TRANSFORM = 4,
EFFECT_RENDER_PITCH_TRANSFORM = 8,
EFFECT_RENDER_SCREEN_SPACE = 0x0c,
EFFECT_RENDER_TRANSFORM_MASK = 0x0c
    }; using enum EffectRenderFlags;
    constexpr EffectRenderFlags operator|(EffectRenderFlags lhs, EffectRenderFlags rhs)
    { return static_cast<EffectRenderFlags>(static_cast<u8>(lhs) | static_cast<u8>(rhs)); }
        constexpr EffectRenderFlags operator&(EffectRenderFlags lhs, EffectRenderFlags rhs)
    { return static_cast<EffectRenderFlags>(static_cast<u8>(lhs) & static_cast<u8>(rhs)); }
        constexpr EffectRenderFlags operator^(EffectRenderFlags lhs, EffectRenderFlags rhs)
    { return static_cast<EffectRenderFlags>(static_cast<u8>(lhs) ^ static_cast<u8>(rhs)); }
        constexpr EffectRenderFlags operator~(EffectRenderFlags value)
    { return static_cast<EffectRenderFlags>(~static_cast<u8>(value)); }
        inline EffectRenderFlags &operator|=(EffectRenderFlags &lhs, EffectRenderFlags rhs) { return lhs = lhs | rhs; }
        inline EffectRenderFlags &operator&=(EffectRenderFlags &lhs, EffectRenderFlags rhs) { return lhs = lhs & rhs; }
        inline EffectRenderFlags &operator^=(EffectRenderFlags &lhs, EffectRenderFlags rhs) { return lhs = lhs ^ rhs; }

    enum class EffectStage:u8 {
    EFFECT_STAGE_TRAVEL = 0,
EFFECT_STAGE_BOUNCED = 1,
EFFECT_STAGE_FADE = 2,
EFFECT_STAGE_SHRINK = 1,
EFFECT_STAGE_TRACK = 0,
EFFECT_STAGE_COLLAPSE = 1,
EFFECT_STAGE_CHARGE = 0,
EFFECT_STAGE_FLIGHT = 1,
EFFECT_STAGE_BURST = 2
    }; using enum EffectStage;

    enum class EffectMotionResult:s32 {
    EFFECT_MOTION_ARRIVED = -2,
EFFECT_MOTION_BLOCKED = -1,
EFFECT_MOTION_CLEAR = 0
    }; using enum EffectMotionResult;

    typedef union EffectScaleThreshold {
    s16 interpolation_start_y;
    s16 next_probe_phase;
} EffectScaleThreshold;

typedef char effect_scale_threshold_size[sizeof(EffectScaleThreshold) == 2 ? 1 : -1];

typedef struct EffectTrailRow {
    VECTOR position;
    SVECTOR rotation;
} EffectTrailRow;

typedef char effect_trail_row_size[sizeof(EffectTrailRow) == 24 ? 1 : -1];
typedef char effect_trail_rotation_offset[offsetof(EffectTrailRow, rotation) == 16 ? 1 : -1];

typedef struct EffectTrailState {
    EffectTrailRow *rows;
    u8 frame_index;
    u8 phase_counter;
    u8 actor_index;
} EffectTrailState;

typedef char effect_trail_state_size[sizeof(EffectTrailState) == 8 ? 1 : -1];
typedef char effect_trail_state_frame_offset[offsetof(EffectTrailState, frame_index) == 4 ? 1 : -1];
typedef char effect_trail_state_actor_offset[offsetof(EffectTrailState, actor_index) == 6 ? 1 : -1];

typedef struct EffectLowerBoundRipplePayload {
    s16 amplitude;
} EffectLowerBoundRipplePayload;

typedef char effect_lower_bound_ripple_payload_size[sizeof(EffectLowerBoundRipplePayload) == 2 ? 1 : -1];

typedef struct EffectBallisticState {
    s16 origin_y;
    s16 age;
} EffectBallisticState;

typedef char effect_ballistic_state_size[sizeof(EffectBallisticState) == 4 ? 1 : -1];
typedef char effect_ballistic_age_offset[offsetof(EffectBallisticState, age) == 2 ? 1 : -1];

typedef struct EffectAttachedReleaseAttachment {
    s16 actor_index;
    s16 vertex_index;
    u16 release_animation_phase;
} EffectAttachedReleaseAttachment;

typedef char effect_attached_release_attachment_size[sizeof(EffectAttachedReleaseAttachment) == 6 ? 1 : -1];
typedef char effect_attached_release_attachment_vertex_offset[offsetof(EffectAttachedReleaseAttachment, vertex_index) == 2 ? 1 : -1];
typedef char effect_attached_release_attachment_phase_offset[offsetof(EffectAttachedReleaseAttachment, release_animation_phase) == 4 ? 1 : -1];

typedef struct EffectLinkedColumnState {
    EnumStorage<EffectStage, s8> phase;
    s8 linked_effect_index;
    u16 age_q12;
} EffectLinkedColumnState;

typedef char effect_linked_column_state_size[sizeof(EffectLinkedColumnState) == 4 ? 1 : -1];
typedef char effect_linked_column_state_age_offset[offsetof(EffectLinkedColumnState, age_q12) == 2 ? 1 : -1];

typedef struct EffectVertexSwarmFanout {
    u8 initial_child_count;
    u8 actor_index;
    s16 children_remaining;
} EffectVertexSwarmFanout;

typedef char effect_vertex_swarm_fanout_size[sizeof(EffectVertexSwarmFanout) == 4 ? 1 : -1];
typedef char effect_vertex_swarm_fanout_remaining_offset[offsetof(EffectVertexSwarmFanout, children_remaining) == 2 ? 1 : -1];

typedef struct EffectFallingDropEmitterTarget {
    s16 actor_index;
} EffectFallingDropEmitterTarget;

typedef char effect_falling_drop_emitter_target_size[sizeof(EffectFallingDropEmitterTarget) == 2 ? 1 : -1];

typedef struct EffectDropThenShrinkCounter {
    u16 remaining;
} EffectDropThenShrinkCounter;

typedef char effect_drop_then_shrink_counter_size[sizeof(EffectDropThenShrinkCounter) == 2 ? 1 : -1];

typedef struct EffectExpandingRingScale {
    s16 max_scale;
    s16 scale_step;
    s16 radial_damage_parameter;
} EffectExpandingRingScale;

typedef char effect_expanding_ring_scale_size[sizeof(EffectExpandingRingScale) == 6 ? 1 : -1];
typedef char effect_expanding_ring_scale_step_offset[offsetof(EffectExpandingRingScale, scale_step) == 2 ? 1 : -1];
typedef char effect_expanding_ring_scale_damage_offset[offsetof(EffectExpandingRingScale, radial_damage_parameter) == 4 ? 1 : -1];

typedef struct EffectCollisionLatch {
    u8 impact_handled;
} EffectCollisionLatch;

typedef char effect_collision_latch_size[sizeof(EffectCollisionLatch) == 1 ? 1 : -1];

typedef struct EffectDelayedBurstCountdown {
    s8 ticks_remaining;
} EffectDelayedBurstCountdown;

typedef char effect_delayed_burst_countdown_size[sizeof(EffectDelayedBurstCountdown) == 1 ? 1 : -1];

typedef struct EffectBounceFadeStage {
    EffectStage collision_stage;
} EffectBounceFadeStage;

typedef char effect_bounce_fade_stage_size[sizeof(EffectBounceFadeStage) == 1 ? 1 : -1];

typedef struct EffectStagePayload {
    EnumStorage<EffectStage, s8> stage;
} EffectStagePayload;

typedef char effect_stage_payload_size[sizeof(EffectStagePayload) == 1 ? 1 : -1];

typedef struct EffectRingWaveBurstChildren {
    u8 children_remaining;
} EffectRingWaveBurstChildren;

typedef char effect_ring_wave_burst_children_size[sizeof(EffectRingWaveBurstChildren) == 1 ? 1 : -1];

typedef struct EffectScaleStepArgument {
    s16 scale_step;
} EffectScaleStepArgument;

typedef char effect_scale_step_argument_size[sizeof(EffectScaleStepArgument) == 2 ? 1 : -1];

typedef struct EffectTrailChildLink {
    u8 parent_index;
    u8 lag_index;
} EffectTrailChildLink;

typedef char effect_trail_child_link_size[sizeof(EffectTrailChildLink) == 2 ? 1 : -1];
typedef char effect_trail_child_lag_offset[offsetof(EffectTrailChildLink, lag_index) == 1 ? 1 : -1];

typedef struct EffectRingWaveState {
    u8 parent_index;
    u16 vertical_step;
} EffectRingWaveState;

typedef char effect_ring_wave_state_size[sizeof(EffectRingWaveState) == 4 ? 1 : -1];
typedef char effect_ring_wave_state_vertical_step_offset[offsetof(EffectRingWaveState, vertical_step) == 2 ? 1 : -1];

enum {
    EFFECT_TARGET_ACTOR_PLAYER = 0xfe,
    EFFECT_TARGET_ACTOR_NONE = 0xff
};

typedef struct EffectHomingTarget {
    u8 actor_index;
} EffectHomingTarget;

typedef char effect_homing_target_size[sizeof(EffectHomingTarget) == 1 ? 1 : -1];

typedef struct EffectRecordFollowerTarget {
    u8 effect_index;
} EffectRecordFollowerTarget;

typedef char effect_record_follower_target_size[sizeof(EffectRecordFollowerTarget) == 1 ? 1 : -1];

typedef struct EffectDropFromAboveState {
    u8 unused_40[4];
    s32 origin_y;
} EffectDropFromAboveState;

typedef char effect_drop_from_above_state_size[sizeof(EffectDropFromAboveState) == 8 ? 1 : -1];
typedef char effect_drop_from_above_state_origin_y_offset[offsetof(EffectDropFromAboveState, origin_y) == 4 ? 1 : -1];

typedef struct EffectParticleMotion {
    u16 scale_step;
    u16 vertical_step;
} EffectParticleMotion;

typedef char effect_particle_motion_size[sizeof(EffectParticleMotion) == 4 ? 1 : -1];
typedef char effect_particle_motion_vertical_step_offset[offsetof(EffectParticleMotion, vertical_step) == 2 ? 1 : -1];

typedef struct EffectActorTurretTargeting {
    u8 actor_index;
    u8 emissions_remaining;
} EffectActorTurretTargeting;

typedef char effect_actor_turret_targeting_size[sizeof(EffectActorTurretTargeting) == 2 ? 1 : -1];

typedef struct EffectVertexSwarmParticleAttachment {
    u8 parent_index;
    u8 actor_index;
    s16 vertex_index;
} EffectVertexSwarmParticleAttachment;

typedef char effect_vertex_swarm_particle_attachment_size[sizeof(EffectVertexSwarmParticleAttachment) == 4 ? 1 : -1];
typedef char effect_vertex_swarm_particle_attachment_vertex_offset[offsetof(EffectVertexSwarmParticleAttachment, vertex_index) == 2 ? 1 : -1];

typedef struct EffectRelaySeekerAim {
    s16 max_length;
    s16 scale;
    s16 turn_step;
    s16 close_scale;
} EffectRelaySeekerAim;

typedef char effect_relay_seeker_aim_size[sizeof(EffectRelaySeekerAim) == 8 ? 1 : -1];
typedef char effect_relay_seeker_aim_close_scale_offset[offsetof(EffectRelaySeekerAim, close_scale) == 6 ? 1 : -1];

typedef union EffectKindPayload {
    u8 raw[8];
    EffectTrailState trail;
    EffectLowerBoundRipplePayload lower_bound_ripple;
    EffectBallisticState ballistic;
    EffectAttachedReleaseAttachment attached_release;
    EffectLinkedColumnState linked_column;
    EffectVertexSwarmFanout vertex_swarm;
    EffectFallingDropEmitterTarget falling_drop_emitter;
    EffectDropThenShrinkCounter drop_then_shrink;
    EffectExpandingRingScale expanding_ring;
    EffectCollisionLatch collision_latch;
    EffectDelayedBurstCountdown delayed_burst;
    EffectBounceFadeStage bounce_fade;
    EffectStagePayload radial_hazard;
    EffectStagePayload charged_burst;
    EffectRingWaveBurstChildren ring_wave_burst;
    EffectScaleStepArgument scale_step_argument;
    EffectTrailChildLink trail_child;
    EffectRingWaveState ring_wave;
    EffectHomingTarget homing;
    EffectRecordFollowerTarget record_follower;
    EffectDropFromAboveState drop_from_above;
    EffectParticleMotion particle;
    EffectActorTurretTargeting actor_turret;
    EffectVertexSwarmParticleAttachment vertex_swarm_particle;
    EffectRelaySeekerAim relay_seeker;
} EffectKindPayload;

typedef char effect_kind_payload_size[sizeof(EffectKindPayload) == 8 ? 1 : -1];

typedef struct EffectCacheTail {
    struct PoolRecord *animation_cache;
    EffectKindPayload payload;
} EffectCacheTail;

typedef char effect_cache_tail_size[sizeof(EffectCacheTail) == 12 ? 1 : -1];
typedef char effect_cache_payload_offset[offsetof(EffectCacheTail, payload) == 4 ? 1 : -1];

typedef struct EffectRecord {
    EffectType type;
    EffectKind kind;
    EffectRenderId base_render_id;
    EffectRenderId render_id;
    AnimationClip animation_clip;
    u8 zeroed_on_construct;
    u8 damage_multiplier_tenths;
    u8 phase;
    EffectRenderFlags render_flags;
    RenderQueueMode render_queue_mode;
    MapLayerMask map_layer_mask;
    u8 cooldown;
    LightingIndex lighting_override_index;
    b8 midpoint_collision_enabled;
    s16 updates_remaining;
    s16 lighting_blend_q12;
    u16 animation_phase_q12;
    VECTOR position;
    SVECTOR rotation;
    s16 scale_x;
    s16 scale_y;
    s16 scale_z;
    EffectScaleThreshold scale_threshold;
    SVECTOR direction;
    EffectCacheTail cache_tail;
} EffectRecord;

typedef char effect_record_size[sizeof(EffectRecord) == 72 ? 1 : -1];
typedef char effect_damage_multiplier_offset[offsetof(EffectRecord, damage_multiplier_tenths) == 0x06 ? 1 : -1];
typedef char effect_render_flags_offset[offsetof(EffectRecord, render_flags) == 0x08 ? 1 : -1];
typedef char effect_map_layer_mask_offset[offsetof(EffectRecord, map_layer_mask) == 0x0a ? 1 : -1];
typedef char effect_render_queue_mode_offset[offsetof(EffectRecord, render_queue_mode) == 0x09 ? 1 : -1];
typedef char effect_lighting_override_offset[offsetof(EffectRecord, lighting_override_index) == 0x0c ? 1 : -1];
typedef char effect_midpoint_collision_offset[offsetof(EffectRecord, midpoint_collision_enabled) == 0x0d ? 1 : -1];
typedef char effect_lighting_blend_offset[offsetof(EffectRecord, lighting_blend_q12) == 0x10 ? 1 : -1];
typedef char effect_animation_phase_offset[offsetof(EffectRecord, animation_phase_q12) == 0x12 ? 1 : -1];
typedef char effect_position_offset[offsetof(EffectRecord, position) == 0x14 ? 1 : -1];
typedef char effect_scale_offset[offsetof(EffectRecord, scale_x) == 0x2c ? 1 : -1];
typedef char effect_scale_threshold_offset[offsetof(EffectRecord, scale_threshold) == 0x32 ? 1 : -1];
typedef char effect_direction_offset[offsetof(EffectRecord, direction) == 0x34 ? 1 : -1];
typedef char effect_cache_tail_offset[offsetof(EffectRecord, cache_tail) == 0x3c ? 1 : -1];

typedef char effect_trail_payload_offset[offsetof(EffectRecord, cache_tail.payload.trail) == 0x40 ? 1 : -1];

typedef struct MagicRecord {
    u8 menu_available;
    u8 charge_rate;
    u8 unused_02[2];
    u8 player_status_flags;
    u16 damage_components[8];
    u16 mp_cost;
    u8 unused_18[2];
} MagicRecord;

typedef char magic_record_size[sizeof(MagicRecord) == 26 ? 1 : -1];
typedef char magic_record_charge_rate_offset[offsetof(MagicRecord, charge_rate) == 1 ? 1 : -1];
typedef char magic_record_damage_components_offset[offsetof(MagicRecord, damage_components) == 0x06 ? 1 : -1];
typedef char magic_record_status_flags_offset[offsetof(MagicRecord, player_status_flags) == 0x04 ? 1 : -1];
typedef char magic_record_mp_cost_offset[offsetof(MagicRecord, mp_cost) == 0x16 ? 1 : -1];

typedef struct EffectState {
    MagicRecord magic_records[MAGIC_RECORD_COUNT];
    EffectRecord records[EFFECT_CAPACITY];
    MagicRecord *current_magic;
    EffectRecord *current_record;
    s32 current_index;
} EffectState;

typedef char effect_state_size[sizeof(EffectState) == 0x2a8c ? 1 : -1];
typedef char effect_records_offset[offsetof(EffectState, records) == 0x680 ? 1 : -1];
typedef char effect_current_magic_offset[offsetof(EffectState, current_magic) == 0x2a80 ? 1 : -1];
typedef char effect_current_index_offset[offsetof(EffectState, current_index) == 0x2a88 ? 1 : -1];

extern EffectState effect_status;

int effect_magic_power(EffectRecord *effect);

void effect_dispatch_magic_impact(CollisionHitFlags kind,
                                  ActorDamageFlags source_flags,
                                  s32 radius, u16 power,
                                  u8 damage_multiplier_tenths, u16 damage_component_0, u16 damage_component_1, u16 damage_component_2,
                                  u16 magic_04, u16 damage_component_3, u16 damage_component_4, u16 damage_component_5,
                                  u16 damage_component_6, u16 damage_component_7, const VECTOR *position);
CollisionHitFlags effect_probe_collision_by_type(const VECTOR *position, s32 radius,
    s32 height_flags);
void effect_apply_current_magic(CollisionHitFlags kind, s32 radius,
                                const VECTOR *position);
void effect_apply_current_magic_backstep(CollisionHitFlags kind);
void effect_apply_radial_magic_damage(VECTOR *position, s32 start, s32 end,
                                      s32 mode, s32 falloff, s32 scale_and_flags);

EffectMotionResult effect_move_probe(s32 scale, s32 max_length, s32 probe_radius,
                      s32 probe_height_flags, SVECTOR *motion);
EffectMotionResult effect_aim_and_move(s32 max_length, s32 scale, s32 turn_step,
                        s32 probe_radius, s32 probe_height_flags, s32 proximity,
                        s32 close_scale, s32 target_filter);
EffectMotionResult effect_target_motion(const VECTOR *target, s32 max_length, s32 scale,
                         s32 settle_distance, s32 min_distance,
                         s32 probe_radius, s32 probe_height_flags);
void effect_scale_step(s32 multiplier, s32 limit, s32 increment,
                       s32 falloff, s32 mode);
void effect_spawn_zero_direction(EffectRecord *record, s32 mode);
b32 effect_spawn_at_lower_bound(const VECTOR *position, s32 scale, s32 amplitude,
                                s32 vertical_window);
void effect_spawn_motion(EffectRecord *record, s32 position_mode,
                         s32 motion_mode, s32 scale, s32 scale_step, s32 updates_remaining,
                         s32 render_id, s32 vertical_step, ...);
b32 effect_scatter_lower_bound(const VECTOR *origin, s32 count, s32 spread,
                               s32 scale_x, s32 scale_z, s32 variation);

CollisionHitFlags effect_collision_step(s32 radius, s32 angle, s32 step);
void effect_collision_backtrack(void);
void effect_spawn_radial_ring(s32 count, s32 radius, s32 vertical_angle, s32 vertical_step);
AudioPlaybackResult effect_play_spatial_sound(EffectRecord *effect, s32 sound);
EffectRecord *effect_pool_find_free(void);
EffectRecord *effect_construct_record(u8 damage_multiplier_tenths, EffectType type, EffectKind kind,
                                      const VECTOR *position,
                                      const SVECTOR *direction, ...);
void effect_sample_rotated_vertex(EffectRecord *record, s32 mode, VECTOR *output,
                                  const SVECTOR *scale);
void effect_sample_world_vertex(EffectRecord *record, s32 mode, VECTOR *position,
                                const SVECTOR *scale);
void effect_pool_initialize_scaled(EffectRecord *record, EffectRenderId render_id, u16 scale);
void effect_pool_initialize_fixed(EffectRecord *record, EffectRenderId render_id);
void effect_pool_reset(void);
void effect_rotate_scale_offset_y(const SVECTOR *offset, VECTOR *output, s16 angle, s32 scale);
void magic_load_records(const MagicRecord *records);
void effect_pool_sweep(void);
void effect_update_dispatch(void);

enum {
    EFFECT_SPATIAL_VOLUME = 110,
    EFFECT_SPATIAL_MAX_DISTANCE = 28000,
    EFFECT_SPATIAL_ATTENUATION_DISTANCE = 29000
};

enum {
    EFFECT_SCALE_ONE_SIXTEENTH = FIXED12_ONE / 16,
    EFFECT_SCALE_ONE_EIGHTH = FIXED12_ONE / 8,
    EFFECT_SCALE_ONE_QUARTER = FIXED12_ONE / 4,
    EFFECT_SCALE_ONE_HALF = FIXED12_ONE / 2,
    EFFECT_SCALE_THREE_QUARTERS = 3 * FIXED12_ONE / 4,
    EFFECT_SCALE_ONE_AND_HALF = 3 * FIXED12_ONE / 2,
    EFFECT_SCALE_DOUBLE = 2 * FIXED12_ONE,
    EFFECT_SCALE_QUADRUPLE = 4 * FIXED12_ONE,
    EFFECT_SPAWN_AMPLITUDE_QUARTER = FIXED12_ONE / 4,
    EFFECT_SPAWN_AMPLITUDE_DOUBLE = 2 * FIXED12_ONE,
    EFFECT_SPAWN_AMPLITUDE_QUADRUPLE = 4 * FIXED12_ONE,
    EFFECT_RADIAL_DAMAGE_UNIT_SCALE = FIXED12_ONE
};

#endif
