#include <kf/lib/null.h>
#include <kf/game/callback.h>
#include <kf/game/game.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/graphics.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/game/resources.h>
#include <kf/lib/math.h>
#include <psyq/pad.h>
#include <psyq/sdk.h>
#include <kf/game/actor.h>
#include <kf/game/animation.h>
#include <kf/game/collision_cache.h>
#include <kf/game/asset.h>
#include <kf/game/map_cell.h>
#include <psyq/libc.h>
#include <kf/game/audio.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/map_object.h>
#include <kf/game/menu.h>
#include <kf/game/pool.h>
#include <kf/lib/types.h>

void player_apply_map_object_reaction(MapObject *object);

PlayerMagicSpawnRecord player_magic_spawn_records[5] = {
    { {
          0, 0, 100, 0
      } },
    { {
          -1000, 0, 0, 46
      } },
    { {
          -2000, 0, -2000, 46
      } },
    { {
          1000, 0, 0, 46
      } },
    { {
          2000, 0, -2000, 46
      } }
};

SVECTOR player_magic_square_offsets[4] = {
    {
        -400, -400, 200, 0
    },
    {
        -400, 400, 200, 0
    },
    {
        400, -400, 200, 0
    },
    {
        400, 400, 200, 0
    }
};

PlayerMagicIdSequence player_magic_id_sequence = {
    {
        39, 40, 60, 66, 84, 86, 39, 40, 60, 66, 84, 86
    }
};

static RECT player_status_texture_row_0 = {
    0x240, 0x119, 16, 1
};
static RECT player_status_texture_row_1 = {
    0x240, 0x117, 16, 1
};
static RECT player_status_texture_row_2 = {
    0x240, 0x11a, 16, 1
};
static RECT player_status_texture_row_3 = {
    0x240, 0x118, 16, 1
};

static u16 player_magic_attack_masks[4];

/* Unreferenced: retail reserves an exported COMMON slot here that no retail
 * code reads or writes. Its type, purpose and original spelling are unknown;
 * the name fits PSYLINK's bucket order. */
u8 old_buf_6814[0x18];

PlayerLevelGrowth player_lv_grow_list[PLAYER_LEVEL_GROWTH_COUNT];

WeaponAssetBuffer player_weapon_asset_bufs;

/* Unreferenced: retail reserves an exported COMMON slot here that no retail
 * code reads or writes. Its type, purpose and original spelling are unknown;
 * the name fits PSYLINK's bucket order. */
u8 unref_82cdc[0x3800];

PlayerState cur_avatar_status;

WeaponRecordGame g_weapon_table[18];

MapWorkState pl_ext_7540;

void player_restore_equipment_effects(void)
{
    player_set_equipment_slot(OBJECT_NONE, EQUIPMENT_SLOT_NONE);
    player_equip_weapon(cur_avatar_status.equipped_weapon_id);
    player_reset_view();
    if (cur_avatar_status.defense_boost_timer != 0) {
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_DEFENSE_BOOST,
                                &cur_avatar_status.camera_position, NULL);
    }
    if (cur_avatar_status.attack_boost_timer != 0) {
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_ATTACK_BOOST,
                                &cur_avatar_status.camera_position, NULL);
    }
    player_recalculate_combat_stats();
}

enum {
    PLAYER_DAMAGE_Q16_HALF = 1 << 15,
    PLAYER_VIEW_TARGET_MAX_DISTANCE = 0x55f0,
    PLAYER_VIEW_TARGET_YAW_LIMIT = 0x200,
    PLAYER_VIEW_TARGET_PITCH_LIMIT = 0x200,
    /* EFFECT_KIND_EXPANDING_RING payload: max_scale, scale_step, radial_damage_parameter. */
    PLAYER_MAGIC_KIND2_MAX_SCALE = FIXED12_ONE,
    PLAYER_MAGIC_KIND2_SCALE_STEP = FIXED12_ONE / 16,
    PLAYER_MAGIC_KIND2_RADIAL_DAMAGE = FIXED12_ONE,
    PLAYER_VERTICAL_IMPACT_DIVISOR = 0x1ccf0,
    PLAYER_MAGIC_ATTACK_MASK_FULL = 0xffff,
    PLAYER_DARKNESS_PHASE_SCALE = 0xc00,
    PLAYER_DARKNESS_FILTER_ANGLE = 0xef9,
    PLAYER_MAGIC_TINT_PHASE_SCALE = 0xe10,
    PLAYER_PARALYSIS_OVERLAY_SCALE = 3 * FIXED12_ONE / 4,
    PLAYER_RESET_CAMERA_HEIGHT = 0x2480,
    PLAYER_RESET_CAMERA_X = 0x1e000,
    PLAYER_RESET_CAMERA_Z = 0x22000,
    PLAYER_RELOAD_OPTIONAL_RESOURCE = 0x43,
    PLAYER_STATUS_TEXTURE_X = 0x240,
    PLAYER_STATUS_TEXTURE_UPPER_Y = 0x103,
    PLAYER_STATUS_TEXTURE_LOWER_Y = 0x106,
    PLAYER_CURSE_PHASE_SCALE = 0xc00,
    PLAYER_CURSE_OVERLAY_RED = 0x46,
    PLAYER_CURSE_OVERLAY_GREEN = 0x46,
    PLAYER_MAGIC_LIMITING_BODY_FILTER_AMOUNT = 0x800
};

void player_reload_map_resources(s32 first, s32 second, s32 third, s32 fourth, s32 fifth, s32 optional_resource)
{
    cd_request_wait_idle();
    asset_status.active_resource_ids[RESOURCE_SLOT_MAP_REGION] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_TMD] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_TIM] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_VAB] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_SEQUENCE] = RESOURCE_ACTIVE_UNINITIALIZED;
    resource_request_transition(first, second, third,
                                RESOURCE_REQUEST_KEEP, RESOURCE_REQUEST_KEEP,
                                RESOURCE_OFFSET_NO_SHIFT, RESOURCE_OFFSET_NO_SHIFT,
                                RESOURCE_OFFSET_NO_SHIFT);
    do {
        cd_request_yield();
        resource_advance_transition();
    } while (asset_status.transition_active);
    cd_request_wait_idle();
    DrawSync(0);
    VSync(0);
    DrawSync(0);
    VSync(0);
    if (optional_resource != RESOURCE_REQUEST_KEEP) {
        resource_request_transition(RESOURCE_REQUEST_KEEP, RESOURCE_REQUEST_KEEP,
                                    optional_resource, RESOURCE_REQUEST_KEEP,
                                    RESOURCE_REQUEST_KEEP, RESOURCE_OFFSET_NO_SHIFT,
                                    RESOURCE_OFFSET_NO_SHIFT, RESOURCE_OFFSET_NO_SHIFT);
        do {
            cd_request_yield();
            resource_advance_transition();
        } while (asset_status.transition_active);
        cd_request_wait_idle();
        DrawSync(0);
        VSync(0);
        DrawSync(0);
        VSync(0);
    }

    player_sync_position_to_map();
    reset_collision_rows_and_overlay();
    render_frames_with_color_overlay(COLOR_OVERLAY_SUBTRACT | COLOR_OVERLAY_FRONT, FIXED12_ONE, FIXED12_ONE, 0);
    if (scene_display_sys.asset_registry_entries[MO_ON_DEMAND_MODEL_SLOT] == NULL) {
        resource_tmd_queue_read(RESOURCE_ARCHIVE_MO, MO_ON_DEMAND_MODEL_ENTRY, MO_ON_DEMAND_MODEL_SLOT);
    }
    cd_request_wait_idle();
    render_frames_with_color_overlay(COLOR_OVERLAY_SUBTRACT | COLOR_OVERLAY_FRONT, FIXED12_ONE, 0, -128);
    resource_request_transition(RESOURCE_REQUEST_KEEP, RESOURCE_REQUEST_KEEP,
                                RESOURCE_REQUEST_KEEP, fourth, fifth,
                                RESOURCE_OFFSET_NO_SHIFT, RESOURCE_OFFSET_NO_SHIFT,
                                RESOURCE_OFFSET_NO_SHIFT);
}

enum {
    PLAYER_VALUE_SCALE_BITS = 6
};

s32 player_charge_gain_for_rank(s32 value, s32 rank)
{
    s32 scaled = ((value << PLAYER_VALUE_SCALE_BITS) / (rank + 1)) + 1;
    if (scaled >= PLAYER_CHARGE_FULL) {
        return PLAYER_CHARGE_FULL;
    }
    return scaled;
}

void player_add_equipment_bonuses(KF_ENUM_PARAM(ObjectId, s32) item_id)
{
    const EquipmentRecord *record;

    if (item_id == OBJECT_NONE) {
        return;
    }
    record = &item_gear_recs[KF_ENUM_ENCODE(s32, item_id) - EQUIPMENT_RECORD_FIRST_ID];
    cur_avatar_status.combat_components[0] += record->bonus_components[0];
    cur_avatar_status.combat_components[1] += record->bonus_components[1];
    cur_avatar_status.combat_components[2] += record->bonus_components[2];
    cur_avatar_status.combat_components[3] += record->bonus_components[3];
    cur_avatar_status.combat_components[4] += record->bonus_components[4];
    cur_avatar_status.combat_components[5] += record->bonus_components[5];
    cur_avatar_status.combat_components[6] += record->bonus_components[6];
    cur_avatar_status.combat_components[7] += record->bonus_components[7];
    cur_avatar_status.combat_components[8] += record->bonus_components[8];
}

enum {
    PLAYER_CURSE_POWER_PENALTY = 20,
    PLAYER_STATUS_DEFENSE_BONUS = 50,
    PLAYER_STATUS_POWER_BONUS = 30,
    PLAYER_WEAPON_ATTACK_PENALTY = 10,
    PLAYER_BONUS_OVERFLOW_LIMIT = 0x7fff,
    PLAYER_POWER_CAP_THRESHOLD = PLAYER_POWER_MAX + 1
};

void player_recalculate_combat_stats(void)
{
    const WeaponRecordGame *weapon;
    s32 power;

    cur_avatar_status.attack_components[0] = 0;
    cur_avatar_status.attack_components[1] = 0;
    cur_avatar_status.attack_components[2] = 0;
    cur_avatar_status.attack_components[3] = 0;
    cur_avatar_status.attack_components[4] = 0;
    cur_avatar_status.attack_components[5] = 0;
    cur_avatar_status.attack_components[6] = 0;
    cur_avatar_status.attack_components[7] = 0;
    cur_avatar_status.combat_components[0] = 0;
    cur_avatar_status.combat_components[1] = 0;
    cur_avatar_status.combat_components[2] = 0;
    cur_avatar_status.combat_components[3] = 0;
    cur_avatar_status.combat_components[4] = 0;
    cur_avatar_status.combat_components[5] = 0;
    cur_avatar_status.combat_components[6] = 0;
    cur_avatar_status.combat_components[7] = 0;
    cur_avatar_status.combat_components[8] = 0;

    cur_avatar_status.physical_power = cur_avatar_status.base_physical_power;
    cur_avatar_status.magic = cur_avatar_status.base_magic;
    if (cur_avatar_status.curse_strength != 0) {
        power = cur_avatar_status.physical_power - PLAYER_CURSE_POWER_PENALTY;
        if (power < 0) {
            power = 0;
        }
        cur_avatar_status.physical_power = power;
    }

    if (cur_avatar_status.equipped_weapon_id != OBJECT_NONE) {
        weapon = &g_weapon_table[KF_ENUM_ENCODE(u8, cur_avatar_status.equipped_weapon_id)];
        cur_avatar_status.attack_components[0] += weapon->attack_components[0];
        cur_avatar_status.attack_components[1] += weapon->attack_components[1];
        cur_avatar_status.attack_components[2] += weapon->attack_components[2];
        cur_avatar_status.attack_components[3] += weapon->attack_components[3];
        cur_avatar_status.attack_components[4] += weapon->attack_components[4];
        cur_avatar_status.attack_components[5] += weapon->attack_components[5];
        cur_avatar_status.attack_components[6] += weapon->attack_components[6];
        cur_avatar_status.attack_components[7] += weapon->attack_components[7];
    }

    player_add_equipment_bonuses(cur_avatar_status.equipped_head_id);
    player_add_equipment_bonuses(cur_avatar_status.equipped_body_id);
    player_add_equipment_bonuses(cur_avatar_status.equipped_arm_id);
    player_add_equipment_bonuses(cur_avatar_status.equipped_leg_id);
    player_add_equipment_bonuses(cur_avatar_status.equipped_shield_id);
    player_add_equipment_bonuses(cur_avatar_status.equipped_accessory_id);
    player_add_equipment_bonuses(cur_avatar_status.equipped_extra_id);

    if (cur_avatar_status.defense_boost_timer != 0) {
        cur_avatar_status.combat_components[5] += PLAYER_STATUS_DEFENSE_BONUS;
    }
    if (cur_avatar_status.attack_boost_timer != 0) {
        cur_avatar_status.combat_components[1] += PLAYER_STATUS_POWER_BONUS;
        cur_avatar_status.combat_components[0] += PLAYER_STATUS_POWER_BONUS;
        cur_avatar_status.combat_components[2] += PLAYER_STATUS_POWER_BONUS;
    }
    if (cur_avatar_status.magic_boost_timer != 0) {
        cur_avatar_status.magic += PLAYER_STATUS_POWER_BONUS;
    }

    if (cur_avatar_status.equipped_weapon_id == ITEM_SHIDEN) {
        cur_avatar_status.combat_components[1] -= PLAYER_WEAPON_ATTACK_PENALTY;
        cur_avatar_status.combat_components[2] -= PLAYER_WEAPON_ATTACK_PENALTY;
    }
    if (cur_avatar_status.equipped_weapon_id == ITEM_SPIDER) {
        cur_avatar_status.combat_components[4] -= PLAYER_WEAPON_ATTACK_PENALTY;
        cur_avatar_status.combat_components[5] -= PLAYER_WEAPON_ATTACK_PENALTY;
        cur_avatar_status.combat_components[7] -= PLAYER_WEAPON_ATTACK_PENALTY;
        cur_avatar_status.combat_components[8] -= PLAYER_WEAPON_ATTACK_PENALTY;
    }
    if (cur_avatar_status.equipped_accessory_id == ITEM_ATTACK_BONUS_ACCESSORY
       || cur_avatar_status.equipped_extra_id == ITEM_ATTACK_BONUS_ACCESSORY) {
        cur_avatar_status.attack_components[1] += 5;
        cur_avatar_status.attack_components[2] += 5;
        cur_avatar_status.attack_components[3] += 22;
        cur_avatar_status.attack_components[7] += 12;
    }
    if (cur_avatar_status.equipped_accessory_id == ITEM_MAGIC_BONUS_ACCESSORY
       || cur_avatar_status.equipped_extra_id == ITEM_MAGIC_BONUS_ACCESSORY) {
        cur_avatar_status.magic += 8;
    }
    if (cur_avatar_status.equipped_accessory_id == ITEM_PHYSICAL_POWER_BONUS_ACCESSORY
       || cur_avatar_status.equipped_extra_id == ITEM_PHYSICAL_POWER_BONUS_ACCESSORY) {
        cur_avatar_status.physical_power += 8;
    }

    if (cur_avatar_status.physical_power > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.physical_power = 0;
    } else if (cur_avatar_status.physical_power >= PLAYER_POWER_CAP_THRESHOLD) {
        cur_avatar_status.physical_power = PLAYER_POWER_MAX;
    }
    if (cur_avatar_status.magic > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.magic = 0;
    } else if (cur_avatar_status.magic >= PLAYER_POWER_CAP_THRESHOLD) {
        cur_avatar_status.magic = PLAYER_POWER_MAX;
    }
    if (cur_avatar_status.attack_components[0] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[0] = 0;
    }
    if (cur_avatar_status.attack_components[1] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[1] = 0;
    }
    if (cur_avatar_status.attack_components[2] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[2] = 0;
    }
    if (cur_avatar_status.attack_components[3] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[3] = 0;
    }
    if (cur_avatar_status.attack_components[4] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[4] = 0;
    }
    if (cur_avatar_status.attack_components[5] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[5] = 0;
    }
    if (cur_avatar_status.attack_components[6] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[6] = 0;
    }
    if (cur_avatar_status.attack_components[7] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.attack_components[7] = 0;
    }
    if (cur_avatar_status.combat_components[0] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[0] = 0;
    }
    if (cur_avatar_status.combat_components[1] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[1] = 0;
    }
    if (cur_avatar_status.combat_components[2] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[2] = 0;
    }
    if (cur_avatar_status.combat_components[3] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[3] = 0;
    }
    if (cur_avatar_status.combat_components[4] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[4] = 0;
    }
    if (cur_avatar_status.combat_components[5] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[5] = 0;
    }
    if (cur_avatar_status.combat_components[6] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[6] = 0;
    }
    if (cur_avatar_status.combat_components[7] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[7] = 0;
    }
    if (cur_avatar_status.combat_components[8] > PLAYER_BONUS_OVERFLOW_LIMIT) {
        cur_avatar_status.combat_components[8] = 0;
    }
}

void player_increment_physical_power_training(void)
{
    cur_avatar_status.physical_power_training++;
    if (cur_avatar_status.physical_power_training >= PLAYER_TRAINING_POINTS_PER_GAIN) {
        cur_avatar_status.base_physical_power++;
        cur_avatar_status.physical_power_training = 0;
        if (cur_avatar_status.base_physical_power > PLAYER_POWER_MAX) {
            cur_avatar_status.base_physical_power = PLAYER_POWER_MAX;
        } else {
            notify_enqueue(NOTIFICATION_PHYSICAL_POWER_INCREASED);
        }
        player_recalculate_combat_stats();
    }
}

void player_increment_magic_training(void)
{
    cur_avatar_status.magic_training++;
    if (cur_avatar_status.magic_training >= PLAYER_TRAINING_POINTS_PER_GAIN) {
        cur_avatar_status.base_magic++;
        cur_avatar_status.magic_training = 0;
        if (cur_avatar_status.base_magic > PLAYER_POWER_MAX) {
            cur_avatar_status.base_magic = PLAYER_POWER_MAX;
        } else {
            notify_enqueue(NOTIFICATION_MAGIC_POWER_INCREASED);
        }
        player_recalculate_combat_stats();
    }
}

void player_add_experience(s16 amount)
{
    const PlayerLevelGrowth *growth;
    u8 level;

    cur_avatar_status.experience += amount;
    if (cur_avatar_status.experience > PLAYER_EXPERIENCE_MAX) {
        cur_avatar_status.experience = PLAYER_EXPERIENCE_MAX;
    }
    while (cur_avatar_status.experience >= cur_avatar_status.next_level_experience) {
        level = cur_avatar_status.level;
        if (cur_avatar_status.level >= PLAYER_LEVEL_MAX) {
            break;
        }
        cur_avatar_status.level = level + 1;
        if (level >= PLAYER_LEVEL_GROWTH_COUNT) {
            growth = &player_lv_grow_list[PLAYER_LEVEL_GROWTH_COUNT - 1];
            cur_avatar_status.vitals.maximum_hp +=
                growth->maximum_hp
                - growth[-1].maximum_hp;
            cur_avatar_status.vitals.maximum_mp +=
                growth->maximum_mp
                - growth[-1].maximum_mp;
            cur_avatar_status.base_physical_power += growth->physical_power_step;
            cur_avatar_status.base_magic += growth->magic_step;
            cur_avatar_status.next_level_experience +=
                growth->experience_threshold
                - growth[-1].experience_threshold;
        } else {
            growth = &player_lv_grow_list[level];
            cur_avatar_status.vitals.maximum_hp = growth->maximum_hp;
            cur_avatar_status.vitals.maximum_mp = growth->maximum_mp;
            cur_avatar_status.base_physical_power += growth->physical_power_step;
            cur_avatar_status.base_magic += growth->magic_step;
            cur_avatar_status.next_level_experience = growth->experience_threshold;
        }
        if (cur_avatar_status.vitals.maximum_hp > PLAYER_VITAL_MAX) {
            cur_avatar_status.vitals.maximum_hp = PLAYER_VITAL_MAX;
        }
        if (cur_avatar_status.vitals.maximum_mp > PLAYER_VITAL_MAX) {
            cur_avatar_status.vitals.maximum_mp = PLAYER_VITAL_MAX;
        }
        if (cur_avatar_status.base_physical_power > PLAYER_POWER_MAX) {
            cur_avatar_status.base_physical_power = PLAYER_POWER_MAX;
        }
        if (cur_avatar_status.base_magic > PLAYER_POWER_MAX) {
            cur_avatar_status.base_magic = PLAYER_POWER_MAX;
        }
        player_recalculate_combat_stats();
        notify_enqueue(NOTIFICATION_LEVEL_UP);
    }
}

enum {
    DAMAGE_SUBUNITS_PER_HP = 16,
    DAMAGE_POWER_DIVISOR = 5,
    DAMAGE_THRESHOLD_MULTIPLIER = 2
};

s32 player_calculate_damage_component(s32 base_power, s32 defense, s32 attack)
{
    s32 threshold = base_power;
    s32 defense_scaled = defense;
    s32 attack_scaled = attack;
    s32 excess;

    threshold = (threshold * cur_avatar_status.damage_scale) >> 8;
    attack_scaled <<= 4;
    defense_scaled <<= 4;
    if (attack_scaled == 0) {
        return 0;
    }
    threshold += defense_scaled;
    excess = attack_scaled - threshold;
    if (excess < 0) {
        excess = 0;
    }
    if (threshold == 0) {
        threshold = DAMAGE_SUBUNITS_PER_HP;
    }
    return (excess + (attack_scaled * attack_scaled)
            / (threshold * DAMAGE_THRESHOLD_MULTIPLIER))
           / DAMAGE_POWER_DIVISOR;
}

void player_adjust_hp_unclamped(s32 delta)
{
    s32 hp = cur_avatar_status.vitals.current_hp + delta;

    if (hp <= 0) {
        hp = 0;
        player_death_begin(NULL);
    }
    cur_avatar_status.vitals.current_hp = hp;
}

enum {
    PLAYER_DAMAGE_ORIGIN_HEIGHT = 850,
    PLAYER_DAMAGE_MOTION_MIN = 80,
    PLAYER_DAMAGE_MOTION_MAX = 300,
    PLAYER_DAMAGE_STRONG_MAX = 600,
    PLAYER_DAMAGE_VERTICAL_LIMIT = 200,
    PLAYER_DAMAGE_DURATION_BASE = 1300,
    PLAYER_DAMAGE_DURATION_MIN = 70
};

/* Eight sectors of the hit direction relative to the camera; each selects
 * the (x, z) tilt signs that player_apply_damage_reaction applies. */
enum {
    PLAYER_DAMAGE_SECTOR_TILT_NEG_X,
    PLAYER_DAMAGE_SECTOR_TILT_NEG_X_POS_Z,
    PLAYER_DAMAGE_SECTOR_TILT_POS_Z,
    PLAYER_DAMAGE_SECTOR_TILT_POS_X_POS_Z,
    PLAYER_DAMAGE_SECTOR_TILT_POS_X,
    PLAYER_DAMAGE_SECTOR_TILT_POS_X_NEG_Z,
    PLAYER_DAMAGE_SECTOR_TILT_NEG_Z,
    PLAYER_DAMAGE_SECTOR_TILT_NEG_X_NEG_Z
};

void player_apply_damage_reaction(const VECTOR *origin, s32 damage, s32 reaction_flags)
{
    struct EulerAngles angles;
    SVECTOR direction;
    s32 remaining;
    s32 intensity;
    s32 magnitude;
    s16 duration;
    s32 direction_index;
    s32 origin_height;

    if (cur_avatar_status.death_state == PLAYER_REACTION_DEATH || damage == 0) {
        return;
    }
    remaining = cur_avatar_status.vitals.current_hp - damage;
    if (remaining <= 0) {
        remaining = 0;
    }
    intensity = (damage << 11) / cur_avatar_status.vitals.maximum_hp;
    cur_avatar_status.vitals.current_hp = remaining;

    if (origin != NULL) {
        magnitude = intensity >> 2;
        origin_height = origin->vy + PLAYER_DAMAGE_ORIGIN_HEIGHT;
        vector_displacement_to_pitch_yaw(
            cur_avatar_status.camera_position.vx - origin->vx,
            cur_avatar_status.camera_position.vy - origin_height,
            cur_avatar_status.camera_position.vz - origin->vz, &angles);
        if (magnitude < PLAYER_DAMAGE_MOTION_MIN) {
            magnitude = PLAYER_DAMAGE_MOTION_MIN;
        }
        if (reaction_flags & PLAYER_DAMAGE_REACTION_STRONG) {
            magnitude *= 5;
            if (magnitude > PLAYER_DAMAGE_STRONG_MAX) {
                magnitude = PLAYER_DAMAGE_STRONG_MAX;
            }
        } else if (magnitude > PLAYER_DAMAGE_MOTION_MAX) {
            magnitude = PLAYER_DAMAGE_MOTION_MAX;
        }
        pitch_yaw_to_forward_vector(&angles, &direction);
        vector3s_scale_shift12(magnitude, &direction);
        if (direction.vy > PLAYER_DAMAGE_VERTICAL_LIMIT) {
            direction.vy = PLAYER_DAMAGE_VERTICAL_LIMIT;
        } else if (direction.vy < -PLAYER_DAMAGE_VERTICAL_LIMIT) {
            direction.vy = -PLAYER_DAMAGE_VERTICAL_LIMIT;
        }
    } else {
        direction.vz = 0;
        direction.vy = 0;
        direction.vx = 0;
    }

    duration = (PLAYER_DAMAGE_DURATION_BASE - (intensity >> 1)) >> 2;
    if (duration <= PLAYER_DAMAGE_DURATION_MIN) {
        duration = PLAYER_DAMAGE_DURATION_MIN;
    }
    if (remaining == 0) {
        player_death_begin(&direction);
        cur_avatar_status.damage_red_overlay_scale = 3500;
        cur_avatar_status.damage_red_overlay_decay = duration;
        return;
    }
    if (origin == NULL) {
        cur_avatar_status.damage_red_overlay_scale = 3500;
        cur_avatar_status.damage_red_overlay_decay = duration;
        return;
    }

    intensity = SquareRoot0(intensity << 2);
    if (intensity < 16) {
        intensity = 16;
    } else if (intensity > 42) {
        intensity = 42;
    }
    if (reaction_flags & PLAYER_DAMAGE_REACTION_STRONG) {
        intensity <<= 1;
    }
    if (reaction_flags & PLAYER_DAMAGE_REACTION_ROTATION_ONLY) {
        angles.x = 0;
        if (rand() >= 16385) {
            angles.z = intensity;
        } else {
            angles.z = -intensity;
        }
        angles.y = 0;
        player_begin_rotation_only_damage_reaction(&direction, (const SVECTOR *)&angles, duration);
        return;
    }

    direction_index = ((angles.y - cur_avatar_status.camera_rotation.angles[1] + 256) >> 9) & 7;
    switch (direction_index) {
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_X:
        angles.x = -intensity;
        angles.z = 0;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_X_POS_Z:
        angles.x = -intensity;
        angles.z = intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_Z:
        angles.x = 0;
        angles.z = intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_X_POS_Z:
        angles.x = intensity;
        angles.z = intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_X:
        angles.x = intensity;
        angles.z = 0;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_X_NEG_Z:
        angles.x = intensity;
        angles.z = -intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_Z:
        angles.x = 0;
        angles.z = -intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_X_NEG_Z:
        angles.x = -intensity;
        angles.z = -intensity;
        break;
    default:
        break;
    }
    angles.y = 0;
    player_begin_moving_damage_reaction(&direction, (const SVECTOR *)&angles, duration);
}

enum {
    PLAYER_STATUS_CAP = 64
};

void player_cap_status_components(PlayerStatusMask mask)
{
    if ((mask & PLAYER_STATUS_FIRST) != PLAYER_STATUS_NONE) {
        if (cur_avatar_status.curse_strength > PLAYER_STATUS_CAP) {
            cur_avatar_status.curse_strength = PLAYER_STATUS_CAP;
        }
        cur_avatar_status.curse_phase_limit = 0;
    }
    if ((mask & PLAYER_STATUS_SECOND) != PLAYER_STATUS_NONE) {
        if (cur_avatar_status.darkness_phase > PLAYER_STATUS_CAP) {
            cur_avatar_status.darkness_phase = PLAYER_STATUS_CAP;
        }
        cur_avatar_status.darkness_phase_limit = 0;
    }
    if ((mask & (PLAYER_STATUS_FIRST | PLAYER_STATUS_SECOND)) != PLAYER_STATUS_NONE) {
        cur_avatar_status.poison_timer = 0;
    }
    if ((mask & (PLAYER_STATUS_FIRST | PLAYER_STATUS_THIRD)) != PLAYER_STATUS_NONE) {
        if (cur_avatar_status.slow_timer > PLAYER_STATUS_CAP) {
            cur_avatar_status.slow_timer = PLAYER_STATUS_CAP;
        }
    }
    if ((mask & PLAYER_STATUS_THIRD) != PLAYER_STATUS_NONE) {
        cur_avatar_status.paralysis_timer = 0;
    }
}

enum {
    PLAYER_STATUS_GUARD_CHANCE = 16384,
    PLAYER_POISON_ROLL_SCALE = 100,
    PLAYER_POISON_ROLL_SHIFT = 15
};

/* The encoded low-nibble status kind is one greater than this switch index. */
enum {
    PLAYER_DAMAGE_STATUS_CURSE = 1,
    PLAYER_DAMAGE_STATUS_DARKNESS = 2,
    PLAYER_DAMAGE_STATUS_POISON = 3,
    PLAYER_DAMAGE_STATUS_PARALYSIS = 4,
    PLAYER_DAMAGE_STATUS_SLOW = 5,
    PLAYER_DAMAGE_STATUS_MP_DRAIN = 6,
    PLAYER_DAMAGE_STATUS_POISON_CLEAR = 7
};

void player_apply_damage(u16 damage0, u16 damage1, u16 damage2, u16 damage_flags,
                         u16 damage3, u16 damage4, u16 damage5, u16 damage6,
                         u16 damage7, u16 scale_q16, u16 multiplier_tenths,
                         const VECTOR *origin)
{
    s32 total;
    s32 mp_loss;
    s32 damage_loss;
    s32 curse_phase_limit;
    s32 darkness_phase_limit;
    s32 paralysis_duration;
    s32 slow_duration;
    s32 poison_duration;
    u16 flags = damage_flags;

    if (cur_avatar_status.weapon_guard_active != 0) {
        return;
    }
    if (cur_avatar_status.equipped_accessory_id == ITEM_STATUS_GUARD_ACCESSORY
       || cur_avatar_status.equipped_extra_id == ITEM_STATUS_GUARD_ACCESSORY) {
        if (rand() < PLAYER_STATUS_GUARD_CHANCE) {
            flags &= ~PLAYER_DAMAGE_GUARDED_STATUS;
        }
    }
    if (cur_avatar_status.equipped_accessory_id == ITEM_STATUS_DURATION_HALVING_ACCESSORY
       || cur_avatar_status.equipped_extra_id == ITEM_STATUS_DURATION_HALVING_ACCESSORY) {
        curse_phase_limit = 300;
        darkness_phase_limit = 250;
        poison_duration = 300;
        paralysis_duration = 100;
        slow_duration = 300;
    } else {
        curse_phase_limit = 600;
        darkness_phase_limit = 500;
        poison_duration = 600;
        paralysis_duration = 200;
        slow_duration = 600;
    }

    switch (flags & PLAYER_DAMAGE_STATUS_MASK) {
    case PLAYER_DAMAGE_STATUS_CURSE:
        cur_avatar_status.curse_phase_limit = curse_phase_limit;
        cur_avatar_status.curse_strength = 1;
        player_recalculate_combat_stats();
        break;
    case PLAYER_DAMAGE_STATUS_DARKNESS:
        cur_avatar_status.darkness_phase_limit = darkness_phase_limit;
        break;
    case PLAYER_DAMAGE_STATUS_POISON:
        if (cur_avatar_status.equipped_accessory_id == ITEM_POISON_GUARD_ACCESSORY
           || cur_avatar_status.equipped_extra_id == ITEM_POISON_GUARD_ACCESSORY) {
            if (rand() < PLAYER_STATUS_GUARD_CHANCE) {
                break;
            }
        }
        if (cur_avatar_status.combat_components[PLAYER_COMBAT_POISON_RESISTANCE]
            < ((rand() * PLAYER_POISON_ROLL_SCALE) >> PLAYER_POISON_ROLL_SHIFT)) {
            cur_avatar_status.poison_timer = poison_duration;
        }
        break;
    case PLAYER_DAMAGE_STATUS_PARALYSIS:
        cur_avatar_status.paralysis_timer = paralysis_duration;
        break;
    case PLAYER_DAMAGE_STATUS_SLOW:
        cur_avatar_status.slow_timer = slow_duration;
        break;
    case PLAYER_DAMAGE_STATUS_POISON_CLEAR:
        cur_avatar_status.poison_timer = 0;
        break;
    case PLAYER_DAMAGE_STATUS_MP_DRAIN:
        mp_loss = cur_avatar_status.vitals.maximum_mp / 6;
        if (mp_loss < cur_avatar_status.vitals.current_mp) {
            cur_avatar_status.vitals.current_mp -= mp_loss;
        } else {
            cur_avatar_status.vitals.current_mp = 0;
        }
        break;
    }

    total = player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[0], damage0);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[1], damage1);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[2], damage2);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[4], damage3);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[5], damage4);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[6], damage5);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[7], damage6);
    total += player_calculate_damage_component(
        cur_avatar_status.physical_power, cur_avatar_status.combat_components[8], damage7);
    total = (scale_q16 * total + PLAYER_DAMAGE_Q16_HALF) >> 16;
    damage_loss = multiplier_tenths * total / 10;
    player_apply_damage_reaction(origin, damage_loss, flags);
}

enum {
    RADIAL_REACH_OFFSET = 800,
    RADIAL_NO_REACTION_ORIGIN = 0x8000,
    RADIAL_BASE_SCALE_MASK = 0x7fff
};

void player_apply_radial_damage(VECTOR *position, s32 start, s32 end, s32 mode,
                                u16 falloff, u16 damage0, u16 damage1, u16 damage2,
                                u16 damage3, u16 damage4, u16 damage5, u16 damage6,
                                u16 damage7, u16 damage8, s32 scale_and_flags, u16 record_id)
{
    const VECTOR *reaction_origin = position;
    s32 distance;
    u16 attenuation;
    u16 base_scale;

    if (scale_and_flags & RADIAL_NO_REACTION_ORIGIN) {
        reaction_origin = NULL;
    }
    base_scale = scale_and_flags & RADIAL_BASE_SCALE_MASK;

    if (mode == RADIAL_MODE_REACH) {
        distance = vector_distance_between_with_reach(position, end, &cur_avatar_status.camera_position,
                                  RADIAL_REACH_OFFSET, PLAYER_HEIGHT);
    } else if (mode == RADIAL_MODE_REACH_ABOVE) {
        if (position->vy < cur_avatar_status.camera_position.vy - PLAYER_HEIGHT) {
            distance = DISTANCE_OUTSIDE_REACH;
        } else {
            distance = vector_distance_between_with_reach(position, end,
                                      &cur_avatar_status.camera_position,
                                      RADIAL_REACH_OFFSET, PLAYER_HEIGHT);
        }
    } else {
        distance = player_distance_to_point(position->vx, position->vy,
                                            position->vz, end, mode);
        if (distance == DISTANCE_NONE) {
            distance = DISTANCE_OUTSIDE_REACH;
        }
    }

    if (distance < start) {
        return;
    }

    if (falloff != FIXED12_ONE) {
        u16 ratio = (distance << FIXED12_BITS) / end;
        u16 factor = FIXED12_ONE
            - ((u32)(ratio * (FIXED12_ONE - falloff)) >> FIXED12_BITS);
        attenuation = (base_scale * factor) >> FIXED12_BITS;
    } else {
        attenuation = base_scale;
    }

    player_apply_damage(damage0, damage1, damage2, damage3,
                  damage4, damage5, damage6, damage7,
                  damage8, attenuation, record_id, reaction_origin);
}

void player_get_camera_pose(VECTOR *position, SVECTOR *angles)
{
    position->vx = cur_avatar_status.camera_position.vx;
    position->vz = cur_avatar_status.camera_position.vz;
    position->vy = cur_avatar_status.camera_vertical_offset + cur_avatar_status.camera_position.vy
        + cur_avatar_status.landing_vertical_offset - PLAYER_CAMERA_EYE_OFFSET;
    angles->vx = cur_avatar_status.camera_rotation.angles[0];
    angles->vy = cur_avatar_status.camera_rotation.angles[1];
    angles->vz = cur_avatar_status.camera_rotation.angles[2];
}

void player_reset_status(void)
{
    cur_avatar_status.magic_boost_timer = 0;
    cur_avatar_status.full_mp_timer = 0;
    cur_avatar_status.map_marker_visual_effect_timer = 0;
    cur_avatar_status.magic_tint_phase_limit = 0;
    cur_avatar_status.magic_tint_phase = 0;
    cur_avatar_status.attack_boost_timer = 0;
    cur_avatar_status.defense_boost_timer = 0;
    cur_avatar_status.paralysis_timer = 0;
    cur_avatar_status.slow_timer = 0;
    cur_avatar_status.darkness_phase_limit = 0;
    cur_avatar_status.darkness_phase = 0;
    cur_avatar_status.curse_phase_limit = 0;
    cur_avatar_status.curse_strength = 0;
    cur_avatar_status.poison_timer = 0;
    cur_avatar_status.fatal_fall_latch = FALSE;
    cur_avatar_status.vitals.current_hp = cur_avatar_status.vitals.maximum_hp;
    cur_avatar_status.vitals.current_mp = cur_avatar_status.vitals.maximum_mp;
    player_reset_view();
}

enum {
    PLAYER_INITIAL_LEVEL = 1,
    PLAYER_INITIAL_CAMERA_PITCH = 2500,
    PLAYER_INITIAL_CAMERA_X = 0x11800,
    PLAYER_INITIAL_CAMERA_Y = -12800,
    PLAYER_INITIAL_CAMERA_Z = 0x18000,
    PLAYER_INITIAL_MAP_LAYER = 5
};

void player_initialize_state(void)
{
    s32 i;
    MagicRecord *entry;

    cur_avatar_status.experience = 0;
    cur_avatar_status.level = PLAYER_INITIAL_LEVEL;
    cur_avatar_status.gold = 0;
    cur_avatar_status.damage_red_overlay_scale = 0;
    cur_avatar_status.damage_red_overlay_decay = 0;
    cur_avatar_status.equipped_head_id = OBJECT_NONE;
    cur_avatar_status.equipped_body_id = OBJECT_NONE;
    cur_avatar_status.equipped_leg_id = OBJECT_NONE;
    cur_avatar_status.equipped_shield_id = OBJECT_NONE;
    cur_avatar_status.equipped_arm_id = OBJECT_NONE;
    cur_avatar_status.equipped_accessory_id = OBJECT_NONE;
    cur_avatar_status.equipped_extra_id = OBJECT_NONE;
    cur_avatar_status.vitals.maximum_hp = player_lv_grow_list[0].maximum_hp;
    cur_avatar_status.vitals.maximum_mp = player_lv_grow_list[0].maximum_mp;
    cur_avatar_status.base_physical_power = player_lv_grow_list[0].physical_power_step;
    cur_avatar_status.base_magic = player_lv_grow_list[0].magic_step;
    cur_avatar_status.next_level_experience = player_lv_grow_list[0].experience_threshold;
    player_set_equipment_slot(OBJECT_NONE, EQUIPMENT_SLOT_NONE);
    cur_avatar_status.selected_magic_record = NULL;
    player_set_primary_magic_shortcut_id(MAGIC_NONE);
    player_equip_weapon(ITEM_STARTING_WEAPON);
    player_set_secondary_magic_shortcut_id(MAGIC_NONE);
    player_set_secondary_item_shortcut_id(OBJECT_NONE);
    cur_avatar_status.camera_rotation_target.angles[0] = 0;
    cur_avatar_status.camera_rotation_target.angles[1] = PLAYER_INITIAL_CAMERA_PITCH;
    cur_avatar_status.camera_rotation_target.angles[2] = 0;
    cur_avatar_status.camera_position.vy = PLAYER_INITIAL_CAMERA_Y;
    cur_avatar_status.camera_position.vx = PLAYER_INITIAL_CAMERA_X;
    cur_avatar_status.camera_position.vz = PLAYER_INITIAL_CAMERA_Z;
    cur_avatar_status.map_layer_index = PLAYER_INITIAL_MAP_LAYER;
    entry = effect_status.magic_records;
    for (i = MAGIC_RECORD_COUNT - 1; i != -1; i--) {
        entry->menu_available = 0;
        entry++;
    }
    player_reset_status();
}

void game_initialize_session(void)
{
    cur_avatar_status.weapon_asset_buffer = (AssetHeader *)&player_weapon_asset_bufs;
    player_initialize_state();
    cur_avatar_status.audio_effects_enabled = PLAYER_OPTION_ON;
    cur_avatar_status.audio_music_enabled = PLAYER_OPTION_ON;
    cur_avatar_status.hud_gauges_enabled = PLAYER_OPTION_ON;
    cur_avatar_status.compass_enabled = PLAYER_OPTION_ON;
    cur_avatar_status.item_preview_enabled = PLAYER_OPTION_ON;
    cur_avatar_status.walking_bob_enabled = PLAYER_OPTION_ON;
    cur_avatar_status.force_actor_lifecycle_refresh = FALSE;
}

void player_clear_motion(void)
{
    cur_avatar_status.yaw_step = 0;
    cur_avatar_status.pitch_step = 0;
    cur_avatar_status.movement_speed.unsigned_value = 0;
    cur_avatar_status.forward_velocity = 0;
    cur_avatar_status.strafe_velocity = 0;
    cur_avatar_status.pad_buttons.current &= pad_action_mask | pad_square_mask | pad_primary_magic_mask | pad_secondary_shortcut_mask;
}

void player_sync_position_to_map(void)
{
    KF_ENUM_STORAGE(MapLayerMask, s32) layer;

    cur_avatar_status.equipment_effect_ticks = 0;
    layer = MAP_LAYER_SECOND;
    if (cur_avatar_status.map_layer_index == 0) {
        layer = MAP_LAYER_FIRST;
    }
    cur_avatar_status.camera_position.vy =
        collision_sample_map_layer_height(layer, cur_avatar_status.camera_position.vx,
                      cur_avatar_status.camera_position.vz,
                      PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT);
    player_update_collision_bounds();
    cur_avatar_status.force_actor_lifecycle_refresh = TRUE;
    cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_GROUNDED;
    cur_avatar_status.vertical_velocity = 0;
    cur_avatar_status.death_state = PLAYER_REACTION_NORMAL;
    player_clear_motion();
    map_cell_add_layer_occupancy(cur_avatar_status.camera_position.vx,
                  cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS, 1);
}

s32 player_distance_to_point_in_cone(const VECTOR *point, s16 facing, s32 max_distance, s32 angle_tolerance)
{
    s32 distance;
    s16 delta;

    distance = player_distance_to_point(point->vx, DISTANCE_IGNORE_HEIGHT, point->vz, max_distance, 0);
    if (distance != DISTANCE_NONE) {
        delta = (vector_xz_to_angle(
                     cur_avatar_status.camera_position.vx - point->vx,
                     cur_avatar_status.camera_position.vz - point->vz)
                 - facing) & ANGLE_WRAP_MASK;
        delta = angle_error_magnitude(delta);
        if (angle_tolerance < delta) {
            distance = DISTANCE_NONE;
        }
    }
    return distance;
}

s32 player_distance_to_point(s32 point_x, s32 point_y, s32 point_z, s32 max_distance, s32 point_height)
{
    return vector_distance_to_point(
        &cur_avatar_status.camera_position, point_x, point_y, point_z, max_distance,
        PLAYER_HEIGHT, point_height);
}

void player_set_primary_magic_shortcut_id(EffectKind value)
{
    cur_avatar_status.primary_magic_shortcut_id = value;
}

void player_set_secondary_magic_shortcut_id(EffectKind value)
{
    cur_avatar_status.secondary_magic_shortcut_id = value;
    if (value != MAGIC_NONE) {
        cur_avatar_status.secondary_item_shortcut_id = OBJECT_NONE;
    }
}

void player_set_secondary_item_shortcut_id(KF_ENUM_PARAM(ObjectId, u8) value)
{
    cur_avatar_status.secondary_item_shortcut_id = value;
    if (value != OBJECT_NONE) {
        cur_avatar_status.secondary_magic_shortcut_id = MAGIC_NONE;
    }
}

void player_set_equipment_slot(KF_ENUM_PARAM(ObjectId, u8) item_id, EquipmentSlot slot)
{
    switch (slot) {
    case EQUIPMENT_SLOT_HEAD:
        cur_avatar_status.equipped_head_id = item_id;
        break;
    case EQUIPMENT_SLOT_BODY:
        cur_avatar_status.equipped_body_id = item_id;
        break;
    case EQUIPMENT_SLOT_LEG:
        cur_avatar_status.equipped_leg_id = item_id;
        break;
    case EQUIPMENT_SLOT_SHIELD:
        cur_avatar_status.equipped_shield_id = item_id;
        break;
    case EQUIPMENT_SLOT_ARM:
        cur_avatar_status.equipped_arm_id = item_id;
        break;
    case EQUIPMENT_SLOT_ACCESSORY:
        cur_avatar_status.equipped_accessory_id = item_id;
        break;
    case EQUIPMENT_SLOT_EXTRA:
        cur_avatar_status.equipped_extra_id = item_id;
        break;
    default:
        break;
    }

    if (cur_avatar_status.equipped_head_id != OBJECT_NONE) {
        cur_avatar_status.equipped_head_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_head_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_head_record = NULL;
    }
    if (cur_avatar_status.equipped_body_id != OBJECT_NONE) {
        cur_avatar_status.equipped_body_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_body_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_body_record = NULL;
    }
    if (cur_avatar_status.equipped_leg_id != OBJECT_NONE) {
        cur_avatar_status.equipped_leg_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_leg_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_leg_record = NULL;
    }
    if (cur_avatar_status.equipped_shield_id != OBJECT_NONE) {
        cur_avatar_status.equipped_shield_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_shield_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_shield_record = NULL;
    }
    if (cur_avatar_status.equipped_arm_id != OBJECT_NONE) {
        cur_avatar_status.equipped_arm_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_arm_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_arm_record = NULL;
    }
    if (cur_avatar_status.equipped_accessory_id != OBJECT_NONE) {
        cur_avatar_status.equipped_accessory_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_accessory_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_accessory_record = NULL;
    }
    if (cur_avatar_status.equipped_extra_id != OBJECT_NONE) {
        cur_avatar_status.equipped_extra_record = &item_gear_recs[KF_ENUM_ENCODE(u8,
            cur_avatar_status.equipped_extra_id) - EQUIPMENT_RECORD_FIRST_ID];
    } else {
        cur_avatar_status.equipped_extra_record = NULL;
    }
    player_recalculate_combat_stats();
}

enum {
    PLAYER_WEAPON_CHARGE_DELAY_UPDATES = 10,
    PLAYER_WEAPON_ARCHIVE_FIRST_ENTRY = 49
};

void player_equip_weapon(KF_ENUM_PARAM(ObjectId, u8) weapon_id)
{
    cur_avatar_status.attack_charge_current = 0;
    cur_avatar_status.attack_charge_committed = 0;
    cur_avatar_status.weapon_charge_delay = PLAYER_WEAPON_CHARGE_DELAY_UPDATES;
    cur_avatar_status.equipped_weapon_id = weapon_id;
    if (weapon_id != OBJECT_NONE) {
        cur_avatar_status.equipped_weapon_record = &g_weapon_table[KF_ENUM_ENCODE(u8, weapon_id)];
        cd_archive_read(RESOURCE_ARCHIVE_FDAT,
                        KF_ENUM_ENCODE(u8, weapon_id) + PLAYER_WEAPON_ARCHIVE_FIRST_ENTRY,
                        (u_long *)cur_avatar_status.weapon_asset_buffer);
        asset_registry_set(PLAYER_WEAPON_ASSET_INDEX,
                           cur_avatar_status.weapon_asset_buffer);
    }
    cur_avatar_status.weapon_attack_phase = WEAPON_ATTACK_INACTIVE;
    cur_avatar_status.weapon_animation_cache = NULL;
    cur_avatar_status.weapon_magic_shots_remaining = 0;
    cur_avatar_status.weapon_guard_active = FALSE;
    player_recalculate_combat_stats();
}

void player_begin_weapon_attack(KF_ENUM_PARAM(AnimationClip, s32) mode)
{
    if (cur_avatar_status.weapon_attack_phase != WEAPON_ATTACK_INACTIVE
       || cur_avatar_status.equipped_weapon_id == OBJECT_NONE
       || cur_avatar_status.paralysis_timer != 0) {
        return;
    }

    cur_avatar_status.weapon_attack_mode = mode;
    cur_avatar_status.weapon_attack_phase = WEAPON_ATTACK_START;
    if (mode == ANIMATION_CLIP_FIRST) {
        cur_avatar_status.weapon_attack_window = cur_avatar_status.equipped_weapon_record->normal_attack_end_phase;
        cur_avatar_status.weapon_next_sound_phase = cur_avatar_status.equipped_weapon_record->normal_attack_sound_phase;
    } else {
        cur_avatar_status.weapon_attack_window = cur_avatar_status.equipped_weapon_record->alternate_attack_window_start;
        cur_avatar_status.weapon_next_sound_phase = cur_avatar_status.equipped_weapon_record->alternate_attack_sound_start_phase;
    }
    cur_avatar_status.attack_charge_committed = cur_avatar_status.attack_charge_current;
    if (cur_avatar_status.attack_charge_current == PLAYER_CHARGE_FULL
       && cur_avatar_status.magic_charge == PLAYER_CHARGE_FULL) {
        cur_avatar_status.weapon_attack_fully_charged = TRUE;
        cur_avatar_status.weapon_magic_shots_configured = cur_avatar_status.equipped_weapon_record->magic_shots;
    } else {
        cur_avatar_status.weapon_attack_fully_charged = FALSE;
    }
    cur_avatar_status.attack_charge_current = 0;
    cur_avatar_status.zeroed_on_attack_start[0] = 0;
}

Actor *player_probe_view_target_and_vectors(s32 scale, VECTOR *position, SVECTOR *direction,
                                            s32 *distance)
{
    struct EulerAngles angles;
    Actor *actor;
    TargetCandidate *target;
    s32 height;

    if (position != NULL) {
        angles.x = -cur_avatar_status.camera_rotation.angles[0];
        angles.y = cur_avatar_status.camera_rotation.angles[1];
        angles.z = cur_avatar_status.camera_rotation.angles[2];
        vector_rotate_yxz(&angles, &cur_avatar_status.magic_origin_offset, position);
        position->vx += cur_avatar_status.camera_position.vx;
        height = position->vy - PLAYER_CAMERA_EYE_OFFSET;
        position->vy = height + cur_avatar_status.camera_position.vy;
        position->vz += cur_avatar_status.camera_position.vz;
    }

    actor = actor_find_best_in_cone(&cur_avatar_status.camera_position,
                          cur_avatar_status.camera_rotation.angles[1],
                          cur_avatar_status.camera_rotation.angles[0], PLAYER_VIEW_TARGET_MAX_DISTANCE,
                          PLAYER_VIEW_TARGET_YAW_LIMIT, PLAYER_VIEW_TARGET_PITCH_LIMIT, distance, 0);
    actor_status.player_view_target = actor;
    if (actor != NULL) {
        target = actor_find_target_of_type(&actor_status.target_groups[actor->group_index],
                                           ACTOR_TARGET_PLAYER_VIEW_REACTION);
        if (target != NULL &&
            (actor->flags & ACTOR_FLAG_BLOCK_PLAYER_TARGETING) == ACTOR_FLAGS_NONE) {
            actor_set_target(actor, target);
        }
    }

    if (direction != NULL) {
        angles.x = cur_avatar_status.camera_rotation.angles[0];
        angles.y = cur_avatar_status.camera_rotation.angles[1];
        angles.z = cur_avatar_status.camera_rotation.angles[2];
        pitch_yaw_to_forward_vector(&angles, direction);
        vector3s_scale_shift12(scale, direction);
    }
    return actor;
}

void player_dispatch_magic_effect(KF_ENUM_PARAM(EffectKind, s32) effect_id, ...)
{
    VECTOR position;
    SVECTOR direction;
    /* Retail reserves an unreferenced 8-byte frame slot. */
    s16 frame_reserve[4];
    s32 distance;
    s32 adjusted_distance;
    Actor *actor;
    EffectRecord *effect;
    s32 i;
    s32 kind;
    s32 rotation_scale;
    s32 target_scale;
    s32 simple_scale;
    s32 case3_z;
    char *arguments;
    const VECTOR *override_position;
    /* The cursor stays on the named argument and is advanced before each
     * read, so every optional pointer is read one word above effect_id. */
    arguments = (char *)&effect_id;

    switch (effect_id) {
    case EFFECT_KIND_GROUND_GROWTH_SCATTER:
        simple_scale = 1000;
simple_probe:
        player_probe_view_target_and_vectors(simple_scale, &position, &direction, &distance);
emit_simple_effect:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                                &position, &direction);
        break;
    case EFFECT_KIND_EXPANDING_RING:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS_AND_PLAYER,
                                effect_id, &cur_avatar_status.camera_position,
                       NULL, PLAYER_MAGIC_KIND2_MAX_SCALE, PLAYER_MAGIC_KIND2_SCALE_STEP, PLAYER_MAGIC_KIND2_RADIAL_DAMAGE);
        break;
    case EFFECT_KIND_DROP_FROM_ABOVE_BURST:
        actor = player_probe_view_target_and_vectors(5000, &position, &direction, &distance);
        if (actor == NULL) {
            /* Both axes share the reused sum/base temporaries, and the camera
             * height passes through rotation_scale (set elsewhere), so no load
             * here starts a single-set register and the z loads stay after the
             * x store. */
            s32 sum;
            s32 base;

            sum = direction.vx;
            base = position.vx;
            sum += base;
            position.vx = sum;
            rotation_scale = cur_avatar_status.camera_position.vy;
            position.vy = rotation_scale;
            sum = direction.vz;
            base = position.vz;
            case3_z = sum + base;
            goto case3_store_z;
        }
        position.vx = ((s32)actor->motion.vector.vx << 14) / 600 + actor->position.vx;
        position.vy = ((s32)actor->motion.vector.vy << 14) / 600 + actor->position.vy;
        position.vz = ((s32)actor->motion.vector.vz << 14) / 600 + actor->position.vz;
        if (collision_query_shapes_with_layer_sample(position.vx, position.vy, position.vz, 10, 10) !=
            COLLISION_HIT_NONE) {
            position.vx = actor->position.vx;
            position.vy = actor->position.vy;
            case3_z = actor->position.vz;
            goto case3_store_z;
        }
        goto case3_emit;
case3_store_z:
        position.vz = case3_z;
case3_emit:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, EFFECT_KIND_DROP_FROM_ABOVE,
                                &position, NULL);
        break;
    case EFFECT_KIND_FALLING_DROP:
        actor = player_probe_view_target_and_vectors(5000, &position, &direction, &distance);
        if (actor == NULL) {
            kind = EFFECT_TARGET_ACTOR_NONE;
        } else {
            kind = actor - actor_status.actors;
        }
        position.vx += direction.vx;
        position.vz += direction.vz;
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, EFFECT_KIND_FALLING_DROP_EMITTER,
                                &position, NULL, kind);
        break;
    case EFFECT_KIND_GROUND_GROWTH:
    {
        const SVECTOR *sequence = player_magic_square_offsets;
        for (i = 3; i != -1; i--) {
            cur_avatar_status.magic_origin_offset = *sequence;
            player_probe_view_target_and_vectors(800, &position, &direction, &distance);
            sequence++;
            direction.vx += -32 + (rand() >> 9);
            direction.vy += -32 + (rand() >> 9);
            direction.vz += -32 + (rand() >> 9);
            effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                                    &position, &direction);
        }
        break;
    }
    case EFFECT_KIND_RADIAL_GROWTH_SMALL:
        effect_id = EFFECT_KIND_IMPACT_BURST_SMALL;
        goto simple_effect;
    case EFFECT_KIND_RADIAL_GROWTH_LARGE:
        effect_id = EFFECT_KIND_IMPACT_BURST_LARGE;
    /* fall through */
    case EFFECT_KIND_SPINNING_PROJECTILE:
simple_effect:
        rotation_scale = 700;
probe_rotation_effect:
        player_probe_view_target_and_vectors(rotation_scale, &position, &direction, &distance);
emit_rotation_effect:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                                &position, &direction,
                       &cur_avatar_status.camera_rotation);
        break;
    case EFFECT_KIND_GROWING_SHOCK:
        player_probe_view_target_and_vectors(600, &position, &direction, &adjusted_distance);
        if (adjusted_distance != -1) {
            adjusted_distance = adjusted_distance / 600 - 8;
            if (adjusted_distance < 2) {
                adjusted_distance = 2;
            }
        } else {
            adjusted_distance = 10;
        }
        direction.vy = 0;
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, EFFECT_KIND_DROP_THEN_SHRINK,
                                &position, &direction, adjusted_distance);
        break;
    case EFFECT_KIND_VERTEX_SWARM:
        target_scale = 200;
select_actor_effect:
        actor = player_probe_view_target_and_vectors(target_scale, &position, &direction, &distance);
        if (actor == NULL) {
            kind = EFFECT_TARGET_ACTOR_NONE;
        } else {
            kind = actor - actor_status.actors;
        }
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                                &position, &direction, kind);
        break;
    case EFFECT_KIND_HOMING:
        target_scale = 500;
        goto select_actor_effect;
    case EFFECT_KIND_RING_WAVE:
        player_probe_view_target_and_vectors(700, &position, &direction, &distance);
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, EFFECT_KIND_RING_WAVE_BURST,
                                &position, &direction,
                       &cur_avatar_status.camera_rotation);
        break;
    case EFFECT_KIND_ACTOR_TURRET:
        rotation_scale = 300;
        goto probe_rotation_effect;
    case EFFECT_KIND_HOLDING_TRAIL:
        rotation_scale = 250;
        goto probe_rotation_effect;
    case EFFECT_KIND_RELAY_SEEKER:
    {
        s16 old_yaw = cur_avatar_status.camera_rotation.angles[1];
        cur_avatar_status.camera_rotation.angles[1] -=
            (u16)cur_avatar_status.magic_origin_offset.vx * 2;
        player_probe_view_target_and_vectors(150, &position, &direction, &distance);
        cur_avatar_status.magic_origin_offset.vx += 100;
        cur_avatar_status.camera_rotation.angles[1] = old_yaw;
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                                &position, &direction,
                       &cur_avatar_status.camera_rotation, 600, 60, 128, 140, 160);
        break;
    }
    case EFFECT_KIND_BOUNCE_FADE:
        simple_scale = 500;
        goto simple_probe;
    case EFFECT_KIND_TRIPLE_BURST_SEEKER_SEQUENCE:
        effect_id = EFFECT_KIND_TRIPLE_BURST_SEEKER;
        goto sequence_effect;
    case EFFECT_KIND_DELAYED_BURST:
        effect_id = EFFECT_KIND_TRIPLE_BURST_LINEAR;
sequence_effect: {
            const PlayerMagicSpawnRecord *record = player_magic_spawn_records;
            cur_avatar_status.magic_origin_offset = record->offset;
            player_probe_view_target_and_vectors(600, &position, &direction, &distance);
            effect = effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                               &position, &direction, &cur_avatar_status.camera_rotation);
            if (effect != NULL) {
                s32 index = effect - effect_status.records;
                record++;
                for (i = 3; i != -1; i--) {
                    cur_avatar_status.magic_origin_offset = record->offset;
                    player_probe_view_target_and_vectors(600, &position, &direction, &distance);
                    effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS,
                                        record->fields.effect_kind,
                                        &position, &direction, index);
                    record++;
                }
            }
            break;
        }
    case EFFECT_KIND_ACTOR_SEEK_GROWTH_CAST:
        player_probe_view_target_and_vectors(1000, &position, &direction, &distance);
        effect_id = EFFECT_KIND_ACTOR_SEEK_GROWTH;
        goto emit_rotation_effect;
    case EFFECT_KIND_RADIAL_GROWTH:
        player_probe_view_target_and_vectors(1000, &position, &direction, &distance);
        effect_id = EFFECT_KIND_HIDDEN_GROWTH_TRAIL;
        goto emit_simple_effect;
    case EFFECT_KIND_FLAT_SHOT:
        rotation_scale = 1000;
        goto probe_rotation_effect;
    case EFFECT_KIND_SPRAY_SEEKER:
        player_probe_view_target_and_vectors(50, NULL, &direction, &distance);
        override_position = *(const VECTOR **)(arguments += 4);
        position = *override_position;
        goto emit_rotation_effect;
    case EFFECT_KIND_GROUND_GROWTH_SCATTER_WEAPON:
    {
        const VECTOR *override_position;
        /* Cases 49 and 50 omit the rotation argument. */
        player_probe_view_target_and_vectors(550, NULL, &direction, &distance);
        override_position = *(const VECTOR **)(arguments += 4);
        position = *override_position;
        goto emit_simple_effect;
    }
    case EFFECT_KIND_CHARGED_BURST:
    {
        const VECTOR *override_position;
        override_position = *(const VECTOR **)(arguments += 4);
        position = *override_position;
        goto emit_simple_effect;
    }
    case EFFECT_KIND_SPINNING_LEVEL:
    case EFFECT_KIND_SPINNING_LEVEL_ALT_MODEL:
    case EFFECT_KIND_SPRAY_BURST:
        player_probe_view_target_and_vectors(900, &position, &direction, &distance);
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_id,
                                &position, &direction,
                       &cur_avatar_status.camera_rotation);
        break;
    case EFFECT_KIND_DEFENSE_BOOST:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_DEFENSE_BOOST,
                                &cur_avatar_status.camera_position,
                       &direction);
        cur_avatar_status.defense_boost_timer = 900;
        player_recalculate_combat_stats();
        break;
    case EFFECT_KIND_ATTACK_BOOST:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_ATTACK_BOOST,
                                &cur_avatar_status.camera_position,
                       &direction);
        cur_avatar_status.attack_boost_timer = 900;
        player_recalculate_combat_stats();
        break;
    case EFFECT_KIND_CURE_POISON:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_CURE_POISON,
                                &cur_avatar_status.camera_position,
                       &direction);
        break;
    case EFFECT_KIND_HEAL:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_HEAL,
                                &cur_avatar_status.camera_position,
                       &direction);
        break;
    case EFFECT_KIND_HEAL_AND_CURE:
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_HEAL_AND_CURE,
                                &cur_avatar_status.camera_position,
                       &direction);
        break;
    default:
        break;
    }
}

void player_sample_weapon_world_vertex(s32 vertex_index, VECTOR *output)
{
    SVECTOR offset;
    struct EulerAngles angles;

    angles.x = cur_avatar_status.camera_rotation.angles[0]
        - cur_avatar_status.equipped_weapon_record->rotation_offset_x;
    angles.y = cur_avatar_status.camera_rotation.angles[1]
        - cur_avatar_status.equipped_weapon_record->rotation_offset_y;
    angles.z = cur_avatar_status.camera_rotation.angles[2]
        + cur_avatar_status.equipped_weapon_record->rotation_offset_z;
    animation_sample_vertex(PLAYER_WEAPON_ASSET_INDEX, cur_avatar_status.weapon_attack_mode,
                  cur_avatar_status.weapon_attack_phase, vertex_index, &offset);
    offset.vx -= cur_avatar_status.equipped_weapon_record->position_offset_x;
    offset.vy += cur_avatar_status.equipped_weapon_record->position_offset_y;
    offset.vz -= cur_avatar_status.equipped_weapon_record->position_offset_z;
    vector_rotate_yxz(&angles, &offset, output);
    output->vx += cur_avatar_status.camera_position.vx;
    output->vz += cur_avatar_status.camera_position.vz;
    {
        s32 y = output->vy - PLAYER_CAMERA_EYE_OFFSET;
        s32 camera_y = cur_avatar_status.camera_vertical_offset + cur_avatar_status.camera_position.vy
            + cur_avatar_status.landing_vertical_offset;
        output->vy = y + camera_y;
    }
}

enum {
    PLAYER_WEAPON_MAGIC_POWER_MINIMUM = 60
};

b32 player_meets_weapon_magic_power_requirement(void)
{
    return cur_avatar_status.physical_power >= PLAYER_WEAPON_MAGIC_POWER_MINIMUM
           && cur_avatar_status.magic >= PLAYER_WEAPON_MAGIC_POWER_MINIMUM;
}

enum {
    WEAPON_ATTACK_EVENT_DISABLED_PHASE = 5000,
    WEAPON_EFFECT_HELD_PHASE = 99,
    /* Phase a held weapon effect takes when the charged shot is released. */
    WEAPON_EFFECT_LAUNCHED_PHASE = 0
};

void player_dispatch_weapon_magic(KF_ENUM_PARAM(EffectKind, s32) magic_id, b32 consume_mp,
                                  s32 effect_parameter)
{
    MagicRecord *record = &effect_status.magic_records[KF_ENUM_ENCODE(s32, magic_id)];
    VECTOR position;

    if (cur_avatar_status.vitals.current_mp < record->mp_cost) {
        return;
    }
    cur_avatar_status.selected_magic_record = record;
    if (consume_mp) {
        cur_avatar_status.magic_charge = 0;
        cur_avatar_status.vitals.current_mp -= record->mp_cost;
    }

    switch (magic_id) {
    case EFFECT_KIND_SPRAY_SEEKER:
        player_sample_weapon_world_vertex(player_magic_id_sequence.effect_ids[effect_parameter], &position);
        player_dispatch_magic_effect(magic_id, &position);
        break;
    case EFFECT_KIND_GROUND_GROWTH_SCATTER_WEAPON:
    case EFFECT_KIND_CHARGED_BURST:
        player_sample_weapon_world_vertex(0, &position);
        player_dispatch_magic_effect(magic_id, &position);
        break;
    case EFFECT_KIND_FLAT_SHOT:
        effect_parameter <<= 9;
        cur_avatar_status.magic_origin_offset.vx = rcos(effect_parameter) >> 3;
        cur_avatar_status.magic_origin_offset.vy = rsin(effect_parameter) >> 3;
        cur_avatar_status.magic_origin_offset.vz = 600;
        player_dispatch_magic_effect(magic_id);
        break;
    case EFFECT_KIND_SPRAY_BURST:
        for (effect_parameter = 0; effect_parameter < ANGLE_WRAP_MASK; effect_parameter += 684) {
            cur_avatar_status.magic_origin_offset.vx = rcos(effect_parameter) >> 3;
            cur_avatar_status.magic_origin_offset.vy = rsin(effect_parameter) >> 3;
            cur_avatar_status.magic_origin_offset.vz = 400;
            player_dispatch_magic_effect(magic_id);
        }
        break;
    default:
        cur_avatar_status.magic_origin_offset.vx = 200;
        cur_avatar_status.magic_origin_offset.vy = 200;
        cur_avatar_status.magic_origin_offset.vz = 400;
        player_dispatch_magic_effect(magic_id);
        break;
    }
}

void player_update_weapon_attack(void)
{
    KF_ENUM_PROMOTED(ObjectId) weapon_id = cur_avatar_status.equipped_weapon_id;
    WeaponRecordGame *weapon = cur_avatar_status.equipped_weapon_record;
    s16 phase;
    s32 phase_step;
    s32 phase_end;
    s32 sound_end;
    s32 sound_step;
    s32 hit_step;
    SVECTOR initial_vertex;
    struct EulerAngles rotation;
    VECTOR world_position;
    VECTOR step;
    VECTOR damage_position;
    VECTOR last_world;
    EffectRecord *effect;
    const VECTOR *damage_origin;
    s32 damage_amount;
    s32 index;
    s32 i;

    switch (weapon_id) {
    case ITEM_BOW:
    case ITEM_ARBALEST:
        phase = cur_avatar_status.weapon_attack_phase;
        if (phase != WEAPON_ATTACK_INACTIVE) {
            switch (cur_avatar_status.weapon_attack_mode) {
            case ANIMATION_CLIP_FIRST:
                if (phase == 0) {
                    KF_ENUM_PROMOTED(EffectKind) effect_kind;
                    KF_ENUM_PROMOTED(ObjectId) counter;

                    switch (weapon_id) {
                    case ITEM_BOW:
                        effect_kind = EFFECT_KIND_ARROW;
                        counter = ITEM_ARROW_FOR_THE_BOW;
                        break;
                    case ITEM_ARBALEST:
                        effect_kind = EFFECT_KIND_BOLT;
                        counter = ITEM_ELFS_BOLT;
                        break;
                    default:
                        break;
                    }

                    if (cur_avatar_status.equipped_accessory_id == ITEM_BALLISTIC_VARIANT_ACCESSORY
                       || cur_avatar_status.equipped_extra_id == ITEM_BALLISTIC_VARIANT_ACCESSORY) {
                        /* Selects the paired ballistic kind 47 or 48. */
                        effect_kind = KF_ENUM_DECODE(KF_ENUM_PROMOTED(EffectKind),
                                                     KF_ENUM_ENCODE(s32, effect_kind) + 17);
                    }
                    if (event_item_counters_table[KF_ENUM_ENCODE(s32, counter)] != 0) {
                        event_item_counters_table[KF_ENUM_ENCODE(s32, counter)]--;
                        cur_avatar_status.weapon_effect = effect_construct_record(
                            10, EFFECT_USE_PLAYER_MAGIC | EFFECT_TARGET_ACTORS, effect_kind, &cur_avatar_status.camera_position,
                            NULL, &cur_avatar_status.camera_rotation);
                        effect = cur_avatar_status.weapon_effect;
                        if (effect != NULL) {
                            effect->phase = WEAPON_EFFECT_HELD_PHASE;
                        }
                    } else {
                        cur_avatar_status.weapon_effect = NULL;
                    }
                }

                cur_avatar_status.weapon_attack_phase += weapon->attack_phase_step;
                if (cur_avatar_status.weapon_attack_phase >= ANGLE_WRAP_MASK) {
                    cur_avatar_status.weapon_attack_phase = ANGLE_WRAP_MASK;
                }
                if (cur_avatar_status.weapon_attack_phase >= weapon->normal_attack_end_phase) {
                    if (cur_avatar_status.attack_charge_current == 0
                       && cur_avatar_status.equipped_weapon_id == ITEM_BOW) {
                        audio_play_sound(3, 110);
                    }
                    cur_avatar_status.attack_charge_current =
                        ((cur_avatar_status.weapon_attack_phase - weapon->normal_attack_end_phase) * PLAYER_CHARGE_FULL)
                        / (ANGLE_WRAP_MASK - weapon->normal_attack_end_phase);
                } else {
                    cur_avatar_status.attack_charge_current = 0;
                }

                effect = cur_avatar_status.weapon_effect;
                if (effect != NULL) {
                    rotation.x = cur_avatar_status.camera_rotation.angles[0] - weapon->rotation_offset_x;
                    rotation.y = cur_avatar_status.camera_rotation.angles[1] - weapon->rotation_offset_y;
                    rotation.z = cur_avatar_status.camera_rotation.angles[2] + weapon->rotation_offset_z;
                    animation_sample_vertex(32, cur_avatar_status.weapon_attack_mode,
                                   cur_avatar_status.weapon_attack_phase,
                                   weapon->initial_vertex_index, &initial_vertex);
                    initial_vertex.vx -= weapon->position_offset_x;
                    initial_vertex.vy += weapon->position_offset_y;
                    initial_vertex.vz -= weapon->position_offset_z;
                    vector_rotate_yxz(&rotation, &initial_vertex, &world_position);
                    effect->position.vx = cur_avatar_status.camera_position.vx + world_position.vx;
                    effect->position.vz = cur_avatar_status.camera_position.vz + world_position.vz;
                    effect->position.vy = cur_avatar_status.camera_position.vy + world_position.vy
                        + cur_avatar_status.camera_vertical_offset + cur_avatar_status.landing_vertical_offset
                        - PLAYER_CAMERA_EYE_OFFSET;

                    animation_sample_vertex(32, cur_avatar_status.weapon_attack_mode,
                                   cur_avatar_status.weapon_attack_phase,
                                   weapon->final_vertex_index, &initial_vertex);
                    initial_vertex.vx -= weapon->position_offset_x;
                    initial_vertex.vy += weapon->position_offset_y;
                    initial_vertex.vz -= weapon->position_offset_z;
                    vector_rotate_yxz(&rotation, &initial_vertex, &last_world);
                    vector_displacement_to_pitch_yaw(world_position.vx - last_world.vx,
                                  world_position.vy - last_world.vy,
                                  world_position.vz - last_world.vz,
                                                     (struct EulerAngles *)&effect->rotation);
                }
                if ((cur_avatar_status.pad_buttons.current & pad_square_mask) != 0) {
                    return;
                }
                if (effect != NULL) {
                    effect->phase = WEAPON_EFFECT_LAUNCHED_PHASE;
                    pitch_yaw_to_forward_vector(
                        (const struct EulerAngles *)&effect->rotation,
                        &effect->direction);
                    vector3s_scale_shift12((cur_avatar_status.attack_charge_current * 900) / PLAYER_CHARGE_FULL,
                                           &effect->direction);
                    effect->updates_remaining = 50;
                    effect->cache_tail.payload.ballistic.origin_y = effect->position.vy;
                }
                cur_avatar_status.weapon_attack_mode = ANIMATION_CLIP_SECOND;
                cur_avatar_status.weapon_attack_phase = WEAPON_ATTACK_START;
                return;
            case ANIMATION_CLIP_SECOND:
                cur_avatar_status.weapon_attack_phase = phase + 400;
                if (cur_avatar_status.weapon_attack_phase >= ANGLE_WRAP_MASK) {
                    cur_avatar_status.weapon_attack_phase = WEAPON_ATTACK_INACTIVE;
                    cur_avatar_status.attack_charge_current = 0;
                }
                break;
            }
            return;
        }
        cur_avatar_status.attack_charge_current = 0;
        cur_avatar_status.weapon_charge_delay = 0;
        return;
    case OBJECT_NONE:
        return;
    }

    if (cur_avatar_status.weapon_attack_phase != WEAPON_ATTACK_INACTIVE) {
        if (cur_avatar_status.weapon_attack_mode == ANIMATION_CLIP_FIRST) {
            phase_step = weapon->attack_phase_step;
            phase_end = weapon->normal_attack_end_phase;
            sound_end = weapon->normal_attack_sound_phase;
            hit_step = 0;
            sound_step = 0;
        } else {
            phase_step = weapon->alternate_attack_phase_step;
            phase_end = weapon->alternate_attack_end_phase;
            hit_step = weapon->magic_phase_step;
            sound_end = weapon->alternate_attack_sound_end_phase;
            sound_step = weapon->alternate_attack_sound_phase_step;
        }
        cur_avatar_status.weapon_attack_phase += phase_step;

        if (cur_avatar_status.weapon_attack_mode == ANIMATION_CLIP_FIRST
           && weapon->initial_effect_id != MAGIC_NONE
           && cur_avatar_status.weapon_attack_fully_charged != 0
           && player_meets_weapon_magic_power_requirement()
           && (cur_avatar_status.pad_buttons.current & pad_primary_magic_mask) != 0) {
            if (cur_avatar_status.weapon_attack_phase >= weapon->magic_window_start
               && cur_avatar_status.weapon_attack_phase <= weapon->magic_window_end) {
                if (cur_avatar_status.weapon_magic_shots_configured != 0) {
                    player_dispatch_weapon_magic(weapon->initial_effect_id,
                                   cur_avatar_status.weapon_magic_shots_configured == weapon->magic_shots,
                                   cur_avatar_status.weapon_magic_shots_configured);
                    cur_avatar_status.weapon_magic_shots_configured--;
                }
            } else {
                cur_avatar_status.weapon_magic_shots_configured = 0;
            }
        }

        if (cur_avatar_status.weapon_attack_phase >= cur_avatar_status.weapon_next_sound_phase
           && cur_avatar_status.weapon_attack_phase
            < cur_avatar_status.weapon_next_sound_phase + phase_step) {
            audio_play_sound(weapon->sound_id, 80);
            if (cur_avatar_status.weapon_next_sound_phase >= sound_end) {
                cur_avatar_status.weapon_next_sound_phase = WEAPON_ATTACK_EVENT_DISABLED_PHASE;
            } else {
                cur_avatar_status.weapon_next_sound_phase += sound_step;
            }
        }

        if (cur_avatar_status.weapon_attack_phase >= cur_avatar_status.weapon_attack_window
           && cur_avatar_status.weapon_attack_phase
            < cur_avatar_status.weapon_attack_window + phase_step) {
            cur_avatar_status.weapon_guard_active = FALSE;
            if (cur_avatar_status.weapon_attack_mode == ANIMATION_CLIP_SECOND) {
                if (cur_avatar_status.equipped_weapon_id == ITEM_GUARDING_WEAPON
                   && (cur_avatar_status.pad_buttons.current & pad_primary_magic_mask) != 0) {
                    cur_avatar_status.weapon_attack_phase -= phase_step;
                    cur_avatar_status.weapon_guard_active = TRUE;
                    return;
                }
                if (weapon->release_effect_id != MAGIC_NONE) {
                    player_dispatch_weapon_magic(weapon->release_effect_id,
                                   cur_avatar_status.weapon_attack_phase >= phase_end,
                                                 (cur_avatar_status.weapon_attack_phase - weapon->alternate_attack_window_start)
                                                 / hit_step);
                }
            }

            if (cur_avatar_status.weapon_attack_phase >= phase_end) {
                s32 coordinate;

                cur_avatar_status.weapon_attack_window = WEAPON_ATTACK_EVENT_DISABLED_PHASE;
                cur_avatar_status.weapon_charge_delay = 10;
                damage_amount = cur_avatar_status.attack_charge_committed;
                damage_origin = &damage_position;
                cur_avatar_status.attack_charge_current = 0;
                coordinate = cur_avatar_status.camera_position.vx;
                damage_position.vx = coordinate;
                damage_position.vy = cur_avatar_status.camera_position.vy - 1000;
                coordinate = cur_avatar_status.camera_position.vz;
                damage_position.vz = coordinate;
            } else {
                cur_avatar_status.weapon_attack_window += hit_step;
                damage_origin = NULL;
                damage_amount = cur_avatar_status.attack_charge_committed >> 2;
            }

            initial_vertex.vx = 0;
            initial_vertex.vy = 0;
            initial_vertex.vz = weapon->attack_angle;
            rotation.x = -cur_avatar_status.camera_rotation_target.angles[0];
            rotation.y = cur_avatar_status.camera_rotation_target.angles[1];
            rotation.z = 0;
            vector_rotate_yxz(&rotation, &initial_vertex, &step);
            step.vy = ((3600 - weapon->attack_angle) * step.vy) / 1800;
            step.vx /= 4;
            step.vy /= 4;
            step.vz /= 4;
            world_position.vx = cur_avatar_status.camera_position.vx;
            world_position.vy = cur_avatar_status.camera_position.vy - 800;
            world_position.vz = cur_avatar_status.camera_position.vz;
            for (i = 3; i != -1; i--) {
                world_position.vx += step.vx;
                world_position.vy += step.vy;
                world_position.vz += step.vz;
                index = actor_find_overlap_excluding_target_type3(world_position.vx, world_position.vy,
                                       world_position.vz, 400, 600);
                if (index != ACTOR_INDEX_NONE) {
                    Actor *actor = &actor_status.actors[index];
                    TargetGroup *group = &actor_status.target_groups[actor->group_index];
                    s32 bearing = vector_xz_to_angle(actor->position.vx - cur_avatar_status.camera_position.vx,
                                                      actor->position.vz - cur_avatar_status.camera_position.vz);
                    if (angle_within_tolerance(cur_avatar_status.camera_rotation.angles[1],
                                               bearing, group->player_facing_tolerance)
                       && angle_within_tolerance(actor->rotation.y,
                                                  bearing + ANGLE_HALF_TURN, group->actor_facing_tolerance)) {
                        actor_apply_magic_to_actor(index, cur_avatar_status.physical_power,
                                       cur_avatar_status.attack_components[0],
                                       cur_avatar_status.attack_components[1],
                                       cur_avatar_status.attack_components[2],
                                       cur_avatar_status.attack_components[3],
                                       cur_avatar_status.attack_components[4],
                                       cur_avatar_status.attack_components[5],
                                       cur_avatar_status.attack_components[6],
                                       cur_avatar_status.attack_components[7],
                                       damage_amount,
                                       ACTOR_DAMAGE_FROM_PLAYER | ACTOR_DAMAGE_PHYSICAL, damage_origin);
                        break;
                    }
                }
            }
        }

        if (cur_avatar_status.weapon_attack_phase > ANGLE_WRAP_MASK) {
            cur_avatar_status.weapon_attack_phase = WEAPON_ATTACK_INACTIVE;
            cur_avatar_status.weapon_magic_shots_configured = 0;
        }
        return;
    }
    if ((cur_avatar_status.pad_buttons.current & pad_square_mask) == 0) {
        if (cur_avatar_status.weapon_charge_delay == 0) {
            s32 gain = player_charge_gain_for_rank(cur_avatar_status.physical_power,
                                      weapon->charge_rank) * 2;
            if (cur_avatar_status.equipped_leg_id == ITEM_HALF_WEAPON_CHARGE_LEG) {
                gain >>= 1;
            }
            if ((cur_avatar_status.equipped_accessory_id == ITEM_PHYSICAL_POWER_BONUS_ACCESSORY
                || cur_avatar_status.equipped_extra_id == ITEM_PHYSICAL_POWER_BONUS_ACCESSORY)
               && cur_avatar_status.equipped_weapon_id == ITEM_GUARDING_WEAPON) {
                gain *= 2;
            }
            cur_avatar_status.attack_charge_current += gain;
            if (cur_avatar_status.attack_charge_current > PLAYER_CHARGE_FULL) {
                cur_avatar_status.attack_charge_current = PLAYER_CHARGE_FULL;
            }
        } else {
            cur_avatar_status.weapon_charge_delay--;
        }
    }
}

void player_select_magic_action(KF_ENUM_PARAM(EffectKind, s32) magic_id)
{
    MagicRecord *record;
    u16 mp_cost;
    /* Retail reserves an unreferenced 8-byte frame slot. */
    s16 frame_reserve[4];

    if (cur_avatar_status.queued_magic_action.magic_id != MAGIC_NONE ||
        magic_id == MAGIC_NONE) {
        return;
    }

    record = &effect_status.magic_records[KF_ENUM_ENCODE(s32, magic_id)];
    if (cur_avatar_status.vitals.current_mp < record->mp_cost) {
        return;
    }

    if (cur_avatar_status.equipped_weapon_id == ITEM_ICE_BLADE && magic_id < EFFECT_KIND_GROWING_SHOCK) {
        if (magic_id >= EFFECT_KIND_GROUND_GROWTH_SCATTER) {
            return;
        }
    }
    if (cur_avatar_status.equipped_body_id == ITEM_MAGIC_LIMITING_BODY && magic_id >= EFFECT_KIND_GROWING_SHOCK) {
        if (magic_id < EFFECT_KIND_GROUND_GROWTH) {
            return;
        }
        if (magic_id < EFFECT_KIND_SPINNING_SCALE_BURST) {
            if (magic_id >= EFFECT_KIND_SCREEN_TINT) {
                return;
            }
        }
    }

    switch (magic_id) {
    case EFFECT_KIND_CURE_POISON:
    case EFFECT_KIND_HEAL:
    case EFFECT_KIND_HEAL_AND_CURE:
        break;
    case EFFECT_KIND_DEFENSE_BOOST:
        if (cur_avatar_status.defense_boost_timer != 0) {
            return;
        }
        break;
    case EFFECT_KIND_ATTACK_BOOST:
        if (cur_avatar_status.attack_boost_timer != 0) {
            return;
        }
        break;
    case EFFECT_KIND_SCREEN_TINT:
        cur_avatar_status.magic_tint_phase_limit = 900;
        cur_avatar_status.vitals.current_mp -= record->mp_cost;
        return;
    default:
        goto charge_gate;
    }
    cur_avatar_status.queued_magic_action.casts_remaining = 1;
    cur_avatar_status.queued_magic_action.repeat_interval = 1;

charge_gate:
    if (cur_avatar_status.magic_charge < PLAYER_CHARGE_FULL) {
        return;
    }
    cur_avatar_status.magic_charge = 0;
    mp_cost = record->mp_cost;
    cur_avatar_status.queued_magic_action.magic_id = magic_id;
    cur_avatar_status.magic_origin_offset.vx = -200;
    cur_avatar_status.magic_origin_offset.vy = 200;
    cur_avatar_status.magic_origin_offset.vz = 400;
    cur_avatar_status.queued_magic_action.countdown = 1;
    cur_avatar_status.vitals.current_mp -= mp_cost;

    switch (magic_id) {
    case EFFECT_KIND_ACTOR_TURRET:
        cur_avatar_status.magic_origin_offset.vx = 0;
        cur_avatar_status.magic_origin_offset.vy = -512;
        cur_avatar_status.magic_origin_offset.vz = 2000;
    /* Retail falls through to the shared action-byte stores. */
    case EFFECT_KIND_BOUNCE_FADE:
    case EFFECT_KIND_SPINNING_PROJECTILE:
    case EFFECT_KIND_VERTEX_SWARM:
    case EFFECT_KIND_HOLDING_TRAIL:
    case EFFECT_KIND_GROUND_GROWTH_SCATTER:
    case EFFECT_KIND_RING_WAVE:
    case EFFECT_KIND_GROWING_SHOCK:
    case EFFECT_KIND_SCREEN_TINT:
        cur_avatar_status.queued_magic_action.casts_remaining = 1;
        cur_avatar_status.queued_magic_action.repeat_interval = 1;
        break;
    case EFFECT_KIND_RELAY_SEEKER:
        cur_avatar_status.magic_origin_offset.vx = -200;
        cur_avatar_status.queued_magic_action.casts_remaining = 5;
        cur_avatar_status.queued_magic_action.repeat_interval = 2;
        break;
    case EFFECT_KIND_HOMING:
        cur_avatar_status.queued_magic_action.casts_remaining = 6;
        cur_avatar_status.queued_magic_action.repeat_interval = 1;
        break;
    case EFFECT_KIND_FALLING_DROP:
    case EFFECT_KIND_EXPANDING_RING:
        cur_avatar_status.queued_magic_action.casts_remaining = 1;
        cur_avatar_status.queued_magic_action.repeat_interval = 1;
        cur_avatar_status.magic_origin_offset.vz = 0;
        cur_avatar_status.magic_origin_offset.vy = 0;
        cur_avatar_status.magic_origin_offset.vx = 0;
        break;
    case EFFECT_KIND_GROUND_GROWTH:
        cur_avatar_status.queued_magic_action.casts_remaining = 7;
        cur_avatar_status.queued_magic_action.repeat_interval = 1;
        break;
    case EFFECT_KIND_DROP_FROM_ABOVE_BURST:
        cur_avatar_status.queued_magic_action.casts_remaining = 6;
        cur_avatar_status.queued_magic_action.repeat_interval = 2;
        break;
    default:
        break;
    }

    cur_avatar_status.selected_magic_record = record;
}

#define PLAYER_MOVE_COLLISION_MODE \
        (COLLISION_QUERY_SHAPES | COLLISION_QUERY_ACTORS | COLLISION_QUERY_MAP_OBJECTS)

enum {
    PLAYER_MOVE_SLIDE_RADIUS = 880,
    PLAYER_MOVE_DEFLECTION_ANGLE = 32,
    PLAYER_MOVE_STEP = 22,
    PLAYER_MOVE_STEP_UP_TOLERANCE = 1280,
    PLAYER_MOVE_COLLISION_RETRY_LIMIT = 2
};

b32 player_move_horizontal(s32 heading, s32 distance)
{
    s32 dx = (-rsin(heading) * distance) >> FIXED12_BITS;
    s32 dz = (rcos(heading) * distance) >> FIXED12_BITS;
    s32 initial_dx = dx;
    s32 initial_dz = dz;
    VECTOR next;
    KF_ENUM_PARAM(CollisionHitFlags, s32) flags;
    s32 angle;
    s32 radius;
    s32 slide_distance;
    b32 slide_attempted;
    s32 collision_retry;
    b32 result;
    b32 diagonal_retry;
    b32 high_collision;
    SVECTOR delta;
    KF_ENUM_STORAGE(QuarterTurn, s32) diagonal_kind;

    result = FALSE;
    collision_retry = 0;
    slide_attempted = FALSE;
    diagonal_retry = FALSE;

retry: {
        next.vx = cur_avatar_status.camera_position.vx + dx;
        next.vz = cur_avatar_status.camera_position.vz + dz;
        flags = collision_query_world(next.vx, cur_avatar_status.camera_position.vy, next.vz,
                              PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT,
                              PLAYER_MOVE_COLLISION_MODE);
        if (flags == COLLISION_HIT_NONE) {
accept_position:
            cur_avatar_status.camera_position.vx = next.vx;
            cur_avatar_status.camera_position.vz = next.vz;
            cur_avatar_status.map_layer_index = COLLISION_CACHE_LAYER;
            result = TRUE;
            goto done;
        }

        high_collision = FALSE;
        do {
            if ((flags & ~(COLLISION_HIT_AXIS | COLLISION_HIT_FLOOR)) == COLLISION_HIT_NONE) {
                s32 collision_height = COLLISION_CACHE_RESULT;
                high_collision = TRUE;
                if (collision_height + PLAYER_MOVE_STEP_UP_TOLERANCE >= cur_avatar_status.camera_position.vy
                   && cur_avatar_status.death_state == PLAYER_REACTION_NORMAL
                   && (COLLISION_CACHE_HEIGHT_LIMIT - collision_height)
                    < -PLAYER_HEIGHT) {
                    goto accept_position;
                }
            }
        } while (0);

        if ((flags & (COLLISION_HIT_ACTOR | COLLISION_HIT_MAP_OBJECT)) != COLLISION_HIT_NONE) {
            collision_retry++;
            if (collision_retry == PLAYER_MOVE_COLLISION_RETRY_LIMIT) {
                goto done;
            }
            collision_cache_load_hit_bounds();
            delta.vx = (u16)COLLISION_CACHE_POSITION.vx
                - (u16)cur_avatar_status.camera_position.vx;
            delta.vz = (u16)COLLISION_CACHE_POSITION.vz
                - (u16)cur_avatar_status.camera_position.vz;
            angle = vector_xz_to_angle(delta.vx, delta.vz);
            angle = angle_mod_delta_le_half_turn(heading, angle)
                ? angle + (ANGLE_HALF_TURN - PLAYER_MOVE_DEFLECTION_ANGLE)
                : angle + (ANGLE_HALF_TURN + PLAYER_MOVE_DEFLECTION_ANGLE);
            angle &= ANGLE_WRAP_MASK;
            radius = COLLISION_CACHE_RADIUS + PLAYER_MOVE_SLIDE_RADIUS;
            delta.vx = (-rsin(angle) * radius) >> FIXED12_BITS;
            delta.vz = (rcos(angle) * radius) >> FIXED12_BITS;
            next.vx = COLLISION_CACHE_POSITION.vx + delta.vx;
            next.vz = COLLISION_CACHE_POSITION.vz + delta.vz;
            dx = next.vx - cur_avatar_status.camera_position.vx;
            dz = next.vz - cur_avatar_status.camera_position.vz;
            goto retry;
        }

        if (!slide_attempted) {
            slide_distance = distance - PLAYER_MOVE_STEP;
            while (slide_distance >= 0) {
                next.vx = cur_avatar_status.camera_position.vx
                    + ((-rsin(heading) * slide_distance) >> FIXED12_BITS);
                next.vz = cur_avatar_status.camera_position.vz
                    + ((rcos(heading) * slide_distance) >> FIXED12_BITS);
                if (collision_query_world(next.vx, cur_avatar_status.camera_position.vy,
                                   next.vz, PLAYER_COLLISION_RADIUS,
                                   PLAYER_HEIGHT,
                                   PLAYER_MOVE_COLLISION_MODE) == COLLISION_HIT_NONE) {
                    cur_avatar_status.camera_position.vx = next.vx;
                    cur_avatar_status.camera_position.vz = next.vz;
                    break;
                }
                slide_distance -= PLAYER_MOVE_STEP;
            }
            slide_attempted = TRUE;
        }

        if (high_collision || (flags & COLLISION_HIT_AXIS) != COLLISION_HIT_NONE) {
axis_retry:
            if (dx != 0) {
                dx = 0;
                goto retry;
            }
            if (dz != 0) {
                dz = 0;
                dx = initial_dx;
                goto retry;
            }
        }
        if ((flags & COLLISION_HIT_DIAGONAL) != COLLISION_HIT_NONE) {
            do {
                if (diagonal_retry) {
                    goto axis_retry;
                }
                diagonal_retry = TRUE;
            } while (0);
            diagonal_kind = KF_ENUM_DECODE(QuarterTurn,
                COLLISION_CACHE_SHAPE->quarter_turns & MAP_CELL_QUARTER_TURN_MASK);
            if (diagonal_kind == QUARTER_TURN_0 || diagonal_kind == QUARTER_TURN_2) {
                dx = (initial_dx + initial_dz) >> 1;
                dz = dx;
            } else {
                dx = (initial_dx - initial_dz) >> 1;
                dz = -dx;
            }
            goto retry;
        }
        result = FALSE;
    }
done:
    cur_avatar_status.frame_displacement.vx = dx;
    cur_avatar_status.frame_displacement.vz = dz;
    return result;
}

#define PLAYER_MOTION_COLLISION_MASK \
        (COLLISION_QUERY_SHAPES | COLLISION_QUERY_ACTORS | COLLISION_QUERY_MAP_OBJECTS)

enum {
    COLLISION_DEPTH_ARM_HEIGHT = 200,
    COLLISION_DEPTH_DEATH_LIMIT = 32000,
    PLAYER_LANDING_SOUND_ID = 12,
    PLAYER_LANDING_SOUND_MIN_MAGNITUDE = 320,
    PLAYER_LANDING_SOUND_MAX_EXCESS = 896,
    PLAYER_LANDING_SOUND_BASE_VOLUME = 32
};

void player_check_fall_death(void)
{
    if (cur_avatar_status.vertical_velocity >= COLLISION_DEPTH_ARM_HEIGHT
       && (COLLISION_CACHE_RESULT - cur_avatar_status.camera_position.vy)
        > COLLISION_DEPTH_DEATH_LIMIT) {
        player_death_begin(NULL);
        cur_avatar_status.fatal_fall_latch = TRUE;
    }
}

void player_play_landing_sound(s32 magnitude)
{
    s32 volume = magnitude;

    if (volume >= PLAYER_LANDING_SOUND_MIN_MAGNITUDE) {
        volume -= PLAYER_LANDING_SOUND_MIN_MAGNITUDE;
        if (volume > PLAYER_LANDING_SOUND_MAX_EXCESS) {
            volume = PLAYER_LANDING_SOUND_MAX_EXCESS;
        }
        audio_play_sound(PLAYER_LANDING_SOUND_ID,
                         (volume >> 3) + PLAYER_LANDING_SOUND_BASE_VOLUME);
    }
}

void player_update_vertical_motion(void)
{
    s32 next_y;
    s32 height_difference;
    KF_ENUM_PARAM(CollisionHitFlags, s32) collision_flags;
    s32 impact;
    s32 bob;
    s32 movement_speed;
    const s32 *floor_result;

    collision_probe_floor_height(cur_avatar_status.camera_position.vx,
                  cur_avatar_status.camera_position.vy,
                  cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT);
    cur_avatar_status.frame_displacement.vy = 0;

    switch (cur_avatar_status.vertical_motion_state) {
    case PLAYER_VERTICAL_GROUNDED:
        break;

    case PLAYER_VERTICAL_FALLING:
        player_check_fall_death();
        cur_avatar_status.camera_position.vy += cur_avatar_status.vertical_velocity;
        cur_avatar_status.frame_displacement.vy = cur_avatar_status.vertical_velocity;
        cur_avatar_status.vertical_velocity += 40;
        if (COLLISION_CACHE_RESULT + 100 < cur_avatar_status.camera_position.vy) {
            cur_avatar_status.camera_position.vy = COLLISION_CACHE_RESULT;
            cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_GROUNDED;
        }
        goto finish;

    case PLAYER_VERTICAL_STEP_UP:
        player_check_fall_death();
        cur_avatar_status.camera_position.vy += cur_avatar_status.vertical_velocity;
        if (cur_avatar_status.camera_position.vy <= COLLISION_CACHE_RESULT
           || cur_avatar_status.vertical_velocity >= 0) {
            if (COLLISION_CACHE_RESULT
                < cur_avatar_status.camera_position.vy - cur_avatar_status.vertical_velocity) {
                cur_avatar_status.camera_position.vy = COLLISION_CACHE_RESULT;
            }
            cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_GROUNDED;
        }
        cur_avatar_status.frame_displacement.vy = cur_avatar_status.vertical_velocity;
        cur_avatar_status.vertical_velocity += 5;
        goto finish;

    case PLAYER_VERTICAL_DEEP_FALL:
        player_check_fall_death();
        next_y = cur_avatar_status.camera_position.vy + cur_avatar_status.vertical_velocity;
        collision_flags = collision_query_world(cur_avatar_status.camera_position.vx, next_y,
                                         cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS,
                                         PLAYER_HEIGHT, PLAYER_MOTION_COLLISION_MASK);
        if (collision_flags == COLLISION_HIT_NONE) {
            cur_avatar_status.frame_displacement.vy = cur_avatar_status.vertical_velocity;
            cur_avatar_status.vertical_velocity += 40;
            cur_avatar_status.vertical_motion_pitch_offset = cur_avatar_status.vertical_velocity >> 1;
            cur_avatar_status.camera_position.vy = next_y;
            goto finish;
        }
        if (cur_avatar_status.vertical_velocity < 0) {
            cur_avatar_status.vertical_velocity = 0;
            goto finish;
        }
        player_play_landing_sound(cur_avatar_status.vertical_velocity);
        if (cur_avatar_status.vertical_velocity >= 480) {
            impact = (cur_avatar_status.vertical_velocity * cur_avatar_status.vertical_velocity) >> 12;
            player_apply_damage_reaction(NULL, (impact * impact * impact) / PLAYER_VERTICAL_IMPACT_DIVISOR, 0);
        }
        if ((collision_flags & COLLISION_HIT_FLOOR) != COLLISION_HIT_NONE) {
            cur_avatar_status.camera_position.vy = COLLISION_CACHE_RESULT;
        } else {
            collision_cache_load_hit_bounds();
            next_y = COLLISION_CACHE_POSITION.vy
                - COLLISION_CACHE_INTERACTION_HEIGHT - 1;
            collision_flags = collision_query_world(cur_avatar_status.camera_position.vx, next_y,
                               cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS,
                               PLAYER_HEIGHT, PLAYER_MOTION_COLLISION_MASK);
            if (collision_flags == COLLISION_HIT_NONE) {
                cur_avatar_status.camera_position.vy = next_y;
            }
        }
        cur_avatar_status.landing_vertical_offset = 1;
        cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_LANDING;
    /* Fall through: the landing response starts this frame. */
    case PLAYER_VERTICAL_LANDING:
        if (cur_avatar_status.landing_vertical_offset > 0) {
            cur_avatar_status.landing_vertical_offset += cur_avatar_status.vertical_velocity >> 2;
        }
        cur_avatar_status.vertical_velocity -= 100;
        if (cur_avatar_status.vertical_motion_pitch_offset > 0) {
            if (cur_avatar_status.vertical_velocity > 0) {
                cur_avatar_status.vertical_motion_pitch_offset += 10;
            } else {
                cur_avatar_status.vertical_motion_pitch_offset -= 30;
            }
        }
        if (cur_avatar_status.landing_vertical_offset <= 0
           && cur_avatar_status.vertical_motion_pitch_offset <= 0) {
            cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_GROUNDED;
            cur_avatar_status.vertical_velocity = 0;
            cur_avatar_status.landing_vertical_offset = 0;
            cur_avatar_status.vertical_motion_pitch_offset = 0;
        }
        break;

    default:
        goto finish;
    }

    floor_result = &COLLISION_CACHE_RESULT;
    height_difference = *floor_result - cur_avatar_status.camera_position.vy;
    if (height_difference < 0) {
        if (height_difference >= -256) {
            if (height_difference < -128) {
                cur_avatar_status.camera_position.vy -= 128;
            } else {
                cur_avatar_status.camera_position.vy = *floor_result;
            }
        } else if (height_difference >= -512) {
            cur_avatar_status.camera_position.vy -= 256;
        } else {
            movement_speed = cur_avatar_status.movement_speed.signed_value;
            cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_STEP_UP;
            cur_avatar_status.vertical_velocity = movement_speed > 200 ? -300 : -150;
            cur_avatar_status.landing_vertical_offset = 0;
            cur_avatar_status.vertical_motion_pitch_offset = 0;
        }
    } else if (height_difference > 0) {
        collision_flags = collision_query_world(cur_avatar_status.camera_position.vx,
                           cur_avatar_status.camera_position.vy + 1,
                           cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS,
                           PLAYER_HEIGHT, PLAYER_MOTION_COLLISION_MASK);
        if (collision_flags == COLLISION_HIT_NONE) {
            if (height_difference <= 256) {
                if (height_difference >= 129) {
                    cur_avatar_status.camera_position.vy += 128;
                } else {
                    cur_avatar_status.camera_position.vy = *floor_result;
                }
            } else if (height_difference <= 512) {
                cur_avatar_status.camera_position.vy += 256;
            } else {
                cur_avatar_status.vertical_motion_state = height_difference > 1024
                    ? PLAYER_VERTICAL_DEEP_FALL : PLAYER_VERTICAL_FALLING;
                cur_avatar_status.vertical_velocity = 40;
                cur_avatar_status.landing_vertical_offset = 0;
                cur_avatar_status.vertical_motion_pitch_offset = 0;
            }
        }
    }

finish:
    if (cur_avatar_status.vertical_motion_state == PLAYER_VERTICAL_GROUNDED) {
        if (cur_avatar_status.walking_bob_enabled != PLAYER_OPTION_OFF) {
            cur_avatar_status.walking_bob_phase =
                (cur_avatar_status.walking_bob_phase + cur_avatar_status.movement_speed.unsigned_value)
                & ANGLE_WRAP_MASK;
            bob = rsin(cur_avatar_status.walking_bob_phase) >> 5;
            if (bob < 0) {
                bob = -bob;
            }
            cur_avatar_status.camera_vertical_offset = bob - (bob >> 2);
        } else {
            cur_avatar_status.camera_vertical_offset = 0;
        }
    }
    player_update_collision_bounds();
}

b32 player_move_reaction_with_collision(void)
{
    VECTOR next;
    KF_ENUM_PARAM(CollisionHitFlags, s32) flags;
    s32 length;
    s32 remaining;
    s32 minimum_length;

    next.vx = cur_avatar_status.camera_position.vx + cur_avatar_status.reaction.damage.rotation.vx;
    next.vy = cur_avatar_status.camera_position.vy + cur_avatar_status.reaction.damage.rotation.vy;
    next.vz = cur_avatar_status.camera_position.vz + cur_avatar_status.reaction.damage.rotation.vz;

    flags = collision_query_world(next.vx, next.vy, next.vz,
                                  PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT,
                                  PLAYER_MOTION_COLLISION_MASK);
    if (flags == COLLISION_HIT_NONE) {
accept:
        if (cur_avatar_status.reaction.damage.rotation.vy >= 160
           && COLLISION_CACHE_RESULT - cur_avatar_status.camera_position.vy
            > COLLISION_DEPTH_DEATH_LIMIT) {
            player_death_begin(NULL);
            cur_avatar_status.fatal_fall_latch = TRUE;
        }
        cur_avatar_status.camera_position.vx = next.vx;
        cur_avatar_status.camera_position.vy = next.vy;
        cur_avatar_status.camera_position.vz = next.vz;
        cur_avatar_status.reaction.damage.rotation.vy += 32;
        goto accepted;
    }

    next.vy = cur_avatar_status.camera_position.vy;
    flags = collision_query_world(next.vx, next.vy, next.vz,
                                  PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT,
                                  PLAYER_MOTION_COLLISION_MASK);
    if (flags == COLLISION_HIT_NONE) {
        cur_avatar_status.reaction.damage.rotation.vy = 1;
        flags = collision_query_world(next.vx, next.vy, next.vz,
                                      PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT,
                                      PLAYER_MOTION_COLLISION_MASK);
        if (flags == COLLISION_HIT_NONE) {
            minimum_length = 32;
scale_motion:
            length = fixed_vector2_length(cur_avatar_status.reaction.damage.rotation.vx,
                                          cur_avatar_status.reaction.damage.rotation.vz);
            if (length <= minimum_length) {
                cur_avatar_status.reaction.damage.rotation.vz = 0;
                cur_avatar_status.reaction.damage.rotation.vx = 0;
                goto exhausted;
            }
            remaining = length - minimum_length;
            cur_avatar_status.reaction.damage.rotation.vx =
                (cur_avatar_status.reaction.damage.rotation.vx * remaining) / length;
            cur_avatar_status.reaction.damage.rotation.vz =
                (cur_avatar_status.reaction.damage.rotation.vz * remaining) / length;
            goto accept;
        }
    }

    if ((flags & ~(COLLISION_HIT_AXIS | COLLISION_HIT_FLOOR)) != COLLISION_HIT_NONE) {
        return TRUE;
    }
    if (COLLISION_CACHE_RESULT + 256 < cur_avatar_status.camera_position.vy) {
        return TRUE;
    }
    next.vy = COLLISION_CACHE_RESULT;
    minimum_length = 56;
    goto scale_motion;

exhausted:
    return TRUE;

accepted:
    player_update_collision_bounds();
    return FALSE;
}

enum {
    PLAYER_YAW_ACCEL_SHIFT = 2,
    PLAYER_PITCH_STEP = 3,
    PLAYER_PITCH_STEP_LIMIT = 32,
    PLAYER_CAMERA_PITCH_LIMIT = 700
};

void player_update_camera_rotation(void)
{
    if (cur_avatar_status.pad_buttons.current & pad_turn_left_mask) {
        cur_avatar_status.yaw_step += cur_avatar_status.turn_step_limit >> PLAYER_YAW_ACCEL_SHIFT;
        if (cur_avatar_status.yaw_step > cur_avatar_status.turn_step_limit) {
            cur_avatar_status.yaw_step = cur_avatar_status.turn_step_limit;
        }
    } else if (cur_avatar_status.pad_buttons.current & pad_turn_right_mask) {
        cur_avatar_status.yaw_step -= cur_avatar_status.turn_step_limit >> PLAYER_YAW_ACCEL_SHIFT;
        if (cur_avatar_status.yaw_step < -cur_avatar_status.turn_step_limit) {
            cur_avatar_status.yaw_step = -cur_avatar_status.turn_step_limit;
        }
    } else if (cur_avatar_status.yaw_step > 0) {
        cur_avatar_status.yaw_step -= cur_avatar_status.turn_step_limit >> PLAYER_YAW_ACCEL_SHIFT;
        if (cur_avatar_status.yaw_step < 0) {
            cur_avatar_status.yaw_step = 0;
        }
    } else if (cur_avatar_status.yaw_step < 0) {
        cur_avatar_status.yaw_step += cur_avatar_status.turn_step_limit >> PLAYER_YAW_ACCEL_SHIFT;
        if (cur_avatar_status.yaw_step > 0) {
            cur_avatar_status.yaw_step = 0;
        }
    }

    cur_avatar_status.camera_rotation_target.angles[1] =
        (cur_avatar_status.camera_rotation_target.angles[1] + cur_avatar_status.yaw_step)
        & ANGLE_WRAP_MASK;

    if (cur_avatar_status.pad_buttons.current & pad_look_up_mask) {
        cur_avatar_status.pitch_step += PLAYER_PITCH_STEP;
        if (cur_avatar_status.pitch_step > PLAYER_PITCH_STEP_LIMIT) {
            cur_avatar_status.pitch_step = PLAYER_PITCH_STEP_LIMIT;
        }
    } else if (cur_avatar_status.pad_buttons.current & pad_look_down_mask) {
        cur_avatar_status.pitch_step -= PLAYER_PITCH_STEP;
        if (cur_avatar_status.pitch_step < -PLAYER_PITCH_STEP_LIMIT) {
            cur_avatar_status.pitch_step = -PLAYER_PITCH_STEP_LIMIT;
        }
    } else if (cur_avatar_status.pitch_step > 0) {
        cur_avatar_status.pitch_step -= PLAYER_PITCH_STEP;
        if (cur_avatar_status.pitch_step < 0) {
            cur_avatar_status.pitch_step = 0;
        }
    } else if (cur_avatar_status.pitch_step < 0) {
        cur_avatar_status.pitch_step += PLAYER_PITCH_STEP;
        if (cur_avatar_status.pitch_step > 0) {
            cur_avatar_status.pitch_step = 0;
        }
    }

    if (cur_avatar_status.pitch_step > 0) {
        if (angle_mod_delta_le_half_turn(
                (cur_avatar_status.camera_rotation_target.angles[0] =
                     (cur_avatar_status.camera_rotation_target.angles[0] + cur_avatar_status.pitch_step)
                     & ANGLE_WRAP_MASK),
                PLAYER_CAMERA_PITCH_LIMIT)) {
            cur_avatar_status.camera_rotation_target.angles[0] = PLAYER_CAMERA_PITCH_LIMIT;
        }
    } else if (cur_avatar_status.pitch_step < 0) {
        if (angle_mod_delta_le_half_turn(
                -PLAYER_CAMERA_PITCH_LIMIT,
                (cur_avatar_status.camera_rotation_target.angles[0] =
                     (cur_avatar_status.camera_rotation_target.angles[0] + cur_avatar_status.pitch_step)
                     & ANGLE_WRAP_MASK))) {
            cur_avatar_status.camera_rotation_target.angles[0] = -PLAYER_CAMERA_PITCH_LIMIT;
        }
    }
}

void player_update_horizontal_motion(void)
{
    s16 forward;
    s16 strafe;
    s32 forward_square;
    s32 strafe_square;
    s16 magnitude;

    if (cur_avatar_status.pad_buttons.current & pad_move_forward_mask) {
        forward = cur_avatar_status.forward_velocity + (cur_avatar_status.movement_step_limit >> 2);
        if (forward > cur_avatar_status.movement_step_limit) {
            cur_avatar_status.forward_velocity = cur_avatar_status.movement_step_limit;
        } else {
            cur_avatar_status.forward_velocity = forward;
        }
    } else if (cur_avatar_status.pad_buttons.current & pad_move_back_mask) {
        forward = cur_avatar_status.forward_velocity - (cur_avatar_status.movement_step_limit >> 2);
        if (forward >= -cur_avatar_status.movement_step_limit) {
            cur_avatar_status.forward_velocity = forward;
        } else {
            cur_avatar_status.forward_velocity = -cur_avatar_status.movement_step_limit;
        }
    } else if (cur_avatar_status.forward_velocity > 0) {
        cur_avatar_status.forward_velocity -= cur_avatar_status.movement_step_limit >> 3;
        if (cur_avatar_status.forward_velocity < 0) {
            cur_avatar_status.forward_velocity = 0;
        }
    } else if (cur_avatar_status.forward_velocity < 0) {
        cur_avatar_status.forward_velocity += cur_avatar_status.movement_step_limit >> 3;
        if (cur_avatar_status.forward_velocity > 0) {
            cur_avatar_status.forward_velocity = 0;
        }
    }

    if (cur_avatar_status.pad_buttons.current & pad_strafe_right_mask) {
        strafe = cur_avatar_status.strafe_velocity + (cur_avatar_status.movement_step_limit >> 2);
        if (strafe > cur_avatar_status.movement_step_limit) {
            cur_avatar_status.strafe_velocity = cur_avatar_status.movement_step_limit;
        } else {
            cur_avatar_status.strafe_velocity = strafe;
        }
    } else if (cur_avatar_status.pad_buttons.current & pad_strafe_left_mask) {
        strafe = cur_avatar_status.strafe_velocity - (cur_avatar_status.movement_step_limit >> 2);
        if (strafe >= -cur_avatar_status.movement_step_limit) {
            cur_avatar_status.strafe_velocity = strafe;
        } else {
            cur_avatar_status.strafe_velocity = -cur_avatar_status.movement_step_limit;
        }
    } else if (cur_avatar_status.strafe_velocity > 0) {
        cur_avatar_status.strafe_velocity -= cur_avatar_status.movement_step_limit >> 2;
        if (cur_avatar_status.strafe_velocity < 0) {
            cur_avatar_status.strafe_velocity = 0;
        }
    } else if (cur_avatar_status.strafe_velocity < 0) {
        cur_avatar_status.strafe_velocity += cur_avatar_status.movement_step_limit >> 2;
        if (cur_avatar_status.strafe_velocity > 0) {
            cur_avatar_status.strafe_velocity = 0;
        }
    }

    strafe_square = cur_avatar_status.strafe_velocity;
    strafe_square *= strafe_square;
    forward_square = cur_avatar_status.forward_velocity;
    forward_square *= forward_square;
    magnitude = SquareRoot0(strafe_square + forward_square);
    if (magnitude == 0) {
        forward = 0;
        strafe = 0;
    } else {
        strafe = strafe_square / magnitude;
        if (cur_avatar_status.strafe_velocity < 0) {
            strafe = -(strafe_square / magnitude);
        }
        forward = forward_square / magnitude;
        if (cur_avatar_status.forward_velocity < 0) {
            forward = -(forward_square / magnitude);
        }
    }

    cur_avatar_status.movement_speed.unsigned_value = SquareRoot0(strafe * strafe + forward * forward);
    if (forward >= 0) {
        player_move_horizontal(cur_avatar_status.camera_rotation_target.angles[1], forward);
    } else {
        player_move_horizontal(
            (cur_avatar_status.camera_rotation_target.angles[1] + ANGLE_HALF_TURN)
            & ANGLE_WRAP_MASK,
            -forward);
    }
    if (strafe > 0) {
        player_move_horizontal(
            (cur_avatar_status.camera_rotation_target.angles[1] - ANGLE_QUARTER_TURN)
            & ANGLE_WRAP_MASK,
            strafe);
    } else if (strafe < 0) {
        player_move_horizontal(
            (cur_avatar_status.camera_rotation_target.angles[1] + ANGLE_QUARTER_TURN)
            & ANGLE_WRAP_MASK,
            -strafe);
    } else {
        cur_avatar_status.frame_displacement.vz = 0;
        cur_avatar_status.frame_displacement.vx = 0;
    }
}

b32 item_id_is_menu_effect(KF_ENUM_PARAM(ObjectId, s32) value)
{
    if (value < OBJECT_MENU_EFFECT_END) {
        if (value >= ITEM_RELIEVE_AILMENTS) {
            return TRUE;
        }
    }
    return FALSE;
}

void player_update_actions_and_charge(void)
{
    const u16 *attack_mask;
    s32 charge_gain;
    u8 timer;

    player_magic_attack_masks[3] = PLAYER_MAGIC_ATTACK_MASK_FULL;
    player_magic_attack_masks[0] = pad_action_mask;
    player_magic_attack_masks[1] = pad_square_mask;
    player_magic_attack_masks[2] = pad_primary_magic_mask;

    if (cur_avatar_status.weapon_magic_shots_configured == 0
       && (cur_avatar_status.pad_buttons.current & pad_primary_magic_mask)
       && !(cur_avatar_status.pad_buttons.previous & pad_primary_magic_mask)
       && cur_avatar_status.weapon_magic_shots_remaining == 0) {
        player_select_magic_action(cur_avatar_status.primary_magic_shortcut_id);
    }

    if ((cur_avatar_status.pad_buttons.current & pad_secondary_shortcut_mask)
       && !(cur_avatar_status.pad_buttons.previous & pad_secondary_shortcut_mask)) {
        if (cur_avatar_status.secondary_magic_shortcut_id != MAGIC_NONE) {
            player_select_magic_action(cur_avatar_status.secondary_magic_shortcut_id);
        }
        if (cur_avatar_status.secondary_item_shortcut_id != OBJECT_NONE) {
            if (event_item_counters_table[KF_ENUM_ENCODE(u8, cur_avatar_status.secondary_item_shortcut_id)] != 0) {
                if (item_id_is_menu_effect(cur_avatar_status.secondary_item_shortcut_id) != 0) {
                    menu_apply_item_effect(cur_avatar_status.secondary_item_shortcut_id);
                } else {
                    event_scene_command_dispatch(&cur_avatar_status.camera_position,
                                  &cur_avatar_status.camera_rotation_target,
                                  cur_avatar_status.secondary_item_shortcut_id);
                }
            } else {
                notify_enqueue(NOTIFICATION_NOTHING_HAPPENS);
            }
        }
    }

    if (cur_avatar_status.queued_magic_action.magic_id != MAGIC_NONE) {
        timer = cur_avatar_status.queued_magic_action.countdown - 1;
        cur_avatar_status.queued_magic_action.countdown = timer;
        if (timer == 0) {
            player_dispatch_magic_effect(cur_avatar_status.queued_magic_action.magic_id);
            timer = cur_avatar_status.queued_magic_action.casts_remaining - 1;
            cur_avatar_status.queued_magic_action.casts_remaining = timer;
            if (timer == 0) {
                cur_avatar_status.queued_magic_action.magic_id = MAGIC_NONE;
            } else {
                cur_avatar_status.queued_magic_action.countdown = cur_avatar_status.queued_magic_action.repeat_interval;
            }
        }
    }

    if ((cur_avatar_status.pad_buttons.current & pad_action_mask)
       && (cur_avatar_status.pad_buttons.previous & pad_action_mask)
       && cur_avatar_status.equipped_shield_id != ITEM_CHARGE_KEEPING_SHIELD) {
        if (cur_avatar_status.movement_speed_adjustment_decay_latch != 0) {
            cur_avatar_status.movement_speed_adjustment_decay_latch--;
        }
        cur_avatar_status.weapon_charge_delay = 1;
        cur_avatar_status.attack_charge_current -= 500;
        if ((s16)cur_avatar_status.attack_charge_current <= 0) {
            cur_avatar_status.attack_charge_current = 0;
            cur_avatar_status.weapon_charge_delay = 40;
        }
        cur_avatar_status.magic_charge -= 500;
        if ((s16)cur_avatar_status.magic_charge <= 0) {
            cur_avatar_status.magic_charge = 0;
        }
        cur_avatar_status.damage_scale -= 128;
        if (cur_avatar_status.damage_scale < 1024) {
            cur_avatar_status.damage_scale = 1024;
        }
        return;
    }

    if (cur_avatar_status.selected_magic_record == NULL) {
        cur_avatar_status.magic_charge += player_charge_gain_for_rank(cur_avatar_status.magic, 0);
    } else {
        charge_gain = player_charge_gain_for_rank(cur_avatar_status.magic,
                                    cur_avatar_status.selected_magic_record->charge_rate);
        if (cur_avatar_status.equipped_head_id == ITEM_HALF_MAGIC_CHARGE_HEAD) {
            charge_gain >>= 1;
        }
        cur_avatar_status.magic_charge += charge_gain;
    }
    if (cur_avatar_status.magic_charge > PLAYER_CHARGE_FULL) {
        cur_avatar_status.magic_charge = PLAYER_CHARGE_FULL;
    }
    cur_avatar_status.damage_scale += 128;
    if (cur_avatar_status.damage_scale > 4096) {
        cur_avatar_status.damage_scale = 4096;
    }
    cur_avatar_status.movement_speed_adjustment_decay_latch = 1;

    if (cur_avatar_status.weapon_magic_shots_remaining != 0) {
        cur_avatar_status.weapon_magic_shots_remaining--;
    } else {
        cur_avatar_status.magic_attack_mask_cursor = &player_magic_attack_masks[0];
    }

    if ((cur_avatar_status.pad_buttons.current & (pad_action_mask | pad_square_mask | pad_primary_magic_mask)) != 0
       && (cur_avatar_status.pad_buttons.previous & (pad_action_mask | pad_square_mask | pad_primary_magic_mask)) == 0
       && cur_avatar_status.equipped_weapon_record->alternate_attack_phase_step != 0) {
        if (player_meets_weapon_magic_power_requirement()) {
            attack_mask = cur_avatar_status.magic_attack_mask_cursor;
            if ((cur_avatar_status.pad_buttons.current & attack_mask[0]) != 0
               && !(attack_mask == &player_magic_attack_masks[0]
                   && (cur_avatar_status.attack_charge_current != PLAYER_CHARGE_FULL
                      || cur_avatar_status.magic_charge != PLAYER_CHARGE_FULL))) {
                cur_avatar_status.magic_attack_mask_cursor = attack_mask + 1;
                if (attack_mask[1] == PLAYER_MAGIC_ATTACK_MASK_FULL) {
                    player_begin_weapon_attack(ANIMATION_CLIP_SECOND);
                    return;
                }
                cur_avatar_status.weapon_magic_shots_remaining = 20;
            } else {
                cur_avatar_status.weapon_magic_shots_remaining = 0;
            }
        } else {
            cur_avatar_status.weapon_magic_shots_remaining = 0;
        }
    }

    if (cur_avatar_status.weapon_charge_delay == 0
       && cur_avatar_status.weapon_magic_shots_remaining == 0
       && (cur_avatar_status.pad_buttons.current & pad_square_mask)
       && !(cur_avatar_status.pad_buttons.previous & pad_square_mask)) {
        player_begin_weapon_attack(ANIMATION_CLIP_FIRST);
    }
}

void player_update_reaction_rotation_offsets(void)
{
    cur_avatar_status.reaction.damage.motion.vx = angle_velocity_step(
        0, cur_avatar_status.reaction_rotation_offset[0], cur_avatar_status.reaction.damage.motion.vx, 8, 4);
    cur_avatar_status.reaction.damage.motion.vy = angle_velocity_step(
        0, cur_avatar_status.reaction_rotation_offset[1], cur_avatar_status.reaction.damage.motion.vy, 8, 4);
    cur_avatar_status.reaction.damage.motion.vz = angle_velocity_step(
        0, cur_avatar_status.reaction_rotation_offset[2], cur_avatar_status.reaction.damage.motion.vz, 8, 4);

    cur_avatar_status.reaction_rotation_offset[0] += cur_avatar_status.reaction.damage.motion.vx;
    cur_avatar_status.reaction_rotation_offset[1] += cur_avatar_status.reaction.damage.motion.vy;
    cur_avatar_status.reaction_rotation_offset[2] += cur_avatar_status.reaction.damage.motion.vz;
}

void player_render_frame_and_release_pool(void)
{
    PlayerOption saved_hud_gauges = cur_avatar_status.hud_gauges_enabled;
    PlayerOption saved_compass = cur_avatar_status.compass_enabled;

    cur_avatar_status.hud_gauges_enabled = PLAYER_OPTION_OFF;
    cur_avatar_status.compass_enabled = PLAYER_OPTION_OFF;
    render_game_frame(NULL, NULL);
    cur_avatar_status.hud_gauges_enabled = saved_hud_gauges;
    cur_avatar_status.compass_enabled = saved_compass;
    pool_release_all();
}

void player_handle_interaction_and_menu(void)
{
    s32 value;

    if ((cur_avatar_status.pad_buttons.current & pad_action_mask)
       && !(cur_avatar_status.pad_buttons.previous & pad_action_mask)) {
        if (cur_avatar_status.death_state == PLAYER_REACTION_MAP_OBJECT_FOLLOW) {
            player_apply_map_object_reaction(
                &map_objects_slots.objects[cur_avatar_status.reaction.view.map_object_index]);
        } else {
            event_world_dispatch_interaction(&cur_avatar_status.camera_position,
                                             &cur_avatar_status.camera_rotation_target);
        }
    }
    if (!((cur_avatar_status.pad_buttons.current & pad_menu_mask)
         && !(cur_avatar_status.pad_buttons.previous & pad_menu_mask))
       || cur_avatar_status.weapon_attack_phase != WEAPON_ATTACK_INACTIVE) {
        return;
    }

    player_render_frame_and_release_pool();
    value = menu_run_root_controller();
    if (value >= 0) {
        if (item_id_is_menu_effect(KF_ENUM_DECODE(KF_ENUM_PROMOTED(ObjectId), value)) == 0) {
            render_game_frame(NULL, NULL);
            event_scene_command_dispatch(&cur_avatar_status.camera_position,
                                         &cur_avatar_status.camera_rotation_target,
                                         KF_ENUM_DECODE(KF_ENUM_PROMOTED(ObjectId), value));
        }
    } else if (value == MENU_RESULT_QUIT_GAME) {
        main_end_flag = GAME_MAIN_EXIT_ALTERNATE;
    } else if (value == MENU_RESULT_GAME_LOADED) {
        s32 resource;
        player_restore_equipment_effects();
        resource = asset_status.active_resource_ids[0];
        player_reload_map_resources(resource, resource, resource, resource, resource,
                                    RESOURCE_REQUEST_KEEP);
    }
    player_clear_motion();
}

void player_reset_reaction_state(void)
{
    cur_avatar_status.death_state = PLAYER_REACTION_NORMAL;
    cur_avatar_status.forward_velocity = 0;
    cur_avatar_status.strafe_velocity = 0;
    cur_avatar_status.reaction_rotation_offset[2] = 0;
    cur_avatar_status.reaction_rotation_offset[1] = 0;
    cur_avatar_status.reaction_rotation_offset[0] = 0;
    cur_avatar_status.view_rotation_offset.components[2] = 0;
    cur_avatar_status.view_rotation_offset.components[1] = 0;
    cur_avatar_status.view_rotation_offset.components[0] = 0;
    cur_avatar_status.camera_yaw_roll_offsets[1] = 0;
    cur_avatar_status.camera_yaw_roll_offsets[0] = 0;
    cur_avatar_status.vertical_motion_pitch_offset = 0;
}

void player_begin_map_object_view_follow(u8 map_object_index)
{
    cur_avatar_status.death_state = PLAYER_REACTION_MAP_OBJECT_FOLLOW;
    cur_avatar_status.reaction.view.map_object_index = map_object_index;
}

void player_apply_map_object_reaction(MapObject *object)
{
    MapObjectRecord40 *record;

    if (cur_avatar_status.death_state != PLAYER_REACTION_MAP_OBJECT_FOLLOW) {
        return;
    }
    if (cur_avatar_status.reaction.view.map_object_index != object - map_objects_slots.objects) {
        return;
    }

    record = object->action_scratch.record;
    cur_avatar_status.camera_rotation_target.angles[0] += cur_avatar_status.view_rotation_offset.components[0];
    cur_avatar_status.camera_rotation_target.angles[1] += cur_avatar_status.view_rotation_offset.components[1];
    cur_avatar_status.camera_rotation_target.angles[2] += cur_avatar_status.view_rotation_offset.components[2];
    cur_avatar_status.view_rotation_offset.components[0] = 0;
    cur_avatar_status.view_rotation_offset.components[1] = 0;
    cur_avatar_status.view_rotation_offset.components[2] = 0;

    if (record->reaction_mode == MAP_OBJECT_REACTION_ROTATE) {
        SVECTOR rotation;
        rotation.vx = (record->reaction_rotation_vector.vx * record->reaction_rotation_scale_q15) >> 15;
        rotation.vy = ((record->reaction_rotation_vector.vy * record->reaction_rotation_scale_q15) >> 15) + 512;
        rotation.vz = (record->reaction_rotation_vector.vz * record->reaction_rotation_scale_q15) >> 15;
        player_begin_rotation_reaction(&rotation);
    } else {
        struct VecXZi offset;
        angle_to_forward_xz(object->rotation.vy + ANGLE_QUARTER_TURN, &offset);
        vector2i_scale_shift11(900, &offset);
        cur_avatar_status.death_state = PLAYER_REACTION_POSITION_RECOVERY;
        cur_avatar_status.reaction.position.recovery_step = 0;
        cur_avatar_status.reaction.position.position.vx = object->position.vx + offset.x;
        cur_avatar_status.reaction.position.position.vz = object->position.vz + offset.z;
        cur_avatar_status.reaction.position.position.vy = object->position.vy;
    }
}

void player_begin_view_reaction(u8 map_object_index)
{
    cur_avatar_status.death_state = PLAYER_REACTION_MAP_OBJECT_APPROACH;
    cur_avatar_status.reaction.view.map_object_index = map_object_index;
    cur_avatar_status.reaction.view.approach_step = 0;
    cur_avatar_status.reaction.view.rotation = cur_avatar_status.camera_rotation_target;
}

void player_begin_rotation_reaction(const SVECTOR *rotation)
{
    cur_avatar_status.death_state = PLAYER_REACTION_ROTATION;
    cur_avatar_status.reaction.damage.rotation = *rotation;
}

void player_begin_moving_damage_reaction(const SVECTOR *rotation, const SVECTOR *motion, s16 duration)
{
    cur_avatar_status.death_state = PLAYER_REACTION_MOVING_DAMAGE;
    cur_avatar_status.reaction.damage.rotation = *rotation;
    cur_avatar_status.reaction.damage.motion = *motion;
    cur_avatar_status.damage_red_overlay_scale = 3500;
    cur_avatar_status.damage_red_overlay_decay = duration;
    cur_avatar_status.vertical_motion_state = PLAYER_VERTICAL_DEEP_FALL;
    cur_avatar_status.vertical_velocity = cur_avatar_status.reaction.damage.rotation.vy;
}

void player_begin_rotation_only_damage_reaction(const SVECTOR *rotation, const SVECTOR *motion, s16 duration)
{
    cur_avatar_status.death_state = PLAYER_REACTION_ROTATION_DAMAGE;
    cur_avatar_status.reaction.damage.rotation = *rotation;
    cur_avatar_status.reaction.damage.motion = *motion;
    cur_avatar_status.damage_red_overlay_scale = 3500;
    cur_avatar_status.damage_red_overlay_decay = duration;
}

enum {
    PLAYER_DEATH_SOUND = 0xb,
    PLAYER_DEATH_VOLUME = 110
};

void player_death_begin(const SVECTOR *rotation)
{
    if (cur_avatar_status.death_state != PLAYER_REACTION_DEATH) {
        cur_avatar_status.death_state = PLAYER_REACTION_DEATH;
        audio_play_sound(PLAYER_DEATH_SOUND, PLAYER_DEATH_VOLUME);
        if (rotation != NULL) {
            cur_avatar_status.reaction.damage.rotation = *rotation;
        }
        cur_avatar_status.reaction.damage.motion.vx = 0;
        cur_avatar_status.death_transition_frame = 0;
    }
}

void player_begin_actor_overlap_bob(void)
{
    if (cur_avatar_status.death_state == PLAYER_REACTION_NORMAL) {
        cur_avatar_status.death_state = PLAYER_REACTION_OVERLAP_BOB;
        cur_avatar_status.reaction.damage.rotation.vx = 0;
    }
}

s16 status_phase_step_scaled(s16 *phase, u16 *secondary, s32 duration, s32 scale)
{
    s16 current = *phase;
    s16 other = 0;
    s16 result;

    if (secondary != NULL) {
        other = *secondary;
    }
    if (current != 0 || other != 0) {
        if (current < other) {
            current++;
        } else {
            other = 0;
            current--;
        }
        if (current < duration) {
            result = current * scale / duration;
        } else {
            result = scale;
        }
        *phase = current;
        if (secondary != NULL) {
            *secondary = other;
        }
        return result;
    }
    return -1;
}

void player_adjust_hp(s32 delta)
{
    s32 value = cur_avatar_status.vitals.current_hp;

    value += delta;

    if (value <= 0) {
        cur_avatar_status.vitals.current_hp = 0;
        player_death_begin(NULL);
        return;
    }
    if (cur_avatar_status.vitals.maximum_hp < value) {
        cur_avatar_status.vitals.current_hp = cur_avatar_status.vitals.maximum_hp;
    } else {
        cur_avatar_status.vitals.current_hp = value;
    }
}

void player_adjust_mp(s32 delta)
{
    s32 value = cur_avatar_status.vitals.current_mp;

    value += delta;

    if (value <= 0) {
        cur_avatar_status.vitals.current_mp = 0;
        return;
    }
    if (cur_avatar_status.vitals.maximum_mp < value) {
        cur_avatar_status.vitals.current_mp = cur_avatar_status.vitals.maximum_mp;
    } else {
        cur_avatar_status.vitals.current_mp = value;
    }
}

void player_apply_equipment_hp_tick(const EquipmentRecord *equipment)
{
    if (equipment->hp_regen_interval != 0
       && cur_avatar_status.equipment_effect_ticks % equipment->hp_regen_interval == 0) {
        player_adjust_hp(1);
    }
    if (equipment->hp_drain_interval != 0
       && cur_avatar_status.equipment_effect_ticks % equipment->hp_drain_interval == 0) {
        player_adjust_hp(-1);
    }
}

void player_update_frame(void)
{
    s16 value;
    s32 index;
    u8 object_index;
    u8 step;

    actor_status.actor_overlap_exclusion_flags = ACTOR_FLAG_STATIC_COLLISION_ONLY;
    map_cell_add_layer_occupancy(cur_avatar_status.camera_position.vx,
                   cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS, -1);
    value = status_phase_step_scaled(&cur_avatar_status.darkness_phase,
                           &cur_avatar_status.darkness_phase_limit, 64, PLAYER_DARKNESS_PHASE_SCALE);
    if (value != -1) {
        interpolate_collision_filter_rows(10, 10, 10, PLAYER_DARKNESS_FILTER_ANGLE, value);
    }
    value = status_phase_step_scaled(&cur_avatar_status.magic_tint_phase,
                                     (u16 *)&cur_avatar_status.magic_tint_phase_limit, 64, PLAYER_MAGIC_TINT_PHASE_SCALE);
    if (value != -1) {
        interpolate_collision_filter_rows(220, 220, 160, 18000, value);
    }

    if (cur_avatar_status.damage_red_overlay_scale != 0) {
        cur_avatar_status.damage_red_overlay_scale -= cur_avatar_status.damage_red_overlay_decay;
        if (cur_avatar_status.damage_red_overlay_scale < 0) {
            cur_avatar_status.damage_red_overlay_scale = 0;
        }
        {
            s16 scale;

            value = cur_avatar_status.damage_red_overlay_scale;
            if (value > 4095) {
                scale = value = 4096;
            } else {
                scale = value;
            }
            accumulate_color_overlay(60, 0, 0, scale);
        }
    }

    cur_avatar_status.pad_buttons.current = PadRead(1);
    if (cur_avatar_status.pad_buttons.current & pad_secondary_shortcut_mask) {
        cd_report_error(CD_ERROR_PAD_BUTTON);
    }
    if (cur_avatar_status.pad_buttons.current & pad_start_mask) {
        cur_avatar_status.pad_buttons.current = pad_menu_mask;
    }

    cur_avatar_status.movement_step_limit = 200;
    cur_avatar_status.turn_step_limit = 28;
    if ((cur_avatar_status.pad_buttons.current & (pad_move_forward_mask | pad_move_back_mask)) == 0) {
        cur_avatar_status.turn_step_limit = 35;
    }
    if (cur_avatar_status.slow_timer != 0) {
        if (cur_avatar_status.slow_timer < 64) {
            cur_avatar_status.movement_speed_adjustment_q12 += 100;
            if (cur_avatar_status.movement_speed_adjustment_q12 > 0) {
                cur_avatar_status.movement_speed_adjustment_q12 = 0;
            }
        } else {
            cur_avatar_status.movement_speed_adjustment_q12 -= 100;
            if (cur_avatar_status.movement_speed_adjustment_q12 < -3300) {
                cur_avatar_status.movement_speed_adjustment_q12 = -3300;
            }
        }
        cur_avatar_status.turn_step_limit >>= 1;
        cur_avatar_status.slow_timer--;
    } else {
        if (cur_avatar_status.movement_speed_adjustment_decay_latch == 0) {
            cur_avatar_status.movement_speed_adjustment_q12 += 800;
            if (cur_avatar_status.movement_speed_adjustment_q12 > 2800) {
                cur_avatar_status.movement_speed_adjustment_q12 = 2800;
            }
        } else {
            cur_avatar_status.movement_speed_adjustment_q12 -= 800;
            if (cur_avatar_status.movement_speed_adjustment_q12 < 0) {
                cur_avatar_status.movement_speed_adjustment_q12 = 0;
            }
        }
    }
    cur_avatar_status.movement_step_limit +=
        (cur_avatar_status.movement_speed_adjustment_q12 * cur_avatar_status.movement_step_limit) >> FIXED12_BITS;
    if (cur_avatar_status.paralysis_timer != 0) {
        cur_avatar_status.movement_step_limit = 0;
        cur_avatar_status.turn_step_limit = 0;
        cur_avatar_status.paralysis_timer--;
        if ((cur_avatar_status.paralysis_timer & 3) == 0) {
            accumulate_color_overlay(60, 30, 0, PLAYER_PARALYSIS_OVERLAY_SCALE);
        }
    }
    if (cur_avatar_status.weapon_guard_active != 0) {
        cur_avatar_status.movement_step_limit >>= 1;
        cur_avatar_status.turn_step_limit >>= 1;
    }

    switch (cur_avatar_status.death_state) {
    case PLAYER_REACTION_NORMAL:
        player_update_actions_and_charge();
        player_update_camera_rotation();
        player_update_horizontal_motion();
        player_update_vertical_motion();
        player_handle_interaction_and_menu();
        break;
    case PLAYER_REACTION_MAP_OBJECT_FOLLOW:
    {
        MapObject *object;

        object_index = cur_avatar_status.reaction.view.map_object_index;
        object = &map_objects_slots.objects[object_index];
        player_update_actions_and_charge();
        player_update_camera_rotation();
        cur_avatar_status.frame_displacement.vx = (s16)object->position.vx
            - (s16)cur_avatar_status.camera_position.vx;
        cur_avatar_status.frame_displacement.vy = (s16)object->position.vy
            - (s16)cur_avatar_status.camera_position.vy;
        cur_avatar_status.frame_displacement.vz = (s16)object->position.vz
            - (s16)cur_avatar_status.camera_position.vz;
        cur_avatar_status.camera_position = object->position;
        cur_avatar_status.view_rotation_offset.vector = object->rotation;
        player_handle_interaction_and_menu();
        break;
    }
    case PLAYER_REACTION_MAP_OBJECT_APPROACH:
    {
        MapObject *object;
        s32 fraction;

        object_index = cur_avatar_status.reaction.view.map_object_index;
        object = &map_objects_slots.objects[object_index];
        player_update_actions_and_charge();
        fraction = cur_avatar_status.reaction.view.approach_step << 7;
        cur_avatar_status.camera_position.vx = fixed_lerp_q12(
            cur_avatar_status.camera_position.vx, object->position.vx, fraction);
        cur_avatar_status.camera_position.vy = fixed_lerp_q12(
            cur_avatar_status.camera_position.vy, object->position.vy, fraction);
        cur_avatar_status.camera_position.vz = fixed_lerp_q12(
            cur_avatar_status.camera_position.vz, object->position.vz, fraction);
        cur_avatar_status.view_rotation_offset.components[0] = angle_lerp_shortest_q12(0, object->rotation.vx, fraction);
        cur_avatar_status.view_rotation_offset.components[1] = angle_lerp_shortest_q12(0, object->rotation.vy, fraction);
        cur_avatar_status.view_rotation_offset.components[2] = angle_lerp_shortest_q12(0, object->rotation.vz, fraction);
        cur_avatar_status.camera_rotation_target.angles[0] = angle_lerp_shortest_q12(
            cur_avatar_status.reaction.view.rotation.angles[0], 0, fraction);
        cur_avatar_status.camera_rotation_target.angles[1] = angle_lerp_shortest_q12(
            cur_avatar_status.reaction.view.rotation.angles[1], 0, fraction);
        cur_avatar_status.camera_rotation_target.angles[2] = angle_lerp_shortest_q12(
            cur_avatar_status.reaction.view.rotation.angles[2], 0, fraction);
        step = cur_avatar_status.reaction.view.approach_step++;
        if (step > 31) {
            player_begin_map_object_view_follow(cur_avatar_status.reaction.view.map_object_index);
        }
        break;
    }
    case PLAYER_REACTION_POSITION_RECOVERY:
    {
        s32 fraction;

        ++cur_avatar_status.reaction.position.recovery_step;
        fraction = cur_avatar_status.reaction.position.recovery_step << 8;
        cur_avatar_status.camera_position.vx = fixed_lerp_q12(
            cur_avatar_status.camera_position.vx,
            cur_avatar_status.reaction.position.position.vx, fraction);
        cur_avatar_status.camera_position.vy = fixed_lerp_q12(
            cur_avatar_status.camera_position.vy,
            cur_avatar_status.reaction.position.position.vy, fraction);
        cur_avatar_status.camera_position.vz = fixed_lerp_q12(
            cur_avatar_status.camera_position.vz,
            cur_avatar_status.reaction.position.position.vz, fraction);
        if (cur_avatar_status.reaction.position.recovery_step > 15) {
            player_reset_reaction_state();
        }
        break;
    }
    case PLAYER_REACTION_ROTATION:
        if (player_move_reaction_with_collision()) {
            player_reset_reaction_state();
        }
        player_handle_interaction_and_menu();
        break;
    case PLAYER_REACTION_OVERLAP_BOB:
    {
        u16 angle_phase;

        player_update_actions_and_charge();
        player_update_camera_rotation();
        player_update_horizontal_motion();
        cur_avatar_status.camera_vertical_offset = 0;
        player_update_vertical_motion();
        cur_avatar_status.camera_vertical_offset += -256
            + (s16)(rcos((s16)cur_avatar_status.reaction.angle_phase) >> 4);
        cur_avatar_status.view_rotation_offset.components[2] = rsin((s16)cur_avatar_status.reaction.angle_phase) >> 6;
        angle_phase = (cur_avatar_status.reaction.angle_phase + 128) & ANGLE_WRAP_MASK;
        cur_avatar_status.reaction.angle_phase = angle_phase;
        if (angle_phase == 0) {
            cur_avatar_status.view_rotation_offset.components[2] = 0;
            player_reset_reaction_state();
        }
        player_handle_interaction_and_menu();
        break;
    }
    case PLAYER_REACTION_MOVING_DAMAGE:
        player_update_actions_and_charge();
        player_update_camera_rotation();
        player_update_horizontal_motion();
        cur_avatar_status.reaction.damage.rotation.vy = 1;
        player_move_reaction_with_collision();
        player_update_reaction_rotation_offsets();
        if (cur_avatar_status.reaction_rotation_offset[0] == 0
           && cur_avatar_status.reaction_rotation_offset[1] == 0
           && cur_avatar_status.reaction_rotation_offset[2] == 0) {
            player_reset_reaction_state();
        }
        player_update_vertical_motion();
        player_handle_interaction_and_menu();
        break;
    case PLAYER_REACTION_ROTATION_DAMAGE:
        player_update_reaction_rotation_offsets();
        if (cur_avatar_status.reaction_rotation_offset[0] == 0
           && cur_avatar_status.reaction_rotation_offset[1] == 0
           && cur_avatar_status.reaction_rotation_offset[2] == 0) {
            player_reset_reaction_state();
        }
        player_handle_interaction_and_menu();
        break;
    case PLAYER_REACTION_DEATH:
        cur_avatar_status.vitals.current_hp = 0;
        value = angle_velocity_step(-ANGLE_QUARTER_TURN, cur_avatar_status.reaction_rotation_offset[0],
                                    cur_avatar_status.reaction.damage.motion.vx, 8, 4);
        cur_avatar_status.reaction.damage.motion.vx = value;
        cur_avatar_status.reaction_rotation_offset[0] += (value * 3) >> 1;
        {
            s16 offset = cur_avatar_status.camera_vertical_offset;
            cur_avatar_status.camera_vertical_offset = offset < 1500 ? offset + 500 : 1500;
        }
        player_move_reaction_with_collision();
        cur_avatar_status.death_transition_frame++;
        if (cur_avatar_status.death_transition_frame == 31
           && cur_avatar_status.collision_lower_clearance > -1001
           && cur_avatar_status.collision_upper_clearance >= 0
           && cur_avatar_status.fatal_fall_latch == 0
           && (cur_avatar_status.equipped_accessory_id == ITEM_STATUS_GUARD_ACCESSORY
              || cur_avatar_status.equipped_extra_id == ITEM_STATUS_GUARD_ACCESSORY)
           && event_item_counters_table[KF_ENUM_ENCODE(u8, ITEM_FALL_SURVIVAL_CONSUMABLE)] != 0) {
            event_item_counters_table[KF_ENUM_ENCODE(u8, ITEM_FALL_SURVIVAL_CONSUMABLE)]--;
            render_frames_with_color_overlay(COLOR_OVERLAY_ADD, 0, FIXED12_ONE, 512);
            player_reset_status();
            render_frames_with_color_overlay(COLOR_OVERLAY_ADD, FIXED12_ONE, 0, -512);
        }
        if (cur_avatar_status.death_transition_frame > 31) {
            if (cur_avatar_status.death_transition_frame < 65) {
                s32 shade = fixed_lerp_q12(0, 255,
                                           (cur_avatar_status.death_transition_frame - 32) * 128);
                render_set_color_overlay(COLOR_OVERLAY_SUBTRACT | COLOR_OVERLAY_FRONT, shade, shade, shade);
            } else {
                EffectRecord *effect = effect_status.records;
                s32 count;

                for (count = EFFECT_CAPACITY; count != 0; count--) {
                    effect->type = EFFECT_SLOT_FREE;
                    effect++;
                }
                if (event_item_counters_table[KF_ENUM_ENCODE(u8, ITEM_FULL_RESTORE)] != 0
                   && (cur_evt_state.control.fields.post_death_reload_flags &
                       EVENT_POST_DEATH_RELOAD_ENABLED) != 0) {
                    actor_disable_type3_transition_actors();
                    cur_avatar_status.camera_rotation_target.angles[0] = 0;
                    cur_avatar_status.camera_rotation_target.angles[1] = ANGLE_THREE_QUARTER_TURN;
                    cur_avatar_status.camera_rotation_target.angles[2] = 0;
                    cur_avatar_status.camera_position.vy = -PLAYER_RESET_CAMERA_HEIGHT;
                    cur_avatar_status.camera_position.vx = PLAYER_RESET_CAMERA_X;
                    cur_avatar_status.camera_position.vz = PLAYER_RESET_CAMERA_Z;
                    cur_avatar_status.map_layer_index = 5;
                    event_item_counters_table[KF_ENUM_ENCODE(u8, ITEM_FULL_RESTORE)]--;
                    event_world_state_save_slot(asset_status.active_resource_ids[0]);
                    player_reset_status();
                    player_reload_map_resources(1, 1, 1, 1, 1, PLAYER_RELOAD_OPTIONAL_RESOURCE);
                } else {
                    player_initialize_state();
                    event_state_initialize();
                    player_reload_map_resources(0, 0, 0, 0, 0, RESOURCE_REQUEST_KEEP);
                }
            }
        }
        break;
    default:
        break;
    }

    cur_avatar_status.pad_buttons.previous = cur_avatar_status.pad_buttons.current;
    if (cur_avatar_status.poison_timer != 0) {
        if (cur_avatar_status.poison_timer % 30 == 0) {
            cur_avatar_status.damage_red_overlay_scale = 2400;
            cur_avatar_status.damage_red_overlay_decay = 60;
            player_adjust_hp_unclamped(-1);
        }
        cur_avatar_status.poison_timer--;
    }
    if (cur_avatar_status.defense_boost_timer != 0 && --cur_avatar_status.defense_boost_timer == 0) {
        player_recalculate_combat_stats();
    }
    if (cur_avatar_status.attack_boost_timer != 0 && --cur_avatar_status.attack_boost_timer == 0) {
        player_recalculate_combat_stats();
    }
    if (cur_avatar_status.full_mp_timer != 0) {
        cur_avatar_status.full_mp_timer--;
        cur_avatar_status.vitals.current_mp = cur_avatar_status.vitals.maximum_mp;
        if (cur_avatar_status.full_mp_timer == 0) {
            notify_enqueue(NOTIFICATION_EFFECT_EXPIRED);
        }
    }
    if (cur_avatar_status.magic_boost_timer != 0 && --cur_avatar_status.magic_boost_timer == 0) {
        player_recalculate_combat_stats();
        notify_enqueue(NOTIFICATION_EFFECT_EXPIRED);
    }
    if (cur_avatar_status.map_marker_visual_effect_timer != 0) {
        if (cur_avatar_status.map_marker_visual_effect_timer == 1) {
            MoveImage(&player_status_texture_row_0, PLAYER_STATUS_TEXTURE_X, PLAYER_STATUS_TEXTURE_UPPER_Y);
            MoveImage(&player_status_texture_row_2, PLAYER_STATUS_TEXTURE_X, PLAYER_STATUS_TEXTURE_LOWER_Y);
            notify_enqueue(NOTIFICATION_EFFECT_EXPIRED);
            cur_avatar_status.map_marker_visual_effect_timer = 0;
            map_object_refresh_cell_markers(MAP_CELL_MARKER_PLACE);
        } else {
            if ((cur_avatar_status.map_marker_visual_effect_timer & 7) == 0) {
                MoveImage(&player_status_texture_row_1, PLAYER_STATUS_TEXTURE_X, PLAYER_STATUS_TEXTURE_UPPER_Y);
            }
            if ((cur_avatar_status.map_marker_visual_effect_timer & 7) == 4) {
                MoveImage(&player_status_texture_row_3, PLAYER_STATUS_TEXTURE_X, PLAYER_STATUS_TEXTURE_LOWER_Y);
            }
            if ((cur_avatar_status.map_marker_visual_effect_timer & 7) == 1) {
                map_object_refresh_cell_markers(MAP_CELL_MARKER_CLEAR);
            }
            cur_avatar_status.map_marker_visual_effect_timer--;
        }
    }
    value = status_phase_step_scaled(&cur_avatar_status.curse_strength,
                           &cur_avatar_status.curse_phase_limit, 64, PLAYER_CURSE_PHASE_SCALE);
    if (value != -1) {
        if (cur_avatar_status.curse_strength == 0) {
            player_recalculate_combat_stats();
        }
        accumulate_color_overlay(PLAYER_CURSE_OVERLAY_RED, PLAYER_CURSE_OVERLAY_GREEN, 30, value);
    }

    cur_avatar_status.camera_rotation.angles[0] =
        cur_avatar_status.camera_rotation_target.angles[0]
        + cur_avatar_status.reaction_rotation_offset[0] + cur_avatar_status.view_rotation_offset.components[0]
        + cur_avatar_status.vertical_motion_pitch_offset;
    cur_avatar_status.camera_rotation.angles[1] =
        cur_avatar_status.camera_rotation_target.angles[1]
        + cur_avatar_status.reaction_rotation_offset[1] + cur_avatar_status.view_rotation_offset.components[1]
        + cur_avatar_status.camera_yaw_roll_offsets[0];
    cur_avatar_status.camera_rotation.angles[2] =
        cur_avatar_status.camera_rotation_target.angles[2]
        + cur_avatar_status.reaction_rotation_offset[2] + cur_avatar_status.view_rotation_offset.components[2]
        + cur_avatar_status.camera_yaw_roll_offsets[1];
    map_cell_add_layer_occupancy(cur_avatar_status.camera_position.vx,
                   cur_avatar_status.camera_position.vz, PLAYER_COLLISION_RADIUS, 1);
    actor_status.actor_overlap_exclusion_flags = ACTOR_FLAGS_NONE;
    index = actor_find_overlap_excluding_target_type3(cur_avatar_status.camera_position.vx,
                           cur_avatar_status.camera_position.vy,
                           cur_avatar_status.camera_position.vz, 1, PLAYER_HEIGHT);
    if (index != ACTOR_INDEX_NONE &&
        (actor_status.actors[index].flags & ACTOR_FLAG_PLAYER_OVERLAP_BOB) != ACTOR_FLAGS_NONE) {
        player_begin_actor_overlap_bob();
    }
    player_update_weapon_attack();
    if (cur_avatar_status.equipped_weapon_id != OBJECT_NONE) {
        WeaponRecordGame *weapon = cur_avatar_status.equipped_weapon_record;
        if (weapon->hp_regen_interval != 0
           && cur_avatar_status.equipment_effect_ticks % weapon->hp_regen_interval == 0) {
            player_adjust_hp(1);
        }
        weapon = cur_avatar_status.equipped_weapon_record;
        if (weapon->mp_regen_interval != 0
           && cur_avatar_status.equipment_effect_ticks % weapon->mp_regen_interval == 0) {
            player_adjust_mp(1);
        }
    }
    if (cur_avatar_status.equipped_head_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_head_record);
    }
    if (cur_avatar_status.equipped_body_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_body_record);
    }
    if (cur_avatar_status.equipped_arm_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_arm_record);
    }
    if (cur_avatar_status.equipped_leg_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_leg_record);
    }
    if (cur_avatar_status.equipped_shield_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_shield_record);
    }
    if (cur_avatar_status.equipped_accessory_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_accessory_record);
    }
    if (cur_avatar_status.equipped_extra_id != OBJECT_NONE) {
        player_apply_equipment_hp_tick(cur_avatar_status.equipped_extra_record);
    }
    if (cur_avatar_status.equipped_head_id == ITEM_RANDOM_CAST_HEAD && rand() < 36) {
        cur_avatar_status.magic_origin_offset.vx = 0;
        cur_avatar_status.magic_origin_offset.vy = -300;
        cur_avatar_status.magic_origin_offset.vz = 400;
        player_dispatch_magic_effect(EFFECT_KIND_GROWING_SHOCK);
    }
    if (cur_avatar_status.equipped_body_id == ITEM_MAGIC_LIMITING_BODY) {
        interpolate_collision_filter_rows(20, 20, 20, 5000, PLAYER_MAGIC_LIMITING_BODY_FILTER_AMOUNT);
    }
    cur_avatar_status.equipment_effect_ticks++;
}
