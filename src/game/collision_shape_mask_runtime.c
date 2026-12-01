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

s32 collision_probe_floor_height(s32 x, s32 y, s32 z, s32 radius, s32 height)
{
    collision_sample_map_cell_layer(x, y - 1280, z);
    collision_evaluate_shape_records(x, y, z, radius, height);
    return COLLISION_CACHE_RESULT;
}

s32 collision_sample_map_layer_height(MapLayerMask layer, s32 x, s32 z, s32 radius, s32 height)
{
    MapOccupancyCell *cell = &pl_ext_7540.map_cells
        [z >> MAP_CELL_POSITION_SHIFT][x >> MAP_CELL_POSITION_SHIFT];
    s32 elevation;

    if (layer == MAP_LAYER_SECOND) {
        COLLISION_CACHE_LAYER = sizeof(MapOccupancyLayer);
        elevation = -(s32)cell->layer[1].elevation;
    } else {
        COLLISION_CACHE_LAYER = 0;
        elevation = -(s32)cell->layer[0].elevation;
    }
    COLLISION_CACHE_HEIGHT = elevation * (1 << MAP_CELL_ELEVATION_SHIFT);
    COLLISION_CACHE_CELL = cell;
    collision_evaluate_shape_records(x, COLLISION_CACHE_HEIGHT, z, radius, height);
    return COLLISION_CACHE_RESULT;
}

void map_cell_add_layer_occupancy(s32 x, s32 z, s32 radius, s32 amount)
{
    s32 expanded = radius + (1 << MAP_CELL_POSITION_SHIFT);
    s32 first_x = (x - expanded) >> MAP_CELL_POSITION_SHIFT;
    s32 width = ((x + expanded) >> MAP_CELL_POSITION_SHIFT) - first_x;
    s32 first_z = (z - expanded) >> MAP_CELL_POSITION_SHIFT;
    s32 height = ((z + expanded) >> MAP_CELL_POSITION_SHIFT) - first_z;
    MapOccupancyCell *row = &pl_ext_7540.map_cells[first_z][first_x];
    u32 value = (u32)amount << 2;
    MapOccupancyCell *cell;
    s32 col;
    s32 remaining;
    s32 row_index = first_z;

    do {
        cell = row;
        row += MAP_WORLD_GRID_SIDE;
        if ((u32)row_index < MAP_WORLD_GRID_SIDE) {
            col = first_x;
            remaining = width;
            do {
                if ((u32)col < MAP_WORLD_GRID_SIDE) {
                    cell->layer[0].quarter_turns =
                        value + cell->layer[0].quarter_turns;
                }
                col++;
                cell++;
                remaining--;
            } while (remaining != -1);
        }
        row_index++;
        height--;
    } while (height != -1);
}

KF_ENUM_PARAM(CollisionHitFlags, s32) collision_query_shapes_with_layer_sample(s32 x, s32 y, s32 z,
                                                                           s32 radius, s32 height)
{
    collision_sample_map_cell_layer(x, y - (((u32)height << 4) >> 5), z);
    return collision_evaluate_shape_records(x, y, z, radius, height);
}

void collision_cache_load_hit_bounds(void)
{
    if ((COLLISION_CACHE_FLAGS & COLLISION_HIT_PLAYER) != COLLISION_HIT_NONE) {
        COLLISION_CACHE_POSITION = cur_avatar_status.camera_position;
        COLLISION_CACHE_RADIUS = 800;
        COLLISION_CACHE_INTERACTION_HEIGHT = PLAYER_HEIGHT;
    } else if (COLLISION_CACHE_ACTOR_INDEX != ACTOR_INDEX_NONE) {
        Actor *actor = &actor_status.actors[COLLISION_CACHE_ACTOR_INDEX];
        COLLISION_CACHE_POSITION = actor->position;
        COLLISION_CACHE_RADIUS = actor->collision_radius;
        COLLISION_CACHE_INTERACTION_HEIGHT = actor->collision_height;
    } else {
        MapObject *object;
        MapObjectTemplate *object_template;

        if (COLLISION_CACHE_OBJECT_INDEX == -1) {
            return;
        }
        object = &map_objects_slots.objects[COLLISION_CACHE_OBJECT_INDEX];
        object_template = &map_objects_slots.templates[KF_ENUM_ENCODE(u16, object->object_id)];
        COLLISION_CACHE_POSITION = object->position;
        COLLISION_CACHE_RADIUS = object_template->collision_radius;
        COLLISION_CACHE_INTERACTION_HEIGHT = object_template->interaction_height;
    }
}

enum {
    /* Bits of a cell's quarter_turns byte above the quarter-turn field. */
    MAP_CELL_NON_QUARTER_TURN_BITS = 0xfc
};

KF_ENUM_PARAM(CollisionHitFlags, s32) collision_query_world(s32 x, s32 y, s32 z, s32 radius,
                                                              s32 height,
                                                              KF_ENUM_PARAM(CollisionQuery, u8) mode)
{
    KF_ENUM_PARAM(CollisionHitFlags, s32) result = COLLISION_HIT_NONE;

    if ((mode & COLLISION_QUERY_SHAPES) != COLLISION_QUERY_NONE) {
        result = collision_query_shapes_with_layer_sample(x, y, z, radius, height);
        if ((mode & COLLISION_QUERY_LAYER_FLAG_40) != COLLISION_QUERY_NONE &&
            (COLLISION_CACHE_SHAPE->lighting_index & MAP_CELL_LAYER_FORCES_AXIS_HIT)) {
            COLLISION_CACHE_RESULT = -100000;
            result |= COLLISION_HIT_AXIS;
        }
    } else {
        COLLISION_CACHE_CELL = &pl_ext_7540.map_cells
            [z >> MAP_CELL_POSITION_SHIFT][x >> MAP_CELL_POSITION_SHIFT];
    }

    height &= COLLISION_HEIGHT_VALUE_MASK;
    if (COLLISION_CACHE_CELL->layer[0].quarter_turns & MAP_CELL_NON_QUARTER_TURN_BITS) {
        if ((mode & COLLISION_QUERY_ACTORS) != COLLISION_QUERY_NONE) {
            COLLISION_CACHE_ACTOR_INDEX = actor_find_overlap_excluding_target_type3(x, y, z, radius, height);
            if (COLLISION_CACHE_ACTOR_INDEX != ACTOR_INDEX_NONE) {
                result |= COLLISION_HIT_ACTOR;
            }
        } else {
            if ((mode & COLLISION_QUERY_ACTORS_INCLUDE_TYPE3) != COLLISION_QUERY_NONE) {
                COLLISION_CACHE_ACTOR_INDEX = actor_find_overlap(x, y, z, radius, height);
                if (COLLISION_CACHE_ACTOR_INDEX != ACTOR_INDEX_NONE) {
                    result |= COLLISION_HIT_ACTOR;
                }
            }
            COLLISION_CACHE_ACTOR_INDEX = ACTOR_INDEX_NONE;
        }

        if ((mode & COLLISION_QUERY_MAP_OBJECTS) != COLLISION_QUERY_NONE) {
            COLLISION_CACHE_OBJECT_INDEX = map_object_find_collision_at_point(x, y, z, radius, height);
            if (COLLISION_CACHE_OBJECT_INDEX != -1) {
                result |= COLLISION_HIT_MAP_OBJECT;
            }
        } else {
            COLLISION_CACHE_OBJECT_INDEX = -1;
        }

        if ((mode & COLLISION_QUERY_PLAYER) != COLLISION_QUERY_NONE &&
            player_distance_to_point_with_margin(x, y, z, radius, height) != DISTANCE_NONE) {
            result |= COLLISION_HIT_PLAYER;
        }
    } else {
        COLLISION_CACHE_ACTOR_INDEX = ACTOR_INDEX_NONE;
        COLLISION_CACHE_OBJECT_INDEX = -1;
    }

    COLLISION_CACHE_FLAGS = result;
    return result;
}

void reset_collision_rows_and_overlay(void)
{
    CollisionDefaultRow *defaults = collision_default_rows;
    CollisionRow *row = scene_display_sys.collision_rows;
    s32 index = COLLISION_ROW_COUNT - 1;

    do {
        row->motion = defaults->motion;
        row->rotations[0] = defaults->rotation;
        row->filter.kinds = defaults->filter.kinds;
        row->filter.angle = defaults->filter.angle;
        defaults++;
        row++;
        index--;
    } while (index != -1);

    scene_display_sys.collision_rotation_dirty = FALSE;
    scene_display_sys.color_overlay_sample_count = 0;
    scene_display_sys.color_overlay_blue_sum = 0;
    scene_display_sys.color_overlay_green_sum = 0;
    scene_display_sys.color_overlay_red_sum = 0;
    scene_display_sys.color_overlay_control = COLOR_OVERLAY_OFF;
}

void refresh_collision_row_rotations(void)
{
    CollisionRow *row;
    s32 index;

    if (scene_display_sys.collision_rotation_dirty) {
        row = scene_display_sys.collision_rows;
        index = COLLISION_ROW_COUNT - 1;
        do {
            matrix_rotate_quarter_turns((MATRIX *)&row->rotations[0],
                                        (MATRIX *)&row->rotations[1], QUARTER_TURN_1);
            matrix_rotate_quarter_turns((MATRIX *)&row->rotations[0],
                                        (MATRIX *)&row->rotations[2], QUARTER_TURN_2);
            matrix_rotate_quarter_turns((MATRIX *)&row->rotations[0],
                                        (MATRIX *)&row->rotations[3], QUARTER_TURN_3);
            index--;
            row++;
        } while (index != -1);
    }
}

void interpolate_collision_row_fields(KF_ENUM_PARAM(CollisionRowFields, s32) flags,
                                      const CollisionFilterPayload *payload,
                                      CollisionRow *row, s32 amount)
{
    if ((flags & COLLISION_ROW_MOTION) != COLLISION_ROW_NONE) {
        fixed_lerp_nine_halfwords_q12(row->motion.values, payload->motion.values,
                      row->motion.values, amount);
    }
    if ((flags & COLLISION_ROW_ROTATION) != COLLISION_ROW_NONE) {
        fixed_lerp_nine_halfwords_q12(row->rotations[0].m[0], payload->rotation.m[0],
                      row->rotations[0].m[0], amount);
    }
    if ((flags & COLLISION_ROW_FILTER_TYPES) != COLLISION_ROW_NONE) {
        row->filter.kinds.types[0] = fixed_lerp_q12(
            row->filter.kinds.types[0], payload->filter.kinds.types[0], amount);
        row->filter.kinds.types[1] = fixed_lerp_q12(
            row->filter.kinds.types[1], payload->filter.kinds.types[1], amount);
        row->filter.kinds.types[2] = fixed_lerp_q12(
            row->filter.kinds.types[2], payload->filter.kinds.types[2], amount);
    }
    if ((flags & COLLISION_ROW_FILTER_ANGLE) != COLLISION_ROW_NONE) {
        row->filter.angle = fixed_lerp_q12(row->filter.angle, payload->filter.angle, amount);
    }
}

void interpolate_collision_rows(KF_ENUM_PARAM(CollisionRowFields, s32) flags,
                                const CollisionFilterPayload *payload, s32 amount)
{
    CollisionRow *row = scene_display_sys.collision_rows;
    s32 index;

    for (index = 0; index < 62; index++, row++) {
        if (index != 38) {
            interpolate_collision_row_fields(flags, payload, row, amount);
        }
    }
    if ((flags & COLLISION_ROW_ROTATION) != COLLISION_ROW_NONE) {
        scene_display_sys.collision_rotation_dirty = TRUE;
    }
}

enum {
    /* A filter type byte of this value means no type is set. */
    COLLISION_FILTER_TYPE_NONE = 0xff
};

void interpolate_collision_filter_rows(u8 type0, u8 type1, u8 type2, s32 angle, u16 amount)
{
    CollisionFilterPayload payload;
    CollisionRowFields flags = COLLISION_ROW_NONE;

    if (type0 != COLLISION_FILTER_TYPE_NONE || type1 != type0 || type2 != type1) {
        payload.filter.kinds.types[0] = type0;
        payload.filter.kinds.types[1] = type1;
        payload.filter.kinds.types[2] = type2;
        flags |= COLLISION_ROW_FILTER_TYPES;
    }
    if (angle != -1) {
        payload.filter.angle = angle;
        flags |= COLLISION_ROW_FILTER_ANGLE;
    }
    interpolate_collision_rows(flags, &payload, (s16)amount);
}

void clear_map_cell_layer_masks(void)
{
    u32 *mask = (u32 *)scene_display_sys.render_grid.map_cell_layer_masks;
    s32 index = 143;

    do {
        *mask = 0;
        index--;
        mask++;
    } while (index != -1);
}

void rasterize_map_cell_layer_mask_line(const CollisionMaskPoint *start,
                                        const CollisionMaskPoint *end, MapLayerMask value)
{
    /* The rasterizer reads 16-bit origins and steps 16-bit grid coordinates. */
    u16 x = ((u32)start->x >> 12) + (u16)scene_display_sys.render_state.cell_origin_x;
    u16 z = ((u32)start->z >> 12) + (u16)scene_display_sys.render_state.cell_origin_z;
    s16 dx = (((u32)end->x >> 12) + (u16)scene_display_sys.render_state.cell_origin_x) - x;
    s16 dz = (((u32)end->z >> 12) + (u16)scene_display_sys.render_state.cell_origin_z) - z;
    s16 step_x;
    s16 step_z;
    s16 count;
    s16 error;

    if (dx < 0) {
        dx = -dx;
        step_x = -1;
    } else {
        step_x = 1;
    }
    step_z = 1;
    if (dz < 0) {
        dz = -dz;
        step_z = -1;
    }

    if (dx >= dz) {
        error = dx >> 1;
        count = dx;
        do {
            if (x < MAP_CELL_GRID_SIDE && z < MAP_CELL_GRID_SIDE) {
                scene_display_sys.render_grid.map_cell_layer_masks[z][x] = value;
            }
            error -= dz;
            if (error <= 0) {
                z += step_z;
                error += dx;
            }
            x += step_x;
            count--;
        } while (count >= 0);
    } else {
        error = dz >> 1;
        count = dz;
        do {
            if (x < MAP_CELL_GRID_SIDE && z < MAP_CELL_GRID_SIDE) {
                scene_display_sys.render_grid.map_cell_layer_masks[z][x] = value;
            }
            error -= dx;
            if (error <= 0) {
                x += step_x;
                error += dz;
            }
            z += step_z;
            count--;
        } while (count >= 0);
    }
}

s32 find_map_cell_layer_mask_run_boundary(const MapLayerMask *row, s32 index, s32 step,
                                          MapLayerMask value)
{
    KF_ENUM_STORAGE(MaskRunScan, s32) state = MASK_RUN_SEEK;

    for (;;) {
        MapLayerMask current;
        if ((u32)index >= MAP_CELL_GRID_SIDE) {
            return index;
        }
        current = row[index];
        switch (state) {
        case MASK_RUN_SEEK:
            if (current == value) {
                state = MASK_RUN_INSIDE;
            }
            break;
        case MASK_RUN_INSIDE:
            if (current != value) {
                return index;
            }
            break;
        }
        index += step;
    }
}

void fill_map_cell_layer_mask_interior(MapLayerMask value)
{
    MapLayerMask *row = &scene_display_sys.render_grid.map_cell_layer_masks[0][0];
    s32 row_index = MAP_CELL_GRID_SIDE - 1;

    do {
        s32 first = find_map_cell_layer_mask_run_boundary(row, 0, 1, value);
        s32 last = find_map_cell_layer_mask_run_boundary(row, MAP_CELL_GRID_SIDE - 1, -1, value);

        if (last >= first) {
            MapLayerMask *cell = row + first;
            s32 count = last - first;
            do {
                *cell = value;
                count--;
                cell++;
            } while (count != -1);
        }
        row_index--;
        row += MAP_CELL_GRID_SIDE;
    } while (row_index != -1);
}

void update_current_map_cell_layer_mask(s32 cursor_offset)
{
    MapOccupancyCell *cell;
    MapOccupancyLayer *first_layer;
    MapOccupancyLayer *second_layer;
    MapLayerMask *mask;
    MapLayerMask value;

    if ((u32)render_masks_scan_state.window_x >= MAP_CELL_GRID_SIDE ||
        (u32)render_masks_scan_state.window_z >= MAP_CELL_GRID_SIDE) {
        return;
    }
    mask = render_masks_scan_state.mask_cursor;
    if (*mask == MAP_LAYER_NONE) {
        return;
    }
    if ((u32)render_masks_scan_state.map_x < MAP_WORLD_GRID_SIDE &&
        (u32)render_masks_scan_state.map_z < MAP_WORLD_GRID_SIDE) {
        value = mask[cursor_offset];
        cell = &pl_ext_7540.map_cells[render_masks_scan_state.map_z]
            [render_masks_scan_state.map_x];
        first_layer = (MapOccupancyLayer *)((u8 *)cell +
                                            render_masks_scan_state.first_layer_byte_offset);
        if ((value & render_masks_scan_state.first_layer_mask) != MAP_LAYER_NONE) {
            goto check_first_layer;
        }
clear_first_layer:
        *render_masks_scan_state.mask_cursor &=
            ~render_masks_scan_state.first_layer_mask;
        goto check_second_layer;
check_first_layer:
        if (first_layer->object_index == MAP_CELL_NO_OBJECT_INDEX) {
            goto clear_first_layer;
        }
        if (!(first_layer->lighting_index & MAP_CELL_LAYER_REVEALS_OTHER_LAYER)) {
            goto check_second_layer;
        }
set_second_layer:
        *render_masks_scan_state.mask_cursor |=
            render_masks_scan_state.second_layer_mask;
        return;
check_second_layer:
        second_layer = (MapOccupancyLayer *)((u8 *)cell +
                                             render_masks_scan_state.second_layer_byte_offset);
        if (second_layer->object_index != MAP_CELL_NO_OBJECT_INDEX &&
            (value & render_masks_scan_state.second_layer_mask) != MAP_LAYER_NONE) {
            goto set_second_layer;
        }
        return;
    }
    *render_masks_scan_state.mask_cursor = MAP_LAYER_NONE;
}

void sweep_map_cell_layer_mask_line(s32 first_offset, s32 second_offset, s32 map_step,
                                    s8 window_step, s32 mask_stride, s32 count)
{
    s32 window_x = render_masks_scan_state.window_x;
    s32 window_z = render_masks_scan_state.window_z;
    s32 map_x = render_masks_scan_state.map_x;
    s32 map_z = render_masks_scan_state.map_z;
    MapLayerMask *cursor = render_masks_scan_state.mask_cursor;

    count--;
    while (count != -1) {
        if ((u32)window_x < MAP_CELL_GRID_SIDE && (u32)window_z < MAP_CELL_GRID_SIDE &&
            *cursor != MAP_LAYER_NONE) {
            if ((u32)map_x < MAP_WORLD_GRID_SIDE && (u32)map_z < MAP_WORLD_GRID_SIDE) {
                MapLayerMask first = cursor[first_offset];
                MapLayerMask second = cursor[second_offset];
                MapOccupancyCell *cell;
                MapOccupancyLayer *first_layer;

                if ((first & render_masks_scan_state.first_layer_mask) != MAP_LAYER_NONE) {
                    goto check_first_layer;
                }
                if ((second & render_masks_scan_state.first_layer_mask) != MAP_LAYER_NONE) {
                    goto check_first_layer;
                }
                cell = &pl_ext_7540.map_cells[map_z][map_x];
clear_first_layer:
                *cursor &= ~render_masks_scan_state.first_layer_mask;
                goto check_second_layer;
check_first_layer:
                cell = &pl_ext_7540.map_cells[map_z][map_x];
                first_layer = (MapOccupancyLayer *)((u8 *)cell +
                                                    render_masks_scan_state.first_layer_byte_offset);
                if (first_layer->object_index == MAP_CELL_NO_OBJECT_INDEX) {
                    goto clear_first_layer;
                }
                if (!(first_layer->lighting_index & MAP_CELL_LAYER_REVEALS_OTHER_LAYER)) {
                    goto check_second_layer;
                }
set_second_layer:
                *cursor |= render_masks_scan_state.second_layer_mask;
                goto advance_iteration;
check_second_layer:
                if (((MapOccupancyLayer *)((u8 *)cell +
                                           render_masks_scan_state.second_layer_byte_offset))->object_index != MAP_CELL_NO_OBJECT_INDEX) {
                    if ((first & render_masks_scan_state.second_layer_mask) != MAP_LAYER_NONE ||
                        (second & render_masks_scan_state.second_layer_mask) != MAP_LAYER_NONE) {
                        goto set_second_layer;
                    }
                }
            } else {
                *cursor = MAP_LAYER_NONE;
            }
        }
advance_iteration:
        cursor += mask_stride;
        window_x += map_step;
        window_z += window_step;
        map_x += map_step;
        map_z += window_step;
        count--;
    }

    render_masks_scan_state.window_x = window_x;
    render_masks_scan_state.window_z = window_z;
    render_masks_scan_state.map_x = map_x;
    render_masks_scan_state.map_z = map_z;
    render_masks_scan_state.mask_cursor = cursor;
}

/* Moves the mask scan one cell, updating both map and window coordinates. */
#define MASK_SCAN_STEP(dx, dz) ( \
            render_masks_scan_state.map_x += (dx), \
            render_masks_scan_state.map_z += (dz), \
            render_masks_scan_state.window_x += (dx), \
            render_masks_scan_state.window_z += (dz), \
            render_masks_scan_state.mask_cursor += (dz) * MAP_CELL_GRID_SIDE + (dx))

void build_camera_map_cell_layer_masks(void)
{
    s16 shape[7];
    CollisionMaskPoint corners[4];
    MapMaskShapePair *pair;
    s16 *shape_cursor;
    s32 pitch_weight;
    s32 sine;
    s32 cosine;
    s32 center_x;
    s32 center_z;
    s32 x;
    s32 z;
    s32 shape_index;
    s32 index;
    u8 *first_lighting;
    MapLayerMask *mask;
    s32 lighting_offset;

    pitch_weight = FIXED12_ONE - rcos(scene_display_sys.render_state.view_rotation.vx);
    pair = map_mask_pitch_shape_pairs;
    shape_cursor = shape;
    shape_index = 6;
    do {
        *shape_cursor = (((pair->far - pair->near) * pitch_weight) >> 12) + pair->near;
        pair++;
        shape_cursor++;
    } while (--shape_index != -1);

    sine = rsin(scene_display_sys.render_state.view_rotation.vy);
    cosine = rcos(scene_display_sys.render_state.view_rotation.vy);
    clear_map_cell_layer_masks();

    render_masks_scan_state.map_x = scene_display_sys.render_state.view_cell_x;
    render_masks_scan_state.map_z = scene_display_sys.render_state.view_cell_z;
    x = (u8)(((sine * shape[0]) >> 20) + 12);
    scene_display_sys.render_state.cell_origin_x = x - render_masks_scan_state.map_x;
    scene_display_sys.render_grid.map_scan_start_x =
        -scene_display_sys.render_state.cell_origin_x;
    render_masks_scan_state.window_x = x;
    center_x = (s32)((u32)scene_display_sys.render_state.view_position.vx
                     << 1);
    z = (u8)((((-cosine) * shape[0]) >> 20) + 12);
    scene_display_sys.render_state.cell_origin_z = z - render_masks_scan_state.map_z;
    scene_display_sys.render_grid.map_scan_start_z =
        -scene_display_sys.render_state.cell_origin_z;
    render_masks_scan_state.window_z = z;
    mask = &scene_display_sys.render_grid.map_cell_layer_masks[z][x];
    render_masks_scan_state.mask_cursor = mask;

    center_z = (s32)((u32)scene_display_sys.render_state.view_position.vz
                     << 1);
    collision_sample_map_cell_layer(scene_display_sys.render_state.view_position.vx, scene_display_sys.render_state.view_position.vy,
                  scene_display_sys.render_state.view_position.vz);
    render_masks_scan_state.first_layer_byte_offset = COLLISION_CACHE_LAYER;
    render_masks_scan_state.second_layer_byte_offset =
        sizeof(MapOccupancyLayer) - render_masks_scan_state.first_layer_byte_offset;
    if (render_masks_scan_state.first_layer_byte_offset == 0) {
        render_masks_scan_state.first_layer_mask = MAP_LAYER_FIRST;
        render_masks_scan_state.second_layer_mask = MAP_LAYER_SECOND;
    } else {
        render_masks_scan_state.first_layer_mask = MAP_LAYER_SECOND;
        render_masks_scan_state.second_layer_mask = MAP_LAYER_FIRST;
    }
    corners[0].x = ((shape[1] * cosine - shape[3] * sine) >> 8) + center_x;
    corners[0].z = ((shape[1] * sine + shape[3] * cosine) >> 8) + center_z;
    corners[1].x = ((shape[2] * cosine - shape[3] * sine) >> 8) + center_x;
    corners[1].z = ((shape[2] * sine + shape[3] * cosine) >> 8) + center_z;
    corners[2].x = ((shape[4] * cosine - shape[6] * sine) >> 8) + center_x;
    corners[2].z = ((shape[4] * sine + shape[6] * cosine) >> 8) + center_z;
    corners[3].x = ((shape[5] * cosine - shape[6] * sine) >> 8) + center_x;
    corners[3].z = ((shape[5] * sine + shape[6] * cosine) >> 8) + center_z;

    rasterize_map_cell_layer_mask_line(&corners[0], &corners[1],
                  render_masks_scan_state.first_layer_mask | MAP_LAYER_IN_VIEW);
    rasterize_map_cell_layer_mask_line(&corners[1], &corners[3],
                  render_masks_scan_state.first_layer_mask | MAP_LAYER_IN_VIEW);
    rasterize_map_cell_layer_mask_line(&corners[3], &corners[2],
                  render_masks_scan_state.first_layer_mask | MAP_LAYER_IN_VIEW);
    rasterize_map_cell_layer_mask_line(&corners[2], &corners[0],
                  render_masks_scan_state.first_layer_mask | MAP_LAYER_IN_VIEW);
    fill_map_cell_layer_mask_interior(render_masks_scan_state.first_layer_mask | MAP_LAYER_IN_VIEW);

    lighting_offset = render_masks_scan_state.map_z * sizeof(pl_ext_7540.map_cells[0]) +
        render_masks_scan_state.map_x * sizeof(pl_ext_7540.map_cells[0][0]) +
        render_masks_scan_state.first_layer_byte_offset;
    /* The scan stores a byte offset (0 or 5) into the two-layer cell. */
    first_lighting = &((MapOccupancyLayer *)
                       ((u8 *)pl_ext_7540.map_cells + lighting_offset))->lighting_index;
    if (*first_lighting & MAP_CELL_LAYER_REVEALS_OTHER_LAYER) {
        *render_masks_scan_state.mask_cursor = MAP_LAYER_BOTH;
    } else {
        *render_masks_scan_state.mask_cursor = render_masks_scan_state.first_layer_mask;
    }

    for (index = 0; index < 14; index++) {
        render_masks_scan_state.map_z++;
        render_masks_scan_state.window_z++;
        render_masks_scan_state.mask_cursor += MAP_CELL_GRID_SIDE;
        update_current_map_cell_layer_mask(-24);
        MASK_SCAN_STEP(-1, 0);
        sweep_map_cell_layer_mask_line(-24, -23, -1, 0, -1, index);
        update_current_map_cell_layer_mask(-23);
        MASK_SCAN_STEP(0, -1);
        sweep_map_cell_layer_mask_line(1, -23, 0, -1, -24, index);
        update_current_map_cell_layer_mask(1);
        MASK_SCAN_STEP(0, -1);
        sweep_map_cell_layer_mask_line(1, 25, 0, -1, -24, index);
        update_current_map_cell_layer_mask(25);
        MASK_SCAN_STEP(1, 0);
        sweep_map_cell_layer_mask_line(24, 25, 1, 0, 1, index);
        update_current_map_cell_layer_mask(24);
        MASK_SCAN_STEP(1, 0);
        sweep_map_cell_layer_mask_line(24, 23, 1, 0, 1, index);
        update_current_map_cell_layer_mask(23);
        MASK_SCAN_STEP(0, 1);
        sweep_map_cell_layer_mask_line(-1, 23, 0, 1, 24, index);
        update_current_map_cell_layer_mask(-1);
        MASK_SCAN_STEP(0, 1);
        sweep_map_cell_layer_mask_line(-1, -25, 0, 1, 24, index);
        update_current_map_cell_layer_mask(-25);
        MASK_SCAN_STEP(-1, 0);
        sweep_map_cell_layer_mask_line(-24, -25, -1, 0, -1, index);
    }

    mask[-25] |= MAP_LAYER_NEAR_CLIPPED;
    mask[-24] |= MAP_LAYER_NEAR_CLIPPED | MAP_LAYER_NEAR_PREPARE;
    mask[-23] |= MAP_LAYER_NEAR_CLIPPED;
    mask[-1] |= MAP_LAYER_NEAR_CLIPPED | MAP_LAYER_NEAR_PREPARE;
    mask[0] |= MAP_LAYER_NEAR_CLIPPED | MAP_LAYER_NEAR_PREPARE;
    mask[1] |= MAP_LAYER_NEAR_CLIPPED | MAP_LAYER_NEAR_PREPARE;
    mask[23] |= MAP_LAYER_NEAR_CLIPPED;
    mask[24] |= MAP_LAYER_NEAR_CLIPPED | MAP_LAYER_NEAR_PREPARE;
    mask[25] |= MAP_LAYER_NEAR_CLIPPED;
}

RenderMaskScanState render_masks_scan_state;
