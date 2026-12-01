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
