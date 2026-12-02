#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

void func_8019f2b8(void);
void func_8019f2c0(const VECTOR *probe, const PlayerViewRotation *rotation);
void func_8019f5cc(s32 mode);
void func_8019f7f0(const VECTOR *position, const PlayerViewRotation *rotation,
                   ObjectId command);
void func_8019fa3c(Actor *actor, s32 mode);
void func_8019fab4(Actor *actor);
void func_8019fb30(Actor *actor, s32 amount, s32 damage_component_0, s32 damage_component_1, s32 damage_component_2, s32 damage_component_3, s32 damage_component_4);
void func_8019fbbc(void);
void func_8019fc10(MapObject *object);
void func_8019fca0(MapObject *object, const MapObjectTemplate *object_template);
void func_8019fd48(void);
void func_8019ffa0(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f2c0, (Callback)func_8019f5cc, (Callback)func_8019f7f0,
    (Callback)func_8019fc10, (Callback)func_8019fa3c, (Callback)func_8019ffa0,
    (Callback)func_8019fbbc, (Callback)func_8019f2b8, (Callback)func_8019fca0,
    (Callback)func_8019fd48, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019fb30, (Callback)func_8019fab4, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8,
};
