#ifndef GAME_CARD_PAYLOAD_H
#define GAME_CARD_PAYLOAD_H

#include <kf/lib/offsetof.h>
#include <kf/game/card.h>
#include <kf/game/player.h>

enum {
    CARD_SAVE_ROTATION_OFFSET = 14820
};

/* The payload's odd byte offsets are part of the on-card format. The
 * unassigned bytes are left zero by the card writer. */
typedef struct CardPlayerSnapshot {
    s32 experience;
    s32 next_level_experience;
    u32 gold;
    u16 map_layer_index;
    PlayerVitals vitals;
    u16 base_physical_power;
    u16 base_magic;
    u16 physical_power_training;
    u16 magic_training;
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
    u8 unused_3a[8];
    u8 level;
    u8 unused_09;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_ids[7];
    EffectKind primary_magic_shortcut_id;
    EffectKind secondary_magic_shortcut_id;
    KF_ENUM_STORAGE(ObjectId, u8) secondary_item_shortcut_id;
    KF_ENUM_STORAGE(ObjectId, u8) equipped_weapon_id;
    PlayerOption audio_effects_enabled;
    PlayerOption audio_music_enabled;
    PlayerOption hud_gauges_enabled;
    PlayerOption compass_enabled;
    PlayerOption item_preview_enabled;
    PlayerOption walking_bob_enabled;
} CardPlayerSnapshot;

typedef struct CardSavePayload {
    u8 active_resource_ids[5];
    u8 event_control[0x100];
    u8 event_arena[0x3800];
    u8 unused_3905;
    u16 saved_event_offsets[10];
    u8 game_counters[0x78];
    u8 magic_menu_available[64];
    u8 unused_39d2[2];
    VECTOR camera_position;
    PlayerViewRotation camera_rotation_target;
    CardPlayerSnapshot player;
    u8 unused_tail[444];
} CardSavePayload;

typedef char card_snapshot_level_offset[
        offsetof(CardPlayerSnapshot, level) == 66 ? 1 : -1];
typedef char card_snapshot_size[sizeof(CardPlayerSnapshot) == 88 ? 1 : -1];
typedef char card_save_control_offset[
        offsetof(CardSavePayload, event_control) == 5 ? 1 : -1];
typedef char card_save_arena_offset[
        offsetof(CardSavePayload, event_arena) == 261 ? 1 : -1];
typedef char card_save_offsets_offset[
        offsetof(CardSavePayload, saved_event_offsets) == 14598 ? 1 : -1];
typedef char card_save_counters_offset[
        offsetof(CardSavePayload, game_counters) == 14618 ? 1 : -1];
typedef char card_save_magic_offset[
        offsetof(CardSavePayload, magic_menu_available) == 14738 ? 1 : -1];
typedef char card_save_position_offset[
        offsetof(CardSavePayload, camera_position) == 14804 ? 1 : -1];
typedef char card_save_rotation_offset[
        offsetof(CardSavePayload, camera_rotation_target) ==
        CARD_SAVE_ROTATION_OFFSET ? 1 : -1];
typedef char card_save_player_offset[
        offsetof(CardSavePayload, player) == 14828 ? 1 : -1];
typedef char card_save_payload_size[
        sizeof(CardSavePayload) == CARD_PAYLOAD_BYTES ? 1 : -1];

#endif
