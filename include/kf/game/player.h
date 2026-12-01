#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/collision_flags.h>
#include <kf/game/item.h>
#include <kf/game/magic.h>
#include <kf/game/render_types.h>
#include <kf/game/pool.h>
#include <psyq/sdk.h>

struct MagicRecord;
struct EffectRecord;
struct Actor;

/* Runtime progression limits (King's Field capped vitals at 9999 and experience at 99999 and loaded forty growth rows). */
enum {
    PLAYER_POWER_MAX = 999,
    PLAYER_VITAL_MAX = 999,
    PLAYER_EXPERIENCE_MAX = 999999,
    PLAYER_LEVEL_MAX = 255,
    PLAYER_LEVEL_GROWTH_COUNT = 100,
    PLAYER_TRAINING_POINTS_PER_GAIN = 100
};

KF_ENUM_BEGIN(PlayerOption, u8)
PLAYER_OPTION_OFF = 0,
PLAYER_OPTION_ON = 1
    KF_ENUM_END(PlayerOption)

/* Vertical extent of the player in distance tests (King's Field's COLLISION_PLAYER_HEIGHT). */
    enum {
    PLAYER_HEIGHT = 1700,
    PLAYER_COLLISION_RADIUS = 800,
    PLAYER_CAMERA_EYE_OFFSET = 1600
};

enum {
    PLAYER_CHARGE_FULL = 5000,
    WEAPON_ATTACK_INACTIVE = -1,
    WEAPON_ATTACK_START = 0
};

/* player_cap_status_components groups: FIRST caps curse and slow, SECOND
 * caps darkness (either also clears poison), THIRD caps slow and clears
 * paralysis. Member names stay WIP. */
KF_ENUM_BEGIN(PlayerStatusMask, u32)
PLAYER_STATUS_NONE = 0,
PLAYER_STATUS_FIRST = 1,
PLAYER_STATUS_SECOND = 2,
PLAYER_STATUS_THIRD = 4
    KF_ENUM_END(PlayerStatusMask)
    KF_ENUM_FLAGS(PlayerStatusMask, u32)

    KF_ENUM_BEGIN(PlayerVerticalState, u8)
    PLAYER_VERTICAL_GROUNDED = 0,
PLAYER_VERTICAL_FALLING = 0x10,
PLAYER_VERTICAL_STEP_UP = 0x20,
PLAYER_VERTICAL_DEEP_FALL = 0x40,
PLAYER_VERTICAL_LANDING = 0x50
    KF_ENUM_END(PlayerVerticalState)

/* The byte at player +0xcd selects the camera, overlap, damage, and death
 * reaction paths in player_update_frame. */
    KF_ENUM_BEGIN(PlayerReaction, u8)
    PLAYER_REACTION_NORMAL = 0,
PLAYER_REACTION_MAP_OBJECT_FOLLOW = 1,
PLAYER_REACTION_MAP_OBJECT_APPROACH = 2,
PLAYER_REACTION_ROTATION = 3,
PLAYER_REACTION_OVERLAP_BOB = 4,
PLAYER_REACTION_POSITION_RECOVERY = 5,
PLAYER_REACTION_MOVING_DAMAGE = 0x10,
PLAYER_REACTION_DEATH = 0x11,
PLAYER_REACTION_ROTATION_DAMAGE = 0x12
    KF_ENUM_END(PlayerReaction)

/* Record zero seeds a new player's values. */
    typedef struct PlayerLevelGrowth {
    u16 maximum_hp;
    u16 maximum_mp;
    u16 physical_power_step;
    u16 magic_step;
    u32 experience_threshold;
} PlayerLevelGrowth;

typedef char player_level_growth_size[sizeof(PlayerLevelGrowth) == 12 ? 1 : -1];

typedef struct PlayerVitals {
    u16 maximum_hp;
    u16 current_hp;
    u16 maximum_mp;
    u16 current_mp;
} PlayerVitals;

typedef struct EquipmentRecord {
    u8 unused_00[2];
    u16 bonus_components[9];
    u16 hp_regen_interval;
    u16 hp_drain_interval;
    u8 unused_18[8];
} EquipmentRecord;

typedef char equipment_record_size[sizeof(EquipmentRecord) == 0x20 ? 1 : -1];
typedef char equipment_record_bonuses_offset[
        offsetof(EquipmentRecord, bonus_components) == 2 ? 1 : -1];
typedef char equipment_record_hp_regen_offset[
        offsetof(EquipmentRecord, hp_regen_interval) == 0x14 ? 1 : -1];
typedef char equipment_record_hp_drain_offset[
        offsetof(EquipmentRecord, hp_drain_interval) == 0x16 ? 1 : -1];

/* The fourth equipment defense component resists poison application. */
enum {
    PLAYER_COMBAT_POISON_RESISTANCE = 3
};

typedef struct WeaponRecordGame {
    u8 sound_id;
    u8 charge_rank;
    u8 unused_02;
    EffectKind initial_effect_id;
    EffectKind release_effect_id;
    u8 magic_shots;
    u16 attack_components[8];
    u16 hp_regen_interval;
    u16 mp_regen_interval;
    u16 attack_angle;
    u16 attack_phase_step;
    u16 normal_attack_end_phase;
    u16 magic_window_start;
    u16 magic_window_end;
    u16 alternate_attack_phase_step;
    u16 alternate_attack_window_start;
    u16 alternate_attack_end_phase;
    u16 magic_phase_step;
    u16 normal_attack_sound_phase;
    u16 alternate_attack_sound_start_phase;
    u16 alternate_attack_sound_end_phase;
    u16 alternate_attack_sound_phase_step;
    u16 position_offset_x;
    u16 position_offset_y;
    u16 position_offset_z;
    s16 initial_vertex_index;
    u16 rotation_offset_x;
    u16 rotation_offset_y;
    u16 rotation_offset_z;
    s16 final_vertex_index;
} WeaponRecordGame;

typedef char weapon_record_game_magic_window_offset[
        offsetof(WeaponRecordGame, magic_window_start) == 0x20 ? 1 : -1];
typedef char weapon_record_game_initial_vertex_offset[
        offsetof(WeaponRecordGame, initial_vertex_index) == 0x3a ? 1 : -1];
typedef char weapon_record_game_final_vertex_offset[
        offsetof(WeaponRecordGame, final_vertex_index) == 0x42 ? 1 : -1];

typedef struct WeaponAssetBuffer {
    u8 bytes[0xc000];
} WeaponAssetBuffer;

typedef char weapon_asset_buffer_size[sizeof(WeaponAssetBuffer) == 0xc000 ? 1 : -1];

typedef struct PlayerViewRotation {
    s16 angles[3];
    u16 pad;
} PlayerViewRotation;

typedef union PlayerViewRotationOffset {
    SVECTOR vector;
    u16 components[4];
} PlayerViewRotationOffset;
typedef char player_view_rotation_offset_size[sizeof(PlayerViewRotationOffset) == 8 ? 1 : -1];

typedef struct QueuedMagicAction {
    EffectKind magic_id;
    u8 casts_remaining;
    u8 repeat_interval;
    u8 countdown;
} QueuedMagicAction;
typedef char queued_magic_action_size[sizeof(QueuedMagicAction) == 4 ? 1 : -1];

typedef struct PlayerDamageReaction {
    SVECTOR rotation;
    SVECTOR motion;
} PlayerDamageReaction;

typedef struct PlayerViewReaction {
    u8 map_object_index;
    u8 approach_step;
    PlayerViewRotation rotation;
    u8 unused_0a[6];
} PlayerViewReaction;

typedef struct PlayerPositionReaction {
    u8 recovery_step;
    VECTOR position;
} PlayerPositionReaction;

typedef char player_position_reaction_size[
        sizeof(PlayerPositionReaction) == 0x14 ? 1 : -1];
typedef char player_position_reaction_position_offset[
        offsetof(PlayerPositionReaction, position) == 4 ? 1 : -1];

/* PadRead(1) buttons for this frame, and the previous frame's copy taken
 * after the player update. */
typedef struct PlayerPadButtons {
    u16 current;
    u16 previous;
} PlayerPadButtons;

typedef char player_pad_buttons_previous_offset[
        offsetof(PlayerPadButtons, previous) == 2 ? 1 : -1];
typedef char player_pad_buttons_size[sizeof(PlayerPadButtons) == 4 ? 1 : -1];

typedef union PlayerReactionOverlay {
    PlayerDamageReaction damage;
    PlayerViewReaction view;
    PlayerPositionReaction position;
    u16 angle_phase;
} PlayerReactionOverlay;

typedef char player_reaction_overlay_size[
        sizeof(PlayerReactionOverlay) == 0x14 ? 1 : -1];
typedef char player_reaction_view_rotation_offset[
        offsetof(PlayerReactionOverlay, view.rotation) == 2 ? 1 : -1];
typedef char player_reaction_damage_motion_offset[
        offsetof(PlayerReactionOverlay, damage.motion) == 8 ? 1 : -1];
typedef char player_reaction_position_offset[
        offsetof(PlayerReactionOverlay, position.position) == 4 ? 1 : -1];

typedef union PlayerMovementSpeed {
    u16 unsigned_value;
    s16 signed_value;
} PlayerMovementSpeed;

typedef char player_movement_speed_size[
        sizeof(PlayerMovementSpeed) == 2 ? 1 : -1];

typedef char weapon_record_game_size[sizeof(WeaponRecordGame) == 0x44 ? 1 : -1];
typedef char weapon_record_game_hp_regen_offset[
        offsetof(WeaponRecordGame, hp_regen_interval) == 0x16 ? 1 : -1];
typedef char weapon_record_game_mp_regen_offset[
        offsetof(WeaponRecordGame, mp_regen_interval) == 0x18 ? 1 : -1];
typedef char weapon_record_game_normal_end_offset[
        offsetof(WeaponRecordGame, normal_attack_end_phase) == 0x1e ? 1 : -1];
typedef char weapon_record_game_alternate_end_offset[
        offsetof(WeaponRecordGame, alternate_attack_end_phase) == 0x28 ? 1 : -1];
typedef char weapon_record_game_attacks_offset[
        offsetof(WeaponRecordGame, attack_components) == 6 ? 1 : -1];
typedef char weapon_record_game_alternate_phase_step_offset[
        offsetof(WeaponRecordGame, alternate_attack_phase_step) == 0x24 ? 1 : -1];
typedef char weapon_record_game_alternate_window_offset[
        offsetof(WeaponRecordGame, alternate_attack_window_start) == 0x26 ? 1 : -1];
typedef char weapon_record_game_normal_sound_offset[
        offsetof(WeaponRecordGame, normal_attack_sound_phase) == 0x2c ? 1 : -1];
typedef char weapon_record_game_alternate_sound_step_offset[
        offsetof(WeaponRecordGame, alternate_attack_sound_phase_step) == 0x32 ? 1 : -1];

typedef struct PlayerMagicIdSequence {
    u8 effect_ids[12];
} PlayerMagicIdSequence;

typedef char player_magic_id_sequence_size[
        sizeof(PlayerMagicIdSequence) == 0x0c ? 1 : -1];

/* One magic spawn offset; its SVECTOR pad slot carries the effect kind. */
typedef struct PlayerMagicSpawnFields {
    s16 x;
    s16 y;
    s16 z;
    KF_ENUM_STORAGE(EffectKind, s16) effect_kind;
} PlayerMagicSpawnFields;

typedef union PlayerMagicSpawnRecord {
    SVECTOR offset;
    PlayerMagicSpawnFields fields;
} PlayerMagicSpawnRecord;

typedef char player_magic_spawn_record_size[
        sizeof(PlayerMagicSpawnRecord) == 8 ? 1 : -1];
typedef char player_magic_spawn_effect_kind_offset[
        offsetof(PlayerMagicSpawnRecord, fields.effect_kind) == 6 ? 1 : -1];

typedef struct MapOccupancyLayer {
    u8 object_index;
    u8 elevation;
    u8 quarter_turns;
    u8 collision_shape_id;
    u8 lighting_index;
} MapOccupancyLayer;

typedef MapOccupancyLayer MapCellShape;
typedef char map_cell_shape_size[sizeof(MapCellShape) == 5 ? 1 : -1];
typedef char map_cell_orientation_offset[
        offsetof(MapCellShape, quarter_turns) == 2 ? 1 : -1];
typedef char map_cell_lighting_offset[
        offsetof(MapCellShape, lighting_index) == 4 ? 1 : -1];

typedef struct MapOccupancyCell {
    MapOccupancyLayer layer[2];
} MapOccupancyCell;

typedef char map_occupancy_cell_size[sizeof(MapOccupancyCell) == 10 ? 1 : -1];

enum {
    MAP_WORLD_GRID_SIDE = 80
};

/* Heights produced by one shape query. */
typedef struct CollisionHeights {
    s32 height;
    s32 result;
    s32 height_limit;
    s32 lower_bound;
    s32 upper_bound;
} CollisionHeights;

typedef char collision_heights_size[sizeof(CollisionHeights) == 0x14 ? 1 : -1];

/* Interior collision-query state within the startup-cleared BSS owner. */
typedef struct CollisionCache {
    MapOccupancyCell *cell;
    MapOccupancyLayer *shape;
    u8 unused_08[2];
    u16 layer;
    CollisionHeights heights;
    CollisionHitFlags flags;
    s32 actor_index;
    s32 object_index;
    u8 unused_2c[4];
    VECTOR position;
    u16 radius;
    u16 interaction_height;
} CollisionCache;

typedef char collision_cache_size[sizeof(CollisionCache) == 0x44 ? 1 : -1];
typedef char collision_cache_height_offset[
        offsetof(CollisionCache, heights) == 0x0c ? 1 : -1];
typedef char collision_cache_position_offset[
        offsetof(CollisionCache, position) == 0x30 ? 1 : -1];
typedef char collision_cache_radius_offset[
        offsetof(CollisionCache, radius) == 0x40 ? 1 : -1];

/* The resource transition loads 0xfa00 bytes of 80-by-80 map cells. Startup
 * clears the complete BSS region, whose later storage remains partly opaque. */
typedef struct MapWorkState {
    MapOccupancyCell map_cells[MAP_WORLD_GRID_SIDE][MAP_WORLD_GRID_SIDE];
    u8 unused_fa00[0x600];
    u8 shape_bank[0x1800];
    CollisionCache collision_cache;
} MapWorkState;

typedef char map_cells_loaded_size[
        sizeof(((MapWorkState *)NULL)->map_cells) == 0xfa00 ? 1 : -1];
typedef char bss_801c7540_size[sizeof(MapWorkState) == 0x11844 ? 1 : -1];
typedef char collision_shape_bank_offset[
        offsetof(MapWorkState, shape_bank) == 0x10000 ? 1 : -1];
typedef char collision_shape_bank_size[
        sizeof(((MapWorkState *)NULL)->shape_bank) == 0x1800 ? 1 : -1];
enum {
    EQUIPMENT_RECORD_FIRST_ID = 21, EQUIPMENT_RECORD_COUNT = 64
};

/* player_set_equipment_slot target; NONE only refreshes the record
 * pointers of the current equipment. */
KF_ENUM_BEGIN(EquipmentSlot, u8)
EQUIPMENT_SLOT_HEAD = 0,
EQUIPMENT_SLOT_BODY = 1,
EQUIPMENT_SLOT_LEG = 2,
EQUIPMENT_SLOT_SHIELD = 3,
EQUIPMENT_SLOT_ARM = 4,
EQUIPMENT_SLOT_ACCESSORY = 5,
EQUIPMENT_SLOT_EXTRA = 6,
EQUIPMENT_SLOT_NONE = 0xff
    KF_ENUM_END(EquipmentSlot)

/* Encoded empty byte of the menu's equipped item/magic label rows (lane B
 * menu locals, which mix ObjectId and EffectKind values). */
    enum {
    EQUIPMENT_NONE = 0xff
};

/*
 * The player object: game_main_loop clears 0x160 bytes at its base and the
 * experience routine addresses members from a registered base. Unknown spans
 * remain opaque.
 */
typedef struct PlayerState {
    s32 experience;
    s32 next_level_experience;
    u8 level;
    u8 unused_09;
    b8 force_actor_lifecycle_refresh;
    u8 weapon_charge_delay;
    u8 unused_0c;
    u8 movement_speed_adjustment_decay_latch;
    s16 movement_speed_adjustment_q12;
    s16 damage_scale;
    PlayerVitals vitals;
    u16 attack_charge_current;
    u16 attack_charge_committed;
    u16 magic_charge;
    u16 physical_power_training;
    u16 magic_training;
    u16 base_physical_power;
    u16 base_magic;
    u16 physical_power;
    u16 magic;
    u32 gold;
    u16 attack_components[8];
    u16 unused_40;
    u16 combat_components[9];
    s16 poison_timer;
    s16 curse_strength;
    u16 curse_phase_limit;
    s16 darkness_phase;
    u16 darkness_phase_limit;
    s16 slow_timer;
    s16 paralysis_timer;
    s16 defense_boost_timer;
    s16 attack_boost_timer;
    s16 magic_tint_phase;
    s16 magic_tint_phase_limit;
    s16 map_marker_visual_effect_timer;
    s16 full_mp_timer;
    s16 magic_boost_timer;
    u8 unused_70[4];
    u32 equipment_effect_ticks;
    const u16 *magic_attack_mask_cursor;
    struct MagicRecord *selected_magic_record;
    WeaponRecordGame *equipped_weapon_record;
    struct AssetHeader *weapon_asset_buffer;
    struct PoolRecord *weapon_animation_cache;
    struct EffectRecord *weapon_effect;
    s16 weapon_attack_phase;
    s16 weapon_attack_window;
    s16 weapon_next_sound_phase;
    u8 weapon_magic_shots_remaining;
    EffectKind primary_magic_shortcut_id;
    EffectKind secondary_magic_shortcut_id;
    KF_ENUM_STORAGE(ObjectId, u8) secondary_item_shortcut_id;
    AnimationClip weapon_attack_mode;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_weapon_id;
    u8 zeroed_on_attack_start[2];
    u8 weapon_magic_shots_configured;
    b8 weapon_attack_fully_charged;
    b8 weapon_guard_active;
    EquipmentRecord *equipped_head_record;
    EquipmentRecord *equipped_body_record;
    EquipmentRecord *equipped_arm_record;
    EquipmentRecord *equipped_leg_record;
    EquipmentRecord *equipped_shield_record;
    EquipmentRecord *equipped_accessory_record;
    EquipmentRecord *equipped_extra_record;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_head_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_body_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_arm_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_leg_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_shield_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_accessory_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_extra_id;
    PlayerOption audio_effects_enabled;
    PlayerOption audio_music_enabled;
    PlayerOption hud_gauges_enabled;
    PlayerOption compass_enabled;
    PlayerOption item_preview_enabled;
    PlayerOption walking_bob_enabled;
    PlayerReaction death_state;
    u8 unused_ce[2];
    PlayerVerticalState vertical_motion_state;
    QueuedMagicAction queued_magic_action;
    b8 fatal_fall_latch;
    VECTOR camera_position;
    SVECTOR frame_displacement;
    PlayerViewRotation camera_rotation;
    PlayerViewRotation camera_rotation_target;
    s16 reaction_rotation_offset[3];
    s16 death_transition_frame;
    PlayerViewRotationOffset view_rotation_offset;
    s16 vertical_motion_pitch_offset;
    s16 camera_yaw_roll_offsets[2];
    u8 unused_116[2];
    SVECTOR magic_origin_offset;
    s32 collision_lower_clearance;
    s32 collision_upper_clearance;
    u16 map_layer_index;
    s16 strafe_velocity;
    s16 forward_velocity;
    PlayerMovementSpeed movement_speed;
    s16 yaw_step;
    s16 pitch_step;
    s16 camera_vertical_offset;
    s16 walking_bob_phase;
    s16 landing_vertical_offset;
    s16 vertical_velocity;
    s16 damage_red_overlay_scale;
    s16 damage_red_overlay_decay;
    PlayerPadButtons pad_buttons;
    s32 movement_step_limit;
    s32 turn_step_limit;
    PlayerReactionOverlay reaction;
} PlayerState;

typedef char player_state_size[sizeof(PlayerState) == 0x160 ? 1 : -1];
typedef char player_movement_speed_adjustment_decay_latch_offset[
        offsetof(PlayerState, movement_speed_adjustment_decay_latch) == 0x0d ? 1 : -1];
typedef char player_lifecycle_refresh_offset[
        offsetof(PlayerState, force_actor_lifecycle_refresh) == 0x0a ? 1 : -1];
typedef char player_primary_magic_shortcut_id_offset[
        offsetof(PlayerState, primary_magic_shortcut_id) == 0x97 ? 1 : -1];
typedef char player_combat_components_offset[
        offsetof(PlayerState, combat_components) == 0x42 ? 1 : -1];
typedef char player_magic_attack_mask_cursor_offset[
        offsetof(PlayerState, magic_attack_mask_cursor) == 0x78 ? 1 : -1];
typedef char player_weapon_next_sound_phase_offset[
        offsetof(PlayerState, weapon_next_sound_phase) == 0x94 ? 1 : -1];
typedef char player_selected_magic_record_offset[
        offsetof(PlayerState, selected_magic_record) == 0x7c ? 1 : -1];
typedef char player_equipped_head_record_offset[
        offsetof(PlayerState, equipped_head_record) == 0xa4 ? 1 : -1];
typedef char player_equipped_head_id_offset[
        offsetof(PlayerState, equipped_head_id) == 0xc0 ? 1 : -1];
typedef char player_death_state_offset[
        offsetof(PlayerState, death_state) == 0xcd ? 1 : -1];
typedef char player_queued_magic_action_offset[
        offsetof(PlayerState, queued_magic_action) == 0xd1 ? 1 : -1];
typedef char player_fatal_fall_latch_offset[
        offsetof(PlayerState, fatal_fall_latch) == 0xd5 ? 1 : -1];
typedef char player_camera_position_offset[
        offsetof(PlayerState, camera_position) == 0xd8 ? 1 : -1];
typedef char player_frame_displacement_offset[
        offsetof(PlayerState, frame_displacement) == 0xe8 ? 1 : -1];
typedef char player_vertical_motion_pitch_offset[
        offsetof(PlayerState, vertical_motion_pitch_offset) == 0x110 ? 1 : -1];
typedef char player_camera_yaw_roll_offsets_offset[
        offsetof(PlayerState, camera_yaw_roll_offsets) == 0x112 ? 1 : -1];
typedef char player_death_rotation_offset[
        offsetof(PlayerState, reaction) == 0x14c ? 1 : -1];
typedef char player_movement_speed_offset[
        offsetof(PlayerState, movement_speed) == 0x12e ? 1 : -1];
typedef char player_pad_buttons_offset[
        offsetof(PlayerState, pad_buttons) == 0x140 ? 1 : -1];
typedef char player_turn_step_limit_offset[
        offsetof(PlayerState, turn_step_limit) == 0x148 ? 1 : -1];
typedef char player_movement_step_limit_offset[
        offsetof(PlayerState, movement_step_limit) == 0x144 ? 1 : -1];

extern PlayerLevelGrowth player_lv_grow_list[PLAYER_LEVEL_GROWTH_COUNT];
extern PlayerState cur_avatar_status;
extern PlayerMagicIdSequence player_magic_id_sequence;
extern MapWorkState pl_ext_7540;
extern WeaponRecordGame g_weapon_table[18];
extern EquipmentRecord item_gear_recs[EQUIPMENT_RECORD_COUNT];

b32 player_move_horizontal(s32 heading, s32 distance);
void player_recalculate_combat_stats(void);
void player_increment_physical_power_training(void);
void player_increment_magic_training(void);
void player_add_experience(s16 amount);
void player_clear_motion(void);
s32 player_distance_to_point_in_cone(const VECTOR *point, s16 facing, s32 max_distance, s32 angle_tolerance);
s32 player_distance_to_point(s32 point_x, s32 point_y, s32 point_z, s32 max_distance, s32 point_height);
s32 player_distance_to_point_with_margin(s32 point_x, s32 point_y, s32 point_z, s32 max_distance, s32 point_height);
void player_update_collision_bounds(void);
void player_reload_map_resources(s32 first, s32 second, s32 third, s32 fourth,
                                 s32 fifth, s32 optional_resource);
s32 player_charge_gain_for_rank(s32 value, s32 rank);

void player_add_equipment_bonuses(KF_ENUM_PARAM(ObjectId, s32) item_id);
s32 player_calculate_damage_component(s32 base_power, s32 defense, s32 attack);
void player_apply_damage_reaction(const VECTOR *origin, s32 damage, s32 reaction_flags);

/* player_apply_damage's flags word (actor attacks, magic records): the low
 * nibble is a status kind plus one, which the status-guard accessory can
 * clear, and bits 6 and 7 select the strong and rotation-only reactions
 * of player_apply_damage_reaction. */
enum {
    PLAYER_DAMAGE_STATUS_MASK = 0xf,
    PLAYER_DAMAGE_GUARDED_STATUS = 0x7,
    PLAYER_DAMAGE_REACTION_STRONG = 0x40,
    PLAYER_DAMAGE_REACTION_ROTATION_ONLY = 0x80
};

void player_apply_damage(u16 damage0, u16 damage1, u16 damage2, u16 damage_flags,
                         u16 damage3, u16 damage4, u16 damage5, u16 damage6,
                         u16 damage7, u16 scale_q16, u16 multiplier_tenths,
                         const VECTOR *origin);
void player_apply_radial_damage(VECTOR *position, s32 start, s32 end, s32 mode,
                                u16 falloff, u16 damage0, u16 damage1, u16 damage2,
                                u16 damage3, u16 damage4, u16 damage5, u16 damage6,
                                u16 damage7, u16 damage8, s32 scale_and_flags, u16 record_id);
void player_adjust_hp_unclamped(s32 delta);
void player_cap_status_components(PlayerStatusMask mask);
void player_death_begin(const SVECTOR *rotation);
void player_adjust_hp(s32 delta);
void player_adjust_mp(s32 delta);
void player_set_primary_magic_shortcut_id(EffectKind value);
void player_set_secondary_magic_shortcut_id(EffectKind value);

void player_set_secondary_item_shortcut_id(KF_ENUM_PARAM(ObjectId, u8) value);
void player_set_equipment_slot(KF_ENUM_PARAM(ObjectId, u8) item_id, EquipmentSlot slot);
void player_equip_weapon(KF_ENUM_PARAM(ObjectId, u8) weapon_id);
struct Actor *player_probe_view_target_and_vectors(s32 scale, VECTOR *position,
                                                   SVECTOR *direction, s32 *distance);

void player_dispatch_magic_effect(KF_ENUM_PARAM(EffectKind, s32) effect_id, ...);
void player_sample_weapon_world_vertex(s32 vertex_index, VECTOR *output);
void player_update_weapon_attack(void);

void player_select_magic_action(KF_ENUM_PARAM(EffectKind, s32) magic_id);
void player_update_vertical_motion(void);
b32 player_move_reaction_with_collision(void);
void player_update_camera_rotation(void);
void player_update_horizontal_motion(void);

b32 item_id_is_menu_effect(KF_ENUM_PARAM(ObjectId, s32) value);
void player_update_actions_and_charge(void);
void player_render_frame_and_release_pool(void);
void player_begin_view_reaction(u8 map_object_index);
void player_begin_rotation_reaction(const SVECTOR *rotation);
void player_begin_moving_damage_reaction(const SVECTOR *rotation, const SVECTOR *motion,
                                         s16 duration);
void player_begin_rotation_only_damage_reaction(const SVECTOR *rotation, const SVECTOR *motion,
                                                s16 duration);
void player_update_frame(void);

void render_frames_with_color_overlay(KF_ENUM_PARAM(ColorOverlayControl, s32) mode, s32 phase, s32 last_phase,
                                      s32 step);
void player_begin_weapon_attack(KF_ENUM_PARAM(AnimationClip, s32) mode);
void player_reset_status(void);
void player_get_camera_pose(VECTOR *position, SVECTOR *angles);
void player_reset_view(void);
void player_restore_equipment_effects(void);
void player_sync_position_to_map(void);
b32 player_meets_weapon_magic_power_requirement(void);
void player_initialize_state(void);
void game_initialize_session(void);

#endif
