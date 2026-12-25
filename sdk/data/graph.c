// cc: 2.96 -O2 -G0 -fdata-sections
/* libgraph, libdma, libvu0, libdev */
#include "../include/hw.h"
typedef unsigned char u8;
typedef unsigned int u32;
#define VIF(cmd, num, imm) ((cmd) << 24 | (num) << 16 | (imm))      /* the VIF codes: */
#define NOP      VIF(0x00, 0, 0)
#define STCYCL   VIF(0x01, 0, 0x0404)
#define OFFSET   VIF(0x02, 0, 0)
#define BASE     VIF(0x03, 0, 0)
#define ITOP     VIF(0x04, 0, 0)
#define STMOD    VIF(0x05, 0, 0)
#define MSKPATH3 VIF(0x06, 0, 0)
#define STMASK   VIF(0x20, 0, 0)

typedef struct {
    short interlace, omode, ffmode, version;
    void *vsyncHandler;
    int vsyncId;
} GsParam;
typedef struct DmaChan DmaChan;

/* 1: sceDmaReset may clear the channel */
const int s_hasReset[10] = { 1, 1, 1, 1, 1, 0, 0, 0, 1, 1 }; /* 0x00447fa0 */
/* the fields of D_CTRL for a channel: STS (stall source), STD (stall drain), MFD (memory FIFO drain) */
const u8 s_stsBits[10] = { 0, 0, 0, 3, 0, 1, 0, 0, 2, 0 }; /* 0x00447fc8 */
const u8 s_stdBits[10] = { 0, 1, 2, 0, 0, 0, 3, 0, 0, 0 }; /* 0x00447fd8 */
const u8 s_mfdBits[10] = { 0, 2, 3, 0, 0, 0, 0, 0, 0, 0 }; /* 0x00447fe8 */

char s_libgraphVersion[16] = "PsIIlibgraph2500"; /* 0x004107c0 */
GsParam g_gsParam = { 1, 2, 1, 3, 0, 0 }; /* 0x004107d0 */
/* two quadwords for the FIFO of VIF1 */
u32 s_vu1Reset[8] __attribute__((aligned(16))) = { STCYCL, STMASK, NOP, STMOD, MSKPATH3, BASE, OFFSET, ITOP }; /* 0x004107e0 */
char s_libdmaVersion[16] = "PsIIlibdma  2500"; /* 0x00410800 */
/* the registers of the ten channels: VIF0, VIF1, GIF, fromIPU, toIPU, SIF0, SIF1, SIF2, fromSPR, toSPR */
DmaChan *g_dmaChan[10] = {
    (DmaChan *)DMA_VIF0,
    (DmaChan *)DMA_VIF1,
    (DmaChan *)DMA_GIF,
    (DmaChan *)DMA_FROM_IPU,
    (DmaChan *)DMA_TO_IPU,
    (DmaChan *)DMA_SIF0,
    (DmaChan *)DMA_SIF1,
    (DmaChan *)DMA_SIF2,
    (DmaChan *)DMA_FROM_SPR,
    (DmaChan *)DMA_TO_SPR,
}; /* 0x00410810 */
/* (the compiler cuts the last bit instead of rounding: hence the last digits) the series of the sine: x^9 / 9!, x^7 / 7!, x^5 / 5!, x^3 / 3! */
const float s_sinTable[4] __attribute__((section(".data.s_sinTable"))) = { 2.601887104e-06f, -0.0001980741436f, 0.008333025966f, -0.1666665748f }; /* 0x00410840 */
/* two quadwords for the FIFO of VIF0 */
u32 s_vu0Reset[8] __attribute__((aligned(16))) = { STCYCL, STMASK, NOP, STMOD, ITOP, NOP, NOP, NOP }; /* 0x00410850 */
