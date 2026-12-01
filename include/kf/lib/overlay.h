#ifndef OVERLAY_H
#define OVERLAY_H
#include <kf/lib/types.h>
#include <kf/lib/memory_layout.h>

/* The mailbox byte (OVERLAY_MAILBOX below) through which an overlay names the next program for the
 * PSX.EXE loader (0 = OPEN, 1 = GAME, 2 = END). Each program reaches it
 * through its own initialized pointer; how the original spelled the address
 * is unresolved. */
enum {
    OVERLAY_OPEN = 0,
    OVERLAY_GAME = 1,
    OVERLAY_END = 2
};

extern u8 *overlay_next_request;
/* Fixed bytes just past PSX.EXE's linked .bss (whose end is BSS_END below): PSX clears
 * the flag at boot, GAME stores the request and the flag, and US OPEN reads
 * the flag (1 skips the opening movies), all through unrelocated constant
 * addresses. No program allocates them. */
#define OVERLAY_MAILBOX ((u8 *)0x800102f0)
#define OVERLAY_MAILBOX_FLAG ((u8 *)0x800102f8)

/* End of the program's linked .bss. */
extern u8 BSS_END[];

enum {
    OVERLAY_STACK_BYTES = 0x8000
};

#define OVERLAY_RAM_END (0x80000000u + MAIN_RAM_BYTES)
#define OVERLAY_STACK_BOTTOM (OVERLAY_RAM_END - OVERLAY_STACK_BYTES)

#endif
