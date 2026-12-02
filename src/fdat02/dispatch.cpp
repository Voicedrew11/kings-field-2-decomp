#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/callback.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/map_cell_pattern.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

void func_8019f0fc(void);
void func_8019f104(const VECTOR *probe, const PlayerViewRotation *rotation);
void func_8019f10c(s32 value);
void func_8019f114(const VECTOR *position, const PlayerViewRotation *rotation, ObjectId command);
void func_8019f1a8(Actor *actor);
void func_8019f1c8(MapObject *object, const MapObjectTemplate *object_template);
void func_8019f218(void);
s32 func_8019f4a4(TargetCandidate *target, s32 player_distance);
void func_8019f4ac(void);
void func_8019f7a4(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f104, (Callback)func_8019f10c, (Callback)func_8019f114,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f7a4,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f1c8,
    (Callback)func_8019f218, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f4a4, (Callback)func_8019f4ac,
    (Callback)func_8019f0fc, (Callback)func_8019f1a8, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc,
};
