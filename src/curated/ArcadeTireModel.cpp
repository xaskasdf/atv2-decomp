/* ArcadeTireModel.cpp - curated reconstruction of the TU at
 * 0x1d8400-0x1d931f (no asserts; the name is the class's):
 * ArcadeTireModel (vtable 0x455900 : GameObject, see
 * curated/quad_vehicle.h), the quad's arcade handling, put on its rigid
 * body each physics step. AnimatedQuadVehicle.cpp ends before it; the quad
 * particle emitters follow at 0x1d9320.
 *
 * The slope: the quad's weight less its part into the ground, the part
 * along the quad's heading pulling only below holdSpeed, the part across
 * it faded out by 20 ft/s. The tires: the velocities of points 3 ft ahead
 * and behind the centre of mass (less a towed body's), the front one
 * turned by the steering, each pushed back across by -45 times the
 * surface's grip (the front a quarter of it unless fullFront). Then the
 * surface's drag on the speed squared, and below 0.1 (0.5 along, while
 * holding) a sideways creep cut to a tenth.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/soultree.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400 */
extern void  PolySinCosTan(float x, float *s, float *c, float *t);              /* 0x001ab580 */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */
extern float fabsf(float x);                                                    /* abs.s */

#define ATM_VTABLE              (ArcadeTireModel_vtable)
#define GRAVITY                 32.2f   /* ft/s/s */
#define TOWED_SLOT_44           0xb8    /* (Vec4 *out): not used */
#define TOWED_SLOT_46           0xc0

/* the vector header's origin and Y axis (static initializer 0x0044e990;
   its X and Z axes follow, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a25e0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a25f0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a2600 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a2610 (not used) */

/* a . b (VU0) (inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS2(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* v x k, w 1 (inlined) */
static inline void Scale3(Vec4 *out, const Vec4 *v, float k)
{
    out->x = k * v->x;
    out->y = k * v->y;
    out->z = k * v->z;
    out->w = 1.0f;
}

/* a +- b, w 1 (inlined) */
static inline void Add3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
    out->w = 1.0f;
}

static inline void Sub3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
    out->w = 1.0f;
}

/* a world direction of a model, as a temporary; a x b with w cleared first (VU0) */
struct ATM_WorldDir : Vec4 {
    ATM_WorldDir(SoultreeObject *m, const Vec4 &v) { SoultreeObject_DirToWorld(this, m, &v); }
};
static inline void ATM_CrossW(Vec4 *out, const Vec4 &a, const Vec4 &b)
{
    VU0_CROSS(out, &a, &b);
}

/* a local force at a local point: the world force and the torque
   (PhysicsRigidBody::AddLocalForceAt, inlined) */
static inline void Body_AddLocalForceAt(PhysicsRigidBody *body, Vec4 f, Vec4 at)
{
    Vec4 wf, t;

    if (body->model != NULL) {
        wf = ATM_WorldDir(body->model, f);
        body->force.x += wf.x;
        body->force.y += wf.y;
        body->force.z += wf.z;
        VU0_SET_DEFAULT(&t);
        ATM_CrossW(&t, Vec4Diff(at, body->centreOfMass), f);
        body->torque.x += t.x;
        body->torque.y += t.y;
        body->torque.z += t.z;
    }
}

/* the body's force plus f (f by value; inlined) */
static inline void ATM_AddForce(PhysicsRigidBody *body, Vec4 f)
{
    body->force.x += f.x;
    body->force.y += f.y;
    body->force.z += f.z;
}

/* a local velocity set in world terms through the model's matrix (VU0)
   (inlined) */
static inline void Body_SetLocalVelocity(PhysicsRigidBody *body, const Vec4 &v)
{
    SoultreeObject *m = body->model;
    Vec4 l = v;
    const Vec4 *w = (const Vec4 *)((u8 *)m + 0xc0);
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_ROTATE(&r, &l, w);
    body->velocity = r;
}

/* 0x001d8400 (172 B) */
ArcadeTireModel *ArcadeTireModel_ctor(ArcadeTireModel *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = ATM_VTABLE;
    VU0_SET_DEFAULT(&self->groundNormal);
    VU0_SET_DEFAULT(&self->rearVelocity);
    self->field_30 = 0;
    self->tiresOn = 0;
    self->slopeOn = 0;
    self->fullFront = 0;
    self->surface = 0;
    self->steer = 0.0f;
    self->useRearGrip = 0.0f;
    self->holding = 0.0f;
    self->field_50 = 1.0f;
    self->field_54 = 1.0f;
    self->grip = 1.0f;
    self->field_48 = 0.75f;
    self->frontScale = 0.25f;
    self->holdSpeed = 3.0f;
    self->groundNormal = s_axisY;
    self->rearVelocity = s_origin;
    self->body = NULL;
    self->towed = NULL;
    return self;
}

/* 0x001d84b0 (96 B) vtable slot 0 */
ArcadeTireModel *ArcadeTireModel_dtor(ArcadeTireModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = ATM_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d8510 (8 B) */
void ArcadeTireModel_SetBody(ArcadeTireModel *self, PhysicsRigidBody *body)
{
    self->body = body;
}

/* 0x001d8520 (12 B) */
void ArcadeTireModel_SetGrip(ArcadeTireModel *self, float grip, float b)
{
    self->grip = grip;
    self->field_48 = b;
}

/* 0x001d8530 (8 B) (a and b unused) */
void ArcadeTireModel_SetHoldSpeed(ArcadeTireModel *self, float a, float b, float holdSpeed)
{
    self->holdSpeed = holdSpeed;
}

/* a x b as a temporary, through a local (VU0, inlined) */
struct ATM_CrossT : Vec4 {
    ATM_CrossT(const Vec4 &a, const Vec4 &b)
    {
        Vec4 r;

        VU0_SET_DEFAULT(&r);
        VU0_CROSS2(&r, &a, &b);
        *(Vec4 *)this = r;
    }
};

/* a model point in the world / a world direction in the model, as temporaries */
struct ATM_WorldPoint : Vec4 {
    ATM_WorldPoint(SoultreeObject *m, const Vec4 &p) { SoultreeObject_PointToWorld(this, m, &p); }
};
struct ATM_LocalDir : Vec4 {
    ATM_LocalDir(SoultreeObject *m, const Vec4 &v) { SoultreeObject_DirToLocal(this, m, &v); }
};

/* a body virtual returning a vector by value, as a temporary */
#define RB_VEC(b, slot)  VIRTUAL_CALL((b), base.vptr, (slot), Vec4 (*)(PhysicsRigidBody *))((b))

/* v's x, y and z less / plus t's (a temporary; inlined) */
static inline void ATM_SubFrom(Vec4 *v, const Vec4 &t)
{
    v->x = v->x - t.x;
    v->y = v->y - t.y;
    v->z = v->z - t.z;
}

static inline void ATM_AddTo(Vec4 *v, const Vec4 &t)
{
    v->x = v->x + t.x;
    v->y = v->y + t.y;
    v->z = v->z + t.z;
}

/* v made unit length (x, y, z), the origin for a zero vector (inlined) */
static inline void ATM_Normalize(Vec4 *v)
{
    float d = v->x * v->x + v->y * v->y + v->z * v->z;

    if (d == 0.0f) {
        *v = s_origin;
    } else {
        float k = RSQRTF(1.0f, d);

        v->x *= k;
        v->y *= k;
        v->z *= k;
    }
}

/* the line through (x0, y0) and (x1, y1) at x (inlined) */
static inline float ATM_Interp(float x, float x0, float x1, float y0, float y1)
{
    return y0 + (x - x0) * (y1 - y0) / (x1 - x0);
}

/* x between 0 and 1 (inlined) */
static inline float ATM_Clamp01(float x)
{
    if (x < 0.0f)
        x = 0.0f;
    else if (!(x <= 1.0f))
        x = 1.0f;
    return x;
}

/* 0x001d8540 (3544 B) vtable slot 13 (dt not used): the forces of a step */
int ArcadeTireModel_Step(ArcadeTireModel *self, float dt)
{
    PhysicsRigidBody *body, *towed;
    __typeof__(self->grip) tireGrip;
    __typeof__(QUAD_SURFACES(self->settings)[self->surface].grip) surfGrip;
    __typeof__(body) body_w;
    QuadSurface *surf;
    Vec4 weight, normalPart, groundPart, fwd, along, across, pull;
    Vec4 local, front, rear, rFront, rRear, vFront, wFront, wTowed, d, tv, loc;
    Vec4 wheel, f, drag, lv;
    float k, s, c, tn, frontK, rearK, g, frontF, rearF, speed2, ramp, kd;

    if (self->slopeOn != 0) {
        body_w = self->body;
        weight = Vec4Scaled(s_axisY, GRAVITY * body_w->mass);
        normalPart = Vec4Scaled(self->groundNormal, VU0_DOT3(&self->groundNormal, &weight));
        groundPart = Vec4Diff(weight, normalPart);
        VU0_SET_DEFAULT(&fwd);
        SoultreeObject_GetAxesIn(self->body->model, NULL, &fwd, NULL);
        k = VU0_DOT3(&fwd, &self->groundNormal);
        ATM_SubFrom(&fwd, Vec4Scaled(self->groundNormal, k));
        ATM_Normalize(&fwd);
        along = Vec4Scaled(fwd, VU0_DOT3(&fwd, &groundPart));
        pull = s_origin;
        across = Vec4Diff(groundPart, along);
        ramp = ATM_Clamp01(ATM_Interp(self->body->localVelocity.z, 0.0f, 20.0f, 1.0f, 0.0f));
        ATM_AddTo(&pull, Vec4Scaled(across, ramp));
        if (FABSF(self->body->localVelocity.z) < self->holdSpeed && self->holding != 0.0f) {
            pull.x += along.x;
            pull.y += along.y;
            pull.z += along.z;
        }
        ATM_AddTo(&self->body->force, pull);
    }
    if (self->tiresOn != 0) {
        body = self->body;
        local = self->body->localVelocity;
        VU0_SET_DEFAULT(&front);
        front.x = 0.0f;
        front.y = 0.0f;
        front.z = 3.0f + self->body->centreOfMass.z;
        VU0_SET_DEFAULT(&rear);
        rear.x = 0.0f;
        rear.y = 0.0f;
        rear.z = -3.0f + self->body->centreOfMass.z;
        rFront = Vec4Diff(front, self->body->centreOfMass);
        rRear = Vec4Diff(rear, self->body->centreOfMass);
        vFront = Vec4Sum(local, ATM_CrossT(self->body->spin, rFront));
        self->rearVelocity = Vec4Sum(local, ATM_CrossT(self->body->spin, rRear));

        if (self->towed != NULL) {
            RB_VEC(self->towed, TOWED_SLOT_46);         /* not used */
            RB_VEC(self->towed, TOWED_SLOT_44);
            wFront = ATM_WorldPoint(self->body->model, front);
            wTowed = ATM_WorldPoint(self->towed->model, self->towed->centreOfMass);
            d = Vec4Diff(wFront, wTowed);
            tv = Vec4Sum(self->towed->velocity, ATM_CrossT(self->towed->worldSpin, d));
            loc = ATM_LocalDir(self->body->model, tv);
            vFront = Vec4Diff(vFront, loc);
            wFront = ATM_WorldPoint(self->body->model, rear);
            d = Vec4Diff(wFront, wTowed);
            tv = Vec4Sum(self->towed->velocity, ATM_CrossT(self->towed->worldSpin, d));
            loc = ATM_LocalDir(self->body->model, tv);
            self->rearVelocity = Vec4Diff(self->rearVelocity, loc);
        }

        /* the front velocity in the steered wheel's frame */
        PolySinCosTan(self->steer, &s, &c, &tn);
        VU0_SET_DEFAULT(&wheel);
        wheel.x = c * vFront.x - s * vFront.z;
        wheel.y = vFront.y;
        wheel.z = c * vFront.z + s * vFront.x;

        frontK = -45.0f;
        rearK = -45.0f;
        if (self->fullFront == 0)
            frontK *= self->frontScale;
        if (self->useRearGrip)
            rearK *= QUAD_SURFACES(self->settings)[self->surface].rearGrip;
        {
            float gripK = (surfGrip = QUAD_SURFACES(self->settings)[self->surface].grip) * (tireGrip = self->grip);
            frontF = wheel.x * (frontK * gripK);
            rearF = self->rearVelocity.x * (rearK * gripK);
        }

        VU0_SET_DEFAULT(&f);
        f.x = frontF;
        f.y = 0.0f;
        f.z = 0.0f;
        Body_AddLocalForceAt(self->body, f, front);
        f.x = rearF;
        f.y = 0.0f;
        f.z = 0.0f;
        Body_AddLocalForceAt(self->body, f, rear);

        /* the surface's drag */
        g = QUAD_SURFACES(self->settings)[self->surface].drag;
        speed2 = self->body->speed * self->body->speed;
        VU0_SET_DEFAULT(&drag);
        VU0_NORMALIZE(&drag, &self->body->velocity);
        kd = -g * speed2;
        drag.x *= kd;
        drag.y *= kd;
        drag.z *= kd;
        ATM_AddForce(self->body, drag);

        /* the creep at rest */
        lv = ATM_LocalDir(self->body->model, self->body->velocity);
        if (FABSF(lv.x) < 0.1f) {
            lv.x *= 0.1f;
            Body_SetLocalVelocity(self->body, lv);
        }
        if (self->holding != 0.0f && FABSF(lv.z) < 0.5f) {
            lv.z *= 0.1f;
            Body_SetLocalVelocity(self->body, lv);
        }
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004268c0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004268d8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004268e8 */
static const void *ArcadeTireModel_typeinfo_bases[] = {      /* 0x004268f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ArcadeTireModel_typeinfo[2] = { "ArcadeTireModel", ArcadeTireModel_typeinfo_bases };     /* 0x00426908 */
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
void *ArcadeTireModel_vtable[] = {            /* 0x00455900 */
    (void *)ArcadeTireModel_typeinfo, 0, (void *)ArcadeTireModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)ArcadeTireModel_Step,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
