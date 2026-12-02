#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/callback.h>
#include <kf/game/collision_cache.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/item.h>
#include <kf/game/map_object.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/lib/null.h>

void func_8019f110(void);
void func_8019f274(const VECTOR *position, const PlayerViewRotation *rotation);
void func_8019f4fc(void);
void func_8019f504(const VECTOR *position, const PlayerViewRotation *rotation, ObjectId command);
void func_8019f9a0(MapObject *object);
void func_8019fb60(MapObject *object, const MapObjectTemplate *object_template);
void func_8019fbe0(void);
void func_8019ffa0(Actor *actor, s32 mode);
void func_801a0038(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f274, (Callback)func_8019f4fc, (Callback)func_8019f504,
    (Callback)func_8019f9a0, (Callback)func_8019ffa0, (Callback)func_801a0038,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019fb60,
    (Callback)func_8019fbe0, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110, (Callback)func_8019f110,
    (Callback)func_8019f110, (Callback)func_8019f110,
};
