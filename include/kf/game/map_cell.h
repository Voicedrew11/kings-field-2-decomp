#ifndef GAME_MAP_CELL_H
#define GAME_MAP_CELL_H

#include <kf/game/player.h>
#include <kf/game/render_types.h>

enum {

    MAP_CELL_QUARTER_TURN_MASK = 3,

    MAP_CELL_LIGHTING_MASK = 0x3f,
    MAP_CELL_POSITION_SHIFT = 11,
    MAP_CELL_SIZE = 1 << MAP_CELL_POSITION_SHIFT,
    MAP_CELL_LOCAL_MASK = MAP_CELL_SIZE - 1,
    MAP_CELL_ELEVATION_SHIFT = 7,
    MAP_CELL_NO_OBJECT_INDEX = 0xff,

    MAP_CELL_MARKER_CLEARED = 0xfe
};

enum {
    MAP_CELL_LAYER_FORCES_AXIS_HIT = 0x40,
    MAP_CELL_LAYER_REVEALS_OTHER_LAYER = 0x80
};

void render_map_cell_object(const MapCellShape *shape, SVECTOR *position,
                            MapLayerMask flags);
s32 collision_sample_map_layer_height(MapLayerMask layer, s32 x, s32 z, s32 radius, s32 height);
void map_cell_add_layer_occupancy(s32 x, s32 z, s32 radius, s32 amount);

#endif
