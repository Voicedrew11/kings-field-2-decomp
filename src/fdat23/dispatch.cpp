#include <kf/game/actor.h>
#include <kf/game/audio.h>
#include <kf/game/callback.h>
#include <kf/game/cd.h>
#include <kf/game/effect.h>
#include <kf/game/event_state.h>
#include <kf/game/event_stream.h>
#include <kf/game/game.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/lib/math.h>
#include <kf/lib/null.h>

void func_8019f0fc(void);
void func_8019fa2c(Actor *actor, s32 amount);
s32 func_8019faf8(TargetCandidate *target, s32 player_distance);
void func_8019fc20(void);
void func_801a051c(MapObject *object);
void func_801a054c(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_801a051c, (Callback)func_8019f0fc, (Callback)func_801a054c,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019faf8, (Callback)func_8019fc20,
    (Callback)func_8019fa2c, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc, (Callback)func_8019f0fc,
    (Callback)func_8019f0fc, (Callback)func_8019f0fc,
};
