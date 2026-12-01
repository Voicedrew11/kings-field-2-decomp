#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/resources.h>
#include <kf/game/render_types.h>
#include <kf/lib/bool.h>
#include <kf/lib/enum.h>
#include <kf/lib/types.h>
#include <psyq/sdk.h>

KF_ENUM_PARAM(MapLayerMask, u32) map_cell_layer_mask(const VECTOR *position)
{
    s32 z = (position->vz >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_z;
    s32 x;

    if ((u32)z >= MAP_CELL_GRID_SIDE) {
        return MAP_LAYER_NONE;
    }
    x = (position->vx >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_x;
    if ((u32)x >= MAP_CELL_GRID_SIDE) {
        return MAP_LAYER_NONE;
    }
    return scene_display_sys.render_grid.map_cell_layer_masks[z][x];
}

KF_ENUM_PARAM(MapLayerMask, u32) map_cell_layer_mask_radius(
    const VECTOR *position, s32 radius)
{
    MapLayerMask mask = MAP_LAYER_NONE;
    s32 z = (position->vz >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_z - radius;
    s32 x0 = (position->vx >> MAP_CELL_POSITION_SHIFT) + scene_display_sys.render_state.cell_origin_x - radius;
    s32 x;
    s32 rows;
    s32 columns;

    radius *= 2;
    rows = radius;
    do {
        if (z >= 0 && (u32)z < MAP_CELL_GRID_SIDE) {
            x = x0;
            columns = radius;
            do {
                if (x >= 0 && (u32)x < MAP_CELL_GRID_SIDE) {
                    mask |= scene_display_sys.render_grid.map_cell_layer_masks[z][x];
                }
                x++;
                columns--;
            } while (columns != -1);
        }
        z++;
        rows--;
    } while (rows != -1);
    return mask;
}

b32 map_cell_visible(const VECTOR *position, s32 radius_x, s32 radius_z)
{
    s32 z = position->vz >> MAP_CELL_POSITION_SHIFT;
    s32 x;

    if (z - radius_z <= scene_display_sys.render_state.view_cell_z &&
        scene_display_sys.render_state.view_cell_z <= z + radius_z) {
        x = position->vx >> MAP_CELL_POSITION_SHIFT;
        if (x - radius_x <= scene_display_sys.render_state.view_cell_x &&
            scene_display_sys.render_state.view_cell_x <= x + radius_x) {
            return TRUE;
        }
    }
    return FALSE;
}
