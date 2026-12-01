#ifndef GAME_MENU_H
#define GAME_MENU_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/lib/enum.h>
#include <kf/game/item.h>
#include <kf/game/player.h>
#include <psyq/sdk.h>

struct DIRENTRY;

enum {
    MENU_GLYPHS_PER_ROW = 24,
    MENU_WINDOW_ROW_CAPACITY = 10,
    MENU_WINDOW_COUNT = 8,
    MENU_LIST_TITLE_COPY_GLYPHS = 24,
    MENU_SPRITE_COUNT = 20
};

/* Records of menu_window_layouts. Titles reuse the root row that opens the
 * window: SYSTEM (system) lists load / quit game / return and then the
 * load, save and quit titles of its sub-screens; OPTIONS holds seven
 * settings; SHOP (buy/sell) lists buy / sell / return. The card browser's
 * two-row prompt has no title; the last record is zero-filled. */
KF_ENUM_BEGIN(MenuWindowKind, s32)
MENU_WINDOW_ROOT = 0,
MENU_WINDOW_SYSTEM = 1,
MENU_WINDOW_OPTIONS = 2,
MENU_WINDOW_SHOP = 3,
MENU_WINDOW_STOCK = 4,
MENU_WINDOW_TRADE = 5,
MENU_WINDOW_CARD_BROWSER = 6
    KF_ENUM_END(MenuWindowKind)

    enum {
    MENU_SPRITE_NUMBER_ATLAS = 0,
    MENU_SPRITE_GLYPH_ATLAS = 1,
    MENU_SPRITE_SELECTION_CURSOR = 2,
    MENU_SPRITE_OPTION_BACKGROUND = 3,
    MENU_SPRITE_OPTION_HIGHLIGHT = 4,
    MENU_SPRITE_PANEL_BACKGROUND = 5,
    MENU_SPRITE_CONFIRMED_ROW = 6,
    MENU_SPRITE_LIST_TOP = 7,
    MENU_SPRITE_LIST_ROW = 8,
    MENU_SPRITE_LIST_BOTTOM = 9,
    MENU_SPRITE_LIST_SELECTED_ROW = 10,
    MENU_SPRITE_PANEL_TOP_LEFT = 11
};

/* menu_render_list layout, one per list screen (the controller that passes
 * it): which detail, price, count and number columns follow each row. */
KF_ENUM_BEGIN(MenuListMode, s32)
MENU_LIST_USE_ITEM = 1,
MENU_LIST_USE_MAGIC = 2,
MENU_LIST_EQUIPMENT = 3,
MENU_LIST_MAGIC_SHORTCUT = 4,
MENU_LIST_EQUIPMENT_CATEGORY = 5,
MENU_LIST_DROP_ITEM = 7,
MENU_LIST_CARD_LOAD = 8,
MENU_LIST_CARD_SAVE = 9,
MENU_LIST_SHOP_BUY = 10,
MENU_LIST_SHOP_SELL = 11,
MENU_LIST_INVENTORY = 12,
MENU_LIST_STOCK_BUY = 13,
MENU_LIST_STOCK_OWNED = 14,
MENU_LIST_TRADE = 15,
MENU_LIST_ITEM_MAGIC = 16
    KF_ENUM_END(MenuListMode)

/* Accept label of menu_preview_choice's two-option footer, then load and save, then the
 * inventory, trade and copy prompts named by their callers. The US
 * menu_preview_choice never reads the kind and always draws YES and NO. */
    KF_ENUM_BEGIN(MenuConfirmKind, s32)
    MENU_CONFIRM_USE = 0,
MENU_CONFIRM_DROP = 1,
MENU_CONFIRM_YES_NO = 2,
MENU_CONFIRM_BUY = 3,
MENU_CONFIRM_SELL = 4,
MENU_CONFIRM_EQUIP = 5,
MENU_CONFIRM_LOAD = 6,
MENU_CONFIRM_SAVE = 7,
MENU_CONFIRM_INVENTORY = 8,
MENU_CONFIRM_TRADE = 9,
MENU_CONFIRM_COPY = 10
    KF_ENUM_END(MenuConfirmKind)

/* menu_format_number pads with the blank glyph or with zero digits. */
    KF_ENUM_BEGIN(FormatPaddingMode, s32)
    FORMAT_PAD_SPACES = 0,
FORMAT_PAD_ZEROES = 1
    KF_ENUM_END(FormatPaddingMode)

/* Number-font glyphs menu_format_number adds around the digits; members name the glyph codes until the number atlas is decoded. */
    KF_ENUM_BEGIN(MenuFormatStyle, s32)
    MENU_FORMAT_STYLE_PLAIN = 0,
MENU_FORMAT_STYLE_SINGLE_PREFIX = 1,
MENU_FORMAT_STYLE_TRAILING_13 = 2,
MENU_FORMAT_STYLE_PAIR_15_16 = 3,
MENU_FORMAT_STYLE_TRIPLE_12_18_16 = 4,
MENU_FORMAT_STYLE_PAIR_14_17 = 5,
MENU_FORMAT_STYLE_TRAILING_11 = 6
    KF_ENUM_END(MenuFormatStyle)

/* Menu sound cues; each nonzero cue is also the sound ID it keys on. */
    enum {
    MENU_SOUND_NONE = 0,
    MENU_SOUND_ITEM_USED = 13,
    MENU_SOUND_CURSOR = 16,
    MENU_SOUND_CONFIRM = 17,
    MENU_SOUND_CANCEL = 18
};

enum {
    MENU_CHOICE_ACCEPT = 0,
    MENU_CHOICE_DECLINE = 1
};

/* SYSTEM window rows: its three choices, then the titles of the save, load and quit screens. */
enum {
    MENU_SYSTEM_LOAD_ROW = 0,
    MENU_SYSTEM_QUIT_ROW = 1,
    MENU_SYSTEM_RETURN_ROW = 2,
    MENU_SYSTEM_ROW_COUNT = MENU_SYSTEM_RETURN_ROW + 1,
    MENU_SYSTEM_SAVE_TITLE = 3,
    MENU_SYSTEM_LOAD_TITLE = 4,
    MENU_SYSTEM_QUIT_TITLE = 5,
    MENU_SYSTEM_TITLED_ROWS = 6,
    MENU_SYSTEM_UNTITLED = 9
};

/* SHOP (buy/sell) and STOCK (locksmith: buy/copy) window rows. */
enum {
    MENU_SHOP_BUY_ROW = 0,
    MENU_SHOP_SELL_ROW = 1,
    MENU_SHOP_RETURN_ROW = 2,
    MENU_SHOP_ROW_COUNT = MENU_SHOP_RETURN_ROW + 1,
    MENU_STOCK_BUY_ROW = 0,
    MENU_STOCK_COPY_ROW = 1,
    MENU_STOCK_RETURN_ROW = 2,
    MENU_STOCK_ROW_COUNT = MENU_STOCK_RETURN_ROW + 1
};

/* menu_draw_status_counters: the gold counter with the second row, gold alone, or object 96's counter (trade) with the second row. */
enum {
    MENU_COUNTERS_GOLD = 1,
    MENU_COUNTERS_GOLD_ONLY = 2,
    MENU_COUNTERS_TRADE_CURRENCY = 3
};

/* menu_confirm_card_format kind: the save path asks with explanatory rows. */
enum {
    MENU_CARD_FORMAT_WITH_NOTICE = 1
};

/* Startup card-browser prompt: start a new game or load a save. */
enum {
    MENU_CARD_BROWSER_START_ROW = 0,
    MENU_CARD_BROWSER_LOAD_ROW = 1,
    MENU_CARD_BROWSER_ROW_COUNT = MENU_CARD_BROWSER_LOAD_ROW + 1
};

/* menu_render_list skips a number or byte column holding these values. */
enum {
    MENU_LIST_NO_NUMBER = -1,
    MENU_LIST_NO_BYTE = 0xff
};

/* menu_frame_begin advances the cursor animation forward, then backward,
 * and holds it on frame zero; cursor moves restart it. */
KF_ENUM_BEGIN(MenuCursorAnimation, s32)
MENU_CURSOR_ANIMATION_HOLD = -1,
MENU_CURSOR_ANIMATION_FORWARD = 0,
MENU_CURSOR_ANIMATION_BACKWARD = 1
    KF_ENUM_END(MenuCursorAnimation)

/* Root window rows. Each row titles the list or window it opens. */
    enum {
    MENU_ROOT_USE_ITEM = 0,
    MENU_ROOT_USE_MAGIC = 1,
    MENU_ROOT_EQUIPMENT = 2,
    MENU_ROOT_COMBAT_ATTRIBUTES = 3,
    MENU_ROOT_DROP_ITEM = 4,
    MENU_ROOT_SYSTEM = 5,
    MENU_ROOT_OPTIONS = 6,
    MENU_ROOT_ENTRY_COUNT = 7,
    MENU_ROOT_CANCEL_ROW = MENU_ROOT_ENTRY_COUNT,
    MENU_ROOT_WINDOW_ROWS = MENU_ROOT_ENTRY_COUNT + 1
};

/* Signed menu controls and the root controller's encoded magic action. */
enum {
    MENU_RESULT_PENDING = -99,
    MENU_RESULT_GAME_LOADED = -3,
    /* Quit game accepted: the card choice fades the music out forever. */
    MENU_RESULT_QUIT_GAME = -2,
    MENU_RESULT_CANCELLED = -1,
    MENU_RESULT_ACCEPTED = 0,
    MENU_SELECTION_NONE = -1,
    MENU_MAGIC_ACTION_TAG = 0x1000,
    MENU_MAGIC_ACTION_ID_MASK = 0x0fff
};

enum {
    MENU_TRANSLUCENT_SPRITE_OFFSET = 6,
    MENU_WIDGET_OT_DEPTH = 20,
    MENU_CONTENT_OT_DEPTH = 10
};

enum {
    MENU_TEXT_END = 0xff,
    MENU_FONT_COLUMNS = 16,
    MENU_FONT_CELL_HEIGHT = 15,
    MENU_GLYPH_ADVANCE = 7,
    MENU_DIGIT_ADVANCE = 7,
    MENU_NUMBER_COLUMN_ROWS = 11,
    MENU_NUMBER_COLUMN_WIDTH = 7
};

/* Menu text glyph codes: letters A to Z in order, then the blank cell. */
enum {
    MENU_GLYPH_A = 0x00,
    MENU_GLYPH_B = 0x01,
    MENU_GLYPH_C = 0x02,
    MENU_GLYPH_D = 0x03,
    MENU_GLYPH_E = 0x04,
    MENU_GLYPH_F = 0x05,
    MENU_GLYPH_G = 0x06,
    MENU_GLYPH_H = 0x07,
    MENU_GLYPH_I = 0x08,
    MENU_GLYPH_J = 0x09,
    MENU_GLYPH_K = 0x0a,
    MENU_GLYPH_L = 0x0b,
    MENU_GLYPH_M = 0x0c,
    MENU_GLYPH_N = 0x0d,
    MENU_GLYPH_O = 0x0e,
    MENU_GLYPH_P = 0x0f,
    MENU_GLYPH_Q = 0x10,
    MENU_GLYPH_R = 0x11,
    MENU_GLYPH_S = 0x12,
    MENU_GLYPH_T = 0x13,
    MENU_GLYPH_U = 0x14,
    MENU_GLYPH_V = 0x15,
    MENU_GLYPH_W = 0x16,
    MENU_GLYPH_X = 0x17,
    MENU_GLYPH_Y = 0x18,
    MENU_GLYPH_Z = 0x19,
    MENU_GLYPH_SPACE = 0x7f,
    /* Font cell index bits of a glyph code; the high bit is not part of it. */
    MENU_GLYPH_INDEX_MASK = 0x7f
};

typedef struct MenuPoint {
    s16 x;
    s16 y;
} MenuPoint;

typedef struct MenuSpriteDef {
    u16 tpage;
    u16 clut;
    u16 u;
    u16 v;
    s16 width;
    s16 height;
} MenuSpriteDef;

typedef struct MenuGlyphRow {
    u8 codes[MENU_GLYPHS_PER_ROW];
} MenuGlyphRow;

typedef struct MenuLabelSuffix {
    u8 codes[24];
} MenuLabelSuffix;

typedef struct MenuGlyphString {
    MenuPoint position;
    MenuGlyphRow glyphs;
} MenuGlyphString;

struct MagicRecord;

typedef struct MenuWindowLayout {
    MenuGlyphString title;
    MenuGlyphString rows[MENU_WINDOW_ROW_CAPACITY];
} MenuWindowLayout;

/* The initialized prefix; callers supply row and quantity pointers later. */
typedef struct MenuList {
    MenuGlyphString title;
    u8 list_x;
    u8 list_y;
    u8 entry_count;
    u8 visible_rows;
    u8 scroll_offset;
    u8 selected_index;
    u8 cursor_row;
    u8 glyphs_per_entry;
} MenuList;

/* Item lists keep byte values beside their glyph rows. */
typedef struct ItemMenuList {
    MenuList list;
    MenuGlyphRow *rows;
    u8 detail_rows_slot[4];
    u8 *values;
    s32 *prices;
} ItemMenuList;

/* Card catalogue rows carry ten glyph codes; the renderer advances 20 bytes. */
typedef struct CardSlotGlyphRow {
    u8 codes[20];
} CardSlotGlyphRow;

typedef struct CardMenuList {
    MenuList list;
    CardSlotGlyphRow *rows;
    u8 detail_rows_slot[4];
    u8 *levels;
    s32 *experience_values;
} CardMenuList;

/* Selection menus extend the initialized list prefix with row/value storage. */
typedef struct MagicMenuList {
    MenuList list;
    MenuGlyphRow *rows;
    u8 detail_and_byte_value_slots[8];
    s32 *values;
} MagicMenuList;

/* The renderer reads these payload slots according to its mode. Row width
 * comes from glyphs_per_entry, so card and item rows share this view. */
typedef struct MenuRenderList {
    MenuList list;
    const u8 *row_glyphs;
    const MenuLabelSuffix *detail_rows;
    const u8 *byte_values;
    const s32 *number_values;
} MenuRenderList;

typedef char menu_glyph_string_size[sizeof(MenuGlyphString) == 28 ? 1 : -1];
typedef char menu_label_suffix_size[sizeof(MenuLabelSuffix) == 24 ? 1 : -1];
typedef char menu_sprite_def_size[sizeof(MenuSpriteDef) == 12 ? 1 : -1];
typedef char menu_window_layout_size[sizeof(MenuWindowLayout) == 308 ? 1 : -1];
typedef char menu_list_prefix_size[sizeof(MenuList) == 36 ? 1 : -1];
typedef char item_menu_list_size[sizeof(ItemMenuList) == 52 ? 1 : -1];
typedef char item_menu_list_rows_offset[offsetof(ItemMenuList, rows) == 0x24 ? 1 : -1];
typedef char item_menu_list_values_offset[offsetof(ItemMenuList, values) == 0x2c ? 1 : -1];
typedef char item_menu_list_prices_offset[offsetof(ItemMenuList, prices) == 0x30 ? 1 : -1];
typedef char card_slot_glyph_row_size[sizeof(CardSlotGlyphRow) == 20 ? 1 : -1];
typedef char card_menu_list_size[sizeof(CardMenuList) == 52 ? 1 : -1];
typedef char card_menu_list_rows_offset[offsetof(CardMenuList, rows) == 0x24 ? 1 : -1];
typedef char card_menu_list_levels_offset[offsetof(CardMenuList, levels) == 0x2c ? 1 : -1];
typedef char card_menu_list_experience_values_offset[
        offsetof(CardMenuList, experience_values) == 0x30 ? 1 : -1];
typedef char magic_menu_list_size[sizeof(MagicMenuList) == 52 ? 1 : -1];
typedef char magic_menu_list_rows_offset[offsetof(MagicMenuList, rows) == 0x24 ? 1 : -1];
typedef char magic_menu_list_values_offset[offsetof(MagicMenuList, values) == 0x30 ? 1 : -1];
typedef char menu_render_list_size[sizeof(MenuRenderList) == 52 ? 1 : -1];
typedef char menu_render_row_offset[offsetof(MenuRenderList, row_glyphs) == 0x24 ? 1 : -1];
typedef char menu_render_detail_offset[offsetof(MenuRenderList, detail_rows) == 0x28 ? 1 : -1];
typedef char menu_render_byte_offset[offsetof(MenuRenderList, byte_values) == 0x2c ? 1 : -1];
typedef char menu_render_number_offset[offsetof(MenuRenderList, number_values) == 0x30 ? 1 : -1];

extern MenuWindowLayout menu_window_layouts[MENU_WINDOW_COUNT];
/* The layout record of a MenuWindowKind. */
#define menu_window_layout(kind) (&menu_window_layouts[KF_ENUM_ENCODE(s32, kind)])
extern MenuLabelSuffix menu_header_labels[12];
extern MenuLabelSuffix menu_label_suffixes[26];
extern MenuSpriteDef menu_sprite_defs[MENU_SPRITE_COUNT];
extern s32 menu_cursor_animation_frame;
extern MenuCursorAnimation menu_cursor_animation_direction;
extern b32 menu_item_model_allocation_pending;
extern s32 menu_item_quantity;
extern MenuGlyphRow menu_glyph_rows[ITEM_ID_COUNT];
extern MenuGlyphRow menu_glyph_rows_extra[20];
extern MenuGlyphRow menu_equipment_category_labels[11];
extern MenuLabelSuffix menu_none_option_glyphs;
extern u8 menu_item_mask_pages[6][ITEM_ID_COUNT];
void menu_build_equipped_label_rows(MenuLabelSuffix *rows);

extern u16 menu_item_code_primary[6][ITEM_ID_COUNT];
extern u16 menu_item_code_secondary[5][ITEM_ID_COUNT];

void menu_list_init(MenuList *list, MenuWindowKind window_kind, s32 row);
u32 menu_update_list_input(MenuList *list, const u8 *item_ids,
                           b32 *confirmed, s32 *result);
s32 menu_preview_choice(const MenuList *list, MenuConfirmKind label_kind,
                        MenuListMode render_mode, u8 item_id);
void menu_show_map_preview(s32 menu_code);
s32 menu_card_browser(void);

/* Menu modes reinterpret the four payload words after the common list prefix. */
void menu_render_list(const MenuList *menu, MenuListMode render_mode);
void menu_blit_sprite(const MenuSpriteDef *sprite, const MenuPoint *position);
void menu_blit_sprite_fixed_clut(const MenuSpriteDef *sprite, const MenuPoint *position);
void menu_blit_sprite_translucent(const MenuSpriteDef *sprite, const MenuPoint *position);
void menu_draw_string(const MenuSpriteDef *font, const MenuGlyphString *string);
void menu_draw_number(const MenuSpriteDef *font, const MenuGlyphString *string);
void menu_update_item_preview(s32 item_id);
void menu_draw_status_counters(s32 kind);
void menu_render_item_model(void);
void menu_present_frame(void);
void menu_frame_begin(void);
void menu_render_list_mode_8_9_noop(void);
void menu_format_number(s32 value, s32 count, FormatPaddingMode padding_mode,
                        MenuFormatStyle style, u8 *out);
void menu_draw_two_option(const MenuGlyphString *accept_label,
                          const MenuGlyphString *decline_label, s32 selected_choice, b32 confirmation);
void menu_draw_window(MenuWindowKind window_kind, s32 count, s32 highlight,
                      b32 confirmation);
void menu_show_combat_attributes(void);
s32 menu_collect_masked_item_rows(const u8 *mask, MenuGlyphRow *rows,
                                  u8 *values, u8 *indices, s32 first, s32 last);
s32 menu_collect_available_item_rows(const u8 *mask, MenuGlyphRow *rows,
                                     u8 *values, u8 *indices, s32 first, s32 last);

void menu_apply_item_effect(KF_ENUM_PARAM(ObjectId, s32) item_id);
s32 menu_item_selection_controller(void);
s32 menu_choose_magic_action(void);
void menu_equipment_list_controller(void);
void menu_item_use_controller(void);
s32 menu_run_card_choice(void);
void menu_options_controller(void);
void menu_draw_player_status(void);
void menu_draw_location_number(void);
s32 menu_collect_available_magic_rows(const struct MagicRecord *records,
                                      MenuGlyphRow *rows, s32 *values, u8 *indices, s32 first, s32 last);
void menu_fill_item_counts_and_prices(const u8 *source, u8 *counts, s32 *prices,
                                      const u8 *indices, s32 first, s32 last, s32 group);
void menu_fill_item_prices(s32 *prices, const u8 *indices,
                           s32 first, s32 last, s32 group);
s32 menu_card_build_slot_rows(const struct DIRENTRY *card_entries, u8 *glyph_rows,
                              s32 *experience_values, u8 *levels, s32 *slot_ids);
void menu_show_dialog_panel(s32 panel, const MenuGlyphString *rows, s32 count,
                            s32 detail0, s32 detail1, s32 detail2, s32 detail3, s32 detail4,
                            s32 detail5);
void menu_build_card_probe_error_rows(MenuGlyphString *rows);
void menu_build_card_full_rows(MenuGlyphString *rows);
s32 menu_card_load_slot_browser(void);
void menu_prepare_card_browser_rows(MenuGlyphString *rows);
void menu_draw_nine_slice_panel(s32 x, s32 y, s32 width, s32 height,
                                s32 overlap_x, s32 overlap_y);
void menu_enter_display_state(s32 mode);
void menu_exit_display_state(b32 stop_sequence);
s32 menu_load_item_model(u8 item_id);
void menu_release_item_model(void);
void menu_play_sound_cue(s32 cue);
void input_wait_brief_release(void);
s32 menu_poll_choice_input(s32 index, s32 last, s32 *selection, b32 *confirmed,
                           s32 *cancelled);
void menu_card_save_browser(void);
void menu_item_buy_sell_controller(s32 kind);
s32 menu_choose_inventory_item(void);
void menu_item_trade_controller(void);
void menu_item_stock_choice_controller(void);
void cd_wait_animate_loading_tiles(void);
s32 menu_run_root_controller(void);
void player_clear_and_cap_status_effects(void);
void player_cap_darkness_phase(void);
void player_cap_curse_strength(void);
void menu_equipment_category_controller(s32 category);
void menu_choose_primary_magic_shortcut(void);
void menu_item_magic_controller(void);
s32 menu_card_load_browser(void);
s32 menu_prompt_two_option(void);
void menu_card_save_slot(s32 slot);
s32 menu_confirm_card_format(s32 kind);
void menu_prepare_card_io_error_rows(MenuGlyphString *rows);
void menu_prepare_card_format_declined_rows(MenuGlyphString *rows);
void menu_prepare_card_write_full_rows(MenuGlyphString *rows);
void menu_prepare_card_write_rows(MenuGlyphString *rows);
void menu_prepare_card_read_row(MenuGlyphString *rows);
void menu_prepare_card_read_failure_rows(MenuGlyphString *rows, s32 kind);
void menu_prepare_card_exit_rows(MenuGlyphString *rows);
void menu_draw_card_dialog_rows(const MenuGlyphString *rows, s32 count,
                                s32 x, s32 y, s32 width, s32 height, s32 overlap_x, s32 overlap_y);
void menu_item_buy_controller(s32 kind);
void menu_item_sell_controller(s32 kind);
void menu_buy_masked_stock_items(void);
void menu_buy_owned_items(void);
void menu_draw_combat_attributes(void);
void menu_draw_options_rows(MenuGlyphString *left, MenuGlyphString *right,
                            const PlayerOption *selected);

#endif
