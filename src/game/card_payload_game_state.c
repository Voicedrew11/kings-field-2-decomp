#include <kf/game/event_stream.h>
#include <kf/game/game.h>
#include <kf/lib/null.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/menu.h>
#include <kf/lib/math.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/collision_cache.h>
#include <kf/game/effect.h>
#include <kf/game/notify.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <psyq/sdk.h>
#include <psyq/pad.h>
#include <kf/game/card.h>
#include <kf/game/card_payload.h>
#include <psyq/libc.h>

void card_payload_capture_game_state(u8 *buffer)
{
    CardSavePayload *payload = (CardSavePayload *)buffer;
    CardPlayerSnapshot *saved = &payload->player;
    u8 *magic_flag = payload->magic_menu_available;
    MagicRecord *magic_record = effect_status.magic_records;
    s32 i;

    memcpy((void *)buffer, (const void *)asset_status.active_resource_ids,
        sizeof asset_status.active_resource_ids);
    memcpy((void *)&payload->camera_position, (const void *)&cur_avatar_status.camera_position,
        sizeof payload->camera_position);
    memcpy((void *)(buffer + CARD_SAVE_ROTATION_OFFSET),
           (const void *)&cur_avatar_status.camera_rotation_target, sizeof cur_avatar_status.camera_rotation_target);

    saved->experience = cur_avatar_status.experience;
    saved->next_level_experience = cur_avatar_status.next_level_experience;
    saved->gold = cur_avatar_status.gold;
    saved->map_layer_index = cur_avatar_status.map_layer_index;
    saved->vitals.maximum_hp = cur_avatar_status.vitals.maximum_hp;
    saved->vitals.current_hp = cur_avatar_status.vitals.current_hp;
    saved->vitals.maximum_mp = cur_avatar_status.vitals.maximum_mp;
    saved->vitals.current_mp = cur_avatar_status.vitals.current_mp;
    saved->base_physical_power = cur_avatar_status.base_physical_power;
    saved->base_magic = cur_avatar_status.base_magic;
    saved->physical_power_training = cur_avatar_status.physical_power_training;
    saved->magic_training = cur_avatar_status.magic_training;
    saved->poison_timer = cur_avatar_status.poison_timer;
    saved->curse_strength = cur_avatar_status.curse_strength;
    saved->curse_phase_limit = cur_avatar_status.curse_phase_limit;
    saved->darkness_phase = cur_avatar_status.darkness_phase;
    saved->darkness_phase_limit = cur_avatar_status.darkness_phase_limit;
    saved->slow_timer = cur_avatar_status.slow_timer;
    saved->paralysis_timer = cur_avatar_status.paralysis_timer;
    saved->defense_boost_timer = cur_avatar_status.defense_boost_timer;
    saved->attack_boost_timer = cur_avatar_status.attack_boost_timer;
    saved->magic_tint_phase = cur_avatar_status.magic_tint_phase;
    saved->magic_tint_phase_limit = cur_avatar_status.magic_tint_phase_limit;
    saved->map_marker_visual_effect_timer = cur_avatar_status.map_marker_visual_effect_timer;
    saved->full_mp_timer = cur_avatar_status.full_mp_timer;
    saved->magic_boost_timer = cur_avatar_status.magic_boost_timer;
    saved->level = cur_avatar_status.level;
    saved->unused_09 = cur_avatar_status.unused_09;
    saved->equipped_ids[0] = cur_avatar_status.equipped_head_id;
    saved->equipped_ids[1] = cur_avatar_status.equipped_body_id;
    saved->equipped_ids[2] = cur_avatar_status.equipped_arm_id;
    saved->equipped_ids[3] = cur_avatar_status.equipped_leg_id;
    saved->equipped_ids[4] = cur_avatar_status.equipped_shield_id;
    saved->equipped_ids[5] = cur_avatar_status.equipped_accessory_id;
    saved->equipped_ids[6] = cur_avatar_status.equipped_extra_id;
    saved->primary_magic_shortcut_id = cur_avatar_status.primary_magic_shortcut_id;
    saved->secondary_magic_shortcut_id = cur_avatar_status.secondary_magic_shortcut_id;
    saved->secondary_item_shortcut_id = cur_avatar_status.secondary_item_shortcut_id;
    saved->equipped_weapon_id = cur_avatar_status.equipped_weapon_id;
    saved->audio_effects_enabled = cur_avatar_status.audio_effects_enabled;
    saved->audio_music_enabled = cur_avatar_status.audio_music_enabled;
    saved->hud_gauges_enabled = cur_avatar_status.hud_gauges_enabled;
    saved->compass_enabled = cur_avatar_status.compass_enabled;
    saved->item_preview_enabled = cur_avatar_status.item_preview_enabled;
    saved->walking_bob_enabled = cur_avatar_status.walking_bob_enabled;

    for (i = 63; i != -1; --i) {
        *magic_flag++ = magic_record->menu_available;
        ++magic_record;
    }
    memcpy((void *)payload->game_counters, (const void *)event_item_counters_table,
        sizeof payload->game_counters);
    memcpy((void *)payload->event_control, (const void *)cur_evt_state.control.bytes,
        sizeof payload->event_control);
    memcpy((void *)payload->event_arena, (const void *)cur_evt_state.arena.bytes,
        sizeof payload->event_arena);
    memcpy((void *)payload->saved_event_offsets, (const void *)cur_evt_state.saved_offsets,
        sizeof payload->saved_event_offsets);
}

void card_payload_restore_game_state(const u8 *buffer)
{
    const CardSavePayload *payload = (const CardSavePayload *)buffer;
    const CardPlayerSnapshot *saved = &payload->player;
    const u8 *magic_flag = payload->magic_menu_available;
    MagicRecord *magic_record = effect_status.magic_records;
    s32 i;

    memcpy((void *)asset_status.active_resource_ids, (const void *)buffer,
        sizeof asset_status.active_resource_ids);
    asset_status.active_resource_ids[RESOURCE_SLOT_TMD] = asset_status.active_resource_ids[RESOURCE_SLOT_MAP_REGION];
    asset_status.active_resource_ids[RESOURCE_SLOT_TIM] = asset_status.active_resource_ids[RESOURCE_SLOT_MAP_REGION];
    asset_status.active_resource_ids[RESOURCE_SLOT_VAB] = asset_status.active_resource_ids[RESOURCE_SLOT_MAP_REGION];
    asset_status.active_resource_ids[RESOURCE_SLOT_SEQUENCE] = asset_status.active_resource_ids[RESOURCE_SLOT_MAP_REGION];
    memcpy((void *)&cur_avatar_status.camera_position, (const void *)&payload->camera_position,
        sizeof cur_avatar_status.camera_position);
    memcpy((void *)&cur_avatar_status.camera_rotation_target,
           (const void *)(buffer + CARD_SAVE_ROTATION_OFFSET), sizeof cur_avatar_status.camera_rotation_target);

    cur_avatar_status.experience = saved->experience;
    cur_avatar_status.next_level_experience = saved->next_level_experience;
    cur_avatar_status.gold = saved->gold;
    cur_avatar_status.map_layer_index = saved->map_layer_index;
    cur_avatar_status.vitals.maximum_hp = saved->vitals.maximum_hp;
    cur_avatar_status.vitals.current_hp = saved->vitals.current_hp;
    cur_avatar_status.vitals.maximum_mp = saved->vitals.maximum_mp;
    cur_avatar_status.vitals.current_mp = saved->vitals.current_mp;
    cur_avatar_status.base_physical_power = saved->base_physical_power;
    cur_avatar_status.base_magic = saved->base_magic;
    cur_avatar_status.physical_power_training = saved->physical_power_training;
    cur_avatar_status.magic_training = saved->magic_training;
    cur_avatar_status.poison_timer = saved->poison_timer;
    cur_avatar_status.curse_strength = saved->curse_strength;
    cur_avatar_status.curse_phase_limit = saved->curse_phase_limit;
    cur_avatar_status.darkness_phase = saved->darkness_phase;
    cur_avatar_status.darkness_phase_limit = saved->darkness_phase_limit;
    cur_avatar_status.slow_timer = saved->slow_timer;
    cur_avatar_status.paralysis_timer = saved->paralysis_timer;
    cur_avatar_status.defense_boost_timer = saved->defense_boost_timer;
    cur_avatar_status.attack_boost_timer = saved->attack_boost_timer;
    cur_avatar_status.magic_tint_phase = saved->magic_tint_phase;
    cur_avatar_status.magic_tint_phase_limit = saved->magic_tint_phase_limit;
    cur_avatar_status.map_marker_visual_effect_timer = saved->map_marker_visual_effect_timer;
    cur_avatar_status.full_mp_timer = saved->full_mp_timer;
    cur_avatar_status.magic_boost_timer = saved->magic_boost_timer;
    cur_avatar_status.level = saved->level;
    cur_avatar_status.unused_09 = saved->unused_09;
    cur_avatar_status.equipped_head_id = saved->equipped_ids[0];
    cur_avatar_status.equipped_body_id = saved->equipped_ids[1];
    cur_avatar_status.equipped_arm_id = saved->equipped_ids[2];
    cur_avatar_status.equipped_leg_id = saved->equipped_ids[3];
    cur_avatar_status.equipped_shield_id = saved->equipped_ids[4];
    cur_avatar_status.equipped_accessory_id = saved->equipped_ids[5];
    cur_avatar_status.equipped_extra_id = saved->equipped_ids[6];
    cur_avatar_status.primary_magic_shortcut_id = saved->primary_magic_shortcut_id;
    cur_avatar_status.secondary_magic_shortcut_id = saved->secondary_magic_shortcut_id;
    cur_avatar_status.secondary_item_shortcut_id = saved->secondary_item_shortcut_id;
    cur_avatar_status.equipped_weapon_id = saved->equipped_weapon_id;
    cur_avatar_status.audio_effects_enabled = saved->audio_effects_enabled;
    cur_avatar_status.audio_music_enabled = saved->audio_music_enabled;
    cur_avatar_status.hud_gauges_enabled = saved->hud_gauges_enabled;
    cur_avatar_status.compass_enabled = saved->compass_enabled;
    cur_avatar_status.item_preview_enabled = saved->item_preview_enabled;
    cur_avatar_status.walking_bob_enabled = saved->walking_bob_enabled;

    for (i = 63; i != -1; --i) {
        magic_record->menu_available = *magic_flag++;
        ++magic_record;
    }
    memcpy((void *)event_item_counters_table, (const void *)payload->game_counters,
        sizeof payload->game_counters);
    memcpy((void *)cur_evt_state.control.bytes, (const void *)payload->event_control,
        sizeof payload->event_control);
    memcpy((void *)cur_evt_state.arena.bytes, (const void *)payload->event_arena,
        sizeof payload->event_arena);
    memcpy((void *)cur_evt_state.saved_offsets, (const void *)payload->saved_event_offsets,
        sizeof payload->saved_event_offsets);
}
