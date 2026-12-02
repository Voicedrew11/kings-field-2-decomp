#ifndef LIB_MATH_H
#define LIB_MATH_H

#include <kf/lib/bool.h>
#include <kf/lib/enum.h>
#include <kf/lib/quarter_turn.h>
#include <kf/lib/types.h>
#include <psyq/sdk.h>

enum {
    FIXED11_BITS = 11,
    FIXED12_BITS = 12,
    FIXED12_ONE = 4096,
    ANGLE_QUARTER_TURN = 1024,
    ANGLE_HALF_TURN = 2048,
    ANGLE_THREE_QUARTER_TURN = 3072,
    ANGLE_FULL_TURN = 4096,
    ANGLE_WRAP_MASK = 0xfff,

    RANDOM_ANGLE_SHIFT = 3,
    LENGTH_SQUARE_DOWNSHIFT = 3
};

enum {
    DISTANCE_IGNORE_HEIGHT = 0xffff,
    DISTANCE_NONE = -1,
    DISTANCE_OUTSIDE_REACH = -9999999
};

struct VecXZi {
    s32 x;
    s32 z;
};

struct EulerAngles {
    s16 x;
    s16 y;
    s16 z;
};

s16 angle_approach(s16 current, s16 target, s32 step);
s32 value_approach(s32 current, s32 target, s32 step);
void vector_direction_scaled(VECTOR *from, VECTOR *to, s32 scale, SVECTOR *direction);
s32 angle_velocity_step(s32 current, s32 target, s32 velocity, s32 acceleration, s32 damping);
void angle_to_forward_xz(s16 angle, struct VecXZi *direction);

void matrix_rotate_quarter_turns(MATRIX *source, MATRIX *destination,
                                 QuarterTurn turns);
void svector_rotate_quarter_turns(SVECTOR *source, SVECTOR *destination,
                                  QuarterTurn turns);
void matrix_set_rotation_x(s16 angle, MATRIX *matrix);
void matrix_set_rotation_y(s16 angle, MATRIX *matrix);
void matrix_set_rotation_z(s16 angle, MATRIX *matrix);
void matrix_set_rotation_yxz(const struct EulerAngles *angles, MATRIX *matrix);
void matrix_set_rotation_xzy(const struct EulerAngles *angles, MATRIX *matrix);
void pitch_yaw_to_forward_vector(const struct EulerAngles *angles, SVECTOR *direction);
void vector_rotate_yxz(const struct EulerAngles *angles, SVECTOR *vector, VECTOR *result);
void vector2i_scale_shift11(s16 scale, struct VecXZi *vector);
void vector3s_scale_shift12(s16 scale, SVECTOR *vector);
void vector2i_scale_shift12(s16 scale, s32 *vector);
void vector3s_scale_shift12_alt(s16 scale, s16 *vector);
void vector3i_add_xz(VECTOR *destination, const struct VecXZi *delta);
Bool angle_within_tolerance(int lhs, int rhs, s16 range);
Bool angle_mod_delta_le_half_turn(int lhs, int rhs);
s32 angle_shortest_delta(s32 from, s32 to);
s32 vector_xz_to_angle(s32 x, s32 z);
s32 fixed_vector2_length(s32 x, s32 y);
s32 fixed_vector3_length(s32 x, s32 y, s32 z);
s32 vector_distance_to_point(const VECTOR *position, s32 point_x, s32 point_y, s32 point_z,
                             s32 max_distance, s32 height, s32 point_height);
void vector_displacement_to_pitch_yaw(s32 x, s32 y, s32 z, struct EulerAngles *angles);
Bool directed_intervals_overlap(s32 first, s32 first_width, s32 second, s32 second_width);
s32 vector_distance_between_with_reach(const VECTOR *first, s32 reach, const VECTOR *second,
                                       s32 offset, s32 height);
s32 random_triangular_scaled(s32 amplitude);
s32 random_centered_triangular_scaled(s32 amplitude);
s32 fixed_lerp_q12(s32 start, s32 end, s32 fraction);
s32 angle_lerp_shortest_q12(s32 start, s32 end, s32 fraction);
void fixed_lerp_nine_halfwords_q12(const s16 *start, const s16 *end, s16 *output, s16 fraction);

enum class TrajectoryMode:s32 {
TRAJECTORY_SHORTER_TIME = 0,
TRAJECTORY_LONGER_TIME = 1
    }; using enum TrajectoryMode;

    enum class TrajectoryResult:s32 {
    TRAJECTORY_UNREACHABLE = -1,
TRAJECTORY_SOLVED = 0
    }; using enum TrajectoryResult;

    TrajectoryResult trajectory_solve_time_angle(TrajectoryMode mode, s32 horizontal_distance,
    s32 vertical_distance, s32 speed, s32 amplitude,
    s32 *travel_time, s32 *angle);
TrajectoryResult trajectory_solve_motion_between_points(
    TrajectoryMode mode,
    s32 source_x, s32 source_y, s32 source_z, s32 target_x, s32 target_y, s32 target_z,
    s32 speed, s32 amplitude, s16 *result, s16 *motion_x, s16 *motion_z);
void vector_add_scaled_delta(const VECTOR *origin, const SVECTOR *delta, s32 scale,
                             VECTOR *output);

static inline s16 angle_error_magnitude(s16 difference)
{
    s16 folded;
    difference &= ANGLE_WRAP_MASK;
    folded = difference;
    if (difference > ANGLE_HALF_TURN) {
        folded = ANGLE_FULL_TURN - difference;
    }
    return folded;
}

#endif
