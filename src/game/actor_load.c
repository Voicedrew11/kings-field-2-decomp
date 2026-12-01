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

void actor_fixup_group_targets(void)
{
    TargetGroup *group = actor_status.target_groups;
    s32 group_index;
    s32 slot_index;
    TargetReference *slot;

    group_index = 0;
    while (group_index < COUNTOF(actor_status.target_groups)) {
        if (group->definition_id == TARGET_GROUP_DEFINITION_END) {
            break;
        }
        slot = group->targets;
        for (slot_index = 0; slot_index < COUNTOF(group->targets); slot_index++, slot++) {
            if (slot->relative_offset == -1) {
                slot->pointer = NULL;
            } else {
                slot->pointer = (TargetCandidate *)
                    &actor_status.target_candidate_blob[slot->relative_offset];
            }
        }
        group_index++;
        group++;
    }
}

void actor_load_records(const ActorLoadRecord *records)
{
    Actor *actor = actor_status.actors;
    u16 remaining = ACTOR_CAPACITY - 1;

    do {
        actor->slot_state = records->slot_state;
        if (actor->slot_state != ACTOR_SLOT_FREE) {
            const TargetGroup *group;

            actor->group_index = records->group_index;
            actor->zeroed_on_spawn = 0;
            actor->placement_flags = records->placement_flags;
            actor->home_map_layer = records->home_map_layer;
            actor->home_cell_z = records->cell_z;
            actor->home_cell_x = records->cell_x;
            actor->spawn_chance = records->spawn_chance;
            actor->death_drop_object_id = records->death_drop_object_id;
            actor->anchor.home.yaw = records->home_yaw;
            actor->anchor.home.local_z = records->home_local_z;
            actor->anchor.home.local_x = records->home_local_x;
            actor->vertical_anchor_offset = records->vertical_anchor_offset;
            actor->lifecycle = ACTOR_LIFECYCLE_DORMANT;
            actor->target_type = ACTOR_TARGET_IDLE;
            actor->target_action_state = ACTOR_TARGET_ACTION_UNSELECTED;
            actor->target = NULL;

            group = &actor_status.target_groups[actor->group_index];
            actor_copy_group_defaults(actor);
            actor_set_home_position(actor);
            actor->render_depth = group->render_depth;
            if ((actor->flags & ACTOR_FLAG_LINKED) != ACTOR_FLAGS_NONE) {
                if (actor->slot_state == ACTOR_SLOT_HOMEBOUND) {
                    if (actor->anchor.linked_actor.vertex_index == -1) {
                        actor->anchor.linked_actor.vertex_index = group->health_or_vertex.linked_vertex_fallback;
                    }
                    if (actor->vertical_anchor_offset == -1) {
                        actor->vertical_anchor_offset = group->default_vertical_anchor_offset;
                    }
                } else {
                    actor->slot_state = ACTOR_SLOT_LINKED_COMPANION;
                    actor->vertical_anchor_offset = 0;
                }
            }
        } else {
            actor->lifecycle = ACTOR_LIFECYCLE_DORMANT;
        }
        records++;
        actor++;
    } while (remaining-- != 0);
}
