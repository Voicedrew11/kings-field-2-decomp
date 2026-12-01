#ifndef GAME_EVENT_STREAM_H
#define GAME_EVENT_STREAM_H

#include <kf/lib/types.h>
#include <kf/game/item.h>
#include <psyq/sdk.h>

struct Actor;
struct MapObject;

enum {
    EVENT_STREAM_REWIND_MARKER = 0xf0,
    EVENT_STREAM_CONDITIONAL_MARKER = 0xf1,
    EVENT_STREAM_MARKER_RECORD = 0xf2,
    /* event_target_stream_execute codes; other bytes are talk pages. */
    EVENT_STREAM_SKIP = 0xf3,
    EVENT_STREAM_CALLBACK = 0xf4,
    EVENT_STREAM_REPEAT = 0xf5,
    EVENT_STREAM_RESET_MARKER = 0xf6,
    EVENT_STREAM_SET_CONTROL = 0xf7,
    EVENT_STREAM_REWIND = 0xf8,
    EVENT_STREAM_BRANCH = 0xf9,
    EVENT_STREAM_START = 0xfe,
    EVENT_STREAM_END = 0xff
};

enum {
    EVENT_POST_STREAM_MENU_MASK = 0xf0,
    EVENT_POST_STREAM_BUY_SELL_CHOICE_MASK = 0x0f,
    EVENT_POST_STREAM_BUY_SELL = 0,
    EVENT_POST_STREAM_STOCK_CHOICE = 0x10,
    EVENT_POST_STREAM_TRADE = 0x20,
    EVENT_POST_STREAM_INVENTORY_CHOICE = 0x30
};

void event_spawn_effect_object(struct MapObject *event, KF_ENUM_PARAM(ObjectId, s32) object_id);
void scene_position_from_camera_offset(s32 x, s32 y, s32 z, s32 pitch, s32 yaw,
                                       s32 height_offset, s32 z_offset, VECTOR *output);
void scene_pose_interpolate(struct MapObject *destination,
                            const VECTOR *start_position, const VECTOR *end_position,
                            const SVECTOR *start_angles, const SVECTOR *end_angles,
                            s32 fraction);
void event_target_stream_execute(struct Actor *actor);
void event_map_object_interact(struct MapObject *object, ...);

#endif
