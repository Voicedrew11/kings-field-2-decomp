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

enum {
    ANIMATION_BLEND_ONE = 0x1000, ANIMATION_BLEND_SHIFT = 12
};

AnimKeyframe *animation_select_keyframe(AssetHeader *asset,
                                        KF_ENUM_PARAM(AnimationClip, s32) clip_index, s32 phase, s32 *keyframe_index,
                                        u32 *blend_fraction)
{
    u32 *clip_table = ASSET_CLIP_TABLE(asset);
    AnimClip *clip = ASSET_CLIP(asset, clip_table[KF_ENUM_ENCODE(s32, clip_index)]);
    u32 *offsets = clip->keyframe_offsets;
    s32 remaining = clip->keyframe_count;
    s32 index = 0;
    s32 phase_end = 0;
    s32 phase_start = 0;
    u32 fraction;
    AnimKeyframe *keyframe;

    for (--remaining; remaining != -1; --remaining) {
        keyframe = ASSET_KEYFRAME(asset, *offsets++);

        phase_end += keyframe->duration;
        if (phase < phase_end) {
            fraction = ((u32)(phase - phase_start) << ANIMATION_BLEND_SHIFT)
                / keyframe->duration;
            if (keyframe->reverse != 0) {
                fraction = ANIMATION_BLEND_ONE - fraction;
            }
            goto selected;
        }
        phase_start = phase_end;
        index++;
    }
    index--;
    fraction = ANIMATION_BLEND_ONE;

selected:
    *keyframe_index = index;
    *blend_fraction = fraction;
    return keyframe;
}

enum {
    ANIMATION_SPARSE_SKIP = -32768
};

void animation_expand_sparse_vertices(SVECTOR *vertices, const SVECTOR *base,
                                      const s16 *encoded)
{
    s32 remaining = *encoded++;

    for (--remaining; remaining != -1; --remaining) {
        u16 sparse_value = *encoded++;

        if ((s16)sparse_value == ANIMATION_SPARSE_SKIP) {
            s32 copy_count = *encoded++;

            for (--copy_count; copy_count != -1; --copy_count) {
                copyVector(vertices, base);
                vertices++;
                base++;
            }
        } else {
            vertices->vx = sparse_value;
            vertices->vy = *encoded++;
            vertices->vz = *encoded++;
            vertices++;
            base++;
        }
    }
}

void animation_decode_sparse_vertices(SVECTOR *vertices, const s16 *encoded)
{
    s32 remaining = *encoded++;

    for (--remaining; remaining != -1; --remaining) {
        u16 sparse_value = *encoded++;

        if ((s16)sparse_value == ANIMATION_SPARSE_SKIP) {
            vertices += *encoded++;
        } else {
            vertices->vx = sparse_value;
            vertices->vy = *encoded++;
            vertices->vz = *encoded++;
            vertices++;
        }
    }
}

void animation_apply_sparse_morph(SVECTOR *vertices, const s16 *encoded, s32 blend_fraction)
{
    MATRIX deltas;
    VECTOR scale;
    SVECTOR *group_start;
    SVECTOR *cursor;
    s32 pending;
    s32 remaining;
    s16 *delta_write;

    scale.vz = blend_fraction;
    scale.vy = blend_fraction;
    scale.vx = blend_fraction;
    remaining = *encoded;
    cursor = vertices;
    encoded++;
    pending = 0;
    group_start = cursor;
    delta_write = &deltas.m[0][0];

    for (--remaining; remaining != -1; --remaining) {
        s16 sparse_value = *encoded++;

        if (sparse_value == ANIMATION_SPARSE_SKIP) {
            cursor += *encoded++;
            if (pending != 0) {
                s16 *scaled;

                ScaleMatrix(&deltas, &scale);
                scaled = &deltas.m[0][0];
                for (--pending; pending != -1; --pending) {
                    group_start->vx += *scaled++;
                    group_start->vy += *scaled++;
                    group_start->vz += *scaled++;
                    group_start++;
                }
                pending = 0;
                delta_write = &deltas.m[0][0];
            }
            group_start = cursor;
        } else {
            *delta_write++ = sparse_value - cursor->vx;
            *delta_write++ = *encoded++ - cursor->vy;
            *delta_write++ = *encoded++ - cursor->vz;
            cursor++;

            if (pending == 2) {
                ScaleMatrix(&deltas, &scale);
                group_start[0].vx += deltas.m[0][0];
                group_start[0].vy += deltas.m[0][1];
                group_start[0].vz += deltas.m[0][2];
                group_start[1].vx += deltas.m[1][0];
                group_start[1].vy += deltas.m[1][1];
                group_start[1].vz += deltas.m[1][2];
                group_start[2].vx += deltas.m[2][0];
                pending = 0;
                group_start[2].vy += deltas.m[2][1];
                group_start[2].vz += deltas.m[2][2];
                delta_write = &deltas.m[0][0];
                group_start = cursor;
            } else {
                ++pending;
            }
        }
    }

    if (pending != 0) {
        s16 *scaled;

        ScaleMatrix(&deltas, &scale);
        scaled = &deltas.m[0][0];
        for (--pending; pending != -1; --pending) {
            group_start->vx += *scaled++;
            group_start->vy += *scaled++;
            group_start->vz += *scaled++;
            group_start++;
        }
    }
}

const s16 *animation_find_sparse_vertex(const s16 *encoded, s32 vertex_index)
{
    s32 remaining = *encoded;
    s32 current = 0;

    encoded++;
    for (--remaining; remaining != -1; --remaining) {
        s16 sparse_value = *encoded;

        if (sparse_value == ANIMATION_SPARSE_SKIP) {
            encoded++;
            current += *encoded++;
            if (vertex_index < current) {
                return NULL;
            }
        } else {
            if (current == vertex_index) {
                return encoded;
            }
            current++;
            encoded += 3;
        }
    }
    return NULL;
}

s32 animation_prepare_asset_vertices(PoolRecord **owner_slot, s32 asset_index,
                                     KF_ENUM_PARAM(AnimationClip, s32) clip,
                                     s32 phase, s32 vertex_count)
{
    AssetHeader *asset = scene_display_sys.asset_registry_entries[asset_index];
    PoolRecord *cache_slot = *owner_slot;
    AnimKeyframe *keyframe;
    u32 *morph_offsets;
    u16 *morph_indices;
    u16 remaining;
    s32 keyframe_index;
    u32 blend_fraction;

    if (asset->animation_present == 0) {
        if (cache_slot != NULL) {
            pool_record_release(cache_slot);
        }
        asset_registry_select(asset_index);
        tmd_select_object_vertices(0);
        return 1;
    }

    if (cache_slot == NULL) {
        cache_slot = pool_allocate();
        if (cache_slot == NULL) {
            return 0;
        }
allocate_vertices:
        cache_slot->asset_index = asset_index;
        cache_slot->owner_slot = owner_slot;
        for (;;) {
            cache_slot->cached_vertices = (SVECTOR *)memory_malloc_checked(vertex_count * sizeof(SVECTOR));
            if (cache_slot->cached_vertices != NULL) {
                break;
            }
            pool_release_all();
        }
        *owner_slot = cache_slot;
    } else if (cache_slot->asset_index != asset_index) {
        pool_record_release(cache_slot);
        cache_slot->clip_index = ANIMATION_CLIP_NONE;
        goto allocate_vertices;
    }

    keyframe = animation_select_keyframe(asset, clip, phase, &keyframe_index,
                                          &blend_fraction);
    if (cache_slot->clip_index != clip || cache_slot->keyframe_index != keyframe_index) {
        tmd_select_object_vertices(0);
        morph_offsets = ASSET_MORPH_OFFSETS(asset);
        remaining = keyframe->morph_count;
        if (remaining != 0) {
            morph_indices = (u16 *)(keyframe + 1);
            animation_expand_sparse_vertices(
                cache_slot->cached_vertices, scene_display_sys.current_tmd_vertices,
                ASSET_MORPH(asset, morph_offsets[*morph_indices++]));
            for (--remaining; remaining != 0; --remaining) {
                animation_decode_sparse_vertices(
                    cache_slot->cached_vertices,
                    ASSET_MORPH(asset, morph_offsets[*morph_indices++]));
            }
        } else {
            const u32 *source = (const u32 *)scene_display_sys.current_tmd_vertices;
            u32 *destination = (u32 *)cache_slot->cached_vertices;
            u16 copy_count = vertex_count;

            do {
                *destination++ = *source++;
                *destination++ = *source++;
            } while (--copy_count != 0);
        }
        cache_slot->rest_morph_offset = morph_offsets[keyframe->rest_index];
    }
    cache_slot->clip_index = clip;
    cache_slot->keyframe_index = keyframe_index;

    {
        u16 copy_count = vertex_count;
        const u32 *source = (const u32 *)cache_slot->cached_vertices;
        u32 *destination = (u32 *)scene_display_sys.animation_vertex_scratch;

        do {
            *destination++ = *source++;
            *destination++ = *source++;
        } while (--copy_count != 0);
    }
    animation_apply_sparse_morph(scene_display_sys.animation_vertex_scratch,
                   ASSET_MORPH(asset, cache_slot->rest_morph_offset),
                   blend_fraction);
    tmd_set_current_vertices(scene_display_sys.animation_vertex_scratch);
    cache_slot->state = ANIMATION_CACHE_LIVE;
    return (s32)cache_slot;
}

b32 animation_sample_vertex(s32 asset_index, KF_ENUM_PARAM(AnimationClip, s32) clip, s32 phase,
                            s32 vertex_index,
                            SVECTOR *output)
{
    AssetHeader *asset = resource_registry_get(asset_index);
    TmdHeader *tmd;
    SVECTOR *vertices;
    AnimKeyframe *keyframe;
    SVECTOR vertex;
    u32 *morph_offsets;
    u16 *morph_indices;
    const s16 *encoded;
    s32 remaining;
    s32 keyframe_index;
    u32 blend_fraction;

    if (asset == NULL) {
        output->vz = 0;
        output->vy = 0;
        output->vx = 0;
        return TRUE;
    }

    tmd = ASSET_TMD(asset);
    if (clip >= ANIMATION_CLIP_STATIC_OBJECT_FIRST) {
copy_object_vertex:
        vertices = TMD_OBJECT_VERTICES(tmd, &TMD_OBJECTS(tmd)[KF_ENUM_ENCODE(s32,
            clip) & ASSET_OBJECT_INDEX_MASK]);
        *output = vertices[vertex_index];
        goto finished;
    }
    if (asset->animation_present == 0) {
        clip = ANIMATION_CLIP_FIRST;
        goto copy_object_vertex;
    }

    vertices = TMD_OBJECT_VERTICES(tmd, &TMD_OBJECTS(tmd)[0]);
    keyframe = animation_select_keyframe(asset, clip, phase, &keyframe_index,
                                          &blend_fraction);
    vertex = vertices[vertex_index];
    morph_offsets = ASSET_MORPH_OFFSETS(asset);
    remaining = keyframe->morph_count;
    morph_indices = (u16 *)(keyframe + 1);
    for (--remaining; remaining != -1; --remaining) {
        encoded = animation_find_sparse_vertex(
            ASSET_MORPH(asset, morph_offsets[*morph_indices++]),
            vertex_index);
        if (encoded != NULL) {
            vertex.vx = *encoded++;
            vertex.vy = *encoded++;
            vertex.vz = *encoded;
        }
    }
    encoded = animation_find_sparse_vertex(
        ASSET_MORPH(asset, morph_offsets[keyframe->rest_index]),
        vertex_index);
    if (encoded != NULL) {
        vertex.vx = (((*encoded++ - vertex.vx) * (s32)blend_fraction) >> FIXED12_BITS) + vertex.vx;
        vertex.vy = (((*encoded - vertex.vy) * (s32)blend_fraction) >> FIXED12_BITS) + vertex.vy;
        vertex.vz = (((encoded[1] - vertex.vz) * (s32)blend_fraction) >> FIXED12_BITS) + vertex.vz;
    }
    *output = vertex;
finished:
    return FALSE;
}

u32 asset_vertex_count(s32 asset_index, KF_ENUM_PARAM(AnimationClip, s32) clip)
{
    AssetHeader *asset = scene_display_sys.asset_registry_entries[asset_index];
    TmdHeader *tmd;

    if (asset == NULL) {
        return 0;
    }
    tmd = ASSET_TMD(asset);
    if (clip >= ANIMATION_CLIP_STATIC_OBJECT_FIRST) {
        return TMD_OBJECTS(tmd)[KF_ENUM_ENCODE(s32, clip) & ASSET_OBJECT_INDEX_MASK].vertex_count;
    }
    return TMD_OBJECTS(tmd)[0].vertex_count;
}
