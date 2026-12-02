#ifndef KF_AREA_FDAT11_H
#define KF_AREA_FDAT11_H
#include <kf/lib/types.h>

typedef struct FdatSaveWords {
    u32 words[4];
} FdatSaveWords;

typedef struct FdatSaveBytes {
    u8 bytes[8];
} FdatSaveBytes;

#endif
