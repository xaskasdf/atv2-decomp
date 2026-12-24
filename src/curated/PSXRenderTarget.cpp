/* PSXRenderTarget.cpp - curated reconstruction of TU "PSXRenderTarget.cpp"
 * (0x1565f0-0x15896f, asserts at 0x41f950): PSXRenderTarget (vtable
 * 0x452c70 : RenderTarget), the renderer g_renderer (the `Renderer` of
 * curated/psx_render.h), which builds the frame into one of two DMA chains
 * while the other runs. The platform start-up code (no assert string) ends
 * before it at 0x15658f; PSXTexMap.cpp follows at 0x158970.
 *
 * Part 1 (0x1565f0-0x15750f): waiting for the DMA paths (with the hang
 * check), ctor/dtor, Init (slot 1) and the frame slots 2-6 and 10.
 * Part 2 (0x157510-0x157c7f): kicking a chain, adding tags to the chain
 * being built, the flip (slot 7), and slots 8 and 13.
 * Part 3 (0x157c80-0x15896f): moving the view (a VU1 list, or at once:
 * slot 12), the formats drawn into (slot 11), PSXRenderQueueTweak and
 * PSXViewportChangeTweak, and ContainerList<PSXRenderQueueTweak *>.
 *
 * Tags go to chain1 while curChain is 1 and to chain2 while it is 2. At
 * the flip the other chain is emptied and built from then on, and the one
 * just built is kicked to VIF1, so ResetChain and KickChain take the
 * curChain under which the chain they act on was not built.
 *
 * Checked against the disassembly; 0x1574f0, 0x157500, 0x157bc0,
 * 0x157c20 and 0x158520 are missing from the catalog.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/psx_video_card.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/texture_cache.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00488f50 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00488f60 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00488f70 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00488f80 (not used) */

/* VU1 microprograms this file sends (named as MicroProgramStringTable names
   them; the original relocates their addresses) */
extern u32 KickGSCode[];
extern u32 ScissorCoreCode[];

typedef unsigned int u128 __attribute__((mode(TI)));

/* libdma, libgraph, libdev */
extern DmaChan *sceDmaGetChan(int ch);                                          /* FUN_0034fad8 */
extern int   sceDmaReset(int mode);                                             /* FUN_0034fb00 */
extern void  sceGsResetPath(void);                                              /* FUN_0034f880 */
extern void  sceDevVif1Reset(void);                                             /* FUN_00350b30 */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern void  FlushCache(int mode);                                              /* syscall stub
                                                                                   0x0035a420 */

/* RenderTarget.cpp, PSXVideoCard.cpp, PSXRenderEpilogue.cpp, PSXTextureTransfer.c,
   DmaRenderItem.c, the frame statistics (0x1459e0) */
extern RenderTarget *RenderTarget_ctor(RenderTarget *self);                     /* 0x001640d0 */
extern RenderTarget *RenderTarget_dtor(RenderTarget *self, short flag);         /* 0x00164110 */
extern int   PSXVideoCard_ClearView(PSXVideoCard *self, float z, s32 *rect, u32 rgb,
                                    s32 what);                                  /* 0x0015ee60 */
extern void  PSXVideoCard_DrawTexture(PSXVideoCard *self, s32 *dst, PSXTexMap *tex, s32 *src,
                                      u8 a, u8 b, u8 c, u8 d, u8 fix);          /* 0x0015f4b0 */
extern void  PSXVideoCard_ResetGraph(PSXVideoCard *self);                       /* 0x00161790 */
extern void  PSXSurfaceShaderList_RenderAll(PSXSurfaceShaderList *self);       /* 0x001bac30 */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* PSXTextureTransfer_
                                                                                   internal_00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* FUN_00187330 */

/* the highest value seen within holdMs (ms timestamps) */
typedef struct PeakStat {
    u32         time;               /* +0x0 when peak was set */
    s32         peak;               /* +0x4 */
    u32         holdMs;             /* +0x8 */
    u32         pad;
    PeakStat(u32 holdMs);           /* PeakStat_ctor (config/symbol_aliases.csv) */
} PeakStat;

extern void  PeakStat_Update(PeakStat *self, s32 value);                        /* FUN_001459e0 */

extern volatile u32 g_timer0Overflows;          /* 0x00488f38 */
extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */
extern s32   g_dmaHangHoldSecs;                 /* 0x00404860: a DMA hang stays flagged for
                                                   this many seconds (30 frames each) */
PeakStat g_rtPeakB(5000);                       /* 0x00488f90: of statB (the static initializer) */
PeakStat g_rtPeakA(5000);                       /* 0x00488fa0: of statA */
extern s32   g_rtTagCount;                      /* 0x00488fb8: tags added this frame */
extern s32   g_rtKickedTags;                    /* 0x00488fc0: tags kicked this frame */

/* later in the TU */
void PSXRenderTarget_Kick(Renderer *self, s32 path, void *chain, s32 flush, s32 unused);
void PSXRenderTarget_GetDmaChannels(Renderer *self);
int  PSXRenderTarget_IsIdle(Renderer *self);
void PSXRenderTarget_ResetChain(Renderer *self, s32 chain);
int  ContainerList_Tweak_Init(ContainerList *self, s32 capacity, s32 growBy);
void ContainerList_Tweak_Clear(ContainerList *self);
ContainerList *ContainerList_Tweak_ctor(ContainerList *self);

static const char kFile[] = "PSXRenderTarget.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_dmaHangHoldSecs = 6;                          /* 0x00404860 */
s32 g_rtTagCount;                                   /* 0x00488fb8 */
s32 g_rtKickedTags;                                 /* 0x00488fc0 */
s32 g_terrainSync;                                  /* 0x00489030 */

#define D_STAT                  (*(volatile u32 *)0x1000e010)
#define D_PCR                   (*(volatile u32 *)0x1000e020)
#define D0_CHCR                 (*(volatile u32 *)0x10008000)   /* VIF0 */
#define D1_CHCR                 (*(volatile u32 *)0x10009000)   /* VIF1 */
#define D2_CHCR                 (*(volatile u32 *)0x1000a000)   /* GIF */
#define D3_CHCR                 (*(volatile u32 *)0x1000b000)   /* from IPU */
#define D4_CHCR                 (*(volatile u32 *)0x1000b400)   /* to IPU */
#define D5_CHCR                 (*(volatile u32 *)0x1000c000)   /* SIF0 */
#define D6_CHCR                 (*(volatile u32 *)0x1000c400)   /* SIF1 */
#define D7_CHCR                 (*(volatile u32 *)0x1000c800)   /* SIF2 */
#define D8_CHCR                 (*(volatile u32 *)0x1000d000)   /* from SPR */
#define D9_CHCR                 (*(volatile u32 *)0x1000d400)   /* to SPR */
#define VIF1_STAT               (*(volatile u32 *)0x10003c00)
#define GIF_MODE                (*(volatile u32 *)0x10003010)
#define GIF_STAT                (*(volatile u32 *)0x10003020)
#define T0_COUNT                (*(volatile u32 *)0x10000000)

/* the VU1 microprograms Init uploads (VIF1 chains in .data) */
#define VU1_PROGRAM_3BF540      ((void *)KickGSCode)
#define VU1_PROGRAM_3C0600      ((void *)ScissorCoreCode)

#define RT_CALL(o, slot, T)     VIRTUAL_CALL((o), vtbl50, (slot), T)
#define VC_SLOT_8               0x28    /* PSXVideoCard: nothing */

/* the time in ms (timer 0 at 576 kHz with its overflows, 57600 ticks
   each), as an unsigned count (inlined four times) */
static inline u32 Timer_Ms(void)
{
    u32 overflows, count;

    DIntr();
    overflows = g_timer0Overflows;
    count = T0_COUNT;
    EIntr();
    return (u32)((1.0f / 576.0f) * (float)(count + overflows * 57600));
}

/* --------------------------------------------------------------- part 1 */

/* 0x001565f0 (364 B) DMA channel ch (0 .. 9): 1 while it runs, 0 when
   idle. With wait it is waited for instead (CPCOND0 through D_PCR, at most
   300,000,000 polls): 0, or 2 when it timed out */
int Dma_WaitChannel(int ch, int wait, int unused)
{
    u128 left = 0;
    u32  busy = 0;

    *(s32 *)&left = 1;
    D_STAT = 1 << ch;
    D_PCR = 1 << ch;
    __asm__ __volatile__("sync.p\n\tsync.l");
    switch (ch) {
    case 0:
        busy = D0_CHCR & 0x100;
        break;
    case 1:
        busy = D1_CHCR & 0x100;
        break;
    case 2:
        busy = D2_CHCR & 0x100;
        break;
    case 3:
        busy = D3_CHCR & 0x100;
        break;
    case 4:
        busy = D4_CHCR & 0x100;
        break;
    case 5:
        busy = D5_CHCR & 0x100;
        break;
    case 6:
        busy = D6_CHCR & 0x100;
        break;
    case 7:
        busy = D7_CHCR & 0x100;
        break;
    case 8:
        busy = D8_CHCR & 0x100;
        break;
    case 9:
        busy = D9_CHCR & 0x100;
        break;
    }
    if (!busy || !wait) {
        D_PCR = 0;
        if (!busy)
            return 0;
        return 1;
    }
    __asm__ __volatile__(
        "sync.p\n\t"
        "sync.l\n\t"
        "lui $8, 0x11e1\n\t"
        "ori $8, $8, 0xa300\n"
        "1:\n\t"
        "addi $8, $8, -1\n\t"
        "blez $8, 2f\n\t"
        "nop\n\t"
        "bc0f 1b\n"
        "2:\n\t"
        "nop\n\t"
        "sq $8, 0(%0)"
        : : "r"(&left) : "$8", "memory");
    D_PCR = 0;
    if (*(s32 *)&left == 0)
        return 2;
    return 0;
}

/* 0x00156760 (1304 B) the DMA paths in paths (1: VIF1, 2: GIF): which of
   them still run (their bits), or with wait none, each waited for; one
   still busy a second later (VIF1_STAT or GIF_STAT with data) is a hang:
   DMA, VIF1 and GS path are reset and the hang bits kept in dmaHang for
   g_dmaHangHoldSecs seconds of frames */
s32 PSXRenderTarget_WaitDma(s32 wait, s32 paths)
{
    static u32 s_hangFrame = 0;                             /* 0x00488fb0, guarded */
    s32 hang = 0;
    s32 busy = 0;
    s32 r;
    u32 start;

    if (paths & 1) {
        r = Dma_WaitChannel(1, wait, 0);
        if (r == 1) {
            busy = 1;
        } else if (r == 0 && wait && (VIF1_STAT & 0xf)) {
            start = Timer_Ms();
            while (VIF1_STAT & 0xf) {
                if (!(Timer_Ms() - start <= 1000)) {
                    r = 2;
                    break;
                }
            }
        }
        if (r == 2)
            hang = 1;
    }
    if (paths & 2) {
        r = Dma_WaitChannel(2, wait, 0);
        if (r == 1) {
            if (busy == 1)
                busy = 3;
            else
                busy = 2;
        } else if (r == 0 && wait && (GIF_STAT & 0xfc0)) {
            start = Timer_Ms();
            while (GIF_STAT & 0xfc0) {
                if (!(Timer_Ms() - start <= 1000)) {
                    r = 2;
                    break;
                }
            }
        }
        if (r == 2)
            hang |= 2;
    }
    if (hang) {
        sceDmaReset(1);
        sceDevVif1Reset();
        sceGsResetPath();
        PSXVideoCard_ResetGraph(g_videoCard);
        g_renderer->dmaHang = hang;
        s_hangFrame = g_videoCard->frameCount;
    } else if (g_renderer != NULL &&
               (u32)g_videoCard->frameCount > s_hangFrame + g_dmaHangHoldSecs * 30) {
        g_renderer->dmaHang = 0;
    }
    return busy;
}

/* 0x00156c80 (292 B) PSXRenderTarget::PSXRenderTarget: chain 2 is built
   first; fog from 50 to 300; GIF_MODE IMT */
Renderer *PSXRenderTarget_ctor(Renderer *volatile self)
{
    RenderTarget_ctor((RenderTarget *)self);
    self->vtbl50 = PSXRenderTarget_vtable;
    ContainerList_Tweak_ctor(&self->tweaks);
    DmaRenderItem_ctor(&self->items);
    self->dmaVif0 = NULL;
    self->dmaVif1 = NULL;
    self->dmaGif = NULL;
    self->curChain = 2;
    self->lastChain = 1;
    self->chain2.head = NULL;
    self->chain2.tail = NULL;
    self->chain2.count = 0;
    self->chain1.head = NULL;
    self->chain1.tail = NULL;
    self->chain1.count = 0;
    self->field_8c = 0;
    self->lastProgram = NULL;
    self->packets = NULL;
    BIT_OF(self->flags, 0, 0) = 1;
    self->statB = 0;
    self->statA = 0;
    self->fogStart = 50.0f;
    self->vuConstZ = 300.0f;
    self->vuConstW = 0.0f;
    self->dmaHang = 0;
    GIF_MODE = 4;
    return self;
}

/* 0x00156db0 (208 B) PSXRenderTarget::~PSXRenderTarget (vtable slot 0) */
Renderer *PSXRenderTarget_dtor(Renderer *self, short flag)
{
    if (self != NULL) {
        self->vtbl50 = PSXRenderTarget_vtable;
        g_renderer = NULL;
        if (self->packets != NULL)
            PacketBuffer_dtor(self->packets, 1);
        if (self->chain2.head != NULL)
            Mem_Free(self->chain2.head, kFile, 536);
        if (self->chain1.head != NULL)
            Mem_Free(self->chain1.head, kFile, 539);
        DmaRenderItem_dtor(&self->items, -1);
        if (&self->tweaks != NULL)                          /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->tweaks.items);
        RenderTarget_dtor((RenderTarget *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00156e80 (592 B) vtable slot 1: becomes g_renderer: 640 x 448, two
   frame buffers, two 128 KB chains (chain1's tail starts at chain2's head,
   as written), the VU1 kick list (FLUSH, BASE 0, OFFSET 0, a GIF tag of
   one NOP, MSCAL 0, FLUSHE), the tweak list, a packet buffer, and the two
   VU1 microprograms sent */
Renderer *PSXRenderTarget_Init(Renderer *self)
{
    GifTag tag;
    void *mem;

    g_renderer = self;
    self->format = 555;
    self->bufferCount = 2;
    self->chain2.head = (DmaTag *)Mem_AllocAligned(0x40, 0x20000, kFile, 558);
    self->chain2.tail = self->chain2.head;
    self->chain1.head = (DmaTag *)Mem_AllocAligned(0x40, 0x20000, kFile, 560);
    self->chain1.tail = self->chain2.head;
    DmaRenderItem_Init(&self->items, 1, 0x80);
    DmaRenderItem_AddWord(&self->items, 0x11000000);       /* FLUSH */
    DmaRenderItem_AddWord(&self->items, 0x03000000);       /* BASE 0 */
    DmaRenderItem_AddWord(&self->items, 0x02000000);       /* OFFSET 0 */
    DmaRenderItem_BeginBlock(&self->items, 800, 0xc);
    memset(&tag, 0, 16);                                    /* the kick GIF tag */
    tag.NLOOP = 1;
    tag.EOP = 1;
    tag.PRE = 1;
    tag.FLG = 0;                                            /* PACKED */
    tag.NREG = 1;
    tag.REGS0 = 0xf;                                        /* NOP */
    DmaRenderItem_AddQword(&self->items, &tag);
    DmaRenderItem_EndBlock(&self->items);
    DmaRenderItem_AddWord(&self->items, 0x14000000);       /* MSCAL 0 */
    DmaRenderItem_AddWord(&self->items, 0x10000000);       /* FLUSHE */
    DmaRenderItem_Close(&self->items);
    ContainerList_Tweak_Init(&self->tweaks, 0x10, 0x10);
    self->screenWidth = 640;
    self->screenHeight = 448;
    mem = Mem_New(0x20, kFile, 593);
    if (mem != NULL)
        mem = PacketBuffer_ctor(mem, 0xc, 1);
    self->packets = mem;
    self->field_24 = 1.0f;
    PSXRenderTarget_GetDmaChannels(self);
    PSXRenderTarget_Kick(self, 2, VU1_PROGRAM_3BF540, 0, 0);
    PSXRenderTarget_WaitDma(1, 1);
    PSXRenderTarget_Kick(self, 2, VU1_PROGRAM_3C0600, 0, 0);
    PSXRenderTarget_WaitDma(1, 1);
    return self;
}

/* 0x001570d0 (152 B) the VIF0, VIF1 and GIF channels, each with CHCR.TTE
   (the tags are sent too) */
void PSXRenderTarget_GetDmaChannels(Renderer *self)
{
    self->dmaVif0 = sceDmaGetChan(0);
    BIT_OF(*(u8 *)self->dmaVif0, 0, 6) = 1;
    self->dmaVif1 = sceDmaGetChan(1);
    BIT_OF(*(u8 *)self->dmaVif1, 0, 6) = 1;
    self->dmaGif = sceDmaGetChan(2);
    BIT_OF(*(u8 *)self->dmaGif, 0, 6) = 1;
}

/* 0x00157170 (124 B) vtable slot 10: clears rect (the whole view without
   one) to the fog colour; what defaults to the colour, with the Z buffer
   when field_2c is set; 1 */
int PSXRenderTarget_Clear(Renderer *self, s32 *rect, s32 what)
{
    self->field_30[0] = 0;
    self->field_30[1] = 0;
    self->field_30[2] = 0;
    self->field_30[3] = 0;
    if (what == 0)
        what = (self->field_2c ? 1 : 0) | 2;
    if (rect != NULL)
        PSXVideoCard_ClearView(g_videoCard, 0.0f, rect, self->fogColor, what);
    else
        PSXVideoCard_ClearView(g_videoCard, 0.0f, NULL, self->fogColor, what);
    return 1;
}

/* 0x001571f0 (100 B) vtable slot 2: a frame starts: both chains empty,
   the tweaks gone, no microprogram sent, the statistics zeroed; 1 */
int PSXRenderTarget_Begin(Renderer *self)
{
    BIT_OF(self->flags, 0, 0) = 1;
    PSXRenderTarget_ResetChain(self, 1);
    PSXRenderTarget_ResetChain(self, 2);
    ContainerList_Tweak_Clear(&self->tweaks);
    self->lastProgram = NULL;
    self->statB = 0;
    self->statA = 0;
    return 1;
}

/* 0x00157260 (320 B) vtable slot 3: the frame ends: the surface shaders
   drawn, the chain flipped (after the DMA, with g_terrainSync), the video
   card's slot 8, the statistics' peaks kept, and a flip again when the
   paths are idle; 1 */
int PSXRenderTarget_End(Renderer *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00488fc8, guarded */

    (void)s_unused;
    if (g_surfaceShaderList != NULL)
        PSXSurfaceShaderList_RenderAll(g_surfaceShaderList);
    if (g_terrainSync != 0)
        {
        static u32 s_unused2 = 0xffffffff;                  /* 0x00488fd0, guarded */

        (void)s_unused2;
        RT_CALL(g_renderer, RT_SLOT_SYNC, int (*)(Renderer *, s32))(g_renderer, 1);
        RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    else
        {
        RT_CALL(g_renderer, RT_SLOT_SYNC, int (*)(Renderer *, s32))(g_renderer, 0);
    }
    VIRTUAL_CALL(g_videoCard, base.vptr, VC_SLOT_8, void (*)(PSXVideoCard *))(g_videoCard);
    g_rtTagCount = 0;
    g_rtKickedTags = 0;
    PeakStat_Update(&g_rtPeakB, self->statB);
    PeakStat_Update(&g_rtPeakA, self->statA);
    if (PSXRenderTarget_IsIdle(self) == 1)
        RT_CALL(self, RT_SLOT_SYNC, int (*)(Renderer *, s32))(self, 1);
    return 1;
}

int PSXRenderTarget_DrawTextureEx(Renderer *self, s32 *dst, PSXTexMap *tex, s32 *src,
                                  s32 unused, u8 a, u8 b, u8 c, u8 d, u8 fix);

/* 0x001573a0 (48 B) vtable slot 4: tex drawn over the screen, blended by
   its alpha ((Cs - Cd) * As + Cd) */
int PSXRenderTarget_DrawTexture(Renderer *self, s32 *dst, PSXTexMap *tex, s32 *src, s32 unused)
{
    return PSXRenderTarget_DrawTextureEx(self, dst, tex, src, unused, 0, 1, 0, 1, 0x80);
}

/* 0x001573d0 (288 B) src of tex (all of it without one) drawn over dst
   (the whole 640 x 448 screen without one) with ALPHA a, b, c, d, fix; 1 */
int PSXRenderTarget_DrawTextureEx(Renderer *self, s32 *dst, PSXTexMap *tex, s32 *src,
                                  s32 unused, u8 a, u8 b, u8 c, u8 d, u8 fix)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00488fd8, guarded */
    s32        srcRect[4], dstRect[4];

    (void)s_unused;
    if (src != NULL) {
        srcRect[0] = src[0];
        srcRect[2] = src[2];
        srcRect[1] = src[1];
        srcRect[3] = src[3];
    } else {
        s32 w = tex->width;
        s32 h = tex->height;

        srcRect[0] = 0;
        srcRect[1] = 0;
        srcRect[2] = w;
        srcRect[3] = h;
    }
    if (dst != NULL) {
        dstRect[0] = (s32)(float)dst[0];
        dstRect[2] = (s32)(float)dst[2];
        dstRect[1] = (s32)(float)dst[1];
        dstRect[3] = (s32)(float)dst[3];
    } else {
        dstRect[0] = 0;
        dstRect[2] = 640;
        dstRect[1] = 0;
        dstRect[3] = 448;
    }
    PSXVideoCard_DrawTexture(g_videoCard, dstRect, tex, srcRect, a, b, c, d, fix);
    return 1;
}

/* 0x001574f0 (8 B, missing from the catalog) vtable slot 5 */
int PSXRenderTarget_virtual_5(Renderer *self)
{
    return 0;
}

/* 0x00157500 (8 B, missing from the catalog) vtable slot 6 */
int PSXRenderTarget_virtual_6(Renderer *self)
{
    return 0;
}

/* --------------------------------------------------------------- part 2 */

#define D0_TADR                 (*(volatile u32 *)0x10008030)
#define D0_QWC                  (*(volatile u32 *)0x10008020)
#define D1_TADR                 (*(volatile u32 *)0x10009030)
#define D1_QWC                  (*(volatile u32 *)0x10009020)
#define D2_TADR                 (*(volatile u32 *)0x1000a030)
#define D2_QWC                  (*(volatile u32 *)0x1000a020)

/* 0x00157510 (248 B) starts the DMA chain at chain on a path (0 GIF,
   1 VIF0, 2 VIF1) once the path is free, after a FlushCache with flush */
void PSXRenderTarget_Kick(Renderer *self, s32 path, void *chain, s32 flush, s32 unused)
{
    if (flush)
        FlushCache(0);
    switch (path) {
    case 0:
        PSXRenderTarget_WaitDma(1, 2);
        D2_TADR = (u32)chain;
        D2_QWC = 0;
        D2_CHCR = 0x105;                                    /* chain, STR */
        break;
    case 1:
        while (D0_CHCR & 0x100)
            ;
        D0_TADR = (u32)chain & 0x0fffffff;
        D0_QWC = 0;
        D0_CHCR = 0x1c5;
        break;
    case 2:
        PSXRenderTarget_WaitDma(1, 1);
        D1_TADR = (u32)chain & 0x0fffffff;
        D1_QWC = 0;
        D1_CHCR = 0x1c5;                                    /* chain, TTE, TIE, STR */
        break;
    }
}

/* a quadword copied as the original does it: lq/sq through $t0, in asm */
#ifdef __MWERKS__
#define QWORD_COPY(d, s) \
    __asm__ __volatile__("lq $8, 0(%0)\n" "sq $8, 0(%1)\n" : : "r"(s), "r"(d) : "$8", "memory")
#else
#define QWORD_COPY(d, s)        (*(Qword *)(d) = *(const Qword *)(s))
#endif

/* 0x00157610 (212 B) tag (a qword) added to the chain being built; its
   slot, NULL when the chain is full (0x2000 tags) */
DmaTag *Dma_AddTag(Renderer *r, const void *tag)
{
    if (r->curChain == 1) {
        if (!(r->chain1.count + 1 < 0x2000))
            return NULL;
        QWORD_COPY(r->chain1.tail, tag);
        r->chain1.tail++;
        r->chain1.count++;
        g_rtTagCount++;
        return r->chain1.tail - 1;
    } else {
        if (!(r->chain2.count + 1 < 0x2000))
            return NULL;
        QWORD_COPY(r->chain2.tail, tag);
        r->chain2.tail++;
        r->chain2.count++;
        g_rtTagCount++;
        return r->chain2.tail - 1;
    }
}

/* 0x001576f0 (16 B) a slot of the chain overwritten with tag */
void Dma_SetTag(Renderer *r, DmaTag *slot, const void *tag)
{
    memcpy(slot, tag, 16);
}

/* 0x00157700 (180 B) packet's first qword (its tag) added and qwc slots
   taken; the first, NULL when the chain is full */
DmaTag *Dma_AddRef(Renderer *r, void *packet, int qwc)
{
    if (r->curChain == 1) {
        if (!(r->chain1.count + qwc < 0x2000))
            return NULL;
        QWORD_COPY(r->chain1.tail, packet);
        r->chain1.tail += qwc;
        r->chain1.count += qwc;
        return r->chain1.tail - qwc;
    } else {
        if (!(r->chain2.count + qwc < 0x2000))
            return NULL;
        QWORD_COPY(r->chain2.tail, packet);
        r->chain2.tail += qwc;
        r->chain2.count += qwc;
        return r->chain2.tail - qwc;
    }
}

/* 0x001577c0 (176 B) the tag of a VU1 microprogram added (lastProgram);
   its slot, NULL when the chain is full */
DmaTag *Dma_AddProgram(Renderer *r, void *program)
{
    r->lastProgram = program;
    if (r->curChain == 1) {
        if (!(r->chain1.count + 1 < 0x2000))
            return NULL;
        QWORD_COPY(r->chain1.tail, program);
        r->chain1.tail++;
        r->chain1.count++;
        return r->chain1.tail - 1;
    } else {
        if (!(r->chain2.count + 1 < 0x2000))
            return NULL;
        QWORD_COPY(r->chain2.tail, program);
        r->chain2.tail++;
        r->chain2.count++;
        return r->chain2.tail - 1;
    }
}

/* the "NopLoop" VU1 microprogram (MicroProgramStringTable), at 0x003bab00 */
extern u32 NopLoop[];

/* 0x00157870 (88 B) program sent unless it was the last one; with fewer
   than three frames in flight the one at 0x3bab00 is sent instead (so it
   is sent again each time). The slot, NULL */
DmaTag *Dma_SetMicroProgram(Renderer *r, void *program)
{
    if (r->lastProgram == program)
        return NULL;
    if (!(GAMECFG_S32(CFG_FRAMES_IN_FLIGHT) < 3))
        return Dma_AddProgram(r, program);
    return Dma_AddProgram(r, (void *)NopLoop);
}

/* 0x001578d0 (48 B) empties the chain built while curChain is not chain
   (chain 1: chain2) */
void PSXRenderTarget_ResetChain(Renderer *self, s32 chain)
{
    if (chain == 1) {
        self->chain2.count = 0;
        self->chain2.tail = self->chain2.head;
    } else {
        self->chain1.count = 0;
        self->chain1.tail = self->chain1.head;
    }
}

void PSXRenderTarget_KickChain(Renderer *self, s32 chain);

/* 0x00157900 (348 B) vtable slot 7 (RENDERER_SYNC): the flip. With wait
   the DMA is waited for (slot 8); when the chain being built has tags,
   frames are in flight and the paths are idle, the other chain is emptied
   and built from now on, the one just built is kicked, and the texture
   cache (two or more frames in flight) starts its uploads and takes the
   next list. 1 when the paths were idle */
int PSXRenderTarget_Flip(Renderer *self, s32 wait)
{
    if (!(self->flags & RT_ACTIVE))
        return 0;
    if (wait)
        RT_CALL(self, RT_SLOT_WAIT_DMA, s32 (*)(Renderer *))(self);
    if ((self->curChain == 1 && self->chain1.count > 0) ||
        (self->curChain == 2 && self->chain2.count > 0)) {
        if (GAMECFG_S32(CFG_FRAMES_IN_FLIGHT) > 0 && PSXRenderTarget_IsIdle(self) == 1) {
            if ((self->curChain == 1 && self->chain1.count > 0) ||
                (self->curChain == 2 && self->chain2.count > 0)) {
                PSXRenderTarget_ResetChain(self, self->curChain);
                self->lastChain = self->curChain;
                self->curChain = self->curChain == 1 ? 2 : 1;
                if (!(GAMECFG_S32(CFG_FRAMES_IN_FLIGHT) < 2)) {
                    PSXTextureMapManager_RewindUploads(g_textureCache);
                    PSXTextureMapManager_Update(g_textureCache);
                }
                PSXRenderTarget_KickChain(self, self->curChain);
                PSXTextureMapManager_ClearList(g_textureCache, self->lastChain);
            }
            return 1;
        }
    }
    return 0;
}

/* 0x00157a60 (272 B) the chain built while curChain was not chain (chain
   1: chain2), if it has tags, ends with an END tag and goes to VIF1 */
void PSXRenderTarget_KickChain(Renderer *self, s32 chain)
{
    if (!(!(self->flags & RT_ACTIVE))) {
        if (chain == 1) {
            if (self->chain2.count > 0) {
                self->field_8c = 0;
                g_rtKickedTags += self->chain2.count;
                {
                    DmaTag *t = self->chain2.tail;

                    INIT_DMA_TAG(t, 0, DMA_ID_END, NULL);
                }
                FlushCache(0);
                PSXRenderTarget_Kick(self, 2, self->chain2.head, 0, 0);
            }
        } else {
            if (self->chain1.count > 0) {
                self->field_8c = 0;
                g_rtKickedTags += self->chain1.count;
                {
                    DmaTag *t = self->chain1.tail;

                    INIT_DMA_TAG(t, 0, DMA_ID_END, NULL);
                }
                FlushCache(0);
                PSXRenderTarget_Kick(self, 2, self->chain1.head, 0, 0);
            }
        }
    }
}

/* 0x00157b70 (80 B) neither VIF1 nor GIF runs */
int PSXRenderTarget_IsIdle(Renderer *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00488fe0, guarded */

    (void)s_unused;
    if (PSXRenderTarget_WaitDma(0, 3))
        return 0;
    return 1;
}

/* 0x00157bc0 (12 B, missing from the catalog) vtable slot 8: VIF1 and GIF
   waited for */
s32 PSXRenderTarget_WaitAll(Renderer *self)
{
    return PSXRenderTarget_WaitDma(1, 3);
}

/* 0x00157bd0 (68 B) the DMA waited for (slot 8) and the chains no longer
   flipped or kicked */
void PSXRenderTarget_Stop(Renderer *self)
{
    RT_CALL(self, RT_SLOT_WAIT_DMA, s32 (*)(Renderer *))(self);
    BIT_OF(self->flags, 0, 0) = 0;          /* RT_ACTIVE */
}

/* 0x00157c20 (96 B, missing from the catalog) vtable slot 13: the fog
   range, its VU1 scale 255 / (start - end) (0 for an empty range) and
   field_24 */
void PSXRenderTarget_SetFogRange(Renderer *self, float start, float end)
{
    self->vuConstZ = end;
    self->fogStart = start;
    if (start != self->vuConstZ)
        self->vuConstW = 255.0f / (start - self->vuConstZ);
    else
        self->vuConstW = 0.0f;
    self->field_24 = 1.0f - 1.0f / end;
}

/* --------------------------------------------------------------- part 3 */

#define CLEAR_Z_TEST            0x32001             /* ATE, NEVER, AFAIL ZB_ONLY; ZTE, ALWAYS */
#define CLEAR_Z_RGBAQ           0x3f80000080404000ULL
#define DRAW_TEST               0x7000d             /* ATE, GREATER; ZTE, GREATER */
#define CAM_SLOT_VIEWPORT       0x78    /* the camera's viewport changed */

/* what a camera keeps of its viewport (+0x1f0) */
typedef struct ViewportState {
    s32         rect[4];            /* +0x00 x, y, width, height */
    float       field_10;           /* +0x10 */
    float       field_14;           /* +0x14 */
} ViewportState;

extern void  PacketBuffer_Reset(void *pb);                                      /* FUN_001873a0 */
extern void  PacketBuffer_OpenCnt(void *pb);                                    /* FUN_001873c0 */
extern void  PacketBuffer_OpenAD(void *pb, s32 eop);                            /* FUN_00187430 */
extern u64  *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);                  /* FUN_001874c0 */
extern void  PacketBuffer_Close(void *pb);                                      /* FUN_001875e0 */
extern void  PacketBuffer_Send(void *pb, s32 wait, s32 a2);                     /* FUN_00187650 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                                       const float (*lod)[2], s32 animKey, int singlePass,
                                       s32 materialOverride);                   /* 0x001bd690 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368 */

/* the camera's pixel scale per axis (inlined) */
static inline void RT_SetCamScale(Camera *cam, float sx, float sy)
{
    CAM_F32(cam, 0x338) = sx;
    CAM_F32(cam, 0x33c) = sy;
}

/* 0x00157c80 (1384 B) the VU1 list that moves the view to rect (x, y,
   width, height on the screen): the camera's viewport (kept in save
   first) and scale set, then XYOFFSET and SCISSOR of both contexts, and
   with clearZ a sprite that clears the Z buffer in rect. 1 */
int PSXRenderTarget_BuildViewport(Renderer *self, s32 *rect, DmaRenderItem *list,
                                  ViewportState *save, s32 clearZ)
{
    Camera *cam = self->camera;
    GifTag  tag;
    u64     ad[2];
    s32     viewW, viewH, offX, offY, x, y, x1, y1, xEnd, yEnd;
    u32     width, height;
    u64     xyoffset, scissor;
    s32     nreg;

    if (save != NULL) {
        save->rect[0] = CAM_S32(cam, 0x1f0);
        save->rect[1] = CAM_S32(cam, 0x1f4);
        save->rect[2] = CAM_S32(cam, 0x1f8);
        save->rect[3] = CAM_S32(cam, 0x1fc);
        save->field_10 = CAM_F32(cam, 0x200);
        save->field_14 = CAM_F32(cam, 0x204);
    }
    if (cam != NULL) {
        FTOI_STORE_S(viewW, CAM_F32(cam, 0x32c) - CAM_F32(cam, 0x328));
        FTOI_STORE_S(viewH, CAM_F32(cam, 0x334) - CAM_F32(cam, 0x330));
        offX = ((0x800 - ((u32)rect[2] >> 1)) - rect[0]) * 16;
        offY = ((0x800 - ((u32)rect[3] >> 1)) - rect[1]) * 16;
        RT_SetCamScale(cam, (float)(u32)rect[2] / (float)viewW, (float)(u32)rect[3] / (float)viewH);
        CAM_S32(cam, 0x1f0) = rect[0];
        CAM_S32(cam, 0x1f4) = rect[1];
        CAM_S32(cam, 0x1f8) = rect[2];
        CAM_S32(cam, 0x1fc) = rect[3];
        VIRTUAL_CALL_AT(8, CAM_SLOT_VIEWPORT, void (*)(Camera *))(cam);
        x = rect[0];
        nreg = 10;
        width = rect[2];
        nreg = (!clearZ) ? 4 : nreg;
        y = rect[1];
        height = rect[3];
        xEnd = offX + width * 16;
        x1 = width + x - 1;
        y1 = height + y - 1;
        yEnd = offY + height * 16;
        GIFTAG_CLEAR(&tag);                                         /* GIF tag: nreg A+D */
        tag.FLG = 0;
        tag.EOP = 1;
        tag.NREG = nreg;
        tag.NLOOP = 1;
        tag.REGS0 = 0xe;
        tag.REGS1 = 0xe;
        tag.REGS2 = 0xe;
        tag.REGS3 = 0xe;
        tag.REGS4 = 0xe;
        tag.REGS5 = 0xe;
        tag.REGS6 = 0xe;
        tag.REGS7 = 0xe;
        tag.REGS8 = 0xe;
        tag.REGS9 = 0xe;
        DmaRenderItem_AddWord(list, 0x11000000);               /* FLUSH */
        DmaRenderItem_AddWord(list, 0x03000000);               /* BASE 0 */
        DmaRenderItem_AddWord(list, 0x02000000);               /* OFFSET 0 */
        if ((list->used + 5) % 2 != 0)
            DmaRenderItem_AddWord(list, 0);                     /* NOP */
        DmaRenderItem_BeginBlock(list, 800, 0xc);
        DmaRenderItem_AddQword(list, &tag);
        ad[0] = ((u64)(s64)offX | (u64)(s64)offY << 32);
        ad[1] = SCE_GS_XYOFFSET_1;
        DmaRenderItem_AddAD(list, ad);
        scissor = (u64)(s64)x | (u64)(s64)x1 << 16 | (u64)(s64)y << 32 | (u64)(s64)y1 << 48;
        ad[0] = scissor;
        ad[1] = SCE_GS_SCISSOR_1;
        DmaRenderItem_AddAD(list, ad);
        ad[0] = ((u64)(s64)offX | (u64)(s64)offY << 32);
        ad[1] = SCE_GS_XYOFFSET_2;
        DmaRenderItem_AddAD(list, ad);
        ad[0] = scissor;
        ad[1] = SCE_GS_SCISSOR_2;
        DmaRenderItem_AddAD(list, ad);
        if (clearZ) {
            ad[0] = CLEAR_Z_TEST;
            ad[1] = SCE_GS_TEST_1;
            DmaRenderItem_AddAD(list, ad);
            ad[0] = 6;                                          /* SPRITE */
            ad[1] = SCE_GS_PRIM;
            DmaRenderItem_AddAD(list, ad);
            ad[0] = CLEAR_Z_RGBAQ;
            ad[1] = SCE_GS_RGBAQ;
            DmaRenderItem_AddAD(list, ad);
            ad[0] = (u64)(s64)offX | (u64)(s64)offY << 16;
            ad[1] = SCE_GS_XYZF2;
            DmaRenderItem_AddAD(list, ad);
            ad[0] = (u64)(s64)xEnd | (u64)(s64)yEnd << 16;
            ad[1] = SCE_GS_XYZF2;
            DmaRenderItem_AddAD(list, ad);
            ad[0] = DRAW_TEST;
            ad[1] = SCE_GS_TEST_1;
            DmaRenderItem_AddAD(list, ad);
        }
        DmaRenderItem_EndBlock(list);
        DmaRenderItem_AddWord(list, 0x14000000);               /* MSCAL 0 */
    }
    return 1;
}

/* 0x001581f0 (804 B) vtable slot 12: after the flip and the DMA, the view
   moves to rect at once (through the packet buffer) and its Z buffer is
   cleared; the camera's scale is set, its viewport is not. 1 */
int PSXRenderTarget_SetViewport(Renderer *self, s32 *rect)
{
    Camera *cam;
    s32 viewW, viewH, offX, offY, x, y, width, height, x1, y1, m, d;
    u32 sh, sw;
    u64     xyoffset, scissor;
    s64     oy, ox;

    RT_CALL(self, RT_SLOT_SYNC, int (*)(Renderer *, s32))(self, 1);
    RT_CALL(self, RT_SLOT_WAIT_DMA, s32 (*)(Renderer *))(self);
    cam = self->camera;
    if (cam != NULL) {
        FTOI_STORE(viewW, CAM_F32(cam, 0x32c) - CAM_F32(cam, 0x328));
        FTOI_STORE(viewH, CAM_F32(cam, 0x334) - CAM_F32(cam, 0x330));
        sw = rect[2];
        offX = ((0x800 - (sw >> 1)) - rect[0]) * 16;
        sh = rect[3];
        offY = ((0x800 - (sh >> 1)) - rect[1]) * 16;
        RT_SetCamScale(cam, (float)sw / (float)viewW, (float)sh / (float)viewH);
        x = rect[0];
        width = rect[2];
        y = rect[1];
        height = rect[3];
        m = -1;
        x1 = width + x + (d = m);
        y1 = height + y - 1;
        PacketBuffer_Reset(self->packets);
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 1);
        ox = offX;
        oy = offY;
        xyoffset = (u64)ox | (u64)oy << 32;
        PacketBuffer_AddAD(self->packets, SCE_GS_XYOFFSET_1, xyoffset);
        scissor = (u64)(s64)x | (u64)(s64)x1 << 16 | (u64)(s64)y << 32 | (u64)(s64)y1 << 48;
        PacketBuffer_AddAD(self->packets, SCE_GS_SCISSOR_1, scissor);
        PacketBuffer_AddAD(self->packets, SCE_GS_XYOFFSET_2, xyoffset);
        PacketBuffer_AddAD(self->packets, SCE_GS_SCISSOR_2, scissor);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, CLEAR_Z_TEST);
        PacketBuffer_AddAD(self->packets, SCE_GS_PRIM, 6);
        PacketBuffer_AddAD(self->packets, SCE_GS_RGBAQ, CLEAR_Z_RGBAQ);
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZF2, (u64)ox | (u64)oy << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_XYZF2,
                           (u64)(s64)(offX + width * 16) | (u64)(s64)(offY + height * 16) << 16);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEST_1, DRAW_TEST);
        PacketBuffer_Close(self->packets);
        PacketBuffer_Send(self->packets, 1, 1);
    }
    return 1;
}

/* 0x00158520 (88 B, missing from the catalog) vtable slot 11: the pixel
   formats drawn into: 8, 555, 1555, 888, 8888 */
int PSXRenderTarget_SupportsFormat(Renderer *self, s32 format)
{
    if (format == 8)
        return 1;
    if (format == 1555)
        return 1;
    if (format == 555)
        return 1;
    if (format == 888)
        return 1;
    return format == 8888;
}

/* PSXViewportChangeTweak (vtable 0x452c50 : PSXRenderQueueTweak): moves the
   view when its geometry is drawn */
typedef struct PSXViewportChangeTweak {
    PSXRenderQueueTweak base;       /* +0x0 */
} PSXViewportChangeTweak;

/* 0x00158580 (28 B) PSXRenderQueueTweak::PSXRenderQueueTweak */
PSXRenderQueueTweak *PSXRenderQueueTweak_ctor(PSXRenderQueueTweak *self)
{
    self->vptr = PSXRenderQueueTweak_vtable;
    self->geometry = NULL;
    self->list = NULL;
    return self;
}

/* 0x001585a0 (144 B) PSXRenderQueueTweak::~PSXRenderQueueTweak (vtable
   slot 0) */
PSXRenderQueueTweak *PSXRenderQueueTweak_dtor(PSXRenderQueueTweak *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXRenderQueueTweak_vtable;
        if (self->geometry != NULL) {
            if (self->geometry != NULL)                     /* delete geometry (virtual) */
                VIRTUAL_CALL(self->geometry, vptr, 8, void (*)(PSXSurfaceGeometry *, short))(
                    self->geometry, 1);
        }
        if (self->list != NULL)
            DmaRenderItem_dtor(self->list, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00158630 (208 B) vtable slot 1: a list and a geometry of material
   name (default shader parameters) drawing it */
void PSXRenderQueueTweak_Init(PSXRenderQueueTweak *self, const char *name)
{
    void               *mem;
    PSXSurfaceGeometry *geom;

    mem = Mem_New(0x30, kFile, 1605);
    if (mem != NULL)
        mem = DmaRenderItem_ctor((DmaRenderItem *)mem);
    self->list = (DmaRenderItem *)mem;
    mem = Mem_New(0x2c, kFile, 1607);
    if (mem != NULL)
        mem = PSXSurfaceGeometry_ctor((PSXSurfaceGeometry *)mem);
    self->geometry = (PSXSurfaceGeometry *)mem;
    VIRTUAL_CALL(self->geometry, vptr, 0xc, int (*)(PSXSurfaceGeometry *, const char *, u32))(
        self->geometry, name, (u32)g_defaultShaderParams);  /* SetMaterial */
    geom = self->geometry;
    BIT_OF(geom->flags, 0, 0) = 1;
    geom->packet = (DmaTag *)self->list;
    BIT_OF(geom->flags, 0, 0) = 0;
}

/* 0x00158700 (64 B) the LOD of the geometry's material clamped */
void PSXRenderQueueTweak_ClampLod(PSXRenderQueueTweak *self)
{
    if (self->geometry != NULL)
        SurfaceMaterial_ClampLod(
            (PSXSurfaceMaterial *)g_materialTable->entries[self->geometry->materialId].object);
}

/* 0x00158740 (28 B) the geometry queued */
void PSXRenderQueueTweak_Submit(PSXRenderQueueTweak *self)
{
    PSXSurfaceGeometry_Submit(self->geometry, NULL, NULL, 0, 0, -1);
}

/* 0x00158760 (52 B) PSXViewportChangeTweak::PSXViewportChangeTweak */
PSXViewportChangeTweak *PSXViewportChangeTweak_ctor(PSXViewportChangeTweak *self)
{
    PSXRenderQueueTweak_ctor(&self->base);
    self->base.vptr = PSXViewportChangeTweak_vtable;
    return self;
}

/* 0x001587a0 (96 B) PSXViewportChangeTweak::~PSXViewportChangeTweak
   (vtable slot 0) */
PSXViewportChangeTweak *PSXViewportChangeTweak_dtor(PSXViewportChangeTweak *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXViewportChangeTweak_vtable;
        PSXRenderQueueTweak_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00158800 (120 B) the list rebuilt to move the view to rect (see
   PSXRenderTarget_BuildViewport) */
void PSXViewportChangeTweak_Build(PSXViewportChangeTweak *self, s32 *rect, ViewportState *save,
                                  s32 clearZ)
{
    DmaRenderItem_Init(self->base.list, 1, 0x80);
    PSXRenderTarget_BuildViewport(g_renderer, rect, self->base.list, save, clearZ);
    DmaRenderItem_Close(self->base.list);
}

/* ContainerList<PSXRenderQueueTweak *> (ContainerList.h), emitted here */

static const char kListFile[] = "ContainerList.h";

/* 0x00158880 (48 B) */
ContainerList *ContainerList_Tweak_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001588b0 (124 B) allocates capacity slots */
int ContainerList_Tweak_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00158930 (56 B) empties the list (the slots zeroed) */
void ContainerList_Tweak_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *PSXRenderQueueTweak_typeinfo[2] = { "PSXRenderQueueTweak", 0 }; /* 0x0041f9a8 */
static const void *PSXViewportChangeTweak_typeinfo_bases[] = { /* 0x0041f9b0 */
    (void *)PSXRenderQueueTweak_typeinfo, 0, 0, 0,
};
static const void *PSXViewportChangeTweak_typeinfo[2] = { "PSXViewportChangeTweak", PSXViewportChangeTweak_typeinfo_bases }; /* 0x0041f9c0 */
static const void *RenderTarget_typeinfo[2] = { "RenderTarget", 0 };        /* 0x0041f9f0 */
static const void *PSXRenderTarget_typeinfo_bases[] = {      /* 0x0041f9f8 */
    (void *)RenderTarget_typeinfo, 0, 0, 0,
};
static const void *PSXRenderTarget_typeinfo[2] = { "PSXRenderTarget", PSXRenderTarget_typeinfo_bases };     /* 0x0041fa08 */
void RenderTarget_virtual_9(struct RenderTarget *);
void *PSXViewportChangeTweak_vtable[] = {     /* 0x00452c50 */
    (void *)PSXViewportChangeTweak_typeinfo, 0, (void *)PSXViewportChangeTweak_dtor,
    (void *)PSXRenderQueueTweak_Init,
};
void *PSXRenderQueueTweak_vtable[] = {        /* 0x00452c60 */
    (void *)PSXRenderQueueTweak_typeinfo, 0, (void *)PSXRenderQueueTweak_dtor,
    (void *)PSXRenderQueueTweak_Init,
};
void *PSXRenderTarget_vtable[] = {            /* 0x00452c70 */
    (void *)PSXRenderTarget_typeinfo, 0, (void *)PSXRenderTarget_dtor, (void *)PSXRenderTarget_Init,
    (void *)PSXRenderTarget_Begin, (void *)PSXRenderTarget_End, (void *)PSXRenderTarget_DrawTexture,
    (void *)PSXRenderTarget_virtual_5, (void *)PSXRenderTarget_virtual_6, (void *)PSXRenderTarget_Flip,
    (void *)PSXRenderTarget_WaitAll, (void *)RenderTarget_virtual_9, (void *)PSXRenderTarget_Clear,
    (void *)PSXRenderTarget_SupportsFormat, (void *)PSXRenderTarget_SetViewport,
    (void *)PSXRenderTarget_SetFogRange,
};
