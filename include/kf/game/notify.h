#ifndef GAME_NOTIFY_H
#define GAME_NOTIFY_H

#include <kf/lib/types.h>
#include <kf/game/notification_quad.h>
#include <kf/game/notify_types.h>

enum {
    NOTIFICATION_TEXT_SPRITE = 0,
    NOTIFICATION_GOLD_SPRITE = 1,
    NOTIFICATION_ONES_SPRITE = 2,
    NOTIFICATION_TENS_SPRITE = 3,
    NOTIFICATION_HUNDREDS_SPRITE = 4,
    NOTIFICATION_THOUSANDS_SPRITE = 5,
    NOTIFICATION_SPRITE_COUNT = 6
};

/* Digit helpers operate on the same complete notification descriptor rows. */
typedef NotificationQuad NotificationDigitSprite;

typedef char notification_digit_sprite_size[sizeof(NotificationDigitSprite) == 18 ? 1 : -1];

void notify_enqueue(KF_ENUM_PARAM(NotificationId, s32) message_id, ...);
void notification_digit_set_v(NotificationDigitSprite *sprite, s32 digit);
void notification_update(void);

#endif
