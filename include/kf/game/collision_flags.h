#ifndef GAME_COLLISION_FLAGS_H
#define GAME_COLLISION_FLAGS_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/* What collision_query_world tests. Actor, map-object and player requests
 * use the bit positions that report those hits in CollisionHitFlags. */
KF_ENUM_BEGIN(CollisionQuery, s32)
    COLLISION_QUERY_NONE = 0,
    COLLISION_QUERY_SHAPES = 0x01,
    COLLISION_QUERY_LAYER_FLAG_40 = 0x02,
    COLLISION_QUERY_ACTORS = 0x10,
    COLLISION_QUERY_MAP_OBJECTS = 0x20,
    COLLISION_QUERY_ACTORS_INCLUDE_TYPE3 = 0x40,
    COLLISION_QUERY_PLAYER = 0x80
KF_ENUM_END(CollisionQuery)
KF_ENUM_FLAGS(CollisionQuery, s32)

/* Collision query result word, cached in CollisionCache.flags. Shape
 * records report the low nibble; actor, map-object and player hits use their
 * query bits. Effect impacts carry option bits 16-19 in the same word to
 * effect_dispatch_magic_impact. */
KF_ENUM_BEGIN(CollisionHitFlags, u32)
    COLLISION_HIT_NONE = 0,
    COLLISION_HIT_AXIS = 0x01,
    COLLISION_HIT_DIAGONAL = 0x02,
    COLLISION_HIT_FLOOR = 0x04,
    COLLISION_HIT_HEIGHT_LIMIT = 0x08,
    COLLISION_HIT_SHAPE_MASK = 0x0f,
    COLLISION_HIT_ACTOR = 0x10,
    COLLISION_HIT_MAP_OBJECT = 0x20,
    COLLISION_HIT_PLAYER = 0x80,
    /* actor_move_horizontal_with_collision: the floor ahead drops by more than 1100 (ledge probe requested by ActorMoveFlags). */
    COLLISION_HIT_LEDGE = 0x100,
    COLLISION_IMPACT_HOLD_ACTOR_ANIMATION = 0x10000,
    COLLISION_IMPACT_COUNTS_AS_PHYSICAL = 0x20000,
    COLLISION_IMPACT_OPTION_MASK = 0xf0000
KF_ENUM_END(CollisionHitFlags)
KF_ENUM_FLAGS(CollisionHitFlags, u32)

#endif
