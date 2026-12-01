#include <kf/game/audio.h>
#include <kf/game/collision_cache.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <psyq/sdk.h>

enum {
    AUDIO_WRAPPER_VOLUME = 100,
    AUDIO_SOUND_MARKER_CONSUMED = 0x40,
    /* Object index that collision_probe_forward_shape_0x20 accepts. */
    COLLISION_PROBE_OBJECT_INDEX = 0x20
};

void audio_play_marker_consumed_sound(void)
{
    audio_play_sound(AUDIO_SOUND_MARKER_CONSUMED, AUDIO_WRAPPER_VOLUME);
}

void audio_play_sound_at_volume_100(s32 sound)
{
    audio_play_sound(sound, AUDIO_WRAPPER_VOLUME);
}

b32 collision_probe_forward_shape_0x20(const VECTOR *position, const struct EulerAngles *angles)
{
    s32 x = position->vx - ((rsin(angles->y) * PLAYER_COLLISION_RADIUS) >> FIXED12_BITS);
    s32 z = position->vz + ((rcos(angles->y) * PLAYER_COLLISION_RADIUS) >> FIXED12_BITS);
    MapOccupancyLayer *selected_layer;

    collision_probe_floor_height(x, position->vy, z,
        PLAYER_COLLISION_RADIUS, PLAYER_HEIGHT);
    selected_layer = COLLISION_CACHE_SHAPE;
    return selected_layer->object_index == COLLISION_PROBE_OBJECT_INDEX;
}
