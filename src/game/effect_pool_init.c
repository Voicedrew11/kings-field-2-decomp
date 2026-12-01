#include <kf/game/audio.h>
#include <kf/game/effect.h>
#include <kf/game/collision_cache.h>
#include <kf/lib/null.h>
#include <kf/lib/math.h>
#include <kf/game/animation.h>
#include <kf/game/actor.h>
#include <kf/game/player.h>
#include <psyq/libc.h>
#include <kf/game/asset.h>

EffectRecord *effect_pool_find_free(void)
{
    EffectRecord *record = effect_status.records;
    u16 i = EFFECT_CAPACITY;

    do {
        if (record->type == EFFECT_SLOT_FREE) {
            return record;
        }
        record++;
    } while (--i != 0);
    return NULL;
}

void effect_pool_initialize_scaled(EffectRecord *record, EffectRenderId render_id, u16 scale)
{
    record->render_flags = EFFECT_RENDER_VISIBLE | EFFECT_RENDER_IDENTITY_TRANSFORM;
    record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
    record->base_render_id = render_id;
    record->render_id = render_id;
    record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
    record->lighting_override_index = LIGHTING_SCALED_EFFECT;
    record->lighting_blend_q12 = FIXED12_ONE;
    record->scale_z = scale;
    record->scale_y = scale;
    record->scale_x = scale;
}

void effect_pool_initialize_fixed(EffectRecord *record, EffectRenderId render_id)
{
    record->render_flags = EFFECT_RENDER_ALWAYS_VISIBLE | EFFECT_RENDER_SCREEN_SPACE;
    record->animation_clip = ANIMATION_CLIP_STATIC_OBJECT_FIRST;
    record->base_render_id = render_id;
    record->render_id = render_id;
    record->render_queue_mode = RENDER_QUEUE_BLEND_ADD;
    record->lighting_override_index = LIGHTING_EFFECT;
    record->lighting_blend_q12 = FIXED12_ONE;
    record->scale_y = EFFECT_SCALE_ONE_SIXTEENTH;
    record->scale_z = EFFECT_SCALE_ONE_SIXTEENTH;
    record->scale_x = EFFECT_SCALE_ONE_SIXTEENTH;
    record->position.vx = 160;
    record->position.vy = 120;
    record->rotation.vz = 0;
    record->rotation.vy = 0;
    record->rotation.vx = 0;
    record->position.vz = 0;
}
