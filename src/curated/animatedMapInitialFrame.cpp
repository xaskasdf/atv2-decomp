/* animatedMapInitialFrame.cpp - curated reconstruction of readable module
 * "animatedMapInitialFrame" (src/readable/animatedMapInitialFrame.c.gen,
 * 17 functions).
 *
 * The module name is the string stored after PSXSurfaceGeometry's RTTI node
 * (classes.txt reads names one node off). Ownership, from RTTI and the
 * assert filenames:
 *
 *   PSXSurfaceShader.cpp    0x1bb690-0x1bd0ef  (asserts at lines 1260-1857)
 *     GS packet builders used by PSXSurfaceShaderInstance/List (curated in
 *     PSXRenderEpilogue.cpp): end-of-frame, post-filter restore, render
 *     target setup, copy/filter passes; the wireframe microprogram remap.
 *   PSXSurfaceGeometry.cpp  0x1bd0f0-          (asserts at lines 37-149)
 *     PSXSurfaceGeometry  vtable 0x454a30 : SurfaceGeometry (0x454b10)
 *     AnimatedMap constructor (0x1bd8e0; the rest of AnimatedMap is in
 *     SurfaceMaterial.cpp)
 *   Both TU boundaries are inferred from contiguity.
 *
 * Checked against the disassembly where Ghidra lost information: the stack
 * arguments of every BuildCopyPass call (9-15), the float registers of
 * ComputeLod (f12-f14), and the pass-through arguments of the base calls.
 */
#include "curated/game_object.h"
#include "curated/psx_render.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

#define W32(b, off) (*(u32 *)((u8 *)(b) + (off)))
#define W64(b, off) (*(u64 *)((u8 *)(b) + (off)))

/* one BuildCopyPass block: VIF header, GIF tag, 15 A+D registers, VIF tail */
#define COPY_PASS_SIZE  0x120

typedef struct ParameterBlock ParameterBlock;

/* Shared strip headers that skinned geometry CALLs into (0x40 B per set) */
typedef struct StripSet {
    u8   pad0[0x30];
    u8  *headers;                   /* +0x30 one header qword per entry */
    s32  count;                     /* +0x34 strips */
    s32 *headerIndex;               /* +0x38 header used by each strip */
    u8   pad3c[4];
} StripSet;

typedef struct StripSetArray {
    u8        pad0[8];
    StripSet *sets;                 /* +0x08 */
} StripSetArray;

typedef struct StripLibrary {
    u8             pad0[0x30];
    StripSetArray *sets;            /* +0x30 */
} StripLibrary;


extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                                     float *out);                              /* FUN_00142200 */

extern s32   Log2i(s32 n);                                                     /* 0x001ba940 */
extern void  PSXSurfaceMaterial_Submit(PSXSurfaceMaterial *self, PSXSurfaceGeometry *geom,
                                       DmaTag *extraPacket, const float (*lod)[2],
                                       s32 animKey, int singlePass);            /* 0x001b90b0 */
extern void  PSXSurfaceMaterial_ComputeLodTable(PSXSurfaceMaterial *mat, float (*lod)[2],
                                                const float *layerScale, float unused,
                                                float maxSize, float scale);    /* 0x001b8e50 */
extern void  PSXSurfaceMaterial_FlushPendingUploads(PSXSurfaceMaterial *mat);   /* 0x001b9710 */

/* base class, curated in SurfaceGeometry.cpp */
extern PSXSurfaceGeometry *SurfaceGeometry_ctor(PSXSurfaceGeometry *self);      /* 0x001c0860 */
extern PSXSurfaceGeometry *SurfaceGeometry_dtor(PSXSurfaceGeometry *self, short flag); /* 0x001c0880 */
extern int   SurfaceGeometry_Load(PSXSurfaceGeometry *self, s64 stream);      /* 0x001c0900: reads materialId */
extern int   SurfaceGeometry_SetMaterial(PSXSurfaceGeometry *self, const char *name,
                                         u32 data);                            /* 0x001c0930 */

static const char kShaderFile[]   = "PSXSurfaceShader.cpp";
static const char kGeometryFile[] = "PSXSurfaceGeometry.cpp";

/* ========================================================= PSXSurfaceShader.cpp */

/* 0x001bb690 (328 B) BuildEndOfFrame: PRMODECONT back to 1 (BuildFrameConstants
   sets it to 0 at the start of the frame). Allocated on first use. */
DmaTag *PSXSurfaceShader_BuildEndOfFrame(DmaTag *pkt)
{
    u32 *p;
    GifTag *gif;

    if (pkt == NULL) {
        pkt = (DmaTag *)Mem_AllocAligned(0x40, 0x50, kShaderFile, 1260);
        memset(pkt, 0, 0x50);
        INIT_REF_TAG(pkt, 4);
    }
    p = (u32 *)(pkt + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(2, 0x320);
    gif = (GifTag *)(p + 4);                    /* one A+D register, EOP */
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 1;
    gif->NLOOP = 1;
    gif->REGS0 = GIF_REG_AD;
    ((u64 *)p)[4] = 1;
    ((u64 *)p)[5] = SCE_GS_PRMODECONT;
    p[12] = VIF_MSCAL(0);
    p[13] = VIF_FLUSHE;
    p[14] = VIF_BASE(0);
    p[15] = VIF_OFFSET(0);
    return pkt;
}

/* 0x001bb7e0 (1016 B) BuildPostFilter: after a filter, points both GS
   contexts back at the back buffer and the game Z buffer with the active
   camera's viewport. Rebuilt from scratch on every call. */
DmaTag *PSXSurfaceShader_BuildPostFilter(DmaTag *pkt)
{
    Camera *cam = g_renderer->camera;
    PSXVideoCard *game = g_videoCard;
    s32     x0 = CAM_S32(cam, 0x1f0);
    u32     w  = CAM_U32(cam, 0x1f8);
    s32     y0 = CAM_S32(cam, 0x1f4);
    u32     h  = CAM_U32(cam, 0x1fc);
    s32     ofx;
    s32     ofy;
    s32     x1;
    s32     y1;
    u32    *p;
    GifTag *gif;
    s32     width;
    u64     xyoffset, scissor;

    x1 = w + x0 - 1;
    y1 = h + y0 - 1;
    ofx = ((0x800 - (w >> 1)) - x0) * 16;
    ofy = ((0x800 - (h >> 1)) - y0) * 16;
    if (pkt == NULL)
        pkt = (DmaTag *)Mem_AllocAligned(0x40, 0xd0, kShaderFile, 1326);
    memset(pkt, 0, 0xd0);

    p = (u32 *)(pkt + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(10, 0x320);
    gif = (GifTag *)(p + 4);                    /* nine A+D registers, EOP */
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 9;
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

    /* frame width rounded up to whole 64-pixel buffer widths */
    width = g_renderer->screenWidth;
    if (width % 64 != 0)
        width = (width + 63) / 64 * 64;

    ((u64 *)p)[4] = ((u64)(s64)(width / 64) << 16) | (s64)PSXVideoCard_GetDrawFbp(game);
    ((u64 *)p)[5] = SCE_GS_FRAME_1;
    ((u64 *)p)[6] = ((u64)(s64)(width / 64) << 16) | (s64)PSXVideoCard_GetDrawFbp(game);
    ((u64 *)p)[7] = SCE_GS_FRAME_2;
    ((u64 *)p)[8] = (s64)PSXVideoCard_GetZbp(game) | ((s64)PSXVideoCard_GetZpsm(game) << 24);
    ((u64 *)p)[9] = SCE_GS_ZBUF_1;
    ((u64 *)p)[10] = (s64)PSXVideoCard_GetZbp(game) | ((s64)PSXVideoCard_GetZpsm(game) << 24);
    ((u64 *)p)[11] = SCE_GS_ZBUF_2;

    xyoffset = (u64)(s64)ofx | ((u64)(s64)ofy << 32);
    scissor = (u64)(s64)x0 | ((u64)(s64)x1 << 16) | ((u64)(s64)y0 << 32) | ((u64)(s64)y1 << 48);
    ((u64 *)p)[12] = xyoffset;
    ((u64 *)p)[13] = SCE_GS_XYOFFSET_1;
    ((u64 *)p)[14] = xyoffset;
    ((u64 *)p)[15] = SCE_GS_XYOFFSET_2;
    ((u64 *)p)[16] = scissor;
    ((u64 *)p)[17] = SCE_GS_SCISSOR_1;
    ((u64 *)p)[18] = scissor;
    ((u64 *)p)[19] = SCE_GS_SCISSOR_2;
    ((u64 *)p)[20] = 0;
    ((u64 *)p)[21] = SCE_GS_TEXFLUSH;

    p[44] = VIF_MSCAL(0);
    p[45] = VIF_FLUSHE;
    p[46] = VIF_BASE(0);
    p[47] = VIF_OFFSET(0);
    INIT_REF_TAG(pkt, 0xc);
    return pkt;
}

/* libgraph's ZBUF register (sce's SCE_GS_SET_ZBUF) */
#define SCE_GS_SET_ZBUF(zbp, psm, zmsk) \
    ((u64)(zbp) | ((u64)(psm) << 24) | ((u64)(zmsk) << 32))

/* 0x001bbbe0 (1532 B) BuildTargetPacket: FRAME/ZBUF/XYOFFSET/SCISSOR for both
   contexts on a width x height target, an optional clear sprite and the fog
   colour. This is the prologue target packet that RunPrologue patches (FRAME
   at +0x30/+0x40, ZBUF at +0x50/+0x60). zAddr 0 puts the Z buffer right after
   the frame. */
DmaTag *PSXSurfaceShader_BuildTargetPacket(s32 width, s32 height, int inset,
                                           int clearColor, int clearDepth,
                                           u64 fbAddr, u64 zAddr, s32 psm, s32 zpsm,
                                           s32 fbMask, s32 r, s32 g, s32 b, s32 a,
                                           s32 clearZ, s32 fogR, s32 fogG, s32 fogB)
{
    s32     bytesPerPixel;          /* left unset for other formats in the original */
    s32     blocks;
    DmaTag *pkt;
    GifTag *gif;
    u64     frame, zbuf, scissor;
    s32     halfW;
    u64     y0;
    u64     x0;
    s32     halfH;

    switch (psm) {
    case 0x00:                      /* PSMCT32, PSMCT24, PSMZ32, PSMZ24 */
    case 0x01:
    case 0x30:
    case 0x31:
        bytesPerPixel = 4;
        break;
    case 0x02:                      /* PSMCT16, PSMCT16S, PSMZ16, PSMZ16S */
    case 0x0a:
    case 0x32:
    case 0x3a:
        bytesPerPixel = 2;
        break;
    }

    if (width % 64 != 0)
        width = (width + 63) / 64 * 64;
    blocks = (bytesPerPixel * (width * height) + 255) / 256;
    if (zAddr == 0)
        zAddr = fbAddr + (s64)blocks;

    pkt = (DmaTag *)Mem_AllocAligned(0x40, 0x140, kShaderFile, 1497);
    memset(pkt, 0, 0x140);
    INIT_REF_TAG(pkt, 0x13);
    W32(pkt, 0x10) = VIF_FLUSH;
    W32(pkt, 0x14) = VIF_BASE(0);
    W32(pkt, 0x18) = VIF_OFFSET(0);
    W32(pkt, 0x1c) = VIF_UNPACK_V4_32(0x11, 0x320);
    gif = (GifTag *)((u8 *)pkt + 0x20);         /* 16 A+D registers, EOP */
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 0;                              /* 16 */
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
    W32(pkt, 0x130) = VIF_MSCAL(0);
    W32(pkt, 0x134) = VIF_FLUSHE;
    W32(pkt, 0x138) = VIF_BASE(0);
    W32(pkt, 0x13c) = VIF_OFFSET(0);

    /* an address counts 256 bytes; FBP and ZBP count 2048 words */
    W64(pkt, 0x30) = W64(pkt, 0x40) =
            (fbAddr * 256 / 4 / 2048) | ((u64)(s64)(width / 64) << 16) |
            ((u64)(s64)psm << 24) | ((u64)(s64)fbMask << 32);
    W64(pkt, 0x38) = SCE_GS_FRAME_1;
    W64(pkt, 0x48) = SCE_GS_FRAME_2;

    W64(pkt, 0x50) = W64(pkt, 0x60) = SCE_GS_SET_ZBUF(zAddr * 256 / 4 / 2048, zpsm, 0);
    W64(pkt, 0x58) = SCE_GS_ZBUF_1;
    W64(pkt, 0x68) = SCE_GS_ZBUF_2;

    halfW = width / 2;
    x0 = (u64)(s64)((0x800 - halfW) * 16);
    halfH = height / 2;
    y0 = (u64)(s64)((0x800 - halfH) * 16);
    W64(pkt, 0x70) = W64(pkt, 0x80) = x0 | (y0 << 32);
    W64(pkt, 0x78) = SCE_GS_XYOFFSET_1;
    W64(pkt, 0x88) = SCE_GS_XYOFFSET_2;

    if (clearColor != 0 || clearDepth != 0) {
        /* a clear sprite over the whole target (either flag enables it) */
        W64(pkt, 0x90) = ((u64)(s64)width << 16) | ((u64)(s64)height << 48);
        W64(pkt, 0x98) = SCE_GS_SCISSOR_1;
        W64(pkt, 0xa0) = 1;
        W64(pkt, 0xa8) = SCE_GS_PRMODECONT;
        W64(pkt, 0xb0) = GS_PRIM_SPRITE;
        W64(pkt, 0xb8) = SCE_GS_PRIM;
        W64(pkt, 0xc0) = 0x31000;               /* TEST_1: AFAIL FB_ONLY, ZTE, ZTST ALWAYS */
        W64(pkt, 0xc8) = SCE_GS_TEST_1;
        W64(pkt, 0xd0) = (u64)(s64)r | ((u64)(s64)g << 8) | ((u64)(s64)b << 16) |
                         ((u64)(s64)a << 24) | 0x100000000ULL;
        W64(pkt, 0xd8) = SCE_GS_RGBAQ;
        W64(pkt, 0xe0) = x0 | (y0 << 16) | ((u64)(s64)clearZ << 32);
        W64(pkt, 0xe8) = SCE_GS_XYZ2;
        W64(pkt, 0xf0) = (u64)(s64)((halfW + 0x800) * 16) |
                         ((u64)(s64)((halfH + 0x800) * 16) << 16) | ((u64)(s64)clearZ << 32);
        W64(pkt, 0xf8) = SCE_GS_XYZ2;
    } else {
        /* 7 x NOP */
        W64(pkt, 0x90) = 0; W64(pkt, 0x98) = SCE_GS_NOP;
        W64(pkt, 0xa0) = 0; W64(pkt, 0xa8) = SCE_GS_NOP;
        W64(pkt, 0xb0) = 0; W64(pkt, 0xb8) = SCE_GS_NOP;
        W64(pkt, 0xc0) = 0; W64(pkt, 0xc8) = SCE_GS_NOP;
        W64(pkt, 0xd0) = 0; W64(pkt, 0xd8) = SCE_GS_NOP;
        W64(pkt, 0xe0) = 0; W64(pkt, 0xe8) = SCE_GS_NOP;
        W64(pkt, 0xf0) = 0; W64(pkt, 0xf8) = SCE_GS_NOP;
    }

    if (inset != 0) {
        W64(pkt, 0x100) = W64(pkt, 0x110) =
            ((u64)(s64)(width - 2) << 16) | 0x100000001ULL | ((u64)(s64)(height - 2) << 48);
        W64(pkt, 0x108) = SCE_GS_SCISSOR_1;
        W64(pkt, 0x118) = SCE_GS_SCISSOR_2;
    } else {
        W64(pkt, 0x100) = W64(pkt, 0x110) = ((u64)(s64)width << 16) | ((u64)(s64)height << 48);
        W64(pkt, 0x108) = SCE_GS_SCISSOR_1;
        W64(pkt, 0x118) = SCE_GS_SCISSOR_2;
    }

    W64(pkt, 0x120) = (u64)(s64)fogR | ((u64)(s64)fogG << 8) | ((u64)(s64)fogB << 16);
    W64(pkt, 0x128) = SCE_GS_FOGCOL;
    return pkt;
}

/* 0x001bc1e0 (1292 B) BuildCopyPass: one textured SPRITE that copies (and
   scales) the source rectangle (u0, v0, uWidth, vHeight) of srcTex0 into a
   width x height target at dstTbp, centred on the GS drawing origin.
   No Z writes or tests; fbMask protects channels; bilinear sets TEX1
   MMAG/MMIN; inset pulls the scissor in by one pixel. */
void PSXSurfaceShader_BuildCopyPass(u32 *out, s32 psm, u64 dstTbp, s32 width, s32 height,
                                    u32 fbMask, u64 srcTex0, s32 srcWidth, s32 srcHeight,
                                    s32 u0, s32 v0, s32 uWidth, s32 vHeight,
                                    s32 bilinear, s32 inset)
{
    GifTag *gif;

    out[0] = VIF_FLUSHA;
    out[1] = VIF_BASE(0);
    out[2] = VIF_OFFSET(0);
    out[3] = VIF_UNPACK_V4_32(0x10, 0x320);
    gif = (GifTag *)(out + 4);                  /* 16 A+D registers, EOP */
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
    W32(out, 0x110) = VIF_MSCAL(0);
    W32(out, 0x114) = VIF_FLUSHE;
    W32(out, 0x118) = VIF_BASE(0);
    W32(out, 0x11c) = VIF_OFFSET(0);

    W64(out, 0x20) = (dstTbp * 64 / 2048) | ((u64)(s64)(width / 64) << 16) |
                     ((u64)(s64)psm << 24) | ((u64)fbMask << 32);
    W64(out, 0x28) = SCE_GS_FRAME_1;
    W64(out, 0x30) = 0x102000000ULL;            /* ZBUF_1: PSMZ16, ZMSK */
    W64(out, 0x38) = SCE_GS_ZBUF_1;

    if (inset != 0)
        W64(out, 0x50) = ((u64)(s64)(width - 2) << 16) | 0x100000001ULL |
                         ((u64)(s64)(height - 2) << 48);
    else
        W64(out, 0x50) = ((u64)(s64)(width - 1) << 16) | ((u64)(s64)(height - 1) << 48);
    W64(out, 0x58) = SCE_GS_SCISSOR_1;

    W64(out, 0x60) = (u64)(s64)((0x800 - width / 2) * 16) | ((u64)(s64)((0x800 - height / 2) * 16) << 32);
    W64(out, 0x68) = SCE_GS_XYOFFSET_1;

    /* TEX0_1: TBW from the source width (a 1024-wide source is a frame
       buffer: TBW 10), TW/TH as log2, TCC, TFX decal */
    if (srcWidth == 0x400)
        W64(out, 0x70) = srcTex0 | 0x28000 | ((u64)(s64)psm << 20) |
                         ((u64)(s64)Log2i(srcWidth) << 26) | ((u64)(s64)Log2i(srcHeight) << 30) |
                         0xc00000000ULL;
    else
        W64(out, 0x70) = ((u64)(s64)psm << 20) | (srcTex0 | ((u64)(s64)(srcWidth / 64) << 14)) |
                         ((u64)(s64)Log2i(srcWidth) << 26) | ((u64)(s64)Log2i(srcHeight) << 30) |
                         0xc00000000ULL;
    W64(out, 0x78) = SCE_GS_TEX0_1;
    W64(out, 0x80) = 0;
    W64(out, 0x88) = SCE_GS_TEXFLUSH;
    if (bilinear)
        W64(out, 0x90) = 0x60;                  /* TEX1_1 MMAG/MMIN linear */
    else
        W64(out, 0x90) = 0;
    W64(out, 0x98) = SCE_GS_TEX1_1;
    W64(out, 0xa0) = 1;
    W64(out, 0xa8) = SCE_GS_PRMODECONT;
    W64(out, 0xb0) = 0x116;                     /* SPRITE, TME, FST */
    W64(out, 0xb8) = SCE_GS_PRIM;
    W64(out, 0x40) = 0x31000;                   /* TEST_1: AFAIL FB_ONLY, ZTE, ZTST ALWAYS */
    W64(out, 0x48) = SCE_GS_TEST_1;
    W64(out, 0xc0) = 0x180808080ULL;
    W64(out, 0xc8) = SCE_GS_RGBAQ;
    W64(out, 0xd0) = (u64)(s64)(u0 << 4) | ((u64)(s64)(v0 << 4) << 16);
    W64(out, 0xd8) = SCE_GS_UV;
    W64(out, 0xe0) = (u64)(s64)((0x800 - width / 2) * 16) | ((u64)(s64)((0x800 - height / 2) * 16) << 16);
    W64(out, 0xe8) = SCE_GS_XYZ2;
    W64(out, 0xf0) = (u64)(s64)((u0 + uWidth) * 16) | ((u64)(s64)((v0 + vHeight) * 16) << 16);
    W64(out, 0xf8) = SCE_GS_UV;
    W64(out, 0x100) = (u64)(s64)((width / 2 + 0x800) * 16) |
                      ((u64)(s64)((height / 2 + 0x800) * 16) << 16);
    W64(out, 0x108) = SCE_GS_XYZ2;
}

/* 0x001bc6f0 (652 B) CreateFilter: blur/glow filter on the render target at
   tbp. Downsamples width x height into a scratch area right after the target
   (filterWidth x filterHeight), then bounces scratch -> target -> scratch for
   each extra pass. */
DmaTag *PSXSurfaceShader_CreateFilter(u64 tbp, s32 psm, s32 width, s32 height,
                                      s32 filterWidth, s32 filterHeight, s32 passes)
{
    s32     bytesPerPixel;          /* left unset for other formats in the original */
    DmaTag *pkt;
    u64     scratch;
    s32     i;

    switch (psm) {
    case 0:
    case 1:
        bytesPerPixel = 4;
        break;
    case 2:
        bytesPerPixel = 2;
        break;
    }

    pkt = (DmaTag *)Mem_AllocAligned(0x40, 0x7f0, kShaderFile, 1770);
    memset(pkt, 0, 0x7f0);
    INIT_REF_TAG(pkt, (passes * 2 + 1) * COPY_PASS_SIZE / 16);

    /* the word address after the target, back in 64-word blocks: worked out among the
       first pass's arguments */
    PSXSurfaceShader_BuildCopyPass((u32 *)(pkt + 1), psm,
                                   scratch = ((bytesPerPixel == 4) ? tbp * 64 + (s64)(width * height)
                                             : tbp * 64 + (s64)(width * height / 2)) >> 6,
                                   filterWidth, filterHeight,
                                   0, tbp, width, height, 0, 0, width, height, 1, 0);
    for (i = 0; i < passes; i++) {
        PSXSurfaceShader_BuildCopyPass((u32 *)((u8 *)pkt + (2 * i + 1) * COPY_PASS_SIZE + 0x10), psm,
                                       scratch, filterWidth, filterHeight, 0,
                                       tbp, width, height, 0, 0, width, height, 1, 1);
        PSXSurfaceShader_BuildCopyPass((u32 *)((u8 *)pkt + (2 * i + 2) * COPY_PASS_SIZE + 0x10), psm,
                                       tbp, width, height, 0,
                                       scratch, filterWidth, filterHeight,
                                       0, 0, filterWidth, filterHeight, 1, 1);
    }
    return pkt;
}

/* 0x001bc980 (224 B) CreateFrameBufferFilter: one bilinear copy of the 640x448
   frame into the render target. The source TEX0 is left 0 here; RunEpilogue
   writes the current back buffer into it (+0x80) every frame. passes is
   ignored. */
DmaTag *PSXSurfaceShader_CreateFrameBufferFilter(u64 tbp, s32 width, s32 height, s32 passes)
{
    DmaTag *pkt;

    pkt = (DmaTag *)Mem_AllocAligned(0x40, 0x7f0, kShaderFile, 1857);
    memset(pkt, 0, 0x7f0);
    INIT_REF_TAG(pkt, 0x12);
    PSXSurfaceShader_BuildCopyPass((u32 *)(pkt + 1), 0, tbp, width, height, 0,
                                   0, 0x400, 0x200, 0, 0, 640, 448, 1, 0);
    return pkt;
}

/* 0x001bca60 (1596 B) WireframeRemap: microprogram id -> id table for the
   wireframe view. Every lit/textured strip program maps to TriStripWireframe,
   every compressed one to TriStripWireframeCompressed; the rest map to
   themselves. A name missing from the table indexes [-1], as in the
   original. */
u16 *WireframeRemap_ctor(u16 *table)
{
    s32 wire, wireCompressed;
    s32 i;

    NamedTable_Find(g_microProgramTable, "NopLoop", 1);        /* result unused */
    wire = (s16)(s64)NamedTable_Find(g_microProgramTable, "TriStripWireframe", 1);
    wireCompressed = (s16)(s64)NamedTable_Find(g_microProgramTable, "TriStripWireframeCompressed", 1);

    for (i = 0; i < 0x80; i++)
        table[i] = (u16)i;

#define MAP(name, to) table[NamedTable_Find(g_microProgramTable, name, 1)] = (to)
    MAP("StripLitCode", wire);
    MAP("StripOptCode", wire);
    MAP("StripOptFogCode", wire);
    MAP("StripFogCullCode", wire);
    MAP("StripOptTexXformCode", wire);
    MAP("StripUnlitCode", wire);
    MAP("StripPrelitCode", wire);
    MAP("EnvmapCode", wire);
    MAP("Envmap2Code", wire);
    MAP("SpecularMapCode", wire);
    MAP("Diffuse", wire);
    MAP("DiffuseTexTrans", wire);
    MAP("Prelit", wire);
    MAP("SpecularMap", wire);
    MAP("EnvironmentMap", wire);

    MAP("DiffuseCompressed", wireCompressed);
    MAP("PrelitCompressed", wireCompressed);
    MAP("EnvironmentMapCompressed", wireCompressed);
    MAP("PrelitReflXYEnvmapCompressed", wireCompressed);
    MAP("PrelitReflXZEnvmapCompressed", wireCompressed);
    MAP("PrelitReflYZEnvmapCompressed", wireCompressed);
    MAP("SpecularMapCompressed", wireCompressed);
    MAP("SpecularMapDualCompressed", wireCompressed);
    MAP("DiffuseTexTransCompressed", wireCompressed);
    MAP("DiffuseScaledTexTransCompressed", wireCompressed);
    MAP("PrelitScaledTexTransCompressed", wireCompressed);
    MAP("TexTransformPrelitCompressed", wireCompressed);
    MAP("SpecularCompressed", wireCompressed);
    MAP("DiffuseScaledCompressed", wireCompressed);
    MAP("PreLitScaledCompressed", wireCompressed);
    MAP("TriStripSpecularCompressed", wireCompressed);
    MAP("TriStripDiffuseScaledCompressed", wireCompressed);
    MAP("TriStripPreLitScaledCompressed", wireCompressed);
    MAP("BackfaceCullCompressed", wireCompressed);
    MAP("NormEnvmapCompressed", wireCompressed);
    MAP("EmbossCompressed", wireCompressed);
    MAP("ChameleonCompressed", wireCompressed);
    MAP("ColorCodedCompressed", wireCompressed);
#undef MAP
    return table;
}

/* 0x001bd0a0 (68 B) deleting destructor with no vptr, next to the remap
   (owner inferred from position) */
void *WireframeRemap_dtor(void *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* ======================================================= PSXSurfaceGeometry.cpp */

/* 0x001bd0f0 (132 B) PSXSurfaceGeometry::PSXSurfaceGeometry */
PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self)
{
    SurfaceGeometry_ctor(self);
    self->vptr = PSXSurfaceGeometry_vtable;
    self->field_c = 0;
    self->layerScaleCount = 0;
    self->field_e = 0xff;
    self->flags = 0;
    self->layerScale[0] = 1.0f;
    self->layerScale[1] = 1.0f;
    self->packet = NULL;
    BIT_OF(self->flags, 0, 0) = 0;
    self->stripChain = NULL;
    self->statA = 0;
    self->statB = 0;
    self->packetCount = 0;
    self->packets = NULL;
    return self;
}

/* 0x001bd180 (160 B) PSXSurfaceGeometry::~PSXSurfaceGeometry (vtable slot 0) */
PSXSurfaceGeometry *PSXSurfaceGeometry_dtor(PSXSurfaceGeometry *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXSurfaceGeometry_vtable;
        if ((self->flags & 1) && self->packet != NULL)
            Mem_Free(self->packet, kGeometryFile, 37);
        if (self->stripChain != NULL)
            Mem_FreeUntagged(self->stripChain);
        SurfaceGeometry_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

void PSXSurfaceGeometry_BuildStripChain(PSXSurfaceGeometry *self, const s32 *stripStart,
                                        s32 totalQwc, StripLibrary *strips, s32 set);

/* a tag set as a REF to data: the data's address is taken before the tag
   itself, as a method's argument before its `this` (inlined) */
static inline void DmaTag_SetRef(DmaTag *data, u32 qwc, DmaTag *tag)
{
    INIT_DMA_TAG(tag, qwc, DMA_ID_REF, data);
}

/* 0x001bd220 (720 B) PSXSurfaceGeometry::Load: header bytes, layer scales and
   stats, then the packed GS data. Skinned geometry (strips != NULL) also
   carries a strip start table; its packet then CALLs a chain that interleaves
   the shared strip headers with the strips. */
int PSXSurfaceGeometry_Load(PSXSurfaceGeometry *self, s64 stream, StripLibrary *strips,
                            s32 set, u32 data)             /* (data not read) */
{
    u8   unused;
    s32  i;
    u32  size;
    s32  skinned;
    s32 *stripStart;
    s32  tableSize;
    u32  qwc;

    SurfaceGeometry_Load(self, stream);
    Stream_Read(g_fileReader, stream, &self->field_c, 1, 1);
    Stream_Read(g_fileReader, stream, &self->layerScaleCount, 1, 1);
    Stream_Read(g_fileReader, stream, &self->field_e, 1, 1);
    Stream_Read(g_fileReader, stream, &unused, 1, 1);
    for (i = 0; i < self->layerScaleCount; i++)
        Stream_Read(g_fileReader, stream, &self->layerScale[i], 4, 1);
    Stream_Read(g_fileReader, stream, &self->statA, 2, 1);
    Stream_Read(g_fileReader, stream, &self->statB, 2, 1);
    Stream_Read(g_fileReader, stream, &size, 4, 1);

    skinned = 0;
    if (strips != NULL) {
        skinned = 1;
        Stream_Read(g_fileReader, stream, &tableSize, 4, 1);
        stripStart = (s32 *)Mem_AllocTemp(tableSize, kGeometryFile, 83);
        Stream_Read(g_fileReader, stream, stripStart, tableSize, 1);
        Stream_Read(g_fileReader, stream, &size, 4, 1);
    }

    if (size != 0) {
        qwc = (u32)(size + 15) >> 4;
        size = qwc * 16;
        self->packet = (DmaTag *)Mem_AllocAligned(0x40, size + 16, kGeometryFile, 96);
        BIT_OF(self->flags, 0, 0) = 1;
        Stream_Read(g_fileReader, stream, self->packet + 1, size, 1);
        if (skinned) {
            PSXSurfaceGeometry_BuildStripChain(self, stripStart, qwc, strips, set);
            Mem_Free(stripStart, kGeometryFile, 107);
            {
                DmaTag *t_;
                DmaTag *chain;

                chain = self->stripChain;
                t_ = self->packet;
                INIT_DMA_TAG(t_, 0, DMA_ID_CALL, chain);
            }
        } else {
            DmaTag_SetRef(self->packet + 1, qwc, self->packet);
        }
    }
    return 1;
}

/* 0x001bd4f0 (32 B) PSXSurfaceGeometry vtable slot 1 (SetMaterial): the base
   version, which resolves "textures\<name>" in g_materialTable */
int PSXSurfaceGeometry_SetMaterial(PSXSurfaceGeometry *self, const char *name, u32 data)
{
    SurfaceGeometry_SetMaterial(self, name, data);
    return 1;
}

/* 0x001bd510 (384 B) PSXSurfaceGeometry::BuildStripChain: for each strip, a
   CALL to its shared header qword followed by a REF to its slice of the
   packet; a RET closes the chain. stripStart holds qword offsets. */
void PSXSurfaceGeometry_BuildStripChain(PSXSurfaceGeometry *self, const s32 *stripStart,
                                        s32 totalQwc, StripLibrary *strips, s32 set)
{
    StripSet *s;
    __typeof__(((StripSet *)0)->headerIndex) index;
    s32       n;
    u8       *addr;
    s32       k, start, len;
    DmaTag   *tag;
    s32       j = 0;
    s = &strips->sets->sets[set];
    n = s->count;
    index = s->headerIndex;

    self->stripChain = (DmaTag *)Mem_Alloc((n * 2 + 1) * 16, kGeometryFile, 149);
    tag = &self->stripChain[n * 2];
    INIT_DMA_TAG(tag, 0, DMA_ID_RET, NULL);

    for (k = 0; k < n; k++) {
        DmaTag_Set(&self->stripChain[j], 0, DMA_ID_CALL, (DmaTag *)(s->headers + index[k] * 16));

        start = stripStart[k];
        addr = (u8 *)self->packet + start * 16 + 16;
        if (k == n - 1)
            len = totalQwc - start;
        else
            len = stripStart[k + 1] - start;
        DmaTag_Set(&self->stripChain[j + 1], len, DMA_ID_REF, (DmaTag *)addr);
        j += 2;
    }
}

/* 0x001bd690 (152 B) PSXSurfaceGeometry::Submit: queues the geometry with its
   own material, or materialOverride when it is not -1. */
void PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                               const float (*lod)[2], s32 animKey, int singlePass,
                               s32 materialOverride)
{
    if (materialOverride != -1)
        PSXSurfaceMaterial_Submit((PSXSurfaceMaterial *)g_materialTable->entries[materialOverride].object, self,
                                  extraPacket, lod, animKey, singlePass);
    else
        PSXSurfaceMaterial_Submit((PSXSurfaceMaterial *)g_materialTable->entries[self->materialId].object, self,
                                  extraPacket, lod, animKey, singlePass);
}

/* 0x001bd730 (216 B) PSXSurfaceGeometry vtable slot 2: LOD table for the
   (possibly overridden) material, scaled by this geometry's layer scales. */
void PSXSurfaceGeometry_ComputeLod(PSXSurfaceGeometry *self, float (*lod)[2],
                                   s32 materialOverride, float maxSize, float scale)
{
    if (materialOverride != -1)
        PSXSurfaceMaterial_ComputeLodTable((PSXSurfaceMaterial *)g_materialTable->entries[materialOverride].object,
                                           lod, self->layerScale, (float)self->layerScaleCount,
                                           maxSize, scale);
    else
        PSXSurfaceMaterial_ComputeLodTable((PSXSurfaceMaterial *)g_materialTable->entries[self->materialId].object,
                                           lod, self->layerScale, (float)self->layerScaleCount,
                                           maxSize, scale);
}

/* 0x001bd810 (200 B) PSXSurfaceGeometry vtable slot 3: swaps material oldId
   for newId (acquiring the new one with the old entry's data, releasing the
   old one). Returns the material id in use. */
s32 PSXSurfaceGeometry_ReplaceMaterial(PSXSurfaceGeometry *self, s32 oldId, s32 newId)
{
    PSXSurfaceMaterial *old;
    u32                 data;

    if (self->materialId == oldId) {
        self->materialId = newId;
        old = (PSXSurfaceMaterial *)g_materialTable->entries[oldId].object;
        if (old != NULL)
            PSXSurfaceMaterial_FlushPendingUploads(old);
        data = NamedTable_GetData(g_materialTable, oldId);
        VIRTUAL_CALL(g_materialTable, vtbl, 0x1c, void (*)(NamedTable *, s32, u32))(g_materialTable,
                                                                            newId, data);
        if (g_materialTable->entries[oldId].refCount != 0)
            NamedTable_Release(g_materialTable, oldId);
    }
    return self->materialId;
}

/* 0x001bd8e0 (512 B) AnimatedMap::AnimatedMap: reads the animatedMap* keys.
   Map 0 also accepts the unsuffixed keys; every map then reads "<key>_<n>"
   with n = index + 1, which wins. */
AnimatedMap *AnimatedMap_ctor(AnimatedMap *self, ParameterBlock *pb,
                             PSXShaderDescriptor *owner, s32 index)
{
    char key[0x88];
    s32  looping, reverse;

    self->flags = 0;
    self->lastTimeMs = -1;
    self->owner = owner;
    self->frame = 0.0f;
    self->framesPerSecond = 1.0f;
    looping = 1;
    reverse = 0;
    self->loopOnEndToFrame = -1;

    if (index == 0) {
        ParameterBlock_GetFloat(pb, "animatedMapInitialFrame", self->frame, &self->frame);
        ParameterBlock_GetFloat(pb, "animatedMapFramesPerSecond", self->framesPerSecond,
                                &self->framesPerSecond);
        ParameterBlock_GetInt(pb, "animatedMapLooping", looping, &looping);
        ParameterBlock_GetInt(pb, "animatedMapReverseLoopOnEnd", reverse, &reverse);
        ParameterBlock_GetInt(pb, "animatedMapLoopOnEndToFrame", self->loopOnEndToFrame,
                              &self->loopOnEndToFrame);
    }
    snprintf(key, 0x80, "animatedMapInitialFrame_%d", index + 1);
    ParameterBlock_GetFloat(pb, key, self->frame, &self->frame);
    snprintf(key, 0x80, "animatedMapFramesPerSecond_%d", index + 1);
    ParameterBlock_GetFloat(pb, key, self->framesPerSecond, &self->framesPerSecond);
    snprintf(key, 0x80, "animatedMapLooping_%d", index + 1);
    ParameterBlock_GetInt(pb, key, looping, &looping);
    snprintf(key, 0x80, "animatedMapReverseLoopOnEnd_%d", index + 1);
    ParameterBlock_GetInt(pb, key, reverse, &reverse);
    snprintf(key, 0x80, "animatedMapLoopOnEndToFrame_%d", index + 1);
    ParameterBlock_GetInt(pb, key, self->loopOnEndToFrame, &self->loopOnEndToFrame);

    BIT_OF(self->flags, 0, 1) = looping;
    BIT_OF(self->flags, 0, 0) = reverse;
    self->animated = 0;
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SurfaceShaderList_typeinfo[2] = { "SurfaceShaderList", 0 };   /* 0x00424e08 */
static const void *PSXSurfaceShaderList_typeinfo_bases[] = { /* 0x00424e10 */
    (void *)SurfaceShaderList_typeinfo, 0, 0, 0,
};
static const void *PSXSurfaceShaderList_typeinfo[2] = { "PSXSurfaceShaderList", PSXSurfaceShaderList_typeinfo_bases }; /* 0x00424e20 */
static const void *SurfaceShaderInstance_typeinfo[2] = { "SurfaceShaderInstance", 0 }; /* 0x00424e68 */
static const void *PSXSurfaceShaderInstance_typeinfo_bases[] = { /* 0x00424e70 */
    (void *)SurfaceShaderInstance_typeinfo, 0, 0, 0,
};
static const void *PSXSurfaceShaderInstance_typeinfo[2] = { "PSXSurfaceShaderInstance", PSXSurfaceShaderInstance_typeinfo_bases }; /* 0x00424e80 */
static const void *SurfaceGeometry_typeinfo[2] = { "SurfaceGeometry", 0 };     /* 0x00424ee0 */
static const void *PSXSurfaceGeometry_typeinfo_bases[] = {   /* 0x00424ee8 */
    (void *)SurfaceGeometry_typeinfo, 0, 0, 0,
};
static const void *PSXSurfaceGeometry_typeinfo[2] = { "PSXSurfaceGeometry", PSXSurfaceGeometry_typeinfo_bases };  /* 0x00424ef8 */
void PSXSurfaceShaderInstance_Init(struct PSXSurfaceShaderInstance *, struct PSXShaderDescriptor *);
void PSXSurfaceShaderInstance_Render(struct PSXSurfaceShaderInstance *);
void PSXSurfaceShaderInstance_RenderAlternate(struct PSXSurfaceShaderInstance *);
PSXSurfaceShaderInstance * PSXSurfaceShaderInstance_dtor(struct PSXSurfaceShaderInstance *, short);
PSXSurfaceShaderList * PSXSurfaceShaderList_dtor(struct PSXSurfaceShaderList *, short);
void *PSXSurfaceShaderList_vtable[] = {       /* 0x004549f8 */
    (void *)PSXSurfaceShaderList_typeinfo, 0, (void *)PSXSurfaceShaderList_dtor,
};
void *PSXSurfaceShaderInstance_vtable[] = {   /* 0x00454a10 */
    (void *)PSXSurfaceShaderInstance_typeinfo, 0, (void *)PSXSurfaceShaderInstance_dtor,
    (void *)PSXSurfaceShaderInstance_Init, (void *)PSXSurfaceShaderInstance_Render,
    (void *)PSXSurfaceShaderInstance_RenderAlternate,
};
void *PSXSurfaceGeometry_vtable[] = {         /* 0x00454a30 */
    (void *)PSXSurfaceGeometry_typeinfo, 0, (void *)PSXSurfaceGeometry_dtor,
    (void *)PSXSurfaceGeometry_SetMaterial, (void *)PSXSurfaceGeometry_ComputeLod,
    (void *)PSXSurfaceGeometry_ReplaceMaterial,
};
