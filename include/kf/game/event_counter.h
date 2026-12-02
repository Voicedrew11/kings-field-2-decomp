#ifndef GAME_EVENT_COUNTER_H
#define GAME_EVENT_COUNTER_H

#include <kf/lib/bool.h>
#include <kf/lib/types.h>
#include <kf/game/item.h>

extern u8 event_item_counters_table[ITEM_ID_COUNT];

b32 game_counter_decrement(ObjectId index);
b32 game_counter_increment(ObjectId index);

#endif
