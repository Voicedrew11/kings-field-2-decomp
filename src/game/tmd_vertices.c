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
    /* Fog near distances carry this flag above the 15-bit distance. */
    FOG_NEAR_FLAG = 0x8000,
    /* GTE FLAG bit 12: IR0 (depth-cue factor) saturated. A projected vertex
     * is kept only when this is the sole flag set. */
    GTE_FLAG_IR0_SATURATED = 0x1000,
    TMD_DEPTH_SHIFT = 2
};

void tmd_prepare_primitive_indices(TmdHeader *tmd)
{
    TmdObject *object;
    u8 *packet;
    TmdPrimitive *primitive;
    u32 objects_left;
    u32 primitives_left;
    TmdPacketHeader header;

    objects_left = tmd->object_count;
    object = TMD_OBJECTS(tmd);
    while (--objects_left != (u32)-1) {
        primitives_left = object->primitive_count;
        packet = TMD_SECTION(tmd, object->primitive_offset);
        while (--primitives_left != (u32)-1) {
            primitive = (TmdPrimitive *)TMD_PACKET_BODY(packet);
            header.word = *(u32 *)packet;
            packet = (u8 *)primitive + header.bytes.input_length * TMD_WORD_BYTES;
            switch (tmd_packet_kind(header.word)) {
            case TMD_MODE_F3:
            {
                primitive->f3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f3.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_G3:
            {
                primitive->g3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g3.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_FT3:
            {
                primitive->ft3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft3.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_GT3:
            {
                primitive->gt3.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt3.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_F4:
            {
                primitive->f4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->f4.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_G4:
            {
                primitive->g4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->g4.normal3 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_FT4:
            {
                primitive->ft4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->ft4.normal <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            case TMD_MODE_GT4:
            {
                primitive->gt4.vertex0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.vertex1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.vertex2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.vertex3 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal0 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal1 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal2 <<= TMD_VECTOR_OFFSET_SHIFT;
                primitive->gt4.normal3 <<= TMD_VECTOR_OFFSET_SHIFT;
                break;
            }
            }
        }
        object++;
    }
}

void tmd_register(u16 slot, TmdHeader *tmd)
{
    scene_display_sys.tmd_state.current_asset = scene_display_sys.tmd_state.slots[slot] = tmd;
    tmd_prepare_primitive_indices(tmd);
}

void tmd_set_slot(u16 slot, TmdHeader *tmd)
{
    scene_display_sys.tmd_state.slots[slot] = tmd;
}

/* Left empty in retail. */
void tmd_release_slot(void)
{
}

void tmd_project_vertices_with_fog(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    long perspective;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    remaining = count;
    if (scene_display_sys.render_grid.fog_near_distance >= 32000) {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            projected->depth_cue = 0;
            projected++;
            vertex++;
        }
    } else if (scene_display_sys.render_grid.fog_near_distance & FOG_NEAR_FLAG) {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            perspective -= 800;
            if (perspective < 0) {
                perspective = 0;
            }
            projected->depth_cue = (u16)perspective << 1;
            projected++;
            vertex++;
        }
    } else {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            if (perspective >= 2800) {
                perspective += (perspective - 2800) * 2;
            }
            projected->depth_cue = perspective;
            projected++;
            vertex++;
        }
    }
}

void tmd_project_vertices_mark_clipped(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    long perspective;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    remaining = count;
    if (scene_display_sys.render_grid.fog_near_distance >= 32000) {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            if (gte_flags != GTE_FLAG_IR0_SATURATED) {
                projected->sz = -1;
            }
            projected->depth_cue = 0;
            projected++;
            vertex++;
        }
    } else {
        for (remaining--; remaining != -1; remaining--) {
            projected->sz = RotTransPers(vertex, (long *)projected,
                                         &perspective, &gte_flags);
            if (gte_flags != GTE_FLAG_IR0_SATURATED) {
                projected->sz = -1;
            }
            if (perspective >= 2800) {
                perspective += (perspective - 2800) * 2;
            }
            projected->depth_cue = perspective;
            projected++;
            vertex++;
        }
    }
}

void tmd_transform_vertices(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    VECTOR transformed;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    for (remaining = count - 1; remaining != -1; remaining--) {
        RotTrans(vertex, &transformed, &gte_flags);
        projected->x = transformed.vx;
        projected->y = transformed.vy;
        projected->depth_cue = transformed.vz;
        projected->sz = transformed.vz >> TMD_DEPTH_SHIFT;
        projected++;
        vertex++;
    }
}

void tmd_transform_vertices_depth(s32 count, s16 depth)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    VECTOR transformed;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    for (remaining = count - 1; remaining != -1; remaining--) {
        RotTrans(vertex, &transformed, &gte_flags);
        projected->x = transformed.vx;
        projected->y = transformed.vy;
        projected->depth_cue = transformed.vz;
        projected->sz = depth;
        projected++;
        vertex++;
    }
}

void tmd_project_vertices(s32 count)
{
    ScreenVertex *projected;
    SVECTOR *vertex;
    long perspective;
    long gte_flags;
    s32 remaining;

    projected = scene_display_sys.tmd_projected_vertices;
    vertex = scene_display_sys.current_tmd_vertices;
    for (remaining = count - 1; remaining != -1; remaining--) {
        projected->sz = RotTransPers(vertex, (long *)projected, &perspective, &gte_flags);
        projected->depth_cue = 0;
        projected++;
        vertex++;
    }
}
