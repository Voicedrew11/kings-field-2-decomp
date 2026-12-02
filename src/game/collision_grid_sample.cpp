#include <kf/game/collision_cache.h>
#include <kf/game/map_cell.h>

enum {
    COLLISION_DEFAULT_SHAPE_ID = 0x3f
};

MapOccupancyCell collision_default_cell = {
    { {
          MAP_CELL_NO_OBJECT_INDEX, 0, 0, COLLISION_DEFAULT_SHAPE_ID, 0
      },
      {
          MAP_CELL_NO_OBJECT_INDEX, 0, 0, COLLISION_DEFAULT_SHAPE_ID, 0
      } }
};

s32 collision_sample_map_cell_layer(s32 x, s32 y, s32 z)
{
    MapOccupancyCell *cell;
    s32 elevation;

    if ((u32)x < MAP_WORLD_GRID_SIDE << MAP_CELL_POSITION_SHIFT &&
        (u32)z < MAP_WORLD_GRID_SIDE << MAP_CELL_POSITION_SHIFT) {
        u16 height;

        cell = &pl_ext_7540.map_cells[
            z >> MAP_CELL_POSITION_SHIFT][x >> MAP_CELL_POSITION_SHIFT];
        height = (u16)-(y >> MAP_CELL_ELEVATION_SHIFT);
        if (cell->layer[0].elevation > cell->layer[1].elevation) {
            if (height >= cell->layer[0].elevation || cell->layer[1].elevation == 0) {
first_layer:
                COLLISION_CACHE_LAYER = 0;
                elevation = -(s32)cell->layer[0].elevation;
            } else {
second_layer:
                COLLISION_CACHE_LAYER = sizeof(MapOccupancyLayer);
                elevation = -(s32)cell->layer[1].elevation;
            }
            COLLISION_CACHE_HEIGHT = elevation * (1 << MAP_CELL_ELEVATION_SHIFT);
        } else if (height < cell->layer[1].elevation && cell->layer[0].elevation != 0) {
            goto first_layer;
        } else {
            goto second_layer;
        }
    } else {
        cell = &collision_default_cell;
        COLLISION_CACHE_LAYER = 0;
        COLLISION_CACHE_HEIGHT = 0;
    }

    COLLISION_CACHE_CELL = cell;
    return COLLISION_CACHE_HEIGHT;
}
