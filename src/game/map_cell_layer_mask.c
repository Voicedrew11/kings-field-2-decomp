#include <kf/lib/math.h>
#include <kf/game/actor.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/quarter_turn.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <psyq/sdk.h>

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
