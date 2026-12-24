/* light.h - curated: the lights (TU LightEmitter.cpp, 0x137c80-0x13b61f):
 * LightEmitter, a light in the scene (point, directional, spot or ambient)
 * placed in the search tree by its reach, and LightManager, the singleton
 * that keeps them with an ambient colour per search node, gathers the
 * three that reach an object most (as VU1 light matrices) and shades
 * vertex normals with the sun.
 */
#ifndef CURATED_LIGHT_H
#define CURATED_LIGHT_H

#include "curated/search_node.h"        /* SearchPlacement, SearchNode, SearchList, QuadTree,
                                           Portal, GameObject, Vec4 */
#include "curated/physics_object.h"     /* SearchableObject */

/* LightEmitter.type */
#define LIGHT_TYPE_0            0
#define LIGHT_TYPE_POINT        1
#define LIGHT_TYPE_DIRECTIONAL  2       /* the sun: one per manager */
#define LIGHT_TYPE_SPOT         3       /* within the cones theta/phi */
#define LIGHT_TYPE_AMBIENT      4       /* its colour in desc.ambient */

/* LightDesc.type (as D3DLIGHTTYPE) */
#define LIGHTDESC_POINT         1       /* bounds around the position */
#define LIGHTDESC_DIRECTED      3       /* the default: bounds pushed along the direction */

/* a light's parameters, laid out as a D3DLIGHT (0x68 B) */
typedef struct LightDesc {
    s32         type;               /* +0x00 LIGHTDESC_* (3) */
    float       diffuse[4];         /* +0x04 RGBA, 128 full (128, 128, 128, 0) */
    float       specular[4];        /* +0x14 a copy of diffuse */
    float       ambient[4];         /* +0x24 the ambient type's colour */
    float       position[3];        /* +0x34 the position's copy */
    float       direction[3];       /* +0x40 the direction's copy ((1, 0, 0) at first) */
    float       range;              /* +0x4c its reach (sqrt(FLT_MAX): none) */
    float       falloff;            /* +0x50 1 (not read) */
    float       attenuation[3];     /* +0x54 constant, linear, quadratic (1, 0, 0) */
    float       theta;              /* +0x60 the inner cone, radians (pi / 4) */
    float       phi;                /* +0x64 the outer cone, radians (pi / 2) */
} LightDesc;

/* a blink pattern (0x14 B, SetAnim): a period in 33 steps, a set bit the
   colour at SetAnim, a clear one black, blended toward by the tick */
typedef struct LightAnim {
    u32         mask;               /* +0x00 the steps (-1: off) */
    u32         color;              /* +0x04 0xAARRGGBB at SetAnim */
    float       period;             /* +0x08 */
    float       time;               /* +0x0c */
    float       blend;              /* +0x10 of the current colour kept a tick */
} LightAnim;

/* an object drawn at the light (set outside this TU; not curated) */
typedef struct LightGlow {
    u8          pad00[0x30];
    Vec4        pos;                /* +0x30 */
    u8          pad40[0x98];
    u32         rgb;                /* +0xd8 0x00RRGGBB */
} LightGlow;

/* a light (vtable 0x452480 : GameObject, 0xe0 B; typeinfo 0x41eae0) */
typedef struct LightEmitter {
    GameObject  base;               /* +0x000 */
    SearchableObject search;        /* +0x030 field_2: the type id of "LightEmitter" */
    s32         type;               /* +0x034 LIGHT_TYPE_* */
    LightDesc   desc;               /* +0x038 */
    Vec4        position;           /* +0x0a0 */
    Vec4        direction;          /* +0x0b0 unit */
    LightGlow  *glow;               /* +0x0c0 */
    struct LightFlare *flare;       /* +0x0c4 a child flare (SetFlare) */
    s32         id;                 /* +0x0c8 -1 */
    float       luminance;          /* +0x0cc of the colour (-1) */
    SearchPlacement *placement;     /* +0x0d0 in the search tree */
    void       *space;              /* +0x0d4 the search node it was placed in */
    LightAnim  *anim;               /* +0x0d8 */
    u8          pad0dc[4];
} LightEmitter;

/* a light set kept for a placement (0xd0 B) */
typedef struct LightCacheEntry {
    SearchPlacement *key;           /* +0x00 */
    u32         stamp;              /* +0x04 when last used (0: free) */
    u8          pad08[8];
    Vec4        dirs[4];            /* +0x10 LightManager_Gather's */
    Vec4        colors[4];          /* +0x50 */
    Vec4        colors2[4];         /* +0x90 */
} LightCacheEntry;

/* the light sets of the placements met last (a GameObject; made and
   stamped outside this TU) */
typedef struct LightCache {
    GameObject  base;               /* +0x00 */
    LightCacheEntry *entries;       /* +0x30 */
    s32         count;              /* +0x34 */
    u32         stamp;              /* +0x38 the current one */
} LightCache;

/* the lights (vtable 0x452400 : GameObject, 0xb0 B; typeinfo 0x41ea98) */
typedef struct LightManager {
    GameObject  base;               /* +0x00 */
    Vec4        sunColor;           /* +0x30 the last directional (or point) light's colour,
                                       w 0 (not read) */
    LightEmitter *sun;              /* +0x40 the directional light */
    s32        *sunLit;             /* +0x44 per node: the sun reaches it */
    Vec4       *sunColors;          /* +0x48 per node */
    u8          pad4c[4];
    Vec4        ambient;            /* +0x50 (50, 50, 50, 64) */
    Vec4       *ambients;           /* +0x60 per node */
    u8          pad64[0xc];
    Vec4        baseAmbient;        /* +0x70 the ambient light's (RestoreAmbient) */
    Vec4       *baseAmbients;       /* +0x80 per node */
    s32         serial;             /* +0x84 bumped when a light changes */
    SearchNode **nodes;             /* +0x88 nodeCount, refcounted */
    SearchList **lists;             /* +0x8c their methods (Init without trees) */
    QuadTree  **trees;              /* +0x90 their methods (Init with trees) */
    s32         nodeCount;          /* +0x94 */
    s32         lightCount;         /* +0x98 */
    s32         lightCapacity;      /* +0x9c */
    LightEmitter **lights;          /* +0xa0 */
    s32         hasLocal;           /* +0xa4 a point or spot light is held */
    LightCache *cache;              /* +0xa8 deleted with the manager */
    s32         field_ac;           /* +0xac -1 */
} LightManager;

extern LightManager *g_lightManager;            /* 0x0047d700 */

LightEmitter *LightEmitter_ctor(LightEmitter *self, int active);                /* 0x00137ca0 */
LightEmitter *LightEmitter_dtor(LightEmitter *self, short flag);                /* 0x00137ef0 */
u32   LightEmitter_GetColor32(LightEmitter *self);                              /* 0x00137fa0 */
void  LightEmitter_SetFlare(LightEmitter *self, struct LightFlare *flare);      /* 0x00138050 */
void  LightEmitter_SetAnim(LightEmitter *self, u32 mask, float period, float blend); /* 0x00138080 */
void  LightEmitter_SetColor(LightEmitter *self, const float *rgba);             /* 0x00138120 */
float LightEmitter_Luminance(LightEmitter *self);                               /* 0x00138370 */
void  LightEmitter_SetRange(LightEmitter *self, float range);                   /* 0x001383c0 */
void  LightEmitter_SetPosition(LightEmitter *self, const Vec4 *p);              /* 0x00138470 */
void  LightEmitter_SetDirection(LightEmitter *self, const Vec4 *d);             /* 0x00138570 */
void  LightEmitter_SetCone(LightEmitter *self, float innerDeg, float outerDeg);  /* 0x00138650 */
LightEmitter *LightEmitter_Setup(LightEmitter *self, s32 type, const float *rgba, const Vec4 *pos,
                                 const Vec4 *dir, const float *attenuation, s32 unused6,
                                 s32 unused7, void *unused8, s32 id, float range); /* 0x00138680 */
void  LightEmitter_Place(LightEmitter *self, void *space, s32 mode);            /* 0x001388b0 */
void  LightEmitter_UpdatePlacement(LightEmitter *self);                         /* 0x001389e0 */
void  LightEmitter_Unplace(LightEmitter *self);                                 /* 0x00138a30 */
int   LightEmitter_Tick(LightEmitter *self, float dt);                          /* 0x00138a80 */

LightManager *LightManager_ctor(LightManager *self);                            /* 0x00139240 */
LightManager *LightManager_dtor(LightManager *self, short flag);                /* 0x001392f0 */
void  LightManager_Clear(LightManager *self);                                   /* 0x00139420 */
void  LightManager_Init(LightManager *self, s32 count, int useTrees, float minX, float minY,
                        float minZ, float maxX, float maxY, float maxZ, float minCell); /* 0x00139600 */
void  LightManager_Connect(LightManager *self, s32 a, s32 b, Portal *portal);    /* 0x00139970 */
void  LightManager_Add(LightManager *self, LightEmitter *light, s32 node);       /* 0x001399f0 */
void  LightManager_Remove(LightManager *self, LightEmitter *light);              /* 0x00139ce0 */
void  LightManager_Dirty(LightManager *self);                                   /* 0x00139dd0 */
void  LightManager_ShadeNormals(LightManager *self, const Vec4 *m, s32 count, const Vec4 *normals,
                                void *out, s32 normalStride);                   /* 0x00139de0 */
LightEmitter *LightManager_FindByType(LightManager *self, s32 type);            /* 0x0013a190 */
void  LightManager_SetNodeSun(LightManager *self, s32 node, const float *rgb, const s32 *lit); /* 0x0013a420 */
void  LightManager_SetAmbient(LightManager *self, const Vec4 *c);               /* 0x0013a4b0 */
void  LightManager_RestoreAmbient(LightManager *self);                          /* 0x0013a500 */
void  LightManager_GetVuLights(LightManager *self, Vec4 *dirs, Vec4 *colors, int flag); /* 0x0013a550 */
void  LightManager_Gather(LightManager *self, SearchPlacement *placement, const Vec4 *pos,
                          Vec4 *dirs, Vec4 *colors, Vec4 *colors2, float radius); /* 0x0013ac70 */

#endif
