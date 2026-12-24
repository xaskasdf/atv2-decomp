/* terrain_shadow.h - ShadowReceiver and TerrainShadow (TU TerrainShadow.cpp,
 * 0x1a6910-0x1a87bf), for the curated TUs.
 *
 * A ProjectedShadow (projected_shadow.h: a texture rendered from a light's
 * camera) is cast on its receivers. TerrainShadow receives it on the
 * terrain: each frame it finds the terrain patches under the projector's
 * frustum (or box) and draws them again with the shadow texture, through
 * VU1 packets of its own.
 */
#ifndef CURATED_TERRAIN_SHADOW_H
#define CURATED_TERRAIN_SHADOW_H

#include "curated/psx_render.h"         /* GameObject, Vec4, DmaTag, PSXSurfaceGeometry */
#include "curated/terrain.h"            /* Terrain */
#include "curated/projected_shadow.h"   /* ProjectedShadow */

/* a terrain patch (a leaf of Terrain.tree; only what the shadow reads) */
typedef struct TerrainPatch {
    u8          pad00[8];
    s32        *texels;             /* +0x08 its first word: the texture width */
    float       field_c;            /* +0x0c */
    float       field_10;           /* +0x10 */
    u8          pad14[0xc];
    u16         cellX;              /* +0x20 */
    u16         cellZ;              /* +0x22 */
    u8          pad24[0x1c];
    Vec4        center;             /* +0x40 */
    float       radius;             /* +0x50 */
    u8          pad54[0x10];
    void       *field_64;           /* +0x64 its +0x13c (s16) */
    u8          pad68[4];
    s32         level;              /* +0x6c Terrain.field_d60 when current */
    float       u0;                 /* +0x70 its texture offset */
    float       v0;                 /* +0x74 */
    u8          pad78[0xc];
    s32         shadowed;           /* +0x84 set when a shadow takes it */
} TerrainPatch;

/* ShadowReceiver (vtable 0x454250 : GameObject, 0x30 B): its slots 27-30
   and 16 are stubs */
typedef struct ShadowReceiver {
    GameObject  base;               /* +0x00 */
} ShadowReceiver;

#define TS_MAX_PATCHES          40

/* TerrainShadow (vtable 0x4541c0 : ShadowReceiver, 0x260 B) */
typedef struct TerrainShadow {
    ShadowReceiver base;            /* +0x000 */
    float       strength;           /* +0x030 55 */
    u8          pad34[4];
    Terrain    *terrain;            /* +0x038 */
    ProjectedShadow *shadow;        /* +0x03c */
    void       *shaderInstance;     /* +0x040 its material's */
    s32         materialId;         /* +0x044 the geometries' */
    DmaTag     *patchPackets[TS_MAX_PATCHES]; /* +0x048 one a patch drawn (round robin) */
    DmaTag     *packet;             /* +0x0e8 the frame's constants */
    PSXSurfaceGeometry *geoms[TS_MAX_PATCHES]; /* +0x0ec */
    s32         next;               /* +0x18c the next patch packet */
    s32         field_190;          /* +0x190 */
    s32         minX, maxX;         /* +0x194 the patch cells under the projector */
    s32         minZ, maxZ;         /* +0x19c */
    float       minSX, maxSX;       /* +0x1a4 on screen (the perspective case) */
    float       minSY, maxSY;       /* +0x1ac */
    s32         patchCount;         /* +0x1b4 */
    TerrainPatch *patches[TS_MAX_PATCHES]; /* +0x1b8 */
    float       field_258;          /* +0x258 1 / 128 */
    u8          pad25c[4];
} TerrainShadow;

/* the ShadowReceiver slots TerrainShadow implements (byte offsets) */
#define SR_SLOT_UPDATE          0x74    /* 27: the patches' range; 0: nothing to draw */
#define SR_SLOT_28              0x78    /* 28 */
#define SR_SLOT_COLLECT         0x7c    /* 29: the patches in it */
#define SR_SLOT_30              0x80    /* 30 */

ShadowReceiver *ShadowReceiver_dtor(ShadowReceiver *self, short flag);          /* 0x001a69b0 */
TerrainShadow *TerrainShadow_ctor(TerrainShadow *self, int active);             /* 0x001a6910 */
TerrainShadow *TerrainShadow_dtor(TerrainShadow *self, short flag);             /* 0x001a6a10 */
TerrainShadow *TerrainShadow_Init(TerrainShadow *self, Terrain *terrain, ProjectedShadow *shadow,
                                  const char *geometry);                        /* 0x001a6b20 */

#endif /* CURATED_TERRAIN_SHADOW_H */
