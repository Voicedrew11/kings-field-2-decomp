#ifndef GAME_MAP_CELL_PATTERN_H
#define GAME_MAP_CELL_PATTERN_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/render_types.h>

typedef struct MapCellPatternVariant {
    u8 first_collision_shape_id;
    u8 second_collision_shape_id;
    u8 first_object_index;
    u8 second_object_index;
} MapCellPatternVariant;

typedef struct MapCellPattern {
    MapCellPatternVariant variant[2];
    s8 offset_x;
    s8 offset_z;
} MapCellPattern;

typedef char map_cell_pattern_size[sizeof(MapCellPattern) == 10 ? 1 : -1];
typedef char map_cell_pattern_offset[
    offsetof(MapCellPattern, offset_x) == 8 ? 1 : -1];

enum {
    MAP_OBJECT_PATTERN_GROUPS = 9,
    MAP_OBJECT_PATTERN_ROWS = 3
};

/* map_cell_copy_rotated_fields copies these occupancy-layer components. */
enum {
    MAP_CELL_COPY_OBJECT_INDEX = 0x01,
    MAP_CELL_COPY_ELEVATION = 0x02,
    MAP_CELL_COPY_ROTATED_ORIENTATION = 0x04,
    MAP_CELL_COPY_COLLISION_SHAPE = 0x08,
    MAP_CELL_COPY_LIGHTING_INDEX = 0x10,
    MAP_CELL_COPY_LIGHTING_BIT_40 = 0x20,
    MAP_CELL_COPY_LIGHTING_BIT_80 = 0x40,
    /* Door, hinge and cell-copy objects move whole cell contents. */
    MAP_CELL_COPY_OBJECT_FIELDS = MAP_CELL_COPY_OBJECT_INDEX |
                                     MAP_CELL_COPY_ROTATED_ORIENTATION |
                                     MAP_CELL_COPY_COLLISION_SHAPE |
                                     MAP_CELL_COPY_LIGHTING_BIT_40,
    /* map_cell_copy_rotated_fields ignores a copy of this width. */
    MAP_CELL_COPY_DISABLED_WIDTH = 0xff
};

/* map_cell_apply_rotated_pattern layer_flag: keep the lighting byte's flag
 * bits, or replace them (clear, or reveal the other layer). */
enum {
    PATTERN_LIGHTING_UNCHANGED = 0xff,
    PATTERN_LIGHTING_CLEAR_FLAGS = 0,
    PATTERN_LIGHTING_REVEAL_OTHER_LAYER = 0x80
};

extern MapCellPattern map_object_cell_patterns
    [MAP_OBJECT_PATTERN_GROUPS][MAP_OBJECT_PATTERN_ROWS];

void map_cell_apply_rotated_pattern(MapLayerMask mode, s32 world_x, s32 world_z, s32 angle,
                   const MapCellPattern *patterns, s32 variant_index,
                   s32 layer_flag);
void map_cell_copy_rotated_fields(MapLayerMask layer_select, s32 source_x, s32 source_z,
                   s32 destination_x, s32 destination_z, s32 width,
                   s32 height, s32 rotation, u32 field_mask);

#endif
