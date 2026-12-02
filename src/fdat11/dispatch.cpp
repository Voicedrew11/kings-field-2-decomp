#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/graphics.h>
#include <kf/game/item.h>
#include <kf/game/map_cell_pattern.h>
#include <kf/game/map_object.h>
#include <kf/game/notify.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

void func_8019f118(void);
void func_8019f1ac(const VECTOR *position, const PlayerViewRotation *rotation);
void func_8019f424(void);
void func_8019f4d4(const VECTOR *position, const PlayerViewRotation *rotation, ObjectId command);
void func_8019f5e4(Actor *actor, s32 mode);
void func_8019f70c(Actor *actor);
void func_8019f714(MapObject *object);
void func_8019f824(void);
void func_8019f880(void);
s32 func_8019fa34(TargetCandidate *target, s32 player_distance);
void func_8019fa3c(void);
void func_8019fd34(MapObject *object, const MapObjectTemplate *object_template);
void func_8019fd54(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f1ac, (Callback)func_8019f424, (Callback)func_8019f4d4,
    (Callback)func_8019f714, (Callback)func_8019f5e4, (Callback)func_8019f880,
    (Callback)func_8019f824, (Callback)func_8019f118, (Callback)func_8019fd34,
    (Callback)func_8019fd54, (Callback)func_8019f118, (Callback)func_8019f118,
    (Callback)func_8019f118, (Callback)func_8019f118, (Callback)func_8019f118,
    (Callback)func_8019f118, (Callback)func_8019fa34, (Callback)func_8019fa3c,
    (Callback)func_8019f118, (Callback)func_8019f70c, (Callback)func_8019f118,
    (Callback)func_8019f118, (Callback)func_8019f118, (Callback)func_8019f118,
    (Callback)func_8019f118, (Callback)func_8019f118, (Callback)func_8019f118,
    (Callback)func_8019f118, (Callback)func_8019f118, (Callback)func_8019f118,
    (Callback)func_8019f118, (Callback)func_8019f118,
};
