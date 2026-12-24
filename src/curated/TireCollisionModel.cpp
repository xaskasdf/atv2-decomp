/* TireCollisionModel.cpp - curated reconstruction of TU
 * "TireCollisionModel.cpp" (0x1ebb30-0x1ec1ff; the name is the class's):
 * TireCollisionModel (shape vtable 0x456150, node vtable 0x456158 :
 * DynamicRayCollisionObject, see curated/quad_vehicle.h), a quad tire's
 * ray. QuadzillaVehicle.cpp ends before it; TireModel.cpp follows at
 * 0x1ec200.
 *
 * Each physics step the ray runs from the suspension's top (travel above
 * the wheel, against its down axis) to the wheel's bottom (radius below),
 * in the body's model space placed at the wheel. The tire's contact is
 * first the terrain's ground under the wheel; with the ray enabled (the
 * quad has objects near), a hit (not on "MUD") moves it onto the object.
 * The contact callback notes the object hit, the mud met (where, for the
 * spray) and the rigid body under the tire (a physics body, not static).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/soultree.h"
#include "curated/psx_render.h"         /* Mem_Delete */
#include "curated/v4.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

/* a struct read through its own pointer, assigned straight (inlined) */
template <class T> static inline void VFrom_(T *dst, const T *src)
{
    const T *s = src;

    *dst = *s;
}

extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */

#define TCM_SHAPE_VTABLE        ((void **)TireCollisionModel_vtable)
#define TCM_VTABLE              (TireCollisionModel_vtable_8)

/* the vector header and the mud's collision group (static initializer
   0x0044ec60) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7160 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7170 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7180 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7190 (not used) */
u32   g_mudGroup = CollisionGroups_Add(g_collisionGroups, "MUD");                /* 0x004a71a0 */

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

/* m (rows) times the point v, w 1 (VU0) */
static inline void Mat_TransformPoint(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_TRANSFORM(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[3].x + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[2].y * a.z + m[3].y;
    r.z = m[0].z * a.x + m[1].z * a.y + m[3].z + m[2].z * a.z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* 0x001ebb30 (116 B) the ray's contact callback (self's owner is self):
   the object hit; on "MUD", where (and its normal); else, a physics body
   that is not static, its rigid body is the one under the tire */
static void TireCollisionModel_OnContact(CollisionObject *self, CollisionObject *other)
{
    TireCollisionModel *tc = (TireCollisionModel *)self->owner;
    CollisionHit *hit;

    tc->hitObject = other;
    if (other->field_80 & g_mudGroup) {
        hit = (CollisionHit *)self->hit;
        tc->inMud = 1;
        tc->mudPoint = hit->point;
        tc->mudNormal = hit->normal;
    } else if (!(other->field_80 & g_collStaticObject) && (other->field_80 & g_collPhysicsBody)) {
        tc->touching = (PhysicsRigidBody *)other->field_7c;
    }
}

/* 0x001ebbb0 (148 B) */
TireCollisionModel *TireCollisionModel_ctor(TireCollisionModel *self, int active)
{
    DynamicRayCollisionObject_ctor(&self->base, active);
    self->base.shapeVptr = TCM_SHAPE_VTABLE;
    self->base.node.vptr = TCM_VTABLE;
    Vec4_Default(&self->mudPoint);
    Vec4_Default(&self->mudNormal);
    Vec4_Default(&self->offset);
    self->field_120 = 0;
    self->enabled = 1;
    self->tire = NULL;
    self->touching = NULL;
    self->hitObject = NULL;
    self->nearCount = NULL;
    self->near = NULL;
    self->inMud = 0;
    self->mudPoint = s_origin;
    self->mudNormal = s_axisY;
    return self;
}

/* 0x001ebc50 (108 B) */
TireCollisionModel *TireCollisionModel_dtor(TireCollisionModel *self, short flag)
{
    if (self != NULL) {
        self->base.shapeVptr = TCM_SHAPE_VTABLE;
        self->base.node.vptr = TCM_VTABLE;
        DynamicRayCollisionObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ebcc0 (100 B) the ray collides (and is a trigger) for tire, over
   terrain */
GameObject *TireCollisionModel_Init(TireCollisionModel *self, TireModel *tire,
                                    struct Terrain *terrain)
{
    DynamicRayCollisionObject_SetFlags(&self->base, 2);
    CollisionObject_AddGroup(&self->base, g_collTrigger);
    self->tire = tire;
    self->terrain = terrain;
    {
        GameObject *g = (GameObject *)self;         /* the upcast: NULL stays NULL */

        if (self != NULL)
            g = &self->base.node;
        return g;
    }
}

/* 0x001ebd30 (92 B) shape slot 0xa0: the ray's offset from the wheel; with
   a tire, the ray (2) and the contact callback */
void TireCollisionModel_SetOffset(TireCollisionModel *self, const Vec4 *offset)
{
    Vec4 o;
    VEC4_COPY_SQ(&o, offset);

    if (self->tire != NULL) {
        self->offset = o;
        DynamicRayCollisionObject_SetRays(&self->base, 2, NULL, NULL);
        self->base.onContact = TireCollisionModel_OnContact;
        self->base.owner = self;
    }
}

/* m set to the identity: an identity built in a local, copied, then stored
   with VU0 (the original's by-value identity matrix) (inlined) */
static inline void Mat_SetIdentity(Vec4 *m)
{
    Vec4 id[4];
    Vec4 r[4];

    Mat_Identity(id);
    VU0_MATASSIGN(r, id);
    VU0_MATCOPY(m, r);
}

/* 0x001ebd90 (1064 B) shape slot 0xa4: the tire's contact (see the top);
   the body under it (the callback's) last. The ends again, only moved to
   the wheel, are not used (as the original) */
int TireCollisionModel_Step(TireCollisionModel *self, float dt)
{
    TireModel *tire;
    Vec4 ends[2];
    Vec4 local[2];
    Vec4 at;
    Vec4 m[4];
    Vec4 *world;
    CollisionHit *hit;

    (void)dt;
    (void)s_axisX;
    (void)s_axisZ;
    if (self->tire != NULL) {
        Vec4_Default(&ends[0]);
        Vec4_Default(&ends[1]);
        Vec4_Default(&local[0]);
        Vec4_Default(&local[1]);

        *(V4 *)&local[0] = -*(const V4 *)&self->tire->down * self->tire->travel + *(const V4 *)&self->offset;
        VFrom_(&ends[0], &local[0]);
        *(V4 *)&local[1] = *(const V4 *)&self->tire->down * self->tire->radius + *(const V4 *)&self->offset;
        VFrom_(&ends[1], &local[1]);

        self->tire->onTerrain = 0;
        self->tire->onObject = 0;
        self->touching = NULL;
        world = self->tire->bodyModel->world;
        Vec4_Default(&at);
        Mat_TransformPoint(&at, &self->tire->offset, world);
        if (self->terrain != NULL) {
            self->tire->contact = at;
            tire = self->tire;
            Terrain_GetGround(self->terrain, &tire->contact, &tire->groundNormal, 0, &tire->surface);
            self->tire->onTerrain = 1;
        }

        self->inMud = 0;
        if (self->enabled) {
            VU0_MATASSIGN(m, world);
            m[3].x = at.x;
            m[3].y = at.y;
            m[3].z = at.z;
            Mat_TransformPoint(&ends[0], &ends[0], m);
            Mat_TransformPoint(&ends[1], &ends[1], m);
            Mat_SetIdentity(m);
            m[3].x = at.x;
            m[3].y = at.y;
            m[3].z = at.z;
            Mat_TransformPoint(&local[0], &local[0], m);
            Mat_TransformPoint(&local[1], &local[1], m);
            DynamicRayCollisionObject_SetPath(&self->base, ends, NULL);
            if (self->near != NULL)
                CollisionObject_CollideWith(&self->base, *self->nearCount, self->near);
            else
                CollisionObject_Collide(&self->base, 0);
            if (BIT_OF(self->base.collFlags, 0, 5) && !self->inMud) {
                hit = (CollisionHit *)self->base.hit;
                self->tire->groundNormal = hit->normal;
                self->tire->contact = hit->point;
                self->tire->onTerrain = 0;
                self->tire->onObject = 1;
            }
        }
        self->tire->under = self->touching;
    }
    return 1;
}

/* ============================================================ thunks */

/* 0x001ec1c0 (8 B) GameObject vtable slot 23: this - 8 */
int TireCollisionModel_KeyDownThunk(GameObject *go, s32 a, s32 b)
{
    return DynamicRayCollisionObject_KeyDown((CollisionObject *)((u8 *)go - 8), a, b);
}

/* 0x001ec1d0 (8 B) GameObject vtable slot 13 */
int TireCollisionModel_StepThunk(GameObject *go, float dt)
{
    return TireCollisionModel_Step((TireCollisionModel *)((u8 *)go - 8), dt);
}

/* 0x001ec1e0 (8 B) GameObject vtable slot 12 */
int TireCollisionModel_TickThunk(GameObject *go, float dt)
{
    return DynamicRayCollisionObject_Tick((CollisionObject *)((u8 *)go - 8), dt);
}

/* 0x001ec1f0 (8 B) GameObject vtable slot 0 */
TireCollisionModel *TireCollisionModel_DtorThunk(GameObject *go, short flag)
{
    return TireCollisionModel_dtor((TireCollisionModel *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428748 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00428760 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00428770 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00428798 */
static const void *CollisionObject_typeinfo_bases[] = {      /* 0x004287b0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *CollisionObject_typeinfo[2] = { "CollisionObject", CollisionObject_typeinfo_bases };     /* 0x004287d0 */
static const void *DynamicRayCollisionObject_typeinfo_bases[] = { /* 0x00428800 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, 0, 0,
};
static const void *DynamicRayCollisionObject_typeinfo[2] = { "DynamicRayCollisionObject", DynamicRayCollisionObject_typeinfo_bases }; /* 0x00428828 */
static const void *TireCollisionModel_typeinfo_bases[] = {   /* 0x00428830 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)CollisionObject_typeinfo, 0, (void *)DynamicRayCollisionObject_typeinfo, 0, 0, 0,
};
static const void *TireCollisionModel_typeinfo[2] = { "TireCollisionModel", TireCollisionModel_typeinfo_bases };  /* 0x00428860 */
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
int GameObject_TickInactive(struct GameObject *, float);
void *TireCollisionModel_vtable_8[] = {       /* 0x00456158 */
    (void *)TireCollisionModel_typeinfo, (void *)-8, (void *)TireCollisionModel_DtorThunk,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)TireCollisionModel_TickThunk,
    (void *)TireCollisionModel_StepThunk, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)TireCollisionModel_KeyDownThunk, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)TireCollisionModel_dtor,
    (void *)DynamicRayCollisionObject_FreeHit, (void *)DynamicRayCollisionObject_ResetHit,
    (void *)DynamicRayCollisionObject_Collide, (void *)DynamicRayCollisionObject_KeyDown,
    (void *)DynamicRayCollisionObject_Tick, (void *)DynamicRayCollisionObject_GetBounds,
    (void *)CollisionObject_UpdateShape, (void *)CollisionObject_SetMatrix,
    (void *)TireCollisionModel_SetOffset, (void *)TireCollisionModel_Step,
};
