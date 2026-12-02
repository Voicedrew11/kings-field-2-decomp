#include <kf/end/ending.h>
#include <kf/lib/audio.h>
#include <kf/lib/display.h>
#include <kf/lib/overlay.h>
#include <psyq/cd.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <psyq/pad.h>

#define ENDING_HEAP_BASE ((u_long *)0x80100000)
#define ENDING_HEAP_BYTES 0xf8000

u8 *overlay_next_request = OVERLAY_MAILBOX;

extern "C" void main(void)
{

    RECT rect;

    ResetCallback();
    InitHeap((void *)ENDING_HEAP_BASE, ENDING_HEAP_BYTES);
    CdInit();
    PadInit(0);
    ExitCriticalSection();
    audio_initialize();
    display_initialize();
    display_current = &display_buffers[0];
    PutDrawEnv(&display_current->draw);
    PutDispEnv(&display_current->disp);
    display_current = &display_buffers[1];
    PutDrawEnv(&display_current->draw);
    PutDispEnv(&display_current->disp);
    ending_play_movie(0);
    ending_play_movie(1);
    for (;;) {
    }
}
