#include <kf/game/map_placed.h>
#include <psyq/pad.h>
#include <kf/lib/null.h>
#include <kf/game/animation.h>
#include <psyq/libc.h>
#include <psyq/sdk.h>
#include <kf/game/graphics.h>
#include <kf/game/player.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>
#include <kf/game/tmd_packets.h>
#include <kf/lib/math.h>
#include <kf/game/callback.h>
#include <kf/game/map_cell.h>
#include <kf/game/memory.h>
#include <kf/game/asset.h>
#include <kf/game/render_model.h>
#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <kf/game/menu.h>
#include <kf/game/notification_quad.h>
#include <kf/game/notify.h>

void display_toggle_buffer_index(void)
{
    scene_display_sys.display_state.buffer_index =
        display_next_buffer(scene_display_sys.display_state.buffer_index);
}

void render_game_frame(const VECTOR *position, const SVECTOR *rotation)
{
    s32 remainder;
    s32 hp_hundreds;
    s32 hp_tens;
    s32 hp_ones;
    s32 mp_hundreds;
    s32 mp_tens;
    s32 mp_ones;
    s32 attack_width;
    s32 magic_width;
    s32 yaw_delta;
    SpriteState row_state;

    display_set_view_transform(position, rotation);
    floor_item_update_textures();
    notification_update();
    build_camera_map_cell_layer_masks();
    display_begin_frame();
    pool_mark_allocated();
    render_player_weapon();

    /* The option bytes encode HIDDEN/VISIBLE directly. */
    render_model_rows[0].state = KF_ENUM_DECODE(SpriteState,
        KF_ENUM_VALUE(cur_avatar_status.compass_enabled));
    row_state = KF_ENUM_DECODE(SpriteState, KF_ENUM_VALUE(cur_avatar_status.hud_gauges_enabled));
    render_model_rows[13].state = row_state;
    render_model_rows[12].state = row_state;
    render_model_rows[11].state = row_state;
    render_model_rows[10].state = row_state;
    render_model_rows[9].state = row_state;
    render_model_rows[8].state = row_state;
    render_model_rows[7].state = row_state;
    render_model_rows[6].state = row_state;
    render_model_rows[5].state = row_state;
    render_model_rows[4].state = row_state;
    render_model_rows[3].state = row_state;
    render_model_rows[2].state = row_state;
    render_model_rows[1].state = row_state;

    yaw_delta = render_model_yaw_smoothing_accumulator +
        angle_shortest_delta(render_model_rows[0].rotation.vy,
                                     scene_display_sys.render_state.view_rotation.vy);
    render_model_yaw_smoothing_accumulator = yaw_delta;
    if (yaw_delta > 0) {
        render_model_yaw_smoothing_accumulator = yaw_delta - ((yaw_delta + 7) >> 3);
    } else if (yaw_delta < 0) {
        render_model_yaw_smoothing_accumulator = yaw_delta - ((yaw_delta - 7) >> 3);
    }

    remainder = cur_avatar_status.vitals.current_hp % 1000;
    hp_hundreds = remainder / 100;
    hp_tens = (remainder % 100) / 10;
    hp_ones = remainder % 10;
    remainder = cur_avatar_status.vitals.current_mp % 1000;
    mp_hundreds = remainder / 100;
    mp_tens = (remainder % 100) / 10;
    mp_ones = remainder % 10;
    attack_width = cur_avatar_status.attack_charge_current * 204 / 5000;
    magic_width = cur_avatar_status.magic_charge * 204 / 5000;

    render_model_rows[0].rotation.vy +=
        render_model_yaw_smoothing_accumulator >> 6;
    render_model_rows[0].rotation.vx = scene_display_sys.render_state.view_rotation.vx;
    render_model_rows[3].asset_id = hp_hundreds + 3;
    render_model_rows[4].asset_id = hp_tens + 3;
    render_model_rows[5].asset_id = hp_ones + 3;
    render_model_rows[6].asset_id = mp_hundreds + 3;
    render_model_rows[7].asset_id = mp_tens + 3;
    render_model_rows[8].asset_id = mp_ones + 3;
    render_model_rows[9].scale.vx = attack_width;
    render_model_rows[10].scale.vx = magic_width;

    render_active_model_rows();
    notification_draw();
    render_map_cell_window();
    render_scene_and_update_resources();
    render_sliding_panel_primary();
    render_sliding_panel_secondary();
    render_color_overlay();
    render_accumulated_color_overlay();
    display_present_frame();
    cd_wait_two_vsyncs();
    pool_release_stale();
}

enum {
    MENU_MODEL_BACK_COLOR = 60,
    MENU_MODEL_GEOM_SCREEN = 200,
    MENU_MODEL_FOG_NEAR = 0x59d8
};

void menu_render_item_model(void)
{
    SetBackColor(MENU_MODEL_BACK_COLOR, MENU_MODEL_BACK_COLOR, MENU_MODEL_BACK_COLOR);
    SetGeomScreen(MENU_MODEL_GEOM_SCREEN);
    tmd_select(TMD_SLOT_MENU_ITEM);
    tmd_select_object_vertices(0);
    fog_set_near(MENU_MODEL_FOG_NEAR);
    tmd_project_vertices_with_fog(tmd_get_object(0)->vertex_count);
    render_enqueue_textured_tmd(0, 0);
}

void asset_registry_load_tmd_archive(u16 first_asset_id, u8 *archive)
{
    u16 count = *(u16 *)archive;

    archive += ASSET_ARCHIVE_HEADER_BYTES;
    while (count-- != 0) {
        AssetHeader *asset = (AssetHeader *)archive;
        u32 size = asset->byte_size;

        if (size >= ASSET_MIN_REGISTERED_BYTES) {
            scene_display_sys.asset_registry_entries[first_asset_id] = asset;
            asset_registry_select(first_asset_id);
            tmd_prepare_primitive_indices(scene_display_sys.tmd_state.current_asset);
        }
        archive += size;
        first_asset_id++;
    }
}

void asset_registry_set(u16 index, AssetHeader *asset)
{
    scene_display_sys.asset_registry_entries[index] = asset;
    asset_registry_select(index);
    tmd_prepare_primitive_indices(scene_display_sys.tmd_state.current_asset);
}

void asset_registry_select(u16 index)
{
    AssetHeader *asset = scene_display_sys.asset_registry_entries[index];

    scene_display_sys.tmd_state.current_asset = ASSET_TMD(asset);
}
