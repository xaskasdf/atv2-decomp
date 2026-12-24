/* VisibilityQuadTree.cpp - curated reconstruction of TU
 * "VisibilityQuadTree.cpp" (0x16dcd0-0x16f0bf, asserts at 0x420420):
 * VisibilityQuadTree (vtable 0x4531c0 : QuadTree), the scene's quadtree
 * searched from the camera. Each frame it walks the tree back to front
 * (farthest quadrant first), keeps the nodes whose box is in the view
 * frustum and collects their objects for drawing. VisibilityQuadTreeNode
 * (vtable 0x4531a0) only overrides the dtor. The TU ends with two inline
 * culling helpers emitted here (other TUs call these copies). The
 * ContainerList copy before 0x16dcd0 closes the previous TU; AgeManager.cpp
 * follows at 0x16f0c0.
 *
 * The readable modules AgeManager.c.gen (0x16dcd0-0x16e0a0) and
 * TriggerObject.c.gen (the rest) hold this TU; slots 15 and 16 (0x16edb0,
 * 0x16eda0) are missing from the catalog. Checked against the disassembly;
 * the VU0 matrix and clip code is written as plain float math.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/quadtree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vu0_clip.h"           /* Vu0_BoxOutside, Vu0_BoxClip */
#include "curated/psx_render.h"                /* g_renderer */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a210 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a220 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x0048a230 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x0048a240 (not used) */

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern void *Mem_AllocTemp(u32 size, const char *file, int line);               /* FUN_00103c20 */
extern void  Mem_Free(void *ptr, const char *file, int line);                   /* FUN_00103df0 */

/* QuadTree (SearchMethod's are in quadtree.h) */
/* Quadtree.cpp */
extern QuadTree *QuadTree_dtor(QuadTree *self, short flag);                     /* 0x00161b00 */
extern void QuadTree_Reset(QuadTree *self);                                     /* 0x00161800 */
extern void QuadTree_Init(QuadTree *self, float minX, float minZ, float maxX, float maxZ,
                          float minCell);                                      /* 0x001618f0 */
extern void QuadTree_AddItems(QuadTree *self, QuadItems *items, s32 tag);       /* 0x00164010: those
                                                                                   not stamped yet */
extern QuadTreeNode *QuadTreeNode_ctor(QuadTreeNode *self);                     /* 0x00162800 */
extern QuadTreeNode *QuadTreeNode_dtor(QuadTreeNode *self, short flag);         /* 0x00162840 */


extern void *g_culler;                          /* 0x00404dd8: `this` of the culling inlines */

/* the camera fields used here */
#define CAM_PLANES(c)           ((const void *)((u8 *)(c) + 0x100))
#define CAM_X(c)                (*(float *)((u8 *)(c) + 0x180))
#define CAM_Z(c)                (*(float *)((u8 *)(c) + 0x188))
#define CAM_WIDTH(c)            (*(u32 *)((u8 *)(c) + 0x1f8))
#define CAM_HEIGHT(c)           (*(u32 *)((u8 *)(c) + 0x1fc))

int  Culler_TestBox(void *self, const void *planes, const Vec4 *center, const Vec4 *half,
                    s32 *partial);
void VisibilityQuadTree_Traverse(QuadTreeNode *node, s32 vx, s32 vz, s32 x0, s32 z0, s32 size,
                                 void *camera);
QuadTreeNode *VisibilityQuadTreeNode_ctor(QuadTreeNode *self);

static const char kFile[] = "VisibilityQuadTree.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
VisibilityQuadTree * g_visibilityQuadTree;          /* 0x0048a1f8 */

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0016dcd0 (84 B) VisibilityQuadTree::VisibilityQuadTree (QuadTree's
   ctor is inlined); it becomes g_visibilityQuadTree */
VisibilityQuadTree *VisibilityQuadTree_ctor(VisibilityQuadTree *self)
{
    SearchMethod_ctor((SearchMethod *)&self->base);
    self->base.vptr = QuadTree_vtable;                  /* QuadTree */
    self->base.vptr = VisibilityQuadTree_vtable;
    g_visibilityQuadTree = self;
    self->base.nodeCount = 0;
    self->base.root = NULL;
    self->searchCapacity = 0;
    return self;
}

/* 0x0016dd30 (104 B) VisibilityQuadTree::~VisibilityQuadTree (vtable
   slot 0) */
VisibilityQuadTree *VisibilityQuadTree_dtor(VisibilityQuadTree *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = VisibilityQuadTree_vtable;
        g_visibilityQuadTree = NULL;
        QuadTree_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016dda0 (128 B) the scene box; the tree is flat in y, so minY and
   maxY are dropped */
VisibilityQuadTree *VisibilityQuadTree_Init(VisibilityQuadTree *self, float minX, float minY,
                                            float minZ, float maxX, float maxY, float maxZ,
                                            float minCell)
{
    QuadTree_Reset(&self->base);
    QuadTree_Init(&self->base, minX, minZ, maxX, maxZ, minCell);
    return self;
}

/* 0x0016de20 (8 B) */
void VisibilityQuadTree_SetSearchCapacity(VisibilityQuadTree *self, s32 capacity)
{
    self->searchCapacity = capacity;
}

/* 0x0016de30 (56 B) vtable slot 17: QuadTree's node factory */
QuadTreeNode *VisibilityQuadTree_CreateNode(VisibilityQuadTree *self)
{
    void *mem = Mem_New(sizeof(QuadTreeNode), kFile, 91);

    {
        QuadTreeNode *g_ = (QuadTreeNode *)mem;

        if (mem != NULL)
            g_ = VisibilityQuadTreeNode_ctor((QuadTreeNode *)mem);
        return g_;
    }
}

/* 0x0016de70 (52 B) VisibilityQuadTreeNode::VisibilityQuadTreeNode */
QuadTreeNode *VisibilityQuadTreeNode_ctor(QuadTreeNode *self)
{
    QuadTreeNode_ctor(self);
    self->vptr = VisibilityQuadTreeNode_vtable;
    return self;
}

/* 0x0016deb0 (496 B) finds what is visible from camera at (x, z). Results
   go to buffer (capacity *count), or, when results is given, to the own
   buffer (capacity *count, or objectCount for 0; *results gets it).
   *count becomes the number found. 0 without a buffer or count. */
int VisibilityQuadTree_Search(VisibilityQuadTree *self, void *camera, s32 *count,
                              void ***results, void **buffer, float x, float z)
{
    s32 ix, iz;

    if (results == NULL && buffer == NULL)
        return 0;
    if (count == NULL)
        return 0;
    if (self->base.flags & 1)
        VIRTUAL_CALL(&(self)->base, vptr, QT_SLOT_END_SEARCH, void (*)(QuadTree *))(&self->base);
    self->base.searchStamp++;
    if (results != NULL) {
        if (self->base.ownCapacity < self->base.objectCount) {
            if (self->base.ownBuffer != NULL)
                Mem_Free(self->base.ownBuffer, kFile, 499);
            self->base.ownBuffer = NULL;
        }
        if (*count == 0)
            self->base.resultCapacity = self->base.objectCount;
        else
            self->base.resultCapacity = *count;
        if (self->base.ownBuffer == NULL) {
            self->base.ownBuffer = (void **)Mem_AllocTemp(self->base.resultCapacity << 2, kFile,
                                                          511);
            self->base.ownCapacity = self->base.resultCapacity;
        }
        self->base.resultCount = 0;
        self->base.results = self->base.ownBuffer;
        *results = self->base.results;
        BIT_OF(self->base.flags, 0, 0) = 1;
    } else if (buffer != NULL) {
        self->base.resultCapacity = *count;
        self->base.results = buffer;
        BIT_OF(self->base.flags, 0, 0) = 0;
    }
    g_quadtreeCtx = &self->base;
    x -= self->base.minX;
    z -= self->base.minZ;
    ix = (s32)(x * self->base.scale);
    iz = (s32)(z * self->base.scale);
    if (self->base.root != NULL)
        VisibilityQuadTree_Traverse(self->base.root, ix, iz, 0, 0, 0x4000, camera);
    *count = self->base.resultCount;
    return 1;
}

/* one child of a traversal step (repeated sixteen times in the binary):
   whole subtrees in view are added at once, partly visible ones walked */
static inline void VisitChild(QuadTreeNode *node, s32 i, s32 vx, s32 vz, s32 ox, s32 oz, s32 half,
                       float cx, float cz, Vec4 *center, Vec4 *extent, s32 *partial,
                       void *camera)
{
    QuadTreeNode *child = node->children[i];

    if (child == NULL)
        return;
    center->y = child->centerY;
    extent->y = node->children[i]->halfY;
    center->x = cx;
    center->z = cz;
    if (!Culler_TestBox(g_culler, CAM_PLANES(camera), center, extent, partial))
        return;
    if (!(*partial != 0))
        VIRTUAL_CALL(node->children[i], vptr, QTN_SLOT_ADD_ALL, void (*)(QuadTreeNode *, s32, s32, s32, s32, s32))(node->children[i], vx, vz, ox, oz,
                                                            half);
    else
        VisibilityQuadTree_Traverse(node->children[i], vx, vz, ox, oz, half, camera);
}

/* 0x0016e0a0 (3328 B) adds node's own objects, then visits the children
   farthest from the viewer cell (vx, vz) first: the far quadrant, its two
   neighbours, the near one. The node spans x0 .. x0 + 2 size. */
void VisibilityQuadTree_Traverse(QuadTreeNode *node, s32 vx, s32 vz, s32 x0, s32 z0, s32 size,
                                 void *camera)
{
    s32   xm = x0 + size;
    s32   zm = z0 + size;
    void *cam = camera;
    s32   half = size >> 1;
    float wx = g_quadtreeCtx->minX + (float)xm * g_quadtreeCellSize;
    float wz = g_quadtreeCtx->minZ + (float)zm * g_quadtreeCellSize;
    float h = (float)half * g_quadtreeCellSize;
    Vec4  center, extent;
    s32   partial;

    Vec4_Default(&center);
    Vec4_Default(&extent);
    extent.x = h;
    extent.z = h;
    QuadTree_AddItems(g_quadtreeCtx, node->items, 1);
    if (node->children == NULL)
        return;
    if (!(vx < xm)) {
        if (!(vz < zm)) {
            VisitChild(node, 0, vx, vz, x0, z0, half, wx - h, wz - h, &center, &extent, &partial, cam);
            VisitChild(node, 1, vx, vz, x0, zm, half, wx - h, wz + h, &center, &extent, &partial, cam);
            VisitChild(node, 2, vx, vz, xm, z0, half, wx + h, wz - h, &center, &extent, &partial, cam);
            VisitChild(node, 3, vx, vz, xm, zm, half, wx + h, wz + h, &center, &extent, &partial, cam);
        } else {
            VisitChild(node, 1, vx, vz, x0, zm, half, wx - h, wz + h, &center, &extent, &partial, cam);
            VisitChild(node, 0, vx, vz, x0, z0, half, wx - h, wz - h, &center, &extent, &partial, cam);
            VisitChild(node, 3, vx, vz, xm, zm, half, wx + h, wz + h, &center, &extent, &partial, cam);
            VisitChild(node, 2, vx, vz, xm, z0, half, wx + h, wz - h, &center, &extent, &partial, cam);
        }
    } else {
        if (!(vz < zm)) {
            VisitChild(node, 2, vx, vz, xm, z0, half, wx + h, wz - h, &center, &extent, &partial, cam);
            VisitChild(node, 3, vx, vz, xm, zm, half, wx + h, wz + h, &center, &extent, &partial, cam);
            VisitChild(node, 0, vx, vz, x0, z0, half, wx - h, wz - h, &center, &extent, &partial, cam);
            VisitChild(node, 1, vx, vz, x0, zm, half, wx - h, wz + h, &center, &extent, &partial, cam);
        } else {
            VisitChild(node, 3, vx, vz, xm, zm, half, wx + h, wz + h, &center, &extent, &partial, cam);
            VisitChild(node, 2, vx, vz, xm, z0, half, wx + h, wz - h, &center, &extent, &partial, cam);
            VisitChild(node, 1, vx, vz, x0, zm, half, wx - h, wz + h, &center, &extent, &partial, cam);
            VisitChild(node, 0, vx, vz, x0, z0, half, wx - h, wz - h, &center, &extent, &partial, cam);
        }
    }
}

/* 0x0016eda0 (12 B, missing from the catalog) vtable slot 16: draws what
   Cull collected */
void VisibilityQuadTree_Render(VisibilityQuadTree *self)
{
    SearchMethod_Render((SearchMethod *)&self->base, self->base.results, self->base.resultCount);
}

/* 0x0016edb0 (144 B, missing from the catalog) vtable slot 15: searches
   from the camera (up to searchCapacity results) and collects the
   drawable ones */
void VisibilityQuadTree_Cull(VisibilityQuadTree *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x0048a200, guarded */
    void     **results;
    s32        count;
    void      *camera;

    (void)s_unused;
    VIRTUAL_CALL(&(self)->base, vptr, QT_SLOT_END_SEARCH, void (*)(QuadTree *))(&self->base);
    camera = g_renderer->camera;
    count = self->searchCapacity;
    VisibilityQuadTree_Search(self, camera, &count, &results, NULL, CAM_X(camera), CAM_Z(camera));
    SearchMethod_Collect((SearchMethod *)&self->base, self->base.results, &self->base.resultCount);
}

/* 0x0016ee40 (96 B) VisibilityQuadTreeNode::~VisibilityQuadTreeNode
   (vtable slot 0) */
QuadTreeNode *VisibilityQuadTreeNode_dtor(QuadTreeNode *self, short flag)
{
    if (self != NULL) {
        self->vptr = VisibilityQuadTreeNode_vtable;
        QuadTreeNode_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* VU0 CLIP of v against its w: bits +x, -x, +y, -y, +z, -z outside */
static inline u32 ClipFlags(const Vec4 *v)
{
    float w = (v->w < 0.0f) ? -v->w : v->w;
    u32   f = 0;

    if (v->x > w)
        f |= 0x01;
    if (v->x < -w)
        f |= 0x02;
    if (v->y > w)
        f |= 0x04;
    if (v->y < -w)
        f |= 0x08;
    if (v->z > w)
        f |= 0x10;
    if (v->z < -w)
        f |= 0x20;
    return f;
}

/* 0x0016eea0 (400 B) inline, emitted here: transforms p by m (row
   vectors) and clips it; with out, also divides by w and maps x/y to the
   camera's screen. clip (if given) gets the clip bits; nonzero when p is
   inside. */
int Culler_Project(void *self, void *camera, const Vec4 *m, const Vec4 *p, Vec4 *out, u32 *clip)
{
    u32   flags = 0;
    float hw, hh;

    if (out != NULL) {
#ifdef __MWERKS__
        VU0_PROJECT_CLIP_DIV(&flags, m, p, out);  /* VU0: through m, clipped, divided by w */
#else
        Vec4  v;
        float inv;

        v.x = m[0].x * p->x + m[1].x * p->y + m[2].x * p->z + m[3].x * p->w;
        v.y = m[0].y * p->x + m[1].y * p->y + m[2].y * p->z + m[3].y * p->w;
        v.z = m[0].z * p->x + m[1].z * p->y + m[2].z * p->z + m[3].z * p->w;
        v.w = m[0].w * p->x + m[1].w * p->y + m[2].w * p->z + m[3].w * p->w;
        flags = ClipFlags(&v) & 0x3f;
        inv = 1.0f / v.w;
        out->x = v.x * inv;
        out->y = v.y * inv;
        out->z = v.z * inv;
        out->w = v.w * inv;
#endif
        hw = (float)CAM_WIDTH(camera) / 2.0f;
        hh = (float)CAM_HEIGHT(camera) / 2.0f;
        out->x = hw + out->x * hw;
        out->y = hh + out->y * hh;
    } else {
#ifdef __MWERKS__
        VU0_PROJECT_CLIP(&flags, m, p);
#else
        Vec4 v;

        v.x = m[0].x * p->x + m[1].x * p->y + m[2].x * p->z + m[3].x * p->w;
        v.y = m[0].y * p->x + m[1].y * p->y + m[2].y * p->z + m[3].y * p->w;
        v.z = m[0].z * p->x + m[1].z * p->y + m[2].z * p->z + m[3].z * p->w;
        v.w = m[0].w * p->x + m[1].w * p->y + m[2].w * p->z + m[3].w * p->w;
        flags = ClipFlags(&v) & 0x3f;
#endif
    }
    if (clip != NULL)
        *clip = flags;
    if (flags == 0)
        return 1;
    return 0;
}

/* 0x0016f030 (136 B) inline, emitted here: nonzero when the box (center,
   half extents) is in view; partial (if given) is set when it is only
   partly inside. The guarded statics are never read. */
int Culler_TestBox(void *self, const void *planes, const Vec4 *center, const Vec4 *half,
                   s32 *partial)
{
    if (partial != NULL) {
        static u32 s_unusedA = 0xffffffff;                  /* 0x0048a250, guarded */

        (void)s_unusedA;
        return 1 - Vu0_BoxClip((const Vec4 *)planes, center, half, partial);
    }
    {
        static u32 s_unusedB = 0xffffffff;                  /* 0x0048a258, guarded */

        (void)s_unusedB;
        return 1 - Vu0_BoxOutside((const Vec4 *)planes, center, half);
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *QuadTreeNode_typeinfo[2] = { "QuadTreeNode", 0 };        /* 0x00420468 */
static const void *VisibilityQuadTreeNode_typeinfo_bases[] = { /* 0x00420470 */
    (void *)QuadTreeNode_typeinfo, 0, 0, 0,
};
static const void *VisibilityQuadTreeNode_typeinfo[2] = { "VisibilityQuadTreeNode", VisibilityQuadTreeNode_typeinfo_bases }; /* 0x00420480 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004204b8 */
static const void *SearchMethod_typeinfo_bases[] = {         /* 0x004204d0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *SearchMethod_typeinfo[2] = { "SearchMethod", SearchMethod_typeinfo_bases };        /* 0x004204e0 */
static const void *QuadTree_typeinfo_bases[] = {             /* 0x00420500 */
    (void *)BaseObject_typeinfo, 0, (void *)SearchMethod_typeinfo, 0, 0, 0,
};
static const void *QuadTree_typeinfo[2] = { "QuadTree", QuadTree_typeinfo_bases };            /* 0x00420518 */
static const void *VisibilityQuadTree_typeinfo_bases[] = {   /* 0x00420520 */
    (void *)BaseObject_typeinfo, 0, (void *)SearchMethod_typeinfo, 0, (void *)QuadTree_typeinfo, 0, 0, 0,
};
static const void *VisibilityQuadTree_typeinfo[2] = { "VisibilityQuadTree", VisibilityQuadTree_typeinfo_bases };  /* 0x00420540 */
s64 BaseObject_RefCount(struct BaseObject *);
void QuadTreeNode_AddAll(struct QuadTreeNode *, int, int, int, int, int);
QuadResult * QuadTreeNode_BuildList(struct QuadTreeNode *, int, int, struct QuadResult *, int, int, int);
int QuadTree_BeginArea(struct QuadTree *, struct Vec4 const *, struct Vec4 const *, struct Vec4 *, struct Vec4 *);
void QuadTree_EndSearch(struct QuadTree *);
void QuadTree_Insert(struct QuadTree *, void *, unsigned int, struct Vec4 const *, struct Vec4 const *);
u32 QuadTree_KeyForBox(struct QuadTree *, struct Vec4 const *, struct Vec4 const *);
u32 QuadTree_KeyForPoint(struct QuadTree *, struct Vec4 const *);
u32 QuadTree_KeyForXYZ(struct QuadTree *, int, float, float, float);
void * QuadTree_NextObject(struct QuadTree *);
int QuadTree_Query(struct QuadTree *, struct Vec4 const *, struct Vec4 const *, int *, void ***, void **);
void QuadTree_Remove(struct QuadTree *, void *, unsigned int);
void QuadTree_Restart(struct QuadTree *);
void QuadTree_UpdateHeight(struct QuadTree *, void *, unsigned int, struct Vec4 const *, struct Vec4 const *);
void *VisibilityQuadTreeNode_vtable[] = {     /* 0x004531a0 */
    (void *)VisibilityQuadTreeNode_typeinfo, 0, (void *)VisibilityQuadTreeNode_dtor,
    (void *)QuadTreeNode_BuildList, (void *)QuadTreeNode_AddAll,
};
void *VisibilityQuadTree_vtable[] = {         /* 0x004531c0 */
    (void *)VisibilityQuadTree_typeinfo, 0, (void *)VisibilityQuadTree_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)QuadTree_KeyForPoint,
    (void *)QuadTree_KeyForXYZ, (void *)QuadTree_KeyForBox, (void *)QuadTree_Insert,
    (void *)QuadTree_UpdateHeight, (void *)QuadTree_Remove, (void *)QuadTree_BeginArea,
    (void *)QuadTree_Query, (void *)QuadTree_NextObject, (void *)QuadTree_Restart, (void *)QuadTree_EndSearch,
    (void *)VisibilityQuadTree_Cull, (void *)VisibilityQuadTree_Render, (void *)VisibilityQuadTree_CreateNode,
};
