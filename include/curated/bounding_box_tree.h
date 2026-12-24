/* bounding_box_tree.h - the box trees (TU BoundingBoxTree.cpp,
 * 0x1083c0-0x11a3df), for the curated TUs: the collision meshes' and ray
 * sets' bounding-box hierarchies, their building (split planes chosen by
 * the volumes of the two halves' boxes, 18 x 3 candidates) and the tests
 * run through them.
 *
 * A built tree is an array of BoxTreeNodes; a child index with bit 15 set
 * is a leaf (a BoxTreeTri, or a box of the input) instead of a node.
 */
#ifndef CURATED_BOUNDING_BOX_TREE_H
#define CURATED_BOUNDING_BOX_TREE_H

#include "curated/collision_object.h"  /* Vec4, CollisionHit */

/* a node of a built tree (0x24 B) */
typedef struct BoxTreeNode {
    float       volume;             /* +0x00 its box's (each side at least 0.01) */
    float       radius;             /* +0x04 |half| */
    u16         left;               /* +0x08 a node, or BOXTREE_LEAF | a leaf */
    u16         right;              /* +0x0a */
    float       center[3];          /* +0x0c */
    float       half[3];            /* +0x18 */
} BoxTreeNode;

#define BOXTREE_LEAF            0x8000

/* a triangle of a mesh tree (0x14 B) */
typedef struct BoxTreeTri {
    u16         v[3];               /* +0x00 vertex indices */
    u8          pad6[2];
    float       d;                  /* +0x08 the plane's distance term */
    s16         normal[3];          /* +0x0c x 32767 */
    u8          pad12[2];
} BoxTreeTri;

/* a triangle while a mesh tree is built (0x40 B) */
typedef struct BuildTri {
    u32         v[3];               /* +0x00 */
    u8          padc[4];
    Vec4        normal;             /* +0x10 */
    Vec4        centroid;           /* +0x20 */
    float       field_30;           /* +0x30 */
    float       d;                  /* +0x34 */
    u8          pad38[8];
} BuildTri;

/* a node while a box tree is built (0x40 B; a leaf's 0x30) */
typedef struct BoxNode {
    float       volume;             /* +0x00 -1: a leaf */
    float       radius;             /* +0x04 */
    u8          pad8[8];
    Vec4        center;             /* +0x10 a leaf's: its box's min */
    Vec4        half;               /* +0x20 a leaf's: its max */
    struct BoxNode *left;           /* +0x30 */
    struct BoxNode *right;          /* +0x34 */
    u8          pad38[8];
} BoxNode;

/* a built tree's arrays (a mesh collision object's at +0x1e4) */
typedef struct BoxTree {
    BoxTreeNode *nodes;             /* +0x00 node 0 is the root */
    BoxTreeTri  *tris;              /* +0x04 */
} BoxTree;

/* a box tree over nodes and leaves: the original's constructor (inlined; its
   arguments are read last to first, so tris is loaded before nodes) */
static inline void BoxTree_Init(BoxTree *t, BoxTreeNode *nodes, BoxTreeTri *tris)
{
    t->nodes = nodes;
    t->tris = tris;
}

/* the mesh a tree test runs on (0x14 B; a mesh collision object's at
   +0x1d0, just before its BoxTree) */
typedef struct BoxTreeMesh {
    void       *verts;              /* +0x00 float x, y, z, or packed s16 x, y, z (x
                                       g_meshVertScale / 32767) */
    void       *normals;            /* +0x04 per vertex, the same (packed: / 32767); NULL:
                                       the faces' only */
    s32         packed;             /* +0x08 */
    u16         root;               /* +0x0c the tree's root node */
    u8          pade[2];
    struct SoultreeNode *space;     /* +0x10 (a mesh collision object's) the node it is placed
                                       at */
} BoxTreeMesh;

/* a mesh's arrays as its file shares them (0x80 B, Mem_AllocTemp'd;
   DataAccess_SetOwner) */
typedef struct MeshShared {
    s32         field_0;            /* +0x00 0 */
    s32         type;               /* +0x04 COLLTYPE_* (the file's) */
    u16         vertCount;          /* +0x08 */
    u16         triCount;           /* +0x0a */
    BoxTreeNode *nodes;             /* +0x0c */
    BoxTreeTri  *tris;              /* +0x10 */
    void       *verts;              /* +0x14 */
    void       *normals;            /* +0x18 */
    s32         packed;             /* +0x1c */
    u16         root;               /* +0x20 */
    u8          pad22[0xe];
    Vec4        local[4];           /* +0x30 */
    s32         refs;               /* +0x70 the meshes sharing it */
    u8          pad74[0xc];
} MeshShared;

/* a mesh (COLLTYPE_SOULTREE; SoultreeCollisionObject, shape vtable
   0x460490, node vtable 0x460498, 0x200 B; TU SoultreeCollisionObject.cpp):
   a box tree of triangles (float or packed vertices) in local, placed by
   its node's matrix */
typedef struct MeshCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    Vec4        world[4];           /* +0x0d0 local x placement (rotation rows only) */
    Vec4        local[4];           /* +0x110 the file's frame */
    Vec4        placement[4];       /* +0x150 the node's matrix (SetMatrix) */
    Vec4        lastPlacement[4];   /* +0x190 the one before */
    BoxTreeMesh mesh;               /* +0x1d0 the box tree tests' mesh */
    BoxTree     tree;               /* +0x1e4 (copied for a test) */
    u16         vertCount;          /* +0x1ec */
    u16         triCount;           /* +0x1ee */
    float       radius;             /* +0x1f0 SetMesh's: the root box's */
    MeshShared *shared;             /* +0x1f4 */
    u8          pad1f8[8];
} MeshCollision;

/* SoultreeCollisionObject (TU SoultreeCollisionObject.cpp) */
CollisionObject *SoultreeCollisionObject_ctor(CollisionObject *self, int active); /* 0x0032e670 */
CollisionObject *SoultreeCollisionObject_dtor(CollisionObject *self, short flag); /* 0x0032e6e0 */
GameObject *SoultreeCollisionObject_SetFlags(CollisionObject *self, u32 flags); /* 0x0032e760 */
void  SoultreeCollisionObject_FreeHit(CollisionObject *self);                   /* 0x0032e770 */
int   SoultreeCollisionObject_Load(CollisionObject *self, struct SoultreeNode *model,
                                   const char *file);                           /* 0x0032e900 */
void  SoultreeCollisionObject_SetMesh(CollisionObject *self, const Vec4 *verts, const s32 *tris,
                                      s32 triCount, s32 vertCount);             /* 0x0032eb70 */
void  SoultreeCollisionObject_ResetHit(CollisionObject *self);                  /* 0x0032ee20 */
int   SoultreeCollisionObject_Collide(CollisionObject *self, CollisionObject *obj); /* 0x0032f150 */
int   SoultreeCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);     /* 0x00330030 */
int   SoultreeCollisionObject_Tick(CollisionObject *self, float dt);            /* 0x00330040 */
void  SoultreeCollisionObject_ResetMatrix(CollisionObject *self, const Vec4 *m); /* 0x003300e0 */
void  SoultreeCollisionObject_00330270(CollisionObject *self);                  /* 0x00330270 */
void  SoultreeCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m);  /* 0x003302b0 */
void  SoultreeCollisionObject_Place(CollisionObject *self);                     /* 0x00330420 */
void  SoultreeCollisionObject_SetPosition(CollisionObject *self, const Vec4 *p); /* 0x00330470 */
void  SoultreeCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half); /* 0x00330490 */
void  SoultreeCollisionObject_LoadCol(CollisionObject *self, struct SoultreeNode *space,
                                      s64 file);                                /* 0x00330720 */
void  SoultreeCollisionObject_Share(CollisionObject *self, struct SoultreeNode *space,
                                    MeshShared *shared);                        /* 0x00331300 */
s32   SoultreeCollisionObject_BoxHit(CollisionObject *self, CollisionObject *obj); /* 0x0032f1e0 */
void  SoultreeCollisionObject_Draw(CollisionObject *self, s32 depth, u8 mode);  /* 0x0032f230 */
void  SoultreeCollisionObject_ParseCol(CollisionObject *self, s64 file);        /* 0x00330850 */

/* a mesh's (and a hierarchy's) own record of its box tests (0x40 B) */
typedef struct MeshHit {
    Vec4        push;               /* +0x00 nudged out along itself by Collide */
    Vec4        normal;             /* +0x10 the results' sum, at length 1 */
    Vec4        field_20;           /* +0x20 */
    float       t;                  /* +0x30 1 */
    s32         count;              /* +0x34 */
    u8          pad38[8];
} MeshHit;

/* a packed vertex or vertex normal (6 B; x g_meshVertScale / 32767, or
   / 32767) */
typedef struct PackedVec3 {
    s16         x, y, z;
} PackedVec3;

/* a mesh's vertex arrays as a hierarchy's file shares them (0xc B: the
   start of its BoxTreeMesh) */
typedef struct MeshArrays {
    void       *verts;              /* +0x0 */
    void       *normals;            /* +0x4 */
    s32         packed;             /* +0x8 */
} MeshArrays;

/* a hierarchy's meshes as its file shares them (0x30 B, Mem_AllocTemp'd;
   DataAccess_SetOwner; field_0 and type as a MeshShared's): per mesh,
   its arrays */
typedef struct HierarchyShared {
    s32         field_0;            /* +0x00 1 */
    s32         type;               /* +0x04 COLLTYPE_HIERARCHY */
    s32         count;              /* +0x08 the meshes */
    s32        *vertCounts;         /* +0x0c */
    s32        *triCounts;          /* +0x10 */
    BoxTreeNode **nodes;            /* +0x14 */
    BoxTreeTri **tris;              /* +0x18 */
    MeshArrays *meshes;             /* +0x1c (new[]) */
    Vec4       *locals;             /* +0x20 [4 count] each one's frame */
    s32        *spaces;             /* +0x24 each one's node (its index in the model) */
    u16        *roots;              /* +0x28 */
    s32         refs;               /* +0x2c the hierarchies sharing it */
} HierarchyShared;

/* meshes (COLLTYPE_HIERARCHY; SoultreeHierarchyCollisionObject, shape
   vtable 0x460350, node vtable 0x460358, 0x1d0 B; TU
   SoultreeHierarchyCollisionObject.cpp): a .col's meshes, each placed at
   its node of the model, in one box; the others test against them one by
   one */
typedef struct MeshHierarchyCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    Vec4        boxCenter;          /* +0x0d0 the meshes' bounds, in its space */
    Vec4        boxHalf;            /* +0x0e0 */
    Vec4        lastBoxCenter;      /* +0x0f0 the ones before */
    Vec4        lastBoxHalf;        /* +0x100 */
    Vec4        lastWorld[4];       /* +0x110 */
    Vec4        world[4];           /* +0x150 its placement (SetMatrix) */
    Vec4        field_190;          /* +0x190 (s_origin) */
    Vec4        field_1a0;          /* +0x1a0 (s_origin) */
    s32         childCount;         /* +0x1b0 */
    s32        *childOn;            /* +0x1b4 per child: tested */
    s32        *field_1b8;          /* +0x1b8 per child (not set) */
    struct SoultreeNode *space;     /* +0x1bc the model's node it is placed at */
    MeshCollision **children;       /* +0x1c0 */
    HierarchyShared *shared;        /* +0x1c4 */
    u8          pad1c8[8];
} MeshHierarchyCollision;

/* SoultreeHierarchyCollisionObject (TU SoultreeHierarchyCollisionObject.cpp) */
CollisionObject *SoultreeHierarchyCollisionObject_ctor(CollisionObject *self, int active); /* 0x0032b620 */
CollisionObject *SoultreeHierarchyCollisionObject_dtor(CollisionObject *self, short flag); /* 0x0032b700 */
GameObject *SoultreeHierarchyCollisionObject_SetFlags(CollisionObject *self, u32 flags); /* 0x0032b780 */
void  SoultreeHierarchyCollisionObject_FreeHit(CollisionObject *self);          /* 0x0032b790 */
CollisionObject **SoultreeHierarchyCollisionObject_TakeMeshes(CollisionObject *self,
                                                              s32 *count);      /* 0x0032b9f0 */
PackedVec3 *PackedNormal_ctor(PackedVec3 *self);                                /* 0x0032c280 */
PackedVec3 *PackedVec3_ctor(PackedVec3 *self);                                  /* 0x0032c290 */
void  SoultreeHierarchyCollisionObject_ResetHit(CollisionObject *self);         /* 0x0032c2b0 */
int   SoultreeHierarchyCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b); /* 0x0032c410 */
int   SoultreeHierarchyCollisionObject_Tick(CollisionObject *self, float dt);   /* 0x0032c420 */
void  SoultreeHierarchyCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m); /* 0x0032c490 */
void  SoultreeHierarchyCollisionObject_Place(CollisionObject *self);            /* 0x0032c660 */
void  SoultreeHierarchyCollisionObject_GetBounds(CollisionObject *self, Vec4 *center,
                                                 Vec4 *half);                   /* 0x0032cdf0 */
void  SoultreeHierarchyCollisionObject_LoadCol(CollisionObject *self, struct SoultreeNode *space,
                                               s64 file);                       /* 0x0032d040 */
MeshArrays *MeshArrays_ctor(MeshArrays *self);                                  /* 0x0032d320 */
void  SoultreeHierarchyCollisionObject_Share(CollisionObject *self, struct SoultreeNode *space,
                                             HierarchyShared *shared);          /* 0x0032d560 */

/* g_collisionHit as the sphere walk fills it (one contact kept; a
   SphereCollisionObject's own record, 0xa0 B) */
typedef struct SphereHit {
    s32         max;                /* +0x00 3 (the sphere's); 0: none wanted */
    s32         count;              /* +0x04 0 or 1 */
    float       depth;              /* +0x08 the contact's distance from the triangle */
    u8          padc[0x14];
    Vec4        center;             /* +0x20 the sphere's (world; set on a hit) */
    Vec4        normals[3];         /* +0x30 the triangle's */
    Vec4        points[3];          /* +0x60 the sphere's center on the triangle */
    s32         done[3];            /* +0x90 moved to world space already */
    u8          pad9c[4];
} SphereHit;

/* a sphere (COLL_SPHERE; SphereCollisionObject, shape vtable 0x4603f0,
   node vtable 0x4603f8, 0x140 B; TU SphereCollisionObject.cpp) */
typedef struct SphereCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    Vec4        localCenter;        /* +0x0d0 in its space */
    Vec4        world[4];           /* +0x0e0 (SetMatrix) */
    float       radius;             /* +0x120 */
    float       radius2;            /* +0x124 */
    float       radiusScale;        /* +0x128 1: the bounds' */
    float       scale;              /* +0x12c 1: the bounds' */
    struct SoultreeNode *space;     /* +0x130 Update places it at this node (or none) */
    u8          pad134[0xc];
} SphereCollision;

CollisionObject *SphereCollisionObject_ctor(CollisionObject *self, int active); /* 0x0032d840 */
CollisionObject *SphereCollisionObject_dtor(CollisionObject *self, short flag); /* 0x0032d8b0 */
void  SphereCollisionObject_FreeHit(CollisionObject *self);                     /* 0x0032d930 */
GameObject *SphereCollisionObject_SetFlags(CollisionObject *self, u32 flags);   /* 0x0032d970 */
void  SphereCollisionObject_Set(CollisionObject *self, float radius, const Vec4 *center,
                                struct SoultreeNode *space);                    /* 0x0032d980 */
void  SphereCollisionObject_SetCenterRadius(CollisionObject *self, const Vec4 *center,
                                           const float *radius);                        /* 0x0032da90 */
void  SphereCollisionObject_ResetHit(CollisionObject *self);                    /* 0x0032dac0 */
int   SphereCollisionObject_Overlaps(CollisionObject *self, CollisionObject *obj); /* 0x0032db10 */
int   SphereCollisionObject_Collide(CollisionObject *self, CollisionObject *obj); /* 0x0032de80 */
int   SphereCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);       /* 0x0032e170 */
int   SphereCollisionObject_Tick(CollisionObject *self, float dt);              /* 0x0032e180 */
void  SphereCollisionObject_Update(CollisionObject *self);                      /* 0x0032e250 */
void  SphereCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m);    /* 0x0032e260 */
void  SphereCollisionObject_Place(CollisionObject *self);                       /* 0x0032e300 */
void  SphereCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half); /* 0x0032e370 */

/* segments (COLLTYPE_RAY; RayCollisionObject, shape vtable 0x460210, node
   vtable 0x460218, 0x130 B; TU RayCollisionObject.cpp): segments in a box
   tree, in the space of world */
typedef struct RayCollision {
    CollisionObject base;           /* +0x000 */
    u8          padC8[8];
    Vec4        world[4];           /* +0x0d0 its placement (SetMatrix) */
    u16         root;               /* +0x110 the tree's root, BOXTREE_LEAF | 0: no tree */
    u8          pad112[2];
    struct SoultreeNode *space;     /* +0x114 Update places it at this node */
    s32         segCount;           /* +0x118 */
    BoxTreeNode *nodes;             /* +0x11c or NULL: one segment */
    Vec4       *segs;               /* +0x120 [2 per leaf] each segment's ends */
    s32         normalMode;         /* +0x124 g_collNormalMode for its tests */
    u8          pad128[8];
} RayCollision;

/* RayCollisionObject (TU RayCollisionObject.cpp) */
CollisionObject *RayCollisionObject_ctor(CollisionObject *self, int active);    /* 0x00328730 */
CollisionObject *RayCollisionObject_dtor(CollisionObject *self, short flag);    /* 0x00328790 */
GameObject *RayCollisionObject_SetFlags(CollisionObject *self, u32 flags);      /* 0x00328810 */
void  RayCollisionObject_FreeHit(CollisionObject *self);                        /* 0x00328830 */
void  RayCollisionObject_SetSegments(CollisionObject *self, s32 count, const Vec4 *segs,
                                     s32 normalMode, struct SoultreeNode *space); /* 0x00328990 */
int   RayCollisionObject_Load(CollisionObject *self, struct SoultreeNode *model,
                              const char *file, s32 normalMode);                /* 0x00328d90 */
void  RayCollisionObject_ResetHit(CollisionObject *self);                       /* 0x00329190 */
int   RayCollisionObject_Collide(CollisionObject *self, CollisionObject *obj);  /* 0x00329440 */
int   RayCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b);          /* 0x00329de0 */
int   RayCollisionObject_Tick(CollisionObject *self, float dt);                 /* 0x00329df0 */
void  RayCollisionObject_Update(CollisionObject *self);                         /* 0x00329ea0 */
void  RayCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m);       /* 0x00329eb0 */
void  RayCollisionObject_Place(CollisionObject *self);                          /* 0x0032a080 */
void  RayCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half); /* 0x0032a0d0 */
void  RayCollisionObject_LoadCol(CollisionObject *self, struct SoultreeNode *space,
                                 s64 file);                                     /* 0x0032a480 */

extern BoxTreeMesh *g_boxTreeContext;           /* 0x004625d0 the mesh a test runs on (set
                                                   by the entry points) */
extern s32   g_collNormalMode;                  /* 0x00461d20 a mesh hit's normal when the
                                                   mesh has vertex normals: 0 the face's, 1
                                                   interpolated, else curved (the colliding
                                                   shape sets it) */
extern float g_meshVertScale;                   /* 0x00408608: 32767, packed vertices' scale */
/* g_collResults (0x00461d30, the shapes' results) is a V4 array: declared where it is used (v4.h) */
extern s32   g_collResultCount;                 /* 0x00462530 the shapes' result counters,
                                                   cleared with the hit */
extern s32   g_collResultUsed;                  /* 0x00462538 */

/* CollisionHit.flags */
#define HIT_FLAG_01             0x01    /* cleared by a mesh segment hit */
#define HIT_SMOOTHED            0x02    /* the normal is from the vertex normals */

/* the primitive tests (a box is center +- half) */
s32   Sphere_SegmentHit(const Vec4 *a, const Vec4 *b, const Vec4 *center, float r2,
                        float *unused);                                         /* 0x001083c0 */
s32   Box_BoxHit(const Vec4 *cA, const Vec4 *hA, Vec4 *cB, const Vec4 *hB,
                 const Vec4 *m);                                                /* 0x00108570: cB
                                                                                   moved by m */
s32   Box_BoxHitSpr(const Vec4 *cA, const Vec4 *hA, Vec4 *cB, const Vec4 *hB,
                    const Vec4 *m);                                             /* 0x00108cb0: R,
                                                                                   |R| in the
                                                                                   scratchpad */
s32   Box_SegmentHit(const Vec4 *center, const Vec4 *half, const Vec4 *a, const Vec4 *b,
                     const Vec4 *m);                                            /* 0x001093d0: a
                                                                                   to b by m into
                                                                                   the box's space */
s32   Box_SegmentHit2(const Vec4 *center, const Vec4 *half, const Vec4 *a, const Vec4 *b,
                      const Vec4 *m);                                           /* 0x00109750 */
s32   Box_SphereHit(const Vec4 *center, const Vec4 *half, const Vec4 *p, const Vec4 *m,
                    float radius, float r2);                                    /* 0x00109ad0 */
s32   Sphere_SphereHit(const Vec4 *a, const Vec4 *ma, const Vec4 *b, const Vec4 *mb, float ra,
                       float rb);                                               /* 0x00109cc0 */
s32   BBT_NodeLeafHit(u16 a, u16 b);                                            /* 0x0010adc0 */
s32   BBT_LeafLeafHit(u16 a, u16 b);                                            /* 0x0010b800 */
s32   BBT_TreeTreeWalk(u16 a, u16 b);                                           /* 0x0010c140 */
s32   BoxTree_TreeHit(u16 a, u16 b, const BoxTree *treeA, const BoxTree *treeB, const Vec4 *mA,
                      const Vec4 *mB, s32 mode, BoxTreeMesh *mesh);             /* 0x0010c3f0: a
                                                                                   segments' tree
                                                                                   against a mesh's */
s32   Box_BoxHitMats(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, Vec4 *cB, const Vec4 *hB,
                     const Vec4 *mB);                                           /* 0x0010c6f0 */
s32   BBT_SphereWalk(const Vec4 *p, u32 node, float radius, const BoxTree *tree, float r2,
                     const Vec4 *m, s32 record);                                /* 0x0010c7e0 */
s32   BoxTree_SphereHit(const Vec4 *p, u32 node, const BoxTree *tree, const Vec4 *m,
                        BoxTreeMesh *mesh, s32 record, float radius, float r2); /* 0x0010e6d0 */
s32   BBT_SphereSegsWalk(const Vec4 *p, u16 node, float radius, const BoxTree *tree,
                         float r2, const Vec4 *m, void *unused);                /* 0x0010e6e0 */
s32   BBT_BoxMeshWalk(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, u32 node,
                      const BoxTree *tree, const Vec4 *mB);                     /* 0x0010e8a0 */
s32   BoxTree_BoxMeshHit(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, u32 node,
                         const BoxTree *tree, const Vec4 *mB, BoxTreeMesh *mesh); /* 0x0010f4f0 */
s32   BBT_BoxSegsWalk(const Vec4 *cA, const Vec4 *hA, const Vec4 *mA, u16 node,
                      const BoxTree *tree, const Vec4 *mB);                     /* 0x0010f500 */
s32   Box_CapsuleHit(const Vec4 *center, const Vec4 *half, const Vec4 *seg, const Vec4 *m,
                     float radius, float unused);                               /* 0x00109dc0: seg
                                                                                   by the inverse
                                                                                   of m */
s32   BBT_CapsuleWalk(const Vec4 *seg, u32 node, float radius, const BoxTree *tree,
                      float unused, const Vec4 *m);                             /* 0x0010f7f0 */
s32   BoxTree_CapsuleHit(const Vec4 *seg, u32 node, const BoxTree *tree, const Vec4 *m,
                         BoxTreeMesh *mesh, float radius, float unused);        /* 0x001118e0 */
s32   BBT_SegmentWalk(const Vec4 *seg, u32 node, const BoxTree *tree, const Vec4 *m); /* 0x001118f0 */
s32   BoxTree_SegmentHit(const Vec4 *seg, u32 node, const BoxTree *tree, const Vec4 *m,
                         BoxTreeMesh *mesh);                                    /* 0x00112290 */
/* BBT_SegmentTri's by-value vectors: a 128-bit view, so that the callee copies
   each into its frame as one quadword (a plain Vec4 is copied by words) */
typedef unsigned int BBT_Q __attribute__((mode(TI)));
typedef union VecU {
    BBT_Q       q;
    float       f[4];
} VecU;

s32   BBT_SegmentTri(float len, const BoxTreeTri *tri, VecU dir, VecU origin, Vec4 *point,
                     Vec4 *normal, float *t);                                   /* 0x001122a0 */
s32   BBT_RaysWalk(RaysCollision *rays, u32 node, const BoxTree *tree, CollisionHit *out,
                   s32 a4, const s32 *live);                                    /* 0x001148c0 */
s32   BoxTree_RaysHit(CollisionObject *rays, u32 node, const BoxTree *tree, BoxTreeMesh *mesh,
                      CollisionHit *out, s32 a5);                               /* 0x00117830 */

/* the building */
s32   BBT_PartitionTris(float split, BuildTri *tris, BuildTri *left, BuildTri *right, s32 count,
                        s32 *nl, s32 *nr, s32 axis);                            /* 0x00117850 */
s32   BBT_PartitionBoxes(const Vec4 *boxes, float split, const Vec4 *centers, Vec4 *leftBoxes,
                         Vec4 *rightBoxes, Vec4 *leftCenters, Vec4 *rightCenters, s32 count,
                         s32 *nl, s32 *nr, s32 axis);                           /* 0x00117af0 */
void  BBT_PointBounds(const Vec4 *pts, s32 n, Vec4 *center, Vec4 *half, float *volume,
                      float *radius, const Vec4 *m);                            /* 0x00117cf0 */
void  BBT_TriBounds(const BuildTri *tris, s32 n, const Vec4 *verts, Vec4 *center, Vec4 *half,
                    float *volume, float *radius, const Vec4 *m);               /* 0x00118020 */
float BBT_TriCost(const BuildTri *tris, const Vec4 *verts, s32 n);              /* 0x00118390 */
float BBT_PointCost(const Vec4 *pts, s32 n);                                    /* 0x001183e0 */
void  BBT_ChooseSplitTris(BuildTri *tris, s32 count, const Vec4 *verts, float *split,
                          s32 *axisOut);                                        /* 0x00118420 */
void  BBT_ChooseSplitBoxes(const Vec4 *boxes, const Vec4 *centers, s32 count, float *split,
                           s32 *axisOut);                                       /* 0x00118a10 */
void  BBT_BuildBoxNode(BoxNode *node, s32 *nodes, s32 *leaves, Vec4 *boxes, Vec4 *centers,
                       s32 count);                                              /* 0x001190a0 */
void  BBT_BuildBoxes(BoxNode *root, s32 *nodes, s32 *leaves, const Vec4 *m, Vec4 *boxes,
                     s32 count);                                                /* 0x00119460 */
void  BBT_FreeBoxNode(BoxNode *node);                                           /* 0x00119670 */
void  BBT_FlattenBoxes(BoxTreeNode *out, BoxNode *node, s32 *next, s32 *leaf);  /* 0x001196c0 */
void  BBT_CollectBoxes(Vec4 *out, BoxNode *node, s32 *count);                   /* 0x001198a0 */
void  BBT_BuildTriNode(BoxTreeNode *nodes, BuildTri *tris, s32 count, const Vec4 *verts,
                       s32 first, s32 *next);                                   /* 0x00119940 */
void  BBT_BuildMesh(BoxTreeNode **outNodes, BoxTreeTri **outTris, Vec4 *frame, Vec4 *verts,
                    const s32 *tris, s32 triCount, s32 vertCount);              /* 0x00119ec0 */
BoxTreeTri *BoxTreeTri_ctor(BoxTreeTri *self);                                  /* 0x0011a3a0 */
BoxTreeNode *BoxTreeNode_ctor(BoxTreeNode *self);                               /* 0x0011a3b0 */
Vec4 *Vec4_ctor(Vec4 *self);                                                    /* 0x0011a3d0 */

#endif /* CURATED_BOUNDING_BOX_TREE_H */
