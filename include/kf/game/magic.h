#ifndef GAME_MAGIC_H
#define GAME_MAGIC_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/*
 * Spell and effect identities share one namespace: the
 * magic shortcuts, queued magic action and weapon magic IDs are passed
 * unchanged to effect_construct_record, whose record kind indexes
 * magic_records for kinds below MAGIC_RECORD_COUNT. Kinds from 100 are
 * child or variant effects without a magic row; actor_dispatch_group_effect
 * also accepts 108, 110, 112 and 123, which spawn actors or remap to another
 * kind instead of constructing themselves. Names describe the record's
 * update in effect_update_dispatch (a spell ID's name is the record its cast
 * finally constructs). Members that share another member's update and
 * differ only in render model, scale or acceleration are named after it
 * with the difference (_ALT_MODEL, _SMALL, _LARGE, _VARIANT); ARROW and BOLT
 * are the shots of weapons 16 and 17, and their _VARIANT kinds the shots
 * with the ballistic-variant accessory.
 */
KF_ENUM_BEGIN(EffectKind, u8)
    EFFECT_KIND_FALLING_DROP = 0,
    EFFECT_KIND_BOUNCE_FADE = 1,
    EFFECT_KIND_EXPANDING_RING = 2,
    EFFECT_KIND_DROP_FROM_ABOVE_BURST = 3,
    EFFECT_KIND_SPINNING_PROJECTILE = 4,
    EFFECT_KIND_VERTEX_SWARM = 5,
    EFFECT_KIND_HOLDING_TRAIL = 6,
    EFFECT_KIND_GROUND_GROWTH_SCATTER = 7,
    EFFECT_KIND_RING_WAVE = 8,
    EFFECT_KIND_HOMING = 9,
    EFFECT_KIND_ACTOR_TURRET = 10,
    EFFECT_KIND_GROWING_SHOCK = 11,
    EFFECT_KIND_RELAY_SEEKER = 12,
    EFFECT_KIND_GROUND_GROWTH = 13,
    EFFECT_KIND_CURE_POISON = 14,
    EFFECT_KIND_DEFENSE_BOOST = 15,
    EFFECT_KIND_HEAL = 16,
    EFFECT_KIND_ATTACK_BOOST = 17,
    EFFECT_KIND_SCREEN_TINT = 18,
    EFFECT_KIND_HEAL_AND_CURE = 19,
    EFFECT_KIND_SPINNING_SCALE_BURST = 20,
    EFFECT_KIND_GRAVITY_SHOT = 22,
    EFFECT_KIND_ATTACHED_RELEASE = 23,
    EFFECT_KIND_PLAYER_HOMING_WITH_FOLLOWERS = 24,
    EFFECT_KIND_SPINNING_DESCENT = 25,
    EFFECT_KIND_RADIAL_HAZARD = 26,
    EFFECT_KIND_RADIAL_HAZARD_ZERO_SCALE = 27,
    EFFECT_KIND_BOUNCE_FADE_SMALL = 28,
    EFFECT_KIND_BALLISTIC_ARC = 29,
    EFFECT_KIND_BOLT = 30,
    EFFECT_KIND_ARROW = 31,
    EFFECT_KIND_GROUND_GROWTH_LARGE = 32,
    EFFECT_KIND_PLAYER_HOMING = 33,
    EFFECT_KIND_SPINNING_LEVEL = 34,
    EFFECT_KIND_SPINNING_LEVEL_ALT_MODEL = 35,
    EFFECT_KIND_SPRAY_BURST = 38,
    EFFECT_KIND_SPRAY_SEEKER = 39,
    EFFECT_KIND_FLAT_SHOT = 40,
    EFFECT_KIND_DELAYED_BURST = 42,
    EFFECT_KIND_TRIPLE_BURST_SEEKER_SEQUENCE = 43,
    EFFECT_KIND_ACTOR_SEEK_GROWTH_CAST = 44,
    EFFECT_KIND_RADIAL_GROWTH = 45,
    EFFECT_KIND_LINKED_COLUMN = 46,
    EFFECT_KIND_BOLT_VARIANT = 47,
    EFFECT_KIND_ARROW_VARIANT = 48,
    EFFECT_KIND_GROUND_GROWTH_SCATTER_WEAPON = 49,
    EFFECT_KIND_CHARGED_BURST = 50,
    EFFECT_KIND_RADIAL_GROWTH_SMALL = 51,
    EFFECT_KIND_RADIAL_GROWTH_LARGE = 52,
    EFFECT_KIND_PLAYER_HOMING_FAST = 53,
    EFFECT_KIND_GROWING_SHOCK_ALT_MODEL = 54,
    EFFECT_KIND_HOMING_DROP = 100,
    EFFECT_KIND_PARTICLE = 101,
    EFFECT_KIND_LOWER_BOUND_RIPPLE = 102,
    EFFECT_KIND_DROP_THEN_SHRINK = 103,
    EFFECT_KIND_PULSE_COLUMN = 104,
    EFFECT_KIND_VERTEX_SWARM_PARTICLE = 105,
    EFFECT_KIND_RING_WAVE_BURST = 106,
    EFFECT_KIND_HOLDING_TRAIL_SEGMENT = 107,
    EFFECT_KIND_ACTOR_FORWARD_SHOT = 108,
    EFFECT_KIND_RECORD_FOLLOWER = 109,
    EFFECT_KIND_SPAWN_ASCENDING_SPIN_ACTOR = 110,
    EFFECT_KIND_FALLING_DROP_EMITTER = 111,
    EFFECT_KIND_SPAWN_COLLISION_MOVE_ACTOR = 112,
    EFFECT_KIND_TRIPLE_BURST_LINEAR = 113,
    EFFECT_KIND_DROP_FROM_ABOVE = 114,
    EFFECT_KIND_TRIPLE_BURST_SEEKER = 115,
    EFFECT_KIND_HIDDEN_GROWTH_TRAIL = 116,
    EFFECT_KIND_ACTOR_SEEK_GROWTH = 117,
    EFFECT_KIND_IMPACT_BURST_SMALL = 118,
    EFFECT_KIND_IMPACT_BURST_LARGE = 119,
    EFFECT_KIND_FALLING_DROP_BURST = 120,
    EFFECT_KIND_DROP_THEN_SHRINK_ALT_MODEL = 121,
    EFFECT_KIND_PULSE_COLUMN_ALT_MODEL = 122,
    EFFECT_KIND_ACTOR_GROUND_GROWTH_LARGE = 123,
    MAGIC_NONE = 0xff
KF_ENUM_END(EffectKind)

/*
 * Actor damage flags passed to actor_apply_magic_to_actor. The low bits are
 * the damage mode that selects physical or magic training credit; bits 4-5
 * keep the source class of the effect type that caused it (0x10 player,
 * 0x20 hazards, which actor flag 0x100000 ignores).
 */
/* Radial magic mode (effect_apply_radial_magic_damage, actor_apply_area_magic,
 * player_apply_radial_damage): REACH measures to the target's reach cylinder,
 * REACH_ABOVE also misses a target whose top is above the origin, and any
 * other value is the vertical window passed to the point-distance test. */
enum {
    RADIAL_MODE_REACH = 0x8000,
    RADIAL_MODE_REACH_ABOVE = 0x8001
};

KF_ENUM_BEGIN(ActorDamageFlags, u8)
    ACTOR_DAMAGE_NONE = 0,
    ACTOR_DAMAGE_PHYSICAL = 1,
    ACTOR_DAMAGE_MAGIC = 2,
    ACTOR_DAMAGE_MODE_MASK = 3,
    ACTOR_DAMAGE_FROM_PLAYER = 0x10,
    ACTOR_DAMAGE_FROM_HAZARD = 0x20,
    ACTOR_DAMAGE_SOURCE_MASK = 0x30
KF_ENUM_END(ActorDamageFlags)
KF_ENUM_FLAGS(ActorDamageFlags, u8)

#endif
