/* PSXPixelAnimationData.cpp - curated reconstruction of readable module
 * "PSXPixelAnimationData" (src/readable/PSXPixelAnimationData.c.gen,
 * 37 functions, plus the uncatalogued 0x001b39d0 and 0x001b4980).
 *
 * Part 2 adds the two GS state builders 0x1b51d0 (one map) and 0x1b5c10
 * (two maps), which turn the .psm keys into GS registers.
 *
 * Ownership, from RTTI (every vtable in the image scanned for these
 * functions) and the assert filenames:
 *   RenderableObject.cpp    0x1b3930-0x1b42ff
 *     RenderableObject  vtable 0x454840 at +0x168: slot 33 ComputeBounds,
 *     slot 43 UpdateVisibility, slot 45 IsVisible; shared by
 *     PSXRenderableObject, WaterObject, MarkerLights, RunwayLights, HeadingArrow
 *   PSXSurfaceMaterial.cpp  0x1b4300-        (asserts at lines 89-1966)
 *     PSXVertexAnimationData  vtable 0x4549e0 : VertexAnimationData 0x454ac0
 *     PSXPixelAnimationData   vtable 0x4549a0 : PixelAnimationData  0x4549c0
 *     PSXShaderDescriptor     vtable 0x454970 : ShaderDescriptor    0x454a90
 *     PSXRenderPrologue       vtable 0x454960 : RenderPrologue      0x454a80
 *
 * Verified against the disassembly where Ghidra lost information:
 *   - 0x1b4280 returns a Vec4 through a hidden pointer
 *     (a0 out, a1 self, f12-f14 new values)
 *   - the IsVisible vcall receives self, with the vtable at +0x168
 *   - every TextureCoordinateIndex_<n> is stored to +0x18 (original bug)
 *   - ClampLod checks texId[0] but loads texId[layer] (original bug)
 *   - the 18 arguments of the prologue's BuildTargetPacket call
 *   - memcmp is called with qwc * 16 in Equals
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/psx_render.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_debugXray;                                    /* 0x00498bb0 */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498be0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498bf0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498c00 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498c10 (not used) */
/* the microprogram remap of the wireframe view: the original's class (constructor and destructor compiled from
   WireframeRemap_ctor / _dtor, config/symbol_aliases.csv); the static initializer 0x0044e250 builds it after
   the vector block and registers the destructor */
struct WireframeRemap {
    u16 map[128];
    WireframeRemap();
    ~WireframeRemap();
};
WireframeRemap g_wireframeRemap;                    /* 0x00498c90 */

#define W64(b, off) (*(u64 *)((u8 *)(b) + (off)))

typedef struct ParameterBlock ParameterBlock;

/* ------------------------------------------------------- RenderableObject */

typedef struct LodLevel {           /* 12 B */
    s32                 partCount;  /* +0x0 */
    float               threshold;  /* +0x4 */
    PSXSurfaceGeometry *parts;      /* +0x8 inline array of 0x2c-byte geometries */
} LodLevel;

typedef struct LodSet {
    u8        pad0[0x10];
    s32       levelCount;           /* +0x10 */
    float     scale;                /* +0x14 */
    LodLevel *levels;               /* +0x18 */
} LodSet;

typedef struct RenderableObject {
    u8      pad0[3];
    u8      flags3;                 /* +0x003 bit2: hidden */
    u8      pad4[0xac];
    Vec4    position;               /* +0x0b0 */
    Mat44   xform;                  /* +0x0c0 */
    Vec4    center;                 /* +0x100 local bounds */
    Vec4    halfExtent;             /* +0x110 */
    Vec4    boundsCenter;           /* +0x120 combined bounds */
    Vec4    boundsHalf;             /* +0x130 */
    u8      pad140[0x10];
    u8      flags150;               /* +0x150 bit2 has local bounds, bit4 sphere bounds,
                                       bit6 bounds valid */
    u8      flags151;               /* +0x151 bit0 visible this frame */
    u8      pad152[2];
    float   radius;                 /* +0x154 local radius */
    float   boundsRadius;           /* +0x158 combined radius */
    u8      pad15c[4];
    s32     partCount;              /* +0x160 */
    u8      pad164[4];
    void  **vptr;                   /* +0x168 0x454840 */
    u8      pad16c[4];
    u8      lod;                    /* +0x170 */
    u8      lodStamp;               /* +0x171 */
    u8      pad172[2];
    LodSet *lodSet;                 /* +0x174 */
    float (*lodTables)[32][2];      /* +0x178 one LOD table per part */
    void  **boundParts;             /* +0x17c */
    float   distance;               /* +0x180 to the camera */
    s32     materialCount;          /* +0x184 */
    s32    *materialIds;            /* +0x188 g_materialTable ids, one per part */
    s32     field_18c;              /* +0x18c */
    Vec4    vec190;                 /* +0x190 */
} RenderableObject;

/* ---------------------------------------------------------------- externs */

float g_lodLevelScale = 1.0f;                       /* 0x00408350 */
float g_lodSizeScale = 1.0f;                        /* 0x00408358 */
extern NamedTable *g_vuConstantTable;           /* DAT_00408340: name -> VU1 address */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368 */
extern s32        g_lodBiasEnabled;             /* 0x004973d0 */
extern s32        g_lodBiasK;                   /* DAT_00404df0: TEX1.K when enabled */

extern float sqrtf(float x);
extern double ldexp(double x, int e);                                           /* FUN_003688f0 */
extern "C" int   memcmp(const void *a, const void *b, u32 n);                       /* FUN_0036c8d0 */
extern void  SplitPath(const char *path, char *drive, char *dir, char *fname,
                       char *ext);                                              /* 0x0033fd40 */

extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                     /* FUN_00142150 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                                     float *out);                              /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                       /* FUN_00142250 */
extern int   ParameterBlock_GetFloats(ParameterBlock *pb, const char *key, void *out,
                                      s32 count);                              /* FUN_00142330 */

#define TEXTURETABLE_LOAD(t, path) \
    ((s16)VIRTUAL_CALL((t), vtbl, 0x24, s32 (*)(NamedTable *, const char *, int))((t), (path), 0))
#define TEXTURETABLE_SETFILTER(t, id, mode) \
    (VIRTUAL_CALL((t), vtbl, 0x1c, void (*)(NamedTable *, s32, s32))((t), (id), (mode)))

extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *image);                          /* 0x00159e80 */
extern TexLevel *PSXTexMap_GetLevelAt(PSXTexMap *image, s32 level);             /* 0x00159eb0 */

typedef struct SoultreeNode SoultreeNode;       /* soultree.h: the SoultreeObject base */
extern void  SoultreeObject_UpdateWorld(SoultreeNode *self);                    /* 0x00164a30 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166510 */
extern void  SoultreeObject_GrowSphere(SoultreeNode *self, Vec4 *center, float *radius,
                                       s32 recurse);                           /* 0x00167600 */
extern void  SoultreeObject_GrowBox(SoultreeNode *self, s32 *any, Vec4 *lo, Vec4 *hi,
                                    const Vec4 *frame, s32 recurse);           /* 0x00167730 */

/* base classes, curated in SurfaceMaterial.cpp */
extern void  SurfaceMaterial_AddAnimVariant(PSXSurfaceMaterial *self, u32 key);  /* 0x001bfcf0 */
extern void  SurfaceMaterial_SetVariantCallback(PSXSurfaceMaterial *self, ShaderAnimCallback fn,
                                                void *arg, u32 key);           /* 0x001bfe00 */
extern PSXVertexAnimationData *VertexAnimationData_ctor(PSXVertexAnimationData *self, ParameterBlock *pb,
                                                       PSXShaderDescriptor *desc);  /* 0x001bde00 */
extern PSXVertexAnimationData *VertexAnimationData_copy(PSXVertexAnimationData *self,
                                                       const PSXVertexAnimationData *src); /* 0x001bdf10 */
extern PSXVertexAnimationData *VertexAnimationData_dtor(PSXVertexAnimationData *self, short flag); /* 0x001bdfe0 */
extern void  UVAnimator_Basis(UVAnimator *self, float *row0, float *row1, float *row2); /* 0x001be5d0 */

extern PSXShaderDescriptor *ShaderDescriptor_ctor(PSXShaderDescriptor *self);   /* 0x001bec80 */
extern PSXShaderDescriptor *ShaderDescriptor_dtor(PSXShaderDescriptor *self, short flag); /* 0x001bece0 */
extern s32   ShaderDescriptor_GetFrame(PSXShaderDescriptor *d, s32 layer);      /* FUN_001bedc0 */
extern void  ShaderDescriptor_LoadAnim(PSXShaderDescriptor *self, ParameterBlock *pb); /* 0x001bf8b0 */
extern s16   ShaderDescriptor_ReadKey(PSXShaderDescriptor *self, ParameterBlock *pb);  /* 0x001c0240 */

extern s32   g_debugXray;                       /* 0x00498bb0: translucent, no depth test */

u8   *PSXShaderDescriptor_BuildSinglePacket(PSXShaderDescriptor *self, ParameterBlock *pb,
                                            PSXShaderParams *defaults);         /* 0x001b51d0 */
u8   *PSXShaderDescriptor_BuildDualPacket(PSXShaderDescriptor *self, ParameterBlock *pb,
                                          PSXShaderParams *defaults);           /* 0x001b5c10 */

extern PSXRenderPrologue *RenderPrologue_ctor(PSXRenderPrologue *self);         /* 0x001bf0f0 */
extern PSXRenderPrologue *RenderPrologue_dtor(PSXRenderPrologue *self, short flag); /* 0x001bf110 */
extern int   RenderPrologue_Load(PSXRenderPrologue *self, ParameterBlock *pb);  /* 0x001bf160 */
extern DmaTag *PSXSurfaceShader_CreateFrameBufferFilter(u64 tbp, s32 width, s32 height,
                                                        s32 passes);            /* 0x001bc980 */
extern DmaTag *PSXSurfaceShader_BuildTargetPacket(s32 width, s32 height, int inset,
                                                  int clearColor, int clearDepth,
                                                  u64 fbAddr, u64 zAddr, s32 psm, s32 zpsm,
                                                  u32 fbMask, s32 r, s32 g, s32 b, s32 a,
                                                  s32 clearZ, s32 fogR, s32 fogG,
                                                  s32 fogB);                    /* 0x001bbbe0 */

static const char kMaterialFile[] = "PSXSurfaceMaterial.cpp";

#define VCALL0(obj, off) (VIRTUAL_CALL((obj), vptr, (off), void (*)(void *))(obj))

/* ======================================================== RenderableObject.cpp */

/* 0x001b3930 (156 B) registers this object as an animation-variant key with
   its materials (all of them, or only materialId) */
void RenderableObject_RegisterAnimVariants(RenderableObject *self, s32 materialId)
{
    s32 i, id;

    for (i = 0; i < self->materialCount; i++) {
        id = self->materialIds[i];
        if (materialId == -1 || materialId == id)
            SurfaceMaterial_AddAnimVariant(
                (PSXSurfaceMaterial *)g_materialTable->entries[id].object, (u32)self);
    }
}

/* 0x001b39d0 (8 B, missing from the catalog) vtable slot 45: visible by
   default; subclasses override */
int RenderableObject_IsVisible(RenderableObject *self)
{
    return 1;
}

void RenderableObject_SelectLod(RenderableObject *self);

/* 0x001b39e0 (164 B) vtable slot 43: visibility test, then LOD selection */
int RenderableObject_UpdateVisibility(RenderableObject *self)
{
    s32 visible;

    if (BIT_OF(self->flags3, 0, 2)) {
        BIT_OF(self->flags151, 0, 0) = 0;
        return 1;
    }
    visible = VIRTUAL_CALL(self, vptr, 0xbc, int (*)(RenderableObject *))(self); /* slot 45 */
    if (BIT_OF(self->flags151, 0, 0) = visible)
        RenderableObject_SelectLod(self);
    GAMECFG_S32(CFG_OBJECTS_TESTED)++;
    return 1;
}

/* a's x, y and z plus b's, member by member (inlined) */
static inline void Lod_AddTo(V4 &a, const Vec4 &b)
{
    a.x = a.x + b.x;
    a.y = a.y + b.y;
    a.z = a.z + b.z;
}

/* |v| (inlined) */
static inline float Lod_Length(const V4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* PSXSurfaceGeometry vtable slot 2: ComputeLod (inlined) */
static inline void Geometry_ComputeLod(PSXSurfaceGeometry *g, s32 material, float (*table)[2], float maxSize, float scale)
{
    VIRTUAL_CALL(g, vptr, 0x10, void (*)(PSXSurfaceGeometry *, float (*)[2], s32, float, float))(
        g, table, material, maxSize, scale);
}

/* 0x001b3a90 (648 B) picks the LOD level from the projected size and lets
   each part of that level compute its texture LOD table */
void RenderableObject_SelectLod(RenderableObject *self)
{
    float       radius = (self->partCount == 1) ? self->radius : self->boundsRadius;
    V4          d;
    float       dist, edge, scale, maxSize;
    s32         level, i;
    LodLevel   *lv;
    PSXSurfaceGeometry *part;

    d = *(V4 *)((self->partCount == 1) ? &self->center : &self->boundsCenter) - *(V4 *)&CAM_F32(g_renderer->camera, 0x180);
    Lod_AddTo(d, self->position);
    dist = Lod_Length(d);
    edge = dist - radius;
    self->distance = dist;
    edge = FMAX(0.1f, edge);
    scale = CAM_F32(g_renderer->camera, 0x1e8) / edge;
    maxSize = scale * (2.0f * (g_lodSizeScale * radius));

    level = 0;
    for (i = 0; i < self->lodSet->levelCount - 1; i++) {
        if (self->lodSet->scale * ((scale * g_lodLevelScale) * self->lodSet->levels[i].threshold) < 1.0f)
            level = i + 1;
    }
    self->lod = (u8)level;

    lv = &self->lodSet->levels[self->lod];
    for (i = 0; i < lv->partCount; i++) {
        part = &lv->parts[i];
        Geometry_ComputeLod(part, self->materialIds[i], self->lodTables[i], maxSize, scale);
    }
}

/* 0x001b3d20 (240 B) swaps material oldId for newId in every part using it */
s32 RenderableObject_ReplaceMaterial(RenderableObject *self, s32 oldId, s32 newId)
{
    s32 i, result = oldId;
    u32 data;

    self->lodStamp = g_materialTable->generation - 1;
    self->field_18c = 0;
    for (i = 0; i < self->materialCount; i++) {
        if (self->materialIds[i] == oldId) {
            data = NamedTable_GetData(g_materialTable, oldId);
            NAMEDTABLE_ACQUIRE(g_materialTable, newId, data);
            NamedTable_Release(g_materialTable, self->materialIds[i]);
            self->materialIds[i] = newId;
            result = newId;
        }
    }
    return result;
}

/* 0x001b3e10 (188 B) sets the update callback of this object's animation
   variants in its materials (all, or only materialId) */
void RenderableObject_SetAnimCallback(RenderableObject *self, ShaderAnimCallback fn, void *arg,
                                      s32 materialId)
{
    s32 i, id;

    for (i = 0; i < self->materialCount; i++) {
        id = self->materialIds[i];
        if (materialId == -1 || materialId == id)
            SurfaceMaterial_SetVariantCallback(
                (PSXSurfaceMaterial *)g_materialTable->entries[id].object, fn, arg, (u32)self);
    }
}

/* a point moved to the world / to the object's space, as a temporary */
struct RenderToWorld : Vec4 {
    RenderToWorld(SoultreeNode *o, const Vec4 *p) { SoultreeObject_PointToWorld(this, o, p); }
};
struct RenderToLocal : Vec4 {
    RenderToLocal(SoultreeNode *o, const Vec4 *p) { SoultreeObject_PointToLocal(this, o, p); }
};

/* 0x001b3ed0 (932 B) vtable slot 33: combined bounds of the parts, as a
   sphere (flags150 bit4) or an axis-aligned box */
void RenderableObject_ComputeBounds(RenderableObject *self)
{
    s32 i;

    if (BIT_OF(self->flags150, 0, 4)) {
        static s32 s_sphereUnused = -1;                       /* 0x00498ba0 */

        SoultreeObject_UpdateWorld((SoultreeNode *)self);
        V4 center;
        float radius = 0.0f;
        if (BIT_OF(self->flags150, 0, 2)) {
            *(Vec4 *)&center = RenderToWorld((SoultreeNode *)self, &self->center);
            radius = self->radius;
        }
        for (i = 0; i < self->partCount; i++)
            SoultreeObject_GrowSphere((SoultreeNode *)self->boundParts[i], &center, &radius, 0);
        self->boundsCenter = RenderToLocal((SoultreeNode *)self, &center);
        self->boundsHalf.x = radius;
        self->boundsHalf.y = radius;
        self->boundsHalf.z = radius;
        if (!((self->boundsRadius = radius) <= 0.0f))
            BIT_OF(self->flags150, 0, 6) = 1;
    } else {
        static s32 s_boxUnused = -1;                          /* 0x00498ba8 */

        SoultreeObject_UpdateWorld((SoultreeNode *)self);
        Vec4 lo_, hi_;
#define lo (*(V4 *)&lo_)
#define hi (*(V4 *)&hi_)
        lo_.x = lo_.y = lo_.z = 0.0f;
        lo_.w = 1.0f;
        hi_.x = hi_.y = hi_.z = 0.0f;
        hi_.w = 1.0f;
        s32 init = 0;
        float len;
        if (BIT_OF(self->flags150, 0, 2)) {
            init = 1;
            lo = *(V4 *)&self->center - *(V4 *)&self->halfExtent;
            hi = *(V4 *)&self->center + *(V4 *)&self->halfExtent;
        }
        for (i = 0; i < self->partCount; i++)
            SoultreeObject_GrowBox((SoultreeNode *)self->boundParts[i], &init, &lo, &hi,
                                   (const Vec4 *)&self->xform, 0);
        *(V4 *)&self->boundsCenter = (lo + hi) * 0.5f;
        *(V4 *)&self->boundsHalf = (hi - lo) * 0.5f;
        len = SQRTF(self->boundsHalf.x * self->boundsHalf.x +
                    self->boundsHalf.y * self->boundsHalf.y +
                    self->boundsHalf.z * self->boundsHalf.z);
        self->boundsRadius = len;
        if (!(len <= 0.0f))
            BIT_OF(self->flags150, 0, 6) = 1;
    }
}
#undef lo
#undef hi

/* 0x001b4280 (92 B) sets vec190.xyz, returns the previous vec190 */
Vec4 RenderableObject_ExchangeVec190(RenderableObject *self, float x, float y, float z)
{
    Vec4 old;

    old.x = self->vec190.x;
    old.y = self->vec190.y;
    old.z = self->vec190.z;
    old.w = self->vec190.w;

    self->vec190.x = x;
    self->vec190.y = y;
    self->vec190.z = z;
    return old;
}

/* 0x001b42e0 (12 B) sets vec190.w, returns the previous value */
float RenderableObject_ExchangeW190(RenderableObject *self, float w)
{
    float old = self->vec190.w;

    self->vec190.w = w;
    return old;
}

extern void *RenderableObject_dtor(struct RenderableObject *self, short flag);                     /* 0x001b29e0 */

/* 0x001b42f0 (8 B) the dtor through the vtable at +8 (this - 8) */
void *RenderableObject_dtorThunk(void *self, short flag)
{
    return RenderableObject_dtor((RenderableObject *)((u8 *)self - 8), flag);
}

/* ====================================================== PSXSurfaceMaterial.cpp */

/* 0x001b4300 (296 B) PSXVertexAnimationData::PSXVertexAnimationData: the
   base reads the UV animators; the VU constants come from the block (inlined
   in the original, same loop as BuildVuConstants) */
PSXVertexAnimationData *PSXVertexAnimationData_ctor(PSXVertexAnimationData *volatile self,
                                                    ParameterBlock *pb,
                                                    PSXShaderDescriptor *desc)
{
    float v[4];
    DmaTag *p;
    u32 *w;
    s32 i;

    VertexAnimationData_ctor(self, pb, desc);
    self->vptr = PSXVertexAnimationData_vtable;
    VCALL0(self, 0xc);                                  /* slot 1: AllocPacket */
    p = self->packet;
    if (p != NULL) {
        w = (u32 *)(p + 1);
        for (i = 0; i < g_vuConstantTable->count; i++) {
            if (ParameterBlock_GetFloats(pb, g_vuConstantTable->entries[i].name, v, 4)) {
                {
                    u32 obj = (u32)g_vuConstantTable->entries[i].object;

                    w[0] = VIF_FLUSH;
                    w[1] = VIF_BASE(0);
                    w[2] = VIF_OFFSET(0);
                    w[3] = VIF_UNPACK_V4_32(1, obj);
                }
                ((float *)w)[4] = v[0];
                ((float *)w)[5] = v[1];
                ((float *)w)[6] = v[2];
                ((float *)w)[7] = v[3];
                w += 8;
            }
        }
    }
    return self;
}

/* 0x001b4430 (120 B) copy constructor */
PSXVertexAnimationData *PSXVertexAnimationData_copy(PSXVertexAnimationData *volatile self,
                                                    const PSXVertexAnimationData *src)
{
    VertexAnimationData_copy(self, src);
    self->vptr = PSXVertexAnimationData_vtable;
    VCALL0(self, 0xc);
    {
        __typeof__(self->packet) p = self->packet;

        if (p != NULL)
            memcpy(p + 1, src->packet + 1, p->qwc << 4);
    }
    return self;
}

/* 0x001b44b0 (244 B) vtable slot 1: one 2-qword block per descriptor VU
   constant; constData[k] points at block k's data qword (always 8 slots) */
void PSXVertexAnimationData_AllocPacket(PSXVertexAnimationData *self)
{
    u32 n = self->desc->vuConstCount;
    u32 size;
    u8 *base;
    s32 k;

    if (n != 0) {
        size = n * 0x20 + 0x10;
        self->packet = (DmaTag *)Mem_AllocAligned(0x40, size, kMaterialFile, 89);
        DmaTag_Set(self->packet, (size - 0x10) >> 4, DMA_ID_REF, self->packet + 1);
        base = (u8 *)(self->packet + 1);
        for (k = 0; k < 8; k++)
            self->constData[k] = base + 0x10 + k * 0x20;
    } else {
        for (k = 0; k < 8; k++)
            self->constData[k] = NULL;
        self->packet = NULL;
    }
}

/* 0x001b45b0 (124 B) PSXVertexAnimationData::~PSXVertexAnimationData (slot 0) */
PSXVertexAnimationData *PSXVertexAnimationData_dtor(PSXVertexAnimationData *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXVertexAnimationData_vtable;
        if (self->packet != NULL)
            Mem_Free(self->packet, kMaterialFile, 113);
        VertexAnimationData_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b4630 (104 B) vtable slot 2: both UV animators write their basis into
   the first three constant blocks */
void PSXVertexAnimationData_Update(PSXVertexAnimationData *self)
{
    s32 k;

    for (k = 0; k < 2; k++) {
        if (self->uvAnim[k] != NULL)
            UVAnimator_Basis(self->uvAnim[k], (float *)self->constData[0],
                             (float *)self->constData[1], (float *)self->constData[2]);
    }
}

/* 0x001b46a0 (8 B) */
DmaTag *PSXVertexAnimationData_GetPacket(PSXVertexAnimationData *self)
{
    return self->packet;
}

/* 0x001b46b0 (96 B) PSXPixelAnimationData::PSXPixelAnimationData (pb unused) */
PSXPixelAnimationData *PSXPixelAnimationData_ctor(PSXPixelAnimationData *volatile self,
                                                  ParameterBlock *pb, PSXShaderDescriptor *desc)
{
    self->vptr = PixelAnimationData_vtable;                   /* PixelAnimationData */
    self->active = 0;
    self->desc = desc;
    self->vptr = PSXPixelAnimationData_vtable;
    VCALL0(self, 0xc);                                  /* slot 1: AllocPacket */
    return self;
}

/* 0x001b4710 (76 B) PixelAnimationData::~PixelAnimationData */
void *PixelAnimationData_dtor(PSXPixelAnimationData *self, short flag)
{
    if (self != NULL) {
        self->vptr = PixelAnimationData_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b4760 (104 B) copy constructor */
PSXPixelAnimationData *PSXPixelAnimationData_copy(PSXPixelAnimationData *volatile self,
                                                  const PSXPixelAnimationData *src)
{
    self->vptr = PixelAnimationData_vtable;
    self->active = src->active;
    self->desc = src->desc;
    self->vptr = PSXPixelAnimationData_vtable;
    VCALL0(self, 0xc);
    return self;
}

/* 0x001b47d0 (284 B) vtable slot 1: copy of the descriptor's GS packet with
   the TEX0 and TEXA registers turned into NOPs */
void PSXPixelAnimationData_AllocPacket(PSXPixelAnimationData *self)
{
    PSXShaderDescriptor *desc = self->desc;

    if (desc->flags & DESC_TWO_MAPS) {
        self->packet = (DmaTag *)Mem_AllocAligned(0x40, 0x1f0, kMaterialFile, 155);
        memcpy(self->packet, desc->gsPacket, 0x1f0);
        DmaTag_Set(self->packet, 0x1e, DMA_ID_REF, self->packet + 1);
        W64(self->packet, 0x188) = SCE_GS_NOP;          /* TEX0, map 1 */
        W64(self->packet, 0x1c8) = SCE_GS_NOP;          /* TEX0, map 2 */
        W64(self->packet, 0x1a8) = SCE_GS_NOP;          /* TEXA, map 1 */
        W64(self->packet, 0x1e8) = SCE_GS_NOP;          /* TEXA, map 2 */
    } else {
        self->packet = (DmaTag *)Mem_AllocAligned(0x40, 0x120, kMaterialFile, 174);
        memcpy(self->packet, desc->gsPacket, 0x120);
        DmaTag_Set(self->packet, 0x11, DMA_ID_REF, self->packet + 1);
        W64(self->packet, 0x78) = SCE_GS_NOP;           /* TEX0_1 */
        W64(self->packet, 0x98) = SCE_GS_NOP;           /* TEXA */
    }
}

/* 0x001b48f0 (132 B) PSXPixelAnimationData::~PSXPixelAnimationData (slot 0) */
PSXPixelAnimationData *PSXPixelAnimationData_dtor(PSXPixelAnimationData *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXPixelAnimationData_vtable;
        if (self->packet != NULL)
            Mem_Free(self->packet, kMaterialFile, 193);
        if (self != NULL)
            self->vptr = PixelAnimationData_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b4980 (8 B, missing from the catalog) vtable slot 2: nothing to update */
void PSXPixelAnimationData_Update(PSXPixelAnimationData *self)
{
}

/* 0x001b4990 (8 B) */
DmaTag *PSXPixelAnimationData_GetPacket(PSXPixelAnimationData *self)
{
    return self->packet;
}

/* 0x001b49a0 (124 B) PSXShaderDescriptor::PSXShaderDescriptor */
PSXShaderDescriptor *PSXShaderDescriptor_ctor(PSXShaderDescriptor *self)
{
    ShaderDescriptor_ctor(self);
    self->vptr = PSXShaderDescriptor_vtable;
    self->microProgram = -1;
    self->layerCount = 0;
    self->shaderKey = -1;
    self->fillColor = 0xff808080;
    self->gsPacket = NULL;
    self->vuPacket = NULL;
    *(u16 *)&self->flags = 0;                  /* flags and flags2 as one halfword */
    BIT_OF(self->flags, 0, 1) = 1;
    self->vuConstCount = 0;
    self->vuConstMask = 0;
    return self;
}

#define IsTextureId(id) ((id) != -1 && (id) != -2 && (id) != -3 && (id) != -4)

/* 0x001b4a20 (256 B) PSXShaderDescriptor::~PSXShaderDescriptor (slot 0) */
PSXShaderDescriptor *PSXShaderDescriptor_dtor(PSXShaderDescriptor *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXShaderDescriptor_vtable;
        if (self->gsPacket != NULL)
            Mem_Free(self->gsPacket, kMaterialFile, 223);
        if (self->vuPacket != NULL)
            Mem_Free(self->vuPacket, kMaterialFile, 227);
        if (IsTextureId(self->texId[0]))
            TextureTable_Release(g_textureTable, self->texId[0]);
        if (IsTextureId(((__typeof__(self->texId[0]) *)self->texId)[1]))
            TextureTable_Release(g_textureTable, self->texId[1]);
        ShaderDescriptor_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

s32  PSXShaderDescriptor_CountVuConstants(PSXShaderDescriptor *self, ParameterBlock *pb);
DmaTag *PSXShaderDescriptor_BuildVuConstants(PSXShaderDescriptor *self, ParameterBlock *pb);

/* 0x001b4b20 (1364 B) PSXShaderDescriptor::Load: section "ShaderPass_<pass+1>"
   of the material file. Unset keys fall back to the material's .psm
   defaults. passCount is passed by SurfaceMaterial_Load ($t1) but never
   read. */
int PSXShaderDescriptor_Load(PSXShaderDescriptor *self, const char *texturePath,
                             ParameterBlock *pb, s32 materialId, s32 pass, s32 passCount)
{
    PSXShaderParams *defaults;
    char section[64], key[64], program[64], map[64], path[268];
    s32  enable, maps, mip, uv, fill, alpha, red, green, blue, i;
    s32 filter;                         /* (unset for mode 3, as the original) */

    defaults = (PSXShaderParams *)NamedTable_GetData(g_materialTable, materialId);
    if (defaults == NULL)
        defaults = g_defaultShaderParams;
    else
        defaults = defaults;

    snprintf(section, 0x40, "%s%d", "ShaderPass_", pass + 1);
    ParameterBlock_SelectSection(pb, section);
    ParameterBlock_GetString(pb, "microProgramName", defaults->microProgramName, program, 0x40);
    self->microProgram = (s16)NamedTable_Find(g_microProgramTable, program, 1);

    enable = 1;
    ParameterBlock_GetInt(pb, "EnableThisShader", 1, &enable);
    BIT_OF(self->flags, 0, 1) = enable;
    ParameterBlock_GetInt(pb, "totalTextureMaps", 1, &maps);
    self->layerCount = (u8)maps;

    for (i = 0; i < self->layerCount; i++) {
        snprintf(key, 0x40, "%s%d", "TextureMap_", i + 1);
        ParameterBlock_GetString(pb, key, "", map, -1);
        if (map[0] == '\0')             /* default: the material's own name */
            SplitPath(g_materialTable->entries[materialId].name, NULL, NULL, map, NULL);

        if (stricmp(map, "RenderTarget") == 0) {
            self->texId[i] = -2;
        } else if (stricmp(map, "FrameBuffer") == 0) {
            self->texId[i] = -3;
        } else if (stricmp(map, "DisplayBuffer") == 0) {
            self->texId[i] = -4;
        } else {
            snprintf(path, 0x104, "%s%s", texturePath, map);
            self->texId[i] = TEXTURETABLE_LOAD(g_textureTable, path);
            mip = defaults->MipMap;
            snprintf(key, 0x40, "%s%d", "MipMap_", i + 1);
            ParameterBlock_GetInt(pb, key, mip, &mip);
            if (i == 0)
                DESC_MIPMODE0_BF(self->flags) = mip;
            else
                DESC_MIPMODE1_BF(self->flags) = mip;
            switch (mip) {
            case 0:
                filter = 0;
                break;
            case 1:
                filter = 2;
                break;
            case 2:
                filter = 0x12;
                break;
            }
            TEXTURETABLE_SETFILTER(g_textureTable, self->texId[i], filter);
        }

        snprintf(key, 0x40, "%s%d", "TextureCoordinateIndex_", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &uv);
        self->texCoordIndex[0] = (u8)uv;    /* sic: every map writes slot 0 (verified) */
    }

    if (self->layerCount == 0) {
        fill = 0;
        ParameterBlock_GetInt(pb, "EnableFillColor", 0, &fill);
        BIT_OF(self->flags, 0, 2) = fill;
        if (BIT_OF(self->flags, 0, 2)) {
            ParameterBlock_GetInt(pb, "FillColorAlpha", 0, &alpha);
            ParameterBlock_GetInt(pb, "FillColorRed", 0, &red);
            ParameterBlock_GetInt(pb, "FillColorGreen", 0, &green);
            ParameterBlock_GetInt(pb, "FillColorBlue", 0, &blue);
            self->fillColor = (u32)red | ((u32)green << 8 | ((u32)alpha << 24 | (u32)blue << 16));
        }
    }

    BIT_OF(self->flags, 0, 0) = (self->layerCount == 2) ? 1 : 0;
    self->vuConstCount = PSXShaderDescriptor_CountVuConstants(self, pb);
    if (BIT_OF(self->flags, 0, 0))
        self->gsPacket = PSXShaderDescriptor_BuildDualPacket(self, pb, defaults);
    else
        self->gsPacket = PSXShaderDescriptor_BuildSinglePacket(self, pb, defaults);
    ShaderDescriptor_LoadAnim(self, pb);
    if (self->vuConstCount != 0)
        self->vuPacket = PSXShaderDescriptor_BuildVuConstants(self, pb);
    self->shaderKey = ShaderDescriptor_ReadKey(self, pb);
    return 1;
}

/* 0x001b5080 (324 B) vtable slot 4: one-map descriptor for a bare texture,
   with the .psm defaults of the material of the same name */
int PSXShaderDescriptor_InitFromTexture(PSXShaderDescriptor *self, const char *name)
{
    PSXShaderParams *defaults;
    s32 materialId;
    s32 filter;                         /* (unset for mode 3, as the original) */

    materialId = NamedTable_FindIndex(g_materialTable, name, 1);
    defaults = (PSXShaderParams *)NamedTable_GetData(g_materialTable, materialId);
    if (defaults == NULL)
        defaults = g_defaultShaderParams;
    else
        defaults = defaults;
    self->microProgram = (s16)NamedTable_Find(g_microProgramTable, defaults->microProgramName, 1);
    self->layerCount = 1;
    self->texId[0] = TEXTURETABLE_LOAD(g_textureTable, name);
    self->texCoordIndex[0] = 0;
    DESC_MIPMODE0_BF(self->flags) = defaults->MipMap;
    switch (DESC_MIPMODE0_BF(self->flags)) {
    case 0:
        filter = 0;
        break;
    case 1:
        filter = 2;
        break;
    case 2:
        filter = 0x12;
        break;
    }
    TEXTURETABLE_SETFILTER(g_textureTable, self->texId[0], filter);
    self->gsPacket = PSXShaderDescriptor_BuildSinglePacket(self, NULL, defaults);
    return 1;
}

/* ---- GS state builders (part 2) ---------------------------------------- */

#define W32(b, off) (*(u32 *)((u8 *)(b) + (off)))

/* key from the material block when there is one, else the .psm default */
static inline s32 ReadInt(ParameterBlock *pb, const char *key, s32 def)
{
    s32 v = def;

    if (pb != NULL)
        ParameterBlock_GetInt(pb, key, v, &v);
    return v;
}

static inline u64 GsTex0Bits(s32 tcc, s32 tfx)          /* TEX0 TCC/TFX; BindTexture adds the rest */
{
    return ((u64)(s64)tcc << 34) | ((u64)(s64)tfx << 35);
}

#define GsTex1(lcm, mmag, mmin, l, k)     ((u64)(s64)(mmag) << 5 | (u64)(s64)(lcm) | (u64)(s64)(mmin) << 6 | (u64)(s64)(l) << 19 | (u64)(s64)(k) << 32)

static inline u64 GsTexa(s32 ta0, s32 ta1, s32 aem)
{
    return (u64)(s64)ta0 | (u64)(s64)aem << 15 | (u64)(s64)ta1 << 32;
}

static inline u64 GsAlpha(s32 a, s32 b, s32 c, s32 d, s32 fix)
{
    return (u64)(s64)a | (u64)(s64)b << 2 | (u64)(s64)c << 4 | (u64)(s64)d << 6 | (u64)(s64)fix << 32;
}

static inline u64 GsClamp(s32 wms, s32 wmt, s32 minu, s32 maxu, s32 minv, s32 maxv)
{
    return (u64)(s64)wms | (u64)(s64)wmt << 2 | (u64)(s64)minu << 4 | (u64)(s64)maxu << 14 | (u64)(s64)minv << 24 | (u64)(s64)maxv << 34;
}

/* ZTE is always on */
static inline u64 GsTest(s32 ate, s32 atst, s32 aref, s32 afail, s32 date, s32 datm, s32 ztst)
{
    return (u64)(s64)ate | (u64)(s64)atst << 1 | (u64)(s64)aref << 4 | (u64)(s64)afail << 12 | (u64)(s64)date << 14 | (u64)(s64)datm << 15 | 0x10000ULL | (u64)(s64)ztst << 17;
}

static inline u64 GsPrmode(s32 iip, s32 tme, s32 fge, s32 abe, s32 aa1, s32 fst, s32 ctxt, s32 fix)
{
    return (u64)(s64)iip << 3 | (u64)(s64)tme << 4 | (u64)(s64)fge << 5 | (u64)(s64)abe << 6 | (u64)(s64)aa1 << 7 | (u64)(s64)fst << 8 | (u64)(s64)ctxt << 9 | (u64)(s64)fix << 10;
}

/* the game Z buffer, ZMSK from zWriteDisabled */
#define GsZbuf(zmsk)                                                                                  ((u64)(s64)PSXVideoCard_GetZbp(g_videoCard) | (u64)(s64)PSXVideoCard_GetZpsm(g_videoCard) << 24 |      (u64)(s64)(zmsk) << 32)

static inline void PutReg(u8 *p, u32 off, u64 value, u32 reg)
{
    W64(p, off) = value;
    W64(p, off + 8) = reg;
}

/* 0x001b51d0 (2620 B) GS state for a one-map pass (0x120 B, 14 A+D
   registers; layout used by Render, SetupTex1 and BindTexture). Every value
   is the "<key>" of the block (pb may be NULL) over the .psm default. */
u8 *PSXShaderDescriptor_BuildSinglePacket(PSXShaderDescriptor *self, ParameterBlock *pb,
                                          PSXShaderParams *d)
{
    u8 *p = (u8 *)Mem_AllocAligned(0x40, 0x120, kMaterialFile, 502);
    GifTag *g;
    s32 ccm, pabe, tcc, tfx, ta0, ta1, aem, a, b, c, dd, fix;
    s32 wms, wmt, minu, maxu, minv, maxv, fba, iip, tme, fge, abe, aa1, fst, ctxt, frg;
    s32 ate, atst, aref, afail, date, datm, ztst, lcm, mmag, mmin, l, k, zmsk;

    memset(p, 0, 0x120);
    INIT_DMA_TAG((DmaTag *)p, 0x11, DMA_ID_REF, (DmaTag *)(p + 0x10));
    W32(p, 0x10) = VIF_FLUSH;
    W32(p, 0x14) = VIF_BASE(0);
    W32(p, 0x18) = VIF_OFFSET(0);
    W32(p, 0x1c) = VIF_UNPACK_V4_32(0xf, 0x320);
    g = (GifTag *)(p + 0x20);
    GIFTAG_CLEAR(g);
    g->FLG = GIF_PACKED;
    g->EOP = 1;
    g->NREG = 14;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    g->REGS1 = GIF_REG_AD;
    g->REGS2 = GIF_REG_AD;
    g->REGS3 = GIF_REG_AD;
    g->REGS4 = GIF_REG_AD;
    g->REGS5 = GIF_REG_AD;
    g->REGS6 = GIF_REG_AD;
    g->REGS7 = GIF_REG_AD;
    g->REGS8 = GIF_REG_AD;
    g->REGS9 = GIF_REG_AD;
    g->REGS10 = GIF_REG_AD;
    g->REGS11 = GIF_REG_AD;
    g->REGS12 = GIF_REG_AD;
    g->REGS13 = GIF_REG_AD;
    W32(p, 0x110) = VIF_MSCAL(0);
    W32(p, 0x114) = 0;
    W32(p, 0x118) = 0;
    W32(p, 0x11c) = 0;

    ccm = d->colorClampingMethod;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "colorClampingMethod", ccm, &ccm);
    PutReg(p, 0x30, ccm, 0x46);                                     /* COLCLAMP */
    pabe = d->alphaBlendingControlInUnitsOfPixels;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "alphaBlendingControlInUnitsOfPixels", pabe, &pabe);
    PutReg(p, 0x40, pabe, 0x49);                                    /* PABE */
    tcc = d->textureColorComponent;
    tfx = d->textureFunction;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "textureColorComponent", tcc, &tcc);
        ParameterBlock_GetInt(pb, "textureFunction", tfx, &tfx);
    }
    PutReg(p, 0x70, GsTex0Bits(tcc, tfx), SCE_GS_TEX0_1);
    ta0 = d->sourceAlphaValueWhenAis0;
    ta1 = d->sourceAlphaValueWhenAis1;
    aem = d->methodOfExpandingTextureAlpha;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "sourceAlphaValueWhenAis0", ta0, &ta0);
        ParameterBlock_GetInt(pb, "sourceAlphaValueWhenAis1", ta1, &ta1);
        ParameterBlock_GetInt(pb, "methodOfExpandingTextureAlpha", aem, &aem);
    }
    PutReg(p, 0x90, GsTexa(ta0, ta1, aem), 0x3b);                  /* TEXA */
    PutReg(p, 0xa0, 0, SCE_GS_TEXFLUSH);

    a = d->inputColorA;
    b = d->inputColorB;
    c = d->inputAlphaC;
    dd = d->inputColorD;
    fix = d->fixedAlphaValue;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "inputColorA", a, &a);
        ParameterBlock_GetInt(pb, "inputColorB", b, &b);
        ParameterBlock_GetInt(pb, "inputAlphaC", c, &c);
        ParameterBlock_GetInt(pb, "inputAlphaD", dd, &dd);
        ParameterBlock_GetInt(pb, "inputColorD", dd, &dd);
        ParameterBlock_GetInt(pb, "fixedAlphaValue", fix, &fix);
    }
    if (g_debugXray != 0) {
        c = 2;
        fix = 0x10;
    }
    PutReg(p, 0xc0, GsAlpha(a, b, c, dd, fix), 0x42);              /* ALPHA_1 */

    wms = d->wrapModeHorizontal;
    wmt = d->wrapModeVertical;
    minu = d->minClampParameterInUDirection;
    maxu = d->maxClampParameterInUDirection;
    minv = d->minClampParameterInVDirection;
    maxv = d->maxClampParameterInVDirection;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "wrapModeHorizontal", wms, &wms);
        ParameterBlock_GetInt(pb, "wrapModeVertical", wmt, &wmt);
        ParameterBlock_GetInt(pb, "minClampParameterInUDirection", minu, &minu);
        ParameterBlock_GetInt(pb, "maxClampParameterInUDirection", maxu, &maxu);
        ParameterBlock_GetInt(pb, "minClampParameterInVDirection", minv, &minv);
        ParameterBlock_GetInt(pb, "maxClampParameterInVDirection", maxv, &maxv);
    }
    PutReg(p, 0xd0, GsClamp(wms, wmt, minu, maxu, minv, maxv), 0x08);   /* CLAMP_1 */
    fba = d->alphaCorrectionValue;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "alphaCorrectionValue", fba, &fba);
    PutReg(p, 0x100, fba, 0x4a);                                    /* FBA_1 */
    PutReg(p, 0x50, 0, 0x34);                                       /* MIPTBP1_1 */
    PutReg(p, 0x60, 0, 0x36);                                       /* MIPTBP2_1 */

    iip = d->gouraudShadingOnOff;
    tme = d->textureMappingOnOff;
    fge = d->foggingOnOff;
    abe = d->alphaBlendingOnOff;
    aa1 = d->onePassAntiAliasingOnOff;
    fst = d->textureCoordinatesSTQorUV;
    ctxt = 0;
    frg = d->fragmentValueControlFixedOrNot;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "gouraudShadingOnOff", iip, &iip);
        ParameterBlock_GetInt(pb, "textureMappingOnOff", tme, &tme);
        ParameterBlock_GetInt(pb, "foggingOnOff", fge, &fge);
        ParameterBlock_GetInt(pb, "alphaBlendingOnOff", abe, &abe);
        ParameterBlock_GetInt(pb, "onePassAntiAliasingOnOff", aa1, &aa1);
        ParameterBlock_GetInt(pb, "textureCoordinatesSTQorUV", fst, &fst);
        ParameterBlock_GetInt(pb, "environmentContext0or1", ctxt, &ctxt);
        ParameterBlock_GetInt(pb, "fragmentValueControlFixedOrNot", frg, &frg);
    }
    if (g_debugXray != 0) {
        fge = 0;
        abe = 1;
    }
    PutReg(p, 0xb0, GsPrmode(iip, tme, fge, abe, aa1, fst, ctxt, frg), 0x1b);   /* PRMODE */

    ate = d->alphaTestOnOff;
    atst = d->alphaTestMethod;
    aref = d->alphaReferenceValue;
    afail = d->processingMethodWhenFailedInAlphaTest;
    date = d->destinationAlphaTestOnOff;
    datm = d->destinationAlphaTestMode;
    ztst = d->depthTestMethod;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "alphaTestOnOff", ate, &ate);
        ParameterBlock_GetInt(pb, "alphaTestMethod", atst, &atst);
        ParameterBlock_GetInt(pb, "alphaReferenceValue", aref, &aref);
        ParameterBlock_GetInt(pb, "processingMethodWhenFailedInAlphaTest", afail, &afail);
        ParameterBlock_GetInt(pb, "destinationAlphaTestOnOff", date, &date);
        ParameterBlock_GetInt(pb, "destinationAlphaTestMode", datm, &datm);
        ParameterBlock_GetInt(pb, "depthTestMethod", ztst, &ztst);
    }
    if (g_debugXray != 0)
        ztst = 1;                   /* ALWAYS */
    PutReg(p, 0xe0, GsTest(ate, atst, aref, afail, date, datm, ztst), 0x47);   /* TEST_1 */

    /* LCM 1 (fixed K): SetupTex1 recomputes K per frame, BindTexture leaves TEX1 */
    lcm = d->lodCalculationMethod;
    mmag = d->magFilter;
    mmin = d->minFilter;
    l = d->L;
    k = d->K;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "lodCalculationMethod", lcm, &lcm);
        ParameterBlock_GetInt(pb, "magFilter", mmag, &mmag);
        ParameterBlock_GetInt(pb, "minFilter", mmin, &mmin);
        ParameterBlock_GetInt(pb, "L", l, &l);
        ParameterBlock_GetInt(pb, "K", k, &k);
    }
    BIT_OF(self->flags, 0, 7) = lcm;
    PutReg(p, 0x80, GsTex1(lcm, mmag, mmin, l, k), SCE_GS_TEX1_1);

    zmsk = d->zWriteDisabled;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "zWriteDisabled", zmsk, &zmsk);
    PutReg(p, 0xf0, GsZbuf(zmsk), SCE_GS_ZBUF_1);
    return p;
}

/* 0x001b5c10 (4964 B) GS state for a two-map pass (0x1f0 B). Context 1 and
   context 2 registers (keys "<key>_1"/"<key>_2"), then a second upload of two
   3-register GIF tags (TEX0, PRMODE, TEXA per map) that the microprogram
   kicks between the passes; eopKick1/2 set their EOP bits. */
u8 *PSXShaderDescriptor_BuildDualPacket(PSXShaderDescriptor *self, ParameterBlock *pb,
                                        PSXShaderParams *d)
{
    u8 *p = (u8 *)Mem_AllocAligned(0x40, 0x1f0, kMaterialFile, 843);
    GifTag *g;
    s32 eop1, eop2, ccm, pabe, tcc, tfx, lcm, mmag, mmin, l, k, ta0, ta1, aem;
    s32 a, b, c, dd, fix, wms, wmt, minu, maxu, minv, maxv, fba;
    s32 iip, tme, fge, abe, aa1, fst, frg, ate, atst, aref, afail, date, datm, ztst, zmsk;

    memset(p, 0, 0x1f0);
    INIT_DMA_TAG((DmaTag *)p, 0x1e, DMA_ID_REF, (DmaTag *)(p + 0x10));
    eop1 = 1;
    eop2 = 1;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "eopKick1", eop1, &eop1);
        ParameterBlock_GetInt(pb, "eopKick2", eop2, &eop2);
    }

    W32(p, 0x10) = VIF_FLUSH;
    W32(p, 0x14) = VIF_BASE(0);
    W32(p, 0x18) = VIF_OFFSET(0);
    W32(p, 0x1c) = VIF_UNPACK_V4_32(0x14, 0x320);
    g = (GifTag *)(p + 0x20);
    GIFTAG_CLEAR(g);
    g->FLG = GIF_PACKED;
    g->EOP = 0;
    g->NREG = 10;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    g->REGS1 = GIF_REG_AD;
    g->REGS2 = GIF_REG_AD;
    g->REGS3 = GIF_REG_AD;
    g->REGS4 = GIF_REG_AD;
    g->REGS5 = GIF_REG_AD;
    g->REGS6 = GIF_REG_AD;
    g->REGS7 = GIF_REG_AD;
    g->REGS8 = GIF_REG_AD;
    g->REGS9 = GIF_REG_AD;
    g = (GifTag *)(p + 0xd0);
    GIFTAG_CLEAR(g);
    g->FLG = GIF_PACKED;
    g->EOP = 1;
    g->NREG = 8;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    g->REGS1 = GIF_REG_AD;
    g->REGS2 = GIF_REG_AD;
    g->REGS3 = GIF_REG_AD;
    g->REGS4 = GIF_REG_AD;
    g->REGS5 = GIF_REG_AD;
    g->REGS6 = GIF_REG_AD;
    g->REGS7 = GIF_REG_AD;
    W32(p, 0x160) = VIF_MSCAL(0);
    W32(p, 0x164) = 0;
    W32(p, 0x168) = 0;
    W32(p, 0x16c) = VIF_UNPACK_V4_32(8, 0x032);
    g = (GifTag *)(p + 0x170);
    GIFTAG_CLEAR(g);
    g->FLG = GIF_PACKED;
    g->EOP = eop1;
    g->NREG = 3;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    g->REGS1 = GIF_REG_AD;
    g->REGS2 = GIF_REG_AD;
    g = (GifTag *)(p + 0x1b0);
    GIFTAG_CLEAR(g);
    g->FLG = GIF_PACKED;
    g->EOP = eop2;
    g->NREG = 3;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    g->REGS1 = GIF_REG_AD;
    g->REGS2 = GIF_REG_AD;

    ccm = d->colorClampingMethod;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "colorClampingMethod", ccm, &ccm);
    PutReg(p, 0x30, ccm, 0x46);                                     /* COLCLAMP */
    pabe = d->alphaBlendingControlInUnitsOfPixels;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "alphaBlendingControlInUnitsOfPixels", pabe, &pabe);
    PutReg(p, 0x40, pabe, 0x49);                                    /* PABE */
    PutReg(p, 0x50, 0, 0x34);                                       /* MIPTBP1_1 */
    PutReg(p, 0xe0, 0, 0x35);                                       /* MIPTBP1_2 */
    PutReg(p, 0x60, 0, 0x36);                                       /* MIPTBP2_1 */
    PutReg(p, 0xf0, 0, 0x37);                                       /* MIPTBP2_2 */

    tcc = d->textureColorComponent;
    tfx = d->textureFunction;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "textureColorComponent_1", tcc, &tcc);
        ParameterBlock_GetInt(pb, "textureFunction_1", tfx, &tfx);
    }
    PutReg(p, 0x180, GsTex0Bits(tcc, tfx), SCE_GS_TEX0_1);
    tcc = d->textureColorComponent;
    tfx = d->textureFunction;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "textureColorComponent_2", tcc, &tcc);
        ParameterBlock_GetInt(pb, "textureFunction_2", tfx, &tfx);
    }
    PutReg(p, 0x1c0, GsTex0Bits(tcc, tfx), 0x07);                  /* TEX0_2 */

    lcm = d->lodCalculationMethod;
    mmag = d->magFilter;
    mmin = d->minFilter;
    l = d->L;
    k = d->K;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "lodCalculationMethod_1", lcm, &lcm);
        ParameterBlock_GetInt(pb, "magFilter_1", mmag, &mmag);
        ParameterBlock_GetInt(pb, "minFilter_1", mmin, &mmin);
        ParameterBlock_GetInt(pb, "L_1", l, &l);
        ParameterBlock_GetInt(pb, "K_1", k, &k);
    }
    BIT_OF(self->flags, 0, 7) = lcm;
    PutReg(p, 0x70, GsTex1(lcm, mmag, mmin, l, k), SCE_GS_TEX1_1);
    lcm = d->lodCalculationMethod;
    mmag = d->magFilter;
    mmin = d->minFilter;
    l = d->L;
    k = d->K;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "lodCalculationMethod_2", lcm, &lcm);
        ParameterBlock_GetInt(pb, "magFilter_2", mmag, &mmag);
        ParameterBlock_GetInt(pb, "minFilter_2", mmin, &mmin);
        ParameterBlock_GetInt(pb, "L_2", l, &l);
        ParameterBlock_GetInt(pb, "K_2", k, &k);
    }
    BIT_OF(self->flags2, 0, 0) = lcm;
    PutReg(p, 0x100, GsTex1(lcm, mmag, mmin, l, k), SCE_GS_TEX1_2);

    ta0 = d->sourceAlphaValueWhenAis0;
    ta1 = d->sourceAlphaValueWhenAis1;
    aem = d->methodOfExpandingTextureAlpha;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "sourceAlphaValueWhenAis0_1", ta0, &ta0);
        ParameterBlock_GetInt(pb, "sourceAlphaValueWhenAis1_1", ta1, &ta1);
        ParameterBlock_GetInt(pb, "methodOfExpandingTextureAlpha_1", aem, &aem);
    }
    PutReg(p, 0x1a0, GsTexa(ta0, ta1, aem), 0x3b);                 /* TEXA, map 1 */
    ta0 = d->sourceAlphaValueWhenAis0;
    ta1 = d->sourceAlphaValueWhenAis1;
    aem = d->methodOfExpandingTextureAlpha;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "sourceAlphaValueWhenAis0_2", ta0, &ta0);
        ParameterBlock_GetInt(pb, "sourceAlphaValueWhenAis1_2", ta1, &ta1);
        ParameterBlock_GetInt(pb, "methodOfExpandingTextureAlpha_2", aem, &aem);
    }
    PutReg(p, 0x1e0, GsTexa(ta0, ta1, aem), 0x3b);                 /* TEXA, map 2 */

    a = d->inputColorA;
    b = d->inputColorB;
    c = d->inputAlphaC;
    dd = d->inputColorD;
    fix = d->fixedAlphaValue;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "inputColorA_1", a, &a);
        ParameterBlock_GetInt(pb, "inputColorB_1", b, &b);
        ParameterBlock_GetInt(pb, "inputAlphaC_1", c, &c);
        ParameterBlock_GetInt(pb, "inputAlphaD_1", dd, &dd);
        ParameterBlock_GetInt(pb, "inputColorD_1", dd, &dd);
        ParameterBlock_GetInt(pb, "fixedAlphaValue_1", fix, &fix);
    }
    if (g_debugXray != 0) {
        c = 2;
        fix = 0x10;
    }
    PutReg(p, 0x80, GsAlpha(a, b, c, dd, fix), 0x42);              /* ALPHA_1 */
    a = d->inputColorA;
    b = d->inputColorB;
    c = d->inputAlphaC;
    dd = d->inputColorD;
    fix = d->fixedAlphaValue;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "inputColorA_2", a, &a);
        ParameterBlock_GetInt(pb, "inputColorB_2", b, &b);
        ParameterBlock_GetInt(pb, "inputAlphaC_2", c, &c);
        ParameterBlock_GetInt(pb, "inputAlphaD_2", dd, &dd);
        ParameterBlock_GetInt(pb, "inputColorD_2", dd, &dd);
        ParameterBlock_GetInt(pb, "fixedAlphaValue_2", fix, &fix);
    }
    if (g_debugXray != 0) {
        c = 2;
        fix = 0x10;
    }
    PutReg(p, 0x110, GsAlpha(a, b, c, dd, fix), 0x43);             /* ALPHA_2 */

    wms = d->wrapModeHorizontal;
    wmt = d->wrapModeVertical;
    minu = d->minClampParameterInUDirection;
    maxu = d->maxClampParameterInUDirection;
    minv = d->minClampParameterInVDirection;
    maxv = d->maxClampParameterInVDirection;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "wrapModeHorizontal_1", wms, &wms);
        ParameterBlock_GetInt(pb, "wrapModeVertical_1", wmt, &wmt);
        ParameterBlock_GetInt(pb, "minClampParameterInUDirection_1", minu, &minu);
        ParameterBlock_GetInt(pb, "maxClampParameterInUDirection_1", maxu, &maxu);
        ParameterBlock_GetInt(pb, "minClampParameterInVDirection_1", minv, &minv);
        ParameterBlock_GetInt(pb, "maxClampParameterInVDirection_1", maxv, &maxv);
    }
    PutReg(p, 0x90, GsClamp(wms, wmt, minu, maxu, minv, maxv), 0x08);   /* CLAMP_1 */
    wms = d->wrapModeHorizontal;
    wmt = d->wrapModeVertical;
    minu = d->minClampParameterInUDirection;
    maxu = d->maxClampParameterInUDirection;
    minv = d->minClampParameterInVDirection;
    maxv = d->maxClampParameterInVDirection;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "wrapModeHorizontal_2", wms, &wms);
        ParameterBlock_GetInt(pb, "wrapModeVertical_2", wmt, &wmt);
        ParameterBlock_GetInt(pb, "minClampParameterInUDirection_2", minu, &minu);
        ParameterBlock_GetInt(pb, "maxClampParameterInUDirection_2", maxu, &maxu);
        ParameterBlock_GetInt(pb, "minClampParameterInVDirection_2", minv, &minv);
        ParameterBlock_GetInt(pb, "maxClampParameterInVDirection_2", maxv, &maxv);
    }
    PutReg(p, 0x120, GsClamp(wms, wmt, minu, maxu, minv, maxv), 0x09);  /* CLAMP_2 */

    fba = d->alphaCorrectionValue;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "alphaCorrectionValue_1", fba, &fba);
    PutReg(p, 0xc0, fba, 0x4a);                                     /* FBA_1 */
    fba = d->alphaCorrectionValue;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "alphaCorrectionValue_2", fba, &fba);
    PutReg(p, 0x150, fba, 0x4b);                                    /* FBA_2 */

    iip = d->gouraudShadingOnOff;
    tme = d->textureMappingOnOff;
    fge = d->foggingOnOff;
    abe = d->alphaBlendingOnOff;
    aa1 = d->onePassAntiAliasingOnOff;
    fst = d->textureCoordinatesSTQorUV;
    frg = d->fragmentValueControlFixedOrNot;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "gouraudShadingOnOff_1", iip, &iip);
        ParameterBlock_GetInt(pb, "textureMappingOnOff_1", tme, &tme);
        ParameterBlock_GetInt(pb, "foggingOnOff_1", fge, &fge);
        ParameterBlock_GetInt(pb, "alphaBlendingOnOff_1", abe, &abe);
        ParameterBlock_GetInt(pb, "onePassAntiAliasingOnOff_1", aa1, &aa1);
        ParameterBlock_GetInt(pb, "textureCoordinatesSTQorUV_1", fst, &fst);
        ParameterBlock_GetInt(pb, "fragmentValueControlFixedOrNot_1", frg, &frg);
    }
    if (g_debugXray != 0) {
        fge = 0;
        abe = 1;
    }
    PutReg(p, 0x190, GsPrmode(iip, tme, fge, abe, aa1, fst, 0, frg), 0x1b);  /* PRMODE, map 1 */
    iip = d->gouraudShadingOnOff;
    tme = d->textureMappingOnOff;
    fge = d->foggingOnOff;
    abe = d->alphaBlendingOnOff;
    aa1 = d->onePassAntiAliasingOnOff;
    fst = d->textureCoordinatesSTQorUV;
    frg = d->fragmentValueControlFixedOrNot;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "gouraudShadingOnOff_2", iip, &iip);
        ParameterBlock_GetInt(pb, "textureMappingOnOff_2", tme, &tme);
        ParameterBlock_GetInt(pb, "foggingOnOff_2", fge, &fge);
        ParameterBlock_GetInt(pb, "alphaBlendingOnOff_2", abe, &abe);
        ParameterBlock_GetInt(pb, "onePassAntiAliasingOnOff_2", aa1, &aa1);
        ParameterBlock_GetInt(pb, "textureCoordinatesSTQorUV_2", fst, &fst);
        ParameterBlock_GetInt(pb, "fragmentValueControlFixedOrNot_2", frg, &frg);
    }
    if (g_debugXray != 0) {
        fge = 0;
        abe = 1;
    }
    PutReg(p, 0x1d0, GsPrmode(iip, tme, fge, abe, aa1, fst, 1, frg), 0x1b);  /* PRMODE, map 2 (CTXT 1) */

    ate = d->alphaTestOnOff;
    atst = d->alphaTestMethod;
    aref = d->alphaReferenceValue;
    afail = d->processingMethodWhenFailedInAlphaTest;
    date = d->destinationAlphaTestOnOff;
    datm = d->destinationAlphaTestMode;
    ztst = d->depthTestMethod;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "alphaTestOnOff_1", ate, &ate);
        ParameterBlock_GetInt(pb, "alphaTestMethod_1", atst, &atst);
        ParameterBlock_GetInt(pb, "alphaReferenceValue_1", aref, &aref);
        ParameterBlock_GetInt(pb, "processingMethodWhenFailedInAlphaTest_1", afail, &afail);
        ParameterBlock_GetInt(pb, "destinationAlphaTestOnOff_1", date, &date);
        ParameterBlock_GetInt(pb, "destinationAlphaTestMode_1", datm, &datm);
        ParameterBlock_GetInt(pb, "depthTestMethod_1", ztst, &ztst);
    }
    if (g_debugXray != 0)
        ztst = 1;
    PutReg(p, 0xa0, GsTest(ate, atst, aref, afail, date, datm, ztst), 0x47);  /* TEST_1 */
    ate = d->alphaTestOnOff;
    atst = d->alphaTestMethod;
    aref = d->alphaReferenceValue;
    afail = d->processingMethodWhenFailedInAlphaTest;
    date = d->destinationAlphaTestOnOff;
    datm = d->destinationAlphaTestMode;
    ztst = d->depthTestMethod;
    if (pb != NULL) {
        ParameterBlock_GetInt(pb, "alphaTestOnOff_2", ate, &ate);
        ParameterBlock_GetInt(pb, "alphaTestMethod_2", atst, &atst);
        ParameterBlock_GetInt(pb, "alphaReferenceValue_2", aref, &aref);
        ParameterBlock_GetInt(pb, "processingMethodWhenFailedInAlphaTest_2", afail, &afail);
        ParameterBlock_GetInt(pb, "destinationAlphaTestOnOff_2", date, &date);
        ParameterBlock_GetInt(pb, "destinationAlphaTestMode_2", datm, &datm);
        ParameterBlock_GetInt(pb, "depthTestMethod_2", ztst, &ztst);
    }
    if (g_debugXray != 0)
        ztst = 1;
    PutReg(p, 0x130, GsTest(ate, atst, aref, afail, date, datm, ztst), 0x48); /* TEST_2 */

    zmsk = d->zWriteDisabled;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "zWriteDisabled_1", zmsk, &zmsk);
    PutReg(p, 0xb0, GsZbuf(zmsk), SCE_GS_ZBUF_1);
    zmsk = d->zWriteDisabled;
    if (pb != NULL)
        ParameterBlock_GetInt(pb, "zWriteDisabled_2", zmsk, &zmsk);
    PutReg(p, 0x140, GsZbuf(zmsk), SCE_GS_ZBUF_2);
    return p;
}

#undef W32

/* 0x001b6f80 (148 B) number of g_vuConstantTable entries the block defines */
s32 PSXShaderDescriptor_CountVuConstants(PSXShaderDescriptor *self, ParameterBlock *pb)
{
    u8  v[16];
    s32 i, n = 0;

    for (i = 0; i < g_vuConstantTable->count; i++) {
        if (ParameterBlock_GetFloats(pb, g_vuConstantTable->entries[i].name, v, 4))
            n++;
    }
    return n;
}

/* 0x001b7020 (364 B) the VU constant packet; records which constants exist */
DmaTag *PSXShaderDescriptor_BuildVuConstants(PSXShaderDescriptor *self, ParameterBlock *pb)
{
    float   v[4];
    u32     size = self->vuConstCount * 0x20 + 0x10;
    DmaTag *pkt;
    s32     i;
    u32    *w;

    pkt = (DmaTag *)Mem_AllocAligned(0x40, size, kMaterialFile, 1457);
    memset(pkt, 0, size);
    INIT_REF_TAG(pkt, (size - 0x10) >> 4);
    w = (u32 *)(pkt + 1);
    for (i = 0; i < g_vuConstantTable->count; i++) {
        if (ParameterBlock_GetFloats(pb, g_vuConstantTable->entries[i].name, v, 4)) {
            {
                u32 obj = (u32)g_vuConstantTable->entries[i].object;

                w[0] = VIF_FLUSH;
                w[1] = VIF_BASE(0);
                w[2] = VIF_OFFSET(0);
                w[3] = VIF_UNPACK_V4_32(1, obj);
            }
            ((float *)w)[4] = v[0];
            ((float *)w)[5] = v[1];
            ((float *)w)[6] = v[2];
            ((float *)w)[7] = v[3];
            self->vuConstMask |= 1 << i;
            w += 8;
        }
    }
    return pkt;
}

/* 0x001b7190 (428 B) vtable slot 6: raise every texture's default LOD to at
   least 10 and cap the limit at 10. The id check reads texId[0] while the
   lookup uses texId[layer] (verified; original bug). */
void PSXShaderDescriptor_ClampLod(PSXShaderDescriptor *self)
{
    static float s_minLod = 10.0f;                      /* 0x00498bc0 */
    s32         layer;
    TextureMap *texture;
    PSXTexMap   *image;
    float       lim;

    for (layer = 0; layer < self->layerCount; layer++) {
        if (!IsTextureId(self->texId[0]))
            continue;
        texture = (TextureMap *)g_textureTable->entries[self->texId[layer]].object;
        if (texture == NULL)
            continue;
        image = TEXTUREMAP_GETIMAGE(texture, ShaderDescriptor_GetFrame(self, layer));
        lim = s_minLod;
        if (s_minLod > image->lodMin)
            image->lodMin = s_minLod;
        if (lim < image->lodMax || image->lodMax > image->lodMin)
            image->lodMax = lim;
        if (layer == 0 && DESC_MIPMODE0_BF(self->flags) == 2)
            BIT_OF(image->cacheFlags, 0, 2) = 1;
        if (layer == 1 && DESC_MIPMODE1_BF(self->flags) == 2)
            BIT_OF(image->cacheFlags, 0, 2) = 1;
    }
}

/* TEX0/TEXA/TEX1/MIPTBP slots inside the descriptor GS packet */
#define GS_TEX0_SINGLE      0x70
#define GS_TEX0_MAP1        0x180
#define GS_TEX0_MAP2        0x1c0
#define TEX0_KEEP_MASK      0x1c00000000ULL     /* TCC, TFX */
#define TEXA_PENDING        0xff000080ffULL     /* TA0 0xff, AEM, TA1 0xff */

static inline u64 *Tex0Slot(PSXShaderDescriptor *d, u8 *gs, s32 layer)
{
    if (d->layerCount == 1)
        return (u64 *)(gs + GS_TEX0_SINGLE);
    return (u64 *)(gs + (layer == 0 ? GS_TEX0_MAP1 : GS_TEX0_MAP2));
}

/* 0x001b7340 (1256 B) PSXShaderDescriptor::BindTexture: TEX0 for the image's
   current level and, for mipmapped images, MIPTBP1/2 and TEX1 MXL/K */
int PSXShaderDescriptor_BindTexture(PSXShaderDescriptor *self, PSXTexMap *image, u8 *gs,
                                    s32 layer)
{
    TexLevel *lv = PSXTexMap_GetLevel(image);
    TexLevel *rec;
    s32       psm, cbp, cpsm, cld, l, levels, k;
    u64       tex0, miptbp1, miptbp2, keep, tex1;
    s32       tbp[6], tbw[6];                           /* unfilled slots are stack garbage
                                                           in the original */
    u8        override;

    cld = cpsm = cbp = 0;
    switch (image->format) {
    case TEXFMT_8888:
    case TEXFMT_4444:  psm = 0x00; break;                               /* PSMCT32 */
    case TEXFMT_888:   psm = 0x01; break;                               /* PSMCT24 */
    case TEXFMT_1555:
    case TEXFMT_555:
    case TEXFMT_565:   psm = 0x02; break;                               /* PSMCT16 */
    case TEXFMT_8BIT:  cbp = image->cbp; psm = 0x13; cld = 1; break;   /* PSMT8 */
    case TEXFMT_4BIT:  cbp = image->cbp; psm = 0x14; cld = 1; break;   /* PSMT4 */
    }                                   /* psm is left unset for other formats */
    tex0 = (u64)image->tbp | (u64)lv->tbw << 14 | (u64)psm << 20 | (u64)lv->tw << 26 |
           (u64)lv->th << 30 | (u64)cbp << 37 | (u64)cpsm << 51 | (u64)cld << 61;
    if (self->layerCount == 1) {
        W64(gs, GS_TEX0_SINGLE) = tex0 | (W64(gs, GS_TEX0_SINGLE) & TEX0_KEEP_MASK);
        if (image->cacheFlags & 1)
            W64(gs, GS_TEX0_SINGLE + 0x20) = TEXA_PENDING;      /* TEXA sits two qwords after TEX0 */
    } else if (layer == 0) {
        W64(gs, GS_TEX0_MAP1) = tex0 | (W64(gs, GS_TEX0_MAP1) & TEX0_KEEP_MASK);
        if (image->cacheFlags & 1)
            W64(gs, GS_TEX0_MAP1 + 0x20) = TEXA_PENDING;      /* TEXA sits two qwords after TEX0 */
    } else {
        W64(gs, GS_TEX0_MAP2) = tex0 | (W64(gs, GS_TEX0_MAP2) & TEX0_KEEP_MASK);
        if (image->cacheFlags & 1)
            W64(gs, GS_TEX0_MAP2 + 0x20) = TEXA_PENDING;      /* TEXA sits two qwords after TEX0 */
    }
    if (image->flags & 0x10) {
        static s32 s_useMipTbp = 1;                     /* 0x00498bc8 */

        if (s_useMipTbp != 0) {
            override = (layer == 0) ? BIT_OF(self->flags, 0, 7) : BIT_OF(self->flags2, 0, 0);
            levels = 0;
            k = 0;
            for (l = image->level + 1; l < image->levelCount; l++) {
                rec = PSXTexMap_GetLevelAt(image, l);
                tbp[k] = rec->tbp;
                tbw[k] = rec->tbw;
                k++;
                levels++;
            }
            miptbp1 = (u64)(s64)tbp[0] | ((u64)(s64)tbw[0] << 14) | ((u64)(s64)tbp[1] << 20) |
                      ((u64)(s64)tbw[1] << 34) | ((u64)(s64)tbp[2] << 40) | ((u64)(s64)tbw[2] << 54);
            miptbp2 = (u64)(s64)tbp[3] | ((u64)(s64)tbw[3] << 14) | ((u64)(s64)tbp[4] << 20) |
                      ((u64)(s64)tbw[4] << 34) | ((u64)(s64)tbp[5] << 40) | ((u64)(s64)tbw[5] << 54);
            if (0 > levels)
                levels = 0;
            if (!override) {
                if (g_lodBiasEnabled != 0) {
                    keep = 0x1803e1ULL;
                    tex1 = (u64)levels << 2 | (u64)g_lodBiasK << 32;
                } else {
                    keep = 0xfff001803e1ULL;
                    tex1 = (u64)levels << 2;
                }
            }
            if (self->layerCount == 1) {
                if (!override)
                    W64(gs, 0x80) = tex1 | (W64(gs, 0x80) & keep);
                W64(gs, 0x50) = miptbp1;
                W64(gs, 0x60) = miptbp2;
            } else if (layer == 0) {
                if (!override)
                    W64(gs, 0x70) = tex1 | (W64(gs, 0x70) & keep);
                W64(gs, 0x50) = miptbp1;
                W64(gs, 0x60) = miptbp2;
            } else {
                if (!override)
                    W64(gs, 0x100) = tex1 | (W64(gs, 0x100) & keep);
                W64(gs, 0xe0) = miptbp1;
                W64(gs, 0xf0) = miptbp2;
            }
        } else {
            /* no mip chain: clear MXL and K */
            if (self->layerCount == 1)
                W64(gs, 0x80) &= 0xfff001803e1ULL;
            else if (layer == 0)
                W64(gs, 0x70) &= 0xfff001803e1ULL;
            else
                W64(gs, 0x100) &= 0xfff001803e1ULL;
        }
    }
    return 0;
}

/* 0x001b7830 (500 B) texId -2: sample the last prologue target. Its size
   comes from that packet's FRAME_1 (+0x30) and SCISSOR_1 (+0x100); without
   one, a 64x64 CT32 placeholder at TBP 0. */
void PSXShaderDescriptor_BindRenderTargetCopy(PSXShaderDescriptor *self, u8 *target, s32 layer)
{
    s32 tw, tbp, tbw, psm, th, w, h;
    u64 tex0;

    tw = 6;
    tbp = 0;
    tbw = 1;
    psm = 0;
    th = tw;
    if (target != NULL) {
        u64 frame = W64(target, 0x30);                          /* FRAME_1 */
        u64 scissor = W64(target, 0x100);                       /* SCISSOR_1 */

        tbp = (s32)(((frame & 0x1ff) << 11) >> 6);              /* FBP in 64-word blocks */
        tbw = (s32)((frame & 0x3f0000) >> 16);                  /* FBW */
        psm = (s32)((frame & 0x3f000000) >> 24);
        w = (s32)(((scissor & 0x7ff0000) >> 16) - (scissor & 0x7ff) + 1);
        h = (s32)(((scissor & 0x7ff000000000000ULL) >> 48) - ((scissor & 0x7ff00000000ULL) >> 32) + 1);
        if (((w + 2) & 2) == 0) {       /* an inset scissor is 2 short of a power of two */
            w += 2;
            h += 2;
        }
        tw = 0;
        th = 0;
        for (w /= 2; w != 0; w /= 2)
            tw++;
        for (h /= 2; h != 0; h /= 2)
            th++;
    }
    tex0 = (u64)tbp | (u64)tbw << 14 | (u64)psm << 20 | (u64)tw << 26 | (u64)th << 30;
    if (self->layerCount == 1)
        W64(self->gsPacket, GS_TEX0_SINGLE) = tex0 | (W64(self->gsPacket, GS_TEX0_SINGLE) & TEX0_KEEP_MASK);
    else if (layer == 0)
        W64(self->gsPacket, GS_TEX0_MAP1) = tex0 | (W64(self->gsPacket, GS_TEX0_MAP1) & TEX0_KEEP_MASK);
    else
        W64(self->gsPacket, GS_TEX0_MAP2) = tex0 | (W64(self->gsPacket, GS_TEX0_MAP2) & TEX0_KEEP_MASK);
}

/* 640x448 frame buffer as a texture: TW/TH = smallest powers of two that hold
   it (computed from 640/2 and 448/2 at run time in the original) */
static inline void BindFrameBuffer(PSXShaderDescriptor *self, s32 layer, s32 fbp)
{
    s32 w, h, th, tw, psm, tbp;
    u64 tex0;

    tbp = fbp << 5;
    psm = *(s32 *)((u8 *)g_videoCard + 0x64);
    w = 640;
    for (tw = 0, w >>= 1; w != 0; tw++)
        w >>= 1;
    h = 448;
    for (th = 0, h >>= 1; h != 0; th++)
        h >>= 1;
    if (640 % (s32)ldexp(1.0, tw) != 0)     /* TW, TH rounded up */
        tw++;
    if (448 % (s32)ldexp(1.0, th) != 0)
        th++;
    tex0 = (u64)psm << 20 | ((u64)tbp | 0x28000ULL) | (u64)tw << 26 | (u64)th << 30;
    if (self->layerCount == 1)
        W64(self->gsPacket, GS_TEX0_SINGLE) = tex0 | (W64(self->gsPacket, GS_TEX0_SINGLE) & TEX0_KEEP_MASK);
    else if (layer == 0)
        W64(self->gsPacket, GS_TEX0_MAP1) = tex0 | (W64(self->gsPacket, GS_TEX0_MAP1) & TEX0_KEEP_MASK);
    else
        W64(self->gsPacket, GS_TEX0_MAP2) = tex0 | (W64(self->gsPacket, GS_TEX0_MAP2) & TEX0_KEEP_MASK);
}

/* 0x001b7a30 (484 B) texId -3: sample the back buffer */
void PSXShaderDescriptor_BindBackBuffer(PSXShaderDescriptor *self, s32 layer)
{
    BindFrameBuffer(self, layer, PSXVideoCard_GetDrawFbp(g_videoCard));
}

/* 0x001b7c20 (484 B) texId -4: sample the front (display) buffer */
void PSXShaderDescriptor_BindFrontBuffer(PSXShaderDescriptor *self, s32 layer)
{
    BindFrameBuffer(self, layer, PSXVideoCard_GetDisplayFbp(g_videoCard));
}

/* 0x001b7e10 (424 B) vtable slot 5: whether two descriptors can share a
   shader instance (same program, maps, flags and GS state, no animated maps,
   same shaderKey, which must not be -2) */
int PSXShaderDescriptor_Equals(PSXShaderDescriptor *a, PSXShaderDescriptor *b)
{
    s32          layer;
    AnimatedMap *f;

    if (a->microProgram != b->microProgram || a->layerCount != b->layerCount ||
        a->texId[0] != b->texId[0] || a->texId[1] != b->texId[1] ||
        a->texCoordIndex[0] != b->texCoordIndex[0] ||
        a->texCoordIndex[1] != b->texCoordIndex[1] ||
        BIT_OF(a->flags, 0, 2) != BIT_OF(b->flags, 0, 2) ||
        BIT_OF(a->flags, 0, 1) != BIT_OF(b->flags, 0, 1))
        return 0;
    if (*(u16 *)a->gsPacket * 16 != *(u16 *)b->gsPacket * 16)
        return 0;
    if (memcmp(a->gsPacket + 0x10, b->gsPacket + 0x10, *(u16 *)a->gsPacket * 16) != 0)
        return 0;
    for (layer = 0; layer < 2; layer++) {
        if (a->anim != NULL && (f = a->anim->layerFrame[layer]) != NULL && f->animated != 0)
            return 0;
        if (b->anim != NULL && (f = b->anim->layerFrame[layer]) != NULL && f->animated != 0)
            return 0;
    }
    if (a->shaderKey == -2)
        return 0;
    return (a->shaderKey != b->shaderKey) ^ 1;
}

/* 0x001b7fc0 (72 B) PSXRenderPrologue::PSXRenderPrologue */
PSXRenderPrologue *PSXRenderPrologue_ctor(PSXRenderPrologue *self)
{
    RenderPrologue_ctor(self);
    self->vptr = PSXRenderPrologue_vtable;
    self->setupPacket = NULL;
    self->targetPacket = NULL;
    self->filterPacket = NULL;
    self->filterSource = 0;
    self->flare = NULL;
    return self;
}

/* 0x001b8010 (320 B) PSXRenderPrologue::~PSXRenderPrologue (slot 0) */
PSXRenderPrologue *PSXRenderPrologue_dtor(PSXRenderPrologue *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = PSXRenderPrologue_vtable;
        if (self->targetPacket != NULL)
            Mem_Free(self->targetPacket, kMaterialFile, 1952);
        if (self->filterPacket != NULL)
            Mem_Free(self->filterPacket, kMaterialFile, 1956);
        if (self->flare != NULL) {
            Mem_Free(self->flare->packets[0], kMaterialFile, 1960);
            for (i = 0; i < 5; i++)
                Mem_Free(self->flare->packets[1 + i], kMaterialFile, 1962);
            Mem_Free(self->flare->packets[6], kMaterialFile, 1964);
            Mem_Free(self->flare->packets[7], kMaterialFile, 1965);
            Mem_Free(self->flare, kMaterialFile, 1966);
        }
        self->flare = NULL;
        RenderPrologue_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b8150 (1408 B) PSXRenderPrologue::Load (vtable slot 1): where to
   render (render target or back buffer), which Z buffer, clears, fog, and
   either a target packet or an occlusion flare */
int PSXRenderPrologue_Load(PSXRenderPrologue *self, ParameterBlock *pb)
{
    char  rtLocation[128], zLocation[128], source[128];
    float flareColor[4];
    s32   width, height, psm, zpsm, clearTarget, clearZ;
    s32   red, green, blue, alpha;
    s32   fogR, fogG, fogB;
    s32   clearValueZ, border;
    u32   writeMask;
    s32   filterTexture, occlusion;
    float maxScale;
    s32   maxAlpha, sampleSize;
    s64   fbAddr;
    s64   zAddr;

    RenderPrologue_Load(self, pb);
    width = 0;
    height = 0;
    psm = 0;
    zpsm = 0x3a;
    clearTarget = 1;
    clearZ = 1;
    red = 0;
    green = 0;
    blue = 0;
    alpha = 0;
    fogR = ((s32)g_renderer->fogColor >> 16) & 0xff;
    fogG = ((s32)g_renderer->fogColor >> 8) & 0xff;
    fogB = g_renderer->fogColor & 0xff;
    clearValueZ = 0;
    border = 0;
    writeMask = 0;
    filterTexture = 0;
    occlusion = 0;
    maxScale = 3.25f;
    maxAlpha = 0x80;
    sampleSize = 0x20;
    *(Vec4 *)flareColor = V4(128.0f, 128.0f, 128.0f, 128.0f);
    fbAddr = 0;
    zAddr = 0;

    ParameterBlock_GetString(pb, "renderTargetLocation", "", rtLocation, -1);
    ParameterBlock_GetString(pb, "zBufferLocation", "", zLocation, -1);
    ParameterBlock_GetInt(pb, "renderTargetWidth", width, &width);
    ParameterBlock_GetInt(pb, "renderTargetHeight", height, &height);
    ParameterBlock_GetInt(pb, "textureFrameBufferFormat", psm, &psm);
    ParameterBlock_GetInt(pb, "textureFrameBufferWriteMask", writeMask, (s32 *)&writeMask);
    ParameterBlock_GetInt(pb, "textureZBufferFormat", zpsm, &zpsm);
    ParameterBlock_GetInt(pb, "clearTargetBeforeUse", clearTarget, &clearTarget);
    ParameterBlock_GetInt(pb, "clearZBeforeUse", clearZ, &clearZ);
    ParameterBlock_GetInt(pb, "clearColorRed", red, &red);
    ParameterBlock_GetInt(pb, "clearColorGreen", green, &green);
    ParameterBlock_GetInt(pb, "clearColorBlue", blue, &blue);
    ParameterBlock_GetInt(pb, "clearColorAlpha", alpha, &alpha);
    ParameterBlock_GetInt(pb, "clearValueZ", clearValueZ, &clearValueZ);
    ParameterBlock_GetInt(pb, "preserveBorderForClamp", border, &border);
    ParameterBlock_GetInt(pb, "fogColorRed", fogR, &fogR);
    ParameterBlock_GetInt(pb, "fogColorGreen", fogG, &fogG);
    ParameterBlock_GetInt(pb, "fogColorBlue", fogB, &fogB);
    ParameterBlock_GetInt(pb, "filterTexture", filterTexture, &filterTexture);
    ParameterBlock_GetString(pb, "filterSourceLocation", "RenderTarget", source, -1);
    ParameterBlock_GetInt(pb, "setOcclusionAlpha", occlusion, &occlusion);
    ParameterBlock_GetInt(pb, "occlusionSampleSize", sampleSize, &sampleSize);
    ParameterBlock_GetFloat(pb, "flareMaxScale", maxScale, &maxScale);
    ParameterBlock_GetInt(pb, "flareMaxAlpha", maxAlpha, &maxAlpha);
    ParameterBlock_GetVector(pb, "flareColor", flareColor, flareColor);

    if (stricmp(source, "RenderTarget") == 0) {
        fbAddr = RENDER_TARGET_TBP;
        self->filterSource = 1;
    } else if (stricmp(source, "FrameBuffer") == 0) {
        self->filterSource = 2;
    }
    self->width = width;
    self->height = height;

    if (stricmp(rtLocation, "RenderTarget") == 0)
        fbAddr = RENDER_TARGET_TBP;
    else if (stricmp(rtLocation, "FrameBuffer") == 0)
        fbAddr = PSXVideoCard_GetDrawFbp(g_videoCard) << 5;

    if (stricmp(zLocation, "RenderTarget") == 0)
        zAddr = 0;                      /* right after the frame */
    else if (stricmp(zLocation, "ZBuffer") == 0)
        zAddr = PSXVideoCard_GetZbp(g_videoCard) * 0x2000 / 256;
    else if (stricmp(zLocation, "TextureSlot") == 0)
        zAddr = 0x37f6;

    if (filterTexture != 0) {
        self->filterSource = 2;
        self->filterPacket = (u8 *)PSXSurfaceShader_CreateFrameBufferFilter(RENDER_TARGET_TBP,
                                                                            width, height, 1);
    }

    if (occlusion != 0) {
        self->flare = PSXOcclusionFlare_Create(RENDER_TARGET_TBP, width, height, width);
        self->flare->sampleSize = sampleSize;
        self->flare->maxScale = maxScale;
        self->flare->maxAlpha = (u8)maxAlpha;
        self->flare->width = width;
        *(Vec4 *)self->flare->color = *(Vec4 *)flareColor;
        self->targetPacket = NULL;
        return 1;
    } else {
        self->targetPacket = (u8 *)PSXSurfaceShader_BuildTargetPacket(
            width, height, border, clearTarget, clearZ, fbAddr, zAddr,
            psm, zpsm, writeMask, red, green, blue, alpha, clearValueZ, fogR, fogG, fogB);
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00423548 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00423560 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00423570 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00423598 */
static const void *SoultreeObject_typeinfo_bases[] = {       /* 0x004235b0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeObject_typeinfo[2] = { "SoultreeObject", SoultreeObject_typeinfo_bases };      /* 0x004235d0 */
static const void *RenderableObject_typeinfo_bases[] = {     /* 0x004235e0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, 0, 0,
};
static const void *RenderableObject_typeinfo[2] = { "RenderableObject", RenderableObject_typeinfo_bases };    /* 0x00423608 */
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
int PSXRenderableObject_GO_PrepareGeom(struct GameObject *);
int PSXRenderableObject_virtual_44(void *);
void RenderableObject_CopyTransform(struct RenderableObject *, struct RenderableObject *);
void * RenderableObject_Load(void *, char const *, int, int);
void * RenderableObject_LoadStream(struct RenderableObject *, long long, char const *, int, int);
void RenderableObject_ReadTransform(struct RenderableObject *, long long);
void SoultreeObject_Activate(struct SoultreeNode *);
void SoultreeObject_ActivateThunk(struct GameObject *);
void SoultreeObject_Clone(struct SoultreeNode *, struct SoultreeNode *);
void SoultreeObject_CopyTree(struct SoultreeNode *, struct SoultreeNode *, struct SoultreeNode *);
void SoultreeObject_Create(struct SoultreeNode *, struct SoultreeNode **);
void SoultreeObject_Deactivate(struct SoultreeNode *);
void SoultreeObject_DeactivateThunk(struct GameObject *);
void SoultreeObject_Load(struct SoultreeNode *, long long);
void SoultreeObject_Reset(struct SoultreeNode *);
void SoultreeObject_UpdateBounds(struct SoultreeNode *);
void *RenderableObject_vtable[] = {           /* 0x00454840 */
    (void *)RenderableObject_typeinfo, 0 };
void *RenderableObject_vtable_8[] = {         /* 0x00454848 */
    (void *)RenderableObject_typeinfo, (void *)-8, (void *)RenderableObject_dtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)SoultreeObject_DeactivateThunk, (void *)GameObject_DeactivateTree,
    (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)PSXRenderableObject_GO_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)RenderableObject_dtor, (void *)SoultreeObject_Load, (void *)SoultreeObject_Create,
    (void *)SoultreeObject_UpdateBounds, (void *)RenderableObject_ComputeBounds, (void *)SoultreeObject_Reset,
    (void *)SoultreeObject_Clone, (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate,
    (void *)SoultreeObject_Deactivate, (void *)RenderableObject_Load, (void *)RenderableObject_LoadStream,
    (void *)RenderableObject_ReadTransform, (void *)RenderableObject_CopyTransform,
    (void *)RenderableObject_UpdateVisibility, (void *)PSXRenderableObject_virtual_44,
    (void *)RenderableObject_IsVisible,
};
