/* PSXTextureMapManager.cpp - curated reconstruction of TU
 * "PSXTextureMapManager.cpp" (0x1748e0-0x17932f, asserts at 0x4207a0):
 * PSXTextureMapManager (vtable 0x453390 : TextureMapManager), the texture
 * cache g_textureCache (see curated/texture_cache.h). AuralScape.cpp ends
 * before it; Track.cpp follows at 0x179330.
 *
 * Part 1 (0x1748e0-0x175f7f): the TexList inlines of ManagedTextureGroup,
 * the VIF1 and DMA channel 1 interrupt handlers that serve the VRAM
 * readbacks, and the pool of 128 KB pages with their quadtree allocator.
 * Part 2 (0x175f80-0x176c2f): the pool's slots (sweeping, placing the
 * frame's requests, finding, freeing, the IPU blocks copied in), the
 * square counts, and the manager's ctor.
 * Part 3 (0x176c30-0x177aff): dtor and setup (the handlers, VIF lists,
 * readback queue), the pool's lifetime, and the GameObject slots: the
 * frame's plan of which texture gets which square size.
 * Part 4 (0x177b00-0x17932f): a frame's draws (a VRAM buffer each, the
 * pool's square for 16-bit textures, the IPU decoding them), the uploads
 * the VIF1 handler runs while the chain built before is drawn, the
 * readback queue, and the frame's counters.
 *
 * The renderer builds one DMA chain while the other runs (Renderer
 * curChain/lastChain); at the flip PSXRenderTarget calls RewindUploads,
 * Update and ClearList, so a frame's textures are uploaded, one per VIF1
 * MARK 0 interrupt, during the next frame's build.
 *
 * Checked against the disassembly; the readable module has 0x174d40 on,
 * the functions before it are missing from the catalog.
 */
#include "curated/game_object.h"
#include "curated/texture_cache.h"
#include "curated/vtables.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

/* libkernel */
extern int   AddIntcHandler(int cause, int (*handler)(int), int next);          /* FUN_00359e80 */
extern int   RemoveIntcHandler(int cause, int id);                              /* FUN_00359ea0 */
extern int   AddDmacHandler(int channel, int (*handler)(int), int next);        /* FUN_00359eb0 */
extern int   RemoveDmacHandler(int channel, int id);                            /* FUN_00359ed0 */
extern int   EnableIntc(int cause);                                             /* FUN_0035ace8 */
extern int   DisableIntc(int cause);                                            /* FUN_0035ac80 */
extern int   DisableDmac(int channel);                                          /* FUN_0035ad50 */
extern void  iFlushCache(int mode);                                             /* syscall stub
                                                                                   0x0035a450 */
extern int   iEnableDmac(int channel);                                          /* FUN_0035ae60 */
extern int   iDisableDmac(int channel);                                         /* FUN_0035ae80 */

/* PSXTextureTransfer.c: a GS-to-memory transfer of width x height at x, y
   of the buffer at sbp (BITBLTBUF/TRXPOS/TRXREG, TRXDIR 1), over VIF1 */
extern void  TextureTransfer_ReadVram(TextureTransfer *self, void *dst, s32 sbp, s32 bufWidth,
                                      s32 width, s32 height, s32 x, s32 y,
                                      u32 psm);                                 /* FUN_00186ea0 */

/* PSXTextureTransfer.c: the transfers and packet buffers */
extern TextureTransfer *TextureTransfer_ctor(TextureTransfer *self);            /* FUN_00185000 */
extern TextureTransfer *TextureTransfer_dtor(TextureTransfer *self, short flag); /* FUN_00185070 */
extern TextureTransfer *TextureTransfer_Init(TextureTransfer *self, s32 size);  /* PSXTextureTransfer_
                                                                                   internal_00185010 */
extern void *UploadPackets_ctor(void *self);                                    /* PSXTextureTransfer_
                                                                                   internal_00187120 */
extern void *UploadPackets_dtor(void *self, short flag);                        /* FUN_00187170 */
extern void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);             /* PSXTextureTransfer_
                                                                                   internal_00187270 */
extern void *PacketBuffer_dtor(void *self, short flag);                         /* FUN_00187330 */
extern void PacketBuffer_Reset(void *pb);                                       /* FUN_001873a0 */
extern void PacketBuffer_OpenCnt(void *pb);                                     /* FUN_001873c0 */
extern void PacketBuffer_OpenAD(void *pb, s32 eop);                             /* FUN_00187430 */
extern u64 *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);                   /* FUN_001874c0 */
extern void PacketBuffer_Close(void *pb);                                       /* FUN_001875e0: END tag */

/* DmaRenderItem.c: a VIF list */

/* GameObject.cpp, TextureMapManager.cpp, PSXRenderTarget.cpp */
extern int   GameObject_PrepareGeom(GameObject *self);                          /* 0x00106240 */
extern int   GameObject_RenderPre3D(GameObject *self);                          /* 0x001062e0 */
extern TextureMapManager *TextureMapManager_dtor(TextureMapManager *self, short flag); /* 0x0016b840 */
extern GameObject *TextureMapManager_Self(TextureMapManager *self);             /* 0x0016b900 */
extern int   TextureMapManager_KeyDown(TextureMapManager *self, s32 a, s32 b);  /* 0x0016ba70 */
extern void  PSXRenderTarget_Stop(Renderer *self);                             /* FUN_00157bd0 */
extern void  PSXTexMap_UpdateLevel(PSXTexMap *self, float bias);                /* 0x00159d70 */

extern s32   g_texStat4973d8;                   /* 0x004973d8 */

#define INTC_VIF1               5
#define DMAC_VIF1               1

/* MW runtime */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */

extern VramNode *g_vramNodeNext;                /* 0x00497518: the next free quadtree node */

/* PSXTexMap.cpp, TextureMapManager.cpp, DmaRenderItem.c */
extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *self);                           /* 0x00159e80 */
extern TextureMapManager *TextureMapManager_ctor(TextureMapManager *self);      /* 0x0016b7f0 */

/* PSXTexMap.cpp, PSXTextureTransfer.c, libkernel, libipu (part 4) */
extern void  PSXTexMap_Send(PSXTexMap *self, s32 wait);                         /* 0x0015c390 */
extern TextureTransfer *PSXTexMap_PrepareTransfer(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv,
                                                  void *data);                  /* 0x0015c700 */
extern void  TextureTransfer_WriteVram(TextureTransfer *self, const void *src, s32 width,
                                       s32 height, s32 x, s32 y, s32 stride);   /* FUN_00186710: 32-bit
                                                                                   texels to the draw
                                                                                   buffer at x, y */
extern void  TextureTransfer_Send(TextureTransfer *self, s32 wait);             /* FUN_00187110 */
extern void  UploadPackets_SetData(struct UploadPackets *self, const void *data, s32 size);     /* FUN_001871d0: up to
                                                                                   256 KB */
extern void  UploadPackets_SendIpu(void *self, s32 wait);                       /* FUN_00187260: DMA
                                                                                   channel 4 (to IPU) */
extern void  PacketBuffer_Send(void *pb, s32 wait, s32 a2);                     /* FUN_00187650 */
extern void  FlushCache(int mode);                                              /* syscall stub
                                                                                   0x0035a420 */
extern int   sceIpuSync(int mode, u16 timeout);                                 /* FUN_00359a40 */

/* the frame's counters; each is an s32 aligned to 8 bytes, and those
   without a writer here were counted by a debug build only */
typedef struct TexStat {
    s32         value;
    s32         pad;
} TexStat;

extern TexStat g_texSizeStat[5];                /* 0x00497420: 256 .. 16 */
extern TexStat g_texSizeStatPrev[5];            /* 0x00497448 */
extern TexStat g_texUsed[5];                    /* 0x004974b0: squares handed out, 256 .. 16 */
extern TexStat g_texFree[5];                    /* 0x004974d8: free squares */
extern s32   g_texStatA;                        /* 0x004973e0 */
extern s32   g_texStatAPrev;                    /* 0x004973e8 */
extern s32   g_texStatB;                        /* 0x00497400 */
extern s32   g_texStatBPrev;                    /* 0x00497408 */
extern s32   g_texDecodes;                      /* 0x00497470 */
extern s32   g_texDecodesPrev;                  /* 0x00497478 */
extern s32   g_texDecodeBytes;                  /* 0x00497490 */
extern s32   g_texDecodeBytesPrev;              /* 0x00497498 */
extern s32   g_texSends;                        /* 0x00497510 */

/* later in the TU */
int  PSXTextureMapManager_UploadNext(PSXTextureMapManager *self, s32 wait);
int  TexCachePool_Alloc(TexCachePool *self, TexCacheSlot **slot, s32 size);
void TexCachePool_FreeSlot(TexCachePool *self, TexCacheSlot *slot);

static const char kFile[] = "PSXTextureMapManager.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
PSXTexMap * g_texLastDrawn;                         /* 0x004943a0 */
s32 g_texDrawBuffer;                                /* 0x004943a8 */
s32 g_texNeedFlush;                                 /* 0x004943b0 */
s32 g_texDecodeIndex;                               /* 0x004973c0 */
s32 g_texRequestCount;                              /* 0x004973c8 */
s32 g_lodBiasEnabled;                               /* 0x004973d0 */
s32 g_texStat4973d8;                                /* 0x004973d8 */
s32 g_texStatA;                                     /* 0x004973e0 */
s32 g_texStatAPrev;                                 /* 0x004973e8 */
s32 g_texStatB;                                     /* 0x00497400 */
s32 g_texStatBPrev;                                 /* 0x00497408 */
TexStat g_texSizeStat[5];                           /* 0x00497420 */
TexStat g_texSizeStatPrev[5];                       /* 0x00497448 */
s32 g_texDecodes;                                   /* 0x00497470 */
s32 g_texDecodesPrev;                               /* 0x00497478 */
s32 g_texDecodeBytes;                               /* 0x00497490 */
s32 g_texDecodeBytesPrev;                           /* 0x00497498 */
TexStat g_texUsed[5];                               /* 0x004974b0 */
TexStat g_texFree[5];                               /* 0x004974d8 */
s32 g_texSends;                                     /* 0x00497510 */
VramNode * g_vramNodeNext;                          /* 0x00497518 */

/* the draw lists and the texture statistics (peaks held 5000 ms): the static initializer 0x0044d4a0
   builds them, the last statistic with the constructor's copy at 0x00145b00 */
struct PeakStat {
    u32         time;               /* +0x0 when peak was set */
    s32         peak;               /* +0x4 */
    u32         holdMs;             /* +0x8 */
    u32         pad;
    PeakStat(u32 holdMs);
};
struct PeakStatAlt : PeakStat {
    PeakStatAlt(u32 holdMs);
};
TexDrawLists g_texDrawLists;                       /* 0x0048a390 */
static PeakStat s_texStat0(5000);                  /* 0x004973f0 */
static PeakStat s_texStat1(5000);                  /* 0x00497410 */
static PeakStat s_texStat2(5000);                  /* 0x00497480 */
static PeakStat s_texStat3(5000);                  /* 0x004974a0 */
static PeakStatAlt s_texStat4(5000);               /* 0x00497500 */

#define VIF1_STAT               (*(volatile u32 *)0x10003c00)
#define VIF1_FBRST              (*(volatile u32 *)0x10003c10)
#define VIF1_MARK               (*(volatile u32 *)0x10003c30)
#define GIF_CTRL                (*(volatile u32 *)0x10003000)
#define D1_CHCR                 (*(volatile u32 *)0x10009000)
#define D1_QWC                  (*(volatile u32 *)0x10009020)
#define D1_TADR                 (*(volatile u32 *)0x10009030)
#define GS_BUSDIR               (*(volatile u64 *)0x12001040)
#define DMA_TAG_END             0x70    /* byte 3 of an END tag */

/* the FPU registers and FCR0/FCR31 kept across an interrupt handler */
#define FPU_SAVE(regs, fcr)                                               \
    __asm__ __volatile__(                                                 \
        "swc1 $f0, 0x0(%0)\n\t"                                           \
        "swc1 $f1, 0x4(%0)\n\t"                                           \
        "swc1 $f2, 0x8(%0)\n\t"                                           \
        "swc1 $f3, 0xc(%0)\n\t"                                           \
        "swc1 $f4, 0x10(%0)\n\t"                                          \
        "swc1 $f5, 0x14(%0)\n\t"                                          \
        "swc1 $f6, 0x18(%0)\n\t"                                          \
        "swc1 $f7, 0x1c(%0)\n\t"                                          \
        "swc1 $f8, 0x20(%0)\n\t"                                          \
        "swc1 $f9, 0x24(%0)\n\t"                                          \
        "swc1 $f10, 0x28(%0)\n\t"                                         \
        "swc1 $f11, 0x2c(%0)\n\t"                                         \
        "swc1 $f12, 0x30(%0)\n\t"                                         \
        "swc1 $f13, 0x34(%0)\n\t"                                         \
        "swc1 $f14, 0x38(%0)\n\t"                                         \
        "swc1 $f15, 0x3c(%0)\n\t"                                         \
        "swc1 $f16, 0x40(%0)\n\t"                                         \
        "swc1 $f17, 0x44(%0)\n\t"                                         \
        "swc1 $f18, 0x48(%0)\n\t"                                         \
        "swc1 $f19, 0x4c(%0)\n\t"                                         \
        "swc1 $f20, 0x50(%0)\n\t"                                         \
        "swc1 $f21, 0x54(%0)\n\t"                                         \
        "swc1 $f22, 0x58(%0)\n\t"                                         \
        "swc1 $f23, 0x5c(%0)\n\t"                                         \
        "swc1 $f24, 0x60(%0)\n\t"                                         \
        "swc1 $f25, 0x64(%0)\n\t"                                         \
        "swc1 $f26, 0x68(%0)\n\t"                                         \
        "swc1 $f27, 0x6c(%0)\n\t"                                         \
        "swc1 $f28, 0x70(%0)\n\t"                                         \
        "swc1 $f29, 0x74(%0)\n\t"                                         \
        "swc1 $f30, 0x78(%0)\n\t"                                         \
        "swc1 $f31, 0x7c(%0)\n\t"                                         \
        "cfc1 $8, $0\n\tcfc1 $9, $31\n\tsq $8, 0(%1)\n\tsq $9, 0x10(%1)"  \
        : : "r"(regs), "r"(fcr) : "$8", "$9", "memory")

#define FPU_RESTORE(regs, fcr)                                            \
    __asm__ __volatile__(                                                 \
        "lwc1 $f0, 0x0(%0)\n\t"                                           \
        "lwc1 $f1, 0x4(%0)\n\t"                                           \
        "lwc1 $f2, 0x8(%0)\n\t"                                           \
        "lwc1 $f3, 0xc(%0)\n\t"                                           \
        "lwc1 $f4, 0x10(%0)\n\t"                                          \
        "lwc1 $f5, 0x14(%0)\n\t"                                          \
        "lwc1 $f6, 0x18(%0)\n\t"                                          \
        "lwc1 $f7, 0x1c(%0)\n\t"                                          \
        "lwc1 $f8, 0x20(%0)\n\t"                                          \
        "lwc1 $f9, 0x24(%0)\n\t"                                          \
        "lwc1 $f10, 0x28(%0)\n\t"                                         \
        "lwc1 $f11, 0x2c(%0)\n\t"                                         \
        "lwc1 $f12, 0x30(%0)\n\t"                                         \
        "lwc1 $f13, 0x34(%0)\n\t"                                         \
        "lwc1 $f14, 0x38(%0)\n\t"                                         \
        "lwc1 $f15, 0x3c(%0)\n\t"                                         \
        "lwc1 $f16, 0x40(%0)\n\t"                                         \
        "lwc1 $f17, 0x44(%0)\n\t"                                         \
        "lwc1 $f18, 0x48(%0)\n\t"                                         \
        "lwc1 $f19, 0x4c(%0)\n\t"                                         \
        "lwc1 $f20, 0x50(%0)\n\t"                                         \
        "lwc1 $f21, 0x54(%0)\n\t"                                         \
        "lwc1 $f22, 0x58(%0)\n\t"                                         \
        "lwc1 $f23, 0x5c(%0)\n\t"                                         \
        "lwc1 $f24, 0x60(%0)\n\t"                                         \
        "lwc1 $f25, 0x64(%0)\n\t"                                         \
        "lwc1 $f26, 0x68(%0)\n\t"                                         \
        "lwc1 $f27, 0x6c(%0)\n\t"                                         \
        "lwc1 $f28, 0x70(%0)\n\t"                                         \
        "lwc1 $f29, 0x74(%0)\n\t"                                         \
        "lwc1 $f30, 0x78(%0)\n\t"                                         \
        "lwc1 $f31, 0x7c(%0)\n\t"                                         \
        "lq $8, 0(%1)\n\tlq $9, 0x10(%1)\n\tctc1 $8, $0\n\tctc1 $9, $31"  \
        : : "r"(regs), "r"(fcr)                                    \
        : "$8", "$9", "$f20", "$f21", "$f22", "$f23", "$f24", "$f25", "$f26",   \
          "$f27", "$f28", "$f29", "$f30", "$f31")

/* --------------------------------------------------------------- part 1 */

/* 0x001748e0 (20 B, missing from the catalog) TexList::TexList */
TexList *TexList_ctor(TexList *self)
{
    self->cur = NULL;
    self->tail = NULL;
    self->head = NULL;
    self->count = 0;
    return self;
}

/* 0x00174900 (112 B, missing from the catalog) TexList::~TexList: the
   TextureMaps are unlinked, not freed */
TexList *TexList_dtor(TexList *self, short flag)
{
    TextureMap *next;

    if (self != NULL) {
        for (self->cur = self->head; self->cur != NULL; self->cur = next) {
            next = TEXMAP_NEXT(self->cur);
            TEXMAP_NEXT(self->cur) = NULL;
            TEXMAP_PREV(self->cur) = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00174970 (16 B, missing from the catalog) the walk from the head */
TextureMap *TexList_First(TexList *self)
{
    self->cur = self->head;
    return self->cur;
}

/* 0x00174980 (16 B, missing from the catalog) the walk from the tail */
TextureMap *TexList_Last(TexList *self)
{
    self->cur = self->tail;
    return self->cur;
}

/* 0x00174990 (28 B, missing from the catalog) */
TextureMap *TexList_Next(TexList *self)
{
    if (self->cur != NULL)
        self->cur = TEXMAP_NEXT(self->cur);
    return self->cur;
}

/* 0x001749b0 (72 B, missing from the catalog) appends tex */
void TexList_Append(TexList *self, TextureMap *tex)
{
    if (self->head == NULL) {
        self->tail = tex;
        self->head = tex;
        TEXMAP_PREV(tex) = NULL;
        TEXMAP_NEXT(tex) = NULL;
    } else {
        TEXMAP_NEXT(self->tail) = tex;
        TEXMAP_PREV(tex) = self->tail;
        TEXMAP_NEXT(tex) = NULL;
        self->tail = tex;
    }
    self->count++;
}

/* 0x00174a00 (96 B, missing from the catalog) unlinks tex */
void TexList_Remove(TexList *self, TextureMap *tex)
{
    if (TEXMAP_PREV(tex) != NULL)
        TEXMAP_NEXT(TEXMAP_PREV(tex)) = TEXMAP_NEXT(tex);
    if (TEXMAP_NEXT(tex) != NULL)
        TEXMAP_PREV(TEXMAP_NEXT(tex)) = TEXMAP_PREV(tex);
    if (self->head == tex)
        self->head = TEXMAP_NEXT(tex);
    if (self->tail == tex)
        self->tail = TEXMAP_PREV(tex);
    self->count--;
}

/* 0x00174a60 (40 B, missing from the catalog) the texture fits in a page
   (128 KB) */
int TexCache_FitsPage(PSXTexMap *tex)
{
    return (tex->bpp * (tex->width * tex->height) >> 3) < 0x20001;
}

/* 0x00174a90 (80 B, missing from the catalog) the bit of the frame slot
   (0 .. 3) the game is in; slot is not read */
s32 TexCache_FrameBit(s32 slot)
{
    s32 r = 0;

    switch (GAMECFG_S32(CFG_FRAME_SLOT)) {
    case 0:
        r = 1;
        break;
    case 1:
        r = 2;
        break;
    case 2:
        r = 4;
        break;
    case 3:
        r = 8;
        break;
    }
    return r;
}

/* 0x00174ae0 (608 B, missing from the catalog) the VIF1 interrupt handler
   (INTC 5): with no VIF1 MARK the pool's uploads go on, with MARK 1 the
   next readback starts (the VIF1 stall cancelled first either way) */
static int TexCache_Vif1Handler(int channel)
{
    float         fregs[32];
    u64           fcr[4];
    u32           mark;

    FPU_SAVE(fregs, fcr);
    iFlushCache(0);
    mark = VIF1_MARK;
    if (mark == 0) {
        PSXTextureMapManager_UploadNext(g_textureCache, 0);
        VIF1_FBRST = 8;                                     /* STC */
    } else if (mark == 1) {
        VIF1_FBRST = 8;
        TextureTransfer_ReadVram(g_textureCache->readXfer, g_textureCache->readbacks[g_textureCache->readIndex].dst, g_textureCache->readbacks[g_textureCache->readIndex].sbp, g_textureCache->readbacks[g_textureCache->readIndex].bufWidth,
                                 g_textureCache->readbacks[g_textureCache->readIndex].width, g_textureCache->readbacks[g_textureCache->readIndex].height, g_textureCache->readbacks[g_textureCache->readIndex].x, g_textureCache->readbacks[g_textureCache->readIndex].y, g_textureCache->readbacks[g_textureCache->readIndex].psm);
        iEnableDmac(1);
    }
    FPU_RESTORE(fregs, fcr);
    __asm__ __volatile__("sync.l\n\tei");
    return -1;
}

/* 0x00174d40 (720 B, missing from the catalog) the DMA channel 1 (VIF1)
   handler: with MARK 1 a readback is over; the path is turned back to the
   GS, the readback's done callback runs and the next VIF1 chain (unless it
   is an END tag) starts */
static int TexCache_DmaHandler(int cause)
{
    float         fregs[32];
    u64           fcr[4];
    VramReadback *rb;
    DmaTag       *next;

    FPU_SAVE(fregs, fcr);
    iFlushCache(0);
    iDisableDmac(1);
    if (VIF1_MARK == 1) {
        VIF1_FBRST = 8;
        while (D1_CHCR & 0x100)
            ;
        while (VIF1_STAT & 0xf)
            ;
        VIF1_STAT = 0;
        GS_BUSDIR = 0;
        VIF1_MARK = 0;
        GIF_CTRL = 1;                                       /* reset */
        {
            VramReadback *rbs = g_textureCache->readbacks;

            rb = (VramReadback *)((s32)(g_textureCache->readIndex << 5) + (s32)rbs);
        }
        if (rb->done != NULL)
            rb->done(rb->arg, rb->dst);
        next = g_textureCache->readbacks[g_textureCache->readIndex].next;
        if (((u8 *)next)[3] != DMA_TAG_END) {
            D1_TADR = (u32)next & 0x0fffffff;
            D1_QWC = 0;
            D1_CHCR = 0x1c5;                                /* chain, TTE, TIE, STR */
        }
        g_textureCache->readIndex++;
    }
    FPU_RESTORE(fregs, fcr);
    __asm__ __volatile__("sync.l\n\tei");
    return -1;
}

void TexDrawLists_Clear(TexDrawLists *self);

/* 0x00175010 (40 B, no callers) TexDrawLists::TexDrawLists */
TexDrawLists *TexDrawLists_ctor(TexDrawLists *self)
{
    TexDrawLists_Clear(self);
    return self;
}

/* 0x00175040 (24 B) both lists empty */
void TexDrawLists_Clear(TexDrawLists *self)
{
    self->next = 0;
    self->list[0].count = 0;
    self->list[1].count = 0;
}

/* 0x00175060 (48 B, missing from the catalog) VramPage::VramPage: all of
   it free */
VramPage *VramPage_ctor(VramPage *self)
{
    self->freeCount[0] = 1;
    self->freeCount[1] = 4;
    self->freeCount[2] = 0x10;
    self->freeCount[3] = 0x40;
    self->freeCount[4] = 0x100;
    return self;
}

/* 0x00175090 (68 B) VramPage::~VramPage */
VramPage *VramPage_dtor(VramPage *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

void VramPage_InitNode(VramPage *self, s32 size, VramNode *node, u32 base, s32 quarter);

/* 0x001750e0 (92 B) the page's 128 KB buffer and its quadtree */
void VramPage_Init(VramPage *self)
{
    memset(self, 0, sizeof(VramNode));
    self->root.addr = (u32)Mem_AllocTemp(0x20000, kFile, 614);
    VramPage_InitNode(self, 0x100, &self->root, self->root.addr, 0);
}

/* 0x00175140 (60 B) the page's buffer goes */
void VramPage_Release(VramPage *self)
{
    if (self->root.addr != 0) {
        Mem_Free((void *)self->root.addr, kFile, 623);
        self->root.addr = 0;
    }
}

/* 0x00175180 (464 B) node: the free square of size in quarter of the
   square at base, its quarters (from g_vramNodeNext) down to 16 */
void VramPage_InitNode(VramPage *self, s32 size, VramNode *node, u32 base, s32 quarter)
{
    s32 off = size * size * 2;

    node->addr = base + off * quarter;
    BIT_OF(node->flags, 0, 0) = 1;
    node->size = size;
    if (size == 16) {
        VRAMNODE_SET_FULL(node, 0);
        node->child[0] = NULL;
        node->child[1] = NULL;
        node->child[2] = NULL;
        node->child[3] = NULL;
        return;
    }
    if (node->child[0] == NULL) {
        node->child[0] = g_vramNodeNext;
        g_vramNodeNext++;
        VramPage_InitNode(self, size / 2, node->child[0], node->addr, 0);
    }
    if (node->child[1] == NULL) {
        node->child[1] = g_vramNodeNext;
        g_vramNodeNext++;
        VramPage_InitNode(self, size / 2, node->child[1], node->addr, 1);
    }
    if (node->child[2] == NULL) {
        node->child[2] = g_vramNodeNext;
        g_vramNodeNext++;
        VramPage_InitNode(self, size / 2, node->child[2], node->addr, 2);
    }
    if (node->child[3] == NULL) {
        node->child[3] = g_vramNodeNext;
        g_vramNodeNext++;
        VramPage_InitNode(self, size / 2, node->child[3], node->addr, 3);
    }
}

/* 0x00175350 (1128 B) a free square of size under node (depth deep),
   the first found; its address, 0 when there is none. freeCount drops by
   the squares it covers at each depth */
u32 VramPage_Alloc(VramPage *self, VramNode *node, s32 size, u16 *freeCount, u8 depth)
{
    u32 addr;
    s32 n;

    if (VRAMNODE_FULL(node) == 0xf || node->size < size)
        return 0;
    if (node->size == size && VRAMNODE_BITS(node)->free == 0)
        return 0;
    if (node->size == size && (node->flags & VRAMNODE_FREE) == 1) {
        BIT_OF(node->flags, 0, 0) = 0;
        VRAMNODE_SET_FULL(node, 0xf);
        freeCount[depth++]--;
        for (n = 4; depth < 5; n <<= 2, depth++)
            freeCount[(u8)depth] -= (u16)n;
        return node->addr;
    }
    if (!(VRAMNODE_FULL(node) & (1 << 0))) {
        addr = VramPage_Alloc(self, node->child[0], size, freeCount, (u8)(depth + 1));
        if ((node->flags & VRAMNODE_FREE) == 1)
            freeCount[depth]--;
        BIT_OF(node->flags, 0, 0) = 0;
        if (VRAMNODE_FULL(node->child[0]) == 0xf)
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) | (1 << 0));
        if (addr != 0)
            return addr;
    }
    if (!(VRAMNODE_FULL(node) & (1 << 1))) {
        addr = VramPage_Alloc(self, node->child[1], size, freeCount, (u8)(depth + 1));
        if ((node->flags & VRAMNODE_FREE) == 1)
            freeCount[depth]--;
        BIT_OF(node->flags, 0, 0) = 0;
        if (VRAMNODE_FULL(node->child[1]) == 0xf)
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) | (1 << 1));
        if (addr != 0)
            return addr;
    }
    if (!(VRAMNODE_FULL(node) & (1 << 2))) {
        addr = VramPage_Alloc(self, node->child[2], size, freeCount, (u8)(depth + 1));
        if ((node->flags & VRAMNODE_FREE) == 1)
            freeCount[depth]--;
        BIT_OF(node->flags, 0, 0) = 0;
        if (VRAMNODE_FULL(node->child[2]) == 0xf)
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) | (1 << 2));
        if (addr != 0)
            return addr;
    }
    if (!(VRAMNODE_FULL(node) & (1 << 3))) {
        addr = VramPage_Alloc(self, node->child[3], size, freeCount, (u8)(depth + 1));
        if ((node->flags & VRAMNODE_FREE) == 1)
            freeCount[depth]--;
        BIT_OF(node->flags, 0, 0) = 0;
        if (VRAMNODE_FULL(node->child[3]) == 0xf)
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) | (1 << 3));
        if (addr != 0)
            return addr;
    }
    return 0;
}

/* a square whose quarters are all free again is free (inlined four times) */
#define VRAMNODE_MERGE(node, freeCount, depth)                              \
    do {                                                                    \
        if (!((node)->flags & VRAMNODE_FREE) &&                             \
            ((node)->child[0]->flags & VRAMNODE_FREE) &&                    \
            ((node)->child[1]->flags & VRAMNODE_FREE) &&                    \
            ((node)->child[2]->flags & VRAMNODE_FREE) &&                    \
            ((node)->child[3]->flags & VRAMNODE_FREE)) {                    \
            BIT_OF((node)->flags, 0, 0) = 1;                                \
            if (VRAMNODE_FULL(node) == 0)                                   \
                (freeCount)[depth]++;                                       \
        }                                                                   \
    } while (0)

/* 0x001757c0 (1188 B) frees the square of size at addr under node, the
   squares above it merging back */
void VramPage_FreeSquare(VramPage *self, VramNode *node, u32 addr, s32 size, u16 *freeCount,
                         u8 depth)
{
    s32 n;

    if (!(node->size < size)) {
        if (node->addr == addr && node->size == size) {
            BIT_OF(node->flags, 0, 0) = 1;
            VRAMNODE_SET_FULL(node, 0);
            freeCount[depth++]++;
            for (n = 4; depth < 5; n <<= 2, depth++)
                freeCount[(u8)depth] += (u16)n;
        } else if (addr < node->child[1]->addr) {
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) & 0xe);
            VramPage_FreeSquare(self, node->child[0], addr, size, freeCount, (u8)(depth + 1));
            VRAMNODE_MERGE(node, freeCount, depth);
        } else if (addr < node->child[2]->addr) {
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) & 0xd);
            VramPage_FreeSquare(self, node->child[1], addr, size, freeCount, (u8)(depth + 1));
            VRAMNODE_MERGE(node, freeCount, depth);
        } else if (addr < node->child[3]->addr) {
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) & 0xb);
            VramPage_FreeSquare(self, node->child[2], addr, size, freeCount, (u8)(depth + 1));
            VRAMNODE_MERGE(node, freeCount, depth);
        } else {
            VRAMNODE_SET_FULL(node, VRAMNODE_FULL(node) & 7);
            VramPage_FreeSquare(self, node->child[3], addr, size, freeCount, (u8)(depth + 1));
            VRAMNODE_MERGE(node, freeCount, depth);
        }
    }
}

/* 0x00175c70 (404 B) TexCachePool::TexCachePool: pageCount pages (12 at
   least) with their quadtrees, a scratch page, every slot free */
TexCachePool *TexCachePool_ctor(TexCachePool *self, s32 pageCount)
{
    TexCacheSlot *slot;
    s32           i;
    s32           size;

    slot = self->slots;
    do {
        slot->addr = 0;
        slot->page = NULL;
        slot->level = NULL;
        slot->loaded = 0;
        slot->used = 0;
        slot->touched = 0;
        slot->frames = 0;
        slot++;
    } while (slot < &self->slots[256]);
    self->lastSlot = 0;
    self->scratch = (u8 *)Mem_AllocTemp(0x20000, kFile, 867);
    if (pageCount < 12)
        self->pageCount = 12;
    else
        self->pageCount = pageCount;
    self->bytes = pageCount << 17;
    self->pages = (VramPage *)__construct_new_array(
        Mem_Alloc(self->pageCount * sizeof(VramPage) + 0x10, kFile, 876), (void *)VramPage_ctor,
        (void *)VramPage_dtor, sizeof(VramPage), self->pageCount);
    size = self->pageCount * 340 * sizeof(VramNode);
    g_vramNodeNext = self->nodes = (VramNode *)Mem_AllocTemp(size, kFile, 878);
    memset(g_vramNodeNext, 0, size);
    for (i = 0; i < self->pageCount; i++)
        VramPage_Init(&self->pages[i]);
    memset(self->slots, 0, sizeof(self->slots));
    memset(self->usedCount, 0, sizeof(self->usedCount));
    self->dirty = 0;
    return self;
}

/* 0x00175e10 (228 B) TexCachePool::~TexCachePool */
TexCachePool *TexCachePool_dtor(TexCachePool *self, short flag)
{
    s32 i;

    if (self != NULL) {
        for (i = 0; i < self->pageCount; i++)
            VramPage_Release(&self->pages[i]);
        if (self->pages != NULL)
            __destroy_new_array(self->pages, (void *)VramPage_dtor);
        if (self->nodes != NULL)
            Mem_Free(self->nodes, kFile, 898);
        g_vramNodeNext = NULL;
        if (self->scratch != NULL)
            Mem_Free(self->scratch, kFile, 901);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00175f00 (128 B) the slots drawn in this frame slot's bit only (or
   every slot for -1) lose that bit and their touched mark */
void TexCachePool_ClearFrame(TexCachePool *self, s32 slot)
{
    s32 bit = TexCache_FrameBit(slot);
    s32 i;

    for (i = 0; i <= self->lastSlot; i++) {
        if (bit == -1 || bit == self->slots[i].frames) {
            self->slots[i].touched = 0;
            self->slots[i].frames ^= (u8)bit;
        }
    }
}

/* --------------------------------------------------------------- part 2 */

#define D3_CHCR                 (*(volatile u32 *)0x1000b000)   /* IPU to memory */

/* 0x00175f80 (216 B) frees the slots not drawn since the last sweep (with
   all, every slot), lastSlot shrinking with them */
void TexCachePool_Sweep(TexCachePool *self, s32 all)
{
    s32 i = self->lastSlot;

    if (all) {
        for (i = 0; i < 256; i++) {
            if (self->slots[i].used == 1)
                TexCachePool_FreeSlot(self, &self->slots[i]);
        }
        self->lastSlot = 0;
    } else {
        for (; i >= 0; i--) {
            if (!self->slots[i].touched && self->slots[i].used == 1) {
                TexCachePool_FreeSlot(self, &self->slots[i]);
                if (self->lastSlot == i)
                    self->lastSlot--;
            }
        }
    }
}

/* 0x00176060 (156 B) frees the slots of tex */
void TexCachePool_ReleaseTex(TexCachePool *self, PSXTexMap *tex)
{
    s32 i;

    for (i = 0; i <= self->lastSlot; i++) {
        if (tex == self->slots[i].tex && self->slots[i].used == 1) {
            TexCachePool_FreeSlot(self, &self->slots[i]);
            if (self->lastSlot == i)
                self->lastSlot--;
        }
    }
}

/* 0x00176100 (344 B) a slot for request index (a square of its level's
   width, else the scratch page, marking the pool dirty), given to the
   request and to the draws of the list curChain picks that use its
   texture */
void TexCachePool_PlaceRequest(TexCachePool *self, s32 index)
{
    TexLevel     *level;
    TexDraw      *draws;
    s32           count, i;
    TexCacheSlot *slot;

    if (g_renderer->curChain == 1)
        draws = g_texDrawLists.list[0].draws;
    else
        draws = g_texDrawLists.list[1].draws;
    if (g_renderer->curChain == 1)
        count = g_texDrawLists.list[0].count;
    else
        count = g_texDrawLists.list[1].count;
    level = g_texRequests[index].level;
    slot = NULL;
    if (!TexCachePool_Alloc(self, &slot, level->width)) {
        slot->addr = (u32)self->scratch;
        self->dirty = 1;
    }
    slot->used = 1;
    slot->touched = 1;
    slot->tex = g_texRequests[index].tex;
    slot->level = level;
    g_texRequests[index].slot = slot;
    for (i = 0; i < count; i++) {
        if (g_texRequests[index].tex == draws[i].tex)
            draws[i].slot = slot;
    }
}

/* 0x00176260 (308 B) the scratch page (16 x 16 blocks of 16-bit texels,
   as the IPU decodes them, 32 bytes a row) copied into the slot's square;
   the IPU's DMA is waited for before the last block; 1 */
#pragma global_optimizer off
int TexCachePool_CopyToSlot(TexCachePool *self, TexCacheSlot *slot)
{
    TexLevel *level;
    Qword *p0, *p1;
    Qword *src;
    s32    n, by, bx, row, stride;
    Qword *dst;

    level = (TexLevel *)slot->level;
    slot->loaded = 1;
    switch (level->width) {
    case 0x100:
        n = 16;
        break;
    case 0x80:
        n = 8;
        break;
    case 0x40:
        n = 4;
        break;
    case 0x20:
        n = 2;
        break;
    case 0x10:
        n = 1;
        break;
    }
    src = (Qword *)self->scratch;
    stride = n * 2;
    for (by = 0; by < n; by++) {
        for (bx = 0; bx < n; bx++) {
            if (by == n - 1 && bx == n - 1) {
                while (D3_CHCR & 0x100)
                    ;
            }
            dst = (Qword *)slot->addr + by * stride * 16 + bx * 2;
            for (row = 0; row < 16; row++) {
                p0 = src++;
                p1 = src++;
                asm {
                    lq $t0, 0(p0)
                    lq $t1, 0(p1)
                    sq $t0, 0(dst)
                    sq $t1, 16(dst)
                }
                dst += stride;
            }
        }
    }
    return 1;
}
#pragma global_optimizer reset

/* 0x001763a0 (796 B) a square of size for *slot (a free slot found when it
   is NULL): 256 ones from the first pages that have one, smaller ones
   from the last page, the one or two before it for the smallest sizes,
   else the page with the fewest free squares of that size; 0 when there
   is none (the slot's addr cleared) */
int TexCachePool_Alloc(TexCachePool *self, TexCacheSlot **slot, s32 size)
{
    s32       i, last, best, depth;
    s32       n, fewest;
    VramPage *pages, *page;

    if (*slot == NULL) {
        for (i = 0; i < 256; i++) {
            if (!self->slots[i].used) {
                *slot = &self->slots[i];
                break;
            }
        }
        if (self->lastSlot < i)
            self->lastSlot = i;
    }
    if (*slot != NULL) {
    (*slot)->size = size;
    if (size == 0x100) {
        for (i = 0; i <= self->pageCount - 4; i++) {
            page = &self->pages[i];
            (*slot)->addr = VramPage_Alloc(page, &page->root, size, page->freeCount, 0);
            if ((*slot)->addr != 0) {
                (*slot)->page = &self->pages[i];
                self->usedCount[0]++;
                return 1;
            }
        }
    } else {
        depth = 0;
        best = -1;
        fewest = 0x101;
        if (size == 0x80)
            last = self->pageCount - 3;
        else if (size == 0x40)
            last = self->pageCount - 2;
        else
            last = self->pageCount - 1;
        switch (size) {
        case 0x10:
            depth = 4;
            break;
        case 0x20:
            depth = 3;
            break;
        case 0x40:
            depth = 2;
            break;
        case 0x80:
            depth = 1;
            break;
        case 0x100:
            depth = 0;
            break;
        }
        pages = self->pages;
        if (pages[last].freeCount[depth] > 0) {
            best = last;
        } else if (pages[last - 1].freeCount[depth] > 0 && size <= 0x40) {
            best = last - 1;
        } else if (pages[last - 2].freeCount[depth] > 0 && size <= 0x20) {
            best = last - 2;
        } else {
            for (i = last; i >= 0; i--) {
                n = pages[i].freeCount[depth];
                if (n > 0 && n < fewest) {
                    fewest = n;
                    best = i;
                }
            }
        }
        if (best != -1) {
            page = &pages[best];
            (*slot)->addr = VramPage_Alloc(page, &page->root, size, page->freeCount, 0);
            if ((*slot)->addr != 0) {
                (*slot)->page = &self->pages[best];
                self->usedCount[depth]++;
                return 1;
            }
        }
    }
    (*slot)->addr = 0;
    return 0;
    }
    return 0;
}

/* 0x001766c0 (232 B) the slot is free again, its square too (unless it
   was the scratch page) */
void TexCachePool_FreeSlot(TexCachePool *self, TexCacheSlot *slot)
{
    s32 depth;

    slot->used = 0;
    slot->touched = 0;
    slot->loaded = 0;
    slot->level = NULL;
    slot->tex = NULL;
    slot->frames = 0;
    if (slot->addr == (u32)self->scratch)
        return;
    VramPage_FreeSquare(slot->page, &slot->page->root, slot->addr, slot->size,
                        slot->page->freeCount, 0);
    switch (slot->size) {
    case 0x10:
        depth = 4;
        break;
    case 0x20:
        depth = 3;
        break;
    case 0x40:
        depth = 2;
        break;
    case 0x80:
        depth = 1;
        break;
    case 0x100:
        depth = 0;
        break;
    }
    self->usedCount[depth]--;
}

/* 0x001767b0 (192 B) the slot of tex: the one of the size its level drawn
   needs, else the last one of tex; marked drawn. NULL when there is none */
TexCacheSlot *TexCachePool_FindTex(TexCachePool *self, PSXTexMap *tex)
{
    TexCacheSlot *found = NULL;
    TexLevel     *level = PSXTexMap_GetLevel(tex);
    s32           i;

    for (i = 0; i <= self->lastSlot; i++) {
        if (tex == self->slots[i].tex && self->slots[i].used == 1) {
            found = &self->slots[i];
            if (level->width == self->slots[i].size) {
                self->slots[i].touched = 1;
                return &self->slots[i];
            }
        }
    }
    if (found != NULL) {
        found->touched = 1;
        return found;
    }
    return NULL;
}

/* 0x00176870 (104 B) the slot holding level, marked drawn; NULL */
TexCacheSlot *TexCachePool_FindLevel(TexCachePool *self, TexLevel *level)
{
    s32 i;

    for (i = 0; i <= self->lastSlot; i++) {
        if (level == self->slots[i].level && self->slots[i].used == 1) {
            self->slots[i].touched = 1;
            return &self->slots[i];
        }
    }
    return NULL;
}

/* 0x001768e0 (204 B) the slot of tex in *slot (NULL when there is none);
   whether it holds the level drawn */
int TexCachePool_HasLevel(TexCachePool *self, TexCacheSlot **slot, PSXTexMap *tex)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497520, guarded */
    TexLevel  *level;
    s32        i;

    (void)s_unused;
    level = PSXTexMap_GetLevel(tex);
    for (i = 0; i <= self->lastSlot; i++) {
        if (tex == self->slots[i].tex && self->slots[i].used == 1) {
            *slot = &self->slots[i];
            return self->slots[i].level == level;
        }
    }
    *slot = NULL;
    return 0;
}

/* 0x001769b0 (312 B) the free squares of size in the pages that hand out
   that size */
s32 TexCachePool_FreeCount(TexCachePool *self, s32 size)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497528, guarded */
    s32        i, last, total = 0;

    (void)s_unused;
    last = self->pageCount - 1;
    if (size == 0x100)
        last -= 3;
    else if (size == 0x80)
        last -= 2;
    else if (size == 0x40)
        last -= 1;
    for (i = 0; i <= last; i++) {
        switch (size) {
        case 0x100:
            total += self->pages[i].freeCount[0];
            break;
        case 0x80:
            total += self->pages[i].freeCount[1];
            break;
        case 0x40:
            total += self->pages[i].freeCount[2];
            break;
        case 0x20:
            total += self->pages[i].freeCount[3];
            break;
        case 0x10:
            total += self->pages[i].freeCount[4];
            break;
        }
    }
    return total;
}

/* 0x00176af0 (108 B) the squares of size handed out */
s32 TexCachePool_UsedCount(TexCachePool *self, s32 size)
{
    switch (size) {
    case 0x100:
        return self->usedCount[0];
    case 0x80:
        return self->usedCount[1];
    case 0x40:
        return self->usedCount[2];
    case 0x20:
        return self->usedCount[3];
    case 0x10:
        return self->usedCount[4];
    }
    return 0;
}

/* 0x00176b60 (208 B) PSXTextureMapManager::PSXTextureMapManager */
PSXTextureMapManager *PSXTextureMapManager_ctor(PSXTextureMapManager *volatile self)
{
    TextureMapManager_ctor(&self->base);
    self->base.base.vptr = PSXTextureMapManager_vtable;
    DmaRenderItem_ctor(&self->items0);
    DmaRenderItem_ctor(&self->items1);
    DmaRenderItem_ctor(&self->items2);
    DmaRenderItem_ctor(&self->items3);
    self->curBuffer = 0;
    g_texDrawBuffer = 0;
    self->pool = NULL;
    g_texLastDrawn = NULL;
    self->readXfer = NULL;
    self->uploads = NULL;
    self->packets = NULL;
    self->field_140 = 0;
    self->field_138 = 0;
    self->readbacks = NULL;
    self->readIndex = 0;
    self->readCount = 0;
    self->readCapacity = 16;
    return self;
}

/* --------------------------------------------------------------- part 3 */

/* 0x00176c30 (292 B) PSXTextureMapManager::~PSXTextureMapManager (vtable
   slot 0): the interrupt handlers go, then the pool, transfers and lists */
PSXTextureMapManager *PSXTextureMapManager_dtor(PSXTextureMapManager *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXTextureMapManager_vtable;
        DisableIntc(INTC_VIF1);
        RemoveIntcHandler(INTC_VIF1, 0);
        DisableDmac(DMAC_VIF1);
        RemoveDmacHandler(DMAC_VIF1, 0);
        if (self->pool != NULL)
            TexCachePool_dtor(self->pool, 1);
        if (self->readXfer != NULL)
            TextureTransfer_dtor(self->readXfer, 1);
        if (self->uploads != NULL)
            UploadPackets_dtor(self->uploads, 1);
        if (self->packets != NULL)
            PacketBuffer_dtor(self->packets, 1);
        if (self->readbacks != NULL)
            Mem_Free(self->readbacks, kFile, 1547);
        DmaRenderItem_dtor(&self->items3, -1);
        DmaRenderItem_dtor(&self->items2, -1);
        DmaRenderItem_dtor(&self->items1, -1);
        DmaRenderItem_dtor(&self->items0, -1);
        TextureMapManager_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00176d60 (756 B) vtable slot 10: the transfers, a packet that flushes
   the texture cache (TEXFLUSH), the VIF1 and DMA channel 1 handlers, the
   four VIF lists (FLUSHA, MARK 1 + FLUSHA, the one with the readback GIF
   tag, and a FLUSHA), and the readback queue */
GameObject *PSXTextureMapManager_Self(PSXTextureMapManager *self)
{
    void *mem;
    GifTag tag;

    TextureMapManager_Self(&self->base);
    mem = Mem_New(4, kFile, 1564);
    if (mem != NULL)
        mem = TextureTransfer_ctor((TextureTransfer *)mem);
    self->readXfer = TextureTransfer_Init((TextureTransfer *)mem,
                                          0x609);
    mem = Mem_New(4, kFile, 1565);
    if (mem != NULL)
        mem = (__typeof__(mem))UploadPackets_ctor(mem);
    self->uploads = (__typeof__(self->uploads))mem;
    mem = Mem_New(0x20, kFile, 1567);
    if (mem != NULL)
        mem = (__typeof__(mem))PacketBuffer_ctor(mem, 4, 1);
    self->packets = (__typeof__(self->packets))mem;
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_Close(self->packets);
    AddIntcHandler(INTC_VIF1, TexCache_Vif1Handler, 0);
    EnableIntc(INTC_VIF1);
    AddDmacHandler(DMAC_VIF1, TexCache_DmaHandler, 0);
    VIF1_MARK = 0;
    DmaRenderItem_Init(&self->items1, 1, 0x80);
    DmaRenderItem_AddWord(&self->items1, 0x93000000);     /* FLUSHA, interrupt */
    DmaRenderItem_Close(&self->items1);
    DmaRenderItem_Init(&self->items2, 1, 0x80);
    DmaRenderItem_AddWord(&self->items2, 0x07000001);     /* MARK 1 */
    DmaRenderItem_AddWord(&self->items2, 0x93000000);
    DmaRenderItem_Close(&self->items2);
    DmaRenderItem_Init(&self->items0, 1, 0x80);
    DmaRenderItem_AddWord(&self->items0, 0x11000000);     /* FLUSH */
    DmaRenderItem_AddWord(&self->items0, 0x03000000);     /* BASE 0 */
    DmaRenderItem_AddWord(&self->items0, 0x02000000);     /* OFFSET 0 */
    DmaRenderItem_BeginBlock(&self->items0, 800, 0xc);
    memset(&tag, 0, 16);                                    /* the readback GIF tag */
    tag.NLOOP = 1;
    tag.EOP = 1;
    tag.PRE = 1;
    tag.FLG = 0;                                            /* PACKED */
    tag.NREG = 1;
    tag.REGS0 = 0xf;                                        /* NOP */
    DmaRenderItem_AddQword(&self->items0, &tag);
    DmaRenderItem_EndBlock(&self->items0);
    DmaRenderItem_AddWord(&self->items0, 0x14000000);     /* MSCAL 0 */
    DmaRenderItem_AddWord(&self->items0, 0x10000000);     /* FLUSHE */
    DmaRenderItem_AddWord(&self->items0, 0x14000000);
    DmaRenderItem_Close(&self->items0);
    DmaRenderItem_Init(&self->items3, 1, 0x80);
    DmaRenderItem_AddWord(&self->items3, 0x13000000);     /* FLUSHA */
    DmaRenderItem_Close(&self->items3);
    self->readbacks = (VramReadback *)Mem_AllocTemp(self->readCapacity << 5, kFile, 1624);
    memset(self->readbacks, 0, self->readCapacity << 5);
    return (GameObject *)self;
}

void PSXTextureMapManager_DestroyPool(PSXTextureMapManager *self);

/* 0x00177060 (128 B) a new pool with a 128 KB page per 128 KB of
   vramBytes */
void PSXTextureMapManager_CreatePool(PSXTextureMapManager *self, s32 vramBytes)
{
    s32   pages = (vramBytes * 8) / 0x100000;
    void *mem;

    PSXTextureMapManager_DestroyPool(self);
    mem = Mem_New(sizeof(TexCachePool), kFile, 1645);
    if (mem != NULL)
        mem = (__typeof__(mem))TexCachePool_ctor((TexCachePool *)mem, pages);
    self->pool = (__typeof__(self->pool))mem;
}

/* 0x001770e0 (68 B) the pool goes, after the renderer has flushed */
void PSXTextureMapManager_DestroyPool(PSXTextureMapManager *self)
{
    PSXRenderTarget_Stop(g_renderer);
    if (self->pool != NULL)
        TexCachePool_dtor(self->pool, 1);
    self->pool = NULL;
}

/* 0x00177130 (40 B) the slots of tex go */
void PSXTextureMapManager_ReleaseTex(PSXTextureMapManager *self, PSXTexMap *tex)
{
    if (self->pool != NULL)
        TexCachePool_ReleaseTex(self->pool, tex);
}

/* 0x00177160 (24 B) the pool is redone at the next frame */
void PSXTextureMapManager_PoolChanged(PSXTextureMapManager *self)
{
    if (self->pool != NULL)
        self->pool->dirty = 1;
}

/* 0x00177180 (8 B) vtable slot 12 */
int PSXTextureMapManager_Tick(PSXTextureMapManager *self, float dt)
{
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x00177190 (76 B) vtable slot 14: every texture of the group back to
   its full LOD range */
int PSXTextureMapManager_PrepareGeom(PSXTextureMapManager *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497530, guarded */

    (void)s_unused;
    ManagedTextureGroup_ResetLods(self->base.group);
    return GameObject_PrepareGeom(&self->base.base);
}

/* squares of each size still short after the ones counted, 256 down to
   16 (inlined twice) */
#define POOL_SHORT(f, n256, n128, n64, n32, n16)                            \
    ((f)[0] - (n256) < 0 ||                                                 \
     (f)[1] - (n256) * 4 - (n128) < 0 ||                                    \
     (f)[2] - (n256) * 16 - (n128) * 4 - (n64) < 0 ||                       \
     (f)[3] - (n256) * 64 - (n128) * 16 - (n64) * 4 - (n32) < 0 ||          \
     (f)[4] - (n256) * 256 - (n128) * 64 - (n64) * 16 - (n32) * 4 - (n16) < 0)

/* the free squares of each size (inlined twice) */
#define POOL_FREE_COUNTS(pool, f)                                           \
    do {                                                                    \
        (f)[0] = TexCachePool_FreeCount(pool, 0x100);                       \
        (f)[1] = TexCachePool_FreeCount(pool, 0x80);                        \
        (f)[2] = TexCachePool_FreeCount(pool, 0x40);                        \
        (f)[3] = TexCachePool_FreeCount(pool, 0x20);                        \
        (f)[4] = TexCachePool_FreeCount(pool, 0x10);                        \
    } while (0)

/* 0x001771e0 (2172 B) vtable slot 15: plans the pool for the frame. Each
   16-bit texture of the group with a LOD gets its level; a slot of the
   wrong size is freed when too big, or remembered when too small. When
   the free squares cannot hold the sizes needed, the LODs of the textures
   are raised a quarter at a time (from 4) and textures pushed down a size
   (to LOD 7.4, 6.4, 5.4, 4.4) until they fit; after 50 passes the whole
   pool is swept */
int PSXTextureMapManager_RenderPre3D(PSXTextureMapManager *self)
{
    static u32    s_unused = 0xffffffff;                    /* 0x00497538, guarded */
    TexCacheSlot *slots[256], *found;
    PSXTexMap    *texs[256], *tex;
    TexLevel     *level;
    s32           texCount, growCount, n256, n128, n64, n32, n16;
    /* five counts, not an array: their spill slots come after changed's, so they are declared
       variables numbered above it */
    s32           free256, free128, free64, free32, free16;
    s32           shortage, i, pass, changed, size, cur, moved;
    float         lod;

    (void)s_unused;
    if (self->pool != NULL) {
        static u32 s_unused2 = 0xffffffff;                  /* 0x00497540, guarded */

        (void)s_unused2;
        texCount = 0;
        growCount = 0;
        n256 = 0;
        n128 = 0;
        n64 = 0;
        n32 = 0;
        n16 = 0;
        self->field_140 = 0;
        if (self->pool->dirty) {
            TexCachePool_Sweep(self->pool, 1);
            TexCachePool_ClearFrame(self->pool, -1);
            self->pool->dirty = 0;
        } else {
            TexCachePool_ClearFrame(self->pool, GAMECFG_S32(CFG_FRAME_SLOT));
        }
        {
            static u32 s_unused3 = 0xffffffff;              /* 0x00497548, guarded */

            (void)s_unused3;
        }
        for (tex = (PSXTexMap *)TexList_First(&GROUP_LIST(self));
             tex != NULL; tex = (PSXTexMap *)TexList_Next(&GROUP_LIST(self))) {
            if (tex == NULL || !(tex->cacheFlags & TEXCACHE_16BIT) || tex->lodMin <= 0.0f)
                continue;
            texs[texCount++] = tex;
            PSXTexMap_UpdateLevel(tex, 0.0f);
            level = PSXTexMap_GetLevel(tex);
            found = TexCachePool_FindTex(self->pool, tex);
            if (found == NULL || (found != NULL && found->size != level->width)) {
                size = level->width;
                switch (size) {
                case 0x100:
                    n256++;
                    break;
                case 0x80:
                    n128++;
                    break;
                case 0x40:
                    n64++;
                    break;
                case 0x20:
                    n32++;
                    break;
                case 0x10:
                    n16++;
                    break;
                }
                if (found != NULL && size < found->size)
                    TexCachePool_FreeSlot(self->pool, found);
                else if (found != NULL && found->size < size)
                    slots[growCount++] = found;
            }
        }
        TexCachePool_Sweep(self->pool, 0);
        free256 = TexCachePool_FreeCount(self->pool, 0x100);
        free128 = TexCachePool_FreeCount(self->pool, 0x80);
        free64 = TexCachePool_FreeCount(self->pool, 0x40);
        free32 = TexCachePool_FreeCount(self->pool, 0x20);
        free16 = TexCachePool_FreeCount(self->pool, 0x10);
        shortage = 0;
        if (free256 - n256 < 0)
            shortage = 1;
        if (free128 - n256 * 4 - n128 < 0)
            shortage = 1;
        if (free64 - n256 * 16 - n128 * 4 - n64 < 0)
            shortage = 1;
        if (free32 - n256 * 64 - n128 * 16 - n64 * 4 - n32 < 0)
            shortage = 1;
        if (free16 - n256 * 256 - n128 * 64 - n64 * 16 - n32 * 4 - n16 < 0)
            shortage = 1;
        if (!shortage) {
            for (i = 0; i < growCount; i++)
                TexCachePool_FreeSlot(self->pool, slots[i]);
        }
        pass = 0;
        {
            static u32 s_unused4 = 0xffffffff;              /* 0x00497550, guarded */

            (void)s_unused4;
        }
        changed = 0;
        if (shortage) {
            do {
                n16 = 0;
                self->field_140 = 1;
                n256 = 0;
                n128 = 0;
                n64 = 0;
                n32 = 0;
                for (i = 0; i < texCount; i++) {
                    /* held: the slot test has a variable of its own, so moved below is in its first range
                       (a later range would be a temporary numbered under found's reload) */
                    s32 size, cur, moved, held;

                    tex = texs[i];
                    lod = tex->lodMin;
                    if (!(lod <= 4.0f) && tex->levelCount != 1) {
                        lod -= 0.25f;
                        tex->lodMin = lod;
                        PSXTexMap_UpdateLevel(tex, 0.0f);
                    }
                    level = PSXTexMap_GetLevel(tex);
                    if (pass == 0) {
                        held = TexCachePool_HasLevel(self->pool, &found, tex);
                        slots[i] = found;
                    } else {
                        found = slots[i];
                        if (found != NULL && found->size == level->width)
                            held = 1;
                        else
                            held = 0;
                    }
                    if (held)
                        continue;
                    cur = 0;
                    size = level->width;
                    moved = 0;
                    if (found != NULL)
                        cur = found->size;
                    if (size == 0x100) {
                        n256++;
                        if (found != NULL && free256 < n256 && found->size <= 0x80) {
                            n256--;
                            lod = 7.4f;
                            size = 0x80;
                            moved = 1;
                        }
                    }
                    if (size == 0x80 && cur != 0x80) {
                        n128++;
                        if (found != NULL && free128 < n128 && found->size <= 0x40) {
                            n128--;
                            lod = 6.4f;
                            size = 0x40;
                            moved = 1;
                        }
                    }
                    if (size == 0x40 && cur != 0x40) {
                        n64++;
                        if (found != NULL && free64 < n64 && found->size <= 0x20) {
                            n64--;
                            lod = 5.4f;
                            size = 0x20;
                            moved = 1;
                        }
                    }
                    if (size == 0x20 && cur != 0x20) {
                        n32++;
                        if (found != NULL && free32 < n32 && found->size <= 0x10) {
                            n32--;
                            lod = 4.4f;
                            size = 0x10;
                            moved = 1;
                        }
                    }
                    if (size == 0x10 && cur != 0x10)
                        n16++;
                    if (moved == 1) {
                        tex->lodMin = lod;
                        PSXTexMap_UpdateLevel(tex, 0.0f);
                    }
                    if (found != NULL && found->size != size) {
                        TexCachePool_FreeSlot(self->pool, found);
                        slots[i] = NULL;
                        changed = 1;
                    }
                }
                pass++;
                shortage = 0;
                if (pass > 50) {
                    TexCachePool_Sweep(self->pool, 1);
                    changed = 1;
                    PSXTextureMapManager_PoolChanged(self);
                    pass = 0;
                }
                if (changed) {
                    free256 = TexCachePool_FreeCount(self->pool, 0x100);
                    free128 = TexCachePool_FreeCount(self->pool, 0x80);
                    free64 = TexCachePool_FreeCount(self->pool, 0x40);
                    free32 = TexCachePool_FreeCount(self->pool, 0x20);
                    free16 = TexCachePool_FreeCount(self->pool, 0x10);
                    changed = 0;
                }
        if (free256 - n256 < 0)
            shortage = 1;
        if (free128 - n256 * 4 - n128 < 0)
            shortage = 1;
        if (free64 - n256 * 16 - n128 * 4 - n64 < 0)
            shortage = 1;
        if (free32 - n256 * 64 - n128 * 16 - n64 * 4 - n32 < 0)
            shortage = 1;
        if (free16 - n256 * 256 - n128 * 64 - n64 * 16 - n32 * 4 - n16 < 0)
            shortage = 1;
            } while (shortage);
        }
    }
    return GameObject_RenderPre3D(&self->base.base);
}

void PSXTextureMapManager_NewFrame(PSXTextureMapManager *self);

/* 0x00177a60 (84 B) vtable slot 16: the frame's statistics roll over */
int PSXTextureMapManager_Render3D(PSXTextureMapManager *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497558, guarded */

    (void)s_unused;
    g_texStat4973d8 = 0;
    PSXTextureMapManager_NewFrame(self);
    return GameObject_Render3D(&self->base.base);
}

/* 0x00177ac0 (8 B) vtable slot 23 */
int PSXTextureMapManager_KeyDown(PSXTextureMapManager *self, s32 a, s32 b)
{
    return TextureMapManager_KeyDown(&self->base, a, b);
}

/* 0x00177ad0 (8 B) vtable slot 27: nothing */
void PSXTextureMapManager_virtual_27(PSXTextureMapManager *self)
{
}

/* 0x00177ae0 (8 B) vtable slot 28: tex joins the group's list (TextureMap
   ctor) */
void PSXTextureMapManager_AddTexture(PSXTextureMapManager *self, TextureMap *tex)
{
    ManagedTextureGroup_Add(self->base.group, tex);
}

/* 0x00177af0 (8 B) vtable slot 29: tex leaves it (TextureMap dtor) */
void PSXTextureMapManager_RemoveTexture(PSXTextureMapManager *self, TextureMap *tex)
{
    ManagedTextureGroup_Remove(self->base.group, tex);
}

/* --------------------------------------------------------------- part 4 */

#define IPU_CMD                 (*(volatile u32 *)0x10002000)
#define IPU_CTRL                (*(volatile u32 *)0x10002010)
#define D3_MADR                 (*(volatile u32 *)0x1000b010)
#define D3_QWC                  (*(volatile u32 *)0x1000b020)
#define D4_CHCR                 (*(volatile u32 *)0x1000b400)
#define D4_MADR                 (*(volatile u32 *)0x1000b410)

/* 0x00177b00 (316 B) the pool slot for the level tex draws (16-bit
   textures only; NULL otherwise): the one already asked for this frame,
   one that holds the level, else a new request is placed */
TexCacheSlot *PSXTextureMapManager_Request(PSXTextureMapManager *self, PSXTexMap *tex)
{
    TexLevel     *level;
    TexCacheSlot *slot;
    s32           n, i;

    if (!(tex->cacheFlags & TEXCACHE_16BIT))
        return NULL;
    level = PSXTexMap_GetLevel(tex);
    n = g_texRequestCount;
    g_texRequests[n].tex = tex;
    g_texRequests[n].level = level;
    g_texRequests[n].slot = NULL;
    for (i = 0; i < g_texRequestCount; i++) {
        if (g_texRequests[i].tex == tex)
            return g_texRequests[i].slot;
    }
    slot = TexCachePool_FindLevel(self->pool, level);
    if (slot != NULL)
        return slot;
    if (self->pool != NULL)
        TexCachePool_PlaceRequest(self->pool, g_texRequestCount);
    slot = g_texRequests[g_texRequestCount].slot;
    g_texRequestCount++;
    return slot;
}

void PSXTextureMapManager_SetBuffer(PSXTextureMapManager *self, s32 buffer, PSXTexMap *tex,
                                    TexDraw *draw);

/* 0x00177c40 (784 B) a draw of tex in the list being filled: a VRAM
   buffer (the next free one for a texture that fits a page), the pool's
   square for a 16-bit one, its transfer prepared. The same texture twice
   running keeps the last draw's buffer. A pending FLUSHA tag is first
   turned into the readback tail (items3) and, unless the renderer is in
   sync, a new one added */
void PSXTextureMapManager_AddDraw(PSXTextureMapManager *self, PSXTexMap *tex)
{
    s32       n, fits;
    void     *data;
    TexDraw  *draws;
    s32       count;
    TexLevel *level;

    g_texNeedFlush = 1;
    if (self->field_138 == 1) {
        if (self->pendingTag != NULL)
            Dma_SetTag(g_renderer, self->pendingTag, &self->items3);
        g_texNeedFlush = 1;
        if (!VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, int (*)(Renderer *, s32))(g_renderer, 0))
            PSXTextureMapManager_FlushLists(self);
        self->field_138 = 0;
    }
    if (g_renderer->lastChain == 1)
        draws = g_texDrawLists.list[0].draws;
    else
        draws = g_texDrawLists.list[1].draws;
    if (g_renderer->lastChain == 1)
        count = g_texDrawLists.list[0].count;
    else
        count = g_texDrawLists.list[1].count;
    if (tex == g_texLastDrawn) {
        PSXTexMap_GetLevel(tex);
        PSXTextureMapManager_SetBuffer(self, g_texDrawBuffer, tex, &draws[count - 1]);
        tex->tbp = draws[count - 1].tbp;
        g_texNeedFlush = 0;
        return;
    }
    PSXTexMap_UpdateLevel(tex, 0.0f);
    fits = TexCache_FitsPage(tex);
    if (fits) {
        self->curBuffer++;
        if (self->curBuffer > 2)
            self->curBuffer = 0;
        while (self->busy[self->curBuffer] == 1) {
            self->curBuffer++;
            if (self->curBuffer > 2)
                self->curBuffer = 0;
        }
    }
    g_texDrawBuffer = self->curBuffer;
    draws[count].tex = tex;
    draws[count].buffer = self->curBuffer;
    PSXTextureMapManager_SetBuffer(self, self->curBuffer, tex, &draws[count]);
    tex->tbp = draws[count].tbp;
    tex->cbp = draws[count].cbp;
    level = PSXTexMap_GetLevel(tex);
    data = level->data;
    if (self->pool != NULL) {
        draws[count].slot = PSXTextureMapManager_Request(self, tex);
        if (draws[count].slot != NULL) {
            {
                s32 bit = TexCache_FrameBit(GAMECFG_S32(CFG_FRAME_SLOT));
                draws[count].slot->frames |= bit;
            }
            data = (void *)draws[count].slot->addr;
        }
    }
    PSXTexMap_PrepareTransfer(tex, tex->tbp, tex->cbp, level, data);
    n = count + 1;
    if (n < 0x400) {
        if (g_renderer->lastChain == 1)
            g_texDrawLists.list[0].count = n;
        else
            g_texDrawLists.list[1].count = n;
        if (!fits)
            self->curBuffer++;
        g_texLastDrawn = tex;
    }
}

s32 PSXTextureMapManager_BufferTbp(PSXTextureMapManager *self, s32 buffer);

/* 0x00177f50 (248 B) a buffer for tex this frame, kept busy while tex
   fits a page; its texel block. With no tex the current buffer is taken
   (PSXRenderEpilogue's temporary Z buffer). -1 when tex has one already
   (its tbp set again) */
s32 PSXTextureMapManager_Acquire(PSXTextureMapManager *self, PSXTexMap *tex)
{
    TexLevel *level;
    s32       fits = 1;
    s32       buf;

    g_texNeedFlush = 1;
    if (tex != NULL) {
        PSXTexMap_UpdateLevel(tex, 0.0f);
        level = PSXTexMap_GetLevel(tex);
        if (level->buffer != -1) {
            tex->tbp = PSXTextureMapManager_BufferTbp(self, level->buffer);
            g_texNeedFlush = 0;
            return -1;
        }
        PSXTextureMapManager_AddDraw(self, tex);
        level->buffer = g_texDrawBuffer;
        fits = TexCache_FitsPage(tex);
    }
    buf = g_texDrawBuffer;
    if (fits)
        self->busy[buf] = 1;
    switch (buf) {
    case 0:
        return 0x37f6;
    case 1:
        return 0x3aa4;
    case 2:
        return 0x3d52;
    }
    return 0;
}

/* 0x00178050 (308 B) the buffer of tex (or, with no tex, the one at tbp)
   is free again; when it was the next one the current buffer moves on
   past busy ones. A tbp that is no buffer's indexes busy[] with whatever
   the register held (kept) */
void PSXTextureMapManager_Release(PSXTextureMapManager *self, PSXTexMap *tex, s32 tbp)
{
    s32 buffer;
    s32 cur;
    TexLevel *level;

    if (tex != NULL) {
        level = PSXTexMap_GetLevel(tex);
        if (level == NULL)
            return;
        buffer = level->buffer;
        if (buffer == -1)
            return;
        if (TexCache_FitsPage(tex))
            self->busy[buffer] = 0;
        if ((buffer == 0 && self->curBuffer == 2) || buffer == self->curBuffer + 1) {
            cur = self->curBuffer;
            do {
                cur++;
                if (cur > 2)
                    cur = 0;
            } while (self->busy[cur] != 0);
            self->curBuffer = cur;
        }
        level->buffer = -1;
    } else {
        if (tbp != 0) {
            switch (tbp) {
            case 0x37f6:
                buffer = 0;
                break;
            case 0x3aa4:
                buffer = 1;
                break;
            case 0x3d52:
                buffer = 2;
                break;
            }
            self->busy[buffer] = 0;
        }
    }
}

s32 PSXTextureMapManager_BufferCbp(PSXTextureMapManager *self, s32 buffer);

/* 0x00178190 (80 B) a draw's texel and CLUT blocks for buffer */
void PSXTextureMapManager_SetBuffer(PSXTextureMapManager *self, s32 buffer, PSXTexMap *tex,
                                    TexDraw *draw)
{
    draw->tbp = PSXTextureMapManager_BufferTbp(self, buffer);
    draw->cbp = PSXTextureMapManager_BufferCbp(self, buffer);
}

/* 0x001781e0 (96 B) with two or more frames in flight and a draw added,
   the FLUSHA list's tag goes into the chain being built (its slot kept in
   pendingTag); the slot, NULL otherwise */
DmaTag *PSXTextureMapManager_FlushLists(PSXTextureMapManager *self)
{
    if (!(GAMECFG_S32(CFG_FRAMES_IN_FLIGHT) < 2)) {
        if (g_texNeedFlush != 0) {
            return self->pendingTag = Dma_AddTag(g_renderer, &self->items1);
        }
    }
    return NULL;
}

/* 0x00178240 (856 B) queues a readback of rect (x0, y0)-(x1, y1) of the
   buffer at sbp into dst, done(arg, dst) called after it: the MARK list's
   tag joins the chain being built, an END tag follows (the DMA stops
   there and the handlers run the readback), then the FLUSHA list's tag
   where the chain goes on. The MARK tag's slot, NULL for an empty rect;
   the queue grows by 16 */
DmaTag *PSXTextureMapManager_QueueReadback(PSXTextureMapManager *self, u16 bufWidth,
                                           const VramRect *rect, u8 psm, s32 sbp, void *dst,
                                           void (*done)(void *, void *), void *arg)
{
    VramRect      r = *rect;
    DmaTag       *mark;
    s32           y, width, height;

    width = r.x1 - r.x0;
    if (width <= 0)
        return NULL;
    height = r.y1 - (y = r.y0);
    if (height <= 0)
        return NULL;
    if (!(self->readCount < self->readCapacity)) {
        self->readCapacity += 16;
        self->readbacks = (VramReadback *)Mem_Realloc(self->readbacks, self->readCapacity << 5,
                                                      kFile, 2561);
    }
    self->readbacks[self->readCount].bufWidth = bufWidth;;
    self->readbacks[self->readCount].x = (s16)r.x0;;
    self->readbacks[self->readCount].y = y;;
    self->readbacks[self->readCount].width = width;;
    self->readbacks[self->readCount].height = height;;
    self->readbacks[self->readCount].psm = psm;;
    self->readbacks[self->readCount].sbp = sbp;;
    self->readbacks[self->readCount].dst = dst;;
    self->readbacks[self->readCount].done = done;;
    self->readbacks[self->readCount].arg = arg;;
    mark = Dma_AddTag(g_renderer, &self->items2);
    if (g_renderer->lastChain == 1) {
        {
            DmaTag *t_ = (DmaTag *)g_renderer->chain2.tail;

            INIT_DMA_TAG(t_, 0, DMA_TAG_END, NULL);
        }
        g_renderer->chain2.tail++;
        g_renderer->chain2.count++;
        self->readbacks[self->readCount].next = g_renderer->chain2.tail;
        Dma_AddTag(g_renderer, &self->items3);
        {
            DmaTag *t_ = (DmaTag *)g_renderer->chain2.tail;

            INIT_DMA_TAG(t_, 0, DMA_TAG_END, NULL);
        }
    } else {
        {
            DmaTag *t_ = (DmaTag *)g_renderer->chain1.tail;

            INIT_DMA_TAG(t_, 0, DMA_TAG_END, NULL);
        }
        g_renderer->chain1.tail++;
        g_renderer->chain1.count++;
        self->readbacks[self->readCount].next = g_renderer->chain1.tail;
        Dma_AddTag(g_renderer, &self->items3);
        {
            DmaTag *t_ = (DmaTag *)g_renderer->chain1.tail;

            INIT_DMA_TAG(t_, 0, DMA_TAG_END, NULL);
        }
    }
    self->readCount++;
    return mark;
}

/* 0x001785a0 (64 B) a buffer's texel block, -1 */
s32 PSXTextureMapManager_BufferTbp(PSXTextureMapManager *self, s32 buffer)
{
    switch (buffer) {
    case 0:
        return 0x37f6;
    case 1:
        return 0x3aa4;
    case 2:
        return 0x3d52;
    }
    return -1;
}

/* 0x001785e0 (64 B) a buffer's CLUT block, -1 */
s32 PSXTextureMapManager_BufferCbp(PSXTextureMapManager *self, s32 buffer)
{
    switch (buffer) {
    case 0:
        return 0x3aa0;
    case 1:
        return 0x3d4e;
    case 2:
        return 0x3ffc;
    }
    return -1;
}

/* 0x00178620 (548 B) the frame's counters roll over (the pool's square
   counts sampled) and the lists, requests, buffers and readbacks start
   empty */
void PSXTextureMapManager_NewFrame(PSXTextureMapManager *self)
{
    s32 i;

    for (i = 0; i < 5; i++)
        g_texSizeStatPrev[i].value = g_texSizeStat[i].value;
    g_texStatAPrev = g_texStatA;
    for (i = 0; i < 5; i++)
        g_texSizeStat[i].value = 0;
    g_texStatA = 0;
    g_texStatBPrev = g_texStatB;
    g_texDecodesPrev = g_texDecodes;
    g_texDecodeBytesPrev = g_texDecodeBytes;
    g_texStatB = 0;
    g_texDecodes = 0;
    g_texDecodeBytes = 0;
    if (self->pool != NULL) {
        g_texUsed[0].value = TexCachePool_UsedCount(self->pool, 0x100);
        g_texUsed[1].value = TexCachePool_UsedCount(self->pool, 0x80);
        g_texUsed[2].value = TexCachePool_UsedCount(self->pool, 0x40);
        g_texUsed[3].value = TexCachePool_UsedCount(self->pool, 0x20);
        g_texUsed[4].value = TexCachePool_UsedCount(self->pool, 0x10);
        g_texFree[0].value = TexCachePool_FreeCount(self->pool, 0x100);
        g_texFree[1].value = TexCachePool_FreeCount(self->pool, 0x80);
        g_texFree[2].value = TexCachePool_FreeCount(self->pool, 0x40);
        g_texFree[3].value = TexCachePool_FreeCount(self->pool, 0x20);
        g_texFree[4].value = TexCachePool_FreeCount(self->pool, 0x10);
    }
    self->curBuffer = 0;
    g_texDrawBuffer = 0;
    g_texDrawLists.next = 0;
    g_texDrawLists.list[0].count = 0;
    g_texDrawLists.list[1].count = 0;
    g_texDecodeIndex = 0;
    g_texRequestCount = 0;
    g_texLastDrawn = NULL;
    self->busy[0] = 0;
    self->busy[1] = 0;
    self->busy[2] = 0;
    self->field_130 = 0;
    self->pendingTag = NULL;
    self->field_138 = 0;
    self->readIndex = 0;
    self->readCount = 0;
}

/* 0x00178850 (12 B) the uploads start from the first draw again (at the
   chain flip) */
void PSXTextureMapManager_RewindUploads(PSXTextureMapManager *self)
{
    g_texDrawLists.next = 0;
}

/* 0x00178860 (48 B) at the chain flip: the list to fill next (chain 1:
   list[0]) and the requests start empty */
void PSXTextureMapManager_ClearList(PSXTextureMapManager *self, s32 chain)
{
    if (chain == 1)
        g_texDrawLists.list[0].count = 0;
    else
        g_texDrawLists.list[1].count = 0;
    g_texDecodeIndex = 0;
    g_texRequestCount = 0;
}

void PSXTextureMapManager_DecodeRequests(PSXTextureMapManager *self);
void PSXTextureMapManager_ShowSquare(PSXTextureMapManager *self, u16 *pixels, s32 size);

/* 0x00178890 (384 B) at the chain flip: the requests decoded, the first
   upload of the list just filled started, and (a debug switch, off) the
   squares drawn shown */
void PSXTextureMapManager_Update(PSXTextureMapManager *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497560, guarded */
    static u32 s_unused2 = 0xffffffff;                      /* 0x00497568, guarded */
    s32        count, i;

    (void)s_unused;
    (void)s_unused2;
    if (g_texDecodeIndex < g_texRequestCount)
        PSXTextureMapManager_DecodeRequests(self);
    {
        static u32 s_unused3 = 0xffffffff;                  /* 0x00497570, guarded */

        (void)s_unused3;
    }
    if (g_renderer->curChain == 1)
        count = g_texDrawLists.list[0].count;
    else
        count = g_texDrawLists.list[1].count;
    if (g_texDrawLists.next < count)
        PSXTextureMapManager_UploadNext(self, 1);
    {
        static s32 s_showSquares = 0;                       /* 0x00497578, guarded */

        if (count == -1000)
            s_showSquares = 0;
        if (s_showSquares) {
            for (i = 0; i < self->pool->lastSlot; i++) {
                if (self->pool->slots[i].touched)
                    PSXTextureMapManager_ShowSquare(self, (u16 *)self->pool->slots[i].addr,
                                                    self->pool->slots[i].size);
            }
        }
    }
}

/* 0x00178a10 (992 B) a square (555) sent to VRAM as 32-bit texels, to be
   looked at */
#pragma optimization_level 4
void PSXTextureMapManager_ShowSquare(PSXTextureMapManager *self, u16 *pixels, s32 size)
{
    static u32 *s_buffer = (u32 *)Mem_AllocTemp(0x40000, kFile, 2778);   /* 0x00497580 */
    s32         y, x, n = 0;
    s32         p;

    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            p = pixels[n++];
            s_buffer[x + y * size] = (p << 9 & 0xf80000) | (p << 6 & 0xf800) | (p << 3 & 0xf8);
        }
    }
    iFlushCache(0);
    TextureTransfer_WriteVram(g_textureCache->readXfer, s_buffer, size, size, 0, 0, 0);
    TextureTransfer_Send(g_textureCache->readXfer, 1);
}
#pragma optimization_level reset

/* 0x00178df0 (388 B) uploads the next draw of the list being uploaded
   (curChain 1: list[0]), its transfer redone when the buffer changed;
   with none left the TEXFLUSH packet goes. Also run by the VIF1 handler
   at each MARK 0; 1 */
int PSXTextureMapManager_UploadNext(PSXTextureMapManager *self, s32 wait)
{
    TexDraw   *draws, *draw;
    s32        count;
    PSXTexMap *tex;
    TexLevel  *level;
    void      *data;

    draws = (g_renderer->curChain == 1) ? g_texDrawLists.list[0].draws : g_texDrawLists.list[1].draws;
    count = (g_renderer->curChain == 1) ? g_texDrawLists.list[0].count : g_texDrawLists.list[1].count;
    if (g_texDrawLists.next < count) {
        draw = &draws[g_texDrawLists.next];
        tex = draw->tex;
        g_texDrawLists.next++;
        if (tex->tbp != draw->tbp) {
            level = PSXTexMap_GetLevel(tex);
            if (!(self->pool == NULL || draw->slot == NULL))
                data = (void *)draw->slot->addr;
            else
                data = level->data;
            PSXTexMap_PrepareTransfer(tex, draw->tbp, draw->cbp, level, data);
            tex->tbp = draw->tbp;
            tex->cbp = draw->cbp;
        }
        {
            static s32 s_send = 1;                          /* 0x00497588, guarded */

            if (s_send)
                PSXTexMap_Send(tex, wait);
        }
        g_texSends++;
    } else {
        PacketBuffer_Send(self->packets, 1, 1);
    }
    return 1;
}

PSXTexMap *PSXTextureMapManager_DecodeNext(PSXTextureMapManager *self, s32 wait);

static inline TexRequest TexRequests_Get(s32 i)
{
    return g_texRequests[i];
}

/* 0x00178f80 (368 B) every request of the frame decoded by the IPU into
   the scratch page and copied into its square (g_textureCache's; self is
   not read) */
void PSXTextureMapManager_DecodeRequests(PSXTextureMapManager *self)
{
    TexRequest req;
    PSXTexMap *done;

    if (g_texRequestCount > 0) {
        D4_CHCR = 0;
        D4_MADR = 0;
    }
    while (g_texDecodeIndex < g_texRequestCount) {
        req = TexRequests_Get(g_texDecodeIndex);
        {
            static u32 s_unused = 0xffffffff;               /* 0x00497590, guarded */

            (void)s_unused;
        }
        done = PSXTextureMapManager_DecodeNext(g_textureCache, 1);
        FlushCache(0);
        {
            static u32 s_unused2 = 0xffffffff;              /* 0x00497598, guarded */

            (void)s_unused2;
        }
        if (done != NULL) {
            TexCachePool_CopyToSlot(g_textureCache->pool, g_texRequests[g_texDecodeIndex].slot);
            FlushCache(0);
        }
        g_texDecodeIndex++;
        g_texDecodes++;
        g_texDecodeBytes += req.level->texelSize;
    }
}

void PSXTextureMapManager_IpuDecode(PSXTextureMapManager *self, void *dst, const void *data,
                                    s32 size, s32 width, s32 height, s32 bpp, s32 wait);

/* 0x001790f0 (152 B) the next request's level decoded into the scratch
   page; its texture, NULL when there is none */
PSXTexMap *PSXTextureMapManager_DecodeNext(PSXTextureMapManager *self, s32 wait)
{
    TexRequest req;

    if (g_texDecodeIndex < g_texRequestCount) {
        req = TexRequests_Get(g_texDecodeIndex);
        PSXTextureMapManager_IpuDecode(self, self->pool->scratch, req.level->texels,
                                       req.level->texelSize, req.level->width, req.level->width,
                                       req.tex->bpp, wait);
        return req.tex;
    }
    return NULL;
}

/* 0x00179190 (396 B) an IPU stream of size bytes decoded into dst as
   16 x 16 blocks of 16-bit texels (32 qwords each): the stream goes to
   the IPU (g_textureCache's packet), its header is read with FDEC, then
   BDEC runs with the output DMA on. With wait the output is waited for
   (65536 polls) and the IPU reset if it hangs; bpp is not read */
void PSXTextureMapManager_IpuDecode(PSXTextureMapManager *self, void *dst, const void *data,
                                    s32 size, s32 width, s32 height, s32 bpp, s32 wait)
{
    u32 qwc;
    s64 cmd, bits;
    s32 i;
    u32 busy;

    qwc = (width >> 4) * (height >> 4);
    qwc = (qwc << 9) >> 4;
    UploadPackets_SetData((struct UploadPackets *)g_textureCache->uploads, data, size);
    sceIpuSync(0, 0);
    IPU_CMD = 0;                                            /* BCLR */
    UploadPackets_SendIpu(g_textureCache->uploads, 0);
    IPU_CMD = 0x40000000;                                   /* FDEC 0 */
    sceIpuSync(0, 0);
    cmd = IPU_CMD;
    IPU_CMD = 0x40000008;                                   /* FDEC 8 */
    bits = (u8)(cmd >> 24);
    sceIpuSync(0, 0);
    IPU_CTRL = (bits & ~4) << 16;
    IPU_CMD = (u32)(((bits >> 2) & 1) << 24) | 0x1c010000; /* BDEC */
    D3_MADR = (u32)dst & 0x0fffffff;
    D3_QWC = qwc;
    D3_CHCR = 0x100;
    if (wait) {
        for (i = 0; i < 0x10000; i++) {
            busy = D3_CHCR & 0x100;
            if (!busy)
                break;
        }
        if (busy) {
            IPU_CTRL = 0x40000000;                          /* RST */
            D3_CHCR = 0;
            D4_CHCR = 0;
        }
    }
}

/* 0x00179320 (8 B) vtable slot 32 */
int PSXTextureMapManager_virtual_32(PSXTextureMapManager *self)
{
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004207e8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420800 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420810 */
static const void *TextureMapManager_typeinfo_bases[] = {    /* 0x00420840 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TextureMapManager_typeinfo[2] = { "TextureMapManager", TextureMapManager_typeinfo_bases };   /* 0x00420858 */
static const void *PSXTextureMapManager_typeinfo_bases[] = { /* 0x00420860 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)TextureMapManager_typeinfo, 0, 0, 0,
};
static const void *PSXTextureMapManager_typeinfo[2] = { "PSXTextureMapManager", PSXTextureMapManager_typeinfo_bases }; /* 0x00420880 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void * TextureMapManager_GetBufferA(struct TextureMapManager *, unsigned int);
void * TextureMapManager_GetBufferB(struct TextureMapManager *, unsigned int);
void *PSXTextureMapManager_vtable[] = {       /* 0x00453390 */
    (void *)PSXTextureMapManager_typeinfo, 0, (void *)PSXTextureMapManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)PSXTextureMapManager_Self,
    (void *)GameObject_TickInactive, (void *)PSXTextureMapManager_Tick, (void *)GameObject_Slot13,
    (void *)PSXTextureMapManager_PrepareGeom, (void *)PSXTextureMapManager_RenderPre3D,
    (void *)PSXTextureMapManager_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)PSXTextureMapManager_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)PSXTextureMapManager_virtual_27,
    (void *)PSXTextureMapManager_AddTexture, (void *)PSXTextureMapManager_RemoveTexture,
    (void *)TextureMapManager_GetBufferA, (void *)TextureMapManager_GetBufferB,
    (void *)PSXTextureMapManager_virtual_32,
};
