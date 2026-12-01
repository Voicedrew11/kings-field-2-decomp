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

void notification_draw_quad(const NotificationQuad *source, u16 tpage_flags, const u8 *color)
{
    POLY_FT4 *quad = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor;

    scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4);
    if (scene_display_sys.display_state.primitive_buffer->cursor >
        scene_display_sys.display_state.primitive_buffer->end) {
        return;
    }

    setPolyFT4(quad);
    setSemiTrans(quad, 1);
    quad->x0 = quad->x2 = source->x;
    quad->x1 = quad->x3 = source->x + source->width;
    quad->y0 = quad->y1 = source->y;
    quad->y2 = quad->y3 = source->y + source->height;
    quad->clut = source->clut;
    quad->tpage = source->tpage | tpage_flags;
    quad->u0 = quad->u2 = source->texture_u;
    quad->u1 = quad->u3 = source->texture_u + source->texture_width;
    quad->v0 = quad->v1 = source->texture_v;
    quad->v2 = quad->v3 = source->texture_v + source->texture_height;
    setRGB0(quad, color[0], color[1], color[2]);
    AddPrim((void *)(scene_display_sys.display_state.ordering_table + 1), (void *)quad);
}

void notification_draw(void)
{
    NotificationQuad *quad = notification_quads;
    u8 color[3];

    color[0] = color[1] = color[2] = scene_display_sys.notification_brightness;
    if (quad->kind == SPRITE_END) {
        return;
    }
    do {
        if (quad->kind != SPRITE_HIDDEN) {
            notification_draw_quad(quad, GPU_TPAGE_ABR(RENDER_QUEUE_BLEND_ADD), color);
            notification_draw_quad(quad, GPU_TPAGE_ABR(RENDER_QUEUE_BLEND_SUBTRACT), color);
        }
        quad++;
    } while (quad->kind != SPRITE_END);
}

void notify_enqueue(KF_ENUM_PARAM(NotificationId, s32) message_id, ...)
{
    u8 *head;

    if (message_id > NOTIFICATION_MAX_QUEUED_ID) {
        return;
    }
    head = &scene_display_sys.notification_control.queue_head;
    if (scene_display_sys.notification_message_ids[*head] == NOTIFICATION_NONE) {
        scene_display_sys.notification_message_ids[*head] = message_id;
        if (message_id == NOTIFICATION_PAYLOAD_ID) {
            va_list arguments;
            va_start(arguments, message_id);
            scene_display_sys.notification_payloads[*head] = va_arg(arguments, s32);
            va_end(arguments);
        }
        *head = (*head + 1) & (NOTIFICATION_CAPACITY - 1);
    }
}

void notification_digit_set_v(NotificationDigitSprite *sprite, s32 digit)
{
    sprite->texture_v = digit * 15;
}

static inline void notification_dequeue_group(void)
{
    NotificationControl *control;
    KF_ENUM_STORAGE(NotificationId, s32) id;

    control = &scene_display_sys.notification_control;
    id = scene_display_sys.notification_message_ids[
        scene_display_sys.notification_control.queue_tail];
    do {
        scene_display_sys.notification_message_ids[control->queue_tail] =
            NOTIFICATION_NONE;
        control->queue_tail = (control->queue_tail + 1) & (NOTIFICATION_CAPACITY - 1);
    } while (id == scene_display_sys.notification_message_ids[control->queue_tail]
            && id != NOTIFICATION_PAYLOAD_ID);
    control->effect_phase = NOTIFICATION_IDLE;
}

void notification_update(void)
{
    switch (scene_display_sys.notification_control.effect_phase) {
    case NOTIFICATION_IDLE:
    {
        u8 tail = scene_display_sys.notification_control.queue_tail;
        NotificationId id = scene_display_sys.notification_message_ids[tail];
        if (id == NOTIFICATION_NONE) {
            break;
        }
        scene_display_sys.notification_control.effect_phase = NOTIFICATION_FADE_IN;
        scene_display_sys.notification_brightness = 0;
        scene_display_sys.notification_control.hold_frames = 15;
        if (id == NOTIFICATION_PAYLOAD_ID) {
            u8 digits[24];

            notification_quads[NOTIFICATION_TEXT_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_GOLD_SPRITE].kind = SPRITE_VISIBLE;
            notification_quads[NOTIFICATION_GOLD_SPRITE].texture_u = 128;
            notification_quads[NOTIFICATION_GOLD_SPRITE].texture_v = 42;
            menu_format_number(scene_display_sys.notification_payloads[tail],
                               4, FORMAT_PAD_SPACES, MENU_FORMAT_STYLE_PLAIN, digits);
            notification_quads[NOTIFICATION_ONES_SPRITE].kind = SPRITE_VISIBLE;
            notification_digit_set_v(&notification_quads[NOTIFICATION_ONES_SPRITE], digits[3]);
            notification_quads[NOTIFICATION_TENS_SPRITE].kind = SPRITE_VISIBLE;
            notification_digit_set_v(&notification_quads[NOTIFICATION_TENS_SPRITE], digits[2]);
            notification_quads[NOTIFICATION_HUNDREDS_SPRITE].kind = SPRITE_VISIBLE;
            notification_digit_set_v(&notification_quads[NOTIFICATION_HUNDREDS_SPRITE], digits[1]);
            notification_quads[NOTIFICATION_THOUSANDS_SPRITE].kind = SPRITE_VISIBLE;
            notification_digit_set_v(&notification_quads[NOTIFICATION_THOUSANDS_SPRITE], digits[0]);
        } else {
            notification_quads[NOTIFICATION_TEXT_SPRITE].kind = SPRITE_VISIBLE;
            notification_quads[NOTIFICATION_THOUSANDS_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_HUNDREDS_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_TENS_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_ONES_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_GOLD_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_TEXT_SPRITE].texture_u = (KF_ENUM_VALUE(id) / 18) << 7;
            notification_quads[NOTIFICATION_TEXT_SPRITE].texture_v = (KF_ENUM_VALUE(id) % 18) * 14;
        }
        break;
    }
    case NOTIFICATION_FADE_IN:
        scene_display_sys.notification_brightness += 20;
        if (scene_display_sys.notification_brightness >= 100) {
            scene_display_sys.notification_control.effect_phase = NOTIFICATION_HOLD;
        }
        break;
    case NOTIFICATION_HOLD:
    {
        u8 frames = scene_display_sys.notification_control.hold_frames - 1;
        scene_display_sys.notification_control.hold_frames = frames;
        if (frames == 0) {
            scene_display_sys.notification_control.effect_phase = NOTIFICATION_FADE_OUT;
        }
        break;
    }
    case NOTIFICATION_FADE_OUT:
        scene_display_sys.notification_brightness -= 20;
        if (scene_display_sys.notification_brightness == 0) {
            notification_quads[NOTIFICATION_THOUSANDS_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_HUNDREDS_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_TENS_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_ONES_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_GOLD_SPRITE].kind = SPRITE_HIDDEN;
            notification_quads[NOTIFICATION_TEXT_SPRITE].kind = SPRITE_HIDDEN;
            notification_dequeue_group();
        }
        break;
    }
}
