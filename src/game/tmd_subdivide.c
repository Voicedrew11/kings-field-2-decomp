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
    TMD_MODE_FT3_SEMI_TRANSPARENT = TMD_MODE_FT3 | TMD_MODE_SEMI_TRANSPARENT
};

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
