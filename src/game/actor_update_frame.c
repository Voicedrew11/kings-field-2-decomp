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

void actor_update_frame(void)
{
    Actor *actor;

    actor_status.active_actor_count = 0;
    actor = actor_status.actors;
    actor_status.current_actor_slot_index = 0;
    do {
        if (actor->slot_state != ACTOR_SLOT_FREE) {
            actor_bind_current(actor);
            if (((actor_status.actor_update_frame_count & 3) ==
                 (actor_status.current_actor_slot_index & 3)) ||
                cur_avatar_status.force_actor_lifecycle_refresh != 0 ||
                cur_avatar_status.death_state == PLAYER_REACTION_MAP_OBJECT_FOLLOW) {
                actor_update_lifecycle_for_player_range();
            }

            if (actor->lifecycle == ACTOR_LIFECYCLE_ACTIVE) {
                if ((actor_status.actor_update_frame_count & 3) ==
                    (actor_status.active_actor_count & 3)) {
                    actor_select_target_for_player_distance();
                }
                actor_update_behavior();
                actor_status.active_actor_count++;
            }

            if ((actor_status.active_group->initial_actor_flags &
                 ACTOR_FLAG_MAP_OBJECT_ATTACHED) != ACTOR_FLAGS_NONE) {
                MapObject *object =
                    &map_objects_slots.objects[actor->anchor.object_link.attached_object_slot];
                s32 object_z;

                actor->position.vx = object->position.vx;
                actor->position.vy = object->position.vy - 500;
                object_z = object->position.vz;
                actor->position.vz = object_z;
                if (actor->lifecycle == ACTOR_LIFECYCLE_ACTIVE) {
                    actor->rotation.y = vector_xz_to_angle(
                        cur_avatar_status.camera_position.vx - actor->position.vx,
                        cur_avatar_status.camera_position.vz - object_z);
                }
            }
        }
        actor++;
        actor_status.current_actor_slot_index++;
    } while (actor_status.current_actor_slot_index < ACTOR_CAPACITY);

    actor_status.actor_update_frame_count++;
    actor_bind_current(NULL);
}
