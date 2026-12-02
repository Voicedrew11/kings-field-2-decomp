#ifndef GAME_RENDER_TYPES_H
#define GAME_RENDER_TYPES_H

#include <kf/lib/types.h>
#include <kf/lib/enum.h>

enum class MapLayerMask:u8 {
MAP_LAYER_NONE = 0,
MAP_LAYER_FIRST = 1,
MAP_LAYER_SECOND = 2,
MAP_LAYER_BOTH = MAP_LAYER_FIRST | MAP_LAYER_SECOND,

MAP_LAYER_IN_VIEW = 0x20,

MAP_LAYER_NEAR_PREPARE = 0x40,

MAP_LAYER_NEAR_CLIPPED = 0x80
    }; using enum MapLayerMask;
    constexpr MapLayerMask operator|(MapLayerMask lhs, MapLayerMask rhs)
    { return static_cast<MapLayerMask>(static_cast<u8>(lhs) | static_cast<u8>(rhs)); }
        constexpr MapLayerMask operator&(MapLayerMask lhs, MapLayerMask rhs)
    { return static_cast<MapLayerMask>(static_cast<u8>(lhs) & static_cast<u8>(rhs)); }
        constexpr MapLayerMask operator^(MapLayerMask lhs, MapLayerMask rhs)
    { return static_cast<MapLayerMask>(static_cast<u8>(lhs) ^ static_cast<u8>(rhs)); }
        constexpr MapLayerMask operator~(MapLayerMask value)
    { return static_cast<MapLayerMask>(~static_cast<u8>(value)); }
        inline MapLayerMask &operator|=(MapLayerMask &lhs, MapLayerMask rhs) { return lhs = lhs | rhs; }
        inline MapLayerMask &operator&=(MapLayerMask &lhs, MapLayerMask rhs) { return lhs = lhs & rhs; }
        inline MapLayerMask &operator^=(MapLayerMask &lhs, MapLayerMask rhs) { return lhs = lhs ^ rhs; }

    enum class SpriteState:u8 {
    SPRITE_HIDDEN = 0,
SPRITE_VISIBLE = 1,
SPRITE_END = 0xff
    }; using enum SpriteState;

    enum class ColorOverlayControl:u8 {
    COLOR_OVERLAY_NO_FLAGS = 0,
COLOR_OVERLAY_ADD = 1,
COLOR_OVERLAY_SUBTRACT = 2,
COLOR_OVERLAY_BLEND_MASK = 3,
COLOR_OVERLAY_FRONT = 0x80,
COLOR_OVERLAY_OFF = 0xff
    }; using enum ColorOverlayControl;
    constexpr ColorOverlayControl operator|(ColorOverlayControl lhs, ColorOverlayControl rhs)
    { return static_cast<ColorOverlayControl>(static_cast<u8>(lhs) | static_cast<u8>(rhs)); }
        constexpr ColorOverlayControl operator&(ColorOverlayControl lhs, ColorOverlayControl rhs)
    { return static_cast<ColorOverlayControl>(static_cast<u8>(lhs) & static_cast<u8>(rhs)); }
        constexpr ColorOverlayControl operator^(ColorOverlayControl lhs, ColorOverlayControl rhs)
    { return static_cast<ColorOverlayControl>(static_cast<u8>(lhs) ^ static_cast<u8>(rhs)); }
        constexpr ColorOverlayControl operator~(ColorOverlayControl value)
    { return static_cast<ColorOverlayControl>(~static_cast<u8>(value)); }
        inline ColorOverlayControl &operator|=(ColorOverlayControl &lhs, ColorOverlayControl rhs) { return lhs = lhs | rhs; }
        inline ColorOverlayControl &operator&=(ColorOverlayControl &lhs, ColorOverlayControl rhs) { return lhs = lhs & rhs; }
        inline ColorOverlayControl &operator^=(ColorOverlayControl &lhs, ColorOverlayControl rhs) { return lhs = lhs ^ rhs; }

#define GPU_TPAGE_ABR(mode) (enum_value(mode) << 5)

    enum {
    TEXTURED_QUAD_SEMI_TRANSPARENT = 1,
    TEXTURED_QUAD_OPAQUE = 0xff
};

enum {
    LIGHTING_FLAGS_INDEX_MASK = 0x7f,
    LIGHTING_FLAG_REVERSED_LIGHT = 0x80
};

enum class RenderQueueMode:u8 {
RENDER_QUEUE_BLEND_AVERAGE = 0,
RENDER_QUEUE_BLEND_ADD = 1,
RENDER_QUEUE_BLEND_SUBTRACT = 2,
RENDER_QUEUE_BLEND_ADD_QUARTER = 3,
RENDER_QUEUE_TEXTURED_UNBIASED = 0x80,
RENDER_QUEUE_CLIPPED = 0xfe,
RENDER_QUEUE_TEXTURED = 0xff
    }; using enum RenderQueueMode;

    enum class LightingIndex:u8 {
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
    }; using enum LightingIndex;

#endif
