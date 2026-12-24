/* soultree.h - SoultreeObject (TU soultree.cpp), the node of a soultree
 * model's transform hierarchy, for the curated TUs.
 *
 * A node keeps its matrix relative to its parent (local) and caches the
 * world matrix (local x parent's world; row vectors, rows 0-2 the axes,
 * row 3 the position). Changing a node marks its subtree's world matrices
 * stale and its ancestors dirty. SoultreeNode, used opaquely by other
 * headers, is this class.
 */
#ifndef CURATED_SOULTREE_H
#define CURATED_SOULTREE_H

#include "curated/physics_object.h"     /* SearchableObject, SearchPlacement, GameObject,
                                           Vec4, SoultreeNode */

typedef struct SoultreeNode SoultreeObject;

/* SoultreeObject (SearchableObject at +0, GameObject at +0x8 with vtable
   0x452f08; its own slots go through the vptr at +0x168, vtable 0x452f00,
   which shares that table 8 bytes earlier. 0x170 B.) */
struct SoultreeNode {
    SearchableObject search;        /* +0x000 field_2: the TypeRegistry id; flags bit 2:
                                       hidden (Hide/Show) */
    u8          pad04[4];
    GameObject  go;                 /* +0x008 field_28: the TypeRegistry id */
    char        name[0x48];         /* +0x038 found by FindByName (case-insensitive) */
    Vec4        local[4];           /* +0x080 relative to the parent */
    Vec4        world[4];           /* +0x0c0 cached while flags150 bit 0 is set */
    Vec4        center;             /* +0x100 the node's own box (STF_HAS_BOUNDS), local */
    Vec4        half;               /* +0x110 its half extents */
    Vec4        boundsCenter;       /* +0x120 the subtree's bounds, local (STF_TREE_BOUNDS) */
    Vec4        boundsHalf;         /* +0x130 */
    SoultreeObject *parent;         /* +0x140 */
    SoultreeObject *firstChild;     /* +0x144 */
    SoultreeObject *next;           /* +0x148 the next sibling */
    SoultreeObject *prev;           /* +0x14c the previous sibling */
    u8          flags150;           /* +0x150 STF_* */
    u8          flags151;           /* +0x151 bit 0 set by the ctor */
    u8          pad152[2];
    float       radius;             /* +0x154 |half| */
    float       boundsRadius;       /* +0x158 the subtree's */
    SearchPlacement *placement;     /* +0x15c where the tree is in a search space */
    s32         nodeCount;          /* +0x160 nodes Load read (the root's) */
    s32         field_164;          /* +0x164 */
    void      **vptr;               /* +0x168 */
    u8          pad16c[4];          /* Vec4 alignment */
};

/* flags150 bits */
#define STF_WORLD_VALID         0x01    /* world matches local and the parents */
#define STF_HIDDEN_SAVED        0x02    /* the hidden bit, kept while deactivated */
#define STF_HAS_BOUNDS          0x04    /* center/half/radius describe the node */
#define STF_REBOUND             0x08    /* the tree bounds are recomputed when dirty */
#define STF_SPHERE              0x10    /* the tree bounds are a sphere (else a box) */
#define STF_BOUNDS_VALID        0x20    /* center/half are current (else slot 0x88) */
#define STF_TREE_BOUNDS         0x40    /* boundsCenter/boundsHalf hold something */
#define STF_DIRTY               0x80    /* it or a descendant changed */

/* SoultreeObject slots through the vptr at +0x168 (byte offsets) */
#define ST_SLOT_DTOR            0x7c
#define ST_SLOT_LOAD            0x80    /* (stream) */
#define ST_SLOT_CREATE          0x84    /* (SoultreeObject **out): a new node of the kind */
#define ST_SLOT_UPDATE_BOUNDS   0x88    /* center/half; empty here */
#define ST_SLOT_UPDATE_TREE_BOUNDS 0x8c
#define ST_SLOT_RESET           0x90    /* identity local matrices, siblings and subtree */
#define ST_SLOT_CLONE           0x94    /* (src) */
#define ST_SLOT_COPY_TREE       0x98    /* (src, dst) */
#define ST_SLOT_ACTIVATE        0x9c    /* GameObject slot 6 through a thunk */
#define ST_SLOT_DEACTIVATE      0xa0    /* GameObject slot 4 through a thunk */

/* the view stamp: TerrainShadow.cpp bumps it each view and stamps the
   search cells it sees with it */
extern u16 g_viewStamp;                                 /* 0x00461260 (gp-0x7c90) */

/* a placement's search node stamped this view (inlined): the placement's
   +0x4 is its SearchNode, whose +0xa4 is the view stamp (search_node.h) */
static inline int SoultreePlacement_InView(const void *placement)
{
    return g_viewStamp == *(const u16 *)((const u8 *)((void *const *)placement)[1] + 0xa4);
}

/* node is placed in a search node seen this view: the null checks part of
   the user's own condition (they branch straight on), the stamp compare
   the inline's value (xor/sltiu, then tested) */
#define SoultreeNode_InView(node) \
    ((node) != NULL && (node)->placement != NULL && SoultreePlacement_InView((node)->placement))

void  SoultreeObject_UpdateSearch(SoultreeNode *self);                           /* 0x00168120 */

#endif /* CURATED_SOULTREE_H */
