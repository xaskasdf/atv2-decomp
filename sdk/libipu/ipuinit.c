// cc: 2.9+2.96 -O2 -G0
/* libipu: sceIpuInit */
#include "../include/kernel.h"
#include "../include/hw.h"

#define D4_CHCR    (*(volatile u_int *)0x1000b400)
#define D_ENABLER  (*(volatile u_int *)0x1000f520)
#define D_ENABLEW  (*(volatile u_int *)0x1000f590)
#define IPU_CMD    (*(volatile u_int *)0x10002000)
#define IPU_CTRL   (*(volatile u_int *)0x10002010)
#define IPU_IN_FIFO 0x10007010
#define IPU_WAIT() while ((int)IPU_CTRL < 0)

extern volatile HwQuad s_quant[]; /* 0x00410a50 */
extern volatile HwQuad s_vqClut[]; /* 0x00410aa0 */

/* 0x00359aa8 (104 B) write D4_CHCR while the DMA controller is held */
static void setD4_CHCR_init(u_int v)
{
    DIntr();
    D_ENABLEW = D_ENABLER | 0x10000;
    D4_CHCR = v;
    D_ENABLEW = D_ENABLER & ~0x10000;
    EIntr();
}

/* 0x00359b10 (624 B) reset the unit and load the default matrices, colour table and threshold */
void sceIpuInit(void)
{
    setD4_CHCR_init(1);
    IPU_CTRL = 0x40000000;          /* reset */
    IPU_WAIT();
    IPU_CMD = 0;                    /* BCLR */
    IPU_WAIT();
    HW_WRITE128(IPU_IN_FIFO, s_quant[0]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[1]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[2]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[3]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[4]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[4]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[4]);
    HW_WRITE128(IPU_IN_FIFO, s_quant[4]);
    IPU_CMD = 0x50000000;           /* SETIQ, intra */
    IPU_WAIT();
    IPU_CMD = 0x58000000;           /* SETIQ, non intra */
    IPU_WAIT();
    HW_WRITE128(IPU_IN_FIFO, s_vqClut[0]);
    HW_WRITE128(IPU_IN_FIFO, s_vqClut[1]);
    IPU_CMD = 0x60000000;           /* SETVQ */
    IPU_WAIT();
    IPU_CMD = 0x90000000;           /* SETTH */
    IPU_WAIT();
    IPU_CTRL = 0x40000000;
    IPU_WAIT();
    IPU_CMD = 0;
    IPU_WAIT();
}
