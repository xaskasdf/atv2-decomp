/* eco_system.h - curated: the vegetation (TU EcoSystem.cpp,
 * 0x127bd0-0x12b10f). An EcoSystem (one per level, g_ecoSystem) reads a
 * ".esb" file: up to 256 vegetation types (EcoType: a model, its sprite
 * texture, height and width ranges and collision shapes) and the
 * instances placed on the terrain (EcoInstance, positions quantized to
 * 16 bits of the world's size), which go into the visibility quadtree as
 * "Vegetation" searchables; near ones are drawn as models, far ones as
 * sprites.
 */
#ifndef CURATED_ECO_SYSTEM_H
#define CURATED_ECO_SYSTEM_H

#include "curated/physics_object.h"     /* SearchableObject, CollisionObject */
#include "curated/renderable_object.h"  /* PSXRenderableObject */

#define ECO_TYPES               0x100

/* a collision shape of a type (0x30 B, from the file) */
typedef struct EcoShape {
    Vec4        a;                  /* +0x00 (w 1) */
    Vec4        b;                  /* +0x10 (w 1) the capsule's other end */
    s32         kind;               /* +0x20 ECOSHAPE_* */
    float       radius;             /* +0x24 */
    float       height;             /* +0x28 */
    u8          pad2c[4];
} EcoShape;

#define ECOSHAPE_MODEL          0       /* the model's mesh */
#define ECOSHAPE_CYLINDER       1       /* a 16-sided mesh */
#define ECOSHAPE_SPHERE         2
#define ECOSHAPE_CAPSULE        3

/* a vegetation type (0x240 B) */
typedef struct EcoType {
    char        name[0x80];         /* +0x000 the model ("eco\" geometry) */
    char        sprite[0x80];       /* +0x080 the far sprite's texture */
    char        name100[0x80];      /* +0x100 (version 2 files) */
    float       height0;            /* +0x180 an instance's height at code 0 */
    float       heightLo;           /* +0x184 at code -128 */
    float       field_188;          /* +0x188 */
    float       width0;             /* +0x18c an instance's width at code 0 */
    float       field_190;          /* +0x190 */
    float       widthHi;            /* +0x194 at code 128 */
    float       field_198[8];       /* +0x198 (version 2 files) */
    float       field_1b8;          /* +0x1b8 */
    float       field_1bc;          /* +0x1bc 1 */
    float       field_1c0;          /* +0x1c0 1 */
    float       field_1c4;          /* +0x1c4 */
    float       field_1c8;          /* +0x1c8 0.5 */
    float       invHeight;          /* +0x1cc 1 / the model's height */
    float       invWidth;           /* +0x1d0 1 / its half width */
    float       baseOffset;         /* +0x1d4 its foot below its centre, in heights */
    s32         loaded;             /* +0x1d8 */
    float       field_1dc;          /* +0x1dc */
    float       field_1e0;          /* +0x1e0 */
    float       field_1e4;          /* +0x1e4 */
    float       field_1e8;          /* +0x1e8 (version 2 files) */
    s32         shapeCount;         /* +0x1ec */
    EcoShape   *shapes;             /* +0x1f0 */
    CollisionObject **colliders;    /* +0x1f4 one per shape (BuildCollision) */
    PSXRenderableObject *model;     /* +0x1f8 */
    LodLevel   *lods;               /* +0x1fc the model data's */
    struct PSXSurfaceShaderInstance *shader; /* +0x200 its first pass's (PrepareGeom) */
    PSXSurfaceGeometry *parts;      /* +0x204 its first level's */
    u8          pad208[8];
    DmaRenderItem packet;           /* +0x210 */
} EcoType;

/* an instance (0x1c B; a "Vegetation" searchable) */
typedef struct EcoInstance {
    SearchableObject search;        /* +0x00 */
    u16         depth;              /* +0x04 from the camera, 0 to 65535 */
    u16         link;               /* +0x06 the next in its depth bucket (0xffff: none);
                                       after drawing, the frame it was drawn in */
    u16         pos[3];             /* +0x08 x, y, z in 1/65536 of the world */
    u8          type;               /* +0x0e */
    u8          alpha;              /* +0x0f its sprite's: 0 (model) to 64 (sprite) */
    s8          height;             /* +0x10 its height code */
    s8          width;              /* +0x11 its width code */
    u8          flags;              /* +0x12 bit 0: set at placing; then a sprite */
    u8          pad13;
    s16         faceX;              /* +0x14 the camera's facing when it became a model */
    s16         faceZ;              /* +0x16 */
    s32         partial;            /* +0x18 the view test's partial flags */
} EcoInstance;

/* a depth bucket of the drawn instances (12 B) */
typedef struct EcoBucket {
    u32         frame;              /* +0x0 the frame it was filled in */
    EcoInstance *head;              /* +0x4 the farthest first */
    s32         count;              /* +0x8 then the running total */
} EcoBucket;

#define ECO_BUCKETS             600

/* EcoSystem (vtable 0x4520a0 : SearchableGameObject, 0x2200 B) */
typedef struct EcoSystem {
    GameObject  base;               /* +0x000 */
    SearchableObject search;        /* +0x030 */
    u8          pad34[0xc];
    Vec4        field_40;           /* +0x040 (0, 0, 0, 1) */
    s32         version;            /* +0x050 the file's (2: more fields) */
    s32         field_54;           /* +0x054 the instance count again */
    EcoInstance *instances;         /* +0x058 new[] */
    EcoInstance **spriteList;       /* +0x05c drawn as sprites */
    EcoInstance **modelList;        /* +0x060 drawn as models (one packet each) */
    EcoInstance **fadingList;       /* +0x064 sprites fading out (drawn blended) */
    struct Terrain *terrain;        /* +0x068 the ground the instances stand on */
    EcoType    *types[ECO_TYPES];   /* +0x06c */
    s32         field_46c;          /* +0x46c (version 2 files) */
    char        name470[0x80];      /* +0x470 */
    char        name4f0[0x80];      /* +0x4f0 (version 2 files) */
    s32         instanceCount;      /* +0x570 */
    s32         field_574;          /* +0x574 0x22b */
    float       spriteDistance;     /* +0x578 sprites only beyond it */
    float       fadeDistance;       /* +0x57c models only within it */
    u8          searchType;         /* +0x580 "Vegetation"'s TypeRegistry id */
    u8          pad581[3];
    s32         spriteCount;        /* +0x584 */
    s32         modelCount;         /* +0x588 */
    s32         fadingCount;        /* +0x58c */
    float       posScale;           /* +0x590 world units per position step */
    float       invPosScale;        /* +0x594 */
    s32         spriteCapacity;     /* +0x598 1500 (grown by 100) */
    s32         modelCapacity;      /* +0x59c 60 (grown by 20) */
    s32         fadingCapacity;     /* +0x5a0 60 (grown by 20) */
    float       depthScale;         /* +0x5a4 65535 / the camera's far distance */
    float       invDepthScale;      /* +0x5a8 */
    s32         typeCount;          /* +0x5ac */
    u8         *typeRemap;          /* +0x5b0 the file's type numbers to types[] */
    u32         frame;              /* +0x5b4 PrepareGeom's count */
    EcoBucket   buckets[ECO_BUCKETS]; /* +0x5b8 the drawn instances by depth */
    s32         minBucket;          /* +0x21d8 the used ones' (0x7fffffff: none) */
    s32         maxBucket;          /* +0x21dc */
    PSXSurfaceGeometry *spriteGeom; /* +0x21e0 the sprites' geometry */
    PSXSurfaceGeometry *fadingGeom; /* +0x21e4 the fading sprites' */
    struct PSXSurfaceShaderInstance *spriteShader; /* +0x21e8 */
    s32         packetCount;        /* +0x21ec 60 (grown by 20 with the models) */
    void      **packets;            /* +0x21f0 one per model drawn */
    void       *spritePacket;       /* +0x21f4 the sprites' VU1 constants (an EcoSpritePacket) */
    void       *fadePacket;         /* +0x21f8 the fading sprites' GS state (Z writes off) */
    u8          pad21fc[4];
} EcoSystem;

extern EcoSystem *g_ecoSystem;                  /* 0x00463bb0 */

EcoType *EcoType_ctor(EcoType *self);                                           /* 0x00127bd0 */
EcoType *EcoType_dtor(EcoType *self, short flag);                               /* 0x00127c70 */
float EcoType_Height(EcoType *self, s32 code);                                   /* 0x00127d20 */
float EcoType_Width(EcoType *self, s32 code);                                    /* 0x00127d60 */
int   EcoType_Load(EcoType *self, s32 format);                                  /* 0x00127da0 */
EcoInstance *EcoInstance_ctor(EcoInstance *self);                               /* 0x00127fc0 */
void  EcoInstance_Set(EcoInstance *self, s32 type, const u16 *pos, s8 height, s8 width); /* 0x00128050 */
s32   EcoInstance_ShapeCount(EcoInstance *self);                                /* 0x00128090 */
CollisionObject *EcoInstance_PlaceCollider(EcoInstance *self, s32 i);           /* 0x001280b0 */
float EcoInstance_Width(EcoInstance *self);                                     /* 0x00128310 */
EcoSystem *EcoSystem_ctor(EcoSystem *self, int active);                         /* 0x00128330 */
EcoSystem *EcoSystem_dtor(EcoSystem *self, short flag);                         /* 0x001284c0 */
void  EcoSystem_BuildCollision(EcoSystem *self, EcoType *t);                    /* 0x001286f0 */
int   EcoSystem_LoadTypes(EcoSystem *self, const char *path, s64 *file);        /* 0x00128ca0 */
EcoSystem *EcoSystem_Init(EcoSystem *self, struct Terrain *terrain, char *path, s32 field574,
                          s32 buildCollision, s32 unused, s32 snap, float spriteDistance,
                          float fadeDistance);                                  /* 0x00129640 */
int   EcoSystem_ReadInstances(EcoSystem *self, s64 file, s32 snap);             /* 0x00129b70 */
void  EcoSystem_AddSprite(EcoSystem *self, EcoInstance *in);                    /* 0x00129f90 */
void  EcoSystem_AddModel(EcoSystem *self, EcoInstance *in);                     /* 0x0012a020 */
void  EcoSystem_AddFading(EcoSystem *self, EcoInstance *in);                    /* 0x0012a130 */
int   EcoSystem_PrepareGeom(EcoSystem *self);                                   /* 0x0012a1c0 */
void  EcoSystem_DrawModels(EcoSystem *self, EcoInstance **list, s32 n);         /* 0x0012aee0 */
int   EcoSystem_Render3D(EcoSystem *self);                                      /* 0x0012af80 */
int   EcoSystem_KeyDown(EcoSystem *self, s32 a, s32 b);                         /* 0x0012b0f0 */

/* ---- the PS2 drawing (TU PSXEcoSystem.cpp, 0x2fdf60-0x2ff35f) ---- */

/* a model drawn's packet (0x100 B, PSXEcoSystem_MakeModelPacket; one per
   model, filled by PSXEcoSystem_DrawModel): VU1 data for the model's
   shader */
typedef struct EcoModelPacket {
    DmaTag      tag;                /* +0x00 REF, 15 quadwords */
    u32         vif0[4];            /* +0x10 FLUSH, BASE 0, OFFSET 0, UNPACK 1 to 0x29 */
    u32         flags[4];           /* +0x20 2 | 5 partly outside | 0x40 the model scaled */
    u32         vif1[4];            /* +0x30 UNPACK 4 to 0 */
    Vec4        world[4];           /* +0x40 the instance's matrix */
    u32         vif2[4];            /* +0x80 UNPACK 1 to 0x2a */
    Vec4        scale;              /* +0x90 the model's, w 1 / x */
    u32         vif3[4];            /* +0xa0 UNPACK 2 to 0x320 */
    GifTag      gif;                /* +0xb0 A+D, EOP */
    u64         test[2];            /* +0xc0 TEST_1: the alpha test, its reference the fade */
    u32         vif4[4];            /* +0xd0 MSCAL 0, UNPACK 1 to 0x1b */
    Vec4        ambient;            /* +0xe0 the ambient light, w the fade (64 opaque) */
    u32         vif5[4];            /* +0xf0 MSCAL 0x10, FLUSHE, BASE 0x99, OFFSET 0x1b3 */
} EcoModelPacket;

/* a sprite light's colour */
typedef struct EcoSpriteLight {
    float       r, g, b;            /* clamped to 127 */
    s32         a;                  /* 64 */
} EcoSpriteLight;

/* the sprites' packet (PSXEcoSystem_MakeSpritePacket; 0x130 B and three
   quadwords for each of the first 16 types, then MSCAL 0xb0, FLUSHE,
   BASE 0x99, OFFSET 0x124): VU1 constants, the camera's filled by
   PSXEcoSystem_BeginSprites */
typedef struct EcoSpritePacket {
    DmaTag      tag;                /* +0x000 REF, 19 + 3 x types quadwords */
    u32         vif0[4];            /* +0x010 FLUSH, BASE 0, OFFSET 0, UNPACK 16 to 0x2e */
    Vec4        worldToScreen[4];   /* +0x020 the camera's field_2e0 */
    Vec4        projScreen[4];      /* +0x060 its projScreen */
    GifTag      gif;                /* +0x0a0 6 loops of ST RGBAQ XYZF2: a lit textured
                                       blended fan, EOP */
    Vec4        color;              /* +0x0b0 (1, 1, 1, 0) */
    Vec4        facing;             /* +0x0c0 the camera's level direction (z, -, x), w the
                                       position step */
    EcoSpriteLight light[3];        /* +0x0d0 a sprite's sides and middle, lit */
    Vec4        eye;                /* +0x100 the camera's position (w not set) */
    float       field_110;          /* +0x110 2e-5 */
    float       field_114;          /* +0x114 -16 */
    float       fogEnd;             /* +0x118 the renderer's vuConstZ */
    float       vuConstW;           /* +0x11c */
    u32         vif1[4];            /* +0x120 FLUSH, BASE 0, OFFSET 0, UNPACK 3 x types to
                                       0x300 */
} EcoSpritePacket;

void *PSXEcoSystem_MakeModelPacket(void);                                        /* 0x002fdf60 */
void *PSXEcoSystem_MakeSpritePacket(EcoSystem *eco);                            /* 0x002fe140 */
void *PSXEcoSystem_MakeFadePacket(void);                                         /* 0x002fe4d0 */
PSXSurfaceGeometry *PSXEcoSystem_MakeGeometry(EcoSystem *eco, const char *name); /* 0x002fe670 */
int   PSXEcoSystem_DrawModel(EcoInstance *in, void *packet);                    /* 0x002fe710 */
void  PSXEcoSystem_BeginSprites(EcoSystem *eco);                                /* 0x002fea30 */
void  PSXEcoSystem_DrawSprites(EcoSystem *eco, EcoInstance **list, s32 n, PSXSurfaceGeometry *geom,
                               void *spritePacket, void *fadePacket);           /* 0x002ff150 */

#endif /* CURATED_ECO_SYSTEM_H */
