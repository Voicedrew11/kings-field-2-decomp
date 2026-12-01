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
    POLY_GT4_WORDS = 0x0c,
    POLY_GT3_WORDS = 0x09
};

void render_enqueue_blended_tmd(u16 object_index, s32 depth_bias,
                                KF_ENUM_PARAM(RenderQueueMode, s32) render_mode)
{
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    u32 remaining;
    u16 blend_bits = KF_ENUM_ENCODE(u16, render_mode) << 5;

    object = tmd_get_object(object_index);
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        TmdPacketHeader header;
        u8 mode;
        TmdPrimitive *face;
        ScreenVertex *va;
        ScreenVertex *vb;
        ScreenVertex *vc;
        ScreenVertex *vd;
        s32 depth;
        s32 average;

        header.word = *(u32 *)packet;
        mode = header.word >> 24;
        packet += TMD_PACKET_HEADER_BYTES;
        face = (TmdPrimitive *)packet;
        switch (mode & TMD_MODE_MASK) {
        case TMD_MODE_FT3:
        {
            POLY_FT3 *prim;

            va = TMD_VERTEX(vertices, face->ft3.vertex0);
            vb = TMD_VERTEX(vertices, face->ft3.vertex1);
            vc = TMD_VERTEX(vertices, face->ft3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (POLY_FT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft3.clut;
            prim->tpage = (face->ft3.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(u16 *) &prim->u0 = face->ft3.uv0;
            *(u16 *) &prim->u1 = face->ft3.uv1;
            *(u16 *) &prim->u2 = face->ft3.uv2;
            NormalColorDpq(TMD_VECTOR(normals, face->ft3.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue) / 3,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 7);
            prim->code = TMD_MODE_FT3 | TMD_MODE_SEMI_TRANSPARENT;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        case TMD_MODE_GT3:
        {
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, face->gt3.vertex0);
            vb = TMD_VERTEX(vertices, face->gt3.vertex1);
            vc = TMD_VERTEX(vertices, face->gt3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt3.clut;
            prim->packed.tpage = (face->gt3.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->gt3.uv0;
            prim->packed.uv1 = face->gt3.uv1;
            prim->packed.uv2 = face->gt3.uv2;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt3.normal0),
                            TMD_VECTOR(normals, face->gt3.normal1),
                            TMD_VECTOR(normals, face->gt3.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            setlen(&prim->sdk, 9);
            prim->sdk.code = TMD_MODE_GT3 | TMD_MODE_SEMI_TRANSPARENT;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_GT4:
        {
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, face->gt4.vertex0);
            vb = TMD_VERTEX(vertices, face->gt4.vertex1);
            vc = TMD_VERTEX(vertices, face->gt4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->gt4.vertex3);
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt4.clut;
            prim->packed.tpage = (face->gt4.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->gt4.uv0;
            prim->packed.uv1 = face->gt4.uv1;
            prim->packed.uv2 = face->gt4.uv2;
            prim->packed.uv3 = face->gt4.uv3;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt4.normal0),
                            TMD_VECTOR(normals, face->gt4.normal1),
                            TMD_VECTOR(normals, face->gt4.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            NormalColorDpq(TMD_VECTOR(normals, face->gt4.normal3),
                           &map_textured_primitive_color, va->depth_cue,
                           &prim->packed.color3);
            setlen(&prim->sdk, 12);
            prim->sdk.code = TMD_MODE_GT4 | TMD_MODE_SEMI_TRANSPARENT;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_FT4:
        {
            POLY_FT4 *prim;

            va = TMD_VERTEX(vertices, face->ft4.vertex0);
            vb = TMD_VERTEX(vertices, face->ft4.vertex1);
            vc = TMD_VERTEX(vertices, face->ft4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->ft4.vertex3);
            prim = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft4.clut;
            prim->tpage = (face->ft4.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_bits;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(long *) &prim->x3 = TMD_XY(vd);
            *(u16 *) &prim->u0 = face->ft4.uv0;
            *(u16 *) &prim->u1 = face->ft4.uv1;
            *(u16 *) &prim->u2 = face->ft4.uv2;
            *(u16 *) &prim->u3 = face->ft4.uv3;
            NormalColorDpq(TMD_VECTOR(normals, face->ft4.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue + vd->depth_cue) >> 2,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 9);
            prim->code = TMD_MODE_FT4 | TMD_MODE_SEMI_TRANSPARENT;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        }
        packet += TMD_PACKET_BODY_BYTES(header.word);
    }
}

void render_enqueue_textured_tmd(u16 object_index, s32 depth_bias)
{
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    TmdPacketHeader header;
    u32 remaining;

    object = tmd_get_object(object_index);
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        s32 mode;
        TmdPrimitive *face;
        ScreenVertex *va;
        ScreenVertex *vb;
        ScreenVertex *vc;
        ScreenVertex *vd;
        s32 depth;
        s32 average;

        header.word = *(u32 *)packet;
        mode = header.word >> 24;
        packet += TMD_PACKET_HEADER_BYTES;
        face = (TmdPrimitive *)packet;
        switch (mode & TMD_MODE_MASK) {
        case TMD_MODE_FT3:
        {
            POLY_FT3 *prim;

            va = TMD_VERTEX(vertices, face->ft3.vertex0);
            vb = TMD_VERTEX(vertices, face->ft3.vertex1);
            vc = TMD_VERTEX(vertices, face->ft3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (POLY_FT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft3.clut;
            prim->tpage = face->ft3.tpage;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(u16 *) &prim->u0 = face->ft3.uv0;
            *(u16 *) &prim->u1 = face->ft3.uv1;
            *(u16 *) &prim->u2 = face->ft3.uv2;
            NormalColorDpq(TMD_VECTOR(normals, face->ft3.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue) / 3,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 7);
            prim->code = mode;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        case TMD_MODE_GT3:
        {
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, face->gt3.vertex0);
            vb = TMD_VERTEX(vertices, face->gt3.vertex1);
            vc = TMD_VERTEX(vertices, face->gt3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt3.clut;
            prim->packed.tpage = face->gt3.tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->gt3.uv0;
            prim->packed.uv1 = face->gt3.uv1;
            prim->packed.uv2 = face->gt3.uv2;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt3.normal0),
                            TMD_VECTOR(normals, face->gt3.normal1),
                            TMD_VECTOR(normals, face->gt3.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            setlen(&prim->sdk, 9);
            prim->sdk.code = mode;
            depth = (va->sz + vb->sz + vc->sz) / 3;
            if (depth <= 0) {
                break;
            }
            depth += depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_GT4:
        {
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, face->gt4.vertex0);
            vb = TMD_VERTEX(vertices, face->gt4.vertex1);
            vc = TMD_VERTEX(vertices, face->gt4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->gt4.vertex3);
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt4.clut;
            prim->packed.tpage = face->gt4.tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->gt4.uv0;
            prim->packed.uv1 = face->gt4.uv1;
            prim->packed.uv2 = face->gt4.uv2;
            prim->packed.uv3 = face->gt4.uv3;
            NormalColorDpq3(TMD_VECTOR(normals, face->gt4.normal0),
                            TMD_VECTOR(normals, face->gt4.normal1),
                            TMD_VECTOR(normals, face->gt4.normal2),
                            &map_textured_primitive_color, va->depth_cue,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            NormalColorDpq(TMD_VECTOR(normals, face->gt4.normal3),
                           &map_textured_primitive_color, va->depth_cue,
                           &prim->packed.color3);
            setlen(&prim->sdk, 12);
            prim->sdk.code = mode;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_FT4:
        {
            POLY_FT4 *prim;

            va = TMD_VERTEX(vertices, face->ft4.vertex0);
            vb = TMD_VERTEX(vertices, face->ft4.vertex1);
            vc = TMD_VERTEX(vertices, face->ft4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->ft4.vertex3);
            prim = (POLY_FT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_FT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->clut = face->ft4.clut;
            prim->tpage = face->ft4.tpage;
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(long *) &prim->x3 = TMD_XY(vd);
            *(u16 *) &prim->u0 = face->ft4.uv0;
            *(u16 *) &prim->u1 = face->ft4.uv1;
            *(u16 *) &prim->u2 = face->ft4.uv2;
            *(u16 *) &prim->u3 = face->ft4.uv3;
            NormalColorDpq(TMD_VECTOR(normals, face->ft4.normal),
                           &map_textured_primitive_color,
                           (va->depth_cue + vb->depth_cue + vc->depth_cue + vd->depth_cue) >> 2,
                           (CVECTOR *)&prim->r0);
            setlen(prim, 9);
            prim->code = mode;
            average = (va->sz + vb->sz + vc->sz + vd->sz) >> 2;
            if (average <= 0) {
                break;
            }
            depth = average + depth_bias;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth], (void *)prim);
            }
            break;
        }
        }
        packet += TMD_PACKET_BODY_BYTES(header.word);
    }
}

void render_enqueue_tmd_fixed_depth(u16 object_index, s32 blend_mode, s32 fixed_depth)
{
    TmdObject *object;
    u8 *normals;
    u8 *packet;
    u32 remaining;

    object = tmd_get_object(object_index);
    blend_mode <<= 5;
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;
        TmdPacketHeader header;
        u8 mode;
        TmdPrimitive *face;
        ScreenVertex *va;
        ScreenVertex *vb;
        ScreenVertex *vc;
        ScreenVertex *vd;
        s32 depth_index;

        header.word = *(u32 *)packet;
        mode = header.word >> 24;
        packet += TMD_PACKET_HEADER_BYTES;
        face = (TmdPrimitive *)packet;
        switch (mode & TMD_MODE_MASK) {
        case TMD_MODE_GT3:
        {
            GpuGT3 *prim;

            va = TMD_VERTEX(vertices, face->gt3.vertex0);
            vb = TMD_VERTEX(vertices, face->gt3.vertex1);
            vc = TMD_VERTEX(vertices, face->gt3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt3.clut;
            prim->packed.tpage = (face->gt3.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_mode;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->gt3.uv0;
            prim->packed.uv1 = face->gt3.uv1;
            prim->packed.uv2 = face->gt3.uv2;
            NormalColorCol3(TMD_VECTOR(normals, face->gt3.normal0),
                            TMD_VECTOR(normals, face->gt3.normal1),
                            TMD_VECTOR(normals, face->gt3.normal2),
                            &map_textured_primitive_color,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            setlen(&prim->sdk, 9);
            prim->sdk.code = (mode & TMD_MODE_SEMI_TRANSPARENT) | TMD_MODE_GT3;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_GT4:
        {
            GpuGT4 *prim;

            va = TMD_VERTEX(vertices, face->gt4.vertex0);
            vb = TMD_VERTEX(vertices, face->gt4.vertex1);
            vc = TMD_VERTEX(vertices, face->gt4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->gt4.vertex3);
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->gt4.clut;
            prim->packed.tpage = (face->gt4.tpage & GPU_TPAGE_WITHOUT_ABR) | blend_mode;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->gt4.uv0;
            prim->packed.uv1 = face->gt4.uv1;
            prim->packed.uv2 = face->gt4.uv2;
            prim->packed.uv3 = face->gt4.uv3;
            NormalColorCol3(TMD_VECTOR(normals, face->gt4.normal0),
                            TMD_VECTOR(normals, face->gt4.normal1),
                            TMD_VECTOR(normals, face->gt4.normal2),
                            &map_textured_primitive_color,
                            &prim->packed.color0, &prim->packed.color1,
                            &prim->packed.color2);
            NormalColorCol(TMD_VECTOR(normals, face->gt4.normal3),
                           &map_textured_primitive_color,
                           &prim->packed.color3);
            setlen(&prim->sdk, 12);
            prim->sdk.code = (mode & TMD_MODE_SEMI_TRANSPARENT) | TMD_MODE_GT4;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_G3:
        {
            POLY_G3 *prim;

            va = TMD_VERTEX(vertices, face->g3.vertex0);
            vb = TMD_VERTEX(vertices, face->g3.vertex1);
            vc = TMD_VERTEX(vertices, face->g3.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (POLY_G3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_G3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            NormalColorCol3(TMD_VECTOR(normals, face->g3.normal0),
                            TMD_VECTOR(normals, face->g3.normal1),
                            TMD_VECTOR(normals, face->g3.normal2),
                            &face->g3.color,
                            (CVECTOR *)&prim->r0, (CVECTOR *)&prim->r1,
                            (CVECTOR *)&prim->r2);
            setlen(prim, 6);
            prim->code = TMD_MODE_G3;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)prim);
            }
            break;
        }
        case TMD_MODE_G4:
        {
            POLY_G4 *prim;

            va = TMD_VERTEX(vertices, face->g4.vertex0);
            vb = TMD_VERTEX(vertices, face->g4.vertex1);
            vc = TMD_VERTEX(vertices, face->g4.vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            vd = TMD_VERTEX(vertices, face->g4.vertex3);
            prim = (POLY_G4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_G4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            *(long *) &prim->x0 = TMD_XY(va);
            *(long *) &prim->x1 = TMD_XY(vb);
            *(long *) &prim->x2 = TMD_XY(vc);
            *(long *) &prim->x3 = TMD_XY(vd);
            NormalColorCol3(TMD_VECTOR(normals, face->g4.normal0),
                            TMD_VECTOR(normals, face->g4.normal1),
                            TMD_VECTOR(normals, face->g4.normal2),
                            &face->g4.color,
                            (CVECTOR *)&prim->r0, (CVECTOR *)&prim->r1,
                            (CVECTOR *)&prim->r2);
            NormalColorCol(TMD_VECTOR(normals, face->g4.normal3),
                           &face->g4.color,
                           (CVECTOR *)&prim->r3);
            setlen(prim, 8);
            prim->code = TMD_MODE_G4;
            depth_index = (s16)fixed_depth;
            if (depth_index > 0 && (u32)depth_index < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth_index],
                        (void *)prim);
            }
            break;
        }
        }
        packet += TMD_PACKET_BODY_BYTES(header.word);
    }
}

void render_enqueue_map(u16 object_index)
{
    TmdObject *object;
    TmdPacketHeader header;
    u8 *normals;
    u8 *packet;
    u32 remaining;
    CVECTOR shade;
    ScreenVertex *va;
    ScreenVertex *vb;
    ScreenVertex *vc;
    ScreenVertex *vd;

    object = tmd_get_object(object_index);
    normals = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->normal_offset);
    tmd_project_vertices_with_fog(object->vertex_count);
    packet = TMD_SECTION(scene_display_sys.tmd_state.current_asset, object->primitive_offset);
    remaining = object->primitive_count;
    while (remaining-- != 0) {
        u8 *vertices = (u8 *)scene_display_sys.tmd_projected_vertices;

        header.word = *(u32 *)packet;
        packet += TMD_PACKET_HEADER_BYTES;
        switch (header.bytes.mode & TMD_MODE_MASK) {
        case TMD_MODE_FT4:
        {
            TmdFt4 *face = (TmdFt4 *)packet;
            GpuGT4 *prim;
            s32 depth;

            va = TMD_VERTEX(vertices, face->vertex0);
            vb = TMD_VERTEX(vertices, face->vertex1);
            vc = TMD_VERTEX(vertices, face->vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT4 *)scene_display_sys.display_state.primitive_buffer->cursor;
            vd = TMD_VERTEX(vertices, face->vertex3);
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT4);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->clut;
            prim->packed.tpage = face->tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.xy3 = TMD_XY(vd);
            prim->packed.uv0 = face->uv0;
            prim->packed.uv1 = face->uv1;
            prim->packed.uv2 = face->uv2;
            prim->packed.uv3 = face->uv3;
            NormalColorCol(TMD_VECTOR(normals, face->normal),
                           &map_textured_primitive_color, &shade);
            DpqColor(&shade, va->depth_cue, &prim->packed.color0);
            DpqColor(&shade, vb->depth_cue, &prim->packed.color1);
            DpqColor(&shade, vc->depth_cue, &prim->packed.color2);
            DpqColor(&shade, vd->depth_cue, &prim->packed.color3);
            setlen(&prim->sdk, POLY_GT4_WORDS);
            prim->sdk.code = header.bytes.mode | TMD_MODE_GT4;
            depth = ((va->sz + vb->sz + vc->sz + vd->sz) >> 2) +
                MAP_OT_DEPTH_BIAS;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth],
                        (void *)&prim->sdk);
            }
            break;
        }
        case TMD_MODE_FT3:
        {
            TmdFt3 *face = (TmdFt3 *)packet;
            GpuGT3 *prim;
            s32 depth;

            va = TMD_VERTEX(vertices, face->vertex0);
            vb = TMD_VERTEX(vertices, face->vertex1);
            vc = TMD_VERTEX(vertices, face->vertex2);
            if (NormalClip(TMD_XY(va), TMD_XY(vb), TMD_XY(vc)) <= 0) {
                break;
            }
            prim = (GpuGT3 *)scene_display_sys.display_state.primitive_buffer->cursor;
            scene_display_sys.display_state.primitive_buffer->cursor += sizeof(POLY_GT3);
            if (scene_display_sys.display_state.primitive_buffer->cursor >
                scene_display_sys.display_state.primitive_buffer->end) {
                return;
            }
            prim->packed.clut = face->clut;
            prim->packed.tpage = face->tpage;
            prim->packed.xy0 = TMD_XY(va);
            prim->packed.xy1 = TMD_XY(vb);
            prim->packed.xy2 = TMD_XY(vc);
            prim->packed.uv0 = face->uv0;
            prim->packed.uv1 = face->uv1;
            prim->packed.uv2 = face->uv2;
            NormalColorCol(TMD_VECTOR(normals, face->normal),
                           &map_textured_primitive_color, &shade);
            DpqColor(&shade, va->depth_cue, &prim->packed.color0);
            DpqColor(&shade, vb->depth_cue, &prim->packed.color1);
            DpqColor(&shade, vc->depth_cue, &prim->packed.color2);
            setlen(&prim->sdk, POLY_GT3_WORDS);
            prim->sdk.code = header.bytes.mode | TMD_MODE_GT3;
            depth = (va->sz + vb->sz + vc->sz) / 3 + MAP_OT_DEPTH_BIAS;
            if ((u32)depth < MAP_OT_DEPTH_LIMIT) {
                AddPrim((void *)&scene_display_sys.display_state.ordering_table[depth],
                        (void *)&prim->sdk);
            }
            break;
        }
        }
        packet += header.bytes.input_length * TMD_WORD_BYTES;
    }
}
