#include <kf/lib/memory_layout.h>
#include <kf/lib/null.h>
#include <kf/game/cd.h>
#include <kf/game/memory.h>
#include <kf/game/menu.h>
#include <psyq/kernel.h>
#include <psyq/libc.h>
#include <psyq/pad.h>
#include <psyq/sdk.h>

enum {
    CD_READ_ATTEMPTS = 3,
    CD_READ_SYNC_POLL = 1
};

u32 cd_archive_entry_extent(u16 slot, u16 archive_entry, CdlLOC *location)
{
    CdArchive *archive = &cdrom_ctl.archives[slot];
    u32 start = archive->sector_offsets[archive_entry];

    if (location != NULL) {
        cd_location_add(&archive->extent.pos, start, location);
    }
    return (archive->sector_offsets[archive_entry + 1] - start) << CD_SECTOR_SHIFT;
}

void cd_archive_queue_read(u16 slot, u16 archive_entry, u_long *destination,
                           CdRequestCallback on_complete)
{
    CdlLOC location;
    u32 size = cd_archive_entry_extent(slot, archive_entry, &location);

    cd_request_enqueue(CD_REQUEST_CHECKSUM_READ, &location, size, destination, on_complete);
}

void cd_archive_queue_sector_callback_read(u16 slot, u16 archive_entry, u_long *destination,
                                           CdRequestCallback on_complete)
{
    CdlLOC location;
    u32 size = cd_archive_entry_extent(slot, archive_entry, &location);

    cd_request_enqueue(CD_REQUEST_SECTOR_CALLBACK, &location, size, destination, on_complete);
}

void cd_archive_queue_stream_read(u16 slot, u16 archive_entry, u_long *destination,
                                  CdRequestCallback on_complete)
{
    CdlLOC location;
    u32 size = cd_archive_entry_extent(slot, archive_entry, &location);

    cd_request_enqueue(CD_REQUEST_VAB_READ, &location, size, destination, on_complete);
}

void cd_archive_read_chunked(u16 slot, u16 archive_entry, u8 *destination,
                             CdRequestCallback on_complete)
{
    CdRequest *request = cdrom_ctl.state.tail;
    CdlLOC location;
    u32 size;

    cd_request_wait_done(request);
    request->payload.image_rect.h = 0;
    request->stream_complete = CD_STREAM_WAITING;
    size = cd_archive_entry_extent(slot, archive_entry, &location);
    request->remaining_sectors = size >> CD_SECTOR_SHIFT;
    request->chunk_sectors = request->remaining_sectors;
    if (request->remaining_sectors <= CD_STREAM_CHUNK_SECTORS) {
        request->remaining_sectors = 0;
        cd_request_enqueue(CD_REQUEST_IMAGE_STREAM, &location, size,
                           (u_long *)destination, on_complete);
    } else {
        request->remaining_sectors -= CD_STREAM_CHUNK_SECTORS;
        cd_request_enqueue(CD_REQUEST_IMAGE_STREAM, &location, CD_STREAM_CHUNK_BYTES,
                           (u_long *)destination, on_complete);
    }
}

u32 cd_archive_entry_size(u16 slot, u16 archive_entry)
{
    u16 *offsets = cdrom_ctl.archives[slot].sector_offsets;
    u32 start = offsets[archive_entry];
    u32 end = offsets[archive_entry + 1];

    return (end - start) << CD_SECTOR_SHIFT;
}

/* Error hook left empty in retail. */
void cd_report_error(s32 code)
{
}

/* Reads SECTOR_COUNT sectors synchronously, with the request queue idle and
 * its CD events disabled. */
void cd_read_sectors(CdlLOC *location, u_long *destination, s32 sector_count)
{
    s32 attempt = 0;
    b32 failed = TRUE;
    s32 poll_result;

    cd_request_wait_idle();
    DisableEvent(cdrom_ctl.state.error_event);
    DisableEvent(cdrom_ctl.state.complete_event);
    DisableEvent(cdrom_ctl.state.data_ready_event);
    CdPause();
    for (; attempt < CD_READ_ATTEMPTS; attempt++) {
        CdControl(CdlSetloc, (u_char *)location, NULL);
        CdRead(sector_count, destination, CdlModeSpeed);
        while ((poll_result = CdReadSync(CD_READ_SYNC_POLL, NULL)) > 0) {
            if (startup_in_progress) {
                cd_wait_animate_loading_tiles();
            }
        }
        CdPause();
        if (poll_result == 0) {
            failed = FALSE;
            break;
        }
    }
    EnableEvent(cdrom_ctl.state.error_event);
    EnableEvent(cdrom_ctl.state.complete_event);
    EnableEvent(cdrom_ctl.state.data_ready_event);
    if (failed == TRUE) {
        cd_report_error(CD_ERROR_READ);
    }
}

u8 *cd_extent_load(CdExtent *extent)
{
    s32 size = (extent->size + CD_SECTOR_BYTES - 1) & -CD_SECTOR_BYTES;
    u8 *payload = memory_allocate(size);

    cd_read_sectors(&extent->pos, (u_long *)payload, size >> CD_SECTOR_SHIFT);
    return payload;
}

/* Reads SIZE bytes of the extent, or all of it when SIZE is zero. */
void cd_extent_read_into(u_long *destination, CdExtent *extent, u32 size)
{
    if (size == 0) {
        size = extent->size;
    }
    cd_read_sectors(&extent->pos, destination,
                    (size + CD_SECTOR_BYTES - 1) >> CD_SECTOR_SHIFT);
}

/* Reads archive entry ENTRY until its checksum holds. */
void cd_archive_read(u16 slot, u16 archive_entry, u_long *destination)
{
    CdArchive *archive = &cdrom_ctl.archives[slot];
    u16 *offsets = archive->sector_offsets;
    s32 sector_count = offsets[archive_entry + 1] - offsets[archive_entry];
    CdlLOC location;

    cd_location_add(&archive->extent.pos, offsets[archive_entry], &location);
    do {
        cd_read_sectors(&location, destination, sector_count);
    } while (cd_sectors_corrupt((u32 *)destination, sector_count));
}
