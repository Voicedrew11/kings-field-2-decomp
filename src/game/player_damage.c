#include <kf/lib/null.h>
#include <kf/game/callback.h>
#include <kf/game/game.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/graphics.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/game/resources.h>
#include <kf/lib/math.h>
#include <psyq/pad.h>
#include <psyq/sdk.h>
#include <kf/game/actor.h>
#include <kf/game/animation.h>
#include <kf/game/collision_cache.h>
#include <kf/game/asset.h>
#include <kf/game/map_cell.h>
#include <psyq/libc.h>
#include <kf/game/audio.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/map_object.h>
#include <kf/game/menu.h>
#include <kf/game/pool.h>
#include <kf/lib/types.h>

enum {
    DAMAGE_SUBUNITS_PER_HP = 16,
    DAMAGE_POWER_DIVISOR = 5,
    DAMAGE_THRESHOLD_MULTIPLIER = 2
};

s32 player_calculate_damage_component(s32 base_power, s32 defense, s32 attack)
{
    s32 threshold = base_power;
    s32 defense_scaled = defense;
    s32 attack_scaled = attack;
    s32 excess;

    threshold = (threshold * cur_avatar_status.damage_scale) >> 8;
    attack_scaled <<= 4;
    defense_scaled <<= 4;
    if (attack_scaled == 0) {
        return 0;
    }
    threshold += defense_scaled;
    excess = attack_scaled - threshold;
    if (excess < 0) {
        excess = 0;
    }
    if (threshold == 0) {
        threshold = DAMAGE_SUBUNITS_PER_HP;
    }
    return (excess + (attack_scaled * attack_scaled)
            / (threshold * DAMAGE_THRESHOLD_MULTIPLIER))
           / DAMAGE_POWER_DIVISOR;
}

void player_adjust_hp_unclamped(s32 delta)
{
    s32 hp = cur_avatar_status.vitals.current_hp + delta;

    if (hp <= 0) {
        hp = 0;
        player_death_begin(NULL);
    }
    cur_avatar_status.vitals.current_hp = hp;
}

enum {
    PLAYER_DAMAGE_ORIGIN_HEIGHT = 850,
    PLAYER_DAMAGE_MOTION_MIN = 80,
    PLAYER_DAMAGE_MOTION_MAX = 300,
    PLAYER_DAMAGE_STRONG_MAX = 600,
    PLAYER_DAMAGE_VERTICAL_LIMIT = 200,
    PLAYER_DAMAGE_DURATION_BASE = 1300,
    PLAYER_DAMAGE_DURATION_MIN = 70
};

/* Eight sectors of the hit direction relative to the camera; each selects
 * the (x, z) tilt signs that player_apply_damage_reaction applies. */
enum {
    PLAYER_DAMAGE_SECTOR_TILT_NEG_X,
    PLAYER_DAMAGE_SECTOR_TILT_NEG_X_POS_Z,
    PLAYER_DAMAGE_SECTOR_TILT_POS_Z,
    PLAYER_DAMAGE_SECTOR_TILT_POS_X_POS_Z,
    PLAYER_DAMAGE_SECTOR_TILT_POS_X,
    PLAYER_DAMAGE_SECTOR_TILT_POS_X_NEG_Z,
    PLAYER_DAMAGE_SECTOR_TILT_NEG_Z,
    PLAYER_DAMAGE_SECTOR_TILT_NEG_X_NEG_Z
};

void player_apply_damage_reaction(const VECTOR *origin, s32 damage, s32 reaction_flags)
{
    struct EulerAngles angles;
    SVECTOR direction;
    s32 remaining;
    s32 intensity;
    s32 magnitude;
    s16 duration;
    s32 direction_index;
    s32 origin_height;

    if (cur_avatar_status.death_state == PLAYER_REACTION_DEATH || damage == 0) {
        return;
    }
    remaining = cur_avatar_status.vitals.current_hp - damage;
    if (remaining <= 0) {
        remaining = 0;
    }
    intensity = (damage << 11) / cur_avatar_status.vitals.maximum_hp;
    cur_avatar_status.vitals.current_hp = remaining;

    if (origin != NULL) {
        magnitude = intensity >> 2;
        origin_height = origin->vy + PLAYER_DAMAGE_ORIGIN_HEIGHT;
        vector_displacement_to_pitch_yaw(
            cur_avatar_status.camera_position.vx - origin->vx,
            cur_avatar_status.camera_position.vy - origin_height,
            cur_avatar_status.camera_position.vz - origin->vz, &angles);
        if (magnitude < PLAYER_DAMAGE_MOTION_MIN) {
            magnitude = PLAYER_DAMAGE_MOTION_MIN;
        }
        if (reaction_flags & PLAYER_DAMAGE_REACTION_STRONG) {
            magnitude *= 5;
            if (magnitude > PLAYER_DAMAGE_STRONG_MAX) {
                magnitude = PLAYER_DAMAGE_STRONG_MAX;
            }
        } else if (magnitude > PLAYER_DAMAGE_MOTION_MAX) {
            magnitude = PLAYER_DAMAGE_MOTION_MAX;
        }
        pitch_yaw_to_forward_vector(&angles, &direction);
        vector3s_scale_shift12(magnitude, &direction);
        if (direction.vy > PLAYER_DAMAGE_VERTICAL_LIMIT) {
            direction.vy = PLAYER_DAMAGE_VERTICAL_LIMIT;
        } else if (direction.vy < -PLAYER_DAMAGE_VERTICAL_LIMIT) {
            direction.vy = -PLAYER_DAMAGE_VERTICAL_LIMIT;
        }
    } else {
        direction.vz = 0;
        direction.vy = 0;
        direction.vx = 0;
    }

    duration = (PLAYER_DAMAGE_DURATION_BASE - (intensity >> 1)) >> 2;
    if (duration <= PLAYER_DAMAGE_DURATION_MIN) {
        duration = PLAYER_DAMAGE_DURATION_MIN;
    }
    if (remaining == 0) {
        player_death_begin(&direction);
        cur_avatar_status.damage_red_overlay_scale = 3500;
        cur_avatar_status.damage_red_overlay_decay = duration;
        return;
    }
    if (origin == NULL) {
        cur_avatar_status.damage_red_overlay_scale = 3500;
        cur_avatar_status.damage_red_overlay_decay = duration;
        return;
    }

    intensity = SquareRoot0(intensity << 2);
    if (intensity < 16) {
        intensity = 16;
    } else if (intensity > 42) {
        intensity = 42;
    }
    if (reaction_flags & PLAYER_DAMAGE_REACTION_STRONG) {
        intensity <<= 1;
    }
    if (reaction_flags & PLAYER_DAMAGE_REACTION_ROTATION_ONLY) {
        angles.x = 0;
        if (rand() >= 16385) {
            angles.z = intensity;
        } else {
            angles.z = -intensity;
        }
        angles.y = 0;
        player_begin_rotation_only_damage_reaction(&direction, (const SVECTOR *)&angles, duration);
        return;
    }

    direction_index = ((angles.y - cur_avatar_status.camera_rotation.angles[1] + 256) >> 9) & 7;
    switch (direction_index) {
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_X:
        angles.x = -intensity;
        angles.z = 0;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_X_POS_Z:
        angles.x = -intensity;
        angles.z = intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_Z:
        angles.x = 0;
        angles.z = intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_X_POS_Z:
        angles.x = intensity;
        angles.z = intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_X:
        angles.x = intensity;
        angles.z = 0;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_POS_X_NEG_Z:
        angles.x = intensity;
        angles.z = -intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_Z:
        angles.x = 0;
        angles.z = -intensity;
        break;
    case PLAYER_DAMAGE_SECTOR_TILT_NEG_X_NEG_Z:
        angles.x = -intensity;
        angles.z = -intensity;
        break;
    default:
        break;
    }
    angles.y = 0;
    player_begin_moving_damage_reaction(&direction, (const SVECTOR *)&angles, duration);
}

enum {
    PLAYER_STATUS_CAP = 64
};

void player_cap_status_components(PlayerStatusMask mask)
{
    if ((mask & PLAYER_STATUS_FIRST) != PLAYER_STATUS_NONE) {
        if (cur_avatar_status.curse_strength > PLAYER_STATUS_CAP) {
            cur_avatar_status.curse_strength = PLAYER_STATUS_CAP;
        }
        cur_avatar_status.curse_phase_limit = 0;
    }
    if ((mask & PLAYER_STATUS_SECOND) != PLAYER_STATUS_NONE) {
        if (cur_avatar_status.darkness_phase > PLAYER_STATUS_CAP) {
            cur_avatar_status.darkness_phase = PLAYER_STATUS_CAP;
        }
        cur_avatar_status.darkness_phase_limit = 0;
    }
    if ((mask & (PLAYER_STATUS_FIRST | PLAYER_STATUS_SECOND)) != PLAYER_STATUS_NONE) {
        cur_avatar_status.poison_timer = 0;
    }
    if ((mask & (PLAYER_STATUS_FIRST | PLAYER_STATUS_THIRD)) != PLAYER_STATUS_NONE) {
        if (cur_avatar_status.slow_timer > PLAYER_STATUS_CAP) {
            cur_avatar_status.slow_timer = PLAYER_STATUS_CAP;
        }
    }
    if ((mask & PLAYER_STATUS_THIRD) != PLAYER_STATUS_NONE) {
        cur_avatar_status.paralysis_timer = 0;
    }
}
