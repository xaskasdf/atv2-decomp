/* terrain.h - Terrain (TU Terrain.cpp), the ground of a track, for the
 * curated TUs.
 *
 * A terrain comes from a "TRN" or "TR2" file: grid cells (Gridbase
 * objects), the textures they use, and a tree over them (built by
 * 0x0012d350, which also gives the bounds). It is drawn by a VU1
 * microprogram fed with the constant packets Load builds.
 */
#ifndef CURATED_TERRAIN_H
#define CURATED_TERRAIN_H

#include "curated/game_object.h"
#include "curated/psx_render.h"         /* Vec4, TextureMap, DmaTag, GIF/VIF macros */

/* Terrain (vtable 0x452fb0 : GameObject, 0xdc0 B) */
typedef struct Terrain {
    GameObject  base;               /* +0x000 */
    Vec4        boundsMin;          /* +0x030 */
    Vec4        boundsMax;          /* +0x040 */
    Vec4        field_50;           /* +0x050 */
    Vec4        field_60;           /* +0x060 */
    void       *field_70;           /* +0x070 an object the dtor releases */
    void       *clut;               /* +0x074 Clut (0x18 B) of the textures, or NULL */
    u8          pad78[8];
    s64         file;               /* +0x080 the open stream while loading, -1: none */
    float       scale;              /* +0x088 world units per terrain unit */
    void       *tree;               /* +0x08c the cell tree (0x100 B, 0x0012d350) */
    s32         level;              /* +0x090 the detail level in use (from field_c10) */
    s32         fovUnits;           /* +0x094 the camera's +0x1e8, rounded */
    float       lodRatio;           /* +0x098 level / fovUnits */
    float       lodRatio2;          /* +0x09c its square */
    float       invLodRatio2;       /* +0x0a0 */
    float       invLodRatio;        /* +0x0a4 */
    s32         field_a8[13];       /* +0x0a8 */
    u8          padDc[0x484];
    s32         field_560;          /* +0x560 */
    s32         textureCount;       /* +0x564 */
    TextureMap *textures[0x1a9];    /* +0x568 */
    s32         format;             /* +0xc0c 0 "TRN" (with an AgeManager), 1 "TR2" */
    s32         field_c10;          /* +0xc10 the wanted detail level (1000; SetLevel) */
    s32         detailIndex;        /* +0xc14 SetDetail */
    s32         field_c18;          /* +0xc18 the level changed */
    s32         field_c1c;          /* +0xc1c */
    s32         cellCount;          /* +0xc20 */
    void      **cells;              /* +0xc24 Gridbase objects */
    float       invCell;            /* +0xc28 1 / (cell size in world units) */
    TextureMap *detailTex;          /* +0xc2c the detail texture ("GrayNois.tga") */
    struct AgeManager *ageManager;  /* +0xc30 ("TRN" files) */
    Camera     *camera;             /* +0xc34 PrepareGeom */
    u32         detailColor;        /* +0xc38 the detail texture's color, -1 without */
    u32         detailInv;          /* +0xc3c 255 - its alpha, as grey */
    u32         detailScaled;       /* +0xc40 its color times its alpha */
    s32         range;              /* +0xc44 (Load's n) x 64, at most 360 */
    s32         field_c48;          /* +0xc48 */
    s32         isTri;              /* +0xc4c the file is a ".tri" */
    s32         field_c50;          /* +0xc50 */
    void       *scratch;            /* +0xc54 16000 B */
    char        path[0x104];        /* +0xc58 */
    s32         field_d5c;          /* +0xd5c -1 */
    s32         field_d60;          /* +0xd60 */
    s32         coarse;             /* +0xd64 halves the strips (Load) */
    s32         field_d68;          /* +0xd68 (Load) */
    DmaTag     *setupPacket;        /* +0xd6c BuildSetupPacket */
    DmaTag     *packets[8];         /* +0xd70 BuildPacket(0) */
    DmaTag     *blendPackets[8];    /* +0xd90 BuildPacket(1): alpha blended */
    s32         field_db0;          /* +0xdb0 */
    s32         field_db4;          /* +0xdb4 */
    u8          padDb8[8];          /* Vec4 alignment */
} Terrain;

Terrain *Terrain_ctor(Terrain *self, int active);                               /* 0x001682a0 */
Terrain *Terrain_Load(Terrain *self, const char *path, void *treeArg, s32 detail,
                      const char *texName, s32 clutFlags, s32 coarse, s32 arg8,
                      s32 n);                                                   /* 0x00168490 */

#endif /* CURATED_TERRAIN_H */
