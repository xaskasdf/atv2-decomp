// cc: 2.9+2.96 -O2 -G0
/* libcdvd: the streaming calls */
#include "../include/cdvd.h"

extern int g_debug;                /* 0x00412950 */
extern volatile int g_ncmdSema;    /* 0x00412968 */
extern int g_ncmdRecv[];           /* 0x004129c0 */
extern NcmdArg g_ncmdArg;          /* 0x00412a40 */
extern struct ClientData g_ncmdClient;     /* 0x00413b10 */
extern int g_streaming;            /* 0x004143b0 */
CdRMode g_streamMode;       /* 0x00503ad8 */

extern int _sceCd_ncmd_prechk(int cmd); /* 0x00375ca0 */

/* 0x00376d28 (48 B) */
int sceCdStInit(int bufMax, int bankMax, void *iopBuf) { g_streaming = 0; return sceCdStream(bufMax, bankMax, iopBuf, 5, &g_streamMode); }

/* 0x00376d58 (56 B) */
int sceCdStStart(int lbn, CdRMode *mode) { g_streaming = 1; return sceCdStream(lbn, 0, 0, 1, mode); }

/* 0x00376d90 (48 B) */
int sceCdStSeekF(int lbn) { return sceCdStream(lbn, 0, 0, 9, &g_streamMode); }

/* 0x00376dc0 (48 B) */
int sceCdStSeek(int lbn) { return sceCdStream(lbn, 0, 0, 4, &g_streamMode); }

/* 0x00376df0 (56 B) */
int sceCdStStop(void) { g_streaming = 0; return sceCdStream(0, 0, 0, 3, &g_streamMode); }

/* 0x00376e28 (392 B) */
int sceCdStRead(int sectors, char *buf, int block, u32 *err)
{
    if (g_debug > 0) scePrintf("sceCdStRead call read size= %d mode= %d\n", sectors, block);
    if (!g_streaming) return 0;
    else {
        u32 lastErr = 0; int total = 0; u32 n, e;
        sceSifWriteBackDCache(buf, sectors * 2048);
        if (block) {
            for (;;) {
                u32 r = sceCdStream(0, sectors - total, buf + total * 2048, 2, &g_streamMode);
                n = r & 0xffff;
                e = r >> 16;
                total += n;
                if (e) {
                    lastErr = e;
                    if (g_debug > 0) scePrintf("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n", total, n, sectors, e);
                } else if (!n) sceCdDelayThread(8);
                if (total == sectors) break;
                if (e && !n) break;
            }
            if (g_debug > 0) scePrintf("sceCdStRead BLK Read Ended\n");
            *err = lastErr;
        } else {
            u32 r = sceCdStream(0, sectors, buf, 2, &g_streamMode);
            total = r & 0xffff;
            e = r >> 16;
            *err = e;
        }
        return total;
    }
}

/* 0x00376fb0 (80 B) */
int sceCdStPause(void)
{
    g_streaming = 0;
    if (g_debug > 0) scePrintf("sceCdStPause call\n");
    return sceCdStream(0, 0, 0, 7, &g_streamMode);
}

/* 0x00377000 (88 B) */
int sceCdStResume(void)
{
    g_streaming = 1;
    if (g_debug > 0) scePrintf("sceCdStResume call\n");
    return sceCdStream(0, 0, 0, 8, &g_streamMode);
}

/* 0x00377058 (72 B) */
int sceCdStStat(void)
{
    if (g_debug > 0) scePrintf("sceCdStStat call\n");
    return sceCdStream(0, 0, 0, 6, &g_streamMode);
}

/* 0x003770a0 (360 B) */
int sceCdStream(int lbn, int sectors, void *buf, int cmd, CdRMode *mode)
{
    StreamArg *arg = &g_ncmdArg.stream; int ret;
    if (!_sceCd_ncmd_prechk(15)) return 0;
    if (g_debug > 0) scePrintf("call cdreadstm call\n");
    arg->lbn = lbn;
    arg->sectors = sectors;
    arg->buf = buf;
    arg->cmd = cmd;
    if (mode) {
        arg->mode.tryCount = mode->tryCount;
        arg->mode.spindle = mode->spindle;
        arg->mode.dataPattern = mode->dataPattern;
    }
    if (g_debug > 0) scePrintf("call cdreadstm cmd\n");
    sceSifWriteBackDCache(arg, sizeof(StreamArg));
    if (sceSifCallRpc(&g_ncmdClient, 9, 0, arg, sizeof(StreamArg), g_ncmdRecv, 4, 0, 0) < 0) { SignalSema(g_ncmdSema); return 0; }
    if (g_debug > 0) scePrintf("cdread end\n");
    ret = *(int *)UNCACHED(g_ncmdRecv);
    SignalSema(g_ncmdSema);
    return ret;
}
