/* RadiusLineCollisionObject.cpp - curated reconstruction of the TU at
 * 0x32aa50-0x32b61f (no asserts; the name is the class's):
 * RadiusLineCollisionObject (RadiusLineCollision in
 * curated/collision_object.h; shape vtable 0x4602b0, node vtable
 * 0x4602b8 : CollisionObject), a capsule. RayCollisionObject.cpp ends
 * before it; SoultreeHierarchyCollisionObject.cpp follows at 0x32b620.
 *
 * It collides (spheres overlapping) with a mesh's box tree or a
 * hierarchy's children's (its box first); others never.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/bounding_box_tree.h"  /* BoxTree_CapsuleHit, Box_CapsuleHit */
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Mem_Delete */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

#define RLINE_SHAPE_VTABLE      ((void **)RadiusLineCollisionObject_vtable)
#define RLINE_VTABLE            (RadiusLineCollisionObject_vtable_8)
#define OBJ_WORLD150(o)         ((Vec4 *)((u8 *)(o) + 0x150))      /* a hierarchy's world */

/* the vector header (static initializer 0x00450ef0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b81a0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b81b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b81c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b81d0 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
#endif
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

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z + m[3].x;
    r.y = m[0].y * a.x + m[1].y * a.y + m[3].y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[3].z + m[2].z * a.z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* 0x0032aa50 (128 B) */
CollisionObject *RadiusLineCollisionObject_ctor(CollisionObject *self, int active)
{
    RadiusLineCollision *r = (RadiusLineCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = RLINE_SHAPE_VTABLE;
    self->node.vptr = RLINE_VTABLE;
    Vec4_Default(&r->a);
    Vec4_Default(&r->b);
    r->a = s_origin;
    r->b = s_origin;
    r->radius = 0.0f;
    r->radius2 = 0.0f;
    r->radiusScale = 0.0f;
    r->scale = 0.0f;
    self->type = COLLTYPE_RADIUS_LINE;
    return self;
}

/* 0x0032aad0 (128 B) */
CollisionObject *RadiusLineCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = RLINE_SHAPE_VTABLE;
        self->node.vptr = RLINE_VTABLE;
        VIRTUAL_CALL(self, shapeVptr, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0032ab50 (8 B) */
GameObject *RadiusLineCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    return CollisionObject_SetFlags(self, flags);
}

/* 0x0032ab60 (160 B) the capsule a .. b of radius, at the identity */
void RadiusLineCollisionObject_Set(CollisionObject *self, float radius, const Vec4 *a,
                                   const Vec4 *b)
{
    RadiusLineCollision *r = (RadiusLineCollision *)self;
    Vec4 pa, pb;

    VEC4_COPY_CTOR2(&pa, a, &pb, b);

    VIRTUAL_CALL(self, shapeVptr, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
    r->a = pa;
    r->b = pb;
    r->radius = radius;
    r->radius2 = radius * radius;
    r->radiusScale = 1.0f;
    r->scale = 1.0f;
    Mat_Identity(r->world);
}

/* |v| (inlined) */
static inline float RadiusLine_Length(const V4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* the distance from c to the segment a-b (inlined) */
static inline float RadiusLine_Distance(const V4 &a, const V4 &b, const V4 &c)
{
    V4 d = b - a;
    float t = VU0_DOT3(&d, &(c - a)) / VU0_DOT3(&d, &d);

    t = FMIN(t, 1.0f);
    t = FMAX(t, 0.0f);
    return RadiusLine_Length(c - (d * t + a));
}

/* 0x0032ac10 (796 B) the capsule against obj (active): when the gap from
   obj's centre to the segment is under both radii, a mesh's tree, or a
   hierarchy's box then each child's tree */
int RadiusLine_Hit(CollisionObject *self, CollisionObject *obj)
{
    MeshHierarchyCollision *hier;
    MeshCollision *m;
    float dist;
    s32 i;

    if (!(obj->node.flags & GOFLAG_ACTIVE))
        return 0;
    V4 seg[2];

    *(Vec4 *)&seg[0] = ((RadiusLineCollision *)self)->a;
    *(Vec4 *)&seg[1] = ((RadiusLineCollision *)self)->b;
    dist = RadiusLine_Distance(seg[0], seg[1], *(V4 *)&obj->center);
    if (dist < ((RadiusLineCollision *)self)->radius + obj->radius) {
        switch (obj->type) {
        case COLLTYPE_SOULTREE: {
            BoxTree tree;

            m = (MeshCollision *)obj;
            BoxTree_Init(&tree, m->tree.nodes, m->tree.tris);
            if (BoxTree_CapsuleHit(seg, 0, &tree, m->world, &m->mesh, ((RadiusLineCollision *)self)->radius, ((RadiusLineCollision *)self)->radius2))
                return 1;
            break;
        }
        case COLLTYPE_HIERARCHY:
            hier = (MeshHierarchyCollision *)obj;
            if (Box_CapsuleHit(&hier->boxCenter, &hier->boxHalf, seg, OBJ_WORLD150(hier), ((RadiusLineCollision *)self)->radius, ((RadiusLineCollision *)self)->radius2)) {
                for (i = 0; i < hier->childCount; i++) {
                    BoxTree tree;

                    m = hier->children[i];
                    BoxTree_Init(&tree, m->tree.nodes, m->tree.tris);
                    if (BoxTree_CapsuleHit(seg, 0, &tree, m->world, &m->mesh, ((RadiusLineCollision *)self)->radius, ((RadiusLineCollision *)self)->radius2))
                        return 1;
                }
            }
        }
    }
    return 0;
}

/* 0x0032ac00 (8 B) shape slot 0x88 */
int RadiusLineCollisionObject_Collide(CollisionObject *self, CollisionObject *obj)
{
    return RadiusLine_Hit(self, obj);
}

/* a vector's x, y and z times k, w 1, as a temporary */
struct Vec4Times : Vec4 {
    Vec4Times(const Vec4 &v, float k) { VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};
static inline void Vec4_TransformI(Vec4 *out, const Vec4 *in, const Vec4 *m)
{
    VU0_TRANSFORM(out, in, m);
}

/* 0x0032af30 (444 B) the capsule drawn (field_be set): nothing left of the
   drawing */
void RadiusLine_Draw(CollisionObject *self)
{
    Vec4 a, b, d, n, p;
    s32 i;

    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    Vec4_TransformI(&a, &((RadiusLineCollision *)self)->a, ((RadiusLineCollision *)self)->world);
    Vec4_TransformI(&b, &((RadiusLineCollision *)self)->b, ((RadiusLineCollision *)self)->world);
    d = Vec4Diff(b, a);
    Vec4_Default(&n);
    VU0_Normalize(&n, &d);
    for (i = 0; i < 10; i++) {
        Vec4_Default(&p);
        p = Vec4Sum(a, Vec4Scaled(Vec4Times(d, 0.1f), (float)i));
    }
}

/* 0x0032b0f0 (8 B) shape slot 0x8c */
int RadiusLineCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* 0x0032b100 (100 B) shape slot 0x90: drawn when shown; COLLF_TESTED off */
int RadiusLineCollisionObject_Tick(CollisionObject *self, float dt)
{
    if (self->field_be != 0)
        RadiusLine_Draw(self);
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

/* 0x0032b170 (1148 B) shape slot 0x94: the ends' box (scaled), widened by
   the (scaled) radius, through world */
void RadiusLineCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    RadiusLineCollision *r = (RadiusLineCollision *)self;
    Vec4 xr, yr, zr, c, h, u0, u1, u2, u3, lo, hi, a, b;
    float rad;

    VU0_SET_DEFAULT(&xr);
    VU0_SET_DEFAULT(&yr);
    VU0_SET_DEFAULT(&zr);
    VU0_SET_DEFAULT(&c);
    VU0_SET_DEFAULT(&h);
    VU0_SET_DEFAULT(&u0);
    VU0_SET_DEFAULT(&u1);
    VU0_SET_DEFAULT(&u2);
    VU0_SET_DEFAULT(&u3);
    VU0_SET_DEFAULT(&lo);
    VU0_SET_DEFAULT(&hi);
    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    a = Vec4Make(r->scale * r->a.x, r->scale * r->a.y, r->scale * r->a.z, 1.0f);
    b = Vec4Make(r->scale * r->b.x, r->scale * r->b.y, r->scale * r->b.z, 1.0f);
    rad = r->radius * r->radiusScale;
    if (a.x < b.x) {
        lo.x = a.x - rad;
        hi.x = b.x + rad;
    } else {
        lo.x = b.x - rad;
        hi.x = a.x + rad;
    }
    if (a.y < b.y) {
        lo.y = a.y - rad;
        hi.y = b.y + rad;
    } else {
        lo.y = b.y - rad;
        hi.y = a.y + rad;
    }
    if (a.z < b.z) {
        lo.z = a.z - rad;
        hi.z = b.z + rad;
    } else {
        lo.z = b.z - rad;
        hi.z = a.z + rad;
    }
    c = Vec4Scaled(Vec4Make(lo.x + hi.x, lo.y + hi.y, lo.z + hi.z, 1.0f), 0.5f);
    h = Vec4Scaled(Vec4Make(hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, 1.0f), 0.5f);
    xr = Vec4Make(h.x, 0.0f, 0.0f, 1.0f);
    yr = Vec4Make(0.0f, h.y, 0.0f, 1.0f);
    zr = Vec4Make(0.0f, 0.0f, h.z, 1.0f);
    Mat_TransformPoint(center, &c, r->world);
    Mat_RotateV(&xr, xr, r->world);
    Mat_RotateV(&yr, yr, r->world);
    Mat_RotateV(&zr, zr, r->world);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

/* ============================================================ thunks */

/* 0x0032b5f0 (8 B) GameObject vtable slot 23: this - 8 */
int RadiusLineCollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return RadiusLineCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x0032b600 (8 B) GameObject vtable slot 12 */
int RadiusLineCollisionObject_TickThunk(GameObject *go, float dt)
{
    return RadiusLineCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x0032b610 (8 B) GameObject vtable slot 0 */
CollisionObject *RadiusLineCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return RadiusLineCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00445920 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00445938 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445948 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445968 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445980 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x004459a0 */
static const void *RadiusLineCollisionObject_typeinfo_bases[] = { /* 0x004459b0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *RadiusLineCollisionObject_typeinfo[2] = { "RadiusLineCollisionObject", RadiusLineCollisionObject_typeinfo_bases }; /* 0x004459d8 */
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
void *RadiusLineCollisionObject_vtable_8[] = { /* 0x004602b8 */
    (void *)RadiusLineCollisionObject_typeinfo, (void *)-8, (void *)RadiusLineCollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)RadiusLineCollisionObject_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)RadiusLineCollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)RadiusLineCollisionObject_dtor,
    (void *)CollisionObject_FreeHit, (void *)CollisionObject_ResetHit,
    (void *)RadiusLineCollisionObject_Collide, (void *)RadiusLineCollisionObject_KeyDown,
    (void *)RadiusLineCollisionObject_Tick, (void *)RadiusLineCollisionObject_GetBounds,
    (void *)CollisionObject_UpdateShape, (void *)CollisionObject_SetMatrix,
};
