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

void effect_pool_reset(void)
{
    EffectRecord *record = effect_status.records;
    u16 i;

    for (i = 0; i < EFFECT_CAPACITY; i++) {
        record->type = EFFECT_SLOT_FREE;
        record++;
    }
}

void magic_load_records(const MagicRecord *records)
{
    const u32 *source = (const u32 *)records;
    u32 *destination = (u32 *)effect_status.magic_records;
    s32 count;

    for (count = sizeof effect_status.magic_records / sizeof *source; count != 0; count--) {
        *destination++ = *source++;
    }
}

void effect_pool_sweep(void)
{
    EffectRecord *record = effect_status.records;

    effect_status.current_index = 0;
    do {
        if (record->type != EFFECT_SLOT_FREE) {
            effect_status.current_record = record;
            effect_status.current_magic = &effect_status.magic_records[KF_ENUM_ENCODE(u8, record->kind)];
            if (record->updates_remaining != -1) {
                if (--record->updates_remaining == -1) {
                    record->type = EFFECT_SLOT_FREE;
                } else {
                    effect_update_dispatch();
                }
            } else {
                effect_update_dispatch();
            }
        }
        effect_status.current_index++;
        record++;
    } while (effect_status.current_index < EFFECT_CAPACITY);
}
