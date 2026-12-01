#include <kf/open/opening.h>
#include <kf/lib/audio.h>
#include <kf/lib/display.h>
#include <psyq/pad.h>

/* Title elements fade in to PEAK_LEVEL, then settle back to REST_LEVEL. */
enum {
    TITLE_FADE_STEP = 6,
    TITLE_PEAK_LEVEL = 144,
    TITLE_REST_LEVEL = 96,
    PROMPT_PULSE_STEP = 3,
    PROMPT_PULSE_HIGH = 97,
    PROMPT_PULSE_LOW = 48,
    TITLE_BACKDROP_LEVEL = 32,
    TITLE_BACKDROP_WIDTH = 640,
    TITLE_BACKDROP_OT_DEPTH = 100,
    TITLE_OT_DEPTH = 200,
    /* The banner is two abutting quads on one line of the title screen. */
    BANNER_LEFT_X = 132,
    BANNER_RIGHT_X = 388,
    BANNER_Y = 172,
    BANNER_LEFT_WIDTH = 255,
    BANNER_RIGHT_WIDTH = 128,
    BANNER_HEIGHT = 32,
    PRIMITIVE_BRIGHTNESS = 64,
    /* Voice played when a title choice is made. */
    CHOICE_VOICE_PROGRAM = 10,
    CHOICE_VOICE_NOTE = 60,
    CHOICE_VOICE_VOLUME = 64
};

s32 title_level = 0;
TitlePhase title_phase = TITLE_PHASE_FADE_IN;
s32 banner_level = 0;
TitlePhase banner_phase = TITLE_PHASE_FADE_IN;
s32 prompt_level = PROMPT_PULSE_LOW;
PromptPhase prompt_phase = PROMPT_PHASE_BRIGHTEN;
u32 pad_previous_buttons = 0;

/* Draws the backdrop and the four title tiles; returns true once settled. */
b32 opening_draw_title(TitleMode mode)
{
    b32 settled = FALSE;

    if (mode == TITLE_SHOW) {
        title_phase = TITLE_PHASE_SETTLE;
        title_level = TITLE_REST_LEVEL;
    } else if (mode == TITLE_RESET) {
        title_level = 0;
        title_phase = TITLE_PHASE_FADE_IN;
        return FALSE;
    }
    primitive_buffer_begin_poly_ft4();
    setRGB0(current_poly_ft4, TITLE_BACKDROP_LEVEL, TITLE_BACKDROP_LEVEL, TITLE_BACKDROP_LEVEL);
    setTPage(current_poly_ft4, 2, 0, 640, 0);
    setXYWH(current_poly_ft4, 0, 0, TITLE_BACKDROP_WIDTH, DISPLAY_HEIGHT);
    setUVWH(current_poly_ft4, 0, 0, 242, 239);
    primitive_buffer_commit_poly_ft4(TITLE_BACKDROP_OT_DEPTH);
    if (title_phase == TITLE_PHASE_FADE_IN) {
        title_level += TITLE_FADE_STEP;
        if (title_level >= TITLE_PEAK_LEVEL) {
            title_phase = TITLE_PHASE_SETTLE;
        }
    } else if (title_level > TITLE_REST_LEVEL) {
        title_level -= TITLE_FADE_STEP;
    } else {
        settled = TRUE;
    }
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 2, 1, 640, 256);
    setRGB0(current_poly_ft4, title_level, title_level, title_level);
    setXYWH(current_poly_ft4, 20, 55, 256, 121);
    setUVWH(current_poly_ft4, 0, 0, 255, 121);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 2, 1, 896, 256);
    setRGB0(current_poly_ft4, title_level, title_level, title_level);
    setXYWH(current_poly_ft4, 276, 55, 44, 121);
    setUVWH(current_poly_ft4, 0, 0, 44, 121);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 2, 1, 640, 256);
    setRGB0(current_poly_ft4, title_level, title_level, title_level);
    setXYWH(current_poly_ft4, 320, 55, 256, 121);
    setUVWH(current_poly_ft4, 0, 128, 255, 121);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 2, 1, 896, 256);
    setRGB0(current_poly_ft4, title_level, title_level, title_level);
    setXYWH(current_poly_ft4, 576, 55, 44, 121);
    setUVWH(current_poly_ft4, 0, 128, 44, 121);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
    return settled;
}

/* Draws the banner under the title; returns true once settled. */
b32 opening_draw_banner(TitleMode mode)
{
    b32 settled = FALSE;

    if (mode == TITLE_SHOW) {
        banner_phase = TITLE_PHASE_SETTLE;
        banner_level = TITLE_REST_LEVEL;
    } else if (mode == TITLE_RESET) {
        banner_level = 0;
        banner_phase = TITLE_PHASE_FADE_IN;
        return FALSE;
    }
    if (banner_phase == TITLE_PHASE_FADE_IN) {
        banner_level += TITLE_FADE_STEP;
        if (banner_level >= TITLE_PEAK_LEVEL) {
            banner_phase = TITLE_PHASE_SETTLE;
        }
    } else if (banner_level > TITLE_REST_LEVEL) {
        banner_level -= TITLE_FADE_STEP;
    } else {
        settled = TRUE;
    }
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 0, 1, 896, 0);
    current_poly_ft4->clut = getClut(0, 500);
    SetSemiTrans((void *)current_poly_ft4, 1);
    setRGB0(current_poly_ft4, banner_level, banner_level, banner_level);
    setXYWH(current_poly_ft4, BANNER_LEFT_X, BANNER_Y, BANNER_LEFT_WIDTH, BANNER_HEIGHT);
    setUVWH(current_poly_ft4, 0, 0, BANNER_LEFT_WIDTH, BANNER_HEIGHT);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 0, 1, 896, 0);
    current_poly_ft4->clut = getClut(0, 500);
    SetSemiTrans((void *)current_poly_ft4, 1);
    setRGB0(current_poly_ft4, banner_level, banner_level, banner_level);
    setXYWH(current_poly_ft4, BANNER_RIGHT_X, BANNER_Y, BANNER_RIGHT_WIDTH, BANNER_HEIGHT);
    setUVWH(current_poly_ft4, 0, BANNER_HEIGHT, BANNER_RIGHT_WIDTH, BANNER_HEIGHT);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
    return settled;
}

/* Draws the prompt; TITLE_ANIMATE makes it pulse. */
void opening_draw_prompt(TitleMode mode)
{
    if (prompt_phase == PROMPT_PHASE_BRIGHTEN) {
        prompt_level += PROMPT_PULSE_STEP;
        if (prompt_level >= PROMPT_PULSE_HIGH) {
            prompt_phase = PROMPT_PHASE_DIM;
        }
    } else {
        prompt_level -= PROMPT_PULSE_STEP;
        if (prompt_level < PROMPT_PULSE_LOW) {
            prompt_phase = PROMPT_PHASE_BRIGHTEN;
        }
    }
    primitive_buffer_begin_poly_ft4();
    setTPage(current_poly_ft4, 0, 1, 896, 0);
    current_poly_ft4->clut = getClut(0, 501);
    SetSemiTrans((void *)current_poly_ft4, 1);
    if (mode == TITLE_ANIMATE) {
        setRGB0(current_poly_ft4, prompt_level, prompt_level, prompt_level);
    }
    setXYWH(current_poly_ft4, 287, 204, 64, 12);
    setUVWH(current_poly_ft4, 0, 128, 64, 12);
    primitive_buffer_commit_poly_ft4(TITLE_OT_DEPTH);
}

/* A newly pressed D-pad direction, START or SELECT starts the game. Counts
 * every polled frame in IDLE_FRAMES. */
OpeningChoice opening_poll_pad(const TitleMode *prompt_mode, s32 *idle_frames)
{
    OpeningChoice choice = OPENING_NO_CHOICE;
    u32 buttons = PadRead(1);

    if ((buttons & PADRup && !(pad_previous_buttons & PADRup))
        || (buttons & PADRright && !(pad_previous_buttons & PADRright))
        || (buttons & PADRdown && !(pad_previous_buttons & PADRdown))
        || (buttons & PADRleft && !(pad_previous_buttons & PADRleft))
        || (buttons & PADstart && !(pad_previous_buttons & PADstart))
        || (buttons & PADselect && !(pad_previous_buttons & PADselect))) {
        audio_play_voice(bank_handle, CHOICE_VOICE_PROGRAM, 0, CHOICE_VOICE_NOTE,
            CHOICE_VOICE_VOLUME, CHOICE_VOICE_VOLUME);
        choice = OPENING_START_GAME;
    }
    pad_previous_buttons = buttons;
    (*idle_frames)++;
    return choice;
}

void primitive_buffer_begin_poly_ft4(void)
{
    SetPolyFT4(current_poly_ft4);
    setRGB0(current_poly_ft4, PRIMITIVE_BRIGHTNESS, PRIMITIVE_BRIGHTNESS, PRIMITIVE_BRIGHTNESS);
}

/* Darkens the quad by open_screen_shade, then links it at DEPTH. */
void primitive_buffer_commit_poly_ft4(s32 depth)
{
    u8 level;

    if (open_screen_shade != 0) {
        level = current_poly_ft4->r0;
        if (level < open_screen_shade) {
            level = 0;
        } else {
            level -= open_screen_shade;
        }
        setRGB0(current_poly_ft4, level, level, level);
    }
    AddPrim((void *)&display_current->ordering_table[depth], (void *)current_poly_ft4);
    current_poly_ft4++;
}
