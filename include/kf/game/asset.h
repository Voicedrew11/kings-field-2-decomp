#ifndef GAME_ASSET_H
#define GAME_ASSET_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>

enum {
    ASSET_ARCHIVE_HEADER_BYTES = 4,
    ASSET_MIN_REGISTERED_BYTES = 5
};

/* The archive walker advances by each embedded record's byte length. */
typedef struct AssetHeader {
    u32 byte_size;
    u32 animation_present;
    u32 tmd_data_offset;
    u32 morph_offsets_offset;
    u32 clip_table_offset;
} AssetHeader;

typedef char asset_header_size[sizeof(AssetHeader) == 20 ? 1 : -1];
typedef char asset_morph_offsets_offset[
        offsetof(AssetHeader, morph_offsets_offset) == 0x0c ? 1 : -1];

/* Each asset section is addressed by a byte offset from its header. */
#define ASSET_BYTES(asset, offset) ((u8 *)(asset) + (offset))
#define ASSET_TMD(asset) ((TmdHeader *)ASSET_BYTES(asset, (asset)->tmd_data_offset))
#define ASSET_MORPH_OFFSETS(asset) \
        ((u32 *)ASSET_BYTES(asset, (asset)->morph_offsets_offset))
#define ASSET_CLIP_TABLE(asset) ((u32 *)ASSET_BYTES(asset, (asset)->clip_table_offset))

void asset_registry_load_tmd_archive(u16 first_asset_id, u8 *archive);
void asset_registry_set(u16 index, AssetHeader *asset);
void asset_registry_select(u16 index);
AssetHeader *resource_registry_get(u16 index);

u32 asset_vertex_count(s32 asset_index, KF_ENUM_PARAM(AnimationClip, s32) clip);

#endif
