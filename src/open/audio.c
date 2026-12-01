#include <kf/lib/address.h>
#include <kf/open/opening.h>
#include <kf/lib/audio.h>
#include <kf/lib/display.h>
#include <psyq/libc.h>

/* OPEN-only sweep state: a fade level, a phase (0 fades in, 127 is done, and
 * 1..12 sweep rows), and a frame counter. */
DATA(0x8003e718, 0x4, ".sdata")
s32 sweep_fade_level = 0;
DATA(0x8003e71c, 0x4, ".sdata")
s32 sweep_phase = 0;
DATA(0x8003e720, 0x4, ".sdata")
s32 sweep_frame = 0;

/* OP.D holds the title TIM images, the VAB header and body, then the title
 * and movie sequences. */
enum {
    OPENING_IMAGE_BYTES = 0x4e400,
    OPENING_VAB_BODY_BYTES = 0x34ca0
};

DATA(0x800a6628, 0x4, ".bss")
u_long *title_music_buf;
DATA(0x800a6630, 0x4, ".bss")
u_long *movie_snd_score;
DATA(0x800a6650, 0x2, ".bss")
short bank_handle;
DATA(0x800a6660, 0x4, ".bss")
u8 *audio_vab_header;
DATA(0x800a6f58, 0x2, ".bss")
short title_music;
DATA(0x800a6f60, 0x2, ".bss")
short intro_score;

ADDRESS(0x80012348, 0x2f0)
void opening_open_audio(void)
{
    u8 *cursor = op_file;

    tim_upload_images(cursor);
    cursor += OPENING_IMAGE_BYTES;
    memcpy((void *)audio_vab_header, (const void *)cursor, KF_OPENING_VAB_HEADER_BYTES);
    cursor += KF_OPENING_VAB_HEADER_BYTES;
    bank_handle = SsVabOpenHead(audio_vab_header, -1);
    if (bank_handle != -1 && SsVabTransBody(cursor, bank_handle) == bank_handle) {
        SsVabTransCompleted(SS_WAIT_COMPLETED);
    }
    cursor += OPENING_VAB_BODY_BYTES;
    memcpy((void *)title_music_buf, (const void *)cursor, KF_OPENING_TITLE_SEQUENCE_BYTES);
    cursor += KF_OPENING_TITLE_SEQUENCE_BYTES;
    memcpy((void *)movie_snd_score, (const void *)cursor, KF_OPENING_MOVIE_SEQUENCE_BYTES);
    title_music = SsSeqOpen(title_music_buf, bank_handle);
    intro_score = SsSeqOpen(movie_snd_score, bank_handle);
    DrawSync(0);
    free((void *)op_file);
}

enum {
    SWEEP_FADE_STEP = 2,
    SWEEP_FADE_IN_END = 65,
    SWEEP_ROWS = 12,
    SWEEP_PHASES = 13,
    SWEEP_PHASE_DONE = 127,
    SWEEP_FRAME_LIMIT = 88,
    SWEEP_OT_DEPTH = 200,
    /* CLUT row (y) of the fade-in phase and of the sweep phases; each CLUT row is 64 entries. */
    SWEEP_CLUT_ROW_FADE_IN = 0x1eb,
    SWEEP_CLUT_ROW_PHASE = 0x1ec,
    SWEEP_RECT_X = 0xc0,
    SWEEP_BAR_Y = 0x66,
    SWEEP_LABEL_Y = 0x8a,
    SWEEP_LABEL_V = 0xe7
};

/* The sweep rows spell the CLUT as row * 64 + 1 (getClut(16, row)); retail
 * adds the x term with addiu where getClut's `|` emits ori. */
ADDRESS(0x80012638, 0x6f0)
s32 opening_title_sweep(s32 mode)
{
    s32 i;

    if (mode == 2) {
        sweep_fade_level = 0;
        sweep_phase = 0;
        sweep_frame = 0;
        return 0;
    }
    if (mode == 0) {
        if (sweep_phase == 0) {
            sweep_fade_level += SWEEP_FADE_STEP;
            if (sweep_fade_level >= SWEEP_FADE_IN_END) {
                sweep_phase = 1;
            }
        }
    } else if (mode == 1) {
        sweep_fade_level -= SWEEP_FADE_STEP;
        if (sweep_fade_level < 0) {
            sweep_fade_level = 0;
        }
    }
    if (mode == 0 && sweep_phase == 0) {
        for (i = 0; i < SWEEP_ROWS; i++) {
            primitive_buffer_begin_poly_ft4();
            setTPage(current_poly_ft4, 0, 1, 896, 0);
            current_poly_ft4->clut = (SWEEP_CLUT_ROW_FADE_IN - i) * 64 + 1;
            setRGB0(current_poly_ft4, (u8)sweep_fade_level, (u8)sweep_fade_level, (u8)sweep_fade_level);
            setXYWH(current_poly_ft4, SWEEP_RECT_X + i * 2, 102 + i, 255, 36);
            setUVWH(current_poly_ft4, 0, 160, 255, 72);
            primitive_buffer_commit_poly_ft4(SWEEP_OT_DEPTH - i);
        }
    } else if (mode == 0 && sweep_phase != SWEEP_PHASE_DONE) {
        for (i = 0; i < SWEEP_PHASES - sweep_phase; i++) {
            primitive_buffer_begin_poly_ft4();
            setTPage(current_poly_ft4, 0, 1, 896, 0);
            current_poly_ft4->clut = (SWEEP_CLUT_ROW_PHASE - sweep_phase - i) * 64 + 1;
            setRGB0(current_poly_ft4, (u8)sweep_fade_level, (u8)sweep_fade_level, (u8)sweep_fade_level);
            setXYWH(current_poly_ft4, SWEEP_RECT_X + i * 2, 102 + i, 255, 36);
            setUVWH(current_poly_ft4, 0, 160, 255, 72);
            primitive_buffer_commit_poly_ft4(SWEEP_OT_DEPTH - i);
        }
        sweep_phase++;
        if (sweep_phase == SWEEP_PHASES) {
            sweep_phase = SWEEP_PHASE_DONE;
        }
        VSync(0);
    } else {
        primitive_buffer_begin_poly_ft4();
        setTPage(current_poly_ft4, 0, 1, 896, 0);
        current_poly_ft4->clut = getClut(16, 480);
        setRGB0(current_poly_ft4, (u8)sweep_fade_level, (u8)sweep_fade_level, (u8)sweep_fade_level);
        setXYWH(current_poly_ft4, SWEEP_RECT_X, SWEEP_BAR_Y, 255, 36);
        setUVWH(current_poly_ft4, 0, 160, 255, 72);
        primitive_buffer_commit_poly_ft4(SWEEP_OT_DEPTH);
        if (mode == 1 || sweep_frame >= SWEEP_FRAME_LIMIT) {
            primitive_buffer_begin_poly_ft4();
            setTPage(current_poly_ft4, 0, 1, 896, 0);
            current_poly_ft4->clut = getClut(16, 480);
            SetSemiTrans(current_poly_ft4, 1);
            if (mode == 0) {
                i = sweep_frame - (SWEEP_FRAME_LIMIT - 1);
                if (sweep_fade_level + 12 < i) {
                    i = sweep_fade_level + 12;
                }
            } else {
                i = sweep_fade_level;
            }
            setRGB0(current_poly_ft4, i, i, i);
            setXYWH(current_poly_ft4, SWEEP_RECT_X, SWEEP_LABEL_Y, 255, 12);
            setUVWH(current_poly_ft4, 0, SWEEP_LABEL_V, 255, 24);
            primitive_buffer_commit_poly_ft4(SWEEP_OT_DEPTH);
        }
    }
    sweep_frame++;
    if (mode == 0) {
        return sweep_frame;
    }
    if (mode == 1) {
        return sweep_fade_level == 0;
    }
    return 1;
}
