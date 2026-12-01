#include <kf/lib/memory_layout.h>
#include <kf/lib/null.h>
#include <kf/game/cd.h>
#include <kf/game/memory.h>
#include <kf/game/menu.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <psyq/pad.h>
#include <psyq/sdk.h>

void cd_stream_mark_complete(CdRequest *request)
{
    request->stream_complete = CD_STREAM_CHUNK_READY;
}

void cd_map_stream_read(s32 slot, s32 archive_entry)
{
    cd_archive_read_chunked(slot, archive_entry, cdrom_ctl.stream_work_buffer,
        cd_stream_mark_complete);
}

void cd_stream_limit_chunk(CdRequest *request)
{
    if (request->remaining_sectors > CD_STREAM_CHUNK_SECTORS) {
        request->sector_count = CD_STREAM_CHUNK_SECTORS;
        request->remaining_sectors -= CD_STREAM_CHUNK_SECTORS;
    } else {
        request->sector_count = request->remaining_sectors;
        request->remaining_sectors = 0;
    }
}

enum {
    /* Image record whose first halfword is this value ends the image. */
    CD_IMAGE_RECORD_END_MARKER = 0xffff
};

void cd_request_service_stream(void)
{
    CdRequest *request;
    u16 *source;
    s32 consumed;

    EnterCriticalSection();
    request = cdrom_ctl.state.current;
    if (request->kind != CD_REQUEST_IMAGE_STREAM
       || request->stream_complete != CD_STREAM_CHUNK_READY) {
        goto leave_critical;
    }
    consumed = 0;
    source = (u16 *)request->destination;
    request->stream_complete = CD_STREAM_WAITING;
    ExitCriticalSection();

    for (;;) {
        s32 available = CD_STREAM_CHUNK_BYTES - consumed;
        s16 height = request->payload.image_rect.h;

        if (height != 0) {
            s32 width = request->payload.image_rect.w;
            s32 bytes = (height * width) << 1;

            if (available < bytes) {
                s32 rows = (available / width) >> 1;
                if ((s16)rows != 0) {
                    request->payload.image_rect.h = rows;
                    LoadImage(&request->payload.image_rect, (u_long *)source);
                    request->payload.image_rect.h = height - rows;
                    request->payload.image_rect.y = rows + request->payload.image_rect.y;
                }
                break;
            }
            request->payload.image_rect.h = height;
            LoadImage(&request->payload.image_rect, (u_long *)source);
            request->payload.image_rect.h = 0;
            consumed += bytes;
            source = (u16 *)((u8 *)source + bytes);
            continue;
        }

        if ((u32)available < CD_IMAGE_RECORD_HEADER_BYTES) {
            break;
        }
        if (source[0] != source[4] || source[1] != source[5] ||
            source[2] != source[6] || source[3] != source[7] ||
            source[2] == 0 || source[3] == 0) {
            request->payload.image_rect.h = 0;
            request->stream_complete = CD_STREAM_WAITING;
            request->remaining_sectors = request->chunk_sectors;
            request->location = request->initial_location;
            cd_stream_limit_chunk(request);
            request->phase = CD_REQUEST_PHASE_SEEK;
            CdSeekP(&request->location);
            return;
        }

        consumed += CD_IMAGE_RECORD_HEADER_BYTES;
        if (source[0] == CD_IMAGE_RECORD_END_MARKER) {
            DrawSync(0);
            request->sector_count = 0;
            cd_request_advance(request);
            return;
        }
        setRECT(&request->payload.image_rect, source[0], source[1],
                source[2], source[3]);
        source += 8;
    }

    cd_location_add(&request->location, request->sector_count,
        &request->location);
    cd_stream_limit_chunk(request);
    request->phase = CD_REQUEST_PHASE_SEEK;
    DrawSync(0);

    CdSeekP(&request->location);
    return;

leave_critical:
    ExitCriticalSection();
}
