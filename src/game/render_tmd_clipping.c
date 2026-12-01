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
    TMD_MODE_FT4_SEMI_TRANSPARENT = TMD_MODE_FT4 | TMD_MODE_SEMI_TRANSPARENT,
    TMD_MODE_FT3_SEMI_TRANSPARENT = TMD_MODE_FT3 | TMD_MODE_SEMI_TRANSPARENT,
    /* Ordering-table index wrap: the table has MAP_OT_DEPTH_LIMIT slots. */
    ORDERING_TABLE_INDEX_MASK = MAP_OT_DEPTH_LIMIT - 1
};

/* The clipping SDK returns EVECTOR pointers; NormalClip takes packed screen XY. */
#define CLIPPED_MAP_VERTEX(index) \
        (scene_display_sys.clip_result_vertices[index])
#define CLIPPED_MAP_XY(vertex) (*(long *)&(vertex)->sxy)

void render_enqueue_clipped_tmd_polygon(s32 vertex_count, SVECTOR *normal, u16 clut, u16 tpage,
                                        u32 mode, s32 depth_bias)
{
    EVECTOR *first;
    EVECTOR *second;
    EVECTOR *third;
    CVECTOR shade;
    CVECTOR first_color;
    u32 packet_code;
    EVECTOR **next;

    if (NormalClip(CLIPPED_MAP_XY(CLIPPED_MAP_VERTEX(0)),
                   CLIPPED_MAP_XY(CLIPPED_MAP_VERTEX(1)),
                   CLIPPED_MAP_XY(CLIPPED_MAP_VERTEX(2))) <= 0) {
        return;
    }
    NormalColorCol(normal, &map_textured_primitive_color, &shade);
    next = scene_display_sys.clip_result_vertices;
    first = *next++;
    packet_code = mode | TMD_MODE_GT3;
    DpqColor(&shade, first->sxyz.pad >> 1, &first_color);
    second = *next++;
    DpqColor(&shade, second->sxyz.pad >> 1, &second->rgb);

    vertex_count -= 2;
    while (vertex_count-- > 0) {
        GpuGT3 *packet;
        s32 depth;
        s32 summed_depth;

        third = *next++;
        DpqColor(&shade, third->sxyz.pad >> 1, &third->rgb);
        packet = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
        scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
        if (scene_display_sys.display_state.primitive_buffer->cursor >
            scene_display_sys.display_state.primitive_buffer->end) {
            return;
        }
        packet->packed.clut = clut;
        packet->packed.tpage = tpage;
        packet->packed.xy0 = CLIPPED_MAP_XY(first);
        packet->packed.xy1 = CLIPPED_MAP_XY(second);
        packet->packed.xy2 = CLIPPED_MAP_XY(third);
        *(u16 *) &packet->sdk.u0 = first->txuv;
        *(u16 *) &packet->sdk.u1 = second->txuv;
        *(u16 *) &packet->sdk.u2 = third->txuv;
        *(u32 *) &packet->packed.color0 = *(u32 *)&first_color;
        *(u32 *) &packet->packed.color1 = *(u32 *)&second->rgb;
        *(u32 *) &packet->packed.color2 = *(u32 *)&third->rgb;
        setlen(&packet->sdk, 9);
        packet->sdk.code = packet_code;
        summed_depth = first->sxyz.vz + second->sxyz.vz + third->sxyz.vz;
        depth = summed_depth / 12 + depth_bias;
        if (depth < 16) {
            depth = 16;
        }
        AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth & ORDERING_TABLE_INDEX_MASK],
                (void *)&packet->sdk);

        second = third;
    }
}

#define MAP_OUTSIDE_Y(delta) ((u32)(delta) + 511u >= 1023u)
#define MAP_OUTSIDE_X(delta) ((u32)(delta) + 1023u >= 2047u)

/* Faces are read through the packet cursor itself; retail keeps no copy. */
#define FT4_FACE ((TmdFt4 *)packet)
#define FT3_FACE ((TmdFt3 *)packet)

void render_enqueue_tmd_with_clipping(u16 object_index, s32 depth_bias,
                                      TmdPreparedAsset *prepared_asset)
{
    TmdPacketHeader header;
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    u8 *vertices;
    SVECTOR *original_vertices;
    u32 remaining;
    /* Unreferenced: the clipper writes clip_result_vertices instead, but this
     * array still occupies the retail frame below shade. */
    EVECTOR *clip_vertices[10];
    CVECTOR shade;
    ScreenVertex *va;
    ScreenVertex *vb;
    ScreenVertex *vc;
    ScreenVertex *vd;
    s32 dy0, dy1, dy2, dy3, dy4;
    s32 dx0, dx1, dx2, dx3, dx4;

    if (prepared_asset != NULL) {
        object = &prepared_asset->object;
        normals = TMD_SECTION(prepared_asset, object->normal_offset);
        scene_display_sys.current_tmd_vertices =
            (SVECTOR *)TMD_SECTION(prepared_asset, object->vertex_offset);
    } else {
        object = tmd_get_object(object_index);
        normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    }
    original_vertices = scene_display_sys.current_tmd_vertices;
    tmd_project_vertices_mark_clipped(object->vertex_count);
    if (prepared_asset != NULL) {
        packet = TMD_SECTION(prepared_asset, object->primitive_offset);
    } else {
        packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset,
                             object->primitive_offset);
    }
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        header.word = *(u32 *)packet;
        packet += TMD_PACKET_HEADER_BYTES;
        switch (header.bytes.mode & TMD_MODE_MASK) {
        case TMD_MODE_FT4:
        {
            s32 clipped_count;
            s32 depth;
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, FT4_FACE->vertex0);
            vb = TMD_VERTEX(vertices, FT4_FACE->vertex1);
            vc = TMD_VERTEX(vertices, FT4_FACE->vertex2);
            vd = TMD_VERTEX(vertices, FT4_FACE->vertex3);
            dy0 = va->y - vb->y;
            dy1 = vb->y - vd->y;
            dy2 = vd->y - vc->y;
            dy3 = vc->y - va->y;
            dy4 = vb->y - vc->y;
            dx0 = va->x - vb->x;
            dx1 = vb->x - vd->x;
            dx2 = vd->x - vc->x;
            dx3 = vc->x - va->x;
            dx4 = vb->x - vc->x;
            if (!((s16)(va->sz | vb->sz | vc->sz | vd->sz) == -1 ||
                  MAP_OUTSIDE_Y(dy0) || MAP_OUTSIDE_Y(dy1) ||
                  MAP_OUTSIDE_Y(dy2) || MAP_OUTSIDE_Y(dy3) ||
                  MAP_OUTSIDE_Y(dy4) || MAP_OUTSIDE_X(dx0) ||
                  MAP_OUTSIDE_X(dx1) || MAP_OUTSIDE_X(dx2) ||
                  MAP_OUTSIDE_X(dx3) || MAP_OUTSIDE_X(dx4))) {
                if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                    break;
                }
                prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
                scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
                if (scene_display_sys.display_state.primitive_buffer->cursor >
                    scene_display_sys.display_state.primitive_buffer->end) {
                    return;
                }
                prim->packed.clut = FT4_FACE->clut;
                prim->packed.tpage = FT4_FACE->tpage;
                prim->packed.xy0 = TMD_XY(va);
                prim->packed.xy1 = TMD_XY(vb);
                prim->packed.xy2 = TMD_XY(vc);
                prim->packed.xy3 = TMD_XY(vd);
                prim->packed.uv0 = FT4_FACE->uv0;
                prim->packed.uv1 = FT4_FACE->uv1;
                prim->packed.uv2 = FT4_FACE->uv2;
                prim->packed.uv3 = FT4_FACE->uv3;
                NormalColorCol(TMD_VECTOR(normals, FT4_FACE->normal),
                               &map_textured_primitive_color, &shade);
                DpqColor(&shade, va->depth_cue, &prim->packed.color0);
                DpqColor(&shade, vb->depth_cue, &prim->packed.color1);
                DpqColor(&shade, vc->depth_cue, &prim->packed.color2);
                DpqColor(&shade, vd->depth_cue, &prim->packed.color3);
                setlen(&prim->sdk, 12);
                prim->sdk.code = (header.bytes.mode & TMD_MODE_SEMI_TRANSPARENT) | TMD_MODE_GT4;
                depth = ((va->sz + vb->sz + vc->sz + vd->sz) >> 2) + depth_bias;
                if (depth < 16) {
                    depth = 16;
                }
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth & 0x1fff],
                        (void *)&prim->sdk);
            } else {
                clipped_count = Clip4FTP(TMD_VECTOR(original_vertices, FT4_FACE->vertex0),
                                         TMD_VECTOR(original_vertices, FT4_FACE->vertex1),
                                         TMD_VECTOR(original_vertices, FT4_FACE->vertex2),
                                         TMD_VECTOR(original_vertices, FT4_FACE->vertex3),
                                         (short *)&FT4_FACE->uv0,
                                         (short *)&FT4_FACE->uv1,
                                         (short *)&FT4_FACE->uv2,
                                         (short *)&FT4_FACE->uv3,
                                         scene_display_sys.clip_result_vertices);
                if (clipped_count >= 3) {
                    render_enqueue_clipped_tmd_polygon(clipped_count,
                                   TMD_VECTOR(normals, FT4_FACE->normal),
                                   FT4_FACE->clut, FT4_FACE->tpage,
                                   header.bytes.mode & TMD_MODE_SEMI_TRANSPARENT, depth_bias);
                }
            }
            break;
        }
        case TMD_MODE_FT3:
        {
            s32 clipped_count;
            s32 depth;
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, FT3_FACE->vertex0);
            vb = TMD_VERTEX(vertices, FT3_FACE->vertex1);
            vc = TMD_VERTEX(vertices, FT3_FACE->vertex2);
            dy0 = va->y - vb->y;
            dy1 = vb->y - vc->y;
            dy2 = vc->y - va->y;
            dx0 = va->x - vb->x;
            dx1 = vb->x - vc->x;
            dx2 = vc->x - va->x;
            if (!((s16)(va->sz | vb->sz | vc->sz) == -1 ||
                  MAP_OUTSIDE_Y(dy0) || MAP_OUTSIDE_Y(dy1) ||
                  MAP_OUTSIDE_Y(dy2) || MAP_OUTSIDE_X(dx0) ||
                  MAP_OUTSIDE_X(dx1) || MAP_OUTSIDE_X(dx2))) {
                if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                    break;
                }
                prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
                scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
                if (scene_display_sys.display_state.primitive_buffer->cursor >
                    scene_display_sys.display_state.primitive_buffer->end) {
                    return;
                }
                prim->packed.clut = FT3_FACE->clut;
                prim->packed.tpage = FT3_FACE->tpage;
                prim->packed.xy0 = TMD_XY(va);
                prim->packed.xy1 = TMD_XY(vb);
                prim->packed.xy2 = TMD_XY(vc);
                prim->packed.uv0 = FT3_FACE->uv0;
                prim->packed.uv1 = FT3_FACE->uv1;
                prim->packed.uv2 = FT3_FACE->uv2;
                NormalColorCol(TMD_VECTOR(normals, FT3_FACE->normal),
                               &map_textured_primitive_color, &shade);
                DpqColor(&shade, va->depth_cue, &prim->packed.color0);
                DpqColor(&shade, vb->depth_cue, &prim->packed.color1);
                DpqColor(&shade, vc->depth_cue, &prim->packed.color2);
                setlen(&prim->sdk, 9);
                prim->sdk.code = (header.bytes.mode & TMD_MODE_SEMI_TRANSPARENT) | TMD_MODE_GT3;
                depth = (va->sz + vb->sz + vc->sz) / 3 + depth_bias;
                if (depth < 16) {
                    depth = 16;
                }
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth & 0x1fff],
                        (void *)&prim->sdk);
            } else {
                clipped_count = Clip3FTP(TMD_VECTOR(original_vertices, FT3_FACE->vertex0),
                                         TMD_VECTOR(original_vertices, FT3_FACE->vertex1),
                                         TMD_VECTOR(original_vertices, FT3_FACE->vertex2),
                                         (short *)&FT3_FACE->uv0,
                                         (short *)&FT3_FACE->uv1,
                                         (short *)&FT3_FACE->uv2,
                                         scene_display_sys.clip_result_vertices);
                if (clipped_count >= 3) {
                    render_enqueue_clipped_tmd_polygon(clipped_count,
                                   TMD_VECTOR(normals, FT3_FACE->normal),
                                   FT3_FACE->clut, FT3_FACE->tpage,
                                   header.bytes.mode & TMD_MODE_SEMI_TRANSPARENT, depth_bias);
                }
            }
            break;
        }
        }
        packet += header.bytes.input_length * TMD_WORD_BYTES;
    }
}

#undef FT4_FACE
#undef FT3_FACE

/* The packet word is read bytewise and as signed halves through its address. */
#define WORD_BYTE(n) (((u8 *)&packet_word)[n])
#define WORD_HALF(n) (((s16 *)&packet_word)[n])

#define SUBDIVIDE_CORNER(corner, half) do { \
            SVECTOR *vertex = (SVECTOR *)(base + source->vertex_offset + WORD_HALF(half)); \
            *(u32 *)&(corner).vx = *(u32 *)&vertex->vx; \
            *(u32 *)&(corner).vz = *(u32 *)&vertex->vz; \
} while (0)
/* The last corner forms its vertex address in its own contour and copies the vertex after it; the earlier corners copy inside theirs. */
#define SUBDIVIDE_LAST_CORNER(corner, half) { \
            SVECTOR *vertex; \
            do { \
                vertex = (SVECTOR *)(base + source->vertex_offset + WORD_HALF(half)); \
            } while (0); \
            *(u32 *)&(corner).vx = *(u32 *)&vertex->vx; \
            *(u32 *)&(corner).vz = *(u32 *)&vertex->vz; \
}
#define SUBDIVIDE_MIDPOINT(lhs, rhs) { \
            midpoint_end->vx = ((lhs).vx + (rhs).vx) >> 1; \
            midpoint_end->vy = ((lhs).vy + (rhs).vy) >> 1; \
            midpoint_end->vz = ((lhs).vz + (rhs).vz) >> 1; \
            midpoint_end++; \
}
#define SUBDIVIDE_UV(dst, lhs, rhs) { \
            (dst).parts.uv.v = ((lhs).parts.uv.v + (rhs).parts.uv.v) >> 1; \
            (dst).parts.uv.u = ((lhs).parts.uv.u + (rhs).parts.uv.u) >> 1; \
}
#define SUBDIVIDE_INDEX(n) ((count + (n)) << 3)
#define SUBDIVIDE_WRITE_UV(offset, value) { \
            out[offset] = (value).parts.uv.u; \
            out[(offset) + 1] = (value).parts.uv.v; \
}
#define SUBDIVIDE_WRITE_INDEX(offset, value) { \
            WORD_HALF(((offset) >> 1) & 1) = (value); \
            out[offset] = WORD_BYTE((offset) & 3); \
            out[(offset) + 1] = WORD_BYTE(((offset) & 3) + 1); \
}
#define SUBDIVIDE_WRITE_INDEX_WORD(offset, lo, hi) { \
            WORD_HALF(0) = (lo); \
            WORD_HALF(1) = (hi); \
            out[offset] = WORD_BYTE(0); \
            out[(offset) + 1] = WORD_BYTE(1); \
            out[(offset) + 2] = WORD_BYTE(2); \
            out[(offset) + 3] = WORD_BYTE(3); \
}
#define SUBDIVIDE_NEXT_PACKET() do { \
            packet_word = *(u32 *)packet; \
            packet += (WORD_BYTE(1) + 1) * TMD_WORD_BYTES; \
} while (0)

void tmd_prepare_subdivided_object(TmdHeader *asset, s32 object_index, u8 *out)
{
    SVECTOR corners[4];
    TmdFt4TexWords tex;
    SVECTOR midpoints[128];
    u32 packet_word;
    u8 *base;
    u32 midpoint_count;
    TmdObject *source;
    TmdObject *target;
    u32 output_bytes;
    u32 remaining;
    TmdTexWord uv0, uv1, uv2, uv3, uv4;
    u8 *packet;
    SVECTOR *midpoint_end;
    u32 count;
    u32 source_vertex_count;

    midpoint_count = 0;
    output_bytes = 0;
    midpoint_end = midpoints;
    out += TMD_HEADER_BYTES;
    target = (TmdObject *)out;
    base = (u8 *)asset + TMD_HEADER_BYTES;
    source = (TmdObject *)base + object_index;
    out += sizeof(TmdObject);
    target->primitive_offset = sizeof(TmdObject);
    target->primitive_count = source->primitive_count;
    packet = base + source->primitive_offset;
    remaining = source->primitive_count;
    while (--remaining != (u32)-1) {
        /* Retail stores the header word twice before testing its mode. */
        packet_word = *(u32 *)packet;
        packet_word = *(u32 *)packet;
        if (WORD_BYTE(3) == TMD_MODE_FT4 || WORD_BYTE(3) == TMD_MODE_FT4_SEMI_TRANSPARENT) {
            resource_copy_words((u32 *)out, (u32 *)packet, 8);
            packet_word = *(u32 *)(packet + 20);
            SUBDIVIDE_CORNER(corners[0], 1);
            packet_word = *(u32 *)(packet + 24);
            SUBDIVIDE_CORNER(corners[1], 0);
            SUBDIVIDE_CORNER(corners[2], 1);
            packet_word = *(u32 *)(packet + 28);
            SUBDIVIDE_LAST_CORNER(corners[3], 0);
            SUBDIVIDE_MIDPOINT(corners[0], corners[1]);
            SUBDIVIDE_MIDPOINT(corners[0], corners[2]);
            SUBDIVIDE_MIDPOINT(corners[0], corners[3]);
            SUBDIVIDE_MIDPOINT(corners[2], corners[3]);
            SUBDIVIDE_MIDPOINT(corners[1], corners[3]);
            resource_copy_words((u32 *)&tex, (u32 *)(packet + 4), 4);
            SUBDIVIDE_UV(uv0, tex.uv0, tex.uv1);
            SUBDIVIDE_UV(uv1, tex.uv0, tex.uv2);
            SUBDIVIDE_UV(uv2, tex.uv0, tex.uv3);
            SUBDIVIDE_UV(uv3, tex.uv2, tex.uv3);
            SUBDIVIDE_UV(uv4, tex.uv1, tex.uv3);
            count = midpoint_count + source->vertex_count;
            SUBDIVIDE_WRITE_UV(8, uv0);
            SUBDIVIDE_WRITE_UV(12, uv1);
            SUBDIVIDE_WRITE_UV(16, uv2);
            WORD_HALF(0) = SUBDIVIDE_INDEX(0);
            WORD_HALF(1) = SUBDIVIDE_INDEX(1);
            *(u32 *)(out + 24) = packet_word;
            WORD_HALF(0) = SUBDIVIDE_INDEX(2);
            *(u32 *)(out + 28) = packet_word;
            out += 32;
            resource_copy_words((u32 *)out, (u32 *)packet, 8);
            SUBDIVIDE_WRITE_UV(4, uv0);
            SUBDIVIDE_WRITE_UV(12, uv2);
            SUBDIVIDE_WRITE_UV(16, uv4);
            SUBDIVIDE_WRITE_INDEX(22, SUBDIVIDE_INDEX(0));
            SUBDIVIDE_WRITE_INDEX(26, SUBDIVIDE_INDEX(2));
            SUBDIVIDE_WRITE_INDEX(28, SUBDIVIDE_INDEX(4));
            out += 32;
            resource_copy_words((u32 *)out, (u32 *)packet, 8);
            SUBDIVIDE_WRITE_UV(4, uv1);
            SUBDIVIDE_WRITE_UV(8, uv2);
            SUBDIVIDE_WRITE_UV(16, uv3);
            SUBDIVIDE_WRITE_INDEX(22, SUBDIVIDE_INDEX(1));
            SUBDIVIDE_WRITE_INDEX(24, SUBDIVIDE_INDEX(2));
            SUBDIVIDE_WRITE_INDEX(28, SUBDIVIDE_INDEX(3));
            out += 32;
            resource_copy_words((u32 *)out, (u32 *)packet, 8);
            SUBDIVIDE_WRITE_UV(4, uv2);
            SUBDIVIDE_WRITE_UV(8, uv4);
            SUBDIVIDE_WRITE_UV(12, uv3);
            SUBDIVIDE_WRITE_INDEX(22, SUBDIVIDE_INDEX(2));
            SUBDIVIDE_WRITE_INDEX_WORD(24, SUBDIVIDE_INDEX(4), SUBDIVIDE_INDEX(3));
            out += 32;
            output_bytes += 128;
            midpoint_count += 5;
            target->primitive_count += 3;
        } else if (WORD_BYTE(3) == TMD_MODE_FT3 || WORD_BYTE(3) == TMD_MODE_FT3_SEMI_TRANSPARENT) {
            resource_copy_words((u32 *)out, (u32 *)packet, 6);
            packet_word = *(u32 *)(packet + 16);
            SUBDIVIDE_CORNER(corners[0], 1);
            packet_word = *(u32 *)(packet + 20);
            SUBDIVIDE_CORNER(corners[1], 0);
            SUBDIVIDE_LAST_CORNER(corners[2], 1);
            SUBDIVIDE_MIDPOINT(corners[0], corners[1]);
            SUBDIVIDE_MIDPOINT(corners[0], corners[2]);
            SUBDIVIDE_MIDPOINT(corners[1], corners[2]);
            resource_copy_words((u32 *)&tex, (u32 *)(packet + 4), 3);
            SUBDIVIDE_UV(uv0, tex.uv0, tex.uv1);
            SUBDIVIDE_UV(uv1, tex.uv0, tex.uv2);
            SUBDIVIDE_UV(uv2, tex.uv1, tex.uv2);
            count = midpoint_count + source->vertex_count;
            SUBDIVIDE_WRITE_UV(8, uv0);
            SUBDIVIDE_WRITE_UV(12, uv1);
            SUBDIVIDE_WRITE_INDEX_WORD(20, SUBDIVIDE_INDEX(0), SUBDIVIDE_INDEX(1));
            out += 24;
            resource_copy_words((u32 *)out, (u32 *)packet, 6);
            SUBDIVIDE_WRITE_UV(4, uv0);
            SUBDIVIDE_WRITE_UV(12, uv2);
            SUBDIVIDE_WRITE_INDEX(18, SUBDIVIDE_INDEX(0));
            SUBDIVIDE_WRITE_INDEX(22, SUBDIVIDE_INDEX(2));
            out += 24;
            resource_copy_words((u32 *)out, (u32 *)packet, 6);
            SUBDIVIDE_WRITE_UV(4, uv1);
            SUBDIVIDE_WRITE_UV(8, uv2);
            SUBDIVIDE_WRITE_INDEX(18, SUBDIVIDE_INDEX(1));
            SUBDIVIDE_WRITE_INDEX(20, SUBDIVIDE_INDEX(2));
            out += 24;
            resource_copy_words((u32 *)out, (u32 *)packet, 6);
            SUBDIVIDE_WRITE_UV(4, uv0);
            SUBDIVIDE_WRITE_UV(8, uv2);
            SUBDIVIDE_WRITE_UV(12, uv1);
            SUBDIVIDE_WRITE_INDEX(18, SUBDIVIDE_INDEX(0));
            SUBDIVIDE_WRITE_INDEX_WORD(20, SUBDIVIDE_INDEX(2), SUBDIVIDE_INDEX(1));
            out += 24;
            output_bytes += 96;
            midpoint_count += 3;
            target->primitive_count += 3;
        } else {
            count = WORD_BYTE(1) + 1;
            resource_copy_words((u32 *)out, (u32 *)packet, count);
            count <<= 2;
            out += count;
            output_bytes += count;
        }
        SUBDIVIDE_NEXT_PACKET();
    }
    target->vertex_offset = output_bytes + target->primitive_offset;
    target->vertex_count = midpoint_count + source->vertex_count;
    source_vertex_count = source->vertex_count;
    resource_copy_words((u32 *)out, (u32 *)(base + source->vertex_offset),
                        source_vertex_count * 2);
    output_bytes = source_vertex_count * sizeof(SVECTOR);
    out += output_bytes;
    resource_copy_words((u32 *)out, (u32 *)midpoints, midpoint_count * 2);
    output_bytes += midpoint_count * sizeof(SVECTOR);
    target->normal_offset = output_bytes + target->vertex_offset;
    target->normal_count = source->normal_count;
    resource_copy_words((u32 *)(out + midpoint_count * sizeof(SVECTOR)),
                        (u32 *)(base + source->normal_offset), source->normal_count * 2);
}

#undef WORD_BYTE
#undef WORD_HALF
#undef SUBDIVIDE_CORNER
#undef SUBDIVIDE_LAST_CORNER
#undef SUBDIVIDE_MIDPOINT
#undef SUBDIVIDE_UV
#undef SUBDIVIDE_INDEX
#undef SUBDIVIDE_WRITE_UV
#undef SUBDIVIDE_WRITE_INDEX
#undef SUBDIVIDE_WRITE_INDEX_WORD
#undef SUBDIVIDE_NEXT_PACKET
