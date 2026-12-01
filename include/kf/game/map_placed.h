#ifndef GAME_MAP_PLACED_H
#define GAME_MAP_PLACED_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/render_types.h>
#include <psyq/sdk.h>

enum {
    MAP_PLACED_ENTRY_COUNT = 128,
    MAP_PLACED_NONE = 0xffff,
    MAP_PLACED_ASSET_BASE = 0x28,
    MAP_PLACED_CLIP_BASE = 0x80,
    MAP_PLACED_ANIMATION_DISABLED = 0
};

/* Sixteen-byte rows loaded from a map resource section. */
typedef struct MapPlacedSource {
    u16 model_index;
    u8 frame_count;
    u8 frame_period;
    MapLayerMask layer_mask;
    u8 region_z;
    u8 region_x;
    u8 unused_07[2];
    s16 local_z;
    s16 local_x;
    s16 height_offset;
} MapPlacedSource;

/* Twenty-four-byte runtime rows at scene_display_sys +0x170f0. */
typedef struct MapPlacedEntry {
    u16 model_index;
    MapLayerMask layer_mask;
    u8 frame_count;
    u8 frame_period;
    u8 frame_index;
    VECTOR position;
} MapPlacedEntry;

typedef char map_placed_source_size[sizeof(MapPlacedSource) == 16 ? 1 : -1];
typedef char map_placed_entry_size[sizeof(MapPlacedEntry) == 24 ? 1 : -1];
typedef char map_placed_source_local_z_offset[
        offsetof(MapPlacedSource, local_z) == 10 ? 1 : -1];
typedef char map_placed_source_height_offset[
        offsetof(MapPlacedSource, height_offset) == 14 ? 1 : -1];
typedef char map_placed_entry_world_x_offset[
        offsetof(MapPlacedEntry, position.vx) == 8 ? 1 : -1];
typedef char map_placed_entry_world_z_offset[
        offsetof(MapPlacedEntry, position.vz) == 16 ? 1 : -1];

void map_placed_expand_sources(const MapPlacedSource *sources);

#endif
