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
