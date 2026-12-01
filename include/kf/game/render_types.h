#ifndef GAME_RENDER_TYPES_H
#define GAME_RENDER_TYPES_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

/* Selectors shared by actor, effect, map-object and HUD model records and the render_world_model queue. */

/* Map layers of a two-layer occupancy cell: FIRST is layer[0], SECOND
 * layer[1]. Object, actor, effect and placed records carry the layers they
 * occupy (NONE hides them); the camera's 24x24 visibility grid uses the same
 * bits for visible layers and adds the view-region and near-camera flags that
 * render_map_cell_object reads. */
KF_ENUM_BEGIN(MapLayerMask, u8)
    MAP_LAYER_NONE = 0,
    MAP_LAYER_FIRST = 1,
    MAP_LAYER_SECOND = 2,
    MAP_LAYER_BOTH = MAP_LAYER_FIRST | MAP_LAYER_SECOND,
    /* Rasterized from the camera's pitch-dependent view polygon. */
    MAP_LAYER_IN_VIEW = 0x20,
    /* The camera cell and its four edge neighbours: subdivide small objects. */
    MAP_LAYER_NEAR_PREPARE = 0x40,
    /* The 3x3 cells around the camera: enqueue with clipping. */
    MAP_LAYER_NEAR_CLIPPED = 0x80
KF_ENUM_END(MapLayerMask)
KF_ENUM_FLAGS(MapLayerMask, u8)

KF_ENUM_BEGIN(SpriteState, u8)
    SPRITE_HIDDEN = 0,
    SPRITE_VISIBLE = 1,
    SPRITE_END = 0xff
KF_ENUM_END(SpriteState)

/* Full-screen colour overlay: the low bits are the tpage semi-transparency
 * (ABR) of the quad, FRONT draws it at OT depth 1 instead of 0x40, OFF
 * disables it. Fades add (1) or subtract in front (0x82). */
KF_ENUM_BEGIN(ColorOverlayControl, u8)
    COLOR_OVERLAY_NO_FLAGS = 0,
    COLOR_OVERLAY_ADD = 1,
    COLOR_OVERLAY_SUBTRACT = 2,
    COLOR_OVERLAY_BLEND_MASK = 3,
    COLOR_OVERLAY_FRONT = 0x80,
    COLOR_OVERLAY_OFF = 0xff
KF_ENUM_END(ColorOverlayControl)
KF_ENUM_FLAGS(ColorOverlayControl, u8)

/* The tpage semi-transparency field (ABR) of a blend mode. */
#define GPU_TPAGE_ABR(mode) (KF_ENUM_VALUE(mode) << 5)

/* render_textured_quad's semitrans argument; OPAQUE skips SetSemiTrans. */
enum {
    TEXTURED_QUAD_SEMI_TRANSPARENT = 1,
    TEXTURED_QUAD_OPAQUE = 0xff
};

/* render_animated_object's lighting byte: a LightingIndex row in the low
 * seven bits and a flag that negates the row's light matrix. */
enum {
    LIGHTING_FLAGS_INDEX_MASK = 0x7f,
    LIGHTING_FLAG_REVERSED_LIGHT = 0x80
};

/* render_world_model's queue selector. 0xff and 0xfe pick the textured and
 * clipping enqueues; 0x80 is textured without the below-view depth bias.
 * Other values reach render_enqueue_blended_tmd, which shifts them into the
 * GPU tpage semi-transparency field (ABR, bits 5-6). */
KF_ENUM_BEGIN(RenderQueueMode, u8)
    RENDER_QUEUE_BLEND_AVERAGE = 0,
    RENDER_QUEUE_BLEND_ADD = 1,
    RENDER_QUEUE_BLEND_SUBTRACT = 2,
    RENDER_QUEUE_BLEND_ADD_QUARTER = 3,
    RENDER_QUEUE_TEXTURED_UNBIASED = 0x80,
    RENDER_QUEUE_CLIPPED = 0xfe,
    RENDER_QUEUE_TEXTURED = 0xff
KF_ENUM_END(RenderQueueMode)

/* Row of scene_display_sys.collision_rows (colour matrix, light matrix,
 * fog and back colour). Map-cell layers select rows 0..0x3f through their low
 * six bits; the fixed rows from 0x40 light HUD models, effects, actors and
 * map-placed models. NONE disables an object's override blend. UNLIT_ADDITIVE
 * (zero light and colour matrices) is used with additive blending; the
 * HUD gauge row and the relay-seeker row each have one consumer. */
KF_ENUM_BEGIN(LightingIndex, u8)
    LIGHTING_HUD_COMPASS = 0x40,
    LIGHTING_HUD = 0x41,
    LIGHTING_UNLIT_ADDITIVE = 0x42,
    LIGHTING_SCALED_EFFECT = 0x43,
    LIGHTING_EFFECT = 0x44,
    LIGHTING_MAP_PLACED = 0x46,
    LIGHTING_ACTOR_DEFAULT = 0x47,
    LIGHTING_HUD_GAUGE_BRIGHT = 0x48,
    LIGHTING_RELAY_SEEKER = 0x49,
    LIGHTING_NONE = 0xff
KF_ENUM_END(LightingIndex)

#endif
