#include <kf/game/event_stream.h>
#include <kf/game/game.h>
#include <kf/lib/null.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/menu.h>
#include <kf/lib/math.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/collision_cache.h>
#include <kf/game/effect.h>
#include <kf/game/notify.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <psyq/sdk.h>
#include <psyq/pad.h>
#include <kf/game/card.h>
#include <kf/game/card_payload.h>
#include <psyq/libc.h>

void event_unused_stub_0(void)
{
}

void event_unused_stub_1(void)
{
}

void scene_position_from_camera_offset(s32 x, s32 y, s32 z, s32 pitch, s32 yaw,
                                       s32 height_offset, s32 z_offset, VECTOR *output)
{
    SVECTOR offset;
    struct EulerAngles angles;
    s32 y_position;
    s32 camera_y;

    offset.vx = x;
    offset.vy = y + height_offset;
    offset.vz = z + z_offset;
    angles.x = -pitch;
    angles.y = yaw;
    angles.z = 0;
    vector_rotate_yxz(&angles, &offset, output);
    output->vx += cur_avatar_status.camera_position.vx;
    y_position = output->vy - PLAYER_CAMERA_EYE_OFFSET;
    camera_y = height_offset + cur_avatar_status.camera_position.vy;
    output->vy = y_position + camera_y;
    output->vz += cur_avatar_status.camera_position.vz;
}

void scene_pose_interpolate(MapObject *destination, const VECTOR *start_position,
                            const VECTOR *end_position, const SVECTOR *start_angles,
                            const SVECTOR *end_angles, s32 fraction)
{
    if (start_position != NULL) {
        destination->position.vx = fixed_lerp_q12(start_position->vx, end_position->vx, fraction);
        destination->position.vy = fixed_lerp_q12(start_position->vy, end_position->vy, fraction);
        destination->position.vz = fixed_lerp_q12(start_position->vz, end_position->vz, fraction);
    }

    if (start_angles != NULL) {
        destination->rotation.vx = angle_lerp_shortest_q12(start_angles->vx, end_angles->vx, fraction);
        destination->rotation.vz = angle_lerp_shortest_q12(start_angles->vz, end_angles->vz, fraction);
    }
}

#define ACTOR_ANIMATION_ADVANCE(actor, delta) do { \
            (actor)->animation_phase = \
                ((delta) + (actor)->animation_phase) & ACTOR_ANIMATION_PHASE_MAX; \
} while (0)

enum {
    /* Clears the low bit of the step so the half step used by the phase tolerance is exact. */
    ACTOR_ANIMATION_STEP_EVEN_MASK = 0xfffe
};
void actor_animation_seek_phase(Actor *actor, AnimationClip state, u16 phase, s32 target_phase,
                                s32 phase_step)
{
    s32 step;
    s32 final_phase;
    u32 half_step;

    if ((u16)phase_step == 0) {
        return;
    }

    step = phase_step & ACTOR_ANIMATION_STEP_EVEN_MASK;
    half_step = (u32)step >> 1;
    final_phase = target_phase - half_step;
    actor->animation_id = state;
    actor->animation_phase = phase;

    while (!angle_within_tolerance(actor->animation_phase, (u16)final_phase, half_step)) {
        ACTOR_ANIMATION_ADVANCE(actor, step);
        render_game_frame(NULL, NULL);
    }

    actor->animation_phase = final_phase & ACTOR_ANIMATION_PHASE_MAX;
    render_game_frame(NULL, NULL);
}
