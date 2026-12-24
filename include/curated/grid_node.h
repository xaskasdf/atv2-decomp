/* grid_node.h - curated: the terrain's grid tree (TUs Griddraw.cpp and the
 * GridNode TU after it, 0x132120-0x13632f): GridNode, a node of 16 x 16
 * children over the terrain (vptr at +0x30), and DrawableGridNode, the
 * root (Terrain.tree). A leaf's patch is a 17 x 17 vertex grid whose
 * vertices are switched on and off by level (each vertex depends on two
 * others, and on the neighbours' shared edges), and whose distance
 * picks its texture's level.
 */
#ifndef CURATED_GRID_NODE_H
#define CURATED_GRID_NODE_H

#include "curated/terrain.h"            /* Terrain, Vec4, TextureMap */
#include "curated/gridbase.h"           /* the cells, GRID_VERTS, CELL_SLOT_* */
#include "curated/age_manager.h"        /* Age */

#define GRID_SIDE               16
#define GRID_MAX_DRAWN          4000    /* Terrain.scratch's patches */
#define GRIDNODE_SLOT_INTERSECT 0x0c    /* 1 (lo, hi, hit, a4, a5, a6) */
#define GRIDNODE_SLOT_COLLECT   0x10    /* 2 (lo, hi, out, count, max) */

/* a patch vertex's dependence (g_gridVertex, 32 B each) */
typedef struct GridVertex {
    s32         x, z;               /* +0x00 */
    s32         ax, az;             /* +0x08 the first vertex it needs */
    s32         bx, bz;             /* +0x10 the second */
    u32         abit, bbit;         /* +0x18 the bits it sets on them */
} GridVertex;

/* a node's cell (GridNode.cell): a GridNodeGeometryLOD in "TRN" terrains, a
   GridNodeGeometryPlain in "TR2" ones (see curated/gridbase.h) */
typedef GridNodeGeometryLOD GridCellData;

/* GridPatch.vflags[] bits */
#define GV_USERS                0x0f    /* the vertices (and children) needing it */
#define GV_LOCKED               0x10
#define GV_WANTED               0x40
#define GV_ON                   0x80

/* a leaf's vertex states (GridNode.patch) */
typedef struct GridPatch {
    u8          vflags[GRID_VERTS]; /* +0x000 GV_* */
    u8          flags;              /* +0x121 bit 0: drawn whole, bit 1: changed */
    u16         level;              /* +0x122 */
    u16         loLevel;            /* +0x124 */
    u16         nextLevel;          /* +0x126 */
    u16         hiLevel;            /* +0x128 */
    s16         triangles;          /* +0x12a its strip's ("TRN" files) */
    u8          pad12c[4];
    s32         stamp;              /* +0x130 Terrain.field_a8[12] when refined */
    void       *bufA;               /* +0x134 */
    void       *bufB;               /* +0x138 */
    s16         nverts;             /* +0x13c in its packets */
    s16         nidx;               /* +0x13e the strip indices in them (0: none to draw) */
    s16         sizeA;              /* +0x140 bufA's bytes (g_gridPatchBytes) */
    u8          pad142[2];
    Age         age;                /* +0x144 its AgeManager entry ("TRN" files; size:
                                       the packets' bytes, 0 when not in it) */
    float       invScale;           /* +0x158 1 / |heightScale x blend| */
    s16         sizeB;              /* +0x15c bufB's bytes */
    u8          pad15e[2];
    void       *ext;                /* +0x160 0xc0 B after the patch, with a texture index */
} GridPatch;

#define GP_WHOLE                0x01
#define GP_CHANGED              0x02

/* a node's texture choice (GridNode.lod; 0x10 B, 0x90 with the texture
   index after it) */
typedef struct GridLod {
    TextureMap *tex;                /* +0x00 */
    s32         field_4;            /* +0x04 the file's (-1: none) */
    float       size;               /* +0x08 its drawn size, for the texture's level */
    s32        *texIndex;           /* +0x0c pairs per child: [2 i] the texture */
} GridLod;

/* GridNode (vtable 0x4522b0, vptr at +0x30; typeinfo 0x41e798) */
typedef struct GridNode {
    struct GridNode **children;     /* +0x00 [16 x 16] */
    struct GridNode *parent;        /* +0x04 */
    GridCellData *cell;             /* +0x08 */
    float       blend;              /* +0x0c of the cell's heights over its base (1: all) */
    float       heightScale;        /* +0x10 */
    float       minZ;               /* +0x14 the heights under it (the tree's z is up) */
    float       maxZ;               /* +0x18 */
    u16         field_1c;           /* +0x1c the patch level it needs */
    u16         cellIndex;          /* +0x1e in Terrain.cells */
    u16         cellX;              /* +0x20 in the finest cells */
    u16         cellZ;              /* +0x22 */
    u8          levels;             /* +0x24 below it (0: a leaf) */
    u8          shift;              /* +0x25 its side: 16 << shift */
    u8          index;              /* +0x26 in the parent: row << 4 | column */
    u8          field_27;           /* +0x27 the file's */
    s32         childOffset;        /* +0x28 the children table's place in the file (0: none) */
    s32        *childOffsets;       /* +0x2c the table (256), freed by the dtor */
    void      **vptr;               /* +0x30 */
    u8          pad34[0xc];
    Vec4        center;             /* +0x40 */
    Vec4        half;               /* +0x50 extents */
    Terrain    *terrain;            /* +0x60 */
    GridPatch  *patch;              /* +0x64 */
    GridLod    *lod;                /* +0x68 */
    s32         level;              /* +0x6c Terrain.field_d60 when queued */
    float       u0;                 /* +0x70 its quarter of the parent's texture */
    float       v0;                 /* +0x74 */
    float       uvScale;            /* +0x78 1/64 */
    float       distance;           /* +0x7c */
    s32         clip;               /* +0x80 the culler's planes crossed */
    s32         shadowed;           /* +0x84 */
} GridNode;

/* DrawableGridNode (vtable 0x452290 : GridNode, 0x100 B; typeinfo
   0x41e780): every node of the tree is one */
typedef struct DrawableGridNode {
    GridNode    base;               /* +0x00 */
    u8          pad88[8];
    u16         field_90;           /* +0x90 a DMA REF tag: 6 qwords */
    u8          field_92;           /* +0x92 0 */
    u8          field_93;           /* +0x93 0x30 (REF) */
    u32        *packet;             /* +0x94 gif: the 6 qwords drawn per patch */
    s32         field_98;           /* +0x98 */
    s32         field_9c;           /* +0x9c */
    u32         gif[4];             /* +0xa0 */
    u64         detailAD[2];        /* +0xb0 the detail texture's TEX0 (A+D) */
    u64         texAD[2];           /* +0xc0 the patch texture's */
    float       uv[2];              /* +0xd0 its quarter, inset */
    u32         mode;               /* +0xd8 0x7e no detail, 0x7f near, else 0x66 */
    float       cellBase;           /* +0xdc the cell's base height */
    float       cellX;              /* +0xe0 */
    float       baseScaled;         /* +0xe4 */
    float       cellZ;              /* +0xe8 */
    float       scale;              /* +0xec blend x height scale */
    u32         vif[4];             /* +0xf0 */
} DrawableGridNode;

extern s32   g_gridPatchBytes;                  /* 0x00489158 the patches' buffers */

DrawableGridNode *DrawableGridNode_ctor(DrawableGridNode *self, s64 file, s32 loadChildren,
                                        GridNode *parent, Terrain *terrain, s32 levels,
                                        s32 shift, s32 cellX, s32 cellZ, s32 index, Vec4 *bmin,
                                        Vec4 *bmax);                            /* 0x0012d350 */
DrawableGridNode *DrawableGridNode_dtor(DrawableGridNode *self, short flag);    /* 0x0012ddf0 */
void  GridNode_Free(GridNode *self, s32 recurse);                               /* 0x0012df80 */
int   GridNode_Draw(GridNode *self, TextureMap *detail);                        /* 0x00130d40 */
void  GridNode_Prepare(GridNode *self, s64 file, const void *view, s32 changed);   /* 0x00132120 */
GridNode *GridNode_dtor(GridNode *self, short flag);                            /* 0x00133d20 */
int   GridNode_GetCorners(GridNode *self, s32 x, s32 z, float *heights, float *normals,
                          u8 *materials, s32 step);                             /* 0x00133e00 */
int   GridNode_Intersect(GridNode *self, const Vec4 *lo, const Vec4 *hi, Vec4 *hit,
                         GridNode **leaf, s32 *cx, s32 *cz);                    /* 0x00134370 */
int   GridNode_Collect(GridNode *self, const Vec4 *lo, const Vec4 *hi, GridNode **out,
                       s32 *count, s32 max);                                    /* 0x00135730 */
GridNode *GridNode_Find(GridNode *self, s32 x, s32 z);                          /* 0x001362a0 */

#endif
