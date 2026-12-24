/* SoultreeHierarchyCollisionObject.cpp - curated reconstruction of TU
 * "SoultreeHierarchyCollisionObject.cpp" (0x32b620-0x32d83f, asserts at
 * 0x4459e0): SoultreeHierarchyCollisionObject (MeshHierarchyCollision in
 * curated/bounding_box_tree.h; shape vtable 0x460350, node vtable
 * 0x460358 : CollisionObject), the meshes of one ".col", each a
 * SoultreeCollisionObject placed at its node of the model, inside one box
 * (the meshes' root boxes merged in its space). RadiusLineCollisionObject.cpp
 * ends before it; SphereCollisionObject.cpp follows.
 *
 * It tests nothing itself (its COLLIDE slot is the base's); the other
 * shapes test against its box, then against its tested meshes one by
 * one. The file's arrays are shared between the hierarchies read from it
 * (HierarchyShared); TakeMeshes hands a character copies of the meshes.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/bounding_box_tree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/data_access.h"
#include "curated/psx_render.h"         /* Mem_*, Stream_Read, g_fileReader */
#include "curated/vec4_make.h"
#include "curated/v4.h"

#ifndef CURATED_VEC3_DEFINED
#define CURATED_VEC3_DEFINED
typedef struct Vec3 { float x, y, z; } Vec3;
#endif

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern int   DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner);    /* 0x00182ca0 */
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);               /* 0x00182cc0 */
extern void  SoultreeObject_GetMatrixIn(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00165cd0 */
extern s32   SoultreeObject_CountNodes(SoultreeObject *self);                   /* 0x00166780 */
extern void  SoultreeObject_CollectChildren(SoultreeObject *self, s32 *count,
                                            SoultreeObject **out);              /* 0x001667e0 */
extern Vec3 *Vec3_ctor(Vec3 *self);                                             /* 0x001af900 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "SoultreeHierarchyCollisionObject.cpp";

#define HIER_SHAPE_VTABLE       ((void **)SoultreeHierarchyCollisionObject_vtable)
#define HIER_VTABLE             (SoultreeHierarchyCollisionObject_vtable_8)
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)
#define GO_SLOT_RELEASE         0x10    /* 2 */

/* the vector header (static initializer 0x00450f70) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b81e0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b81f0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8200 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8210 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* out = a x b for a rigid a (rows 0-2 without their w; VU0) */
/* out = m (inlined) */
static inline void Mat_Copy(Vec4 *out, const Vec4 *m)
{
    VU0_MATCOPY(out, m);
}

static inline void Mat_MulRigid(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL_RIGID(out, a, b);
#else
    Vec4 r[4];
    s32  i;

    for (i = 0; i < 3; i++) {
        r[i].x = a[i].x * b[0].x + a[i].y * b[1].x + a[i].z * b[2].x;
        r[i].y = a[i].x * b[0].y + a[i].y * b[1].y + a[i].z * b[2].y;
        r[i].z = a[i].x * b[0].z + a[i].y * b[1].z + a[i].z * b[2].z;
        r[i].w = a[i].x * b[0].w + a[i].y * b[1].w + a[i].z * b[2].w;
    }
    r[3].x = a[3].x * b[0].x + a[3].y * b[1].x + a[3].z * b[2].x + a[3].w * b[3].x;
    r[3].y = a[3].x * b[0].y + a[3].y * b[1].y + a[3].z * b[2].y + a[3].w * b[3].y;
    r[3].z = a[3].x * b[0].z + a[3].y * b[1].z + a[3].z * b[2].z + a[3].w * b[3].z;
    r[3].w = a[3].x * b[0].w + a[3].y * b[1].w + a[3].z * b[2].w + a[3].w * b[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* the inverse of a rigid m: the rotation transposed, the position turned
   back through it (VU0) */
static inline void Mat_InvertRigid(Vec4 *out, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_MATCOPY(out, m);                /* copied, then inverted in place */
    VU0_INVERT_RIGID(out, out);
#else
    Vec4 r[4];
    s32  i;

    r[0].x = m[0].x; r[0].y = m[1].x; r[0].z = m[2].x; r[0].w = m[0].w;
    r[1].x = m[0].y; r[1].y = m[1].y; r[1].z = m[2].y; r[1].w = m[1].w;
    r[2].x = m[0].z; r[2].y = m[1].z; r[2].z = m[2].z; r[2].w = m[2].w;
    r[3].x = -(m[3].x * r[0].x + m[3].y * r[1].x + m[3].z * r[2].x);
    r[3].y = -(m[3].x * r[0].y + m[3].y * r[1].y + m[3].z * r[2].y);
    r[3].z = -(m[3].x * r[0].z + m[3].y * r[1].z + m[3].z * r[2].z);
    r[3].w = m[3].w;
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* v.x m[0] + v.y m[1] + v.z m[2], w 1 (a direction) */
static inline void Mat_RotateVec(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_ROTATE(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* the same plus m[3] (a point), w 1 */
static inline void Mat_TransformPoint(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_TRANSFORM(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[3].x + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[3].y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z + m[3].z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* 0x0032b620 (216 B) */
CollisionObject *SoultreeHierarchyCollisionObject_ctor(CollisionObject *self, int active)
{
    MeshHierarchyCollision *h = (MeshHierarchyCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = HIER_SHAPE_VTABLE;
    self->node.vptr = HIER_VTABLE;
    Vec4_Default(&h->boxCenter);
    Vec4_Default(&h->boxHalf);
    Vec4_Default(&h->lastBoxCenter);
    Vec4_Default(&h->lastBoxHalf);
    Vec4_Default(&h->field_190);
    Vec4_Default(&h->field_1a0);
    h->boxCenter = s_origin;
    h->boxHalf = s_origin;
    h->lastBoxCenter = s_origin;
    h->lastBoxHalf = s_origin;
    h->field_190 = s_origin;
    h->field_1a0 = s_origin;
    h->childCount = 0;
    h->childOn = NULL;
    h->field_1b8 = NULL;
    h->space = NULL;
    h->children = NULL;
    h->shared = NULL;
    self->type = COLLTYPE_HIERARCHY;
    return self;
}

/* 0x0032b700 (128 B) */
CollisionObject *SoultreeHierarchyCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = HIER_SHAPE_VTABLE;
        self->node.vptr = HIER_VTABLE;
        SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0032b780 (8 B) */
GameObject *SoultreeHierarchyCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    return CollisionObject_SetFlags(self, flags);
}

/* 0x0032b790 (604 B) shape slot 0x80: the meshes and their record (shared:
   once the last hierarchy lets go, with the file's ownership; before that
   the meshes are kept, as the original), the per-mesh flags and the
   record */
void SoultreeHierarchyCollisionObject_FreeHit(CollisionObject *self)
{
    MeshHierarchyCollision *h = (MeshHierarchyCollision *)self;
    MeshArrays *meshes;
    MeshCollision *m;
    s32 i;

    if (h->shared != NULL)
        {
        h->shared->refs--;
        if (h->shared->refs < 1) {
            DataAccess_DropOwner((DataAccess *)g_fileReader, h->shared);
            for (i = 0; i < h->childCount; i++) {
                m = h->children[i];
                if (m != NULL &&
                    VIRTUAL_CALL(&(m)->base.node, vptr, GO_SLOT_RELEASE, s32 (*)(GameObject *))(&m->base.node) == 0)
                    h->children[i] = NULL;
            }
            Mem_Free(h->children, kFile, 67);
            Mem_Free(h->shared->nodes, kFile, 69);
            Mem_Free(h->shared->tris, kFile, 70);
            Mem_Free(h->shared->vertCounts, kFile, 71);
            Mem_Free(h->shared->triCounts, kFile, 72);
            meshes = h->shared->meshes;
            if (meshes != NULL)
                if (meshes != NULL)                 /* delete: its own test */
                    Mem_FreeUntagged((u8 *)meshes - 0x10);  /* (delete[]) */
            Mem_Free(h->shared->locals, kFile, 76);
            Mem_Free(h->shared->roots, kFile, 77);
            Mem_Free(h->shared->spaces, kFile, 78);
            Mem_Free(h->shared, kFile, 80);
            h->shared = NULL;
        }
        Mem_FreeUntagged(h->childOn);
        Mem_FreeUntagged(h->field_1b8);
    }
    else
        {
        for (i = 0; i < h->childCount; i++) {
            m = h->children[i];
            if (m != NULL &&
                VIRTUAL_CALL(&(m)->base.node, vptr, GO_SLOT_RELEASE, s32 (*)(GameObject *))(&m->base.node) == 0)
                h->children[i] = NULL;
        }
        Mem_Free(h->children, kFile, 92);
        Mem_FreeUntagged(h->childOn);
        Mem_FreeUntagged(h->field_1b8);
    }
    if (self->hit != NULL) {
        Mem_Delete(self->hit);
        self->hit = NULL;
    }
}

/* a tree's triangle as it is copied: its fields, not its padding */
struct BoxTreeTriRec { u16 v[3]; float d; s16 normal[3]; };

/* 0x0032b9f0 (2192 B) its meshes (count of them) as meshes of their own:
   placed where they are, flagged as it is (COLLF_TARGET, COLLF_ACTIVE,
   COLLF_STATIC), with copies of their arrays in records of their own
   (Mem_New'd; their type and frame not set, as the original). The node
   copy stops one short of the triangle count: a tree of n leaves has
   n - 1 nodes */
CollisionObject **SoultreeHierarchyCollisionObject_TakeMeshes(CollisionObject *self, s32 *count)
{
    CollisionObject **out;
    CollisionObject *obj;
    MeshShared *sh;
    s32 i;
    u32 flags;
    s32 j;
    s32 n;

    *count = ((MeshHierarchyCollision *)self)->childCount;
    out = (CollisionObject **)Mem_AllocTemp(*count * 4, kFile, 130);
    flags = 0;
    if (BIT_OF(self->collFlags, 0, 2))
        flags |= 4;
    if (BIT_OF(self->collFlags, 0, 1))
        flags |= 2;
    if (BIT_OF(self->collFlags, 0, 3))
        flags |= 8;
    for (i = 0; i < ((MeshHierarchyCollision *)self)->childCount; i++) {
        obj = (CollisionObject *)Mem_New(0x200, kFile, 147);
        if (obj != NULL)
            obj = SoultreeCollisionObject_ctor(obj, 1);
        out[i] = obj;
        SoultreeCollisionObject_SetFlags(out[i], flags);
        SHAPE_FN(out[i], SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(out[i]);
        out[i]->type = COLLTYPE_SOULTREE;
        VU0_MATCOPY_S(((MeshCollision *)out[i])->world, ((MeshHierarchyCollision *)self)->children[i]->world);
        VU0_MATCOPY_S(((MeshCollision *)out[i])->local, ((MeshHierarchyCollision *)self)->children[i]->local);
        VU0_MATCOPY_S(((MeshCollision *)out[i])->placement, ((MeshHierarchyCollision *)self)->children[i]->placement);
        VU0_MATCOPY_S(((MeshCollision *)out[i])->lastPlacement, ((MeshHierarchyCollision *)self)->children[i]->lastPlacement);
        ((MeshCollision *)out[i])->mesh.root = ((MeshHierarchyCollision *)self)->children[i]->mesh.root;
        ((MeshCollision *)out[i])->mesh.space = ((MeshHierarchyCollision *)self)->children[i]->mesh.space;
        ((MeshCollision *)out[i])->tree.nodes = NULL;
        ((MeshCollision *)out[i])->tree.tris = NULL;
        ((MeshCollision *)out[i])->vertCount = ((MeshHierarchyCollision *)self)->children[i]->vertCount;
        ((MeshCollision *)out[i])->triCount = ((MeshHierarchyCollision *)self)->children[i]->triCount;
        ((MeshCollision *)out[i])->shared = (MeshShared *)Mem_New(0x80, kFile, 163);
        ((MeshCollision *)out[i])->mesh.packed = ((MeshHierarchyCollision *)self)->children[i]->mesh.packed;
        if (((MeshCollision *)out[i])->mesh.packed != 0) {
            {
                s32 cnt = ((MeshCollision *)out[i])->vertCount;

                ((MeshCollision *)out[i])->mesh.verts = __construct_new_array(Mem_Alloc(cnt * 6 + 0x10, kFile, 169),
                                                      (void *)PackedVec3_ctor, NULL, 6, cnt);
            }
            for (j = 0; j < ((MeshCollision *)out[i])->vertCount; j++)
                ((PackedVec3 *)((MeshCollision *)out[i])->mesh.verts)[j] = ((PackedVec3 *)((MeshHierarchyCollision *)self)->children[i]->mesh.verts)[j];
            if (((MeshHierarchyCollision *)self)->children[i]->mesh.normals != NULL) {
                {
                    s32 cnt = ((MeshCollision *)out[i])->vertCount;

                    ((MeshCollision *)out[i])->mesh.normals = __construct_new_array(Mem_Alloc(cnt * 6 + 0x10, kFile, 176),
                                                            (void *)PackedNormal_ctor, NULL, 6, cnt);
                }
                for (j = 0; j < ((MeshCollision *)out[i])->vertCount; j++)
                    ((PackedVec3 *)((MeshCollision *)out[i])->mesh.normals)[j] = ((PackedVec3 *)((MeshHierarchyCollision *)self)->children[i]->mesh.normals)[j];
            } else {
                ((MeshCollision *)out[i])->mesh.normals = NULL;
            }
        } else {
            {
                s32 cnt = ((MeshCollision *)out[i])->vertCount;

                ((MeshCollision *)out[i])->mesh.verts = __construct_new_array(Mem_Alloc(cnt * 0xc + 0x10, kFile, 187),
                                                      (void *)Vec3_ctor, NULL, 0xc, cnt);
            }
            for (j = 0; j < ((MeshCollision *)out[i])->vertCount; j++)
                ((Vec3 *)((MeshCollision *)out[i])->mesh.verts)[j] = ((Vec3 *)((MeshHierarchyCollision *)self)->children[i]->mesh.verts)[j];
            if (((MeshHierarchyCollision *)self)->children[i]->mesh.normals != NULL) {
                {
                    s32 cnt = ((MeshCollision *)out[i])->vertCount;

                    ((MeshCollision *)out[i])->mesh.normals = __construct_new_array(Mem_Alloc(cnt * 0xc + 0x10, kFile, 194),
                                                            (void *)Vec3_ctor, NULL, 0xc, cnt);
                }
                for (j = 0; j < ((MeshCollision *)out[i])->vertCount; j++)
                    ((Vec3 *)((MeshCollision *)out[i])->mesh.normals)[j] = ((Vec3 *)((MeshHierarchyCollision *)self)->children[i]->mesh.normals)[j];
            } else {
                ((MeshCollision *)out[i])->mesh.normals = NULL;
            }
        }
        n = ((MeshHierarchyCollision *)self)->children[i]->triCount;
        ((MeshCollision *)out[i])->radius = ((MeshHierarchyCollision *)self)->children[i]->radius;
        ((MeshCollision *)out[i])->tree.nodes = (BoxTreeNode *)__construct_new_array(
            Mem_Alloc(n * 0x24 + 0x10, kFile, 208), (void *)BoxTreeNode_ctor, NULL, 0x24, n);
        {
            s32 cnt = n + 1;

            ((MeshCollision *)out[i])->tree.tris = (BoxTreeTri *)__construct_new_array(
                Mem_Alloc(cnt * 0x14 + 0x10, kFile, 209), (void *)BoxTreeTri_ctor, NULL, 0x14, cnt);
        }
        for (j = 0; j < n - 1; j++)
            ((MeshCollision *)out[i])->tree.nodes[j] = ((MeshHierarchyCollision *)self)->children[i]->tree.nodes[j];
        for (j = 0; j < n; j++)
            *(BoxTreeTriRec *)&((MeshCollision *)out[i])->tree.tris[j] = *(BoxTreeTriRec *)&((MeshHierarchyCollision *)self)->children[i]->tree.tris[j];
        ((MeshCollision *)out[i])->shared->field_0 = 0;
        ((MeshCollision *)out[i])->shared->vertCount = ((MeshCollision *)out[i])->vertCount;
        ((MeshCollision *)out[i])->shared->triCount = ((MeshCollision *)out[i])->triCount;
        ((MeshCollision *)out[i])->shared->nodes = ((MeshCollision *)out[i])->tree.nodes;
        ((MeshCollision *)out[i])->shared->tris = ((MeshCollision *)out[i])->tree.tris;
        ((MeshCollision *)out[i])->shared->root = 0;
        ((MeshCollision *)out[i])->shared->refs = 1;
        *(MeshArrays *)&((MeshCollision *)out[i])->shared->verts = *(MeshArrays *)&((MeshCollision *)out[i])->mesh.verts;
        ((MeshCollision *)out[i])->radius = ((MeshHierarchyCollision *)self)->children[i]->radius;
        SHAPE_FN(out[i], SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(out[i]);
    }
    return out;
}

/* 0x0032c280 (8 B) a packed normal's (left as it is) */
PackedVec3 *PackedNormal_ctor(PackedVec3 *self)
{
    return self;
}

/* 0x0032c290 (20 B) a packed vertex's: 0 */
PackedVec3 *PackedVec3_ctor(PackedVec3 *self)
{
    self->z = 0;
    self->y = 0;
    self->x = 0;
    return self;
}

/* 0x0032c2b0 (208 B) shape slot 0x84: COLLF_HIT off, the results' and its
   record cleared (made on first use) */
void SoultreeHierarchyCollisionObject_ResetHit(CollisionObject *self)
{
    MeshHit *h;

    BIT_OF(self->collFlags, 0, 5) = 0;
    g_collResultCount = 0;
    g_collResultUsed = 0;
    if (self->hit == NULL) {
        MeshHit *n = (MeshHit *)Mem_New(sizeof(MeshHit), kFile, 241);

        if (n != NULL) {
            Vec4_Default(&n->push);
            Vec4_Default(&n->normal);
            Vec4_Default(&n->field_20);
        }
        self->hit = n;
    }
    Collision_SetHit((CollisionHit *)self->hit);
    h = (MeshHit *)self->hit;
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        h->push = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        h->normal = t;
    }
    h->count = 0;
    h->t = 1.0f;
}

/* 0x0032c380 (136 B) each mesh drawn by its own field_be */
static void Hierarchy_Draw(CollisionObject *self, s32 depth, u8 mode)
{
    s32 i;

    for (i = 0; i < ((MeshHierarchyCollision *)self)->childCount; i++)
        SoultreeCollisionObject_Draw(&((MeshHierarchyCollision *)self)->children[i]->base, depth, mode);
}

/* 0x0032c410 (8 B) shape slot 0x8c */
int SoultreeHierarchyCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* 0x0032c420 (104 B) shape slot 0x90: drawn when marked; COLLF_TESTED
   off */
int SoultreeHierarchyCollisionObject_Tick(CollisionObject *self, float dt)
{
    s32 mode;

    if ((mode = self->field_be) != 0)
        Hierarchy_Draw(self, self->field_bc, mode);
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* a direction rotated by m: v taken by value, the result built in a
   local and copied out (inlined) */
static inline void Mat_RotateV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_RotateVec(&r, &v, m);
    *out = r;
}

/* a point or extent from three floats, w 1 (inlined: each read after the
   last store, the floats may be the vector's own) */
static inline void Vec4_From3(Vec4 *v, const float *f)
{
    v->x = f[0];
    v->y = f[1];
    v->z = f[2];
    v->w = 1.0f;
}

/* the smaller of a's and b's x, y and z (z first), w 1, as a temporary */
struct Vec4Min : Vec4 {
    Vec4Min(const Vec4 &a, const Vec4 &b)
    {
        float z_ = (a.z < b.z) ? a.z : b.z;
        float y_ = (a.y < b.y) ? a.y : b.y;
        float x_ = (a.x < b.x) ? a.x : b.x;

        VEC4_SET(this, x_, y_, z_, 1.0f);
    }
};

/* the larger of a's and b's x, y and z (z first), w 1, as a temporary */
struct Vec4Max : Vec4 {
    Vec4Max(const Vec4 &a, const Vec4 &b)
    {
        float z_ = (a.z > b.z) ? a.z : b.z;
        float y_ = (a.y > b.y) ? a.y : b.y;
        float x_ = (a.x > b.x) ? a.x : b.x;

        VEC4_SET(this, x_, y_, z_, 1.0f);
    }
};

/* 0x0032c6b0 (1844 B) the bounds afresh (the last ones kept): each tested
   mesh's root box through its world, back through the inverse of world
   and merged. The first mesh's starts them, tested or not (when not, the
   origin does, as the original) */
void Hierarchy_UpdateBounds(MeshHierarchyCollision *h)
{
    Vec4 inv[4];
    Vec4 lo, hi, xr, yr, zr, ext, half, c, p;
    MeshCollision *m;
    s32 i;

    h->lastBoxCenter = h->boxCenter;
    h->lastBoxHalf = h->boxHalf;
    Mat_InvertRigid(inv, h->world);
    VU0_SET_DEFAULT(&lo);
    VU0_SET_DEFAULT(&hi);
    for (i = 0; i < h->childCount; i++) {
        if (!h->childOn[i])
            continue;
        m = h->children[i];
        VU0_SET_DEFAULT(&xr);
        VU0_SET_DEFAULT(&yr);
        VU0_SET_DEFAULT(&zr);
        VU0_SET_DEFAULT(&ext);
        Vec4_From3(&half, m->tree.nodes[0].half);
        xr = Vec4Make(half.x, 0.0f, 0.0f, 1.0f);
        yr = Vec4Make(0.0f, half.y, 0.0f, 1.0f);
        zr = Vec4Make(0.0f, 0.0f, half.z, 1.0f);
        Mat_RotateV(&xr, xr, m->world);
        Mat_RotateV(&xr, xr, inv);
        Mat_RotateV(&yr, yr, m->world);
        Mat_RotateV(&yr, yr, inv);
        Mat_RotateV(&zr, zr, m->world);
        Mat_RotateV(&zr, zr, inv);
        ext.x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
        ext.y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
        ext.z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
        VU0_SET_DEFAULT(&c);
        Vec4_From3(&p, m->tree.nodes[0].center);
        Mat_TransformPoint(&c, &p, m->world);
        Mat_TransformPoint(&c, &c, inv);
        if (i != 0) {
            lo = Vec4Min(lo, Vec4Diff(c, ext));
            hi = Vec4Max(hi, Vec4Sum(c, ext));
        } else {
            lo = Vec4Diff(c, ext);
            hi = Vec4Sum(c, ext);
        }
    }
    h->boxCenter = Vec4Scaled(Vec4Sum(lo, hi), 0.5f);
    h->boxHalf = Vec4Scaled(Vec4Diff(hi, lo), 0.5f);
}

/* 0x0032c490 (452 B) shape slot 0x9c: placed at m (the last placement
   kept), each mesh at its node's matrix; the bounds, and the sphere about
   them (through m) */
void SoultreeHierarchyCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m)
{
    MeshCollision *c;
    float r;
    s32 i, j;

    Mat_Copy(((MeshHierarchyCollision *)self)->lastWorld, ((MeshHierarchyCollision *)self)->world);
    Mat_Copy(((MeshHierarchyCollision *)self)->world, m);
    for (i = 0; i < ((MeshHierarchyCollision *)self)->childCount; i++) {
        c = ((MeshHierarchyCollision *)self)->children[i];
        Mat_Copy(c->lastPlacement, c->placement);
        SoultreeObject_GetMatrixIn(c->mesh.space, NULL, c->placement);
        Mat_MulRigid(c->world, c->local, c->placement);
    }
    Hierarchy_UpdateBounds(((MeshHierarchyCollision *)self));
    self->center = ((MeshHierarchyCollision *)self)->boxCenter;
    r = SQRTF((((MeshHierarchyCollision *)self)->boxHalf.x * ((MeshHierarchyCollision *)self)->boxHalf.x + ((MeshHierarchyCollision *)self)->boxHalf.y * ((MeshHierarchyCollision *)self)->boxHalf.y) +
              ((MeshHierarchyCollision *)self)->boxHalf.z * ((MeshHierarchyCollision *)self)->boxHalf.z);
    self->radius = r;
    Mat_TransformPoint(&self->center, &self->center, m);
}

/* 0x0032c660 (68 B) shape slot 0x98: at its node's matrix */
void SoultreeHierarchyCollisionObject_Place(CollisionObject *self)
{
    Vec4 m[4];

    SoultreeObject_GetMatrixIn(((MeshHierarchyCollision *)self)->space, NULL, m);
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, m);
}

/* 0x0032cdf0 (584 B) shape slot 0x94: the box through world */
void SoultreeHierarchyCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    MeshHierarchyCollision *h = (MeshHierarchyCollision *)self;
    Vec4 xr, yr, zr;

    VU0_SET_DEFAULT(&xr);
    VU0_SET_DEFAULT(&yr);
    VU0_SET_DEFAULT(&zr);
    xr = Vec4Make(h->boxHalf.x, 0.0f, 0.0f, 1.0f);
    yr = Vec4Make(0.0f, h->boxHalf.y, 0.0f, 1.0f);
    zr = Vec4Make(0.0f, 0.0f, h->boxHalf.z, 1.0f);
    Mat_TransformPoint(center, &h->boxCenter, h->world);
    Mat_RotateV(&xr, xr, h->world);
    Mat_RotateV(&yr, yr, h->world);
    Mat_RotateV(&zr, zr, h->world);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

static void Hierarchy_ReadMeshes(MeshHierarchyCollision *h, s64 file);

/* 0x0032d040 (736 B) its part of a .col at file, placed at space; the
   meshes' arrays recorded for the hierarchies sharing the file */
void SoultreeHierarchyCollisionObject_LoadCol(CollisionObject *self, SoultreeNode *space, s64 file)
{
    s32 i;

    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    ((MeshHierarchyCollision *)self)->space = space;
    ((MeshHierarchyCollision *)self)->shared = (HierarchyShared *)Mem_AllocTemp(0x30, kFile, 465);
    Hierarchy_ReadMeshes(((MeshHierarchyCollision *)self), file);
    ((MeshHierarchyCollision *)self)->shared->field_0 = 1;
    ((MeshHierarchyCollision *)self)->shared->type = COLLTYPE_HIERARCHY;
    ((MeshHierarchyCollision *)self)->shared->count = ((MeshHierarchyCollision *)self)->childCount;
    ((MeshHierarchyCollision *)self)->shared->nodes = (BoxTreeNode **)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 473);
    ((MeshHierarchyCollision *)self)->shared->tris = (BoxTreeTri **)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 474);
    ((MeshHierarchyCollision *)self)->shared->vertCounts = (s32 *)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 475);
    ((MeshHierarchyCollision *)self)->shared->triCounts = (s32 *)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 476);
    {
        s32 cnt = ((MeshHierarchyCollision *)self)->childCount;

        ((MeshHierarchyCollision *)self)->shared->meshes = (MeshArrays *)__construct_new_array(
            Mem_Alloc(cnt * 0xc + 0x10, kFile, 477), (void *)MeshArrays_ctor, NULL, 0xc, cnt);
    }
    ((MeshHierarchyCollision *)self)->shared->locals = (Vec4 *)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 0x40, kFile, 478);
    ((MeshHierarchyCollision *)self)->shared->roots = (u16 *)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 2, kFile, 479);
    ((MeshHierarchyCollision *)self)->shared->refs = 1;
    for (i = 0; i < ((MeshHierarchyCollision *)self)->childCount; i++) {
        ((MeshHierarchyCollision *)self)->shared->nodes[i] = ((MeshHierarchyCollision *)self)->children[i]->tree.nodes;
        ((MeshHierarchyCollision *)self)->shared->tris[i] = ((MeshHierarchyCollision *)self)->children[i]->tree.tris;
        ((MeshHierarchyCollision *)self)->shared->vertCounts[i] = ((MeshHierarchyCollision *)self)->children[i]->vertCount;
        ((MeshHierarchyCollision *)self)->shared->triCounts[i] = ((MeshHierarchyCollision *)self)->children[i]->triCount;
        ((MeshHierarchyCollision *)self)->shared->meshes[i] = *(MeshArrays *)&((MeshHierarchyCollision *)self)->children[i]->mesh.verts;
        VU0_MATCOPY_S(&((MeshHierarchyCollision *)self)->shared->locals[i * 4], ((MeshHierarchyCollision *)self)->children[i]->local);
        ((MeshHierarchyCollision *)self)->shared->roots[i] = ((MeshHierarchyCollision *)self)->children[i]->mesh.root;
    }
    DataAccess_SetOwner((DataAccess *)g_fileReader, file, ((MeshHierarchyCollision *)self)->shared);
}

/* 0x0032d320 (8 B) */
MeshArrays *MeshArrays_ctor(MeshArrays *self)
{
    return self;
}

/* root's model's nodes in order (root first, then each level's children
   before their subtrees), Mem_Alloc'd (inlined twice) */
static inline SoultreeNode **Hierarchy_ModelNodes(SoultreeNode *root, s32 line)
{
    SoultreeNode **nodes;
    s32 count;

    nodes = (SoultreeNode **)Mem_Alloc(SoultreeObject_CountNodes(root) * 4, kFile, line);
    count = 1;
    nodes[0] = root;
    SoultreeObject_CollectChildren(root, &count, nodes);
    return nodes;
}

/* 0x0032d330 (560 B) the meshes of a .col: their count (and a word not
   used), then for each its node's index in the model and its mesh */
static void Hierarchy_ReadMeshes(MeshHierarchyCollision *h, s64 file)
{
    SoultreeNode **nodes;
    SoultreeNode *root;
    CollisionObject *obj;
    s32 count, unused, index, i;

    for (root = h->space; root->parent != NULL; root = root->parent)
        ;
    nodes = (SoultreeNode **)Mem_Alloc(SoultreeObject_CountNodes(root) * 4, kFile, 508);
    count = 1;
    nodes[0] = root;
    SoultreeObject_CollectChildren(root, &count, nodes);
    Stream_Read(g_fileReader, file, &h->childCount, 4, 1);
    Stream_Read(g_fileReader, file, &unused, 4, 1);
    h->children = (MeshCollision **)Mem_AllocTemp(h->childCount * 4, kFile, 522);
    h->childOn = (s32 *)Mem_Alloc(h->childCount * 4, kFile, 524);
    h->field_1b8 = (s32 *)Mem_Alloc(h->childCount * 4, kFile, 525);
    h->shared->spaces = (s32 *)Mem_AllocTemp(h->childCount * 4, kFile, 527);
    for (i = 0; i < h->childCount; i++) {
        Stream_Read(g_fileReader, file, &index, 4, 1);
        obj = (CollisionObject *)Mem_New(0x200, kFile, 534);
        if (obj != NULL)
            obj = SoultreeCollisionObject_ctor(obj, 1);
        h->children[i] = (MeshCollision *)obj;
        h->children[i]->mesh.space = nodes[index];
        SoultreeCollisionObject_ParseCol(&h->children[i]->base, file);
        h->children[i]->shared = NULL;
        h->childOn[i] = 1;
        h->shared->spaces[i] = index;
    }
    Mem_FreeUntagged(nodes);
}

/* 0x0032d560 (676 B) a .col's meshes read before: new meshes over the
   shared arrays (their own record left NULL), each at its node of space's
   model */
void SoultreeHierarchyCollisionObject_Share(CollisionObject *self, SoultreeNode *space,
                                            HierarchyShared *shared)
{
    HierarchyShared *sh = (HierarchyShared *)shared;
    SoultreeNode **nodes;
    SoultreeNode *root;
    CollisionObject *obj;
    s32 count;
    s32 i;

    ((MeshHierarchyCollision *)self)->space = space;
    for (root = space; root->parent != NULL; root = root->parent)
        ;
    nodes = (SoultreeNode **)Mem_Alloc(SoultreeObject_CountNodes(root) * 4, kFile, 562);
    count = 1;
    nodes[0] = root;
    SoultreeObject_CollectChildren(root, &count, nodes);
    ((MeshHierarchyCollision *)self)->childCount = sh->count;
    ((MeshHierarchyCollision *)self)->children = (MeshCollision **)Mem_AllocTemp(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 571);
    ((MeshHierarchyCollision *)self)->childOn = (s32 *)Mem_Alloc(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 572);
    ((MeshHierarchyCollision *)self)->field_1b8 = (s32 *)Mem_Alloc(((MeshHierarchyCollision *)self)->childCount * 4, kFile, 573);
    for (i = 0; i < ((MeshHierarchyCollision *)self)->childCount; i++) {
        obj = (CollisionObject *)Mem_New(0x200, kFile, 576);
        if (obj != NULL)
            obj = SoultreeCollisionObject_ctor(obj, 1);
        ((MeshHierarchyCollision *)self)->children[i] = (MeshCollision *)obj;
        ((MeshHierarchyCollision *)self)->children[i]->mesh.space = nodes[sh->spaces[i]];
        ((MeshHierarchyCollision *)self)->childOn[i] = 1;
        ((MeshHierarchyCollision *)self)->children[i]->tree.nodes = sh->nodes[i];
        ((MeshHierarchyCollision *)self)->children[i]->tree.tris = sh->tris[i];
        ((MeshHierarchyCollision *)self)->children[i]->vertCount = (u16)sh->vertCounts[i];
        ((MeshHierarchyCollision *)self)->children[i]->triCount = (u16)sh->triCounts[i];
        *(MeshArrays *)&((MeshHierarchyCollision *)self)->children[i]->mesh.verts = sh->meshes[i];
        VU0_MATCOPY_S(((MeshHierarchyCollision *)self)->children[i]->local, &sh->locals[i * 4]);
        ((MeshHierarchyCollision *)self)->children[i]->mesh.root = sh->roots[i];
    }
    ((MeshHierarchyCollision *)self)->shared = sh;
    sh->refs++;
    Mem_FreeUntagged(nodes);
}

/* ============================================================ thunks */

/* 0x0032d810 (8 B) GameObject vtable slot 23: this - 8 */
int SoultreeHierarchyCollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return SoultreeHierarchyCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x0032d820 (8 B) GameObject vtable slot 12 */
int SoultreeHierarchyCollisionObject_TickThunk(GameObject *go, float dt)
{
    return SoultreeHierarchyCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x0032d830 (8 B) GameObject vtable slot 0 */
CollisionObject *SoultreeHierarchyCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return SoultreeHierarchyCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00445a48 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00445a60 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445a70 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445a98 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445ab0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x00445ad0 */
static const void *SoultreeHierarchyCollisionObject_typeinfo_bases[] = { /* 0x00445ae0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeHierarchyCollisionObject_typeinfo[2] = { "SoultreeHierarchyCollisionObject", SoultreeHierarchyCollisionObject_typeinfo_bases }; /* 0x00445b08 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *SoultreeHierarchyCollisionObject_vtable_8[] = { /* 0x00460358 */
    (void *)SoultreeHierarchyCollisionObject_typeinfo, (void *)-8,
    (void *)SoultreeHierarchyCollisionObject_DtorThunk, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)SoultreeHierarchyCollisionObject_TickThunk, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)SoultreeHierarchyCollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SoultreeHierarchyCollisionObject_dtor,
    (void *)SoultreeHierarchyCollisionObject_FreeHit, (void *)SoultreeHierarchyCollisionObject_ResetHit,
    (void *)CollisionObject_Touches, (void *)SoultreeHierarchyCollisionObject_KeyDown,
    (void *)SoultreeHierarchyCollisionObject_Tick, (void *)SoultreeHierarchyCollisionObject_GetBounds,
    (void *)SoultreeHierarchyCollisionObject_Place, (void *)SoultreeHierarchyCollisionObject_SetMatrix,
};
