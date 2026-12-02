#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>

void func_8019f148(void);
void func_8019f150(void);
void func_8019f158(void);
void func_8019f1c4(const VECTOR *position, const PlayerViewRotation *rotation,
                   ObjectId command);
void func_8019f29c(void);
void func_8019f2c0(MapObject *object);
void func_8019f32c(void);
void func_8019fc70(MapObject *object, const MapObjectTemplate *object_template);
void func_8019fcd8(void);

Callback area_dispatch_table[32] = {
    (Callback)func_8019f150, (Callback)func_8019f158, (Callback)func_8019f1c4,
    (Callback)func_8019f2c0, (Callback)func_8019f148, (Callback)func_8019f32c,
    (Callback)func_8019f29c, (Callback)func_8019f148, (Callback)func_8019fc70,
    (Callback)func_8019fcd8, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148, (Callback)func_8019f148,
    (Callback)func_8019f148, (Callback)func_8019f148,
};
