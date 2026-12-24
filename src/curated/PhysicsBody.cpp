/* PhysicsBody.cpp - curated reconstruction of the code at 0x145c00-0x1465ef
 * (no asserts; named after its class): PhysicsBody (vtable 0x452600 :
 * GameObject, 0x2b0 B; typeinfo 0x41ef08), the base of PhysicsRigidBody -
 * its mass, inertia, limits, the bodies it touches and the corrections the
 * collisions add (see PhysicsRigidBody in curated/physics_object.h, one
 * struct for both). The ParticleManager code ends before it;
 * PhysicsRigidBody.cpp follows at 0x1465f0.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/physics_object.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/matrix.h"           /* Mat4_Invert */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  Ode_AdamsBashforth2(float dt, s32 n, float *y, float *dydt);      /* 0x0013c010 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */

#define PHYSICSBODY_VTABLE      (PhysicsBody_vtable)

/* the vector header's origin (static initializer 0x44cd80; its X, Y and Z
   axes, 0x00486550-0x00486570, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486540 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486550 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00486560 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00486570 (not used) */

extern Quat g_quat_00408a30;                    /* (0, 0, 0, 0) */

/* a . b (VU0) (inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->z * b->z + a->y * b->y;
}

/* the four rows zeroed (VU0 VSUB) (inlined) */
static inline void Mat4_Zero(Vec4 *m)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        m[i].x = 0.0f;
        m[i].y = 0.0f;
        m[i].z = 0.0f;
        m[i].w = 0.0f;
    }
}

/* 0x00145c00 (732 B) */
PhysicsRigidBody *PhysicsBody_ctor(PhysicsRigidBody *self, int active)
{
    Vec4 v;

    GameObject_ctor(&self->base, active);
    self->base.vptr = PHYSICSBODY_VTABLE;
    VU0_SET_DEFAULT(&self->field_40);
    VU0_SET_DEFAULT(&self->field_50);
    VU0_SET_DEFAULT(&self->position);
    VU0_SET_DEFAULT(&self->lastVelocity);
    VU0_SET_DEFAULT(&self->field_80);
    VU0_SET_DEFAULT(&self->field_90);
    VU0_SET_DEFAULT(&self->angles);
    VU0_SET_DEFAULT(&self->field_b0);
    VU0_SET_DEFAULT(&self->force);
    VU0_SET_DEFAULT(&self->torque);
    VU0_SET_DEFAULT(&self->shift);
    VU0_SET_DEFAULT(&self->turn);
    VU0_SET_DEFAULT(&self->field_180);
    VU0_SET_DEFAULT(&self->field_190);
    VU0_SET_DEFAULT(&self->centreOfMass);
    VU0_SET_DEFAULT(&self->maxSpin);
    VU0_SET_DEFAULT(&self->minSpin);
    VU0_SET_DEFAULT(&self->velocity);
    VU0_SET_DEFAULT(&self->localVelocity);
    VU0_SET_DEFAULT(&self->worldSpin);
    VU0_SET_DEFAULT(&self->spin);
    /* (the Vec4 members' default (0, 0, 0, 1) first) */
    self->awake = 1;
    self->wokeAttached = 0;
    self->field_30 = 0;
    self->field_40 = s_origin;
    self->field_50 = s_origin;
    self->position = s_origin;
    self->velocity = s_origin;
    self->localVelocity = s_origin;
    self->worldSpin = s_origin;
    self->spin = s_origin;
    self->field_80 = s_origin;
    self->field_90 = s_origin;
    self->shift = s_origin;
    self->turn = s_origin;
    self->field_180 = s_origin;
    self->field_190 = s_origin;
    self->orientation = g_quat_00408a30;
    self->angles = s_origin;
    {
        Vec4 t;

        t.x = t.y = t.z = 25.0f;
        t.w = 1.0f;
        self->maxSpin = t;
    }
    {
        Vec4 t;

        VEC4_SET(&t, -self->maxSpin.x, -self->maxSpin.y, -self->maxSpin.z, 1.0f);
        self->minSpin = t;
    }
    self->maxSpeed2 = 18225.0f;                 /* 135 squared */
    self->maxSpin2 = VU0_DOT3(&self->maxSpin, &self->maxSpin);
    self->field_228 = 933156.0f;                /* 966 squared */
    self->field_22c = 250000.0f;                /* 500 squared */
    self->mass = 0.0f;
    self->invMass = 0.0f;
    self->speed = 0.0f;
    self->field_260 = 0;
    VU0_MATZERO(self->inertia);
    VU0_MATZERO(self->invInertia);
    self->field_b0 = s_origin;
    self->integrate = Ode_AdamsBashforth2;
    self->centreOfMass = s_origin;
    self->field_218 = 0;
    self->attachedCount = 0;
    self->attached = NULL;
    self->model = NULL;
    self->touchCount = 0;
    self->handledCount = 0;
    self->ignoreGroups = 0;
    return self;
}

/* 0x00145ee0 (120 B) vtable slot 0 */
PhysicsRigidBody *PhysicsBody_dtor(PhysicsRigidBody *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PHYSICSBODY_VTABLE;
        if (self->attached != NULL)
            Mem_FreeUntagged(self->attached);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00145f60 (20 B) vtable slot 27 (NULL ignored) */
void PhysicsBody_SetModel(PhysicsRigidBody *self, SoultreeNode *model)
{
    if (model != NULL)
        self->model = model;
}

/* 0x00145f80 (60 B) vtable slot 28 (not above 0 ignored) */
void PhysicsBody_SetMass(PhysicsRigidBody *self, float mass)
{
    if (!(mass <= 0.0f)) {
        self->mass = mass;
        self->invMass = 1.0f / self->mass;
    }
}

/* 0x00145fc0 (48 B) vtable slot 29: the inertia matrix and its inverse */
void PhysicsBody_SetInertia(PhysicsRigidBody *self, const Vec4 *m)
{
    VU0_MATCOPY(self->inertia, m);
    Mat4_Invert(self->invInertia, self->inertia);
}

/* 0x00145ff0 (12 B) vtable slot 30 */
void PhysicsBody_SetMaxSpeed(PhysicsRigidBody *self, float speed)
{
    self->maxSpeed2 = speed * speed;
}

/* 0x00146000 (124 B) vtable slot 31: the spin's limit about each axis
   (and -limit the floor) */
void PhysicsBody_SetMaxSpin(PhysicsRigidBody *self, const Vec4 *limit)
{
    Vec4 v;
    Vec4 n;

    VEC4_COPY_CTOR(&v, limit);
    self->maxSpin = v;
    VEC4_SET(&n, -self->maxSpin.x, -self->maxSpin.y, -self->maxSpin.z, 1.0f);
    self->minSpin = n;
    self->maxSpin2 = VU0_DOT3(&self->maxSpin, &self->maxSpin);
}

/* 0x00146080 (84 B) vtable slot 36: waking it wakes the attached bodies
   too, the first time */
void PhysicsBody_SetAwake(PhysicsRigidBody *self, int awake)
{
    s32 i;

    self->awake = awake;
    if (!(awake == 0 || self->wokeAttached)) {
        for (i = 0; i < self->attachedCount; i++)
            self->attached[i]->awake = 1;
        self->wokeAttached = 1;
    }
}

/* 0x001460e0 (8 B) vtable slot 37 */
void PhysicsBody_ClearTouching(PhysicsRigidBody *self)
{
    self->touchCount = 0;
}

/* 0x001460f0 (116 B) vtable slot 38: other listed once (up to 8) */
void PhysicsBody_AddTouching(PhysicsRigidBody *self, PhysicsRigidBody *other)
{
    s32 i, found;

    if (self->touchCount < 8) {
        i = 0;
        found = 0;
        while (i < self->touchCount && !found) {
            if (self->touching[i] == other)
                found = 1;
            else
                i++;
        }
        if (!found) {
            self->touching[self->touchCount] = other;
            self->touchCount++;
        }
    }
}

/* 0x00146170 (8 B) vtable slot 39 */
void PhysicsBody_ClearHandled(PhysicsRigidBody *self)
{
    self->handledCount = 0;
}

/* 0x00146180 (116 B) vtable slot 40: other listed once (up to 8) */
void PhysicsBody_AddHandled(PhysicsRigidBody *self, PhysicsRigidBody *other)
{
    s32 i, found;

    if (self->handledCount < 8) {
        i = 0;
        found = 0;
        while (i < self->handledCount && !found) {
            if (self->handled[i] == other)
                found = 1;
            else
                i++;
        }
        if (!found) {
            self->handled[self->handledCount] = other;
            self->handledCount++;
        }
    }
}

/* 0x00146200 (68 B) vtable slot 41: other listed */
int PhysicsBody_IsHandled(PhysicsRigidBody *self, PhysicsRigidBody *other)
{
    s32 i, r;

    r = 0;
    for (i = 0; i < self->handledCount; i++) {
        if (self->handled[i] == other)
            r = 1;
    }
    return r;
}

/* d added to the correction c so that c keeps the most of each push along
   its direction: the part of d across c added whole, along c only what
   exceeds |c| (inlined into AddShift and AddTurn) */
/* *c += a (x, y, z; inlined) */
static inline void Vec4_AddTo(Vec4 *c, const Vec4 &a)
{
    c->x = c->x + a.x;
    c->y = c->y + a.y;
    c->z = c->z + a.z;
}

/* |v| (inlined) */
static inline float Len3(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}


/* 0x00146250 (436 B) a position correction (a zero shift so far gives no
   direction: as the original) */
void PhysicsRigidBody_AddShift(PhysicsRigidBody *self, const Vec4 *din)
{
    Vec4 d, n, across;
    float along, extra;

    VEC4_COPY_CTOR(&d, din);
    VU0_SET_DEFAULT(&n);
    VU0_SET_DEFAULT(&across);
    VU0_NORMALIZE(&n, &self->shift);
    along = VU0_DOT3(&d, &n);
    across = Vec4Diff(d, Vec4Scaled(n, along));
    extra = along - Len3(&self->shift);
    along = FMAX(extra, 0.0f);
    Vec4_AddTo(&self->shift, Vec4Sum(across, Vec4Scaled(n, along)));
}

/* 0x00146410 (436 B) a rotation correction, the same way */
void PhysicsRigidBody_AddTurn(PhysicsRigidBody *self, const Vec4 *din)
{
    Vec4 d, n, across;
    float along, extra;

    VEC4_COPY_CTOR(&d, din);
    VU0_SET_DEFAULT(&n);
    VU0_SET_DEFAULT(&across);
    VU0_NORMALIZE(&n, &self->turn);
    along = VU0_DOT3(&d, &n);
    across = Vec4Diff(d, Vec4Scaled(n, along));
    extra = along - Len3(&self->turn);
    along = FMAX(extra, 0.0f);
    Vec4_AddTo(&self->turn, Vec4Sum(across, Vec4Scaled(n, along)));
}

/* 0x001465d0 (32 B) vtable slot 16 */
int PhysicsBody_Render3D(PhysicsRigidBody *self)
{
    GameObject_Render3D(&self->base);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041eec0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041eed8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041eee8 */
static const void *PhysicsBody_typeinfo_bases[] = {          /* 0x0041eef0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsBody_typeinfo[2] = { "PhysicsBody", PhysicsBody_typeinfo_bases };         /* 0x0041ef08 */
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
void PhysicsBody_SetField260(struct PhysicsRigidBody *, float);
void PhysicsBody_SetField40(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetField50(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetFieldB0(struct PhysicsRigidBody *, struct Vec4 const *);
void *PhysicsBody_vtable[] = {                /* 0x00452600 */
    (void *)PhysicsBody_typeinfo, 0, (void *)PhysicsBody_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)PhysicsBody_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PhysicsBody_SetModel, (void *)PhysicsBody_SetMass,
    (void *)PhysicsBody_SetInertia, (void *)PhysicsBody_SetMaxSpeed, (void *)PhysicsBody_SetMaxSpin,
    (void *)PhysicsBody_SetField260, (void *)PhysicsBody_SetFieldB0, (void *)PhysicsBody_SetField40,
    (void *)PhysicsBody_SetField50, (void *)PhysicsBody_SetAwake, (void *)PhysicsBody_ClearTouching,
    (void *)PhysicsBody_AddTouching, (void *)PhysicsBody_ClearHandled, (void *)PhysicsBody_AddHandled,
    (void *)PhysicsBody_IsHandled,
};
