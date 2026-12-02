#ifndef GAME_MAP_OBJECT_H
#define GAME_MAP_OBJECT_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/lib/enum.h>
#include <kf/lib/math.h>
#include <kf/game/audio.h>
#include <kf/game/item.h>
#include <kf/game/pool.h>
#include <kf/game/render_types.h>
#include <kf/game/notify_types.h>

enum class MapObjectOperation:u8 {
MAP_OBJECT_OP_SAVED_INERT = 0,
MAP_OBJECT_OP_LIFT_DOOR = 2,
MAP_OBJECT_OP_SIGNAL_DOOR = 3,
MAP_OBJECT_OP_HINGE = 4,
MAP_OBJECT_OP_ANIMATED_CONTAINER = 5,
MAP_OBJECT_OP_HINGED_CONTAINER = 8,
MAP_OBJECT_OP_ITEM_CONTAINER = 9,
MAP_OBJECT_OP_HIDDEN_ON_LOAD = 11,
MAP_OBJECT_OP_SCREEN_IMAGE = 13,
MAP_OBJECT_OP_SAVE_POINT = 14,
MAP_OBJECT_OP_RECALL_SOCKET = 15,
MAP_OBJECT_OP_BOB = 16,
MAP_OBJECT_OP_DOOR_SOCKET = 17,
MAP_OBJECT_OP_RESTORE_POINT = 18,
MAP_OBJECT_OP_GROW_ITEM = 19,
MAP_OBJECT_OP_HIDDEN_SCREEN_IMAGE = 20,
MAP_OBJECT_OP_HIDDEN_ITEM_CONTAINER = 21,
MAP_OBJECT_OP_SLIDING_CONTAINER = 22,
MAP_OBJECT_OP_AMBIENT_SOUND = 31,
MAP_OBJECT_OP_PLAYER_REACTION = 32,
MAP_OBJECT_OP_INERT = 33,
MAP_OBJECT_OP_WARP = 34,
MAP_OBJECT_OP_RAISED_ADDITIVE = 48,
MAP_OBJECT_OP_ITEM_PICKUP = 64,
MAP_OBJECT_OP_MARKER_LATCH = 80,
MAP_OBJECT_OP_ANIMATED_HAZARD = 81,
MAP_OBJECT_OP_SWITCH = 83,
MAP_OBJECT_OP_PATTERN_GATE = 84,
MAP_OBJECT_OP_CELL_COPY_TOGGLE = 88,
MAP_OBJECT_OP_LAYER_FADE = 89,
MAP_OBJECT_OP_SIGNAL_CELL_COPY = 95,
MAP_OBJECT_OP_FALL_AND_TIP = 96,
MAP_OBJECT_OP_FALL_AND_SPIN = 97,
MAP_OBJECT_OP_BOUNCE = 98,
MAP_OBJECT_OP_OFFSET_MOTION = 112,
MAP_OBJECT_OP_REGION0_ITEM_SOCKET = 160,
MAP_OBJECT_OP_REGION1_ITEM_SOCKET = 161,
MAP_OBJECT_OP_SIGNAL_EVENT_BIT = 162,
MAP_OBJECT_OP_EVENT_BIT_ACTIVATED = 163,
MAP_OBJECT_OP_ITEM_DIAL = 164,
MAP_OBJECT_OP_EFFECT_EMITTER = 165,
MAP_OBJECT_OP_RESOURCE_TRIGGER = 224,
MAP_OBJECT_OP_REGION_TRIGGER = 225,
MAP_OBJECT_OP_SCENE_INSPECT = 226,
MAP_OBJECT_OP_ANIMATED_MODEL = 240,
MAP_OBJECT_OP_NONE = 255
    }; using enum MapObjectOperation;

    enum {
    MAP_OBJECT_SWITCH_IDLE = 0,
    MAP_OBJECT_SWITCH_START = 1,
    MAP_OBJECT_SWITCH_FORWARD = 2,
    MAP_OBJECT_SWITCH_REVERSE = 3,
    MAP_OBJECT_SWITCH_RETURN = 4,
    MAP_OBJECT_SWITCH_INIT = 9,
    MAP_OBJECT_SWITCH_DONE = 99
};

enum {
    MAP_OBJECT_ACTION_TIMER_INIT = 0,
    MAP_OBJECT_INDEX_NONE = 0xffff,
    MAP_OBJECT_SPAWN_SEQUENCE_MODULUS = 0x10000,
    MAP_OBJECT_TEMPLATE_CAPACITY = 320,
    MAP_OBJECT_PLACED_COUNT = 350,
    MAP_OBJECT_SCATTER_POOL_FIRST = 350,
    MAP_OBJECT_DEFINITION_DROP_FIRST = 360,
    MAP_OBJECT_PLACEMENT_DROP_FIRST = 370,
    MAP_OBJECT_EFFECT_POOL_SIZE = 10,

    MAP_OBJECT_EVENT_POOL_FIRST = 380,
    MAP_OBJECT_EVENT_POOL_SIZE = 16,

    MAP_OBJECT_PHASE_FULL = FIXED12_ONE - 1,
    MAP_REGION_HEIGHT_ANY = 0x8000,
    MAP_OBJECT_CAPACITY = 396
};

enum {
    MAP_OBJECT_ROTATION_CODE_NONE = 0xff,
    MAP_OBJECT_LINK_NONE = 0xff,
    MAP_OBJECT_SIGNAL_NONE = 0xff,
    MAP_OBJECT_EXTRA_FILL_BYTE = 0xff,
    MAP_OBJECT_RESOURCE_LOCAL_X_UNSET = 0xff,
    MAP_OBJECT_RESOURCE_OFFSET_UNSET = 0x7f,

    MAP_OBJECT_PHASE_WRAP_MASK = FIXED12_ONE - 1,
    MAP_OBJECT_SIGNAL_DOOR_CLEARANCE_RADIUS = 4400,
    MAP_OBJECT_DOOR_CLEARANCE_HEIGHT = 3200,

    MAP_OBJECT_RAISE_STEP = 256,
    MAP_LAYER_FADE_SHAPE_TRANSITION = 0x74,
    MAP_LAYER_FADE_SHAPE_HIDDEN = 0x75,

    MAP_OBJECT_HINGE_DEPTH_FAR = 240
};

enum class MapObjectFlags:u8 {
MAP_OBJECT_FLAGS_NONE = 0,
MAP_OBJECT_FLAG_NEAR_CLIP = 0x01,
MAP_OBJECT_FLAG_RADIUS_VISIBLE = 0x02,
MAP_OBJECT_INTERACTION_ANY_ANGLE = 0x04,
MAP_OBJECT_FLAG_UNBIASED_DEPTH = 0x20,
MAP_OBJECT_FLAG_RENDERED = 0x80
    }; using enum MapObjectFlags;
    constexpr MapObjectFlags operator|(MapObjectFlags lhs, MapObjectFlags rhs)
    { return static_cast<MapObjectFlags>(static_cast<u8>(lhs) | static_cast<u8>(rhs)); }
        constexpr MapObjectFlags operator&(MapObjectFlags lhs, MapObjectFlags rhs)
    { return static_cast<MapObjectFlags>(static_cast<u8>(lhs) & static_cast<u8>(rhs)); }
        constexpr MapObjectFlags operator^(MapObjectFlags lhs, MapObjectFlags rhs)
    { return static_cast<MapObjectFlags>(static_cast<u8>(lhs) ^ static_cast<u8>(rhs)); }
        constexpr MapObjectFlags operator~(MapObjectFlags value)
    { return static_cast<MapObjectFlags>(~static_cast<u8>(value)); }
        inline MapObjectFlags &operator|=(MapObjectFlags &lhs, MapObjectFlags rhs) { return lhs = lhs | rhs; }
        inline MapObjectFlags &operator&=(MapObjectFlags &lhs, MapObjectFlags rhs) { return lhs = lhs & rhs; }
        inline MapObjectFlags &operator^=(MapObjectFlags &lhs, MapObjectFlags rhs) { return lhs = lhs ^ rhs; }

    enum {
    MAP_OBJECT_LATCH_CLEAR = 0,
    MAP_OBJECT_LATCH_SET = 1
};

enum {
    MAP_OBJECT_PATTERN_VARIANT = 1,
    MAP_OBJECT_PATTERN_ONCE = 2,
    MAP_OBJECT_PATTERN_OFF = 0,
    MAP_OBJECT_PATTERN_ON = 1
};

enum {
    MAP_OBJECT_REGION_CALLBACK = 0,
    MAP_OBJECT_REGION_SIGNAL = 1,
    MAP_OBJECT_REGION_SET_CONTROL = 2,
    MAP_OBJECT_REGION_OPERATION_MASK = 0x0f,
    MAP_OBJECT_REGION_REPEAT = 0x80
};

enum class MapObjectDropSource:u8 {
MAP_OBJECT_DROP_FROM_PLACEMENT = 0,
MAP_OBJECT_DROP_FROM_DEFINITION = 1
    }; using enum MapObjectDropSource;

    enum class MapObjectTransitionMode:u8 {
    MAP_OBJECT_TRANSITION_ONCE = 0,
MAP_OBJECT_TRANSITION_ONCE_AND_RETURN = 1,
MAP_OBJECT_TRANSITION_TOGGLE_CLOSED = 2,
MAP_OBJECT_TRANSITION_TOGGLE_OPEN = 3
    }; using enum MapObjectTransitionMode;

    enum class MapObjectCellCopyMode:u8 {
    MAP_OBJECT_CELL_COPY_REVERT = 0,
MAP_OBJECT_CELL_COPY_HOLD = 1
    }; using enum MapObjectCellCopyMode;

    enum {
    MAP_OBJECT_EVENT_DISARMED = 0,
    MAP_OBJECT_EVENT_ARMED = 0xff
};

enum {
    MAP_OBJECT_PROBE_STOPPED = 0,
    MAP_OBJECT_PROBE_RUNNING = 0xff,
    MAP_OBJECT_REGION_NEVER = 0xfe,
    MAP_OBJECT_REGION_ALWAYS = 0xff
};

enum class MapObjectKind:u8 {
MAP_OBJECT_KIND_WEAPON = 0x10,
MAP_OBJECT_KIND_HELM = 0x11,
MAP_OBJECT_KIND_SHIELD = 0x12,
MAP_OBJECT_KIND_GLOVES = 0x13,
MAP_OBJECT_KIND_ACCESSORY = 0x14,
MAP_OBJECT_KIND_MAP = 0x15,
MAP_OBJECT_KIND_CONSUMABLE = 0x16,
MAP_OBJECT_KIND_HERB = 0x17,
MAP_OBJECT_KIND_KEY = 0x18,
MAP_OBJECT_KIND_TOOL = 0x19,
MAP_OBJECT_KIND_GOLD = 0x20
    }; using enum MapObjectKind;

    enum {
    MAP_OBJECT_MARKER_TRIGGERED = 0xfe,
    MAP_OBJECT_MARKER_CLEARED = 0xff,
    MAP_OBJECT_MARKER_PAIR_MASK = 0xfe,
    MAP_OBJECT_MARKER_OPEN_SIDES_FIRST = 0xfc,
    MAP_OBJECT_MARKER_OPEN_FRONT = 1,
    MAP_OBJECT_MARKER_OPEN_BACK = 2
};

enum class MapObjectMarkerCheck:s32 {
MAP_OBJECT_MARKER_NOT_APPLICABLE = 0,
MAP_OBJECT_MARKER_CONSUMED = 1,
MAP_OBJECT_MARKER_ALREADY_CLEARED = 2,
MAP_OBJECT_MARKER_MISMATCH = 3,
MAP_OBJECT_MARKER_REFUSED = 4
    }; using enum MapObjectMarkerCheck;

    enum class MapObjectProperty:s32 {
    MAP_OBJECT_PROPERTY_CLEAR_LAYER_AND_STATE = 0,
MAP_OBJECT_PROPERTY_SET_LAYER_MASK = 1,
MAP_OBJECT_PROPERTY_ARM_EVENT = 2,
MAP_OBJECT_PROPERTY_SET_RENDER_DEPTH = 3
    }; using enum MapObjectProperty;

    enum class MapCellMarkerMode:s32 {
    MAP_CELL_MARKER_PLACE = 0,
MAP_CELL_MARKER_CLEAR = 1
    }; using enum MapCellMarkerMode;

    typedef struct MapObjectTemplateMarkerParams {
    u8 action_05_cell_marker;
    u8 cell_width;
    u8 cell_height;
    u8 sound_id;
    u8 unused_10[7];
    u8 action_51_cell_marker;
} MapObjectTemplateMarkerParams;

typedef struct MapObjectTemplatePoseParams {
    s16 height_offset;
    s16 depth_offset;
    u16 unused_10;
    u8 unused_12[6];
} MapObjectTemplatePoseParams;

typedef struct MapObjectTemplateCollisionParams {
    u16 vertex_index;
    u16 reach;
    u16 height;
    u8 impact_magic_values[4];
    u8 sound_id;
    u8 cell_marker_id;
} MapObjectTemplateCollisionParams;

typedef struct MapObjectTemplatePatternParams {
    u8 unused_0c[2];
    u8 pattern_pair_index;
    u8 unused_0f[9];
} MapObjectTemplatePatternParams;

typedef union MapObjectTemplateParams {
    MapObjectTemplateMarkerParams marker;
    MapObjectTemplatePoseParams pose;
    MapObjectTemplateCollisionParams collision;
    MapObjectTemplatePatternParams pattern;
} MapObjectTemplateParams;

typedef struct MapObjectTemplate {
    MapObjectOperation collision_kind;
    MapObjectKind kind;
    u8 vab_resource_index;
    MapObjectFlags collision_flags;
    u16 collision_radius;
    u16 interaction_radius;
    u16 interaction_height;
    u16 initial_render_depth_offset;
    MapObjectTemplateParams params;
} MapObjectTemplate;

typedef char map_object_template_params_size[
        sizeof(MapObjectTemplateParams) == 12 ? 1 : -1];
typedef char map_object_template_size[sizeof(MapObjectTemplate) == 24 ? 1 : -1];
typedef char map_object_template_vab_resource_index_offset[
        offsetof(MapObjectTemplate, vab_resource_index) == 2 ? 1 : -1];
typedef char map_object_template_collision_flags_offset[
        offsetof(MapObjectTemplate, collision_flags) == 3 ? 1 : -1];
typedef char map_object_template_radius_offset[
        offsetof(MapObjectTemplate, collision_radius) == 4 ? 1 : -1];
typedef char map_object_template_interaction_radius_offset[
        offsetof(MapObjectTemplate, interaction_radius) == 6 ? 1 : -1];
typedef char map_object_template_interaction_height_offset[
        offsetof(MapObjectTemplate, interaction_height) == 8 ? 1 : -1];
typedef char map_object_template_initial_render_depth_offset_offset[
        offsetof(MapObjectTemplate, initial_render_depth_offset) == 0x0a ? 1 : -1];
typedef char map_object_template_params_offset[
        offsetof(MapObjectTemplate, params) == 0x0c ? 1 : -1];
typedef char map_object_template_sound_id_offset[
        offsetof(MapObjectTemplate, params.marker.sound_id) == 0x0f ? 1 : -1];
typedef char map_object_template_action_51_cell_marker_offset[
        offsetof(MapObjectTemplate, params.marker.action_51_cell_marker) == 0x17 ? 1 : -1];
typedef char map_object_template_pose_unused_offset[
        offsetof(MapObjectTemplate, params.pose.unused_10) == 0x10 ? 1 : -1];
typedef char map_object_template_collision_magic_values_offset[
        offsetof(MapObjectTemplate, params.collision.impact_magic_values) == 0x12 ? 1 : -1];
typedef char map_object_template_collision_sound_offset[
        offsetof(MapObjectTemplate, params.collision.sound_id) == 0x16 ? 1 : -1];
typedef char map_object_template_pattern_pair_offset[
        offsetof(MapObjectTemplate, params.pattern.pattern_pair_index) == 0x0e ? 1 : -1];

typedef struct MapObjectTailCopyWords {
    u32 first;
    u32 second;
} MapObjectTailCopyWords;
typedef char map_object_tail_copy_words_size[
        sizeof(MapObjectTailCopyWords) == 8 ? 1 : -1];

typedef struct MapObjectPlacement {
    MapLayerMask layer_mask;
    u8 region_z;
    u8 region_x;
    EnumStorage<ObjectId, u16> object_id;
    s16 rotation_y;
    s16 local_z;
    s16 local_x;
    s16 height;
    MapObjectTailCopyWords tail_words;
} MapObjectPlacement;

typedef char map_object_placement_size[
        sizeof(MapObjectPlacement) == 24 ? 1 : -1];
typedef char map_object_placement_height_offset[
        offsetof(MapObjectPlacement, height) == 12 ? 1 : -1];
typedef char map_object_placement_tail_words_offset[
        offsetof(MapObjectPlacement, tail_words) == 16 ? 1 : -1];

typedef struct MapObjectTailHalfwordBytes {
    u8 low;
    u8 high;
} MapObjectTailHalfwordBytes;

typedef union MapObjectTailHalfword {
    u16 value;
    s16 signed_value;
    MapObjectTailHalfwordBytes bytes;
} MapObjectTailHalfword;

typedef struct MapObjectTailFields {
    u8 event_mask;
    u8 unused_39;
    MapObjectTailHalfword linked_object;
    u16 spawn_sequence;
    s16 motion_velocity;
} MapObjectTailFields;
typedef char map_object_tail_motion_velocity_offset[
        offsetof(MapObjectTailFields, motion_velocity) == 6 ? 1 : -1];

typedef struct MapObjectTailNotification {
    u8 marker_id;
    u8 unused_39;
    MapObjectTailHalfword linked_object;
    u16 unused_3c;
    NotificationId linked_notification;
    NotificationId default_notification;
} MapObjectTailNotification;
typedef char map_object_tail_notification_size[
        sizeof(MapObjectTailNotification) == 8 ? 1 : -1];
typedef char map_object_tail_linked_notification_offset[
        offsetof(MapObjectTailNotification, linked_notification) == 6 ? 1 : -1];
typedef char map_object_tail_default_notification_offset[
        offsetof(MapObjectTailNotification, default_notification) == 7 ? 1 : -1];

typedef struct MapObjectTailTransition {
    u8 region_x;
    u8 region_z;
    u8 region_width;
    u8 region_depth;
    u8 destination_cell_x;
    u8 destination_cell_z;
    u8 destination_layer_code;
    u8 destination_yaw_code;
} MapObjectTailTransition;
typedef char map_object_tail_transition_size[
        sizeof(MapObjectTailTransition) == 8 ? 1 : -1];

typedef struct MapObjectTailResourceTrigger {
    u8 region_width;
    u8 region_depth;
    u8 resource_selectors[5];
    u8 unused_3f;
} MapObjectTailResourceTrigger;
typedef char map_object_tail_resource_trigger_size[
        sizeof(MapObjectTailResourceTrigger) == 8 ? 1 : -1];

typedef struct MapObjectTailRegionAction {
    u8 region_width;
    u8 region_depth;
    u8 operation_flags;
    u8 operand;
    u8 assigned_value;
    u8 unused_3d[3];
} MapObjectTailRegionAction;
typedef char map_object_tail_region_action_size[
        sizeof(MapObjectTailRegionAction) == 8 ? 1 : -1];
typedef char map_object_tail_region_action_flags_offset[
        offsetof(MapObjectTailRegionAction, operation_flags) == 2 ? 1 : -1];
typedef char map_object_tail_region_action_operand_offset[
        offsetof(MapObjectTailRegionAction, operand) == 3 ? 1 : -1];
typedef char map_object_tail_region_action_value_offset[
        offsetof(MapObjectTailRegionAction, assigned_value) == 4 ? 1 : -1];

typedef struct MapObjectTailSceneInspect {
    u8 region_width;
    u8 region_depth;
    u16 transition_image_id;
    u8 unused_3c[4];
} MapObjectTailSceneInspect;
typedef char map_object_tail_scene_inspect_size[
        sizeof(MapObjectTailSceneInspect) == 8 ? 1 : -1];
typedef char map_object_tail_scene_inspect_image_offset[
        offsetof(MapObjectTailSceneInspect, transition_image_id) == 2 ? 1 : -1];

typedef struct MapObjectTailGoldReward {
    u8 event_mask;
    u8 unused_39;
    u16 gold_amount;
    u8 unused_3c[4];
} MapObjectTailGoldReward;
typedef char map_object_tail_gold_reward_size[
        sizeof(MapObjectTailGoldReward) == 8 ? 1 : -1];
typedef char map_object_tail_gold_reward_amount_offset[
        offsetof(MapObjectTailGoldReward, gold_amount) == 2 ? 1 : -1];

typedef struct MapObjectTailAnimated {
    u8 radius_x;
    u8 radius_z;
    u8 depth_code;
    u8 lighting_flags;
    u8 blend_mode;
    u8 unused_3d;
    u16 unused_3e;
} MapObjectTailAnimated;
typedef char map_object_tail_animated_size[
        sizeof(MapObjectTailAnimated) == 8 ? 1 : -1];

typedef struct MapObjectTailAmbientSound {
    u8 region_width;
    u8 region_depth;
    u8 sound_id;
    u8 maximum_volume;
    u8 audible_radius_code;
    u8 vertical_attenuation_flags;
    u16 repeat_delay_units;
} MapObjectTailAmbientSound;
typedef char map_object_tail_ambient_sound_size[
        sizeof(MapObjectTailAmbientSound) == 8 ? 1 : -1];
typedef char map_object_tail_ambient_sound_id_offset[
        offsetof(MapObjectTailAmbientSound, sound_id) == 2 ? 1 : -1];
typedef char map_object_tail_ambient_repeat_delay_offset[
        offsetof(MapObjectTailAmbientSound, repeat_delay_units) == 6 ? 1 : -1];

typedef struct MapObjectTailCellCopy {
    u8 marker_id;
    u8 destination_x;
    u8 destination_z;
    u8 source_x;
    u8 source_z;
    u8 linked_object_index;
    u16 unused_3e;
} MapObjectTailCellCopy;
typedef char map_object_tail_cell_copy_size[
        sizeof(MapObjectTailCellCopy) == 8 ? 1 : -1];
typedef char map_object_tail_cell_copy_destination_offset[
        offsetof(MapObjectTailCellCopy, destination_x) == 1 ? 1 : -1];
typedef char map_object_tail_cell_copy_source_offset[
        offsetof(MapObjectTailCellCopy, source_x) == 3 ? 1 : -1];
typedef char map_object_tail_cell_copy_link_offset[
        offsetof(MapObjectTailCellCopy, linked_object_index) == 5 ? 1 : -1];

typedef struct MapObjectTailCellCopyToggle {
    MapObjectCellCopyMode transition_mode;
    u8 marker_id;
    u8 destination_x;
    u8 destination_z;
    u8 source_x;
    u8 source_z;
    u8 width;
    u8 height;
} MapObjectTailCellCopyToggle;
typedef char map_object_tail_cell_copy_toggle_cell_copy_size[
        sizeof(MapObjectTailCellCopyToggle) == 8 ? 1 : -1];
typedef char map_object_tail_cell_copy_toggle_mode_offset[
        offsetof(MapObjectTailCellCopyToggle, transition_mode) == 0 ? 1 : -1];
typedef char map_object_tail_cell_copy_toggle_marker_offset[
        offsetof(MapObjectTailCellCopyToggle, marker_id) == 1 ? 1 : -1];
typedef char map_object_tail_cell_copy_toggle_source_offset[
        offsetof(MapObjectTailCellCopyToggle, source_x) == 4 ? 1 : -1];
typedef char map_object_tail_cell_copy_toggle_width_offset[
        offsetof(MapObjectTailCellCopyToggle, width) == 6 ? 1 : -1];

typedef struct MapObjectTailLayerFade {
    u8 marker_id;
    u8 unused_39;
    u16 delay_frames;
    u16 spawn_sequence;
    u8 unused_3e[2];
} MapObjectTailLayerFade;
typedef char map_object_tail_layer_fade_layer_fade_size[
        sizeof(MapObjectTailLayerFade) == 8 ? 1 : -1];
typedef char map_object_tail_layer_fade_marker_offset[
        offsetof(MapObjectTailLayerFade, marker_id) == 0 ? 1 : -1];
typedef char map_object_tail_layer_fade_delay_offset[
        offsetof(MapObjectTailLayerFade, delay_frames) == 2 ? 1 : -1];

typedef struct MapObjectTailPatternGate {
    u8 marker_id;
    u8 center_x;
    u8 center_z;
    u8 region_width;
    u8 region_depth;
    u8 depth_code;
    u8 pattern_flags;
    u8 unused_3f;
} MapObjectTailPatternGate;
typedef char map_object_tail_pattern_gate_pattern_size[
        sizeof(MapObjectTailPatternGate) == 8 ? 1 : -1];
typedef char map_object_tail_pattern_gate_marker_offset[
        offsetof(MapObjectTailPatternGate, marker_id) == 0 ? 1 : -1];
typedef char map_object_tail_pattern_gate_region_width_offset[
        offsetof(MapObjectTailPatternGate, region_width) == 3 ? 1 : -1];
typedef char map_object_tail_pattern_gate_pattern_flags_offset[
        offsetof(MapObjectTailPatternGate, pattern_flags) == 6 ? 1 : -1];

typedef struct MapObjectTailCollisionProbe {
    u8 marker_trigger_state;
    u8 damage_multiplier_tenths;
    u8 phase_step_code;
    u8 camera_region_width;
    u8 camera_region_depth;
    u8 marker_id;
    u16 unused_3e;
} MapObjectTailCollisionProbe;
typedef char map_object_tail_collision_probe_size[
        sizeof(MapObjectTailCollisionProbe) == 8 ? 1 : -1];
typedef char map_object_tail_collision_probe_trigger_offset[
        offsetof(MapObjectTailCollisionProbe, marker_trigger_state) == 0 ? 1 : -1];
typedef char map_object_tail_collision_damage_offset[
        offsetof(MapObjectTailCollisionProbe, damage_multiplier_tenths) == 1 ? 1 : -1];
typedef char map_object_tail_collision_region_offset[
        offsetof(MapObjectTailCollisionProbe, camera_region_width) == 3 ? 1 : -1];
typedef char map_object_tail_collision_marker_offset[
        offsetof(MapObjectTailCollisionProbe, marker_id) == 5 ? 1 : -1];

typedef struct MapObjectTailLinkedProperty {
    u8 marker_id;
    u8 unused_39;
    u16 linked_object_index;
    u8 unused_3c[3];
    NotificationId default_notification;
} MapObjectTailLinkedProperty;
typedef char map_object_tail_linked_property_size[
        sizeof(MapObjectTailLinkedProperty) == 8 ? 1 : -1];
typedef char map_object_tail_linked_property_index_offset[
        offsetof(MapObjectTailLinkedProperty, linked_object_index) == 2 ? 1 : -1];

typedef struct MapObjectTailSwitch {
    MapObjectTransitionMode transition_mode;
    u8 completion_marker;
    u8 unused_3a[6];
} MapObjectTailSwitch;
typedef char map_object_tail_switch_size[
        sizeof(MapObjectTailSwitch) == 8 ? 1 : -1];
typedef char map_object_tail_switch_mode_offset[
        offsetof(MapObjectTailSwitch, transition_mode) == 0 ? 1 : -1];
typedef char map_object_tail_switch_marker_offset[
        offsetof(MapObjectTailSwitch, completion_marker) == 1 ? 1 : -1];

typedef struct MapObjectTailScaleLink {
    u8 scale_step_code;
    u8 unused_39;
    u16 linked_object_index;
    u32 unused_3c;
} MapObjectTailScaleLink;
typedef char map_object_tail_scale_link_size[
        sizeof(MapObjectTailScaleLink) == 8 ? 1 : -1];
typedef char map_object_tail_scale_step_offset[
        offsetof(MapObjectTailScaleLink, scale_step_code) == 0 ? 1 : -1];
typedef char map_object_tail_scale_link_index_offset[
        offsetof(MapObjectTailScaleLink, linked_object_index) == 2 ? 1 : -1];

typedef struct MapObjectTailEventImage {
    u16 image_index;
    u8 unused_3a[6];
} MapObjectTailEventImage;

typedef struct MapObjectTailMarker {
    u8 marker_id;
    u8 action_specific_bytes[7];
} MapObjectTailMarker;
typedef char map_object_tail_marker_size[
        sizeof(MapObjectTailMarker) == 8 ? 1 : -1];
typedef char map_object_tail_marker_id_offset[
        offsetof(MapObjectTailMarker, marker_id) == 0 ? 1 : -1];

typedef struct MapObjectTailInitialRotation {
    u8 event_mask;
    u8 stationary;
    u8 rotation_x_code;
    u8 rotation_y_code;
    u8 rotation_z_code;
    u8 unused_3d[3];
} MapObjectTailInitialRotation;
typedef char map_object_tail_initial_rotation_size[
        sizeof(MapObjectTailInitialRotation) == 8 ? 1 : -1];
typedef char map_object_tail_initial_rotation_x_offset[
        offsetof(MapObjectTailInitialRotation, rotation_x_code) == 2 ? 1 : -1];
typedef char map_object_tail_initial_rotation_z_offset[
        offsetof(MapObjectTailInitialRotation, rotation_z_code) == 4 ? 1 : -1];

typedef struct MapObjectTailEventEffect {
    EnumStorage<ObjectId, u8> pending_event_command;
    u8 effect_object_index;
    u8 linked_object_flag_mask;
    u8 linked_object_index;
    u8 unused_3c[4];
} MapObjectTailEventEffect;
typedef char map_object_tail_event_effect_size[
        sizeof(MapObjectTailEventEffect) == 8 ? 1 : -1];
typedef char map_object_tail_event_command_offset[
        offsetof(MapObjectTailEventEffect, pending_event_command) == 0 ? 1 : -1];
typedef char map_object_tail_event_effect_index_offset[
        offsetof(MapObjectTailEventEffect, effect_object_index) == 1 ? 1 : -1];
typedef char map_object_tail_event_linked_mask_offset[
        offsetof(MapObjectTailEventEffect, linked_object_flag_mask) == 2 ? 1 : -1];
typedef char map_object_tail_event_linked_index_offset[
        offsetof(MapObjectTailEventEffect, linked_object_index) == 3 ? 1 : -1];

typedef char map_object_tail_event_image_size[
        sizeof(MapObjectTailEventImage) == 8 ? 1 : -1];
typedef char map_object_tail_event_image_offset[
        offsetof(MapObjectTailEventImage, image_index) == 0 ? 1 : -1];

typedef struct MapObjectTailScatteredEffect {
    u8 event_mask;
    u8 unused_39;
    u16 effect_id;
    u16 spawn_sequence;
    u16 motion_velocity;
} MapObjectTailScatteredEffect;
typedef char map_object_tail_scattered_effect_size[
        sizeof(MapObjectTailScatteredEffect) == 8 ? 1 : -1];
typedef char map_object_tail_scattered_effect_id_offset[
        offsetof(MapObjectTailScatteredEffect, effect_id) == 2 ? 1 : -1];

typedef union MapObjectTailParams {
    MapObjectTailFields fields;
    MapObjectTailNotification notification;
    MapObjectTailTransition transition;
    MapObjectTailResourceTrigger resource_trigger;
    MapObjectTailRegionAction region_action;
    MapObjectTailSceneInspect scene_inspect;
    MapObjectTailGoldReward gold_reward;
    MapObjectTailAnimated animated;
    MapObjectTailAmbientSound ambient_sound;
    MapObjectTailCellCopy cell_copy;
    MapObjectTailCellCopyToggle cell_copy_toggle;
    MapObjectTailLayerFade layer_fade;
    MapObjectTailPatternGate pattern_gate;
    MapObjectTailCollisionProbe collision_probe;
    MapObjectTailLinkedProperty linked_property;
    MapObjectTailSwitch switch_state;
    MapObjectTailScaleLink scale_link;
    MapObjectTailEventImage event_image;
    MapObjectTailMarker marker;
    MapObjectTailInitialRotation initial_rotation;
    MapObjectTailEventEffect event_effect;
    MapObjectTailScatteredEffect scattered_effect;
    u32 reset_words[2];
    MapObjectTailCopyWords placement;
} MapObjectTailParams;
typedef char map_object_tail_params_size[sizeof(MapObjectTailParams) == 8 ? 1 : -1];

typedef struct MapObjectTail {
    PoolRecord *animation_cache;
    MapObjectTailParams params;
} MapObjectTail;
typedef char map_object_tail_size[sizeof(MapObjectTail) == 12 ? 1 : -1];

enum {
    MAP_OBJECT_REACTION_ROTATE = 0,
    MAP_OBJECT_REACTION_ARMED = 1,
    MAP_OBJECT_REACTION_TRIGGERED = 5
};

typedef struct MapObjectRecord40 {
    s8 travel_direction;
    u8 reaction_mode;
    u8 reaction_delay_frames;
    u8 unused_03;
    s16 pitch;
    s16 yaw;
    u8 unused_08[2];
    s16 rumble_phase;
    SVECTOR reaction_rotation_vector;
    VECTOR previous_waypoint;
    VECTOR waypoint;
    u8 unused_34[4];
    s16 reaction_rotation_scale_q15;
    s16 waypoint_heading;
} MapObjectRecord40;
typedef char map_object_record40_size[sizeof(MapObjectRecord40) == 0x3c ? 1 : -1];
typedef char map_object_record40_waypoint_offset[
        offsetof(MapObjectRecord40, waypoint) == 0x24 ? 1 : -1];
typedef char map_object_record40_reaction_mode_offset[
        offsetof(MapObjectRecord40, reaction_mode) == 0x01 ? 1 : -1];
typedef char map_object_record40_rotation_vector_offset[
        offsetof(MapObjectRecord40, reaction_rotation_vector) == 0x0c ? 1 : -1];
typedef char map_object_record40_rotation_scale_offset[
        offsetof(MapObjectRecord40, reaction_rotation_scale_q15) == 0x38 ? 1 : -1];

enum {
    MAP_OBJECT_HINGE_PASSABLE = 24,
    MAP_OBJECT_HINGE_OPEN_LAST = 31,
    MAP_OBJECT_HINGE_OPEN_END = 32,
    MAP_OBJECT_HINGE_HOLD_FIRST = 280,
    MAP_OBJECT_HINGE_CLOSE_FIRST = 300,
    MAP_OBJECT_HINGE_CLOSE_END = 332,
    MAP_OBJECT_HINGE_IDLE = 999
};

typedef struct MapObjectHingeMotion {
    u16 progress_ticks;
    u16 base_yaw;
} MapObjectHingeMotion;
typedef char map_object_hinge_motion_size[
        sizeof(MapObjectHingeMotion) == 4 ? 1 : -1];

typedef struct MapObjectOffsetMotionState {
    u8 elapsed_frames;
} MapObjectOffsetMotionState;

typedef struct MapObjectResourceOffsets {
    s8 offset_x;
    s8 offset_z;
    s8 offset_y;
} MapObjectResourceOffsets;

typedef struct MapObjectLayerFadeState {
    u16 delay_frames_left;
    MapLayerMask original_layer_mask;
} MapObjectLayerFadeState;
typedef char map_object_layer_fade_state_size[
        sizeof(MapObjectLayerFadeState) == 4 ? 1 : -1];

typedef struct MapObjectSavedLayerState {
    MapLayerMask layer_mask;
} MapObjectSavedLayerState;

typedef union MapObjectActionScratch {
    MapObjectRecord40 *record;
    u32 raw;
    s32 bob_base_y;
    u32 next_sound_frame;
    u8 trigger_latch;
    u16 object_index;
    s16 angular_velocity_x;
    u16 movement_frames_left;
    MapObjectHingeMotion hinge;
    MapObjectOffsetMotionState offset_motion;
    MapObjectResourceOffsets resource_offsets;
    MapObjectLayerFadeState layer_fade;
    MapObjectSavedLayerState saved_layer;
} MapObjectActionScratch;

typedef char map_object_extra40_size[sizeof(MapObjectActionScratch) == 4 ? 1 : -1];

typedef struct MapObject {
    MapLayerMask layer_mask;
    AnimationClip asset_clip_selector;
    RenderQueueMode render_queue_mode;
    MapObjectFlags collision_flags;
    MapObjectOperation action;
    LightingIndex lighting_override_index;
    EnumStorage<ObjectId, u16> object_id;
    u16 action_timer;
    u16 phase_q12;
    u16 collision_height;
    s16 render_depth_offset;
    u16 lighting_blend_q12;
    VECTOR position;
    SVECTOR rotation;
    SVECTOR scale;
    MapObjectTail tail;
    MapObjectActionScratch action_scratch;
} MapObject;

typedef char map_object_size[sizeof(MapObject) == 0x44 ? 1 : -1];
typedef char map_object_asset_clip_selector_offset[
        offsetof(MapObject, asset_clip_selector) == 1 ? 1 : -1];
typedef char map_object_action_offset[offsetof(MapObject, action) == 4 ? 1 : -1];
typedef char map_object_render_queue_mode_offset[
        offsetof(MapObject, render_queue_mode) == 2 ? 1 : -1];
typedef char map_object_lighting_override_index_offset[
        offsetof(MapObject, lighting_override_index) == 5 ? 1 : -1];
typedef char map_object_action_timer_offset[offsetof(MapObject, action_timer) == 8 ? 1 : -1];
typedef char map_object_phase_q12_offset[
        offsetof(MapObject, phase_q12) == 0x0a ? 1 : -1];
typedef char map_object_collision_height_offset[
        offsetof(MapObject, collision_height) == 0x0c ? 1 : -1];
typedef char map_object_lighting_blend_q12_offset[
        offsetof(MapObject, lighting_blend_q12) == 0x10 ? 1 : -1];
typedef char map_object_position_offset[offsetof(MapObject, position) == 0x14 ? 1 : -1];
typedef char map_object_rotation_offset[offsetof(MapObject, rotation) == 0x24 ? 1 : -1];
typedef char map_object_scale_offset[offsetof(MapObject, scale) == 0x2c ? 1 : -1];
typedef char map_object_tail_offset[offsetof(MapObject, tail) == 0x34 ? 1 : -1];
typedef char map_object_spawn_sequence_offset[
        offsetof(MapObject, tail.params.fields.spawn_sequence) == 0x3c ? 1 : -1];
typedef char map_object_record40_offset[
        offsetof(MapObject, action_scratch) == 0x40 ? 1 : -1];
typedef char map_object_offset_motion_elapsed_offset[
        offsetof(MapObject, action_scratch.offset_motion.elapsed_frames) == 0x40 ? 1 : -1];
typedef char map_object_saved_layer_mask_offset[
        offsetof(MapObject, action_scratch.saved_layer.layer_mask) == 0x40 ? 1 : -1];
typedef char map_object_resource_offset_x_offset[
        offsetof(MapObject, action_scratch.resource_offsets.offset_x) == 0x40 ? 1 : -1];
typedef char map_object_resource_offset_z_offset[
        offsetof(MapObject, action_scratch.resource_offsets.offset_z) == 0x41 ? 1 : -1];
typedef char map_object_resource_offset_y_offset[
        offsetof(MapObject, action_scratch.resource_offsets.offset_y) == 0x42 ? 1 : -1];
typedef char map_object_layer_fade_delay_offset[
        offsetof(MapObject, action_scratch.layer_fade.delay_frames_left) == 0x40 ? 1 : -1];
typedef char map_object_layer_fade_mask_offset[
        offsetof(MapObject, action_scratch.layer_fade.original_layer_mask) == 0x42 ? 1 : -1];

typedef struct MapObjectStateGame {
    MapObjectTemplate templates[MAP_OBJECT_TEMPLATE_CAPACITY];
    MapObject objects[MAP_OBJECT_CAPACITY];
    u8 unused_8730[4];
    MapObjectTemplate *current_template;
    MapObject *current_collision_object;
    u8 unused_873c[2];
    u16 next_spawn_sequence;
    u16 definition_drop_sequence;
    u16 placement_drop_sequence;
} MapObjectStateGame;

typedef char map_object_state_size[sizeof(MapObjectStateGame) == 0x8744 ? 1 : -1];
typedef char map_object_state_objects_offset[offsetof(MapObjectStateGame, objects) == 0x1e00 ? 1 : -1];
typedef char map_object_state_current_template_offset[
        offsetof(MapObjectStateGame, current_template) == 0x8734 ? 1 : -1];
typedef char map_object_state_current_collision_offset[
        offsetof(MapObjectStateGame, current_collision_object) == 0x8738 ? 1 : -1];
typedef char map_object_state_counter_873e_offset[
        offsetof(MapObjectStateGame, next_spawn_sequence) == 0x873e ? 1 : -1];
typedef char map_object_state_counter_8742_offset[
        offsetof(MapObjectStateGame, placement_drop_sequence) == 0x8742 ? 1 : -1];

extern MapObjectStateGame map_objects_slots;

void map_object_start_action_if_idle(MapObject *object, MapObjectOperation action);
void map_object_initialize_from_placements(const MapObjectPlacement *placements);
s32 map_object_find_collision_at_point(s32 x, s32 y, s32 z, s32 radius, s32 height);
MapObject *map_object_effect_pool_acquire(s32 first_index, s32 count, s32 sequence);
AudioPlaybackResult map_object_play_spatial_sound(MapObject *object, s32 sound);
void map_object_reset(MapObject *object);
void map_object_pool_reset(void);
void map_object_set_property(s32 index, MapObjectProperty property, ...);
void map_object_set_cell_marker(MapObject *object, MapCellMarkerMode mode, u8 marker);
void map_object_apply_marker_signal(u8 identifier);
MapObjectMarkerCheck map_object_check_and_consume_marker(MapObject *object, s32 marker);
b32 player_camera_within_map_region(s32 x, s32 z, s32 width, s32 depth, s32 height);
b32 map_object_step_offset_motion(MapObject *source, MapObject *target,
                                  SVECTOR *start_offset, SVECTOR *end_offset,
                                  b32 brighten, s32 duration);
void map_object_sample_world_vertex(MapObject *object, s32 vertex_index, VECTOR *result);
void map_object_spawn_scattered_effect(u16 effect_id, const VECTOR *origin,
                                       s32 height_offset);

void map_object_spawn_effect(MapObjectDropSource source, ObjectId object_id,
                             const VECTOR *position, s32 height_offset);
void map_object_update_actions(void);
void map_object_refresh_cell_markers(MapCellMarkerMode mode);
s32 map_object_find_interaction_target(s32 first_index, const VECTOR *position, s32 radius,
                                       s32 point_height, s32 angle, s32 tolerance);

#endif
