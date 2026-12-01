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
