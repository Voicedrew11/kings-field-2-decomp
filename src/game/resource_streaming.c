#include <kf/game/graphics.h>
#include <kf/game/tmd.h>
#include <kf/game/memory.h>
#include <kf/game/asset.h>
#include <kf/game/resources.h>
#include <kf/lib/enum.h>
#include <kf/lib/types.h>
#include <kf/lib/null.h>

AssetHeader *resource_registry_get(u16 index)
{
    AssetHeader *asset = scene_display_sys.asset_registry_entries[index];

    if (index < 104) {
        return asset;
    }
    /* Encoded range test: RECLAIMABLE or OWNED. */
    if (asset != NULL && (u8)(KF_ENUM_ENCODE(u8, memory_block_kind((u8 *)asset)) - 1) < 2) {
        return asset;
    }
    return NULL;
}

void resource_tmd_read_complete(u8 *block)
{
    AssetHeader *asset = (AssetHeader *)block;

    tmd_prepare_primitive_indices(ASSET_TMD(asset));
    memory_block_set_kind(block, MEMORY_BLOCK_OWNED);
}
