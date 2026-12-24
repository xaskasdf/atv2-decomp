/* PSXVideoCard.cpp - curated reconstruction of TU "PSXVideoCard.cpp"
 * (0x15da40-0x1617ff, asserts at 0x41fb30): PSXVideoCard (vtable
 * 0x452d20 : VideoCard), the PS2 display (see curated/psx_video_card.h).
 * PSXTexMap.cpp ends before it; Quadtree.cpp follows at 0x161800.
 *
 * Part 1 (0x15da40-0x15e36f): the GS VSync interrupt and the wait on it,
 * construction, Init (the ten display modes, the interrupt handler),
 * Shutdown, and choosing a mode.
 * Part 2 (0x15e370-0x15f4af): the flip (with the frame rates), the frame
 * and Z buffers, the display and drawing registers, clearing.
 * Part 3 (0x15f4b0-0x160abf): drawing a texture, blending a colour over
 * the frame, fading out and in (slots 4 to 7), the pre-flip objects.
 * Part 4 (0x160ac0-0x1617ff): VRAM copies of whole frames, drawing an image
 * from VRAM, the VRAM accessors, other draw targets, NTSC or 480p, and the
 * ContainerList<VideoPreFlipObject*> Get copy.
 *
 * It replaces PSXVideoCardStubs.cpp. Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/psx_render.h"                /* Mem_*, memset */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_video_card.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

/* libkernel */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern int   AddIntcHandler(int cause, int (*handler)(int), int next);          /* FUN_00359e80: syscall
                                                                                   0x10 */
extern int   RemoveIntcHandler(int cause, int id);                              /* FUN_00359ea0: syscall
                                                                                   0x11 */
extern int   DisableIntc(int cause);                                            /* FUN_0035ac80 */
extern int   EnableIntc(int cause);                                             /* FUN_0035ace8 */

/* PSXTextureTransfer.c */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* PSXTextureTransfer_
                                                                                   internal_00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* FUN_00187330 */

extern VideoCard *VideoCard_ctor(VideoCard *self);                              /* 0x0016d8f0 */
extern VideoCard *VideoCard_dtor(VideoCard *self, short flag);                  /* 0x0016d9a0 */
extern void VideoCard_virtual_1(VideoCard *self);                               /* 0x0016d990 */

/* libgraph */
extern void *sceGsGetGParam(void);                                              /* FUN_0034f870 */
extern int   sceGsResetGraph(s16 mode, s16 inter, s16 omode, s16 ffmode);       /* FUN_0034f6e0 */
extern void  FlushCache(int mode);                                              /* syscall stub
                                                                                   0x0035a420 */

/* PacketBuffer (PSXTextureTransfer.c): a DMA chain of GIF packets */
extern void PacketBuffer_Reset(void *pb);                                       /* FUN_001873a0 */
extern void PacketBuffer_OpenCnt(void *pb);                                     /* FUN_001873c0 */
extern void PacketBuffer_OpenAD(void *pb, s32 eop);                             /* FUN_00187430 */
extern u64 *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);                   /* FUN_001874c0 */
extern void PacketBuffer_Close(void *pb);                                       /* FUN_001875e0: END tag */
extern void PacketBuffer_Send(void *pb, s32 wait, s32 a2);                      /* FUN_00187650: GIF
                                                                                   channel */

/* PSXTexMap.cpp, PSXTextureTransfer.c and the texture cache */
extern TexLevel *PSXTexMap_GetImage(PSXTexMap *tex);                            /* 0x00159e70 */
extern TextureTransfer *PSXTexMap_PrepareTransfer(PSXTexMap *tex, s32 tbp, s32 cbp,
                                                 TexLevel *image, void *data);  /* 0x0015c700 */
extern void  TextureTransfer_LoadImage(TextureTransfer *xfer, void *data, s32 tbp, s32 width,
                                       s32 height, s32 x, s32 y, s32 psm, s32 bpp); /* FUN_001861a0 */
extern void  TextureTransfer_Send(TextureTransfer *self, s32 wait);             /* FUN_00187110 */
extern double ldexp(double x, int e);                                           /* FUN_003688f0 */
extern void *g_textureCache;                    /* 0x0048a1c0 */

#define TEXCACHE_TRANSFER       (*(TextureTransfer **)((u8 *)g_textureCache + 0x80))

extern s32   PSXRenderTarget_WaitDma(s32 wait, s32 paths);                      /* 0x00156760 */
extern void  Camera_GetViewportRect(Camera *cam, s32 *rect);                    /* 0x0011b500: x0, y0,
                                                                                   x1, y1 */

/* later in the TU */
s32  PSXVideoCard_FindMode(PSXVideoCard *self, s32 width, s32 height, s32 bpp);
int  PSXVideoCard_SetupBuffers(PSXVideoCard *self, s32 width, s32 height, s32 interlace,
                               s32 ffmode);
void PSXVideoCard_FillVram(PSXVideoCard *self, u8 r, u8 g, u8 b, u8 a);
int  PSXVideoCard_SetDisplayBuffer(PSXVideoCard *self, s16 buffer);
int  PSXVideoCard_SetDrawBuffer(PSXVideoCard *self, s16 buffer);
int  PSXVideoCard_ClearView(PSXVideoCard *self, float z, s32 *rect, u32 rgb, s32 what);
int  PSXVideoCard_Clear(PSXVideoCard *self, float z, s32 *rect, Camera *cam, u32 rgb, s32 what);
s32  PSXVideoCard_Flip(PSXVideoCard *self, s32 wait);
void PSXVideoCard_BlendColor(PSXVideoCard *self, u32 argb);
void PSXVideoCard_RunPreFlip(PSXVideoCard *self);
void PSXVideoCard_SaveDisplay(PSXVideoCard *self, s32 freeze);
void PSXVideoCard_RestoreDisplay(PSXVideoCard *self);
void PSXVideoCard_CopyDrawToDisplay(PSXVideoCard *self);
void PSXVideoCard_ResetGraph(PSXVideoCard *self);
VideoPreFlipObject *ContainerList_VideoPreFlipObject_Get(ContainerList *self, s32 index);

extern volatile s32 g_vsyncCount;               /* 0x00489008: VSync interrupts so far */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 */

static const char kFile[] = "PSXVideoCard.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
volatile s32 g_vsyncCount;                          /* 0x00489008 */

#define GS_PMODE                (*(volatile u64 *)0x12000000)
#define GS_SMODE2               (*(volatile u64 *)0x12000020)
#define GS_DISPFB1              (*(volatile u64 *)0x12000070)
#define GS_DISPLAY1             (*(volatile u64 *)0x12000080)
#define GS_DISPFB2              (*(volatile u64 *)0x12000090)
#define GS_DISPLAY2             (*(volatile u64 *)0x120000a0)
#define GS_BGCOLOR              (*(volatile u64 *)0x120000e0)
#define GS_CSR                  (*(volatile u64 *)0x12001000)
#define GS_IMR                  (*(volatile u64 *)0x12001010)
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define INTC_GS                 0

#define VC_CALL(o, slot, T)     VIRTUAL_CALL((o), base.vptr, (slot), T)

/* the time in ms (timer 0 at 576 kHz with its overflows, 57600 ticks
   each) (inlined twice) */
static inline float Timer_Ms(void)
{
    u32 overflows, count;

    DIntr();
    overflows = g_timer0Overflows;
    count = T0_COUNT;
    EIntr();
    return (1.0f / 576.0f) * (float)(count + overflows * 57600);
}

/* --------------------------------------------------------------- part 1 */

/* 0x0015da40 (68 B, missing from the catalog) the GS interrupt handler:
   counts VSyncs, clears VSINT and unmasks only it */
static int VSyncHandler(int cause)
{
    g_vsyncCount++;
    GS_CSR = 8;
    GS_IMR = 0xfffff7ffULL;
    __asm__ __volatile__("sync.l\n\tei");
    return -1;
}

/* 0x0015da90 (436 B) waits until VSync number count; when more than
   17 ms per awaited VSync pass, the GS interrupt is cleared and unmasked
   again (and the wait goes on) */
void PSXVideoCard_WaitVSync(s32 count)
{
    float limit = 17.0f * (float)(count - g_vsyncCount);
    float start = 0.0f;

    while (g_vsyncCount < count) {
        if (start == 0.0f) {
            start = Timer_Ms();
        } else if (!(Timer_Ms() - start <= limit)) {
            GS_CSR = 8;
            GS_IMR = 0xfffff7ffULL;
        }
    }
}

/* 0x0015dc50 (508 B) PSXVideoCard::PSXVideoCard */
PSXVideoCard *PSXVideoCard_ctor(PSXVideoCard *volatile self)
{
    VideoCard_ctor(&self->base);
    self->base.vptr = PSXVideoCard_vtable;
    self->base.field_c = 0;
    self->lastFlipMs = 0;
    self->flipMs = 0;
    self->fpsFrame = 0;
    self->fpsTime = 0;
    self->fps = 0;
    self->flipFps = 0;
    self->frameFps = 0;
    self->field_2f4 = 0;
    self->packetBuffer = NULL;
    self->frameCount = 0;
    self->base.frame = 0;
    self->modes = NULL;
    self->displayBuffer = 1;
    memset(self->viewRect, 0, sizeof(self->viewRect));
    self->fbp1 = 0;
    self->zbp = 0;
    self->base.bpp = 32;
    self->psm = 0;
    self->zpsm = 0x31;
    self->zmask = 0xffffff;
    BIT_OF(self->flags315, 0, 0) = 1;
    BIT_OF(self->flags315, 0, 1) = 0;
    BIT_OF(self->flags315, 0, 2) = 0;
    self->field_312 = 0;
    self->field_313 = 0;
    self->field_314 = 0x7f;
    self->pmodeAlpha = 0x80;
    self->magh = 4;
    self->tvOffsetX = 0;
    self->tvOffsetY = 0;
    self->dtvOffsetX = -0xa3;
    self->dtvOffsetY = 0;
    BIT_OF(self->flags31c, 0, 0) = 0;
    BIT_OF(self->flags31c, 0, 1) = 0;
    self->fadeInMs = 500;
    self->customTarget = 0;
    self->ntsc = 1;
    return self;
}

/* 0x0015de50 (140 B) PSXVideoCard::~PSXVideoCard (slot 0): the interrupt
   handler goes */
PSXVideoCard *PSXVideoCard_dtor(PSXVideoCard *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXVideoCard_vtable;
        DisableIntc(INTC_GS);
        RemoveIntcHandler(INTC_GS, 0);
        if (self->packetBuffer != NULL)
            PacketBuffer_dtor(self->packetBuffer, 1);
        VideoCard_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0015dee0 (440 B) the ten display modes (256..640 wide at 32 and 16
   bits, 448 high, with the VRAM three such buffers leave), a packet
   buffer, and the VSync handler */
PSXVideoCard *PSXVideoCard_Init(PSXVideoCard *self)
{
    s32   i;
    void *mem;

    self->modeCount = 10;
    self->modeIndex = 4;
    s32   width[10] = { 0x100, 0x140, 0x180, 0x200, 0x280,                /* from 0x00404c70 */
                        0x100, 0x140, 0x180, 0x200, 0x280 };
    s32   bpp[10] = { 32, 32, 32, 32, 32, 16, 16, 16, 16, 16 };           /* from 0x00404ca0 */
    self->modes = (VideoMode *)Mem_AllocTemp(self->modeCount * sizeof(VideoMode), kFile, 201);
    for (i = 0; i < self->modeCount; i++) {
        self->modes[i].width = width[i];
        self->modes[i].height = 448;
        self->modes[i].bpp = bpp[i];
        self->modes[i].field_10 = 0;
        self->modes[i].vramLeft = 0x400000 - (width[i] * 448 * bpp[i] / 8) * 3;
    }
    self->base.vramSize = 0x400000;
    mem = Mem_New(0x20, kFile, 222);
    if (mem != NULL)
        mem = (__typeof__(mem))PacketBuffer_ctor(mem, 0x28, 1);
    self->packetBuffer = (__typeof__(self->packetBuffer))mem;
    AddIntcHandler(INTC_GS, VSyncHandler, -1);
    EnableIntc(INTC_GS);
    GS_CSR = 8;
    GS_IMR = 0xfffff7ffULL;
    return self;
}

/* 0x0015e0a0 (64 B) vtable slot 1: the modes go */
void PSXVideoCard_Shutdown(PSXVideoCard *self)
{
    VideoCard_virtual_1(&self->base);
    if (self->modes != NULL) {
        Mem_Free(self->modes, kFile, 245);
        self->modes = NULL;
    }
}

/* 0x0015e0e0 (156 B) sets mode index through slot 2; 0 for a bad index or
   a failed set */
int PSXVideoCard_SetModeIndex(PSXVideoCard *self, s32 index)
{
    if (index < 0 || !(index < self->modeCount))
        return 0;
    if (!VC_CALL(self, VC_SLOT_SET_MODE,
                 int (*)(PSXVideoCard *, s32, s32, s32, s32, s32, s32, s32))(self, self->modes[index].width,
                                                                             self->modes[index].height, self->modes[index].bpp,
                                                                             0, 0, 1, 0))
        return 0;
    self->modeIndex = index;
    return 1;
}

/* 0x0015e180 (328 B) vtable slot 2: the mode of that size and depth (0 if
   there is none), with its magnification, then the display set up */
int PSXVideoCard_SetMode(PSXVideoCard *self, s32 width, s32 height, s32 bpp)
{
    s32 index = PSXVideoCard_FindMode(self, width, height, bpp);

    if (index == -1)
        return 0;
    self->modeIndex = index;
    self->base.bpp = bpp;
    switch (index) {
    case 0:
    case 5:
        self->magh = 10;                                    /* 256 wide */
        break;
    case 1:
    case 6:
        self->magh = 8;                                     /* 320 */
        break;
    case 2:
    case 7:
        self->magh = 7;                                     /* 384 */
        break;
    case 3:
    case 8:
        self->magh = 5;                                     /* 512 */
        break;
    case 4:
    case 9:
        self->magh = 4;                                     /* 640 */
        break;
    }
    PSXVideoCard_SetupBuffers(self, width, height, 1, 0);
    PSXVideoCard_FillVram(self, 0, 0, 0x80, 0x40);
    PSXVideoCard_SetDrawBuffer(self, (s16)self->displayBuffer);
    PSXVideoCard_ClearView(self, 0.0f, NULL, 0, VC_CLEAR_ALL);
    PSXVideoCard_Flip(self, 1);
    PSXVideoCard_ClearView(self, 0.0f, NULL, 0, VC_CLEAR_ALL);
    PSXVideoCard_Flip(self, 1);
    return 1;
}

/* 0x0015e2d0 (100 B) the index of the mode of that size and depth, -1 */
s32 PSXVideoCard_FindMode(PSXVideoCard *self, s32 width, s32 height, s32 bpp)
{
    s32 i;

    for (i = 0; i < self->modeCount; i++) {
        if (bpp == self->modes[i].bpp && height == self->modes[i].height &&
            width == self->modes[i].width)
            return i;
    }
    return -1;
}

/* 0x0015e340 (48 B) vtable slot 3: flips, after the frame is drawn */
s32 PSXVideoCard_virtual_3(PSXVideoCard *self)
{
    self->base.frame = PSXVideoCard_Flip(self, 1);
    return self->base.frame;
}

/* --------------------------------------------------------------- part 2 */

#define CLAMP_TO(x, lo, hi)     ((x) <= (lo) ? (lo) : (x) >= (hi) ? (hi) : (x))

/* 0x0015e370 (916 B) shows the frame drawn: waits for the DMA (returns 1
   at once when it is busy and wait is 0), runs the pre-flip work, waits
   for the GS to FINISH and keeps the frame rates, waits for VSync as
   base.field_10 says (1: two of them since the last flip, 2: one), then
   swaps the buffers; 0 */
s32 PSXVideoCard_Flip(PSXVideoCard *self, s32 wait)
{
    if (self->base.field_c)
        return 0;
    if (wait) {
        PSXRenderTarget_WaitDma(1, 3);
    } else if (PSXRenderTarget_WaitDma(0, 3)) {
        return 1;
    }
    PSXVideoCard_RunPreFlip(self);
    if (BIT_OF(self->flags31c, 0, 1)) {
        VC_CALL(self, VC_SLOT_FADE_IN, void (*)(PSXVideoCard *, s32))(self, self->fadeInMs);
        BIT_OF(self->flags31c, 0, 1) = 0;
    }
    if ((self->flags31c & 1) && !(BIT_OF(self->flags31c, 0, 1)))
        PSXVideoCard_BlendColor(self, 0xff000000);

    GS_CSR |= 2;                                            /* FINISH event cleared */
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FINISH, 1);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    while (!(GS_CSR & 2))
        ;

    self->lastFlipMs = self->flipMs;
    self->flipMs = Timer_Ms();
    self->flipFps = 1000.0f / (self->flipMs - self->lastFlipMs);
    self->fpsTime += self->flipMs - self->lastFlipMs;
    if (self->fpsTime > 1000.0f) {
        self->fps = 1000.0f * (float)(u32)(self->frameCount - self->fpsFrame) / self->fpsTime;
        self->fpsFrame = self->frameCount;
        self->fpsTime = 0;
    }
    if (self->base.field_10 == 1) {
        if (g_vsyncCount < 2)
            PSXVideoCard_WaitVSync(2);
    } else if (self->base.field_10 == 2 && g_vsyncCount == 0) {
        PSXVideoCard_WaitVSync(1);
    }
    self->flipMs = Timer_Ms();
    self->frameFps = 1000.0f / (self->flipMs - self->lastFlipMs);

    g_vsyncCount = 0;
    self->displayBuffer = self->frameCount & 1;
    PSXVideoCard_SetDisplayBuffer(self, (s16)self->displayBuffer);
    PSXVideoCard_SetDrawBuffer(self, (s16)self->displayBuffer);
    self->frameCount++;
    FlushCache(0);
    PSXRenderTarget_WaitDma(1, 3);
    return 0;
}

/* 0x0015e710 (8 B) vtable slot 8: nothing */
void PSXVideoCard_virtual_8(PSXVideoCard *self)
{
}

/* 0x0015e720 (440 B) the buffers for that size: the display reset, both
   frame buffers from page 0 on and the Z buffer after them (at 32 or 16
   bits as base.bpp), XYOFFSET putting the centre of the picture at 2048;
   1 */
int PSXVideoCard_SetupBuffers(PSXVideoCard *self, s32 width, s32 height, s32 interlace,
                              s32 ffmode)
{
    self->base.width = width;
    self->base.height = height;
    self->viewRect[1] = 0;
    self->viewRect[0] = 0;
    self->viewRect[3] = height;
    self->viewRect[2] = width;
    if (interlace)
        self->interlace = 1;
    else
        self->interlace = 0;
    if (ffmode)
        self->ffmode = 1;
    else
        self->ffmode = 0;
    PSXVideoCard_ResetGraph(self);
    *(s16 *)sceGsGetGParam() = self->interlace;            /* sceGsInterMode */
    self->xyOffsetX = (0x800 - self->base.width / 2) * 16;
    self->xyOffsetY = (0x800 - self->base.height / 2) * 16;
    if (self->base.bpp == 32) {
        self->psm = 0;                                      /* PSMCT32 */
        self->zpsm = 0x31;                                  /* PSMZ24 */
        self->zmask = 0xffffff;
        self->fbp1 = self->base.width * self->base.height / 2048;
        self->zbp = self->fbp1 + self->base.width * self->base.height / 2048;
    } else {
        self->psm = 10;                                     /* PSMCT16S */
        self->zpsm = 0x31;
        self->zmask = 0xffff;
        self->fbp1 = self->base.width * self->base.height / 2048 / 2;
        self->zbp = self->fbp1 + self->base.width * self->base.height / 2048 / 2;
    }
    return 1;
}

static inline s32 MaxS32(s32 a, s32 b)
{
    return (a > b) ? a : b;
}

static inline s32 MinS32(s32 a, s32 b)
{
    return (a < b) ? a : b;
}

#define ClampS32(x, lo, hi) MinS32(MaxS32(x, lo), hi)

/* 0x0015e8e0 (856 B) the display registers for the buffer shown (buffer
   is not read): PMODE (flags315 bit 0), SMODE2, then DISPFB and DISPLAY of
   both read circuits, circuit 1 left alone in flags315 bit 2 mode; with
   base.field_4 circuit 1 is a pixel off. The display offset is clamped
   first; 1 */
int PSXVideoCard_SetDisplayBuffer(PSXVideoCard *self, s16 buffer)
{
    s32 fbp = PSXVideoCard_GetDisplayFbp(self);
    s32 dx = 0;
    s32 dy = 0;
    s32 height = self->base.height;
    s32 alpha;

    if (BIT_OF(self->flags315, 0, 2)) {
        alpha = self->pmodeAlpha;
    } else {
        alpha = 0x80;
        if (self->base.field_4)
            dy = dx = 1;
    }
    if (self->ntsc) {
        self->displayX = self->tvOffsetX = ClampS32(self->tvOffsetX, -50, 50);
        self->displayY = self->tvOffsetY = ClampS32(self->tvOffsetY, -50, 50);
    } else {
        self->displayX = self->dtvOffsetX = ClampS32(self->dtvOffsetX, -200, 200);
        self->displayY = self->dtvOffsetY = ClampS32(self->tvOffsetY, -50, 50);
    }
    if (BIT_OF(self->flags315, 0, 0))
        GS_PMODE = (u64)(s64)alpha << 8 | 0x63;
    GS_SMODE2 = (u64)(s64)self->interlace | (u64)(s64)(self->ntsc ? self->ffmode : 1) << 1;
    if (!BIT_OF(self->flags315, 0, 2))
        GS_DISPFB1 = (u64)(s64)fbp | (u64)(s64)(self->base.width >> 6) << 9 | (u64)(s64)self->psm << 15;
    GS_DISPFB2 = (u64)(s64)fbp | (u64)(s64)(self->base.width >> 6) << 9 | (u64)(s64)self->psm << 15;
    if (!BIT_OF(self->flags315, 0, 2))
        GS_DISPLAY1 = (u64)(s64)(self->magh * (self->displayX + dx) + 0x27c) |
                      (u64)(s64)(self->displayY + dy + 50) << 12 |
                      (u64)(s64)(self->magh - 1) << 23 |
                      (u64)(s64)((self->base.width - dx - 1) * self->magh) << 32 |
                      (u64)(s64)(height - dy - 1) << 44;
    GS_DISPLAY2 = (u64)(s64)(self->displayX * self->magh + 0x27c) |
                  (u64)(s64)(self->displayY + 50) << 12 |
                  (u64)(s64)(self->magh - 1) << 23 |
                  (u64)(s64)((self->base.width - 1) * self->magh) << 32 |
                  (u64)(s64)(height - 1) << 44;
    GS_BGCOLOR = 0;
    __asm__ __volatile__("sync.l");
    return 1;
}

/* 0x0015ec40 (536 B) the drawing environment of both contexts for the
   buffer drawn (buffer is not read): FRAME, ZBUF (context 1, Z writes
   masked by flags315 bit 1), XYOFFSET, SCISSOR, dithering at 16 bits,
   colour clamping, alpha >= 0 and depth greater; 1 */
int PSXVideoCard_SetDrawBuffer(PSXVideoCard *self, s16 buffer)
{
    s32 fbp = PSXVideoCard_GetDrawFbp(self);
    s32 offsetY = self->xyOffsetY;

    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)(s64)fbp | (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)self->psm << 24);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1, (u64)(s64)self->zbp | (u64)(s64)self->zpsm << 24 | (u64)BIT_OF(self->flags315, 0, 1) << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)self->xyOffsetX | (u64)(s64)offsetY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)(self->base.width - 1) << 16 |
                       (u64)(s64)(self->base.height - 1) << 48);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRMODECONT, 1);
    if (self->psm == 0)
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_DTHE, 0);
    else
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_DTHE, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_COLCLAMP, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_2, (u64)(s64)fbp | (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)self->psm << 24);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_2,
                       (u64)(s64)self->xyOffsetX | (u64)(s64)offsetY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_2,
                       (u64)(s64)(self->base.width - 1) << 16 |
                       (u64)(s64)(self->base.height - 1) << 48);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    return 1;
}

/* 0x0015ee60 (72 B) Clear, the scissor going back to the view of the
   active camera */
int PSXVideoCard_ClearView(PSXVideoCard *self, float z, s32 *rect, u32 rgb, s32 what)
{
    if (g_renderer != NULL)
        return PSXVideoCard_Clear(self, z, rect, g_renderer->camera, rgb, what);
    return PSXVideoCard_Clear(self, z, rect, NULL, rgb, what);
}

/* 0x0015eeb0 (1144 B) clears rect (x0, y0, x1, y1; the whole buffer when
   NULL) with a sprite: the colour (0xRRGGBB), the depth z (a fraction of
   zmask) or both, as what says (VC_CLEAR_*). The Z buffer is written as
   32 bits meanwhile. Afterwards XYOFFSET and SCISSOR follow the view of
   cam (640 x 448 without one) and the depth test is the usual one; 1 */
int PSXVideoCard_Clear(PSXVideoCard *self, float z, s32 *rect, Camera *cam, u32 rgb, s32 what)
{
    u8  r, g, b;
    s32 view[4] = { 0, 0, 640, 448 };                       /* from 0x00404cd0 */
    static u32 s_unused = 0xffffffff;                       /* 0x00489010, guarded */
    s32 viewX, viewY;
    s32 depth = (s32)(z * (float)self->zmask);
    s32 sx0, sy0, x0, y0, x1, y1, sx1, sy1;

    (void)s_unused;
    if (cam != NULL)
        Camera_GetViewportRect(cam, view);
    viewX = (0x800 - ((view[2] - view[0]) >> 1) - view[0]) * 16;
    viewY = (0x800 - ((view[3] - view[1]) >> 1) - view[1]) * 16;
    if (rect != NULL) {
        sx0 = rect[0];
        sy0 = rect[1];
        /* through sx0 / sy0, not rect[0] / rect[1] again: a shared load would live in a compiler
           temporary numbered below the locals and take other saved registers */
        x0 = (0x800 - ((rect[2] - sx0) >> 1) - sx0) * 16;
        y0 = (0x800 - ((rect[3] - sy0) >> 1) - sy0) * 16;
        /* an unsigned mask: its constant gets a register after the `and` result's and takes a0 */
        x1 = x0 + (rect[2] * 16 & 0xfffffff0);
        y1 = y0 + (rect[3] * 16 & 0xfffffff0);
        sx1 = rect[2] - 1;
        sy1 = rect[3] - 1;
    } else {
        sx0 = 0;
        sy0 = 0;
        x0 = self->xyOffsetX;
        y0 = self->xyOffsetY;
        x1 = x0 + self->base.width * 16;
        sx1 = self->base.width - 1;
        sy1 = self->base.height - 1;
        y1 = y0 + self->base.height * 16;
    }
    r = rgb >> 16;
    g = rgb >> 8;
    b = rgb;
    PacketBuffer_Reset(self->packetBuffer);

    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    if (what == VC_CLEAR_Z)
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x32001);   /* alpha fails: Z only */
    else if (what == VC_CLEAR_COLOR)
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x31001);   /* frame only */
    else
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x3000d);
    if (self->zpsm == 0x31)
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1, (u64)(s64)self->zbp | 0x30000000);
    /* signed conversions here, unsigned ones in XYZ2: the compiler does not share them */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (s64)x0 | (s64)y0 << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)sx0 | (u64)(s64)sx1 << 16 | (u64)(s64)sy0 << 32 |
                       (u64)(s64)sy1 << 48);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRMODECONT, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ,
                       (u64)r | (u64)g << 8 | (u64)b << 16 | 0x80ULL << 24 |
                       0x3f800000ULL << 32);                /* Q 1.0 */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM, GS_PRIM_SPRITE);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZ2,
                       (u64)x0 | (u64)y0 << 16 | (u64)depth << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZ2,
                       (u64)x1 | (u64)y1 << 16 | (u64)depth << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)viewX | (u64)(s64)viewY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)view[0] | (u64)(s64)(view[2] - 1) << 16 |
                       (u64)(s64)view[1] << 32 | (u64)(s64)(view[3] - 1) << 48);
    if (self->zpsm == 0x31)
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1,
                           (u64)(s64)self->zbp | (u64)(s64)self->zpsm << 24);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    return 1;
}

/* 0x0015f330 (384 B) fills the first 1024 x 1024 of VRAM (32 bits from
   page 0) with r, g, b, a; no Z writes */
void PSXVideoCard_FillVram(PSXVideoCard *self, u8 r, u8 g, u8 b, u8 a)
{
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRMODECONT, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1, 0x30000000 | 1ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1, 0x100000);      /* 1024 wide */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1, 0x6000 | 0x6000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1, 0x3ff0000 | 0x3ff0000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x30013);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM, GS_PRIM_SPRITE);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ,
                       (u64)r | (u64)g << 8 | (u64)b << 16 | (u64)a << 24 |
                       0x3f800000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2, 0x60006000);      /* 0, 0 */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2, 0xa000a000);      /* 1024, 1024 */
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
}

/* --------------------------------------------------------------- part 3 */

#define TEXMAP_LAYOUT(t)        (*(s32 *)((u8 *)(t) + 0xb4))    /* 4, 8, 1555 or 8888 */

/* the view of the camera in XYOFFSET units: its centre at 2048 (inlined
   five times) */
#define VIEW_OFFSET(lo, hi)     ((0x800 - (((hi) - (lo)) >> 1) - (lo)) * 16)

#define RENDERER_SYNC(arg)  (VIRTUAL_CALL(g_renderer, vtbl50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, (arg)))
#define RENDERER_WAIT_DMA()  (VIRTUAL_CALL(g_renderer, vtbl50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer))

/* 0x0015f4b0 (1604 B) draws src (x0, y0, x1, y1 in texels) of tex over
   dst (x0, y0, x1, y1 on the screen) as a sprite. The texels go to the VRAM
   of the Z buffer first (4 and 8 bit ones with their CLUT, at 0x37f6); a,
   b, c, d and fix are ALPHA_1, used for all but 1555 textures. The Z buffer
   is cleared afterwards when there is a camera */
void PSXVideoCard_DrawTexture(PSXVideoCard *self, s32 *dst, PSXTexMap *tex, s32 *src, u8 a,
                              u8 b, u8 c, u8 d, u8 fix)
{
    void        *data;
    TexLevel    *image;
    s32          bpp, psm, blend;
    s32          tbp, offsetX, offsetY, x0, y0, x1, y1, tbw, tw, th, h;
    s32          view[4];

    FlushCache(0);
    data = PSXTexMap_GetImage(tex)->data;
    bpp = 16;
    psm = 2;                                                /* PSMCT16 */
    blend = 0;
    switch (tex->format) {
    case 8888:
        bpp = 32;
        psm = 0;                                            /* PSMCT32 */
        blend = 1;
        break;
    case 1555:
        break;
    case 8:
        bpp = 8;
        psm = 0x13;                                         /* PSMT8 */
        blend = 1;
        break;
    case 4:
        bpp = 4;
        psm = 0x14;                                         /* PSMT4 */
        blend = 1;
        break;
    }
    tbp = self->zbp << 5;
    RENDERER_WAIT_DMA();
    image = PSXTexMap_GetImage(tex);
    if (tex->format == 8 || tex->format == 4) {
        TextureTransfer_Send(PSXTexMap_PrepareTransfer(tex, tbp, 0x37f6, image, image->data), 1);
    } else {
        TextureTransfer_LoadImage(TEXCACHE_TRANSFER, data, tbp, tex->width, tex->height, 0, 0,
                                  psm, bpp);
        TextureTransfer_Send(TEXCACHE_TRANSFER, 1);
    }
    RENDERER_WAIT_DMA();
    if (g_renderer->camera != NULL) {
        Camera_GetViewportRect(g_renderer->camera, view);
        offsetX = (s32)(2048.0f - 0.5f * (float)(view[2] - view[0]) - (float)view[0]) * 16;
        offsetY = (s32)(2048.0f - 0.5f * (float)(view[3] - view[1]) - (float)view[1]) * 16;
    } else {
        offsetX = self->xyOffsetX;
        offsetY = self->xyOffsetY;
    }
    x0 = offsetX + dst[0] * 16;
    y0 = offsetY + dst[1] * 16;
    x1 = offsetX + dst[2] * 16;
    y1 = offsetY + dst[3] * 16;
    tbw = image->tbw;
    tw = image->tw;
    if (tex->width % (s32)ldexp(1.0, tw) != 0)              /* TW, TH rounded up */
        tw++;
    for (th = 0, h = tex->height >> 1; h != 0; th++)
        h >>= 1;
    if (tex->height % (s32)ldexp(1.0, th) != 0)
        th++;

    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x31001);       /* no Z */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM,
                       (u64)(s64)blend << 6 | 0x116);       /* sprite, TME, FST */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ALPHA_1,
                       (u64)a | (u64)b << 2 | (u64)c << 4 | (u64)d << 6 | (u64)fix << 32);
    if (tex->format == 8 || tex->format == 4)
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEX0_1,
                           (u64)(s64)tbp | (u64)(s64)tbw << 14 | (u64)(s64)psm << 20 | (u64)(s64)tw << 26 | (u64)(s64)th << 30 | 0x2006fec4ULL << 32);            /* TCC, CBP 0x37f6, CLD 1 */
    else
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEX0_1,
                           (u64)(s64)tbp | (u64)(s64)tbw << 14 | (u64)(s64)psm << 20 |
                           (u64)(s64)tw << 26 | (u64)(s64)th << 30 | 4ULL << 32);   /* TCC */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEX1_1,
                       0x160 | (u64)(s64)-0x4b << 32);      /* bilinear, K -75/16 */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_UV,
                       (u64)(s64)((src[0] + 1) * 16) | (u64)(s64)((src[1] + 1) * 16) << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ, 0x40808080 | 0x3f800000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZ2, (u64)(s64)x0 | (u64)(s64)y0 << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_UV,
                       (u64)(s64)(src[2] * 16) | (u64)(s64)(src[3] * 16) << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ, 0x40808080 | 0x3f800000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZ2, (u64)(s64)x1 | (u64)(s64)y1 << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    if (g_renderer->camera != NULL) {
        PSXVideoCard_ClearView(self, 0.0f, NULL, 0, VC_CLEAR_Z);
        return;
    }
}

/* 0x0015fb00 (744 B) blends argb (0xAARRGGBB) over the whole frame drawn,
   ALPHA (Cs - Cd) As + Cd (Flip does it in black while the screen is faded
   out); XYOFFSET and SCISSOR then follow the view of the camera */
void PSXVideoCard_BlendColor(PSXVideoCard *self, u32 argb)
{
    s32 viewX, viewY, width, height, x0, y0, x1, y1;

    PSXVideoCard_GetDisplayFbp(self);
    PSXVideoCard_GetDrawFbp(self);
    s32 view[4] = { 0, 0, 640, 448 };                       /* from 0x00404ce0 */
    if (g_renderer != NULL) {
        if (g_renderer->camera != NULL)
            Camera_GetViewportRect(g_renderer->camera, view);
        viewX = VIEW_OFFSET(view[0], view[2]);
        viewY = VIEW_OFFSET(view[1], view[3]);
    }
    width = self->base.width;
    x0 = self->xyOffsetX;
    height = self->base.height;
    y0 = self->xyOffsetY;
    x1 = x0 + self->base.width * 16;
    y1 = y0 + self->base.height * 16;

    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x31001);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)x0 | (u64)(s64)y0 << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)(height - 1) << 48 | (u64)(s64)(width - 1) << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM, 0x46);            /* sprite, blended */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ALPHA_1, 0x44 | 0x80ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ,
                       (u64)(argb >> 16 & 0xff) | (u64)(argb >> 8 & 0xff) << 8 |
                       (u64)(argb & 0xff) << 16 | (u64)(argb >> 24 & 0xff) << 24 |
                       0x3f800000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2, (u64)x0 | (u64)y0 << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2, (u64)x1 | (u64)y1 << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)viewX | (u64)(s64)viewY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)view[0] | (u64)(s64)(view[2] - 1) << 16 |
                       (u64)(s64)view[1] << 32 | (u64)(s64)(view[3] - 1) << 48);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
}

/* 0x0015fdf0 (16 B) vtable slot 4: slot 6 (FadeOut) */
void PSXVideoCard_virtual_4(PSXVideoCard *self, s32 ms)
{
    VC_CALL(self, VC_SLOT_FADE_OUT, void (*)(PSXVideoCard *, s32))(self, ms);
}

/* 0x0015fe00 (32 B) vtable slot 5: the next flip fades in over ms */
void PSXVideoCard_RequestFadeIn(PSXVideoCard *self, s32 ms)
{
    BIT_OF(self->flags31c, 0, 1) = 1;
    self->fadeInMs = ms;
}

static inline void PSXVideoCard_FadeOut_In(PSXVideoCard *self, s32 ms)
{
    s32   viewY, offsetY, offsetX, viewX;
    s32   displayFbp, drawFbp;
    RENDERER_SYNC(1);
    RENDERER_WAIT_DMA();
    displayFbp = PSXVideoCard_GetDisplayFbp(self);
    drawFbp = PSXVideoCard_GetDrawFbp(self);
    s32   view[4] = { 0, 0, 640, 448 };                     /* from 0x00404cf0 */
    s32   scissor[4], xy[4];
    s32   alpha;
    float step, level, start, now, elapsed, clamped;

    alpha = 0;
    if (g_renderer != NULL) {
        if (g_renderer->camera != NULL)
            Camera_GetViewportRect(g_renderer->camera, view);
        viewX = VIEW_OFFSET(view[0], view[2]);
        viewY = VIEW_OFFSET(view[1], view[3]);
    }
    offsetX = self->xyOffsetX;
    offsetY = self->xyOffsetY;
    xy[0] = offsetX;
    xy[1] = self->xyOffsetY;
    xy[2] = self->xyOffsetX + self->base.width * 16;
    xy[3] = self->xyOffsetY + self->base.height * 16;
    scissor[0] = 0;
    scissor[2] = self->base.width - 1;
    scissor[1] = 0;
    scissor[3] = self->base.height - 1;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)offsetX | (u64)(s64)offsetY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)scissor[0] | (u64)(s64)scissor[2] << 16 |
                       (u64)(s64)scissor[1] << 32 | (u64)(s64)scissor[3] << 48);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    PSXVideoCard_SaveDisplay(self, 0);

    step = (float)ms / 128.0f;
    level = 0;
    start = Timer_Ms();
    while (alpha < 0x80) {
        do {
            g_vsyncCount = 0;
            PSXVideoCard_WaitVSync(1);
            now = Timer_Ms();
            elapsed = now - start;
        } while (elapsed < step);
        start = now;
        level += elapsed / (float)ms;
        clamped = FMIN(level, 1.0f);            /* not used */
        FTOI_STORE(alpha, 0.5f + 128.0f * level);
        PSXVideoCard_RestoreDisplay(self);
        GS_CSR |= 2;
        PacketBuffer_Reset(self->packetBuffer);
        PacketBuffer_OpenCnt(self->packetBuffer);
        PacketBuffer_OpenAD(self->packetBuffer, 1);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                           (u64)(s64)displayFbp | (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)self->psm << 24);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x31001);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ALPHA_1, 0x44 | 0x80ULL << 32);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM, 0x46);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ,
                           (u64)(s64)alpha << 24 | 0x3f800000ULL << 32);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2,
                           (u64)(s64)xy[0] | (u64)(s64)xy[1] << 16);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2,
                           (u64)(s64)xy[2] | (u64)(s64)xy[3] << 16);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FINISH, 1);
        PacketBuffer_Close(self->packetBuffer);
        PacketBuffer_Send(self->packetBuffer, 1, 1);
        while (!(GS_CSR & 2))
            ;
    }
    (void)clamped;

    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)viewX | (u64)(s64)viewY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)view[0] | (u64)(s64)(view[2] - 1) << 16 |
                       (u64)(s64)view[1] << 32 | (u64)(s64)(view[3] - 1) << 48);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)(s64)drawFbp | (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)self->psm << 24);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    BIT_OF(self->flags31c, 0, 0) = 1;
}

/* 0x0015fe20 (1552 B) vtable slot 6: fades the picture shown to black over
   ms. It is saved to the VRAM of the Z buffer (SaveDisplay), then each
   step (a VSync, at least ms / 128) copied back with black blended over it
   at a rising alpha. The screen stays black afterwards (flags31c bit 0:
   Flip blacks every frame) until FadeIn */
void PSXVideoCard_FadeOut(PSXVideoCard *self, s32 ms)
{
    PSXVideoCard_FadeOut_In(self, ms);
}

static inline void PSXVideoCard_FadeIn_Run(PSXVideoCard *self, s32 ms, s32 displayFbp, s32 drawFbp)
{
    s32   view[4] = { 0, 0, 640, 448 };                     /* from 0x00404d00 */
    s32   scissor[4], xy[4];
    s32   viewY, viewX, offsetY, offsetX;
    s32   alpha;
    float step, level, start, now, elapsed, clamped;

    alpha = 0x80;
    if (g_renderer != NULL) {
        if (g_renderer->camera != NULL)
            Camera_GetViewportRect(g_renderer->camera, view);
        viewX = VIEW_OFFSET(view[0], view[2]);
        viewY = VIEW_OFFSET(view[1], view[3]);
    }
    offsetX = self->xyOffsetX;
    offsetY = self->xyOffsetY;
    xy[0] = offsetX;
    xy[1] = self->xyOffsetY;
    xy[2] = self->xyOffsetX + self->base.width * 16;
    xy[3] = self->xyOffsetY + self->base.height * 16;
    scissor[0] = 0;
    scissor[2] = self->base.width - 1;
    scissor[1] = 0;
    scissor[3] = self->base.height - 1;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)(s64)displayFbp | (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)self->psm << 24);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x31001);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)offsetX | (u64)(s64)offsetY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)scissor[0] | (u64)(s64)scissor[2] << 16 |
                       (u64)(s64)scissor[1] << 32 | (u64)(s64)scissor[3] << 48);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);

    step = (float)ms / 128.0f;
    level = 1.0f;
    start = Timer_Ms();
    while (alpha > 0) {
        do {
            g_vsyncCount = 0;
            PSXVideoCard_WaitVSync(1);
            now = Timer_Ms();
            elapsed = now - start;
        } while (elapsed < step);
        start = now;
        level -= elapsed / (float)ms;
        clamped = FMAX(level, 0.0f);            /* not used */
        FTOI_STORE(alpha, 0.5f + 128.0f * level);
        PSXVideoCard_CopyDrawToDisplay(self);
        GS_CSR |= 0x2;
        PacketBuffer_Reset(self->packetBuffer);
        PacketBuffer_OpenCnt(self->packetBuffer);
        PacketBuffer_OpenAD(self->packetBuffer, 1);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM, 0x46);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ,
                           (u64)(s64)alpha << 24 | 0x3f800000ULL << 32);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2,
                           (u64)(s64)xy[0] | (u64)(s64)xy[1] << 16);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZF2,
                           (u64)(s64)xy[2] | (u64)(s64)xy[3] << 16);
        PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FINISH, 1);
        PacketBuffer_Close(self->packetBuffer);
        PacketBuffer_Send(self->packetBuffer, 1, 1);
        while (!(GS_CSR & 2))
            ;
    }
    (void)clamped;

    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)viewX | (u64)(s64)viewY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)view[0] | (u64)(s64)(view[2] - 1) << 16 |
                       (u64)(s64)view[1] << 32 | (u64)(s64)(view[3] - 1) << 48);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)(s64)drawFbp | (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)self->psm << 24);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    BIT_OF(self->flags31c, 0, 0) = 0;
}

static inline void PSXVideoCard_FadeIn_In(PSXVideoCard *self, s32 ms)
{
    s32   displayFbp, drawFbp;

    if (ms == 0) {
        BIT_OF(self->flags31c, 0, 0) = 0;
        return;
    }
    RENDERER_SYNC(1);
    RENDERER_WAIT_DMA();
    displayFbp = PSXVideoCard_GetDisplayFbp(self);
    drawFbp = PSXVideoCard_GetDrawFbp(self);
    PSXVideoCard_FadeIn_Run(self, ms, displayFbp, drawFbp);
}

/* 0x00160430 (1548 B) vtable slot 7: fades in from black over ms (at once
   for 0): each step the frame drawn is copied to the one shown with black
   blended over it at a falling alpha. ALPHA_1 is left as FadeOut set it */
void PSXVideoCard_FadeIn(PSXVideoCard *self, s32 ms)
{
    PSXVideoCard_FadeIn_In(self, ms);
}

/* 0x00160a40 (124 B) slot 1 of each VideoPreFlipObject, before the flip */
void PSXVideoCard_RunPreFlip(PSXVideoCard *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00489018, guarded */
    VideoPreFlipObject *obj;
    s32 i;

    (void)s_unused;
    for (i = 0; i < self->base.preFlip.count; i++) {
        obj = ContainerList_VideoPreFlipObject_Get(&self->base.preFlip, i);
        VIRTUAL_CALL(obj, vptr, 0x0c, void (*)(VideoPreFlipObject *))(obj);
    }
}

/* --------------------------------------------------------------- part 4 */

/* BITBLTBUF for a copy of the whole frame between two pages of VRAM */
#define BITBLT_PAGES(self, from, to)                                        \
    ((u64)(s64)((from) << 5) | (u64)(s64)((self)->base.width >> 6) << 16 |  \
     (u64)(s64)(self)->psm << 24 | (u64)(s64)((to) << 5) << 32 |            \
     (u64)(s64)((self)->base.width >> 6) << 48 | (u64)(s64)(self)->psm << 56)

/* 0x00160ac0 (580 B) copies the frame shown to the VRAM of the Z buffer,
   whose writes are masked from then on (flags315 bit 1). With freeze the
   read circuit 1 shows that copy, opaque (flags315 bit 2, pmodeAlpha
   0xff), so the frame buffers can change unseen */
void PSXVideoCard_SaveDisplay(PSXVideoCard *self, s32 freeze)
{
    s32 displayFbp = PSXVideoCard_GetDisplayFbp(self);

    PSXVideoCard_GetDrawFbp(self);
    g_vsyncCount = 0;
    PSXVideoCard_WaitVSync(1);
    self->field_312 = 0;
    self->field_313 = 0;
    self->field_314 = 0;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_BITBLTBUF,
                       BITBLT_PAGES(self, displayFbp, self->zbp));
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXPOS, 0);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXREG,
                       (u64)(s64)self->base.width | (u64)(s64)self->base.height << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXDIR, 2);             /* local to local */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1,
                       (u64)(s64)self->zbp | (u64)(s64)self->zpsm << 24 | 1ULL << 32);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    BIT_OF(self->flags315, 0, 1) = 1;
    if (freeze) {
        g_vsyncCount = 0;
        PSXVideoCard_WaitVSync(1);
        GS_DISPFB1 = (u64)(s64)self->zbp | (u64)(s64)(self->base.width >> 6) << 9 | (u64)(s64)self->psm << 15;
        GS_DISPLAY1 = 0x3227c |                             /* DX 636, DY 50 */
                      (u64)(s64)((0x9ff + self->base.width) / self->base.width - 1) << 23 |
                      (u64)(s64)((self->base.width - 1) * self->magh) << 32 |
                      (u64)(s64)(self->base.height - 1) << 44;
        __asm__ __volatile__("sync.l");
        BIT_OF(self->flags315, 0, 2) = 1;
        self->pmodeAlpha = 0xff;
        g_vsyncCount = 0;
        PSXVideoCard_WaitVSync(1);
    }
}

/* 0x00160d10 (264 B) the copy SaveDisplay made goes back to the frame
   shown */
void PSXVideoCard_RestoreDisplay(PSXVideoCard *self)
{
    s32 displayFbp = PSXVideoCard_GetDisplayFbp(self);

    PSXVideoCard_GetDrawFbp(self);
    self->field_312 = 0;
    self->field_313 = 0;
    self->field_314 = 0;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_BITBLTBUF,
                       BITBLT_PAGES(self, self->zbp, displayFbp));
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXPOS, 0);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXREG,
                       (u64)(s64)self->base.width | (u64)(s64)self->base.height << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXDIR, 2);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
}

/* 0x00160e20 (272 B) the frame drawn is copied to the one shown */
void PSXVideoCard_CopyDrawToDisplay(PSXVideoCard *self)
{
    s32 displayFbp = PSXVideoCard_GetDisplayFbp(self);
    s32 drawFbp = PSXVideoCard_GetDrawFbp(self);

    self->field_312 = 0;
    self->field_313 = 0;
    self->field_314 = 0;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_BITBLTBUF,
                       BITBLT_PAGES(self, drawFbp, displayFbp));
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXPOS, 0);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXREG,
                       (u64)(s64)self->base.width | (u64)(s64)self->base.height << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TRXDIR, 2);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
}

/* 0x00160f30 (904 B) draws a width x height image already in VRAM (tbp,
   psm), from texel (u, v), at the top left of the frame, unblended */
void PSXVideoCard_DrawVramImage(PSXVideoCard *self, s32 tbp, s32 width, s32 height, s32 u,
                                s32 v, s32 psm)
{
    s32 tw, th, n, m, x0, y0, x1, y1;

    for (tw = 0, n = width >> 1; n != 0; tw++)              /* TW, TH rounded up */
        n >>= 1;
    if (width % (s32)ldexp(1.0, tw) != 0)
        tw++;
    for (th = 0, m = height >> 1; m != 0; th++)
        m >>= 1;
    if (height % (s32)ldexp(1.0, th) != 0)
        th++;
    VAssign_(&x0, &self->xyOffsetX);
    VAssign_(&y0, &self->xyOffsetY);
    x1 = x0 + width * 16;
    y1 = y0 + height * 16;
    /* the last texel, in the size loops' scratch variables: a variable other blocks use too is not
       substituted into its single use, so both are computed here and kept in registers */
    n = width - 1;
    m = height - 1;

    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYOFFSET_1,
                       (u64)(s64)self->xyOffsetX | (u64)(s64)self->xyOffsetY << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_SCISSOR_1,
                       (u64)(s64)(self->base.width - 1) << 16 |
                       (u64)(s64)(self->base.height - 1) << 48);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x31001);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_PRIM, 0x116);           /* sprite, TME, FST */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ALPHA_1, 0x44 | 0x80ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEX0_1,
                       (u64)(s64)tbp | (u64)(s64)(width >> 6) << 14 | (u64)(s64)psm << 20 |
                       (u64)(s64)tw << 26 | (u64)(s64)th << 30 | 4ULL << 32);   /* TCC */
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEX1_1, 0);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_UV,
                       (u64)(s64)(u * 16) | (u64)(s64)(v * 16) << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ, 0x80808080ULL | 0x3f800000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZ2, (u64)(s64)x0 | (u64)(s64)y0 << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_UV,
                       (u64)(s64)(n * 16) | (u64)(s64)(m * 16) << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_RGBAQ, 0x80808080ULL | 0x3f800000ULL << 32);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_XYZ2, (u64)(s64)x1 | (u64)(s64)y1 << 16);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_TEST_1, 0x7000d);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
}

/* 0x001612c0 (56 B) the page of the frame buffer drawn: fbp1 with a draw
   target set, else the buffer not shown */
s32 PSXVideoCard_GetDrawFbp(PSXVideoCard *self)
{
    if (self->customTarget)
        return self->fbp1;
    if (self->displayBuffer)
        return 0;
    return self->fbp1;
}

/* 0x00161300 (28 B) the page of the frame buffer shown */
s32 PSXVideoCard_GetDisplayFbp(PSXVideoCard *self)
{
    if (self->displayBuffer)
        return self->fbp1;
    return 0;
}

/* 0x00161320 (8 B) */
s32 PSXVideoCard_GetZbp(PSXVideoCard *self)
{
    return self->zbp;
}

/* 0x00161330 (8 B) */
s32 PSXVideoCard_GetZpsm(PSXVideoCard *self)
{
    return self->zpsm;
}

/* 0x00161340 (8 B) */
s32 PSXVideoCard_GetXYOffsetX(PSXVideoCard *self)
{
    return self->xyOffsetX;
}

/* 0x00161350 (8 B) */
s32 PSXVideoCard_GetXYOffsetY(PSXVideoCard *self)
{
    return self->xyOffsetY;
}

/* 0x00161360 (272 B) drawing goes on at width x height and 2 or 4 bytes a
   pixel (0 for another depth): FRAME_1 and ZBUF_1 are sent; 1 */
int PSXVideoCard_SetDrawFormat(PSXVideoCard *self, s32 width, s32 height, s32 bytesPerPixel)
{
    if (bytesPerPixel == 2) {
        self->psm = 10;                                     /* PSMCT16S */
        self->zpsm = 0x31;
    } else if (bytesPerPixel == 4) {
        self->psm = 0;                                      /* PSMCT32 */
        self->zpsm = 0x31;
    } else {
        return 0;
    }
    self->base.width = width;
    self->base.height = height;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)PSXVideoCard_GetDrawFbp(self) |
                       (u64)(s64)self->psm << 24);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1,
                       (u64)(s64)self->zbp | (u64)(s64)self->zpsm << 24 | (u64)BIT_OF(self->flags315, 0, 1) << 32);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    return 1;
}

/* 0x00161470 (252 B) drawing goes to the width x height buffer at page fbp
   (the Z buffer right after it) until ResetDrawTarget; 1 */
int PSXVideoCard_SetDrawTarget(PSXVideoCard *self, s32 fbp, s32 width, s32 height)
{
    self->customTarget = 1;
    self->zbp = fbp + width * height / 2048;
    self->fbp1 = fbp;
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)fbp | (u64)(width >> 6) << 16 | (u64)self->psm << 24);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1,
                       (u64)(s64)self->zbp | (u64)(s64)self->zpsm << 24 | (u64)BIT_OF(self->flags315, 0, 1) << 32);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    return 1;
}

/* 0x00161570 (392 B) back to the frame buffers and Z buffer of the mode
   (as SetupBuffers lays them out); 1 */
int PSXVideoCard_ResetDrawTarget(PSXVideoCard *self)
{
    self->customTarget = 0;
    if (self->psm == 0) {
        self->fbp1 = self->base.width * self->base.height / 2048;
        self->zbp = self->fbp1 + self->base.width * self->base.height / 2048;
    } else {
        self->fbp1 = self->base.width * self->base.height / 2048 / 2;
        self->zbp = self->fbp1 + self->base.width * self->base.height / 2048 / 2;
    }
    PacketBuffer_Reset(self->packetBuffer);
    PacketBuffer_OpenCnt(self->packetBuffer);
    PacketBuffer_OpenAD(self->packetBuffer, 1);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_FRAME_1,
                       (u64)(s64)(self->base.width >> 6) << 16 | (u64)(s64)PSXVideoCard_GetDrawFbp(self) |
                       (u64)(s64)self->psm << 24);
    PacketBuffer_AddAD(self->packetBuffer, SCE_GS_ZBUF_1,
                       (u64)(s64)self->zbp | (u64)(s64)self->zpsm << 24 | (u64)BIT_OF(self->flags315, 0, 1) << 32);
    PacketBuffer_Close(self->packetBuffer);
    PacketBuffer_Send(self->packetBuffer, 1, 1);
    return 1;
}

/* 0x00161700 (144 B) switches between NTSC (interlaced) and 480p output,
   with the display offset of that output; 480p halves the horizontal
   magnification */
void PSXVideoCard_SetNtsc(PSXVideoCard *self, s32 ntsc)
{
    if (!(self->ntsc == ntsc)) {
        if (self->ntsc) {
            self->ntsc = 0;
            self->interlace = 0;
            PSXVideoCard_ResetGraph(self);
            self->displayX = self->dtvOffsetX;
            self->displayY = self->dtvOffsetY;
            self->magh /= 2;
        } else {
            self->ntsc = 1;
            self->interlace = 1;
            PSXVideoCard_ResetGraph(self);
            self->displayX = self->tvOffsetX;
            self->displayY = self->tvOffsetY;
            self->magh *= 2;
        }
    }
}

/* 0x00161790 (80 B) sceGsResetGraph for the output: NTSC with the
   interlace and field mode, or 480p progressive in frame mode */
void PSXVideoCard_ResetGraph(PSXVideoCard *self)
{
    if (self->ntsc)
        sceGsResetGraph(0, self->interlace, 2, self->ffmode);          /* SCE_GS_NTSC */
    else
        sceGsResetGraph(0, 0, 0x50, 1);                     /* SCE_GS_DTV480P, FRAME */
}

/* ======================================== ContainerList<T*> (ContainerList.h) */

/* 0x001617e0 (20 B) item index */
VideoPreFlipObject *ContainerList_VideoPreFlipObject_Get(ContainerList *self, s32 index)
{
    return (VideoPreFlipObject *)self->items[index];
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *VideoCard_typeinfo[2] = { "VideoCard", 0 };           /* 0x0041fb98 */
static const void *PSXVideoCard_typeinfo_bases[] = {         /* 0x0041fba0 */
    (void *)VideoCard_typeinfo, 0, 0, 0,
};
static const void *PSXVideoCard_typeinfo[2] = { "PSXVideoCard", PSXVideoCard_typeinfo_bases };        /* 0x0041fbb0 */
void *PSXVideoCard_vtable[] = {               /* 0x00452d20 */
    (void *)PSXVideoCard_typeinfo, 0, (void *)PSXVideoCard_dtor, (void *)PSXVideoCard_Shutdown,
    (void *)PSXVideoCard_SetMode, (void *)PSXVideoCard_virtual_3, (void *)PSXVideoCard_virtual_4,
    (void *)PSXVideoCard_RequestFadeIn, (void *)PSXVideoCard_FadeOut, (void *)PSXVideoCard_FadeIn,
    (void *)PSXVideoCard_virtual_8,
};
