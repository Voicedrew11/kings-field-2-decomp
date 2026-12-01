#include <kf/lib/math.h>
#include <kf/game/actor.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/quarter_turn.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <psyq/sdk.h>

/* Lower the query floor to FLOOR, reporting FLAG when the probe is below it. */
#define SHAPE_LOWER_FLOOR(heights, floor, y, flags, flag) do { \
            if ((floor) < (heights)->result) { \
                (heights)->result = (floor); \
                if ((floor) < (y)) { \
                    (flags) |= (flag); \
                } \
            } \
} while (0)

KF_ENUM_PARAM(CollisionHitFlags, s32) collision_evaluate_shape_records(s32 x, s32 y, s32 z,
                                                                   s32 radius, s32 height)
{
    CollisionHitFlags flags;
    b32 base_floor_hit;
    s32 base_ceiling_hit;
    b32 other_layer_visited;
    MapOccupancyLayer *layer;
    s16 *record;
    s32 records_left;
    s32 bottom;
    CollisionHeights *heights;
    s32 cell_x;
    s32 cell_z;
    s16 local_x;
    s16 local_z;
    u32 height_mode;
    KF_ENUM_PARAM(CollisionHitFlags, s32) wall_flags;
    s32 limit;
    s32 floor;
    s32 step;
    ShapeWallRecord *wall;
    ShapeSlopeRecord *slope;

    flags = COLLISION_HIT_NONE;
    base_floor_hit = FALSE;
    /* No record sets this; ceiling records are always evaluated. */
    base_ceiling_hit = 0;
    other_layer_visited = FALSE;
    COLLISION_CACHE_RESULT = 100000;
    COLLISION_CACHE_HEIGHT_LIMIT = COLLISION_CACHE_HEIGHT - 40000;
    COLLISION_CACHE_LOWER_BOUND = 100000;
    COLLISION_CACHE_UPPER_BOUND = 100000;
    layer = (MapOccupancyLayer *)
        ((u8 *)COLLISION_CACHE_CELL + COLLISION_CACHE_LAYER);
    COLLISION_CACHE_SHAPE = layer;
    height_mode = height & COLLISION_HEIGHT_MODE_MASK;
    height &= COLLISION_HEIGHT_VALUE_MASK;

next_layer:
    record = (s16 *)(COLLISION_SHAPE_BANK +
                     ((CollisionShapeOffsetTable *)COLLISION_SHAPE_BANK)
                     ->offsets[layer->collision_shape_id]);
    radius = radius * *record++ >> 12;
    bottom = y - height;
    records_left = *record++;
    while (--records_left != -1) {
        heights = &COLLISION_CACHE.heights;
        cell_x = x & MAP_CELL_LOCAL_MASK;
        cell_z = z & MAP_CELL_LOCAL_MASK;
        local_x = x & MAP_CELL_LOCAL_MASK;
        local_z = z & MAP_CELL_LOCAL_MASK;
        switch (KF_ENUM_DECODE(ShapeRecordKind, *record++)) {
        case SHAPE_RECORD_FLOOR:
        {
            ShapeHeightRecord *level = (ShapeHeightRecord *)record;

            record = (s16 *)(level + 1);
            if (!base_floor_hit) {
                if (level->height + heights->height < heights->result) {
                    heights->result = level->height + heights->height;
                }
                if (heights->result < y) {
                    flags |= COLLISION_HIT_FLOOR;
                }
            }
            break;
        }
        case SHAPE_RECORD_CEILING:
        {
            ShapeCeilingRecord *ceiling = (ShapeCeilingRecord *)record;
            s32 top;

            record = (s16 *)(ceiling + 1);
            if (!base_ceiling_hit) {
                top = ceiling->limit + heights->height;
                if (bottom < top) {
                    floor = ceiling->floor + heights->height;
                    if (floor < bottom) {
                        flags |= COLLISION_HIT_HEIGHT_LIMIT;
                    } else {
                        if (floor < heights->result) {
                            heights->result = floor;
                        }
                        heights->height_limit = -100000;
                        break;
                    }
                }
                COLLISION_CACHE_HEIGHT_LIMIT = top;
            }
            break;
        }
        case SHAPE_RECORD_WALL:
            wall = (ShapeWallRecord *)record;
            record = (s16 *)(wall + 1);
            wall_flags = COLLISION_HIT_FLOOR | COLLISION_HIT_AXIS;
            switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + wall->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
            case QUARTER_TURN_0:
                if (wall->offset + radius < cell_x) {
                    break;
                }
wall_hit:
                limit = wall->limit;
                limit += heights->height;
                floor = wall->floor + heights->height;
                if (bottom < limit) {
                    SHAPE_LOWER_FLOOR(heights, floor, y, flags, wall_flags);
                } else {
                    heights->height_limit = limit;
                }
                break;
            case QUARTER_TURN_1:
                if (MAP_CELL_SIZE - wall->offset - radius <= cell_z) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_2:
                if (MAP_CELL_SIZE - wall->offset - radius <= cell_x) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_3:
                if (cell_z <= wall->offset + radius) {
                    goto wall_hit;
                }
                break;
            }
            break;
        case SHAPE_RECORD_OUTER_CORNER_WALL:
            wall = (ShapeWallRecord *)record;
            record = (s16 *)(wall + 1);
            wall_flags = COLLISION_HIT_FLOOR | COLLISION_HIT_AXIS;
            switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + wall->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
            case QUARTER_TURN_0:
                if (cell_x <= wall->offset + radius
                   || MAP_CELL_SIZE - wall->offset - radius <= cell_z) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_1:
                if (MAP_CELL_SIZE - wall->offset - radius <= cell_z
                   || MAP_CELL_SIZE - wall->offset - radius <= cell_x) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_2:
                if (MAP_CELL_SIZE - wall->offset - radius <= cell_x
                   || cell_z <= wall->offset + radius) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_3:
                if (cell_z <= wall->offset + radius
                   || cell_x <= wall->offset + radius) {
                    goto wall_hit;
                }
                break;
            }
            break;
        case SHAPE_RECORD_INNER_CORNER_WALL:
            wall = (ShapeWallRecord *)record;
            record = (s16 *)(wall + 1);
            wall_flags = COLLISION_HIT_FLOOR | COLLISION_HIT_AXIS;
            switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + wall->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
            case QUARTER_TURN_0:
                if (cell_x <= wall->offset + radius
                   && MAP_CELL_SIZE - wall->offset - radius <= cell_z) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_1:
                if (MAP_CELL_SIZE - wall->offset - radius <= cell_z
                   && MAP_CELL_SIZE - wall->offset - radius <= cell_x) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_2:
                if (MAP_CELL_SIZE - wall->offset - radius <= cell_x
                   && cell_z <= wall->offset + radius) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_3:
                if (cell_z <= wall->offset + radius
                   && cell_x <= wall->offset + radius) {
                    goto wall_hit;
                }
                break;
            }
            break;
        case SHAPE_RECORD_DIAGONAL_WALL:
        {
            s32 reach;

            wall = (ShapeWallRecord *)record;
            record = (s16 *)(wall + 1);
            wall_flags = COLLISION_HIT_FLOOR | COLLISION_HIT_DIAGONAL;
            switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + wall->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
            case QUARTER_TURN_0:
                reach = radius - MAP_CELL_SIZE;
                if (local_x - local_z <= wall->offset + reach) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_1:
                reach = radius - 2 * MAP_CELL_SIZE;
                if (-local_x - local_z <= wall->offset + reach) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_2:
                reach = radius - MAP_CELL_SIZE;
                if (local_z - local_x <= wall->offset + reach) {
                    goto wall_hit;
                }
                break;
            case QUARTER_TURN_3:
                if (local_x + local_z <= wall->offset + radius) {
                    goto wall_hit;
                }
                break;
            }
            break;
        }
        case SHAPE_RECORD_STAIRS:
            slope = (ShapeSlopeRecord *)record;
            record = (s16 *)(slope + 1);
            switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + slope->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
            case QUARTER_TURN_0:
                if (local_x < slope->start - radius || slope->end + radius < local_x) {
                    break;
                }
                step = cell_z / slope->run;
stair_floor:
                step = (step + 1) * slope->rise;
                floor = slope->floor + heights->height - step;
                SHAPE_LOWER_FLOOR(heights, floor, y, flags, COLLISION_HIT_FLOOR);
                break;
            case QUARTER_TURN_1:
                if (MAP_CELL_SIZE - slope->start + radius < local_z
                   || local_z < MAP_CELL_SIZE - slope->end - radius) {
                    break;
                }
                step = cell_x / slope->run;
                goto stair_floor;
            case QUARTER_TURN_2:
                if (MAP_CELL_SIZE - slope->start + radius < local_x
                   || local_x < MAP_CELL_SIZE - slope->end - radius) {
                    break;
                }
                step = (MAP_CELL_SIZE - cell_z) / slope->run;
                goto stair_floor;
            case QUARTER_TURN_3:
                if (local_z < slope->start - radius || slope->end + radius < local_z) {
                    break;
                }
                step = (MAP_CELL_SIZE - cell_x) / slope->run;
                goto stair_floor;
            }
            break;
        case SHAPE_RECORD_RAMP:
            slope = (ShapeSlopeRecord *)record;
            record = (s16 *)(slope + 1);
            switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + slope->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
            case QUARTER_TURN_0:
                step = MAP_CELL_SIZE - local_x + local_z;
ramp_floor:
                if (step < slope->start) {
                    step = slope->start;
                } else if (slope->end < step) {
                    step = slope->end;
                }
                step = (step - slope->start) / slope->run;
                step *= slope->rise;
                floor = slope->floor + heights->height - step;
                SHAPE_LOWER_FLOOR(heights, floor, y, flags, COLLISION_HIT_FLOOR);
                break;
            case QUARTER_TURN_1:
                step = local_x + local_z;
                goto ramp_floor;
            case QUARTER_TURN_2:
                step = MAP_CELL_SIZE - local_z + local_x;
                goto ramp_floor;
            case QUARTER_TURN_3:
                step = 2 * MAP_CELL_SIZE - local_x - local_z;
                goto ramp_floor;
            }
            break;
        case SHAPE_RECORD_LEDGE:
            /* Only an axis hit is tested, and its record is skipped only then. */
            if ((flags & COLLISION_HIT_AXIS) != COLLISION_HIT_NONE) {
                ShapeLedgeRecord *ledge = (ShapeLedgeRecord *)record;
                s16 distance;
                s16 x_distance;

                record = (s16 *)(ledge + 1);
                distance = cell_z;
                x_distance = cell_x;
                switch (KF_ENUM_DECODE(QuarterTurn, (layer->quarter_turns + ledge->quarter_turns) & MAP_CELL_QUARTER_TURN_MASK)) {
                case QUARTER_TURN_0:
ledge_floor:
                    if (distance >= ledge->start + radius
                       && distance <= ledge->end - radius) {
                        COLLISION_CACHE_RESULT =
                            ledge->floor + COLLISION_CACHE_HEIGHT;
                        COLLISION_CACHE_HEIGHT_LIMIT =
                            ledge->limit + COLLISION_CACHE_HEIGHT;
                        if (bottom < COLLISION_CACHE_HEIGHT_LIMIT) {
                            flags |= COLLISION_HIT_HEIGHT_LIMIT;
                        }
                        if (y <= COLLISION_CACHE_RESULT) {
                            flags &= ~(COLLISION_HIT_FLOOR | COLLISION_HIT_AXIS);
                        }
                    }
                    break;
                case QUARTER_TURN_1:
                    distance = x_distance;
                    goto ledge_floor;
                case QUARTER_TURN_2:
                    distance = MAP_CELL_SIZE - cell_z;
                    goto ledge_floor;
                case QUARTER_TURN_3:
                    distance = MAP_CELL_SIZE - cell_x;
                    goto ledge_floor;
                }
            }
            break;
        case SHAPE_RECORD_OTHER_LAYER:
            if (other_layer_visited) {
                return flags;
            }
            {
                u16 *layer_offset = &COLLISION_CACHE_LAYER;

                *layer_offset = *layer_offset == 0 ? sizeof(MapOccupancyLayer) : 0;
                layer = (MapOccupancyLayer *)
                    ((u8 *)COLLISION_CACHE_CELL + *layer_offset);
            }
            COLLISION_CACHE_HEIGHT = -layer->elevation * (1 << MAP_CELL_ELEVATION_SHIFT);
            other_layer_visited = TRUE;
            goto next_layer;
        case SHAPE_RECORD_BASE_FLOOR:
        {
            ShapeHeightRecord *level = (ShapeHeightRecord *)record;

            record = (s16 *)(level + 1);
            floor = level->height + COLLISION_CACHE_HEIGHT;
            COLLISION_CACHE_LOWER_BOUND = floor;
            if (height_mode & COLLISION_HEIGHT_CHECK_FLOOR) {
                COLLISION_CACHE_RESULT = floor;
                if (floor < y) {
                    flags |= COLLISION_HIT_FLOOR;
                    base_floor_hit = TRUE;
                }
            }
            if (height_mode & COLLISION_HEIGHT_CHECK_LIMIT) {
                COLLISION_CACHE_HEIGHT_LIMIT = floor;
                if (bottom <= floor) {
                    flags |= COLLISION_HIT_HEIGHT_LIMIT;
                }
            }
            break;
        }
        case SHAPE_RECORD_UPPER_BOUND:
        {
            ShapeHeightRecord *level = (ShapeHeightRecord *)record;

            record = (s16 *)(level + 1);
            COLLISION_CACHE_UPPER_BOUND = level->height + COLLISION_CACHE_HEIGHT;
            break;
        }
        }
    }
    return flags;
}

RenderMaskScanState render_masks_scan_state;
