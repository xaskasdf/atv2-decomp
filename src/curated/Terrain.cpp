/* Terrain.cpp - curated reconstruction of TU "Terrain.cpp"
 * (0x1682a0-0x16b60f, asserts at 0x41ff28): Terrain (vtable 0x452fb0 :
 * GameObject), the ground of a track (see curated/terrain.h).
 * soultree.cpp ends before it; the TextureMap classes follow at 0x16b610.
 *
 * Part 1 (0x1682a0-0x16991f): the ctor, Load, and the VU1 constant packets.
 * Part 2 (0x169920-0x16a67f): Render3D, and the segment queries against
 * the cell tree (clipped to its box first). Part 3 (0x16a680-0x16ac0f):
 * PrepareGeom, the detail level and setting, the dtor and the LOD ratios.
 * Part 4 (0x16ac10-0x16b60f): the ground height, normal and material under
 * a point (with a cache of cells), KeyDown and an unused inline ctor.
 * Checked against the disassembly. The packet builders store each GIFtag
 * field separately (bitfields); they were checked through the packets a
 * scratch interpreter of them builds, and are written here with GIFTAG().
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/terrain.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/grid_node.h"         /* GridNode_*, DrawableGridNode_ctor */
#include "curated/age_manager.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00489110 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00489120 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00489130 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00489140 (not used) */

extern float sqrtf(float x);

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */
extern void  SplitPath(const char *path, char *drive, char *dir, char *name,
                       char *ext);                                             /* FUN_0033fd40 */

/* the file reader (FileReader.c.gen) */
extern s64   File_Open(void *reader, const char *path, const char *mode);       /* FUN_00181c00:
                                                                                   -1 on failure */
extern void  File_Close(struct DataAccess *reader, s64 file);                                /* FUN_00181ac0 */
extern void  File_Seek(void *reader, s64 file, s64 offset, s32 whence);         /* FUN_00180410 */
extern s64   File_Tell(void *reader, s64 file);                                 /* FUN_001803f0 */

/* what a terrain is made of */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);      /* 0x00159090 */
extern PSXTexMap *PSXTexMap_ctor(PSXTexMap *self, s32 add);                     /* 0x00159910 */
extern int   Texture_ConvertFormat(s32 *format);                                /* 0x0016be70 */

void   Terrain_SetDetail(Terrain *self, s32 index);
DmaTag *Terrain_BuildPacket(Terrain *self, s32 variant);
DmaTag *Terrain_BuildSetupPacket(Terrain *self);
int    Terrain_ClipSegment(Terrain *self, const Vec4 *from, const Vec4 *to, Vec4 *a, Vec4 *b);
void   Terrain_UpdateLod(Terrain *self);

extern s32   g_terrainEnabled;                  /* 0x00404d10 */
extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */
extern float g_terrainDetailScale;              /* 0x00404d20 */
/* an unused statistic (peaks held 5000 ms) and the detail scale over 64: the static initializer 0x0044d140
   builds them after the vector block */
struct PeakStat {
    u32         time;
    s32         peak;
    u32         holdMs;
    u32         pad;
    PeakStat(u32 holdMs);                        /* PeakStat_ctor (config/symbol_aliases.csv) */
};
static PeakStat s_unusedStat(5000);              /* 0x00489160 */
float g_terrainDetailScale64 = g_terrainDetailScale / 64.0f;  /* 0x00489170 */
/* a detail setting (0x00404d30, 16 B each) */
typedef struct TerrainDetail {
    s32         level;              /* +0x0 */
    s32         field_4;            /* +0x4 */
    s32         field_8;            /* +0x8 */
    s32         value;              /* +0xc g_terrainDetailValue */
} TerrainDetail;

extern TerrainDetail *g_terrainDetailTable;     /* 0x0048a1b8: 0x00404d30 */
extern TerrainDetail g_terrainDetails[];         /* 0x00404d30 the detail settings */
extern s32   g_terrainDetailValue;              /* 0x00404d18 */
extern s32   g_texSequential;                   /* 0x00489000: the textures come from a ".tri" */
extern s32   g_terrainTexWidth;                 /* 0x00475f00 the last texture's width */
extern s32   g_terrainTexBits;                  /* 0x004047e8 its significant bits */
extern Terrain *g_terrain;                      /* 0x00489178 the last terrain loaded */

static const char kFile[] = "Terrain.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_terrainEnabled = 1;                           /* 0x00404d10 */
s32 g_terrainDetailValue = 1;                       /* 0x00404d18 */
float g_terrainDetailScale = 4.0f;                  /* 0x00404d20 */
s32 g_groundCacheSize = 10;                         /* 0x00404d28 */
struct Terrain * g_terrain;                         /* 0x00489178 */
TerrainDetail * g_terrainDetailTable;               /* 0x0048a1b8 */

#define FILE_ARG(t)             ((void *)(u32)(t)->file)
#define TEXMAP_WIDTH(t)         (*(s32 *)((u8 *)(t) + 0x14))
#define TEXMAP_COLOR(t)         (*(u32 *)((u8 *)(t) + 0xc0))
#define TREE_U8(t, off)         (*(u8 *)((u8 *)(t) + (off)))
#define PK_U32(p, off)          (*(u32 *)((u8 *)(p) + (off)))
#define PK_U64(p, off)          (*(u64 *)((u8 *)(p) + (off)))
#define PK_F32(p, off)          (*(float *)((u8 *)(p) + (off)))
#define GIF_REGS_STQ_RGBA_XYZ   (GIF_REG_ST | (GIF_REG_RGBAQ << 4) | (GIF_REG_XYZF2 << 8))

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline void Vec4_Set(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

/* an A+D pair of a GS packet */
static inline void PutAD(u8 *p, u32 off, u64 data, u64 reg)
{
    PK_U64(p, off) = data;
    PK_U64(p, off + 8) = reg;
}

/* --------------------------------------------------------------- part 1 */

/* 0x001682a0 (484 B) Terrain::Terrain */
Terrain *Terrain_ctor(Terrain *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = Terrain_vtable;
    Vec4_Default(&self->boundsMin);
    Vec4_Default(&self->boundsMax);
    Vec4_Default(&self->field_50);
    Vec4_Default(&self->field_60);
    self->scale = 1.0f;
    self->file = 0;
    self->field_a8[0] = 0;
    self->field_a8[1] = 0;
    self->field_a8[3] = 0;
    self->field_a8[4] = 0;
    self->field_a8[5] = 0;
    self->field_a8[6] = 0;
    self->field_a8[7] = 0;
    self->field_a8[8] = 0;
    self->field_a8[9] = 0;
    self->field_a8[10] = 0;
    self->field_a8[11] = 0;
    self->field_a8[12] = 0;
    self->textureCount = 0;
    self->field_560 = 0;
    self->tree = NULL;
    self->field_c10 = 1000;
    self->field_c18 = 0;
    self->field_70 = NULL;
    self->clut = NULL;
    self->field_c1c = 0;
    self->field_a8[2] = 0;
    self->level = 0;
    self->fovUnits = 0;
    self->lodRatio2 = 0.0f;
    self->lodRatio = 0.0f;
    self->invLodRatio2 = 0.0f;
    self->invLodRatio = 0.0f;
    self->cellCount = 0;
    self->cells = NULL;
    self->invCell = 1.0f;
    self->detailTex = NULL;
    self->field_c48 = 0;
    self->scratch = NULL;
    self->field_c50 = 0;
    self->field_d5c = -1;
    { Terrain * s_ = self; memset(s_->path, 0, sizeof(s_->path)); }
    self->isTri = 0;
    self->field_d60 = 0;
    self->coarse = 0;
    self->field_d68 = 0;
    self->field_db0 = 0;
    self->field_db4 = 0;
    self->ageManager = NULL;
    return self;
}

/* textures\name into path (inlined at both uses) */
static inline void Terrain_TexturePath(char *path, const char *name)
{
    s32 len = strlen("textures\\");                       /* 0x00406be0 */

    len = (len > 0x103) ? 0x103 : len;
    strncpy(path, "textures\\", len);
    path[len] = '\0';
    strcat(path, name);
}

/* x, y and z scaled by k (inlined) */
static inline void Terrain_Scale3(Vec4 *v, float k)
{
    v->x *= k;
    v->y *= k;
    v->z *= k;
}

/* 0x00168490 (2804 B) reads the terrain file at path ("TRN" or "TR2",
   version 5 or 6): the cells, the textures (in the cell data's CLUT), the
   cell tree with the bounds; texName is the detail texture in
   "textures\" ("none" or NULL: "GrayNois.tga"), n its tiling. Builds the
   VU1 packets. On failure the terrain is released and NULL returned. */
Terrain *Terrain_Load(Terrain *self, const char *path, void *treeArg, s32 detail,
                      const char *texName, s32 clutFlags, s32 coarse, s32 arg8, s32 n)
{
    char        texPath[0x104];
    s32         hasClut, w, h, fmt, width, unused20c, gridCount;
    char        ext[4], magic[4];
    s32         version, unused220, texCount, t228, t22c;
    s32         i, j, len, sh, count;
    s32 wv;
    u32         texFlags;
    u32         flags, c, t, a;
    void       *mem;
    TextureMap *tex;

    GameObject_Self(&self->base);
    texFlags = (clutFlags != 0) ? 8 : 0;
    strcpy(self->path, path);
    self->coarse = coarse;
    self->field_d68 = arg8;
    SplitPath(path, NULL, NULL, NULL, ext);
    self->isTri = (strcmp(ext, ".tri") == 0) ? 1 : 0;
    g_terrainDetailTable = g_terrainDetails;
    Terrain_SetDetail(self, detail);
    if (texName == NULL || stricmp(texName, "none") == 0)
        Terrain_TexturePath(texPath, "GrayNois.tga");
    else
        Terrain_TexturePath(texPath, texName);
    self->detailTex = PSXTexMap_Load(texPath, 0x115c, 0);
    g_terrainDetailScale = ((float)n * 256.0f) / (float)TEXMAP_WIDTH(self->detailTex);
    g_terrainDetailScale64 = g_terrainDetailScale / 64.0f;
    if (self->detailTex != NULL) {
        VIRTUAL_CALL(self->detailTex, vtbl, 0x38, void (*)(TextureMap *, s32, s32, s32))(self->detailTex, 1,
                                                                                 0, 1);
        self->detailColor = TEXMAP_COLOR(self->detailTex);
    } else {
        self->detailColor = 0xffffffff;
    }

    self->file = File_Open(g_fileReader, path, "rb");
    if (self->file == -1) {
        BASEOBJECT_RELEASE(&self->base);
        return NULL;
    }
    Stream_Read(g_fileReader, self->file, magic, 4, 1);
    Stream_Read(g_fileReader, self->file, &version, 4, 1);
    if (strcmp(magic, "TRN") == 0) {
        self->format = 0;
        mem = Mem_New(0x14, kFile, 235);
        if (mem != NULL)
            mem = (__typeof__(mem))AgeManager_ctor((AgeManager *)mem);
        self->ageManager = (__typeof__(self->ageManager))mem;
    } else if (strcmp(magic, "TR2") == 0) {
        self->format = 1;
    } else {
        goto fail;
    }
    if (version != 6 && version != 5)
        goto fail;
    if (self->format == 0 || version == 6) {
        Stream_Read(g_fileReader, self->file, &hasClut, 4, 1);
        if (hasClut != 0) {
            mem = Mem_New(0x18, kFile, 271);
            if (mem != NULL)
                mem = (__typeof__(mem))Clut8_ctor((Clut *)mem);
            self->clut = (__typeof__(self->clut))mem;
            VIRTUAL_CALL_AT(8, 0x18, void (*)(void *, s64))(self->clut,
                                                                                   self->file);
        }
    }
    Stream_Read(g_fileReader, self->file, &unused220, 4, 1);
    Stream_Read(g_fileReader, self->file, &self->scale, 4, 1);
    Stream_Read(g_fileReader, self->file, &width, 4, 1);
    Stream_Read(g_fileReader, self->file, &unused20c, 4, 1);
    Stream_Read(g_fileReader, self->file, &self->cellCount, 4, 1);
    Stream_Read(g_fileReader, self->file, &gridCount, 4, 1);
    self->cells = (void **)Mem_AllocTemp(self->cellCount * 4, kFile, 306);
    File_Seek(g_fileReader, self->file, (u32)(self->cellCount * 4), 1);
    Stream_Read(g_fileReader, self->file, &self->textureCount, 4, 1);
    Stream_Read(g_fileReader, self->file, &texCount, 4, 1);
    File_Seek(g_fileReader, self->file, (u32)(self->textureCount * 4), 1);
    for (i = 0; i < gridCount; i++) {
        if (self->format == 0) {
            mem = Mem_New(0xd5c, kFile, 327);
            if (mem != NULL)
                mem = (__typeof__(mem))GridNodeGeometryLOD_ctor((GridNodeGeometryLOD *)mem, self->file);
            self->cells[i] = (__typeof__(self->cells[i]))mem;
        } else {
            mem = Mem_New(0x770, kFile, 330);
            if (mem != NULL)
                mem = (__typeof__(mem))GridNodeGeometryPlain_ctor((GridNodeGeometryPlain *)mem, self->file);
            self->cells[i] = (__typeof__(self->cells[i]))mem;
        }
    }

    if (texCount != 0) {
        t228 = 0;
        t22c = 0;
        for (j = 0; j < texCount; j++) {
            if (self->isTri) {
                File_Tell(g_fileReader, self->file);
                Stream_Read(g_fileReader, self->file, &fmt, 4, 1);
                Stream_Read(g_fileReader, self->file, &t228, 4, 1);
                Stream_Read(g_fileReader, self->file, &w, 4, 1);
                Stream_Read(g_fileReader, self->file, &h, 4, 1);
                Stream_Read(g_fileReader, self->file, &t22c, 4, 1);
                File_Tell(g_fileReader, self->file);
                if (h != 0x1000)
                    Texture_ConvertFormat(&fmt);
                h = w;
                g_texSequential = 1;
            } else {
                Stream_Read(g_fileReader, self->file, &w, 4, 1);
                Stream_Read(g_fileReader, self->file, &h, 4, 1);
                Stream_Read(g_fileReader, self->file, &fmt, 4, 1);
                g_texSequential = 0;
            }
            flags = (fmt == 0x27 || fmt == 0x28) ? 8 : 0x613;
            mem = Mem_New(0x280, kFile, 375);
            if (mem != NULL)
                mem = (__typeof__(mem))(TextureMap *)PSXTexMap_ctor((PSXTexMap *)mem, 1);
            tex = (__typeof__(tex))mem;
            VIRTUAL_CALL(tex, vtbl, 0x28, void (*)(TextureMap *, s64, s32, s32, s32, s32, s32, u32, u32, void *))(tex, self->file, w, h, 1, fmt, 0, flags, texFlags | 2,
                                      self->clut);
            self->textures[j] = tex;
        }
        g_terrainTexBits = 0;
        wv = w;
        g_terrainTexWidth = wv;
        for (; wv > 0; wv >>= 1)
            g_terrainTexBits++;
    }

    self->boundsMin = Vec4Make(3.4028235e38f, 3.4028235e38f, 3.4028235e38f, 1.0f);
    self->boundsMax = Vec4Make(-3.4028235e38f, -3.4028235e38f, -3.4028235e38f, 1.0f);
    mem = Mem_New(0x100, kFile, 402);
    if (mem != NULL)
        mem = (__typeof__(mem))DrawableGridNode_ctor((DrawableGridNode *)mem, self->file, (s32)treeArg, NULL, self, width, width * 4, 0, 0, 0, &self->boundsMin, &self->boundsMax);
    self->tree = (__typeof__(self->tree))mem;
    self->boundsMax.x += 16.0f;
    self->boundsMax.z += 16.0f;
    Terrain_Scale3(&self->boundsMax, self->scale);
    Terrain_Scale3(&self->boundsMin, self->scale);
    if (self->tree != NULL) {
        s32 k;

        sh = TREE_U8(self->tree, 0x25);
        for (k = 0; k < TREE_U8(self->tree, 0x24); k++)
            sh -= 4;
        self->invCell = 1.0f / ((float)(1 << sh) * self->scale);
    }
    self->scratch = Mem_AllocTemp(16000, kFile, 430);
    g_terrain = self;
    File_Close(g_fileReader, self->file);
    self->setupPacket = Terrain_BuildSetupPacket(self);
    for (i = 0; i < 8; i++) {
        self->packets[i] = Terrain_BuildPacket(self, 0);
        self->blendPackets[i] = Terrain_BuildPacket(self, 1);
    }
    t = 0xff - ((self->detailColor & 0xff000000) >> 24);
    self->detailInv = 0xff000000 | (t << 16) | (t << 8) | t;
    self->detailScaled = 0xff000000 | ((((0xff - t) * ((self->detailColor & 0xff0000) >> 16)) / 0xff) << 16) |
                         ((((0xff - t) * ((self->detailColor & 0xff00) >> 8)) / 0xff) << 8) | ((0xff - t) * (self->detailColor & 0xff)) / 0xff;
    self->range = n << 6;
    self->range = (!(self->range < 0x168)) ? 0x168 : self->range;
    return self;

fail:
    File_Close(g_fileReader, self->file);
    self->tree = NULL;
    BASEOBJECT_RELEASE(&self->base);
    return NULL;
}

/* 0x00168f90 (1204 B) a drawing packet: the scale matrix and the GIFtag
   templates the microprogram (at 0x10) kicks; variant 1 draws alpha
   blended (PRIM ABE). A REF tag (0x35 qwords) heads it. */
DmaTag *Terrain_BuildPacket(Terrain *self, s32 variant)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, 0x360, kFile, 506);
    u32 *p;
    GifTag *gif;

    memset(tag, 0, 0x360);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(0x2d, 0);
    ((float *)p)[4] = self->scale;              /* the scale matrix */
    ((float *)p)[5] = 0.0f;
    ((float *)p)[6] = 0.0f;
    ((float *)p)[7] = 0.0f;
    ((float *)p)[8] = 0.0f;
    ((float *)p)[9] = self->scale;
    ((float *)p)[10] = 0.0f;
    ((float *)p)[11] = 0.0f;
    ((float *)p)[12] = 0.0f;
    ((float *)p)[13] = 0.0f;
    ((float *)p)[14] = self->scale;
    ((float *)p)[15] = 0.0f;
    ((float *)p)[16] = 0.0f;
    ((float *)p)[17] = 0.0f;
    ((float *)p)[18] = 0.0f;
    ((float *)p)[19] = 1.0f;
    gif = (GifTag *)(p + 140);                  /* a fan of five */
    GIFTAG_CLEAR(gif);
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = ((s64)variant << 6) | 0x3d;
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    gif->NLOOP = 5;
    gif = (GifTag *)(p + 144);                 /* a NOP */
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 1;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->FLG = GIF_PACKED;
    gif->NREG = 1;
    gif->REGS0 = GIF_REG_NOP;
    p[151] = 0x7f;
    gif = (GifTag *)(p + 152);                 /* an A+D */
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 1;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->FLG = GIF_PACKED;
    gif->NREG = 1;
    gif->REGS0 = GIF_REG_AD;
    gif = (GifTag *)(p + 160);                 /* a NOP */
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 1;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->FLG = GIF_PACKED;
    gif->NREG = 1;
    gif->REGS0 = GIF_REG_NOP;
    p[167] = 0x7f;
    p[168] = 1;
    ((float *)p)[172] = 1.0f;
    ((float *)p)[173] = 1.0f;
    ((float *)p)[174] = 1.0f;
    ((float *)p)[175] = 1.0f;
    p[187] = VIF_UNPACK_V4_32(5, 0x2f);
    ((float *)p)[188] = ((float *)p)[189] = 0.0146484375f;
    ((float *)p)[190] = g_terrainDetailScale / 64.0f;
    p[191] = variant;
    gif = (GifTag *)(p + 204);                  /* the strip */
    GIFTAG_CLEAR(gif);
    gif->NLOOP = self->coarse ? 0x12 : 0x22;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = ((s64)variant << 6) | 0x3c;
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    p[208] = VIF_MSCAL(0x10);
    p[209] = VIF_FLUSHE;
    p[210] = VIF_BASE(0x99);
    p[211] = VIF_OFFSET(0x1b3);
    INIT_REF_TAG(tag, 0x35);
    return tag;
}

/* 0x00169450 (1228 B) the setup packet: the GS registers (TEST, CLAMP,
   ALPHA of both contexts, TEXA, PRMODECONT) run through the microprogram
   at 0, then the GIFtag templates, the detail texture's tiling and the
   scale matrix into VU memory */
DmaTag *Terrain_BuildSetupPacket(Terrain *self)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, 0x1f0, kFile, 862);
    u32 *p;
    GifTag *gif;
    float k;
    float g;

    memset(tag, 0, 0x1f0);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(9, 0x320);
    gif = (GifTag *)(p + 4);
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 1;
    gif->NLOOP = 8;
    gif->REGS0 = GIF_REG_AD;
    ((u64 *)p)[4] = 0x5000c;               /* TEST_1 */
    ((u64 *)p)[5] = 0x47;
    ((u64 *)p)[6] = 0;                     /* CLAMP_1 */
    ((u64 *)p)[7] = 0x08;
    ((u64 *)p)[8] = 0x44;                  /* ALPHA_1 */
    ((u64 *)p)[9] = 0x42;
    ((u64 *)p)[10] = 0x5000c;               /* TEST_2 */
    ((u64 *)p)[11] = 0x48;
    ((u64 *)p)[12] = 0;                     /* CLAMP_2 */
    ((u64 *)p)[13] = 0x09;
    ((u64 *)p)[14] = 0x44;                  /* ALPHA_2 */
    ((u64 *)p)[15] = 0x43;
    ((u64 *)p)[16] = 0xff000000ffULL;       /* TEXA */
    ((u64 *)p)[17] = 0x3b;
    ((u64 *)p)[18] = 1;                     /* PRMODECONT */
    ((u64 *)p)[19] = 0x1a;
    p[40] = VIF_MSCAL(0);
    p[41] = 0;
    p[42] = 0;
    p[43] = VIF_UNPACK_V4_32(0x13, 0);
    gif = (GifTag *)(p + 44);
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 1;
    gif->NLOOP = 2;
    gif->REGS0 = GIF_REG_AD;
    ((u64 *)p)[24] = 0;                         /* TEXFLUSH */
    ((u64 *)p)[25] = 0x3f;
    gif = (GifTag *)(p + 52);
    GIFTAG_CLEAR(gif);
    gif->NLOOP = self->coarse ? 0x12 : 0x22;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = 0x3c;
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    gif = (GifTag *)(p + 56);
    GIFTAG_CLEAR(gif);
    gif->NLOOP = self->coarse ? 0x12 : 0x22;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = 0x7c;
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    k = 0.0146484375f;
    g = g_terrainDetailScale;
    if (self->coarse) {
        k *= 2.0f;
        g *= 2.0f;
    }
    ((float *)p)[60] = k;
    ((float *)p)[61] = k;
    ((float *)p)[62] = g;
    ((float *)p)[63] = g / 64.0f;
    p[64] = 0x7f;
    p[65] = 0x7f;
    p[66] = 0x7f;
    p[67] = 0x40;
    p[68] = 0;
    p[69] = 0;
    p[70] = 0;
    p[71] = 0x8ff0;
    ((float *)p)[72] = self->scale;
    ((float *)p)[73] = 0.0f;
    ((float *)p)[74] = 0.0f;
    ((float *)p)[75] = 0.0f;
    ((float *)p)[76] = 0.0f;
    ((float *)p)[77] = self->scale;
    ((float *)p)[78] = 0.0f;
    ((float *)p)[79] = 0.0f;
    ((float *)p)[80] = 0.0f;
    ((float *)p)[81] = 0.0f;
    ((float *)p)[82] = self->scale;
    ((float *)p)[83] = 0.0f;
    ((float *)p)[84] = 0.0f;
    ((float *)p)[85] = 0.0f;
    ((float *)p)[86] = 0.0f;
    ((float *)p)[87] = 1.0f;
    INIT_REF_TAG(tag, ((u8 *)(p + 120) - (u8 *)(tag + 1)) / 16);
    return tag;
}

/* --------------------------------------------------------------- part 2 */

#define TREE_F32(t, off)        (*(float *)((u8 *)(t) + (off)))
#define TREE_VPTR(t)            (*(void ***)((u8 *)(t) + 0x30))

/* 0x00169920 (576 B) vtable slot 16: the camera's matrix, frustum and fog
   go into the setup packet, then the cell tree draws itself; around it the
   frame is synced while g_terrainSync is set */
int Terrain_Render3D(Terrain *self)
{
    u8     *setup;
    Camera *cam;
    float   k;
    Vec4   *p;

    if (g_terrainEnabled == 0)
        return 1;
    if (g_terrainSync != 0) {
        VIRTUAL_CALL_AT(0x50, 0x24, void (*)(Renderer *, int))(g_renderer, 1);
        VIRTUAL_CALL_AT(0x50, 0x28, void (*)(Renderer *))(g_renderer);
    }
    static u32 s_unused = 0xffffffff;                       /* 0x00489180, guarded */

    static u32 s_unused2 = 0;                               /* 0x00489188, guarded */
    (void)s_unused;
    (void)s_unused2;
    setup = (u8 *)self->setupPacket;
    cam = g_renderer->camera;
    p = (Vec4 *)(setup + 0x170);
    asm {
        lq $t0, 256(cam)
        lq $t1, 272(cam)
        lq $t2, 288(cam)
        lq $t3, 304(cam)
        sq $t0, 0(p)
        sq $t1, 16(p)
        sq $t2, 32(p)
        sq $t3, 48(p)
    }
    k = 1.0f / self->scale;
    asm { addiu p, p, 64 }
    p->x = CAM_F32(cam, 0x140);
    p->y = CAM_F32(cam, 0x154);
    p->z = CAM_F32(cam, 0x168);
    p->w = CAM_F32(cam, 0x344);
    asm { addiu p, p, 16 }
    p->x = CAM_F32(cam, 0x170);
    p->y = CAM_F32(cam, 0x174);
    p->z = CAM_F32(cam, 0x178);
    p->w = CAM_F32(cam, 0x348);
    asm { addiu p, p, 16 }
    p->x = CAM_F32(cam, 0x180) * k;
    p->y = CAM_F32(cam, 0x184) * k;
    p->z = CAM_F32(cam, 0x188) * k;
    p->w = 0.0f;
    asm { addiu p, p, 16 }
    p->x = 2e-05f * self->scale;
    p->y = -(16.0f * k);
    p->z = g_renderer->vuConstZ * k;
    p->w = g_renderer->vuConstW * self->scale;
    self->field_a8[1] = 0;
    self->field_a8[2] = 0;
    if (!GridNode_Draw((GridNode *)self->tree, self->detailTex))
        return 0;
    if (g_terrainSync != 0) {
        static u32 s_unused3 = 0xffffffff;                  /* 0x00489190, guarded */

        (void)s_unused3;
        VIRTUAL_CALL_AT(0x50, 0x24, void (*)(Renderer *, int))(g_renderer, 1);
        VIRTUAL_CALL_AT(0x50, 0x28, void (*)(Renderer *))(g_renderer);
    }
    return 1;
}

/* 0x00169b60 (224 B) where the segment from..to (world terms) meets the
   ground: hit (world terms) and the tree's other results; 0 if not */
int Terrain_Intersect(Terrain *self, const Vec4 *from, const Vec4 *to, Vec4 *hit, void *a4,
                      void *a5, void *a6)
{
    Vec4  lo, hi;
    float t;

    Vec4_Default(&lo);
    Vec4_Default(&hi);
    if (!(!Terrain_ClipSegment(self, from, to, &lo, &hi))) {
        if (!(!VIRTUAL_CALL_AT(0x30, 0x0c, int (*)(void *, Vec4 *, Vec4 *, Vec4 *, void *, void *, void *))(self->tree, &lo, &hi, hit, a4, a5, a6))) {
            t = hit->y;                                             /* the tree's y is z */
            hit->y = hit->z;
            hit->z = t;
            t = self->scale;
            hit->x *= t;
            hit->y *= t;
            hit->z *= t;
            return 1;
        }
    }
    return 0;
}

/* 0x00169c40 (156 B) the cells along the segment from..to into out (at
   most *count); *count gets how many (0 when the segment misses) */
int Terrain_Collect(Terrain *self, const Vec4 *from, const Vec4 *to, void *out, s32 *count)
{
    Vec4 lo, hi;
    s32  n;

    Vec4_Default(&lo);
    Vec4_Default(&hi);
    if (Terrain_ClipSegment(self, from, to, &lo, &hi)) {
        n = 0;
        if (VIRTUAL_CALL_AT(0x30, 0x10, int (*)(void *, Vec4 *, Vec4 *, void *, s32 *, s32))(self->tree, &lo, &hi, out, &n, *count)) {
            *count = n;
            return 1;
        }
    }
    *count = 0;
    return 0;
}

/* v * k member by member, w 1 */
struct Vec4ScaledByM : Vec4 {
    Vec4ScaledByM(const Vec4 &v, float k) { x = v.x * k; y = v.y * k; z = v.z * k; w = 1.0f; }
};

/* a vector copied as one quadword (its members and the quadword in a union);
   the constructor: a - b, w 1 */
typedef unsigned int SegQword __attribute__((mode(TI)));
struct SegFloats { float x, y, z, w; };
union SegVec { SegFloats v; SegQword q; };
struct SegDiff {
    SegVec u;
    SegDiff(const SegDiff &o) { u.q = o.u.q; }
    SegDiff(const Vec4 &a, const Vec4 &b)
    {
        u.v.x = a.x - b.x;
        u.v.y = a.y - b.y;
        u.v.z = a.z - b.z;
        u.v.w = 1.0f;
    }
};

/* component i (inlined) */
static inline float SegDiff_At(const SegDiff &d, s32 i)
{
    return (i == 0) ? d.u.v.x : (i == 1) ? d.u.v.y : d.u.v.z;
}

/* p (moving along dx, dy, dz) is cut back to bound on axis when it is
   outside; the other coordinates follow (inlined twelve times). t, the
   parameter of the cut, belongs to the caller's block: it is created
   before the call's arguments */
static inline void ClipToPlane(Vec4 *p, const float &dx, const float &dy, const float &dz, s32 axis, float bound, float &t)
{
    float *c = &p->x;
    float  d = (axis == 0) ? dx : (axis == 1) ? dy : dz;

    if ((d > 0.0f && c[axis] < bound) || (d < 0.0f && c[axis] > bound)) {
        t = (bound - c[axis]) / d;
        if (axis == 0)
            p->x = bound;
        else
            p->x += t * dx;
        if (axis == 1)
            p->y = bound;
        else
            p->y += t * dy;
        if (axis == 2)
            p->z = bound;
        else
            p->z += t * dz;
    }
}
#define CLIP_TO_PLANE(p, dx, dy, dz, axis, bound) { float t; ClipToPlane(p, dx, dy, dz, axis, bound, t); }

/* 0x00169ce0 (2460 B) the segment from..to in terrain units (a, b; w 1),
   cut to the tree's box (0 .. 16 << shift on x and z, its height range on
   y); 0 when it lies wholly outside. On success y and z of a and b are
   swapped (the tree's order). */
int Terrain_ClipSegment(Terrain *self, const Vec4 *from, const Vec4 *to, Vec4 *a, Vec4 *b)
{
    float size, ymin, ymax, t;

    {
        float inv = 1.0f / self->scale;

        *a = Vec4ScaledByM(*from, inv);
    }
    {
        float inv = 1.0f / self->scale;

        *b = Vec4ScaledByM(*to, inv);
    }
    const SegDiff d = SegDiff(*b, *a);
    ymin = TREE_F32(self->tree, 0x14);
    size = (float)(0x10 << TREE_U8(self->tree, 0x25));
    ymax = TREE_F32(self->tree, 0x18);

    if (d.u.v.x > 0.0f)
        CLIP_TO_PLANE(a, d.u.v.x, d.u.v.y, d.u.v.z, 0, 0.0f)
    else if (d.u.v.x < 0.0f)
        CLIP_TO_PLANE(a, d.u.v.x, d.u.v.y, d.u.v.z, 0, size)
    if (d.u.v.x < 0.0f)
        CLIP_TO_PLANE(b, -SegDiff_At(d, 0), -SegDiff_At(d, 1), -SegDiff_At(d, 2), 0, 0.0f)
    else if (d.u.v.x > 0.0f)
        CLIP_TO_PLANE(b, -SegDiff_At(d, 0), -SegDiff_At(d, 1), -SegDiff_At(d, 2), 0, size)
    if (d.u.v.z > 0.0f)
        CLIP_TO_PLANE(a, d.u.v.x, d.u.v.y, d.u.v.z, 2, 0.0f)
    else if (d.u.v.z < 0.0f)
        CLIP_TO_PLANE(a, d.u.v.x, d.u.v.y, d.u.v.z, 2, size)
    if (d.u.v.z < 0.0f)
        CLIP_TO_PLANE(b, -SegDiff_At(d, 0), -SegDiff_At(d, 1), -SegDiff_At(d, 2), 2, 0.0f)
    else if (d.u.v.z > 0.0f)
        CLIP_TO_PLANE(b, -SegDiff_At(d, 0), -SegDiff_At(d, 1), -SegDiff_At(d, 2), 2, size)
    if (d.u.v.y > 0.0f)
        CLIP_TO_PLANE(a, d.u.v.x, d.u.v.y, d.u.v.z, 1, ymin)
    else if (d.u.v.y < 0.0f)
        CLIP_TO_PLANE(a, d.u.v.x, d.u.v.y, d.u.v.z, 1, ymax)
    if (d.u.v.y < 0.0f)
        CLIP_TO_PLANE(b, -SegDiff_At(d, 0), -SegDiff_At(d, 1), -SegDiff_At(d, 2), 1, ymin)
    else if (d.u.v.y > 0.0f)
        CLIP_TO_PLANE(b, -SegDiff_At(d, 0), -SegDiff_At(d, 1), -SegDiff_At(d, 2), 1, ymax)

    if ((a->x <= 0.0f && b->x <= 0.0f) || (!(a->x < size) && !(b->x < size)) ||
        (a->z <= 0.0f && b->z <= 0.0f) || (!(a->z < size) && !(b->z < size)) ||
        (a->y <= ymin && b->y <= ymin) || (!(a->y < ymax) && !(b->y < ymax)))
        return 0;
    t = a->y;
    a->y = a->z;
    a->z = t;
    t = b->y;
    b->y = b->z;
    b->z = t;
    return 1;
}

/* --------------------------------------------------------------- part 3 */

/* 0x0016a680 (556 B) vtable slot 14: trims the AgeManager's cache when
   over 1 MB, follows the camera (position, field of view, level of
   detail), lets the cell tree prepare (0x00132120) and caps the detail
   texture's LOD values at 10 */
int Terrain_PrepareGeom(Terrain *self)
{
    s32   total, older, changed;

    if (g_terrainEnabled == 0)
        return 1;
    {
        static u32 s_unused = 0xffffffff;                       /* 0x00489198, guarded */
        static u32 s_unused2 = 0xffffffff;                      /* 0x004891a0, guarded */

        (void)s_unused;
        (void)s_unused2;
    }
    if (self->ageManager != NULL) {
        total = AgeManager_GetTotal(self->ageManager, &older);
        if (older > 0x100000)
            AgeManager_Free(self->ageManager, total - older + 0x80000);
        AgeManager_Tick(self->ageManager);
    }
    self->camera = g_renderer->camera;
    self->field_a8[3] = 0;
    self->field_a8[4] = 0;
    self->field_a8[5] = 0;
    self->field_a8[6] = 0;
    self->field_a8[7] = 0;
    self->field_a8[8] = 0;
    self->field_a8[9] = 0;
    self->field_a8[10] = 0;
    self->field_a8[11] = 0;
    changed = (self->field_c10 != self->level) ? 1 : 0;
    self->field_50 = *(Vec4 *)((u8 *)self->camera + 0x180);
    self->field_60 = *(Vec4 *)((u8 *)self->camera + 0x180);
    self->field_60.x = self->field_60.x / self->scale;
    self->field_60.y = self->field_60.y / self->scale;
    self->field_60.z = self->field_60.z / self->scale;
    FTOI_STORE(self->fovUnits, 0.5f + CAM_F32(self->camera, 0x1e8));
    self->level = self->field_c10;
    Terrain_UpdateLod(self);
    self->field_d60++;
    GridNode_Prepare((GridNode *)self->tree, self->file, CAM_MAT(self->camera, 0x100), changed);
    self->field_c18 = 0;
    if (self->detailTex != NULL) {
        PSXTexMap *tex = (PSXTexMap *)self->detailTex;

        {
            float lo = 10.0f;

            if (!(lo <= tex->lodMin))
                tex->lodMin = lo;
        }
        if (10.0f < tex->lodMax || !(tex->lodMax <= tex->lodMin))
            tex->lodMax = 10.0f;
    }
    VIRTUAL_CALL_AT(0x50, 0x24, void (*)(Renderer *, int))(g_renderer, 0);
    return 1;
}

/* 0x0016a8b0 (44 B) the wanted detail level (negative: 0) */
void Terrain_SetLevel(Terrain *self, s32 level)
{
    if (level < 0)
        level = 0;
    if (self->field_c10 != level) {
        self->field_c10 = level;
        self->field_c18 = 1;
    }
}

/* 0x0016a8e0 (104 B) one of the detail settings of g_terrainDetailTable
   (16 B each: the level, ..., a value for g_terrainDetailValue); the range
   comes from a fixed entry */
void Terrain_SetDetail(Terrain *self, s32 index)
{
    self->detailIndex = index;
    g_terrainDetailValue = g_terrainDetailTable[self->detailIndex].value;
    Terrain_SetLevel(self, g_terrainDetailTable[self->detailIndex].level);
    self->range = g_terrainDetailTable[9].field_4;
}

/* 0x0016a950 (592 B) Terrain::~Terrain (vtable slot 0) */
Terrain *Terrain_dtor(Terrain *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = Terrain_vtable;
        if (self->detailTex != NULL)
            VIRTUAL_CALL(self->detailTex, vtbl, 0x10, void (*)(TextureMap *))(self->detailTex);
        if (self->field_70 != NULL)
            VIRTUAL_CALL_AT(8, 0x10, void (*)(void *))(self->field_70);
        if (self->clut != NULL)
            VIRTUAL_CALL_AT(8, 0x10, void (*)(void *))(self->clut);
        if (self->textureCount != 0) {
            for (i = 0; i < self->textureCount; i++) {
                if (self->textures[i] != NULL)
                    VIRTUAL_CALL(self->textures[i], vtbl, 0x10, void (*)(TextureMap *))(self->textures[i]);
            }
        }
        if (self->tree != NULL) {
            GridNode_Free((GridNode *)self->tree, 1);
            if (self->tree != NULL)                         /* delete tree (virtual) */
                VIRTUAL_CALL_AT(0x30, 0x08, void (*)(void *, short))(self->tree, 1);
        }
        if (self->cells != NULL) {
            for (i = 0; i < self->cellCount; i++) {
                if (self->cells[i] != NULL)                 /* delete cell (virtual, vptr +4) */
                    if (self->cells[i] != NULL)                 /* delete: its own test */
                        VIRTUAL_CALL_AT(4, CELL_SLOT_DTOR, void (*)(void *, short))(self->cells[i], 1);
            }
            Mem_Free(self->cells, kFile, 1586);
        }
        if (self->ageManager != NULL)
            AgeManager_dtor(self->ageManager, 1);
        if (self->scratch != NULL)
            Mem_Free(self->scratch, kFile, 1594);
        if (self->setupPacket != NULL)
            Mem_Free(self->setupPacket, kFile, 1597);
        for (i = 0; i < 8; i++) {
            if (self->packets[i] != NULL)
                Mem_Free(self->packets[i], kFile, 1599);
            if (self->blendPackets[i] != NULL)
                Mem_Free(self->blendPackets[i], kFile, 1600);
        }
        g_terrain = NULL;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016aba0 (112 B) the level against the field of view, and squared,
   and their inverses */
void Terrain_UpdateLod(Terrain *self)
{
    s32 l2 = self->level * self->level;
    s32 f2 = self->fovUnits * self->fovUnits;

    self->lodRatio2 = (float)l2 / (float)f2;
    self->lodRatio = (float)self->level / (float)self->fovUnits;
    self->invLodRatio2 = 1.0f / self->lodRatio2;
    self->invLodRatio = 1.0f / self->lodRatio;
}

/* --------------------------------------------------------------- part 4 */

/* a cell of the ground cache (0x80 B) */
typedef struct GroundCacheEntry {
    u32         key;                /* +0x00 ix << 16 | iz; -1 empty, 0x7fffffff no cell */
    u8          pad04[8];
    float       height[4];          /* +0x0c the corners' heights, world units */
    u8          pad1c[4];
    V4          normal[4];          /* +0x20 the corners' normals (V4: the implicit ctor,
                                       Terrain_0016b5e0, default-constructs them) */
    u8          material[4];        /* +0x60 the corners' materials */
    s32         ix;                 /* +0x64 */
    s32         iz;                 /* +0x68 */
    float       fx;                 /* +0x6c */
    float       fz;                 /* +0x70 */
    u8          pad74[0xc];
} GroundCacheEntry;

GroundCacheEntry g_groundCache[32];             /* 0x004891b0 (__construct_array, the implicit ctor) */
extern s32   g_groundCacheSize;                 /* 0x00404d28: entries in use */

struct GridNode;
extern int   GridNode_GetCorners(GridNode *self, s32 x, s32 z, float *heights, float *normals,
                                 u8 *materials, s32 step);                     /* 0x00133e00 */

/* (the corner normals are divided by their distances, summed as (a + b) + c
   and made unit length, VU0 rsqrt, w 1: written out four times) */
/* *out = v at length 1 (VU0, inlined) */
static inline void Normalize_(Vec4 *out, const Vec4 &v)
{
    VU0_NORMALIZE(out, &v);
}

/* v's x, y and z divided by d, w 1, as a temporary: d comes by value (it is
   read where the temporary is made), its reciprocal is the constructor's
   local, v's members first */
struct Vec4DivR : Vec4 {
    Vec4DivR(const Vec4 &v, float d) { float inv = 1.0f / d; VEC4_SET(this, v.x * inv, v.y * inv, v.z * inv, 1.0f); }
};

/* 0x0016ac10 (2484 B) the ground under pos: its height goes into pos->y,
   the normal (blended from the cell's corners by inverse squared
   distance) into normal and the nearest corner's material into material
   (either may be NULL). The cells read are cached (g_groundCache). Off the
   terrain nothing is written; on a missing cell normal gets straight up. */
void Terrain_GetGround(Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused, u8 *material)
{
    static u32 s_unused = 0xffffffff;                       /* 0x0048a1b0, guarded */
    float  f = 1.0f, fx, fz, u, v, best, d[4], plane[4];
    float  iu, iu2, iv, iv2, uu, vv;
    s32    step = 1, ix, iz, i, k;
    s32 n2;
    s32 i2;
    s32 j;
    GroundCacheEntry *e;
    u32    key;
    float  iv2b;

    (void)s_unused;
    if (self->field_d68 != 0) {
        step = 2;
        f = 2.0f;
    }
    if (self->field_db0 == 0) {
        for (n2 = 0; n2 < 0x20; n2++) {
            g_groundCache[n2].key = 0xffffffff;
            self->field_db0 = 1;
        }
    }
    if (self->tree == NULL)
        return;
    fx = pos->x * self->invCell;
    fz = pos->z * self->invCell;
    fx = FMAX(fx, 0.0f);
    fz = FMAX(fz, 0.0f);
    ix = (s32)fx;
    iz = (s32)fz;
    if (step == 2) {
        if (ix & 1)
            ix--;
        if (iz & 1)
            iz--;
    }
    if (ix < 0)
        return;
    if (iz < 0)
        return;

    key = (ix << 16) | iz;
    e = NULL;
    for (j = 0; j < g_groundCacheSize; j++) {
        if (key == g_groundCache[j].key) {
            e = &g_groundCache[j];
            break;
        }
    }
    if (e == NULL) {
        e = &g_groundCache[self->field_db4];
        self->field_db4++;
        if (!(self->field_db4 < g_groundCacheSize))
            self->field_db4 = 0;
        if (GridNode_GetCorners((GridNode *)self->tree, ix, iz, plane, (float *)e->normal,
                                e->material, step)) {
            e->height[0] = plane[0] * self->scale;
            e->height[1] = plane[1] * self->scale;
            e->height[2] = plane[2] * self->scale;
            e->height[3] = plane[3] * self->scale;
            e->key = key;
            e->ix = ix;
            e->iz = iz;
            e->fx = fx;
            e->fz = fz;
        } else {
            if (normal != NULL) {
                normal->x = 0.0f;
                normal->y = 1.0f;
                normal->z = 0.0f;
            }
            e->key = 0x7fffffff;
            return;
        }
    }

    u = (fx - (float)ix) / f;
    v = (fz - (float)iz) / f;
    iu = 1.0f - u;
    iu2 = iu * iu;
    iv = 1.0f - v;
    iv2 = iv * iv;
    uu = u * u;
    vv = v * v;
    d[0] = uu + vv;
    d[1] = iu2 + vv;
    d[2] = uu + (iv2b = iv2);
    d[3] = iu2 + iv2;
    d[0] = FMAX(0.001f, d[0]);
    d[1] = FMAX(0.001f, d[1]);
    d[2] = FMAX(0.001f, d[2]);
    d[3] = FMAX(0.001f, d[3]);
    if (material != NULL) {
        best = 3.4028235e38f;
        for (i = 0; i < 4; i++) {
            if (d[i] < best) {
                best = d[i];
                k = i;
            }
        }
        *material = e->material[k];
    }

    if (self->format == 1 || (ix & 1) != (iz & 1)) {
        if (d[0] < d[3]) {                                  /* triangle 0-1-2 */
            pos->y = e->height[0] + u * (e->height[1] - e->height[0]) +
                     v * (e->height[2] - e->height[0]);
            if (normal != NULL)
                Normalize_(normal, Vec4Sum(Vec4Sum(Vec4DivR(e->normal[0], d[0]), Vec4DivR(e->normal[1], d[1])), Vec4DivR(e->normal[2], d[2])));
        } else {                                            /* triangle 1-2-3 */
            pos->y = e->height[2] + u * (e->height[3] - e->height[2]) +
                     (1.0f - v) * (e->height[1] - e->height[3]);
            if (normal != NULL)
                Normalize_(normal, Vec4Sum(Vec4Sum(Vec4DivR(e->normal[1], d[1]), Vec4DivR(e->normal[3], d[3])), Vec4DivR(e->normal[2], d[2])));
        }
    } else {
        if (d[1] < d[2]) {                                  /* triangle 0-1-3 */
            pos->y = e->height[0] + u * (e->height[1] - e->height[0]) +
                     v * (e->height[3] - e->height[1]);
            if (normal != NULL)
                Normalize_(normal, Vec4Sum(Vec4Sum(Vec4DivR(e->normal[0], d[0]), Vec4DivR(e->normal[1], d[1])), Vec4DivR(e->normal[2], d[2])));
        } else {                                            /* triangle 0-2-3 */
            pos->y = e->height[2] + u * (e->height[3] - e->height[2]) +
                     (1.0f - v) * (e->height[0] - e->height[2]);
            if (normal != NULL)
                Normalize_(normal, Vec4Sum(Vec4Sum(Vec4DivR(e->normal[0], d[0]), Vec4DivR(e->normal[3], d[3])), Vec4DivR(e->normal[2], d[2])));
        }
    }
}

/* 0x0016b5d0 (8 B, missing from the catalog) vtable slot 23: takes no key
   (nor passes it to the children) */
int Terrain_KeyDown(Terrain *self, s32 a, s32 b)
{
    return 0;
}

/* 0x0016b5e0 (44 B, missing from the catalog; nothing calls it) an inline
   ctor emitted here: four default vectors at +0x20 */
void *Terrain_0016b5e0(void *self)
{
    Vec4 *v;

    VU0_SET_DEFAULT_ARRAY((Vec4 *)((u8 *)self + 0x20), (Vec4 *)((u8 *)self + 0x60));
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041ff58 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041ff70 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041ff80 */
static const void *Terrain_typeinfo_bases[] = {              /* 0x0041ff90 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Terrain_typeinfo[2] = { "Terrain", Terrain_typeinfo_bases };             /* 0x0041ffa8 */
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
void *Terrain_vtable[] = {                    /* 0x00452fb0 */
    (void *)Terrain_typeinfo, 0, (void *)Terrain_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)Terrain_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)Terrain_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)Terrain_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
