/* sky_cube.h - SkyCube (TU SkyCube.cpp), the DrawableCube fields it
 * uses, and Cube (TU Cube.cpp, 0x1231b0-0x123c8f): a cube's six faces, each
 * up to 16 levels of texture (or, in format 0x2b, a model) streamed from
 * its file.
 */
#ifndef CURATED_SKY_CUBE_H
#define CURATED_SKY_CUBE_H

#include "curated/game_object.h"        /* types, NULL, GameObject */
#include "curated/psx_render.h"         /* Vec4, DmaRenderItem */
#include "curated/physics_object.h"     /* SearchableObject */

/* a face of a Cube (0x100 B) */
typedef struct CubeFace {
    u32         sizeCodes;          /* +0x00 2 bits per level: 0x200, 0x40, 0x80 or 0x100 */
    u16         mask;               /* +0x04 the levels in the file */
    u16         field_6;            /* +0x06 */
    void       *levels[16];         /* +0x08 a PSXTexMap each (format 0x2b: a
                                       PSXRenderableObject) once loaded */
    u32         offsets[16];        /* +0x48 (header flag 1) */
    u16         field_88[16];       /* +0x88 0xffff (header flag 4) */
    s32         field_a8[16];       /* +0xa8 -1 */
    u16         visible;            /* +0xe8 the panels visible, a bit each (DrawableCube) */
    u16         field_ea[3];
    Vec4        field_f0;           /* +0xf0 */
} CubeFace;

/* Cube (vtable 0x451f80 : BaseObject, 0x660 B) */
typedef struct Cube {
    s64         refCount;           /* +0x000 BaseObject */
    void      **vptr;               /* +0x008 */
    u8          pad0c[4];
    Vec4        vectors[3];         /* +0x010 from the file (SkyCube sets the first: the
                                       position) */
    s64         file;               /* +0x040 */
    s32         format;             /* +0x048 the levels' (0x2b: models) */
    u16         flags;              /* +0x04c bit 1: each level sector-aligned */
    u16         field_4e;           /* +0x04e */
    CubeFace    faces[6];           /* +0x050 */
    s32         dataStart;          /* +0x650 the levels' in the file */
    u8          pad654[0xc];
} Cube;

Cube *Cube_ctor(Cube *self);                                                    /* 0x001233c0 */
Cube *Cube_Load(Cube *self, s64 file, s32 fail);                                /* 0x00123450 */
int   Cube_SetVectors(Cube *self, const Vec4 *a, const Vec4 *b, const Vec4 *c);  /* 0x00123710 */
int   Cube_LoadLevel(Cube *self, s32 face, s32 level, void *colorMapper);       /* 0x00123790 */
int   Cube_LoadMissing(Cube *self, void *colorMapper);                          /* 0x00123ac0 */
Cube *Cube_dtor(Cube *self, short flag);                                        /* 0x00123b90 */

/* an animation sequence of a DrawableCube (0x28 B, from the ".acb" file) */
typedef struct CubeSequence {
    float       start;              /* +0x00 its first cube (from 0) */
    float       end;                /* +0x04 */
    s32         length;             /* +0x08 end - start, whole (an int) */
    float       fps;                /* +0x0c */
    float       idleTime;           /* +0x10 */
    s32         randomStart;        /* +0x14 a chance in 100 (default 100) */
    float       waited;             /* +0x18 idle so far (from BeginTime) */
    float       rollTimer;          /* +0x1c a chance to start rolled once a second */
    float       frame;              /* +0x20 while playing, from start */
    u8          flags;              /* +0x24 bit 0 */
    u8          pad25[3];
} CubeSequence;

/* a panel of a DrawableCube face (0x14 B) */
typedef struct CubePanel {
    s32         map;                /* +0x00 its "Panel<n>" (0: none) */
    s32         count;              /* +0x04 its sequences */
    s32         seqs[3];            /* +0x08 */
} CubePanel;

/* DrawableCube (vtable 0x451fa0 : SearchableGameObject, 0xae8 B): six
   faces of 4 x 4 panels around the camera, from a file of Cubes (one per
   frame) and a ".acb" file of sequences mapped onto the panels; only
   SkyCube is built on it */
typedef struct DrawableCube {
    GameObject  base;               /* +0x000 */
    SearchableObject search;        /* +0x030 */
    u8          pad34[4];
    Cube       *cube;               /* +0x038 the current one */
    Cube      **cubes;              /* +0x03c */
    s32         cubeIndex;          /* +0x040 */
    s32         activeSequence;     /* +0x044 */
    s32         sequenceCount;      /* +0x048 */
    CubeSequence *sequences;        /* +0x04c */
    CubePanel   panels[6][16];      /* +0x050 */
    void       *colorMapper;        /* +0x7d0 (game layer, 0x18b18 B) while loading */
    struct SearchPlacement *placement; /* +0x7d4 set: the camera's clip range is reset
                                       before drawing */
    s32         cubeCount;          /* +0x7d8 */
    u8          pad7dc[4];
    u8         *mainPacket;         /* +0x7e0 */
    u8         *endPacket;          /* +0x7e4 */
    DmaRenderItem *items[96];       /* +0x7e8 each panel's strips */
    u8         *panelPackets[96];   /* +0x968 */
} DrawableCube;

extern s32   g_cubeZWrite;                      /* 0x00462f10 */
/* g_cubeFaceNormals (0x00462f20) and g_cubeFaceVerts (0x00462f80): V4 arrays, Cubedraw.cpp's own */

void  Cubedraw_ParseList(char *s, s32 *out);                                    /* 0x00123c90 */
DrawableCube *DrawableCube_ctor(DrawableCube *self, int active);                /* 0x00123d40 */
GameObject *SearchableGameObject_dtor(GameObject *self, short flag);            /* 0x00123dd0 */
DrawableCube *DrawableCube_dtor(DrawableCube *self, short flag);                /* 0x00123e30 */
DrawableCube *DrawableCube_Load(DrawableCube *self, const char *path);          /* 0x00124010 */
void  DrawableCube_LoadSequences(DrawableCube *self, const char *path);         /* 0x00124410 */
void  Cubedraw_SetZWrite(s32 on);                                               /* 0x00124900 */
void  Cubedraw_SetUseVU(s32 on);                                                /* 0x00124910 */
u8   *DrawableCube_MakeMainPacket(DrawableCube *self);                          /* 0x00124920 */
u8   *DrawableCube_MakePanelPacket(DrawableCube *self);                         /* 0x00124d40 */
u8   *DrawableCube_MakeEndPacket(DrawableCube *self);                                         /* 0x00124f90 */
int   DrawableCube_BuildFaces(DrawableCube *self);                              /* 0x00125110 */
void  DrawableCube_BuildPanelVU(DrawableCube *self, DmaRenderItem *it, const float *v,
                                s32 missing, s32 face);                         /* 0x00125570 */
void  DrawableCube_BuildPanel(DrawableCube *self, DmaRenderItem *it, const float *v,
                              s32 missing, s32 face);                           /* 0x00125960 */
int   DrawableCube_SetCube(DrawableCube *self, Cube *cube);                     /* 0x00125fd0 */
int   DrawableCube_FaceFacing(DrawableCube *self, Camera *cam, const Vec4 *dir,
                              const Vec4 *n);                                   /* 0x00126000 */
void  DrawableCube_UpdateView(DrawableCube *self);                              /* 0x00126070 */
int   DrawableCube_Tick(DrawableCube *self, float dt);                          /* 0x00126440 */
int   DrawableCube_Render3D(DrawableCube *self);                                /* 0x001266f0 */
void  DrawableCube_FillPanelPacket(DrawableCube *self, u8 *pp, PSXTexMap *t);   /* 0x00126d00 */
void *DrawableCube_FetchLevel(DrawableCube *self, s32 face, s32 k);             /* 0x00126db0 */
int   DrawableCube_PrepareGeom(DrawableCube *self);                             /* 0x00126f00 */
int   DrawableCube_KeyDown(DrawableCube *self, s32 a, s32 b);                   /* 0x00126fa0 */

/* SkyCube (vtable 0x452e80 : DrawableCube, 0xaf0 B): a DrawableCube kept
   centred on the camera */
typedef struct SkyCube {
    DrawableCube base;              /* +0x000 */
    float       height;             /* +0xae8 above the camera */
    u8          padaec[4];          /* Vec4 alignment */
} SkyCube;

SkyCube *SkyCube_ctor(SkyCube *self, int active);                               /* 0x00164430 */
SkyCube *SkyCube_Load(SkyCube *self, const char *name, float height);           /* 0x00164470 */

#endif /* CURATED_SKY_CUBE_H */
