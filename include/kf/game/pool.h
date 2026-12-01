#ifndef GAME_POOL_H
#define GAME_POOL_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>
#include <psyq/sdk.h>

/* Twelve-entry animation vertex cache. pool_mark_allocated marks used
 * records STALE each frame, a sample makes a record LIVE again and
 * pool_release_stale frees the records nobody sampled. */
enum {
    ANIMATION_CACHE_CAPACITY = 12
};

KF_ENUM_BEGIN(AnimationCacheState, u8)
ANIMATION_CACHE_FREE = 0,
ANIMATION_CACHE_STALE = 1,
ANIMATION_CACHE_LIVE = 2
    KF_ENUM_END(AnimationCacheState)

/* Clip selector of an animated asset. Actor animation
 * IDs, the weapon attack mode, map-object and effect selectors and the vertex
 * cache key pass it unchanged to the samplers. Values from 0x80 select a
 * static TMD object (low seven bits) instead of a clip; NONE leaves an actor's
 * animation unchanged and invalidates a cache record. */
    KF_ENUM_BEGIN(AnimationClip, u8)
    ANIMATION_CLIP_FIRST = 0,
ANIMATION_CLIP_SECOND = 1,
ANIMATION_CLIP_THIRD = 2,
ANIMATION_CLIP_STATIC_OBJECT_FIRST = 0x80,
ANIMATION_CLIP_STATIC_OBJECT_SECOND = 0x81,
ANIMATION_CLIP_NONE = 0xff
    KF_ENUM_END(AnimationClip)

    enum {
    ASSET_OBJECT_INDEX_MASK = 0x7f
};

typedef struct PoolRecord {
    KF_ENUM_STORAGE(AnimationCacheState, s16) state;
    u16 asset_index;
    KF_ENUM_STORAGE(AnimationClip, u16) clip_index;
    u16 keyframe_index;
    u32 rest_morph_offset;
    SVECTOR *cached_vertices;
    struct PoolRecord **owner_slot;
} PoolRecord;

typedef char pool_record_size[sizeof(PoolRecord) == 20 ? 1 : -1];

void pool_reset(void);
void pool_mark_allocated(void);
void pool_record_release(PoolRecord *record);
void pool_release_all(void);
void pool_release_stale(void);
PoolRecord *pool_allocate(void);

s32 animation_prepare_asset_vertices(PoolRecord **owner_slot, s32 asset_index,
                                     KF_ENUM_PARAM(AnimationClip, s32) clip,
                                     s32 phase, s32 vertex_count);

#endif
