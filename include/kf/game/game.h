#ifndef KF_GAME_GAME_H
#define KF_GAME_GAME_H

#include <kf/lib/enum.h>
#include <kf/lib/types.h>

/* game_main_loop runs frames while the word reads RUNNING. */
KF_ENUM_BEGIN(KfGameMainState, u32)
    GAME_MAIN_RUNNING = 0,
    GAME_MAIN_EXIT_REQUESTED = 1,
    /* Written by player_handle_interaction_and_menu on QUIT. */
    GAME_MAIN_EXIT_ALTERNATE = 9
KF_ENUM_END(KfGameMainState)

extern KfGameMainState main_end_flag;

void game_main_loop(void);
void game_shutdown(void);

/* US-only pad-button masks, one word each, read in place of the PAD* constants.
   Each name is the action the game tests it for; the comment on the line
   names the default pad button. The keep-separate rule is in docs/us-port.md.
   The cd_wait_* words after them are read by cd_wait_animate_loading_tiles. */
extern u32 pad_action_mask;
extern u32 pad_menu_mask;
extern u32 pad_square_mask;
extern u32 pad_primary_magic_mask;
extern u32 pad_secondary_shortcut_mask;
extern u32 pad_start_mask;
extern u32 pad_strafe_right_mask;
extern u32 pad_look_up_mask;
extern u32 pad_strafe_left_mask;
extern u32 pad_look_down_mask;
extern u32 pad_move_forward_mask;
extern u32 pad_move_back_mask;
extern u32 pad_turn_right_mask;
extern u32 pad_turn_left_mask;
extern u32 DAT_8006e5a0;
extern s32 cd_wait_frame;
extern s32 cd_wait_step;
extern s32 cd_wait_tile_x;
extern s32 cd_wait_tile_y;

#endif
