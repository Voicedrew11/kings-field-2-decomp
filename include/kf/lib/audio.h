#ifndef AUDIO_H
#define AUDIO_H
#include <kf/lib/types.h>
#include <psyq/audio.h>

enum {
    AUDIO_SEQUENCE_CAPACITY = 2,
    AUDIO_TRACKS_PER_SEQUENCE = 1
};

#ifdef KF_OPEN
#define audio_sequence_table seq_table
#endif

extern char audio_sequence_table[SS_SEQ_TABSIZ * AUDIO_SEQUENCE_CAPACITY * AUDIO_TRACKS_PER_SEQUENCE];
extern u8 *audio_vab_header;
extern short bank_handle;
extern u_long *audio_sequence_data;
extern short audio_sequence_id;

extern u8 _svm_vab_pg[0x40];

void audio_initialize(void);

#endif
