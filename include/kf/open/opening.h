#ifndef OPEN_OPENING_H
#define OPEN_OPENING_H
#include <kf/lib/bool.h>
#include <kf/lib/types.h>
#include <kf/lib/enum.h>
#include <sys/types.h>

enum class TitleMode:s32 {
TITLE_ANIMATE = 0,
TITLE_SHOW = 1,
TITLE_RESET = 2
    }; using enum TitleMode;

    enum class TitleSweepMode:s32 {
TITLE_SWEEP_FADE_IN = 0,
TITLE_SWEEP_FADE_OUT = 1,
TITLE_SWEEP_RESET = 2
    }; using enum TitleSweepMode;

    enum class OpeningChoice:s32 {
    OPENING_NO_CHOICE = 0,
OPENING_START_GAME = 1,
OPENING_PLAY_MOVIE = 2
    }; using enum OpeningChoice;

    enum class TitlePhase:s32 {
    TITLE_PHASE_FADE_IN = 0,
TITLE_PHASE_SETTLE = 1
    }; using enum TitlePhase;

    enum class PromptPhase:s32 {
    PROMPT_PHASE_BRIGHTEN = 0,
PROMPT_PHASE_DIM = 1
    }; using enum PromptPhase;

    enum class OpeningState:s32 {
    OPENING_STATE_TITLE_FADE_IN = 0,
OPENING_STATE_BANNER_FADE_IN = 1
    }; using enum OpeningState;

    enum {
    OPENING_VAB_HEADER_BYTES = 0x1a20,
    OPENING_TITLE_SEQUENCE_BYTES = 0x670,
    OPENING_MOVIE_SEQUENCE_BYTES = 0x1c68,
    OPENING_SEQUENCE_VOLUME = 64
};

extern u8 *op_file;
extern u_long *title_music_buf;
extern u_long *movie_snd_score;
extern short title_music;
extern short intro_score;

void opening_fade_out(TitleMode prompt_mode);
void opening_load_data(void);
void opening_open_audio(void);
b32 opening_draw_title(TitleMode mode);
b32 opening_draw_banner(TitleMode mode);
void opening_draw_prompt(TitleMode mode);
OpeningChoice opening_poll_pad(const TitleMode *prompt_mode, s32 *idle_frames);
void primitive_buffer_begin_poly_ft4(void);
void primitive_buffer_commit_poly_ft4(s32 depth);
void tim_upload_images(u8 *tim_data);
void audio_play_voice(s16 vab_id, s16 program, s16 tone, s16 note, s16 left_volume, s16 right_volume);
s32 opening_play_movie(s32 movie);
s32 opening_title_sweep(TitleSweepMode mode);

#endif
