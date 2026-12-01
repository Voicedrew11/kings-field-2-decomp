#include <kf/game/map_placed.h>
#include <psyq/pad.h>
#include <kf/lib/null.h>
#include <kf/game/animation.h>
#include <psyq/libc.h>
#include <psyq/sdk.h>
#include <kf/game/graphics.h>
#include <kf/game/player.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>
#include <kf/game/tmd_packets.h>
#include <kf/lib/math.h>
#include <kf/game/callback.h>
#include <kf/game/map_cell.h>
#include <kf/game/memory.h>
#include <kf/game/asset.h>
#include <kf/game/render_model.h>
#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <kf/game/menu.h>
#include <kf/game/notification_quad.h>
#include <kf/game/notify.h>

enum {
    MAP_CELL_PREPARED_LIMIT = 16,
    /* Map cell columns are carried as bytes. */
    MAP_CELL_COLUMN_MASK = 0xff
};

void render_map_cell_object(const MapCellShape *shape, SVECTOR *position,
                            MapLayerMask flags)
{
    MATRIX cell_matrix;
    long gte_flags;
    CollisionRow *lighting;
    u16 object_index;
    KF_ENUM_STORAGE(QuarterTurn, s32) orientation;

    orientation = KF_ENUM_DECODE(QuarterTurn,
                                 shape->quarter_turns & MAP_CELL_QUARTER_TURN_MASK);
    SetRotMatrix(&scene_display_sys.render_state.view_matrix);
    SetTransMatrix(&scene_display_sys.render_state.view_matrix);
    RotTrans(position, (VECTOR *)&cell_matrix.t, &gte_flags);
    matrix_rotate_quarter_turns(&scene_display_sys.render_state.view_matrix,
                                &cell_matrix, orientation);
    SetRotMatrix(&cell_matrix);
    SetTransMatrix(&cell_matrix);

    lighting = &scene_display_sys.collision_rows[
        shape->lighting_index & MAP_CELL_LIGHTING_MASK];
    SetLightMatrix((MATRIX *)&lighting->rotations[KF_ENUM_ENCODE(s32, orientation)]);
    SetColorMatrix((MATRIX *)&lighting->motion);
    fog_set_near(lighting->filter.angle);
    SetBackColor(lighting->filter.kinds.types[0],
                 lighting->filter.kinds.types[1],
                 lighting->filter.kinds.types[2]);

    object_index = shape->object_index;
    if (asset_status.transition_active == TRUE && asset_status.tmd_object_limit_active &&
        object_index >= scene_display_sys.tmd_state.current_asset->flags) {
        return;
    }
    tmd_select_object_vertices(object_index);
    if ((flags & MAP_LAYER_NEAR_CLIPPED) != MAP_LAYER_NONE) {
        if ((flags & MAP_LAYER_NEAR_PREPARE) != MAP_LAYER_NONE) {
            if (tmd_get_object(object_index)->primitive_count < MAP_CELL_PREPARED_LIMIT) {
                TmdPreparedAsset prepared_asset;

                tmd_prepare_subdivided_object(scene_display_sys.tmd_state.current_asset,
                              object_index, (u8 *)&prepared_asset);
                render_enqueue_tmd_with_clipping(object_index, 240, &prepared_asset);
                return;
            }
        }
        render_enqueue_tmd_with_clipping(object_index, 240, NULL);
    } else {
        render_enqueue_map(object_index);
    }
}

enum {
    MAP_GRID_EMPTY_OBJECT = 240,
    MAP_GRID_CELL_LENGTH = 1 << MAP_CELL_POSITION_SHIFT,
    MAP_GRID_CELL_MIDPOINT = 1024,
    MAP_GRID_ELEVATION_LENGTH = 1 << MAP_CELL_ELEVATION_SHIFT
};

void render_map_cell_layers(s32 x, s32 z, MapLayerMask flags)
{
    MapOccupancyCell *cell = &pl_ext_7540.map_cells[z][x];
    s32 object_index = cell->layer[0].object_index;
    SVECTOR position;

    if ((flags & MAP_LAYER_FIRST) != MAP_LAYER_NONE &&
        object_index < MAP_GRID_EMPTY_OBJECT) {
        position.vx = x * MAP_GRID_CELL_LENGTH -
            scene_display_sys.render_state.view_position.vx +
            MAP_GRID_CELL_MIDPOINT;
        position.vy = -cell->layer[0].elevation * MAP_GRID_ELEVATION_LENGTH -
            scene_display_sys.render_state.view_position.vy;
        position.vz = z * MAP_GRID_CELL_LENGTH -
            scene_display_sys.render_state.view_position.vz +
            MAP_GRID_CELL_MIDPOINT;
        render_map_cell_object(&cell->layer[0], &position, flags);

        object_index = cell->layer[1].object_index;
        if ((flags & MAP_LAYER_SECOND) != MAP_LAYER_NONE &&
            object_index < MAP_GRID_EMPTY_OBJECT) {
            position.vy = -cell->layer[1].elevation * MAP_GRID_ELEVATION_LENGTH -
                scene_display_sys.render_state.view_position.vy;
            render_map_cell_object(&cell->layer[1], &position, flags);
        }
    } else {
        object_index = cell->layer[1].object_index;
        if ((flags & MAP_LAYER_SECOND) != MAP_LAYER_NONE &&
            object_index < MAP_GRID_EMPTY_OBJECT) {
            position.vx = x * MAP_GRID_CELL_LENGTH -
                scene_display_sys.render_state.view_position.vx +
                MAP_GRID_CELL_MIDPOINT;
            position.vy = -cell->layer[1].elevation * MAP_GRID_ELEVATION_LENGTH -
                scene_display_sys.render_state.view_position.vy;
            position.vz = z * MAP_GRID_CELL_LENGTH -
                scene_display_sys.render_state.view_position.vz +
                MAP_GRID_CELL_MIDPOINT;
            render_map_cell_object(&cell->layer[1], &position, flags);
        }
    }
}

void render_map_cell_window(void)
{
    s32 row;
    s32 remaining_rows;
    MapLayerMask *mask;
    s32 start_x;
    RenderGridState *render = &scene_display_sys.render_grid;

    tmd_select(TMD_SLOT_MAP);
    mask = &render->map_cell_layer_masks[0][0];
    remaining_rows = MAP_CELL_GRID_SIDE;
    start_x = render->map_scan_start_x;
    row = render->map_scan_start_z;
    while (remaining_rows != 0) {
        if ((u32)row < MAP_WORLD_GRID_SIDE) {
            s32 x = start_x;
            s32 remaining_columns = MAP_CELL_GRID_SIDE;
            do {
                s32 column = x & MAP_CELL_COLUMN_MASK;
                x++;
                if ((u32)column < MAP_WORLD_GRID_SIDE && *mask != MAP_LAYER_NONE) {
                    render_map_cell_layers(column, row, *mask);
                }
                mask++;
                remaining_columns--;
            } while (remaining_columns != 0);
        } else {
            mask += MAP_CELL_GRID_SIDE;
        }
        remaining_rows--;
        row++;
    }
}

void render_active_model_rows(void)
{
    RenderModelRow *model_row;
    CollisionRow *lighting;
    TmdObject *object;
    MATRIX model;
    VECTOR scale;
    MATRIX light_matrix;

    model_row = render_model_rows;
    if (model_row->state == SPRITE_END) {
        return;
    }
    do {
        if (model_row->state == SPRITE_VISIBLE) {
            lighting = &scene_display_sys.collision_rows[KF_ENUM_ENCODE(u8, model_row->lighting_index)];
            model.t[0] = model_row->translation.vx;
            model.t[1] = model_row->translation.vy;
            model.t[2] = model_row->translation.vz;
            RotMatrix(&model_row->rotation, &model);
            fog_set_near(lighting->filter.angle);
            SetBackColor(lighting->filter.kinds.types[0],
                         lighting->filter.kinds.types[1],
                         lighting->filter.kinds.types[2]);
            SetColorMatrix((MATRIX *)&lighting->motion);
            MulMatrix0((MATRIX *)&lighting->rotations[0], &model, &light_matrix);
            SetLightMatrix(&light_matrix);
            copyVector(&scale, &model_row->scale);
            ScaleMatrix(&model, &scale);
            SetRotMatrix(&model);
            SetTransMatrix(&model);
            asset_registry_select(model_row->asset_id);
            object = tmd_get_object(0);
            if (animation_prepare_asset_vertices(&model_row->animation_state, model_row->asset_id,
                              KF_ENUM_DECODE(AnimationClip, model_row->animation_clip), model_row->animation_phase,
                              object->vertex_count)) {
                tmd_select_object_vertices(0);
            }
            tmd_transform_vertices(object->vertex_count);
            render_enqueue_textured_tmd(0, 0);
        }
        model_row++;
    } while (model_row->state != SPRITE_END);
}
