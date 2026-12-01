#ifndef GAME_NOTIFICATION_QUAD_H
#define GAME_NOTIFICATION_QUAD_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/render_types.h>

/* Eighteen-byte textured rectangle rows used by notifications. */
typedef struct NotificationQuad {
    SpriteState kind;
    u8 texture_u;
    u8 texture_v;
    u8 texture_width;
    u8 texture_height;
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    u16 clut;
    u16 tpage;
} NotificationQuad;

typedef char notification_quad_size[sizeof(NotificationQuad) == 18 ? 1 : -1];
typedef char notification_quad_x_offset[
        offsetof(NotificationQuad, x) == 6 ? 1 : -1];

extern NotificationQuad notification_quads[7];

void notification_draw_quad(const NotificationQuad *source, u16 tpage_flags, const u8 *color);
void notification_draw(void);

#endif
