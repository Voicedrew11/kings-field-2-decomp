#include <kf/game/graphics.h>
#include <kf/game/tmd.h>
#include <kf/game/tmd_packets.h>
#include <kf/lib/types.h>
#include <psyq/sdk.h>

enum {
    POLY_GT4_WORDS = 0x0c,
    POLY_GT3_WORDS = 0x09
};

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
