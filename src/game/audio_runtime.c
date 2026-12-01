#include <kf/lib/null.h>
#include <kf/game/audio.h>
#include <kf/game/cd.h>
#include <kf/game/collision_cache.h>
#include <kf/game/player.h>
#include <kf/lib/audio.h>
#include <kf/lib/math.h>
#include <psyq/audio.h>
#include <psyq/kernel.h>
#include <LIBSPU.H>

enum {
    AUDIO_VAB_STREAM_BUFFER_BYTES = 0x1000,
    AUDIO_VAB_STREAM_BUFFER_COUNT = AUDIO_VAB_STREAM_POOL_COUNT + 1,
    AUDIO_MAIN_VAB_HEADER_BUFFER_BYTES = 0x2800,
    AUDIO_SEQUENCE_BUFFER_BYTES = 0x3000,
    AUDIO_REVERB_DEPTH = 40,
    AUDIO_SEQUENCE_VOLUME = 60
};

char ss_sep_area[SS_SEQ_TABSIZ * AUDIO_SEQUENCE_CAPACITY * AUDIO_TRACKS_PER_SEQUENCE];

/* Five pooled VAB headers and the dedicated stream-slot-6 header use 0x1000 bytes each. */
u8 sound_bank_transfer_buffer[AUDIO_VAB_STREAM_BUFFER_COUNT][AUDIO_VAB_STREAM_BUFFER_BYTES];
typedef char audio_vab_stream_buffers_size[
        sizeof(sound_bank_transfer_buffer) == 0x6000 ? 1 : -1];

/* Unreferenced: retail reserves an exported COMMON slot here that no retail
 * code reads or writes. Its type, purpose and original spelling are unknown;
 * the name fits PSYLINK's bucket order. */
u8 unused_slots_b9dc[0xb40];

u8 bank_head_buf[AUDIO_MAIN_VAB_HEADER_BUFFER_BYTES];

GameAudioState sound_status;

u8 seq_data[AUDIO_SEQUENCE_BUFFER_BYTES];

/* Unreferenced: retail reserves an exported COMMON slot here that no retail
 * code reads or writes. Its type, purpose and original spelling are unknown;
 * the name fits PSYLINK's bucket order. */
u8 unref_buf_c59c[8];

void audio_initialize_runtime(void)
{
    AudioVabSlot *vab_slot;
    AudioVoiceHandle *voice;
    AudioVabStreamSlot *stream_slot;
    u8 *stream_buffer;
    s32 index;

    SsInit();
    SsSetMVol(0, 0);
    SsSetTableSize(ss_sep_area, AUDIO_SEQUENCE_CAPACITY,
        AUDIO_TRACKS_PER_SEQUENCE);
    SsSetTickMode(SS_TICK60);
    SsStart2();
    SsUtSetReverbType(SS_REV_TYPE_STUDIO_C);
    SsUtReverbOn();
    SsUtSetReverbDepth(AUDIO_REVERB_DEPTH, AUDIO_REVERB_DEPTH);

    sound_status.sequence_buffer = (u_long *)seq_data;
    sound_status.sequence_active = FALSE;
    sound_status.sequence_ready = FALSE;
    vab_slot = sound_status.vab_slots;
    index = AUDIO_VAB_SLOT_COUNT - 1;
    do {
        vab_slot->vab_id = AUDIO_VAB_ID_NONE;
        vab_slot->stream_slot = NULL;
        vab_slot++;
        index--;
    } while (index != -1);

    voice = sound_status.voices.handles;
    index = AUDIO_VOICE_HANDLE_COUNT - 1;
    do {
        voice->voice_id = AUDIO_VOICE_ID_NONE;
        voice++;
        index--;
    } while (index != -1);

    stream_slot = sound_status.vab_stream_slots;
    index = 0;
    stream_buffer = sound_bank_transfer_buffer[1];
    for (; index < AUDIO_VAB_STREAM_SLOT_COUNT; index++) {
        stream_slot->state = AUDIO_VAB_STREAM_FREE;
        stream_slot->buffer = stream_buffer;
        stream_slot++;
        stream_buffer += AUDIO_VAB_STREAM_BUFFER_BYTES;
    }
    sound_status.vab_stream_slots[AUDIO_VAB_STREAM_SLOT_FOR_VAB_1].buffer =
        bank_head_buf;
    sound_status.vab_stream_slots[AUDIO_VAB_STREAM_SLOT_FOR_VAB_0].buffer =
        sound_bank_transfer_buffer[0];
}

void audio_start_sequence(void)
{
    if (cur_avatar_status.audio_music_enabled != PLAYER_OPTION_OFF && sound_status.sequence_ready != 0) {
        sound_status.sequence_id = SsSeqOpen(
            sound_status.sequence_buffer, sound_status.vab_slots[AUDIO_SEQUENCE_VAB_SLOT].vab_id);
        SsSeqSetVol(sound_status.sequence_id, AUDIO_SEQUENCE_VOLUME, AUDIO_SEQUENCE_VOLUME);
        SsSeqPlay(sound_status.sequence_id, SSPLAY_PLAY, SSPLAY_INFINITY);
        sound_status.sequence_active = TRUE;
        SsSetMVol(AUDIO_VOLUME_MAX, AUDIO_VOLUME_MAX);
    }
}

void audio_stop_sequence(void)
{
    if (sound_status.sequence_active == TRUE) {
        SsSeqStop(sound_status.sequence_id);
        SsSeqClose(sound_status.sequence_id);
        sound_status.sequence_active = FALSE;
    }
}

void audio_shutdown(void)
{
    AudioVabSlot *slot;
    s32 index;

    SsSetMVol(0, 0);
    if (sound_status.sequence_active == TRUE) {
        SsSeqSetVol(sound_status.sequence_id, 0, 0);
        SsSeqStop(sound_status.sequence_id);
        SsSeqClose(sound_status.sequence_id);
    }
    slot = sound_status.vab_slots;
    index = AUDIO_VAB_SLOT_COUNT - 1;
    do {
        if (slot->vab_id != AUDIO_VAB_ID_NONE) {
            SsVabClose(slot->vab_id);
        }
        slot++;
        index--;
    } while (index != -1);
    SsEnd();
}
