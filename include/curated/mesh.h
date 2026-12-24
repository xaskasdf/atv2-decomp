/* mesh.h - Mesh (TU Mesh.cpp, 0x1acb00-0x1ace0f) and PSXMesh (TU
 * PSXMesh.cpp, 0x1c5060-0x1c65cf), for the curated TUs: a GameObject
 * drawn with one surface geometry, its vertices set one by one (built
 * as triangle strips of at most 16 vertices).
 */
#ifndef CURATED_MESH_H
#define CURATED_MESH_H

#include "curated/psx_render.h"         /* GameObject, PSXSurfaceGeometry, Mem_* */

/* Mesh vertexFormat (+0x44): the per-vertex blocks of the packet */
#define MESH_VF_POSITION        0x01    /* 4 words (xyz, ADC -14 for the first two, else 14) */
#define MESH_VF_NORMAL          0x02    /* 3 words */
#define MESH_VF_UV              0x04    /* 2 words */
#define MESH_VF_COLOR           0x08    /* 4 words */
#define MESH_VF_EXTRA           0x20    /* 3 words */

/* Mesh flags (+0x45) */
#define MESH_CHANGED            0x01    /* set by the ctor and SetColor */
#define MESH_HIDDEN             0x02    /* not drawn (cleared by the ctor) */

/* Mesh (vtable 0x454460 : GameObject, 0x48 B) */
typedef struct Mesh {
    GameObject  base;               /* +0x00 */
    PSXSurfaceGeometry *geom;       /* +0x30 its material set by Setup */
    s32         partCount;          /* +0x34 */
    s32        *partVerts;          /* +0x38 each part's vertex count */
    s32         colorMode;          /* +0x3c 1 at first, 0 or 1 from Setup, 2 SetColor's */
    u32         color;              /* +0x40 0x7f7f7f at first */
    u8          vertexFormat;       /* +0x44 MESH_VF_* */
    u8          flags;              /* +0x45 MESH_* */
    u8          pad46[2];
} Mesh;

Mesh *Mesh_ctor(Mesh *self, int active);                                        /* 0x001acb00 */
Mesh *Mesh_dtor(Mesh *self, short flag);                                        /* 0x001acb90 */
Mesh *Mesh_Setup(Mesh *self, const char *material, u8 vertexFormat, s32 partCount,
                 const s32 *partVerts, s32 noColorMode);                       /* 0x001acc30 */
void  Mesh_SetColor(Mesh *self, u32 color);                                     /* 0x001acde0 */

/* Mesh's own slots (all pure in Mesh; byte offsets from the vptr at +0x08) */
#define MESH_SLOT_BUILD         0x74    /* 27 (material, format, parts, verts, noColorMode) */
#define MESH_SLOT_SET_POSITION  0x78    /* 28 (part, vertex, const float *xyz) */
#define MESH_SLOT_SET_NORMAL    0x7c    /* 29 */
#define MESH_SLOT_SET_EXTRA     0x80    /* 30 */
#define MESH_SLOT_SET_COLOR     0x84    /* 31 (part, vertex, u32 argb) */
#define MESH_SLOT_SET_UV        0x88    /* 32 (part, vertex, u, v) */
#define MESH_SLOT_SET_VERTS     0x94    /* 35 (part, count) */
#define MESH_SLOT_SET_PARTS     0x98    /* 36 (count) */

/* where a vertex sits in the packet: once, or twice where two strips
   overlap (0x14 B) */
typedef struct VertMap {
    s32         count;              /* +0x00 */
    s32         block[2];           /* +0x04 */
    s32         offset[2];          /* +0x0c within the block */
} VertMap;

/* a PSXMesh part: its strips of at most 16 vertices (each block starting
   14 after the last) and where each block's data sits in the packet, in
   words (0x34 B) */
typedef struct MeshPart {
    s32         start;              /* +0x00 qwords */
    s32         end;                /* +0x04 */
    s32         size;               /* +0x08 */
    s32         vertCount;          /* +0x0c */
    s32         blockCount;         /* +0x10 -1 at first */
    s32        *blockVerts;         /* +0x14 */
    s32        *gifTag;             /* +0x18 */
    s32        *positions;          /* +0x1c */
    s32        *normals;            /* +0x20 */
    s32        *extras;             /* +0x24 */
    s32        *colors;             /* +0x28 */
    s32        *uvs;                /* +0x2c */
    VertMap    *map;                /* +0x30 new VertMap[vertCount] */
} MeshPart;

/* PSXMesh (vtable 0x454fd0 : Mesh, 0x70 B) */
typedef struct PSXMesh {
    Mesh        base;               /* +0x00 */
    DmaTag     *packet;             /* +0x48 the VU1 call (matrices, colour) */
    DmaRenderItem *item;            /* +0x4c the vertices */
    MeshPart   *meshParts;          /* +0x50 */
    s32         partMax;            /* +0x54 */
    s32        *partMaxVerts;       /* +0x58 */
    u8          pad5c[4];
    Vec4        color;              /* +0x60 SetColor's, halved (alpha quartered) */
} PSXMesh;

PSXMesh *PSXMesh_ctor(PSXMesh *self, int active);                               /* 0x001c5060 */
PSXMesh *PSXMesh_dtor(PSXMesh *self, short flag);                               /* 0x001c50b0 */

#endif /* CURATED_MESH_H */
