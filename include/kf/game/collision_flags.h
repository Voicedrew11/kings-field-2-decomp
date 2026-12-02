#ifndef GAME_COLLISION_FLAGS_H
#define GAME_COLLISION_FLAGS_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

enum class CollisionQuery:s32 {
COLLISION_QUERY_NONE = 0,
COLLISION_QUERY_SHAPES = 0x01,
COLLISION_QUERY_LAYER_FLAG_40 = 0x02,
COLLISION_QUERY_ACTORS = 0x10,
COLLISION_QUERY_MAP_OBJECTS = 0x20,
COLLISION_QUERY_ACTORS_INCLUDE_TYPE3 = 0x40,
COLLISION_QUERY_PLAYER = 0x80
    }; using enum CollisionQuery;
    constexpr CollisionQuery operator|(CollisionQuery lhs, CollisionQuery rhs)
    { return static_cast<CollisionQuery>(static_cast<s32>(lhs) | static_cast<s32>(rhs)); }
        constexpr CollisionQuery operator&(CollisionQuery lhs, CollisionQuery rhs)
    { return static_cast<CollisionQuery>(static_cast<s32>(lhs) & static_cast<s32>(rhs)); }
        constexpr CollisionQuery operator^(CollisionQuery lhs, CollisionQuery rhs)
    { return static_cast<CollisionQuery>(static_cast<s32>(lhs) ^ static_cast<s32>(rhs)); }
        constexpr CollisionQuery operator~(CollisionQuery value)
    { return static_cast<CollisionQuery>(~static_cast<s32>(value)); }
        inline CollisionQuery &operator|=(CollisionQuery &lhs, CollisionQuery rhs) { return lhs = lhs | rhs; }
        inline CollisionQuery &operator&=(CollisionQuery &lhs, CollisionQuery rhs) { return lhs = lhs & rhs; }
        inline CollisionQuery &operator^=(CollisionQuery &lhs, CollisionQuery rhs) { return lhs = lhs ^ rhs; }

    enum class CollisionHitFlags:u32 {
    COLLISION_HIT_NONE = 0,
COLLISION_HIT_AXIS = 0x01,
COLLISION_HIT_DIAGONAL = 0x02,
COLLISION_HIT_FLOOR = 0x04,
COLLISION_HIT_HEIGHT_LIMIT = 0x08,
COLLISION_HIT_SHAPE_MASK = 0x0f,
COLLISION_HIT_ACTOR = 0x10,
COLLISION_HIT_MAP_OBJECT = 0x20,
COLLISION_HIT_PLAYER = 0x80,

COLLISION_HIT_LEDGE = 0x100,
COLLISION_IMPACT_HOLD_ACTOR_ANIMATION = 0x10000,
COLLISION_IMPACT_COUNTS_AS_PHYSICAL = 0x20000,
COLLISION_IMPACT_OPTION_MASK = 0xf0000
    }; using enum CollisionHitFlags;
    constexpr CollisionHitFlags operator|(CollisionHitFlags lhs, CollisionHitFlags rhs)
    { return static_cast<CollisionHitFlags>(static_cast<u32>(lhs) | static_cast<u32>(rhs)); }
        constexpr CollisionHitFlags operator&(CollisionHitFlags lhs, CollisionHitFlags rhs)
    { return static_cast<CollisionHitFlags>(static_cast<u32>(lhs) & static_cast<u32>(rhs)); }
        constexpr CollisionHitFlags operator^(CollisionHitFlags lhs, CollisionHitFlags rhs)
    { return static_cast<CollisionHitFlags>(static_cast<u32>(lhs) ^ static_cast<u32>(rhs)); }
        constexpr CollisionHitFlags operator~(CollisionHitFlags value)
    { return static_cast<CollisionHitFlags>(~static_cast<u32>(value)); }
        inline CollisionHitFlags &operator|=(CollisionHitFlags &lhs, CollisionHitFlags rhs) { return lhs = lhs | rhs; }
        inline CollisionHitFlags &operator&=(CollisionHitFlags &lhs, CollisionHitFlags rhs) { return lhs = lhs & rhs; }
        inline CollisionHitFlags &operator^=(CollisionHitFlags &lhs, CollisionHitFlags rhs) { return lhs = lhs ^ rhs; }

#endif
