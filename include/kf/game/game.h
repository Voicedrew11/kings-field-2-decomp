#ifndef GAME_GAME_H
#define GAME_GAME_H

#include <kf/lib/enum.h>
#include <kf/lib/types.h>

enum class GameMainState:u32 {
GAME_MAIN_RUNNING = 0,
GAME_MAIN_EXIT_REQUESTED = 1,

GAME_MAIN_EXIT_ALTERNATE = 9
    }; using enum GameMainState;

    extern GameMainState main_end_flag;

void game_main_loop(void);
void game_shutdown(void);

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
