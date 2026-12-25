// cc: 2.9+2.96 -O2 -G0
/* libdma: the DMA controller. */
#include "../include/kernel.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define REG(a) (*(volatile u32 *)(a))
#define D_CTRL    REG(0x1000e000)
#define D_STAT    REG(0x1000e010)
#define D_PCR     REG(0x1000e020)
#define D_SQWC    REG(0x1000e030)
#define D_RBSR    REG(0x1000e040)
#define D_RBOR    REG(0x1000e050)
#define D_STADR   REG(0x1000e060)
#define D_ENABLER REG(0x1000f520)
#define D_ENABLEW REG(0x1000f590)

#define CHCR_START 0x100
#define DMA_TIMEOUT 0x1000000

typedef struct { u32 dir:1, p0:1, mod:2, asp:2, tte:1, tie:1, str:1, p1:7, tag:16; } DmaChcr;

typedef struct {                  /* the registers of a channel, each in its own quadword */
    DmaChcr chcr;  u32 p0[3];
    u32 madr, p1[3];
    u32 qwc,  p2[3];
    u32 tadr, p3[3];
    u32 asr0, p4[3];
    u32 asr1, p5[3], p6[8];
    u32 sadr;
} DmaChan;

#define CHCR(c) (*(volatile u32 *)&(c)->chcr)

typedef struct {
    u8 sts, std, mfd, rcycle;     /* stall source, stall drain, memory fifo drain, release cycle */
    u16 express, notify;          /* D_PCR */
    u16 sqwc, tqwc;               /* D_SQWC */
    void *rbor;                   /* ring buffer */
    u32 rbsr;
} DmaEnv;

extern DmaChan *g_dmaChan[];      /* 0x00410810 */
extern const int s_hasReset[];    /* 0x00447fa0 1: the channel may be cleared at reset */
extern const u8 s_stsBits[];      /* 0x00447fc8 */
extern const u8 s_stdBits[];      /* 0x00447fd8 */
extern const u8 s_mfdBits[];      /* 0x00447fe8 */
DmaEnv g_dmaEnv;           /* 0x004fd7c0 */

extern u32 sceDmaPause(DmaChan *);

/* 0x0034f980 (112 B) */
static void WaitDma(DmaChan *c)
{
    int n = DMA_TIMEOUT;
    while (CHCR(c) & CHCR_START) {
        if (--n < 0) {
            scePrintf("libdma: sync timeout\n");
            sceDmaPause(c);
        }
    }
}

/* 0x0034f9f0 (136 B) */
static void WatchDma(DmaChan *c, u32 addr, int timeout)
{
    int n = DMA_TIMEOUT;
    if (timeout) n = timeout;
    while (*(volatile u32 *)&c->madr < addr) {
        if (--n < 0) {
            scePrintf("libdma: sync timeout\n");
            sceDmaPause(c);
        }
    }
}

/* 0x0034fa78 (40 B) the scratchpad, as the DMA controller names it */
static u32 CheckAddress(u32 addr)
{
    if (addr >> 28 == 7) {
        addr &= 0x0fffffff;
        addr |= 0x80000000;
    }
    return addr;
}

/* 0x0034faa0 (56 B) */
static void memclr(u8 *p, int size)
{
    while (size--) *p++ = 0;
}

/* 0x0034fad8 (40 B) */
DmaChan *sceDmaGetChan(u32 id)
{
    if (id < 10) return g_dmaChan[id];
    return 0;
}

/* 0x0034fb00 (224 B) */
int sceDmaReset(int mode)
{
    DmaEnv env;
    int i, old = D_CTRL & 1;
    for (i = 0; i < 10; i++) {
        if (s_hasReset[i]) {
            volatile DmaChan *c = g_dmaChan[i];
            c->sadr = 0;
            *(volatile u32 *)&c->chcr = 0;
            c->tadr = 0;
            c->madr = 0;
            c->asr1 = 0;
            c->asr0 = 0;
        }
    }
    D_STAT = 0xff1f;
    D_STAT = D_STAT & 0xff1f0000;
    memclr((u8 *)&env, sizeof env);
    sceDmaPutEnv(&env);
    if (mode == 1) D_CTRL |= 1;
    return old;
}

/* 0x0034fbe0 (472 B) */
int sceDmaPutEnv(DmaEnv *env)
{
    u32 ctrl = D_CTRL, pcr = D_PCR, sqwc = D_SQWC, rbor = D_RBOR, rbsr = D_RBSR;

    if (env->sts >= 10) return -1;
    if (env->std >= 10) return -2;
    if (env->mfd >= 10) return -3;
    if (env->rcycle >= 7) return -4;

    ctrl = (ctrl & ~0x30) | s_stsBits[env->sts] << 4;
    ctrl = (ctrl & ~0xc0) | s_stdBits[env->std] << 6;
    ctrl = (ctrl & ~0x0c) | s_mfdBits[env->mfd] << 2;
    if (env->rcycle) {
        ctrl |= 2;
        ctrl = (ctrl & ~0x300) | (env->rcycle - 1) << 8;
    } else {
        ctrl &= ~2;
    }
    pcr = env->express << 16 | env->notify;
    sqwc = env->tqwc << 16 | env->sqwc;
    rbor = (u32)env->rbor;
    rbsr = env->rbsr;

    D_CTRL = ctrl;
    D_PCR = pcr;
    D_SQWC = sqwc;
    D_RBOR = rbor;
    D_RBSR = rbsr;
    g_dmaEnv = *env;
    return 0;
}

/* 0x0034fdb8 (56 B) */
DmaEnv *sceDmaGetEnv(DmaEnv *env)
{
    *env = g_dmaEnv;
    return env;
}

/* 0x0034fdf0 (24 B) */
u32 sceDmaPutStallAddr(u32 addr)
{
    u32 old = D_STADR;
    D_STADR = addr;
    return old;
}

/* 0x0034fe08 (104 B) a chain which starts at tag */
void sceDmaSend(DmaChan *c, void *tag)
{
    DmaChcr chcr;
    u32 addr = CheckAddress((u32)tag);
    WaitDma(c);
    if (c->tadr != 0xffffffff) c->tadr = addr;
    c->qwc = 0;
    chcr = c->chcr;
    chcr.mod = 1;
    chcr.dir = 1;
    chcr.str = 1;
    c->chcr = chcr;
}

/* 0x0034fe70 (120 B) */
void sceDmaSendN(DmaChan *c, void *data, int qwc)
{
    DmaChcr chcr;
    u32 addr = CheckAddress((u32)data);
    WaitDma(c);
    if (c->madr != 0xffffffff) c->madr = addr;
    c->qwc = qwc;
    chcr = c->chcr;
    chcr.mod = 0;
    chcr.dir = 1;
    chcr.str = 1;
    c->chcr = chcr;
}

/* 0x0034fee8 (120 B) interleaved */
void sceDmaSendI(DmaChan *c, void *data, int qwc)
{
    DmaChcr chcr;
    u32 addr = CheckAddress((u32)data);
    WaitDma(c);
    if (c->madr != 0xffffffff) c->madr = addr;
    c->qwc = qwc;
    chcr = c->chcr;
    chcr.mod = 2;
    chcr.dir = 1;
    chcr.str = 1;
    c->chcr = chcr;
}

/* 0x0034ff60 (72 B) */
void sceDmaRecv(DmaChan *c)
{
    DmaChcr chcr;
    WaitDma(c);
    c->qwc = 0;
    chcr = c->chcr;
    chcr.mod = 1;
    chcr.dir = 0;
    chcr.str = 1;
    c->chcr = chcr;
}

/* 0x0034ffa8 (128 B) */
void sceDmaRecvN(DmaChan *c, void *data, int qwc)
{
    DmaChcr chcr;
    u32 addr = CheckAddress((u32)data);
    WaitDma(c);
    if (c->madr != 0xffffffff) c->madr = addr;
    c->qwc = qwc;
    chcr = c->chcr;
    chcr.mod = 0;
    chcr.dir = 0;
    chcr.str = 1;
    c->chcr = chcr;
}

/* 0x00350028 (128 B) */
void sceDmaRecvI(DmaChan *c, void *data, int qwc)
{
    DmaChcr chcr;
    u32 addr = CheckAddress((u32)data);
    WaitDma(c);
    if (c->madr != 0xffffffff) c->madr = addr;
    c->qwc = qwc;
    chcr = c->chcr;
    chcr.mod = 2;
    chcr.dir = 0;
    chcr.str = 1;
    c->chcr = chcr;
}

/* 0x003500a8 (56 B) mode 1: do not wait, 1 = the channel runs */
int sceDmaSync(DmaChan *c, int mode, int timeout)
{
    if (mode == 1) return CHCR(c) >> 8 & 1;
    WaitDma(c);
    return 0;
}

/* 0x003500e0 (56 B) */
int sceDmaWatch(DmaChan *c, u32 addr, int mode, int timeout)
{
    if (mode == 1) return c->madr < addr;
    WatchDma(c, addr, timeout);
    return 0;
}

/* 0x00350118 (152 B) stops a channel; its CHCR, for sceDmaRestart */
u32 sceDmaPause(DmaChan *c)
{
    u32 chcr, enable, ctrl;
    int on = DIntr();
    enable = D_ENABLER;
    if (!(enable & 0x10000)) D_ENABLEW = enable | 0x10000;
    ctrl = D_CTRL;
    chcr = CHCR(c);
    CHCR(c) = chcr & ~CHCR_START;
    D_ENABLEW = enable;
    if (on) EIntr();
    return chcr;
}

/* 0x003501b0 (24 B) */
int sceDmaRestart(DmaChan *c, u32 chcr)
{
    u32 old = CHCR(c);
    CHCR(c) = chcr;
    return old >> 8 & 1;
}
