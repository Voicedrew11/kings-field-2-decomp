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

/* Port: the mailbox bytes at retail 0x800102f0 and 0x800102f8 are runtime
 * variables (src/runtime/kernel.cpp); retail addresses are not host pointers. */
extern u8 kf_psx_overlay_request;
extern u8 kf_psx_overlay_mailbox_flag;
#define OVERLAY_MAILBOX (&kf_psx_overlay_request)
#define OVERLAY_MAILBOX_FLAG (&kf_psx_overlay_mailbox_flag)

extern u8 BSS_END[];

enum {
    OVERLAY_STACK_BYTES = 0x8000
};

/* Port: GAME's retail heap ran from BSS_END (0x801da018) to the stack bottom.
 * The runtime owns the host allocation; only its size is retained. */
#define KF_GAME_HEAP_BYTES (0x801f8000u - 0x801da018u)

#define OVERLAY_RAM_END (0x80000000u + MAIN_RAM_BYTES)
#define OVERLAY_STACK_BOTTOM (OVERLAY_RAM_END - OVERLAY_STACK_BYTES)

#endif
