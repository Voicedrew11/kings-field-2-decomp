#include <kf/game/event_stream.h>
#include <kf/game/game.h>
#include <kf/lib/null.h>
#include <kf/game/map_object.h>
#include <kf/game/player.h>
#include <kf/game/actor.h>
#include <kf/game/callback.h>
#include <kf/game/event_counter.h>
#include <kf/game/event_state.h>
#include <kf/game/graphics.h>
#include <kf/game/map_cell.h>
#include <kf/game/menu.h>
#include <kf/lib/math.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/collision_cache.h>
#include <kf/game/effect.h>
#include <kf/game/notify.h>
#include <kf/game/resources.h>
#include <stdarg.h>
#include <psyq/sdk.h>
#include <psyq/pad.h>
#include <kf/game/card.h>
#include <kf/game/card_payload.h>
#include <psyq/libc.h>

/* candidate->params.event_stream.marker_state: CLEAR means no rewind is pending;
 * REWIND_ARMED is set when a rewind marker is executed, so a different actor
 * resuming the stream skips to the marker's continuation. */
enum {
    EVENT_MARKER_CLEAR = 0,
    EVENT_MARKER_REWIND_ARMED = 1
};

u8 event_target_stream_find_marker(const TargetCandidate *candidate, u8 marker)
{
    const u8 *cursor = candidate->params.event_stream.stream;

    for (;;) {
        s32 code = *cursor++;

        if (code != EVENT_STREAM_MARKER_RECORD) {
            if (code == EVENT_STREAM_END) {
                return candidate->params.event_stream.cursor_offset;
            }
            continue;
        }
        if (*cursor == marker) {
            const u8 *base = &candidate->params.event_stream.marker_state;
            return cursor - base;
        }
        cursor++;
    }
}

u8 *event_target_stream_resolve_cursor(Actor *actor)
{
    TargetCandidate *candidate =
        actor_status.target_groups[actor->group_index].targets[0].pointer;
    u8 *cursor = candidate->params.event_stream.stream;

    for (;;) {
        u8 code = *cursor;

        if (code != EVENT_STREAM_CONDITIONAL_MARKER) {
            if (code != EVENT_STREAM_START) {
                /* Retail retries this byte; the stream must supply a control code. */
                continue;
            }
            if (candidate->params.event_stream.cursor_offset == 0) {
                cursor++;
                candidate->params.event_stream.cursor_offset = cursor - candidate->params.event_stream.stream;
                return cursor;
            }
use_fallback:
            return candidate->params.event_stream.stream + candidate->params.event_stream.cursor_offset;
        }
        if (cur_evt_state.control.bytes[cursor[1]] == cursor[2]) {
            u8 offset = event_target_stream_find_marker(candidate, cursor[3]);
            if (candidate->params.event_stream.cursor_offset < offset) {
                candidate->params.event_stream.cursor_offset = offset;
            }
            cur_evt_state.control.fields.stream_actor_definition_id = actor->definition_id;
            candidate->params.event_stream.marker_state = EVENT_MARKER_CLEAR;
            goto use_fallback;
        }
        cursor += 4;
    }
}

void event_target_stream_execute(Actor *actor)
{
    TargetCandidate *candidate =
        actor_status.target_groups[actor->group_index].targets[0].pointer;
    u8 *cursor;
    s32 repeat;
    b32 restore_state;
    AnimationClip saved_state;
    s32 old_counter;
    s32 choice;

    if (candidate == NULL) {
        return;
    }
    if (candidate->type != ACTOR_TARGET_EVENT_STREAM) {
        return;
    }
    restore_state = FALSE;
    repeat = 0;
    if (candidate->params.event_stream.cursor_offset == 0) {
        cur_evt_state.control.fields.stream_actor_definition_id = actor->definition_id;
    }
    cursor = event_target_stream_resolve_cursor(actor);
    if (cur_evt_state.control.fields.stream_actor_definition_id != actor->definition_id &&
        candidate->params.event_stream.marker_state == EVENT_MARKER_REWIND_ARMED) {
        while (*cursor++ != EVENT_STREAM_REWIND_MARKER) {
        }
        cursor++;
        candidate->params.event_stream.cursor_offset = cursor - candidate->params.event_stream.stream;
        candidate->params.event_stream.marker_state = EVENT_MARKER_CLEAR;
    }

    for (;;) {
        switch (*cursor) {
        case EVENT_STREAM_REWIND_MARKER:
            candidate->params.event_stream.marker_state = EVENT_MARKER_REWIND_ARMED;
        /* The two rewind opcodes share their byte-count operand. */
        case EVENT_STREAM_REWIND:
        {
            u8 count = cursor[1];
            candidate->params.event_stream.cursor_offset -= count;
            cursor -= count;
            continue;
        }
        case EVENT_STREAM_BRANCH:
            if (cur_evt_state.control.bytes[cursor[1]] == cursor[2]) {
                candidate->params.event_stream.cursor_offset = event_target_stream_find_marker(candidate, cursor[3]);
                cursor = candidate->params.event_stream.stream + candidate->params.event_stream.cursor_offset;
            } else {
                cursor += 4;
                candidate->params.event_stream.cursor_offset += 4;
            }
            continue;
        case EVENT_STREAM_MARKER_RECORD:
            cursor += 2;
            candidate->params.event_stream.cursor_offset += 2;
            continue;
        case EVENT_STREAM_SKIP:
            break;
        case EVENT_STREAM_CALLBACK:
            cursor++;
            candidate->params.event_stream.cursor_offset++;
            ((void (*)(Actor *, s32)) asset_status.active_table[4])(actor, *cursor);
            break;
        case EVENT_STREAM_REPEAT:
            cursor++;
            candidate->params.event_stream.cursor_offset++;
            repeat = *cursor;
            break;
        case EVENT_STREAM_RESET_MARKER:
            cur_evt_state.control.fields.stream_actor_definition_id = actor->definition_id;
            cursor++;
            candidate->params.event_stream.cursor_offset++;
            candidate->params.event_stream.marker_state = EVENT_MARKER_CLEAR;
            continue;
        case EVENT_STREAM_SET_CONTROL:
            cur_evt_state.control.bytes[cursor[1]] = cursor[2];
            cursor += 2;
            candidate->params.event_stream.cursor_offset += 2;
            break;
        case EVENT_STREAM_END:
            goto after_script;
        default:
            if (!restore_state && candidate->animation_id != ANIMATION_CLIP_NONE) {
                s32 phase = actor->animation_phase;
                saved_state = actor->animation_id;
                if (phase != 0) {
                    actor_animation_seek_phase(actor, actor->animation_id,
                                  phase, 0, actor->animation_step);
                }
                actor_animation_seek_phase(actor, candidate->animation_id, 0,
                              ACTOR_ANIMATION_PHASE_MAX,
                              candidate->animation_step);
                restore_state = TRUE;
            }
            menu_show_transition_image(RESOURCE_ARCHIVE_TALK, candidate->params.event_stream.talk_image_base + *cursor);
            break;
        }

        cursor++;
        candidate->params.event_stream.cursor_offset++;
        if (repeat != 0) {
            repeat--;
            continue;
        }
        break;
    }

after_script:
    old_counter = event_item_counters_table[KF_ENUM_ENCODE(u8, ITEM_FALL_SURVIVAL_CONSUMABLE)];
    switch (candidate->params.event_stream.post_stream_menu_action & EVENT_POST_STREAM_MENU_MASK) {
    case EVENT_POST_STREAM_BUY_SELL:
        player_render_frame_and_release_pool();
        menu_item_buy_sell_controller(candidate->params.event_stream.post_stream_menu_action &
                                      EVENT_POST_STREAM_BUY_SELL_CHOICE_MASK);
        break;
    case EVENT_POST_STREAM_STOCK_CHOICE:
        player_render_frame_and_release_pool();
        menu_item_stock_choice_controller();
        break;
    case EVENT_POST_STREAM_TRADE:
        player_render_frame_and_release_pool();
        menu_item_trade_controller();
        break;
    case EVENT_POST_STREAM_INVENTORY_CHOICE:
        player_render_frame_and_release_pool();
        choice = menu_choose_inventory_item();
        if (choice != MENU_RESULT_CANCELLED) {
            render_game_frame(NULL, NULL);
            menu_show_transition_image(RESOURCE_ARCHIVE_ITEM, choice + 360);
        }
        break;
    }
    if (event_item_counters_table[KF_ENUM_ENCODE(u8, ITEM_FALL_SURVIVAL_CONSUMABLE)] < old_counter) {
        cur_evt_state.control.fields.fall_survival_consumable_decreased = 1;
    }
    cur_evt_state.control.fields.stream_actor_definition_id = actor->definition_id;
    if (restore_state && candidate->params.event_stream.completion_animation_id != ANIMATION_CLIP_NONE) {
        actor_animation_seek_phase(actor, candidate->params.event_stream.completion_animation_id, 0,
                      ACTOR_ANIMATION_PHASE_MAX,
                      candidate->params.event_stream.completion_phase_step);
        actor->animation_id = saved_state;
    }
    cur_evt_state.interaction_handled = TRUE;
    player_clear_motion();
}
