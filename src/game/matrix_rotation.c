#include <kf/lib/types.h>
#include <kf/lib/math.h>
#include <psyq/libc.h>
#include <kf/game/render_model.h>

/* GAME .data opens with these two objects, ahead of every later unit's
   contribution; the renderer passes the matrix as its world transform. */
MATRIX render_world_identity_matrix = {
    { {
          FIXED12_ONE, 0, 0
      }, {
          0, FIXED12_ONE, 0
      }, {
          0, 0, FIXED12_ONE
      } },
    {
        0, 0, 0
    }
};

static u8 matrix_rotation_unreferenced_bytes[20] = {
    0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 2, 2, 2, 2, 0, 3, 3, 3, 3, 0
};

/*
 * Angles are 12-bit (0..0xfff). Within a half turn the step is applied
 * directly and clamped at the target; beyond it the angle wraps the other
 * way and the wrapped value is clamped only while it stays on the target's
 * side of the half-turn boundary.
 */
s16 angle_approach(s16 current, s16 target, s32 step)
{
    s16 next_angle;

    current &= ANGLE_WRAP_MASK;
    target &= ANGLE_WRAP_MASK;
    if (target == current) {
        return target;
    }
    if (current < target) {
        if (target - current <= ANGLE_HALF_TURN) {
            next_angle = current + step;
            if (target < next_angle) {
                return target;
            }
        } else {
            next_angle = (current - step) & ANGLE_WRAP_MASK;
            if (next_angle >= ANGLE_HALF_TURN && next_angle <= target) {
                return target;
            }
        }
    } else {
        if (current - target <= ANGLE_HALF_TURN) {
            next_angle = current - step;
            if (next_angle < target) {
                return target;
            }
        } else {
            next_angle = (current + step) & ANGLE_WRAP_MASK;
            if (next_angle <= ANGLE_HALF_TURN && next_angle >= target) {
                return target;
            }
        }
    }
    return next_angle;
}

/* Moves CURRENT toward TARGET by |STEP| without passing it; a negative STEP is applied with the opposite sign. */
s32 value_approach(s32 current, s32 target, s32 step)
{
    if (step > 0) {
        if (current < target) {
            current += step;
            if (target < current) {
                current = target;
            }
        } else if (target < current) {
            current -= step;
            if (current < target) {
                current = target;
            }
        }
    } else {
        if (target < current) {
            current += step;
            if (current < target) {
                current = target;
            }
        } else if (current < target) {
            current -= step;
            if (target < current) {
                current = target;
            }
        }
    }
    return current;
}

/* DIRECTION = (TO - FROM) scaled to length SCALE. */
void vector_direction_scaled(VECTOR *from, VECTOR *to, s32 scale, SVECTOR *direction)
{
    s32 dx = to->vx - from->vx;
    s32 dy = to->vy - from->vy;
    s32 dz = to->vz - from->vz;
    s32 length = fixed_vector3_length(dx, dy, dz);

    direction->vx = dx * scale / length;
    direction->vy = dy * scale / length;
    direction->vz = dz * scale / length;
}

/* Turns VELOCITY toward TARGET by ACCELERATION and damps it. */
s32 angle_velocity_step(s32 current, s32 target, s32 velocity, s32 acceleration, s32 damping)
{
    if (angle_within_tolerance(current, target, acceleration >> 1)
       && velocity <= acceleration && -acceleration <= velocity) {
        return current - target;
    }
    if (target != current) {
        if (angle_mod_delta_le_half_turn(target, current)) {
            velocity -= acceleration;
        } else {
            velocity += acceleration;
        }
    }
    if (velocity > 0) {
        velocity -= damping;
    } else if (velocity < 0) {
        velocity += damping;
    }
    return velocity;
}

void angle_to_forward_xz(s16 angle, struct VecXZi *direction)
{
    direction->x = -rsin(angle);
    direction->z = rcos(angle);
}

/* DESTINATION = SOURCE turned by TURNS quarter turns about Y. */
void matrix_rotate_quarter_turns(MATRIX *source, MATRIX *destination,
                                 KF_ENUM_PARAM(QuarterTurn, s32) turns)
{
    switch (turns) {
    case QUARTER_TURN_0:
        destination->m[0][0] = source->m[0][0];
        destination->m[0][1] = source->m[0][1];
        destination->m[0][2] = source->m[0][2];
        destination->m[1][0] = source->m[1][0];
        destination->m[1][1] = source->m[1][1];
        destination->m[1][2] = source->m[1][2];
        destination->m[2][0] = source->m[2][0];
        destination->m[2][1] = source->m[2][1];
        destination->m[2][2] = source->m[2][2];
        break;
    case QUARTER_TURN_1:
        destination->m[0][0] = -source->m[0][2];
        destination->m[0][1] = source->m[0][1];
        destination->m[0][2] = source->m[0][0];
        destination->m[1][0] = -source->m[1][2];
        destination->m[1][1] = source->m[1][1];
        destination->m[1][2] = source->m[1][0];
        destination->m[2][0] = -source->m[2][2];
        destination->m[2][1] = source->m[2][1];
        destination->m[2][2] = source->m[2][0];
        break;
    case QUARTER_TURN_2:
        destination->m[0][0] = -source->m[0][0];
        destination->m[0][1] = source->m[0][1];
        destination->m[0][2] = -source->m[0][2];
        destination->m[1][0] = -source->m[1][0];
        destination->m[1][1] = source->m[1][1];
        destination->m[1][2] = -source->m[1][2];
        destination->m[2][0] = -source->m[2][0];
        destination->m[2][1] = source->m[2][1];
        destination->m[2][2] = -source->m[2][2];
        break;
    case QUARTER_TURN_3:
        destination->m[0][0] = source->m[0][2];
        destination->m[0][1] = source->m[0][1];
        destination->m[0][2] = -source->m[0][0];
        destination->m[1][0] = source->m[1][2];
        destination->m[1][1] = source->m[1][1];
        destination->m[1][2] = -source->m[1][0];
        destination->m[2][0] = source->m[2][2];
        destination->m[2][1] = source->m[2][1];
        destination->m[2][2] = -source->m[2][0];
        break;
    }
}

void svector_rotate_quarter_turns(SVECTOR *source, SVECTOR *destination,
                                  KF_ENUM_PARAM(QuarterTurn, s32) turns)
{
    switch (turns) {
    case QUARTER_TURN_0:
        copyVector(destination, source);
        break;
    case QUARTER_TURN_1:
        destination->vx = -source->vz;
        destination->vy = source->vy;
        destination->vz = source->vx;
        break;
    case QUARTER_TURN_2:
        destination->vx = -source->vx;
        destination->vy = source->vy;
        destination->vz = -source->vz;
        break;
    case QUARTER_TURN_3:
        destination->vx = source->vz;
        destination->vy = source->vy;
        destination->vz = -source->vx;
        break;
    }
}

void matrix_set_rotation_x(s16 angle, MATRIX *matrix)
{
    s32 sine = rsin(angle);
    s32 cosine = rcos(angle);

    matrix->m[0][0] = FIXED12_ONE;
    matrix->m[0][1] = 0;
    matrix->m[0][2] = 0;
    matrix->m[1][0] = 0;
    matrix->m[1][1] = cosine;
    matrix->m[1][2] = -sine;
    matrix->m[2][0] = 0;
    matrix->m[2][1] = sine;
    matrix->m[2][2] = cosine;
}

void matrix_set_rotation_y(s16 angle, MATRIX *matrix)
{
    s32 sine = rsin(angle);
    s32 cosine = rcos(angle);

    matrix->m[0][0] = cosine;
    matrix->m[0][1] = 0;
    matrix->m[0][2] = -sine;
    matrix->m[1][0] = 0;
    matrix->m[1][1] = FIXED12_ONE;
    matrix->m[1][2] = 0;
    matrix->m[2][0] = sine;
    matrix->m[2][1] = 0;
    matrix->m[2][2] = cosine;
}

void matrix_set_rotation_z(s16 angle, MATRIX *matrix)
{
    s32 sine = rsin(angle);
    s32 cosine = rcos(angle);

    matrix->m[0][0] = cosine;
    matrix->m[0][1] = -sine;
    matrix->m[0][2] = 0;
    matrix->m[1][0] = sine;
    matrix->m[1][1] = cosine;
    matrix->m[1][2] = 0;
    matrix->m[2][0] = 0;
    matrix->m[2][1] = 0;
    matrix->m[2][2] = FIXED12_ONE;
}

/* MATRIX = Ry * Rx * Rz. */
void matrix_set_rotation_yxz(const struct EulerAngles *angles, MATRIX *matrix)
{
    MATRIX scratch_matrix;

    matrix_set_rotation_z(angles->z, &scratch_matrix);
    matrix_set_rotation_x(angles->x, matrix);
    MulMatrix(matrix, &scratch_matrix);
    matrix_set_rotation_y(angles->y, &scratch_matrix);
    MulMatrix2(&scratch_matrix, matrix);
}

/* MATRIX = Rx * Rz * Ry. */
void matrix_set_rotation_xzy(const struct EulerAngles *angles, MATRIX *matrix)
{
    MATRIX scratch_matrix;

    matrix_set_rotation_y(angles->y, &scratch_matrix);
    matrix_set_rotation_z(angles->z, matrix);
    MulMatrix(matrix, &scratch_matrix);
    matrix_set_rotation_x(angles->x, &scratch_matrix);
    MulMatrix2(&scratch_matrix, matrix);
}

void pitch_yaw_to_forward_vector(const struct EulerAngles *angles, SVECTOR *direction)
{
    MATRIX pitch_matrix;
    MATRIX yaw_matrix;
    SVECTOR source;
    VECTOR rotated;

    setVector(&source, 0, 0, FIXED12_ONE);
    matrix_set_rotation_x(-angles->x, &pitch_matrix);
    ApplyMatrix(&pitch_matrix, &source, &rotated);
    copyVector(&source, &rotated);
    matrix_set_rotation_y(angles->y, &yaw_matrix);
    ApplyMatrix(&yaw_matrix, &source, &rotated);
    copyVector(direction, &rotated);
}

void vector_rotate_yxz(const struct EulerAngles *angles, SVECTOR *vector, VECTOR *rotated)
{
    MATRIX rotation;

    matrix_set_rotation_yxz(angles, &rotation);
    ApplyMatrix(&rotation, vector, rotated);
}
