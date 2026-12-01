#include <kf/lib/types.h>
#include <kf/lib/math.h>
#include <psyq/libc.h>
#include <kf/game/render_model.h>

KF_ENUM_PARAM(TrajectoryResult, s32) trajectory_solve_time_angle(KF_ENUM_PARAM(TrajectoryMode, s32) mode, s32 horizontal_distance,
    s32 vertical_distance, s32 speed, s32 amplitude,
    s32 *travel_time, s32 *angle)
{
    s32 amplitude_squared = amplitude * amplitude;
    s32 speed_squared = speed * speed;
    s32 acceleration = amplitude_squared >> 6;
    s32 discriminant = acceleration * acceleration
        - (((speed_squared * horizontal_distance) >> 10)
           * (horizontal_distance >> 2))
        - (((speed * acceleration) >> 3) * (vertical_distance >> 2));
    s32 midpoint;
    s32 longer_time;
    s32 shorter_time;
    s32 chosen_time;
    s32 result_time;
    s32 horizontal_component;
    s32 vertical_component;

    if (discriminant < 0) {
        return TRAJECTORY_UNREACHABLE;
    }
    discriminant = SquareRoot0(discriminant << 4) << 2;
    midpoint = (amplitude_squared >> 2) - ((vertical_distance * speed) >> 2);
    longer_time = ((midpoint + discriminant) << 1) / speed_squared;
    shorter_time = ((midpoint - discriminant) << 1) / speed_squared;
    if (longer_time <= 0 && shorter_time <= 0) {
        return TRAJECTORY_UNREACHABLE;
    }
    if (mode == TRAJECTORY_SHORTER_TIME) {
        chosen_time = shorter_time;
        if (longer_time > 0 && longer_time <= shorter_time) {
            chosen_time = longer_time;
        }
    } else {
        chosen_time = shorter_time;
        if (shorter_time <= longer_time) {
            chosen_time = longer_time;
        }
    }
    result_time = SquareRoot0(chosen_time << 14);
    horizontal_component = ((horizontal_distance << 14) / amplitude) / result_time;
    vertical_component = (((vertical_distance + ((speed * chosen_time) << 1)) << 12)
                          / (amplitude >> 1)) / (result_time >> 1);
    *travel_time = result_time;
    *angle = vector_xz_to_angle(vertical_component, horizontal_component);
    return TRAJECTORY_SOLVED;
}

KF_ENUM_PARAM(TrajectoryResult, s32) trajectory_solve_motion_between_points(
    KF_ENUM_PARAM(TrajectoryMode, s32) mode,
    s32 source_x, s32 source_y, s32 source_z, s32 target_x, s32 target_y, s32 target_z,
    s32 speed, s32 amplitude, s16 *travel_time_out, s16 *motion_x, s16 *motion_z)
{
    s32 travel_time;
    s32 angle;
    KF_ENUM_PARAM(TrajectoryResult, s32) status;
    s32 distance = fixed_vector2_length(target_x - source_x,
                                       target_z - source_z);

    status = trajectory_solve_time_angle(mode, distance, source_y - target_y,
                           speed, amplitude, &travel_time, &angle);
    if (status == TRAJECTORY_SOLVED) {
        *motion_x = (amplitude * rcos(angle)) >> FIXED12_BITS;
        *motion_z = (amplitude * -rsin(angle)) >> FIXED12_BITS;
        *travel_time_out = travel_time;
    }
    return status;
}

void vector_add_scaled_delta(const VECTOR *origin, const SVECTOR *delta, s32 scale,
                             VECTOR *output)
{
    setVector(output, delta->vx * scale + origin->vx,
              delta->vy * scale + origin->vy,
              delta->vz * scale + origin->vz);
}
