#ifndef GAME_GRAPHICS_H
#define GAME_GRAPHICS_H

#include <kf/lib/bool.h>
#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/lib/enum.h>
#include <kf/lib/gpu.h>
#include <kf/game/asset.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>
#include <kf/game/map_placed.h>
#include <kf/game/render_types.h>
#include <kf/game/notify_types.h>
#include <psyq/sdk.h>

/* GAME.EXE double-buffered display and the graphics runtime region cleared by game_main_loop (0x5f3c words). */

enum {
    DISPLAY_BUFFER_COUNT = 2,
    DISPLAY_WIDTH = 320,
    DISPLAY_HEIGHT = 240,
    GAME_ORDERING_TABLE_LENGTH = 0x2000,
    GAME_PRIMITIVE_BUFFER_BYTES = 0x19000,
    GAME_TMD_SLOT_COUNT = 4,
    /* Extent up to current_tmd_vertices; entry 0x181 is read directly. */
    ASSET_REGISTRY_EXTENT = 0x240,
    /* Extent from the projection loops' base; the original capacity is unproven. */
    PROJECTED_VERTEX_EXTENT = 1000,
    ANIMATION_VERTEX_SCRATCH_EXTENT = 1000,
    NOTIFICATION_CAPACITY = 8,
    CLIP_EDGE_COUNT = 16,
    FLOOR_ITEM_CAPACITY = 8,
    MAP_CELL_GRID_SIDE = 24,
    COLLISION_ROW_COUNT = 80
};

/* Retail toggles the index with an equality, so UNINITIALIZED selects FIRST
 * on the first frame. */
KF_ENUM_BEGIN(DisplayBufferIndex, u8)
DISPLAY_BUFFER_FIRST = 0,
DISPLAY_BUFFER_SECOND = 1,
DISPLAY_BUFFER_UNINITIALIZED = 0xff
    KF_ENUM_END(DisplayBufferIndex)

#if MODERN_TYPES
    constexpr DisplayBufferIndex display_next_buffer(DisplayBufferIndex current)
{
    return static_cast<DisplayBufferIndex>(current == DISPLAY_BUFFER_FIRST);
}

#else
#define display_next_buffer(current) ((current) == DISPLAY_BUFFER_FIRST)
#endif

typedef struct PrimitiveBuffer {
    u8 *start;
    u8 *end;
    u8 *cursor;
} PrimitiveBuffer;

typedef struct OrderingTable {
    u32 entries[GAME_ORDERING_TABLE_LENGTH];
} OrderingTable;

typedef struct DisplayState {
    DisplayBufferIndex buffer_index;
    u8 *asset_load_buffer;
    PrimitiveBuffer primitive_buffers[DISPLAY_BUFFER_COUNT];
    PrimitiveBuffer *primitive_buffer;
    OrderingTable ordering_tables[DISPLAY_BUFFER_COUNT];
    u32 *ordering_table;
} DisplayState;

typedef struct TmdState {
    TmdHeader *slots[GAME_TMD_SLOT_COUNT];
    TmdHeader *current_asset;
} TmdState;

/* Projected or view-space vertex: screen x/y, a depth and the raw z. */
typedef struct ScreenVertex {
    s16 x;
    s16 y;
    s16 sz;
    s16 depth_cue;
} ScreenVertex;
typedef char screen_vertex_size[sizeof(ScreenVertex) == 8 ? 1 : -1];
typedef char screen_vertex_depth_cue_offset[
        offsetof(ScreenVertex, depth_cue) == 6 ? 1 : -1];

/* Prepared vertex and normal indices are byte offsets into their arrays;
 * NormalClip and the GPU packets take each vertex's packed screen XY word. */
#define TMD_VERTEX(base, offset) ((ScreenVertex *)((u8 *)(base) + (offset)))
#define TMD_VECTOR(base, offset) ((SVECTOR *)((u8 *)(base) + (offset)))
#define TMD_XY(vertex) (*(long *)(vertex))

typedef struct NotificationControl {
    u8 queue_tail;
    u8 queue_head;
    NotificationPhase effect_phase;
    u8 hold_frames;
} NotificationControl;

typedef struct FloorItem {
    u8 kind;
    u8 update_interval;
    u8 frames_until_update;
    u8 row_step;
    u16 row_offset;
    RECT rect;
    u_long *pixels;
    u8 unused_14[4];
} FloorItem;

typedef struct RenderState {
    MATRIX view_matrix;
    MATRIX pitch_matrix;
    MATRIX unknown_matrix_40;
    VECTOR view_position;
    SVECTOR view_rotation;
    s32 view_cell_x;
    s32 view_cell_z;
    s32 cell_origin_x;
    s32 cell_origin_z;
} RenderState;

typedef struct RenderGridState {
    s32 map_scan_start_x;
    s32 map_scan_start_z;
    s32 fog_near_distance;
    MapLayerMask map_cell_layer_masks[MAP_CELL_GRID_SIDE][MAP_CELL_GRID_SIDE];
} RenderGridState;

/* Each transform occupies 20 bytes: the rotation helper uses its first
 * nine halfwords, while the translation part of SDK MATRIX is not present. */
typedef struct CollisionRotation {
    s16 m[3][3];
    s16 pad;
} CollisionRotation;

typedef struct CollisionMotion {
    s16 values[9];
} CollisionMotion;

typedef struct CollisionKinds {
    u8 types[3];
    u8 pad;
} CollisionKinds;

typedef struct CollisionTail {
    CollisionKinds kinds;
    s16 angle;
} CollisionTail;

typedef struct CollisionDefaultTail {
    CollisionKinds kinds;
    u16 angle;
} CollisionDefaultTail;

typedef struct CollisionRow {
    CollisionRotation rotations[4];
    CollisionMotion motion;
    CollisionTail filter;
} CollisionRow;

typedef struct CollisionFilterPayload {
    CollisionRotation rotation;
    CollisionMotion motion;
    CollisionTail filter;
} CollisionFilterPayload;

typedef struct CollisionDefaultRow {
    CollisionRotation rotation;
    CollisionMotion motion;
    CollisionDefaultTail filter;
} CollisionDefaultRow;

/* Row fields interpolate_collision_rows blends toward the payload: the
 * rotation matrix (which also marks the rotations dirty), the motion
 * halfwords, the three filter types and the filter angle. */
KF_ENUM_BEGIN(CollisionRowFields, s32)
COLLISION_ROW_NONE = 0,
COLLISION_ROW_ROTATION = 1,
COLLISION_ROW_MOTION = 2,
COLLISION_ROW_FILTER_TYPES = 4,
COLLISION_ROW_FILTER_ANGLE = 8
    KF_ENUM_END(CollisionRowFields)
    KF_ENUM_FLAGS(CollisionRowFields, s32)

    void interpolate_collision_rows(KF_ENUM_PARAM(CollisionRowFields, s32) flags,
                                    const CollisionFilterPayload *payload, s32 value);
void reset_collision_rows_and_overlay(void);
void build_camera_map_cell_layer_masks(void);
void floor_item_update_textures(void);
void render_map_cell_window(void);
void render_active_model_rows(void);
void render_color_overlay(void);
void render_accumulated_color_overlay(void);
void color_overlay_transition(s32 step, s32 first, s32 second, s32 third,
                              s32 target_first, s32 target_second,
                              s32 target_third);
void render_player_weapon(void);
void accumulate_color_overlay(s32 first, s32 second, s32 third, s32 scale);
void render_scene_and_update_resources(void);
void render_textured_quad(s32 x, s32 y, s32 right, s32 bottom,
                          u8 texture_u, u8 texture_v, u8 texture_width,
                          u8 texture_height, u8 semitrans, u16 tpage,
                          u16 clut, u8 red, u8 green, u8 blue, s32 depth);
void render_sliding_panel_primary(void);
void render_sliding_panel_secondary(void);
void render_game_frame(const VECTOR *position, const SVECTOR *rotation);

typedef struct GraphicsRuntimeGame {
    DisplayState display_state;
    DRAWENV display_draw_environments[DISPLAY_BUFFER_COUNT];
    DISPENV display_disp_environments[DISPLAY_BUFFER_COUNT];
    TmdState tmd_state;
    AssetHeader *asset_registry_entries[ASSET_REGISTRY_EXTENT];
    SVECTOR *current_tmd_vertices;
    PoolRecord pool_records[ANIMATION_CACHE_CAPACITY];
    ScreenVertex tmd_projected_vertices[PROJECTED_VERTEX_EXTENT];
    u8 unknown_12a50[4];
    SVECTOR animation_vertex_scratch[ANIMATION_VERTEX_SCRATCH_EXTENT];
    /* First three are consumed by GAME; capacity beyond those is provisional. */
    EVECTOR *clip_result_vertices[CLIP_EDGE_COUNT];
    u8 unknown_149d4[0x10];
    EVECTOR clip_edges[CLIP_EDGE_COUNT];
    NotificationId notification_message_ids[NOTIFICATION_CAPACITY];
    u16 notification_payloads[NOTIFICATION_CAPACITY];
    NotificationControl notification_control;
    u8 notification_brightness;
    ColorOverlayControl color_overlay_control;
    u8 color_overlay_rgb[3];
    u8 color_overlay_sample_count;
    u16 color_overlay_red_sum;
    u16 color_overlay_green_sum;
    u16 color_overlay_blue_sum;
    u32 frame_counter_a;
    u32 frame_counter_b;
    FloorItem floor_items[FLOOR_ITEM_CAPACITY];
    RenderState render_state;
    RenderGridState render_grid;
    b32 collision_rotation_dirty;
    CollisionRow collision_rows[COLLISION_ROW_COUNT];
    s32 map_placed_frame_counter;
    MapPlacedEntry map_placed_entries[MAP_PLACED_ENTRY_COUNT];
} GraphicsRuntimeGame;

typedef char display_state_size[sizeof(DisplayState) == 0x10028 ? 1 : -1];
typedef char display_asset_load_buffer_offset[
        offsetof(DisplayState, asset_load_buffer) == 4 ? 1 : -1];
typedef char render_state_size[sizeof(RenderState) == 0x88 ? 1 : -1];
typedef char render_grid_size[sizeof(RenderGridState) == 0x24c ? 1 : -1];
typedef char collision_row_size[sizeof(CollisionRow) == 104 ? 1 : -1];
typedef char floor_item_size[sizeof(FloorItem) == 24 ? 1 : -1];
typedef char floor_item_update_interval_offset[
        offsetof(FloorItem, update_interval) == 1 ? 1 : -1];
typedef char floor_item_frames_until_update_offset[
        offsetof(FloorItem, frames_until_update) == 2 ? 1 : -1];
typedef char floor_item_row_step_offset[
        offsetof(FloorItem, row_step) == 3 ? 1 : -1];
typedef char floor_item_row_offset_offset[
        offsetof(FloorItem, row_offset) == 4 ? 1 : -1];
typedef char floor_item_rect_offset[
        offsetof(FloorItem, rect) == 6 ? 1 : -1];
typedef char floor_item_pixels_offset[
        offsetof(FloorItem, pixels) == 16 ? 1 : -1];
typedef char collision_row_types_offset[
        offsetof(CollisionRow, filter.kinds.types) == 98 ? 1 : -1];
typedef char collision_row_angle_offset[
        offsetof(CollisionRow, filter.angle) == 102 ? 1 : -1];
typedef char collision_filter_payload_size[
        sizeof(CollisionFilterPayload) == 44 ? 1 : -1];
typedef char collision_filter_payload_motion_offset[
        offsetof(CollisionFilterPayload, motion) == 20 ? 1 : -1];
typedef char collision_filter_payload_filter_offset[
        offsetof(CollisionFilterPayload, filter) == 38 ? 1 : -1];
typedef char collision_default_row_size[
        sizeof(CollisionDefaultRow) == 44 ? 1 : -1];
typedef char collision_rows_offset[
        offsetof(GraphicsRuntimeGame, collision_rows) == 0x1506c ? 1 : -1];
typedef char collision_control_offset[
        offsetof(GraphicsRuntimeGame, color_overlay_red_sum) == 0x14cc6 ? 1 : -1];
typedef char graphics_runtime_size[sizeof(GraphicsRuntimeGame) == 0x17cf0 ? 1 : -1];
typedef char animation_vertex_scratch_offset[
        offsetof(GraphicsRuntimeGame, animation_vertex_scratch) == 0x12a54 ? 1 : -1];
typedef char clip_result_vertices_offset[
        offsetof(GraphicsRuntimeGame, clip_result_vertices) == 0x14994 ? 1 : -1];
/* The SDK clip result is a complete EVECTOR, including its trailing window fields. */
typedef char clip_evector_size[sizeof(EVECTOR) == 0x2c ? 1 : -1];
typedef char clip_evector_depth_offset[
        offsetof(EVECTOR, sxyz.vz) == 16 ? 1 : -1];
typedef char clip_evector_perspective_offset[
        offsetof(EVECTOR, sxyz.pad) == 20 ? 1 : -1];
typedef char clip_evector_xy_offset[
        offsetof(EVECTOR, sxy) == 24 ? 1 : -1];
typedef char clip_evector_color_offset[
        offsetof(EVECTOR, rgb) == 28 ? 1 : -1];
typedef char clip_evector_uv_offset[
        offsetof(EVECTOR, txuv) == 32 ? 1 : -1];

extern GraphicsRuntimeGame scene_display_sys;
extern CollisionDefaultRow collision_default_rows[COLLISION_ROW_COUNT];
/* Primitive memory the display reset splits into the two primitive buffers. */
extern u8 ot_packet_memory[DISPLAY_BUFFER_COUNT * GAME_PRIMITIVE_BUFFER_BYTES];
/* Cleared with the per-frame counters; no other reference is known yet. */
extern s32 frame_cleared_state;
extern RECT menu_transition_rect;
s32 menu_fade_transition(s32 level, s32 step);

enum {
    FLOOR_ITEM_NONE = 0xff,
    FLOOR_ITEM_SCROLLING_IMAGE = 1
};

void fog_set_near(s32 distance);
void render_set_color_overlay(ColorOverlayControl control, u8 red, u8 green, u8 blue);
void menu_show_transition_image(u16 archive_slot, u16 archive_entry);
void display_initialize(void);
void display_reset(void);
void refresh_collision_row_rotations(void);
void floor_item_capture_image(s32 x, s32 y, u8 update_interval, u8 row_step,
                              s32 kind, ...);
void display_begin_frame(void);
void display_present_frame(void);
void display_set_view_transform(const VECTOR *position, const SVECTOR *rotation);
void primitive_buffer_begin_poly_ft4(void);
void primitive_buffer_commit_poly_ft4(s32 depth);

#endif
