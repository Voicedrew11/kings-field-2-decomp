/* King's Field II item model release, menu sound cue and input helpers, split from menu_root.c. */

#include <kf/game/callback.h>
#include <kf/game/game.h>
#include <kf/lib/null.h>
#include <kf/lib/bool.h>
#include <kf/game/card.h>
#include <kf/game/menu.h>
#include <kf/game/player.h>
#include <kf/lib/address.h>
#include <psyq/pad.h>
#include <kf/game/event_counter.h>
#include <kf/game/cd.h>
#include <kf/game/graphics.h>
#include <kf/game/memory.h>
#include <kf/game/map_cell.h>
#include <kf/game/resources.h>
#include <psyq/sdk.h>
#include <psyq/libc.h>
#include <kf/game/effect.h>
#include <kf/lib/math.h>
#include <kf/lib/types.h>
#include <kf/game/audio.h>
#include <psyq/audio.h>
#include <psyq/cd.h>
#include <psyq/kernel.h>
#include <kf/game/tmd.h>
#include <kf/game/pool.h>

ADDRESS(0x80022d80, 0x44)
void menu_release_item_model(void)
{
    if (menu_item_model_allocation_pending == KF_TRUE) {
        memory_free((u8 *)scene_display_sys.tmd_state.slots[KF_TMD_SLOT_MENU_ITEM]);
        menu_item_model_allocation_pending = KF_FALSE;
    }
}
ADDRESS(0x80022dc4, 0x94)
void menu_play_sound_cue(s32 cue)
{
    if (cue == KF_MENU_SOUND_CURSOR) {
        audio_key_on(KF_MENU_SOUND_CURSOR, 48, 48, 0);
        SsSeqCalledTbyT();
    } else if ((u32)cue - KF_MENU_SOUND_CONFIRM < 2u) {
        audio_key_on(cue, 48, 48, 0);
        SsSeqCalledTbyT();
    } else if (cue == KF_MENU_SOUND_ITEM_USED) {
        audio_key_on(KF_MENU_SOUND_ITEM_USED, 0, 58, 0);
        VSync(0);
        VSync(0);
        audio_key_on(KF_MENU_SOUND_ITEM_USED, 58, 0, 0);
    }
}

ADDRESS(0x80022e58, 0x38)
u32 input_read_mark_active(void)
{
    u32 buttons = PadRead(1);
    if (buttons != 0) {
        input_press_pending = KF_TRUE;
    }
    return buttons;
}

ADDRESS(0x80022e90, 0x6c)
void input_wait_brief_release(void)
{
    s32 polls;

    if (input_press_pending == KF_TRUE) {
        input_press_pending = KF_FALSE;
        for (polls = 0; PadRead(1) != 0;) {
            if (polls++ < 6) {
                VSync(0);
            } else {
                menu_cursor_animation_frame = 0;
                break;
            }
        }
    }
}
