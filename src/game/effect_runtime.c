#include <kf/game/audio.h>
#include <kf/game/effect.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/null.h>
#include <kf/lib/math.h>
#include <kf/game/animation.h>
#include <kf/game/actor.h>
#include <kf/game/player.h>
#include <psyq/libc.h>
#include <kf/game/asset.h>

u32 effect_trail_next_slot = 0;

static SVECTOR effect_zero_direction = {
    0, 0, 0, 0
};

s32 effect_k102_sound_cooldown_time;

EffectState effect_status;

SVECTOR effects_collision_motion_vel;

/* Unreferenced: retail reserves an exported COMMON slot here that no retail
 * code reads or writes. Its type, purpose and original spelling are unknown;
 * the name fits PSYLINK's bucket order. */
u8 unused_qword_801c7fb4[8];

EffectTrailRow effect_trails_table[4][24];

enum {
    EFFECT_SPATIAL_VOLUME = 110,
    EFFECT_SPATIAL_MAX_DISTANCE = 0x6d60,
    EFFECT_SPATIAL_ATTENUATION_DISTANCE = 0x7148,
    EFFECT_COLLISION_HEIGHT_MASK = 0xfff,
    EFFECT_ANIMATION_PHASE_MASK = FIXED12_ONE - 1
};

/* Fixed-point scale factors in Q12 (FIXED12_ONE is 1.0). */
enum {
    EFFECT_SCALE_ONE_SIXTEENTH = FIXED12_ONE / 16,
    EFFECT_SCALE_ONE_EIGHTH = FIXED12_ONE / 8,
    EFFECT_SCALE_ONE_QUARTER = FIXED12_ONE / 4,
    EFFECT_SCALE_ONE_HALF = FIXED12_ONE / 2,
    EFFECT_SCALE_THREE_QUARTERS = 3 * FIXED12_ONE / 4,
    EFFECT_SCALE_ONE_AND_HALF = 3 * FIXED12_ONE / 2,
    EFFECT_SCALE_DOUBLE = 2 * FIXED12_ONE,
    EFFECT_SCALE_QUADRUPLE = 4 * FIXED12_ONE,
    EFFECT_SPAWN_AMPLITUDE_QUARTER = FIXED12_ONE / 4,
    EFFECT_SPAWN_AMPLITUDE_DOUBLE = 2 * FIXED12_ONE,
    EFFECT_SPAWN_AMPLITUDE_QUADRUPLE = 4 * FIXED12_ONE,
    EFFECT_RADIAL_DAMAGE_UNIT_SCALE = FIXED12_ONE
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

EffectRecord *effect_pool_find_free(void)
{
    EffectRecord *record = effect_status.records;
    u16 i = EFFECT_CAPACITY;

    do {
        if (record->type == EFFECT_SLOT_FREE) {
            return record;
        }
        record++;
    } while (--i != 0);
    return NULL;
}

void effect_pool_initialize_scaled(EffectRecord *record, EffectRenderId render_id, u16 scale)
{
    record->render_flags = EFFECT_RENDER_VISIBLE | EFFECT_RENDER_IDENTITY_TRANSFORM;
    record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
    record->base_render_id = render_id;
    record->render_id = render_id;
    record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
    record->lighting_override_index = LIGHTING_SCALED_EFFECT;
    record->lighting_blend_q12 = FIXED12_ONE;
    record->scale_z = scale;
    record->scale_y = scale;
    record->scale_x = scale;
}

void effect_pool_initialize_fixed(EffectRecord *record, EffectRenderId render_id)
{
    record->render_flags = EFFECT_RENDER_ALWAYS_VISIBLE | EFFECT_RENDER_SCREEN_SPACE;
    record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
    record->base_render_id = render_id;
    record->render_id = render_id;
    record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
    record->lighting_override_index = LIGHTING_EFFECT;
    record->lighting_blend_q12 = FIXED12_ONE;
    record->scale_y = EFFECT_SCALE_ONE_SIXTEENTH;
    record->scale_z = EFFECT_SCALE_ONE_SIXTEENTH;
    record->scale_x = EFFECT_SCALE_ONE_SIXTEENTH;
    record->position.vx = 160;
    record->position.vy = 120;
    record->rotation.vz = 0;
    record->rotation.vy = 0;
    record->rotation.vx = 0;
    record->position.vz = 0;
}

/* Sound ids for effect_play_spatial_sound and audio_play_sound, named by the
 * effect kind that plays them. */
enum {
    EFFECT_SOUND_KIND_1 = 0x1b,
    EFFECT_SOUND_KIND_2 = 0x1e,
    EFFECT_SOUND_KIND_3 = 0x1f,
    EFFECT_SOUND_KIND_4 = 0x20,
    EFFECT_SOUND_KIND_5 = 0x21,
    EFFECT_SOUND_KIND_6 = 0x22,
    EFFECT_SOUND_KIND_7 = 0x23,
    EFFECT_SOUND_KIND_9 = 0x26,
    EFFECT_SOUND_KIND_10 = 0x27,
    EFFECT_SOUND_KIND_10_TARGETING = 0x17,
    EFFECT_SOUND_KIND_12_START = 0x29,
    EFFECT_SOUND_KIND_12_CHILD = 0x18,
    EFFECT_SOUND_KIND_13 = 0x2a,
    EFFECT_SOUND_KIND_14_19 = 0x2b,
    EFFECT_SOUND_KIND_16 = 0x2b,
    EFFECT_SOUND_KIND_23 = 0x26,
    EFFECT_SOUND_KIND_33_53 = 0x21,
    EFFECT_SOUND_KIND_34 = 0x20,
    EFFECT_SOUND_KIND_38_39 = 0x20,
    EFFECT_SOUND_KIND_40 = 0x32,
    EFFECT_SOUND_KIND_45 = 0x17,
    EFFECT_SOUND_KIND_50 = 0x18,
    EFFECT_SOUND_KIND_100 = 0x29,
    EFFECT_SOUND_KIND_100_MISS = 0x18,
    EFFECT_SOUND_KIND_102_PRIMARY = 0xec,
    EFFECT_SOUND_KIND_102_FALLBACK = 0xef,
    EFFECT_SOUND_KIND_103 = 0x28,
    EFFECT_SOUND_KIND_103_SPAWN = 0x17,
    EFFECT_SOUND_KIND_106 = 0x24,
    EFFECT_SOUND_KIND_106_HIT = 0x25,
    EFFECT_SOUND_KIND_111 = 0x21,
    EFFECT_SOUND_KIND_113 = 0x17,
    EFFECT_SOUND_KIND_113_115 = 0x29,
    EFFECT_SOUND_KIND_115 = 0x18,
    EFFECT_SOUND_KIND_118 = 0x20,
    EFFECT_SOUND_KIND_120 = 0x21,
    EFFECT_SOUND_KIND_120_BURST = 0x18,
    EFFECT_SOUND_KIND_121 = 0x28
};

/* updates_remaining lifetimes and the kind-4 scale set directly in the
 * constructor. */
enum {
    EFFECT_KIND_4_UPDATES = 0x2d,
    EFFECT_KIND_4_SCALE = 0x32c8,
    EFFECT_KIND_118_UPDATES = 0x23
};

/* record->phase set for every newly constructed effect record. */
enum {
    EFFECT_PHASE_INITIAL = 0,
};

/* record->phase of a EFFECT_KIND_ATTACHED_RELEASE record. */
enum {
    EFFECT_KIND23_PHASE_FLIGHT = 0,
    EFFECT_KIND23_PHASE_ATTACHED = 9,
};

/* record->phase of a EFFECT_KIND_HOMING_DROP record. Spawned records start at 2
 * and skip the first two gravity ticks; the meaning of phases 0 to 3 is not
 * verified. */
enum {
    EFFECT_KIND100_PHASE_PRE_HOMING_DROP = 2,
};

EffectRecord *effect_construct_record(u8 damage_multiplier_tenths, EffectType type, EffectKind kind,
                                      const VECTOR *position,
                                      const SVECTOR *direction, ...)
{
    EffectRecord *record;
    s32 length_squared;
    u16 third_parameter;
    /* O32 stacks the fifth argument; optional words follow its home slot. */
    s32 *va = (s32 *)&direction;

    record = effect_pool_find_free();

    if (record != NULL) {
        record->type = type;
        record->kind = kind;
        if (position != NULL) {
            record->position = *position;
        }
        record->map_layer_mask = MAP_LAYER_BOTH;
        if (direction != NULL) {
            record->direction = *direction;
        } else {
            record->direction.vz = 0;
            record->direction.vy = 0;
            record->direction.vx = 0;
        }
        record->phase = EFFECT_PHASE_INITIAL;
        record->damage_multiplier_tenths = damage_multiplier_tenths;
        record->scale_z = FIXED12_ONE;
        record->scale_y = FIXED12_ONE;
        record->scale_x = FIXED12_ONE;
        record->rotation.vz = 0;
        record->rotation.vy = 0;
        record->rotation.vx = 0;
        record->animation_phase_q12 = 0;
        record->zeroed_on_construct = 0;
        record->render_flags = EFFECT_RENDER_VISIBLE;
        if ((record->type & EFFECT_USE_PLAYER_MAGIC) != EFFECT_TYPE_NONE &&
            cur_avatar_status.death_state == PLAYER_REACTION_MAP_OBJECT_FOLLOW) {
            record->cooldown = 8;
        } else {
            record->cooldown = 1;
        }
        record->lighting_override_index = LIGHTING_NONE;
        record->render_queue_mode = RENDER_QUEUE_TEXTURED;
        record->updates_remaining = -1;
        length_squared = (s32)record->direction.vx * record->direction.vx +
            (s32)record->direction.vy * record->direction.vy +
            (s32)record->direction.vz * record->direction.vz;
        record->lighting_blend_q12 = 0;
        if (length_squared >= 810001) {
            record->midpoint_collision_enabled = TRUE;
        } else {
            record->midpoint_collision_enabled = FALSE;
        }

        switch (record->kind) {
        case EFFECT_KIND_GROUND_GROWTH_SCATTER:
        case EFFECT_KIND_GROUND_GROWTH_SCATTER_WEAPON:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_GROUND_GROWTH_SCATTER, EFFECT_SCALE_ONE_AND_HALF);
            record->updates_remaining = 50;
            record->midpoint_collision_enabled = TRUE;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_7);
            break;
        case EFFECT_KIND_GROUND_GROWTH_LARGE:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_PLAYER_HOMING, EFFECT_SCALE_ONE_AND_HALF);
            record->updates_remaining = 50;
            break;
        case EFFECT_KIND_SPINNING_PROJECTILE:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_SPINNING_PROJECTILE;
            record->render_id = EFFECT_MODEL_SPINNING_PROJECTILE;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = EFFECT_KIND_4_UPDATES;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            record->scale_z = EFFECT_KIND_4_SCALE;
            record->scale_y = EFFECT_KIND_4_SCALE;
            record->scale_x = EFFECT_KIND_4_SCALE;
            record->midpoint_collision_enabled = TRUE;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_4);
            break;
        case EFFECT_KIND_BOUNCE_FADE_SMALL:
            record->scale_z = EFFECT_SCALE_ONE_HALF;
            record->scale_y = EFFECT_SCALE_ONE_HALF;
            record->scale_x = EFFECT_SCALE_ONE_HALF;
        /* fall through */
        case EFFECT_KIND_BOUNCE_FADE:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_BOUNCE_FADE;
            record->render_id = EFFECT_MODEL_BOUNCE_FADE;
            record->cache_tail.payload.bounce_fade.collision_stage = EFFECT_STAGE_TRAVEL;
            record->updates_remaining = 70;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_1);
            break;
        case EFFECT_KIND_RADIAL_HAZARD:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_RADIAL_HAZARD;
            record->render_id = EFFECT_MODEL_RADIAL_HAZARD;
            record->cache_tail.payload.bounce_fade.collision_stage = EFFECT_STAGE_TRAVEL;
            record->updates_remaining = 70;
            record->scale_z = 600;
            record->scale_y = 600;
            record->scale_x = 600;
            record->cache_tail.payload.radial_hazard.stage = EFFECT_STAGE_TRAVEL;
            break;
        case EFFECT_KIND_RADIAL_HAZARD_ZERO_SCALE:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_RADIAL_PULSE;
            record->render_id = EFFECT_MODEL_RADIAL_PULSE;
            record->cache_tail.payload.radial_hazard.stage = EFFECT_STAGE_TRAVEL;
            record->updates_remaining = 70;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            break;
        case EFFECT_KIND_FALLING_DROP_EMITTER:
        {
            u16 value = va[1];
            record->render_flags = EFFECT_RENDER_HIDDEN;
            record->updates_remaining = 50;
            record->cache_tail.payload.falling_drop_emitter.actor_index = value;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_111);
            break;
        }
        case EFFECT_KIND_GROUND_GROWTH:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_PLAYER_HOMING, FIXED12_ONE);
            record->updates_remaining = 50;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_13);
            break;
        case EFFECT_KIND_FALLING_DROP:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_PARTICLE, EFFECT_SCALE_ONE_EIGHTH);
            record->updates_remaining = 50;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            break;
        case EFFECT_KIND_SPINNING_DESCENT:
        {
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_IMPACT_ORB;
            record->render_id = EFFECT_MODEL_IMPACT_ORB;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = 45;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vz = rand() >> RANDOM_ANGLE_SHIFT;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            break;
        }
        case EFFECT_KIND_VERTEX_SWARM:
        {
            EffectVertexSwarmFanout *fanout = &record->cache_tail.payload.vertex_swarm;
            u8 parameter;

            record->render_flags = EFFECT_RENDER_HIDDEN;
            parameter = va[1];
            record->updates_remaining = 70;
            fanout->actor_index = parameter;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_5);
            break;
        }
        case EFFECT_KIND_VERTEX_SWARM_PARTICLE:
        {
            EffectVertexSwarmParticleAttachment *attachment =
                &record->cache_tail.payload.vertex_swarm_particle;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_PARTICLE, FIXED12_ONE);
            record->rotation.vz = rand();
            record->direction.vx += (rand() >> 9) - 32;
            record->direction.vy += (rand() >> 9) - 32;
            record->direction.vz += (rand() >> 9) - 32;
            attachment->parent_index = va[1];
            attachment->actor_index = va[2];
            attachment->vertex_index = va[3];
            record->updates_remaining = 70;
            break;
        }
        case EFFECT_KIND_HOMING:
        {
            EffectHomingTarget *target = &record->cache_tail.payload.homing;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_PROJECTILE, FIXED12_ONE);
            record->direction.vx += (rand() >> 8) - 64;
            record->direction.vy += (rand() >> 8) - 64;
            record->direction.vz += (rand() >> 8) - 64;
            target->actor_index = va[1];
            record->updates_remaining = 100;
            record->cooldown = 3;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_9);
            break;
        }
        case EFFECT_KIND_PLAYER_HOMING_FAST:
        {
            s32 random_z;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_PLAYER_HOMING, EFFECT_SCALE_DOUBLE);
            record->direction.vx += (rand() >> 8) - 64;
            record->direction.vy += (rand() >> 8) - 64;
            random_z = rand();
            record->updates_remaining = 100;
            record->cooldown = 3;
            record->direction.vz += (random_z >> 8) - 64;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_33_53);
            break;
        }
        case EFFECT_KIND_PLAYER_HOMING:
        {
            s32 random_z;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_PLAYER_HOMING, FIXED12_ONE);
            record->direction.vx += (rand() >> 8) - 64;
            record->direction.vy += (rand() >> 8) - 64;
            random_z = rand();
            record->updates_remaining = 100;
            record->cooldown = 3;
            record->direction.vz += (random_z >> 8) - 64;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_33_53);
            break;
        }
        case EFFECT_KIND_RING_WAVE_BURST:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_PROJECTILE, EFFECT_SCALE_DOUBLE);
            record->direction.vy -= 100;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_106);
            record->updates_remaining = 100;
            break;
        case EFFECT_KIND_RING_WAVE:
        {
            EffectRingWaveState *kind8 =
                &record->cache_tail.payload.ring_wave;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_PROJECTILE, FIXED12_ONE);
            kind8->parent_index = va[1];
            kind8->vertical_step = va[2];
            record->updates_remaining = 50;
            break;
        }
        case EFFECT_KIND_ACTOR_TURRET:
        {
            EffectActorTurretTargeting *targeting =
                &record->cache_tail.payload.actor_turret;
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_ACTOR_TURRET;
            record->render_id = EFFECT_MODEL_ACTOR_TURRET;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 3000;
            record->scale_y = 3000;
            record->scale_x = 3000;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            targeting->emissions_remaining = 0;
            record->updates_remaining = 150;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_10);
            break;
        }
        case EFFECT_KIND_HOLDING_TRAIL:
        {
            const SVECTOR *angles;
            EffectTrailRow *rows;
            s32 index;
            u32 slot;

            record->render_flags = EFFECT_RENDER_HIDDEN;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_HOLDING_TRAIL;
            record->render_id = EFFECT_MODEL_HOLDING_TRAIL;
            record->scale_z = FIXED12_ONE;
            record->scale_y = FIXED12_ONE;
            record->scale_x = FIXED12_ONE;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            slot = effect_trail_next_slot;
            rows = record->cache_tail.payload.trail.rows = effect_trails_table[slot];
            effect_trail_next_slot = (slot + 1) & 3;
            for (index = 23; index != -1; index--, rows++) {
                rows->position = record->position;
                rows->rotation = record->rotation;
            }
            record->cache_tail.payload.trail.frame_index = 0;
            record->cache_tail.payload.trail.phase_counter = 0;
            record->updates_remaining = 150;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_6);
            break;
        }
        case EFFECT_KIND_HOLDING_TRAIL_SEGMENT:
        {
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_HOLDING_TRAIL_SEGMENT;
            record->render_id = EFFECT_MODEL_HOLDING_TRAIL_SEGMENT;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = FIXED12_ONE;
            record->scale_y = FIXED12_ONE;
            record->scale_x = FIXED12_ONE;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            break;
        }
        case EFFECT_KIND_DROP_THEN_SHRINK_ALT_MODEL:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_DROP_THEN_SHRINK_ALT, FIXED12_ONE);
            record->updates_remaining = 100;
            record->cache_tail.payload.drop_then_shrink.remaining = va[1];
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_121);
            break;
        case EFFECT_KIND_DROP_THEN_SHRINK:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_DROP_THEN_SHRINK, FIXED12_ONE);
            record->updates_remaining = 100;
            record->cache_tail.payload.drop_then_shrink.remaining = va[1];
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_103);
            break;
        case EFFECT_KIND_PULSE_COLUMN_ALT_MODEL:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_PULSE_COLUMN_ALT, FIXED12_ONE);
            record->scale_y = va[1];
            record->updates_remaining = 15;
            break;
        case EFFECT_KIND_PULSE_COLUMN:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_COLUMN, FIXED12_ONE);
            record->scale_y = va[1];
            record->updates_remaining = 15;
            break;
        case EFFECT_KIND_GROWING_SHOCK_ALT_MODEL:
        {
            s32 value;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_STEPPED_BURST_ALT;
            record->base_render_id = render_id;
            record->render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            value = va[1];
            record->cache_tail.payload.scale_step_argument.scale_step = value / 4;
            break;
        }
        case EFFECT_KIND_GROWING_SHOCK:
        {
            s32 value;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_STEPPED_BURST;
            record->base_render_id = render_id;
            record->render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            value = va[1];
            record->cache_tail.payload.scale_step_argument.scale_step = value / 4;
            break;
        }
        case EFFECT_KIND_IMPACT_BURST_SMALL:
        case EFFECT_KIND_IMPACT_BURST_LARGE:
        {
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_IMPACT_BURST;
            record->render_id = EFFECT_MODEL_IMPACT_BURST;
            record->updates_remaining = EFFECT_KIND_118_UPDATES;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_118);
            break;
        }
        case EFFECT_KIND_RADIAL_GROWTH_SMALL:
        case EFFECT_KIND_RADIAL_GROWTH_LARGE:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_RADIAL_PULSE;
            record->render_id = EFFECT_MODEL_RADIAL_PULSE;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            break;
        case EFFECT_KIND_EXPANDING_RING:
        {
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_EXPANDING_RING;
            record->render_id = EFFECT_MODEL_EXPANDING_RING;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_x = 0;
            record->cache_tail.payload.expanding_ring.max_scale = va[1];
            record->cache_tail.payload.expanding_ring.scale_step = va[2];
            third_parameter = va[3];
            record->cache_tail.payload.expanding_ring.radial_damage_parameter = third_parameter;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_2);
            break;
        }
        case EFFECT_KIND_SPINNING_SCALE_BURST:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_RADIAL_BURST;
            record->render_id = EFFECT_MODEL_RADIAL_BURST;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            break;
        case EFFECT_KIND_RELAY_SEEKER:
        {
            EffectRelaySeekerAim *aim =
                &record->cache_tail.payload.relay_seeker;
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_AIMED_MISSILE;
            record->render_id = EFFECT_MODEL_AIMED_MISSILE;
            record->lighting_override_index = LIGHTING_RELAY_SEEKER;
            record->lighting_blend_q12 = FIXED12_ONE;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->scale_z = 30000;
            record->scale_y = 30000;
            record->scale_x = 30000;
            aim->max_length = va[2];
            aim->scale = va[3];
            aim->turn_step = va[4];
            aim->close_scale = va[5];
            record->updates_remaining = va[6];
            break;
        }
        case EFFECT_KIND_HOMING_DROP:
        {
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_AIMED_MISSILE;
            record->render_id = EFFECT_MODEL_AIMED_MISSILE;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vy += (rand() >> 7) - 128;
            record->rotation.vx += (rand() >> 7) - 128;
            record->rotation.vz = 0;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_100);
            break;
        }
        case EFFECT_KIND_DELAYED_BURST:
        {
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_STEPPED_BURST;
            record->render_id = EFFECT_MODEL_STEPPED_BURST;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            record->cache_tail.payload.delayed_burst.ticks_remaining = va[1];
            break;
        }
        case EFFECT_KIND_TRIPLE_BURST_LINEAR:
        case EFFECT_KIND_TRIPLE_BURST_SEEKER:
        {
            const SVECTOR *angles;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_IMPACT_ORB;
            record->render_id = EFFECT_MODEL_IMPACT_ORB;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = 45;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->scale_z = 5000;
            record->scale_y = 5000;
            record->scale_x = 5000;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_113_115);
            break;
        }
        case EFFECT_KIND_LINKED_COLUMN:
        {
            EffectLinkedColumnState *kind46 = &record->cache_tail.payload.linked_column;
            u8 parameter;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_COLUMN, FIXED12_ONE);
            record->scale_y = 0;
            kind46->phase = EFFECT_STAGE_TRACK;
            parameter = va[1];
            record->direction.vy = 0;
            kind46->linked_effect_index = parameter;
            break;
        }
        case EFFECT_KIND_RADIAL_GROWTH:
        {
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_STEPPED_BURST_ALT;
            record->render_id = EFFECT_MODEL_STEPPED_BURST_ALT;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_45);
            record->cache_tail.payload.scale_step_argument.scale_step = va[1];
            break;
        }
        case EFFECT_KIND_HIDDEN_GROWTH_TRAIL:
            record->render_flags = EFFECT_RENDER_HIDDEN;
            record->updates_remaining = 20;
            break;
        case EFFECT_KIND_ACTOR_SEEK_GROWTH:
            record->base_render_id = EFFECT_MODEL_ACTOR_SEEK_GROWTH;
            record->render_id = EFFECT_MODEL_ACTOR_SEEK_GROWTH;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = 50;
            {
                const SVECTOR *angles;

                angles = (const SVECTOR *)va[1];
                record->rotation = *angles;
                record->cache_tail.payload.collision_latch.impact_handled = 0;
                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_34);
            }
            break;
        case EFFECT_KIND_FLAT_SHOT:
        {
            const SVECTOR *angles;

            record->base_render_id = EFFECT_MODEL_FLAT_SHOT;
            record->render_id = EFFECT_MODEL_FLAT_SHOT;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = 50;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_40);
            break;
        }
        case EFFECT_KIND_SPRAY_BURST:
        case EFFECT_KIND_SPRAY_SEEKER:
        {
            const SVECTOR *angles;
            s32 random_x;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_SPRAY;
            record->render_id = EFFECT_MODEL_SPRAY;
            record->updates_remaining = 50;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vy += (rand() >> 6) - 256;
            random_x = rand();
            record->rotation.vz = 0;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            record->scale_z = EFFECT_SCALE_DOUBLE;
            record->scale_y = EFFECT_SCALE_DOUBLE;
            record->scale_x = EFFECT_SCALE_DOUBLE;
            record->rotation.vx += (random_x >> 6) - 256;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_38_39);
            break;
        }
        case EFFECT_KIND_SPINNING_LEVEL:
        {
            const SVECTOR *angles;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_SPINNING_LEVEL;
            record->base_render_id = render_id;
            record->render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = 45;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_34);
            break;
        }
        case EFFECT_KIND_SPINNING_LEVEL_ALT_MODEL:
        {
            const SVECTOR *angles;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_SPINNING_LEVEL_ALT;
            record->base_render_id = render_id;
            record->render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->updates_remaining = 45;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->cache_tail.payload.collision_latch.impact_handled = 0;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_34);
            break;
        }
        case EFFECT_KIND_CHARGED_BURST:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->base_render_id = EFFECT_MODEL_RADIAL_BURST;
            record->render_id = EFFECT_MODEL_RADIAL_BURST;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            record->cache_tail.payload.charged_burst.stage = EFFECT_STAGE_CHARGE;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_50);
            break;
        case EFFECT_KIND_PARTICLE:
        {
            EffectParticleMotion *motion =
                &record->cache_tail.payload.particle;
            s32 scale = va[1];
            KF_ENUM_PROMOTED(EffectRenderId) render_id =
                KF_ENUM_DECODE(KF_ENUM_PROMOTED(EffectRenderId), va[4]);

            effect_pool_initialize_scaled(record, render_id, scale);
            motion->scale_step = *(u16 *)(va + 2);
            record->updates_remaining = *(u16 *)(va + 3);
            motion->vertical_step = *(u16 *)(va + 5);
            break;
        }
        case EFFECT_KIND_LOWER_BOUND_RIPPLE:
        {
            u16 scale;
            s32 volume;
            s16 slot;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_LOWER_BOUND_RIPPLE;
            record->render_id = EFFECT_MODEL_LOWER_BOUND_RIPPLE;
            record->scale_y = 0;
            scale = va[1];
            record->scale_z = scale;
            record->scale_x = scale;
            record->cache_tail.payload.lower_bound_ripple.amplitude = va[2];
            if ((s32)(effect_k102_sound_cooldown_time - cdrom_ctl.state.frame_count) >= 0) {
                break;
            }
            effect_k102_sound_cooldown_time = cdrom_ctl.state.frame_count + 30;
            volume = record->cache_tail.payload.lower_bound_ripple.amplitude / 90;
            if (volume >= 128) {
                volume = 127;
            }
            slot = sound_status.voices.params[236].vab_slot_index;
            if (slot != AUDIO_VAB_SLOT_NONE && sound_status.vab_slots[slot].vab_id != AUDIO_VAB_ID_NONE &&
                sound_status.vab_slots[slot].vab_id != AUDIO_VAB_ID_STREAM_PENDING) {
                audio_play_spatial_range(EFFECT_SOUND_KIND_102_PRIMARY, &record->position, volume, 28000,
                                     EFFECT_SPATIAL_ATTENUATION_DISTANCE, 0);
                break;
            }
            slot = sound_status.voices.params[239].vab_slot_index;
            if (slot != AUDIO_VAB_SLOT_NONE && sound_status.vab_slots[slot].vab_id != AUDIO_VAB_ID_NONE &&
                sound_status.vab_slots[slot].vab_id != AUDIO_VAB_ID_STREAM_PENDING) {
                audio_play_spatial_range(EFFECT_SOUND_KIND_102_FALLBACK, &record->position, volume, 28000,
                                     EFFECT_SPATIAL_ATTENUATION_DISTANCE, 0);
            }
            break;
        }
        case EFFECT_KIND_DEFENSE_BOOST:
            effect_pool_initialize_fixed(record, EFFECT_MODEL_DEFENSE_BOOST);
            break;
        case EFFECT_KIND_ATTACK_BOOST:
            effect_pool_initialize_fixed(record, EFFECT_MODEL_ATTACK_BOOST);
            break;
        case EFFECT_KIND_HEAL:
            record->render_flags = EFFECT_RENDER_HIDDEN;
            record->updates_remaining = 8;
            audio_play_sound(EFFECT_SOUND_KIND_16, 120);
            break;
        case EFFECT_KIND_CURE_POISON:
        case EFFECT_KIND_HEAL_AND_CURE:
            record->render_flags = EFFECT_RENDER_HIDDEN;
            record->updates_remaining = 16;
            audio_play_sound(EFFECT_SOUND_KIND_14_19, 120);
            break;
        case EFFECT_KIND_GRAVITY_SHOT:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_GRAVITY_SHOT, FIXED12_ONE);
            record->cooldown = 3;
            record->updates_remaining = 30;
            record->direction.vx += (rand() >> 9) - 32;
            record->direction.vy += (rand() >> 9) - 32;
            record->direction.vz += (rand() >> 9) - 32;
            break;
        case EFFECT_KIND_DROP_FROM_ABOVE_BURST:
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
            record->base_render_id = EFFECT_MODEL_RADIAL_BURST;
            record->render_id = EFFECT_MODEL_RADIAL_BURST;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->lighting_blend_q12 = FIXED12_ONE;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_3);
            break;
        case EFFECT_KIND_DROP_FROM_ABOVE:
        {
            VECTOR candidate_position;

            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->base_render_id = EFFECT_MODEL_DROP_FROM_ABOVE;
            record->render_id = EFFECT_MODEL_DROP_FROM_ABOVE;
            record->updates_remaining = 45;
            record->cache_tail.payload.drop_from_above.origin_y = record->position.vy;
            candidate_position.vx = record->position.vx + (rand() >> 5) - 512;
            candidate_position.vz = record->position.vz + (rand() >> 5) - 512;
            if (collision_query_shapes_with_layer_sample(candidate_position.vx, record->position.vy,
                          candidate_position.vz, 10, 10) != COLLISION_HIT_NONE) {
                candidate_position.vx = record->position.vx;
                candidate_position.vz = record->position.vz;
            }
            record->position.vx = candidate_position.vx - 2730;
            record->position.vz = candidate_position.vz - 2730;
            record->position.vy -= 16384;
            record->direction.vx = 100;
            record->direction.vy = 600;
            record->direction.vz = 100;
            record->scale_z = EFFECT_SCALE_QUADRUPLE;
            record->scale_y = EFFECT_SCALE_QUADRUPLE;
            record->scale_x = EFFECT_SCALE_QUADRUPLE;
            break;
        }
        case EFFECT_KIND_ARROW_VARIANT:
        {
            const SVECTOR *angles;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_ARROW_VARIANT;
            record->base_render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->lighting_override_index = LIGHTING_NONE;
            record->render_id = record->base_render_id;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vz = 0;
            record->cache_tail.payload.ballistic.age = 0;
            break;
        }
        case EFFECT_KIND_BOLT_VARIANT:
        {
            const SVECTOR *angles;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_BOLT_VARIANT;
            record->base_render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->lighting_override_index = LIGHTING_NONE;
            record->render_id = record->base_render_id;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vz = 0;
            record->cache_tail.payload.ballistic.age = 0;
            break;
        }
        case EFFECT_KIND_BOLT:
        {
            const SVECTOR *angles;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_BOLT;
            record->base_render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->lighting_override_index = LIGHTING_NONE;
            record->render_id = record->base_render_id;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vz = 0;
            record->cache_tail.payload.ballistic.age = 0;
            break;
        }
        case EFFECT_KIND_BALLISTIC_ARC:
        case EFFECT_KIND_ARROW:
        {
            const SVECTOR *angles;
            KF_ENUM_PROMOTED(EffectRenderId) render_id;

            render_id = EFFECT_MODEL_ARROW;
            record->base_render_id = render_id;
            record->render_flags = EFFECT_RENDER_VISIBLE;
            record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
            record->lighting_override_index = LIGHTING_NONE;
            record->render_id = record->base_render_id;
            angles = (const SVECTOR *)va[1];
            record->rotation = *angles;
            record->rotation.vz = 0;
            record->cache_tail.payload.ballistic.age = 0;
            break;
        }
        case EFFECT_KIND_ATTACHED_RELEASE:
        {
            effect_pool_initialize_scaled(record, EFFECT_MODEL_PROJECTILE, EFFECT_SCALE_ONE_QUARTER);
            record->direction.vz = 0;
            record->direction.vy = 0;
            record->direction.vx = 0;
            record->phase = EFFECT_KIND23_PHASE_ATTACHED;
            record->cache_tail.payload.attached_release.actor_index = va[1];
            record->cache_tail.payload.attached_release.vertex_index = va[2];
            third_parameter = va[3];
            record->cache_tail.payload.attached_release.release_animation_phase = third_parameter;
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_23);
            break;
        }
        case EFFECT_KIND_PLAYER_HOMING_WITH_FOLLOWERS:
            record->render_flags = EFFECT_RENDER_HIDDEN;
            record->updates_remaining = 70;
            break;
        case EFFECT_KIND_RECORD_FOLLOWER:
        {
            EffectRecordFollowerTarget *target = &record->cache_tail.payload.record_follower;

            effect_pool_initialize_scaled(record, EFFECT_MODEL_PARTICLE, EFFECT_SCALE_ONE_QUARTER);
            record->updates_remaining = 20;
            target->effect_index = va[1];
            record->direction.vx += (rand() >> 8) - 64;
            record->direction.vy += (rand() >> 8) - 64;
            record->direction.vz += (rand() >> 8) - 64;
            break;
        }
        case EFFECT_KIND_FALLING_DROP_BURST:
            effect_pool_initialize_scaled(record, EFFECT_MODEL_FALLING_DROP_BURST, 0);
            record->updates_remaining = 100;
            if (rand() < 4096) {
                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_120);
            }
            break;
        /* The remaining kinds reach the retail table's free-slot sentinel.
         * The table dispatch itself remains indirect. */
        default:
            record->type = EFFECT_SLOT_FREE;
            break;
        }
    }
    return record;
}

void effect_rotate_scale_offset_y(const SVECTOR *offset, VECTOR *output, s16 angle, s32 scale)
{
    SVECTOR scaled;
    SVECTOR rotation;
    MATRIX matrix;

    setVector(&scaled,
              (offset->vx * scale) >> FIXED12_BITS,
              0,
              (offset->vz * scale) >> FIXED12_BITS);
    setVector(&rotation, 0, angle, 0);
    RotMatrix(&rotation, &matrix);
    ApplyMatrix(&matrix, &scaled, output);
}

KF_ENUM_PARAM(EffectMotionResult, s32) effect_move_probe(s32 scale, s32 max_length, s32 probe_radius,
                      s32 probe_height_flags, SVECTOR *motion)
{
    EffectRecord *record = effect_status.current_record;
    s32 length;

    vector3s_scale_shift12(scale, motion);
    addVector(&record->direction, motion);
    length = fixed_vector3_length(record->direction.vx, record->direction.vy,
                                  record->direction.vz);
    if (length > max_length) {
        record->direction.vx = record->direction.vx * max_length / length;
        record->direction.vy = record->direction.vy * max_length / length;
        record->direction.vz = record->direction.vz * max_length / length;
    }
    addVector(&record->position, &record->direction);
    if (probe_height_flags == -1) {
        return EFFECT_MOTION_CLEAR;
    }
    /* Any hit maps to BLOCKED (-1). */
    return KF_ENUM_DECODE(KF_ENUM_PROMOTED(EffectMotionResult),
                          -!!KF_ENUM_ENCODE(s32, effect_probe_collision_by_type(&record->position,
                              probe_radius,
                                                                               probe_height_flags)));
}

KF_ENUM_PARAM(EffectMotionResult, s32) effect_aim_and_move(s32 max_length, s32 scale, s32 turn_step,
                        s32 probe_radius, s32 probe_height_flags, s32 proximity,
                        s32 close_scale, s32 target_filter)
{
    EffectRecord *record = effect_status.current_record;
    VECTOR target_position;
    struct EulerAngles target_angles;
    SVECTOR motion;
    s32 distance;
    Actor *target;

    if ((record->type & EFFECT_USE_PLAYER_MAGIC) == EFFECT_TYPE_NONE) {
        goto player_target;
    }
    target = actor_find_best_in_cone(&record->position, record->rotation.vy,
                           record->rotation.vx, 24000, target_filter,
                           target_filter, &distance, 0);
    if (target == NULL) {
        goto move;
    }
    target_position.vx = target->position.vx;
    target_position.vy = target->position.vy - (target->collision_height >> 1);
    target_position.vz = target->position.vz;

aim:
    vector_displacement_to_pitch_yaw(target_position.vx - record->position.vx,
                  target_position.vy - record->position.vy,
                  target_position.vz - record->position.vz,
                  &target_angles);
    record->rotation.vx = angle_approach(record->rotation.vx,
                                        target_angles.x, turn_step);
    record->rotation.vy = angle_approach(record->rotation.vy,
                                        target_angles.y, turn_step);
    goto move;

player_target:
    distance = player_distance_to_point_in_cone(
        &record->position, record->rotation.vy, 24000, ANGLE_FULL_TURN);
    if (distance != -1) {
        target_position.vx = cur_avatar_status.camera_position.vx;
        target_position.vy = cur_avatar_status.camera_position.vy - PLAYER_CAMERA_EYE_OFFSET;
        target_position.vz = cur_avatar_status.camera_position.vz;
        goto aim;
    }

move:
    pitch_yaw_to_forward_vector((const struct EulerAngles *)&record->rotation,
                                &motion);
    if (distance >= 0 && distance <= proximity) {
        scale = close_scale;
    }
    return effect_move_probe(scale, max_length, probe_radius, probe_height_flags, &motion);
}

/* Q12 blend toward zero applied to a settling effect's direction. */
enum {
    EFFECT_SETTLE_BLEND_Q12 = 3 * FIXED12_ONE / 4
};

KF_ENUM_PARAM(EffectMotionResult, s32) effect_target_motion(const VECTOR *target, s32 max_length, s32 scale,
                         s32 settle_distance, s32 min_distance, s32 probe_radius,
                         s32 probe_height_flags)
{
    EffectRecord *record = effect_status.current_record;
    VECTOR delta;
    SVECTOR motion;
    s32 length;

    delta.vx = target->vx - record->position.vx;
    delta.vy = target->vy - record->position.vy;
    delta.vz = target->vz - record->position.vz;
    length = fixed_vector3_length(delta.vx, delta.vy, delta.vz);
    if (length <= min_distance) {
        return EFFECT_MOTION_ARRIVED;
    }
    if (length <= settle_distance) {
        record->direction.vx = fixed_lerp_q12(0, record->direction.vx, EFFECT_SETTLE_BLEND_Q12);
        record->direction.vy = fixed_lerp_q12(0, record->direction.vy, EFFECT_SETTLE_BLEND_Q12);
        record->direction.vz = fixed_lerp_q12(0, record->direction.vz, EFFECT_SETTLE_BLEND_Q12);
    }
    motion.vx = (delta.vx << FIXED12_BITS) / length;
    motion.vy = (delta.vy << FIXED12_BITS) / length;
    motion.vz = (delta.vz << FIXED12_BITS) / length;
    return effect_move_probe(scale, max_length, probe_radius, probe_height_flags, &motion);
}

void effect_scale_step(s32 multiplier, s32 limit, s32 increment, s32 falloff, s32 mode)
{
    EffectRecord *record = effect_status.current_record;
    s32 scaled_size;

    record->scale_y = record->scale_z = record->scale_x += increment;
    scaled_size = (multiplier * record->scale_x) >> FIXED12_BITS;
    effect_apply_radial_magic_damage(&record->position,
                  scaled_size - ((multiplier * increment) >> FIXED12_BITS),
                  scaled_size - 1, mode, falloff, EFFECT_RADIAL_DAMAGE_UNIT_SCALE);
    if (record->scale_x >= limit) {
        record->type = EFFECT_SLOT_FREE;
    }
}

void effect_spawn_zero_direction(EffectRecord *record, s32 mode)
{
    VECTOR position;
    SVECTOR direction;
    EffectRecord *spawned;

    effect_sample_world_vertex(record, mode, &position, (const SVECTOR *)&record->scale_x);
    direction.vx = record->rotation.vx;
    direction.vy = record->rotation.vy + (rand() >> 7) - 128;
    direction.vz = record->rotation.vz;
    spawned = effect_construct_record(10, record->type, EFFECT_KIND_HOMING_DROP, &position,
                            &effect_zero_direction, &direction);
    if (spawned != NULL) {
        spawned->phase = EFFECT_KIND100_PHASE_PRE_HOMING_DROP;
    }
}

b32 effect_spawn_at_lower_bound(const VECTOR *position, s32 scale, s32 amplitude,
                                s32 vertical_window)
{
    s32 lower_bound = pl_ext_7540.collision_cache.heights.lower_bound;
    VECTOR spawn_position;
    SVECTOR direction;

    if (position->vy < lower_bound) {
        return FALSE;
    }
    if (position->vy > vertical_window + lower_bound) {
        return FALSE;
    }

    spawn_position.vx = position->vx;
    spawn_position.vz = position->vz;
    spawn_position.vy = lower_bound;
    effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_LOWER_BOUND_RIPPLE, &spawn_position, &direction, scale,
                            amplitude);
    return TRUE;
}

/* Negative motion modes of effect_spawn_motion; other values scale the record direction. */
enum {
    EFFECT_MOTION_SAMPLED_VERTEX = -1,
    EFFECT_MOTION_RANDOM_RANGE = -2,
    EFFECT_MOTION_STATIONARY = -3,
};

void effect_spawn_motion(EffectRecord *record, s32 position_mode,
                         s32 motion_mode, s32 scale, s32 scale_step, s32 updates_remaining,
                         s32 render_id, s32 vertical_step, ...)
{
    s32 *args;
    SVECTOR motion;
    VECTOR position_delta;
    VECTOR transformed;

    /* O32 places the remaining effect-mode operands after vertical_step. */
    args = &vertical_step;
    if (position_mode == -1) {
        position_delta.vx = position_delta.vy = position_delta.vz = 0;
    } else {
        effect_sample_rotated_vertex(record, position_mode, &position_delta,
                                     (const SVECTOR *)&record->scale_x);
    }

    switch (motion_mode) {
    case EFFECT_MOTION_SAMPLED_VERTEX:
        effect_sample_rotated_vertex(record, args[2], &transformed,
                                     (const SVECTOR *)args[3]);
        copyVector(&motion, &transformed);
        motion_mode = args[1];
        break;
    case EFFECT_MOTION_RANDOM_RANGE:
        motion.vx = (rand() * args[1] >> 15) + (u16)args[2];
        motion.vy = (rand() * args[3] >> 15) + (u16)args[4];
        motion.vz = (rand() * args[5] >> 15) + (u16)args[6];
        addVector(&position_delta, &record->position);
        effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &position_delta, &motion,
                      scale, scale_step, updates_remaining, render_id, vertical_step);
        return;
    case EFFECT_MOTION_STATIONARY:
        motion.vx = motion.vy = motion.vz = 0;
        motion_mode = args[1];
        break;
    default:
        pitch_yaw_to_forward_vector((const struct EulerAngles *)&record->rotation,
                                    &motion);
        vector3s_scale_shift12(30, &motion);
        motion.vx = -motion.vx;
        motion.vy = -motion.vy;
        motion.vz = -motion.vz;
        break;
    }

    motion.vx += ((record->direction.vx * motion_mode) >> 12);
    motion.vy += ((record->direction.vy * motion_mode) >> 12);
    motion.vz += ((record->direction.vz * motion_mode) >> 12);

    addVector(&position_delta, &record->position);
    effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &position_delta, &motion,
                  scale, scale_step, updates_remaining, render_id, vertical_step);
}

b32 effect_scatter_lower_bound(const VECTOR *origin, s32 count, s32 spread,
                               s32 scale_x, s32 scale_z, s32 variation)
{
    s32 lower_bound = pl_ext_7540.collision_cache.heights.lower_bound;
    s32 offset_x = 0;
    s32 offset_z = 0;

    if (origin->vy >= lower_bound) {
        if (origin->vy > lower_bound + 500) {
            return FALSE;
        }
        count--;
        while (count != -1) {
            VECTOR position;
            SVECTOR direction;
            s32 magnitude;

            position.vx = origin->vx + offset_x;
            position.vz = origin->vz + offset_z;
            position.vy = pl_ext_7540.collision_cache.heights.lower_bound;
            magnitude = random_centered_triangular_scaled(variation) + 4096;
            effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_LOWER_BOUND_RIPPLE, &position, &direction,
                      scale_x * magnitude >> FIXED12_BITS,
                      scale_z * magnitude >> FIXED12_BITS);

            count--;
            offset_x = (rand() * spread >> 14) - spread;
            offset_z = (rand() * spread >> 14) - spread;
        }
        return TRUE;
    }
    return FALSE;
}

KF_ENUM_PARAM(CollisionHitFlags, s32) effect_collision_step(s32 radius, s32 angle, s32 step)
{
    EffectRecord *record = effect_status.current_record;
    VECTOR previous;
    KF_ENUM_PARAM(CollisionHitFlags, s32) result;
    MapLayerMask next_layer;

    addVector(&record->position, &record->direction);
    result = effect_probe_collision_by_type(&record->position, radius, angle);
    if (record->midpoint_collision_enabled) {
        effects_collision_motion_vel.vx = record->direction.vx >> 1;
        effects_collision_motion_vel.vy = record->direction.vy >> 1;
        effects_collision_motion_vel.vz = record->direction.vz >> 1;
        if (result == COLLISION_HIT_NONE) {
            previous.vx = record->position.vx - effects_collision_motion_vel.vx;
            previous.vy = record->position.vy - effects_collision_motion_vel.vy;
            previous.vz = record->position.vz - effects_collision_motion_vel.vz;
            result = effect_probe_collision_by_type(&previous, radius, angle);
            if (result != COLLISION_HIT_NONE) {
                copyVector(&effects_collision_motion_vel, &record->direction);
            }
        }
    }
    next_layer = MAP_LAYER_SECOND;
    if (pl_ext_7540.collision_cache.layer == 0) {
        next_layer = MAP_LAYER_FIRST;
    }
    record->map_layer_mask = next_layer;
    record->rotation.vz = (record->rotation.vz - step) & ANGLE_WRAP_MASK;
    return result;
}

void effect_collision_backtrack(void)
{
    EffectRecord *record = effect_status.current_record;

    if (record->midpoint_collision_enabled) {
        record->position.vx -= effects_collision_motion_vel.vx;
        record->position.vy -= effects_collision_motion_vel.vy;
        record->position.vz -= effects_collision_motion_vel.vz;
    } else {
        record->position.vx -= record->direction.vx;
        record->position.vy -= record->direction.vy;
        record->position.vz -= record->direction.vz;
    }
    record->position.vx -= record->direction.vx;
    record->position.vy -= record->direction.vy;
    record->position.vz -= record->direction.vz;
}

void effect_spawn_radial_ring(s32 count, s32 radius, s32 vertical_angle, s32 vertical_step)
{
    EffectRecord *record = effect_status.current_record;
    SVECTOR direction;
    VECTOR position;
    s32 angle = rand();
    s32 angle_step = ANGLE_FULL_TURN / count;

    position.vx = record->position.vx - record->direction.vx;
    position.vy = record->position.vy - record->direction.vy;
    position.vz = record->position.vz - record->direction.vz;
    direction.vy = vertical_angle;
    count--;
    while (count != -1) {
        direction.vx = (rcos(angle) * radius) >> FIXED12_BITS;
        direction.vz = (rsin(angle) * radius) >> FIXED12_BITS;
        angle += angle_step;
        count--;
        effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_RING_WAVE,
                                &position, &direction,
                      effect_status.current_index, vertical_step);
    }
}

/* record->phase of a EFFECT_KIND_RELAY_SEEKER record. */
enum {
    EFFECT_KIND12_PHASE_START = 0,
    EFFECT_KIND12_PHASE_LAUNCH_CHILD = 100,
    EFFECT_KIND12_PHASE_CHILD_HANDOFF = 101,
    EFFECT_KIND12_PHASE_RESET = 102,
    EFFECT_KIND12_PHASE_SCALE = 110,
};

/* record->phase of a EFFECT_KIND_VERTEX_SWARM record. */
enum {
    EFFECT_KIND5_PHASE_SPAWN_CHILDREN = 0,
    EFFECT_KIND5_PHASE_AWAIT_CHILDREN = 1,
};

/* record->phase of a EFFECT_KIND_RING_WAVE_BURST record. */
enum {
    EFFECT_KIND106_PHASE_FLIGHT = 0,
    EFFECT_KIND106_PHASE_AWAIT_CHILDREN = 1,
};

/* record->phase of a EFFECT_KIND_RING_WAVE record. */
enum {
    EFFECT_KIND8_PHASE_TRAVEL = 0,
    EFFECT_KIND8_PHASE_SPREAD = 1,
};

/* record->phase of a EFFECT_KIND_ACTOR_TURRET record. */
enum {
    EFFECT_KIND10_PHASE_TARGETING = 0,
    EFFECT_KIND10_PHASE_EXPAND = 1,
    EFFECT_KIND10_PHASE_CHILD_WAIT = 2,
    EFFECT_KIND10_PHASE_ACTIVATE = 5,
};

/* record->phase of a EFFECT_KIND_HOLDING_TRAIL record. */
enum {
    EFFECT_KIND6_PHASE_SPAWN_TRAIL = 0,
    EFFECT_KIND6_PHASE_TRAIL_FLIGHT = 1,
    EFFECT_KIND6_PHASE_HOLD_ACTOR = 2,
    EFFECT_KIND6_PHASE_RELEASE_COUNTDOWN = 3,
    EFFECT_KIND6_PHASE_BURST = 4,
};

/* record->phase of a EFFECT_KIND_GROUND_GROWTH_SCATTER or EFFECT_KIND_GROUND_GROWTH_SCATTER_WEAPON record. */
enum {
    EFFECT_KIND7_PHASE_AWAIT_IMPACT = 0,
    EFFECT_KIND7_PHASE_GROWING = 1,
};

/* record->phase of a EFFECT_KIND_GROUND_GROWTH or EFFECT_KIND_GROUND_GROWTH_LARGE record. */
enum {
    EFFECT_KIND13_PHASE_AWAIT_IMPACT = 0,
    EFFECT_KIND13_PHASE_GROWING = 1,
};

/* record->phase of a EFFECT_KIND_FALLING_DROP record. */
enum {
    EFFECT_KIND0_PHASE_AIRBORNE = 0,
    EFFECT_KIND0_PHASE_LANDED = 1,
};

/* record->phase of a EFFECT_KIND_DROP_THEN_SHRINK or EFFECT_KIND_DROP_THEN_SHRINK_ALT_MODEL record. */
enum {
    EFFECT_KIND103_PHASE_COUNTDOWN = 0,
    EFFECT_KIND103_PHASE_FALL = 1,
    EFFECT_KIND103_PHASE_SHRINK = 2,
};

/* record->phase of a EFFECT_KIND_VERTEX_SWARM_PARTICLE record. */
enum {
    EFFECT_KIND105_PHASE_HOMING = 0,
    EFFECT_KIND105_PHASE_ATTACHED = 1,
    EFFECT_KIND105_PHASE_RELEASED = 2,
};

/* record->phase of a EFFECT_KIND_HOLDING_TRAIL_SEGMENT record. */
enum {
    EFFECT_KIND107_PHASE_AWAIT_RELEASE = 0,
    EFFECT_KIND107_PHASE_FOLLOW = 1,
};

/* Aim, scatter and scale-step arguments of effect_update_dispatch kinds. */
enum {
    EFFECT_AIM_MAX_LENGTH = 0x258,
    EFFECT_AIM_SCALE = 0x28,
    EFFECT_AIM_TURN_STEP = 0x24,
    EFFECT_AIM_PROXIMITY = 0x1000,
    EFFECT_AIM_CLOSE_SCALE = 0x104,
    EFFECT_AIM_TARGET_FILTER = 0x800,
    EFFECT_KIND_115_AIM_PROBE_RADIUS = 0xb4,
    EFFECT_KIND_115_AIM_HEIGHT_FLAGS = 0x168,
    EFFECT_KIND_39_AIM_PROBE_RADIUS = 0x32,
    EFFECT_KIND_12_AIM_PROBE_RADIUS = 0xa0,
    EFFECT_KIND_6_AIM_PROXIMITY = 0x400,
    EFFECT_SPRAY_RANGE = 0x200,
    EFFECT_KIND_9_SPAWN_SCALE = 0xed8,
    EFFECT_KIND_9_SCATTER_SPREAD = 0x400,
    EFFECT_KIND_9_SCATTER_VARIATION = 0x1000,
    EFFECT_KIND_7_SCATTER_VARIATION = 0x400,
    EFFECT_KIND_10_SCATTER_SCALE_Z = 8 * FIXED12_ONE,
    EFFECT_KIND_10_SCATTER_VARIATION = 0x400,
    EFFECT_KIND_10_SAMPLE_MODE_FIRST = 0x2f,
    EFFECT_KIND_10_SAMPLE_MODE_SECOND = 0x32,
    EFFECT_KIND_10_MULTIPLIER = 4 * FIXED12_ONE,
    EFFECT_KIND_10_LIMIT = 0x800,
    EFFECT_KIND_10_FALLOFF = 0x400,
    EFFECT_KIND_42_MULTIPLIER = 7 * FIXED12_ONE / 2,
    EFFECT_KIND_42_LIMIT = 0x1f8,
    EFFECT_KIND_42_INCREMENT = 0x46,
    EFFECT_KIND_42_FALLOFF = 0x800,
    EFFECT_KIND_45_MULTIPLIER = 4 * FIXED12_ONE,
    EFFECT_KIND_45_INCREMENT = 0x46,
    EFFECT_KIND_45_FALLOFF = 0x800,
    EFFECT_KIND_116_SCALE_STEP = 0x1a4,
    EFFECT_KIND_117_SCALE_STEP = 0x4ec,
    EFFECT_KIND_117_AMPLITUDE = 0x7fff,
    EFFECT_KIND_11_54_MULTIPLIER = 7 * FIXED12_ONE / 2,
    EFFECT_KIND_11_54_INCREMENT = 0x80,
    EFFECT_KIND_11_54_FALLOFF = 0x400,
    EFFECT_KIND_51_LIMIT = 0x400,
    EFFECT_KIND_51_INCREMENT = 0x80,
    EFFECT_KIND_51_FALLOFF = 0x800,
    EFFECT_KIND_52_LIMIT = 0x800,
    EFFECT_KIND_52_INCREMENT = 0x100,
    EFFECT_KIND_52_FALLOFF = 0x800,
    EFFECT_KIND_2_DAMAGE_PARAMETER = 0x800,
    EFFECT_KIND_2_RADIAL_START_SCALE = 0x300,
    EFFECT_KIND_2_FALLOFF = 0x1000,
    EFFECT_KIND_20_MULTIPLIER = 4 * FIXED12_ONE,
    EFFECT_KIND_20_LIMIT = 0x100,
    EFFECT_KIND_20_INCREMENT = 0x20,
    EFFECT_KIND_20_FALLOFF = 0x400,
    EFFECT_KIND_12_MULTIPLIER = 7 * FIXED12_ONE / 2,
    EFFECT_KIND_12_LIMIT = 0x31f,
    EFFECT_KIND_12_INCREMENT = 0x46,
    EFFECT_KIND_12_FALLOFF = 0x400,
    EFFECT_KIND_3_MULTIPLIER = 4 * FIXED12_ONE,
    EFFECT_KIND_3_LIMIT = 0x200,
    EFFECT_KIND_3_INCREMENT = 0x40,
    EFFECT_KIND_3_FALLOFF = 0xc00,
    EFFECT_KIND_1_FADE_BLEND = FIXED12_ONE / 4,
    EFFECT_KIND_50_FLIGHT_HEIGHT_FLAG = 0x200,
    EFFECT_KIND_50_BURST_END = 0x400,
    EFFECT_KIND_50_BURST_FALLOFF = FIXED12_ONE,
    EFFECT_KIND_26_FALLOFF = 0x400,
    EFFECT_KIND_14_19_SPAWN_DEPTH = 0x400,
    EFFECT_KIND_16_FILTER_ROW_0 = 0xe6,
    EFFECT_KIND_16_FILTER_ROW_1 = 0xc8,
    EFFECT_KIND_16_FILTER_ROW_2 = 0xa0,
    EFFECT_KIND_16_FILTER_ANGLE = 0x59d8
};

void effect_update_dispatch(void)
{
    EffectRecord *record = effect_status.current_record;
    MagicRecord *magic = effect_status.current_magic;
    KF_ENUM_STORAGE(EffectKind, u32) initial_kind = record->kind;
    s32 initial_phase = record->phase;
    KF_ENUM_PARAM(CollisionHitFlags, s32) collision;
    KF_ENUM_PROMOTED(EffectMotionResult) motion;
    VECTOR work_position;
    VECTOR work_target;

    switch (initial_kind) {
    case EFFECT_KIND_BALLISTIC_ARC:
    case EFFECT_KIND_ARROW:
    case EFFECT_KIND_ARROW_VARIANT:
    {
        VECTOR midpoint;
        s16 age;
        s32 prior_y;
        s32 acceleration;

        acceleration = 10;
        goto ballistic_update;
        case EFFECT_KIND_BOLT:
        case EFFECT_KIND_BOLT_VARIANT:
            acceleration = 5;
ballistic_update:
            if (initial_phase != 0) {
                break;
            }
            /* These kinds overlay the record tail with a Y origin and age. */
            if (record->cache_tail.payload.ballistic.age == 0) {
                audio_play_spatial_range(5, &record->position, 110,
                                     28000, 29000, 0);
            }
            age = record->cache_tail.payload.ballistic.age + 1;
            record->cache_tail.payload.ballistic.age = age;
            prior_y = record->position.vy;
            work_position.vy = record->cache_tail.payload.ballistic.origin_y +
                record->direction.vy * age +
                ((acceleration * age * age) >> 1);
            work_position.vx = record->position.vx + record->direction.vx;
            work_position.vz = record->position.vz + record->direction.vz;
            collision = effect_probe_collision_by_type(&work_position, 20, 20);
            if (collision == COLLISION_HIT_NONE) {
                midpoint.vx = (work_position.vx + record->position.vx) >> 1;
                midpoint.vy = (work_position.vy + record->position.vy) >> 1;
                midpoint.vz = (work_position.vz + record->position.vz) >> 1;
                collision = effect_probe_collision_by_type(&midpoint, 20, 20);
            }
            record->position.vx = work_position.vx;
            record->position.vy = work_position.vy;
            record->position.vz = work_position.vz;
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
            if (collision != COLLISION_HIT_NONE) {
                effect_apply_current_magic_backstep(collision | COLLISION_IMPACT_COUNTS_AS_PHYSICAL);
                record->type = EFFECT_SLOT_FREE;
            } else {
                MapLayerMask layer = MAP_LAYER_SECOND;
                if (pl_ext_7540.collision_cache.layer == 0) {
                    layer = MAP_LAYER_FIRST;
                }
                record->map_layer_mask = layer;
                vector_displacement_to_pitch_yaw(record->direction.vx,
                          record->position.vy - prior_y,
                          record->direction.vz,
                                                 (struct EulerAngles *)&record->rotation);
            }
            break;
        case EFFECT_KIND_GROUND_GROWTH_SCATTER:
        case EFFECT_KIND_GROUND_GROWTH_SCATTER_WEAPON:
        {
shared_growth_entry:
            if (initial_phase == 0) {
                collision = effect_collision_step(180, COLLISION_HEIGHT_CHECK_FLOOR, -300);
                if (collision == COLLISION_HIT_NONE) {
                    break;
                }
                effect_scatter_lower_bound(&record->position, 3, 400, EFFECT_SCALE_DOUBLE, EFFECT_SCALE_DOUBLE, EFFECT_KIND_7_SCATTER_VARIATION);
                effect_collision_backtrack();
                effect_apply_current_magic_backstep(collision);
                record->phase = EFFECT_KIND7_PHASE_GROWING;
                goto shared_growth_update;
            }
            if (initial_phase >= 3) {
                record->type = EFFECT_SLOT_FREE;
                break;
            }
            goto shared_growth_update;
        }
        case EFFECT_KIND_GROUND_GROWTH:
        case EFFECT_KIND_GROUND_GROWTH_LARGE:
        {
            if (initial_phase == 0) {
                collision = effect_collision_step(180, 0, -300);
                if (collision != COLLISION_HIT_NONE) {
                    effect_collision_backtrack();
                    effect_apply_current_magic_backstep(collision);
                    record->phase = EFFECT_KIND13_PHASE_GROWING;
                    goto shared_growth_update;
                }
                effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
                break;
            }
            if (initial_phase >= 3) {
                record->type = EFFECT_SLOT_FREE;
                break;
            }
shared_growth_update:
            record->animation_clip = KF_ENUM_DECODE(KF_ENUM_PROMOTED(AnimationClip), initial_phase - 128);
            record->scale_z = record->scale_y = record->scale_x = record->scale_x + 2048;
            record->phase++;
            break;
        }
        case EFFECT_KIND_ATTACHED_RELEASE:
            if (initial_phase == 9) {
                const EffectAttachedReleaseAttachment *attachment = &record->cache_tail.payload.attached_release;
                Actor *actor = &actor_status.actors[attachment->actor_index];
                VECTOR vertex_offset;
                VECTOR actor_position;
                VECTOR old_position;
                VECTOR *position;

                if (actor->lifecycle != ACTOR_LIFECYCLE_ACTIVE || actor->target_type != ACTOR_TARGET_EFFECT_SCRIPT) {
                    record->type = EFFECT_SLOT_FREE;
                    break;
                }
                actor_sample_rotated_animation_vertex(actor, attachment->vertex_index,
                          &vertex_offset);
                position = actor_resolve_group_position(actor, &actor_position);
                old_position = record->position;
                record->position.vx = vertex_offset.vx + position->vx;
                record->position.vy = vertex_offset.vy + position->vy;
                record->position.vz = vertex_offset.vz + position->vz;
                record->scale_x += 512;
                if (record->scale_x > EFFECT_SCALE_ONE_AND_HALF) {
                    record->scale_x = EFFECT_SCALE_ONE_AND_HALF;
                }
                record->scale_y = record->scale_z = record->scale_x;
                record->direction.vx = record->position.vx - old_position.vx;
                record->direction.vy = record->position.vy - old_position.vy;
                record->direction.vz = record->position.vz - old_position.vz;
                effect_spawn_motion(record, -1, -700, record->scale_x,
                           -300, 3, 8, 0);
                if (actor->animation_phase >= attachment->release_animation_phase) {
                    actor_compute_target_direction(actor, &cur_avatar_status.camera_position,
                               650, &record->position, &record->direction,
                               ACTOR_PITCH_TRACK_TARGET, ANGLE_QUARTER_TURN, 5);
                    record->phase = EFFECT_KIND23_PHASE_FLIGHT;
                    record->updates_remaining = 50;
                }
                break;
            }
            effect_spawn_motion(record, -1, EFFECT_SCALE_ONE_SIXTEENTH, record->scale_x,
                       -300, 2, 8, 0);
            goto shared_growth_entry;
    }
    case EFFECT_KIND_SPINNING_PROJECTILE:
        collision = effect_collision_step(180, 0, 0);
        if (collision != COLLISION_HIT_NONE) {
            if ((collision & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
                record->type = EFFECT_SLOT_FREE;
            }
            if (record->cache_tail.payload.collision_latch.impact_handled == 0) {
                record->cache_tail.payload.collision_latch.impact_handled = 1;
                effect_apply_current_magic_backstep(collision);
            }
        } else {
            record->cache_tail.payload.collision_latch.impact_handled = 0;
        }
        record->rotation.vy += 750;
        effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
        break;
    case EFFECT_KIND_SPINNING_LEVEL:
    case EFFECT_KIND_SPINNING_LEVEL_ALT_MODEL:
    {
        s32 vertical_step;

        vertical_step = 0;
        goto collision_kind25_update;
        case EFFECT_KIND_SPINNING_DESCENT:
            vertical_step = -30;
collision_kind25_update:
            collision = effect_collision_step(250, 100, vertical_step);
            if (collision != COLLISION_HIT_NONE) {
                if ((collision & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
                    record->type = EFFECT_SLOT_FREE;
                }
                if (record->cache_tail.payload.collision_latch.impact_handled == 0) {
                    record->cache_tail.payload.collision_latch.impact_handled = 1;
                    effect_apply_current_magic_backstep(collision);
                }
            } else {
                record->cache_tail.payload.collision_latch.impact_handled = 0;
            }
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
            break;
    }
    case EFFECT_KIND_DELAYED_BURST:
        if (record->cache_tail.payload.delayed_burst.ticks_remaining == 0) {
            effect_scale_step(EFFECT_KIND_42_MULTIPLIER, EFFECT_KIND_42_LIMIT, EFFECT_KIND_42_INCREMENT, EFFECT_KIND_42_FALLOFF, RADIAL_MODE_REACH);
        } else {
            record->cache_tail.payload.delayed_burst.ticks_remaining--;
        }
        break;
    case EFFECT_KIND_TRIPLE_BURST_SEEKER:
        motion = effect_aim_and_move(EFFECT_AIM_MAX_LENGTH, EFFECT_AIM_SCALE, EFFECT_AIM_TURN_STEP, EFFECT_KIND_115_AIM_PROBE_RADIUS,
                                  EFFECT_KIND_115_AIM_HEIGHT_FLAGS, EFFECT_AIM_PROXIMITY, EFFECT_AIM_CLOSE_SCALE, EFFECT_AIM_TARGET_FILTER);
        if (motion == EFFECT_MOTION_BLOCKED || record->updates_remaining < 2) {
            effect_collision_backtrack();
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 0);
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 1);
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 2);
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_115);
            record->type = EFFECT_SLOT_FREE;
        } else {
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
        }
        break;
    case EFFECT_KIND_TRIPLE_BURST_LINEAR:
        collision = effect_collision_step(180, 360, 0);
        if (collision != COLLISION_HIT_NONE || record->updates_remaining < 2) {
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 0);
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 1);
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 2);
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_113);
            record->type = EFFECT_SLOT_FREE;
        } else {
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
        }
        break;
    case EFFECT_KIND_LINKED_COLUMN:
    {
        EffectRecord *selected =
            &effect_status.records[record->cache_tail.payload.linked_column.linked_effect_index];
        s32 height;
        s32 age;

        record->position.vx += record->direction.vx;
        record->position.vz += record->direction.vz;
        switch (record->cache_tail.payload.linked_column.phase) {
        case EFFECT_STAGE_TRACK:
        {
            collision = collision_query_world(record->position.vx, record->position.vy,
                                      record->position.vz, 10,
                                      record->scale_y,
                                      COLLISION_QUERY_ACTORS | COLLISION_QUERY_MAP_OBJECTS);
            effect_apply_current_magic_backstep(collision);
            collision_probe_floor_height(record->position.vx, selected->position.vy,
                          record->position.vz, 0, 0);
            record->position.vy = pl_ext_7540.collision_cache.heights.result;
            height = pl_ext_7540.collision_cache.heights.result -
                pl_ext_7540.collision_cache.heights.height_limit;
            if (height <= 32767) {
                record->scale_y = height;
            } else {
                record->scale_y = 32767;
            }
            if (selected->type == EFFECT_SLOT_FREE) {
                record->cache_tail.payload.linked_column.phase = EFFECT_STAGE_COLLAPSE;
                record->cache_tail.payload.linked_column.age_q12 = 0;
                record->scale_threshold.interpolation_start_y = record->scale_y;
            }
            break;
        }
        case EFFECT_STAGE_COLLAPSE:
        {
            record->scale_y = fixed_lerp_q12(
                record->scale_threshold.interpolation_start_y, 0,
                (s16)record->cache_tail.payload.linked_column.age_q12);
            age = record->cache_tail.payload.linked_column.age_q12 + 512;
            record->cache_tail.payload.linked_column.age_q12 = age;
            if ((s16)age >= FIXED12_ONE) {
                record->type = EFFECT_SLOT_FREE;
            }
            break;
        }
        default:
            break;
        }
        break;
    }
    case EFFECT_KIND_RADIAL_GROWTH:
        effect_scale_step(EFFECT_KIND_45_MULTIPLIER, record->cache_tail.payload.scale_step_argument.scale_step,
                       EFFECT_KIND_45_INCREMENT, EFFECT_KIND_45_FALLOFF, RADIAL_MODE_REACH);
        break;
    case EFFECT_KIND_HIDDEN_GROWTH_TRAIL:
    {
        VECTOR midpoint;

        midpoint.vx = record->position.vx + (record->direction.vx >> 1);
        midpoint.vy = record->position.vy + (record->direction.vy >> 1);
        midpoint.vz = record->position.vz + (record->direction.vz >> 1);
        record->position.vx += record->direction.vx;
        record->position.vy += record->direction.vy;
        record->position.vz += record->direction.vz;
        if (collision_query_shapes_with_layer_sample(midpoint.vx, midpoint.vy, midpoint.vz, 5,
                                                     10) != COLLISION_HIT_NONE ||
            collision_query_shapes_with_layer_sample(record->position.vx, record->position.vy,
                           record->position.vz, 5, 10) != COLLISION_HIT_NONE) {
            record->type = EFFECT_SLOT_FREE;
        }
        effect_construct_record(10, record->type, EFFECT_KIND_RADIAL_GROWTH, &record->position, NULL, EFFECT_KIND_116_SCALE_STEP);
        break;
    }
    case EFFECT_KIND_ACTOR_SEEK_GROWTH:
    {
        s32 actor_index;

        record->position.vx += record->direction.vx;
        record->position.vy += record->direction.vy;
        record->position.vz += record->direction.vz;
        work_position.vx = record->position.vx;
        work_position.vy = record->position.vy + 5000;
        work_position.vz = record->position.vz;
        actor_index = actor_find_overlap_excluding_target_type3(work_position.vx, work_position.vy, work_position.vz,
                                    100, 10000);
        if (actor_index != ACTOR_INDEX_NONE) {
            effect_construct_record(10, record->type, EFFECT_KIND_RADIAL_GROWTH,
                           &actor_status.actors[actor_index].position, NULL,
                           EFFECT_KIND_117_SCALE_STEP);
        }
        effect_spawn_at_lower_bound(&work_position, EFFECT_SCALE_DOUBLE, EFFECT_KIND_117_AMPLITUDE, 10000);
        break;
    }
    case EFFECT_KIND_FLAT_SHOT:
        collision = effect_collision_step(100, 200, 0);
        if (collision != COLLISION_HIT_NONE) {
            effect_apply_current_magic_backstep(collision);
            record->type = EFFECT_SLOT_FREE;
        } else {
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
        }
        break;
    case EFFECT_KIND_SPRAY_SEEKER:
    {
        s32 count;
        CollisionHitFlags flags;

        if (record->updates_remaining < 45) {
            goto kind39_spawn;
        }
        record->direction.vy += 10;
        case EFFECT_KIND_SPRAY_BURST:
            if (effect_collision_step(100, 0, 0) != COLLISION_HIT_NONE) {
                goto kind38_response;
            }
            goto kind38_finish;
kind39_spawn:
            if (effect_aim_and_move(EFFECT_AIM_MAX_LENGTH, EFFECT_AIM_SCALE, EFFECT_AIM_TURN_STEP, EFFECT_KIND_39_AIM_PROBE_RADIUS,
                          100, EFFECT_AIM_PROXIMITY, EFFECT_AIM_CLOSE_SCALE, EFFECT_AIM_TARGET_FILTER) != EFFECT_MOTION_BLOCKED) {
                goto kind38_finish;
            }
kind38_response:
            {
                flags = pl_ext_7540.collision_cache.flags;
                if ((flags & COLLISION_HIT_ACTOR) != COLLISION_HIT_NONE) {
                    if (record->cache_tail.payload.collision_latch.impact_handled == 0) {
                        effect_apply_current_magic_backstep(flags);
                    } else {
                        record->cache_tail.payload.collision_latch.impact_handled = 1;
                    }
                } else {
                    record->cache_tail.payload.collision_latch.impact_handled = 0;
                }
                for (count = 11; count != -1; count--) {
                    effect_spawn_motion(record, -1, -2, EFFECT_SCALE_THREE_QUARTERS, -90, 16, 14, 5,
                               EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256);
                }
                if ((pl_ext_7540.collision_cache.flags & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
                    record->type = EFFECT_SLOT_FREE;
                }
            }
kind38_finish:
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
            break;
    }
    case EFFECT_KIND_CHARGED_BURST:
    {
        s32 distance;

        switch (record->cache_tail.payload.charged_burst.stage) {
        case EFFECT_STAGE_CHARGE:
            record->scale_x = record->scale_y = record->scale_z = record->scale_z + 64;
            player_sample_weapon_world_vertex(0, &record->position);
            if (record->scale_x >= 256) {
                record->cache_tail.payload.charged_burst.stage = EFFECT_STAGE_FLIGHT;
                player_probe_view_target_and_vectors(1000, NULL, &record->direction, &distance);
            }
            break;
        case EFFECT_STAGE_FLIGHT:
            if (effect_collision_step(512, COLLISION_HEIGHT_CHECK_FLOOR | EFFECT_KIND_50_FLIGHT_HEIGHT_FLAG,
                                      0) != COLLISION_HIT_NONE) {
                record->cache_tail.payload.charged_burst.stage = EFFECT_STAGE_BURST;
                effect_apply_radial_magic_damage(&record->position, 0, EFFECT_KIND_50_BURST_END,
                               RADIAL_MODE_REACH, EFFECT_KIND_50_BURST_FALLOFF, EFFECT_RADIAL_DAMAGE_UNIT_SCALE);
            }
            break;
        case EFFECT_STAGE_BURST:
            if (record->scale_x >= 512) {
                record->type = EFFECT_SLOT_FREE;
            }
            record->scale_x = record->scale_y = record->scale_z = record->scale_z + 64;
            break;
        }
        break;
    }
    case EFFECT_KIND_BOUNCE_FADE_SMALL:
    {
        s32 radius;
        EffectStage stage;

        radius = 250;
        goto kind_one_update;
        case EFFECT_KIND_BOUNCE_FADE:
            radius = 500;
kind_one_update:
            stage = record->cache_tail.payload.bounce_fade.collision_stage;
            if (stage == EFFECT_STAGE_FADE) {
                record->lighting_blend_q12 += 256;
                if (record->lighting_blend_q12 >= FIXED12_ONE) {
                    record->type = EFFECT_SLOT_FREE;
                }
                break;
            }
            if (stage == EFFECT_STAGE_BOUNCED) {
                record->direction.vy += 13;
            }
            record->rotation.vx += 200;
            collision = effect_collision_step(radius, radius * 2, 250);
            if (collision != COLLISION_HIT_NONE) {
                effect_apply_current_magic_backstep(collision);
                if (record->cache_tail.payload.bounce_fade.collision_stage == EFFECT_STAGE_BOUNCED) {
                    record->cache_tail.payload.bounce_fade.collision_stage = EFFECT_STAGE_FADE;
                    record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
                    record->lighting_override_index = LIGHTING_UNLIT_ADDITIVE;
                    record->lighting_blend_q12 = EFFECT_KIND_1_FADE_BLEND;
                    break;
                }
                effect_collision_backtrack();
                record->cache_tail.payload.bounce_fade.collision_stage = EFFECT_STAGE_BOUNCED;
                record->direction.vz = 0;
                record->direction.vx = 0;
                record->direction.vy = -100;
            }
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_QUADRUPLE, EFFECT_SPAWN_AMPLITUDE_QUADRUPLE, 500);
            break;
    }
    case EFFECT_KIND_RADIAL_HAZARD:
    case EFFECT_KIND_RADIAL_HAZARD_ZERO_SCALE:
        record->type = EFFECT_SOURCE_HAZARD | EFFECT_TARGET_PLAYER;
        record->rotation.vy += 100;
        effect_apply_radial_magic_damage(&record->position, 0, record->scale_x,
                       RADIAL_MODE_REACH, EFFECT_KIND_26_FALLOFF, EFFECT_RADIAL_DAMAGE_UNIT_SCALE);
        record->type = EFFECT_SOURCE_HAZARD | EFFECT_TARGET_SHAPES_ONLY;
        switch (record->cache_tail.payload.radial_hazard.stage) {
        case EFFECT_STAGE_TRAVEL:
            if (effect_collision_step(100, 200, 0) != COLLISION_HIT_NONE) {
                record->direction.vz = 0;
                record->direction.vy = 0;
                record->direction.vx = 0;
            }
            break;
        case EFFECT_STAGE_SHRINK:
            record->scale_z = record->scale_z - 512;
            if (record->scale_z <= 0) {
                record->type = EFFECT_SLOT_FREE;
            }
            break;
        default:
            break;
        }
        break;
    case EFFECT_KIND_FALLING_DROP_EMITTER:
    {
        SVECTOR spawn_direction;
        s32 spread;

        if (record->cache_tail.payload.falling_drop_emitter.actor_index == EFFECT_TARGET_ACTOR_NONE) {
            work_position.vx = record->position.vx;
            work_position.vy = record->position.vy;
            work_position.vz = record->position.vz;
            spawn_direction.vz = 0;
            spawn_direction.vy = 0;
            spawn_direction.vx = 0;
            spread = 1000;
        } else {
            const Actor *actor =
                &actor_status.actors[record->cache_tail.payload.falling_drop_emitter.actor_index];

            spread = actor->collision_radius;
            work_position.vx = actor->position.vx;
            work_position.vz = actor->position.vz;
            work_position.vy = actor->position.vy;
            spawn_direction = actor->motion.vector;
        }
        work_position.vx += ((rand() * spread) >> 14) - spread;
        work_position.vz += ((rand() * spread) >> 14) - spread;
        work_position.vy -= 2000;
        effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_FALLING_DROP,
                       &work_position, &spawn_direction);
        break;
    }
    case EFFECT_KIND_FALLING_DROP:
        record->direction.vy += 20;
        if (record->scale_x < EFFECT_SCALE_THREE_QUARTERS) {
            record->scale_x = record->scale_y = record->scale_z = record->scale_z + EFFECT_SCALE_ONE_SIXTEENTH;
        }
        collision = effect_collision_step(180, 0, -300);
        if (collision != COLLISION_HIT_NONE) {
            if (record->cache_tail.payload.collision_latch.impact_handled == 0 && rand() < 3000) {
                effect_apply_current_magic_backstep(collision);
            }
            if ((collision & COLLISION_HIT_ACTOR) != COLLISION_HIT_NONE) {
                record->cache_tail.payload.collision_latch.impact_handled = 1;
            }
            if ((collision & (COLLISION_HIT_AXIS | COLLISION_HIT_FLOOR)) != COLLISION_HIT_NONE) {
                if (initial_phase == 1) {
                    record->type = EFFECT_SLOT_FREE;
                } else {
                    s32 collision_height = pl_ext_7540.collision_cache.heights.result;
                    record->phase = EFFECT_KIND0_PHASE_LANDED;
                    record->direction.vy = -200;
                    record->position.vy = collision_height;
                }
            }
        }
        effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_ONE_QUARTER, EFFECT_SPAWN_AMPLITUDE_QUARTER, 500);
        record->rotation.vz += 2700;
        break;
    case EFFECT_KIND_DROP_THEN_SHRINK:
    case EFFECT_KIND_DROP_THEN_SHRINK_ALT_MODEL:
    {
        s32 index;
        VECTOR spawn_position;
        s32 distance;

        if (record->phase == EFFECT_KIND103_PHASE_SHRINK) {
            record->scale_x = record->scale_x - 128;
            record->scale_y = record->scale_x;
            if (record->scale_x <= 0) {
                record->type = EFFECT_SLOT_FREE;
            }
            break;
        }
        collision = effect_collision_step(50, COLLISION_HEIGHT_CHECK_FLOOR, -300);
        if (collision != COLLISION_HIT_NONE) {
            if ((collision & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
                if (initial_phase == 0) {
                    effect_collision_backtrack();
                    record->direction.vz = 0;
                    record->direction.vx = 0;
                } else {
                    effect_collision_backtrack();
                    collision_probe_floor_height(record->position.vx,
                                  record->position.vy,
                                  record->position.vz, 50, 0);
                    if (pl_ext_7540.collision_cache.heights.result <
                        pl_ext_7540.collision_cache.heights.lower_bound) {
                        spawn_position.vy = pl_ext_7540.collision_cache.heights.result;
                    } else {
                        spawn_position.vy = pl_ext_7540.collision_cache.heights.lower_bound;
                    }
                    distance = spawn_position.vy - record->position.vy;
                    goto kind103_spawn;
                }
            }
            record->phase = EFFECT_KIND103_PHASE_FALL;
        }
        if (initial_phase == 1) {
            record->direction.vy -= 70;
            record->direction.vx = fixed_lerp_q12(
                0, record->direction.vx, 3000);
            record->direction.vz = fixed_lerp_q12(
                0, record->direction.vz, 3000);
            if (pl_ext_7540.collision_cache.heights.result <
                pl_ext_7540.collision_cache.heights.lower_bound) {
                spawn_position.vy = pl_ext_7540.collision_cache.heights.result;
            } else {
                spawn_position.vy = pl_ext_7540.collision_cache.heights.lower_bound;
            }
            distance = spawn_position.vy - record->position.vy;
            if (distance >= 7000) {
                SVECTOR spawn_direction;

kind103_spawn:
                record->phase = EFFECT_KIND103_PHASE_SHRINK;
                spawn_position.vx = record->position.vx;
                spawn_position.vz = record->position.vz;
                /* Retail has no visible write to this stack direction. */
                effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER,
                               initial_kind == EFFECT_KIND_DROP_THEN_SHRINK ? EFFECT_KIND_PULSE_COLUMN : EFFECT_KIND_PULSE_COLUMN_ALT_MODEL,
                               &spawn_position, &spawn_direction, distance);
                effect_construct_record(10, record->type, EFFECT_KIND_EXPANDING_RING,
                               &spawn_position, &spawn_direction,
                               distance >> 1, distance >> 4, EFFECT_KIND_2_DAMAGE_PARAMETER);
                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_103_SPAWN);
            }
        } else if (initial_phase == 0) {
            if ((s16)record->cache_tail.payload.drop_then_shrink.remaining-- <= 0) {
                record->phase = EFFECT_KIND103_PHASE_FALL;
            }
        }
        for (index = 3; index != -1; index--) {
            SVECTOR random_direction;

            random_direction.vx = (rand() >> 7) - 128;
            random_direction.vy = (rand() >> 7) - 128;
            random_direction.vz = (rand() >> 7) - 128;
            effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &record->position,
                           &random_direction, EFFECT_SCALE_ONE_HALF, -128, 5, 18, 0);
        }
        break;
    }
    case EFFECT_KIND_PULSE_COLUMN:
    case EFFECT_KIND_PULSE_COLUMN_ALT_MODEL:
        if (initial_phase < 3) {
            SVECTOR local_direction;
            s32 size = record->scale_y;

            size = SquareRoot12(size * ((size * size) >> 12));
            size = SquareRoot12(size) >> 3;
            /* Retail passes this stack vector without a visible write on
             * this kind entry. */
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER,
                           initial_kind == EFFECT_KIND_PULSE_COLUMN ? EFFECT_KIND_GROWING_SHOCK : EFFECT_KIND_GROWING_SHOCK_ALT_MODEL,
                           &record->position, &local_direction, size);
        }
        {
            s32 distance;

            record->animation_clip = KF_ENUM_DECODE(KF_ENUM_PROMOTED(AnimationClip),
                                                    (initial_phase & 1) - 128);
            if (record->phase < 9) {
                distance = fixed_vector3_length(
                    cur_avatar_status.camera_position.vx - record->position.vx,
                    cur_avatar_status.camera_position.vy - record->position.vy,
                    cur_avatar_status.camera_position.vz - record->position.vz);
                if (distance < 32001) {
                    s32 strength = (((rsin(record->phase << 8) >> 1) + 1024) *
                                    (32000 - distance)) / 32000;

                    interpolate_collision_filter_rows(200, 180, 160, 32000, strength);
                }
            }
            record->phase++;
            break;
        }
    case EFFECT_KIND_GROWING_SHOCK:
    case EFFECT_KIND_GROWING_SHOCK_ALT_MODEL:
    {
        SVECTOR random_direction;

        effect_scale_step(EFFECT_KIND_11_54_MULTIPLIER, record->cache_tail.payload.scale_step_argument.scale_step,
                       EFFECT_KIND_11_54_INCREMENT, EFFECT_KIND_11_54_FALLOFF, RADIAL_MODE_REACH);
        random_direction.vx = (rand() >> 6) - 256;
        random_direction.vz = (rand() >> 6) - 256;
        random_direction.vy = -(rand() >> 7) - 128;
        effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &record->position,
                                &random_direction,
                       EFFECT_SCALE_THREE_QUARTERS, -128, 15, 18, 10);
        record->rotation.vy += 64;
        break;
    }
    case EFFECT_KIND_RADIAL_GROWTH_SMALL:
        effect_scale_step(FIXED12_ONE, EFFECT_KIND_51_LIMIT, EFFECT_KIND_51_INCREMENT, EFFECT_KIND_51_FALLOFF, RADIAL_MODE_REACH);
        break;
    case EFFECT_KIND_RADIAL_GROWTH_LARGE:
        effect_scale_step(FIXED12_ONE, EFFECT_KIND_52_LIMIT, EFFECT_KIND_52_INCREMENT, EFFECT_KIND_52_FALLOFF, RADIAL_MODE_REACH);
        break;
    case EFFECT_KIND_IMPACT_BURST_SMALL:
    {
        KF_ENUM_PROMOTED(EffectKind) child_kind;

        child_kind = EFFECT_KIND_RADIAL_GROWTH_SMALL;
        goto child_impact_update;
        case EFFECT_KIND_IMPACT_BURST_LARGE:
            child_kind = EFFECT_KIND_RADIAL_GROWTH_LARGE;
child_impact_update:
            if (effect_collision_step(140, 0, -200) != COLLISION_HIT_NONE) {
                effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER,
                           child_kind,
                           &record->position, NULL);
                record->type = EFFECT_SLOT_FREE;
            }
            break;
    }
    case EFFECT_KIND_EXPANDING_RING:
        record->scale_z = record->scale_x = record->scale_x + record->cache_tail.payload.expanding_ring.scale_step;
        if (record->scale_x >= EFFECT_KIND_2_RADIAL_START_SCALE) {
            VECTOR elevated;

            elevated.vx = record->position.vx;
            elevated.vy = record->position.vy + 1000;
            elevated.vz = record->position.vz;
            effect_apply_radial_magic_damage(&elevated,
                                             (record->scale_x -
                                              record->cache_tail.payload.expanding_ring.scale_step) * 4,
                           record->scale_x * 4 - 1,
                           2000, EFFECT_KIND_2_FALLOFF,
                           record->cache_tail.payload.expanding_ring.radial_damage_parameter);
        }
        if (record->scale_x > record->cache_tail.payload.expanding_ring.max_scale) {
            record->type = EFFECT_SLOT_FREE;
        }
        break;
    case EFFECT_KIND_SPINNING_SCALE_BURST:
        effect_scale_step(EFFECT_KIND_20_MULTIPLIER, EFFECT_KIND_20_LIMIT, EFFECT_KIND_20_INCREMENT, EFFECT_KIND_20_FALLOFF, RADIAL_MODE_REACH);
        record->rotation.vy += 64;
        break;
    case EFFECT_KIND_RELAY_SEEKER:
    {
        s32 prior_phase = initial_phase;

        switch (prior_phase) {
        case EFFECT_KIND12_PHASE_CHILD_HANDOFF:
            record->phase++;
            break;
        case EFFECT_KIND12_PHASE_LAUNCH_CHILD:
        {
            EffectRecord *child = effect_construct_record(
                10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_RELAY_SEEKER, &record->position,
                NULL, &record->rotation);

            child->phase = EFFECT_KIND12_PHASE_CHILD_HANDOFF;
            goto kind12_reset;
        }
        case EFFECT_KIND12_PHASE_SCALE:
kind12_scale:
            effect_scale_step(EFFECT_KIND_12_MULTIPLIER, EFFECT_KIND_12_LIMIT, EFFECT_KIND_12_INCREMENT, EFFECT_KIND_12_FALLOFF, RADIAL_MODE_REACH);
            record->rotation.vy += 64;
            break;
        default:
            if (record->phase == EFFECT_KIND12_PHASE_START) {
                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_12_START);
            }
            record->phase++;
            motion = effect_aim_and_move(
                record->cache_tail.payload.relay_seeker.max_length,
                record->cache_tail.payload.relay_seeker.scale,
                record->cache_tail.payload.relay_seeker.turn_step,
                EFFECT_KIND_12_AIM_PROBE_RADIUS,
                0, 6000, record->cache_tail.payload.relay_seeker.close_scale, EFFECT_AIM_TARGET_FILTER);
            if (motion != EFFECT_MOTION_BLOCKED) {
                goto kind12_collision;
            }
            {
                EffectRecord *child;

                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_12_CHILD);
                child = effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER,
                                                EFFECT_KIND_RELAY_SEEKER,
                                      &record->position, NULL,
                                      &record->rotation);
                child->phase = EFFECT_KIND12_PHASE_CHILD_HANDOFF;
            }
        /* fall through */
        case EFFECT_KIND12_PHASE_RESET:
kind12_reset:
            record->render_id = EFFECT_MODEL_STEPPED_BURST;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            record->phase = EFFECT_KIND12_PHASE_SCALE;
            record->type |= EFFECT_TARGET_ACTORS_AND_PLAYER;
            goto kind12_scale;
kind12_collision:
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
            record->rotation.vz += 128;
            effect_spawn_motion(record, 2, EFFECT_SCALE_ONE_QUARTER, EFFECT_SCALE_THREE_QUARTERS, -300, 5, 33, 0);
            break;
        }
        break;
    }
    case EFFECT_KIND_HOMING_DROP:
    {
        SVECTOR local_direction;
        s32 phase = initial_phase;

        if (phase < 100) {
            if (phase < 4 || phase >= 71) {
                record->direction.vy += 10;
                if (effect_collision_step(100, 0, 0) == COLLISION_HIT_NONE) {
                    effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
                    record->phase++;
                    break;
                }
                goto kind100_miss;
            }
            if (effect_aim_and_move(600, 30, 64, 100,
                              0, EFFECT_AIM_PROXIMITY, 360, EFFECT_AIM_TARGET_FILTER) != EFFECT_MOTION_BLOCKED) {
                goto kind100_success;
            }
        }
kind100_miss:
        /* Retail passes this stack local without a visible write on this path. */
        effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_SPINNING_SCALE_BURST,
                                &record->position,
                      &local_direction);
        effect_play_spatial_sound(record, EFFECT_SOUND_KIND_100_MISS);
        record->type = EFFECT_SLOT_FREE;
        goto shared_phase_increment;
kind100_success:
        effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
        record->rotation.vz += 128;
        effect_spawn_motion(record, 5, EFFECT_SCALE_ONE_QUARTER, EFFECT_SCALE_ONE_HALF, -150, 10, 8, 0);
        record->phase++;
        break;
    }
    case EFFECT_KIND_VERTEX_SWARM:
    {
        s32 count;
        s32 step_size;
        s32 progress;
        s32 matches;
        const Actor *actor;

        switch (initial_phase) {
        case EFFECT_KIND5_PHASE_SPAWN_CHILDREN:
        {
            progress = 0;
            if (record->cache_tail.payload.vertex_swarm.actor_index != EFFECT_TARGET_ACTOR_NONE) {
                goto kind5_actor_count;
            }
kind5_default_count:
            count = 16;
            step_size = 0;
            record->updates_remaining = 1;
            goto kind5_count_ready;
kind5_actor_count:
            actor = &actor_status.actors[record->cache_tail.payload.vertex_swarm.actor_index];
            count = asset_vertex_count(actor->definition_id + 128,
                                       actor->animation_id);
            if (count == 0) {
                goto kind5_default_count;
            }
            if (count < 33) {
                step_size = FIXED12_ONE;
                goto kind5_count_ready;
            }
            step_size = (count << 12) / 32;
            count = 32;
kind5_count_ready:
            record->cache_tail.payload.vertex_swarm.initial_child_count =
                record->cache_tail.payload.vertex_swarm.children_remaining = count;
            for (count--; count != -1; count--) {
                effect_construct_record(10, record->type, EFFECT_KIND_VERTEX_SWARM_PARTICLE,
                               &record->position, &record->direction,
                               effect_status.current_index,
                               record->cache_tail.payload.vertex_swarm.actor_index, progress >> 12);
                progress += step_size;
            }
            record->phase = EFFECT_KIND5_PHASE_AWAIT_CHILDREN;
            break;
        }
        case EFFECT_KIND5_PHASE_AWAIT_CHILDREN:
        {
            EffectRecord *child;
            s32 index;

            if (record->updates_remaining >= 2 &&
                record->cache_tail.payload.vertex_swarm.children_remaining != 0) {
                break;
            }
            matches = 0;
            child = effect_status.records;
            for (index = EFFECT_CAPACITY - 1; index != -1;
                 child++, index--) {
                const EffectVertexSwarmParticleAttachment *attachment =
                    &child->cache_tail.payload.vertex_swarm_particle;

                if (child->type == EFFECT_SLOT_FREE ||
                    child->kind != EFFECT_KIND_VERTEX_SWARM_PARTICLE ||
                    attachment->parent_index != effect_status.current_index) {
                    continue;
                }
                if (child->phase == EFFECT_KIND105_PHASE_ATTACHED) {
                    child->updates_remaining = 1;
                    matches++;
                } else {
                    child->phase = EFFECT_KIND105_PHASE_RELEASED;
                }
            }
            if (record->cache_tail.payload.vertex_swarm.actor_index != EFFECT_TARGET_ACTOR_NONE) {
                actor = &actor_status.actors[record->cache_tail.payload.vertex_swarm.actor_index];
                if (record->cache_tail.payload.vertex_swarm.initial_child_count != 0) {
                    actor_apply_magic_to_actor(record->cache_tail.payload.vertex_swarm.actor_index,
                                               (u16)effect_magic_power(record),
                                  magic->damage_components[0], magic->damage_components[1],
                                  magic->damage_components[2], magic->damage_components[3],
                                  magic->damage_components[4], magic->damage_components[5],
                                  magic->damage_components[6], magic->damage_components[7],
                                               (matches << 12) / record->cache_tail.payload.vertex_swarm.initial_child_count,
                                  KF_ENUM_DECODE(KF_ENUM_PROMOTED(ActorDamageFlags),
                              KF_ENUM_ENCODE(u8, record->type & EFFECT_SOURCE_MASK)) | ACTOR_DAMAGE_MAGIC,
                                  &actor->position);
                }
            }
            record->type = EFFECT_SLOT_FREE;
            break;
        }
        }
        break;
    }
    case EFFECT_KIND_VERTEX_SWARM_PARTICLE:
    {
        VECTOR next_position;
        Actor *actor;
        VECTOR vertex_offset;
        VECTOR actor_position;
        VECTOR *position;

        record->rotation.vz += 800;
        if (initial_phase != 2) {
            if (record->cache_tail.payload.vertex_swarm_particle.actor_index == EFFECT_TARGET_ACTOR_NONE) {
                goto kind105_collision;
            }
            actor = &actor_status.actors[record->cache_tail.payload.vertex_swarm_particle.actor_index];

            actor_sample_rotated_animation_vertex(actor,
                          record->cache_tail.payload.vertex_swarm_particle.vertex_index,
                          &vertex_offset);
            position = actor_resolve_group_position(actor, &actor_position);
            next_position.vx = vertex_offset.vx + position->vx;
            next_position.vy = vertex_offset.vy + position->vy;
            next_position.vz = vertex_offset.vz + position->vz;
            goto kind105_actor_phase;
        }
        record->scale_y = record->scale_x = record->scale_x - 128;
        record->direction.vy += 5;
kind105_collision:
        collision = effect_collision_step(100, 0, 0);
        if (collision != COLLISION_HIT_NONE
           && (collision & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
            record->type = EFFECT_SLOT_FREE;
        }
        break;
kind105_actor_phase:
        if (initial_phase != 0) {
            if (initial_phase == 1) {
                goto kind105_phase1;
            }
            break;
        }
        motion = effect_target_motion(&next_position, 300, 50,
                                   500, 150, 10, 0);
        if (motion == EFFECT_MOTION_ARRIVED) {
            EffectRecord *linked =
                &effect_status.records[record->cache_tail.payload.vertex_swarm_particle.parent_index];
            EffectVertexSwarmFanout *linked_fanout = &linked->cache_tail.payload.vertex_swarm;
            if (linked_fanout->children_remaining != 0) {
                --linked_fanout->children_remaining;
            }
            record->phase = EFFECT_KIND105_PHASE_ATTACHED;
        } else {
            if (motion == EFFECT_MOTION_BLOCKED &&
                (pl_ext_7540.collision_cache.flags & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
                EffectRecord *linked =
                    &effect_status.records[record->cache_tail.payload.vertex_swarm_particle.parent_index];
                EffectVertexSwarmFanout *linked_fanout = &linked->cache_tail.payload.vertex_swarm;
                if (linked_fanout->children_remaining != 0) {
                    --linked_fanout->children_remaining;
                }
                record->type = EFFECT_SLOT_FREE;
            }
            break;
        }
kind105_phase1:
        /* Retail copies all four VECTOR words, including the pad;
         * no defining pad store is visible on this path. */
        record->position = next_position;
        if (record->updates_remaining < 2) {
            record->phase = EFFECT_KIND105_PHASE_RELEASED;
            record->updates_remaining = (rand() >> 12) + 16;
            record->direction.vx = vertex_offset.vx >> 1;
            record->direction.vy = vertex_offset.vy >> 1;
            record->direction.vz = vertex_offset.vz >> 1;
        }
        break;
    }
    case EFFECT_KIND_HOMING:
    {
        const EffectHomingTarget *target =
            &record->cache_tail.payload.homing;
        u8 actor_index = target->actor_index;

        if (actor_index == EFFECT_TARGET_ACTOR_PLAYER) {
            VECTOR target_position;

            target_position.vx = cur_avatar_status.camera_position.vx;
            target_position.vy = cur_avatar_status.camera_position.vy - PLAYER_CAMERA_EYE_OFFSET;
            target_position.vz = cur_avatar_status.camera_position.vz;
            motion = effect_target_motion(&target_position, 400, 60,
                                       3000, 0, 10, COLLISION_HEIGHT_CHECK_FLOOR);
        } else if (actor_index != EFFECT_TARGET_ACTOR_NONE) {
            VECTOR target_position;
            const Actor *actor = &actor_status.actors[actor_index];

            target_position.vx = actor->position.vx;
            target_position.vy = actor->position.vy - (actor->collision_height >> 1);
            target_position.vz = actor->position.vz;
            motion = effect_target_motion(&target_position, 600, 50,
                                       0, 0, 10, COLLISION_HEIGHT_CHECK_FLOOR);
        } else {
            goto kind9_unbound;
        }
        if (motion != EFFECT_MOTION_BLOCKED) {
            effect_spawn_motion(record, -1, -3, EFFECT_KIND_9_SPAWN_SCALE, -80,
                                6, 8, 0, EFFECT_SCALE_ONE_QUARTER);
            break;
        }
kind9_impact:
        {
            s32 index;

            effect_apply_current_magic_backstep(pl_ext_7540.collision_cache.flags);
            for (index = 11; index != -1; index--) {
                effect_spawn_motion(record, -1, -2, EFFECT_SCALE_THREE_QUARTERS, -90, 16, 8, 5,
                               EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256);
            }
            effect_scatter_lower_bound(&record->position, 5, EFFECT_KIND_9_SCATTER_SPREAD,
                           EFFECT_SCALE_DOUBLE, EFFECT_SCALE_QUADRUPLE, EFFECT_KIND_9_SCATTER_VARIATION);
            record->type = EFFECT_SLOT_FREE;
        }
        break;
kind9_unbound:
        record->direction.vy += 10;
        collision = effect_collision_step(10, COLLISION_HEIGHT_CHECK_FLOOR, 0);
        if (collision != COLLISION_HIT_NONE) {
            goto kind9_impact;
        }
        effect_spawn_motion(record, -1, -3, EFFECT_KIND_9_SPAWN_SCALE, -80,
                       6, 8, 0, EFFECT_SCALE_ONE_QUARTER);
        break;
    }
    case EFFECT_KIND_PLAYER_HOMING_FAST:
    {
        s32 motion_scale;
        s32 count;

        motion_scale = 7600;
        goto kind33_update;
        case EFFECT_KIND_PLAYER_HOMING:
            motion_scale = 3800;
kind33_update:
            work_target.vx = cur_avatar_status.camera_position.vx;
            work_target.vy = cur_avatar_status.camera_position.vy - PLAYER_CAMERA_EYE_OFFSET;
            work_target.vz = cur_avatar_status.camera_position.vz;
            motion = effect_target_motion(&work_target, 400, 60, 3000, 0, 10, 0);
            effect_spawn_at_lower_bound(&record->position, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500);
            if (motion == EFFECT_MOTION_BLOCKED) {
                effect_apply_current_magic_backstep(pl_ext_7540.collision_cache.flags);
                for (count = 11; count != -1; count--) {
                    effect_spawn_motion(record, -1, -2, EFFECT_SCALE_THREE_QUARTERS, -90, 16, 33, 5,
                               EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256);
                }
                record->type = EFFECT_SLOT_FREE;
            }
            effect_spawn_motion(record, -1, -3, motion_scale,
                       -motion_scale / 48, 6, 33, 0, EFFECT_SCALE_ONE_QUARTER);
            break;
    }
    case EFFECT_KIND_RING_WAVE_BURST:
        switch (initial_phase) {
        case EFFECT_KIND106_PHASE_FLIGHT:
            record->direction.vy += 20;
            collision = effect_collision_step(140, COLLISION_HEIGHT_CHECK_FLOOR, -300);
            if (collision != COLLISION_HIT_NONE) {
                record->position.vx -= record->direction.vx;
                record->position.vy -= record->direction.vy;
                record->position.vz -= record->direction.vz;
                effect_spawn_radial_ring(1, 0, -400, 60);
                effect_spawn_radial_ring(6, 60, -330, 56);
                effect_spawn_radial_ring(8, 140, -170, 40);
                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_106_HIT);
                record->cache_tail.payload.ring_wave_burst.children_remaining = 15;
                record->phase = EFFECT_KIND106_PHASE_AWAIT_CHILDREN;
                record->render_flags = EFFECT_RENDER_HIDDEN;
            } else {
                effect_spawn_motion(record, -1, -3, 6000, -800,
                               6, 8, 0, -1024);
            }
            break;
        case EFFECT_KIND106_PHASE_AWAIT_CHILDREN:
            if (record->cache_tail.payload.ring_wave_burst.children_remaining == 0) {
                record->type = EFFECT_SLOT_FREE;
            }
            break;
        }
        break;
    case EFFECT_KIND_RING_WAVE:
    {
        EffectRecord *parent;

        switch (initial_phase) {
        case EFFECT_KIND8_PHASE_TRAVEL:
        {
            const EffectRingWaveState *kind8 =
                &record->cache_tail.payload.ring_wave;
            VECTOR next;

            record->direction.vy +=
                kind8->vertical_step;
            next.vx = record->position.vx + record->direction.vx;
            next.vy = record->position.vy + record->direction.vy;
            next.vz = record->position.vz + record->direction.vz;
            collision = effect_probe_collision_by_type(&next, 140, COLLISION_HEIGHT_CHECK_FLOOR);
            if (collision != COLLISION_HIT_NONE
               && (collision & COLLISION_HIT_SHAPE_MASK) != COLLISION_HIT_NONE) {
                next.vx = record->position.vx;
                next.vz = record->position.vz;
                if ((effect_probe_collision_by_type(&next, 140,
                                                    COLLISION_HEIGHT_CHECK_FLOOR) & COLLISION_HIT_SHAPE_MASK) == COLLISION_HIT_NONE) {
                    goto kind8_reset_axes;
                }
                if (record->direction.vy < 0) {
                    record->direction.vy = 0;
                    next.vy = record->position.vy;
                } else {
                    parent = &effect_status.records[kind8->parent_index];
                    if (!effect_spawn_at_lower_bound(&next, EFFECT_SCALE_DOUBLE, EFFECT_SPAWN_AMPLITUDE_DOUBLE, 500)) {
                        s32 dx;
                        s32 dz;
                        s32 distance;

                        record->phase = EFFECT_KIND8_PHASE_SPREAD;
                        record->render_flags = EFFECT_RENDER_VISIBLE | EFFECT_RENDER_PITCH_TRANSFORM;
                        record->render_id = EFFECT_MODEL_RING_WAVE_SPREAD;
                        dx = record->position.vx - parent->position.vx;
                        dz = record->position.vz - parent->position.vz;
                        record->rotation.vz = 0;
                        record->direction.vx = vector_xz_to_angle(dx, dz);
                        distance = fixed_vector2_length(dx, dz);
                        record->direction.vz = distance;
                        record->direction.vy = distance;
                        record->scale_z = 0;
                        record->scale_y = 0;
                        record->scale_x = EFFECT_SCALE_ONE_QUARTER;
                        record->scale_threshold.next_probe_phase =
                            ((rand() * 1500) >> 15) + 256;
                        record->updates_remaining = 100;
                        break;
                    }
                    if (parent->cache_tail.payload.ring_wave_burst.children_remaining != 0) {
                        parent->cache_tail.payload.ring_wave_burst.children_remaining--;
                    }
                    record->type = EFFECT_SLOT_FREE;
                    break;
                }
            }
            goto kind8_apply_next;
kind8_reset_axes:
            record->direction.vz = 0;
            record->direction.vx = 0;
kind8_apply_next:
            record->position.vx = next.vx;
            record->position.vy = next.vy;
            record->position.vz = next.vz;
            record->map_layer_mask = pl_ext_7540.collision_cache.layer == 0 ? MAP_LAYER_FIRST : MAP_LAYER_SECOND;
            record->rotation.vz = (record->rotation.vz + 300) & ANGLE_WRAP_MASK;
            effect_spawn_motion(record, -1, EFFECT_SCALE_ONE_QUARTER, FIXED12_ONE, -500, 2, 8, 0);
            break;
            break;
        }
        case EFFECT_KIND8_PHASE_SPREAD:
        {
            const EffectRingWaveState *kind8 =
                &record->cache_tail.payload.ring_wave;
            struct VecXZi forward;

            parent = &effect_status.records[kind8->parent_index];
            angle_to_forward_xz(record->direction.vx, &forward);
            record->position.vx = parent->position.vx +
                ((record->direction.vz * forward.x) >> 12);
            record->position.vz = parent->position.vz +
                ((record->direction.vz * forward.z) >> 12);
            record->direction.vz = fixed_lerp_q12(
                record->direction.vy, 0, record->scale_z);
            record->scale_y = ((u32)(rsin(record->scale_z >> 1) * 25)) >> 5;
            record->scale_z += 64;
            if (record->scale_z >= record->scale_threshold.next_probe_phase) {
                record->scale_threshold.next_probe_phase += 2048;
                collision = collision_query_world(
                    record->position.vx, record->position.vy,
                    record->position.vz, 256, record->scale_y,
                    COLLISION_QUERY_ACTORS | COLLISION_QUERY_PLAYER);
                if (collision != COLLISION_HIT_NONE) {
                    effect_apply_current_magic(collision, 5000, NULL);
                }
            }
            if (record->scale_z >= FIXED12_ONE) {
                record->type = EFFECT_SLOT_FREE;
                if (parent->cache_tail.payload.ring_wave_burst.children_remaining != 0) {
                    parent->cache_tail.payload.ring_wave_burst.children_remaining--;
                }
                break;
            }
            if (rand() < 2048) {
                effect_spawn_motion(record, -1, -2, EFFECT_SCALE_ONE_AND_HALF, -96,
                               12, 39, -17, 128, -64, 64,
                               -100, 128, -64);
            }
            break;
        }
        }
        break;
    }
    case EFFECT_KIND_ACTOR_TURRET:
    {
        EffectActorTurretTargeting *targeting =
            &record->cache_tail.payload.actor_turret;
        s32 distance;
        Actor *actor;

        switch (initial_phase) {
        case EFFECT_KIND10_PHASE_TARGETING:
            collision = effect_collision_step(250, COLLISION_HEIGHT_CHECK_FLOOR, 0);
            if (collision == COLLISION_HIT_NONE && record->updates_remaining >= 2) {
                goto kind10_normal;
            }
            {
                EffectRecord *child;

                effect_scatter_lower_bound(&record->position, 8, 400,
                               EFFECT_SCALE_DOUBLE, EFFECT_KIND_10_SCATTER_SCALE_Z, EFFECT_KIND_10_SCATTER_VARIATION);
                child = effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER,
                                                EFFECT_KIND_ACTOR_TURRET,
                                      &record->position, NULL,
                                      &record->rotation);
                child->phase = EFFECT_KIND10_PHASE_CHILD_WAIT;
                effect_play_spatial_sound(record, EFFECT_SOUND_KIND_10_TARGETING);
            }
        /* fall through */
        case EFFECT_KIND10_PHASE_ACTIVATE:
            record->phase = EFFECT_KIND10_PHASE_EXPAND;
            record->render_id = EFFECT_MODEL_RADIAL_BURST;
            record->lighting_override_index = LIGHTING_EFFECT;
            record->scale_z = 0;
            record->scale_y = 0;
            record->scale_x = 0;
            record->updates_remaining = -1;
            record->type |= EFFECT_TARGET_ACTORS_AND_PLAYER;
            goto kind10_phase1;
kind10_normal:
            record->animation_phase_q12 = (record->animation_phase_q12 + 128)
                & EFFECT_ANIMATION_PHASE_MASK;
            if (targeting->emissions_remaining != 0) {
                VECTOR target;
                VECTOR origin;
                SVECTOR direction;

                effect_sample_world_vertex(record, 0, &origin,
                                           (const SVECTOR *)&record->scale_x);
                actor = &actor_status.actors[targeting->actor_index];
                target.vx = actor->position.vx;
                target.vy = actor->position.vy - (actor->collision_height >> 1);
                target.vz = actor->position.vz;
                vector_direction_scaled(&origin, &target, 800, &direction);
                effect_construct_record(10, record->type, EFFECT_KIND_GROUND_GROWTH_SCATTER, &origin, &direction);
                targeting->emissions_remaining--;
            } else if (rand() < 2048) {
                actor = actor_find_best_in_cone(
                    &record->position, record->rotation.vy,
                    record->rotation.vx, 25000, 800, 800,
                    &distance, 512);
                if (actor != NULL) {
                    targeting->emissions_remaining = 5;
                    targeting->actor_index = actor - actor_status.actors;
                }
            }
            if (rand() < 1024) {
                if (actor_find_best_in_cone(&record->position, record->rotation.vy,
                                   record->rotation.vx, 30000, 800, 800,
                                   &distance, 512) != NULL) {
                    effect_spawn_zero_direction(record, EFFECT_KIND_10_SAMPLE_MODE_FIRST);
                    effect_spawn_zero_direction(record, EFFECT_KIND_10_SAMPLE_MODE_SECOND);
                }
            }
            break;
        case EFFECT_KIND10_PHASE_EXPAND:
kind10_phase1:
            effect_scale_step(EFFECT_KIND_10_MULTIPLIER, EFFECT_KIND_10_LIMIT, 75, EFFECT_KIND_10_FALLOFF, RADIAL_MODE_REACH);
            record->rotation.vy += 64;
            break;
        default:
            record->phase++;
            break;
        }
        break;
    }
shared_phase_increment:
        record->phase++;
        break;
    case EFFECT_KIND_HOLDING_TRAIL:
    {
        EffectTrailRow *row;
        s32 angle;
        Actor *actor;

        switch (initial_phase) {
        case EFFECT_KIND6_PHASE_SPAWN_TRAIL:
        {
            s32 index;
            EffectRecord *child;
            EffectTrailChildLink *link;
            u8 parent_index;

            for (index = 0; index < 8; index++) {
                child = effect_construct_record(
                    10, EFFECT_TYPE_NONE, EFFECT_KIND_HOLDING_TRAIL_SEGMENT, &record->position, &record->direction,
                    &record->rotation, index);

                if (index == 0) {
                    child->render_id = EFFECT_MODEL_HOLDING_TRAIL_HEAD;
                }
                parent_index = effect_status.current_index;
                link = &child->cache_tail.payload.trail_child;
                link->lag_index = index;
                link->parent_index = parent_index;
            }
            child->render_id = EFFECT_MODEL_HOLDING_TRAIL_TAIL;
            record->phase = EFFECT_KIND6_PHASE_TRAIL_FLIGHT;
        }
        /* The spawn tick also runs the phase-one update. */
        case EFFECT_KIND6_PHASE_TRAIL_FLIGHT:
            if (record->updates_remaining < 3) {
kind6_phase3:
                record->phase = EFFECT_KIND6_PHASE_RELEASE_COUNTDOWN;
                record->updates_remaining = -1;
                record->cache_tail.payload.trail.phase_counter = 24;
                break;
            }
            if (effect_aim_and_move(250, 25, 32, 200,
                              0, EFFECT_KIND_6_AIM_PROXIMITY, 100, EFFECT_AIM_TARGET_FILTER) == EFFECT_MOTION_BLOCKED) {
                record->updates_remaining = -1;
                if (pl_ext_7540.collision_cache.flags != COLLISION_HIT_ACTOR) {
                    goto kind6_phase3;
                }
                {
                    u8 actor_index;

                    effect_apply_current_magic(COLLISION_IMPACT_HOLD_ACTOR_ANIMATION |
                                               COLLISION_HIT_ACTOR, 5000, NULL);
                    actor_index = pl_ext_7540.collision_cache.actor_index;
                    record->cache_tail.payload.trail.actor_index = actor_index;
                    actor = &actor_status.actors[record->cache_tail.payload.trail.actor_index];
                    if (actor->target_type == ACTOR_TARGET_DAMAGE_REACTION || actor->target_type == ACTOR_TARGET_DEATH) {
                        record->render_flags = EFFECT_RENDER_VISIBLE;
                        record->render_id = EFFECT_MODEL_HOLDING_TRAIL_HOLD;
                        record->phase = EFFECT_KIND6_PHASE_HOLD_ACTOR;
                        record->cache_tail.payload.trail.phase_counter = 0;
                        record->rotation.vz = 0;
                        record->rotation.vx = 0;
                        record->rotation.pad = -vector_xz_to_angle(
                            record->position.vx - actor->position.vx,
                            record->position.vz - actor->position.vz);
                        goto phase_two;
                    }
                }
                goto kind6_phase3;
            } else {
                u8 frame = record->cache_tail.payload.trail.frame_index + 1;

                record->cache_tail.payload.trail.frame_index = frame;
                if (frame >= 24) {
                    record->cache_tail.payload.trail.frame_index = 0;
                }
                row = &record->cache_tail.payload.trail.rows[record->cache_tail.payload.trail.frame_index];
                angle = record->cache_tail.payload.trail.phase_counter << 4;
                record->cache_tail.payload.trail.phase_counter += 8;
                row->position.vx = record->position.vx;
                row->position.vz = record->position.vz;
                row->position.vy = record->position.vy + (rsin(angle) >> 3);
                row->rotation.vy = record->rotation.vy;
                row->rotation.vz = record->rotation.vz;
                row->rotation.vx = record->rotation.vx + (rcos(angle) >> 4);
            }
            break;
        case EFFECT_KIND6_PHASE_HOLD_ACTOR:
phase_two:  {
                VECTOR scratch;
                VECTOR *position;
                u8 frame;
                s32 radius;

                actor = &actor_status.actors[record->cache_tail.payload.trail.actor_index];
                actor->flags |= ACTOR_FLAG_EFFECT_ANIMATION_HOLD;
                frame = record->cache_tail.payload.trail.frame_index + 1;
                radius = actor->collision_radius;
                record->cache_tail.payload.trail.frame_index = frame;
                if (frame >= 24) {
                    record->cache_tail.payload.trail.frame_index = 0;
                }
                position = actor_resolve_group_position(actor, &scratch);
                record->position = *position;
                record->position.vy -= actor->collision_height >> 1;
                if (record->cache_tail.payload.trail.phase_counter < 17) {
                    s32 scale = fixed_lerp_q12(
                    0, radius, record->cache_tail.payload.trail.phase_counter << 9);

                    record->scale_z = scale;
                    record->scale_x = scale;
                    record->scale_y = fixed_lerp_q12(
                    0, actor->collision_height,
                    record->cache_tail.payload.trail.phase_counter * 350);
                } else if (record->cache_tail.payload.trail.phase_counter >= 60) {
                    record->phase = EFFECT_KIND6_PHASE_BURST;
                    break;
                }
                {
                    angle = record->rotation.pad;
                    record->rotation.pad += 100000 / radius;
                    record->cache_tail.payload.trail.phase_counter++;
                    row = &record->cache_tail.payload.trail.rows[record->cache_tail.payload.trail.frame_index];
                    radius = (radius * 25 << 8) >> 12;
                    row->position.vx = record->position.vx +
                        ((rsin(angle) * radius) >> FIXED12_BITS);
                    row->position.vz = record->position.vz +
                        ((rcos(angle) * radius) >> FIXED12_BITS);
                    row->position.vy = record->position.vy +
                        (rsin(angle << 1) >> 4);
                    row->rotation.vy = -angle - ANGLE_QUARTER_TURN;
                    row->rotation.vz = 0;
                    row->rotation.vx = rcos(angle << 1) >> 4;
                }
                break;
            }
        case EFFECT_KIND6_PHASE_RELEASE_COUNTDOWN:
        {
            u8 frame = ++record->cache_tail.payload.trail.frame_index;

            if (frame >= 24) {
                record->cache_tail.payload.trail.frame_index = 0;
            }
            if (record->cache_tail.payload.trail.phase_counter != 0) {
                record->cache_tail.payload.trail.phase_counter--;
                break;
            }
            goto kind6_release_actor;
        }
        case EFFECT_KIND6_PHASE_BURST:
        {
            s32 index;

            for (index = 31; index != -1; index--) {
                effect_spawn_motion(record, -1, -2, EFFECT_SCALE_THREE_QUARTERS, -90,
                               16, 14, 5, EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE,
                               -320, EFFECT_SPRAY_RANGE, -256);
            }
            goto kind6_release_actor;
        }
        }
        break;
kind6_release_actor:
        actor = &actor_status.actors[record->cache_tail.payload.trail.actor_index];
        actor->flags &= ~ACTOR_FLAG_EFFECT_ANIMATION_HOLD;
        record->type = EFFECT_SLOT_FREE;
        break;
    }
    case EFFECT_KIND_HOLDING_TRAIL_SEGMENT:
    {
        EffectRecord *selected = &effect_status.records[
            record->cache_tail.payload.trail_child.parent_index];
        const EffectTrailRow *snapshot;
        s32 frame_index;

        if (initial_phase == 0 && selected->phase >= 3) {
            record->phase = EFFECT_KIND107_PHASE_FOLLOW;
            record->updates_remaining =
                record->cache_tail.payload.trail_child.lag_index * 3;
        }
        if (selected->phase == EFFECT_KIND6_PHASE_BURST) {
            record->type = EFFECT_SLOT_FREE;
            break;
        }
        frame_index = selected->cache_tail.payload.trail.frame_index -
            record->cache_tail.payload.trail_child.lag_index * 3;
        if (frame_index < 0) {
            frame_index += 24;
        }
        snapshot = &selected->cache_tail.payload.trail.rows[frame_index];
        record->position = snapshot->position;
        record->rotation = snapshot->rotation;
        break;
    }
    case EFFECT_KIND_PARTICLE:
    {
        const EffectParticleMotion *motion =
            &record->cache_tail.payload.particle;

        record->direction.vy +=
            motion->vertical_step;
        record->position.vx += record->direction.vx;
        record->position.vz += record->direction.vz;
        record->scale_x += motion->scale_step;
        record->scale_y = record->scale_z = record->scale_x;
        record->position.vy += record->direction.vy;
        break;
    }
    case EFFECT_KIND_LOWER_BOUND_RIPPLE:
    {
        record->phase++;
        record->scale_y = (rsin(record->phase << 8) *
                           record->cache_tail.payload.lower_bound_ripple.amplitude) >> 12;
        if (record->phase >= 8) {
            record->type = EFFECT_SLOT_FREE;
        }
        break;
    }
    case EFFECT_KIND_DEFENSE_BOOST:
        if (cur_avatar_status.defense_boost_timer == 0) {
            record->type = EFFECT_SLOT_FREE;
        }
        record->rotation.vy += 128;
        break;
    case EFFECT_KIND_ATTACK_BOOST:
        if (cur_avatar_status.attack_boost_timer == 0) {
            record->type = EFFECT_SLOT_FREE;
        }
        record->rotation.vy -= 128;
        break;
    case EFFECT_KIND_HEAL:
        if (record->updates_remaining == 4) {
            cur_avatar_status.vitals.current_hp += 60;
            if (cur_avatar_status.vitals.current_hp >
                cur_avatar_status.vitals.maximum_hp) {
                cur_avatar_status.vitals.current_hp =
                    cur_avatar_status.vitals.maximum_hp;
            }
        }
        interpolate_collision_filter_rows(EFFECT_KIND_16_FILTER_ROW_0, EFFECT_KIND_16_FILTER_ROW_1, EFFECT_KIND_16_FILTER_ROW_2, EFFECT_KIND_16_FILTER_ANGLE,
                       rsin(record->updates_remaining << 8));
        break;
    case EFFECT_KIND_CURE_POISON:
    {
        VECTOR spawn_position;
        SVECTOR spawn_direction;
        EffectRecord *spawned;

        if (record->updates_remaining == 12) {
            cur_avatar_status.poison_timer = 0;
        }
        spawn_position.vx = (rand() >> 5) - 512;
        spawn_position.vy = (rand() >> 8) + 200;
        spawn_position.vz = EFFECT_KIND_14_19_SPAWN_DEPTH;
        spawn_direction.vz = 0;
        spawn_direction.vx = 0;
        spawn_direction.vy = 0;
        spawned = effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &spawn_position,
                                &spawn_direction, 700, -30, 10, 14, -10);
        spawned->map_layer_mask = MAP_LAYER_BOTH;
        spawned->render_flags = EFFECT_RENDER_ALWAYS_VISIBLE | EFFECT_RENDER_SCREEN_SPACE;
        interpolate_collision_filter_rows(160, 180, 220, 18000,
                       rsin(record->updates_remaining << 7));
        break;
    }
    case EFFECT_KIND_HEAL_AND_CURE:
    {
        VECTOR spawn_position;
        SVECTOR spawn_direction;
        EffectRecord *spawned;
        s32 count;

        if (record->updates_remaining == 12) {
            cur_avatar_status.vitals.current_hp += 150;
            if (cur_avatar_status.vitals.current_hp >
                cur_avatar_status.vitals.maximum_hp) {
                cur_avatar_status.vitals.current_hp =
                    cur_avatar_status.vitals.maximum_hp;
            }
            player_cap_status_components(PLAYER_STATUS_FIRST | PLAYER_STATUS_SECOND |
                                         PLAYER_STATUS_THIRD);
        }
        spawn_direction.vz = 0;
        spawn_direction.vx = 0;
        spawn_direction.vy = 0;
        for (count = 3; count != 0; count--) {
            spawn_position.vx = (rand() >> 5) - 512;
            spawn_position.vy = (rand() >> 8) + 200;
            spawn_position.vz = EFFECT_KIND_14_19_SPAWN_DEPTH;
            spawned = effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_PARTICLE, &spawn_position,
                                    &spawn_direction, 700, -30, 10, 18, -10);
            spawned->map_layer_mask = MAP_LAYER_BOTH;
            spawned->render_flags = EFFECT_RENDER_ALWAYS_VISIBLE | EFFECT_RENDER_SCREEN_SPACE;
        }
        interpolate_collision_filter_rows(240, 240, 160, 18000,
                       rsin(record->updates_remaining << 7));
        break;
    }
    case EFFECT_KIND_GRAVITY_SHOT:
        record->direction.vy += 10;
        collision = effect_collision_step(100, COLLISION_HEIGHT_CHECK_FLOOR, -300);
        if (collision != COLLISION_HIT_NONE) {
            effect_apply_current_magic_backstep(collision);
            record->type = EFFECT_SLOT_FREE;
        }
        break;
    case EFFECT_KIND_DROP_FROM_ABOVE_BURST:
        effect_scale_step(EFFECT_KIND_3_MULTIPLIER, EFFECT_KIND_3_LIMIT, EFFECT_KIND_3_INCREMENT, EFFECT_KIND_3_FALLOFF, RADIAL_MODE_REACH);
        break;
    case EFFECT_KIND_DROP_FROM_ABOVE:
    {
        s32 count;

        record->position.vx += record->direction.vx;
        record->position.vy += record->direction.vy;
        record->position.vz += record->direction.vz;
        collision = collision_query_world(record->position.vx, record->position.vy,
                                  record->position.vz, 10, 10,
                                  COLLISION_QUERY_ACTORS | COLLISION_QUERY_MAP_OBJECTS |
                                      COLLISION_QUERY_PLAYER);
        if (collision == COLLISION_HIT_NONE) {
            collision_probe_floor_height(record->position.vx,
                          record->cache_tail.payload.drop_from_above.origin_y,
                          record->position.vz, 0, 0);
            if (record->position.vy < pl_ext_7540.collision_cache.heights.result) {
                goto kind114_particles;
            }
            record->position.vy = pl_ext_7540.collision_cache.heights.result;
        }
        effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DROP_FROM_ABOVE_BURST,
                                &record->position, NULL, 0);
        record->type = EFFECT_SLOT_FREE;
        break;
kind114_particles:
        for (count = 1; count != -1; count--) {
            effect_spawn_motion(record, (rand() * 20) >> 15,
                           -3, 6000, -200, 5, 39, 0, EFFECT_SCALE_ONE_SIXTEENTH);
        }
        break;
    }
    case EFFECT_KIND_PLAYER_HOMING_WITH_FOLLOWERS:
    {
        VECTOR target;
        KF_ENUM_PROMOTED(EffectMotionResult) result;
        s32 count;

        target.vx = cur_avatar_status.camera_position.vx;
        target.vy = cur_avatar_status.camera_position.vy - PLAYER_CAMERA_EYE_OFFSET;
        target.vz = cur_avatar_status.camera_position.vz;
        result = effect_target_motion(&target, 300, 40, 2000, 0, 10, 0);
        if (result == EFFECT_MOTION_BLOCKED) {
            effect_apply_current_magic_backstep(pl_ext_7540.collision_cache.flags);
            for (count = 11; count != -1; count--) {
                effect_spawn_motion(record, -1, -2, EFFECT_SCALE_THREE_QUARTERS, -90, 16, 14, 5,
                               EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256, EFFECT_SPRAY_RANGE, -256);
            }
            record->type = EFFECT_SLOT_FREE;
        } else if (rand() < 16384) {
            effect_construct_record(10, EFFECT_TYPE_NONE, EFFECT_KIND_RECORD_FOLLOWER, &record->position,
                           &record->direction, effect_status.current_index);
        }
        break;
    }
    case EFFECT_KIND_RECORD_FOLLOWER:
    {
        const EffectRecordFollowerTarget *target =
            &record->cache_tail.payload.record_follower;

        effect_target_motion(
            &effect_status.records[target->effect_index].position,
            500, 15, -1, 0, 0, -1);
        break;
    }
    case EFFECT_KIND_FALLING_DROP_BURST:
    {
        record->direction.vy += 20;
        if (record->scale_x < FIXED12_ONE) {
            record->scale_x = record->scale_y = record->scale_z = record->scale_z + EFFECT_SCALE_ONE_EIGHTH;
        }
        if (rand() >= 400) {
            collision = effect_collision_step(180, 0, -300);
            if (collision == COLLISION_HIT_NONE
               || (collision & (COLLISION_HIT_AXIS | COLLISION_HIT_FLOOR)) == COLLISION_HIT_NONE) {
                goto kind120_rotate;
            }
            record->position.vy = pl_ext_7540.collision_cache.heights.result;
        }
        if (rand() < 8192) {
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 0);
            effect_construct_record(10, record->type | EFFECT_TARGET_ACTORS_AND_PLAYER, EFFECT_KIND_DELAYED_BURST,
                           &record->position, NULL, 1);
            effect_play_spatial_sound(record, EFFECT_SOUND_KIND_120_BURST);
        }
        record->type = EFFECT_SLOT_FREE;
kind120_rotate:
        record->rotation.vz += 2700;
        break;
    }
    default:
        break;
    }
    return;
}

void effect_pool_reset(void)
{
    EffectRecord *record = effect_status.records;
    u16 i;

    for (i = 0; i < EFFECT_CAPACITY; i++) {
        record->type = EFFECT_SLOT_FREE;
        record++;
    }
}

void magic_load_records(const MagicRecord *records)
{
    const u32 *source = (const u32 *)records;
    u32 *destination = (u32 *)effect_status.magic_records;
    s32 count;

    for (count = sizeof effect_status.magic_records / sizeof *source; count != 0; count--) {
        *destination++ = *source++;
    }
}

void effect_pool_sweep(void)
{
    EffectRecord *record = effect_status.records;

    effect_status.current_index = 0;
    do {
        if (record->type != EFFECT_SLOT_FREE) {
            effect_status.current_record = record;
            effect_status.current_magic = &effect_status.magic_records[KF_ENUM_ENCODE(u8, record->kind)];
            if (record->updates_remaining != -1) {
                if (--record->updates_remaining == -1) {
                    record->type = EFFECT_SLOT_FREE;
                } else {
                    effect_update_dispatch();
                }
            } else {
                effect_update_dispatch();
            }
        }
        effect_status.current_index++;
        record++;
    } while (effect_status.current_index < EFFECT_CAPACITY);
}
