#ifndef OVERLAY_H
#define OVERLAY_H
#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>

enum {
    OVERLAY_OPEN = 0,
    OVERLAY_GAME = 1,
    OVERLAY_END = 2
};

extern u8 *overlay_next_request;

#define OVERLAY_MAILBOX ((u8 *)0x800102f0)
#define OVERLAY_MAILBOX_FLAG ((u8 *)0x800102f8)

extern u8 BSS_END[];

enum {
    OVERLAY_STACK_BYTES = 0x8000
};

#define OVERLAY_RAM_END (0x80000000u + MAIN_RAM_BYTES)
#define OVERLAY_STACK_BOTTOM (OVERLAY_RAM_END - OVERLAY_STACK_BYTES)

#endif
