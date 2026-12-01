#ifndef GAME_RENDER_MODEL_H
#define GAME_RENDER_MODEL_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/pool.h>
#include <kf/game/render_types.h>
#include <psyq/sdk.h>

enum {
    RENDER_MODEL_ROW_COUNT = 15
};

/* Fourteen live initialized rows followed by a full-width 0xff sentinel. */
typedef struct RenderModelRow {
    SpriteState state;
    u8 animation_clip;
    LightingIndex lighting_index;
    u16 asset_id;
    u16 animation_phase;
    SVECTOR scale;
    SVECTOR translation;
    SVECTOR rotation;
    PoolRecord *animation_state;
} RenderModelRow;

typedef char render_model_row_size[sizeof(RenderModelRow) == 36 ? 1 : -1];
typedef char render_model_asset_id_offset[
        offsetof(RenderModelRow, asset_id) == 4 ? 1 : -1];
typedef char render_model_rotation_offset[
        offsetof(RenderModelRow, rotation) == 24 ? 1 : -1];
typedef char render_model_animation_state_offset[
        offsetof(RenderModelRow, animation_state) == 32 ? 1 : -1];

extern RenderModelRow render_model_rows[RENDER_MODEL_ROW_COUNT];
extern s32 render_model_yaw_smoothing_accumulator;
extern MATRIX render_world_identity_matrix;

struct EulerAngles;
void render_world_model(MapLayerMask layer, u16 asset_index, const VECTOR *position,
                        const struct EulerAngles *rotation, const SVECTOR *scale,
                        PoolRecord **cache, MATRIX *world_matrix, KF_ENUM_PARAM(AnimationClip, u16) clip,
                        u16 phase, LightingIndex lighting_override, s16 lighting_blend,
                        RenderQueueMode render_mode, s32 depth);
void render_animated_object(u16 asset_index, const struct EulerAngles *rotation,
                            PoolRecord **cache, KF_ENUM_PARAM(AnimationClip, u16) clip, u16 phase,
                            s32 blend_mode, s32 lighting_flags, s16 depth);

#endif
