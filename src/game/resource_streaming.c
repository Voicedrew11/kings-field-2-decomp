#include <kf/game/map_placed.h>
#include <psyq/pad.h>
#include <kf/lib/null.h>
#include <kf/game/animation.h>
#include <psyq/libc.h>
#include <psyq/sdk.h>
#include <kf/game/graphics.h>
#include <kf/game/player.h>
#include <kf/game/pool.h>
#include <kf/game/tmd.h>
#include <kf/game/tmd_packets.h>
#include <kf/lib/math.h>
#include <kf/game/callback.h>
#include <kf/game/map_cell.h>
#include <kf/game/memory.h>
#include <kf/game/asset.h>
#include <kf/game/render_model.h>
#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/map_object.h>
#include <kf/game/render_mask.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <kf/game/menu.h>
#include <kf/game/notification_quad.h>
#include <kf/game/notify.h>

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
