#ifndef GAME_MAP_CELL_H
#define GAME_MAP_CELL_H

#include <kf/game/player.h>
#include <kf/game/render_types.h>

enum {
    /* Low bits of MapOccupancyLayer.quarter_turns: the cell's QuarterTurn. */
    MAP_CELL_QUARTER_TURN_MASK = 3,
    /* Low bits of MapOccupancyLayer.lighting_index: the lighting row. */
    MAP_CELL_LIGHTING_MASK = 0x3f,
    MAP_CELL_POSITION_SHIFT = 11,
    MAP_CELL_SIZE = 1 << MAP_CELL_POSITION_SHIFT,
    MAP_CELL_LOCAL_MASK = MAP_CELL_SIZE - 1,
    MAP_CELL_ELEVATION_SHIFT = 7,
    MAP_CELL_NO_OBJECT_INDEX = 0xff,
    /* An object index of 0xf0 or more draws nothing; 0xfe is a cleared marker. */
    MAP_CELL_MARKER_CLEARED = 0xfe
};

/* High bits of MapOccupancyLayer.lighting_index. With both shape-query bits
 * set, layer flag 0x40 forces an axis hit and a cache result of -100000.
 * Flag 0x80 reveals the other layer to the camera mask when this layer's map
 * object is present. Pattern copies move each bit separately. */
enum {
    MAP_CELL_LAYER_FORCES_AXIS_HIT = 0x40,
    MAP_CELL_LAYER_REVEALS_OTHER_LAYER = 0x80
};

void render_map_cell_object(const MapCellShape *shape, SVECTOR *position,
                            MapLayerMask flags);
s32 collision_sample_map_layer_height(MapLayerMask layer, s32 x, s32 z, s32 radius, s32 height);
void map_cell_add_layer_occupancy(s32 x, s32 z, s32 radius, s32 amount);

#endif
