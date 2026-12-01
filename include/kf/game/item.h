#ifndef GAME_ITEM_H
#define GAME_ITEM_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/*
 * Inventory items, equipment, death drops and map objects share one ID
 * namespace. Item use passes the inventory ID unchanged as
 * the scene command (event_scene_command_dispatch), which decrements
 * event_item_counters_table[id] and can store it as a map object's ID
 * (event_spawn_effect_object); pickups increment the counter of the object's
 * own ID; actor death drops spawn map objects by ID. event_item_counters_table
 * covers IDs 0..119; map-object templates extend the namespace to 319, so
 * the domain is a halfword while byte fields keep their byte storage.
 *
 * Weapons are 0..17 (g_weapon_table) and equipment records start at
 * 21. Members named ITEM_<NAME> without other evidence take the US
 * item-name table (menu_glyph_rows, indexed by ID); 18 and 81 have empty
 * rows and 163 has none, so they are named by their one consumer.
 * Behaviour seen in the consumers: using 77..80 returns an 82,
 * and using 82 at object 195 yields a 77; 84 starts the map-marker effect,
 * 86 and 87 start the full-MP and magic-boost timers, 90..94 unlock spell
 * lists, 99..109 are consumed by map-object markers, 114..116 arm the
 * object-control events of object 189, and weapons 16/17 spend 117/118.
 * The accessory names describe one consumer each: 54 also spends an 83 to
 * survive a fall, and 57 doubles weapon 13's charge.
 */
KF_ENUM_BEGIN(ObjectId, u16)
    ITEM_STARTING_WEAPON = 0,
    ITEM_SHIDEN = 10,
    ITEM_SPIDER = 11,
    ITEM_ICE_BLADE = 12,
    ITEM_GUARDING_WEAPON = 13,
    ITEM_DARK_SLAYER = 15,
    ITEM_BOW = 16,
    ITEM_ARBALEST = 17,
    OBJECT_GUARDING_WEAPON_PLACED = 18,
    ITEM_HALF_MAGIC_CHARGE_HEAD = 24,
    ITEM_RANDOM_CAST_HEAD = 25,
    ITEM_MAGIC_LIMITING_BODY = 31,
    ITEM_HALF_WEAPON_CHARGE_LEG = 44,
    ITEM_CHARGE_KEEPING_SHIELD = 50,
    ITEM_RUINOUS_BOOTS = 51,
    ITEM_POISON_GUARD_ACCESSORY = 53,
    ITEM_STATUS_GUARD_ACCESSORY = 54,
    ITEM_ATTACK_BONUS_ACCESSORY = 55,
    ITEM_MAGIC_BONUS_ACCESSORY = 56,
    ITEM_PHYSICAL_POWER_BONUS_ACCESSORY = 57,
    ITEM_STATUS_DURATION_HALVING_ACCESSORY = 58,
    ITEM_BALLISTIC_VARIANT_ACCESSORY = 59,
    OBJECT_SCATTERED_EFFECT = 70,
    ITEM_RELIEVE_AILMENTS = 71,
    ITEM_RESTORE_MP_40 = 72,
    ITEM_RAISE_BASE_MAGIC = 73,
    ITEM_RESTORE_HP_40 = 74,
    ITEM_CURE_POISON_RESTORE_HP_15 = 75,
    ITEM_FULL_RESTORE = 76,
    ITEM_RESTORE_HP_100 = 77,
    ITEM_RESTORE_MP_50 = 78,
    ITEM_CLEAR_AILMENTS = 79,
    ITEM_MIXED_RESTORE = 80,
    OBJECT_MENU_EFFECT_END = 81,
    ITEM_EMPTY_CONTAINER = 82,
    ITEM_FALL_SURVIVAL_CONSUMABLE = 83,
    ITEM_MAP_MARKER_EFFECT = 84,
    ITEM_INSPECTION = 85,
    ITEM_FULL_MP_TIMER = 86,
    ITEM_MAGIC_BOOST_TIMER = 87,
    ITEM_MARKER_SIGNAL = 88,
    ITEM_LOCATE_ITEMS = 89,
    ITEM_FIRE_CRYSTAL = 90,
    ITEM_WATER_CRYSTAL = 91,
    ITEM_EARTH_CRYSTAL = 92,
    ITEM_WIND_CRYSTAL = 93,
    ITEM_LIGHT_CRYSTAL = 94,
    ITEM_TRADE_CURRENCY = 96,
    ITEM_CRYSTAL_SHARD = 97,
    ITEM_ELFS_KEY = 99,
    ITEM_PIRATES_KEY = 100,
    ITEM_SKULL_KEY = 101,
    ITEM_JAIL_KEY = 102,
    ITEM_RHOMBUS_KEY = 103,
    ITEM_HARVINES_KEY = 104,
    ITEM_MAGICIANS_KEY = 106,
    ITEM_SILVER_KEY = 107,
    ITEM_GOLD_KEY = 108,
    ITEM_SHRINE_KEY = 109,
    ITEM_MOON_GATE = 111,
    ITEM_STAR_GATE = 112,
    ITEM_SUN_GATE = 113,
    ITEM_MOON_KEY = 114,
    ITEM_STAR_KEY = 115,
    ITEM_SUN_KEY = 116,
    ITEM_ARROW_FOR_THE_BOW = 117,
    ITEM_ELFS_BOLT = 118,
    OBJECT_MARKER_SIGNAL_RECEIVER = 157,
    OBJECT_QUARTER_ADD_BLEND = 163,
    OBJECT_ITEM_RECEPTACLE = 184,
    OBJECT_CONTROL_SOCKET = 189,
    OBJECT_CONTAINER_REFILL = 195,
    OBJECT_NONE = 0xff,
    /* Serialized placement rows mark an empty slot with the full halfword. */
    OBJECT_PLACEMENT_NONE = 0xffff
KF_ENUM_END(ObjectId)

/* Inventory ID ranges: event_item_counters_table and the per-item menu tables cover ITEM_ID_COUNT IDs. */
enum {
    ITEM_ID_COUNT = 0x78,
    ITEM_ID_LAST = ITEM_ID_COUNT - 1,
    ITEM_WEAPON_FIRST = 0,
    ITEM_WEAPON_LAST = 20,
    ITEM_HEAD_FIRST = 21,
    ITEM_HEAD_LAST = 27,
    ITEM_BODY_FIRST = 28,
    ITEM_BODY_LAST = 33,
    ITEM_ARM_FIRST = 34,
    ITEM_ARM_LAST = 40,
    ITEM_LEG_FIRST = 41,
    ITEM_LEG_LAST = 46,
    ITEM_SHIELD_FIRST = 47,
    ITEM_SHIELD_LAST = 52,
    ITEM_ACCESSORY_FIRST = 53,
    ITEM_ACCESSORY_LAST = 59,
    ITEM_USABLE_FIRST = 70,
    ITEM_USABLE_LAST = 116,
    ITEM_KEY_FIRST = 99,
    ITEM_KEY_LAST = 109
};

#endif
