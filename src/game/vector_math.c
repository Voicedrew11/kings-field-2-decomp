#include <kf/lib/types.h>
#include <kf/lib/math.h>
#include <psyq/libc.h>
#include <kf/game/render_model.h>

void vector2i_scale_shift11(s16 scale, struct VecXZi *vector)
{
    s32 x = scale * vector->x;
    s32 z = scale * vector->z;

    vector->x = x >> FIXED11_BITS;
    vector->z = z >> FIXED11_BITS;
}

void vector3s_scale_shift12(s16 scale, SVECTOR *vector)
{
    s32 x = vector->vx * scale;
    s32 y = vector->vy * scale;
    s32 z = vector->vz * scale;

    setVector(vector, x >> FIXED12_BITS, y >> FIXED12_BITS, z >> FIXED12_BITS);
}

void vector2i_scale_shift12(s16 scale, s32 *vector)
{
    s32 x = scale * vector[0];
    s32 y = scale * vector[1];

    vector[0] = x >> FIXED12_BITS;
    vector[1] = y >> FIXED12_BITS;
}

void vector3s_scale_shift12_alt(s16 scale, s16 *vector)
{
    s32 x = vector[0] * scale;
    s32 y = vector[1] * scale;
    s32 z = vector[2] * scale;

    vector[0] = x >> FIXED12_BITS;
    vector[1] = y >> FIXED12_BITS;
    vector[2] = z >> FIXED12_BITS;
}

void vector3i_add_xz(VECTOR *destination, const struct VecXZi *delta)
{
    destination->vx += delta->x;
    destination->vz += delta->z;
}

Bool angle_within_tolerance(int lhs, int rhs, s16 range)
{
    int delta = (lhs - rhs) & ANGLE_WRAP_MASK;

    return delta <= range || ANGLE_FULL_TURN - range <= delta;
}

Bool angle_mod_delta_le_half_turn(int lhs, int rhs)
{
    return ((lhs - rhs) & ANGLE_WRAP_MASK) <= ANGLE_HALF_TURN;
}

/* Signed turn from FROM to TO in -0x7ff..0x800. */
s32 angle_shortest_delta(s32 from, s32 to)
{
    s32 difference = (to - from) & ANGLE_WRAP_MASK;

    if (difference > ANGLE_HALF_TURN) {
        return difference - ANGLE_FULL_TURN;
    }
    return difference;
}

/* Psy-Q LIBGTE: catan(long) returns a 12-bit angle for a 12-bit fixed ratio.
 * The larger component is the divisor, keeping the ratio within one. */
s32 vector_xz_to_angle(s32 x, s32 z)
{
    if (abs(x) <= abs(z)) {
        if (z > 0) {
            return -catan((x << FIXED12_BITS) / z) & ANGLE_WRAP_MASK;
        }
        if (z < 0) {
            return ANGLE_HALF_TURN - catan((x << FIXED12_BITS) / z);
        }
        return 0;
    }
    if (x >= 0) {
        return catan((z << FIXED12_BITS) / x) + ANGLE_THREE_QUARTER_TURN;
    }
    return catan((z << FIXED12_BITS) / x) + ANGLE_QUARTER_TURN;
}

s32 fixed_vector2_length(s32 x, s32 y)
{
    x >>= LENGTH_SQUARE_DOWNSHIFT;
    y >>= LENGTH_SQUARE_DOWNSHIFT;
    return SquareRoot0(x * x + y * y) << LENGTH_SQUARE_DOWNSHIFT;
}

s32 fixed_vector3_length(s32 x, s32 y, s32 z)
{
    x >>= LENGTH_SQUARE_DOWNSHIFT;
    y >>= LENGTH_SQUARE_DOWNSHIFT;
    z >>= LENGTH_SQUARE_DOWNSHIFT;
    return SquareRoot0(x * x + y * y + z * z) << LENGTH_SQUARE_DOWNSHIFT;
}

void vector_displacement_to_pitch_yaw(s32 x, s32 y, s32 z, struct EulerAngles *angles)
{
    angles->y = vector_xz_to_angle(x, z);
    angles->x = -vector_xz_to_angle(y, fixed_vector2_length(x, z)) & ANGLE_WRAP_MASK;
    angles->z = 0;
}

Bool directed_intervals_overlap(s32 first, s32 first_width, s32 second, s32 second_width)
{
    if (second < first) {
        if (second < first - first_width) {
            return FALSE;
        }
    } else {
        if (first < second - second_width) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 vector_distance_to_point(const VECTOR *position, s32 point_x, s32 point_y, s32 point_z,
                             s32 max_distance, s32 height, s32 point_height)
{
    s32 dx;
    s32 dz;
    s32 distance;

    dx = position->vx - point_x;
    if (dx < -max_distance || max_distance < dx) {
        return DISTANCE_NONE;
    }
    dz = position->vz - point_z;
    if (dz < -max_distance || max_distance < dz) {
        return DISTANCE_NONE;
    }
    if (point_y != DISTANCE_IGNORE_HEIGHT) {
        if (position->vy < point_y) {
            if (position->vy < point_y - point_height) {
                return DISTANCE_NONE;
            }
        } else if (point_y < position->vy - height) {
            goto reject;
        }
    }
    dx >>= LENGTH_SQUARE_DOWNSHIFT;
    dz >>= LENGTH_SQUARE_DOWNSHIFT;
    distance = SquareRoot0(dx * dx + dz * dz) << LENGTH_SQUARE_DOWNSHIFT;
    if (max_distance < distance) {
        goto reject;
    }
    return distance;
reject:
    return DISTANCE_NONE;
}

s32 vector_distance_between_with_reach(const VECTOR *first, s32 reach, const VECTOR *second,
                                       s32 offset, s32 height)
{
    s32 limit = reach + offset;
    s32 x = second->vx - first->vx;
    s32 z;
    s32 y;
    s32 distance;

    if (x < -limit || limit < x) {
        return DISTANCE_OUTSIDE_REACH;
    }
    z = second->vz - first->vz;
    if (z < -limit || limit < z) {
        return DISTANCE_OUTSIDE_REACH;
    }
    y = second->vy - first->vy - (height >> 1);
    if (y < -limit || limit < y) {
        return DISTANCE_OUTSIDE_REACH;
    }
    x >>= LENGTH_SQUARE_DOWNSHIFT;
    z >>= LENGTH_SQUARE_DOWNSHIFT;
    y >>= LENGTH_SQUARE_DOWNSHIFT;
    distance = SquareRoot0(x * x + z * z + y * y)
        << LENGTH_SQUARE_DOWNSHIFT;
    if (limit >= distance) {
        if (distance > offset) {
            return distance - offset;
        }
        return 0;
    }
    return DISTANCE_OUTSIDE_REACH;
}
