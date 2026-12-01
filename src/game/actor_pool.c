#include <kf/lib/null.h>
#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/collision_cache.h>
#include <kf/game/map_cell.h>
#include <kf/game/player.h>
#include <psyq/libc.h>
#include <kf/lib/math.h>
#include <kf/lib/types.h>
#include <kf/game/animation.h>
#include <kf/game/audio.h>
#include <kf/game/effect.h>
#include <kf/game/map_object.h>

Actor *actor_pool_find_free(void)
{
    Actor *actor = &actor_status.actors[ACTOR_DYNAMIC_START];
    Actor *found;
    s32 count = ACTOR_DYNAMIC_COUNT - 1;

    do {
        if (actor->slot_state == ACTOR_SLOT_FREE) {
            found = actor;
            goto done;
        }
        actor++;
    } while (--count != -1);
    found = NULL;
done:
    return found;
}

enum {
    ACTOR_HOME_CELL_SHIFT = 11,
    ACTOR_LIGHTING_BLEND_HALF = FIXED12_ONE / 2
};

void actor_set_home_position(Actor *actor)
{
    actor->position.vx = (actor->home_cell_x << ACTOR_HOME_CELL_SHIFT)
        + actor->anchor.home.local_x;
    actor->position.vz = (actor->home_cell_z << ACTOR_HOME_CELL_SHIFT)
        + actor->anchor.home.local_z;
    actor->position.vy = collision_sample_map_layer_height(actor->home_map_layer,
                                        actor->position.vx,
                                        actor->position.vz,
                                        actor->collision_radius,
                                        actor->collision_height);
    if (actor->position.vy >= 0) {
        actor->position.vy = 0;
    }
    if ((actor->flags & ACTOR_FLAG_USE_MAP_LAYER_FLOOR) != ACTOR_FLAGS_NONE) {
        actor->position.vy = COLLISION_CACHE_HEIGHT;
    }
    if ((actor->flags & ACTOR_FLAG_LINKED) == ACTOR_FLAGS_NONE) {
        actor->position.vy += actor->vertical_anchor_offset;
    }
}

void actor_copy_group_defaults(Actor *actor)
{
    const TargetGroup *group = &actor_status.target_groups[actor->group_index];
    u16 value;

    actor->definition_id = group->definition_id;
    actor->health = group->health_or_vertex.initial_health;
    actor->collision_radius = group->collision_radius;
    actor->collision_height = group->collision_height;
    actor->flags = group->initial_actor_flags;
    value = group->initial_model_scale_q12;
    actor->model_scale_z = value;
    actor->model_scale_y.value = value;
    actor->model_scale_x = value;
}

void actor_initialize_from_group(Actor *actor)
{
    actor_copy_group_defaults(actor);
    actor->lifecycle = ACTOR_LIFECYCLE_ACTIVE;
    actor->animation_id = ANIMATION_CLIP_FIRST;
    actor->animation_phase = 0;
    actor->zeroed_on_group_init = 0;
    actor->vertical_motion_state = ACTOR_VERTICAL_MOTION_NONE;
    actor->target_type = ACTOR_TARGET_IDLE;
    actor->target_action_state = ACTOR_TARGET_ACTION_UNSELECTED;
    actor->target = NULL;
    if ((actor->placement_flags & ACTOR_PLACEMENT_KEEP_INITIAL_YAW) == 0) {
        actor->rotation.y = rand() >> RANDOM_ANGLE_SHIFT;
    }
    actor->motion.vector.vz = 0;
    actor->motion.vector.vy = 0;
    actor->motion.vector.vx = 0;
    actor->turn_rate = 0;
    actor->lighting_override = LIGHTING_ACTOR_DEFAULT;
    actor->lighting_blend = ACTOR_LIGHTING_BLEND_HALF;
    if ((actor->flags & ACTOR_FLAG_BLENDED_MODEL) != ACTOR_FLAGS_NONE) {
        actor->render_mode = RENDER_QUEUE_BLEND_ADD;
    } else {
        actor->render_mode = RENDER_QUEUE_TEXTURED;
    }
    map_cell_add_layer_occupancy(actor->position.vx, actor->position.vz, actor->collision_radius, 1);
}

void actor_set_lifecycle_and_home_position(Actor *actor)
{
    actor->lifecycle = ACTOR_LIFECYCLE_DISABLED;
    actor_set_home_position(actor);
}

void actor_disable_type3_transition_actors(void)
{
    Actor *actor = actor_status.actors;
    s32 remaining = ACTOR_CAPACITY - 1;

    do {
        if (actor->slot_state == ACTOR_SLOT_PERSISTENT &&
            actor->lifecycle == ACTOR_LIFECYCLE_ACTIVE &&
            actor->target_type == ACTOR_TARGET_DEATH &&
            actor->target_action_state == ACTOR_TARGET_ACTION_RETARGET_BLOCKED &&
            (actor->action_state.signed_state != ACTOR_DEATH_STATE_ANIMATE ||
             actor->animation_phase > ACTOR_ANIMATION_PHASE_PERIOD / 2)) {
            ((void (*)(Actor *)) asset_status.active_table[19])(actor);
            actor_set_lifecycle_and_home_position(actor);
        }
        actor++;
    } while (--remaining != -1);
}

void actor_prepare_and_initialize(Actor *actor)
{
    actor->rotation.z = 0;
    actor->rotation.x = 0;
    actor->current_map_layer = actor->home_map_layer;
    actor->rotation.y = actor->anchor.home.yaw;
    actor_set_home_position(actor);
    actor_initialize_from_group(actor);
    if (actor->slot_state == ACTOR_SLOT_HOMEBOUND) {
        actor->current_map_layer = MAP_LAYER_NONE;
    }
}

void actor_prepare_and_initialize_by_index(u16 actor_index)
{
    actor_prepare_and_initialize(&actor_status.actors[actor_index]);
}

void actor_pool_clear(void)
{
    Actor *actor;
    u16 index;

    actor_status.actor_update_frame_count = 0;
    actor = actor_status.actors;
    for (index = 0; index < ACTOR_CAPACITY; index++, actor++) {
        actor->slot_state = ACTOR_SLOT_FREE;
        actor->lifecycle = ACTOR_LIFECYCLE_DORMANT;
        actor->animation_cache = NULL;
    }
    actor_status.actor_overlap_exclusion_flags = ACTOR_FLAGS_NONE;
}
