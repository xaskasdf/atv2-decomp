// cc: 2.9+2.96 -O2 -G0
/* libpad: the controllers, by RPC to padman.irx; the state of each pad arrives by DMA in the buffer of scePadPortOpen */
#include "../include/kernel.h"

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct { u8 func, sub, size, current; } PadActuator;
typedef struct {
    u8 data[32];
    int pad20[4];
    PadActuator act[4];           /* 0x30 */
    u8 comb[4][4];                /* 0x40 */
    u16 mode[4];                  /* 0x50 */
    int frame;                    /* 0x58 */
    int pad5c;
    u32 length;                   /* 0x60 */
    u8 config, modeId, model, pad67;
    u8 modeCount, modeOffset, actCount, combCount;
    int pad6c;
    u8 state, reqState, task, pad73;
    int pad74;
    u8 pad78, mask[4], pad7d[3];  /* 0x79 */
} PadDma;
typedef struct { int frame, send, size; u8 data[20]; } PadActData;
typedef struct { PadDma *buf; PadActData *act; PadActData *iopAddr; int dmaId; int open, pad14, pad18; } PadPort;
typedef struct { u8 p[12]; } PadVref;

struct ClientData g_padClient[2];      /* 0x00503b00 */
PadPort g_padPort[2][4];       /* 0x00503b50 */
PadActData g_act[2][4];     /* 0x00503c40 */
int g_padRpc[32];              /* 0x00503d40 */
extern int g_init;                 /* 0x004143c8 */
extern int g_warning;              /* 0x004143cc */

extern void SyncDCache(u_int lo, u_int hi); /* 0x0035aa98 */
extern void *memset(void *, int, unsigned), *memcpy(void *, const void *, unsigned);
extern char *strcpy(char *, const char *);

int scePadInit2(int mode), scePadGetModVersion(void), scePadSetReqState(int port, int slot, int state);
int scePadSetButtonInfo(int port, int slot, int info);

#define DELAY() { int i = 0x10000; while (i--) ; }

/* 0x00377208 (280 B) */
int _send_to_iop(int port, int slot)
{
    struct SifDma dma[16]; int id; u32 dst; PadActData *act = g_padPort[port][slot].act;
    if (g_padPort[port][slot].dmaId && sceSifDmaStat(g_padPort[port][slot].dmaId) >= 0) {
        if (g_warning) scePrintf("libpad: sceSifSetDma faild\n");
        return 0;
    }
    dst = (u32)g_padPort[port][slot].iopAddr;
    act->frame++;
    dst += (act->frame & 1) * 32;
    SyncDCache((u32)act, (u32)(act + 1));
    dma[0].addr = dst;
    dma[0].data = (u32)act;
    dma[0].size = 32;
    dma[0].mode = 0;
    id = sceSifSetDma(dma, 1);
    if (id == 0) {
        if (g_warning) scePrintf("libpad: sceSifSetDma faild\n");
        return 0;
    }
    g_padPort[port][slot].dmaId = id;
    return 1;
}

/* 0x00377320 (320 B) */
int scePadInit(int mode)
{
    int version;
    if (sizeof(PadDma) != 128) { scePrintf("libpad: tPadDma Structure Invalid\n"); return 0; }
    g_init = 1;
    for (;;) {
        sceSifBindRpc(&g_padClient[0], 0x80000100, 0);
        if (g_padClient[0].serve) break;
        DELAY();
    }
    for (;;) {
        sceSifBindRpc(&g_padClient[1], 0x80000101, 0);
        if (g_padClient[1].serve) break;
        DELAY();
    }
    version = scePadGetModVersion();
    if (version >> 8 != 4) {
        if (g_warning) {
            scePrintf("libpad: Module version mismatch ");
            scePrintf("[libpad.a = %d.%d, padman.irx = %d.%d]\n", 4, 0, version >> 8, version & 0xff);
        }
        return 0;
    }
    return scePadInit2(mode);
}

/* 0x00377460 (160 B) */
int scePadInit2(int mode)
{
    int slot;
    for (slot = 0; slot < 4; slot++) {
        g_padPort[0][slot].open = 0;
        g_padPort[0][slot].pad18 = 0;
        g_padPort[0][slot].pad14 = 0;
        g_padPort[1][slot].open = 0;
        g_padPort[1][slot].pad18 = 0;
        g_padPort[1][slot].pad14 = 0;
    }
    g_padRpc[0] = 16;
    g_padRpc[4] = 0;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    return g_padRpc[3];
}

/* 0x00377500 (128 B) */
int scePadEnd(void)
{
    g_padRpc[0] = 15;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    if (g_padRpc[3] == 1) g_init = 0;
    return g_padRpc[3];
}

/* 0x00377580 (488 B) */
int scePadPortOpen(int port, int slot, PadDma *buf)
{
    int i; PadActData *act; PadDma *d;
    if ((int)buf & 63) {
        if (g_warning) scePrintf("libpad: buffer addr is not 64 byte align. %08x\n", buf);
        return 0;
    }
    if (g_padPort[port][slot].open == 1) {
        if (g_warning) scePrintf("libpad: pad port is already open [%d][%d]\n", port, slot);
        return 0;
    }
    for (d = buf, i = 0; i < 2; i++, d++) {
        d->frame = 0;
        d->state = 5;
        d->reqState = 2;
        d->pad67 = 0;
        memset(d, 255, 32);
        d->length = 0;
    }
    g_padRpc[0] = 1;
    g_padRpc[1] = port;
    g_padRpc[2] = slot;
    g_padRpc[4] = (int)buf;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    act = &g_act[port][slot];
    g_padPort[port][slot].open = 1;
    g_padPort[port][slot].buf = buf;
    g_padPort[port][slot].iopAddr = ((PadActData **)g_padRpc)[5];
    g_padPort[port][slot].act = act;
    act->frame = 0;
    g_padPort[port][slot].dmaId = 0;
    return g_padRpc[3];
}

/* 0x00377768 (184 B) */
int scePadPortClose(int port, int slot)
{
    if (!g_padPort[port][slot].open) return 0;
    g_padRpc[0] = 14;
    g_padRpc[1] = port;
    g_padRpc[2] = slot;
    g_padRpc[4] = 1;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    g_padPort[port][slot].open = 0;
    return g_padRpc[3];
}

/* 0x00377820 (96 B) the newer half of the buffer */
PadDma *scePadGetDmaStr(int port, int slot)
{
    PadDma *d = g_padPort[port][slot].buf; int newer;
    SyncDCache((u32)d, (u32)(d + 2));
    newer = d[0].frame < d[1].frame;
    return &d[newer];
}

/* 0x00377880 (80 B) */
int scePadGetFrameCount(int port, int slot)
{
    if (!g_padPort[port][slot].open) return 0;
    return scePadGetDmaStr(port, slot)->frame;
}

/* 0x003778d0 (128 B) */
int scePadRead(int port, int slot, u8 *data)
{
    PadDma *d;
    if (!g_padPort[port][slot].open) return 0;
    d = scePadGetDmaStr(port, slot);
    memcpy(data, d, d->length);
    return d->length;
}

/* 0x00377950 (120 B) */
int scePadGetState(int port, int slot)
{
    PadDma *d;
    if (!g_padPort[port][slot].open) return 99;
    d = scePadGetDmaStr(port, slot);
    if (d->state == 6) {
        if (d->reqState == 2) return 5;
    }
    return d->state;
}

static const char *s_stateName[8] = { "DISCONNECT", "", "FINDCTP1", "", "", "EXECCMD", "STABLE", "ERROR" };
static const char *s_reqStateName[4] = { "COMPLETE", "FAILED", "BUSY" };

/* 0x003779c8 (56 B) */
void scePadStateIntToStr(int state, char *str)
{
    if ((u32)state < 8) strcpy(str, s_stateName[state]);
    else strcpy(str, "");
}

/* 0x00377a00 (104 B) */
int scePadSetReqState(int port, int slot, int state)
{
    if (!g_padPort[port][slot].open) return 0;
    scePadGetDmaStr(port, slot)->reqState = state;
    return 1;
}

/* 0x00377a68 (80 B) */
int scePadGetReqState(int port, int slot)
{
    if (!g_padPort[port][slot].open) return 0;
    return scePadGetDmaStr(port, slot)->reqState;
}

/* 0x00377ab8 (56 B) */
void scePadReqIntToStr(int state, char *str)
{
    if ((u32)state < 4) strcpy(str, s_reqStateName[state]);
    else strcpy(str, "");
}

/* 0x00377af0 (288 B) */
int scePadInfoAct(int port, int slot, int act, int term)
{
    PadDma *d;
    if (!g_padPort[port][slot].open) return 0;
    d = scePadGetDmaStr(port, slot);
    if (d->task != 1) return 0;
    if (d->config < 2) return 0;
    if (act >= d->actCount) return 0;
    if (act == -1) return d->actCount;
    switch (term) {
    case 1: return d->act[act].func;
    case 2: return d->act[act].sub;
    case 3: return d->act[act].size;
    case 4: return d->act[act].current;
    }
    return 0;
}

/* 0x00377c10 (288 B) */
int scePadInfoComb(int port, int slot, int list, int offset)
{
    PadDma *d;
    if (!g_padPort[port][slot].open) return 0;
    d = scePadGetDmaStr(port, slot);
    if (d->task != 1) return 0;
    if (d->config < 2) return 0;
    if (list == -1) return d->combCount;
    if (list >= d->combCount) return 0;
    switch (offset) {
    case -1: return d->comb[list][0];
    case 0: return d->comb[list][1];
    case 1: return d->comb[list][2];
    case 2: return d->comb[list][3];
    }
    return 0;
}

/* 0x00377d30 (312 B) */
int scePadInfoMode(int port, int slot, int term, int offset)
{
    PadDma *d;
    if (!g_padPort[port][slot].open) return 0;
    d = scePadGetDmaStr(port, slot);
    if (d->task != 1) return 0;
    if (d->reqState == 2) return 0;
    switch (term) {
    case 1:
        if (d->modeId == 0xf3) return 0;
        return d->modeId >> 4;
    case 2:
        if (d->config == 1) return 0;
        return d->mode[d->modeOffset];
    case 3:
        if (d->config == 1) return 0;
        return d->modeOffset;
    case 4:
        if (d->config == 1) return 0;
        if (offset == -1) return d->modeCount;
        if (offset < d->modeCount) return d->mode[offset];
        return 0;
    }
    return 0;
}

/* 0x00377e68 (184 B) */
int scePadSetMainMode(int port, int slot, int offset, int lock)
{
    g_padRpc[0] = 6;
    g_padRpc[1] = port;
    g_padRpc[2] = slot;
    g_padRpc[3] = offset;
    g_padRpc[4] = lock;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    if (g_padRpc[5] == 1) scePadSetReqState(port, slot, 2);
    return g_padRpc[5];
}

/* 0x00377f20 (192 B) */
int scePadSetActDirect(int port, int slot, const u8 *data)
{
    PadActData *act; int i, ret;
    if (scePadGetDmaStr(port, slot)->task != 1) return 0;
    act = g_padPort[port][slot].act;
    for (i = 0; i < 6; i++) act->data[i] = data[i];
    act->send = 1;
    act->size = 6;
    ret = 1;
    if (_send_to_iop(port, slot) != 1) ret = 0;
    return ret;
}

/* 0x00377fe0 (216 B) */
int scePadSetActAlign(int port, int slot, const u8 *data)
{
    int i, *rpc = g_padRpc; u8 *dst;
    rpc[0] = 8;
    rpc[1] = port;
    rpc[2] = slot;
    dst = (u8 *)&rpc[3];
    for (i = 0; i < 6; i++) dst[i] = data[i];
    if (sceSifCallRpc(&g_padClient[0], 1, 0, rpc, 128, rpc, 128, 0, 0) < 0) return 0;
    if (rpc[5] == 1) scePadSetReqState(port, slot, 2);
    return rpc[5];
}

/* 0x003780b8 (184 B) */
int scePadGetButtonMask(int port, int slot)
{
    PadDma *d;
    if (!g_padPort[port][slot].open) return 0;
    d = scePadGetDmaStr(port, slot);
    if (d->task != 1) return 0;
    if (d->config < 2) return 0;
    if (d->model < 2) return 0;
    return d->mask[0] + ((long)d->mask[1] << 8) + ((long)d->mask[2] << 16) + ((long)d->mask[3] << 24);
}

/* 0x00378170 (176 B) */
int scePadSetButtonInfo(int port, int slot, int info)
{
    g_padRpc[0] = 10;
    g_padRpc[1] = port;
    g_padRpc[2] = slot;
    g_padRpc[3] = info;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    if (g_padRpc[4] == 1) scePadSetReqState(port, slot, 2);
    return g_padRpc[4];
}

/* 0x00378220 (96 B) */
int scePadInfoPressMode(int port, int slot)
{
    if (!g_padPort[port][slot].open) return 0;
    return scePadGetButtonMask(port, slot) == 0x3ffff;
}

/* 0x00378280 (88 B) */
int scePadEnterPressMode(int port, int slot)
{
    if (!g_padPort[port][slot].open) return 0;
    return scePadSetButtonInfo(port, slot, 0xfff);
}

/* 0x003782d8 (88 B) */
int scePadExitPressMode(int port, int slot)
{
    if (!g_padPort[port][slot].open) return 0;
    return scePadSetButtonInfo(port, slot, 0);
}

/* 0x00378330 (208 B) */
int scePadSetVrefParam(int port, int slot, PadVref *param)
{
    g_padRpc[0] = 11;
    g_padRpc[1] = port;
    g_padRpc[2] = slot;
    *(PadVref *)&g_padRpc[3] = *param;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    if (g_padRpc[7] == 1) scePadSetReqState(port, slot, 2);
    return g_padRpc[7];
}

/* 0x00378400 (104 B) */
int scePadGetPortMax(void)
{
    g_padRpc[0] = 12;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    return g_padRpc[3];
}

/* 0x00378468 (104 B) */
int scePadGetSlotMax(int port)
{
    g_padRpc[0] = 13;
    g_padRpc[1] = port;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    return g_padRpc[3];
}

/* 0x003784d0 (104 B) */
int scePadGetModVersion(void)
{
    g_padRpc[0] = 18;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    return g_padRpc[3];
}

/* 0x00378538 (104 B) */
int scePadSetWarningLevel(int level)
{
    g_padRpc[0] = 20;
    g_padRpc[1] = level;
    if (sceSifCallRpc(&g_padClient[0], 1, 0, g_padRpc, 128, g_padRpc, 128, 0, 0) < 0) return 0;
    return g_padRpc[2];
}
