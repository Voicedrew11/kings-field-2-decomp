/*
 * Private state of the streaming movie tutorial, as linked into each image's
 * movie unit. Retail keeps the two zero words in that unit's .sdata, the flag
 * and frame number in its .sbss and the buffers in fixed .bss, so all of them
 * are statics of one translation unit with the movie player. Include before
 * the player's functions; movie_stream.inc supplies the str* helpers after
 * them.
 */

#define WAIT_TIME 0x800000
#define RING_SIZE 32
#define SCR_WIDTH 320
#define SCR_HEIGHT 240
#define SLICE_WIDTH_PIXELS 16
#define VLC_BUFFER_HEIGHT 256

/* TUTO0.C's movie size; nothing in either retail image reads them. */
static int StrWidth = 0;
static int StrHeight = 0;

static KfBool Rewind_Switch;

static long StrFrame;

/* Last frame of the movie being played; the player sets it per movie. */
static long movie_last_frame;

static u_long vlcbuf0[SCR_WIDTH / 2 * VLC_BUFFER_HEIGHT];

static u_long vlcbuf1[SCR_WIDTH / 2 * VLC_BUFFER_HEIGHT];

static u_short imgbuf[7680];

static u_long Ring_Buff[RING_SIZE * SECTOR_SIZE];

static DECENV dec;
