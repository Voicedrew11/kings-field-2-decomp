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

enum {
    /* Colour overlay and sliding panel texture: CLUT word, page, UV origin and size. */
    OVERLAY_CLUT = 0x7bdc,
    COLOR_OVERLAY_TEXTURE_U = 0x80,
    COLOR_OVERLAY_TEXTURE_V = 0xd0,
    COLOR_OVERLAY_TEXTURE_SIZE = 0xf,
    COLOR_OVERLAY_TPAGE = 0x17,
    ACCUMULATED_OVERLAY_TPAGE = 0x37,
    COLOR_OVERLAY_BACK_DEPTH = 0xc
};

void render_textured_quad(s32 x, s32 y, s32 right, s32 bottom,
                          u8 texture_u, u8 texture_v, u8 texture_width,
                          u8 texture_height, u8 semitrans, u16 tpage,
                          u16 clut, u8 red, u8 green, u8 blue, s32 depth)
{
    POLY_FT4 *quad = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor;

    scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4);
    if (scene_display_sys.display_state.primitive_buffer->cursor >
        scene_display_sys.display_state.primitive_buffer->end) {
        return;
    }

    setPolyFT4(quad);
    if (semitrans != TEXTURED_QUAD_OPAQUE) {
        setSemiTrans(quad, semitrans);
    }
    setRGB0(quad, red, green, blue);
    quad->tpage = tpage;
    quad->clut = clut;
    quad->u0 = texture_u;
    quad->v0 = texture_v;
    quad->u1 = texture_u + texture_width;
    quad->v1 = texture_v;
    quad->u2 = texture_u;
    quad->v2 = texture_v + texture_height;
    quad->u3 = texture_u + texture_width;
    quad->v3 = texture_v + texture_height;
    quad->x0 = quad->x2 = x;
    quad->x1 = quad->x3 = right;
    quad->y0 = quad->y1 = y;
    quad->y2 = quad->y3 = bottom;

    if (depth > 0 && (u32)depth < GAME_ORDERING_TABLE_LENGTH) {
        AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)quad);
    }
}

void render_sliding_panel_primary(void)
{
    s32 y = cur_avatar_status.collision_lower_clearance;

    if (y < 240) {
        y += 120;
        if (y < 0) {
            y = 0;
        }
        render_textured_quad(0, y, 320, 240, 128, 192, 15, 15, TEXTURED_QUAD_SEMI_TRANSPARENT, 55,
                             OVERLAY_CLUT, 60, 60, 60, 12);
    }
}

void render_sliding_panel_secondary(void)
{
    s32 y = cur_avatar_status.collision_upper_clearance;

    if (y < 240) {
        y += 120;
        if (y < 0) {
            y = 0;
        }
        render_textured_quad(0, y, 320, 240, 144, 192, 15, 15, TEXTURED_QUAD_SEMI_TRANSPARENT, 55,
                             OVERLAY_CLUT, 60, 60, 60, 12);
    }
}

void render_color_overlay(void)
{
    if (scene_display_sys.color_overlay_control != COLOR_OVERLAY_OFF) {
        render_textured_quad(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                             COLOR_OVERLAY_TEXTURE_U, COLOR_OVERLAY_TEXTURE_V, COLOR_OVERLAY_TEXTURE_SIZE, COLOR_OVERLAY_TEXTURE_SIZE, TEXTURED_QUAD_SEMI_TRANSPARENT,
                             GPU_TPAGE_ABR(scene_display_sys.color_overlay_control & COLOR_OVERLAY_BLEND_MASK)
                             | COLOR_OVERLAY_TPAGE,
                             OVERLAY_CLUT,
                             scene_display_sys.color_overlay_rgb[0],
                             scene_display_sys.color_overlay_rgb[1],
                             scene_display_sys.color_overlay_rgb[2],
                             (scene_display_sys.color_overlay_control & COLOR_OVERLAY_FRONT) != COLOR_OVERLAY_NO_FLAGS
                                 ? 1 : COLOR_OVERLAY_BACK_DEPTH);
    }
}

void render_set_color_overlay(ColorOverlayControl control, u8 red, u8 green, u8 blue)
{
    scene_display_sys.color_overlay_control = control;
    scene_display_sys.color_overlay_rgb[0] = red;
    scene_display_sys.color_overlay_rgb[1] = green;
    scene_display_sys.color_overlay_rgb[2] = blue;
}

void render_accumulated_color_overlay(void)
{
    if (scene_display_sys.color_overlay_sample_count != 0) {
        render_textured_quad(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                      COLOR_OVERLAY_TEXTURE_U, COLOR_OVERLAY_TEXTURE_V, COLOR_OVERLAY_TEXTURE_SIZE, COLOR_OVERLAY_TEXTURE_SIZE, TEXTURED_QUAD_SEMI_TRANSPARENT, ACCUMULATED_OVERLAY_TPAGE, OVERLAY_CLUT,
                      *(s16 *)&scene_display_sys.color_overlay_red_sum /
                          scene_display_sys.color_overlay_sample_count,
                      *(s16 *)&scene_display_sys.color_overlay_green_sum /
                          scene_display_sys.color_overlay_sample_count,
                      *(s16 *)&scene_display_sys.color_overlay_blue_sum /
                          scene_display_sys.color_overlay_sample_count,
                      COLOR_OVERLAY_BACK_DEPTH);
    }
}

void accumulate_color_overlay(s32 first, s32 second, s32 third, s32 scale)
{
    scene_display_sys.color_overlay_sample_count++;
    scene_display_sys.color_overlay_red_sum += (first * scale) >> FIXED12_BITS;
    scene_display_sys.color_overlay_green_sum += (second * scale) >> FIXED12_BITS;
    scene_display_sys.color_overlay_blue_sum += (third * scale) >> FIXED12_BITS;
}
