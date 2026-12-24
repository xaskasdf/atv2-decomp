/* PSXRenderEpilogue.cpp - curated reconstruction of readable module
 * "PSXRenderEpilogue" (src/readable/PSXRenderEpilogue.c.gen: 28 functions,
 * plus the uncatalogued 0x001ba930).
 *
 * The module name is an artifact: organize_readable attributed it through
 * vtable_methods.csv, whose class names are shifted one RTTI node (vtable
 * 0x454930 is PSXSurfaceMaterial, not PSXRenderEpilogue). Ownership below comes
 * from the MW RTTI nodes (vtable+0 -> { name*, bases* }) and the assert
 * filenames passed to the allocator:
 *
 *   PSXSurfaceMaterial.cpp  0x1b86d0-0x1b9e5f  (asserts at lines 2118-2405)
 *     PSXRenderEpilogue         vtable 0x454950 : RenderEpilogue  (0x454a70)
 *     PSXSurfaceMaterial        vtable 0x454930 : SurfaceMaterial (0x454a50) : BaseObject
 *     Tex1Packets, PSXShaderParams (.psm loader) - non-virtual helpers
 *   PSXSurfaceShader.cpp    0x1b9e80-          (asserts at lines 98-957)
 *     PSXSurfaceShaderInstance  vtable 0x454a10 : SurfaceShaderInstance (0x454af0)
 *     PSXSurfaceShaderList      vtable 0x4549f8 : SurfaceShaderList     (0x454ad8)
 *   The TU boundary between 0x1b9e50 and 0x1b9e80 is inferred from contiguity.
 *
 * Bodies are transcribed from the Ghidra corpus and re-checked against the
 * disassembly where Ghidra lost information: the arguments of 0x1b46a0/0x1b4990,
 * the 15-argument filter-pass calls in Render (7 were on the stack), the
 * texId[0]/texId[1] slip in FlushPendingUploads, the texture and VRAM
 * block passed to the texture cache (0x177130, 0x178050), and the inlined
 * sceVu0UnitMatrix in BuildFrameConstants. GS/VIF/GIF names follow the
 * SCE SDK 3.0.3 eestruct.h.
 *
 * Every GS packet built here is a DMA REF tag followed by its payload:
 *   [REF tag qwc|addr=payload | vif0 vif1]
 *   [VIF FLUSH, BASE 0, OFFSET 0, UNPACK V4-32 n -> VU1]  [GIF tag] [A+D data...]
 *   [VIF MSCAL 0 ...]
 */
#include "curated/game_object.h"
#include "curated/texture_cache.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vu0.h"                        /* VU0_IDENTITY */
#include "curated/light.h"                      /* g_lightManager, LightManager_GetVuLights */

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_vuNopLoop;                                    /* 0x00498c28 */

/* the shared shader parameter sets and the animation / pass-group name tables (the static initializer
   0x0044e300 builds them; the tables' destructors registered) */
struct DynamicStringTable : NamedTable {
    DynamicStringTable();
    ~DynamicStringTable();
};
PSXShaderParams g_shaderParamsA;                       /* 0x00498de0 */
PSXShaderParams g_shaderParamsB;                       /* 0x00498ed0 */
DynamicStringTable g_sharedAnimTableObject;            /* 0x00498fd0 */
DynamicStringTable g_passGroupTableObject;             /* 0x00499010 */
PSXShaderParams *g_dat_00408360 = &g_shaderParamsA;    /* 0x00408360 */
PSXShaderParams *g_defaultShaderParams = &g_shaderParamsB; /* 0x00408368 */
NamedTable *g_sharedAnimTable = &g_sharedAnimTableObject;  /* 0x00408370 */
NamedTable *g_passGroupTable = &g_passGroupTableObject;    /* 0x00408378 */

/* TEX1 bits kept from the descriptor: LCM, MMAG, MMIN, MTBA, L (MXL and K are rebuilt) */
#define TEX1_KEEP_MASK      0x1803e1ULL

/* TEX0 that samples a 640x480 frame buffer at fbp (TBW 10, CT32, TW 1024,
   TH 512, TCC, TFX decal) */
#define TEX0_FRAMEBUFFER(fbp) ((((u64)(s64)(fbp) << 11) >> 6) | 0xe68028000ULL)

/* ------------------------------------------------------- engine-side types */

typedef struct ParameterBlock { u8 opaque[0x440]; } ParameterBlock;

/* ------------------------------------------------------------- this module */

enum FilterSource {
    FILTER_SOURCE_NONE         = 0,
    FILTER_SOURCE_RENDERTARGET = 1,
    FILTER_SOURCE_FRAMEBUFFER  = 2
};

/* TEX1 override packets: one for single-layer and one for dual-layer passes */
typedef struct Tex1Packet {         /* 0x50 B */
    DmaTag tag;                  /* +0x00 qwc 4 */
    u32  vif[4];                    /* +0x10 FLUSH BASE OFFSET UNPACK x2 -> 0x320 */
    GifTag gif;                     /* +0x20 A+D registers, EOP */
    u64  tex1, tex1Reg;             /* +0x30 TEX1_1 */
    u32  mscal[4];                  /* +0x40 */
} Tex1Packet;

typedef struct Tex1PacketDual {     /* 0x60 B */
    DmaTag tag;                  /* +0x00 qwc 5 */
    u32  vif[4];                    /* +0x10 FLUSH BASE OFFSET UNPACK x3 -> 0x320 */
    GifTag gif;                     /* +0x20 A+D registers, EOP */
    u64  tex1_1, tex1Reg1;          /* +0x30 TEX1_1 (layer 0) */
    u64  tex1_2, tex1Reg2;          /* +0x40 TEX1_2 (layer 1) */
    u32  mscal[4];                  /* +0x50 */
} Tex1PacketDual;

typedef struct Tex1Packets {        /* 0xc B, pooled per material and frame */
    Tex1Packet         *single;     /* +0x0 */
    Tex1PacketDual     *dual;       /* +0x4 */
    struct Tex1Packets *next;       /* +0x8 */
} Tex1Packets;

#define INSTANCE_VCALL(inst, off) \
    (VIRTUAL_CALL((inst), vptr, (off), void (*)(PSXSurfaceShaderInstance *))(inst))

/* ---------------------------------------------------------------- externs */

extern s32         g_debugTextureSize;          /* 0x00498bb8: 0x40/0x80/0x100 forces a test shader */

extern void  iFlushCache(int mode);                                             /* syscall stub 0x0035a450
                                                                                   (-0x68) */

extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* Parameterblocks_internal_00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* Parameterblocks_internal_00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                     /* FUN_00142150 */

#define RENDERER_SYNC(r) (VIRTUAL_CALL((r), vtbl50, 0x24, void (*)(Renderer *, int))((r), 0))
extern u32 TriStripPrologue[];          /* 0x003c0140 */
extern u32 TriStripClipper[];           /* 0x003c0600 */
#define MPG_3C0140  ((void *)TriStripPrologue)
#define MPG_3C0600  ((void *)TriStripClipper)


extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *image);                          /* 0x00159e80 */
extern s32   PSXTexMap_LodToLevel(PSXTexMap *image, s32 lod);                   /* 0x00159c70 */
extern float TexImage_LodForSize(PSXTexMap *image, float size);                  /* FUN_001c78e0 */


extern int   PSXShaderDescriptor_BindTexture(PSXShaderDescriptor *d, PSXTexMap *img, u8 *gs, s32 layer);  /* FUN_001b7340 */
extern void  PSXShaderDescriptor_BindRenderTargetCopy(PSXShaderDescriptor *d, u8 *target, s32 layer);    /* FUN_001b7830 */
extern void  PSXShaderDescriptor_BindBackBuffer(PSXShaderDescriptor *d, s32 layer);                      /* FUN_001b7a30 */
extern void  PSXShaderDescriptor_BindFrontBuffer(PSXShaderDescriptor *d, s32 layer);                     /* FUN_001b7c20 */
extern s32   ShaderDescriptor_GetFrame(PSXShaderDescriptor *d, s32 layer);                            /* FUN_001bedc0 */
extern DmaTag *PSXVertexAnimationData_GetPacket(PSXVertexAnimationData *a);   /* 0x001b46a0 */
extern DmaTag *PSXPixelAnimationData_GetPacket(PSXPixelAnimationData *b);     /* 0x001b4990 */
extern int   ShaderAnim_Update(ShaderAnim *anim);                               /* 0x001beb60 */

/* base classes, curated in SurfaceMaterial.cpp and SurfaceShader.cpp */
extern PSXRenderEpilogue *RenderEpilogue_ctor(PSXRenderEpilogue *self);         /* 0x001bf170 */
extern PSXRenderEpilogue *RenderEpilogue_dtor(PSXRenderEpilogue *self, short flag); /* 0x001bf190 */
extern int   RenderEpilogue_Load(PSXRenderEpilogue *self, ParameterBlock *pb);  /* 0x001bf1e0 */
extern PSXSurfaceMaterial *SurfaceMaterial_ctor(PSXSurfaceMaterial *self);      /* 0x001bf1f0 */
extern PSXSurfaceMaterial *SurfaceMaterial_dtor(PSXSurfaceMaterial *self, short flag); /* 0x001bf310 */
extern ShaderAnim *ShaderDescriptor_FindAnim(PSXShaderDescriptor *d, u32 key);  /* 0x001bf050 */
extern s32   SurfaceMaterial_GetShaderIndex(PSXSurfaceMaterial *self, s32 pass,
                                            ShaderAnim *anim);                  /* 0x001c01e0 */
extern PSXSurfaceShaderInstance *SurfaceShaderInstance_ctor(PSXSurfaceShaderInstance *self,
                                                            s32 renderMode);    /* 0x001c0390 */
extern PSXSurfaceShaderInstance *SurfaceShaderInstance_dtor(PSXSurfaceShaderInstance *self,
                                                            short flag);        /* 0x001c03e0 */
extern RenderNode *SurfaceShaderInstance_Enqueue(PSXSurfaceShaderInstance *self,
                                                 PSXSurfaceGeometry *geom,
                                                 PSXSurfaceShaderInstance **owner); /* 0x001c0430 */
extern PSXSurfaceShaderList *SurfaceShaderList_ctor(PSXSurfaceShaderList *self); /* 0x001c04e0 */
extern PSXSurfaceShaderList *SurfaceShaderList_dtor(PSXSurfaceShaderList *self,
                                                    short flag);                /* 0x001c0570 */
extern s32   SurfaceShaderList_AddInstance(PSXSurfaceShaderList *self, PSXShaderDescriptor *desc,
                                           PSXShaderDescriptor **shared);       /* 0x001c06f0 */
extern void  NodePool_Reset(NodePool *self);                                    /* FUN_00108370 */

/* PSXSurfaceShader.cpp packet builders (curated in animatedMapInitialFrame.cpp) */
extern DmaTag *PSXSurfaceShader_CreateFilter(u64 tbp, s32 psm, s32 width, s32 height,
                                             s32 filterWidth, s32 filterHeight,
                                             s32 passes);                       /* 0x001bc6f0 */
extern DmaTag *PSXSurfaceShader_CreateFrameBufferFilter(u64 tbp, s32 width, s32 height,
                                                        s32 passes);            /* 0x001bc980 */
extern void  PSXSurfaceShader_BuildCopyPass(u32 *out, s32 psm, u64 dstTbp, s32 width, s32 height,
                                            u32 fbMask, u64 srcTex0, s32 srcWidth, s32 srcHeight,
                                            s32 u0, s32 v0, s32 uWidth, s32 vHeight,
                                            s32 bilinear, s32 inset);           /* 0x001bc1e0 */
extern DmaTag *PSXSurfaceShader_BuildEndOfFrame(DmaTag *pkt);                   /* 0x001bb690 */
extern DmaTag *PSXSurfaceShader_BuildPostFilter(DmaTag *pkt);                   /* 0x001bb7e0 */

/* ---- file statics of PSXSurfaceShader.cpp */
static s32     s_targetZbp;          /* 0x00498c58 ZBUF.ZBP for the next pass (game Z buffer
                                        or a temporary one taken by a prologue) */
static DmaTag *s_frameCopyTarget;    /* 0x00498c60 last prologue target (texId -2) */
static DmaTag *s_postFilterPacket;   /* 0x00498c68 */
static DmaTag *s_endOfFramePacket;   /* 0x00498c70 */
static s32        s_tempVramBlock;      /* 0x00498c78 */
static s32        s_c20;                     /* 0x00498c20: reset each frame, unused here */
static s32        s_c30;                     /* 0x00498c30 */
static s32        s_c38;                     /* 0x00498c38 */
static s32        s_c40;                     /* 0x00498c40 */
static s32        s_c48;                     /* 0x00498c48 */
static s32        s_c50;                     /* 0x00498c50 */

static const char kMaterialFile[] = "PSXSurfaceMaterial.cpp";
static const char kShaderFile[]   = "PSXSurfaceShader.cpp";

void PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                DmaTag *pixelAnimPacket, DmaTag *tex1Packet);
DmaTag *PSXSurfaceShader_BuildFrameConstants(DmaTag *pkt, Camera *cam);

/* ======================================================= PSXSurfaceMaterial.cpp */

/* 0x001b86d0 (60 B) PSXRenderEpilogue::PSXRenderEpilogue */
PSXRenderEpilogue *PSXRenderEpilogue_ctor(PSXRenderEpilogue *self)
{
    RenderEpilogue_ctor(self);
    self->vptr = PSXRenderEpilogue_vtable;
    self->filterPacket = NULL;
    self->filterSource = FILTER_SOURCE_NONE;
    return self;
}

/* 0x001b8710 (124 B) PSXRenderEpilogue::~PSXRenderEpilogue (vtable slot 0) */
PSXRenderEpilogue *PSXRenderEpilogue_dtor(PSXRenderEpilogue *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXRenderEpilogue_vtable;
        if (self->filterPacket != NULL)
            Mem_Free(self->filterPacket, kMaterialFile, 2118);
        RenderEpilogue_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b8790 (512 B) PSXRenderEpilogue::Load (vtable slot 1): reads the post
   filter settings and builds the filter packet. */
int PSXRenderEpilogue_Load(PSXRenderEpilogue *self, ParameterBlock *pb)
{
    char source[132];
    s32  rtWidth, rtHeight, filterWidth, filterHeight;
    s32 psm, filterTexture, passes;
    u64  srcTbp;

    RenderEpilogue_Load(self, pb);
    rtWidth = 0x80;
    rtHeight = 0x80;
    psm = 2;
    passes = 1;
    filterTexture = 0;
    srcTbp = RENDER_TARGET_TBP;
    ParameterBlock_GetInt(pb, "filterTexture", 0, &filterTexture);
    ParameterBlock_GetInt(pb, "textureFrameBufferFormat", psm, &psm);
    ParameterBlock_GetInt(pb, "filterPasses", passes, &passes);
    ParameterBlock_GetInt(pb, "renderTargetWidth", rtWidth, &rtWidth);
    ParameterBlock_GetInt(pb, "renderTargetHeight", rtHeight, &rtHeight);
    filterWidth = rtWidth;
    filterHeight = rtHeight;
    ParameterBlock_GetInt(pb, "filterTargetWidth", rtWidth, &filterWidth);
    ParameterBlock_GetInt(pb, "filterTargetHeight", filterHeight, &filterHeight);
    ParameterBlock_GetString(pb, "filterSourceLocation", "RenderTarget", source, -1);

    self->filterSource = FILTER_SOURCE_NONE;
    if (stricmp(source, "RenderTarget") == 0) {
        self->filterSource = FILTER_SOURCE_RENDERTARGET;
    } else if (stricmp(source, "FrameBuffer") == 0) {
        srcTbp = 0;
        self->filterSource = FILTER_SOURCE_FRAMEBUFFER;
    }

    if (passes == 0)
        filterTexture = 0;
    if (7 < passes * 2)
        passes = 3;

    if (filterTexture != 0) {
        if (self->filterSource == FILTER_SOURCE_FRAMEBUFFER)
            self->filterPacket = (u8 *)PSXSurfaceShader_CreateFrameBufferFilter(
                RENDER_TARGET_TBP, rtWidth, rtHeight, passes);
        else
            self->filterPacket = (u8 *)PSXSurfaceShader_CreateFilter(
                srcTbp, psm, rtWidth, rtHeight, filterWidth, filterHeight, passes);
    }
    return 1;
}

/* 0x001b8990 (788 B) Tex1Packets::Tex1Packets: the two TEX1 override packets.
   VU1 receives them at 0x320 and kicks them to the GS through MSCAL 0. */
Tex1Packets *Tex1Packets_ctor(Tex1Packets *self)
{
    self->single = (Tex1Packet *)Mem_AllocAligned(0x40, sizeof(Tex1Packet), kMaterialFile, 2180);
    memset(self->single, 0, sizeof(Tex1Packet));
    DmaTag_Set(&self->single->tag, 4, DMA_ID_REF, &self->single->tag + 1);
    self->single->vif[0] = VIF_FLUSH;
    self->single->vif[1] = VIF_BASE(0);
    self->single->vif[2] = VIF_OFFSET(0);
    self->single->vif[3] = VIF_UNPACK_V4_32(2, 0x320);
    GIFTAG_CLEAR(&self->single->gif);
    self->single->gif.FLG = GIF_PACKED;
    self->single->gif.EOP = 1;
    self->single->gif.NREG = 1;
    self->single->gif.NLOOP = 1;
    self->single->gif.REGS0 = GIF_REG_AD;
    self->single->mscal[0] = VIF_MSCAL(0);
    self->single->mscal[1] = 0;
    self->single->mscal[2] = 0;
    self->single->mscal[3] = 0;
    self->single->tex1Reg = SCE_GS_TEX1_1;

    self->dual = (Tex1PacketDual *)Mem_AllocAligned(0x40, sizeof(Tex1PacketDual), kMaterialFile, 2206);
    memset(self->dual, 0, sizeof(Tex1PacketDual));
    DmaTag_Set(&self->dual->tag, 5, DMA_ID_REF, &self->dual->tag + 1);
    self->dual->vif[0] = VIF_FLUSH;
    self->dual->vif[1] = VIF_BASE(0);
    self->dual->vif[2] = VIF_OFFSET(0);
    self->dual->vif[3] = VIF_UNPACK_V4_32(3, 0x320);
    GIFTAG_CLEAR(&self->dual->gif);
    self->dual->gif.FLG = GIF_PACKED;
    self->dual->gif.EOP = 1;
    self->dual->gif.NREG = 2;
    self->dual->gif.NLOOP = 1;
    self->dual->gif.REGS0 = GIF_REG_AD;
    self->dual->gif.REGS1 = GIF_REG_AD;
    self->dual->mscal[0] = VIF_MSCAL(0);
    self->dual->mscal[1] = 0;
    self->dual->mscal[2] = 0;
    self->dual->mscal[3] = 0;
    self->dual->tex1Reg1 = SCE_GS_TEX1_1;
    self->dual->tex1Reg2 = SCE_GS_TEX1_2;

    self->next = NULL;
    return self;
}

/* 0x001b8cb0 (128 B) Tex1Packets::~Tex1Packets */
Tex1Packets *Tex1Packets_dtor(Tex1Packets *self, short flag)
{
    if (self != NULL) {
        if (self->single != NULL)
            Mem_Free(self->single, kMaterialFile, 2238);
        if (self->dual != NULL)
            Mem_Free(self->dual, kMaterialFile, 2239);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b8d30 (120 B) PSXSurfaceMaterial::PSXSurfaceMaterial */
PSXSurfaceMaterial *PSXSurfaceMaterial_ctor(PSXSurfaceMaterial *volatile self)
{
    Tex1Packets *p;

    SurfaceMaterial_ctor(self);
    self->vptr = PSXSurfaceMaterial_vtable;
    p = (Tex1Packets *)Mem_New(sizeof(Tex1Packets), kMaterialFile, 2245);
    if (p != NULL)
        p = (__typeof__(p))Tex1Packets_ctor(p);
    self->tex1Packets = (__typeof__(self->tex1Packets))p;
    self->tex1Used = 0;
    self->tex1Frame = 0;
    self->defaultPixelAnimPacket = NULL;
    return self;
}

/* 0x001b8db0 (152 B) PSXSurfaceMaterial::~PSXSurfaceMaterial (vtable slot 0) */
PSXSurfaceMaterial *PSXSurfaceMaterial_dtor(PSXSurfaceMaterial *self, short flag)
{
    Tex1Packets *p, *next;

    if (self != NULL) {
        self->vptr = PSXSurfaceMaterial_vtable;
        for (p = self->tex1Packets; p != NULL; p = next) {
            next = p->next;
            Tex1Packets_dtor(p, 1);
        }
        SurfaceMaterial_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b8e50 (604 B) PSXSurfaceMaterial::ComputeLodTable: fills lod[pass][layer]
   with the GS LOD for each textured layer. Registers (verified): a0 mat,
   a1 lod, a2 layerScale, f12 unused (PSXSurfaceGeometry passes its
   layerScaleCount), f13 maxSize, f14 scale. */
void PSXSurfaceMaterial_ComputeLodTable(PSXSurfaceMaterial *mat, float (*lod)[2],
                                        const float *layerScale, float unused,
                                        float maxSize, float scale)
{
    static float s_maxSizeFactor = 1.5f;        /* 0x00498bd0 */
    s32         pass, layer, id;
    PSXShaderDescriptor *desc;
    TextureMap *texture;
    PSXTexMap   *image;
    float       size, k;

    maxSize = maxSize * s_maxSizeFactor;
    for (pass = 0; pass < mat->passCount; pass++) {
        desc = mat->passes[pass];
        for (layer = 0; layer < desc->layerCount; layer++) {
            id = desc->texId[layer];
            if (id == -1)
                continue;
            if (id == -2)
                continue;
            if (id == -3)
                continue;
            if (id == -4)
                continue;
            texture = (TextureMap *)g_textureTable->entries[id].object;
            if (texture == NULL)
                continue;
            image = TEXTUREMAP_GETIMAGE(texture, ShaderDescriptor_GetFrame(desc, layer));
            k = scale * layerScale[desc->texCoordIndex[layer]];
            size = k * (float)image->width;
            if (size > maxSize)
                size = maxSize;
            lod[pass][layer] = TexImage_LodForSize((PSXTexMap *)texture, size);   /* the texture map, not the image */
            if (pass == 0 && DESC_MIPMODE0_BF(desc->flags) == 2)
                BIT_OF(image->cacheFlags, 0, 2) = 1;
            if (pass == 1 && DESC_MIPMODE1_BF(desc->flags) == 2)
                BIT_OF(image->cacheFlags, 0, 2) = 1;
        }
    }
}

/* 0x001b94b0 (600 B) PSXSurfaceMaterial::SetupTex1: rebuilds MXL and K of the
   pass's TEX1 into the frame's override packet. Returns 0 for textures
   without mipmaps. The frame lookup takes the pass index, not the layer
   (verified in the disassembly). */
int PSXSurfaceMaterial_SetupTex1(PSXSurfaceMaterial *self, const float (*lod)[2],
                                 PSXShaderDescriptor *desc, Tex1Packets *packets,
                                 s32 pass, s32 layer)
{
    TextureMap *texture = (TextureMap *)g_textureTable->entries[desc->texId[layer]].object;
    PSXTexMap   *image = TEXTUREMAP_GETIMAGE(texture, ShaderDescriptor_GetFrame(desc, pass));
    s32         lv, maxLevel;
    float       k;
    u64         tex1;
    s32         n;

    if (image->flags & 0x10) {

        maxLevel = 0;
        for (lv = image->level + 1; lv < image->levelCount; lv++)
            maxLevel++;
        maxLevel = (0 > maxLevel) ? 0 : maxLevel;

        if (lod != NULL)
            FTOI_STORE_S(n, lod[pass][layer] + 0.5f);
        else
            FTOI_STORE_S(n, image->lodMin + 0.5f);
        n = PSXTexMap_LodToLevel(image, n) - image->level;
        k = (float)n;
        if (k < 0.0f)
            k += 256.0f;

        /* TEX1.MXL (bits 2-4) and TEX1.K (bits 32-43, 1/16 units) */
        tex1 = ((u64)(s64)maxLevel << 2) | ((u64)(s64)(s32)(k * 16.0f) << 32);
        if (desc->layerCount == 1)
            packets->single->tex1 = tex1 | (*(u64 *)(desc->gsPacket + 0x80) & TEX1_KEEP_MASK);
        else if (layer == 0)
            packets->dual->tex1_1 = tex1 | (*(u64 *)(desc->gsPacket + 0x70) & TEX1_KEEP_MASK);
        else
            packets->dual->tex1_2 = tex1 | (*(u64 *)(desc->gsPacket + 0x100) & TEX1_KEEP_MASK);
        return 1;
    }
    return 0;
}

/* A packet pointer as the original declares it: through an aligned typedef. The compiler keeps the
   typedef's alignment on the POINTER variable, so when one is spilled its 4-byte slot is aligned to 16
   (the frame's untouched bytes before extraPacket's slot and pktA's own bucket). */
typedef DmaTag DmaTagQ __attribute__((aligned(16)));

/* 0x001b90b0 (1024 B) PSXSurfaceMaterial::Submit: queues every enabled pass of
   the material on its shader instance for this frame. */
void PSXSurfaceMaterial_Submit(PSXSurfaceMaterial *self, PSXSurfaceGeometry *geom,
                               DmaTagQ *extraPacket, const float (*lod)[2],
                               s32 animKey, int singlePass)
{
    s32          passCount, limit, pass, layer, k, slot;
    DmaTagQ  *pktA, *pktB, *tex1Pkt;
    Tex1Packets *node;

    if (BIT_OF(self->flags, 0, 0)) {
        passCount = self->passCount;
        limit = passCount;
        if (singlePass)
            passCount = 1;
        passCount = (passCount < limit) ? passCount : limit;
    } else {
        passCount = self->passCount;
    }

    if (g_surfaceShaderList->frame != self->tex1Frame) {
        self->tex1Used = 0;
        self->tex1Frame = g_surfaceShaderList->frame;
    }

    if (g_debugTextureSize != 0) {
        TextureMap  *texture;

        /* debug: draw with test shader/texture 0-3 picked by the forced size */
        switch (g_debugTextureSize) {
        default:
        case 0x20:
            slot = 0;
            break;
        case 0x40:
            slot = 1;
            break;
        case 0x80:
            slot = 2;
            break;
        case 0x100:
            slot = 3;
            break;
        }
        texture = (TextureMap *)g_textureTable->entries[slot].object;
        *(float *)((u8 *)texture + 0x1c) = 10.0f;
        for (limit = 0; limit < passCount; limit++)
            PSXSurfaceShaderList_Queue(g_surfaceShaderList->instances[slot], geom, extraPacket,
                                       NULL, NULL, NULL);
    } else {
        for (pass = 0; pass < passCount; pass++) {
            PSXShaderDescriptor  *desc;
            ShaderAnim  *anim;

            desc = self->passes[pass];
            if (!BIT_OF(desc->flags, 0, 1))
                continue;

            anim = ShaderDescriptor_FindAnim(desc, (u32)animKey);
            pktA = NULL;
            pktB = self->defaultPixelAnimPacket;
            tex1Pkt = NULL;
            if (anim != NULL) {
                ShaderAnim_Update(anim);
                if (anim->vertexAnim != NULL)
                    pktA = PSXVertexAnimationData_GetPacket(anim->vertexAnim);
                if (anim->pixelAnim != NULL)
                    pktB = PSXPixelAnimationData_GetPacket(anim->pixelAnim);
            }

            if (DESC_MIPMODE0_BF(desc->flags) == 2 || DESC_MIPMODE1_BF(desc->flags) == 2) {
                int          dirty;

                /* take node #tex1Used of the pool, growing the list on demand */
                {
                    Tex1Packets *prev = node = self->tex1Packets;
                    for (k = -1; k != self->tex1Used; k++) {
                        if (node == NULL) {
                            node = (Tex1Packets *)Mem_New(sizeof(Tex1Packets), kMaterialFile, 2405);
                            if (node != NULL)
                                node = (__typeof__(node))Tex1Packets_ctor(node);
                            prev->next = node;
                        }
                        prev = node;
                        node = prev->next;
                    }
                    self->tex1Used++;

                    dirty = 0;
                    for (layer = 0; layer < desc->layerCount; layer++) {
                        u8           useTex1;

                        useTex1 = (pass == 0) ? BIT_OF(desc->flags, 0, 7) : (desc->flags2 & 1);
                        if (useTex1 && desc->texId[layer] != -1 &&
                            PSXSurfaceMaterial_SetupTex1(self, lod, desc, prev, pass, layer))
                            dirty = 1;
                    }
                    if (dirty)
                        tex1Pkt = (desc->layerCount == 1) ? &prev->single->tag : &prev->dual->tag;
                }
            }

            slot = SurfaceMaterial_GetShaderIndex(self, pass, anim);
            PSXSurfaceShaderList_Queue(g_surfaceShaderList->instances[slot], geom, extraPacket,
                                       pktA, pktB, tex1Pkt);
        }
    }
}

/* 0x001b9710 (236 B) PSXSurfaceMaterial::FlushPendingUploads: the 16-bit
   textures of each pass give their texture cache squares back. The layer-1
   test checks texId[1] but then reads texId[0]'s texture: a slip in the
   original source, kept as is (verified in the disassembly). */
void PSXSurfaceMaterial_FlushPendingUploads(PSXSurfaceMaterial *self)
{
    s32         pass;
    PSXShaderDescriptor *desc;
    PSXTexMap  *tex;

    for (pass = 0; pass < self->passCount; pass++) {
        desc = self->passes[pass];
        if (desc->texId[0] != -1) {
            tex = (PSXTexMap *)g_textureTable->entries[desc->texId[0]].object;
            if (tex->cacheFlags & TEXCACHE_16BIT)
                PSXTextureMapManager_ReleaseTex(g_textureCache, tex);
        }
        if (desc->texId[1] != -1) {
            tex = (PSXTexMap *)g_textureTable->entries[desc->texId[0]].object;
            if (tex->cacheFlags & TEXCACHE_16BIT)
                PSXTextureMapManager_ReleaseTex(g_textureCache, tex);
        }
    }
}

/* 0x001b9800 (8 B) PSXSurfaceMaterial::SetDefaultPixelAnimPacket */
void PSXSurfaceMaterial_SetDefaultAnimPacketB(PSXSurfaceMaterial *self, DmaTag *packet)
{
    self->defaultPixelAnimPacket = packet;
}

/* 0x001b9810 (212 B) PSXShaderParams::PSXShaderParams: GS defaults */
PSXShaderParams *PSXShaderParams_ctor(PSXShaderParams *p)
{
    p->microProgramName[0] = '\0';
    p->shaderType = 0;
    p->MipMap = 1;
    p->textureColorComponent = 1;
    p->textureFunction = 0;
    p->sourceAlphaValueWhenAis0 = 0xff;
    p->sourceAlphaValueWhenAis1 = 0xff;
    p->methodOfExpandingTextureAlpha = 0;
    p->inputColorA = 0;
    p->inputColorB = 1;
    p->inputAlphaC = 0;
    p->inputColorD = 1;
    p->fixedAlphaValue = 0x80;
    p->wrapModeHorizontal = 0;
    p->wrapModeVertical = 0;
    p->minClampParameterInUDirection = 0;
    p->maxClampParameterInUDirection = 0;
    p->minClampParameterInVDirection = 0;
    p->maxClampParameterInVDirection = 0;
    p->colorClampingMethod = 1;
    p->alphaCorrectionValue = 0;
    p->alphaBlendingControlInUnitsOfPixels = 0;
    p->gouraudShadingOnOff = 1;
    p->textureMappingOnOff = 1;
    p->foggingOnOff = 1;
    p->alphaBlendingOnOff = 0;
    p->onePassAntiAliasingOnOff = 0;
    p->textureCoordinatesSTQorUV = 0;
    p->environmentContext0or1 = 0;
    p->fragmentValueControlFixedOrNot = 0;
    p->alphaTestOnOff = 1;
    p->alphaTestMethod = 6;
    p->alphaReferenceValue = 0x78;
    p->processingMethodWhenFailedInAlphaTest = 0;
    p->destinationAlphaTestOnOff = 0;
    p->destinationAlphaTestMode = 1;
    p->depthTestMethod = 2;
    p->zWriteDisabled = 0;
    p->lodCalculationMethod = 1;
    p->magFilter = 1;
    p->minFilter = 4;
    p->L = 0;
    p->K = 0xffb8;
    return p;
}

/* 0x001b98f0 (1376 B) PSXShaderParams::Load: reads <name>.psm. Every key
   defaults to the current value. */
int PSXShaderParams_Load(PSXShaderParams *p, const char *name)
{
    ParameterBlock pb;
    char           path[272];
    char           type[64];
    char          *ext;

    ParameterBlock_ctor(&pb);
    strcpy(path, name);
    ext = strrchr(path, '.');               /* inlined backwards scan */
    if (ext != NULL)
        strcpy(ext, ".psm");
    else
        strcat(path, ".psm");

    if (!ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }

    ParameterBlock_SelectSection(&pb, "DefaultShaderParams");
    ParameterBlock_GetString(&pb, "microProgramName", p->microProgramName,
                             p->microProgramName, 0x40);
    ParameterBlock_GetString(&pb, "ShaderType", "3D", type, 0x40);
    if (stricmp(type, "3D") == 0)
        p->shaderType = 0;
    else if (stricmp(type, "2D") == 0)
        p->shaderType = 1;

#define GET(key) ParameterBlock_GetInt(&pb, #key, p->key, &p->key)
    GET(MipMap);
    GET(textureColorComponent);
    GET(textureFunction);
    GET(sourceAlphaValueWhenAis0);
    GET(sourceAlphaValueWhenAis1);
    GET(methodOfExpandingTextureAlpha);
    GET(inputColorA);
    GET(inputColorB);
    GET(inputAlphaC);
    GET(inputColorD);
    GET(fixedAlphaValue);
    GET(wrapModeHorizontal);
    GET(wrapModeVertical);
    GET(minClampParameterInUDirection);
    GET(maxClampParameterInUDirection);
    GET(minClampParameterInVDirection);
    GET(maxClampParameterInVDirection);
    GET(colorClampingMethod);
    GET(alphaCorrectionValue);
    GET(alphaBlendingControlInUnitsOfPixels);
    GET(gouraudShadingOnOff);
    GET(textureMappingOnOff);
    GET(foggingOnOff);
    GET(alphaBlendingOnOff);
    GET(onePassAntiAliasingOnOff);
    GET(textureCoordinatesSTQorUV);
    GET(environmentContext0or1);
    GET(fragmentValueControlFixedOrNot);
    GET(alphaTestOnOff);
    GET(alphaTestMethod);
    GET(alphaReferenceValue);
    GET(processingMethodWhenFailedInAlphaTest);
    GET(destinationAlphaTestOnOff);
    GET(destinationAlphaTestMode);
    GET(depthTestMethod);
    GET(zWriteDisabled);
    GET(lodCalculationMethod);
    GET(magFilter);
    GET(minFilter);
    GET(L);
    GET(K);
#undef GET

    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* 0x001b9e50 (16 B) PSXShaderDescriptor::GetTexId */
s16 PSXShaderDescriptor_GetTexId(PSXShaderDescriptor *desc, s32 layer)
{
    return desc->texId[layer];
}

/* 0x001b9e60 (8 B) PixelAnimationData (vtable 0x4549c0) slot 1, the base
   AllocPacket: nothing (an inline emitted here) */
void PixelAnimationData_AllocPacket(void *self)
{
    (void)self;
}

/* 0x001b9e70 (8 B) PixelAnimationData slot 2, the base Update: nothing */
void PixelAnimationData_Update(void *self)
{
    (void)self;
}

/* ========================================================= PSXSurfaceShader.cpp */

/* 0x001b9e80 (60 B) PSXSurfaceShaderInstance::PSXSurfaceShaderInstance */
PSXSurfaceShaderInstance *PSXSurfaceShaderInstance_ctor(PSXSurfaceShaderInstance *self,
                                                        s32 renderMode)
{
    SurfaceShaderInstance_ctor(self, renderMode);
    self->vptr = PSXSurfaceShaderInstance_vtable;
    self->gsPacket = NULL;
    self->flags = 0;
    return self;
}

/* 0x001b9ec0 (124 B) PSXSurfaceShaderInstance::~PSXSurfaceShaderInstance (slot 0) */
PSXSurfaceShaderInstance *PSXSurfaceShaderInstance_dtor(PSXSurfaceShaderInstance *self,
                                                        short flag)
{
    if (self != NULL) {
        self->vptr = PSXSurfaceShaderInstance_vtable;
        if (self->gsPacket != NULL)
            Mem_Free(self->gsPacket, kShaderFile, 98);
        SurfaceShaderInstance_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b9f40 (412 B) PSXSurfaceShaderInstance::RunPrologue: sends the
   prologue packets and redirects their FRAME registers to the current target.
   An off-screen FBP (above 446) is swapped for a temporary VRAM block. */
void PSXSurfaceShaderInstance_RunPrologue(PSXSurfaceShaderInstance *self)
{
    PSXRenderPrologue *pro = self->prologue;
    u8  *pkt;
    u64  frame;

    if (pro->setupPacket != NULL)
        Dma_AddRef(g_renderer, pro->setupPacket, 1);

    pkt = pro->targetPacket;
    if (pkt == NULL)
        return;

    /* FRAME_1/FRAME_2: anything but the render target goes to the back buffer */
    if ((*(u64 *)(pkt + 0x30) & GS_PAGE_MASK) != RENDER_TARGET_FBP) {
        frame = *(u64 *)(pkt + 0x30) & ~GS_PAGE_MASK;
        *(u64 *)(pkt + 0x30) = frame | (s64)PSXVideoCard_GetDrawFbp(g_videoCard);
        *(u64 *)(pkt + 0x40) = (*(u64 *)(pkt + 0x40) & ~GS_PAGE_MASK) |
                               (s64)PSXVideoCard_GetDrawFbp(g_videoCard);
    }
    /* ZBUF_1/ZBUF_2: a ZBP past page 446 is a placeholder for a temporary Z buffer */
    if ((*(u64 *)(pkt + 0x50) & GS_PAGE_MASK) >= 0x1bf) {
        s_tempVramBlock = PSXTextureMapManager_Acquire(g_textureCache, NULL);
        s_targetZbp = s_tempVramBlock * 0x100 / 4 / 0x800;
        *(u64 *)(pkt + 0x50) = (*(u64 *)(pkt + 0x50) & ~GS_PAGE_MASK) | (s64)s_targetZbp;
        *(u64 *)(pkt + 0x60) = (*(u64 *)(pkt + 0x60) & ~GS_PAGE_MASK) | (s64)s_targetZbp;
    }
    Dma_AddRef(g_renderer, pro->targetPacket, 1);
    s_frameCopyTarget = (DmaTag *)pkt;
}

/* Tail shared by Render and RunEpilogue: restore VU1 constants and GS state
   after a filter, give back the temporary Z buffer, use the game's again. */
#define FINISH_FILTER()                                                         \
    do {                                                                        \
        Dma_AddRef(g_renderer, g_surfaceShaderList->frameConstants, 1);         \
        s_postFilterPacket = PSXSurfaceShader_BuildPostFilter(s_postFilterPacket); \
        Dma_AddRef(g_renderer, s_postFilterPacket, 1);                          \
        if (s_tempVramBlock != 0) {                                             \
            PSXTextureMapManager_Release(g_textureCache, NULL, s_tempVramBlock); \
            s_tempVramBlock = 0;                                                \
        }                                                                       \
        s_targetZbp = PSXVideoCard_GetZbp(g_videoCard);                             \
    } while (0)

/* 0x001ba0e0 (2120 B) PSXSurfaceShaderInstance::Render (vtable slot +0x10):
   binds the pass's textures and microprogram, then emits every queued node. */
void PSXSurfaceShaderInstance_Render(PSXSurfaceShaderInstance *self)
{
    RenderNode *n;
    PSXSurfaceGeometry         *geom;
    static int s_bindTextures = 1;                                            /* 0x00498d90 */
    s32                water = 0;           /* the "Water" microprogram */
    static int s_waterProgram = NamedTable_Find(g_microProgramTable, "Water", 1); /* 0x00498d98 */
    PSXShaderDescriptor        *desc = self->desc;
    PSXRenderPrologue *pro;
    u8                *gs;
    s32                layer, id, frame;
    TextureMap        *texture;
    PSXTexMap          *image;
    TexLevel          *lv;
    OcclusionFlare    *flare;
    u8                *blit, *filter;
    DmaTag         *prevShader, *prevList;
    s32                i;

    if (!BIT_OF(desc->flags, 0, 1))
        return;

    gs = desc->gsPacket;
    Dma_SetMicroProgram(g_renderer, g_microProgramTable->entries[desc->microProgram].object);
    if (desc->microProgram == s_waterProgram)
        water = 1;

    if (desc->layerCount != 0 && s_bindTextures != 0) {
        {
            s32 lv_;

            for (lv_ = 0; lv_ < desc->layerCount; lv_++) {
                id = desc->texId[lv_];
                if (id == -2) {
                    PSXShaderDescriptor_BindRenderTargetCopy(desc, (u8 *)s_frameCopyTarget, lv_);
                } else if (id == -3) {
                    PSXShaderDescriptor_BindBackBuffer(desc, lv_);
                } else if (id == -4) {
                    PSXShaderDescriptor_BindFrontBuffer(desc, lv_);
                } else if (id != -1 &&
                           (texture = (TextureMap *)g_textureTable->entries[id].object) != NULL) {
                    __typeof__(desc->anim) an = desc->anim;

                    if (!(desc->animVariants == NULL || an->layerFrame[lv_] == NULL)) {
                        frame = self->frameOverride;
                        gs = (u8 *)self->gsPacket;
                    } else {
                        frame = ShaderDescriptor_GetFrame(desc, lv_);
                    }
                    PSXRenderPrologue *p = self->prologue; /* read before the calls */

                    image = TEXTUREMAP_GETIMAGE(texture, frame);
                    PSXTextureMapManager_AddDraw(g_textureCache, image);
                    PSXTextureMapManager_FlushLists(g_textureCache);
                    PSXShaderDescriptor_BindTexture(desc, image, gs, lv_);

                    if (p != NULL && (flare = p->flare) != NULL) {
                        s32 w, h;

                        /* copy the texture's RGB into the render target (FBMSK keeps
                           alpha); 0x7d2 is a placeholder source: the pass's TEX0_1
                           (+0x80) is replaced by the texture's own TEX0 right after,
                           and the material then samples the render target instead */
                        blit = (u8 *)flare->packets[6];
                        static s32 s_copyFilterFlag = 0;                          /* 0x00498da0 */
                        lv = PSXTexMap_GetLevel(image);
                        w = lv->width;
                        h = lv->height;
                        PSXSurfaceShader_BuildCopyPass((u32 *)(blit + 0x10), 0, RENDER_TARGET_TBP,
                                           w, h, 0xff000000,
                                           0x7d2, w, h, 0, 0,
                                           w, h, s_copyFilterFlag, 0);
                        *(u64 *)(blit + 0x80) = *(u64 *)(gs + 0x70);
                        *(u64 *)(gs + 0x70) = (((u64)(s64)lv->th << 30) | (((u64)(s64)lv->tw << 26) | (((u64)(s64)lv->tbw << 14) | RENDER_TARGET_TBP))) | 0x400000000ULL;

                        /* then only the alpha channel (FBMSK 0x00ffffff), stretched
                           from the single back-buffer texel (1, 111), bilinear */
                        blit = (u8 *)flare->packets[7];
                        PSXSurfaceShader_BuildCopyPass((u32 *)(blit + 0x10), 0, RENDER_TARGET_TBP,
                                           w, h, 0x00ffffff,
                                           (u64)(s64)PSXVideoCard_GetDrawFbp(g_videoCard) * 2048 / 64,
                                           0x400, 0x200, 1, 0x6f, 0, 0, 1, 0);
                        iFlushCache(0);
                    }
                }
            }
        }
    }

    /* depth-test against the current Z buffer */
    if (BIT_OF(desc->flags, 0, 0)) {
        if ((s64)s_targetZbp != (s64)(*(u64 *)(gs + 0xb0) & GS_PAGE_MASK)) {
            *(u64 *)(gs + 0xb0) = (s64)s_targetZbp | (*(u64 *)(gs + 0xb0) & ~GS_PAGE_MASK);
            *(u64 *)(gs + 0x140) = (s64)s_targetZbp | (*(u64 *)(gs + 0x140) & ~GS_PAGE_MASK);
        }
    } else if ((s64)s_targetZbp != (s64)(*(u64 *)(gs + 0xf0) & GS_PAGE_MASK)) {
        *(u64 *)(gs + 0xf0) = (s64)s_targetZbp | (*(u64 *)(gs + 0xf0) & ~GS_PAGE_MASK);
    }

    pro = self->prologue;
    if (pro != NULL && ((filter = pro->filterPacket) != NULL || pro->flare != NULL)) {
        if (filter != NULL) {
            if (pro->filterSource == FILTER_SOURCE_FRAMEBUFFER)
                *(u64 *)(filter + 0x80) = TEX0_FRAMEBUFFER(PSXVideoCard_GetDrawFbp(g_videoCard));
            Dma_AddRef(g_renderer, pro->filterPacket, 1);
        } else {
            flare = pro->flare;
            if (flare != NULL) {
                Dma_AddRef(g_renderer, flare->packets[0], 1);
                for (i = 0; i < 5; i++)
                    Dma_AddRef(g_renderer, flare->packets[1 + i], 1);
                Dma_AddRef(g_renderer, flare->packets[6], 1);
                Dma_AddRef(g_renderer, flare->packets[7], 1);
            }
        }
        FINISH_FILTER();
    }

    Dma_AddRef(g_renderer, gs, 1);

    /* queued geometry; shader and list packets are sent only when they change */
    prevShader = NULL;
    prevList = NULL;
    n = self->queueHead;
    {

        static int s_dedupeListPacket = 0;                                    /* 0x00498da8 */

        for (; n != NULL; n = n->next) {
            geom = n->geom;
            if (n->shaderPacket != NULL && n->shaderPacket != prevShader) {
                Dma_AddRef(g_renderer, n->shaderPacket, 1);
                prevShader = n->shaderPacket;
            }
            if (n->vertexAnimPacket != NULL)
                Dma_AddRef(g_renderer, n->vertexAnimPacket, 1);
            if (n->pixelAnimPacket != NULL)
                Dma_AddRef(g_renderer, n->pixelAnimPacket, 1);
            if (n->tex1Packet != NULL)
                Dma_AddRef(g_renderer, n->tex1Packet, 1);
            if (s_dedupeListPacket != 0 && n->listPacket != NULL && n->listPacket != prevList) {
                Dma_AddRef(g_renderer, n->listPacket, 1);
                prevList = n->listPacket;
            }
            if (n->extraPacket != NULL)
                Dma_AddRef(g_renderer, n->extraPacket, 1);

            g_renderer->statA += geom->statA;
            g_renderer->statB += geom->statB;
            if (geom->packetCount == 0) {
                Dma_AddRef(g_renderer, geom->packet, 1);
            } else {
                for (layer = 0; layer < geom->packetCount; layer++)
                    Dma_AddRef(g_renderer, geom->packets[layer], 1);
            }
            if (geom->callback != NULL)
                ((void (*)(void *))geom->callback[0])(geom->callback[1]);
        }
    }

    if ((u8)self->flags & 1)
        RENDERER_SYNC(g_renderer);

    if (water) {
        Dma_SetMicroProgram(g_renderer, MPG_3C0140);
        Dma_SetMicroProgram(g_renderer, MPG_3C0600);
    }

    {
        static int s_restoreConstants = 1;                                    /* 0x00498db0 */

        if (s_restoreConstants != 0)
            Dma_AddRef(g_renderer, g_surfaceShaderList->frameConstants, 1);
    }
}

/* 0x001ba930 (16 B, missing from the catalog) vtable slot +0x14: the base class
   leaves it pure; the PSX version forwards to Render (slot +0x10). */
void PSXSurfaceShaderInstance_RenderAlternate(PSXSurfaceShaderInstance *self)
{
    INSTANCE_VCALL(self, 0x10);
}

/* 0x001ba940 (48 B) integer log2 (TEX0.TW/TH) */
s32 Log2i(s32 n)
{
    s32 bits = 0;

    for (; 1 < n; n >>= 1)
        bits++;
    return bits;
}

/* 0x001ba970 (276 B) PSXSurfaceShaderInstance::RunEpilogue: sends the
   epilogue's filter (sampling the back buffer for FrameBuffer filters). */
void PSXSurfaceShaderInstance_RunEpilogue(PSXSurfaceShaderInstance *self)
{
    PSXRenderEpilogue *epi = self->epilogue;
    u8 *pk = epi->filterPacket;

    if (pk != NULL) {
        if (epi->filterSource == FILTER_SOURCE_FRAMEBUFFER)
            *(u64 *)(pk + 0x80) = TEX0_FRAMEBUFFER(PSXVideoCard_GetDrawFbp(g_videoCard));
        Dma_AddRef(g_renderer, epi->filterPacket, 1);
    }
    FINISH_FILTER();
}

/* 0x001baa90 (208 B) PSXSurfaceShaderInstance::Init (vtable slot +0xc): keeps a
   private copy of the descriptor's GS packet so variants can patch it. */
void PSXSurfaceShaderInstance_Init(PSXSurfaceShaderInstance *self, PSXShaderDescriptor *desc)
{
    u32        bytes;

    if (self->gsPacket != NULL)
        Mem_Free(self->gsPacket, kShaderFile, 658);
    bytes = ((DmaTag *)desc->gsPacket)->qwc * 16;
    self->gsPacket = (DmaTag *)Mem_AllocAligned(0x40, bytes + 0x10, kShaderFile, 661);
    memcpy(self->gsPacket + 1, ((DmaTag *)desc->gsPacket) + 1, bytes);
    *self->gsPacket = *((DmaTag *)desc->gsPacket);
    self->gsPacket->addr = self->gsPacket + 1;
}

/* 0x001bab60 (60 B) PSXSurfaceShaderList::PSXSurfaceShaderList */
PSXSurfaceShaderList *PSXSurfaceShaderList_ctor(PSXSurfaceShaderList *self)
{
    SurfaceShaderList_ctor(self);
    self->vptr = PSXSurfaceShaderList_vtable;
    self->frameConstants = NULL;
    self->listPacket = NULL;
    return self;
}

/* 0x001baba0 (124 B) PSXSurfaceShaderList::~PSXSurfaceShaderList (slot 0) */
PSXSurfaceShaderList *PSXSurfaceShaderList_dtor(PSXSurfaceShaderList *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXSurfaceShaderList_vtable;
        if (self->frameConstants != NULL)
            Mem_Free(self->frameConstants, kShaderFile, 677);
        SurfaceShaderList_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001bac20 (8 B) PSXSurfaceShaderList::AddInstance: tail jump to the base
   (j 0x1c06f0). The readable corpus prints the target's body here. */
s32 PSXSurfaceShaderList_AddInstance(PSXSurfaceShaderList *self, PSXShaderDescriptor *desc,
                                     PSXShaderDescriptor **shared)
{
    return SurfaceShaderList_AddInstance(self, desc, shared);
}

/* 0x001bac30 (664 B) PSXSurfaceShaderList::RenderAll: one frame of surface
   shading. Per instance: prologue, queued geometry, epilogue. */
void PSXSurfaceShaderList_RenderAll(PSXSurfaceShaderList *self)
{
    static s32 s_db8 = -1;              /* 0x00498db8 \                    */
    s_c20 = 0;
    static s32 s_dc0 = 0;               /* 0x00498dc0  | function statics   */
    static s32 s_dc8 = 0;               /* 0x00498dc8  | never read here    */
    static s32 s_firstCount = self->count; /* 0x00498dd0 /                  */
    s32 count, i;
    PSXSurfaceShaderInstance *inst;

    s_c30 = 0;
    s_c38 = 0;
    s_c40 = 0;
    s_c48 = 0;
    s_c50 = 0;

    Dma_SetMicroProgram(g_renderer, MPG_3C0140);
    self->frameConstants = PSXSurfaceShader_BuildFrameConstants(self->frameConstants,
                                                                g_renderer->camera);
    Dma_AddRef(g_renderer, self->frameConstants, 1);
    s_targetZbp = PSXVideoCard_GetZbp(g_videoCard);

    count = self->count;
    for (i = 0; i < count; i++) {
        inst = self->instances[i];
        if (inst == NULL)
            continue;

        if (inst->prologue != NULL && inst->epilogue == NULL)
            PSXSurfaceShaderInstance_RunPrologue(inst);

        if (inst->queueFrame == self->frame) {
            if (!(inst->prologue == NULL || inst->epilogue == NULL))
        {
                PSXSurfaceShaderInstance_RunPrologue(inst);
                if (inst->renderMode == 0)
                    INSTANCE_VCALL(inst, 0x10);
                else
                    INSTANCE_VCALL(inst, 0x14);
                PSXSurfaceShaderInstance_RunEpilogue(inst);
            }
    else
        {
                if (inst->renderMode == 0)
                    INSTANCE_VCALL(inst, 0x10);
                else
                    INSTANCE_VCALL(inst, 0x14);
            }
        }

        if (inst->prologue == NULL && inst->epilogue != NULL)
            PSXSurfaceShaderInstance_RunEpilogue(inst);
    }

    NodePool_Reset(self->nodePool);
    self->frame++;
    s_endOfFramePacket = PSXSurfaceShader_BuildEndOfFrame(s_endOfFramePacket);
    Dma_AddRef(g_renderer, s_endOfFramePacket, 1);
}

/* 0x001baed0 (164 B) PSXSurfaceShaderList::Queue: appends geometry to an
   instance for this frame. Redirected instances queue on their target but
   draw with the first (owner) descriptor's packet. */
void PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                DmaTag *pixelAnimPacket, DmaTag *tex1Packet)
{
    PSXSurfaceShaderInstance *owner = NULL;
    RenderNode               *n;

    n = SurfaceShaderInstance_Enqueue(inst, geom, &owner);
    n->extraPacket = extraPacket;
    n->vertexAnimPacket = vertexAnimPacket;
    n->pixelAnimPacket = pixelAnimPacket;
    n->tex1Packet = tex1Packet;
    n->listPacket = g_surfaceShaderList->listPacket;
    if (!(owner == NULL))
        n->shaderPacket = owner->desc->vuPacket;
    else
        n->shaderPacket = inst->desc->vuPacket;
}

/* 0x001baf80 (1800 B) PSXSurfaceShader::BuildFrameConstants: (re)builds the
   61-qword VU1 constant upload from the active camera (allocated on first use). */
DmaTag *PSXSurfaceShader_BuildFrameConstants(DmaTag *pkt, Camera *cam)
{
    u32    *p;
    GifTag *gif;
    u32     size;
    Mat44   unit;

    if (pkt == NULL) {
        size = 0x3e0;
        pkt = (DmaTag *)Mem_AllocAligned(0x40, size, kShaderFile, 957);
        memset(pkt, 0, size);
        DmaTag_Set(pkt, (size - sizeof(DmaTag)) / 16, DMA_ID_REF, pkt + 1);
    }

    /* PRMODECONT = 0 through A+D, then start the microprogram */
    p = (u32 *)(pkt + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(2, 0x320);
    p += 4;
    gif = (GifTag *)p;
    GIFTAG_CLEAR(gif);
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 1;
    gif->NLOOP = 1;
    gif->REGS0 = GIF_REG_AD;
    p += 4;
    ((u64 *)p)[0] = 0;
    ((u64 *)p)[1] = SCE_GS_PRMODECONT;
    p += 4;
    p[0] = VIF_MSCAL(0);

    /* camera matrices -> VU1 0x004, 0x008, 0x00c, 0x010 */
    p[3] = VIF_UNPACK_V4_32(4, 0x004);
    p += 4;
    Mat44_CopyQ(p, CAM_MAT(cam, 0x2a0));         /* projection */
    p += 16;
    p[3] = VIF_UNPACK_V4_32(4, 0x008);
    p += 4;
    Mat44_CopyQ(p, CAM_MAT(cam, 0x80));
    p += 16;
    p[3] = VIF_UNPACK_V4_32(4, 0x00c);
    p += 4;
    Mat44_CopyQ(p, CAM_MAT(cam, 0x140));
    p += 16;
    p[3] = VIF_UNPACK_V4_32(4, 0x010);
    p += 4;
    Mat44_CopyQ(p, CAM_MAT(cam, 0xc0));
    p += 16;

    /* 0x02b: two rows picked from the 0x140 matrix plus 0x344 / 0x348 */
    p[3] = VIF_UNPACK_V4_32(2, 0x02b);
    p += 4;
    ((float *)p)[0] = CAM_F32(cam, 0x140);
    ((float *)p)[1] = CAM_F32(cam, 0x154);
    ((float *)p)[2] = CAM_F32(cam, 0x168);
    ((float *)p)[3] = CAM_F32(cam, 0x344);
    p += 4;
    ((float *)p)[0] = CAM_F32(cam, 0x170);
    ((float *)p)[1] = CAM_F32(cam, 0x174);
    ((float *)p)[2] = CAM_F32(cam, 0x178);
    ((float *)p)[3] = CAM_F32(cam, 0x348);
    p += 4;

    /* 0x01c: the identity */
    VU0_IDENTITY(&unit);
    p[3] = VIF_UNPACK_V4_32(4, 0x01c);
    p += 4;
    Mat44_CopyQ(p, &unit);
    p += 16;

    /* 0x02e: reciprocal projection scales */
    p[3] = VIF_UNPACK_V4_32(1, 0x02e);
    p += 4;
    ((float *)p)[0] = 1.0f / CAM_F32(cam, 0x2a0);
    ((float *)p)[1] = 1.0f / CAM_F32(cam, 0x2b4);
    ((float *)p)[2] = 1.0f;
    ((float *)p)[3] = 1.0f;
    p += 4;

    /* 0x014 / 0x018: lights, only when a light manager exists */
    if (g_lightManager != NULL) {
        p[3] = VIF_UNPACK_V4_32(4, 0x014);
        p += 4;
        LightManager_GetVuLights(g_lightManager, (Vec4 *)p, (Vec4 *)(p + 20), 0);
        p += 16;
        p[3] = VIF_UNPACK_V4_32(4, 0x018);
        p += 20;
    }

    /* 0x020: camera position */
    p[3] = VIF_UNPACK_V4_32(1, 0x020);
    p += 4;
    ((float *)p)[0] = CAM_F32(cam, 0x180);
    ((float *)p)[1] = CAM_F32(cam, 0x184);
    ((float *)p)[2] = CAM_F32(cam, 0x188);
    ((float *)p)[3] = CAM_F32(cam, 0x18c);
    p += 4;

    /* 0x021: constants */
    p[3] = VIF_UNPACK_V4_32(1, 0x021);
    p += 4;
    ((float *)p)[0] = 2.0e-5f;                  /* 0x37a7c5ac */
    ((float *)p)[1] = -16.0f;
    ((float *)p)[2] = g_renderer->vuConstZ;
    ((float *)p)[3] = g_renderer->vuConstW;
    p += 4;

    /* 0x022 / 0x02d: GIF tag templates for the microprogram (ST, RGBAQ, XYZF2) */
    p[3] = VIF_UNPACK_V4_32(1, 0x022);
    p += 4;
    gif = (GifTag *)p;                          /* a triangle fan */
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 5;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = 5;
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    p += 4;
    p[3] = VIF_UNPACK_V4_32(1, 0x02d);
    p += 4;
    gif = (GifTag *)p;                          /* a line */
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 0;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = 1;
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    p += 4;

    /* 0x023 / 0x025: NOP-register tags with a (0, 0, 0, 0x7f) payload */
    p[3] = VIF_UNPACK_V4_32(2, 0x023);
    p += 4;
    gif = (GifTag *)p;
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 1;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->FLG = GIF_PACKED;
    gif->NREG = 1;
    gif->REGS0 = GIF_REG_NOP;
    p += 4;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0x7f;
    p += 4;
    p[3] = VIF_UNPACK_V4_32(2, 0x025);
    p += 4;
    gif = (GifTag *)p;
    GIFTAG_CLEAR(gif);
    gif->NLOOP = 1;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->FLG = GIF_PACKED;
    gif->NREG = 1;
    gif->REGS0 = GIF_REG_NOP;
    p += 4;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0x7f;
    p += 4;

    /* 0x027: two zero qwords */
    p[3] = VIF_UNPACK_V4_32(2, 0x027);
    p += 4;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p += 4;
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    return pkt;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00424748 */
static const void *SurfaceMaterial_typeinfo_bases[] = {      /* 0x00424760 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *SurfaceMaterial_typeinfo[2] = { "SurfaceMaterial", SurfaceMaterial_typeinfo_bases };     /* 0x00424770 */
static const void *PSXSurfaceMaterial_typeinfo_bases[] = {   /* 0x00424780 */
    (void *)BaseObject_typeinfo, 0, (void *)SurfaceMaterial_typeinfo, 0, 0, 0,
};
static const void *PSXSurfaceMaterial_typeinfo[2] = { "PSXSurfaceMaterial", PSXSurfaceMaterial_typeinfo_bases };  /* 0x00424798 */
static const void *RenderEpilogue_typeinfo[2] = { "RenderEpilogue", 0 };      /* 0x004247c8 */
static const void *PSXRenderEpilogue_typeinfo_bases[] = {    /* 0x004247d0 */
    (void *)RenderEpilogue_typeinfo, 0, 0, 0,
};
static const void *PSXRenderEpilogue_typeinfo[2] = { "PSXRenderEpilogue", PSXRenderEpilogue_typeinfo_bases };   /* 0x004247e0 */
static const void *RenderPrologue_typeinfo[2] = { "RenderPrologue", 0 };      /* 0x00424818 */
static const void *PSXRenderPrologue_typeinfo_bases[] = {    /* 0x00424820 */
    (void *)RenderPrologue_typeinfo, 0, 0, 0,
};
static const void *PSXRenderPrologue_typeinfo[2] = { "PSXRenderPrologue", PSXRenderPrologue_typeinfo_bases };   /* 0x00424830 */
static const void *ShaderDescriptor_typeinfo_bases[] = {     /* 0x00424878 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *ShaderDescriptor_typeinfo[2] = { "ShaderDescriptor", ShaderDescriptor_typeinfo_bases };    /* 0x00424888 */
static const void *PSXShaderDescriptor_typeinfo_bases[] = {  /* 0x00424890 */
    (void *)BaseObject_typeinfo, 0, (void *)ShaderDescriptor_typeinfo, 0, 0, 0,
};
static const void *PSXShaderDescriptor_typeinfo[2] = { "PSXShaderDescriptor", PSXShaderDescriptor_typeinfo_bases }; /* 0x004248a8 */
static const void *PixelAnimationData_typeinfo[2] = { "PixelAnimationData", 0 };  /* 0x004248e8 */
static const void *PSXPixelAnimationData_typeinfo_bases[] = { /* 0x004248f0 */
    (void *)PixelAnimationData_typeinfo, 0, 0, 0,
};
static const void *PSXPixelAnimationData_typeinfo[2] = { "PSXPixelAnimationData", PSXPixelAnimationData_typeinfo_bases }; /* 0x00424900 */
static const void *VertexAnimationData_typeinfo[2] = { "VertexAnimationData", 0 }; /* 0x00424948 */
static const void *PSXVertexAnimationData_typeinfo_bases[] = { /* 0x00424950 */
    (void *)VertexAnimationData_typeinfo, 0, 0, 0,
};
static const void *PSXVertexAnimationData_typeinfo[2] = { "PSXVertexAnimationData", PSXVertexAnimationData_typeinfo_bases }; /* 0x00424960 */
s64 BaseObject_RefCount(struct BaseObject *);
void PSXPixelAnimationData_AllocPacket(struct PSXPixelAnimationData *);
void PSXPixelAnimationData_Update(struct PSXPixelAnimationData *);
PSXPixelAnimationData * PSXPixelAnimationData_dtor(struct PSXPixelAnimationData *, short);
int PSXRenderPrologue_Load(struct PSXRenderPrologue *, struct ParameterBlock *);
PSXRenderPrologue * PSXRenderPrologue_dtor(struct PSXRenderPrologue *, short);
void PSXShaderDescriptor_ClampLod(struct PSXShaderDescriptor *);
int PSXShaderDescriptor_Equals(struct PSXShaderDescriptor *, struct PSXShaderDescriptor *);
int PSXShaderDescriptor_InitFromTexture(struct PSXShaderDescriptor *, char const *);
PSXShaderDescriptor * PSXShaderDescriptor_dtor(struct PSXShaderDescriptor *, short);
void PSXVertexAnimationData_AllocPacket(struct PSXVertexAnimationData *);
void PSXVertexAnimationData_Update(struct PSXVertexAnimationData *);
PSXVertexAnimationData * PSXVertexAnimationData_dtor(struct PSXVertexAnimationData *, short);
void * PixelAnimationData_dtor(struct PSXPixelAnimationData *, short);
void *PSXSurfaceMaterial_vtable[] = {         /* 0x00454930 */
    (void *)PSXSurfaceMaterial_typeinfo, 0, (void *)PSXSurfaceMaterial_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
void *PSXRenderEpilogue_vtable[] = {          /* 0x00454950 */
    (void *)PSXRenderEpilogue_typeinfo, 0, (void *)PSXRenderEpilogue_dtor, (void *)PSXRenderEpilogue_Load,
};
void *PSXRenderPrologue_vtable[] = {          /* 0x00454960 */
    (void *)PSXRenderPrologue_typeinfo, 0, (void *)PSXRenderPrologue_dtor, (void *)PSXRenderPrologue_Load,
};
void *PSXShaderDescriptor_vtable[] = {        /* 0x00454970 */
    (void *)PSXShaderDescriptor_typeinfo, 0, (void *)PSXShaderDescriptor_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)PSXShaderDescriptor_InitFromTexture,
    (void *)PSXShaderDescriptor_Equals, (void *)PSXShaderDescriptor_ClampLod,
    (void *)PSXShaderDescriptor_GetTexId,
};
void *PSXPixelAnimationData_vtable[] = {      /* 0x004549a0 */
    (void *)PSXPixelAnimationData_typeinfo, 0, (void *)PSXPixelAnimationData_dtor,
    (void *)PSXPixelAnimationData_AllocPacket, (void *)PSXPixelAnimationData_Update,
};
void *PixelAnimationData_vtable[] = {         /* 0x004549c0 */
    (void *)PixelAnimationData_typeinfo, 0, (void *)PixelAnimationData_dtor,
    (void *)PixelAnimationData_AllocPacket, (void *)PixelAnimationData_Update,
};
void *PSXVertexAnimationData_vtable[] = {     /* 0x004549e0 */
    (void *)PSXVertexAnimationData_typeinfo, 0, (void *)PSXVertexAnimationData_dtor,
    (void *)PSXVertexAnimationData_AllocPacket, (void *)PSXVertexAnimationData_Update,
};
