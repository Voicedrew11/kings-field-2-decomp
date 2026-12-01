#include <kf/lib/math.h>
#include <kf/game/actor.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/quarter_turn.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <psyq/sdk.h>

void reset_collision_rows_and_overlay(void)
{
    CollisionDefaultRow *defaults = collision_default_rows;
    CollisionRow *row = scene_display_sys.collision_rows;
    s32 index = COLLISION_ROW_COUNT - 1;

    do {
        row->motion = defaults->motion;
        row->rotations[0] = defaults->rotation;
        row->filter.kinds = defaults->filter.kinds;
        row->filter.angle = defaults->filter.angle;
        defaults++;
        row++;
        index--;
    } while (index != -1);

    scene_display_sys.collision_rotation_dirty = FALSE;
    scene_display_sys.color_overlay_sample_count = 0;
    scene_display_sys.color_overlay_blue_sum = 0;
    scene_display_sys.color_overlay_green_sum = 0;
    scene_display_sys.color_overlay_red_sum = 0;
    scene_display_sys.color_overlay_control = COLOR_OVERLAY_OFF;
}

void refresh_collision_row_rotations(void)
{
    CollisionRow *row;
    s32 index;

    if (scene_display_sys.collision_rotation_dirty) {
        row = scene_display_sys.collision_rows;
        index = COLLISION_ROW_COUNT - 1;
        do {
            matrix_rotate_quarter_turns((MATRIX *)&row->rotations[0],
                                        (MATRIX *)&row->rotations[1], QUARTER_TURN_1);
            matrix_rotate_quarter_turns((MATRIX *)&row->rotations[0],
                                        (MATRIX *)&row->rotations[2], QUARTER_TURN_2);
            matrix_rotate_quarter_turns((MATRIX *)&row->rotations[0],
                                        (MATRIX *)&row->rotations[3], QUARTER_TURN_3);
            index--;
            row++;
        } while (index != -1);
    }
}

void interpolate_collision_row_fields(KF_ENUM_PARAM(CollisionRowFields, s32) flags,
                                      const CollisionFilterPayload *payload,
                                      CollisionRow *row, s32 amount)
{
    if ((flags & COLLISION_ROW_MOTION) != COLLISION_ROW_NONE) {
        fixed_lerp_nine_halfwords_q12(row->motion.values, payload->motion.values,
                      row->motion.values, amount);
    }
    if ((flags & COLLISION_ROW_ROTATION) != COLLISION_ROW_NONE) {
        fixed_lerp_nine_halfwords_q12(row->rotations[0].m[0], payload->rotation.m[0],
                      row->rotations[0].m[0], amount);
    }
    if ((flags & COLLISION_ROW_FILTER_TYPES) != COLLISION_ROW_NONE) {
        row->filter.kinds.types[0] = fixed_lerp_q12(
            row->filter.kinds.types[0], payload->filter.kinds.types[0], amount);
        row->filter.kinds.types[1] = fixed_lerp_q12(
            row->filter.kinds.types[1], payload->filter.kinds.types[1], amount);
        row->filter.kinds.types[2] = fixed_lerp_q12(
            row->filter.kinds.types[2], payload->filter.kinds.types[2], amount);
    }
    if ((flags & COLLISION_ROW_FILTER_ANGLE) != COLLISION_ROW_NONE) {
        row->filter.angle = fixed_lerp_q12(row->filter.angle, payload->filter.angle, amount);
    }
}

void interpolate_collision_rows(KF_ENUM_PARAM(CollisionRowFields, s32) flags,
                                const CollisionFilterPayload *payload, s32 amount)
{
    CollisionRow *row = scene_display_sys.collision_rows;
    s32 index;

    for (index = 0; index < 62; index++, row++) {
        if (index != 38) {
            interpolate_collision_row_fields(flags, payload, row, amount);
        }
    }
    if ((flags & COLLISION_ROW_ROTATION) != COLLISION_ROW_NONE) {
        scene_display_sys.collision_rotation_dirty = TRUE;
    }
}

enum {
    /* A filter type byte of this value means no type is set. */
    COLLISION_FILTER_TYPE_NONE = 0xff
};

void interpolate_collision_filter_rows(u8 type0, u8 type1, u8 type2, s32 angle, u16 amount)
{
    CollisionFilterPayload payload;
    CollisionRowFields flags = COLLISION_ROW_NONE;

    if (type0 != COLLISION_FILTER_TYPE_NONE || type1 != type0 || type2 != type1) {
        payload.filter.kinds.types[0] = type0;
        payload.filter.kinds.types[1] = type1;
        payload.filter.kinds.types[2] = type2;
        flags |= COLLISION_ROW_FILTER_TYPES;
    }
    if (angle != -1) {
        payload.filter.angle = angle;
        flags |= COLLISION_ROW_FILTER_ANGLE;
    }
    interpolate_collision_rows(flags, &payload, (s16)amount);
}
