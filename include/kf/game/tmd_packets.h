#ifndef GAME_TMD_PACKETS_H
#define GAME_TMD_PACKETS_H

#include <kf/lib/offsetof.h>
#include <kf/lib/types.h>
#include <kf/game/tmd.h>
#include <kf/game/render_types.h>
#include <psyq/sdk.h>

/* Prepared TMD packet indices are byte offsets into projected vertices. */
enum {
    TMD_PACKET_HEADER_BYTES = 4,
    TMD_WORD_BYTES = 4,
    TMD_INPUT_LENGTH_TO_BYTES_SHIFT = 6,
    TMD_PACKET_BODY_BYTES_MASK = 0x3fc,
    TMD_VECTOR_OFFSET_SHIFT = 3,
    TMD_MODE_F3 = 0x20,
    TMD_MODE_FT3 = 0x24,
    TMD_MODE_F4 = 0x28,
    TMD_MODE_FT4 = 0x2c,
    TMD_MODE_G3 = 0x30,
    TMD_MODE_GT3 = 0x34,
    TMD_MODE_G4 = 0x38,
    TMD_MODE_GT4 = 0x3c,
    TMD_MODE_MASK = 0xfd,
    /* TMD mode bytes are GPU primitive codes; bit 1 enables semi-transparency. */
    TMD_MODE_SEMI_TRANSPARENT = 0x02,
    /* A tpage word without its semi-transparency (ABR) bits 5-6. */
    GPU_TPAGE_WITHOUT_ABR = 0xff9f,
    MAP_OT_DEPTH_BIAS = 240,
    MAP_OT_DEPTH_LIMIT = 8192,
    MAP_CELL_PREPARED_BYTES = 4096,
    MAP_CELL_PREPARED_PAYLOAD_BYTES = 4056
};

#define TMD_PACKET_BODY(packet) ((packet) + TMD_PACKET_HEADER_BYTES)
#define TMD_PACKET_BODY_BYTES(header_word) \
        (((header_word) >> TMD_INPUT_LENGTH_TO_BYTES_SHIFT) & \
         TMD_PACKET_BODY_BYTES_MASK)
#define tmd_packet_kind(word) (((word) >> 24) & TMD_MODE_MASK)

typedef union TmdPacketHeader {
    u32 word;
    struct {
        u8 output_length;
        u8 input_length;
        u8 flag;
        u8 mode;
    } bytes;
} TmdPacketHeader;

typedef char tmd_packet_header_size[
        sizeof(TmdPacketHeader) == TMD_PACKET_HEADER_BYTES ? 1 : -1];
typedef char tmd_packet_input_length_offset[
        offsetof(TmdPacketHeader, bytes.input_length) == 1 ? 1 : -1];
typedef char tmd_packet_mode_offset[
        offsetof(TmdPacketHeader, bytes.mode) == 3 ? 1 : -1];

/* The cell renderer supplies a complete temporary TMD to its packet helper. */
typedef struct TmdPreparedAsset {
    TmdHeader header;
    TmdObject object;
    u8 payload[MAP_CELL_PREPARED_PAYLOAD_BYTES];
} TmdPreparedAsset;

typedef char tmd_prepared_asset_size[
        sizeof(TmdPreparedAsset) == MAP_CELL_PREPARED_BYTES ? 1 : -1];
typedef char tmd_prepared_object_offset[
        offsetof(TmdPreparedAsset, object) == TMD_HEADER_BYTES ? 1 : -1];
typedef char tmd_prepared_payload_offset[
        offsetof(TmdPreparedAsset, payload) == 0x28 ? 1 : -1];

typedef struct TmdFt3 {
    u16 uv0;
    u16 clut;
    u16 uv1;
    u16 tpage;
    u16 uv2;
    u16 pad;
    u16 normal;
    u16 vertex0;
    u16 vertex1;
    u16 vertex2;
} TmdFt3;

typedef struct TmdFt4 {
    u16 uv0;
    u16 clut;
    u16 uv1;
    u16 tpage;
    u16 uv2;
    u16 pad0;
    u16 uv3;
    u16 pad1;
    u16 normal;
    u16 vertex0;
    u16 vertex1;
    u16 vertex2;
    u16 vertex3;
    u16 pad2;
} TmdFt4;

/* Each FT3/FT4 texture word pairs a u,v byte coordinate with the CLUT, tpage
 * or pad halfword; subdivision averages the coordinates of a copied run. */
typedef struct TmdTexCoord {
    u8 u;
    u8 v;
} TmdTexCoord;

typedef struct TmdTexWordParts {
    TmdTexCoord uv;
    u16 texture_aux;
} TmdTexWordParts;

typedef union TmdTexWord {
    TmdTexWordParts parts;
    u32 word;
} TmdTexWord;

typedef struct TmdFt4TexWords {
    TmdTexWord uv0;
    TmdTexWord uv1;
    TmdTexWord uv2;
    TmdTexWord uv3;
} TmdFt4TexWords;

typedef char tmd_tex_coord_size[sizeof(TmdTexCoord) == 2 ? 1 : -1];
typedef char tmd_tex_word_size[sizeof(TmdTexWord) == 4 ? 1 : -1];
typedef char tmd_tex_word_parts_aux_offset[
        offsetof(TmdTexWordParts, texture_aux) == 2 ? 1 : -1];
typedef char tmd_ft4_tex_words_size[
        sizeof(TmdFt4TexWords) == 16 ? 1 : -1];
typedef char tmd_ft4_tex_uv3_offset[
        offsetof(TmdFt4TexWords, uv3) == 12 ? 1 : -1];

/* On-disk primitive bodies. Each index is a halfword until the preparation
 * pass converts it to a byte offset into the projected-vector array. */
typedef struct TmdF3 {
    u8 color[4];
    u16 normal;
    u16 vertex0;
    u16 vertex1;
    u16 vertex2;
} TmdF3;

typedef struct TmdG3 {
    CVECTOR color;
    u16 normal0;
    u16 vertex0;
    u16 normal1;
    u16 vertex1;
    u16 normal2;
    u16 vertex2;
} TmdG3;

typedef struct TmdF4 {
    u8 color[4];
    u16 normal;
    u16 vertex0;
    u16 vertex1;
    u16 vertex2;
    u16 vertex3;
    u16 pad;
} TmdF4;

typedef struct TmdG4 {
    CVECTOR color;
    u16 normal0;
    u16 vertex0;
    u16 normal1;
    u16 vertex1;
    u16 normal2;
    u16 vertex2;
    u16 normal3;
    u16 vertex3;
} TmdG4;

typedef struct TmdGt3 {
    u16 uv0;
    u16 clut;
    u16 uv1;
    u16 tpage;
    u16 uv2;
    u16 pad;
    u16 normal0;
    u16 vertex0;
    u16 normal1;
    u16 vertex1;
    u16 normal2;
    u16 vertex2;
} TmdGt3;

typedef struct TmdGt4 {
    u16 uv0;
    u16 clut;
    u16 uv1;
    u16 tpage;
    u16 uv2;
    u16 pad0;
    u16 uv3;
    u16 pad1;
    u16 normal0;
    u16 vertex0;
    u16 normal1;
    u16 vertex1;
    u16 normal2;
    u16 vertex2;
    u16 normal3;
    u16 vertex3;
} TmdGt4;

typedef union TmdPrimitive {
    TmdF3 f3;
    TmdG3 g3;
    TmdFt3 ft3;
    TmdGt3 gt3;
    TmdF4 f4;
    TmdG4 g4;
    TmdFt4 ft4;
    TmdGt4 gt4;
} TmdPrimitive;

typedef char tmd_f3_size[sizeof(TmdF3) == 12 ? 1 : -1];
typedef char tmd_g3_size[sizeof(TmdG3) == 16 ? 1 : -1];
typedef char tmd_f4_size[sizeof(TmdF4) == 16 ? 1 : -1];
typedef char tmd_g4_size[sizeof(TmdG4) == 20 ? 1 : -1];
typedef char tmd_gt3_size[sizeof(TmdGt3) == 24 ? 1 : -1];
typedef char tmd_gt4_size[sizeof(TmdGt4) == 32 ? 1 : -1];
typedef char tmd_f3_normal_offset[
        offsetof(TmdF3, normal) == 4 ? 1 : -1];
typedef char tmd_g3_last_vertex_offset[
        offsetof(TmdG3, vertex2) == 14 ? 1 : -1];
typedef char tmd_f4_last_vertex_offset[
        offsetof(TmdF4, vertex3) == 12 ? 1 : -1];
typedef char tmd_g4_last_vertex_offset[
        offsetof(TmdG4, vertex3) == 18 ? 1 : -1];
typedef char tmd_gt3_normal_offset[
        offsetof(TmdGt3, normal0) == 12 ? 1 : -1];
typedef char tmd_gt4_normal_offset[
        offsetof(TmdGt4, normal0) == 16 ? 1 : -1];

typedef struct GpuGT3Packed {
    u_long tag;
    CVECTOR color0;
    long xy0;
    u16 uv0;
    u16 clut;
    CVECTOR color1;
    long xy1;
    u16 uv1;
    u16 tpage;
    CVECTOR color2;
    long xy2;
    u16 uv2;
    u16 pad;
} GpuGT3Packed;

typedef union GpuGT3 {
    POLY_GT3 sdk;
    GpuGT3Packed packed;
} GpuGT3;

typedef struct GpuGT4Packed {
    u_long tag;
    CVECTOR color0;
    long xy0;
    u16 uv0;
    u16 clut;
    CVECTOR color1;
    long xy1;
    u16 uv1;
    u16 tpage;
    CVECTOR color2;
    long xy2;
    u16 uv2;
    u16 pad0;
    CVECTOR color3;
    long xy3;
    u16 uv3;
    u16 pad1;
} GpuGT4Packed;

typedef union GpuGT4 {
    POLY_GT4 sdk;
    GpuGT4Packed packed;
} GpuGT4;

typedef char tmd_ft3_size[sizeof(TmdFt3) == 20 ? 1 : -1];
typedef char tmd_ft4_size[sizeof(TmdFt4) == 28 ? 1 : -1];
typedef char tmd_ft3_normal_offset[
        offsetof(TmdFt3, normal) == 12 ? 1 : -1];
typedef char tmd_ft4_normal_offset[
        offsetof(TmdFt4, normal) == 16 ? 1 : -1];
typedef char tmd_ft4_last_vertex_offset[
        offsetof(TmdFt4, vertex3) == 24 ? 1 : -1];
typedef char gpu_gt3_size[sizeof(GpuGT3) == 40 ? 1 : -1];
typedef char gpu_gt4_size[sizeof(GpuGT4) == 52 ? 1 : -1];
typedef char gpu_gt3_color2_offset[
        offsetof(GpuGT3, packed.color2) == 28 ? 1 : -1];
typedef char gpu_gt4_color3_offset[
        offsetof(GpuGT4, packed.color3) == 40 ? 1 : -1];
typedef char gpu_gt4_last_uv_offset[
        offsetof(GpuGT4, packed.uv3) == 48 ? 1 : -1];

extern CVECTOR map_textured_primitive_color;
void render_enqueue_blended_tmd(u16 object_index, s32 depth_bias,
                                KF_ENUM_PARAM(RenderQueueMode, s32) render_mode);
void render_enqueue_textured_tmd(u16 object_index, s32 depth_bias);
void render_enqueue_tmd_fixed_depth(u16 object_index, s32 blend_mode, s32 fixed_depth);
void render_enqueue_map(u16 object_index);
void render_enqueue_clipped_tmd_polygon(s32 vertex_count, SVECTOR *normal, u16 clut, u16 tpage,
                                        u32 mode, s32 depth_bias);
void render_enqueue_tmd_with_clipping(u16 object_index, s32 depth_bias,
                                      TmdPreparedAsset *prepared_asset);
void tmd_prepare_subdivided_object(TmdHeader *asset, s32 object_index, u8 *out);

#endif
