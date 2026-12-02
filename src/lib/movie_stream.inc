typedef struct {
    StHEADER header;
    u_long headm;
    u_long headv;
} StrSectorHeader;

void strSetDefDecEnv(void)
{
    dec.vlcbuf[0] = vlcbuf0;
    dec.vlcbuf[1] = vlcbuf1;
    dec.vlcid = 0;
    dec.imgbuf = imgbuf;
    dec.rectid = 0;
    dec.isdone = FALSE;
    setRECT(&dec.rect[0], 0, 0, SCR_WIDTH, SCR_HEIGHT);
    setRECT(&dec.rect[1], 0, SCR_HEIGHT, SCR_WIDTH, SCR_HEIGHT);
    setRECT(&dec.slice, 0, 0, SLICE_WIDTH_PIXELS, SCR_HEIGHT);
}

void strInit(CdlLOC *loc)
{
    DecDCTReset(0);
    Rewind_Switch = FALSE;
    DecDCToutCallback(strCallback);
    StSetRing(Ring_Buff, RING_SIZE);
    StSetStream(0, 1, STR_FRAME_ANY, NULL, NULL);
    strKickCD(loc);
}

void strCallback(void)
{
    LoadImage(&dec.slice, (u_long *)dec.imgbuf);
    dec.slice.x += dec.slice.w;
    if (dec.slice.x < dec.rect[dec.rectid].x + dec.rect[dec.rectid].w) {
        DecDCTout((u_long *)dec.imgbuf, dec.slice.w * dec.slice.h / 2);
    } else {
        dec.isdone = TRUE;
        dec.rectid = dec.rectid ? 0 : 1;
        dec.slice.x = dec.rect[dec.rectid].x;
        dec.slice.y = dec.rect[dec.rectid].y;
    }
}

int strNextVlc(void)
{
    int cnt = WAIT_TIME;
    u_long *next;

    while ((next = strNext(&dec)) == NULL) {
        if (--cnt == 0) {
            return -1;
        }
    }
    dec.vlcid = dec.vlcid ? 0 : 1;
    DecDCTvlc(next, dec.vlcbuf[dec.vlcid]);
    StFreeRing(next);
    return 0;
}

u_long *strNext(DECENV *env)
{
    u_long *addr;
    StrSectorHeader *sector;
    int cnt = WAIT_TIME;

    while (StGetNext(&addr, (u_long **)&sector)) {
        if (--cnt == 0) {
            return NULL;
        }
    }
    if (addr[0] != sector->headm || addr[1] != sector->headv) {
        StFreeRing(addr);
        return NULL;
    }
#ifndef KF_END

    StrFrame = sector->header.frameCount;
#endif
    if (sector->header.frameCount > movie_last_frame) {
        Rewind_Switch = TRUE;
    }
    return addr;
}

void strSync(DECENV *env)
{
    u_long cnt = WAIT_TIME;

    while (!env->isdone) {
        if (--cnt == 0) {
            env->isdone = TRUE;
            env->rectid = env->rectid ? 0 : 1;
            env->slice.x = env->rect[env->rectid].x;
            env->slice.y = env->rect[env->rectid].y;
        }
    }
    env->isdone = FALSE;
}

void strKickCD(CdlLOC *loc)
{
    while (CdSeekL(loc) == 0) {
    }
    while (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT) == 0) {
    }
}
