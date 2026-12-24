/* search_node.h - SearchNode (TU SearchNode.cpp, 0x1a2630-0x1a384f), the
 * zones of the portal visibility, for the curated TUs.
 *
 * The world is split into nodes joined by portals. Each frame the node
 * the camera is in is updated: the screen rectangle it covers is the
 * whole view, and each portal seen (projected and clipped to what is
 * seen of its node) widens the rectangle of the node behind it, and so
 * on. A node seen gets the view-projection of its rectangle and a GS
 * scissor for it; its search methods find and draw what is in it.
 */
#ifndef CURATED_SEARCH_NODE_H
#define CURATED_SEARCH_NODE_H

#include "curated/quadtree.h"           /* SearchMethod, GameObject, ContainerList */
#include "curated/psx_render.h"         /* Camera, DmaTag, GifTag, Vec4 */

typedef struct Vec2 { float x, y; } Vec2;

struct SearchNode;

/* Portal (vtable 0x454140 : GameObject, 0xd0 B; TU Portal.cpp): a quad
   between two nodes */
typedef struct Portal {
    GameObject  base;               /* +0x00 */
    Vec4        corners[4];         /* +0x30 around the quad */
    Vec4        normal;             /* +0x70 (c1 - c0) x (c2 - c0), unit, w 0 */
    Vec4        edgeNormals[4];     /* +0x80 edge i x normal, unit (outward in the plane) */
    float       size;               /* +0xc0 the longer diagonal */
    u8          padc4[0xc];
} Portal;

/* a portal out of a node (0x14 B, Mem_AllocTemp) */
typedef struct SearchPortal {
    struct SearchPortal *next;      /* +0x00 */
    struct SearchNode *target;      /* +0x04 the node seen through it */
    Portal     *portal;             /* +0x08 */
    float       nearDist;           /* +0x0c the bounds of the last overlap (SearchPlacement) */
    float       farDist;            /* +0x10 FLT_MAX */
} SearchPortal;

/* the GS scissor a node's draws start with (0x60 B, 64-aligned): a REF
   tag to VIF code that unpacks a GIF tag and SCISSOR_1/2 into VU1 0x320
   and calls microprogram 0 */
typedef struct ScissorPacket {
    DmaTag      tag;                /* +0x00 REF, 5 qw */
    u32         vif[4];             /* +0x10 FLUSH, BASE 0, OFFSET 0, UNPACK V4-32 3 at 0x320 */
    GifTag      gif;                /* +0x20 1 loop, PACKED, A+D A+D, EOP */
    u64         scissor1;           /* +0x30 */
    u64         reg1;               /* +0x38 SCISSOR_1 */
    u64         scissor2;           /* +0x40 */
    u64         reg2;               /* +0x48 SCISSOR_2 */
    u32         vif2[4];            /* +0x50 MSCAL 0 */
} ScissorPacket;

/* SearchNode (vtable 0x4540c0 : GameObject, 0xb0 B) */
typedef struct SearchNode {
    GameObject  base;               /* +0x000 */
    SearchPortal *portals;          /* +0x030 */
    SearchMethod *method1;          /* +0x034 nodeSlot 1 */
    SearchMethod *method2;          /* +0x038 nodeSlot 2 */
    s32        *hidden;             /* +0x03c ids of nodes never seen through this one */
    s32         hiddenCount;        /* +0x040 */
    s32         showOutside;        /* +0x044 g_outsideNode is seen from it */
    s32         id;                 /* +0x048 */
    float       minX, maxX;         /* +0x04c the screen rectangle seen, -1 .. 1 */
    float       minY, maxY;         /* +0x054 */
    u8          pad5c[4];
    Vec4        proj[4];            /* +0x060 the view-projection of that rectangle */
    ScissorPacket *scissor;         /* +0x0a0 */
    u16         viewStamp;          /* +0x0a4 g_viewStamp when seen */
    u16         drawStamp;          /* +0x0a6 g_drawStamp when culled or drawn */
    u8          pada8[8];
} SearchNode;

struct SearchableObject;

/* where an object is held in a node besides its own, through a portal it
   overlaps (0x18 B, from the SearchPlacement pool) */
typedef struct SearchExtra {
    struct SearchExtra *next;       /* +0x00 */
    SearchNode *node;               /* +0x04 */
    SearchMethod *method;           /* +0x08 that node's method holding it */
    Portal     *portal;             /* +0x0c the portal it overlaps */
    float       dist;               /* +0x10 how far into it */
    u32         key;                /* +0x14 its key in method */
} SearchExtra;

/* where a searchable object is held (0x30 B; physics_object.h names it):
   its node and that node's method and key, and the extras */
struct SearchPlacement {
    SearchExtra *extra;             /* +0x00 */
    SearchNode *node;               /* +0x04 */
    SearchMethod *method;           /* +0x08 */
    GameObject *field_c;            /* +0x0c 0 */
    float       field_10;           /* +0x10 0 */
    u32         key;                /* +0x14 */
    u8          pad18[8];
    Vec4        pos;                /* +0x20 the center it was last placed at */
};
typedef struct SearchPlacement SearchPlacement;

/* an area search through the nodes a placement is in: its own node's
   methods, then its extras' nodes, and the outside node last when asked
   (0x40 B; the functions are inlines, a copy emitted in TerrainShadow.cpp) */
typedef struct NodeSearch {
    Vec4        center;             /* +0x00 the box */
    Vec4        half;               /* +0x10 */
    u32         mask;               /* +0x20 the methods searched: 1, 2 */
    SearchNode *node;               /* +0x24 being searched */
    SearchMethod *method;           /* +0x28 */
    SearchPlacement *start;         /* +0x2c */
    SearchExtra *cur;               /* +0x30 the record whose node is searched (start first:
                                       its leading fields are a record's) */
    Vec4       *outMin;             /* +0x34 the areas searched, when given */
    Vec4       *outMax;             /* +0x38 */
    s32         useOutside;         /* +0x3c */
} NodeSearch;

extern SearchPlacement *g_defaultPlacement;     /* 0x004985d8 searched from when none
                                                   is given */
extern u16  g_drawStamp;                        /* 0x00461264 (gp-0x7c8c) */
extern s32  g_searchNodeUpdated;                /* 0x00498590 zeroed by Update */
extern SearchNode *g_outsideNode;               /* 0x00498598 the environment, seen from
                                                   nodes with showOutside */
extern s32  g_drawPortals;                      /* 0x004985a0 portals drawn too */
extern s32  g_drawDepth;                        /* 0x004985a8 only nodes this deep drawn (0: all) */
#ifndef CURATED_SCREEN_QUAD_OWNER                 /* Portal.cpp defines it as Vec2 class objects */
extern Vec2 g_screenQuad[4];                    /* 0x00498640 the view, -1 .. 1 (Portal.cpp) */
#endif

SearchNode *SearchNode_ctor(SearchNode *self, int active);                      /* 0x001a2630 */
SearchNode *SearchNode_dtor(SearchNode *self, short flag);                      /* 0x001a2690 */
void  SearchNode_AddPortal(SearchNode *self, SearchNode *target, Portal *portal); /* 0x001a27a0 */
s32   SearchNode_SetMethod1(SearchNode *self, SearchMethod *m);                 /* 0x001a2810 */
s32   SearchNode_SetMethod2(SearchNode *self, SearchMethod *m);                 /* 0x001a2880 */
void  SearchNode_SetHidden(SearchNode *self, const s32 *ids, s32 count);        /* 0x001a28f0 */
SearchMethod *SearchNode_GetMethod(SearchNode *self, u32 mask);                 /* 0x001a2a40 */
s32   SearchNode_Update(SearchNode *self, SearchNode *filter);                  /* 0x001a2a80 */
s32   SearchNode_Render(SearchNode *self, SearchNode *filter);                  /* 0x001a2fd0 */
s32   SearchNode_Hides(SearchNode *self, s32 id);                               /* 0x001a36b0 */
void  SearchNode_ViewProjection(float l, float r, float b, float t, Vec4 *out); /* 0x001a3720 */

SearchPlacement *SearchPlacement_ctor(SearchPlacement *self);                   /* 0x001a4eb0 */
SearchPlacement *SearchPlacement_dtor(SearchPlacement *self, short flag);       /* 0x001a4f50 */
void  Search_Insert(SearchPlacement *p, struct SearchableObject *obj, void *space, s32 mode,
                    const Vec4 *a, const Vec4 *b, float f);                     /* 0x001a4ff0 */
void  Search_Update(SearchPlacement *p, struct SearchableObject *obj, const Vec4 *a,
                    const Vec4 *b, float f);                                    /* 0x001a5230 */
void  Search_Remove(SearchPlacement *p, struct SearchableObject *obj);          /* 0x001a58b0 */

NodeSearch *NodeSearch_Init(NodeSearch *self);                                 /* 0x001a87c0 */
int   NodeSearch_Begin(NodeSearch *self, SearchPlacement *from, u32 mask, const Vec4 *center,
                       const Vec4 *half, Vec4 *outMin, Vec4 *outMax,
                       s32 useOutside);                                         /* 0x001a8830 */
void *NodeSearch_Next(NodeSearch *self);                                        /* 0x001a88f0 */
void  NodeSearch_End(NodeSearch *self);                                         /* 0x001a8bb0 */

Portal *Portal_ctor(Portal *self, int active);                                  /* 0x001a5940 */
Portal *Portal_dtor(Portal *self, short flag);                                  /* 0x001a59c0 */
Portal *Portal_Setup(Portal *self, const Vec4 *corners);                        /* 0x001a5a20 */
int   Portal_Project(Portal *self, Vec2 *quad, Camera *cam);                    /* 0x001a5e50 */
int   Portal_Crossed(Portal *self, const Vec4 *from, const Vec4 *to, Vec4 *hit); /* 0x001a61a0 */
int   Portal_Overlap(Portal *self, const Vec4 *center, float radius, float *dist); /* 0x001a6750 */

/* the 2D points and quads (Vec2[4], clockwise; TU Quad2D.cpp) */
Vec2 *Vec2_Make(Vec2 *out, float x, float y);                                   /* 0x001a9890 */
Vec2 *Vec2_ctor(Vec2 *self);                                                    /* 0x001a98a0 */
int   Seg_Intersect(const Vec2 *a, const Vec2 *b, const Vec2 *c, const Vec2 *d,
                    Vec2 *out);                                                 /* 0x001a98b0 */
void  Quad_Set(Vec2 *dst, const Vec2 *src);                                     /* 0x001a99b0 */
void  Quad_SetFromVec4(Vec2 *dst, const Vec4 *src);                             /* 0x001a9a00 */
void  Quad_Assign(Vec2 *dst, const Vec2 *src);                                  /* 0x001a9a50 */
int   Quad_IsConvex(const Vec2 *q);                                             /* 0x001a9aa0 */
int   Quad_Clip(const Vec2 *clip, const Vec2 *quad, Vec2 *out);                 /* 0x001a9c20: 0 when
                                                                                   they miss */
void  Quad_Bound(Vec2 *out, const Vec2 *pts, s32 count);                        /* 0x001a9ed0 */
int   Quad_Contains(const Vec2 *q, Vec2 p);                                     /* 0x001aa030 */
void  Quad_Sort(Vec2 *q);                                                       /* 0x001aa120 */

#endif /* CURATED_SEARCH_NODE_H */
