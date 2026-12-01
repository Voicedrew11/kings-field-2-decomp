#ifndef GAME_RENDER_MASK_H
#define GAME_RENDER_MASK_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/render_types.h>

/* The observed span is written by build_camera_map_cell_layer_masks while it scans a 24-by-24
 * window over the two-layer map occupancy grid. */
typedef struct RenderMaskScanState {
    s32 first_layer_byte_offset;
    s32 second_layer_byte_offset;
    MapLayerMask first_layer_mask;
    MapLayerMask second_layer_mask;
    s32 map_x;
    s32 map_z;
    s32 window_x;
    s32 window_z;
    MapLayerMask *mask_cursor;
} RenderMaskScanState;

typedef char render_mask_scan_state_size[
        sizeof(RenderMaskScanState) == 0x20 ? 1 : -1];
typedef char render_mask_scan_map_x_offset[
        offsetof(RenderMaskScanState, map_x) == 0x0c ? 1 : -1];
typedef char render_mask_scan_cursor_offset[
        offsetof(RenderMaskScanState, mask_cursor) == 0x1c ? 1 : -1];

/* find_map_cell_layer_mask_run_boundary scans for the first cell holding the value, then for the first cell past that run. */
KF_ENUM_BEGIN(MaskRunScan, s32)
MASK_RUN_SEEK = 0,
MASK_RUN_INSIDE = 1
    KF_ENUM_END(MaskRunScan)

    typedef struct CollisionMaskPoint {
    s32 x;
    s32 z;
} CollisionMaskPoint;

typedef struct MapMaskShapePair {
    s16 near;
    s16 far;
} MapMaskShapePair;

typedef char map_mask_shape_pair_size[sizeof(MapMaskShapePair) == 4 ? 1 : -1];

extern RenderMaskScanState render_masks_scan_state;
extern MapMaskShapePair map_mask_pitch_shape_pairs[7];

void clear_map_cell_layer_masks(void);
void rasterize_map_cell_layer_mask_line(const CollisionMaskPoint *start,
                                        const CollisionMaskPoint *end, MapLayerMask value);
void fill_map_cell_layer_mask_interior(MapLayerMask value);
void update_current_map_cell_layer_mask(s32 cursor_offset);
void sweep_map_cell_layer_mask_line(s32 first_offset, s32 second_offset, s32 map_step,
                                    s8 window_step, s32 mask_stride, s32 count);

#endif
