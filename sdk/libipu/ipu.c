// cc: 2.9+2.96 -O2 -G0
/* libipu's synchronisation part: stop, save, restart and initialise the image unit and its two DMA channels. */
#include "../include/kernel.h"

#define D3_CHCR    (*(volatile u_int *)0x1000b000)
#define D3_MADR    (*(volatile u_int *)0x1000b010)
#define D3_QWC     (*(volatile u_int *)0x1000b020)
#define D4_CHCR    (*(volatile u_int *)0x1000b400)
#define D4_MADR    (*(volatile u_int *)0x1000b410)
#define D4_TADR    (*(volatile u_int *)0x1000b430)
#define D4_QWC     (*(volatile u_int *)0x1000b420)
#define D_ENABLER  (*(volatile u_int *)0x1000f520)
#define D_ENABLEW  (*(volatile u_int *)0x1000f590)
#define IPU_CMD    (*(volatile u_int *)0x10002000)
#define IPU_CTRL   (*(volatile u_int *)0x10002010)
#define IPU_BP     (*(volatile u_int *)0x10002020)

/* 0x00359738 (104 B) write D3_CHCR while the DMA controller is held */
void setD3_CHCR(u_int v)
{
    DIntr();
    D_ENABLEW = D_ENABLER | 0x10000;
    D3_CHCR = v;
    D_ENABLEW = D_ENABLER & ~0x10000;
    EIntr();
}

/* 0x003597a0 (104 B) the same for D4_CHCR */
void setD4_CHCR(u_int v)
{
    DIntr();
    D_ENABLEW = D_ENABLER | 0x10000;
    D4_CHCR = v;
    D_ENABLEW = D_ENABLER & ~0x10000;
    EIntr();
}

/* 0x00359808 (232 B) stop both channels and keep their registers */
void sceIpuStopDMA(sceIpuDmaEnv *env)
{
    setD4_CHCR(1);
    env->d4madr = D4_MADR;
    env->d4tadr = D4_TADR;
    env->d4qwc = D4_QWC;
    env->d4chcr = D4_CHCR;
    while (IPU_CTRL & 0xf0)
        ;
    setD3_CHCR(0);
    env->d3madr = D3_MADR;
    env->d3qwc = D3_QWC;
    env->d3chcr = D3_CHCR;
    env->ipubp = IPU_BP;
    env->ipuctrl = IPU_CTRL;
}

/* 0x003598f0 (336 B) go on from a saved state: what the input FIFO still held is sent again */
void sceIpuRestartDMA(sceIpuDmaEnv *env)
{
    u_int bp = env->ipubp & 0x7f;
    u_int n = ((env->ipubp >> 16) & 3) + ((env->ipubp >> 8) & 0xf);
    u_int madr = env->d4madr - n * 16;
    u_int qwc = env->d4qwc + n;

    if (env->d3madr && env->d3qwc) {
        D3_MADR = env->d3madr;
        D3_QWC = env->d3qwc;
        setD3_CHCR(env->d3chcr | 0x100);
    }
    while ((int)IPU_CTRL < 0)
        ;
    IPU_CMD = bp;
    while ((int)IPU_CTRL < 0)
        ;
    if (madr && qwc) {
        D4_MADR = madr;
        D4_TADR = env->d4tadr;
        D4_QWC = qwc;
        setD4_CHCR(env->d4chcr | 0x100);
    }
}

/* 0x00359a40 (104 B) mode 0: wait until the unit is idle; mode 1: is it busy? */
int sceIpuSync(int mode, int timeout)
{
    int r = 0;

    switch (mode) {
    case 0:
        while ((int)IPU_CTRL < 0)
            ;
        r = 0;
        break;
    case 1:
        r = IPU_CTRL >> 31;
        break;
    }
    return r;
}
