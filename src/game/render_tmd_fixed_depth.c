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
