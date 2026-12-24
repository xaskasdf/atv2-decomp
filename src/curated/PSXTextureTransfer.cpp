/* PSXTextureTransfer.cpp - curated reconstruction of TU
 * "PSXTextureTransfer.cpp" (0x185000-0x18787f, asserts at 0x420980):
 * the GS uploads of textures and images (TextureTransfer, a PacketBuffer
 * of DMA/GIF qwords per texture or level), the VRAM readbacks over VIF1,
 * the IPU feed packet (UploadPackets) and the PacketBuffer itself.
 * DataAccess.cpp ends before it; ZLibCompression.cpp follows at 0x187880.
 *
 * A transfer built once (Build*) is patched in place for each upload
 * (Update*): the VRAM address, the size and the texels' address change,
 * the qwords stay. A level's upload is 9 qwords (ImageUpload), a CLUT's
 * 8 (ClutUpload).
 *
 * The PacketBuffer keeps one DMA CNT tag and one GIF A+D tag open; adding
 * qwords counts them, and the next tag (or Close) ORs the count into the
 * open tag's QWC / NLOOP. The four writers at the TU's end (0x187760 on)
 * are the class's inline functions, out of line.
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/psx_render.h"                 /* Mem_*, memset, g_renderer */

/* libkernel */
extern void  FlushCache(int mode);                                              /* syscall stub
                                                                                   0x0035a420 */

extern s32   PSXRenderTarget_WaitDma(s32 wait, s32 paths);                      /* 0x00156760 */
extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *self);                           /* FUN_00159e80 */
extern int   PSXVideoCard_ClearView(PSXVideoCard *self, float z, s32 *rect, u32 rgb,
                                    s32 what);                                  /* FUN_0015ee60 */
extern void  Camera_GetViewportRect(Camera *cam, s32 *rect);                    /* 0x0011b500: x0, y0,
                                                                                   x1, y1 */

void *PacketBuffer_ctor(void *self, s32 size, s32 uncached);
void *PacketBuffer_dtor(void *self, short flag);
void  PacketBuffer_Reset(void *pb);
void  PacketBuffer_OpenCnt(void *pb);
void  PacketBuffer_OpenAD(void *pb, s32 eop);
u64  *PacketBuffer_AddAD(void *pb, s32 reg, u64 value);
void  PacketBuffer_SetAD(void *pb, u64 *slot, s32 reg, u64 value);
void  PacketBuffer_OpenImage(void *pb, s32 qwc);
void  PacketBuffer_Ref(void *pb, const void *data, s32 qwc);
void  PacketBuffer_AddRef(void *pb, const void *data, s32 qwc);
void  PacketBuffer_Close(void *pb);
void  PacketBuffer_Send(void *pb, s32 wait, s32 unused);
void  PacketBuffer_SendIpu(void *pb, s32 wait);

static const char kFile[] = "PSXTextureTransfer.cpp";

#define RT_CALL(o, slot, T)     VIRTUAL_CALL((o), vtbl50, (slot), T)

#define D1_CHCR                 (*(volatile u32 *)0x10009000)   /* VIF1 */
#define D1_MADR                 (*(volatile u32 *)0x10009010)
#define D1_QWC                  (*(volatile u32 *)0x10009020)
#define D2_CHCR                 (*(volatile u32 *)0x1000a000)   /* GIF */
#define D2_MADR                 (*(volatile u32 *)0x1000a010)
#define D2_QWC                  (*(volatile u32 *)0x1000a020)
#define D2_TADR                 (*(volatile u32 *)0x1000a030)
#define D2_ASR0                 (*(volatile u32 *)0x1000a040)
#define D2_ASR1                 (*(volatile u32 *)0x1000a050)
#define D4_CHCR                 (*(volatile u32 *)0x1000b400)   /* to IPU */
#define D4_MADR                 (*(volatile u32 *)0x1000b410)
#define D4_QWC                  (*(volatile u32 *)0x1000b420)
#define D4_TADR                 (*(volatile u32 *)0x1000b430)
#define VIF1_STAT               (*(volatile u32 *)0x10003c00)
#define GS_CSR                  (*(volatile u64 *)0x12001000)
#define GS_BUSDIR               (*(volatile u64 *)0x12001040)

#define DMA_STR                 0x100           /* Dn_CHCR: running */
#define VIF1_STAT_FDR           0x800000        /* VIF1 reads from the GS */
#define GS_CSR_FINISH           2

/* DMA tag ids */
#define DMATAG_CNT              1
#define DMATAG_REF              3
#define DMATAG_END              7

#define GIF_IMAGE               2               /* GIF tag FLG */
#define DMA_QWC_MAX             0x7fc0          /* qwords per REF tag */

#define PSMCT32                 0
#define PSMCT16                 2
#define PSMT8                   0x13

#define PHYS(p)                 ((u32)(p) & 0x0fffffff)
#define UNCACHED                0x20000000

/* the qwords (0x20 B) */
typedef struct PacketBuffer {
    u8     *base;                   /* +0x00 the qwords (uncached: 0x20000000 | physical) */
    u8     *cur;                    /* +0x04 the next qword */
    s32     size;                   /* +0x08 qwords */
    u32    *cntTag;                 /* +0x0c the open DMA CNT tag */
    u32    *gifTag;                 /* +0x10 the open GIF A+D tag */
    s32     cntQwc;                 /* +0x14 the qwords after the open CNT tag */
    s32     gifLoops;               /* +0x18 the A+D pairs after the open GIF tag */
    s32     qwords;                 /* +0x1c tags and pairs written */
} PacketBuffer;

#define PB(p)                   ((PacketBuffer *)(p))

/* a level's upload as Build* write it, patched by Update* (9 qwords) */
typedef struct ImageUpload {
    u64     cnt[2];                 /* +0x00 DMA CNT tag */
    u64     adTag[2];               /* +0x10 GIF tag, A+D */
    u64     bitbltbuf[2];           /* +0x20 data, SCE_GS_BITBLTBUF */
    u64     trxreg[2];              /* +0x30 */
    u64     trxpos[2];              /* +0x40 */
    u64     trxdir[2];              /* +0x50 */
    u64     texflush[2];            /* +0x60 */
    u16     nloop : 15;             /* +0x70 GIF IMAGE tag: NLOOP */
    u16     eop : 1;                /*       EOP */
    u8      pad72[14];
    u16     qwc;                    /* +0x80 DMA REF tag to the texels */
    u16     pad82;
    u32     addr;                   /* +0x84 */
    u64     pad88;
} ImageUpload;

/* the CLUT's after the levels (8 qwords: no TEXFLUSH) */
typedef struct ClutUpload {
    u64     cnt[2];                 /* +0x00 */
    u64     adTag[2];               /* +0x10 */
    u64     bitbltbuf[2];           /* +0x20 */
    u64     trxreg[2];              /* +0x30 */
    u64     trxpos[2];              /* +0x40 */
    u64     trxdir[2];              /* +0x50 */
    u64     imageTag[2];            /* +0x60 */
    u32     ref;                    /* +0x70 DMA REF tag to the colours */
    u32     addr;                   /* +0x74 */
    u64     pad78;
} ClutUpload;

/* the IPU feed (4 B, PSXTextureMapManager's uploads) */
typedef struct UploadPackets {
    void   *packets;                /* +0x0 a PacketBuffer of 0x40 qwords */
} UploadPackets;

#define UPLOAD(t)               ((ImageUpload *)PB((t)->packets)->base)

/* --------------------------------------------------------------- TextureTransfer */

/* 0x00185000 (12 B) */
TextureTransfer *TextureTransfer_ctor(TextureTransfer *self)
{
    self->packets = NULL;
    return self;
}

/* 0x00185010 (92 B) a PacketBuffer of size qwords (uncached) */
TextureTransfer *TextureTransfer_Init(TextureTransfer *self, s32 size)
{
    void *mem = Mem_New(0x20, kFile, 34);

    if (mem != NULL)
        mem = (__typeof__(mem))PacketBuffer_ctor(mem, size, 1);
    self->packets = (__typeof__(self->packets))mem;
    return self;
}

/* 0x00185070 (96 B) */
TextureTransfer *TextureTransfer_dtor(TextureTransfer *self, short flag)
{
    if (self != NULL) {
        if (self->packets != NULL)
            PacketBuffer_dtor(self->packets, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001850d0 (688 B) the upload of an image (width x height, bpp bits per
   texel) to VRAM block dbp at dx, dy: whole, or with a pitch a row at a
   time (bytes from one row to the next) */
void TextureTransfer_BuildImage(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                s32 height, s32 dx, s32 dy, s32 psm, s32 bpp, s32 pitch)
{
    u32 ddbp = dbp;
    u32 ddx = dx;
    u32 ddy = dy;
    s32 tbw = (width + 63) >> 6;
    s32 qwc = width * height * bpp >> 7;
    u32 dpsm = psm;
    u32 dw = width;
    u32 rowQwc;
    s32 y;
    s32 row;

    PacketBuffer_Reset(self->packets);
    if (pitch == 0) {
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                           (u64)ddbp << 32 | (u64)(u32)tbw << 48 | (u64)dpsm << 56);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)dw | (u64)(u32)height << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)ddx << 32 | (u64)ddy << 48);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
        PacketBuffer_OpenImage(self->packets, qwc);
        PacketBuffer_Ref(self->packets, data, qwc);
    } else {
        y = 0;
        row = 0;
        rowQwc = (u32)(bpp * dw) >> 7;
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                           (u64)ddbp << 32 | (u64)(u32)tbw << 48 | (u64)dpsm << 56);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)dw | 1ULL << 32);
        for (; row < height; row++, y++) {
            PacketBuffer_OpenCnt(self->packets);
            PacketBuffer_OpenAD(self->packets, 0);
            PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS,
                               (u64)ddx << 32 | (u64)(ddy + y) << 48);
            PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
            PacketBuffer_OpenImage(self->packets, rowQwc);
            PacketBuffer_Ref(self->packets, (u8 *)data + row * pitch, rowQwc);
        }
    }
    PacketBuffer_Close(self->packets);
}

/* 0x00185380 (472 B) the upload of tex's level drawn, or (all) of its
   levels from it on, to VRAM from block dbp on (each level's tbp set) */
void TextureTransfer_BuildLevel(TextureTransfer *self, PSXTexMap *tex, s32 dbp, s32 psm,
                                s32 bpp, s32 all)
{
    u32 dpsm = psm;
    u32 ddbp = dbp;
    s32 i;
    TexLevel *lv;
    s32 end;
    s32 w;
    s32 h;
    s32 tbw;
    s32 qwc;

    PacketBuffer_Reset(self->packets);
    if (!all)
        end = tex->level + 1;
    else
        end = tex->levelCount;
    for (i = tex->level; i < end; i++) {
        lv = &tex->levels[i];
        lv->tbp = ddbp;
        w = lv->xferWidth;
        h = lv->xferHeight;
        tbw = lv->tbw;
        qwc = (u32)(bpp * (w * h)) >> 7;
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                           (u64)ddbp << 32 | (u64)(u32)tbw << 48 | (u64)dpsm << 56);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)w | (u64)(u32)h << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
        PacketBuffer_OpenImage(self->packets, qwc);
        PacketBuffer_Ref(self->packets, lv->data, qwc);
        ddbp += lv->blocks;
    }
    PacketBuffer_Close(self->packets);
}

/* the CLUT's upload to block cbp: 16x16 colours for PSMT8, else 8x2
   (inlined twice) */
static inline void BuildClut(TextureTransfer *self, u32 *clut, u64 cbp, s32 psm, s32 cpsm)
{
    s32 ch, cw = 8;
    u32 qwc;

    if (psm == PSMT8) {
        ch = 16;
        cw = ch;
    } else {
        ch = 2;
    }
    qwc = (u32)(cw * ch * 4) >> 4;
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                       (u64)(u32)cpsm << 56 | (cbp << 32 | (u64)1 << 48));
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)cw | (u64)(u32)ch << 32);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
    PacketBuffer_OpenImage(self->packets, qwc);
    PacketBuffer_Ref(self->packets, clut, qwc);
}

/* 0x00185560 (604 B) the upload of a palettized image (as PSMCT32 when bpp
   is 32: swizzled) and its CLUT */
void TextureTransfer_BuildClutImage(TextureTransfer *self, void *data, u32 *clut, s32 dbp,
                                    u32 cbp, s32 width, s32 height, s32 dx, s32 dy, s32 psm,
                                    s32 cpsm, s32 bpp, s32 tbw)
{
    s32 dpsm = psm;
    u32 ddbp = dbp;
    u32 dtbw = tbw;
    s32 qwc;

    if (bpp == 32)
        dpsm = PSMCT32;
    qwc = width * height * bpp >> 7;
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                       (u64)ddbp << 32 | (u64)dtbw << 48 | (u64)(u32)dpsm << 56);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)width | (u64)(u32)height << 32);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)(u32)dx << 32 | (u64)(u32)dy << 48);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_OpenImage(self->packets, qwc);
    PacketBuffer_Ref(self->packets, data, qwc);
    BuildClut(self, clut, cbp, psm, cpsm);                  /* inlined */
    PacketBuffer_Close(self->packets);
}

/* 0x001857c0 (832 B) BuildLevel for a palettized texture (swizzled levels
   as PSMCT32 at half the size), then its CLUT */
void TextureTransfer_BuildClutLevel(TextureTransfer *self, PSXTexMap *tex, u32 *clut, s32 dbp,
                                    u32 cbp, s32 psm, s32 cpsm, s32 all)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004975b8, guarded */
    u32       ddbp = dbp;
    s32       i;
    TexLevel *lv;
    s32       end, w, h, tbw, bpp, dpsm;
    u32       qwc;

    (void)s_unused;
    PacketBuffer_Reset(self->packets);
    end = (!all) ? tex->level + 1 : tex->levelCount;
    for (i = tex->level; i < end; i++) {
        lv = &tex->levels[i];
        tex->levels[i].tbp = ddbp;
        dpsm = psm;
        bpp = tex->bpp;
        if (BIT_OF(tex->levels[i].flags, 0, 2)) {
            w = lv->xferWidth / 2;
            h = lv->xferHeight / 2;
            tbw = lv->tbw / 2;
            dpsm = PSMCT32;
            bpp = 32;
        } else {
            w = lv->xferWidth;
            h = lv->xferHeight;
            tbw = lv->tbw;
        }
        qwc = (u32)(bpp * (w * h)) >> 7;
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                           (u64)ddbp << 32 | (u64)(u32)tbw << 48 | (u64)(u32)dpsm << 56);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)w | (u64)(u32)h << 32);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
        PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
        PacketBuffer_OpenImage(self->packets, qwc);
        PacketBuffer_Ref(self->packets, lv->data, qwc);
        ddbp += lv->blocks;
    }
    BuildClut(self, clut, cbp, psm, cpsm);                  /* inlined */
    PacketBuffer_Close(self->packets);
}

/* the image's size and texels patched into a built upload (inlined) */
static inline void PatchImage(ImageUpload *up, u32 qwc, const void *data)
{
    up->nloop = qwc;
    up->addr = (u32)data & ~0xf;
    up->qwc = qwc;
}

/* an ImageUpload seen from its BITBLTBUF (what the Update* loops patch, 0x90 B) */
typedef struct ImageUploadData {
    u64     bitbltbuf[2];           /* +0x00 */
    u64     trxreg[2];              /* +0x10 */
    u64     trxpos[2];              /* +0x20 */
    u64     trxdir[2];              /* +0x30 */
    u64     texflush[2];            /* +0x40 */
    u16     nloop : 15;             /* +0x50 */
    u16     eop : 1;
    u8      pad52[14];
    u16     qwc;                    /* +0x60 */
    u16     pad62;
    u32     addr;                   /* +0x64 */
    u64     pad68;
    u64     next[4];                /* +0x70 the next upload's CNT and GIF tags */
} ImageUploadData;

static inline void PatchImageData(ImageUploadData *up, u32 qwc, const void *data)
{
    up->nloop = qwc;
    up->addr = (u32)data & ~0xf;
    up->qwc = qwc;
}

/* 0x00185b00 (148 B) BuildImage's upload (whole) moved to block dbp, data,
   width x height */
void TextureTransfer_UpdateImage(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                 s32 height, s32 psm, s32 bpp)
{
    ImageUpload *up;
    s32 qwc;

    qwc = width * height * bpp >> 7;
    up = UPLOAD(self);
    up->bitbltbuf[0] = (u64)(s64)psm << 56 | ((u64)(s64)dbp << 32 | (u64)(u32)((width + 63) >> 6) << 48);
    up->trxreg[0] = (u64)(s64)width | (u64)(s64)height << 32;
    PatchImage(up, qwc, data);   /* inlined */
}

/* 0x00185ba0 (480 B) BuildLevel's upload moved to block dbp: the level
   drawn, or (all) each level from it on (their tbp set) */
void TextureTransfer_UpdateLevel(TextureTransfer *self, PSXTexMap *tex, s32 dbp, s32 psm,
                                 s32 all)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004975c0, guarded */
    ImageUpload *up;
    ImageUploadData *ud;
    TexLevel    *lv;
    s32          i, end, bpp, w, h, n;
    s32          qwc;

    (void)s_unused;
    if (all) {
        end = tex->levelCount;
        i = tex->level;
        for (ud = (ImageUploadData *)UPLOAD(self)->bitbltbuf; i < end; i++, ud++) {
            lv = &tex->levels[i];
            lv->tbp = dbp;
            w = lv->xferWidth;
            h = lv->xferHeight;
            bpp = tex->bpp;
            qwc = (u32)(bpp * (w * h)) >> 7;
            ud->bitbltbuf[0] = (u64)(u32)psm << 56 | ((u64)(u32)dbp << 32 | (u64)(u32)lv->tbw << 48);
            ud->trxreg[0] = (u64)(u32)w | (u64)(u32)h << 32;
            ud->nloop = qwc;
            ud->addr = (u32)lv->data & ~0xf;
            ud->qwc = qwc;
            dbp += lv->blocks;
        }
    } else {
        bpp = tex->bpp;
        lv = PSXTexMap_GetLevel(tex);
        w = lv->xferWidth;
        h = lv->xferHeight;
        qwc = (u32)(bpp * (n = w * h)) >> 7;
        up = UPLOAD(self);
        up->bitbltbuf[0] = (u64)(u32)psm << 56 | ((u64)(s64)dbp << 32 | (u64)(u32)lv->tbw << 48);
        up->trxreg[0] = (u64)(u32)w | (u64)(u32)h << 32;
        up->nloop = qwc;
        up->addr = (u32)lv->data & ~0xf;
        up->qwc = qwc;
    }
}

/* 0x00185d80 (208 B) BuildClutImage's upload moved to blocks dbp and cbp,
   data and clut */
void TextureTransfer_UpdateClutImage(TextureTransfer *self, void *data, u32 *clut, s32 dbp,
                                     s32 cbp, s32 width, s32 height, s32 psm, s32 cpsm,
                                     s32 bpp, s32 tbw)
{
    ImageUpload *up;
    ClutUpload  *cu;
    s32          qwc;
    u32          dtbw;

    dtbw = tbw;
    qwc = width * height * bpp >> 7;
    if (bpp == 32)
        psm = PSMCT32;
    up = UPLOAD(self);
    up->bitbltbuf[0] = (u64)(u32)psm << 56 | ((u64)(s64)dbp << 32 | (u64)(u32)dtbw << 48);
    up->trxreg[0] = (u64)(s64)width | (u64)(s64)height << 32;
    PatchImage(up, qwc, data);                              /* inlined */
    cu = (ClutUpload *)(up + 1);
    cu->bitbltbuf[0] = (u64)(s64)cpsm << 56 | ((u64)(s64)cbp << 32 | (u64)1 << 48);
    cu->addr = (u32)clut & ~0xf;
}

/* 0x00185e50 (836 B) BuildClutLevel's upload moved to blocks dbp and cbp */
void TextureTransfer_UpdateClutLevel(TextureTransfer *self, PSXTexMap *tex, u32 *clut, u32 dbp,
                                     s32 cbp, s32 psm, u32 cpsm, s32 all)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004975c8, guarded */
    ImageUpload *up;
    TexLevel    *lv;
    ImageUploadData *ud;
    ClutUpload  *cu;
    s32          i, end; u32          w; s32          h;
    __typeof__(h) rows;
    s32          tbw, dpsm, bpp;
    s32          qwc;

    (void)s_unused;
    if (all) {
        end = tex->levelCount;
        i = tex->level;
        for (ud = (ImageUploadData *)UPLOAD(self)->bitbltbuf; i < end; i++, ud++) {
            lv = &tex->levels[i];
            lv->tbp = dbp;
            bpp = tex->bpp;
            dpsm = psm;
            if (BIT_OF(lv->flags, 0, 2)) {
                w = lv->xferWidth / 2;
                h = lv->xferHeight / 2;
                tbw = lv->tbw / 2;
                dpsm = PSMCT32;
                bpp = 32;
            } else {
                w = lv->xferWidth;
                h = lv->xferHeight;
                tbw = lv->tbw;
            }
            qwc = (u32)(bpp * (w * (rows = h))) >> 7;
            ud->bitbltbuf[0] = (u64)(u32)dpsm << 56 | ((u64)(u32)dbp << 32 | (u64)(u32)tbw << 48);
            ud->trxreg[0] = (u64)(u32)w | (u64)(u32)h << 32;
            ud->nloop = qwc;
            ud->addr = (u32)lv->data & ~0xf;
            ud->qwc = qwc;
            dbp += lv->blocks;
        }
        cu = (ClutUpload *)((u8 *)ud - 0x20);    /* the CLUT upload after the last level */
        cu->bitbltbuf[0] = (u64)(s64)(s32)cpsm << 56 | ((u64)(s64)cbp << 32 | (u64)1 << 48);
        cu->addr = (u32)clut & ~0xf;
    } else {
        bpp = tex->bpp;
        lv = PSXTexMap_GetLevel(tex);
        if (BIT_OF(lv->flags, 0, 2)) {
            w = lv->xferWidth / 2;
            h = lv->xferHeight / 2;
            tbw = lv->tbw / 2;
            psm = PSMCT32;
            bpp = 32;
        } else {
            w = lv->xferWidth;
            h = lv->xferHeight;
            tbw = lv->tbw;
        }
        up = UPLOAD(self);
        qwc = (u32)(bpp * (w * h)) >> 7;
        up->bitbltbuf[0] = (u64)(u32)psm << 56 | ((u64)(s64)(s32)dbp << 32 | (u64)(u32)tbw << 48);
        up->trxreg[0] = (u64)(u32)w | (u64)(u32)h << 32;
        up->nloop = qwc;
        up->addr = (u32)lv->data & ~0xf;
        up->qwc = qwc;
        cu = (ClutUpload *)(up + 1);
        cu->bitbltbuf[0] = (u64)(s64)(s32)cpsm << 56 | ((u64)(s64)cbp << 32 | (u64)1 << 48);
        cu->addr = (u32)clut & ~0xf;
    }
}

/* 0x001861a0 (444 B) the upload of an image to block tbp at x, y, its
   texels in REF tags of at most DMA_QWC_MAX qwords */
#pragma global_optimizer off
void TextureTransfer_LoadImage(TextureTransfer *xfer, void *data, s32 tbp, s32 width, s32 height,
                               s32 x, s32 y, s32 psm, s32 bpp)
{
    u32 total = width * height * bpp >> 7;
    u32 done = 0;
    u32 n;

    PacketBuffer_Reset(xfer->packets);
    PacketBuffer_OpenCnt(xfer->packets);
    PacketBuffer_OpenAD(xfer->packets, 0);
    PacketBuffer_AddAD(xfer->packets, SCE_GS_BITBLTBUF,
                       (u64)(u32)tbp << 32 | (u64)(u32)(width >> 6) << 48 | (u64)(u32)psm << 56);
    PacketBuffer_AddAD(xfer->packets, SCE_GS_TRXREG, (u64)(u32)width | (u64)(u32)height << 32);
    PacketBuffer_AddAD(xfer->packets, SCE_GS_TRXPOS, (u64)(u32)x << 32 | (u64)(u32)y << 48);
    PacketBuffer_AddAD(xfer->packets, SCE_GS_TRXDIR, 0);
    PacketBuffer_AddAD(xfer->packets, SCE_GS_TEXFLUSH, 0);
    for (; done < total; done += n) {
        n = total - done;
        n = (n > DMA_QWC_MAX) ? DMA_QWC_MAX : n;
        PacketBuffer_OpenCnt(xfer->packets);
        PacketBuffer_OpenImage(xfer->packets, n);
        PacketBuffer_Ref(xfer->packets, (u8 *)data + done * 16, n);
    }
    PacketBuffer_Close(xfer->packets);
}
#pragma global_optimizer reset

/* 0x00186360 (452 B) the upload of a PSMCT16 image kept in columns 16
   texels wide, pitch rows each (height when 0), one column at a time */
#pragma opt_common_subs off
void TextureTransfer_BuildPacked16(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                   s32 height, s32 dx, s32 dy, s32 pitch)
{
    u32 qwc = (u32)(height * 32) >> 4;
    u32 ddbp = dbp;
    u32 ddx = dx;
    u32 ddy = dy;
    s32 tbw = width >> 6;
    s32 cols = width >> 4;
    s32 x, off, step;
    u32 uheight;

    uheight = height;
    if (pitch == 0)
        pitch = height;
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                       (u64)ddbp << 32 | (u64)(u32)tbw << 48 | (u64)PSMCT16 << 56);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)uheight << 32 | 16);
    step = (pitch >> 4) * 0x200;
    for (x = 0, off = 0; x < cols << 4; x += 16, off += step) {
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 0);
        {
            u32 px = ddx + x;

            PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)px << 32 | (u64)ddy << 48);
        }
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
        PacketBuffer_OpenImage(self->packets, qwc);
        PacketBuffer_Ref(self->packets, (u8 *)data + off, qwc);
    }
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_Close(self->packets);
}
#pragma opt_common_subs reset

/* 0x00186530 (468 B) BuildPacked16 for PSMCT32 */
#pragma opt_common_subs off
void TextureTransfer_BuildPacked32(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                   s32 height, s32 dx, s32 dy, s32 pitch)
{
    static u32 s_unused = 0xffffffff;                       /* 0x004975d0, guarded */
    u32 ddbp = dbp;
    u32 ddx = dx;
    u32 ddy = dy;
    s32 tbw = width >> 6;
    u32 uheight = height;
    u32 qwc = (u32)(height * 64) >> 4;
    s32 cols = width >> 4;
    s32 x, off, step;

    (void)s_unused;
    if (pitch == 0)
        pitch = height;
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF, (u64)ddbp << 32 | (u64)(u32)tbw << 48);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)uheight << 32 | 16);
    step = (pitch >> 4) * 0x400;
    for (x = 0, off = 0; x < cols << 4; x += 16, off += step) {
        PacketBuffer_OpenCnt(self->packets);
        PacketBuffer_OpenAD(self->packets, 0);
        {
            u32 px = ddx + x;

            PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)px << 32 | (u64)ddy << 48);
        }
        PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
        PacketBuffer_OpenImage(self->packets, qwc);
        PacketBuffer_Ref(self->packets, (u8 *)data + off, qwc);
    }
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_Close(self->packets);
}
#pragma opt_common_subs reset

/* 0x00186710 (532 B) the upload of 32-bit pixels to the frame buffer shown
   (640 wide) at x, y: whole, or with a stride (bytes) width / 16 qwords a
   row */
#pragma global_optimizer off
void TextureTransfer_WriteVram(TextureTransfer *self, const void *src, s32 width, s32 height,
                               s32 x, s32 y, s32 stride)
{
    s32 fbp = PSXVideoCard_GetDisplayFbp(g_videoCard) << 5;
    u32 total = width * height * 4 >> 4;
    u32 done = 0;
    u32 n;
    s32 off;
    s32 rowQwc;

    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                       (u64)(u32)fbp << 32 | 10ULL << 48);  /* 640 wide, PSMCT32 */
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(u32)width | (u64)(u32)height << 32);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)(u32)x << 32 | (u64)(u32)y << 48);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 0);
    rowQwc = width >> 4;
    if (stride == 0) {
        for (; done < total; done += n) {
            n = total - done;
            n = (n > DMA_QWC_MAX) ? DMA_QWC_MAX : n;
            PacketBuffer_OpenCnt(self->packets);
            PacketBuffer_OpenImage(self->packets, n);
            PacketBuffer_Ref(self->packets, (const u8 *)src + done * 16, n);
        }
    } else {
        for (off = 0; done < total; done += rowQwc, off += stride) {
            PacketBuffer_OpenCnt(self->packets);
            PacketBuffer_OpenImage(self->packets, rowQwc);
            PacketBuffer_Ref(self->packets, (const u8 *)src + off, rowQwc);
        }
    }
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_TEXFLUSH, 0);
    PacketBuffer_Close(self->packets);
}
#pragma global_optimizer reset

/* 0x00186930 (876 B) a movie frame shown (PSXMpegVideo, 0x0018aa78): the
   prebuilt upload sends it into the Z buffer's VRAM (640 wide), the draw
   packet draws it from there as a sprite at x, y, scaled, with the alpha
   blend a, b, c, d, fix; with a camera the Z buffer is cleared after it
   (and the frame's rectangle to z, when not 0). Not a method: arg0, arg1
   and arg6 are unused */
void TextureTransfer_ShowFrame(void *arg0, void *arg1, s32 width, s32 height, s32 x, s32 y,
                               s32 arg6, void *upload, u64 *bitbltbuf, void *draw,
                               u64 *alpha, u64 *xyz0, u64 *xyz1, u8 a, u8 b, u8 c, u8 d, u8 fix,
                               float scaleX, float scaleY, float z)
{
    s32 rect[4];
    s32 view[4];
    s32 ox, oy, w, h;

    RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    PacketBuffer_SetAD(upload, bitbltbuf, SCE_GS_BITBLTBUF,
                       (u64)(u32)(PSXVideoCard_GetZbp(g_videoCard) << 5) << 32 | (u64)0xa0000 << 32);
    PacketBuffer_Send(upload, 1, 1);
    RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    if (g_renderer->camera != NULL) {
        Camera_GetViewportRect(g_renderer->camera, view);
        ox = (s32)((2048.0f - (float)(view[2] - view[0]) * 0.5f) - (float)view[0]) << 4;
        oy = (s32)((2048.0f - (float)(view[3] - view[1]) * 0.5f) - (float)view[1]) << 4;
    } else {
        ox = (2048 - 320) << 4;
        oy = (2048 - 224) << 4;
    }
    w = (s32)((float)width * scaleX);
    h = (s32)((float)height * scaleY);
    if (width != 640 && height != 448) {
        w = (s32)(float)w;
        h = (s32)(float)h;
    }
    rect[0] = ox + x * 16;
    rect[1] = oy + y * 16;
    rect[2] = ox + (x + w) * 16;
    rect[3] = oy + (y + h) * 16;
    PacketBuffer_SetAD(draw, alpha, SCE_GS_ALPHA_1,
                       (u64)a | (u64)b << 2 | (u64)c << 4 | (u64)d << 6 | (u64)fix << 32);
    PacketBuffer_SetAD(draw, xyz0, SCE_GS_XYZ2, (u64)(s64)rect[0] | (u64)(s64)rect[1] << 16);
    PacketBuffer_SetAD(draw, xyz1, SCE_GS_XYZ2, (u64)(s64)rect[2] | (u64)(s64)rect[3] << 16);
    PacketBuffer_Send(draw, 1, 1);
    if (g_renderer->camera != NULL) {
        PSXVideoCard_ClearView(g_videoCard, 0.0f, NULL, 0, 2);
        if (z != 0.0f) {
            rect[0] = x;
            rect[1] = y;
            rect[2] = rect[0] + w;
            rect[3] = rect[1] + h;
            PSXVideoCard_ClearView(g_videoCard, z, rect, 0, 2);
        }
    }
}

/* the readback of width x height pixels at x, y of the buffer at block sbp
   (bufWidth pixels wide) sent to the GS, waited for (inlined twice) */
static inline void StartRead(TextureTransfer *self, s32 sbp, s32 bufWidth, s32 width, s32 height,
                      s32 x, s32 y, u32 psm)
{
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                       (u64)(s64)sbp | (u64)(u32)(bufWidth >> 6) << 16 | (u64)psm << 24);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(s64)width | (u64)(s64)height << 32);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)(s64)x | (u64)(s64)y << 16);
    PacketBuffer_AddAD(self->packets, SCE_GS_FINISH, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 1);    /* local to host */
    PacketBuffer_Close(self->packets);
    GS_CSR = GS_CSR_FINISH;
    PacketBuffer_Send(self->packets, 1, 1);
    while (!(GS_CSR & GS_CSR_FINISH))
        ;
}

/* 0x00186ca0 (508 B) a readback into dst (bytes per pixel), waited for
   (the DMA idle before and after) */
void TextureTransfer_ReadVramSync(TextureTransfer *self, void *dst, s32 sbp, s32 bufWidth,
                                  s32 width, s32 height, s32 x, s32 y, u32 psm, s32 bytes)
{
    s32 qwc = width * height * bytes >> 4;

    PSXRenderTarget_WaitDma(1, 3);
    StartRead(self, sbp, bufWidth, width, height, x, y, psm);   /* inlined */
    PSXRenderTarget_WaitDma(1, 1);
    VIF1_STAT = VIF1_STAT_FDR;
    GS_BUSDIR = 1;
    D1_QWC = qwc;
    D1_MADR = PHYS(dst);
    D1_CHCR = DMA_STR;                                      /* normal, to memory */
    PSXRenderTarget_WaitDma(1, 1);
    VIF1_STAT = 0;
    GS_BUSDIR = 0;
}

/* StartRead with the buffer width already in 64-pixel units (inlined) */
static inline void StartReadBw(TextureTransfer *self, s32 sbp, s32 bw, s32 width, s32 height,
                               s32 x, s32 y, u32 psm)
{
    PacketBuffer_Reset(self->packets);
    PacketBuffer_OpenCnt(self->packets);
    PacketBuffer_OpenAD(self->packets, 1);
    PacketBuffer_AddAD(self->packets, SCE_GS_BITBLTBUF,
                       (u64)(s64)sbp | (u64)(u32)bw << 16 | (u64)psm << 24);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXREG, (u64)(s64)width | (u64)(s64)height << 32);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXPOS, (u64)(s64)x | (u64)(s64)y << 16);
    PacketBuffer_AddAD(self->packets, SCE_GS_FINISH, 0);
    PacketBuffer_AddAD(self->packets, SCE_GS_TRXDIR, 1);    /* local to host */
    PacketBuffer_Close(self->packets);
    GS_CSR = GS_CSR_FINISH;
    PacketBuffer_Send(self->packets, 1, 1);
    while (!(GS_CSR & GS_CSR_FINISH))
        ;
}

/* 0x00186ea0 (620 B) a readback into dst started (2 or 4 bytes a pixel by
   psm); PSXTextureMapManager's VIF1 handler finishes it */
void TextureTransfer_ReadVram(TextureTransfer *self, void *dst, s32 sbp, s32 bufWidth,
                              s32 width, s32 height, s32 x, s32 y, u32 psm)
{
    s32 bw = bufWidth >> 6;
    s32 fmt = psm;
    s32 bytes, qwc;

    switch (fmt) {
    case PSMCT32:
    case 1:
    case 0x30:
    case 0x31:                                  /* PSMCT24, PSMZ32, PSMZ24 */
        bytes = 4;
        break;
    case PSMCT16:
    case 0xa:
    case 0x32:
    case 0x3a:                                  /* PSMCT16S, PSMZ16, PSMZ16S */
        bytes = 2;
        break;
    }
    qwc = width * height * bytes >> 4;
    while (D2_CHCR & DMA_STR)
        ;
    StartReadBw(self, sbp, bw, width, height, x, y, fmt);   /* inlined */
    while (D1_CHCR & DMA_STR)
        ;
    VIF1_STAT = VIF1_STAT_FDR;
    GS_BUSDIR = 1;
    D1_QWC = qwc;
    D1_MADR = PHYS(dst);
    D1_CHCR = DMA_STR;
}

/* 0x00187110 (12 B) the upload sent over GIF */
void TextureTransfer_Send(TextureTransfer *self, s32 wait)
{
    PacketBuffer_Send(self->packets, wait, 1);
}

/* --------------------------------------------------------------- UploadPackets */

/* 0x00187120 (80 B) */
void *UploadPackets_ctor(void *self)
{
    void *mem = Mem_New(0x20, kFile, 1490);

    if (mem != NULL)
        mem = (__typeof__(mem))PacketBuffer_ctor(mem, 0x40, 1);
    ((UploadPackets *)self)->packets = (__typeof__(((UploadPackets *)self)->packets))mem;
    return self;
}

/* 0x00187170 (96 B) */
void *UploadPackets_dtor(void *self, short flag)
{
    if (self != NULL) {
        if (((UploadPackets *)self)->packets != NULL)
            PacketBuffer_dtor(((UploadPackets *)self)->packets, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001871d0 (144 B) a REF tag to size bytes (at most 0x40000; a qword
   more than they take) and the END tag */
void UploadPackets_SetData(UploadPackets *up, const void *data, s32 size)
{

    PacketBuffer_Reset(up->packets);
    size = (!(size < 0x40000)) ? 0x40000 : size;
    PacketBuffer_AddRef(up->packets, data, (size + 16 - size % 16) >> 4);
    PacketBuffer_Close(up->packets);
}

/* 0x00187260 (8 B) the packet sent to the IPU */
void UploadPackets_SendIpu(void *self, s32 wait)
{
    PacketBuffer_SendIpu(((UploadPackets *)self)->packets, wait);
}

/* --------------------------------------------------------------- PacketBuffer */

/* 0x00187270 (192 B) size qwords (rounded up to 8), zeroed; uncached: used
   through the uncached mirror (the cache written back first) */
void *PacketBuffer_ctor(void *self, s32 size, s32 uncached)
{
    s32           n = (size + 7) / 8;
    s32           bytes;
    u8           *mem;

    size = n * 8;
    bytes = size * 16;
    mem = (u8 *)Mem_AllocAligned(0x40, bytes, kFile, 1545);
    if (uncached) {
        PB(self)->base = (u8 *)(PHYS(mem) | UNCACHED);
        FlushCache(0);
    } else {
        PB(self)->base = mem;
    }
    memset(PB(self)->base, 0, bytes);
    PB(self)->size = size;
    PacketBuffer_Reset(PB(self));
    return self;
}

/* 0x00187330 (108 B) */
void *PacketBuffer_dtor(void *self, short flag)
{
    PacketBuffer *pb = PB(self);

    if (pb != NULL) {
        if (pb->base != NULL)
            Mem_Free((void *)PHYS(pb->base), kFile, 1569);
        if (flag > 0)
            Mem_Delete(pb);
    }
    return self;
}

/* 0x001873a0 (32 B) */
void PacketBuffer_Reset(void *self)
{
    PacketBuffer *pb = PB(self);

    pb->cur = pb->base;
    pb->cntTag = NULL;
    pb->gifTag = NULL;
    pb->cntQwc = 0;
    pb->gifLoops = 0;
    pb->qwords = 0;
}

/* the open CNT tag's QWC filled in (inlined) */
static inline void CloseCnt(PacketBuffer *pb)
{
    if (pb->cntTag != NULL) {
        *pb->cntTag |= pb->cntQwc;
        pb->cntQwc = 0;
        pb->cntTag = NULL;
    }
}

/* the open A+D tag's NLOOP filled in (inlined) */
static inline void CloseGif(PacketBuffer *pb)
{
    if (pb->gifTag != NULL) {
        *pb->gifTag |= pb->gifLoops;
        pb->gifLoops = 0;
        pb->gifTag = NULL;
    }
}

/* 0x00187760 (92 B) a DMA tag (inline, out of line) */
void PacketBuffer_DmaTag(PacketBuffer *pb, s32 spr, const void *addr, s32 irq, s32 id,
                                s32 pce, s32 qwc)
{
    ((u32 *)pb->cur)[0] = irq << 31 | (id << 28 | (qwc | pce << 26));
    ((u32 *)pb->cur)[1] = ((u32)addr & ~0xf) | spr << 31;
    ((u64 *)pb->cur)[1] = 0;
    pb->cur += 16;
    pb->qwords++;
}

/* 0x001877c0 (88 B) a GIF tag (inline, out of line) */
void PacketBuffer_GifTag(PacketBuffer *pb, u64 regs, s32 nreg, s32 flg, s32 prim,
                                s32 pre, s32 eop, s32 nloop)
{
    ((u32 *)pb->cur)[0] = nloop | eop << 15;
    ((u32 *)pb->cur)[1] = nreg << 28 | (flg << 26 | (pre << 14 | prim << 15));
    ((u64 *)pb->cur)[1] = regs;
    pb->cur += 16;
    pb->qwords++;
}

/* 0x00187820 (52 B) an A+D pair (inline, out of line); where it went */
u64 *PacketBuffer_PutAD(PacketBuffer *pb, s32 reg, u64 value)
{
    u64 *slot = (u64 *)pb->cur;

    slot[0] = value;
    ((u64 *)pb->cur)[1] = (u32)reg;
    pb->cur += 16;
    pb->qwords++;
    return slot;
}

/* 0x00187860 (20 B) an A+D pair written over (inline, out of line) */
void PacketBuffer_WriteAD(PacketBuffer *pb, u64 *slot, s32 reg, u64 value)
{
    (void)pb;
    slot[0] = value;
    slot[1] = (u32)reg;
}

/* 0x001873c0 (108 B) a DMA CNT tag opened (the open tags closed) */
void PacketBuffer_OpenCnt(void *self)
{
    PacketBuffer *pb = PB(self);

    CloseCnt(pb);                                           /* inlined */
    CloseGif(pb);                                           /* inlined */
    pb->cntTag = (u32 *)pb->cur;
    PacketBuffer_DmaTag(pb, 0, NULL, 0, DMATAG_CNT, 0, 0);
}

/* 0x00187430 (132 B) a GIF A+D tag opened */
void PacketBuffer_OpenAD(void *self, s32 eop)
{
    PacketBuffer *pb = PB(self);
    s32 e = 0;

    if (eop != 0)
        e = 1;
    CloseGif(pb);                                           /* inlined */
    pb->gifTag = (u32 *)pb->cur;
    PacketBuffer_GifTag(pb, GIF_REG_AD, 1, GIF_PACKED, 0, 0, e, 0);
    pb->cntQwc++;
}

/* 0x001874c0 (60 B) an A+D pair; where it went (to be set again with
   PacketBuffer_SetAD) */
u64 *PacketBuffer_AddAD(void *self, s32 reg, u64 value)
{
    PacketBuffer *pb = PB(self);
    u64          *slot;

    slot = PacketBuffer_PutAD(pb, reg, value);
    pb->cntQwc++;
    pb->gifLoops++;
    return slot;
}

/* 0x00187500 (8 B) an A+D pair of a built packet changed */
void PacketBuffer_SetAD(void *pb, u64 *slot, s32 reg, u64 value)
{
    PacketBuffer_WriteAD(PB(pb), slot, reg, value);
}

/* 0x00187510 (112 B) a GIF IMAGE tag of qwc qwords (EOP) */
void PacketBuffer_OpenImage(void *self, s32 qwc)
{
    PacketBuffer *pb = PB(self);

    CloseGif(pb);                                           /* inlined */
    PacketBuffer_GifTag(pb, 0, 0, GIF_IMAGE, 0, 0, 1, qwc);
    pb->cntQwc++;
}

/* 0x00187580 (64 B) a DMA REF tag to qwc qwords at data (the A+D tag
   closed) */
void PacketBuffer_Ref(void *self, const void *data, s32 qwc)
{
    PacketBuffer *pb = PB(self);

    CloseGif(pb);                                           /* inlined */
    PacketBuffer_DmaTag(pb, 0, data, 0, DMATAG_REF, 0, qwc);
}

/* 0x001875c0 (32 B) */
void PacketBuffer_AddRef(void *self, const void *data, s32 qwc)
{
    PacketBuffer_DmaTag(PB(self), 0, data, 0, DMATAG_REF, 0, qwc);
}

/* 0x001875e0 (100 B) the open tags closed, the END tag */
void PacketBuffer_Close(void *self)
{
    PacketBuffer *pb = PB(self);

    CloseCnt(pb);                                           /* inlined */
    CloseGif(pb);                                           /* inlined */
    PacketBuffer_DmaTag(pb, 0, NULL, 0, DMATAG_END, 0, 0);
}

/* 0x00187650 (144 B) the chain run on DMA channel 2 (GIF), waited for
   with wait */
void PacketBuffer_Send(void *self, s32 wait, s32 unused)
{
    PacketBuffer *pb = PB(self);

    (void)unused;
    while (D2_CHCR & DMA_STR)
        ;
    D2_MADR = 0;
    D2_ASR0 = 0;
    D2_ASR1 = 0;
    D2_TADR = PHYS(pb->base);
    D2_QWC = 0;
    D2_CHCR = 0x104;                                        /* chain, STR */
    if (wait) {
        while (D2_CHCR & DMA_STR)
            ;
    }
}

/* 0x001876e0 (128 B) the chain run on DMA channel 4 (to the IPU) */
void PacketBuffer_SendIpu(void *self, s32 wait)
{
    PacketBuffer *pb = PB(self);

    while (D4_CHCR & DMA_STR)
        ;
    D4_MADR = 0;
    D4_TADR = PHYS(pb->base);
    D4_QWC = 0;
    D4_CHCR = 0x104;
    if (wait) {
        while (D4_CHCR & DMA_STR)
            ;
    }
}
