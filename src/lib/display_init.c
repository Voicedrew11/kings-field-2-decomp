#include <kf/lib/display.h>

enum {
    DISPLAY_PROJECTION_DISTANCE = 320,
    DISPLAY_DITHERING_ENABLED = 1,
    DISPLAY_OUTPUT_ENABLED = 1
};

/* OPEN starts a full GPU reset and a 640-pixel black frame; END keeps the
 * display environment across its overlay hand-over and uses a 320-pixel
 * frame with a white background. Both clear the background. */
#ifdef KF_END
#define DISPLAY_RESET_MODE KF_GPU_RESET_KEEP_DISPLAY
#define DISPLAY_WIDTH 320
#define DISPLAY_BACKGROUND_LEVEL 255
#else
#define DISPLAY_RESET_MODE KF_GPU_RESET_FULL
#define DISPLAY_WIDTH 640
#define DISPLAY_BACKGROUND_LEVEL 0
#endif
#define DISPLAY_CLEARS_BACKGROUND 1

/* OPEN and END spell these differently; see <kf/lib/display.h>. */
#ifdef KF_END
KfDisplayBuffer *ed_cdb;

KfDisplayBuffer disp_db[2];

u8 ending_draw_primitive_pool[2][KF_PRIMITIVE_BUFFER_BYTES];
#else
KfDisplayBuffer *opening_cdb;

KfDisplayBuffer op_bufs[2];

u8 draw_packets[2][KF_PRIMITIVE_BUFFER_BYTES];
#endif

void display_initialize(void)
{
    ResetGraph(DISPLAY_RESET_MODE);
    SetGraphDebug(0);
    InitGeom();
    SetGeomOffset(DISPLAY_WIDTH / 2, KF_DISPLAY_HEIGHT / 2);
    SetGeomScreen(DISPLAY_PROJECTION_DISTANCE);
    SetBackColor(DISPLAY_BACKGROUND_LEVEL, DISPLAY_BACKGROUND_LEVEL, DISPLAY_BACKGROUND_LEVEL);
    SetDefDrawEnv(&display_buffers[0].draw, 0, 0, DISPLAY_WIDTH, KF_DISPLAY_HEIGHT);
    SetDefDrawEnv(&display_buffers[1].draw, 0, KF_DISPLAY_HEIGHT, DISPLAY_WIDTH, KF_DISPLAY_HEIGHT);
    SetDefDispEnv(&display_buffers[0].disp, 0, KF_DISPLAY_HEIGHT, DISPLAY_WIDTH, KF_DISPLAY_HEIGHT);
    SetDefDispEnv(&display_buffers[1].disp, 0, 0, DISPLAY_WIDTH, KF_DISPLAY_HEIGHT);
    display_buffers[0].draw.dtd = display_buffers[1].draw.dtd = DISPLAY_DITHERING_ENABLED;
    display_buffers[0].draw.isbg = display_buffers[1].draw.isbg = DISPLAY_CLEARS_BACKGROUND;
    setRGB0(&display_buffers[0].draw,
        DISPLAY_BACKGROUND_LEVEL, DISPLAY_BACKGROUND_LEVEL, DISPLAY_BACKGROUND_LEVEL);
    setRGB0(&display_buffers[1].draw,
        DISPLAY_BACKGROUND_LEVEL, DISPLAY_BACKGROUND_LEVEL, DISPLAY_BACKGROUND_LEVEL);
    SetDispMask(DISPLAY_OUTPUT_ENABLED);
    display_buffers[0].primitives = (POLY_FT4 *)display_primitives[0];
    display_buffers[1].primitives = (POLY_FT4 *)display_primitives[1];
}
