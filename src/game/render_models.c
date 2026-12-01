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
    /* A light filter kind byte of 0xff leaves the override unset. */
    LIGHTING_FILTER_UNSET = 0xff
};

void render_player_weapon(void)
{
    s32 cell_x;
    s32 cell_z;
    u8 *layer;
    CollisionRow *row;
    WeaponRecordGame *weapon;
    TmdObject *object;
    MATRIX model;

    if (cur_avatar_status.weapon_attack_phase == WEAPON_ATTACK_INACTIVE) {
        return;
    }

    cell_z = cur_avatar_status.camera_position.vz >> MAP_CELL_POSITION_SHIFT;
    cell_x = cur_avatar_status.camera_position.vx >> MAP_CELL_POSITION_SHIFT;
    layer = &pl_ext_7540.map_cells[0][0].layer[0].lighting_index;
    row = &scene_display_sys.collision_rows[
        layer[cell_x * sizeof(MapOccupancyCell) +
              cell_z * sizeof(pl_ext_7540.map_cells[0]) +
              cur_avatar_status.map_layer_index] & MAP_CELL_LIGHTING_MASK];
    SetColorMatrix((MATRIX *)&row->motion);
    SetLightMatrix((MATRIX *)&row->rotations[0]);
    fog_set_near(row->filter.angle);
    SetBackColor(row->filter.kinds.types[0], row->filter.kinds.types[1],
                 row->filter.kinds.types[2]);

    weapon = cur_avatar_status.equipped_weapon_record;
    model.t[0] = (s16)weapon->position_offset_x;
    model.t[1] = (s16)weapon->position_offset_y;
    model.t[2] = (s16)weapon->position_offset_z;
    RotMatrix((SVECTOR *)&weapon->rotation_offset_x, &model);
    SetRotMatrix(&model);
    SetTransMatrix(&model);
    asset_registry_select(PLAYER_WEAPON_ASSET_INDEX);
    object = tmd_get_object(0);
    if (animation_prepare_asset_vertices(&cur_avatar_status.weapon_animation_cache, PLAYER_WEAPON_ASSET_INDEX,
                      cur_avatar_status.weapon_attack_mode,
                      cur_avatar_status.weapon_attack_phase,
                      object->vertex_count) != 0) {
        tmd_project_vertices_with_fog(object->vertex_count);
        render_enqueue_textured_tmd(0, 100);
    }
}

void render_world_model(MapLayerMask map_layer, u16 asset_index, const VECTOR *position,
                        const struct EulerAngles *rotation, const SVECTOR *scale,
                        PoolRecord **cache, MATRIX *world_matrix, KF_ENUM_PARAM(AnimationClip, u16) clip,
                        u16 phase, LightingIndex lighting_override, s16 lighting_blend,
                        RenderQueueMode render_mode, s32 depth)
{
    /* Retail reads vy after a null world_matrix path without initializing it. */
    SVECTOR relative;
    VECTOR scale_vector;
    MATRIX model;
    MATRIX light_matrix;
    MATRIX color_matrix;
    long gte_flags;
    CollisionRow *lighting;
    CollisionRow *override;
    TmdObject *object;
    u16 object_index;
    s32 red;
    s32 green;
    s32 blue;

    SetRotMatrix(&scene_display_sys.render_state.view_matrix);
    SetTransMatrix(&scene_display_sys.render_state.view_matrix);
    if (world_matrix != NULL) {
        MapOccupancyCell *cell;
        MapOccupancyCell *row;
        MapOccupancyLayer *lighting_layer;

        relative.vx = position->vx - scene_display_sys.render_state.view_position.vx;
        relative.vy = position->vy - scene_display_sys.render_state.view_position.vy;
        relative.vz = position->vz - scene_display_sys.render_state.view_position.vz;
        RotTrans(&relative, (VECTOR *)&model.t, &gte_flags);
        row = pl_ext_7540.map_cells[position->vz >> 11];
        cell = &row[position->vx >> 11];
        if (map_layer != MAP_LAYER_FIRST) {
            lighting_layer = &cell->layer[1];
        } else {
            lighting_layer = &cell->layer[0];
        }
        lighting = &scene_display_sys.collision_rows[
            lighting_layer->lighting_index & MAP_CELL_LIGHTING_MASK];
    } else {
        model.t[0] = position->vx;
        model.t[1] = position->vy;
        model.t[2] = position->vz;
        {
            u16 layer_offset = cur_avatar_status.map_layer_index;
            u8 lighting_index = *(
                &pl_ext_7540.map_cells[
                    scene_display_sys.render_state.view_position.vz >> MAP_CELL_POSITION_SHIFT][
                    scene_display_sys.render_state.view_position.vx >> MAP_CELL_POSITION_SHIFT]
                .layer[0].lighting_index + layer_offset);
            lighting = &scene_display_sys.collision_rows[lighting_index & MAP_CELL_LIGHTING_MASK];
        }
    }

    if (render_mode == RENDER_QUEUE_TEXTURED_UNBIASED) {
        render_mode = RENDER_QUEUE_TEXTURED;
    } else if (relative.vy <= 0) {
        depth += 240;
    }

    matrix_set_rotation_yxz(rotation, &model);
    if (scale != NULL) {
        scale_vector.vx = scale->vx;
        scale_vector.vy = scale->vy;
        scale_vector.vz = scale->vz;
        ScaleMatrix(&model, &scale_vector);
    }

    if (lighting_override != LIGHTING_NONE) {
        override = &scene_display_sys.collision_rows[KF_ENUM_ENCODE(u8, lighting_override)];
        if (override->motion.values[0] != -1) {
            fixed_lerp_nine_halfwords_q12(lighting->motion.values, override->motion.values,
                          color_matrix.m[0], lighting_blend);
            SetColorMatrix(&color_matrix);
        } else {
            SetColorMatrix((MATRIX *)&lighting->motion);
        }
        if (override->rotations[0].m[0][0] != -1) {
            MulMatrix0((MATRIX *)&override->rotations[0], &model, &light_matrix);
        } else {
            MulMatrix0((MATRIX *)&lighting->rotations[0], &model, &light_matrix);
        }
        if (override->filter.angle != -1) {
            fog_set_near(fixed_lerp_q12(lighting->filter.angle,
                                       override->filter.angle,
                                       lighting_blend));
        } else {
            fog_set_near(lighting->filter.angle);
        }
        if (override->filter.kinds.types[0] != LIGHTING_FILTER_UNSET) {
            red = fixed_lerp_q12(lighting->filter.kinds.types[0],
                                override->filter.kinds.types[0], lighting_blend);
            green = fixed_lerp_q12(lighting->filter.kinds.types[1],
                                  override->filter.kinds.types[1], lighting_blend);
            blue = fixed_lerp_q12(lighting->filter.kinds.types[2],
                                 override->filter.kinds.types[2], lighting_blend);
            SetBackColor(red, green, blue);
        } else {
            SetBackColor(lighting->filter.kinds.types[0],
                         lighting->filter.kinds.types[1],
                         lighting->filter.kinds.types[2]);
        }
    } else {
        SetColorMatrix((MATRIX *)&lighting->motion);
        fog_set_near(lighting->filter.angle);
        SetBackColor(lighting->filter.kinds.types[0],
                     lighting->filter.kinds.types[1],
                     lighting->filter.kinds.types[2]);
        MulMatrix0((MATRIX *)&lighting->rotations[0], &model, &light_matrix);
    }
    SetLightMatrix(&light_matrix);
    if (world_matrix != NULL) {
        MulMatrix2(world_matrix, &model);
    }
    SetRotMatrix(&model);
    SetTransMatrix(&model);

    asset_registry_select(asset_index);
    if (clip < ANIMATION_CLIP_STATIC_OBJECT_FIRST) {
        object_index = 0;
        object = tmd_get_object(0);
        if (animation_prepare_asset_vertices(cache, asset_index, clip, phase,
                          object->vertex_count) == 0) {
            tmd_select_object_vertices(0);
        }
    } else {
        object_index = KF_ENUM_ENCODE(u16, clip) & ASSET_OBJECT_INDEX_MASK;
        tmd_select_object_vertices(object_index);
        object = tmd_get_object(object_index);
    }
    if (world_matrix != NULL) {
        tmd_project_vertices_with_fog(object->vertex_count);
    } else {
        tmd_transform_vertices_depth(object->vertex_count, depth);
    }
    if (render_mode == RENDER_QUEUE_TEXTURED) {
        render_enqueue_textured_tmd(object_index, depth);
    } else if (render_mode == RENDER_QUEUE_CLIPPED) {
        render_enqueue_tmd_with_clipping(object_index, depth, NULL);
    } else {
        render_enqueue_blended_tmd(object_index, depth, render_mode);
    }
}

void render_animated_object(u16 asset_index, const struct EulerAngles *rotation,
                            PoolRecord **cache, KF_ENUM_PARAM(AnimationClip, u16) clip, u16 phase,
                            s32 blend_mode, s32 lighting_flags, s16 depth)
{
    MATRIX model;
    CollisionRotation reversed_light;
    CollisionRow *lighting;
    TmdObject *object;

    model.t[2] = 0;
    model.t[1] = 0;
    model.t[0] = 0;
    matrix_set_rotation_yxz(rotation, &model);
    MulMatrix2(&scene_display_sys.render_state.view_matrix, &model);
    SetRotMatrix(&model);
    SetTransMatrix(&model);

    lighting = &scene_display_sys.collision_rows[lighting_flags & LIGHTING_FLAGS_INDEX_MASK];
    SetColorMatrix((MATRIX *)&lighting->motion);
    SetBackColor(lighting->filter.kinds.types[0],
                 lighting->filter.kinds.types[1],
                 lighting->filter.kinds.types[2]);
    if (lighting_flags & LIGHTING_FLAG_REVERSED_LIGHT) {
        reversed_light.m[0][0] = -lighting->rotations[0].m[0][0];
        reversed_light.m[0][1] = -lighting->rotations[0].m[0][1];
        reversed_light.m[0][2] = -lighting->rotations[0].m[0][2];
        reversed_light.m[1][0] = -lighting->rotations[0].m[1][0];
        reversed_light.m[1][1] = -lighting->rotations[0].m[1][1];
        reversed_light.m[1][2] = -lighting->rotations[0].m[1][2];
        reversed_light.m[2][0] = -lighting->rotations[0].m[2][0];
        reversed_light.m[2][1] = -lighting->rotations[0].m[2][1];
        reversed_light.m[2][2] = -lighting->rotations[0].m[2][2];
        SetLightMatrix((MATRIX *)&reversed_light);
    } else {
        SetLightMatrix((MATRIX *)&lighting->rotations[0]);
    }

    asset_registry_select(asset_index);
    object = tmd_get_object(0);
    if (animation_prepare_asset_vertices(cache, asset_index, clip, phase,
                      object->vertex_count) == 0) {
        tmd_select_object_vertices(0);
        object = tmd_get_object(0);
        tmd_project_vertices(object->vertex_count);
        render_enqueue_tmd_fixed_depth(0, blend_mode, depth);
    } else {
        tmd_project_vertices(object->vertex_count);
        render_enqueue_tmd_fixed_depth(0, blend_mode, depth);
    }
}
