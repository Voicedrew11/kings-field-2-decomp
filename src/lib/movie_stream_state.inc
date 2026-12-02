#define WAIT_TIME 0x800000
#define RING_SIZE 32
#define SCR_WIDTH 320
#define SCR_HEIGHT 240
#define SLICE_WIDTH_PIXELS 16
#define VLC_BUFFER_HEIGHT 256

static int StrWidth = 0;
static int StrHeight = 0;

static Bool Rewind_Switch;

static long StrFrame;

static long movie_last_frame;

static u_long vlcbuf0[SCR_WIDTH / 2 * VLC_BUFFER_HEIGHT];

static u_long vlcbuf1[SCR_WIDTH / 2 * VLC_BUFFER_HEIGHT];

static u_short imgbuf[7680];

static u_long Ring_Buff[RING_SIZE * SECTOR_SIZE];

static DECENV dec;
