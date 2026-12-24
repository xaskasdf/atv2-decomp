/* gridbase.h - curated: the terrain cells' geometry (TU Gridbase.cpp,
 * 0x12b6d0-0x12cfaf). A cell is 17 x 17 vertices over a base height,
 * each with a height, a normal (3 bytes), a flag bit and a material:
 * GridNodeGeometryLOD in "TRN" terrains (8-byte vertices with the level
 * each comes in at, and the vertices by level, for the patches built
 * from them) and GridNodeGeometryPlain in "TR2" ones (4-byte vertices,
 * the heights kept in a VIF packet of their own). Also the vertex
 * levels' error tables and the strip buffers the "TRN" patches are built
 * in (two, in the scratchpad).
 */
#ifndef CURATED_GRIDBASE_H
#define CURATED_GRIDBASE_H

#include "types.h"

#define GRID_ROW                17
/* a vertex index, the row written as 16 + 1: the original's code computes z + (z << 4)
   (MWCC turns z * 17 into (z << 4) + z, the operands the other way round) */
#define GRID_IDX(x, z)          ((x) + ((z) * 16 + (z)))
#define GRID_VERTS              0x121   /* 17 x 17 */
#define GRID_PLAIN_ROW          20      /* the plain heights' row: 17 and 3 unused */
#define STRIP_MAX_VERTS         0x99
#define STRIP_MAX_IDX           0x396

/* the cells' virtuals (vptr at +0x04) */
#define CELL_SLOT_DTOR          0x08    /* (short flag) */
#define CELL_SLOT_HEIGHT        0x0c    /* (x, z): u16 */
#define CELL_SLOT_HEIGHT_AT     0x10    /* (vertex index): u16 */
#define CELL_SLOT_SET_HEIGHT    0x14    /* (x, z, u16) */
#define CELL_SLOT_SET_HEIGHT_AT 0x18    /* (i, u16) */
#define CELL_SLOT_NORMAL        0x1c    /* (x, z): const s8 * */
#define CELL_SLOT_NORMAL_AT     0x20    /* (i): const s8 * */
#define CELL_SLOT_SET_NORMAL    0x24    /* (x, z, const float *) */
#define CELL_SLOT_SET_NORMAL_AT 0x28    /* (i, const float *) */
#define CELL_SLOT_COPY_NORMAL_AT 0x2c   /* (i, const s8 *) */
#define CELL_SLOT_FLAG          0x30    /* (x, z): u8 */
#define CELL_SLOT_FLAG_AT       0x34    /* (i): u8 */
#define CELL_SLOT_SET_FLAG_AT   0x38    /* (i, u8) */
#define CELL_SLOT_SET_FLAG      0x3c    /* (x, z, u8) */
#define CELL_SLOT_MATERIAL      0x40    /* (x, z): u8 */
#define CELL_SLOT_SET_MATERIAL  0x44    /* (x, z, u8) */
#define CELL_SLOT_MATERIAL_AT   0x48    /* (i): u8 */
#define CELL_SLOT_SET_MATERIAL_AT 0x4c  /* (i, u8) */

/* a cell (no vertices of its own; vtable 0x452240, all but the dtor pure) */
typedef struct GridNodeGeometryBase {
    s32         base;               /* +0x00 the height blended from (TerrainShadow's
                                       "texels" word) */
    void      **vptr;               /* +0x04 */
} GridNodeGeometryBase;

/* a "TRN" cell's vertex (8 B) */
typedef struct GridCellVert {
    u8          material;           /* +0x0 */
    u8          level;              /* +0x1 the level it comes in at */
    u16         height;             /* +0x2 */
    u8          normal[3];          /* +0x4 */
    u8          flag : 1;           /* +0x7 */
} GridCellVert;

/* a "TRN" cell (0xd5c B, vtable 0x4521f0) */
typedef struct GridNodeGeometryLOD {
    s32         base;               /* +0x000 */
    void      **vptr;               /* +0x004 */
    u8          pad008[8];
    GridCellVert verts[GRID_VERTS]; /* +0x010 (sent to the scratchpad by DMA) */
    s16         levelStart[0x100];  /* +0x918 the first of order[] at each level */
    s16         order[GRID_VERTS + 1]; /* +0xb18 the vertices by level */
} GridNodeGeometryLOD;

/* a "TR2" cell's vertex (4 B) */
typedef struct GridPlainVert {
    u8          normal[3];          /* +0x0 */
    u8          flag : 1;           /* +0x3 */
    u8          material : 7;
} GridPlainVert;

/* a "TR2" cell (0x770 B, vtable 0x4521a0) */
typedef struct GridNodeGeometryPlain {
    s32         base;               /* +0x000 */
    void      **vptr;               /* +0x004 */
    GridPlainVert verts[GRID_VERTS]; /* +0x008 */
    u8          pad48c[4];
    u16         qwc;                /* +0x490 a DMA REF tag: the heights' 0x2d qwords */
    u8          field_492;          /* +0x492 0 */
    u8          id;                 /* +0x493 0x30 (REF) */
    u32        *addr;               /* +0x494 head */
    u32         vif[2];             /* +0x498 */
    u32         head[2];            /* +0x4a0 NOP, UNPACK V4-16 */
    u16         heights[GRID_ROW * GRID_PLAIN_ROW]; /* +0x4a8 */
    u32         tail[8];            /* +0x750 NOPs, MSCNT, FLUSH */
} GridNodeGeometryPlain;

/* a vertex of a strip buffer (6 B) */
typedef struct StripVert {
    u16         x;                  /* +0x0 */
    u16         height;             /* +0x2 */
    u16         z;                  /* +0x4 */
} StripVert;

#if defined(__cplusplus) && defined(CURATED_STRIPBUF_CLASS)
struct StripBuf;
struct GridNode;
void  StripBuf_Begin(struct StripBuf *self, struct GridNode *owner, s32 unusedA, s32 unusedB);
#endif

/* a patch's strips as built (0x1198 B, in the scratchpad) */
typedef struct StripBuf {
    struct GridNode *owner;         /* +0x000 */
    u32         frame;              /* +0x004 */
    u32         stamp[GRID_VERTS];  /* +0x008 the frame each vertex was last added in */
    s16         vidx[GRID_VERTS];   /* +0x48c its place in verts[] then */
    StripVert   verts[STRIP_MAX_VERTS]; /* +0x6ce */
    u16         idx[STRIP_MAX_IDX]; /* +0xa64 the strips, by place */
    s32         nverts;             /* +0x1190 */
    s32         nidx;               /* +0x1194 */
#if defined(__cplusplus) && defined(CURATED_STRIPBUF_CLASS)
    /* the original's class: an inline constructor and the empty destructor 0x00133cd0 (compiled from
       GridNode_DeleteOnly; config/symbol_aliases.csv); Griddraw's two kept buffers are built by the static
       initializer 0x0044c8f0. Only Griddraw.cpp declares them (CURATED_STRIPBUF_CLASS) */
    StripBuf() { frame = (u32)-1; StripBuf_Begin(this, 0, 0, 0); }
    ~StripBuf();
#endif
} StripBuf;

extern u16   g_gridLevelError[0x100];           /* 0x00463cc0 a vertex level's error */
extern u8    g_gridErrorLevel[0x10000];         /* 0x00463ec0 an error's level */
extern StripBuf *g_stripBufA;                   /* 0x004047f0 (0x70000000, the scratchpad) */
extern StripBuf *g_stripBufB;                   /* 0x004047f8 (0x70001198) */
extern StripBuf *g_stripCur;                    /* 0x00478298 the one being added to */
extern u8   *g_gridSprSrc;                      /* 0x00478290 the cell's vertices in the
                                                   scratchpad (Griddraw.cpp) */

int   Segment_Intersect2D(float ax, float az, float adx, float adz, float bx, float bz,
                          float bdx, float bdz, float *sa, float *sb);  /* 0x0012b6d0 */
void  GridLevels_Build(void);                                           /* 0x0012b790 */
GridNodeGeometryBase *GridNodeGeometryBase_dtor(GridNodeGeometryBase *self, short flag);
GridNodeGeometryLOD *GridNodeGeometryLOD_dtor(GridNodeGeometryLOD *self, short flag);
GridNodeGeometryLOD *GridNodeGeometryLOD_ctor(GridNodeGeometryLOD *self, s64 file); /* 0x0012b9c0 */
GridNodeGeometryPlain *GridNodeGeometryPlain_dtor(GridNodeGeometryPlain *self, short flag);
GridNodeGeometryPlain *GridNodeGeometryPlain_ctor(GridNodeGeometryPlain *self,
                                                  s64 file);            /* 0x0012be20 */
void  StripBuf_Begin(StripBuf *self, struct GridNode *owner, s32 unusedA, s32 unusedB); /* 0x0012cbe0 */
void  StripBuf_Carry(s32 v);                                            /* 0x0012cce0 */

/* vertex (x, z) of the cell added to a strip (its place reused when it
   was added this frame) (inlined; z comes first, the index is z * 16 + z + x) */
static inline void StripBuf_Add(StripBuf *b, s32 z, s32 x)
{
    s32 v = z * 16 + z + x;

    if (b->stamp[v] < b->frame) {
        StripVert *sv;
        GridCellVert *src;

        sv = &b->verts[b->nverts];
        sv->x = x;
        src = (GridCellVert *)g_gridSprSrc;
        sv->height = src[v].height;
        sv->z = z;
        b->vidx[v] = b->nverts++;
        b->stamp[v] = b->frame;
    }
    b->idx[b->nidx++] = b->vidx[v];
}

/* vertex v of the cell added to a strip, the strip carried on in the
   second buffer when this one is full (inlined) */
static inline void StripBuf_Emit(StripBuf *b, s32 v)
{
    if (b->stamp[v] < b->frame) {
        /* 0x0047a6c0, guarded: set up by the first new vertex, after the stamp test */
        static s32 s_limit = STRIP_MAX_VERTS;
        StripVert *sv;
        GridCellVert *src;

        if (b->nverts == s_limit) {
            StripBuf_Carry(v);
            return;
        }
        sv = &b->verts[b->nverts];
        sv->x = v % GRID_ROW;
        src = (GridCellVert *)g_gridSprSrc;
        sv->height = src[v].height;
        sv->z = v / GRID_ROW;
        b->vidx[v] = b->nverts++;
        b->stamp[v] = b->frame;
    }
    b->idx[b->nidx++] = b->vidx[v];
}

#endif /* CURATED_GRIDBASE_H */
