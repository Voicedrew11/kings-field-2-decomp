#ifndef MOVIE_STREAM_H
#define MOVIE_STREAM_H
#include <kf/lib/bool.h>
#include <kf/lib/types.h>
#include <psyq/cd.h>
#include <psyq/press.h>

typedef struct {
    u_long *vlcbuf[2];
    int vlcid;
    u_short *imgbuf;
    RECT rect[2];
    int rectid;
    RECT slice;
    Bool isdone;
} DECENV;

enum {
    STR_FRAME_ANY = 0x0fffffff
};

typedef char decenv_size[sizeof(DECENV) == 0x30 ? 1 : -1];

void strSetDefDecEnv(void);
void strInit(CdlLOC *loc);
void strCallback(void);
int strNextVlc(void);
u_long *strNext(DECENV *env);
void strSync(DECENV *env);
void strKickCD(CdlLOC *loc);

#endif
