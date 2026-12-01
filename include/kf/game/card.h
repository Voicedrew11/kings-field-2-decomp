#ifndef GAME_CARD_H
#define GAME_CARD_H
#include <kf/lib/types.h>
#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>

/* Memory-card BIOS events, as returned by memory_card_wait_event. */
enum {
    CARD_EVENT_IO_END = 0,
    CARD_EVENT_TIMEOUT = 1,
    CARD_EVENT_NEW_DEVICE = 2,
    CARD_EVENT_ERROR = 3
};

/* Results of memory_card_read_slot and memory_card_write_slot. The menu
 * keeps both, and the probe result, in reused s32 locals, so they stay
 * untyped constants. */
enum {
    CARD_READ_OK = 0,
    CARD_READ_IO_FAILURE = 1,
    CARD_READ_CHECKSUM_FAILURE = 2,
    CARD_WRITE_OK = 0,
    CARD_WRITE_IO_FAILURE = 1,
    CARD_WRITE_NO_SPACE = 2
};

/* memory_card_probe_temporary_file: OK, a card event other than I/O end or
 * new device (timeout 1, error 3) passed through, or CREATE_FAILED when the
 * temporary file cannot be created (an unformatted card). */
enum {
    CARD_PROBE_OK = 0,
    CARD_PROBE_CREATE_FAILED = 2
};

enum {
    CARD_BLOCK_BYTES = 0x4000,
    CARD_HEADER_BYTES = 0x400,
    CARD_PAYLOAD_BYTES = CARD_BLOCK_BYTES - CARD_HEADER_BYTES
};

enum {
    CARD_ICON_TYPE_THREE_FRAMES = 0x13,
    CARD_ICON_FRAME_COUNT = 3,
    CARD_ICON_FRAME_BYTES = 0x80,
    CARD_ICON_PALETTE_COLORS = 16,
    CARD_SAVE_SLOT_COUNT = 7,
    CARD_FILE_BLOCKS = 2,
    CARD_DIRECTORY_CAPACITY = 15
};

/* The file header copies this 0x280-byte prefix; the rest of the 0x400-byte
 * block header remains zero in memory_card_buffer. */
typedef struct CardHeader {
    u8 magic[2];
    u8 icon_type;
    u8 block_count;
    char title[0x40];
    u8 reserved_44[0x1c];
    u16 icon_palette[CARD_ICON_PALETTE_COLORS];
    u8 icon_frames[CARD_ICON_FRAME_COUNT][CARD_ICON_FRAME_BYTES];
    u32 payload_checksum;
    u8 reserved_204[0x7c];
} CardHeader;
typedef char card_header_size[sizeof(CardHeader) == 0x280 ? 1 : -1];
typedef char card_header_icon_type_offset[
        offsetof(CardHeader, icon_type) == 2 ? 1 : -1];
typedef char card_header_block_count_offset[
        offsetof(CardHeader, block_count) == 3 ? 1 : -1];
typedef char card_header_title_offset[
        offsetof(CardHeader, title) == 4 ? 1 : -1];
typedef char card_header_palette_offset[
        offsetof(CardHeader, icon_palette) == 0x60 ? 1 : -1];
typedef char card_header_frames_offset[
        offsetof(CardHeader, icon_frames) == 0x80 ? 1 : -1];
typedef char card_header_checksum_offset[
        offsetof(CardHeader, payload_checksum) == 0x200 ? 1 : -1];

/* Initialized card-file title and one icon palette per save slot. */
typedef struct CardAssets {
    char title[0x40];
    u16 icon_palette[CARD_SAVE_SLOT_COUNT][CARD_ICON_PALETTE_COLORS];
} CardAssets;
typedef char card_assets_size[sizeof(CardAssets) == 0x120 ? 1 : -1];
typedef char card_assets_icon_palette_offset[
        offsetof(CardAssets, icon_palette) == 0x40 ? 1 : -1];

/* Set to 1 after nonzero PadRead; cleared by input-release/menu handlers. */
extern b32 input_press_pending;
extern s32 menu_cursor_animation_frame;
/* Memory-card file I/O buffer and the pointer the card code reads through. */
extern char memory_card_file_prefix[16];
extern u8 memory_card_loaded_slot;

struct DIRENTRY;
b32 memory_card_scan_save_entries(struct DIRENTRY *entries, s32 *matching_count);
b32 memory_card_read_slot_summary(const char *filename, s32 *experience, s32 *level,
                                  s32 *slot_id);
s32 memory_card_write_slot(s32 slot);
void input_wait_release(void);
u32 input_read_mark_active(void);
void memory_card_initialize(void);
void memory_card_shutdown_events(void);
void memory_card_start(void);
void memory_card_stop(void);
s32 memory_card_probe_temporary_file(void);
b32 memory_card_format(void);
s32 memory_card_read_slot(s32 slot);
void memory_card_write_title_stats(CardHeader *header, s32 slot_glyph);
u32 memory_card_payload_byte_sum(const u8 *payload);
s32 memory_card_wait_event(void);
void memory_card_clear_events(void);
void card_payload_restore_game_state(const u8 *payload);
void card_payload_capture_game_state(u8 *payload);

#endif
