// cc: 2.9+2.96 -O2 -G0
/* libgraph: reset of the graphics synthesizer and of the path to it. */
#include "../include/kernel.h"

#include "../include/hw.h"

typedef unsigned int u32;
#ifndef SDK_PORTABLE
typedef unsigned long u64;
#else
typedef unsigned long long u64;
#endif
typedef HwQuad u128;

typedef struct {
    short interlace, omode, ffmode, version;
    void *vsyncHandler;
    int vsyncId;
} GsParam;

extern GsParam g_gsParam;         /* 0x004107d0 */
extern u128 s_vu1Reset[2];        /* 0x004107e0 VIF codes and a program for VU1 */

extern GsParam *sceGsGetGParam(void);

/* 0x0034f6e0 (400 B) mode 0: all, 1: flush, 5: the video mode only */
void sceGsResetGraph(short mode, short interlace, short omode, short ffmode)
{
    GsParam *p;
    switch (mode) {
    case 0:
        p = sceGsGetGParam();
        HW_WRITE64(GS_CSR, 0x200);
        p->interlace = interlace;
        p->omode = omode;
        p->version = HW_READ64(GS_CSR) >> 16 & 0xff;
        GsPutIMR(0xff00);
        p->ffmode = ffmode != 0;
        if (p->vsyncHandler) {
            DisableIntc(2);
            RemoveIntcHandler(2, p->vsyncId);
            p->vsyncHandler = 0;
            p->vsyncId = 0;
        }
        SetGsCrt(interlace & 1, omode & 0xff, ffmode & 1);
        break;
    case 1:
        HW_WRITE64(GS_CSR, 0x100);
        break;
    case 5:
        p = sceGsGetGParam();
        p->version = HW_READ64(GS_CSR) >> 16 & 0xff;
        p->interlace = interlace;
        p->omode = omode;
        p->ffmode = ffmode != 0;
        SetGsCrt(interlace & 1, omode & 0xff, ffmode & 1);
        break;
    }
}

/* 0x0034f870 (16 B) */
GsParam *sceGsGetGParam(void) { return &g_gsParam; }

/* 0x0034f880 (104 B) VIF1, VU1 and the GIF. */
void sceGsResetPath(void)
{
    u32 fbrst = 0;
    HW_WRITE32(VIF1_FBRST, 1);
    HW_WRITE32(VIF1_ERR, 2);
    sync_memory();
    VU0_SET_BITS(VU0_FBRST, 0x200, fbrst);     /* reset VU1 */
    sync_pipeline();
    HW_WRITE128(VIF1_FIFO, s_vu1Reset[0]);
    HW_WRITE128(VIF1_FIFO, s_vu1Reset[1]);
    HW_WRITE32(GIF_CTRL, 1);
}

/* 0x0034f8e8 (152 B) the field which is shown */
int sceGsSyncV(int mode)
{
    GsParam *p = sceGsGetGParam();
    if (!p->vsyncHandler) {
        VSync();
        if (p->interlace == 1) return (int)(HW_READ64(GS_CSR) >> 13 & 1);
    } else {
        long field = VSync2() >> 13 & 1;
        if (p->interlace == 1) return (int)field;
    }
    return 1;
}
