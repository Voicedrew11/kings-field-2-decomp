#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/map_object.h>
#include <kf/lib/math.h>

void func_8019f2b8(void);
void func_8019f53c(void);
void func_8019f694(MapObject *object);
void func_8019f9c8(Actor *actor);
void func_8019fac0(Actor *actor, s32 mode);
void func_8019fb10(MapObject *object, const u8 *flag);
void func_8019fb3c(void);
void func_8019fca0(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f2b8, (Callback)func_8019f53c, (Callback)func_8019f2b8,
    (Callback)func_8019f694, (Callback)func_8019fac0, (Callback)func_8019fca0,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019fb10,
    (Callback)func_8019fb3c, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f9c8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8, (Callback)func_8019f2b8,
    (Callback)func_8019f2b8, (Callback)func_8019f2b8,
};
