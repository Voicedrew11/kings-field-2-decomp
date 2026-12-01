#ifndef GAME_COLLISION_CACHE_H
#define GAME_COLLISION_CACHE_H

#include <kf/lib/bool.h>
#include <kf/game/player.h>

s32 collision_sample_map_cell_layer(s32 x, s32 y, s32 z);
KF_ENUM_PARAM(CollisionHitFlags, s32) collision_evaluate_shape_records(
    s32 x, s32 y, s32 z, s32 radius, s32 height);
s32 collision_probe_floor_height(s32 x, s32 y, s32 z, s32 radius, s32 height);
void collision_cache_load_hit_bounds(void);
KF_ENUM_PARAM(CollisionHitFlags, s32) collision_query_shapes_with_layer_sample(
    s32 x, s32 y, s32 z, s32 radius, s32 height);
b32 collision_probe_forward_shape_0x20(const VECTOR *position, const struct EulerAngles *angles);
KF_ENUM_PARAM(CollisionHitFlags, s32) collision_query_world(
    s32 x, s32 y, s32 z, s32 radius, s32 height, KF_ENUM_PARAM(CollisionQuery, u8) mode);
void interpolate_collision_filter_rows(u8 type0, u8 type1, u8 type2, s32 angle, u16 amount);

/* The high bit of the shape-query height argument enables floor records
 * (record kind 0x18); the low bits still carry the collision height. */
#define COLLISION_HEIGHT_CHECK_FLOOR ((s32)0x80000000u)
#define COLLISION_HEIGHT_CHECK_LIMIT ((s32)0x40000000u)
/* collision_evaluate_shape_records splits its height argument into these. */
#define COLLISION_HEIGHT_MODE_MASK ((s32)0xf0000000u)
#define COLLISION_HEIGHT_VALUE_MASK 0x0fffffff

/* Phase-one resource loading copies 0x600 words into this bank: a table of shape offsets followed by the shapes. */
#define COLLISION_SHAPE_BANK pl_ext_7540.shape_bank
#define COLLISION_SHAPE_BANK_BYTES 0x1800

typedef struct CollisionShapeOffsetTable {
    u16 offsets[256];
} CollisionShapeOffsetTable;

typedef char collision_shape_offset_table_size[
    sizeof(CollisionShapeOffsetTable) == 0x200 ? 1 : -1];

/* A collision shape is a radius scale, a record count and that many records, each a halfword opcode followed by the operands below. */
KF_ENUM_BEGIN(ShapeRecordKind, s16)
    SHAPE_RECORD_FLOOR = 0x10,
    SHAPE_RECORD_CEILING = 0x11,
    SHAPE_RECORD_BASE_FLOOR = 0x18,
    SHAPE_RECORD_UPPER_BOUND = 0x19,
    SHAPE_RECORD_WALL = 0x20,
    SHAPE_RECORD_OUTER_CORNER_WALL = 0x21,
    SHAPE_RECORD_INNER_CORNER_WALL = 0x22,
    SHAPE_RECORD_DIAGONAL_WALL = 0x23,
    SHAPE_RECORD_STAIRS = 0x30,
    SHAPE_RECORD_LEDGE = 0x31,
    SHAPE_RECORD_RAMP = 0x32,
    SHAPE_RECORD_OTHER_LAYER = 0x40
KF_ENUM_END(ShapeRecordKind)

typedef struct ShapeHeightRecord {
    s16 height;
} ShapeHeightRecord;

typedef struct ShapeCeilingRecord {
    s16 limit;
    s16 floor;
} ShapeCeilingRecord;

typedef struct ShapeWallRecord {
    s16 offset;
    s16 limit;
    s16 floor;
    u16 quarter_turns;
} ShapeWallRecord;

typedef struct ShapeSlopeRecord {
    s16 floor;
    s16 start;
    s16 end;
    u16 quarter_turns;
    s16 rise;
    s16 run;
} ShapeSlopeRecord;

typedef struct ShapeLedgeRecord {
    s16 start;
    s16 end;
    s16 floor;
    s16 limit;
    u16 quarter_turns;
} ShapeLedgeRecord;

typedef char shape_wall_record_size[sizeof(ShapeWallRecord) == 8 ? 1 : -1];
typedef char shape_slope_record_size[sizeof(ShapeSlopeRecord) == 12 ? 1 : -1];
typedef char shape_ledge_record_size[sizeof(ShapeLedgeRecord) == 10 ? 1 : -1];

/* A cast view of pl_ext_7540.collision_cache. */
#define COLLISION_CACHE \
    (*(CollisionCache *)((u8 *)&pl_ext_7540 + 0x11800))
#define COLLISION_CACHE_CELL COLLISION_CACHE.cell
#define COLLISION_CACHE_SHAPE COLLISION_CACHE.shape
#define COLLISION_CACHE_LAYER COLLISION_CACHE.layer
#define COLLISION_CACHE_HEIGHT COLLISION_CACHE.heights.height
#define COLLISION_CACHE_RESULT COLLISION_CACHE.heights.result
#define COLLISION_CACHE_HEIGHT_LIMIT COLLISION_CACHE.heights.height_limit
#define COLLISION_CACHE_LOWER_BOUND COLLISION_CACHE.heights.lower_bound
#define COLLISION_CACHE_UPPER_BOUND COLLISION_CACHE.heights.upper_bound
#define COLLISION_CACHE_FLAGS COLLISION_CACHE.flags
#define COLLISION_CACHE_ACTOR_INDEX COLLISION_CACHE.actor_index
#define COLLISION_CACHE_OBJECT_INDEX COLLISION_CACHE.object_index
#define COLLISION_CACHE_POSITION COLLISION_CACHE.position
#define COLLISION_CACHE_RADIUS COLLISION_CACHE.radius
#define COLLISION_CACHE_INTERACTION_HEIGHT COLLISION_CACHE.interaction_height

#endif
