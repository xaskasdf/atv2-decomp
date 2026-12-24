/* PSXLoadingIcon.cpp - curated reconstruction of TU "PSXLoadingIcon.cpp"
 * (0x30fcd0-0x31308f, its name at 0x43d540): PSXLoadingIcon (vtable
 * 0x45fab0 : LoadingIcon; see curated/loading_icon.h), the loading
 * screen's icon. Load mounts "ui\frontend\<name>.lsi", reads its
 * icon_info.ini, uploads its frames to VRAM from block 0x3480 on and
 * builds one GS packet: the frame drawn copied to the one shown (when
 * RefreshDisplay), then a sprite per animation. While it runs, the
 * vertical blank's interrupt handler steps every animation and sends the
 * packet again (when the GIF channel is free), so the icon keeps moving
 * while the game loads. QuadzillaCameraPreRace.cpp ends before it;
 * QuadzillaFirstPersonArms.cpp follows at 0x313090.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/loading_icon.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* PSXTexMap, TexLevel, TextureTransfer, g_renderer,
                                           g_videoCard, g_fileReader, Mem_*, snprintf, SCE_GS_* */
#include "curated/psx_video_card.h"     /* PSXVideoCard */
#include "curated/data_access.h"        /* DataAccess_Mount */
#include "curated/parameter_block.h"

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern double ldexp(double x, int e);                                           /* 0x003688f0 */
extern void  FlushCache(int mode);                                              /* 0x0035a420 */
extern int   AddIntcHandler(int cause, int (*handler)(int), int next);          /* 0x00359e80 */
extern int   RemoveIntcHandler(int cause, int id);                              /* 0x00359ea0 */
extern int   EnableIntc(int cause);                                             /* 0x0035ace8 */
extern int   DisableIntc(int cause);                                            /* 0x0035ac80 */
extern s32   PSXRenderTarget_WaitDma(s32 wait, s32 paths);                      /* 0x00156760 */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern TexLevel *PSXTexMap_GetImage(PSXTexMap *tex);                            /* 0x00159e70 */
extern TextureTransfer *PSXTexMap_PrepareTransfer(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv,
                                                  void *data);                  /* 0x0015c700 */
extern void  TextureTransfer_Send(TextureTransfer *self, s32 wait);             /* 0x00187110 */
extern s32   PSXVideoCard_GetXYOffsetX(PSXVideoCard *self);                     /* 0x00161340 */
extern s32   PSXVideoCard_GetXYOffsetY(PSXVideoCard *self);                     /* 0x00161350 */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* 0x00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* 0x00187330 */
extern void  PacketBuffer_Reset(void *pb);                                      /* 0x001873a0 */
extern void  PacketBuffer_OpenCnt(void *pb);                                    /* 0x001873c0 */
extern void  PacketBuffer_OpenAD(void *pb, s32 eop);                            /* 0x00187430 */
extern u64  *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);                  /* 0x001874c0 */
extern void  PacketBuffer_SetAD(void *pb, u64 *slot, s32 reg, u64 value);       /* 0x00187500 */
extern void  PacketBuffer_Close(void *pb);                                      /* 0x001875e0 */
extern void  PacketBuffer_Send(void *pb, s32 wait, s32 unused);                 /* 0x00187650 */
extern char  g_uiDir[];                         /* 0x00407680 "ui\frontend\" */

static const char kFile[] = "PSXLoadingIcon.cpp";

#define PLI_VTABLE              (PSXLoadingIcon_vtable)
#define INTC_VBLANK_E           3
#define D2_CHCR                 (*(volatile u32 *)0x1000a000)   /* GIF */
#define DMA_STR                 0x100
#define ICON_VRAM_BASE          0x3480  /* the frames' first block */
#define TICKS(s)                ((s) * 1000.0f / 16.66667f)     /* vertical blanks */
#define PB_NEXT(pb)             (*(u64 **)((u8 *)(pb) + 4))     /* PacketBuffer.cur: the next
                                                                   A+D pair's data */
#define VCALL(o, slot)          VIRTUAL_CALL((o), base.vptr, (slot), void (*)(PSXLoadingIcon *))
#define TEX_RELEASE(t)          VIRTUAL_CALL((t), vtbl, 0x10, void (*)(PSXTexMap *))(t)
#define GS_PSMT8                0x13
#define GS_PSMT4                0x14
#define GS_PSMCT16              0x02
#define GS_PSMCT32              0x00
#define TEX0_TCC                ((u64)1 << 34)
#define TEX0_CLD1               ((u64)1 << 61)
#define RGBAQ_GREY              0x3f80000000808080ULL           /* q 1, 128 grey */

static PSXLoadingIcon *s_running;               /* 0x004b7da8 the one animating */

/* the interrupted code's FPU registers (all 32) and control registers ($0,
   $31: a quadword each, by $t0 and $t1) kept round the handler's float
   work (inline asm) */
typedef unsigned int FpuControl __attribute__((mode(TI)));
#define FPU_SAVE(regs, ctl) \
    __asm__ __volatile__( \
    "swc1 $f0, 0(%0)\n" \
    "swc1 $f1, 4(%0)\n" \
    "swc1 $f2, 8(%0)\n" \
    "swc1 $f3, 12(%0)\n" \
    "swc1 $f4, 16(%0)\n" \
    "swc1 $f5, 20(%0)\n" \
    "swc1 $f6, 24(%0)\n" \
    "swc1 $f7, 28(%0)\n" \
    "swc1 $f8, 32(%0)\n" \
    "swc1 $f9, 36(%0)\n" \
    "swc1 $f10, 40(%0)\n" \
    "swc1 $f11, 44(%0)\n" \
    "swc1 $f12, 48(%0)\n" \
    "swc1 $f13, 52(%0)\n" \
    "swc1 $f14, 56(%0)\n" \
    "swc1 $f15, 60(%0)\n" \
    "swc1 $f16, 64(%0)\n" \
    "swc1 $f17, 68(%0)\n" \
    "swc1 $f18, 72(%0)\n" \
    "swc1 $f19, 76(%0)\n" \
    "swc1 $f20, 80(%0)\n" \
    "swc1 $f21, 84(%0)\n" \
    "swc1 $f22, 88(%0)\n" \
    "swc1 $f23, 92(%0)\n" \
    "swc1 $f24, 96(%0)\n" \
    "swc1 $f25, 100(%0)\n" \
    "swc1 $f26, 104(%0)\n" \
    "swc1 $f27, 108(%0)\n" \
    "swc1 $f28, 112(%0)\n" \
    "swc1 $f29, 116(%0)\n" \
    "swc1 $f30, 120(%0)\n" \
    "swc1 $f31, 124(%0)\n" \
    "cfc1 $8, $0\n" \
    "cfc1 $9, $31\n" \
    "sq $8, 0(%1)\n" \
    "sq $9, 16(%1)\n" \
    : : "r"(regs), "r"(ctl) : "memory")
#define FPU_RESTORE(regs, ctl) \
    __asm__ __volatile__( \
    "lwc1 $f0, 0(%0)\n" \
    "lwc1 $f1, 4(%0)\n" \
    "lwc1 $f2, 8(%0)\n" \
    "lwc1 $f3, 12(%0)\n" \
    "lwc1 $f4, 16(%0)\n" \
    "lwc1 $f5, 20(%0)\n" \
    "lwc1 $f6, 24(%0)\n" \
    "lwc1 $f7, 28(%0)\n" \
    "lwc1 $f8, 32(%0)\n" \
    "lwc1 $f9, 36(%0)\n" \
    "lwc1 $f10, 40(%0)\n" \
    "lwc1 $f11, 44(%0)\n" \
    "lwc1 $f12, 48(%0)\n" \
    "lwc1 $f13, 52(%0)\n" \
    "lwc1 $f14, 56(%0)\n" \
    "lwc1 $f15, 60(%0)\n" \
    "lwc1 $f16, 64(%0)\n" \
    "lwc1 $f17, 68(%0)\n" \
    "lwc1 $f18, 72(%0)\n" \
    "lwc1 $f19, 76(%0)\n" \
    "lwc1 $f20, 80(%0)\n" \
    "lwc1 $f21, 84(%0)\n" \
    "lwc1 $f22, 88(%0)\n" \
    "lwc1 $f23, 92(%0)\n" \
    "lwc1 $f24, 96(%0)\n" \
    "lwc1 $f25, 100(%0)\n" \
    "lwc1 $f26, 104(%0)\n" \
    "lwc1 $f27, 108(%0)\n" \
    "lwc1 $f28, 112(%0)\n" \
    "lwc1 $f29, 116(%0)\n" \
    "lwc1 $f30, 120(%0)\n" \
    "lwc1 $f31, 124(%0)\n" \
    "lq $8, 0(%1)\n" \
    "lq $9, 16(%1)\n" \
    "ctc1 $8, $0\n" \
    "ctc1 $9, $31\n" \
    : : "r"(regs), "r"(ctl) : "memory")

/* 0x0030fcd0 (480 B) the vertical blank's end: the running icon stepped
   and sent again unless the GIF channel is still busy; the FPU state
   kept */
int PSXLoadingIcon_VblankHandler(int cause)
{
    float fpr[32];
    FpuControl fcr[2];

    (void)cause;
    FPU_SAVE(fpr, fcr);
    if (s_running->packets != NULL && (D2_CHCR & DMA_STR) == 0)
        PSXLoadingIcon_Animate(s_running);
    FPU_RESTORE(fpr, fcr);
    __asm__ __volatile__("sync.l\n\tei");
    return -1;
}

/* 0x0030feb0 (56 B) */
PSXLoadingIcon *PSXLoadingIcon_ctor(PSXLoadingIcon *self)
{
    LoadingIcon_ctor(&self->base);
    self->base.vptr = PLI_VTABLE;
    self->packets = NULL;
    return self;
}

/* 0x0030fef0 (312 B) the handler off (the DMA waited for), the frames'
   textures released, the animations and the packet freed */
PSXLoadingIcon *PSXLoadingIcon_dtor(PSXLoadingIcon *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = PLI_VTABLE;
        DisableIntc(INTC_VBLANK_E);
        RemoveIntcHandler(INTC_VBLANK_E, 0);
        PSXRenderTarget_WaitDma(1, 3);
        if (self->base.frames != NULL) {
            for (i = 0; i < self->base.frameCount; i++) {
                if (self->base.frames[i].tex != NULL) {
                    TEX_RELEASE(self->base.frames[i].tex);
                    self->base.frames[i].tex = NULL;
                }
            }
            Mem_FreeUntagged(self->base.frames);
        }
        if (self->base.anims != NULL)
            __destroy_new_array(self->base.anims, (void *)IconAnim_dtor);
        if (self->packets != NULL)
            PacketBuffer_dtor(self->packets, 1);
        if (s_running == self)
            s_running = NULL;
        LoadingIcon_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00310030 (96 B) */
IconAnim *IconAnim_dtor(IconAnim *self, short flag)
{
    if (self != NULL) {
        if (self->refName != NULL)
            Mem_FreeUntagged(self->refName);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00310090 (904 B) the icon "ui\frontend\<name>.lsi": its info read,
   the handler added (off), each frame's texture loaded (1555) and given
   its VRAM blocks (a palettized one its CLUT's 4 after), the archive
   unmounted; uploaded and built, the textures released when
   freeTextures, started when start (the frame drawn waited for first) */
void PSXLoadingIcon_Load(PSXLoadingIcon *self, const char *name, s32 freeTextures, s32 start)
{
    char frameName[0x110], path[0x110];
    TexLevel *lv;
    s32 block, i, bpp, w, h, size, bytes;

    block = ICON_VRAM_BASE;
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    snprintf(path, 0x104, "%s%s.lsi", g_uiDir, name);
    DataAccess_Mount((DataAccess *)g_fileReader, path, 1, NULL, 0, 0, NULL, 0, NULL, 0);
    if (!PSXLoadingIcon_ReadInfo(self))
        return;
    AddIntcHandler(INTC_VBLANK_E, PSXLoadingIcon_VblankHandler, 0);
    DisableIntc(INTC_VBLANK_E);
    self->base.frames = (IconFrame *)Mem_Alloc(self->base.frameCount * 0x14, kFile, 203);
    for (i = 0; i < self->base.frameCount; i++) {
        snprintf(frameName, 0x104, "frame%02d.pst", i + 1);
        self->base.frames[i].tex = (PSXTexMap *)PSXTexMap_Load(frameName, TEXFMT_1555, 0);
        FlushCache(0);
        bpp = self->base.frames[i].tex->bpp;
        w = self->base.frames[i].tex->width;
        h = self->base.frames[i].tex->height;
        self->base.frames[i].width = (s16)w;
        self->base.frames[i].height = (s16)h;
        if (self->base.frames[i].tex->bpp == 8)
            self->base.frames[i].psm = GS_PSMT8;
        else if (self->base.frames[i].tex->bpp == 4)
            self->base.frames[i].psm = GS_PSMT4;
        else if (self->base.frames[i].tex->bpp == 16)
            self->base.frames[i].psm = GS_PSMCT16;
        else
            self->base.frames[i].psm = GS_PSMCT32;
        lv = PSXTexMap_GetImage(self->base.frames[i].tex);
        self->base.frames[i].tw = (s16)lv->tw;
        self->base.frames[i].th = (s16)lv->th;
        if (bpp == 4)
            bpp = 8;                                        /* a PSMT4 frame takes a PSMT8's */
        if (w >= h)
            bytes = ((bpp * (w * w)) >> 3) / 256;
        else
            bytes = ((bpp * (h * h)) >> 3) / 256;
        self->base.frames[i].tbp = (s16)block;
        block += bytes;
        if (bpp < 9) {
            self->base.frames[i].cbp = (s16)block;
            block += 4;
        } else {
            self->base.frames[i].cbp = 0;
        }
    }
    DataAccess_UnmountByName((DataAccess *)g_fileReader, path, 1);
    VCALL(self, LICON_SLOT_UPLOAD)(self);
    if (freeTextures != 0) {
        for (i = 0; i < self->base.frameCount; i++) {
            TEX_RELEASE(self->base.frames[i].tex);
            self->base.frames[i].tex = NULL;
        }
    }
    if (start != 0)
        VCALL(self, LICON_SLOT_START)(self);
}

/* 0x00310420 (240 B) vtable slot 1: stopped, the frame drawn waited for,
   each frame uploaded to its blocks (waited for), the packet built */
void PSXLoadingIcon_Upload(PSXLoadingIcon *self)
{
    IconFrame *f;
    TexLevel *lv;
    s32 i;

    VCALL(self, LICON_SLOT_STOP)(self);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    for (i = 0; i < self->base.frameCount; i++) {
        lv = PSXTexMap_GetImage(self->base.frames[i].tex);
        f = &self->base.frames[i];
        TextureTransfer_Send(PSXTexMap_PrepareTransfer(f->tex, f->tbp, f->cbp, lv, lv->data), 1);
        PSXRenderTarget_WaitDma(1, 3);
        FlushCache(0);
    }
    PSXLoadingIcon_BuildPacket(self);
    FlushCache(0);
}

/* the SDK's eestruct.h register builders (its u_long, the EE's 64 bits) */
#define GS_SET_FRAME(fbp, fbw, psm, fbmask) \
    ((u64)(fbp) | ((u64)(fbw) << 16) | ((u64)(psm) << 24) | ((u64)(fbmask) << 32))
#define GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld) \
    ((u64)(tbp) | ((u64)(tbw) << 14) | ((u64)(psm) << 20) | ((u64)(tw) << 26) | \
     ((u64)(th) << 30) | ((u64)(tcc) << 34) | ((u64)(tfx) << 35) | ((u64)(cbp) << 37) | \
     ((u64)(cpsm) << 51) | ((u64)(csm) << 55) | ((u64)(csa) << 56) | ((u64)(cld) << 61))
#define GS_SET_PRIM(prim, iip, tme, fge, abe, aa1, fst, ctxt, fix) \
    ((u64)(prim) | ((u64)(iip) << 3) | ((u64)(tme) << 4) | ((u64)(fge) << 5) | \
     ((u64)(abe) << 6) | ((u64)(aa1) << 7) | ((u64)(fst) << 8) | ((u64)(ctxt) << 9) | \
     ((u64)(fix) << 10))
#define GS_SET_UV(u, v) ((u64)(u) | ((u64)(v) << 16))
#define GS_SET_XYZ(x, y, z) ((u64)(x) | ((u64)(y) << 16) | ((u64)(z) << 32))

/* n = log2 of v, down; then up one when v is not 2^n. Both on n itself (through an inline's
   local the size's two logs are numbered below the corners) */
#define LOG2_DOWN(n, v)                                                                     \
    {                                                                                       \
        s32 v_ = (v);                                                                       \
                                                                                            \
        n = 0;                                                                              \
        while (v_ >>= 1)                                                                    \
            n++;                                                                            \
    }
#define LOG2_ROUND(n, v)                                                                    \
    if ((v) % (s32)ldexp(1.0, n) != 0)                                                      \
        n++;

/* 0x00310510 (2208 B) the packet (made once, 11 qwords an animation): the
   frame shown drawn to (the frame drawn copied over it first, 640 x 448,
   when refresh), a sprite per animation from its first frame at its
   range's start (its alpha scaled to the GS's: by 64 while the ones
   before blend, else 128 - from the first that does not on, as the
   original), its A+D pairs noted to be rewritten; drawing back to the
   frame drawn */
void PSXLoadingIcon_BuildPacket(PSXLoadingIcon *self)
{
    void *pb;
    s32 qwords, i, tw, th, x0, y0, x1, y1;
    float scale;

    qwords = self->base.animCount * 11 + 5;
    if (self->base.refresh != 0)
        qwords += 12;
    else
        qwords += 3;
    if (self->packets == NULL) {
        pb = Mem_New(0x20, kFile, 314);
        if (pb != NULL)
            pb = (__typeof__(pb))PacketBuffer_ctor(pb, qwords, 1);
        self->packets = (__typeof__(self->packets))pb;
    }
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    if (self->base.refresh != 0) {
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_FRAME_1,
                           GS_SET_FRAME(PSXVideoCard_GetDisplayFbp(g_videoCard), 10, g_videoCard->psm, 0));
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, 0x31001);
        PacketBuffer_AddAD(self->packets, SCE_GS_PRIM, 0x116);         /* sprite, textured, UV */
        x0 = PSXVideoCard_GetXYOffsetX(g_videoCard);
        y0 = PSXVideoCard_GetXYOffsetY(g_videoCard);
        x1 = PSXVideoCard_GetXYOffsetX(g_videoCard) + 0x2800;
        y1 = PSXVideoCard_GetXYOffsetY(g_videoCard) + 0x1c00;
        LOG2_DOWN(tw, 640)
        LOG2_DOWN(th, 448)
        LOG2_ROUND(tw, 640)
        LOG2_ROUND(th, 448)
        PacketBuffer_AddAD(self->packets, SCE_GS_TEX0_1,
                           GS_SET_TEX0(PSXVideoCard_GetDrawFbp(g_videoCard) << 5, 10, 0, tw, th, 1, 0, 0, 0, 0, 0, 0));
        PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEX1_1, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV, GS_SET_UV(16, 16));
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, 0x3f80000080808080ULL);
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2, GS_SET_XYZ(x0, y0, 0));
        PacketBuffer_AddAD(self->packets, SCE_GS_UV, GS_SET_UV(0x2800, 0x1c00));
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2, GS_SET_XYZ(x1, y1, 0));
    } else {
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_FRAME_1,
                           GS_SET_FRAME(PSXVideoCard_GetDisplayFbp(g_videoCard), 10, g_videoCard->psm, 0));
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, 0x31001);
    }
    scale = 64.0f;
    for (i = 0; i < self->base.animCount; i++) {
        s32 fr, tbw, tw, th, x0, y0, x1, y1;

        fr = self->base.anims[i].frame0;
        tbw = self->base.frames[fr].width >> 6;
        tw = self->base.frames[fr].tw;
        th = self->base.frames[fr].th;
        x0 = (self->base.anims[i].x0 - (self->base.anims[i].w0 >> 1)) * 16 + PSXVideoCard_GetXYOffsetX(g_videoCard);
        y0 = (self->base.anims[i].y0 - (self->base.anims[i].h0 >> 1)) * 16 + PSXVideoCard_GetXYOffsetY(g_videoCard);
        x1 = (self->base.anims[i].x0 + (self->base.anims[i].w0 >> 1)) * 16 + PSXVideoCard_GetXYOffsetX(g_videoCard);
        y1 = (self->base.anims[i].y0 + (self->base.anims[i].h0 >> 1)) * 16 + PSXVideoCard_GetXYOffsetY(g_videoCard);
        if (self->base.frames[fr].psm == GS_PSMT8 || self->base.frames[fr].psm == GS_PSMT4)
            self->base.anims[i].tex0 = GS_SET_TEX0(self->base.frames[fr].tbp, tbw, self->base.frames[fr].psm, tw, th,
                                                   1, 0, self->base.frames[fr].cbp, 0, 0, 0, 1);
        else if (self->base.frames[fr].psm == GS_PSMCT16)
            self->base.anims[i].tex0 = GS_SET_TEX0(self->base.frames[fr].tbp, tbw, self->base.frames[fr].psm, tw, th,
                                                   0, 0, 0, 0, 0, 0, 0);
        else
            self->base.anims[i].tex0 = GS_SET_TEX0(self->base.frames[fr].tbp, tbw, 0, tw, th, 1, 0, 0, 0, 0, 0, 0);
        if (!BIT_OF(self->base.anims[i].dirs, 0, 6))
            scale = 128.0f;
        self->base.anims[i].alpha0 *= scale;
        self->base.anims[i].alpha1 *= scale;
        self->base.anims[i].alpha *= scale;
        self->base.anims[i].alphaStep *= scale;
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_PRIM, GS_SET_PRIM(6, 0, 1, 0, BIT_OF(self->base.anims[i].dirs, 0, 6), 0, 1, 0, 0));
        PacketBuffer_AddAD(self->packets, SCE_GS_ALPHA_1, self->base.anims[i].alphaReg);
        self->base.anims[i].tex0Slot = PB_NEXT(self->packets);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEX0_1, self->base.anims[i].tex0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEX1_1, 0xffffffb500000160ULL);
        self->base.anims[i].uv0Slot = PB_NEXT(self->packets);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV, GS_SET_UV(16, 16));
        self->base.anims[i].rgbaSlot = PB_NEXT(self->packets);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, (u64)self->base.anims[i].alpha0 << 24 | RGBAQ_GREY);
        self->base.anims[i].xyz0Slot = PB_NEXT(self->packets);
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2, GS_SET_XYZ(x0, y0, 0));
        self->base.anims[i].uv1Slot = PB_NEXT(self->packets);
        PacketBuffer_AddAD(self->packets, SCE_GS_UV,
                           GS_SET_UV(self->base.frames[fr].tex->width << 4, self->base.frames[fr].tex->height << 4));
        self->base.anims[i].xyz1Slot = PB_NEXT(self->packets);
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZ2, GS_SET_XYZ(x1, y1, 0));
    }
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_AddAD(self->packets, SCE_GS_FRAME_1,
                       GS_SET_FRAME(PSXVideoCard_GetDrawFbp(g_videoCard), 10, g_videoCard->psm, 0));
    PacketBuffer_Close(self->packets);
}

/* a range's ends from two settings, low and high, and whether it runs
   back (inlined) */
#define Range_From(start, end, lo, hi) \
    do { \
    *(lo) = (s16)(s32)FMIN((float)(start), (float)(end)); \
    *(hi) = (s16)(s32)FMAX((float)(start), (float)(end)); \
    } while (0)

static inline s32 Icon_Min(s32 a, s32 b)
{
    return (a < b) ? a : b;
}

static inline s32 Icon_Max(s32 a, s32 b)
{
    return (a > b) ? a : b;
}

/* 0x00310db0 (3088 B) icon_info.ini: "General" (the frames, the
   animations, RefreshDisplay), then each "Animation<n>": its reference
   name, its ranges (each from its start, backwards when the end is
   lower; frames from 1), loops and turns, its ALPHA register and its
   steps from the times. 0 without the file or a section */
int PSXLoadingIcon_ReadInfo(PSXLoadingIcon *self)
{
    s32 r;
    ParameterBlock pb;
    char buf[0x110];
    s32 v, s, e;
    float as, ae;
    float frameTime, moveTime, sizeTime, alphaTime;
    s32 ca, cb, cc, cd, fix;
    s32 i, n;
    const char *name;

    name = "icon_info.ini";
    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, name, 0)) {
        r = 0;
        ParameterBlock_dtor(&pb, -1);
        return r;
    }
    if (!ParameterBlock_SelectSection(&pb, "General")) {
        r = 0;
        ParameterBlock_dtor(&pb, -1);
        return r;
    }
    ParameterBlock_GetInt(&pb, "NumberOfFrames", 0, &self->base.frameCount);
    ParameterBlock_GetInt(&pb, "NumberOfAnimations", 0, &self->base.animCount);
    ParameterBlock_GetInt(&pb, "RefreshDisplay", 1, &v);
    self->base.refresh = (u8)v;
    n = self->base.animCount;
    self->base.anims = (IconAnim *)__construct_new_array(Mem_Alloc(n * 0x88 + 0x10, kFile, 481),
                                                         (void *)IconAnim_ctor,
                                                         (void *)IconAnim_dtor, 0x88, n);
    for (i = 0; i < self->base.animCount; i++) {
        snprintf(buf, 0x104, "Animation%d", i + 1);
        if (!ParameterBlock_SelectSection(&pb, buf)) {
            r = 0;
            ParameterBlock_dtor(&pb, -1);
            return r;
        }
        self->base.anims[i].done = 0;
        ParameterBlock_GetString(&pb, "ReferenceName", "none", buf, -1);
        if (strcmp(buf, "none") != 0) {
            self->base.anims[i].refName = (char *)Mem_Alloc(0x104, kFile, 493);
            memcpy(self->base.anims[i].refName, buf, 0x104);
        }
        ParameterBlock_GetInt(&pb, "StartFrame", 1, &s);
        ParameterBlock_GetInt(&pb, "EndFrame", 1, &e);
        self->base.anims[i].frame0 = (s16)Icon_Min(s - 1, e - 1);
        self->base.anims[i].frame1 = (s16)Icon_Max(s - 1, e - 1);
        BIT_OF(self->base.anims[i].dirs, 0, 0) = (s > e);
        self->base.anims[i].frame = (float)self->base.anims[i].frame0;
        ParameterBlock_GetFloat(&pb, "AnimateTime", 0.0f, &frameTime);
        ParameterBlock_GetInt(&pb, "LoopAnimation", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 0) = v;
        ParameterBlock_GetInt(&pb, "ReversableAnimation", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 4) = v;
        ParameterBlock_GetInt(&pb, "StartPosX", 0, &s);
        ParameterBlock_GetInt(&pb, "EndPosX", 0, &e);
        Range_From(s, e, &self->base.anims[i].x0, &self->base.anims[i].x1);
        BIT_OF(self->base.anims[i].dirs, 0, 1) = (s > e);
        self->base.anims[i].x = (float)self->base.anims[i].x0;
        ParameterBlock_GetInt(&pb, "StartPosY", 0, &s);
        ParameterBlock_GetInt(&pb, "EndPosY", 0, &e);
        Range_From(s, e, &self->base.anims[i].y0, &self->base.anims[i].y1);
        BIT_OF(self->base.anims[i].dirs, 0, 2) = (s > e);
        self->base.anims[i].y = (float)self->base.anims[i].y0;
        ParameterBlock_GetFloat(&pb, "MoveTime", 0.0f, &moveTime);
        ParameterBlock_GetInt(&pb, "LoopMovement", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 1) = v;
        ParameterBlock_GetInt(&pb, "ReversableMovement", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 5) = v;
        ParameterBlock_GetInt(&pb, "StartSizeX", 0x20, &s);
        ParameterBlock_GetInt(&pb, "EndSizeX", 0x20, &e);
        Range_From(s, e, &self->base.anims[i].w0, &self->base.anims[i].w1);
        BIT_OF(self->base.anims[i].dirs, 0, 3) = (s > e);
        self->base.anims[i].w = (float)self->base.anims[i].w0;
        ParameterBlock_GetInt(&pb, "StartSizeY", 0x20, &s);
        ParameterBlock_GetInt(&pb, "EndSizeY", 0x20, &e);
        Range_From(s, e, &self->base.anims[i].h0, &self->base.anims[i].h1);
        BIT_OF(self->base.anims[i].dirs, 0, 4) = (s > e);
        self->base.anims[i].h = (float)self->base.anims[i].h0;
        ParameterBlock_GetFloat(&pb, "SizeTime", 0.0f, &sizeTime);
        ParameterBlock_GetInt(&pb, "LoopSizing", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 2) = v;
        ParameterBlock_GetInt(&pb, "ReversableSizing", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 6) = v;
        ParameterBlock_GetFloat(&pb, "StartOpacity", 100.0f, &as);
        ParameterBlock_GetFloat(&pb, "EndOpacity", 100.0f, &ae);
        as = as / 100.0f;
        ae = ae / 100.0f;
        self->base.anims[i].alpha0 = FMIN(as, ae);
        self->base.anims[i].alpha1 = FMAX(as, ae);
        BIT_OF(self->base.anims[i].dirs, 0, 5) = (as > ae);
        self->base.anims[i].alpha = as;
        ParameterBlock_GetFloat(&pb, "OpacityTime", 0.0f, &alphaTime);
        ParameterBlock_GetInt(&pb, "LoopOpacity", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 3) = v;
        ParameterBlock_GetInt(&pb, "ReversableOpacity", 0, &v);
        BIT_OF(self->base.anims[i].flags, 0, 7) = v;
        ParameterBlock_GetInt(&pb, "AlphaBlendingOn", 1, &v);
        BIT_OF(self->base.anims[i].dirs, 0, 6) = v;
        ParameterBlock_GetInt(&pb, "InputColorA", 0, &ca);
        ParameterBlock_GetInt(&pb, "InputColorB", 1, &cb);
        ParameterBlock_GetInt(&pb, "InputAlphaC", 0, &cc);
        ParameterBlock_GetInt(&pb, "InputColorD", 1, &cd);
        ParameterBlock_GetInt(&pb, "FixedAlphaValue", 0x80, &fix);
        self->base.anims[i].alphaReg = ((u64)fix << 32) | (((u64)cd << 6) | (((u64)cc << 4) | ((u64)ca | ((u64)cb << 2))));
        PSXLoadingIcon_SetTiming(self, i, frameTime, moveTime, sizeTime, alphaTime);
    }
    r = 1;
    ParameterBlock_dtor(&pb, -1);
    return r;
}

/* 0x003119c0 (16 B) */
IconAnim *IconAnim_ctor(IconAnim *self)
{
    self->refName = NULL;
    return self;
}

/* 0x003119d0 (56 B) vtable slot 5: animated at each vertical blank */
void PSXLoadingIcon_Start(PSXLoadingIcon *self)
{
    s_running = self;
    EnableIntc(INTC_VBLANK_E);
    self->base.running = 1;
}

/* 0x00311a10 (52 B) vtable slot 6 */
void PSXLoadingIcon_Stop(PSXLoadingIcon *self)
{
    DisableIntc(INTC_VBLANK_E);
    self->base.running = 0;
    s_running = NULL;
}

/* 0x00311a50 (280 B) vtable slot 2: the named animation's sprite at x, y
   (stopped meanwhile) */
void PSXLoadingIcon_SetPosition(PSXLoadingIcon *self, const char *name, s32 x, s32 y)
{
    s32 running = self->base.running;
    s32 i;

    if (running != 0)
        VCALL(self, LICON_SLOT_STOP)(self);
    for (i = 0; i < self->base.animCount; i++) {
        if (self->base.anims[i].refName != NULL && strcmp(name, self->base.anims[i].refName) == 0) {
            self->base.anims[i].x = (float)x;
            self->base.anims[i].y = (float)y;
            break;
        }
    }
    FlushCache(0);
    if (running != 0)
        VCALL(self, LICON_SLOT_START)(self);
}

/* 0x00311b70 (280 B) vtable slot 3: its size w x h */
void PSXLoadingIcon_SetSize(PSXLoadingIcon *self, const char *name, s32 w, s32 h)
{
    s32 running = self->base.running;
    s32 i;

    if (running != 0)
        VCALL(self, LICON_SLOT_STOP)(self);
    for (i = 0; i < self->base.animCount; i++) {
        if (self->base.anims[i].refName != NULL && strcmp(name, self->base.anims[i].refName) == 0) {
            self->base.anims[i].w = (float)w;
            self->base.anims[i].h = (float)h;
            break;
        }
    }
    FlushCache(0);
    if (running != 0)
        VCALL(self, LICON_SLOT_START)(self);
}

/* 0x00311c90 (244 B) vtable slot 4: its opacity alpha (the GS's) */
void PSXLoadingIcon_SetOpacity(PSXLoadingIcon *self, const char *name, s32 alpha)
{
    s32 running = self->base.running;
    s32 i;

    if (running != 0)
        VCALL(self, LICON_SLOT_STOP)(self);
    for (i = 0; i < self->base.animCount; i++) {
        if (self->base.anims[i].refName != NULL && strcmp(name, self->base.anims[i].refName) == 0) {
            self->base.anims[i].alpha = (float)alpha;
            break;
        }
    }
    FlushCache(0);
    if (running != 0)
        VCALL(self, LICON_SLOT_START)(self);
}

/* a channel stepped on (back when its dirs bit is set) unless stopped; at
   an end of lo .. hi it stops there, or with loop starts again from the
   other end, or with loop and rev turns round (inlined six times) */
#define Channel_Step(a, v, step, lo, hi, bit, cb, lb, rb) \
    do {                                                  \
    float st_;                                            \
    if (((a)->done & (bit)) == 0) {                       \
        if (!BIT_OF((a)->dirs, 0, cb)) {                  \
            st_ = (step);                                 \
            *(v) += st_;                                  \
            if (*(v) >= (hi)) {                           \
                if (!BIT_OF((a)->flags, 0, lb)) {         \
                    (a)->done |= (bit);                   \
                    *(v) = (hi);                          \
                } else if (BIT_OF((a)->flags, 0, rb)) {   \
                    BIT_OF((a)->dirs, 0, cb) = 1;         \
                    *(v) = (hi);                          \
                } else {                                  \
                    *(v) = (lo);                          \
                }                                         \
            }                                             \
        } else {                                          \
            st_ = (step);                                 \
            *(v) = *(v) - st_;                            \
            if (*(v) <= (lo)) {                           \
                if (!BIT_OF((a)->flags, 0, lb)) {         \
                    (a)->done |= (bit);                   \
                    *(v) = (lo);                          \
                } else if (BIT_OF((a)->flags, 0, rb)) {   \
                    BIT_OF((a)->dirs, 0, cb) = 0;         \
                    *(v) = (lo);                          \
                } else {                                  \
                    *(v) = (hi);                          \
                }                                         \
            }                                             \
        }                                                 \
    }                                                     \
    } while (0)

/* 0x00311d90 (3944 B) at a vertical blank: each animation still going
   drawn as it is now (its frame's TEX0, its corners, its opacity up to
   255, its frame's size), then stepped; the packet sent (not waited
   for) */
void PSXLoadingIcon_Animate(PSXLoadingIcon *self)
{
    IconAnim *a;
    IconFrame *f;
    s32 i, x, y, w, h, alpha, fi, x0, y0, x1, y1;

    for (i = 0; i < self->base.animCount; i++) {
        a = &self->base.anims[i];
        if (a->done == 0x3f)
            continue;
        FTOI_STORE_S(fi, a->frame + 0.5f);
        f = &self->base.frames[fi];
        PacketBuffer_SetAD(self->packets, a->tex0Slot, SCE_GS_TEX0_1,
                           GS_SET_TEX0(f->tbp, f->width >> 6, f->psm, f->tw, f->th, 1, 0, f->cbp, 0, 0, 0, 1));
        FTOI_STORE_S(x, self->base.anims[i].x + 0.5f);
        FTOI_STORE_S(y, self->base.anims[i].y + 0.5f);
        FTOI_STORE_S(w, self->base.anims[i].w + 0.5f);
        FTOI_STORE_S(h, self->base.anims[i].h + 0.5f);
        FTOI_STORE_S(alpha, self->base.anims[i].alpha + 0.5f);
        alpha = (alpha < 255) ? alpha : 255;
        x0 = (x - (w >> 1)) * 16;
        y0 = (y - (h >> 1)) * 16;
        x1 = x0 + w * 16;
        y1 = y0 + h * 16;
        x0 += PSXVideoCard_GetXYOffsetX(g_videoCard);
        y0 += PSXVideoCard_GetXYOffsetY(g_videoCard);
        x1 += PSXVideoCard_GetXYOffsetX(g_videoCard);
        y1 += PSXVideoCard_GetXYOffsetY(g_videoCard);
        PacketBuffer_SetAD(self->packets, self->base.anims[i].xyz0Slot, SCE_GS_XYZ2,
                           (u64)x0 | (u64)y0 << 16);
        PacketBuffer_SetAD(self->packets, self->base.anims[i].xyz1Slot, SCE_GS_XYZ2,
                           (u64)x1 | (u64)y1 << 16);
        PacketBuffer_SetAD(self->packets, self->base.anims[i].rgbaSlot, SCE_GS_RGBAQ,
                           (u64)alpha << 24 | RGBAQ_GREY);
        PacketBuffer_SetAD(self->packets, self->base.anims[i].uv0Slot, SCE_GS_UV, 0x100010);
        PacketBuffer_SetAD(self->packets, self->base.anims[i].uv1Slot, SCE_GS_UV,
                           (u64)(self->base.frames[fi].width << 4) | (u64)(self->base.frames[fi].height << 4) << 16);
        Channel_Step(&self->base.anims[i], &self->base.anims[i].frame, self->base.anims[i].frameStep, (float)self->base.anims[i].frame0, (float)self->base.anims[i].frame1, ICONC_FRAME, 0,
                     0, 4);
        Channel_Step(&self->base.anims[i], &self->base.anims[i].x, self->base.anims[i].xStep, (float)self->base.anims[i].x0, (float)self->base.anims[i].x1, ICONC_X, 1, 1,
                     5);
        Channel_Step(&self->base.anims[i], &self->base.anims[i].y, self->base.anims[i].yStep, (float)self->base.anims[i].y0, (float)self->base.anims[i].y1, ICONC_Y, 2, 1,
                     5);
        Channel_Step(&self->base.anims[i], &self->base.anims[i].w, self->base.anims[i].wStep, (float)self->base.anims[i].w0, (float)self->base.anims[i].w1, ICONC_W, 3, 2,
                     6);
        Channel_Step(&self->base.anims[i], &self->base.anims[i].h, self->base.anims[i].hStep, (float)self->base.anims[i].h0, (float)self->base.anims[i].h1, ICONC_H, 4, 2,
                     6);
        Channel_Step(&self->base.anims[i], &self->base.anims[i].alpha, self->base.anims[i].alphaStep, self->base.anims[i].alpha0, self->base.anims[i].alpha1, ICONC_ALPHA, 5,
                     3, 7);
    }
    PacketBuffer_Send(self->packets, 0, 1);
}

/* 0x00312d00 (900 B) an animation's steps: each channel from where it is
   to its range's high end in its time (none: it stays; a stopped one, but
   the frames', goes again), in vertical blanks (stopped meanwhile) */
void PSXLoadingIcon_SetTiming(PSXLoadingIcon *self, s32 anim, float frameTime, float moveTime,
                              float sizeTime, float alphaTime)
{
    s32 running = self->base.running;
    float t;

    if (running != 0)
        VCALL(self, LICON_SLOT_STOP)(self);
    if (frameTime > 0.0f)
        self->base.anims[anim].frameStep = ((float)self->base.anims[anim].frame1 - self->base.anims[anim].frame) / TICKS(frameTime);
    else
        self->base.anims[anim].frameStep = 0.0f;
    if (moveTime > 0.0f) {
        t = TICKS(moveTime);
        self->base.anims[anim].xStep = ((float)self->base.anims[anim].x1 - self->base.anims[anim].x) / t;
        self->base.anims[anim].yStep = ((float)self->base.anims[anim].y1 - self->base.anims[anim].y) / t;
        self->base.anims[anim].done &= ~(ICONC_X | ICONC_Y);
    } else {
        self->base.anims[anim].xStep = 0.0f;
        self->base.anims[anim].yStep = 0.0f;
        self->base.anims[anim].done |= ICONC_X | ICONC_Y;
    }
    if (sizeTime > 0.0f) {
        t = TICKS(sizeTime);
        self->base.anims[anim].wStep = ((float)self->base.anims[anim].w1 - self->base.anims[anim].w) / t;
        self->base.anims[anim].hStep = ((float)self->base.anims[anim].h1 - self->base.anims[anim].h) / t;
        self->base.anims[anim].done &= ~(ICONC_W | ICONC_H);
    } else {
        self->base.anims[anim].wStep = 0.0f;
        self->base.anims[anim].hStep = 0.0f;
        self->base.anims[anim].done |= ICONC_W | ICONC_H;
    }
    if (alphaTime > 0.0f) {
        self->base.anims[anim].alphaStep = (self->base.anims[anim].alpha1 - self->base.anims[anim].alpha) / TICKS(alphaTime);
        self->base.anims[anim].done &= ~0x20;
    } else {
        self->base.anims[anim].alphaStep = 0.0f;
        self->base.anims[anim].done |= 0x20;
    }
    FlushCache(0);
    if (running != 0)
        VCALL(self, LICON_SLOT_START)(self);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *LoadingIcon_typeinfo[2] = { "LoadingIcon", 0 };         /* 0x0043d810 */
static const void *PSXLoadingIcon_typeinfo_bases[] = {       /* 0x0043d818 */
    (void *)LoadingIcon_typeinfo, 0, 0, 0,
};
static const void *PSXLoadingIcon_typeinfo[2] = { "PSXLoadingIcon", PSXLoadingIcon_typeinfo_bases };      /* 0x0043d828 */
void *PSXLoadingIcon_vtable[] = {             /* 0x0045fab0 */
    (void *)PSXLoadingIcon_typeinfo, 0, (void *)LoadingIcon_Slot0, (void *)PSXLoadingIcon_Upload,
    (void *)PSXLoadingIcon_SetPosition, (void *)PSXLoadingIcon_SetSize, (void *)PSXLoadingIcon_SetOpacity,
    (void *)PSXLoadingIcon_Start, (void *)PSXLoadingIcon_Stop,
};
