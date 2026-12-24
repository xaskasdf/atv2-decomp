/* PSXOcclusionFlare.cpp - curated reconstruction of TU
 * "PSXOcclusionFlare.cpp" (0x3413e0-0x341d9f, asserts at 0x4475c0): the
 * GS packets of the occluded flares (OcclusionFlare in
 * curated/psx_render.h, owned by the render prologue). The sample packet
 * clears a square of the frame and draws another, depth tested, white
 * where the flare's source is not hidden; five packets halve it down to a
 * pixel (64, 32, 16, 8, 4 to 2); two copy passes move it between the
 * render target and the frame. TextScroller.cpp ends before it; PSXEOLock
 * follows.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"         /* DmaTag, GIFTAG, SCE_GS_*, Mem_*, memset */

extern void  PSXSurfaceShader_BuildCopyPass(u32 *out, s32 psm, u64 dstTbp, s32 width, s32 height,
                                            u32 fbMask, u64 srcTex0, s32 srcWidth, s32 srcHeight,
                                            s32 u0, s32 v0, s32 uWidth, s32 vHeight,
                                            s32 bilinear, s32 inset);           /* 0x001bc1e0 */

static const char kFile[] = "PSXOcclusionFlare.cpp";

#define W32(b, off)             (*(u32 *)((u8 *)(b) + (off)))
#define W64(b, off)             (*(u64 *)((u8 *)(b) + (off)))
#define W8(b, off)              (*(u8 *)((u8 *)(b) + (off)))
#define W16(b, off)             (*(u16 *)((u8 *)(b) + (off)))

static s32 s_copyBilinear = 1;                  /* 0x00410250 the frame copy filtered */
static s32 s_sampleAlphaFix = 1;                /* 0x00410258 ALPHA_1.FIX of the sample */

/* 0x003413e0 (972 B) the sample packet (0x12 qwords after its tag): a
   square of size about (x0, y0) cleared to 0 (no depth test), then the
   same about (x1, y1) at depth z drawn white where it passes the depth
   test; TEX0_1 at tbp (shifted, as the original), TEX1_1, CLAMP_1 and
   TEST_1 restored */
void PSXOcclusionFlare_SetSample(DmaTag *pkt, s32 x0, s32 y0, s32 x1, s32 y1, s32 z, s32 size,
                                 u32 tbp)
{
    u32 zbp;
    GifTag *gif;

    W32(pkt, 0x10) = VIF_FLUSH;
    W32(pkt, 0x14) = VIF_BASE(0);
    W32(pkt, 0x18) = VIF_OFFSET(0);
    W32(pkt, 0x1c) = VIF_UNPACK_V4_32(0x10, 0x320);
    gif = (GifTag *)((u8 *)pkt + 0x20);         /* 15 A+D registers (16 set), EOP */
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 15;
    gif->NLOOP = 1;
    gif->REGS0 = GIF_REG_AD;
    gif->REGS1 = GIF_REG_AD;
    gif->REGS2 = GIF_REG_AD;
    gif->REGS3 = GIF_REG_AD;
    gif->REGS4 = GIF_REG_AD;
    gif->REGS5 = GIF_REG_AD;
    gif->REGS6 = GIF_REG_AD;
    gif->REGS7 = GIF_REG_AD;
    gif->REGS8 = GIF_REG_AD;
    gif->REGS9 = GIF_REG_AD;
    gif->REGS10 = GIF_REG_AD;
    gif->REGS11 = GIF_REG_AD;
    gif->REGS12 = GIF_REG_AD;
    gif->REGS13 = GIF_REG_AD;
    gif->REGS14 = GIF_REG_AD;
    gif->REGS15 = GIF_REG_AD;
    W32(pkt, 0x120) = VIF_MSCAL(0);
    W32(pkt, 0x124) = VIF_FLUSH;
    W32(pkt, 0x128) = VIF_BASE(0);
    W32(pkt, 0x12c) = VIF_OFFSET(0);
    W64(pkt, 0x38) = SCE_GS_ALPHA_1;
    W64(pkt, 0x30) = ((u64)(s64)s_sampleAlphaFix << 6) | 0x2a;
    zbp = PSXVideoCard_GetZbp(g_videoCard);
    W64(pkt, 0x48) = SCE_GS_ZBUF_1;
    W64(pkt, 0x40) = (u64)zbp | 0x101000000ULL; /* PSMZ24, ZMSK */
    W64(pkt, 0x58) = SCE_GS_TEST_1;
    W64(pkt, 0x50) = 0x51000;                   /* ZTE, ZTST GEQUAL */
    W64(pkt, 0x68) = SCE_GS_PRMODECONT;
    W64(pkt, 0x60) = 1;
    W64(pkt, 0x78) = SCE_GS_PRIM;
    W64(pkt, 0x70) = 0x46;                      /* SPRITE, ABE */
    W64(pkt, 0x88) = SCE_GS_RGBAQ;
    W64(pkt, 0x80) = 0;
    W64(pkt, 0x98) = SCE_GS_XYZF2;
    W64(pkt, 0x90) = (u64)(s64)((x0 - size) * 16) | ((u64)(s64)((y0 - size) * 16) << 16) |
                     0xffffffff00000000ULL;
    W64(pkt, 0xa8) = SCE_GS_XYZF2;
    W64(pkt, 0xa0) = (u64)(s64)((x0 + size) * 16) | ((u64)(s64)((y0 + size) * 16) << 16) |
                     0xffffffff00000000ULL;
    W64(pkt, 0xb8) = SCE_GS_RGBAQ;
    W64(pkt, 0xb0) = 0xffffffffULL;
    W64(pkt, 0xc8) = SCE_GS_XYZF2;
    W64(pkt, 0xc0) = (u64)(s64)((x1 - size) * 16) | ((u64)(s64)((y1 - size) * 16) << 16) |
                     ((u64)(s64)(z << 4) << 32);
    W64(pkt, 0xd8) = SCE_GS_XYZF2;
    W64(pkt, 0xd0) = (u64)(s64)((x1 + size) * 16) | ((u64)(s64)((y1 + size) * 16) << 16) |
                     ((u64)(s64)(z << 4) << 32);
    W64(pkt, 0xe8) = SCE_GS_TEX0_1;
    W64(pkt, 0xe0) = (u64)(((u32)tbp << 11) >> 6) | 0xe68028000ULL;
    W64(pkt, 0xf8) = SCE_GS_TEX1_1;
    W64(pkt, 0xf0) = 0x60;                      /* MMAG, MMIN linear */
    W64(pkt, 0x108) = SCE_GS_CLAMP_1;
    W64(pkt, 0x100) = 5;                        /* CLAMP */
    W64(pkt, 0x118) = SCE_GS_TEST_1;
    W64(pkt, 0x110) = 0x30000;                  /* ZTE off, ZTST GREATER */
}

/* 0x003417b0 (616 B) a halving packet (0xb qwords after its tag): a
   textured SPRITE copying w x h at (u, v) to w2 x h2 at (x, y) (from the
   drawing origin's corner, 0x6c0, 0x720) */
void PSXOcclusionFlare_SetHalving(DmaTag *pkt, s32 u, s32 v, s32 w, s32 h, s32 x, s32 y, s32 w2,
                                  s32 h2)
{
    GifTag *gif;

    W32(pkt, 0x10) = VIF_FLUSH;
    W32(pkt, 0x14) = VIF_BASE(0);
    W32(pkt, 0x18) = VIF_OFFSET(0);
    W32(pkt, 0x1c) = VIF_UNPACK_V4_32(9, 0x320);
    gif = (GifTag *)((u8 *)pkt + 0x20);         /* eight A+D registers (nine set), EOP */
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 8;
    gif->NLOOP = 1;
    gif->REGS0 = GIF_REG_AD;
    gif->REGS1 = GIF_REG_AD;
    gif->REGS2 = GIF_REG_AD;
    gif->REGS3 = GIF_REG_AD;
    gif->REGS4 = GIF_REG_AD;
    gif->REGS5 = GIF_REG_AD;
    gif->REGS6 = GIF_REG_AD;
    gif->REGS7 = GIF_REG_AD;
    gif->REGS8 = GIF_REG_AD;
    W32(pkt, 0xb0) = VIF_MSCAL(0);
    W32(pkt, 0xb4) = VIF_FLUSH;
    W32(pkt, 0xb8) = VIF_BASE(0);
    W32(pkt, 0xbc) = VIF_OFFSET(0);
    W64(pkt, 0x38) = SCE_GS_TEXFLUSH;
    W64(pkt, 0x30) = 0;
    W64(pkt, 0x48) = SCE_GS_PRMODECONT;
    W64(pkt, 0x40) = 1;
    W64(pkt, 0x58) = SCE_GS_PRIM;
    W64(pkt, 0x50) = 0x156;                     /* SPRITE, TME, ABE, FST */
    W64(pkt, 0x68) = SCE_GS_RGBAQ;
    W64(pkt, 0x60) = 0x180808080ULL;
    W64(pkt, 0x78) = SCE_GS_UV;
    W64(pkt, 0x70) = (u64)(s64)(u << 4) | ((u64)(s64)(v << 4) << 16);
    W64(pkt, 0x88) = SCE_GS_XYZ2;
    W64(pkt, 0x80) = (u64)(s64)((x + 0x6c0) * 16) | ((u64)(s64)((y + 0x720) * 16) << 16) |
                     0x100000000000000ULL;
    W64(pkt, 0x98) = SCE_GS_UV;
    W64(pkt, 0x90) = (u64)(s64)((u + w) * 16) | ((u64)(s64)((v + h) * 16) << 16);
    W64(pkt, 0xa8) = SCE_GS_XYZ2;
    W64(pkt, 0xa0) = (u64)(s64)((x + w2 + 0x6c0) * 16) | ((u64)(s64)((y + h2 + 0x720) * 16) << 16) |
                     0x100000000000000ULL;
}

/* 0x00341a20 (888 B) the record and its packets for a target of width x
   height at tbp, sampleWidth the copies' size: the sample (left empty),
   the halvings, the frame to target copy (filtered by s_copyBilinear,
   RGB masked) and the target to frame copy of the result (alpha masked) */
OcclusionFlare *PSXOcclusionFlare_Create(u64 tbp, s32 width, s32 height, s32 sampleWidth)
{
    OcclusionFlare *f;
    s32 i;

    f = (OcclusionFlare *)Mem_AllocTemp(0x40, kFile, 162);
    f->packets[0] = (DmaTag *)Mem_AllocAligned(0x40, 0x130, kFile, 168);
    memset(f->packets[0], 0, 0x130);
    DmaTag_Set(f->packets[0], 0x12, DMA_ID_REF, f->packets[0] + 1);
    for (i = 0; i < 5; i++) {
        f->packets[1 + i] = (DmaTag *)Mem_AllocAligned(0x40, 0xc0, kFile, 179);
        memset(f->packets[1 + i], 0, 0xc0);
        DmaTag_Set(f->packets[1 + i], 0xb, DMA_ID_REF, f->packets[1 + i] + 1);
    }
    f->packets[6] = (DmaTag *)Mem_AllocAligned(0x40, 0x130, kFile, 189);
    memset(f->packets[6], 0, 0x130);
    DmaTag_Set(f->packets[6], 0x12, DMA_ID_REF, f->packets[6] + 1);
    f->packets[7] = (DmaTag *)Mem_AllocAligned(0x40, 0x130, kFile, 197);
    memset(f->packets[7], 0, 0x130);
    DmaTag_Set(f->packets[7], 0x12, DMA_ID_REF, f->packets[7] + 1);
    PSXOcclusionFlare_SetSample(f->packets[0], 0, 0, 0, 0, 0, 0, 0);
    PSXOcclusionFlare_SetHalving(f->packets[1], -0x6e0, -0x740, 0x40, 0x40, 0, 0x20, 0x20, 0x20);
    PSXOcclusionFlare_SetHalving(f->packets[2], 1, 0x21, 0x20, 0x20, 0, 0x46, 0x10, 0x10);
    PSXOcclusionFlare_SetHalving(f->packets[3], 1, 0x47, 0x10, 0x10, 0, 0x5a, 8, 8);
    PSXOcclusionFlare_SetHalving(f->packets[4], 1, 0x5b, 8, 8, 0, 0x64, 4, 4);
    PSXOcclusionFlare_SetHalving(f->packets[5], 1, 0x65, 4, 4, 0, 0x6e, 2, 2);
    PSXSurfaceShader_BuildCopyPass((u32 *)(f->packets[6] + 1), 0, tbp, width, height,
                                   0xff000000, 0x7d2, sampleWidth, sampleWidth, 0, 0,
                                   sampleWidth, sampleWidth, s_copyBilinear, 0);
    PSXSurfaceShader_BuildCopyPass((u32 *)(f->packets[7] + 1), 0, tbp, sampleWidth, sampleWidth,
                                   0xffffff, 0x7d2, 0x400, 0x200, 1, 0x6f, 0, 0, 1, 0);
    return f;
}
