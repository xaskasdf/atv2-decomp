/* renderable_object.h - RenderableObject (TU RenderableObject.cpp,
 * 0x1b2610-0x1b42ff) and PSXRenderableObject (TU PSXRenderableObject.cpp,
 * 0x1b0e10-0x1b260f), the drawn soultree nodes, for the curated TUs. Only
 * the fields used so far.
 */
#ifndef CURATED_RENDERABLE_OBJECT_H
#define CURATED_RENDERABLE_OBJECT_H

#include "curated/soultree.h"           /* SoultreeObject */
#include "curated/psx_render.h"         /* DmaTag, Mem_*, Stream_Read, PSXSurfaceGeometry */

/* a level of detail: its parts (as PSXPixelAnimationData.cpp's) */
typedef struct LodLevel {           /* 12 B */
    s32                 partCount;  /* +0x0 */
    float               threshold;  /* +0x4 */
    PSXSurfaceGeometry *parts;      /* +0x8 inline array of 0x2c-byte geometries */
} LodLevel;

#ifndef CURATED_VEC3_DEFINED
#define CURATED_VEC3_DEFINED
typedef struct Vec3 { float x, y, z; } Vec3;
#endif

/* the bone lists of a skinned model, one per part (PSXRenderableObjectData) */
typedef struct BoneTable {
    s32         count;              /* +0x0 parts */
    s32        *boneCounts;         /* +0x4 */
    u8        **bones;              /* +0x8 each part's bone indices (into data) */
    u8         *data;               /* +0xc */
} BoneTable;

/* RenderableObjectData (vtable 0x454910 : BaseObject, 0x20 B), a model's
   shared data; PSXRenderableObjectData (vtable 0x454820, 0x24 B) adds the
   bone table of a skinned model */
typedef struct RenderableObjectData {
    s64         refCount;           /* +0x00 BaseObject */
    void      **vptr;               /* +0x08 */
    u8          pad0c[4];
    s32         levelCount;         /* +0x10 */
    float       scale;              /* +0x14 1 */
    LodLevel   *levels;             /* +0x18 */
    struct RenderableObject *owner; /* +0x1c the model that loaded it (shared with the rest) */
    BoneTable  *skin;               /* +0x20 PSXRenderableObjectData: NULL when rigid */
} RenderableObjectData;

/* RenderableObject flags172 */
#define RO_CLIPPED              0x01    /* partly outside the view (IsVisible) */
#define RO_FOGGED               0x02    /* reaches past the fog start */
#define RO_PARTIAL              0x04    /* partly outside (IsVisible) */
#define RO_INSIDE               0x08    /* wholly inside the view */
#define RO_SCALED               0x40    /* scale x or y is not 1 */
#define RO_INSIDE_GUARD         0x80    /* inside the guard band (when g_dat_00498b40) */
/* flags173 */
#define RO_LIT                  0x01    /* the lights go in the packets */
#define RO_NEAR                 0x02    /* farther than g_dat_00408348 */

/* RenderableObject (vtables at +0x168 and +0x10 : SoultreeObject) */
typedef struct RenderableObject {
    SoultreeObject node;            /* +0x000 */
    u8          lod;                /* +0x170 */
    u8          lodStamp;           /* +0x171 g_materialTable's generation when last checked */
    u8          flags172;           /* +0x172 RO_* (with flags173, the packets' flags word) */
    u8          flags173;           /* +0x173 */
    RenderableObjectData *data;     /* +0x174 */
    float     (*lodTables)[32][2];  /* +0x178 one LOD table per part */
    SoultreeObject **boneNodes;     /* +0x17c */
    float       distance;           /* +0x180 to the camera */
    s32         materialCount;      /* +0x184 */
    s32        *materialIds;        /* +0x188 g_materialTable ids, one per part */
    void       *shaderInstance;     /* +0x18c when every part shares one material */
    Vec4        color;              /* +0x190 the packets' (1, 1, 1, 1) word */
    Vec3        offset;             /* +0x1a0 a translation the packets apply */
    s32         useOffset;          /* +0x1ac */
    Vec4        scale;              /* +0x1b0 */
} RenderableObject;

/* PSXRenderableObject (vtables 0x454750 at +0x168, 0x454758 at +0x10 :
   RenderableObject, 0x1d0 B) */
typedef struct PSXRenderableObject {
    RenderableObject base;          /* +0x000 */
    void       *packets;            /* +0x1c0 DmaTag * (rigid) or DmaTag ** per part (skinned) */
    u8          pad1c4[0xc];
} PSXRenderableObject;

/* RenderableObject slots through the vptr at +0x168 (byte offsets) */
#define RO_SLOT_DTOR            0x7c
#define RO_SLOT_AFTER_LOAD      0x8c    /* 0x001b3ed0 (the bounds) */
#define RO_SLOT_LOAD            0xa4    /* (name, a2, extra): the GameObject part */
#define RO_SLOT_LOAD_STREAM     0xa8
#define RO_SLOT_READ_TRANSFORM  0xac    /* (stream) */
#define RO_SLOT_COPY_TRANSFORM  0xb0    /* (other) */

void  PSXRenderableObject_SetNearDistance(float d);                             /* 0x001b1f00 */

#define RO_VPTR2(o)             (*(void ***)((u8 *)(o) + 0x168))
#define RO_VPTR1(o)             (*(void ***)((u8 *)(o) + 0x10))

struct StripLibrary;

/* the strip libraries by name (TU StripLibraries.cpp, 0x1d30d0-0x1d376f):
   a DynamicArray (DynamicArray.h) of name and library, 0x108 B each */
typedef struct StripLibEntry {
    char        name[0x104];        /* +0x000 */
    struct StripLibrary *lib;       /* +0x104 */
} StripLibEntry;

typedef struct StripLibArray {
    StripLibEntry *data;            /* +0x00 */
    s32         capacity;           /* +0x04 */
    s32         maxSize;            /* +0x08 */
    s32         used;               /* +0x0c one past the highest element touched */
    s32         useDefault;         /* +0x10 new elements take def */
    StripLibEntry def;              /* +0x14 */
} StripLibArray;

typedef struct StripLibraries {
    StripLibArray array;            /* +0x000 */
    s32         count;              /* +0x11c */
} StripLibraries;

extern StripLibraries *g_stripLibraries;        /* 0x004a2568 */
void  RenderableObject_RegisterAnimVariants(RenderableObject *self, s32 materialId); /* 0x001b3930 */
void  RenderableObject_SetAnimCallback(RenderableObject *self, ShaderAnimCallback fn,
                                       void *arg, s32 materialId);       /* 0x001b3e10 */
StripLibraries *StripLibraries_ctor(StripLibraries *self);                      /* 0x001d30d0 */
StripLibraries *StripLibraries_dtor(StripLibraries *self, short flag);          /* 0x001d3110 */
void  StripLibraries_Add(StripLibraries *self, const char *name, struct StripLibrary *lib); /* 0x001d3170 */
struct StripLibrary *StripLibraries_Find(StripLibraries *self, const char *name); /* 0x001d31e0 */

/* (typed as the callers already declared them) */
SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *self, int active);        /* 0x001b10d0 */
void *PSXRenderableObject_dtor(PSXRenderableObject *self, short flag);          /* 0x001b1140 */
void *PSXRenderableObject_Load(void *self, const char *name, s32 ghost, s32 lit); /* 0x001b1430 */

RenderableObjectData *RenderableObjectData_ctor(RenderableObjectData *self);    /* 0x001b2610 */
RenderableObjectData *RenderableObjectData_dtor(RenderableObjectData *self, short flag); /* 0x001b2660 */
void  RenderableObjectData_Load(RenderableObjectData *self, s64 stream,
                                struct StripLibrary *strips);                   /* 0x001b2730 */
SoultreeNode *RenderableObject_ctor(SoultreeNode *self, int active);            /* 0x001b2900 */
void *RenderableObject_dtor(struct RenderableObject *self, short flag);                            /* 0x001b29e0 */
void *RenderableObject_Load(void *self, const char *name, s32 ghost, s32 lit);  /* 0x001b2d40 */
void *RenderableObject_LoadStream(void *self, s64 stream, const char *name, s32 ghost,
                                  s32 lit);                                     /* 0x001b3550 */

#endif /* CURATED_RENDERABLE_OBJECT_H */
