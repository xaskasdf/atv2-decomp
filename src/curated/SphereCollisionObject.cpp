/* SphereCollisionObject.cpp - curated reconstruction of TU
 * "SphereCollisionObject.cpp" (0x32d840-0x32e66f, assert string at
 * 0x445b10): SphereCollisionObject (SphereCollision in
 * curated/bounding_box_tree.h; shape vtable 0x4603f0, node vtable 0x4603f8
 * : CollisionObject), a sphere with its own contact record (SphereHit,
 * three contacts). SoultreeHierarchyCollisionObject.cpp's code ends
 * before it; SoultreeCollisionObject.cpp follows at 0x32e670.
 *
 * It collides with a mesh's box tree or a hierarchy's children's (its box
 * first); the contacts come back from the mesh's space, each once.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/bounding_box_tree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_GetMatrixIn(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00165cd0 */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "SphereCollisionObject.cpp";

#define SPHERE_SHAPE_VTABLE     ((void **)SphereCollisionObject_vtable)
#define SPHERE_VTABLE           (SphereCollisionObject_vtable_8)
#define SHAPE_FN(o, slot, T)    VIRTUAL_CALL((o), shapeVptr, (slot), T)
#define OBJ_WORLD150(o)         ((Vec4 *)((u8 *)(o) + 0x150))      /* a hierarchy's world */

/* the vector header (static initializer 0x00450ff0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8220 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8230 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8240 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8250 (not used) */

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

/* v.x m[0] + v.y m[1] + v.z m[2], w 1 (a direction) */
static inline void Mat_RotateVec(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_ROTATE(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[1].x * a.y + m[0].x * a.x + m[2].x * a.z;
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
    VU0_Transform(out, v, m);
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

/* a vector passed by value as one quadword (copied in with lq / sq) */
typedef unsigned int SphQ128 __attribute__((mode(TI)));
struct SphVec4Q { SphQ128 q; };

/* m's rotation of v into out (inlined). v is taken by value: the caller's
   vector is copied in through the copy's address, the register the
   rotation then reads it through. The default is set here, one inline
   above the rotation: the result's address is then numbered before the
   matrix's */
static inline void SC_RotateVec(Vec4 *out, SphVec4Q v, const Vec4 *m)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    Mat_RotateVec(&r, (const Vec4 *)&v, m);
    *out = r;
}

/* the contacts found in a mesh's space (m) back in world space, each
   once; the sphere's centre noted. The record is the collision's (read
   here, declared after the counter: numbered before it) */
static inline void SphereHit_ToWorld(const Vec4 *center, const Vec4 *m)
{
    s32 i;
    SphereHit *h = (SphereHit *)g_collisionHit;

    h->center = *center;
    for (i = 0; i < h->count; i++) {
        if (h->done[i] != 0)
            continue;
        /* (the normals as quadwords from the record's start: the scaled index first) */
        SC_RotateVec(&h->normals[i], ((const SphVec4Q *)((u8 *)h + 0x30))[i], m);
        VU0_Transform(&h->points[i], &h->points[i], m);
        h->done[i] = 1;
    }
}

/* 0x0032d840 (112 B) */
CollisionObject *SphereCollisionObject_ctor(CollisionObject *self, int active)
{
    SphereCollision *s = (SphereCollision *)self;

    CollisionObject_ctor(self, active);
    self->shapeVptr = SPHERE_SHAPE_VTABLE;
    self->node.vptr = SPHERE_VTABLE;
    Vec4_Default(&s->localCenter);
    s->localCenter = s_origin;
    s->radius = 0.0f;
    s->radius2 = 0.0f;
    s->radiusScale = 0.0f;
    s->scale = 0.0f;
    s->space = NULL;
    self->type = COLL_SPHERE;
    return self;
}

/* 0x0032d8b0 (128 B) */
CollisionObject *SphereCollisionObject_dtor(CollisionObject *self, short flag)
{
    if (self != NULL) {
        self->shapeVptr = SPHERE_SHAPE_VTABLE;
        self->node.vptr = SPHERE_VTABLE;
        SHAPE_FN(self, SHAPE_SLOT_FREE_HIT, void (*)(CollisionObject *))(self);
        CollisionObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0032d930 (56 B) shape slot 0x80 */
void SphereCollisionObject_FreeHit(CollisionObject *self)
{
    if (self->hit != NULL) {
        Mem_Delete(self->hit);
        self->hit = NULL;
    }
}

/* 0x0032d970 (8 B) */
GameObject *SphereCollisionObject_SetFlags(CollisionObject *self, u32 flags)
{
    return CollisionObject_SetFlags(self, flags);
}

/* SphereHit::SphereHit (inlined) */
static inline SphereHit *SphereHit_ctor(SphereHit *h)
{
    Vec4_Default(&h->center);
    VU0_SET_DEFAULT_ARRAY(h->normals, h->points);
    VU0_SET_DEFAULT_ARRAY(h->points, h->points + 3);
    return h;
}

/* 0x0032d980 (264 B) radius about center (in space's frame, or world),
   at the identity; a record for three contacts */
void SphereCollisionObject_Set(CollisionObject *self, float radius, const Vec4 *center,
                               SoultreeNode *space)
{
    Vec4 c;
    VEC4_COPY_CTOR(&c, center);
    SphereHit *h;
    Vec4 *v;

    h = (SphereHit *)Mem_New(0xa0, kFile, 49);
    if (h != NULL)
        h = SphereHit_ctor(h);
    h->max = 3;
    h->count = 0;
    self->hit = h;
    ((SphereCollision *)self)->space = space;
    ((SphereCollision *)self)->localCenter = c;
    ((SphereCollision *)self)->radius = radius;
    ((SphereCollision *)self)->radius2 = radius * radius;
    ((SphereCollision *)self)->radiusScale = 1.0f;
    ((SphereCollision *)self)->scale = 1.0f;
    Mat_Identity(((SphereCollision *)self)->world);
}

/* 0x0032da90 (48 B) the centre and the radius anew (each when given) */
void SphereCollisionObject_SetCenterRadius(CollisionObject *self, const Vec4 *center,
                                          const float *radius)
{
    SphereCollision *s = (SphereCollision *)self;
    float r;

    if (center != NULL)
        s->localCenter = *center;
    if (radius != NULL) {
        r = *radius;
        s->radius = r;
        s->radius2 = r * r;
    }
}

/* 0x0032dac0 (76 B) shape slot 0x84: COLLF_HIT off, the record selected,
   no contacts */
void SphereCollisionObject_ResetHit(CollisionObject *self)
{
    BIT_OF(self->collFlags, 0, 5) = 0;
    Collision_SetHit((CollisionHit *)self->hit);
    ((SphereHit *)self->hit)->count = 0;
}

/* (x, y, z, 1) from three floats (inlined) */
static inline void SC_SetPoint(float *v, const float *s)
{
    v[0] = s[0];
    v[1] = s[1];
    v[2] = s[2];
    v[3] = 1.0f;
}

/* 0x0032db10 (868 B) the sphere (in world space) against obj's box: a
   mesh's root box, a hierarchy's, a segments object's root box (or its
   segment), a ray's sphere, a sphere, a box (the scaled centre) */
int SphereCollisionObject_Overlaps(CollisionObject *self, CollisionObject *obj)
{
    V4 p;

    Mat_TransformPoint(&p, &((SphereCollision *)self)->localCenter, ((SphereCollision *)self)->world);
    switch (obj->type) {
    case COLL_SPHERE: {
        SphereCollision *o = (SphereCollision *)obj;

        return Sphere_SphereHit(&((SphereCollision *)self)->localCenter, ((SphereCollision *)self)->world, &o->localCenter, o->world, ((SphereCollision *)self)->radius,
                                o->radius);
    }
    case COLL_BOX: {
        BoxCollision *b = (BoxCollision *)obj;
        V4 sp;

        sp = *(const V4 *)&((SphereCollision *)self)->localCenter * ((SphereCollision *)self)->scale;
        Mat_TransformPoint(&sp, &sp, ((SphereCollision *)self)->world);
        return Box_SphereHit(&b->center, &b->half, &sp, b->world, ((SphereCollision *)self)->radius, ((SphereCollision *)self)->radius2);
    }
    case COLLTYPE_DYNAMIC_RAY: {
        CollisionObject *o = obj;
        Vec4 unused[4];

        Mat_Identity(unused);
        return Sphere_SphereHit(&((SphereCollision *)self)->localCenter, ((SphereCollision *)self)->world, &o->center, unused, ((SphereCollision *)self)->radius,
                                ((RaysCollision *)o)->radius);
    }
    case COLLTYPE_SOULTREE: {
        MeshCollision *m = (MeshCollision *)obj;
        Vec4 c, h;

        SC_SetPoint((float *)&c, m->tree.nodes[0].center);
        SC_SetPoint((float *)&h, m->tree.nodes[0].half);
        return Box_SphereHit(&c, &h, &p, OBJ_WORLD150(m), ((SphereCollision *)self)->radius, ((SphereCollision *)self)->radius2);
    }
    case COLLTYPE_HIERARCHY: {
        MeshHierarchyCollision *hc = (MeshHierarchyCollision *)obj;

        return Box_SphereHit(&hc->boxCenter, &hc->boxHalf, &p, OBJ_WORLD150(hc), ((SphereCollision *)self)->radius,
                             ((SphereCollision *)self)->radius2);
    }
    case COLLTYPE_RAY: {
        RayCollision *ray = (RayCollision *)obj;
        V4 c, h;

        if (ray->nodes != NULL) {
            SC_SetPoint((float *)&c, ray->nodes[0].center);
            SC_SetPoint((float *)&h, ray->nodes[0].half);
        } else {
            c = (((const V4 *)ray->segs)[1] + ((const V4 *)ray->segs)[0]) * 0.5f;
            h = (((const V4 *)ray->segs)[1] - ((const V4 *)ray->segs)[0]) * 0.5f;
        }
        return Box_SphereHit(&c, &h, &p, ray->world, ((SphereCollision *)self)->radius, ((SphereCollision *)self)->radius2);
    }
    }
    return 0;
}

/* 0x0032de90 (728 B) the sphere against obj (active): a mesh's tree, or
   a hierarchy's box then each child's tree; the contacts back in world
   space */
static int Sphere_Hit(CollisionObject *self, CollisionObject *obj)
{
    if (!(obj->node.flags & GOFLAG_ACTIVE))
        return 0;
    switch (obj->type) {
    case COLLTYPE_SOULTREE: {
        MeshCollision *m = (MeshCollision *)obj;
        BoxTree tree;

        BoxTree_Init(&tree, m->tree.nodes, m->tree.tris);
        if (BoxTree_SphereHit(&self->center, 0, &tree, m->world, &m->mesh, 1, ((SphereCollision *)self)->radius,
                              ((SphereCollision *)self)->radius2)) {
            SphereHit_ToWorld(&self->center, m->world);
            return 1;
        }
        return 0;
    }
    case COLLTYPE_HIERARCHY: {
        MeshHierarchyCollision *hier = (MeshHierarchyCollision *)obj;
        s32 i;

        if (Box_SphereHit(&hier->boxCenter, &hier->boxHalf, &self->center, OBJ_WORLD150(hier),
                          ((SphereCollision *)self)->radius, ((SphereCollision *)self)->radius2)) {
            for (i = 0; i < hier->childCount; i++) {
                MeshCollision *m = hier->children[i];
                BoxTree tree;

                BoxTree_Init(&tree, m->tree.nodes, m->tree.tris);
                if (BoxTree_SphereHit(&self->center, 0, &tree, m->world, &m->mesh, 1,
                                      ((SphereCollision *)self)->radius, ((SphereCollision *)self)->radius2)) {
                    SphereHit_ToWorld(&self->center, m->world);
                    return 1;
                }
            }
        }
        return 0;
    }
    }
    return 0;
}

/* 0x0032de80 (8 B) shape slot 0x88 */
int SphereCollisionObject_Collide(CollisionObject *self, CollisionObject *obj)
{
    return Sphere_Hit(self, obj);
}

/* 0x0032e170 (8 B) shape slot 0x8c */
int SphereCollisionObject_KeyDown(CollisionObject *self, s32 a, s32 b)
{
    return CollisionObject_KeyDown(self, a, b);
}

/* 0x0032e180 (200 B) shape slot 0x90: drawn when marked and shown (its
   scaled centre placed; nothing left of the drawing); COLLF_TESTED off */
int SphereCollisionObject_Tick(CollisionObject *self, float dt)
{
    SphereCollision *s = (SphereCollision *)self;
    Vec4 p;

    if (BIT_OF(self->collFlags, 0, 6) && self->field_be != 0) {
        {
            Vec4 t_;
            VEC4_SET(&t_, s->scale * s->localCenter.x, s->scale * s->localCenter.y, s->scale * s->localCenter.z, 1.0f);
            p = t_;
        }
        Mat_TransformPoint(&p, &s->localCenter, s->world);
    }
    BIT_OF(self->collFlags, 0, 4) = 0;
    return GameObject_Tick(&self->node, dt);
}

/* 0x0032e250 (16 B) the shape placed (its slot 0x98) */
void SphereCollisionObject_Update(CollisionObject *self)
{
    SHAPE_FN(self, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(self);
}

/* 0x0032e260 (160 B) shape slot 0x9c: placed at m (NULL: the identity);
   the object's sphere */
void SphereCollisionObject_SetMatrix(CollisionObject *self, const Vec4 *m)
{
    SphereCollision *s = (SphereCollision *)self;

    if (m == NULL) {
        Mat_Identity(s->world);
    } else {
        VU0_MATCOPY(s->world, m);
    }
    self->center = s->localCenter;
    self->radius = s->radius;
    Mat_TransformPoint(&self->center, &self->center, s->world);
}

/* 0x0032e300 (100 B) shape slot 0x98: at its space's matrix (or the
   identity) */
void SphereCollisionObject_Place(CollisionObject *self)
{
    SphereCollision *s = (SphereCollision *)self;
    Vec4 m[4];

    if (s->space != NULL)
        {
        SoultreeObject_GetMatrixIn(s->space, NULL, m);
        SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self, m);
    }
    else
        {
        SHAPE_FN(self, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(self,
                                                                                       NULL);
    }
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

/* 0x0032e370 (712 B) shape slot 0x94: the (scaled) radius's cube about
   the scaled centre, through world */
void SphereCollisionObject_GetBounds(CollisionObject *self, Vec4 *center, Vec4 *half)
{
    SphereCollision *s = (SphereCollision *)self;
    Vec4 c, e, xr, yr, zr;
    float r;

    c = Vec4Make(s->scale * s->localCenter.x, s->scale * s->localCenter.y, s->scale * s->localCenter.z, 1.0f);
    r = s->radius * s->radiusScale;
    e = Vec4Scaled(Vec4Make(1.0f, 1.0f, 1.0f, 1.0f), r);
    VU0_SET_DEFAULT(&xr);
    VU0_SET_DEFAULT(&yr);
    VU0_SET_DEFAULT(&zr);
    xr = Vec4Make(e.x, 0.0f, 0.0f, 1.0f);
    yr = Vec4Make(0.0f, e.y, 0.0f, 1.0f);
    zr = Vec4Make(0.0f, 0.0f, e.z, 1.0f);
    Mat_TransformPoint(center, &c, s->world);
    Mat_RotateV(&xr, xr, s->world);
    Mat_RotateV(&yr, yr, s->world);
    Mat_RotateV(&zr, zr, s->world);
    half->x = FABSF(zr.x) + (FABSF(xr.x) + FABSF(yr.x));
    half->y = FABSF(zr.y) + (FABSF(xr.y) + FABSF(yr.y));
    half->z = FABSF(zr.z) + (FABSF(xr.z) + FABSF(yr.z));
}

/* ============================================================ thunks */

/* 0x0032e640 (8 B) GameObject vtable slot 23: this - 8 */
int SphereCollisionObject_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return SphereCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x0032e650 (8 B) GameObject vtable slot 12 */
int SphereCollisionObject_TickThunk(GameObject *go, float dt)
{
    return SphereCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x0032e660 (8 B) GameObject vtable slot 0 */
CollisionObject *SphereCollisionObject_DtorThunk(GameObject *go, short flag)
{
    return SphereCollisionObject_dtor((CollisionObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00445b78 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00445b90 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00445ba0 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00445bc8 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x00445be0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x00445c00 */
static const void *SphereCollisionObject_typeinfo_bases[] = { /* 0x00445c10 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *SphereCollisionObject_typeinfo[2] = { "SphereCollisionObject", SphereCollisionObject_typeinfo_bases }; /* 0x00445c38 */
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
void *SphereCollisionObject_vtable_8[] = {    /* 0x004603f8 */
    (void *)SphereCollisionObject_typeinfo, (void *)-8, (void *)SphereCollisionObject_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)SphereCollisionObject_TickThunk,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)SphereCollisionObject_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)SphereCollisionObject_dtor,
    (void *)SphereCollisionObject_FreeHit, (void *)SphereCollisionObject_ResetHit,
    (void *)SphereCollisionObject_Collide, (void *)SphereCollisionObject_KeyDown,
    (void *)SphereCollisionObject_Tick, (void *)SphereCollisionObject_GetBounds,
    (void *)SphereCollisionObject_Place, (void *)SphereCollisionObject_SetMatrix,
};
