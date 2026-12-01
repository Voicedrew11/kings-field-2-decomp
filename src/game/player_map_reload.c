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

void player_restore_equipment_effects(void)
{
    player_set_equipment_slot(OBJECT_NONE, EQUIPMENT_SLOT_NONE);
    player_equip_weapon(cur_avatar_status.equipped_weapon_id);
    player_reset_view();
    if (cur_avatar_status.defense_boost_timer != 0) {
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_DEFENSE_BOOST,
                                &cur_avatar_status.camera_position, NULL);
    }
    if (cur_avatar_status.attack_boost_timer != 0) {
        effect_construct_record(10, EFFECT_USE_PLAYER_MAGIC, EFFECT_KIND_ATTACK_BOOST,
                                &cur_avatar_status.camera_position, NULL);
    }
    player_recalculate_combat_stats();
}

void player_reload_map_resources(s32 first, s32 second, s32 third, s32 fourth, s32 fifth, s32 optional_resource)
{
    cd_request_wait_idle();
    asset_status.active_resource_ids[RESOURCE_SLOT_MAP_REGION] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_TMD] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_TIM] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_VAB] = RESOURCE_ACTIVE_UNINITIALIZED;
    asset_status.active_resource_ids[RESOURCE_SLOT_SEQUENCE] = RESOURCE_ACTIVE_UNINITIALIZED;
    resource_request_transition(first, second, third,
                                RESOURCE_REQUEST_KEEP, RESOURCE_REQUEST_KEEP,
                                RESOURCE_OFFSET_NO_SHIFT, RESOURCE_OFFSET_NO_SHIFT,
                                RESOURCE_OFFSET_NO_SHIFT);
    do {
        cd_request_yield();
        resource_advance_transition();
    } while (asset_status.transition_active);
    cd_request_wait_idle();
    DrawSync(0);
    VSync(0);
    DrawSync(0);
    VSync(0);
    if (optional_resource != RESOURCE_REQUEST_KEEP) {
        resource_request_transition(RESOURCE_REQUEST_KEEP, RESOURCE_REQUEST_KEEP,
                                    optional_resource, RESOURCE_REQUEST_KEEP,
                                    RESOURCE_REQUEST_KEEP, RESOURCE_OFFSET_NO_SHIFT,
                                    RESOURCE_OFFSET_NO_SHIFT, RESOURCE_OFFSET_NO_SHIFT);
        do {
            cd_request_yield();
            resource_advance_transition();
        } while (asset_status.transition_active);
        cd_request_wait_idle();
        DrawSync(0);
        VSync(0);
        DrawSync(0);
        VSync(0);
    }

    player_sync_position_to_map();
    reset_collision_rows_and_overlay();
    render_frames_with_color_overlay(COLOR_OVERLAY_SUBTRACT | COLOR_OVERLAY_FRONT, FIXED12_ONE, FIXED12_ONE, 0);
    if (scene_display_sys.asset_registry_entries[MO_ON_DEMAND_MODEL_SLOT] == NULL) {
        resource_tmd_queue_read(RESOURCE_ARCHIVE_MO, MO_ON_DEMAND_MODEL_ENTRY, MO_ON_DEMAND_MODEL_SLOT);
    }
    cd_request_wait_idle();
    render_frames_with_color_overlay(COLOR_OVERLAY_SUBTRACT | COLOR_OVERLAY_FRONT, FIXED12_ONE, 0, -128);
    resource_request_transition(RESOURCE_REQUEST_KEEP, RESOURCE_REQUEST_KEEP,
                                RESOURCE_REQUEST_KEEP, fourth, fifth,
                                RESOURCE_OFFSET_NO_SHIFT, RESOURCE_OFFSET_NO_SHIFT,
                                RESOURCE_OFFSET_NO_SHIFT);
}
