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
    CD_READ_SYNC_POLL = 1,
    CD_PATH_BYTES = 64
};

#define CD_EVENT_CLASS_CDROM 0xf0000003
#define CD_EVENT_CLASS_VSYNC_COUNTER 0xf2000003
enum {
    CD_EVENT_SPEC_INTERRUPT = 0x0002,
    CD_EVENT_SPEC_COMPLETE = 0x0020,
    CD_EVENT_SPEC_DATA_READY = 0x0040,
    CD_EVENT_SPEC_ERROR = 0x8000,
    CD_EVENT_MODE_INTERRUPT = 0x1000
};

char cd_path_prefix[5] = "\\CD\\";
char cd_version_suffix[3] = ";1";

u8 startup_in_progress;

u8 g_resource_space[GAME_RESOURCE_ARENA_CAPACITY];

CdMemory cdrom_ctl;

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

enum {
    CD_SECTORS_PER_SECOND = 75,
    CD_SECTORS_PER_MINUTE = 60 * CD_SECTORS_PER_SECOND
};

enum {
    CD_BCD_LOW_DIGIT_MASK = 0xf
};

s32 cd_bcd_to_int(u8 bcd)
{
    return (bcd >> 4) * 10 + (bcd & CD_BCD_LOW_DIGIT_MASK);
}

u32 cd_int_to_bcd(u8 value)
{
    return itob(value);
}

/* Absolute sector of a BCD location, without CdPosToInt's 150-sector lead-in. */
u32 cd_location_to_sector(CdlLOC *location)
{
    return cd_bcd_to_int(location->minute) * CD_SECTORS_PER_MINUTE
           + cd_bcd_to_int(location->second) * CD_SECTORS_PER_SECOND
           + cd_bcd_to_int(location->sector);
}

void cd_sector_to_location(CdlLOC *location, u32 sector)
{
    u32 rest;

    location->minute = cd_int_to_bcd(sector / CD_SECTORS_PER_MINUTE);
    rest = sector % CD_SECTORS_PER_MINUTE;
    location->second = cd_int_to_bcd(rest / CD_SECTORS_PER_SECOND);
    location->sector = cd_int_to_bcd(rest % CD_SECTORS_PER_SECOND);
    location->track = 0;
}

void cd_location_add(CdlLOC *base, u32 sector_offset, CdlLOC *location)
{
    cd_sector_to_location(location, cd_location_to_sector(base) + sector_offset);
}

void cd_request_wait_idle(void)
{
    for (;;) {
        EnterCriticalSection();
        if (cdrom_ctl.state.current == cdrom_ctl.state.tail && cdrom_ctl.state.current->kind == CD_REQUEST_IDLE) {
            break;
        }
        ExitCriticalSection();
        cd_request_yield();
        if (startup_in_progress) {
            cd_wait_animate_loading_tiles();
            cd_wait_animate_loading_tiles();
            cd_wait_animate_loading_tiles();
            cd_wait_animate_loading_tiles();
        }
    }
    ExitCriticalSection();
}

void cd_request_wait_done(CdRequest *request)
{
    for (;;) {
        EnterCriticalSection();
        if (request->kind == CD_REQUEST_IDLE) {
            break;
        }
        ExitCriticalSection();
        cd_request_yield();
    }
    ExitCriticalSection();
}

/* Nonzero unless the last word of DATA equals CD_CHECKSUM_SEED plus the sum of every preceding word. */
b32 cd_sectors_corrupt(u32 *words, s32 sector_count)
{
    u32 sum = CD_CHECKSUM_SEED;
    s32 last = sector_count * CD_SECTOR_WORDS - 1;
    u32 *word_cursor = words;
    s32 remaining;

    for (remaining = last - 1; remaining != -1; remaining--) {
        sum += *word_cursor++;
    }
    return sum != words[last];
}

CdRequest *cd_request_enqueue(KF_ENUM_PARAM(CdRequestKind, s32) kind, CdlLOC *location, u32 byte_size,
                              u_long *destination, CdRequestCallback on_complete)
{
    CdRequest *request = cdrom_ctl.state.tail;

    cd_request_wait_done(request);
    EnterCriticalSection();
    request->kind = kind;
    request->phase = CD_REQUEST_PHASE_SEEK;
    request->location = *location;
    request->initial_location = request->location;
    request->destination = destination;
    request->sector_count = (byte_size + CD_SECTOR_BYTES - 1) >> CD_SECTOR_SHIFT;
    request->on_complete = on_complete;
    cdrom_ctl.state.tail = cdrom_ctl.state.tail + 1;
    if (cdrom_ctl.state.tail == cdrom_ctl.state.requests + CD_REQUEST_CAPACITY) {
        cdrom_ctl.state.tail = cdrom_ctl.state.requests;
    }
    if (cdrom_ctl.state.current == request) {
        ExitCriticalSection();
        CdSeekP(location);
    } else {
        ExitCriticalSection();
    }
    return request;
}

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

/* Loads \CD\<name>;1 into a fresh allocation. */
u8 *cd_file_load(const char *name)
{
    char path[CD_PATH_BYTES];
    CdlFILE file;
    u32 size;
    u8 *payload;

    memcpy((void *)path, (const void *)cd_path_prefix, sizeof cd_path_prefix);
    strcat(path, name);
    strcat(path, cd_version_suffix);
    cd_request_wait_idle();
    if (CdSearchFile(&file, path) == NULL) {
        cd_report_error(CD_ERROR_SEARCH);
    }
    size = (file.size + CD_SECTOR_BYTES - 1) & -CD_SECTOR_BYTES;
    payload = memory_allocate(size);
    cd_read_sectors(&file.pos, (u_long *)payload, size >> CD_SECTOR_SHIFT);
    return payload;
}

/* Loads SIZE bytes of \CD\<name>;1, or all of it when SIZE is zero. */
s32 cd_file_load_into(u_long *destination, const char *name, u32 size)
{
    char path[CD_PATH_BYTES];
    CdlFILE file;
    /* Unused: the OPEN/END cd_file_load_into seeks back to this location
     * itself; this copy reads through cd_read_sectors but keeps the local,
     * and retail keeps its frame slot. */
    CdlLOC start;

    memcpy((void *)path, (const void *)cd_path_prefix, sizeof cd_path_prefix);
    strcat(path, name);
    strcat(path, cd_version_suffix);
    cd_request_wait_idle();
    if (CdSearchFile(&file, path) == NULL) {
        cd_report_error(CD_ERROR_SEARCH);
    }
    if (size == 0) {
        size = file.size;
    }
    cd_read_sectors(&file.pos, destination,
                    (size + CD_SECTOR_BYTES - 1) >> CD_SECTOR_SHIFT);
    return 0;
}

/* Opens \CD\<name>;1 as archive SLOT: keeps its extent and copies the
 * sector-offset table out of sector 0. */
enum {
    /* Bytes the sector-offset table buffer reserves beyond one sector. */
    CD_ARCHIVE_TABLE_EXTRA_BYTES = 0x40
};

void cd_archive_open(u16 slot, const char *name)
{
    u16 table[(CD_SECTOR_BYTES + CD_ARCHIVE_TABLE_EXTRA_BYTES) / 2];
    CdlFILE file;
    char path[CD_PATH_BYTES];
    CdArchive *archive = &cdrom_ctl.archives[slot];

    memcpy((void *)path, (const void *)cd_path_prefix, sizeof cd_path_prefix);
    strcat(path, name);
    strcat(path, cd_version_suffix);
    if (CdSearchFile(&file, path) == NULL) {
        printf("CdSearchFile error  FileName=%s\n", path);
    }
    archive->extent.pos = file.pos;
    archive->extent.size = file.size;
    cd_extent_read_into((u_long *)table, &archive->extent, CD_SECTOR_BYTES);
    archive->sector_offsets = (u16 *)memory_allocate((table[0] + 1) * 2);
    resource_copy_halfwords(archive->sector_offsets, &table[1], table[0] + 1);
}

void cd_initialize(void)
{
    CdRequest *request;
    s32 index;

    EnterCriticalSection();
    cdrom_ctl.state.vsync_count = 0;
    cdrom_ctl.state.vsync_event = OpenEvent(CD_EVENT_CLASS_VSYNC_COUNTER, CD_EVENT_SPEC_INTERRUPT,
        CD_EVENT_MODE_INTERRUPT, cd_vsync_handler);
    EnableEvent(cdrom_ctl.state.vsync_event);
    cdrom_ctl.state.frame_count = 0;
    request = cdrom_ctl.state.requests;
    for (index = 0; index < CD_REQUEST_CAPACITY; index++) {
        request->kind = CD_REQUEST_IDLE;
        request->phase = CD_REQUEST_PHASE_SEEK;
        request++;
    }
    cdrom_ctl.state.tail = cdrom_ctl.state.current = cdrom_ctl.state.requests;
    cdrom_ctl.state.error_event = OpenEvent(CD_EVENT_CLASS_CDROM, CD_EVENT_SPEC_ERROR,
        CD_EVENT_MODE_INTERRUPT, cd_error_handler);
    cdrom_ctl.state.complete_event = OpenEvent(CD_EVENT_CLASS_CDROM, CD_EVENT_SPEC_COMPLETE,
        CD_EVENT_MODE_INTERRUPT, cd_complete_handler);
    cdrom_ctl.state.data_ready_event = OpenEvent(CD_EVENT_CLASS_CDROM, CD_EVENT_SPEC_DATA_READY,
        CD_EVENT_MODE_INTERRUPT, cd_data_ready_handler);
    EnableEvent(cdrom_ctl.state.error_event);
    EnableEvent(cdrom_ctl.state.complete_event);
    EnableEvent(cdrom_ctl.state.data_ready_event);
    ExitCriticalSection();
}

void cd_close_events(void)
{
    EnterCriticalSection();
    CloseEvent(cdrom_ctl.state.vsync_event);
    CloseEvent(cdrom_ctl.state.error_event);
    CloseEvent(cdrom_ctl.state.complete_event);
    CloseEvent(cdrom_ctl.state.data_ready_event);
    ExitCriticalSection();
}
