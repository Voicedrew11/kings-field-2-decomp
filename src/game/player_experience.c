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

void player_increment_physical_power_training(void)
{
    cur_avatar_status.physical_power_training++;
    if (cur_avatar_status.physical_power_training >= PLAYER_TRAINING_POINTS_PER_GAIN) {
        cur_avatar_status.base_physical_power++;
        cur_avatar_status.physical_power_training = 0;
        if (cur_avatar_status.base_physical_power > PLAYER_POWER_MAX) {
            cur_avatar_status.base_physical_power = PLAYER_POWER_MAX;
        } else {
            notify_enqueue(NOTIFICATION_PHYSICAL_POWER_INCREASED);
        }
        player_recalculate_combat_stats();
    }
}

void player_increment_magic_training(void)
{
    cur_avatar_status.magic_training++;
    if (cur_avatar_status.magic_training >= PLAYER_TRAINING_POINTS_PER_GAIN) {
        cur_avatar_status.base_magic++;
        cur_avatar_status.magic_training = 0;
        if (cur_avatar_status.base_magic > PLAYER_POWER_MAX) {
            cur_avatar_status.base_magic = PLAYER_POWER_MAX;
        } else {
            notify_enqueue(NOTIFICATION_MAGIC_POWER_INCREASED);
        }
        player_recalculate_combat_stats();
    }
}

void player_add_experience(s16 amount)
{
    const PlayerLevelGrowth *growth;
    u8 level;

    cur_avatar_status.experience += amount;
    if (cur_avatar_status.experience > PLAYER_EXPERIENCE_MAX) {
        cur_avatar_status.experience = PLAYER_EXPERIENCE_MAX;
    }
    while (cur_avatar_status.experience >= cur_avatar_status.next_level_experience) {
        level = cur_avatar_status.level;
        if (cur_avatar_status.level >= PLAYER_LEVEL_MAX) {
            break;
        }
        cur_avatar_status.level = level + 1;
        if (level >= PLAYER_LEVEL_GROWTH_COUNT) {
            growth = &player_lv_grow_list[PLAYER_LEVEL_GROWTH_COUNT - 1];
            cur_avatar_status.vitals.maximum_hp +=
                growth->maximum_hp
                - growth[-1].maximum_hp;
            cur_avatar_status.vitals.maximum_mp +=
                growth->maximum_mp
                - growth[-1].maximum_mp;
            cur_avatar_status.base_physical_power += growth->physical_power_step;
            cur_avatar_status.base_magic += growth->magic_step;
            cur_avatar_status.next_level_experience +=
                growth->experience_threshold
                - growth[-1].experience_threshold;
        } else {
            growth = &player_lv_grow_list[level];
            cur_avatar_status.vitals.maximum_hp = growth->maximum_hp;
            cur_avatar_status.vitals.maximum_mp = growth->maximum_mp;
            cur_avatar_status.base_physical_power += growth->physical_power_step;
            cur_avatar_status.base_magic += growth->magic_step;
            cur_avatar_status.next_level_experience = growth->experience_threshold;
        }
        if (cur_avatar_status.vitals.maximum_hp > PLAYER_VITAL_MAX) {
            cur_avatar_status.vitals.maximum_hp = PLAYER_VITAL_MAX;
        }
        if (cur_avatar_status.vitals.maximum_mp > PLAYER_VITAL_MAX) {
            cur_avatar_status.vitals.maximum_mp = PLAYER_VITAL_MAX;
        }
        if (cur_avatar_status.base_physical_power > PLAYER_POWER_MAX) {
            cur_avatar_status.base_physical_power = PLAYER_POWER_MAX;
        }
        if (cur_avatar_status.base_magic > PLAYER_POWER_MAX) {
            cur_avatar_status.base_magic = PLAYER_POWER_MAX;
        }
        player_recalculate_combat_stats();
        notify_enqueue(NOTIFICATION_LEVEL_UP);
    }
}
