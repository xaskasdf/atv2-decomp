/* psx_render.h - shared declarations for the curated PSX render TUs
 * (PSXSurfaceMaterial.cpp, PSXSurfaceShader.cpp, PSXSurfaceGeometry.cpp).
 *
 * Kept outside include/classes/ so organize_readable does not treat it as a
 * class layout. GS/VIF/GIF names follow the SCE SDK 3.0.3 eestruct.h.
 * Offsets are verified with offsetof assertions under ee-g++ (EE ABI).
 */
#ifndef CURATED_PSX_RENDER_H
#define CURATED_PSX_RENDER_H

#include "curated/vcall.h"
#include "types.h"
#include "curated/game_object.h"              /* ContainerList */

/* types.h defines the C-style NULL ((void *)0), which C++ cannot assign to
   typed pointers */
#ifdef __cplusplus
#undef NULL
#define NULL 0
#endif

/* ---------------------------------------------------------------- GS / VIF */

#define SCE_GS_PRIM         0x00
#define SCE_GS_RGBAQ        0x01
#define SCE_GS_UV           0x03
#define SCE_GS_XYZF2        0x04
#define SCE_GS_XYZ2         0x05
#define SCE_GS_TEX0_1       0x06
#define SCE_GS_CLAMP_1      0x08
#define SCE_GS_TEX1_1       0x14
#define SCE_GS_TEX1_2       0x15
#define SCE_GS_XYOFFSET_1   0x18
#define SCE_GS_XYOFFSET_2   0x19
#define SCE_GS_MIPTBP1_1    0x34
#define SCE_GS_MIPTBP2_1    0x36
#define SCE_GS_TEXA         0x3b
#define SCE_GS_PRMODECONT   0x1a
#define SCE_GS_FOGCOL       0x3d
#define SCE_GS_TEXFLUSH     0x3f
#define SCE_GS_SCISSOR_1    0x40
#define SCE_GS_SCISSOR_2    0x41
#define SCE_GS_ALPHA_1      0x42
#define SCE_GS_DTHE         0x45
#define SCE_GS_COLCLAMP     0x46
#define SCE_GS_TEST_1       0x47
#define SCE_GS_FRAME_1      0x4c
#define SCE_GS_FRAME_2      0x4d
#define SCE_GS_ZBUF_1       0x4e
#define SCE_GS_ZBUF_2       0x4f
#define SCE_GS_BITBLTBUF    0x50
#define SCE_GS_TRXPOS       0x51
#define SCE_GS_TRXREG       0x52
#define SCE_GS_TRXDIR       0x53
#define SCE_GS_FINISH       0x61
#define SCE_GS_NOP          0x7f

#define GS_PRIM_SPRITE      6

#define GIF_PACKED          0
#define GIF_REG_RGBAQ       0x1
#define GIF_REG_ST          0x2
#define GIF_REG_XYZF2       0x4
#define GIF_REG_XYZ2        0x5
#define GIF_REG_AD          0xe
#define GIF_REG_NOP         0xf

/* SCE_GIF_SET_TAG layout; nreg 0 means 16 registers */
#define GIFTAG(nloop, eop, pre, prim, flg, nreg)                        \
    ((u64)(nloop) | ((u64)(eop) << 15) | ((u64)(pre) << 46) |           \
     ((u64)(prim) << 47) | ((u64)(flg) << 58) | ((u64)(nreg) << 60))

/* REGS field with n consecutive A+D descriptors */
#define GIF_REGS_AD(n)      (0xeeeeeeeeeeeeeeeeULL >> (64 - 4 * (n)))

#define VIF_OFFSET(o)               (0x02000000 | (o))
#define VIF_BASE(b)                 (0x03000000 | (b))
#define VIF_FLUSHE                  0x10000000
#define VIF_FLUSH                   0x11000000
#define VIF_FLUSHA                  0x13000000
#define VIF_MSCAL(a)                (0x14000000 | (a))
/* UNPACK V4-32, FLG set (address relative to VU1 TOPS) */
#define VIF_UNPACK_V4_32(num, addr) (0x6c000000 | ((num) << 16) | 0x8000 | (addr))

/* DMA source-chain tag IDs (bits 28-30 of the tag, as stored in byte 3) */
#define DMA_ID_REF          0x30
#define DMA_ID_CALL         0x50
#define DMA_ID_RET          0x60
#define DMA_ID_END          0x70

/* GS FRAME_n.FBP / ZBUF_n.ZBP occupy the low 9 bits */
#define GS_PAGE_MASK        0x1ffULL

/* VRAM block (64-word units) of the shared render-target texture; its
   FRAME page is 0x3480 / 32 = 0x1a4 */
#define RENDER_TARGET_TBP   0x3480
#define RENDER_TARGET_FBP   0x1a4

typedef struct DmaTag {             /* 16 B, header of every packet */
    u16   qwc;                      /* +0x0 payload quadwords */
    u8    pad2;                     /* +0x2 */
    u8    id;                       /* +0x3 DMA_ID_* */
    void *addr;                     /* +0x4 */
    u32   vif[2];                   /* +0x8 */
} DmaTag;

#define INIT_DMA_TAG(tag, nqw, tagId, address)                          \
    do {                                                                \
        (tag)->qwc = (nqw);                                             \
        (tag)->pad2 = 0;                                                \
        (tag)->id = (tagId);                                            \
        (tag)->addr = (address);                                        \
        (tag)->vif[0] = 0;                                              \
        (tag)->vif[1] = 0;                                              \
    } while (0)

/* REF tag pointing at the payload that follows it */
#define INIT_REF_TAG(tag, nqw)  INIT_DMA_TAG(tag, nqw, DMA_ID_REF, (tag) + 1)

/* the tag set by the engine's inline: every field a parameter. A caller that passes a tag
   read from memory and `tag + 1` builds the address in the count's register and the id in
   the first scratch one, where the macro's `(tag) + 1` does the reverse */
static inline void DmaTag_Set(DmaTag *tag, u32 qwc, u32 id, DmaTag *next)
{
    tag->qwc = qwc;
    tag->pad2 = 0;
    tag->id = id;
    tag->addr = next;
    tag->vif[0] = 0;
    tag->vif[1] = 0;
}

/* the GIF tag (sceGifTag) */
typedef struct GifTag {
    u64         NLOOP : 15;
    u64         EOP   : 1;
    u64         pad16 : 30;
    u64         PRE   : 1;
    u64         PRIM  : 11;
    u64         FLG   : 2;
    u64         NREG  : 4;
    u64         REGS0 : 4;
    u64         REGS1 : 4;
    u64         REGS2 : 4;
    u64         REGS3 : 4;
    u64         REGS4 : 4;
    u64         REGS5 : 4;
    u64         REGS6 : 4;
    u64         REGS7 : 4;
    u64         REGS8 : 4;
    u64         REGS9 : 4;
    u64         REGS10 : 4;
    u64         REGS11 : 4;
    u64         REGS12 : 4;
    u64         REGS13 : 4;
    u64         REGS14 : 4;
    u64         REGS15 : 4;
} GifTag;

/* a GIF tag cleared with one `sq` before its fields are set */
typedef unsigned int GifQword __attribute__((mode(TI)));
#define GIFTAG_CLEAR(gif)   (*(GifQword *)(gif) = 0)
typedef struct Qword { u32 w[4]; } __attribute__((aligned(16))) Qword;
typedef struct Mat44 { Qword row[4]; } Mat44;

/* a 4x4 matrix copied by the engine's asm inline: four quadwords through fixed registers
   (lq at / v0 / v1 / a0, then four sq); the operands' constant offsets fold into the loads
   and stores, and the registers it names are lost to the code around it */
#ifdef __MWERKS__
static inline void Mat44_CopyQ(void *dst, const void *src)
{
    asm {
        lq $at, 0(src)
        lq $v0, 16(src)
        lq $v1, 32(src)
        lq $a0, 48(src)
        sq $at, 0(dst)
        sq $v0, 16(dst)
        sq $v1, 32(dst)
        sq $a0, 48(dst)
    }
}
#else
#define Mat44_CopyQ(dst, src)   __builtin_memcpy((dst), (src), 64)
#endif

/* ------------------------------------------------------- engine-side types */

/* String-keyed resource table (materials, texture maps, VU1 microprograms):
   the engine's StringTable (vtable 0x4546e0 : BaseObject, 0x28 B; TU
   StringTable.cpp), called NamedTable here. An entry's id is its index. */
typedef struct NamedEntry {
    const char *name;               /* +0x0 */
    void       *object;             /* +0x4 the value Add (NAMEDTABLE_LOAD) gave */
    u32         data;               /* +0x8 Acquire's */
    s32         refCount;           /* +0xc */
} NamedEntry;

typedef struct NamedTable {
    u8          pad0[8];
    void      **vtbl;               /* +0x08 slot +0x1c: Acquire(this, id, data) */
    u8          pad0c[4];
    s32         count;              /* +0x10 */
    s32         capacity;           /* +0x14 Add's; LoadWords sets it to count */
    char       *text;               /* +0x18 LoadWords' file, its words NUL-ended */
    NamedEntry *entries;            /* +0x1c */
    NamedEntry *defaults;           /* +0x20 copied over the words LoadWords reads that
                                       match (their names freed with the table) */
    s32         defaultCount;       /* +0x24 */
    u8          generation;         /* +0x28 bumped when entries change (material table) */
} NamedTable;

/* NamedTable vtable offsets (from the vptr at +0x08) */
#define NT_SLOT_LOAD_WORDS      0x18    /* 4 (const char *file): the entries from a file */
#define NT_SLOT_ACQUIRE         0x1c    /* 5 (id, data) */
#define NT_SLOT_ADD_REF         0x20    /* 6 (id) */
#define NT_SLOT_ADD             0x24    /* 7 (name, value): the id */

typedef struct Camera Camera;
#define CAM_MAT(cam, off)   ((Mat44 *)((u8 *)(cam) + (off)))
#define CAM_F32(cam, off)   (*(float *)((u8 *)(cam) + (off)))
#define CAM_S32(cam, off)   (*(s32 *)((u8 *)(cam) + (off)))
#define CAM_U32(cam, off)   (*(u32 *)((u8 *)(cam) + (off)))

/* RenderTarget (vtable 0x452dc0, no base, 0x54 B; TU RenderTarget.cpp):
   what a frame is drawn into, from a camera. Slots 1-6, 8 and 10-12 are
   pure; PSXRenderTarget (vtable 0x452c70) implements them. */
typedef struct RenderTarget {
    Camera *camera;                 /* +0x00 the camera drawn from */
    s32     screenWidth;            /* +0x04 */
    s32     screenHeight;           /* +0x08 */
    s32     bufferCount;            /* +0x0c frame buffers (PSXRenderTarget: 2) */
    s32     bufferIndex;            /* +0x10 the one drawn into, 0 .. bufferCount-1 */
    s32     frameCount;             /* +0x14 */
    u8      pad18[8];
    s32     field_20;               /* +0x20 */
    float   field_24;               /* +0x24 PSXRenderTarget: 1 - 1/fogEnd */
    u32     fogColor;               /* +0x28 0x00RRGGBB */
    s32     field_2c;               /* +0x2c */
    s32     field_30[4];            /* +0x30 */
    s32     statB;                  /* +0x40 */
    s32     statA;                  /* +0x44 */
    float   fogStart;               /* +0x48 */
    float   fogEnd;                 /* +0x4c */
    void  **vptr;                   /* +0x50 */
} RenderTarget;

/* RenderTarget vtable slots (byte offsets) */
#define RT_SLOT_SYNC            0x24    /* 7 (this, int): waits for the frame (RENDERER_SYNC) */
#define RT_SLOT_WAIT_DMA        0x28    /* 8 (this): PSXRenderTarget waits for the DMA */
#define RT_SLOT_SUPPORTS_FORMAT 0x34    /* 11 (this, TEXFMT_*): 8, 555, 1555, 888, 8888 */
#define RT_SLOT_SET_VIEWPORT    0x38    /* 12 (this, rect) */
#define RT_SLOT_SET_FOG_RANGE   0x3c    /* 13 (this, start, end) */

/* a DMA chain the renderer builds (two, flipped each frame) */
typedef struct DmaChain {
    DmaTag *head;                   /* +0x0 */
    DmaTag *tail;                   /* +0x4 the next tag */
    s32     count;                  /* +0x8 tags (at most 0x2000) */
} DmaChain;

/* a DMA list (TU DmaRenderItem.cpp, 0x30 B): VIF words built up in data,
   Close making the tag a REF to them; Begin/EndBlock bracket an UNPACK of
   V4 qwords to VU memory (mode 0: plain, 1: FLG; the address carried on
   from block to block) */
typedef struct DmaRenderItem {
    DmaTag      tag;                /* +0x00 the REF to data (Close) */
    u8          pad10[0x10];        /* +0x10 (cleared by Init) */
    u32        *data;               /* +0x20 the words (freed by the dtor) */
    s32         capacity;           /* +0x24 words (grown by 0x80) */
    s32         used;               /* +0x28 words */
    s32         mode;               /* +0x2c the UNPACKs' FLG (-1 before Init) */
} DmaRenderItem;

typedef struct DmaChan DmaChan;                 /* sceDmaChan (libdma): CHCR first */

/* Global render context at 0x00489038 (g_quadCtx2 in Gridbase/EnableOnSelect): the
   PSXRenderTarget (vtable 0x452c70, 0xdc B; TU PSXRenderTarget.cpp); its first
   0x54 B are a RenderTarget (vuConstZ is fogEnd) */
typedef struct Renderer {
    Camera *camera;                 /* +0x00 active camera */
    s32     screenWidth;            /* +0x04 640 */
    s32     screenHeight;           /* +0x08 448 */
    s32     bufferCount;            /* +0x0c 2 */
    u8      pad10[0x10];
    s32     format;                 /* +0x20 RenderTarget.field_20: the pixel format drawn,
                                       555 (slot 11 lists 8, 555, 1555, 888, 8888) */
    float   field_24;               /* +0x24 1 - 1/fogEnd */
    u32     fogColor;               /* +0x28 0x00RRGGBB, prologue fog default; the clear colour */
    s32     field_2c;               /* +0x2c Clear takes the Z buffer too */
    s32     field_30[4];            /* +0x30 */
    s32     statB;                  /* +0x40 */
    s32     statA;                  /* +0x44 */
    float   fogStart;               /* +0x48 50 */
    float   vuConstZ;               /* +0x4c fogEnd (300) -> VU1 0x021.z */
    void  **vtbl50;                 /* +0x50 slot +0x24: (this, 0) */
    s32     curChain;               /* +0x54 the chain being built: 1 chain1, 2 chain2 */
    s32     lastChain;              /* +0x58 the one built before, kicked at the flip */
    DmaChain chain2;                /* +0x5c */
    DmaChain chain1;                /* +0x68 */
    void   *lastProgram;            /* +0x74 the VU1 microprogram last added */
    ContainerList tweaks;           /* +0x78 PSXRenderQueueTweak *, emptied by slot 2 */
    s32     field_8c;               /* +0x8c */
    DmaRenderItem items;            /* +0x90 the VU1 kick list */
    float   vuConstW;               /* +0xc0 -> VU1 0x021.w */
    s32     dmaHang;                /* +0xc4 the paths that hung (1 VIF1, 2 GIF), for a while */
    DmaChan *dmaGif;                /* +0xc8 */
    DmaChan *dmaVif0;               /* +0xcc */
    DmaChan *dmaVif1;               /* +0xd0 */
    void   *packets;                /* +0xd4 a PacketBuffer (0x20 B, 0x00187270) */
    u8      flags;                  /* +0xd8 RT_ACTIVE */
    u8      padd9[3];
} Renderer;

#define RT_ACTIVE       0x01    /* the chains are flipped and kicked */

/* PSXSurfaceGeometry (vtable 0x454a30 : SurfaceGeometry 0x454b10) */
typedef struct PSXSurfaceGeometry {
    s32      materialId;            /* +0x00 g_materialTable id (SurfaceGeometry::Load) */
    void   **callback;              /* +0x04 { fn, arg } run after drawing */
    void   **vptr;                  /* +0x08 */
    u8       field_c;               /* +0x0c read from the stream */
    u8       layerScaleCount;       /* +0x0d entries of layerScale */
    u8       field_e;               /* +0x0e default 0xff, read from the stream */
    u8       flags;                 /* +0x0f bit0: owns packet */
    DmaTag  *packet;                /* +0x10 REF to the data, or CALL into stripChain */
    DmaTag  *stripChain;            /* +0x14 CALL/REF pairs ending in RET */
    s32      packetCount;           /* +0x18 0: send packet instead of packets[] */
    DmaTag **packets;               /* +0x1c */
    float    layerScale[2];         /* +0x20 LOD scale per texture layer */
    u16      statA;                 /* +0x28 summed into Renderer.statA */
    u16      statB;                 /* +0x2a summed into Renderer.statB */
} PSXSurfaceGeometry;

#ifndef CURATED_VEC4_DEFINED            /* shared with sound_emitters.h */
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#endif

/* ---------------------------------------------------------------- textures */

/* a mip level of a PSXTexMap (0x3c B, from +0xf8) */
typedef struct TexLevel {
    void   *data;                   /* +0x00 the texels; a 16-bit level read whole: the 16-byte
                                       tag before them */
    s32     width;                  /* +0x04 pixels */
    s32     tbw;                    /* +0x08 TEX0.TBW */
    s32     tw;                     /* +0x0c TEX0.TW (log2 width) */
    s32     height;                 /* +0x10 pixels */
    s32     th;                     /* +0x14 TEX0.TH (log2 height) */
    u8     *texels;                 /* +0x18 a 16-bit level read whole: its texels (data + 16) */
    s32     texelSize;              /* +0x1c their bytes */
    s32     buffer;                 /* +0x20 the texture cache buffer it is drawn from, -1 */
    u16     width16;                /* +0x24 */
    u8      pad26[2];
    s32     xferHeight;             /* +0x28 the size uploaded */
    s32     xferWidth;              /* +0x2c */
    s32     tbp;                    /* +0x30 VRAM block of this level */
    s32     blocks;                 /* +0x34 VRAM blocks (256 B) it takes */
    u8      flags;                  /* +0x38 TEXLEVEL_* */
    u8      pad39[3];
} TexLevel;

#define TEXLEVEL_PREBUILT   0x01    /* uploaded as it is (shared levels of a Clone) */
#define TEXLEVEL_PACKED     0x02    /* with TEXLEVEL_PREBUILT: the 16/32-bit packed upload */
#define TEXLEVEL_SWIZZLED   0x04    /* 8-bit texels rearranged for a PSMCT32 upload */

/* Pixel formats are stored as decimal-looking codes */
#define TEXFMT_4BIT         4       /* PSMT4 + CLUT */
#define TEXFMT_8BIT         8       /* PSMT8 + CLUT */
#define TEXFMT_565          0x235   /* 565  -> PSMCT16 */
#define TEXFMT_555          0x22b   /* 555  -> PSMCT16 */
#define TEXFMT_1555         0x613   /* 1555 -> PSMCT16 */
#define TEXFMT_888          0x378   /* 888  -> PSMCT24 */
#define TEXFMT_4444         0x115c  /* 4444 -> PSMCT32 */
#define TEXFMT_8888         0x22b8  /* 8888 -> PSMCT32 */

/* the GS upload of a texture level (PSXTextureTransfer.c, 4 B) */
typedef struct TextureTransfer {
    void       *packets;            /* +0x0 a PacketBuffer */
} TextureTransfer;

/* a colour table (vtable 0x455260 : BaseObject, 0x18 B; TU Clut.cpp):
   Clut4 (vtable 0x455240, 16 colours) or Clut8 (0x455220, 256); vtable
   slot +0x18 (4) reads the colours from a stream */
typedef struct Clut {
    u8          pad0[8];            /* BaseObject refCount */
    void      **vptr;               /* +0x08 */
    u8          pad0c[4];
    s32         count;              /* +0x10 16 or 256 */
    u32        *colors;             /* +0x14 RGBA */
} Clut;

/* the CLUT entry of an 8-bit texel: bits 3 and 4 swapped, as the GS stores
   256-colour CLUTs (PSXTexMap.cpp) */
extern const u8 g_clutIndex8[256];              /* 0x00404870 */

Clut *Clut_ctor(Clut *self);                                                    /* 0x001cdee0 */
Clut *Clut4_ctor(Clut *self);                                                   /* 0x001cdfa0 */
Clut *Clut8_ctor(Clut *self);                                                   /* 0x001ce040 */

/* a TGA image (Tgafile.cpp): the file header, then the buffers (0x128 B) */
typedef struct TgaImage {
    u8          idLength;           /* +0x00 */
    u8          colorMapType;       /* +0x01 */
    u8          imageType;          /* +0x02 2 raw, 10 RLE (truecolor) */
    u8          pad03;
    u16         colorMapStart;      /* +0x04 */
    u16         colorMapLength;     /* +0x06 */
    u8          colorMapDepth;      /* +0x08 */
    u8          pad09;
    s16         xOrigin;            /* +0x0a */
    s16         yOrigin;            /* +0x0c */
    s16         width;              /* +0x0e */
    s16         height;             /* +0x10 */
    u8          bpp;                /* +0x12 16, 24 or 32 */
    u8          descriptor;         /* +0x13 bit 5: top-down */
    u8         *pixels;             /* +0x14 */
    u32         pixelsSize;         /* +0x18 */
    char        name[0x104];        /* +0x1c */
    u8         *rowBuf;             /* +0x120 for the flip */
    u32         rowBufSize;         /* +0x124 */
} TgaImage;

/* PSXTexMap (vtable 0x452cb0 : TextureMap 0x453030 : BaseTextureMap 0x4530a0
   : BaseObject, 0x280 B; TU PSXTexMap.cpp): a texture of up to six mip
   levels with the GS transfers that upload them. TextureMap::GetImage (vt
   slot +0x18) returns it. */
typedef struct PSXTexMap {
    u8          pad0[8];            /* BaseObject refCount */
    void      **vtbl;               /* +0x08 */
    u8          pad0c[4];
    u32         flags;              /* +0x10 bit1 keep the mips, bit4 mipmapped */
    s32         width;              /* +0x14 */
    s32         height;             /* +0x18 */
    float       lodMin;             /* +0x1c 0 after ResetLod; the LOD used without a table */
    float       lodMax;             /* +0x20 FLT_MAX after ResetLod */
    u8          pad24[4];
    char        name[0x80];         /* +0x28 TextureMap: the file it came from */
    s32         field_a8;           /* +0xa8 */
    s32         field_ac;           /* +0xac */
    s32         minSize;            /* +0xb0 1; the mips stop at this width */
    s32         format;             /* +0xb4 TEXFMT_* (-1) */
    s32         levelCount;         /* +0xb8 */
    s32         field_bc;           /* +0xbc */
    u32         color;              /* +0xc0 */
    u8          padc4[4];
    s32         bpp;                /* +0xc8 bits per texel */
    s32         tbp;                /* +0xcc TEX0.TBP0 (the texture cache's) */
    s32         cbp;                /* +0xd0 TEX0.CBP (palettized formats) */
    s32         level;              /* +0xd4 the level drawn */
    s32         levelEnd;           /* +0xd8 one past the last level drawn (mipmapped) */
    u8          cacheFlags;         /* +0xdc TEXCACHE_* */
    u8          paddd[3];
    TextureTransfer xfer[6];        /* +0xe0 per level when mipmapped, else xfer[0] only */
    TexLevel    levels[6];          /* +0xf8 */
    s32         xferLod[6];         /* +0x260 the TEXCACHE_LOD_CHANGED a transfer was built with */
    Clut       *clut4;              /* +0x278 */
    Clut       *clut8;              /* +0x27c */
} PSXTexMap;

#define PSXTEXMAP_CALL(t, slot, T) VIRTUAL_CALL((t), vtbl, (slot), T)
#define PSXTEXMAP_SLOT_LOAD_PST     0x24    /* 7 (this, file, path, flags) */
#define PSXTEXMAP_SLOT_LOAD_LEVELS  0x28    /* 8 (this, file, w, h, minSize, srcFormat, size,
                                               format, flags, clut) */
#define PSXTEXMAP_SLOT_CREATE       0x2c    /* 9 (this, pixels, w, h, pitch, minSize, layout,
                                               format, flags, clut) */
#define PSXTEXMAP_SLOT_GET_PIXELS   0x48    /* 16 (this, level, pitch): level 0's texels */
#define PSXTEXMAP_SLOT_UNLOCK       0x4c    /* 17 (this, level): 1 */
#define PSXTEXMAP_SLOT_BUILD_MIPS   0x50    /* 18 (this, filter) */

#define TEXCACHE_16BIT      0x01    /* 16-bit levels read whole with their tags (.pst depth 2,
                                       formats 0x1f-0x24); TEXA needed */
#define TEXCACHE_SHARED     0x02    /* the levels' texels are another texture's */
#define TEXCACHE_LOD_CHANGED 0x04   /* lodMin and lodMax differ */
#define TEXCACHE_DIRECT     0x08    /* direct colour (no CLUT) */

typedef struct TextureMap {
    u8      pad0[8];
    void  **vtbl;                   /* +0x08 slot +0x18: GetImage(this, frame) */
    u8      pad0c[4];
    u32     flags;                  /* +0x10 TEXMAP_* */
    s32     width;                  /* +0x14 */
    s32     height;                 /* +0x18 */
    float   lodMin;                 /* +0x1c 0 after ResetLod */
    float   lodMax;                 /* +0x20 FLT_MAX after ResetLod */
    u8      pad24[4];
    s32     frameCount;             /* +0x28 animation frames (AnimTexMap's; TextureMap has
                                       its name there) */
    u8      pad2c[0x7c];
    struct TextureMap *next;        /* +0xa8 a texture group's list */
    struct TextureMap *prev;        /* +0xac */
} TextureMap;

/* frames are separate images: SurfaceMaterial gives each its own shader
   instance (inferred from SurfaceMaterial_AcquireShaderInstances) */
#define TEXMAP_FRAME_IMAGES 0x40

#define TEXTUREMAP_GETIMAGE(t, frame) \
    (VIRTUAL_CALL((t), vtbl, 0x18, PSXTexMap *(*)(TextureMap *, s32))((t), (frame)))

/* ------------------------------------------------------ shader descriptors */

struct PSXVertexAnimationData;
struct PSXPixelAnimationData;
struct PSXShaderDescriptor;

/* Animated texture map of one layer (0x1c B, SurfaceMaterial.cpp) */
typedef struct AnimatedMap {
    float framesPerSecond;          /* +0x00 */
    u8    flags;                    /* +0x04 ANIMMAP_* */
    u8    pad5[3];
    s32   loopOnEndToFrame;         /* +0x08 -1: loop to frame 0 */
    float frame;                    /* +0x0c current frame */
    s32   lastTimeMs;               /* +0x10 -1 until the first update */
    struct PSXShaderDescriptor *owner; /* +0x14 frame count comes from its texture */
    s32   animated;                 /* +0x18 nonzero: updated per frame, blocks sharing */
} AnimatedMap;

#define ANIMMAP_PINGPONG    0x01    /* animatedMapReverseLoopOnEnd */
#define ANIMMAP_LOOPING     0x02    /* animatedMapLooping */
#define ANIMMAP_BACKWARDS   0x04    /* currently playing backwards */
#define ANIMMAP_FINISHED    0x08

/* UV transform animator (0x3c B): scroll, rotate, scale/shear, frame steps */
typedef struct UVAnimator {
    float u, v;                     /* +0x00 current scroll offset (starts at the centre) */
    float uCenter, vCenter;         /* +0x08 u_center, v_center */
    float uShear, vShear;           /* +0x10 u_shear, v_shear */
    float uScale, vScale;           /* +0x18 u_scale, v_scale (default 1) */
    float angle;                    /* +0x20 angle, kept in [-pi, pi] */
    float uVelocity, vVelocity;     /* +0x24 u_velocity, v_velocity */
    float angularRate;              /* +0x2c uv_angular_rate */
    s32   frame;                    /* +0x30 */
    s32   frames;                   /* +0x34 uv_frames */
    u8    flags;                    /* +0x38 ANIMMAP_PINGPONG / _LOOPING / _BACKWARDS */
    u8    pad39[3];
} UVAnimator;

struct ShaderAnim;
typedef int (*ShaderAnimCallback)(void *arg, struct ShaderAnim *anim);

/* Animation state of a descriptor (0x24 B): texture frames per layer,
   optional vertex (UV) and pixel animation, updated once per frame */
typedef struct ShaderAnim {
    ShaderAnimCallback callback;    /* +0x00 may veto the update */
    void       *callbackArg;        /* +0x04 */
    s32         lastTimeMs;         /* +0x08 GameConfig time of the last update */
    AnimatedMap *layerFrame[2];     /* +0x0c */
    struct PSXVertexAnimationData *vertexAnim; /* +0x14 */
    struct PSXPixelAnimationData  *pixelAnim;  /* +0x18 */
    s32         animatesWhilePaused; /* +0x1c */
    s32         active;             /* +0x20 any of the above animates */
} ShaderAnim;

/* Per-key animation copies of a descriptor, sorted by key */
typedef struct AnimVariant {
    u32         key;                /* +0x0 the drawing object (RenderableObject*) */
    ShaderAnim *anim;               /* +0x4 */
} AnimVariant;

typedef struct AnimVariants {
    s32         count;              /* +0x0 */
    AnimVariant rows[1];            /* +0x4 */
} AnimVariants;

/* GameConfig (DAT_00404818) fields used by the render code */
extern void *g_gameConfig;
#define GAMECFG_S32(off)    (*(s32 *)((u8 *)g_gameConfig + (off)))
#define GAMECFG_F32(off)    (*(float *)((u8 *)g_gameConfig + (off)))
#define CFG_PAUSED          0x120   /* animations stop unless animatesWhilePaused */
#define CFG_TIME_MS         0x234
#define CFG_FRAME_STEP      0x240   /* float, UV animation step */
#define CFG_FRAME_SLOT      0x270   /* 0 .. 3, the texture cache marks textures per slot */
#define CFG_OBJECTS_TESTED  0x280
#define CFG_FRAMES_IN_FLIGHT 0x294  /* > 0: the render chains flip; >= 2: the texture cache
                                       uploads follow them */

/* PSXShaderDescriptor (vtable 0x454970 : ShaderDescriptor 0x454a90 :
   BaseObject): one material pass, loaded from a "ShaderPass_<n>" section */
typedef struct PSXShaderDescriptor {
    u8          pad0[8];            /* BaseObject */
    void      **vptr;               /* +0x08 */
    u8          pad0c[4];
    s16         shaderKey;          /* +0x10 FUN_001c0240; -2 never shares an instance */
    u8          layerCount;         /* +0x12 totalTextureMaps */
    u8          pad13;
    s16         texId[2];           /* +0x14 g_textureTable ids; -1 none, -2 RenderTarget,
                                       -3 FrameBuffer (back), -4 DisplayBuffer (front) */
    u8          texCoordIndex[2];   /* +0x18 TextureCoordinateIndex_<n>: UV set, indexes
                                       PSXSurfaceGeometry.layerScale */
    u8          pad1a[2];
    ShaderAnim *anim;               /* +0x1c */
    AnimVariants *animVariants;     /* +0x20 per-key copies of anim (ShaderDescriptor_FindAnim) */
    s32         renderMode;         /* +0x24 SurfaceShaderInstance mode */
    s16         microProgram;       /* +0x28 g_microProgramTable id */
    u8          flags;              /* +0x2a DESC_* */
    u8          flags2;             /* +0x2b bit0: map 2 uses LCM 1 (see DESC_FIXED_LOD1) */
    u32         vuConstMask;        /* +0x2c bit i: g_vuConstantTable entry i present */
    s32         vuConstCount;       /* +0x30 */
    u32         fillColor;          /* +0x34 R | G<<8 | B<<16 | A<<24 */
    u8         *gsPacket;           /* +0x38 GS state packet (0x120 B, or 0x1f0 B for two maps) */
    DmaTag     *vuPacket;           /* +0x3c VU1 constant uploads */
} PSXShaderDescriptor;

#define DESC_TWO_MAPS       0x01    /* two texture maps: dual GS packet layout */
#define DESC_ENABLED        0x02    /* EnableThisShader */
#define DESC_FILL_COLOR     0x04    /* EnableFillColor (no texture maps) */
#define DESC_MIPMODE0(f)    (((f) & 0x1f) >> 3)   /* MipMap_1 */
#define DESC_MIPMODE1(f)    (((f) & 0x7f) >> 5)   /* MipMap_2 */

/* the same modes read as the 2-bit fields they were (dsll32/dsrl32) */
typedef struct DescMipBits {
    u8  lo : 3; u8  m0 : 2; u8  m1 : 2; u8  hi : 1;
} DescMipBits;
#define DESC_MIPMODE0_BF(f) (((DescMipBits *)&(f))->m0)
#define DESC_MIPMODE1_BF(f) (((DescMipBits *)&(f))->m1)
#define DESC_FIXED_LOD1     0x80    /* map 1 uses TEX1 LCM 1: K is recomputed per frame by
                                       SetupTex1 and BindTexture leaves TEX1 alone */

/* PSXVertexAnimationData (vtable 0x4549e0 : VertexAnimationData 0x454ac0):
   per-frame UV transform uploaded as VU1 constants */
typedef struct PSXVertexAnimationData {
    u32         active;             /* +0x00 nonzero: has an animation (ShaderAnim) */
    PSXShaderDescriptor *desc;      /* +0x04 */
    UVAnimator *uvAnim[2];          /* +0x08 uvs_animate[_n] */
    void      **vptr;               /* +0x10 */
    DmaTag     *packet;             /* +0x14 */
    void       *constData[8];       /* +0x18 data qword of each VU constant block */
} PSXVertexAnimationData;

/* PSXPixelAnimationData (vtable 0x4549a0 : PixelAnimationData 0x4549c0):
   the descriptor's GS state without its TEX0/TEXA registers */
typedef struct PSXPixelAnimationData {
    u32         active;             /* +0x00 nonzero: has an animation (ShaderAnim) */
    PSXShaderDescriptor *desc;      /* +0x04 */
    void      **vptr;               /* +0x08 */
    DmaTag     *packet;             /* +0x0c */
} PSXPixelAnimationData;

/* Occlusion flare effect owned by a prologue (PSXOcclusionFlare_Create; TU
   PSXOcclusionFlare.cpp): packets 0 the sample, 1-5 the halvings, 6 and 7
   the copies */
typedef struct OcclusionFlare {
    DmaTag     *packets[8];         /* +0x00 */
    s32         sampleSize;         /* +0x20 occlusionSampleSize */
    s32         width;              /* +0x24 */
    float       maxScale;           /* +0x28 flareMaxScale */
    u8          maxAlpha;           /* +0x2c flareMaxAlpha */
    u8          pad2d[3];
    float       color[4];           /* +0x30 flareColor */
} OcclusionFlare;

/* PSXOcclusionFlare.cpp */
void  PSXOcclusionFlare_SetSample(DmaTag *pkt, s32 x0, s32 y0, s32 x1, s32 y1, s32 z, s32 size,
                                  u32 tbp);                                     /* 0x003413e0 */
void  PSXOcclusionFlare_SetHalving(DmaTag *pkt, s32 u, s32 v, s32 w, s32 h, s32 x, s32 y,
                                   s32 w2, s32 h2);                             /* 0x003417b0 */
OcclusionFlare *PSXOcclusionFlare_Create(u64 tbp, s32 width, s32 height,
                                         s32 sampleWidth);                      /* 0x00341a20 */

/* PSXRenderPrologue (vtable 0x454960 : RenderPrologue 0x454a80) */
typedef struct PSXRenderPrologue {
    s32             width;          /* +0x00 renderTargetWidth */
    s32             height;         /* +0x04 renderTargetHeight */
    void          **vptr;           /* +0x08 */
    u8             *targetPacket;   /* +0x0c BuildTargetPacket: FRAME +0x30/+0x40, ZBUF +0x50/+0x60 */
    DmaTag         *setupPacket;    /* +0x10 */
    u8             *filterPacket;   /* +0x14 */
    OcclusionFlare *flare;          /* +0x18 */
    s32             filterSource;   /* +0x1c 1 RenderTarget, 2 FrameBuffer */
} PSXRenderPrologue;

/* PSXRenderEpilogue (vtable 0x454950 : RenderEpilogue 0x454a70) */
typedef struct PSXRenderEpilogue {
    void **vptr;                    /* +0x0 */
    u8    *filterPacket;            /* +0x4 */
    s32    filterSource;            /* +0x8 FilterSource */
} PSXRenderEpilogue;

/* ---------------------------------------------------------------- materials */

/* BaseObject (0x10 B): s64 refCount at +0, vptr at +8. Slot 1 AddRef
   (0x107460), slot 2 Release (0x107470, deletes through slot 0 at zero),
   slot 3 RefCount (0x101e80). */
#define BASEOBJECT_ADDREF(o)    (VIRTUAL_CALL((o), vptr, 0x0c, void (*)(void *))(o))
#define BASEOBJECT_RELEASE(o)   (VIRTUAL_CALL((o), vptr, 0x10, void (*)(void *))(o))

struct Tex1Packets;

/* PSXSurfaceMaterial (vtable 0x454930 : SurfaceMaterial 0x454a50 :
   BaseObject): one .psm material, a shader descriptor per pass */
typedef struct PSXSurfaceMaterial {
    u8           pad0[8];           /* BaseObject */
    void       **vptr;              /* +0x008 */
    u8           pad0c[4];
    char         name[0x40];        /* +0x010 lower-case file name, with .psm */
    s32          materialId;        /* +0x050 g_materialTable id */
    PSXRenderPrologue *prologue;    /* +0x054 [Prologue] section */
    s32          passCount;         /* +0x058 TotalShaderPasses */
    PSXShaderDescriptor *passes[32]; /* +0x05c */
    s32          shaderIndex[32];   /* +0x0dc SurfaceShaderList slot per pass */
    s32          animFrameCount;    /* +0x15c frames of the last animated pass */
    s32         *animShaderIndex[32]; /* +0x160 per pass, indexed by anim frame */
    PSXRenderEpilogue *epilogue;    /* +0x1e0 [Epilogue] section */
    u8           flags;             /* +0x1e4 MATERIAL_* */
    u8           pad1e5[3];
    /* PSXSurfaceMaterial */
    struct Tex1Packets *tex1Packets; /* +0x1e8 */
    s32          tex1Used;          /* +0x1ec nodes handed out this frame */
    s32          tex1Frame;         /* +0x1f0 frame stamp of tex1Used */
    DmaTag      *defaultPixelAnimPacket; /* +0x1f4 */
} PSXSurfaceMaterial;

/* PSXRenderQueueTweak (vtable 0x452c60, 0xc B): a geometry whose packet is
   a VU1 list of its own, queued with the surfaces; slot 1 (Init) is
   shared with PSXViewportChangeTweak */
typedef struct PSXRenderQueueTweak {
    void      **vptr;               /* +0x0 */
    PSXSurfaceGeometry *geometry;   /* +0x4 */
    DmaRenderItem *list;            /* +0x8 the geometry's packet */
} PSXRenderQueueTweak;

PSXRenderQueueTweak *PSXRenderQueueTweak_ctor(PSXRenderQueueTweak *self);       /* 0x00158580 */
PSXRenderQueueTweak *PSXRenderQueueTweak_dtor(PSXRenderQueueTweak *self, short flag); /* 0x001585a0 */
void  PSXRenderQueueTweak_Init(PSXRenderQueueTweak *self, const char *name);    /* 0x00158630 */
void  PSXRenderQueueTweak_ClampLod(PSXRenderQueueTweak *self);                  /* 0x00158700 */
void  PSXRenderQueueTweak_Submit(PSXRenderQueueTweak *self);                    /* 0x00158740 */

void  SurfaceMaterial_SetAnimCallback(PSXSurfaceMaterial *self, ShaderAnimCallback fn,
                                      void *arg);                               /* 0x001bfd70 */

#define MATERIAL_MULTIPASS_CULL 0x01    /* EnableMultiPassCull: single-pass requests
                                           draw pass 0 only */
#define MATERIAL_TEXGEN_LOCAL   0x02    /* TexgenConcatLocalMatrix */
#define MATERIAL_ANIM_INSTANCES 0x04    /* animShaderIndex: an instance per texture frame */

/* ------------------------------------------------------------- shader lists */

/* Per-frame queue node (0x20 B, from SurfaceShaderList's pool) */
typedef struct RenderNode {
    struct RenderNode *next;        /* +0x00 */
    PSXSurfaceGeometry *geom;       /* +0x04 */
    DmaTag  *extraPacket;           /* +0x08 */
    DmaTag  *vertexAnimPacket;      /* +0x0c */
    DmaTag  *pixelAnimPacket;       /* +0x10 */
    DmaTag  *tex1Packet;            /* +0x14 */
    DmaTag  *shaderPacket;          /* +0x18 owner descriptor's vuPacket */
    DmaTag  *listPacket;            /* +0x1c PSXSurfaceShaderList::listPacket */
} RenderNode;

/* PSXSurfaceShaderInstance (vtable 0x454a10 : SurfaceShaderInstance 0x454af0):
   one shader setup; geometry using it is queued here each frame */
typedef struct PSXSurfaceShaderInstance {
    PSXRenderPrologue *prologue;    /* +0x00 */
    PSXShaderDescriptor *desc;      /* +0x04 */
    PSXRenderEpilogue *epilogue;    /* +0x08 */
    RenderNode        *queueHead;   /* +0x0c */
    RenderNode        *queueTail;   /* +0x10 */
    s32                queueFrame;  /* +0x14 list frame of the queue */
    struct PSXSurfaceShaderInstance *redirect; /* +0x18 */
    s32                redirectLimit; /* +0x1c */
    s32                renderMode;  /* +0x20 0: vt+0x10, else vt+0x14 */
    s32                frameOverride; /* +0x24 */
    void             **vptr;        /* +0x28 */
    DmaTag            *gsPacket;    /* +0x2c private copy of desc->gsPacket */
    u32                flags;       /* +0x30 bit0: sync renderer after the queue */
} PSXSurfaceShaderInstance;

/* slot 1: Init(desc), keeps a private copy of the descriptor's GS packet */
#define INSTANCE_INIT(inst, d) \
    (VIRTUAL_CALL((inst), vptr, 0x0c, void (*)(PSXSurfaceShaderInstance *, PSXShaderDescriptor *))((inst), (d)))

/* Fixed-size node pool (BlockAllocator, vtable 0x451c80 : BaseObject,
   0x38 B; TU BlockAllocator.cpp): nodes carved from chunks, each chunk's
   first node-sized slot its link; freed nodes listed (for nodes over 4 B),
   the chunks kept as spares by Reset. RenderNodes, reset every frame */
typedef struct NodePool {
    s64     refCount;               /* +0x00 BaseObject */
    void  **vptr;                   /* +0x08 */
    u8      pad0c[4];
    s32     perChunk;               /* +0x10 (chunkSize - nodeSize) / nodeSize */
    void   *first;                  /* +0x14 the chunks in use */
    void   *last;                   /* +0x18 the one nodes are carved from */
    void   *spare;                  /* +0x1c chunks Reset kept */
    s32     used;                   /* +0x20 nodes carved from last */
    s32     nodeSize;               /* +0x24 */
    s32     chunkSize;              /* +0x28 */
    void   *freeList;               /* +0x2c */
    s32     allocated;              /* +0x30 chunk bytes */
    s32     inUse;                  /* +0x34 node bytes */
} NodePool;

NodePool *NodePool_ctor(NodePool *self, s32 nodeSize, s32 chunkSize);          /* 0x00107ff0 */
NodePool *NodePool_dtor(NodePool *self, short flag);                            /* 0x00108070 */
void *NodePool_Alloc(NodePool *self);                                           /* 0x001080e0 */
void  NodePool_Free(NodePool *self, void *node);                                /* 0x001081f0 */
int   NodePool_AddChunk(NodePool *self);                                        /* 0x00108230 */
void  NodePool_FreeAll(NodePool *self);                                         /* 0x001082c0 */
void  NodePool_Reset(NodePool *self);                                           /* 0x00108370 */

/* PSXSurfaceShaderList (vtable 0x4549f8 : SurfaceShaderList 0x454ad8) */
typedef struct PSXSurfaceShaderList {
    s32   count;                    /* +0x0000 instances in use */
    s32   frame;                    /* +0x0004 starts at 1 */
    NodePool *nodePool;             /* +0x0008 RenderNode pool (0x20 B x 0x1000) */
    PSXSurfaceShaderInstance *instances[0x1000]; /* +0x000c */
    void **vptr;                    /* +0x400c */
    DmaTag *frameConstants;         /* +0x4010 VU1 constants, rebuilt every frame */
    DmaTag *listPacket;             /* +0x4014 */
} PSXSurfaceShaderList;

/* GS state of one .psm shader file ([DefaultShaderParams] section); field
   names are the file's keys. 0xe8 B. */
typedef struct PSXShaderParams {
    char microProgramName[64];      /* +0x00 */
    s32  shaderType;                /* +0x40 0 = "3D", 1 = "2D" */
    s32  MipMap;                    /* +0x44 */
    s32  textureColorComponent;     /* +0x48 */
    s32  textureFunction;           /* +0x4c */
    s32  sourceAlphaValueWhenAis0;  /* +0x50 */
    s32  sourceAlphaValueWhenAis1;  /* +0x54 */
    s32  methodOfExpandingTextureAlpha; /* +0x58 */
    s32  inputColorA;               /* +0x5c */
    s32  inputColorB;               /* +0x60 */
    s32  inputAlphaC;               /* +0x64 */
    s32  inputColorD;               /* +0x68 */
    s32  fixedAlphaValue;           /* +0x6c */
    s32  wrapModeHorizontal;        /* +0x70 */
    s32  wrapModeVertical;          /* +0x74 */
    s32  minClampParameterInUDirection; /* +0x78 */
    s32  maxClampParameterInUDirection; /* +0x7c */
    s32  minClampParameterInVDirection; /* +0x80 */
    s32  maxClampParameterInVDirection; /* +0x84 */
    s32  colorClampingMethod;       /* +0x88 */
    s32  alphaCorrectionValue;      /* +0x8c */
    s32  alphaBlendingControlInUnitsOfPixels; /* +0x90 */
    s32  gouraudShadingOnOff;       /* +0x94 */
    s32  textureMappingOnOff;       /* +0x98 */
    s32  foggingOnOff;              /* +0x9c */
    s32  alphaBlendingOnOff;        /* +0xa0 */
    s32  onePassAntiAliasingOnOff;  /* +0xa4 */
    s32  textureCoordinatesSTQorUV; /* +0xa8 */
    s32  environmentContext0or1;    /* +0xac */
    s32  fragmentValueControlFixedOrNot; /* +0xb0 */
    s32  alphaTestOnOff;            /* +0xb4 */
    s32  alphaTestMethod;           /* +0xb8 */
    s32  alphaReferenceValue;       /* +0xbc */
    s32  processingMethodWhenFailedInAlphaTest; /* +0xc0 */
    s32  destinationAlphaTestOnOff; /* +0xc4 */
    s32  destinationAlphaTestMode;  /* +0xc8 */
    s32  depthTestMethod;           /* +0xcc */
    s32  zWriteDisabled;            /* +0xd0 */
    s32  lodCalculationMethod;      /* +0xd4 */
    s32  magFilter;                 /* +0xd8 */
    s32  minFilter;                 /* +0xdc */
    s32  L;                         /* +0xe0 */
    s32  K;                         /* +0xe4 */
#ifdef __cplusplus
    /* the original's constructor (0x001b9810, compiled from PSXShaderParams_ctor; config/symbol_aliases.csv):
       the static initializer 0x0044e300 builds the two shared parameter sets with it */
    PSXShaderParams();
#endif
} PSXShaderParams;

/* ---------------------------------------------------------------- globals */

extern NamedTable *g_textureTable;              /* DAT_004083a0 */
extern NamedTable *g_microProgramTable;         /* DAT_00408338 */
extern NamedTable *g_materialTable;             /* DAT_00408398 */
extern NamedTable *g_sharedAnimTable;           /* DAT_00408370: TextureAnimation/VertexAnimation/
                                                   PixelAnimation names other than "unique" */
extern NamedTable *g_passGroupTable;            /* DAT_00408378: ShaderPassGroup names */
extern PSXSurfaceShaderList *g_surfaceShaderList; /* 0x00499038, set by SurfaceShaderList ctor */
extern Renderer   *g_renderer;                  /* 0x00489038 */
typedef struct PSXVideoCard PSXVideoCard;     /* psx_video_card.h */
extern PSXVideoCard *g_videoCard;               /* 0x0048a1e0 */
extern struct DataAccess *g_fileReader;         /* 0x004975b0 */

/* ------------------------------------------------------------ runtime/libc */

extern void *Mem_AllocAligned(u32 align, u32 size, const char *file, int line); /* FUN_00103c80 */
extern void *Mem_AllocTemp(u32 size, const char *file, int line);               /* FUN_00103c20 */
extern void *Mem_Realloc(void *ptr, u32 size, const char *file, int line);      /* FUN_00103cf0 */
extern void *Mem_New(u32 size, const char *file, int line);                     /* FUN_00103e30 */
extern void *Mem_Alloc(u32 size, const char *file, int line);                   /* FUN_00103ee0 */
extern void  Mem_Free(void *ptr, const char *file, int line);                   /* FUN_00103df0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                                /* FUN_0036f788 */
extern "C" int   stricmp(const char *a, const char *b);                             /* FUN_0036f6b0 */
extern "C" u32   strlen(const char *s);                                             /* FUN_0036fb98 */
#ifndef CURATED_STRRCHR
#define CURATED_STRRCHR
#ifdef __MWERKS__
/* strrchr: inlined everywhere in the binary (a header inline): the end
   found, then back to the first character or c */
extern "C" inline char *strrchr(const char *s, int c)
{
    char *p = (char *)s;
    const char *b = s;

    while (*p++ != '\0')
        ;
    do {
        p--;
    } while (p != b && *p != c);
    return (*p == c) ? p : 0;
}
#else
extern "C" char *strrchr(const char *s, int c);
#endif
#endif
#ifndef FTOI_STORE
#ifdef __MWERKS__
/* float to int stored through a pointer: the original's inline asm (fixed
   $f8 and $t1; the variable lives on the stack, re-read at each use) */
#define FTOI_STORE(dst, f) \
    __asm__ __volatile__("cvt.w.s $f8, %1\n" "mfc1 $9, $f8\n" "nop\n" "sw $9, 0(%0)\n" \
                         : : "r"(&(dst)), "f"(f) : "memory")
#else
#define FTOI_STORE(dst, f) ((dst) = (s32)(f))
#endif
#endif
#ifndef FTOI_STORE_S
#ifdef __MWERKS__
/* FTOI_STORE as MWCC native asm: scheduled with the code around it, the
   destination's constant offset folded into the store */
static inline void FtoiStoreS_(s32 *p, float f)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; sw $t1, 0(p) }
}
#define FTOI_STORE_S(dst, f)  FtoiStoreS_((s32 *)&(dst), (f))
#else
#define FTOI_STORE_S(dst, f)  ((dst) = (s32)(f))
#endif
#endif
#ifndef FTOI_STORE_F
#ifdef __MWERKS__
/* FTOI_STORE_S with the value first: the float is evaluated before the
   destination's address (PSXWater_Init, Sound3D_Compute) */
static inline void FtoiStoreF_(float f, s32 *p)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; sw $t1, 0(p) }
}
#define FTOI_STORE_F(dst, f)  FtoiStoreF_((f), (s32 *)&(dst))
#else
#define FTOI_STORE_F(dst, f)  ((dst) = (s32)(f))
#endif
#endif
#ifndef CURATED_FTOI_N
#define CURATED_FTOI_N
#ifdef __MWERKS__
/* float to int left in a register as MWCC native asm: cvt.w.s through $f8,
   scheduled with the code around it (the original's cvt.w.s $f8 + mfc1
   without a store: QuadzillaLapTimeHistoryOverlay_Load) */
static inline s32 FtoiN_(float f)
{
    s32 r;

    asm { cvt.w.s $f8, f; mfc1 r, $f8 }
    return r;
}
#define FTOI_N(f) FtoiN_(f)
#else
#define FTOI_N(f) ((s32)(f))
#endif
#endif
#ifndef CURATED_FTOI
#define CURATED_FTOI
#ifdef __MWERKS__
/* float to int left in a register: the original's inline asm (cvt.w.s $f8) */
static inline s32 FTOI(float f)
{
    s32 r;

    __asm__ __volatile__("cvt.w.s $f8, %1\n" "mfc1 %0, $f8\n" : "=r"(r) : "f"(f));
    return r;
}
#else
#define FTOI(f) ((s32)(f))
#endif
#endif
#ifndef CURATED_FMINMAX
#define CURATED_FMINMAX
#ifdef __MWERKS__
/* float min/max: the original's inline asm (min.s/max.s into $f8, stored
   through a local and read back) */
static inline float FMIN(float a, float b)
{
    float r;

    __asm__ __volatile__("min.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
static inline float FMAX(float a, float b)
{
    float r;

    __asm__ __volatile__("max.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
#else
#define FMIN(a, b) ((a) < (b) ? (a) : (b))
#define FMAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#endif
extern "C" int   tolower(int c);                                                    /* FUN_00371998 */
extern "C" int   snprintf(char *dst, u32 n, const char *fmt, ...);                  /* FUN_001039d0 */

extern int   Stream_Read(struct DataAccess *self, s64 stream, void *dst, u32 size, s32 count); /* FUN_001806c0 */

extern DmaTag *Dma_AddTag(Renderer *r, const void *tag);                       /* FUN_00157610: the
                                                                                   tag's slot, NULL when
                                                                                   the chain is full */
extern void  Dma_SetTag(Renderer *r, DmaTag *slot, const void *tag);            /* FUN_001576f0 */
extern DmaTag *Dma_AddRef(Renderer *r, void *packet, int qwc);                 /* FUN_00157700: its
                                                                                   first qword, qwc
                                                                                   slots taken */
extern DmaTag *Dma_AddProgram(Renderer *r, void *program);                     /* FUN_001577c0 */

/* DmaRenderItem (TU DmaRenderItem.cpp, 0x1274d0-0x127bcf) */
extern s32   g_dmaUnpackTag;                    /* 0x00463b50 the open block's UNPACK word */
extern s32   g_dmaUnpackCount;                  /* 0x00463b60 its words written */
DmaRenderItem *DmaRenderItem_ctor(DmaRenderItem *self);                         /* 0x001274d0 */
DmaRenderItem *DmaRenderItem_dtor(DmaRenderItem *self, short flag);             /* 0x001274f0 */
void  DmaRenderItem_Init(DmaRenderItem *self, s32 mode, s32 words);             /* 0x00127560 */
void  DmaRenderItem_Close(DmaRenderItem *self);                                 /* 0x00127620 */
void  DmaRenderItem_Reset(DmaRenderItem *self);                                 /* 0x00127630 */
void  DmaRenderItem_End(DmaRenderItem *self);                                   /* 0x00127640 */
void  DmaRenderItem_AddMatrix(DmaRenderItem *self, const Vec4 *m);              /* 0x001276b0 */
void  DmaRenderItem_AddSTQ(DmaRenderItem *self, const void *q);                 /* 0x00127720 */
void  DmaRenderItem_AddRGBAQ(DmaRenderItem *self, const void *q);               /* 0x00127790 */
void  DmaRenderItem_AddAD(DmaRenderItem *self, const u64 *ad);                  /* 0x00127800 */
void  DmaRenderItem_AddQword(DmaRenderItem *self, const void *q);               /* 0x00127870 */
void  DmaRenderItem_AddWords(DmaRenderItem *self, const void *src, s32 n);      /* 0x001278e0 */
s32   DmaRenderItem_BeginBlock(DmaRenderItem *self, s32 addr, u32 format);      /* 0x00127960 */
void  DmaRenderItem_EndBlock(DmaRenderItem *self);                              /* 0x001279e0 */
void  DmaRenderItem_Reserve(DmaRenderItem *self, s32 n);                        /* 0x00127ad0 */
void  DmaRenderItem_AddWord(DmaRenderItem *self, u32 word);                     /* 0x00127b30 */
void  DmaRenderItem_AddMscal(DmaRenderItem *self);                              /* 0x00127bc0 */
extern DmaTag *Dma_SetMicroProgram(Renderer *r, void *program);                /* FUN_00157870 */

extern int   NamedTable_Find(NamedTable *t, const char *name, int flag);        /* FUN_001ae660 */
/* MaterialStringTable.cpp */
extern u32   NamedTable_GetData(NamedTable *t, s32 id);                         /* 0x001d2c80: entries[id].data */
extern void  NamedTable_Release(NamedTable *t, s32 id);                         /* 0x001d2c00 */
extern s32   NamedTable_FindIndex(NamedTable *t, const char *name, int flag);   /* 0x001d2b10 */
extern void  MaterialTable_LoadPending(NamedTable *t);                          /* 0x001d28f0 */
/* TextureMapStringTable.cpp */
extern void  TextureTable_LoadPending(NamedTable *t);                           /* 0x001d2e20 */
extern void  TextureTable_Release(NamedTable *t, s32 id);                       /* 0x001d2fc0 */

/* vtable slot +0x1c: Acquire(id, data), takes a reference to entry id */
#define NAMEDTABLE_ACQUIRE(t, id, data) \
    (VIRTUAL_CALL((t), vtbl, 0x1c, void (*)(NamedTable *, s32, u32))((t), (id), (data)))
/* the same with the default shader params passed as the pointer they are:
   a (u32) cast there makes the argument load first */
#define NAMEDTABLE_ACQUIRE_P(t, id, p) \
    (VIRTUAL_CALL((t), vtbl, 0x1c, void (*)(NamedTable *, s32, PSXShaderParams *))((t), (id), (p)))

/* vtable slot +0x24: Load(name, data), returns the entry id. The texture
   table loads the file; the group tables only register the name. */
#define NAMEDTABLE_LOAD(t, name, data) \
    (VIRTUAL_CALL((t), vtbl, 0x24, s32 (*)(NamedTable *, const char *, void *))((t), (name), (data)))

/* PSXVideoCard.cpp: the VRAM pages of the frame buffers (0 and fbp1) and
   of the Z buffer (zbp) */
extern s32   PSXVideoCard_GetDrawFbp(PSXVideoCard *self);                       /* 0x001612c0 */
extern s32   PSXVideoCard_GetDisplayFbp(PSXVideoCard *self);                    /* 0x00161300 */
extern s32   PSXVideoCard_GetZbp(PSXVideoCard *self);                           /* 0x00161320 */
extern s32   PSXVideoCard_GetZpsm(PSXVideoCard *self);                          /* 0x00161330 */

#endif /* CURATED_PSX_RENDER_H */
