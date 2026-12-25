/* quadtree.h - QuadTree (TU Quadtree.cpp, a SearchMethod), its nodes and
 * VisibilityQuadTree, for the curated TUs.
 *
 * The scene's QuadTree spans x/z in integer cells (the root covers
 * 0..0x8000). An object is placed by a key (see QuadTree_KeyForBox): the
 * level it lives at, which of the four cells around its corner it covers,
 * and that corner. Each node keeps the height range of what it holds, so
 * a node can be tested against the view frustum as a box. A search stamps
 * each object it finds and collects it into a result buffer.
 */
#ifndef CURATED_QUADTREE_H
#define CURATED_QUADTREE_H

#include "curated/game_object.h"        /* types, NULL, ContainerList */

#ifndef CURATED_VEC4_DEFINED
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#include "curated/vec4_arg.h"
#endif

typedef struct NodePool NodePool;       /* fixed-size element pool (psx_render.h) */

/* four objects of a node, from the tree's item pool (0x14 B) */
typedef struct QuadItems {
    struct QuadItems *next;         /* +0x00 */
    void       *objs[4];            /* +0x04 NULL: free */
} QuadItems;

/* QuadTreeNode (0x14 B, 0x24 B once it has children; vptr at +0x10,
   QuadTreeNode 0x452d50) */
typedef struct QuadTreeNode {
    struct QuadTreeNode **children; /* +0x00 4 entries (bit 1: high x, bit 0: high z), or NULL;
                                       they follow the node at +0x14 */
    QuadItems  *items;              /* +0x04 */
    float       centerY;            /* +0x08 the height range of its contents */
    float       halfY;              /* +0x0c -FLT_MAX: empty */
    void      **vptr;               /* +0x10 */
} QuadTreeNode;

/* a record of an area search's node list, from the tree's result pool
   (8 B) */
typedef struct QuadResult {
    struct QuadResult *next;        /* +0x00 */
    QuadTreeNode *node;             /* +0x04 a node holding items */
} QuadResult;

/* QuadTreeNode vtable slots (byte offsets) */
#define QTN_SLOT_DTOR           0x08    /* 0 */
#define QTN_SLOT_BUILD_LIST     0x0c    /* 1 (vx, vz, tail, x0, z0, size): far to near records */
#define QTN_SLOT_ADD_ALL        0x10    /* 2 (vx, vz, x0, z0, size): the whole subtree */

/* SearchMethod (vtable 0x454070 : BaseObject, 0x30 B; TU SearchMethod.cpp):
   the base of the spatial searches (QuadTree). Collect keeps the drawable
   objects of a search's results (SearchableObject pointers; bit 1 marks
   an entry that is not one, bit 0 is masked off), Render draws them. */
typedef struct SearchMethod {
    s64         refCount;           /* +0x000 BaseObject */
    void      **vptr;               /* +0x008 */
    u8          pad0c[4];
    s32         field_10;           /* +0x010 */
    u16         searchStamp;        /* +0x014 */
    u8          flags;              /* +0x016 */
    u8          pad17;
    ContainerList drawList;         /* +0x018 GameObject *, 30 at first */
    u8          soultreeType;       /* +0x02c TypeRegistry id of "SoultreeObject" */
    u8          searchableType;     /* +0x02d ... of "SearchableGameObject" */
    u8          pad2e[2];
} SearchMethod;

/* SearchMethod vtable slots (byte offsets; pure in SearchMethod, QuadTree's) */
#define SM_SLOT_KEY_POINT       0x18    /* 4 (center, 0): a point's key */
#define SM_SLOT_KEY_BOX         0x20    /* 6 (center, half, ...): a box's key, 0 outside */
#define SM_SLOT_INSERT          0x24    /* 7 (obj, key, center, half) */
#define SM_SLOT_UPDATE          0x28    /* 8 (obj, key, center, half): same key, new extent */
#define SM_SLOT_REMOVE          0x2c    /* 9 (obj, key) */
#define SM_SLOT_END_SEARCH      0x40    /* 14 */
#define SM_SLOT_CULL            0x44    /* 15: the search and Collect */
#define SM_SLOT_DRAW            0x48    /* 16: Render */

SearchMethod *SearchMethod_ctor(SearchMethod *self);                            /* 0x001a20c0 */
SearchMethod *SearchMethod_dtor(SearchMethod *self, short flag);                /* 0x001a2160 */
void  SearchMethod_Collect(SearchMethod *self, void **results, s32 *count);     /* 0x001a21e0 */
void  SearchMethod_Render(SearchMethod *self, void **results, s32 count);       /* 0x001a2390 */

/* SearchList (vtable 0x4543e0 : SearchMethod, 0x50 B; TU SearchList.cpp):
   a search with no space to it, every object found. The objects sit in
   blocks of blockSize slots; a key is the address of an object's slot.
   A removed slot holds the next free one (or 0) with bit 1 set, and is
   handed out again first. */
typedef struct SearchList {
    SearchMethod base;              /* +0x00 */
    s32         blockSize;          /* +0x30 slots per block */
    s32         blockCount;         /* +0x34 */
    s32         lastUsed;           /* +0x38 slots taken in the last block (blockSize at first) */
    void     ***blocks;             /* +0x3c */
    void      **freeSlot;           /* +0x40 the last removed slot */
    s32         curBlock;           /* +0x44 NextObject's place */
    s32         curIndex;           /* +0x48 */
    u8          pad4c[4];
} SearchList;

SearchList *SearchList_ctor(SearchList *self, s32 blockSize);                    /* 0x001abae0 */

/* QuadTree (vtable 0x452d70 : SearchMethod 0x454070 : BaseObject, 0x8c0 B;
   its first 0x30 B are the SearchMethod's) */
typedef struct QuadTree {
    s64         refCount;           /* +0x000 BaseObject */
    void      **vptr;               /* +0x008 */
    u8          pad0c[4];
    s32         field_10;           /* +0x010 SearchMethod */
    u16         searchStamp;        /* +0x014 bumped per search; found objects get it */
    u8          flags;              /* +0x016 bit0: a search's results are held */
    u8          pad17;
    ContainerList drawList;         /* +0x018 SearchMethod: what Collect keeps */
    u8          typeA;              /* +0x02c SearchMethod: TypeRegistry ids */
    u8          typeB;              /* +0x02d */
    u8          pad2e[2];
    float       minX;               /* +0x030 */
    float       maxX;               /* +0x034 */
    float       minZ;               /* +0x038 */
    float       maxZ;               /* +0x03c */
    u8          pad40[8];
    float       sizeX;              /* +0x048 */
    float       sizeZ;              /* +0x04c */
    u8          pad50[4];
    s32         depth;              /* +0x054 the deepest level */
    s32         minCellCells;       /* +0x058 cell size at that level */
    float       scale;              /* +0x05c cells per world unit */
    s32         levelSize[12];      /* +0x060 cell size per level (0x4000, 0x2000, ...) */
    u8          pad90[4];
    QuadTreeNode *root;             /* +0x094 */
    NodePool   *itemPool;           /* +0x098 QuadItems */
    NodePool   *resultPool;         /* +0x09c QuadResults */
    u8          flagsA0;            /* +0x0a0 bit0: being destroyed */
    u8          padA1[3];
    QuadResult *areaHead;           /* +0x0a4 the held area search's nodes */
    QuadResult *areaCursor;         /* +0x0a8 NextObject's place in them */
    s32         areaIndex;          /* +0x0ac the slot in areaItems */
    QuadItems  *areaItems;          /* +0x0b0 the item block being read */
    s32         field_b4;           /* +0x0b4 cleared only */
    u8          padB8[0x7d0];
    s32         nodeCount;          /* +0x888 */
    s32         field_88c;          /* +0x88c -1 */
    s32         objectCount;        /* +0x890 the default result capacity */
    s32         ownCapacity;        /* +0x894 size of ownBuffer */
    void      **results;            /* +0x898 the buffer being filled */
    void      **ownBuffer;          /* +0x89c */
    s32         resultCount;        /* +0x8a0 */
    s32         resultCapacity;     /* +0x8a4 */
    s32         areaRect[4];        /* +0x8a8 the held area search's cells (lo x, lo z, hi x,
                                       hi z); 0x80000000 after a search ends */
    float       minCell;            /* +0x8b8 world size of the deepest cells */
    u8          pad8bc[4];
} QuadTree;

/* QuadTree vtable slots (byte offsets) */
#define QT_SLOT_RESTART         0x3c    /* 13: NextObject starts over */
#define QT_SLOT_END_SEARCH      0x40    /* 14: releases the last search's held results */
#define QT_SLOT_CREATE_NODE     0x4c    /* 17 */

/* VisibilityQuadTree (vtable 0x4531c0 : QuadTree, 0x8c8 B) */
typedef struct VisibilityQuadTree {
    QuadTree    base;               /* +0x000 */
    s32         searchCapacity;     /* +0x8c0 results per frame (the game sets 5000) */
    u8          pad8c4[4];
} VisibilityQuadTree;

extern QuadTree *g_quadtreeCtx;                 /* 0x00489020: the tree being worked on */
extern float g_quadtreeCellSize;                /* 0x00489028: world units per cell */
extern VisibilityQuadTree *g_visibilityQuadTree; /* 0x0048a1f8 */

VisibilityQuadTree *VisibilityQuadTree_ctor(VisibilityQuadTree *self);          /* 0x0016dcd0 */
VisibilityQuadTree *VisibilityQuadTree_Init(VisibilityQuadTree *self, float minX, float minY,
                                            float minZ, float maxX, float maxY, float maxZ,
                                            float minCell);                     /* 0x0016dda0 */
void  VisibilityQuadTree_SetSearchCapacity(VisibilityQuadTree *self, s32 capacity); /* 0x0016de20 */

#endif /* CURATED_QUADTREE_H */
