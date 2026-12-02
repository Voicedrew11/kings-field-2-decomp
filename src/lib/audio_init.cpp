#include <kf/lib/audio.h>

enum {
    AUDIO_REVERB_DEPTH = 32,
    AUDIO_SERIAL_VOLUME = 127,
    AUDIO_MASTER_VOLUME_MAX = 127
};

#ifdef KF_END

s16 end_vab;
#else
char seq_table[SS_SEQ_TABSIZ * AUDIO_SEQUENCE_CAPACITY * AUDIO_TRACKS_PER_SEQUENCE];
#endif

void audio_initialize(void)
{
    SsInit();
#ifdef KF_END
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    SsSetSerialVol(SS_SERIAL_A, AUDIO_SERIAL_VOLUME, AUDIO_SERIAL_VOLUME);
    SsSetMVol(AUDIO_MASTER_VOLUME_MAX, AUDIO_MASTER_VOLUME_MAX);
#else
    SsSetTickMode(SS_TICK60);
    SsSetTableSize(audio_sequence_table, AUDIO_SEQUENCE_CAPACITY, AUDIO_TRACKS_PER_SEQUENCE);
    SsUtSetReverbType(SS_REV_TYPE_HALL);
    SsUtReverbOn();
    SsUtSetReverbDepth(AUDIO_REVERB_DEPTH, AUDIO_REVERB_DEPTH);
    SsStart2();
    SsSetMVol(0, 0);
    SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
    SsSetSerialVol(SS_SERIAL_A, AUDIO_SERIAL_VOLUME, AUDIO_SERIAL_VOLUME);
#endif
}
