#include <kf/lib/memory_layout.h>
#include <kf/lib/null.h>
#include <kf/game/cd.h>
#include <kf/game/memory.h>
#include <kf/game/menu.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <psyq/pad.h>
#include <psyq/sdk.h>

/* Services the VAB and stream requests at the head of the CD queue, then waits for the GPU and the next VSync. */
void cd_request_yield(void)
{
    cd_request_service_vab();
    cd_request_service_stream();
    DrawSync(0);
    VSync(0);
}

void cd_vsync_handler(void)
{
    cdrom_ctl.state.vsync_count++;
    cdrom_ctl.state.frame_count++;
}

void cd_wait_two_vsyncs(void)
{
    for (;;) {
        EnterCriticalSection();
        if (cdrom_ctl.state.vsync_count < 2) {
            ExitCriticalSection();
            VSync(0);
        } else {
            cdrom_ctl.state.vsync_count = 0;
            ExitCriticalSection();
            break;
        }
    }
}

void cd_request_advance(CdRequest *request)
{
    CdRequest *next = request;

    next->kind = CD_REQUEST_IDLE;
    next->phase = CD_REQUEST_PHASE_SEEK;
    next++;
    if (next == cdrom_ctl.state.requests + CD_REQUEST_CAPACITY) {
        next -= CD_REQUEST_CAPACITY;
    }
    cdrom_ctl.state.current = next;
    if (next->kind != CD_REQUEST_IDLE) {
        CdSeekP(&next->location);
    } else {
        CdPause();
    }
}

void cd_complete_handler(void)
{
    CdRequest *request = cdrom_ctl.state.current;

    switch (request->kind) {
    case CD_REQUEST_IDLE:
        break;
    case CD_REQUEST_CHECKSUM_READ:
    case CD_REQUEST_VAB_READ:
    case CD_REQUEST_IMAGE_STREAM:
        switch (request->phase) {
        case CD_REQUEST_PHASE_SEEK:
            CdRead(request->sector_count, request->destination, CdlModeSpeed);
            request->phase = CD_REQUEST_PHASE_READ;
            break;
        case CD_REQUEST_PHASE_READ:
            if (request->kind == CD_REQUEST_CHECKSUM_READ) {
                if (cd_sectors_corrupt((u32 *)request->destination,
                        request->sector_count)) {
                    request->phase = CD_REQUEST_PHASE_SEEK;
                    CdSeekP(&request->initial_location);
                    break;
                }
                if (request->on_complete != NULL) {
                    ((void (*)(u_long *)) request->on_complete)(request->destination);
                }
                cd_request_advance(request);
            } else if (request->on_complete != NULL) {
                request->on_complete(request);
            }
            break;
        }
        break;
    case CD_REQUEST_SECTOR_CALLBACK:
        if (request->phase == CD_REQUEST_PHASE_SEEK) {
            CdRead2(CdlModeSpeed);
            request->phase = CD_REQUEST_PHASE_READ;
        }
        break;
    }
}

void cd_data_ready_handler(void)
{
    CdRequest *request = cdrom_ctl.state.current;

    if (request->kind != CD_REQUEST_IDLE &&
        request->kind == CD_REQUEST_SECTOR_CALLBACK) {
        CdGetSector((void *)request->destination, CD_SECTOR_WORDS);
        request->sector_count--;
        if (request->on_complete != NULL) {
            request->on_complete(request);
        }
        if (request->sector_count == 0) {
            cd_request_advance(request);
        }
    }
}

void cd_error_handler(void)
{
}
