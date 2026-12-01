#include <kf/lib/math.h>
#include <kf/game/actor.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/quarter_turn.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <psyq/sdk.h>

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
