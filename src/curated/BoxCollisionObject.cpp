/* BoxCollisionObject.cpp - curated reconstruction of TU
 * "BoxCollisionObject.cpp" (0x325f10-0x326baf, no asserts):
 * BoxCollisionObject (BoxCollision in curated/collision_object.h; shape
 * vtable 0x4600d0, node vtable 0x4600d8 : CollisionObject), a box
 * (center +- half in the space of its matrix), the shape of the boxed
 * triggers. The projection helpers end before it;
 * DynamicRayCollisionObject.cpp follows.
 *
 * Of the shapes only a mesh collides with it (the mesh's own box test);
 * Overlaps tells whether another shape's bounds touch it.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/bounding_box_tree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

#define BOX_SHAPE_VTABLE        ((void **)BoxCollisionObject_vtable)
#define BOX_VTABLE              (BoxCollisionObject_vtable_8)
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)

/* the vector header (static initializer 0x00450d70) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b80e0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b80f0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8100 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8110 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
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

/* out = a x b for a rigid a (rows 0-2 without their w; VU0) */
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

/* 0x00325f10 (112 B) */
CollisionObject *BoxCollisionObject_ctor(CollisionObject *self, int active)
{
    BoxCollision *b = (BoxCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = BOX_SHAPE_VTABLE;
    self->node.vptr = BOX_VTABLE;
    Vec4_Default(&b->center);
    Vec4_Default(&b->half);
    b->center = s_origin;
    b->half = s_origin;
    self->type = COLL_BOX;
    return self;
}

/* 0x00325f80 (128 B) */
CollisionObject *BoxCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = BOX_SHAPE_VTABLE;
        self->node.vptr = BOX_VTABLE;
        SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00326000 (56 B) shape slot 0x80 */
void BoxCollisionObject_FreeHit(CollisionObject *self)
{
    if (self->hit != NULL) {
        Mem_Delete(self->hit);
        self->hit = NULL;
    }
}

/* 0x00326040 (8 B) */
GameObject *BoxCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    return CollisionObject_SetFlags(self, flags);
}

/* 0x00326050 (124 B) the box center +- half, at the identity */
void BoxCollisionObject_SetBox(CollisionObject *self, const Vec4 *center, const Vec4 *half)
{
    BoxCollision *b = (BoxCollision *)self;
    Vec4 c, h;

    VEC4_COPY_CTOR2(&c, center, &h, half);

    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
    b->center = c;
    b->half = h;
    Mat_Identity(b->world);
}

/* 0x003260d0 (40 B) the center and half (NULL keeps one) */
void BoxCollisionObject_SetExtents(CollisionObject *self, const Vec4 *center, const Vec4 *half)
{
    BoxCollision *b = (BoxCollision *)self;

    if (center != NULL)
        b->center = *center;
    if (half != NULL)
        b->half = *half;
}

/* a point from three floats, w 1 (inlined) */
static inline void SC_SetPoint(float *v, const float *s)
{
    v[0] = s[0];
    v[1] = s[1];
    v[2] = s[2];
    v[3] = 1.0f;
}

/* 0x00326100 (1676 B) the box against obj's bounds: a mesh's root box and
   a hierarchy's box (both through the matrix at +0x150), a segment set's
   root box (or its one segment's), another box, the rays' and a sphere's
   spheres (the radius squared afresh); a capsule never */
int BoxCollisionObject_Overlaps(CollisionObject *self, CollisionObject *obj)
{
    MeshCollision *mesh;
    MeshHierarchyCollision *hier;
    RayCollision *ray;
    SphereCollision *sph;
    RaysCollision *rays;
    BoxCollision *box;
    Vec4 m[4];
    Vec4 c, h, p;
    BoxTree tree;
    const BoxTreeNode *n;
    const float *seg;
    float r;

    Vec4_Default(&c);
    Vec4_Default(&h);
    switch (obj->type) {
    case COLL_SPHERE:
        sph = (SphereCollision *)obj;
        Vec4_Default(&p);
        p = Vec4Scaled(sph->localCenter, sph->scale);
        Mat_TransformPoint(&p, &p, sph->world);
        r = sph->radius;
        return Box_SphereHit(&((BoxCollision *)self)->center, &((BoxCollision *)self)->half, &p, ((BoxCollision *)self)->world, r, r * r);
    case COLL_BOX:
        box = (BoxCollision *)obj;
        Mat_InvertRigid(m, ((BoxCollision *)self)->world);
        Mat_MulRigid(m, box->world, m);
        return Box_BoxHitSpr(&((BoxCollision *)self)->center, &((BoxCollision *)self)->half, &box->center, &box->half, m);
    case COLLTYPE_DYNAMIC_RAY:
        rays = (RaysCollision *)obj;
        r = rays->radius;
        return Box_SphereHit(&((BoxCollision *)self)->center, &((BoxCollision *)self)->half, &rays->center, ((BoxCollision *)self)->world, r,
                             r * r);
    case COLLTYPE_SOULTREE:
        mesh = (MeshCollision *)obj;
        BoxTree_Init(&tree, mesh->tree.nodes, mesh->tree.tris);
        n = &tree.nodes[mesh->mesh.root];
        Mat_InvertRigid(m, ((BoxCollision *)self)->world);
        Mat_MulRigid(m, mesh->placement, m);
        SC_SetPoint((float *)&c, n->center);
        SC_SetPoint((float *)&h, n->half);
        return Box_BoxHitSpr(&((BoxCollision *)self)->center, &((BoxCollision *)self)->half, &c, &h, m);
    case COLLTYPE_HIERARCHY:
        hier = (MeshHierarchyCollision *)obj;
        Mat_InvertRigid(m, ((BoxCollision *)self)->world);
        Mat_MulRigid(m, hier->world, m);
        return Box_BoxHitSpr(&((BoxCollision *)self)->center, &((BoxCollision *)self)->half, &hier->boxCenter, &hier->boxHalf, m);
    case COLLTYPE_RAY:
        ray = (RayCollision *)obj;
        if (ray->nodes != NULL) {
            SC_SetPoint((float *)&c, ray->nodes[0].center);
            SC_SetPoint((float *)&h, ray->nodes[0].half);
        } else {
            *(V4 *)&c = (((const V4 *)ray->segs)[1] + ((const V4 *)ray->segs)[0]) * 0.5f;
            *(V4 *)&h = (((const V4 *)ray->segs)[1] - ((const V4 *)ray->segs)[0]) * 0.5f;
        }
        Mat_InvertRigid(m, ((BoxCollision *)self)->world);
        Mat_MulRigid(m, ray->world, m);
        return Box_BoxHitSpr(&((BoxCollision *)self)->center, &((BoxCollision *)self)->half, &c, &h, m);
    }
    return 0;
}

/* 0x003267a0 (56 B) only a mesh: its box test */
static int Box_Hit(CollisionObject *self, CollisionObject *obj)
{
    if (obj->type == COLLTYPE_SOULTREE)
        return SoultreeCollisionObject_BoxHit(obj, self);
    return 0;
}

/* 0x00326790 (8 B) shape slot 0x88 */
int BoxCollisionObject_Collide(CollisionObject *self, CollisionObject *obj)
{
    return Box_Hit(self, obj);
}

/* 0x003267e0 (8 B) shape slot 0x8c */
int BoxCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* 0x003267f0 (36 B) shape slot 0x90: COLLF_TESTED off */
int BoxCollisionObject_Tick(CollisionObject *self, float dt)
{
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* 0x00326820 (32 B) at the identity */
void BoxCollisionObject_Update(CollisionObject *self)
{
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, NULL);
}

/* 0x00326840 (204 B) shape slot 0x9c: placed at m (NULL: the identity);
   the sphere about the box (through m) */
void BoxCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m)
{
    BoxCollision *b = (BoxCollision *)self;
    float r;
    s32 i;

    if (m == NULL) {
        Mat_Identity(b->world);
    } else {
        VU0_MATCOPY(b->world, m);
    }
    self->center = b->center;
    r = SQRTF((b->half.x * b->half.x + b->half.y * b->half.y) + b->half.z * b->half.z);
    self->radius = r;
    Mat_TransformPoint(&self->center, &self->center, b->world);
}

/* 0x00326910 (32 B) shape slot 0x98: at the identity (as Update) */
void BoxCollisionObject_Place(CollisionObject *self)
{
    SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, NULL);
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

/* 0x00326930 (584 B) shape slot 0x94: the box through world */
void BoxCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    BoxCollision *b = (BoxCollision *)self;
    Vec4 xr, yr, zr;

    VU0_SET_DEFAULT(&xr);
    VU0_SET_DEFAULT(&yr);
    VU0_SET_DEFAULT(&zr);
    xr = Vec4Make(b->half.x, 0.0f, 0.0f, 1.0f);
    yr = Vec4Make(0.0f, b->half.y, 0.0f, 1.0f);
    zr = Vec4Make(0.0f, 0.0f, b->half.z, 1.0f);
    Mat_TransformPoint(center, &b->center, b->world);
    Mat_RotateV(&xr, xr, b->world);
    Mat_RotateV(&yr, yr, b->world);
    Mat_RotateV(&zr, zr, b->world);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

/* ============================================================ thunks */

/* 0x00326b80 (8 B) GameObject vtable slot 23: this - 8 */
int BoxCollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return BoxCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x00326b90 (8 B) GameObject vtable slot 12 */
int BoxCollisionObject_TickThunk(GameObject *go, float dt)
{
    return BoxCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x00326ba0 (8 B) GameObject vtable slot 0 */
CollisionObject *BoxCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return BoxCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004455c8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004455e0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004455f0 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445618 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445630 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x00445650 */
static const void *BoxCollisionObject_typeinfo_bases[] = {   /* 0x00445660 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *BoxCollisionObject_typeinfo[2] = { "BoxCollisionObject", BoxCollisionObject_typeinfo_bases };  /* 0x00445688 */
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
void *BoxCollisionObject_vtable_8[] = {       /* 0x004600d8 */
    (void *)BoxCollisionObject_typeinfo, (void *)-8, (void *)BoxCollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)BoxCollisionObject_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)BoxCollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)BoxCollisionObject_dtor,
    (void *)BoxCollisionObject_FreeHit, (void *)CollisionObject_ResetHit, (void *)BoxCollisionObject_Collide,
    (void *)BoxCollisionObject_KeyDown, (void *)BoxCollisionObject_Tick, (void *)BoxCollisionObject_GetBounds,
    (void *)BoxCollisionObject_Place, (void *)BoxCollisionObject_SetMatrix,
};
