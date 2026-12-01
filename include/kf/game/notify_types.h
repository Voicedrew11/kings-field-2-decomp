#ifndef GAME_NOTIFY_TYPES_H
#define GAME_NOTIFY_TYPES_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/* Cells of the notification message atlas (row id % 18, column id / 18). */
KF_ENUM_BEGIN(NotificationId, u8)
    NOTIFICATION_LEVEL_UP = 0,
    NOTIFICATION_MAGIC_LEARNED = 1,
    NOTIFICATION_SOCKET_REFUSED = 4,
    NOTIFICATION_CONTAINER_ALREADY_OPENED = 6,
    NOTIFICATION_RECALL_SOCKET_EMPTY = 16,
    /* game_counter_increment refuses a counter already at 99. */
    NOTIFICATION_CANNOT_CARRY_MORE = 18,
    /* An unhandled scene command, or a shortcut item with none left. */
    NOTIFICATION_NOTHING_HAPPENS = 20,
    NOTIFICATION_PAYLOAD_ID = 21,
    NOTIFICATION_REFILL_REFUSED = 22,
    NOTIFICATION_PHYSICAL_POWER_INCREASED = 31,
    NOTIFICATION_MAGIC_POWER_INCREASED = 32,
    /* The full-MP, magic-boost and map-marker timers ran out. */
    NOTIFICATION_EFFECT_EXPIRED = 34,
    NOTIFICATION_MAX_QUEUED_ID = 239,
    NOTIFICATION_NONE = 0xff
KF_ENUM_END(NotificationId)

/* notification_update: wait for a message, fade in, hold, fade out. */
KF_ENUM_BEGIN(NotificationPhase, u8)
    NOTIFICATION_IDLE = 0,
    NOTIFICATION_FADE_IN = 1,
    NOTIFICATION_HOLD = 2,
    NOTIFICATION_FADE_OUT = 3
KF_ENUM_END(NotificationPhase)

#endif
