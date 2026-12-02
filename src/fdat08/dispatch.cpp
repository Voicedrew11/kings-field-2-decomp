#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/map_object.h>
#include <kf/lib/null.h>

void func_8019f1cc(void);
void event_stream_callback(Actor *actor, s32 mode);
void func_8019f2b4(Actor *actor);
void magic_recipient_callback(Actor *actor, s32 amount);
void map_object_region_callback(MapObject *object);
void func_8019f428(void);
void func_8019f468(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)map_object_region_callback, (Callback)event_stream_callback, (Callback)func_8019f468,
    (Callback)func_8019f428, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)magic_recipient_callback, (Callback)func_8019f2b4, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc, (Callback)func_8019f1cc,
    (Callback)func_8019f1cc, (Callback)func_8019f1cc,
};
