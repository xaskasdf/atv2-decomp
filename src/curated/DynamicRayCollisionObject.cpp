/* DynamicRayCollisionObject.cpp - curated reconstruction of TU
 * "DynamicRayCollisionObject.cpp" (0x326bb0-0x32872f, asserts at
 * 0x445690): DynamicRayCollisionObject (RaysCollision in
 * curated/collision_object.h; shape vtable 0x460170, node vtable
 * 0x460178 : CollisionObject), rays moved each frame (a tire's, a body's
 * fall). QuadzillaUIProfile.cpp's code ends before it;
 * RayCollisionObject.cpp follows at 0x328730.
 *
 * SetRays sizes the rays and the hit record; SetPath sets each ray's two
 * ends, each in its node's space (or world). ResetHit (before a collide)
 * puts the ends in world space - the starts, the unit directions and
 * lengths - and the bounding sphere. Collide tests the rays, in each
 * mesh's space, against a mesh's or a hierarchy's meshes' box trees, the
 * hits back in world space. The node's KeyDown and Tick thunks are
 * TireCollisionModel.cpp's (0x1ec1c0, 0x1ec1e0: the linker kept the first
 * copy).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/bounding_box_tree.h"  /* MeshCollision, BoxTree_RaysHit */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/psx_render.h"         /* Mem_*, memset, __construct_new_array */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "DynamicRayCollisionObject.cpp";

#define DRAY_SHAPE_VTABLE       ((void **)DynamicRayCollisionObject_vtable)
#define DRAY_VTABLE             (DynamicRayCollisionObject_vtable_8)
#define SHAPE_FREE_HIT(o)       VIRTUAL_CALL((o), shapeVptr, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(o)

/* a ray's cached results (not made here; deleted with the hit) */
typedef struct RayCache {
    u8          pad0[0xc];
    void       *entries;            /* +0xc */
} RayCache;

/* the vector header (static initializer 0x00450df0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8120 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8130 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8140 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8150 (not used) */

RayCache *RayCache_dtor(RayCache *self, short flag);

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
}

/* the rows of the identity (VU0) */
static inline void Mat_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    Vec4_Default(&m[3]);
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
#endif
}

/* the inverse of a rigid transform: the rotation transposed (the rows'
   w kept), the position -p R^T (VU0) */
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
    VU0_Rotate(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z;
    r.y = m[0].y * a.x + m[2].y * a.z + m[1].y * a.y;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z;
    r.w = 1.0f;
    *out = r;
#endif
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

/* a vector passed by value as one quadword (copied in with lq / sq) */
typedef unsigned int Q128 __attribute__((mode(TI)));
struct Vec4Q { Q128 q; };

static inline void Mat_RotateVU(Vec4 *out, Vec4Q v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_RotateVec(&r, (const Vec4 *)&v, m);
    *out = r;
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

/* a point transformed by m: v taken by value, the result built in a
   local and copied out (inlined) */
static inline void Mat_TransformV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_TransformPoint(&r, &v, m);
    *out = r;
}

/* min / max per component (VU0 mini / max) */
static inline void Vec4_Min(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = (a->x < b->x) ? a->x : b->x;
    out->y = (a->y < b->y) ? a->y : b->y;
    out->z = (a->z < b->z) ? a->z : b->z;
    out->w = (a->w < b->w) ? a->w : b->w;
}

static inline void Vec4_Max(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = (a->x > b->x) ? a->x : b->x;
    out->y = (a->y > b->y) ? a->y : b->y;
    out->z = (a->z > b->z) ? a->z : b->z;
    out->w = (a->w > b->w) ? a->w : b->w;
}

/* ray i's two ends in world space (each through its node's world rows) */
static inline void Rays_WorldEnds(RaysCollision *self, s32 i, Vec4 *a, Vec4 *b)
{
    SoultreeNode *n;

    n = self->nodes[i * 2];
    if (n != NULL)
        Mat_TransformPoint(a, &self->ends[i * 2], n->world);
    else
        *a = self->ends[i * 2];
    n = self->nodes[i * 2 + 1];
    if (n != NULL)
        Mat_TransformPoint(b, &self->ends[i * 2 + 1], n->world);
    else
        *b = self->ends[i * 2 + 1];
}

/* 0x00326bb0 (156 B) */
CollisionObject *DynamicRayCollisionObject_ctor(CollisionObject *self, int active)
{
    RaysCollision *r = (RaysCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = DRAY_SHAPE_VTABLE;
    self->node.vptr = DRAY_VTABLE;
    Vec4_Default(&r->localCenter);
    Vec4_Default(&r->center);
    r->count = 0;
    r->nodes = NULL;
    r->ends = NULL;
    r->localOrigins = NULL;
    r->localDirs = NULL;
    r->lengths = NULL;
    r->origins = NULL;
    r->dirs = NULL;
    r->localCenter = s_origin;
    r->center = s_origin;
    r->radius = 0.0f;
    r->normalMode = 0;
    self->type = COLLTYPE_DYNAMIC_RAY;
    r->caches = NULL;
    return self;
}

/* 0x00326c50 (128 B) */
CollisionObject *DynamicRayCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = DRAY_SHAPE_VTABLE;
        self->node.vptr = DRAY_VTABLE;
        SHAPE_FREE_HIT(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00326cd0 (8 B) */
GameObject *DynamicRayCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    return CollisionObject_SetFlags(self, flags);
}

/* 0x00326ce0 (536 B) shape slot 0x80: the rays' arrays, the hit record
   and its arrays, the caches. The dists' pointer is left and the t
   cleared instead (as the original) */
void DynamicRayCollisionObject_FreeHit(CollisionObject *self)
{
    RaysCollision *r = (RaysCollision *)self;
    CollisionHit *h;
    s32 i;

    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    if (r->nodes != NULL)
        Mem_FreeUntagged(r->nodes);
    if (r->ends != NULL)
        if (r->ends != NULL)                 /* delete: its own test */
            Mem_FreeUntagged((u8 *)r->ends - 0x10);         /* (delete[]) */
    if (r->localOrigins != NULL)
        if (r->localOrigins != NULL)                 /* delete: its own test */
            Mem_FreeUntagged((u8 *)r->localOrigins - 0x10);
    if (r->localDirs != NULL)
        if (r->localDirs != NULL)                 /* delete: its own test */
            Mem_FreeUntagged((u8 *)r->localDirs - 0x10);
    if (r->lengths != NULL)
        Mem_FreeUntagged(r->lengths);
    if (r->origins != NULL)
        if (r->origins != NULL)                 /* delete: its own test */
            Mem_FreeUntagged((u8 *)r->origins - 0x10);
    if (r->dirs != NULL)
        if (r->dirs != NULL)                 /* delete: its own test */
            Mem_FreeUntagged((u8 *)r->dirs - 0x10);
    h = (CollisionHit *)self->hit;
    if (h != NULL) {
        if (h->dists != NULL) {
            Mem_FreeUntagged(h->dists);
            h->t = 0.0f;
        }
        if (h->segs != NULL) {
            if (h->segs != NULL)
                Mem_FreeUntagged((u8 *)h->segs - 0x10);
            h->segs = NULL;
        }
        if (h->field_94 != NULL) {
            Mem_FreeUntagged(h->field_94);
            h->field_94 = NULL;
        }
        if (h->normals != NULL) {
            if (h->normals != NULL)
                Mem_FreeUntagged((u8 *)h->normals - 0x10);
            h->normals = NULL;
        }
        if (h->hits != NULL) {
            Mem_FreeUntagged(h->hits);
            h->hits = NULL;
        }
        if (h->field_88 != NULL) {
            Mem_FreeUntagged(h->field_88);
            h->field_88 = NULL;
        }
        if (h->points != NULL) {
            if (h->points != NULL)
                Mem_FreeUntagged((u8 *)h->points - 0x10);
            h->points = NULL;
        }
        Mem_Delete(self->hit);
        self->hit = NULL;
    }
    if (r->caches != NULL) {
        for (i = 0; i < r->count; i++)
            RayCache_dtor(r->caches[i], 1);
        Mem_Free(r->caches, kFile, 120);
        r->caches = NULL;
    }
}

/* 0x00326f00 (992 B) count rays (ends and nodes: 2 each, or NULL: the
   origin, world) and a hit record of as many */
void DynamicRayCollisionObject_SetRays(CollisionObject *self, s32 count, const Vec4 *ends,
                                       SoultreeNode **nodes)
{
    CollisionHit *h;
    CollisionHit *m;
    s32 i, n;

    SHAPE_FREE_HIT(self);
    ((RaysCollision *)self)->count = count;
    ((RaysCollision *)self)->nodes = (SoultreeNode **)Mem_Alloc(((RaysCollision *)self)->count * 8, kFile, 132);
    {
        s32 cnt = ((RaysCollision *)self)->count * 2;

        ((RaysCollision *)self)->ends = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 133),
                                                (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    {
        s32 cnt = ((RaysCollision *)self)->count;

        ((RaysCollision *)self)->localOrigins = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 134),
                                                        (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    {
        s32 cnt = ((RaysCollision *)self)->count;

        ((RaysCollision *)self)->localDirs = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 135),
                                                     (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    ((RaysCollision *)self)->lengths = (float *)Mem_Alloc(((RaysCollision *)self)->count * 4, kFile, 136);
    {
        s32 cnt = ((RaysCollision *)self)->count;

        ((RaysCollision *)self)->origins = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 137),
                                                   (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    {
        s32 cnt = ((RaysCollision *)self)->count;

        ((RaysCollision *)self)->dirs = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 138),
                                                (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    for (i = 0; i < ((RaysCollision *)self)->count * 2; i++) {
        if (nodes != NULL)
            ((RaysCollision *)self)->nodes[i] = nodes[i];
        else
            ((RaysCollision *)self)->nodes[i] = NULL;
        if (ends != NULL)
        ((RaysCollision *)self)->ends[i] = ends[i];
    else
        ((RaysCollision *)self)->ends[i] = s_origin;
    }

    m = (CollisionHit *)Mem_New(sizeof(CollisionHit), kFile, 166);
    if (m != NULL) {
        Vec4 *v;

        VU0_SET_DEFAULT_ARRAY(&m->field_00, &m->normal);
        Vec4_Default(&m->normal);
        Vec4_Default(&m->point);
        Vec4_Default(&m->field_40);
        Vec4_Default(&m->field_50);
        Vec4_Default(&m->field_60);
    }
    h = m;
    h->rayCount = ((RaysCollision *)self)->count;
    h->field_88 = (s32 *)Mem_Alloc(h->rayCount * 4, kFile, 170);
    h->hits = (s32 *)Mem_Alloc(h->rayCount * 4, kFile, 171);
    h->dists = (float *)Mem_Alloc(h->rayCount * 4, kFile, 172);
    h->field_94 = (u16 *)Mem_Alloc(h->rayCount * 2, kFile, 173);
    {
        s32 cnt = h->rayCount * 2;

        h->segs = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 174),
                                                (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    {
        s32 cnt = h->rayCount;

        h->normals = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 175),
                                                   (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    {
        s32 cnt = h->rayCount;

        h->points = (Vec4 *)__construct_new_array(Mem_Alloc(cnt * 0x10 + 0x10, kFile, 176),
                                                  (void *)Vec4_ctor, NULL, 0x10, cnt);
    }
    self->hit = h;
}

/* 0x003272e0 (124 B) the rays' ends (2 each) and their nodes (or NULL) */
void DynamicRayCollisionObject_SetPath(CollisionObject *self, const Vec4 *ends,
                                       SoultreeNode **nodes)
{
    s32 i;

    for (i = 0; i < ((RaysCollision *)self)->count * 2; i++) {
        if (nodes != NULL)
            ((RaysCollision *)self)->nodes[i] = nodes[i];
        else
            ((RaysCollision *)self)->nodes[i] = NULL;
        ((RaysCollision *)self)->ends[i] = ends[i];
    }
}

/* the per-component min / max of a and b (VU0 vmini / vmax), by value (inlined) */
static inline V4 V4_Min(const V4 &a, const V4 &b)
{
    V4D r;

    __asm__ __volatile__(
    "lqc2 $vf4, 0(%1)\n"
    "lqc2 $vf5, 0(%2)\n"
    "vmini.xyzw $vf6, $vf4, $vf5\n"
    "sqc2 $vf6, 0(%0)\n"
        : : "r"(&r), "r"(&a), "r"(&b) : "memory");
    return r;
}

static inline V4 V4_Max(const V4 &a, const V4 &b)
{
    V4D r;

    __asm__ __volatile__(
    "lqc2 $vf4, 0(%1)\n"
    "lqc2 $vf5, 0(%2)\n"
    "vmax.xyzw $vf6, $vf4, $vf5\n"
    "sqc2 $vf6, 0(%0)\n"
        : : "r"(&r), "r"(&a), "r"(&b) : "memory");
    return r;
}

/* the square root (inlined: V4_Len calls it, so the root's slot is made after the vectors') */
static inline float Rays_Sqrt(float x)
{
    return SQRTF(x);
}

/* |v| (inlined) */
static inline float V4_Len(const V4 &v)
{
    return Rays_Sqrt((v.x * v.x + v.y * v.y) + v.z * v.z);
}

/* 0x00327360 (1192 B) shape slot 0x84 (before a collide): COLLF_HIT off,
   the result counts cleared; each ray in world space (its start, length
   and unit direction, the origin when it has none); the bounding sphere
   of the ends (also the object's); the hit record selected and cleared */
void DynamicRayCollisionObject_ResetHit(CollisionObject *self)
{
    RaysCollision *rc = (RaysCollision *)self;
    V4 a, b, half, v, lo, hi;
    CollisionHit *h;
    float len;
    s32 i;

    BIT_OF(self->collFlags, 0, 5) = 0;
    g_collResultCount = 0;
    g_collResultUsed = 0;
    lo.x = 3.4028235e+38f;
    lo.y = 3.4028235e+38f;
    lo.z = 3.4028235e+38f;
    hi.x = -3.4028235e+38f;
    hi.y = -3.4028235e+38f;
    hi.z = -3.4028235e+38f;
    self->center = s_origin;
    self->radius = 0.0f;
    for (i = 0; i < rc->count; i++) {
        Rays_WorldEnds(rc, i, &a, &b);
        v = b - a;
        len = V4_Len(v);
        rc->origins[i] = a;
        rc->lengths[i] = len;
        if (len > 0.0f)
            *(V4 *)&rc->dirs[i] = v / len;
        else
            rc->dirs[i] = s_origin;
        lo = V4_Min(V4_Min(lo, b), a);
        hi = V4_Max(V4_Max(hi, b), a);
    }
    self->center = rc->center = (hi + lo) * 0.5f;
    half = (hi - lo) * 0.5f;
    self->radius = rc->radius = V4_Len(half);
    Collision_SetHit((CollisionHit *)self->hit);
    h = (CollisionHit *)self->hit;
    h->field_00 = s_origin;
    h->field_10 = s_origin;
    h->t = 1.0f;
    h->segCount = 0;
}

/* the rays into m's space, and there against its box tree, the hits back
   in world space (written out per case in RaysHit). hit 1 on a hit; the
   record's hits from before are moved again (as the original) */
#define RAYS_TO_LOCAL(rays, m) \
    Mat_InvertRigid(inv, (m)->world); \
    for (k = 0; k < (rays)->count; k++) { \
        Mat_RotateVU(&(rays)->localDirs[k], *(const Vec4Q *)&(rays)->dirs[k], inv); \
        Mat_TransformPoint(&(rays)->localOrigins[k], &(rays)->origins[k], inv); \
    }

#define RAYS_HIT_MESH(rays, m) \
    { \
        BoxTree root; \
 \
        BoxTree_Init(&root, (m)->tree.nodes, (m)->tree.tris); \
        BoxTree_RaysHit(&(rays)->base, 0, &root, &(m)->mesh, out, 1); \
        hits = out->hits; \
        points = out->points; \
        normals = out->normals; \
        for (k = 0; k < (rays)->count; k++) { \
            if (*hits != 0) { \
                hit = 1; \
                Mat_TransformPoint(points, points, (m)->world); \
                Mat_RotateVU(normals, *(const Vec4Q *)normals, (m)->world); \
            } \
            hits++; \
            points++; \
            normals++; \
        } \
        if (hit) { \
            Mat_TransformPoint(&out->point, &out->point, (m)->world); \
            Mat_RotateVU(&out->normal, *(const Vec4Q *)&out->normal, (m)->world); \
            Mat_RotateVU(&out->field_40, *(const Vec4Q *)&out->field_40, (m)->world); \
        } \
    }

/* 0x00327820 (1988 B) the rays against obj's meshes (when the spheres
   overlap), into the rays' own hit record: nonzero when any ray hit */
static int DynamicRay_RaysHit(CollisionObject *self, CollisionObject *obj)
{
    s32 k;
    float *dists;
    MeshHierarchyCollision *hier;
    Vec4 *points, *normals;
    s32 *hits;
    s32 hit = 0, i, n;
    CollisionHit *out;
    Vec4 unused0, d;
    Vec4 inv[4];
    Vec4 unused1, unused2;
    float r;

    Vec4_Default(&unused0);
    Vec4_Default(&d);
    Vec4_Default(&unused1);
    Vec4_Default(&unused2);
    if (obj == NULL || !(obj->node.flags & GOFLAG_ACTIVE))
        return hit;
    Collision_SetHit((CollisionHit *)self->hit);
    out = g_collisionHit;
    memset(out->hits, 0, ((RaysCollision *)self)->count * 4);
    d = Vec4Diff(((RaysCollision *)self)->center, obj->center);
    r = obj->radius + ((RaysCollision *)self)->radius;
    r = r * r;
    if (!(!(VU0_DOT3(&d, &d) < r))) {
        out->t = 1.0f;
        dists = out->dists;
        for (k = 0; k < ((RaysCollision *)self)->count; k++, dists++)
            *dists = -1.0f;
        out->segCount = 0;
        switch (obj->type) {
        case COLLTYPE_SOULTREE:
            RAYS_TO_LOCAL((RaysCollision *)self, (MeshCollision *)obj)
            Mat_TransformPoint(&((RaysCollision *)self)->localCenter, &((RaysCollision *)self)->center, inv);
            RAYS_HIT_MESH((RaysCollision *)self, (MeshCollision *)obj)
            return hit;
        case COLLTYPE_HIERARCHY:
            hier = (MeshHierarchyCollision *)obj;
            n = hier->childCount;
            for (i = 0; i < n; i++) {
                obj = (CollisionObject *)hier->children[i];
                RAYS_TO_LOCAL((RaysCollision *)self, (MeshCollision *)obj)
                RAYS_HIT_MESH((RaysCollision *)self, (MeshCollision *)obj)
            }
            return hit;
        case COLLTYPE_RAY:
        case COLLTYPE_DYNAMIC_RAY:
            return hit;
        }
    }
    return 0;
}

/* 0x00327810 (16 B) shape slot 0x88: with its normal mode */
int DynamicRayCollisionObject_Collide(CollisionObject *self, CollisionObject *obj)
{
    g_collNormalMode = ((RaysCollision *)self)->normalMode;
    return DynamicRay_RaysHit(self, obj);
}

/* 0x00327ff0 (208 B) the rays drawn (field_be set): nothing left of the
   drawing */
void DynamicRayCollisionObject_Draw(CollisionObject *self)
{
    Vec4 a, b;
    s32 i;

    Vec4_Default(&a);
    Vec4_Default(&b);
    for (i = 0; i < ((RaysCollision *)self)->count; i++) {
        a = ((RaysCollision *)self)->origins[i];
        b = Vec4Sum(a, Vec4Scaled(((RaysCollision *)self)->dirs[i], ((RaysCollision *)self)->lengths[i]));
    }
}

/* 0x003280c0 (8 B) shape slot 0x8c */
int DynamicRayCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* 0x003280d0 (100 B) shape slot 0x90: drawn when shown; COLLF_TESTED off */
int DynamicRayCollisionObject_Tick(CollisionObject *self, float dt)
{
    if (self->field_be != 0)
        DynamicRayCollisionObject_Draw(self);
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* |v| over x, y and z (inlined) */
static inline float V4_Length3(const V4 &v)
{
    return SQRTF((v.x * v.x + v.y * v.y) + v.z * v.z);
}

/* 0x00328140 (1384 B) shape slot 0x94: the box of the rays' world ends
   (also the object's sphere), through the identity */
void DynamicRayCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    RaysCollision *rc = (RaysCollision *)self;
    V4 xr, yr, zr;
    Vec4 m[4];
    V4 c, h, a, b, lo, hi;
    s32 i;

    lo.x = 3.4028235e+38f;
    lo.y = 3.4028235e+38f;
    lo.z = 3.4028235e+38f;
    hi.x = -3.4028235e+38f;
    hi.y = -3.4028235e+38f;
    hi.z = -3.4028235e+38f;
    for (i = 0; i < rc->count; i++) {
        Rays_WorldEnds(rc, i, &a, &b);
        lo = V4_Min(V4_Min(lo, b), a);
        hi = V4_Max(V4_Max(hi, b), a);
    }
    h = (hi - lo) * 0.5f;
    c = (hi + lo) * 0.5f;
    self->center = c;
    self->radius = V4_Length3(h);

    /* the box through the identity: the centre and the axes' extents */
    Mat_Identity(m);
    xr = V4(h.x, 0.0f, 0.0f, 1.0f);
    yr = V4(0.0f, h.y, 0.0f, 1.0f);
    zr = V4(0.0f, 0.0f, h.z, 1.0f);
    Mat_TransformPoint(center, &c, m);
    Mat_RotateV(&xr, xr, m);
    Mat_RotateV(&yr, yr, m);
    Mat_RotateV(&zr, zr, m);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

/* 0x003286b0 (104 B) */
RayCache *RayCache_dtor(RayCache *self, short flag)
{
    if (self != NULL) {
        if (self->entries != NULL)
            Mem_Free(self->entries, kFile, 660);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00328720 (8 B) GameObject vtable slot 0: this - 8 */
CollisionObject *DynamicRayCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return DynamicRayCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004456e0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004456f8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445708 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445728 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445740 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x00445760 */
static const void *DynamicRayCollisionObject_typeinfo_bases[] = { /* 0x00445770 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *DynamicRayCollisionObject_typeinfo[2] = { "DynamicRayCollisionObject", DynamicRayCollisionObject_typeinfo_bases }; /* 0x00445798 */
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
int TireCollisionModel_KeyDownThunk(struct GameObject *, int, int);
int TireCollisionModel_TickThunk(struct GameObject *, float);
void *DynamicRayCollisionObject_vtable_8[] = { /* 0x00460178 */
    (void *)DynamicRayCollisionObject_typeinfo, (void *)-8, (void *)DynamicRayCollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)TireCollisionModel_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)TireCollisionModel_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)DynamicRayCollisionObject_dtor,
    (void *)DynamicRayCollisionObject_FreeHit, (void *)DynamicRayCollisionObject_ResetHit,
    (void *)DynamicRayCollisionObject_Collide, (void *)DynamicRayCollisionObject_KeyDown,
    (void *)DynamicRayCollisionObject_Tick, (void *)DynamicRayCollisionObject_GetBounds,
    (void *)CollisionObject_UpdateShape, (void *)CollisionObject_SetMatrix,
};
