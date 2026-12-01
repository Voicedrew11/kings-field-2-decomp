#ifndef GAME_CD_H
#define GAME_CD_H
#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <psyq/cd.h>
#include <psyq/sdk.h>

/* GAME.EXE CD layer: whole-sector file reads and the sector-indexed
 * CD\COM\*.T archives. */
enum {
    CD_SECTOR_BYTES = 0x800,
    CD_SECTOR_SHIFT = 11,
    CD_SECTOR_WORDS = CD_SECTOR_BYTES / 4,
    CD_STREAM_CHUNK_SECTORS = 16,
    CD_STREAM_CHUNK_BYTES = CD_STREAM_CHUNK_SECTORS * CD_SECTOR_BYTES,
    CD_IMAGE_RECORD_HEADER_BYTES = 16,
    CD_ARCHIVE_SLOTS = 8,
    /* Seed of the per-entry archive checksum held in each entry's last word. */
    CD_CHECKSUM_SEED = 0x12345678
};

/* cd_report_error codes (the retail reporter is empty). player_update_frame
 * reports PAD_BUTTON while the pad button in pad_secondary_shortcut_mask is held. */
enum {
    CD_ERROR_SEARCH = 0,
    CD_ERROR_READ = 1,
    CD_ERROR_PAD_BUTTON = 3
};

/* Location and byte size of a file, the leading fields of CdlFILE. */
typedef struct CdExtent {
    CdlLOC pos;
    u_long size;
} CdExtent;

/* Open .T archive: sector 0's `count + 1` sector offsets and the file extent. */
typedef struct CdArchive {
    u16 *sector_offsets;
    CdExtent extent;
} CdArchive;

typedef char cd_archive_size[sizeof(CdArchive) == 12 ? 1 : -1];

enum {
    CD_REQUEST_CAPACITY = 16
};

/* Ring entry kind; the service switch dispatches on it and IDLE frees it. */
KF_ENUM_BEGIN(CdRequestKind, u8)
CD_REQUEST_IDLE = 0,
CD_REQUEST_CHECKSUM_READ = 0x10,
CD_REQUEST_SECTOR_CALLBACK = 0x20,
CD_REQUEST_VAB_READ = 0x30,
CD_REQUEST_IMAGE_STREAM = 0x40
    KF_ENUM_END(CdRequestKind)

/* Completion callbacks first acknowledge the seek, then the sector read. */
    KF_ENUM_BEGIN(CdRequestPhase, u8)
    CD_REQUEST_PHASE_SEEK = 0,
CD_REQUEST_PHASE_READ = 1
    KF_ENUM_END(CdRequestPhase)

/* VAB request payload phases, advanced by the CD completion callback. */
    KF_ENUM_BEGIN(CdVabPhase, u8)
    CD_VAB_PHASE_HEAD = 0,
CD_VAB_PHASE_BODY_READ = 1,
CD_VAB_PHASE_BODY_READY = 2
    KF_ENUM_END(CdVabPhase)

/* Image-stream handshake: the sector callback marks a chunk ready and the
 * stream service consumes it. */
    KF_ENUM_BEGIN(CdStreamState, u8)
    CD_STREAM_WAITING = 0,
CD_STREAM_CHUNK_READY = 1
    KF_ENUM_END(CdStreamState)

    enum {
    CD_VAB_BODY_CHUNK_SECTORS = 18,
    CD_VAB_BODY_CHUNK_BYTES = CD_VAB_BODY_CHUNK_SECTORS * CD_SECTOR_BYTES
};

typedef struct CdRequest CdRequest;
typedef void (*CdRequestCallback)(CdRequest *request);
struct AudioVabStreamSlot;

typedef struct CdRequestPayloadVab {
    CdVabPhase phase;
    s16 slot_index;
    struct AudioVabStreamSlot *stream_slot;
} CdRequestPayloadVab;

typedef union CdRequestPayload {
    CdRequestPayloadVab vab;
    RECT image_rect;
} CdRequestPayload;

typedef char cd_request_payload_size[
        sizeof(CdRequestPayload) == 8 ? 1 : -1];
typedef char cd_vab_slot_index_offset[
        offsetof(CdRequestPayloadVab, slot_index) == 2 ? 1 : -1];
typedef char cd_vab_stream_slot_offset[
        offsetof(CdRequestPayloadVab, stream_slot) == 4 ? 1 : -1];

/* One queued asynchronous CD request. */
struct CdRequest {
    CdRequestKind kind;
    CdRequestPhase phase;
    CdlLOC location;
    CdlLOC initial_location;
    u_long *destination;
    s32 sector_count;
    CdRequestCallback on_complete;
    CdRequestPayload payload;
    s16 chunk_sectors;
    s16 remaining_sectors;
    CdStreamState stream_complete;
};

typedef char cd_request_size[sizeof(CdRequest) == 40 ? 1 : -1];
typedef char cd_request_destination_offset[
        offsetof(CdRequest, destination) == 0x0c ? 1 : -1];
typedef char cd_request_stream_complete_offset[
        offsetof(CdRequest, stream_complete) == 0x24 ? 1 : -1];

void cd_stream_limit_chunk(CdRequest *request);

/* CD layer state: event handles, VSync counters and the request ring. */
typedef struct CdState {
    long vsync_event;
    u32 vsync_count;
    u32 frame_count;
    long error_event;
    long complete_event;
    u8 unused_14[4];
    long data_ready_event;
    CdRequest requests[CD_REQUEST_CAPACITY];
    CdRequest *tail;
    CdRequest *current;
} CdState;

typedef char cd_state_size[sizeof(CdState) == 0x2a4 ? 1 : -1];

/* One exported COMMON object in retail: the archives follow the state at
 * +0x2a4 with no 8-byte COMMON rounding between them, and the next global
 * starts after the whole block rounded to 8. The stream buffer's extent is
 * provisional: the first map payload copies 0xfa00 bytes from it. */
typedef struct CdMemory {
    CdState state;
    CdArchive archives[CD_ARCHIVE_SLOTS];
    u8 stream_work_buffer[0x11000];
} CdMemory;

typedef char cd_memory_size[sizeof(CdMemory) == 0x11304 ? 1 : -1];
typedef char cd_memory_archives_offset[
        offsetof(CdMemory, archives) == 0x2a4 ? 1 : -1];
typedef char cd_memory_stream_offset[
        offsetof(CdMemory, stream_work_buffer) == 0x304 ? 1 : -1];

extern char cd_path_prefix[5];
extern char cd_version_suffix[3];
extern CdMemory cdrom_ctl;
extern u8 startup_in_progress;

s32 cd_bcd_to_int(u8 bcd);
u32 cd_int_to_bcd(u8 value);
u32 cd_location_to_sector(CdlLOC *location);
void cd_sector_to_location(CdlLOC *location, u32 sector);
void cd_location_add(CdlLOC *base, u32 sector_offset, CdlLOC *result);
void cd_vsync_handler(void);
void cd_wait_two_vsyncs(void);
void cd_request_advance(CdRequest *request);
void cd_complete_handler(void);
void cd_data_ready_handler(void);
void cd_error_handler(void);
void cd_request_wait_idle(void);
void cd_request_wait_done(CdRequest *request);

CdRequest *cd_request_enqueue(KF_ENUM_PARAM(CdRequestKind, s32) kind, CdlLOC *location, u32 byte_size,
                              u_long *destination, CdRequestCallback on_complete);
void cd_request_yield(void);
void cd_request_service_vab(void);
void cd_request_service_stream(void);
b32 cd_sectors_corrupt(u32 *data, s32 sector_count);
u32 cd_archive_entry_extent(u16 slot, u16 entry, CdlLOC *location);
void cd_archive_queue_read(u16 slot, u16 entry, u_long *destination,
                           CdRequestCallback on_complete);
void cd_archive_queue_sector_callback_read(u16 slot, u16 entry, u_long *destination,
                                           CdRequestCallback on_complete);
void cd_archive_queue_stream_read(u16 slot, u16 entry, u_long *destination,
                                  CdRequestCallback on_complete);
u32 cd_archive_entry_size(u16 slot, u16 entry);
void cd_report_error(s32 code);
void cd_read_sectors(CdlLOC *location, u_long *destination, s32 sector_count);
u8 *cd_extent_load(CdExtent *extent);
void cd_extent_read_into(u_long *destination, CdExtent *extent, u32 size);
void cd_archive_read(u16 slot, u16 entry, u_long *destination);
u8 *cd_file_load(const char *name);
s32 cd_file_load_into(u_long *destination, const char *name, u32 size);
void cd_archive_open(u16 slot, const char *name);
void cd_archive_read_chunked(u16 slot, u16 entry, u8 *destination,
                             CdRequestCallback on_complete);
void cd_stream_mark_complete(CdRequest *request);
void cd_map_stream_read(s32 slot, s32 entry);
void cd_initialize(void);
void cd_close_events(void);

#endif
