#ifndef DISPLAY_H
#define DISPLAY_H
#include <kf/lib/types.h>
#include <kf/lib/gpu.h>
#include <psyq/sdk.h>

/* Double-buffered display state shared by OPEN.EXE and END.EXE. */
enum {
    ORDERING_TABLE_LENGTH = 1024,
    DISPLAY_HEIGHT = 240,
    PRIMITIVE_BUFFER_BYTES = 0x2000
};

typedef struct {
    DRAWENV draw;
    DISPENV disp;
    u_long ordering_table[ORDERING_TABLE_LENGTH];
    POLY_FT4 *primitives;
} DisplayBuffer;

typedef char display_buffer_size[sizeof(DisplayBuffer) == 0x1074 ? 1 : -1];

/* PSYLINK places exported COMMON by a hash of the symbol's spelling, and the
 * retail OPEN and END layouts need different spellings for these globals.
 * The names fit the retail bucket order (kf common-order); the original
 * spellings are unknown. */
#ifdef KF_END
#define display_current ed_cdb
#define display_buffers disp_db
#define display_primitives ending_draw_primitive_pool
#define current_poly_ft4 ending_current_poly_ft4
#elif defined(KF_OPEN)
#define display_current opening_cdb
#define display_buffers op_bufs
#define display_primitives draw_packets
#define current_poly_ft4 cur_poly
#endif

extern DisplayBuffer display_buffers[2];
extern DisplayBuffer *display_current;
extern u8 display_primitives[2][PRIMITIVE_BUFFER_BYTES];
extern POLY_FT4 *current_poly_ft4;
/* OPEN.EXE only: darkening applied to committed quads; cleared per frame. */
extern u8 open_screen_shade;

void display_initialize(void);
void display_begin_frame(void);
void display_present_frame(void);

#endif
