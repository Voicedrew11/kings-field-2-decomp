#include <kf/game/audio.h>
#include <kf/game/effect.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/math.h>
#include <kf/game/animation.h>
#include <kf/game/actor.h>
#include <kf/game/player.h>
#include <kf/game/collision_flags.h>
#include <kf/game/magic.h>
#include <kf/lib/enum.h>
#include <kf/lib/types.h>
#include <psyq/sdk.h>
#include <kf/lib/null.h>

enum {
    EFFECT_COLLISION_HEIGHT_MASK = 0xfff
};

AudioPlaybackResult effect_play_spatial_sound(EffectRecord *effect, s32 sound)
{
    return audio_play_spatial_range(sound, &effect->position,
        EFFECT_SPATIAL_VOLUME, EFFECT_SPATIAL_MAX_DISTANCE,
        EFFECT_SPATIAL_ATTENUATION_DISTANCE, 0);
}

KF_ENUM_PARAM(CollisionHitFlags, s32) effect_probe_collision_by_type(const VECTOR *position, s32 radius,
    s32 height_flags)
{
    EffectRecord *record = effect_status.current_record;
    s32 y;
    if (record->cooldown == 0) {
        y = position->vy + ((height_flags & EFFECT_COLLISION_HEIGHT_MASK) >> 1);
        switch (record->type & EFFECT_TARGET_MASK) {
        case EFFECT_TARGET_ACTORS:
            return collision_query_world(position->vx, y, position->vz, radius,
                height_flags, COLLISION_QUERY_SHAPES | COLLISION_QUERY_ACTORS |
                                  COLLISION_QUERY_MAP_OBJECTS);
        case EFFECT_TARGET_PLAYER:
            return collision_query_world(position->vx, y, position->vz, radius,
                height_flags, COLLISION_QUERY_SHAPES | COLLISION_QUERY_MAP_OBJECTS |
                                  COLLISION_QUERY_PLAYER);
        case EFFECT_TARGET_ACTORS_AND_PLAYER:
            return collision_query_world(position->vx, y, position->vz, radius,
                height_flags, COLLISION_QUERY_SHAPES | COLLISION_QUERY_ACTORS |
                                  COLLISION_QUERY_MAP_OBJECTS | COLLISION_QUERY_PLAYER);
        case EFFECT_TARGET_SHAPES_ONLY:
            return collision_query_world(position->vx, y, position->vz, radius,
                height_flags, COLLISION_QUERY_SHAPES);
        default:
            break;
        }
    } else {
        record->cooldown--;
        return COLLISION_HIT_NONE;
    }
}

enum {
    EFFECT_FIXED_MAGIC_POWER = 5
};

void effect_dispatch_magic_impact(KF_ENUM_PARAM(CollisionHitFlags, s32) kind,
                                  KF_ENUM_PARAM(ActorDamageFlags, s32) source_flags,
                                  s32 radius, u16 power,
                                  u8 damage_multiplier_tenths, u16 damage_component_0, u16 damage_component_1, u16 damage_component_2,
                                  u16 magic_04, u16 damage_component_3, u16 damage_component_4, u16 damage_component_5,
                                  u16 damage_component_6, u16 damage_component_7, const VECTOR *position)
{
    CollisionHitFlags options = kind & COLLISION_IMPACT_OPTION_MASK;
    kind &= ~COLLISION_IMPACT_OPTION_MASK;

    if (kind == COLLISION_HIT_PLAYER) {
        player_apply_damage(damage_component_0, damage_component_1, damage_component_2, magic_04,
                      damage_component_3, damage_component_4, damage_component_5, damage_component_6,
                      damage_component_7, radius, damage_multiplier_tenths, position);
    } else if (kind == COLLISION_HIT_ACTOR) {
        s32 actor_index = pl_ext_7540.collision_cache.actor_index;
        Actor *actor = &actor_status.actors[actor_index];
        TargetGroup *group = &actor_status.target_groups[actor->group_index];

        if (position != NULL) {
            s32 angle = vector_xz_to_angle(
                actor->position.vx - position->vx,
                actor->position.vz - position->vz);
            if (!angle_within_tolerance(actor->rotation.y, angle + ANGLE_HALF_TURN,
                                        group->actor_facing_tolerance)) {
                return;
            }
        }

        source_flags &= ACTOR_DAMAGE_SOURCE_MASK;
        if ((options & COLLISION_IMPACT_COUNTS_AS_PHYSICAL) != COLLISION_HIT_NONE) {
            source_flags |= ACTOR_DAMAGE_PHYSICAL;
        } else {
            source_flags |= ACTOR_DAMAGE_MAGIC;
        }
        actor_apply_magic_to_actor(pl_ext_7540.collision_cache.actor_index, power, damage_component_0,
                      damage_component_1, damage_component_2, damage_component_3, damage_component_4, damage_component_5,
                      damage_component_6, damage_component_7, radius, source_flags, position);
        if ((options & COLLISION_IMPACT_HOLD_ACTOR_ANIMATION) != COLLISION_HIT_NONE) {
            actor->flags |= ACTOR_FLAG_EFFECT_ANIMATION_HOLD;
        }
    }
}

int effect_magic_power(EffectRecord *effect)
{
    if ((effect->type & EFFECT_USE_PLAYER_MAGIC) != EFFECT_TYPE_NONE) {
        return cur_avatar_status.magic;
    }
    return EFFECT_FIXED_MAGIC_POWER;
}

void effect_apply_current_magic(KF_ENUM_PARAM(CollisionHitFlags, s32) kind, s32 radius,
                                const VECTOR *position)
{
    EffectRecord *record = effect_status.current_record;
    const MagicRecord *magic = effect_status.current_magic;
    u16 power = effect_magic_power(record);

    /* Actor damage keeps only the effect type's source-class bits. */
    effect_dispatch_magic_impact(kind, KF_ENUM_DECODE(KF_ENUM_PROMOTED(ActorDamageFlags),
                                                      KF_ENUM_ENCODE(u8, record->type)),
                  radius, power, record->damage_multiplier_tenths,
                  magic->damage_components[0], magic->damage_components[1], magic->damage_components[2],
                  magic->player_status_flags, magic->damage_components[3], magic->damage_components[4],
                  magic->damage_components[5], magic->damage_components[6], magic->damage_components[7],
                  position);
}

void effect_apply_current_magic_backstep(KF_ENUM_PARAM(CollisionHitFlags, s32) kind)
{
    const EffectRecord *record = effect_status.current_record;
    VECTOR position;

    position.vx = record->position.vx - (record->direction.vx << 3);
    position.vy = record->position.vy - (record->direction.vy << 3);
    position.vz = record->position.vz - (record->direction.vz << 3);
    effect_apply_current_magic(kind, 5000, &position);
}

void effect_apply_radial_magic_damage(VECTOR *position, s32 start, s32 end,
                                      s32 mode, s32 falloff, s32 scale_and_flags)
{
    EffectRecord *record = effect_status.current_record;
    const MagicRecord *magic = effect_status.current_magic;

    if ((record->type & EFFECT_TARGET_PLAYER) != EFFECT_TYPE_NONE) {
        player_apply_radial_damage(position, start, end, mode, falloff,
                      magic->damage_components[0], magic->damage_components[1], magic->damage_components[2],
                      magic->player_status_flags, magic->damage_components[3], magic->damage_components[4],
                      magic->damage_components[5], magic->damage_components[6], magic->damage_components[7],
                      scale_and_flags, record->damage_multiplier_tenths);
    }
    if ((record->type & EFFECT_TARGET_ACTORS) != EFFECT_TYPE_NONE) {
        u16 power = effect_magic_power(record);

        actor_apply_area_magic(position, start, end, mode, falloff,
                      power, magic->damage_components[0],
                      magic->damage_components[1], magic->damage_components[2], magic->damage_components[3],
                      magic->damage_components[4], magic->damage_components[5], magic->damage_components[6],
                      magic->damage_components[7], scale_and_flags, KF_ENUM_DECODE(KF_ENUM_PROMOTED(ActorDamageFlags),
                          KF_ENUM_ENCODE(u8, record->type & EFFECT_SOURCE_MASK)) | ACTOR_DAMAGE_MAGIC);
    }
}

void effect_sample_rotated_vertex(EffectRecord *record, s32 mode, VECTOR *output, const SVECTOR *scale)
{
    struct EulerAngles angles;
    SVECTOR offset;

    animation_sample_vertex(KF_ENUM_ENCODE(u8, record->render_id) + 40, record->animation_clip,
                  record->animation_phase_q12, mode, &offset);
    offset.vx = offset.vx * scale->vx >> FIXED12_BITS;
    offset.vy = offset.vy * scale->vy >> FIXED12_BITS;
    offset.vz = offset.vz * scale->vz >> FIXED12_BITS;

    angles.x = record->rotation.vx;
    angles.y = record->rotation.vy + ANGLE_HALF_TURN;
    angles.z = record->rotation.vz;
    vector_rotate_yxz(&angles, &offset, output);
}

void effect_sample_world_vertex(EffectRecord *record, s32 mode, VECTOR *position, const SVECTOR *scale)
{
    effect_sample_rotated_vertex(record, mode, position, scale);
    addVector(position, &record->position);
}
