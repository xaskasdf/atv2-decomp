/* PSXTexMap.cpp - curated reconstruction of TU "PSXTexMap.cpp"
 * (0x158970-0x15da3f, asserts at 0x41fa20): PSXTexMap (vtable 0x452cb0 :
 * TextureMap), a texture of up to six mip levels read from .pst files
 * (else .tga; .atm files are AnimTexMaps) or built from pixels, with the GS
 * transfers that upload it (see PSXTexMap in curated/psx_render.h).
 * PSXRenderTarget.cpp ends before it (its ContainerList copies close at
 * 0x15896f); PSXVideoCard.cpp follows at 0x15da40.
 *
 * Part 1 (0x158970-0x159eff): the 8-bit swizzle, Load, the red/blue swaps,
 * construction, and the level the LOD picks.
 * Part 2 (0x159f00-0x15babf): reading .pst files and the levels of other
 * texture files (slots 7 and 8), and building the GS transfers.
 * Part 3 (0x15bac0-0x15c8af): allocating levels, and preparing and sending
 * the transfer of a level for the VRAM the texture cache gives it.
 * Part 4 (0x15c8b0-0x15da3f): Create (slot 9) and Clone (slot 10), the
 * mips built in software, reading and blending texels, the small slots,
 * and the ResetLod and GetImage inlines.
 *
 * Checked against the disassembly; loops the compiler unrolled are written
 * plainly.
 */
#include "curated/game_object.h"
#include "curated/texture_cache.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/pixtrans.h"            /* Pixtrans_* */

/* libkernel, the timer */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 */
#define T0_COUNT                (*(volatile u32 *)0x10000000)

extern double log(double x);                                                    /* FUN_003694c0 */

/* the file reader (DataAccess.c) */
extern s64   File_Tell(void *reader, s64 file);                                 /* FUN_001803f0 */
extern void  File_Seek(void *reader, s64 file, s64 offset, s32 whence);         /* FUN_00180410 */
extern s64   File_ReadBytes(struct DataAccess *reader, s64 file, void *dst, u32 size);       /* FUN_00180930 */
extern int   File_OpenShared(struct DataAccess *reader, const char *path, const char *mode, s64 *file,
                             TextureMap **owner, s32 keep);                     /* FUN_00182d30: 0 when
                                                                                   there is no such
                                                                                   file; a texture
                                                                                   made from it comes
                                                                                   back in owner */
struct DataAccess;
struct AnimTextureMap;
extern int   DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner);    /* 0x00182ca0 */
extern void  File_Close(struct DataAccess *reader, s64 file);                                /* FUN_00181ac0 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */

/* TextureMapManager.cpp: the format tables */
extern s32   Tex_FormatBits(u32 format);                                        /* 0x0016bb30 */
extern int   Tex_0016bc30(u32 format);                                          /* 0x0016bc30: a chain
                                                                                   of levels in the
                                                                                   file */
extern s32   Tex_FormatLayout(u32 format);                                      /* 0x0016bc80 */
extern s32   Tex_DepthBits(s32 depth);                                          /* 0x0016bd10 */
extern s32   Tex_DepthLayout(s32 depth);                                        /* 0x0016bd50 */
extern s32   Tex_LayoutBits(s32 layout);                                        /* 0x0016bdc0 */
extern int   Tex_0016bed0(s32 format);                                          /* 0x0016bed0: 0x1f ..
                                                                                   0x24 */

/* TextureMap.cpp, Tgafile.cpp */
extern TextureMap *TextureMap_ctor(TextureMap *self, s32 add);                  /* 0x0016b610 */
extern TextureMap *TextureMap_dtor(TextureMap *self, short flag);               /* 0x0016b720 */
extern TgaImage *Tga_Load(s64 stream, TgaImage *img);                         /* 0x0016ce60 */
extern void  Tga_Free(TgaImage *img);                                           /* 0x0016d520 */

/* AnimTexMap (AnimTexMap.c) */
extern AnimTextureMap *AnimTextureMap_ctor(AnimTextureMap *self);               /* 0x001a8f00 (0x30 B) */
extern AnimTextureMap *AnimTextureMap_Load(AnimTextureMap *self, const char *name, s64 file);  /* 0x001a9060 */

/* PSXTextureTransfer.c, the texture cache (PSXTextureMapManager.cpp) */
extern TextureTransfer *TextureTransfer_ctor(TextureTransfer *self);            /* FUN_00185000 */
extern TextureTransfer *TextureTransfer_dtor(TextureTransfer *self, short flag); /* FUN_00185070 */
extern TextureTransfer *TextureTransfer_Init(TextureTransfer *self, s32 size);  /* PSXTextureTransfer_
                                                                                   internal_00185010 */
extern void  TextureTransfer_BuildImage(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                        s32 height, s32 dx, s32 dy, s32 psm, s32 bpp,
                                        s32 pitch);                             /* FUN_001850d0 */
extern void  TextureTransfer_BuildLevel(TextureTransfer *self, PSXTexMap *tex, s32 dbp, s32 psm,
                                        s32 bpp, s32 all);                      /* FUN_00185380: the
                                                                                   level tex->level,
                                                                                   or all from it */
extern void  TextureTransfer_BuildClutImage(TextureTransfer *self, void *data, u32 *clut,
                                            s32 dbp, u32 cbp, s32 width, s32 height, s32 dx,
                                            s32 dy, s32 psm, s32 cpsm, s32 bpp,
                                            s32 tbw);                           /* FUN_00185560 */
extern void  TextureTransfer_BuildClutLevel(TextureTransfer *self, PSXTexMap *tex, u32 *clut,
                                            s32 dbp, u32 cbp, s32 psm, s32 cpsm,
                                            s32 all);                           /* FUN_001857c0 */
extern void  TextureTransfer_UpdateImage(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                         s32 height, s32 psm, s32 bpp);         /* FUN_00185b00 */
extern void  TextureTransfer_UpdateLevel(TextureTransfer *self, PSXTexMap *tex, s32 dbp, s32 psm,
                                         s32 all);                              /* FUN_00185ba0 */
extern void  TextureTransfer_UpdateClutImage(TextureTransfer *self, void *data, u32 *clut,
                                             s32 dbp, s32 cbp, s32 width, s32 height, s32 psm,
                                             s32 cpsm, s32 bpp, s32 tbw);       /* FUN_00185d80 */
extern void  TextureTransfer_UpdateClutLevel(TextureTransfer *self, PSXTexMap *tex, u32 *clut,
                                             u32 dbp, s32 cbp, s32 psm, u32 cpsm,
                                             s32 all);                          /* FUN_00185e50 */
extern void  TextureTransfer_BuildPacked16(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                           s32 height, s32 dx, s32 dy, s32 pitch); /* FUN_00186360 */
extern void  TextureTransfer_BuildPacked32(TextureTransfer *self, void *data, s32 dbp, s32 width,
                                           s32 height, s32 dx, s32 dy, s32 pitch); /* FUN_00186530 */
extern void  TextureTransfer_Send(TextureTransfer *self, s32 wait);             /* FUN_00187110 */

#define TEXCACHE_CALL(slot) \
    VIRTUAL_CALL_AT(8, (slot), void *(*)(void *, s32))
#define TEXCACHE_SLOT_BUFFER_A  0x80    /* (bytes): scratch, kept and grown */
#define TEXCACHE_SLOT_BUFFER_B  0x84

extern s32   g_texSwizzle8;                     /* 0x00404868: 8-bit levels swizzled (1) */
extern u32   g_texSwizzleMs;                    /* 0x00488fe8: the time spent swizzling */
extern s32   g_texBytes;                        /* 0x00488ff0: texels allocated */
extern s32   g_texBytes16;                      /* 0x00488ff8: 16-bit levels read whole */
extern s32   g_texSequential;                   /* 0x00489000: the levels follow each other
                                                   (no offset table) */

#define FILE_ARG(f)             ((void *)(u32)(f))
#define CLUT_READ(c, file)      (VIRTUAL_CALL((c), vptr, 0x18, void (*)(Clut *, s64))((c), (file)))

/* MW runtime: construct and destroy an array of count objects of size */
extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count);   /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);       /* 0x0034d060 */

/* later in the TU */
PSXTexMap *PSXTexMap_ctor(PSXTexMap *self, s32 add);
s32  PSXTexMap_LodToLevel(PSXTexMap *self, s32 lod);
TexLevel *PSXTexMap_GetImage(PSXTexMap *self);
s32  PSXTexMap_VramBlocks(PSXTexMap *self, s32 bpp, s32 width, s32 height);
s32  PSXTexMap_SkipLevel(PSXTexMap *self, s64 file, s32 depth, s32 height, s32 width);
s32  PSXTexMap_ReadLevel(PSXTexMap *self, s64 file, s32 depth, TexLevel *lv, s32 *header);
void PSXTexMap_BuildTransfers(PSXTexMap *self, s32 size, u32 flags);
int  PSXTexMap_AllocLevel(PSXTexMap *self, s32 depth, TexLevel *lv, s32 *header);
int  PSXTexMap_AllocTagged(PSXTexMap *self, TexLevel *lv, u32 size, s32 *header);

static const char kFile[] = "PSXTexMap.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_texSwizzle8 = 1;                              /* 0x00404868 */
u32 g_texSwizzleMs;                                 /* 0x00488fe8 */
s32 g_texBytes;                                     /* 0x00488ff0 */
s32 g_texBytes16;                                   /* 0x00488ff8 */
s32 g_texSequential;                                /* 0x00489000 */

/* where each byte of a 16 x 16 block of 8-bit texels goes, for two rows of
   four (0x00404970) */
static const s32 kSwizzle8[128] = {
    0, 36, 8, 44, 1, 37, 9, 45, 2, 38, 10, 46, 3, 39, 11, 47,
    4, 32, 12, 40, 5, 33, 13, 41, 6, 34, 14, 42, 7, 35, 15, 43,
    16, 52, 24, 60, 17, 53, 25, 61, 18, 54, 26, 62, 19, 55, 27, 63,
    20, 48, 28, 56, 21, 49, 29, 57, 22, 50, 30, 58, 23, 51, 31, 59,
    4, 32, 12, 40, 5, 33, 13, 41, 6, 34, 14, 42, 7, 35, 15, 43,
    0, 36, 8, 44, 1, 37, 9, 45, 2, 38, 10, 46, 3, 39, 11, 47,
    20, 48, 28, 56, 21, 49, 29, 57, 22, 50, 30, 58, 23, 51, 31, 59,
    16, 52, 24, 60, 17, 53, 25, 61, 18, 54, 26, 62, 19, 55, 27, 63,
};

/* the GS block order of a PSMT8 page (8 x 4 blocks, 0x00404b70) and of a
   PSMCT32 page (0x00404bf0) */
static const s32 kBlockOrder8[32] = {
    0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23,
    8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31,
};
static const s32 kBlockOrder32[32] = {
    0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23,
    8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31,
};

/* --------------------------------------------------------------- part 1 */

/* 0x00158970 (212 B, missing from the catalog) a 16 x 16 block of 8-bit
   texels in the byte order of a PSMCT32 block; 0 */
/* not static: a call to a static function defined above leaves the argument registers the callee does
   not write marked as preserved, and the original recomputes out's address after this call */
int Tex_Swizzle8Block(u8 *src, u8 *dst)
{
    u32 j, i, k, m, n = 0;

    for (i = 0; i < 4; i++) {
        k = (i & 1) * 64;
        for (j = 0; j < 16; j++) {
            for (m = 0; m < 4; m++)
                dst[n++] = src[kSwizzle8[k++]];
        }
        src += 64;
    }
    return 0;
}

/* 0x00158a50 (916 B) a page of 8-bit texels (rows of 128 bytes) laid out
   so that uploaded as PSMCT32 it reads as PSMT8: each 16 x 16 block goes to
   where the PSMCT32 page keeps the block of that number; 0 */
static int Tex_Swizzle8Page(s32 width, s32 height, u8 *src, u8 *dst)
{
    s32  x, y;
    s32 *blockX = (s32 *)Mem_AllocTemp(0x80, kFile, 180);
    s32 *blockY = (s32 *)Mem_AllocTemp(0x80, kFile, 181);
    u8   in[0x100], out[0x100];
    s32  block, bw, bh;
    u8  *q, *p;
    s32  i;
    s32  k, row, col, n;

    /* its own counters: a variable keeps its register node only for its FIRST range (later ranges get
       temporaries numbered below everything), and the second nest's x, y, block, q, p and i all have
       declared-variable numbers in the original. k is set before the row counter there */
    k = 0;
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 8; col++) {
            n = kBlockOrder32[k + col];
            blockX[n] = col;
            blockY[n] = row;
        }
        k += 8;
    }
    bw = width / 16;
    bh = height / 16;
    memset(in, 0, 0x100);
    memset(out, 0, 0x100);
    for (y = 0; y < bh; y++) {
        for (x = 0; x < bw; x++) {
            q = in;
            /* the cast keeps y * 16 as the induction variable (sll 7 at the use) */
            p = src + (u32)(y * 16) * 128 + x * 16;
            block = kBlockOrder8[x + y * bw];
            for (i = 0; i < 16; i++, q += 16, p += 128)
                memcpy(q, p, 16);
            Tex_Swizzle8Block(in, out);
            p = dst + blockY[block] * 0x800 + blockX[block] * 32;
            q = out;
            for (i = 0; i < 8; i++, q += 32, p += 0x100)
                memcpy(p, q, 32);
        }
    }
    Mem_Free(blockX, kFile, 232);
    Mem_Free(blockY, kFile, 233);
    return 0;
}

/* 0x00158df0 (660 B) a width x height image of 8-bit texels (powers of
   two up to 1024) swizzled page by page (128 x 64) into dst, which holds it
   as PSMCT32 rows of twice the width; -1 for another size, else 0 */
s32 Tex_Swizzle8(s32 width, s32 height, u8 *src, u8 *dst)
{
    u8  page[0x2000], out[0x2000];
    s32 k, px, i, pagesX, pagesY, outRow, outRows, py;
    u8 *p, *q;

    for (k = 0; k < 11; k++) {
        if (width == 0x400 >> k)
            break;
    }
    if (k == 11)
        return -1;
    for (k = 0; k < 11; k++) {
        if (height == 0x400 >> k)
            break;
    }
    if (k == 11)
        return -1;
    memset(page, 0, 0x2000);
    memset(out, 0, 0x2000);
    pagesX = (width - 1) / 128 + 1;
    pagesY = (height - 1) / 64 + 1;
    if (pagesX == 1) {
        outRow = width * 2;
    } else {
        width = 128;
        outRow = 256;
    }
    if (pagesY == 1) {
        outRows = height / 2;
    } else {
        height = 64;
        outRows = 32;
    }
    for (py = 0; py < pagesY; py++) {
        for (px = 0; px < pagesX; px++) {
            p = src + py * (pagesX * (width * 64)) + width * px;
            q = page;
            for (i = 0; i < height; i++, p += width * pagesX, q += 128)
                memcpy(q, p, width);
            Tex_Swizzle8Page(128, 64, page, out);
            p = dst + py * (pagesX * (outRow * outRows)) + outRow * px;
            q = out;
            for (i = 0; i < outRows; i++, p += outRow * pagesX, q += 256)
                memcpy(p, q, outRow);
        }
    }
    return 0;
}

/* the extension of path ("." included), NULL without one (inlined four
   times) */
static inline char *Path_FindExt(char *path)
{
    return strrchr(path, '.');
}

/* 0x00159090 (1344 B) the texture of path: its .pst file, else its .tga
   (converted to format; 16-bit and 24-bit ones to 1555), else its .atm (an
   AnimTexMap). A texture already made from the file is shared (AddRef).
   NULL when there is no such file */
TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags)
{
    char        name[0x110], copy[0x110];
    s64         file = -1;
    TextureMap *owner = NULL;
    s32         width, height, minSize;
    TgaImage   *tga = NULL;
    PSXTexMap  *tex;
    TextureMap *anim;
    void       *mem;
    char       *ext;
    s32         isTga, isAtm, srcLayout, ok;

    strcpy(name, path);
    isTga = 0;
    isAtm = 0;
    ext = Path_FindExt(name);
    if (ext != NULL)
        strcpy(ext, ".pst");
    else
        strcat(name, ".pst");
    if (!File_OpenShared(g_fileReader, name, "rb", &file, &owner, 0)) {
        ext = Path_FindExt(name);
        if (ext != NULL)
            strcpy(ext, ".tga");
        else
            strcat(name, ".tga");
        if (File_OpenShared(g_fileReader, name, "rb", &file, &owner, 0)) {
            isTga = 1;
        } else {
            ext = Path_FindExt(name);
            if (ext != NULL)
                strcpy(ext, ".atm");
            else
                strcat(name, ".atm");
            if (File_OpenShared(g_fileReader, name, "rb", &file, &owner, 0)) {
                isAtm = 1;
            } else {
                strcpy(copy, name);
                ext = Path_FindExt(copy);
                if (ext != NULL)
                    memset(ext, 0, strlen(ext));
                return NULL;
            }
        }
    }
    if (owner != NULL) {
        VIRTUAL_CALL(owner, vtbl, 0x0c, void (*)(TextureMap *))(owner);   /* AddRef */
        return owner;
    }
    if (isAtm) {
        anim = (__typeof__(anim))Mem_New(0x30, kFile, 390);
        if (anim != NULL)
            anim = (__typeof__(anim))(TextureMap *)AnimTextureMap_ctor((AnimTextureMap *)anim);
        AnimTextureMap_Load((AnimTextureMap *)anim, name, file);
        DataAccess_SetOwner((DataAccess *)g_fileReader, file, anim);
        File_Close(g_fileReader, file);
        return anim;
    }
    if (isTga) {
        if ((tga = Tga_Load(file, NULL)) == NULL)
            return NULL;
        width = tga->width;
        height = tga->height;
        format = (tga->bpp == 16) ? TEXFMT_1555 : (tga->bpp == 24) ? TEXFMT_1555 : TEXFMT_8888;
    }
    tex = (__typeof__(tex))Mem_New(0x280, kFile, 414);
    if (tex != NULL)
        tex = (__typeof__(tex))PSXTexMap_ctor((PSXTexMap *)tex, 1);
    strncpy(tex->name, name, 0x7f);
    tex->name[0x7f] = '\0';
    if (flags & 2)
        minSize = 16;
    else
        minSize = (height < width) ? height : width;        /* set for a .tga only */
    if (isTga) {
        srcLayout = (tga->bpp == 16) ? TEXFMT_555 : (tga->bpp == 24) ? TEXFMT_888 : TEXFMT_8888;
        ok = PSXTEXMAP_CALL(tex, PSXTEXMAP_SLOT_CREATE,
                            int (*)(PSXTexMap *, void *, s32, s32, s32, s32, s32, s32, u32,
                                    Clut *))(tex, tga->pixels, width, height, width, minSize,
                                             srcLayout, format, flags, NULL);
        Tga_Free(tga);
    } else {
        ok = PSXTEXMAP_CALL(tex, PSXTEXMAP_SLOT_LOAD_PST,
                            int (*)(PSXTexMap *, s64, const char *, u32))(tex, file, path,
                                                                           flags);
    }
    if (ok)
        DataAccess_SetOwner((DataAccess *)g_fileReader, file, tex);
    File_Close(g_fileReader, file);
    return (TextureMap *)tex;
}

/* 0x001595d0 (752 B) red and blue swapped in width x height pixels of 555
   or 1555 (bit 15 is dropped) or 888 */
void Tex_SwapRB(void *pixels, s32 layout, s32 width, s32 height)
{
    s32 i;

    if (layout == TEXFMT_555 || layout == TEXFMT_1555) {
        u16 *p = (u16 *)pixels;

        if (p != NULL) {
            for (i = 0; i < width * height; i++) {
                *p = (*p & 0x1f) << 10 | ((*p & 0x7c00) >> 10 | (*p & 0x3e0));
                p++;
            }
        }
    } else if (layout == TEXFMT_888 && pixels != NULL) {
        u8 *p = (u8 *)pixels;
        u8  r, g, b;

        for (i = 0; i < width * height; i++) {
            r = p[0];
            g = p[1];
            b = p[2];
            p[0] = b;
            p[1] = g;
            p[2] = r;
            p += 3;
        }
    }
}

/* 0x001598c0 (68 B) red and blue of one 0xAABBGGRR colour swapped for 555
   and 1555 layouts (alpha dropped) */
void Tex_SwapRB32(u32 *color, s32 layout)
{
    if (layout == TEXFMT_555 || layout == TEXFMT_1555)
        *color = (*color >> 16 & 0xff) | ((*color << 16 & 0xff0000) | (*color & 0xff00));
}

/* 0x00159910 (548 B) PSXTexMap::PSXTexMap; with add the texture cache
   lists it */
PSXTexMap *PSXTexMap_ctor(PSXTexMap *volatile self, s32 add)
{
    s32 i;

    TextureMap_ctor((TextureMap *)self, add);
    self->vtbl = PSXTextureMap_vtable;
    __construct_array(self->xfer, (void *)TextureTransfer_ctor, (void *)TextureTransfer_dtor,
                      sizeof(TextureTransfer), 6);
    self->bpp = -1;
    for (i = 0; i < 6; i++) {
        self->levels[i].data = NULL;
        self->levels[i].width = -1;
        self->levels[i].height = -1;
        self->levels[i].width16 = 0xffff;
        self->levels[i].tbw = -1;
        self->levels[i].tw = -1;
        self->levels[i].th = -1;
        self->levels[i].texelSize = -1;
        self->levels[i].texels = NULL;
        self->levels[i].buffer = -1;
        BIT_OF(self->levels[i].flags, 0, 1) = 0;
        BIT_OF(self->levels[i].flags, 0, 0) = 0;
        BIT_OF(self->levels[i].flags, 0, 2) = 0;
        self->levels[i].xferWidth = -1;
        self->levels[i].xferHeight = -1;
        self->levels[i].tbp = 0;
        self->levels[i].blocks = 0;
        self->xferLod[i] = 0;
    }
    self->clut4 = NULL;
    self->clut8 = NULL;
    self->level = 0;
    self->levelEnd = -1;
    self->tbp = -1;
    self->cbp = -1;
    BIT_OF(self->cacheFlags, 0, 0) = 0;
    BIT_OF(self->cacheFlags, 0, 1) = 0;
    BIT_OF(self->cacheFlags, 0, 2) = 0;
    BIT_OF(self->cacheFlags, 0, 3) = 0;
    return self;
}

/* 0x00159b40 (296 B) PSXTexMap::~PSXTexMap (vtable slot 0): the levels'
   texels (unless shared), the CLUTs; the cache hears of a 16-bit one */
PSXTexMap *PSXTexMap_dtor(PSXTexMap *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vtbl = PSXTextureMap_vtable;
        for (i = 0; i < 6; i++) {
            if (self->levels[i].data != NULL && !(BIT_OF(self->cacheFlags, 0, 1)))
                Mem_Free(self->levels[i].data, kFile, 626);
        }
        if (self->clut4 != NULL)
            VIRTUAL_CALL(self->clut4, vptr, 0x10, void (*)(Clut *))(self->clut4);   /* Release */
        if (self->clut8 != NULL)
            VIRTUAL_CALL(self->clut8, vptr, 0x10, void (*)(Clut *))(self->clut8);
        if (self->cacheFlags & TEXCACHE_16BIT)
            PSXTextureMapManager_PoolChanged(g_textureCache);
        __destroy_arr(self->xfer, (void *)TextureTransfer_dtor, sizeof(TextureTransfer), 6);
        TextureMap_dtor((TextureMap *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00159c70 (248 B) the level for a LOD: 0 .. 7 pick levels 5 .. 1 of a
   256-wide texture, one fewer per halving of a smaller one; past the levels
   there are, the last one that has texels */
s32 PSXTexMap_LodToLevel(PSXTexMap *self, s32 lod)
{
    s32 level = 0, w;

    if (lod > 9) {
        level = 0;
    } else {
        switch (lod) {
        case 0:
            level = 5;
            break;
        case 1:
        case 2:
            level = 5;
            break;
        case 3:
            level = 5;
            break;
        case 4:
            level = 4;
            break;
        case 5:
            level = 3;
            break;
        case 6:
            level = 2;
            break;
        case 7:
            level = 1;
            break;
        case 8:
            level = 0;
            break;
        case 9:
            level = 0;
            break;
        }
    }
    for (w = self->width; w < 256; w <<= 1)
        level--;
    level = (level > 0) ? level : 0;
    if (!(level < self->levelCount)) {
        for (level = self->levelCount - 1; self->levels[level].data == NULL; level--)
            ;
    }
    return level;
}

/* 0x00159d70 (256 B) the levels drawn from lodMin (plus bias from 6 on)
   and, mipmapped, lodMax */
void PSXTexMap_UpdateLevel(PSXTexMap *self, float bias)
{
    float lod;
    s32 n;

    self->level = 0;
    lod = self->lodMin;
    if (!(lod < 6.0f))
        lod += bias;
    FTOI_STORE(n, 0.5f + lod);
    self->level = PSXTexMap_LodToLevel(self, n);
    if (self->flags & 0x10) {
        if (self->lodMin == self->lodMax || self->lodMax == 3.4028235e38f)
            self->levelEnd = self->level + 1;
        else {
            FTOI_STORE(n, 0.5f + self->lodMax);
            self->levelEnd = PSXTexMap_LodToLevel(self, n) + 1;
        }
    }
}

/* 0x00159e70 (8 B) level 0 */
TexLevel *PSXTexMap_GetImage(PSXTexMap *self)
{
    return &self->levels[0];
}

/* 0x00159e80 (48 B) the level drawn, NULL for -1 */
TexLevel *PSXTexMap_GetLevel(PSXTexMap *self)
{
    if (self->level == -1)
        return NULL;
    return &self->levels[self->level];
}

/* 0x00159eb0 (24 B) */
TexLevel *PSXTexMap_GetLevelAt(PSXTexMap *self, s32 level)
{
    return &self->levels[level];
}

/* 0x00159ed0 (20 B) the 256-byte VRAM blocks of a width x height level */
s32 PSXTexMap_VramBlocks(PSXTexMap *self, s32 bpp, s32 width, s32 height)
{
    s32 bytes = height * (bpp * width) >> 3;

    return bytes >> 8;
}

/* 0x00159ef0 (8 B) vtable slot 15: nothing */
void PSXTexMap_virtual_15(PSXTexMap *self)
{
}

/* --------------------------------------------------------------- part 2 */

/* log2 of n, rounded (inlined) */
static inline s32 Tex_Log2(s32 n)
{
    return (s32)(float)(0.5 + log((float)n) / 0.6931472f);
}

/* the same stored to dst: the original's float-to-int asm ($f8) */
#define TEX_LOG2_TO(dst, n)     FTOI_STORE_S(dst, (float)(0.5 + log((float)(n)) / 0.6931472f))

/* a width the 8-bit swizzle takes: a power of two from 16 to 1024
   (inlined) */
static inline u8 Tex_SwizzleWidth(s32 width)
{
    return width == 0x400 || width == 0x200 || width == 0x100 || width == 0x80 ||
           width == 0x40 || width == 0x20 || width == 0x10;
}

/* the time in ms (timer 0 at 576 kHz with its overflows, 57600 ticks
   each; inlined) */
static inline float Timer_Ms(void)
{
    u32 overflows, count;

    DIntr();
    overflows = g_timer0Overflows;
    count = T0_COUNT;
    EIntr();
    return (1.0f / 576.0f) * (float)(count + overflows * 57600);
}

/* 0x00159f00 (860 B) vtable slot 7: reads a .pst file: version 1, the depth
   class (0 4-bit + Clut4, 1 8-bit + Clut8, 2 16-bit), the level count, then
   each level (smallest first) with a 16-byte header (height, width). Without
   flags bit 1 only level 0 is kept; 0 for another version. Returns 1 as
   well when a level cannot be read */
int PSXTexMap_LoadPst(PSXTexMap *self, s64 file, const char *path, u32 flags)
{
    s32   version, depth, levels, sizes[8], header[4], i, total;
    void *mem;

    Stream_Read(g_fileReader, file, &version, 4, 1);
    if (version != 1)
        return 0;
    Stream_Read(g_fileReader, file, &depth, 4, 1);
    self->format = Tex_DepthLayout(depth);
    self->bpp = Tex_DepthBits(depth);
    self->flags = flags;
    Stream_Read(g_fileReader, file, &levels, 4, 1);
    switch (depth) {
    case 0:
        mem = Mem_New(0x18, kFile, 819);
        if (mem != NULL)
            mem = (__typeof__(mem))Clut4_ctor((Clut *)mem);
        self->clut4 = (__typeof__(self->clut4))mem;
        CLUT_READ(self->clut4, file);
        break;
    case 1:
        mem = Mem_New(0x18, kFile, 825);
        if (mem != NULL)
            mem = (__typeof__(mem))Clut8_ctor((Clut *)mem);
        self->clut8 = (__typeof__(self->clut8))mem;
        CLUT_READ(self->clut8, file);
        break;
    case 2:
        BIT_OF(self->cacheFlags, 0, 0) = 1;
        self->flags &= ~0x10;
        break;
    }
    total = 0;
    for (i = levels - 1; i >= 0; i--) {
        if (self->flags & 2 || i == 0) {
            Stream_Read(g_fileReader, file, header, 16, 1);
            sizes[i] = PSXTexMap_ReadLevel(self, file, depth, &self->levels[i], header);
            if (sizes[i] == 0)
                goto out;
            total += sizes[i];
        } else {
            Stream_Read(g_fileReader, file, header, 16, 1);
            total += PSXTexMap_SkipLevel(self, file, depth, header[0], header[1]);
        }
        if (i == 0) {
            self->width = header[1];
            self->height = header[0];
        }
    }
    self->levelCount = (self->flags & 2) ? levels : 1;
    switch (depth) {
    case 0:
        if (self->flags & 0x10)
            PSXTexMap_BuildTransfers(self, 0x6c, self->flags);
        else
            PSXTexMap_BuildTransfers(self, 0x12, self->flags);
        break;
    case 1:
        if (self->flags & 0x10)
            PSXTexMap_BuildTransfers(self, 0x6c, self->flags);
        else
            PSXTexMap_BuildTransfers(self, 0x12, self->flags);
        break;
    case 2:
        PSXTexMap_BuildTransfers(self, 10, self->flags);
        break;
    }
    return 1;
out:
    return 1;
}

/* 0x0015a260 (224 B) skips a level of a .pst file; the bytes skipped */
s32 PSXTexMap_SkipLevel(PSXTexMap *self, s64 file, s32 depth, s32 height, s32 width)
{
    s32 size = 0;

    switch (depth) {
    case 0:
        size = (s32)(0.5f * (float)(width * height));
        File_Seek(g_fileReader, file, size, 1);
        break;
    case 1:
        size = width * height;
        File_Seek(g_fileReader, file, size, 1);
        break;
    case 2:
        Stream_Read(g_fileReader, file, &size, 4, 1);
        File_Seek(g_fileReader, file, size, 1);
        break;
    }
    return size;
}

/* 0x0015a340 (1060 B) reads a level of a .pst file (header: height,
   width) into lv: a 16-bit one whole with its 16-byte tag, an 8-bit one
   swizzled when it can be (the time spent is kept); the bytes read, 0 when
   the level cannot be made */
s32 PSXTexMap_ReadLevel(PSXTexMap *self, s64 file, s32 depth, TexLevel *lv, s32 *header)
{
    s32   size = 0;
    float start;
    u8   *swizzled;

    switch (depth) {
    case 0:
        if (!PSXTexMap_AllocLevel(self, depth, lv, header))
            return 0;
        size = self->bpp * (header[1] * header[0]) >> 3;
        File_ReadBytes(g_fileReader, file, lv->data, size);
        break;
    case 1:
        if (!PSXTexMap_AllocLevel(self, depth, lv, header))
            return 0;
        size = self->bpp * (header[1] * header[0]) >> 3;
        File_ReadBytes(g_fileReader, file, lv->data, size);
        if (g_texSwizzle8 != 0 && Tex_SwizzleWidth(header[1]) != 0) {
            start = Timer_Ms();
            size = header[1] * header[0];
            swizzled = (u8 *)Mem_AllocAligned(0x80, size, kFile, 971);
            Tex_Swizzle8(header[1], header[0], (u8 *)lv->data, swizzled);
            Mem_Free(lv->data, kFile, 973);
            lv->data = swizzled;
            BIT_OF(lv->flags, 0, 2) = 1;
            g_texSwizzleMs += (u32)Timer_Ms() - (u32)start;
        } else {
            BIT_OF(lv->flags, 0, 2) = 0;
        }
        break;
    case 2:
        Stream_Read(g_fileReader, file, &size, 4, 1);
        if (!PSXTexMap_AllocTagged(self, lv, size, header))
            return 0;
        Stream_Read(g_fileReader, file, lv->texels, 1, (u32)lv->texelSize);
        lv->texelSize -= 16;
        lv->data = lv->texels;
        lv->texels += 16;
        break;
    }
    return size;
}

/* the levels counted for a match below, 1 .. 6 */
static inline s32 Levels_Searched(s32 n)
{
    n = (n > 1) ? n : 1;
    return (n > 6) ? 6 : n;
}
#define LEVELS_SEARCHED(n)      Levels_Searched(n)

/* LoadLevels' body (inlined). Its variables are reused as in the original
   (levelW and k also count the offset table, n the levels of the 16-bit
   file, pos a level's size): MWCC numbers the parts of a split variable by
   its first use, and that decides the registers */
static inline int PSXTexMap_LoadLevels_In(PSXTexMap *self, s64 file, s32 width, s32 height, s32 minSize, s32 srcFormat, s32 &size, s32 format, u32 flags, Clut *clut)
{
    s32 levelW;
    u8 *swizzled;
    u8 *buf = NULL;
    u32 key = 0xff00ff;
    s32 offsets[12];
    s32 j;
    s32 levelH;
    s32 k;
    s32 top;
    s32 last;
    s32 i;
    s32 n;
    s32 bits;
    s32 created;
    s32 srcLayout;
    void *data;
    float start;
    TexLevel *dst;
    TexLevel *lv;
    s32 pos;

    srcLayout = Tex_FormatLayout(srcFormat);
    created = 0;
    BIT_OF(self->cacheFlags, 0, 0) = Tex_0016bed0(srcFormat);
    if (self->cacheFlags & TEXCACHE_16BIT) {
        format = TEXFMT_1555;
        if (srcFormat == 0x20)
            srcFormat = 0x22;
        else
            srcFormat = 0x21;
    } else {
        BIT_OF(self->cacheFlags, 0, 3) = 1;
    }
    memset(offsets, 0, sizeof(offsets));
    self->bpp = Tex_LayoutBits(format);
    self->flags = flags;
    if (self->cacheFlags & TEXCACHE_16BIT)
        self->flags &= ~0x10;
    if (clut != NULL && (srcFormat == 0x27 || srcFormat == 0x28)) {
        self->clut8 = clut;
        VIRTUAL_CALL(self->clut8, vptr, 0x0c, void (*)(Clut *))(self->clut8);     /* AddRef */
    }
    if (!(self->cacheFlags & TEXCACHE_16BIT)) {
        bits = Tex_LayoutBits(format);
        n = Tex_LayoutBits(srcLayout);
        if (!TEXCACHE_CALL(TEXCACHE_SLOT_BUFFER_A)(g_textureCache,
                                                   width * height * ((bits < n) ? n : bits) >> 3))
            return 0;
        last = Tex_LayoutBits(format);
        n = Tex_LayoutBits(srcLayout);
        buf = (u8 *)TEXCACHE_CALL(TEXCACHE_SLOT_BUFFER_B)(
            g_textureCache, (width * height * ((last < n) ? n : last) >> 3) + 4);
        if (buf == NULL)
            return 0;
    }

    if (Tex_0016bc30(srcFormat)) {
        /* a chain of levels, smallest first, through an offset table */
        if (!(self->cacheFlags & TEXCACHE_16BIT)) {
            if (!PSXTEXMAP_CALL(self, PSXTEXMAP_SLOT_CREATE,
                                int (*)(PSXTexMap *, void *, s32, s32, s32, s32, s32, s32, u32,
                                        Clut *))(self, NULL, width, height, width, minSize,
                                                 srcLayout, format, flags, NULL))
                return 0;
            created = 1;
        } else {
            self->width = width;
            self->height = height;
            self->minSize = 16;
        }
        self->levelCount = 0;
        levelW = (g_texSequential != 0) ? 16 : 1;
        k = 0;
        do {
            pos = File_Tell(g_fileReader, file);
            if (Stream_Read(g_fileReader, file, &offsets[k], 4, 1) != 1)
                return 0;
            if (g_texSequential != 0)
                offsets[k] = 0;
            else
                offsets[k] += pos;
            levelW <<= 1;
            k++;
            self->levelCount++;
        } while (!(width < levelW));
        last = k;
        pos = File_Tell(g_fileReader, file);
        if (Stream_Read(g_fileReader, file, &offsets[last], 4, 1) != 1)
            return 0;
        if (g_texSequential != 0)
            offsets[last] = 0;
        else
            offsets[last] += pos;
        if (flags & 2)
            self->levelCount = (self->levelCount < 6) ? self->levelCount : 6;
        else
            self->levelCount = 1;
        top = last - 1;
        if (g_texSequential != 0)
            k = 0;
        else
            k = (self->cacheFlags & TEXCACHE_16BIT) ? 4 : 3;
        levelH = levelW = (self->cacheFlags & TEXCACHE_16BIT) ? 16 : 8;
        do {
            if (self->cacheFlags & TEXCACHE_16BIT) {
                if (g_texSequential != 0) {
                    Stream_Read(g_fileReader, file, &size, 4, 1);
                } else {
                    File_Seek(g_fileReader, file, offsets[k], 0);
                    Stream_Read(g_fileReader, file, &size, 4, 1);
                }
                self->levels[top - k].texelSize = size;
                self->levels[top - k].texels = (u8 *)Mem_AllocAligned(0x80, size, kFile, 1192);
                g_texBytes16 += size;
                Stream_Read(g_fileReader, file, self->levels[top - k].texels, 1, size);
                self->levels[top - k].width = levelW;
                self->levels[top - k].height = levelH;
                self->levels[top - k].width16 = (u16)self->levels[top - k].width;
                lv = &self->levels[top - k];
                lv->tbw = (lv->width / 64 > 1) ? lv->width / 64 : 1;
                TEX_LOG2_TO(lv->tw, lv->width);
                TEX_LOG2_TO(lv->th, lv->height);
                lv->xferWidth = lv->width;
                lv->xferHeight = lv->height;
                lv->blocks = PSXTexMap_VramBlocks(self, self->bpp, lv->xferWidth, lv->xferHeight);
                lv->texelSize -= 16;
                lv->data = lv->texels;
                lv->texels += 16;
            } else {
                size = levelW * Tex_FormatBits(srcFormat) >> 3;
                File_Seek(g_fileReader, file, offsets[k], 0);
                if ((Stream_Read(g_fileReader, file, buf, size, levelH) != levelH) != 0)
                    return 0;
            }
            if (!(self->cacheFlags & TEXCACHE_16BIT)) {
                /* into the level of that width, else level 0 */
                data = self->levels[0].data;
                dst = &self->levels[0];
                if (!(levelW < minSize)) {
                    for (j = 0; j < LEVELS_SEARCHED(self->levelCount - 2); j++) {
                        if (self->levels[j].width == levelW) {
                            data = self->levels[j].data;
                            dst = &self->levels[j];
                        }
                    }
                }
                Pixtrans_Convert(data, buf, levelW, levelH, levelW, levelW, self->format, srcLayout,
                                 0, NULL, 0x80, key, 1);
                Tex_SwapRB(data, srcLayout, levelW, levelH);
                Tex_SwapRB32(&key, self->format);
                if (self->format == TEXFMT_8BIT && g_texSwizzle8 != 0 &&
                    Tex_SwizzleWidth(dst->xferWidth) != 0) {
                    start = Timer_Ms();
                    swizzled = (u8 *)Mem_AllocAligned(0x80, dst->xferWidth * dst->xferHeight, kFile,
                                                      1276);
                    Tex_Swizzle8(dst->xferWidth, dst->xferHeight, (u8 *)dst->data, swizzled);
                    Mem_Free(dst->data, kFile, 1278);
                    dst->data = swizzled;
                    BIT_OF(dst->flags, 0, 2) = 1;
                    g_texSwizzleMs += (u32)Timer_Ms() - (u32)start;
                } else {
                    BIT_OF(dst->flags, 0, 2) = 0;
                }
            }
            k++;
            levelW <<= 1;
            levelH <<= 1;
        } while (!(width < levelW));
        self->levelCount = (self->levelCount < 6) ? self->levelCount : 6;
        if (self->cacheFlags & TEXCACHE_16BIT)
            self->format = Tex_FormatLayout(srcFormat);
        if (!created) {
            if (self->flags & 0x10)
                PSXTexMap_BuildTransfers(self, 0x2436, self->flags);
            else
                PSXTexMap_BuildTransfers(self, 10, self->flags);
        }
        return 1;
    }

    /* one level */
    /* one level */
    if (self->cacheFlags & TEXCACHE_16BIT) {
        self->width = width;
        self->height = height;
        self->minSize = self->width;
        self->levelCount = 0;
        i = 0;
        levelW = width;
        do {
            File_Tell(g_fileReader, file);
            if (Stream_Read(g_fileReader, file, &offsets[i], 4, 1) != 1)
                return 0;
            offsets[i] = 0;
            levelW <<= 1;
            i++;
            self->levelCount++;
        } while (!(width < levelW));
        File_Tell(g_fileReader, file);
        if (Stream_Read(g_fileReader, file, &offsets[i], 4, 1) != 1)
            return 0;
        offsets[i] = 0;
        self->levelCount = 1;
        top = i - 1;
        n = 0;
        levelW = self->width;
        levelH = self->height;
        do {
            k = top - n;
            size = offsets[k + 1] - offsets[k];
            Stream_Read(g_fileReader, file, &size, 4, 1);
            self->levels[k].texelSize = size;
            self->levels[k].texels = (u8 *)Mem_AllocAligned(0x80, size, kFile, 1407);
            g_texBytes16 += (u32)size;
            pos = self->levels[k].texelSize;
            if (Stream_Read(g_fileReader, file, self->levels[k].texels, 1, pos) != pos)
                return 0;
            self->levels[k].width = levelW;
            self->levels[k].height = levelH;
            self->levels[k].width16 = (u16)self->levels[k].width;
            lv = &self->levels[k];
            lv->tbw = (lv->width / 64 > 1) ? lv->width / 64 : 1;
            TEX_LOG2_TO(lv->tw, lv->width);
            TEX_LOG2_TO(lv->th, lv->height);
            lv->xferWidth = lv->width;
            lv->xferHeight = lv->height;
            lv->blocks = PSXTexMap_VramBlocks(self, self->bpp, lv->xferWidth,
                                              lv->xferHeight);
            levelW <<= 1;
            levelH <<= 1;
            n++;
            lv->texelSize -= 16;
            lv->data = lv->texels;
            lv->texels += 16;
        } while (!(width < levelW));
        self->format = Tex_FormatLayout(srcFormat);
        if (self->flags & 0x10)
            PSXTexMap_BuildTransfers(self, 0x2436, self->flags);
        else
            PSXTexMap_BuildTransfers(self, 10, self->flags);
        return 1;
    }
    size = width * height * Tex_FormatBits(srcFormat) >> 3;
    if (Stream_Read(g_fileReader, file, buf, 1, size) != size)
        return 0;
    return PSXTEXMAP_CALL(self, PSXTEXMAP_SLOT_CREATE,
                          int (*)(PSXTexMap *, void *, s32, s32, s32, s32, s32, s32, u32,
                                  Clut *))(self, buf, width, height, width, minSize,
                                           srcLayout, format, flags, NULL);
}

/* 0x0015a770 (3904 B) vtable slot 8: a width x height texture of file
   format srcFormat (TextureMapManager.cpp's ids) read from file at
   format, mipmapped with flags bit 1 (the file's chain from minSize up).
   The .tri formats (0x1f-0x24) keep their 16-bit levels whole as they
   are in the file (TEXCACHE_16BIT); the others are read through the
   cache's scratch buffer and converted (Pixtrans) into the levels slot 9
   made. clut is taken for the 8-bit formats 0x27/0x28. With
   g_texSequential the levels follow each other instead of being found
   through the offset table. size is used as a variable. 0 on a short
   read */
int PSXTexMap_LoadLevels(PSXTexMap *self, s64 file, s32 width, s32 height, s32 minSize, s32 srcFormat, s32 size, s32 format, u32 flags, Clut *clut)
{
    return PSXTexMap_LoadLevels_In(self, file, width, height, minSize, srcFormat, size, format, flags, clut);
}

/* 0x0015b6b0 (1028 B) the GS transfers of the texture (each PacketBuffer
   of size): per level when mipmapped (advancing level), else one for level
   0; 4 and 8-bit ones with their CLUT, 8-bit ones uploaded as PSMCT32 at
   half the size when swizzled. Nothing for a prebuilt level 0 */
void PSXTexMap_BuildTransfers(PSXTexMap *self, s32 size, u32 flags)
{
    TexLevel *img;
    s32 i;
    s32 j;
    s32 psm;
    s32 tbw;
    s32 bits;
    s32 w;
    s32 h;

    if (flags & 0x10) {
        for (i = 0; i < 6; i++)
            TextureTransfer_Init(&self->xfer[i], size);
    } else {
        TextureTransfer_Init(&self->xfer[0], size);
    }
    img = PSXTexMap_GetImage(self);
    if (img->flags & TEXLEVEL_PREBUILT)
        return;
    switch (self->bpp) {
    case 32:
    case 24:
    case 16:
        switch (self->bpp) {
        case 32:
            psm = 0;                                        /* PSMCT32 */
            break;
        case 24:
            psm = 1;                                        /* PSMCT24 */
            break;
        case 16:
            psm = 2;                                        /* PSMCT16 */
            break;
        }
        if (self->flags & 0x10) {
            for (j = 0; j < self->levelCount; j++) {
                TextureTransfer_BuildLevel(&self->xfer[j], self, -1, psm, self->bpp, 0);
                self->level++;
            }
        } else {
            TextureTransfer_BuildImage(&self->xfer[0], NULL, -1, img->xferWidth, img->xferHeight,
                                       0, 0, psm, self->bpp, 0);
        }
        break;
    case 8:
        if (g_texSwizzle8 != 0 && Tex_SwizzleWidth(img->xferWidth) != 0 &&
            BIT_OF(img->flags, 0, 2)) {
            w = img->xferWidth / 2;
            h = img->xferHeight / 2;
            tbw = img->tbw / 2;
            bits = 32;
        } else {
            w = img->xferWidth;
            bits = 8;
            h = img->xferHeight;
            tbw = img->tbw;
        }
        if (self->flags & 0x10) {
            for (j = 0; j < self->levelCount; j++) {
                TextureTransfer_BuildClutLevel(&self->xfer[j], self, self->clut8->colors, -1, -1,
                                               0x13, 0, 1);         /* PSMT8 */
                self->level++;
            }
        } else {
            TextureTransfer_BuildClutImage(&self->xfer[0], NULL, self->clut8->colors, -1, -1, w,
                                           h, 0, 0, 0x13, 0, bits, tbw);
        }
        break;
    case 4:
        if (self->flags & 0x10) {
            for (j = 0; j < self->levelCount; j++) {
                TextureTransfer_BuildClutLevel(&self->xfer[j], self, self->clut4->colors, -1, -1,
                                               0x14, 0, 1);         /* PSMT4 */
                self->level++;
            }
        } else {
            TextureTransfer_BuildClutImage(&self->xfer[0], NULL, self->clut4->colors, -1, -1,
                                           img->xferWidth, img->xferHeight, 0, 0, 0x14, 0,
                                           self->bpp, img->tbw);
        }
        break;
    }
}

/* --------------------------------------------------------------- part 3 */

/* TEX0.TBW of a level width: in 64 texels, at least 1, or an even number
   of at least 2 for 4 and 8-bit texels (inlined) */
#define LEVEL_TBW(self, w, tbw)                                             \
    do {                                                                    \
        if ((self)->bpp == 8 || (self)->bpp == 4) {                         \
            (tbw) = ((w) / 64 > 2) ? (w) / 64 : 2; \
            (tbw) += (tbw) % 2;                                             \
        } else {                                                            \
            (tbw) = ((w) / 64 > 1) ? (w) / 64 : 1; \
        }                                                                   \
    } while (0)

/* 0x0015bac0 (1228 B) the texels of every level, from level 0 at the
   texture's size halving down to 8 x 8; 0 when the renderer cannot draw
   the format or memory runs out */
int PSXTexMap_AllocLevels(PSXTexMap *self)
{
    s32       size, w, h, i;

    if (VIRTUAL_CALL_AT(0x50, RT_SLOT_SUPPORTS_FORMAT, int (*)(Renderer *, s32))(g_renderer,
                                                                                    self->format)) {
        size = self->bpp * (self->height * self->width) >> 3;
        self->levels[0].data = Mem_AllocAligned(0x80, size, kFile, 1647);
        g_texBytes += size;
        self->levels[0].width = self->width;
        self->levels[0].height = self->height;
        self->levels[0].width16 = (u16)self->width;
        TEX_LOG2_TO(self->levels[0].tw, self->width);
        TEX_LOG2_TO(self->levels[0].th, self->height);
        LEVEL_TBW(self, self->width, self->levels[0].tbw);
        self->levels[0].xferWidth = self->width;
        self->levels[0].xferHeight = self->height;
        self->levels[0].blocks = PSXTexMap_VramBlocks(self, self->bpp, self->width, self->height);
        BIT_OF(self->levels[0].flags, 0, 2) = 0;
        if (self->levels[0].data != NULL) {
            if (self->levelCount > 1) {
                w = self->width;
                h = self->height;
                for (i = 1; i < self->levelCount; i++) {
                    TexLevel *lv;

                    w >>= 1;
                    lv = &self->levels[i];
                    h >>= 1;
                    w = (w > 8) ? w : 8;
                    h = (h > 8) ? h : 8;
                    size = self->bpp * (w * h) >> 3;
                    lv->data = Mem_AllocAligned(0x80, size, kFile, 1691);
                    g_texBytes += size;
                    if (lv->data == NULL)
                        goto fail;
                    lv->width = w;
                    lv->height = h;
                    lv->width16 = (u16)lv->width;
                    LEVEL_TBW(self, w, lv->tbw);
                    TEX_LOG2_TO(lv->tw, lv->width);
                    TEX_LOG2_TO(lv->th, lv->height);
                    lv->xferWidth = lv->width;
                    lv->xferHeight = lv->height;
                    lv->blocks = PSXTexMap_VramBlocks(self, self->bpp, lv->xferWidth, lv->xferHeight);
                    BIT_OF(lv->flags, 0, 2) = 0;
                }
            }
            return 1;
        }
    }
fail:
    return 0;
}

/* 0x0015bf90 (568 B) the texels of a level of header's size (height,
   width) at the bits of a depth class; 0 when memory runs out */
int PSXTexMap_AllocLevel(PSXTexMap *self, s32 depth, TexLevel *lv, s32 *header)
{
    s32 bits = Tex_DepthBits(depth);
    s32 h = header[0];
    s32 w = header[1];
    s32 size = bits * (h * w) >> 3;

    lv->data = Mem_AllocAligned(0x80, size, kFile, 1749);
    g_texBytes += size;
    lv->width = w;
    lv->height = h;
    lv->width16 = (u16)w;
    TEX_LOG2_TO(lv->tw, w);
    TEX_LOG2_TO(lv->th, h);
    LEVEL_TBW(self, w, lv->tbw);
    lv->xferWidth = w;
    lv->xferHeight = h;
    lv->blocks = PSXTexMap_VramBlocks(self, self->bpp, lv->xferWidth, lv->xferHeight);
    BIT_OF(lv->flags, 0, 2) = 0;
    if (lv->data != NULL)
        return 1;
    return 0;
}

/* 0x0015c1d0 (440 B) the block of a 16-bit level read whole (size bytes
   with its tag) of header's size; 0 when memory runs out */
int PSXTexMap_AllocTagged(PSXTexMap *self, TexLevel *lv, u32 size, s32 *header)
{
    lv->texelSize = size;
    lv->texels = (u8 *)Mem_AllocAligned(0x80, size, kFile, 1800);
    if (lv->texels != NULL) {
        g_texBytes16 += size;
        lv->width = header[1];
        lv->height = header[0];
        lv->width16 = (u16)lv->width;
        lv->tbw = (lv->width / 64 > 1) ? lv->width / 64 : 1;
        TEX_LOG2_TO(lv->tw, lv->width);
        TEX_LOG2_TO(lv->th, lv->height);
        lv->xferWidth = lv->width;
        lv->xferHeight = lv->height;
        lv->blocks = PSXTexMap_VramBlocks(self, self->bpp, lv->xferWidth, lv->xferHeight);
        BIT_OF(lv->flags, 0, 2) = 0;
        return 1;
    }
    return 0;
}

/* 0x0015c390 (48 B) sends the transfer of the level drawn (level 0's
   without mips) */
void PSXTexMap_Send(PSXTexMap *self, s32 wait)
{
    TextureTransfer_Send((self->flags & 0x10) ? &self->xfer[self->level] : &self->xfer[0], wait);
}

/* 0x0015c3c0 (288 B) the transfer of a 16/24/32-bit level for VRAM block
   tbp: level 0's image from data, or (mipmapped) the level drawn, rebuilt
   when the LOD range changed since it was built */
void PSXTexMap_PrepareDirect(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv, void *data)
{
    s32 psm, lodChanged;

    switch (self->bpp) {
    case 32:
        psm = 0;                                            /* PSMCT32 */
        break;
    case 24:
        psm = 1;                                            /* PSMCT24 */
        break;
    case 16:
        psm = 2;                                            /* PSMCT16 */
        break;
    }
    if (self->flags & 0x10) {
        if (self->lodMin != self->lodMax)
            BIT_OF(self->cacheFlags, 0, 2) = 1;
        lodChanged = BIT_OF(self->cacheFlags, 0, 2);
        if (lodChanged != self->xferLod[self->level]) {
            TextureTransfer_BuildLevel(&self->xfer[self->level], self, tbp, psm, self->bpp,
                                       lodChanged);
            self->xferLod[self->level] = BIT_OF(self->cacheFlags, 0, 2);
        } else {
            TextureTransfer_UpdateLevel(&self->xfer[self->level], self, tbp, psm, lodChanged);
        }
    } else {
        TextureTransfer_UpdateImage(&self->xfer[0], data, tbp, lv->xferWidth, lv->xferHeight, psm,
                                    self->bpp);
    }
}

/* 0x0015c4e0 (376 B) the transfer of an 8-bit level and its CLUT (cbp);
   swizzled ones go as PSMCT32 at half the size */
void PSXTexMap_PrepareClut8(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv, void *data)
{
    s32 w, h, tbw, bits;

    if (g_texSwizzle8 != 0 && Tex_SwizzleWidth(lv->xferWidth) != 0 &&
        (BIT_OF(lv->flags, 0, 2))) {
        w = lv->xferWidth / 2;
        h = lv->xferHeight / 2;
        tbw = lv->tbw / 2;
        bits = 32;
    } else {
        w = lv->xferWidth;
        bits = 8;
        h = lv->xferHeight;
        tbw = lv->tbw;
    }
    if (self->flags & 0x10)
        TextureTransfer_UpdateClutLevel(&self->xfer[self->level], self, self->clut8->colors, tbp,
                                        cbp, 0x13, 0, 1);   /* PSMT8 */
    else
        TextureTransfer_UpdateClutImage(&self->xfer[0], data, self->clut8->colors, tbp, cbp, w,
                                        h, 0x13, 0, bits, tbw);
}

/* 0x0015c660 (160 B) the transfer of a 4-bit level and its CLUT */
void PSXTexMap_PrepareClut4(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv, void *data)
{
    if (self->flags & 0x10)
        TextureTransfer_UpdateClutLevel(&self->xfer[self->level], self, self->clut4->colors, tbp,
                                        cbp, 0x14, 0, 1);   /* PSMT4 */
    else
        TextureTransfer_UpdateClutImage(&self->xfer[0], data, self->clut4->colors, tbp, cbp,
                                        lv->xferWidth, lv->xferHeight, 0x14, 0, self->bpp,
                                        lv->tbw);
}

/* 0x0015c700 (428 B) the transfer that uploads lv (texels at data) to VRAM
   block tbp, the CLUT to cbp: by depth, or for a prebuilt level its image
   (packed 16/32-bit ones their own way); the transfer of the level drawn
   (level 0's without mips) */
TextureTransfer *PSXTexMap_PrepareTransfer(PSXTexMap *self, s32 tbp, s32 cbp, TexLevel *lv,
                                           void *data)
{
    s32 psm;

    if (BIT_OF(lv->flags, 0, 0)) {
        TextureTransfer *x = &self->xfer[0];

        if (!BIT_OF(lv->flags, 0, 1)) {
            switch (self->bpp) {
            case 4:  psm = 0x14; break;
            case 8:  psm = 0x13; break;
            case 16: psm = 2; break;
            case 32: psm = 0; break;
            default: psm = -1; break;
            }
            TextureTransfer_BuildImage(x, data, tbp, lv->xferWidth, lv->xferHeight, 0, 0,
                                       psm, self->bpp, lv->width16);
        } else if (self->bpp == 32) {
            TextureTransfer_BuildPacked32(x, data, tbp, lv->xferWidth, lv->xferHeight, 0,
                                          0, lv->width16);
        } else {
            TextureTransfer_BuildPacked16(x, data, tbp, lv->xferWidth, lv->xferHeight, 0,
                                          0, lv->width16);
        }
    } else {
        switch (self->bpp) {
        case 32:
        case 24:
        case 16:
            PSXTexMap_PrepareDirect(self, tbp, cbp, lv, data);
            break;
        case 8:
            PSXTexMap_PrepareClut8(self, tbp, cbp, lv, data);
            break;
        case 4:
            PSXTexMap_PrepareClut4(self, tbp, cbp, lv, data);
            break;
        }
    }
    if (!(self->flags & 0x10))
        return &self->xfer[0];
    return &self->xfer[self->level];
}

/* --------------------------------------------------------------- part 4 */

/* 0x0015c8b0 (736 B) vtable slot 9: a width x height texture at format
   (8888/4444 to 8888, 888, 1555/565/555 to 1555, 8) of minSize and flags,
   its levels allocated when there are none; pixels (pitch wide, of
   srcLayout; red and blue swapped in place but for 888) are converted
   into level 0, and with flags bit 1 the mips are built from it */
int PSXTexMap_Create(PSXTexMap *self, void *pixels, s32 width, s32 height, s32 pitch,
                     s32 minSize, s32 srcLayout, s32 format, u32 flags, Clut *clut)
{
    u32 key = 0xff00ff;
    s32 w;

    self->width = width;
    self->height = height;
    self->minSize = minSize;
    self->flags = flags;
    if (self->cacheFlags & TEXCACHE_16BIT)
        self->flags &= ~0x10;
    switch (format) {
    case TEXFMT_8BIT:
        BIT_OF(self->cacheFlags, 0, 3) = 0;
        format = TEXFMT_8BIT;
        break;
    case TEXFMT_555:
    case TEXFMT_565:
    case TEXFMT_1555:
        BIT_OF(self->cacheFlags, 0, 3) = 1;
        format = TEXFMT_1555;
        break;
    case TEXFMT_888:
        BIT_OF(self->cacheFlags, 0, 3) = 1;
        format = TEXFMT_888;
        break;
    case TEXFMT_4444:
    case TEXFMT_8888:
        BIT_OF(self->cacheFlags, 0, 3) = 1;
        format = TEXFMT_8888;
        break;
    }
    self->bpp = Tex_LayoutBits(format);
    self->format = format;
    self->levelCount = 1;
    if (flags & 2) {
        for (w = self->width; self->minSize < w; w >>= 1)
            self->levelCount++;
        if (self->levelCount > 6)
            self->levelCount = 6;
    }
    if (self->levels[0].data == NULL)
        PSXTexMap_AllocLevels(self);
    if (pixels != NULL) {
        if (format != TEXFMT_888)
            Tex_SwapRB(pixels, srcLayout, width, height);
        Tex_SwapRB32(&key, self->format);
        Pixtrans_Convert(self->levels[0].data, pixels, width, height, pitch, pitch, self->format,
                         srcLayout, 0, NULL, 0x80, key, 1);
        if (flags & 2)
            PSXTEXMAP_CALL(self, PSXTEXMAP_SLOT_BUILD_MIPS, int (*)(PSXTexMap *, s32))(self, 2);
    }
    if (self->flags & 0x10)
        PSXTexMap_BuildTransfers(self, 0x2436, self->flags);
    else if (format == TEXFMT_4BIT || format == TEXFMT_8BIT)
        PSXTexMap_BuildTransfers(self, 0x12, self->flags);
    else
        PSXTexMap_BuildTransfers(self, 10, self->flags);
    return 1;
}

/* the levels a texture's search runs over: 1 to 6 (inlined) */
static inline s32 Tex_SearchedLevels(s32 n)
{
    n = (n > 1) ? n : 1;
    if (n > 6)
        n = 6;
    return n;
}

/* 0x0015cb90 (1072 B) vtable slot 10: a copy; with TEXCACHE_SHARED its
   levels use the same texels (prebuilt), else they are copied. The mips
   halve down to 1 x 1 here, and level 0 keeps tw/th unset */
PSXTexMap *PSXTexMap_Clone(PSXTexMap *self)
{
    TexLevel  *dst, *src;
    PSXTexMap *copy;
    s32        w, h, size, i;

    copy = (PSXTexMap *)Mem_New(0x280, kFile, 2214);
    if (copy != NULL)
        copy = PSXTexMap_ctor(copy, 1);
    copy->width = self->width;
    copy->height = self->height;
    copy->levelCount = self->levelCount;
    copy->format = self->format;
    copy->bpp = self->bpp;
    BIT_OF(copy->cacheFlags, 0, 1) = BIT_OF(self->cacheFlags, 0, 1);
    copy->flags = self->flags;
    w = copy->width;
    h = copy->height;
    size = self->bpp * (self->height * self->width) >> 3;
    if (!BIT_OF(self->cacheFlags, 0, 1)) {
        copy->levels[0].data = Mem_AllocAligned(0x80, size, kFile, 2230);
        g_texBytes += size;
        memcpy(copy->levels[0].data, self->levels[0].data, size);
    } else {
        copy->levels[0].data = self->levels[0].data;
        BIT_OF(copy->levels[0].flags, 0, 1) = BIT_OF(self->levels[0].flags, 0, 1);
        BIT_OF(copy->levels[0].flags, 0, 0) = 1;
    }
    copy->levels[0].width = self->width;
    copy->levels[0].height = self->height;
    copy->levels[0].width16 = (u16)copy->levels[0].width;
    copy->levels[0].tbw = (self->levels[0].width / 64 > 1) ? self->levels[0].width / 64 : 1;
    copy->levels[0].xferWidth = copy->levels[0].width;
    copy->levels[0].xferHeight = copy->levels[0].height;
    copy->levels[0].blocks = PSXTexMap_VramBlocks(self, self->bpp, copy->levels[0].xferWidth,
                                                  copy->levels[0].xferHeight);
    for (i = 1; i < Tex_SearchedLevels(self->levelCount - 1); i++) {
        w >>= 1;
        dst = &copy->levels[i];
        src = &self->levels[i];
        h >>= 1;
        w = (w > 1) ? w : 1;
        h = (h > 1) ? h : 1;
        size = self->bpp * (w * h) >> 3;
        if (!BIT_OF(self->cacheFlags, 0, 1)) {
            dst->data = Mem_AllocAligned(0x80, size, kFile, 2260);
            g_texBytes += size;
            memcpy(dst->data, src->data, size);
        } else {
            dst->data = src->data;
            BIT_OF(dst->flags, 0, 1) = BIT_OF(src->flags, 0, 1);
            BIT_OF(dst->flags, 0, 0) = 1;
        }
        dst->width = w;
        dst->height = h;
        dst->width16 = (u16)dst->width;
        dst->tbw = src->tbw;
        TEX_LOG2_TO(copy->levels[i].tw, src->width);
        TEX_LOG2_TO(copy->levels[i].th, src->height);
        dst->xferWidth = dst->width;
        dst->xferHeight = dst->height;
    }
    return copy;
}

/* 0x0015cfc0 (8 B) vtable slot 11 */
int PSXTexMap_virtual_11(PSXTexMap *self)
{
    return 1;
}

/* 0x0015cfd0 (8 B) vtable slot 12 */
int PSXTexMap_virtual_12(PSXTexMap *self)
{
    return 1;
}

/* 0x0015cfe0 (8 B) vtable slot 14: nothing */
void PSXTexMap_virtual_14(PSXTexMap *self)
{
}

/* 0x0015cff0 (8 B) vtable slot 13 */
int PSXTexMap_virtual_13(PSXTexMap *self)
{
    return 1;
}

/* 0x0015d000 (312 B) vtable slot 18: each mip from the one above, halved
   (8 x 8 at least) by Pixtrans (8-bit point sampled, the rest with filter
   as the halving flags); not for shared texels; 0 without level 0 */
int PSXTexMap_BuildMips(PSXTexMap *self, s32 filter)
{
    void *prev;
    s32 i, h, w, prevW;

    if (!(BIT_OF(self->cacheFlags, 0, 1))) {
        prev = self->levels[0].data;
        if (prev == NULL)
            goto fail;
        w = self->width;
        h = self->height;
        prevW = w;
        for (i = 1; i < self->levelCount; i++) {
            w >>= 1;
            w = (w > 8) ? w : 8;
            h >>= 1;
            h = (h > 8) ? h : 8;
            if (self->format == TEXFMT_8BIT)
                Pixtrans_Shrink8((u8 *)self->levels[i].data, (const u8 *)prev, w, h, w, prevW);
            else
                Pixtrans_Reduce(self->levels[i].data, prev, w, h, w, prevW, 1, self->format, NULL,
                                filter);
            prev = self->levels[i].data;
            prevW = w;
        }
    }
    return 1;
fail:
    return 0;
}

/* 0x0015d140 (8 B) vtable slot 21: nothing */
void PSXTexMap_virtual_21(PSXTexMap *self)
{
}

/* 0x0015d150 (84 B) vtable slot 16: level 0 texels and their row bytes */
void *PSXTexMap_GetPixels(PSXTexMap *self, s32 arg, s64 *pitch)
{
    if (pitch != NULL)
        *pitch = self->width * Tex_LayoutBits(self->format) >> 3;
    return self->levels[0].data;
}

/* 0x0015d1b0 (8 B) vtable slot 17 */
int PSXTexMap_virtual_17(PSXTexMap *self)
{
    return 1;
}

/* 0x0015d1c0 (8 B) vtable slot 19 */
int PSXTexMap_virtual_19(PSXTexMap *self)
{
    return 0;
}

/* 0x0015d1d0 (8 B) vtable slot 20 */
int PSXTexMap_virtual_20(PSXTexMap *self)
{
    return 0;
}

/* 0x0015d1e0 (8 B) vtable slot 22 */
int PSXTexMap_virtual_22(PSXTexMap *self)
{
    return 0;
}

/* 0x0015d1f0 (176 B) vtable slot 6: the format, then the bytes of the
   levels read whole (16-bit) or of the other levels */
void PSXTexMap_GetSizes(PSXTexMap *self, s32 *sizes)
{
    s32 i, total = 0;
    TexLevel *lv;

    sizes[1] = 0;
    sizes[2] = 0;
    if (BIT_OF(self->cacheFlags, 0, 0)) {
        for (i = 0; i < 6; i++) {
            lv = &self->levels[i];
            if (lv->data != NULL)
                total += lv->texelSize;
        }
        sizes[1] = total;
    } else {
        for (i = 0; i < 6; i++) {
            lv = &self->levels[i];
            if (lv->data != NULL)
                total += self->bpp * (lv->width * lv->height) >> 3;
        }
        sizes[2] = total;
    }
    sizes[0] = self->format;
}

/* the CLUT entry of an 8-bit texel: bits 3 and 4 swapped, as the GS stores
   256-colour CLUTs (also used by ScreenTextFontManager.cpp) */
const u8 g_clutIndex8[256] = {                  /* 0x00404870 */
    0, 1, 2, 3, 4, 5, 6, 7, 16, 17, 18, 19, 20, 21, 22, 23,
    8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 48, 49, 50, 51, 52, 53, 54, 55,
    40, 41, 42, 43, 44, 45, 46, 47, 56, 57, 58, 59, 60, 61, 62, 63,
    64, 65, 66, 67, 68, 69, 70, 71, 80, 81, 82, 83, 84, 85, 86, 87,
    72, 73, 74, 75, 76, 77, 78, 79, 88, 89, 90, 91, 92, 93, 94, 95,
    96, 97, 98, 99, 100, 101, 102, 103, 112, 113, 114, 115, 116, 117, 118, 119,
    104, 105, 106, 107, 108, 109, 110, 111, 120, 121, 122, 123, 124, 125, 126, 127,
    128, 129, 130, 131, 132, 133, 134, 135, 144, 145, 146, 147, 148, 149, 150, 151,
    136, 137, 138, 139, 140, 141, 142, 143, 152, 153, 154, 155, 156, 157, 158, 159,
    160, 161, 162, 163, 164, 165, 166, 167, 176, 177, 178, 179, 180, 181, 182, 183,
    168, 169, 170, 171, 172, 173, 174, 175, 184, 185, 186, 187, 188, 189, 190, 191,
    192, 193, 194, 195, 196, 197, 198, 199, 208, 209, 210, 211, 212, 213, 214, 215,
    200, 201, 202, 203, 204, 205, 206, 207, 216, 217, 218, 219, 220, 221, 222, 223,
    224, 225, 226, 227, 228, 229, 230, 231, 240, 241, 242, 243, 244, 245, 246, 247,
    232, 233, 234, 235, 236, 237, 238, 239, 248, 249, 250, 251, 252, 253, 254, 255,
};

/* a pixel's four bytes; a 4-bit texel pair */
struct Rgba8 { u8 r, g, b, a; };
struct Nibbles { u8 lo : 4; u8 hi : 4; };
#define RGBA_AT(c, n)           (((u8 *)&(c))[n])

/* 0x0015d2a0 (500 B) the RGBA texel at x, y of a level (8888, 888 with
   alpha 0xff, 4 or 8-bit through the CLUT; black for other formats),
   returned by value */
Rgba8 PSXTexMap_GetPixel(PSXTexMap *self, s32 x, s32 y, s32 level)
{
    Rgba8 c;
    TexLevel *lv;
    u8 *p, *col;
    s32 i;

    lv = &self->levels[level];
    i = x + y * self->levels[level].width;
    RGBA_AT(c, 2) = 0;
    RGBA_AT(c, 1) = 0;
    RGBA_AT(c, 0) = 0;
    RGBA_AT(c, 3) = 0xff;
    if (self->format == TEXFMT_8888) {
        p = (u8 *)lv->data + i * 4;
        RGBA_AT(c, 0) = p[0];
        RGBA_AT(c, 1) = p[1];
        RGBA_AT(c, 2) = p[2];
        RGBA_AT(c, 3) = p[3];
    } else if (self->format == TEXFMT_888) {
        p = (u8 *)lv->data + i * 3;
        RGBA_AT(c, 0) = p[0];
        RGBA_AT(c, 1) = p[1];
        RGBA_AT(c, 2) = p[2];
    } else if (self->format == TEXFMT_4BIT) {
        p = (u8 *)lv->data + i / 2;
        if (i % 2 != 0) {
            col = (u8 *)&self->clut4->colors[((Nibbles *)p)->hi];
            RGBA_AT(c, 0) = col[0];
            RGBA_AT(c, 1) = col[1];
            RGBA_AT(c, 2) = col[2];
            RGBA_AT(c, 3) = col[3];
        } else {
            col = (u8 *)&self->clut4->colors[((Nibbles *)p)->lo];
            RGBA_AT(c, 0) = col[0];
            RGBA_AT(c, 1) = col[1];
            RGBA_AT(c, 2) = col[2];
            RGBA_AT(c, 3) = col[3];
        }
    } else if (self->format == TEXFMT_8BIT) {
        p = (u8 *)lv->data + i;
        col = (u8 *)&self->clut8->colors[g_clutIndex8[*p]];
        RGBA_AT(c, 0) = col[0];
        RGBA_AT(c, 1) = col[1];
        RGBA_AT(c, 2) = col[2];
        RGBA_AT(c, 3) = col[3];
    }
    return c;
}

/* one channel: dst weighted by 1 - a, src by a (inlined six times) */
#define BLEND(dst, src, a, inv) \
    ((dst) = (u8)(u32)((inv) * (float)(u32)(dst) + (a) * (float)(u32)(src)))

/* 0x0015d4a0 (1372 B) blends rgba (its alpha the weight) into the texel at
   x, y of a level of an 8888 or 888 texture; the texel keeps its alpha */
void PSXTexMap_BlendPixel(PSXTexMap *self, Rgba8 rgba, s32 x, s32 y, s32 level)
{
    TexLevel *lv;
    u8       *p;
    u32       b, g, alpha;
    float     a, inv;
    s32       i;


    alpha = rgba.a;
    g = rgba.g;
    b = rgba.b;
    if (self->format == TEXFMT_8888 || self->format == TEXFMT_888) {
        lv = &self->levels[level];
        i = x + y * lv->width;
        if (self->format == TEXFMT_8888) {
            p = (u8 *)lv->data + i * 4;
            a = (float)(u32)alpha / 255.0f;
            inv = 1.0f - a;
            BLEND(p[0], rgba.r, a, inv);
            BLEND(p[1], g, a, inv);
            BLEND(p[2], b, a, inv);
        } else {
            p = (u8 *)lv->data + i * 3;
            a = (float)(u32)alpha / 255.0f;
            inv = 1.0f - a;
            BLEND(p[0], rgba.r, a, inv);
            BLEND(p[1], g, a, inv);
            BLEND(p[2], b, a, inv);
        }
    }
}

/* 0x0015da00 (48 B) vtable slot 5, emitted here: no LOD limits, and the
   LOD range no longer changed */
void PSXTexMap_ResetLod(PSXTexMap *self)
{
    self->lodMin = 0.0f;
    *(u32 *)&self->lodMax = 0x7f7fffff;                     /* FLT_MAX */
    BIT_OF(self->cacheFlags, 0, 2) = 0;
}

/* 0x0015da30 (8 B, missing from the catalog) TextureMap vtable slot 4 (the
   one PSXTexMap keeps), emitted here: the image of a frame is the texture
   itself */
PSXTexMap *TextureMap_GetImage(PSXTexMap *self, s32 frame)
{
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041fa98 */
static const void *BaseTextureMap_typeinfo_bases[] = {       /* 0x0041fab0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *BaseTextureMap_typeinfo[2] = { "BaseTextureMap", BaseTextureMap_typeinfo_bases };      /* 0x0041fac0 */
static const void *TextureMap_typeinfo_bases[] = {           /* 0x0041fae0 */
    (void *)BaseObject_typeinfo, 0, (void *)BaseTextureMap_typeinfo, 0, 0, 0,
};
static const void *TextureMap_typeinfo[2] = { "TextureMap", TextureMap_typeinfo_bases };          /* 0x0041faf8 */
static const void *PSXTextureMap_typeinfo_bases[] = {        /* 0x0041fb00 */
    (void *)BaseObject_typeinfo, 0, (void *)BaseTextureMap_typeinfo, 0, (void *)TextureMap_typeinfo, 0, 0, 0,
};
static const void *PSXTextureMap_typeinfo[2] = { "PSXTextureMap", PSXTextureMap_typeinfo_bases };       /* 0x0041fb20 */
s64 BaseObject_RefCount(struct BaseObject *);
void *PSXTextureMap_vtable[] = {              /* 0x00452cb0 */
    (void *)PSXTextureMap_typeinfo, 0, (void *)PSXTexMap_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)TextureMap_GetImage,
    (void *)PSXTexMap_ResetLod, (void *)PSXTexMap_GetSizes, (void *)PSXTexMap_LoadPst,
    (void *)PSXTexMap_LoadLevels, (void *)PSXTexMap_Create, (void *)PSXTexMap_Clone,
    (void *)PSXTexMap_virtual_11, (void *)PSXTexMap_virtual_12, (void *)PSXTexMap_virtual_13,
    (void *)PSXTexMap_virtual_14, (void *)PSXTexMap_virtual_15, (void *)PSXTexMap_GetPixels,
    (void *)PSXTexMap_virtual_17, (void *)PSXTexMap_BuildMips, (void *)PSXTexMap_virtual_19,
    (void *)PSXTexMap_virtual_20, (void *)PSXTexMap_virtual_21, (void *)PSXTexMap_virtual_22,
};
