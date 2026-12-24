/* TireModel.cpp - curated reconstruction of the TU at 0x1ec200-0x1ede6f
 * (no asserts; the name is the class's): TireModel (vtable 0x456200 :
 * GameObject, see curated/quad_vehicle.h), a quad's wheel.
 * TireCollisionModel.cpp ends before it; wrecker2.cpp follows at 0x1ede70.
 *
 * The wheel sits on a node of the body's model; its suspension runs along
 * down (travel at most, the .phy's Compression) and its ray
 * (TireCollisionModel) finds the ground under it: the contact and the
 * ground's normal. Update builds the wheel's frame (the axle, the normal,
 * ahead), the velocity of the point under it (less the ground's, on a
 * body), the brake's and bearing's friction against the roll, and the spin:
 * on the ground the speed over the radius (faster on a low traction
 * surface under drive, none when a brake locks it), in the air the
 * torques'. Step compresses the spring by how far the ground is above the
 * wheel's bottom and pushes the body along the normal (spring less damper,
 * faded out between 50 and 60 degrees of tilt while the body is not on
 * its nose or tail), then the drive ahead 0.3 ft under the centre of mass
 * and, in the air, the brake's torque. UpdateNode moves the wheel's node
 * along the suspension, extending it at the decompression rate.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED                   /* the original 16-byte aligned Vec4 (curated/collision_object.h) */
#include "curated/vu0.h"
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/psx_render.h"         /* Mem_Delete, memset */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_GetPosition(SoultreeObject *self, Vec4 *p);         /* 0x00165ad0: local */
extern void  SoultreeObject_SetPositionVal(SoultreeObject *self, const Vec4 *p); /* 0x001657c0 */
extern void  SoultreeObject_GetLocalAxes(SoultreeObject *self, Vec4 *fwd, Vec4 *up); /* 0x00165330 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x00166400 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *p); /* 0x00166510 */
extern void  Ode_AdamsBashforth2(float dt, s32 n, float *y, float *dydt);      /* 0x0013c010 */
extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

#define TIRE_VTABLE             (TireModel_vtable)

/* a virtual returning a Vec4 by value (MWCC: the result's address in $a0) */
/* a body virtual returning a vector by value, as a temporary */
#define RB_VEC(b, slot)  VIRTUAL_CALL((b), base.vptr, (slot), Vec4 (*)(PhysicsRigidBody *))((b))
#define RB_GET(b, slot, out)  (*(out) = VIRTUAL_CALL((b), base.vptr, (slot), Vec4 (*)(PhysicsRigidBody *))((b)))

/* the vector header (static initializer 0x0044ed10) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a71b0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a71c0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a71d0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a71e0 (not used) */

TireModel *TireModel_dtor(TireModel *self, short flag);
void  TireModel_Reset(TireModel *self);
void  TireModel_SetType(TireModel *self, s32 type);
int   TireModel_Update(TireModel *self, float dt);
int   TireModel_Step(TireModel *self, float dt);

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

/* min.s / max.s (inlined) */
static inline float FMin(float a, float b)
{
    return (!(a >= b)) ? a : b;
}

static inline float FMax(float a, float b)
{
    return (a > b) ? a : b;
}

/* k v, a +- b, w 1 (inlined) */
static inline void Scale3(Vec4 *out, const Vec4 *v, float k)
{
    out->x = k * v->x;
    out->y = v->y * k;
    out->z = k * v->z;
    out->w = 1.0f;
}

static inline void Add3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    out->x = b->x + a->x;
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

/* a x b, w 0 (VU0 outer product) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_Cross(r, a, b);
#else
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* xyz == xyz (inlined) */
static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a world direction / point in a model's space, as a temporary (inlined) */
struct TM_LocalDir : Vec4 {
    TM_LocalDir(SoultreeObject *m, const Vec4 &v) { SoultreeObject_DirToLocal(this, m, &v); }
};
struct TM_LocalPoint : Vec4 {
    TM_LocalPoint(SoultreeObject *m, const Vec4 &v) { SoultreeObject_PointToLocal(this, m, &v); }
};
struct TM_WorldDir : Vec4 {
    TM_WorldDir(SoultreeObject *m, const Vec4 &v) { SoultreeObject_DirToWorld(this, m, &v); }
};
struct TM_WorldPoint : Vec4 {
    TM_WorldPoint(SoultreeObject *m, const Vec4 &p) { SoultreeObject_PointToWorld(this, m, &p); }
};

/* the body's torque plus t (t by value; inlined) */
static inline void TM_AddTorque(PhysicsRigidBody *body, Vec4 t)
{
    body->torque.x += t.x;
    body->torque.y += t.y;
    body->torque.z += t.z;
}

/* a x b into out (VU0), of temporaries (inlined) */
static inline void TM_Cross(Vec4 *out, const Vec4 &a, const Vec4 &b)
{
    Vec4_Cross(out, &a, &b);
}

/* a world force at a world point: the force and the torque about the
   centre of mass (PhysicsRigidBody::AddForceAt, inlined) */
static inline void Body_AddForceAt(PhysicsRigidBody *body, Vec4 f, Vec4 at)
{
    Vec4 lf, r, t;

    if (body->model != NULL) {
        lf = TM_LocalDir(body->model, f);
        r = TM_LocalPoint(body->model, at);
        r = Vec4Diff(r, body->centreOfMass);
        body->force.x += f.x;
        body->force.y += f.y;
        body->force.z += f.z;
        Vec4_Default(&t);
        Vec4_Cross(&t, &r, &lf);
        body->torque.x += t.x;
        body->torque.y += t.y;
        body->torque.z += t.z;
    }
}

/* a local force at a local point (PhysicsRigidBody::AddLocalForceAt,
   inlined) */
static inline void Body_AddLocalForceAt(PhysicsRigidBody *body, Vec4 f, Vec4 at)
{
    Vec4 wf, t;

    if (body->model != NULL) {
        wf = TM_WorldDir(body->model, f);
        body->force.x += wf.x;
        body->force.y += wf.y;
        body->force.z += wf.z;
        Vec4_Default(&t);
        TM_Cross(&t, Vec4Diff(at, body->centreOfMass), f);
        body->torque.x += t.x;
        body->torque.y += t.y;
        body->torque.z += t.z;
    }
}

/* 0x001ec200 (764 B) */
TireModel *TireModel_ctor(TireModel *volatile self, int active)
{
    Vec4 m[4];
    Vec4 t;

    GameObject_ctor(&self->base, active);
    self->base.vptr = TIRE_VTABLE;
    Vec4_Default(&self->force);
    Vec4_Default(&self->point);
    Vec4_Default(&self->groundNormal);
    Vec4_Default(&self->offset);
    Vec4_Default(&self->forceOffset);
    Vec4_Default(&self->down);
    Vec4_Default(&self->contact);
    Vec4_Default(&self->field_a0);
    Vec4_Default(&self->velocity);
    Vec4_Default(&self->groundVelocity);
    Vec4_Default(&self->localVelocity);
    Vec4_Default(&self->driveForce);
    Vec4_Default(&self->field_f0);
    Vec4_Default(&self->field_100);
    Vec4_Default(&self->brakeTorque);
    TireModel_Reset(self);
    self->inertia = 0.0f;
    self->invInertia = 0.0f;
    self->field_1fc = 0.0f;
    self->springRate = 0.0f;
    self->damping = 0.0f;
    self->field_1b8 = 350.0f;
    self->springScale = 1.0f;
    self->halfWidth = 0.0f;
    self->radius = 0.0f;
    self->travel = 0.0f;
    self->bearing = 0.0f;
    self->brakeFriction = 0.0f;
    self->invRadius = 0.0f;
    self->field_1cc = -100.0f;
    self->field_1d0 = -100.0f;
    self->field_1d4 = 3.0f;
    {
        Vec4 id[4];

        Mat_Identity(id);
        VU0_MATASSIGN(m, id);
    }
    VU0_MATCOPY(self->frame, m);
    self->brake = 0.0f;
    self->surface = 0;
    self->field_1d8 = 0.0f;
    TireModel_SetType(self, 0);
    self->decompressionRate = 0.04f;
    self->extension = 0.0f;
    self->invTravel = 1.0f;
    self->field_260 = 0.003030303f;
    self->offset = s_origin;
    self->forceOffset = s_origin;
    VEC4_SET(&t, -s_axisY.x, -s_axisY.y, -s_axisY.z, 1.0f);
    self->down = t;
    self->groundVelocity = s_origin;
    self->body = NULL;
    self->under = NULL;
    self->bodyModel = NULL;
    self->node = NULL;
    self->integrate = Ode_AdamsBashforth2;
    self->terrain = NULL;
    self->field_218 = 0;
    return self;
}

/* 0x001ec500 (96 B) */
TireModel *TireModel_dtor(TireModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TIRE_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ec560 (52 B) a spring's rate: k times the weight (mass in slugs) */
float TireModel_SpringRate(TireModel *self, float k, float mass)
{
    return FABSF(32.2f * (k * mass));
}

/* 0x001ec5a0 (84 B) a damper's: ratio times the critical, 2 sqrt(m k) */
float TireModel_Damping(TireModel *self, float ratio, float mass, float k)
{
    if (!(mass <= 0.0f) && !(k <= 0.0f))
        return 2.0f * ratio * SQRTF_INTR(mass * k);
    return 0.0f;
}

/* 0x001ec600 (244 B) the wheel's node: its position, radius (the box's
   half height) and half width, and the inertia of a disc of density 10,
   at least 2 */
void TireModel_SetNode(TireModel *self, SoultreeNode *node)
{
    float r, i;

    if (node != NULL) {
        self->node = node;
        SoultreeObject_GetPosition(self->node, &self->offset);
        self->radius = self->node->half.y;
        self->halfWidth = self->node->half.x;
        if (self->radius > 0.0f)
            self->invRadius = 1.0f / self->radius;
        r = self->radius;
        {
            float t = 0.5f * (self->halfWidth * (31.415928f * r * r));

            i = FMAX(2.0f, r * (t * r));
        }
        self->inertia = i;
        if (i > 0.0f)
            self->invInertia = 1.0f / i;
    }
}

/* 0x001ec700 (20 B) */
void TireModel_SetBody(TireModel *self, PhysicsRigidBody *body)
{
    self->body = body;
    self->bodyModel = self->body->model;
}

/* 0x001ec720 (160 B) the .phy's Suspension: Compression (the travel),
   DecompressionRate, Spring (times the weight) and Shock (of the critical
   damping); with a body of some mass */
void TireModel_SetSuspension(TireModel *self, float compression, float decompression,
                             float spring, float shock)
{
    if (!(self->body == NULL || self->body->mass <= 0.0f)) {
        self->travel = compression;
    self->decompressionRate = decompression;
    self->springRate = TireModel_SpringRate(self, spring, self->body->mass);
    self->damping = TireModel_Damping(self, shock, self->body->mass, self->springRate);
    self->invTravel = 1.0f / self->travel;
    }
}

/* 0x001ec7c0 (68 B) the brake's friction: times the weight */
void TireModel_SetBrake(TireModel *self, float friction)
{
    if (self->body != NULL)
        self->brakeFriction = 32.2f * self->body->mass * FABSF(friction);
}

/* 0x001ec810 (68 B) the bearing's */
void TireModel_SetBearing(TireModel *self, float friction)
{
    if (self->body != NULL)
        self->bearing = 32.2f * self->body->mass * FABSF(friction);
}

/* 0x001ec860 (628 B) the tire's coefficients by type (0 to 2; 2 is 0 with
   other loads) */
void TireModel_SetType(TireModel *self, s32 type)
{
    switch (type) {
    case 0:
        self->coeffs[0] = 1.0f;
        self->coeffs[1] = 0.34f;
        self->coeffs[2] = 0.57f;
        self->coeffs[3] = 0.32f;
        self->coeffs[4] = 810.0f;
        self->coeffs[5] = 914.02f;
        self->coeffs[6] = 12.9f;
        self->coeffs[7] = 2028.24f;
        self->coeffs[8] = 1.19f;
        self->coeffs[9] = -1019.2f;
        self->coeffs[10] = 0.05f;
        self->coeffs[11] = 0.0003396f;
        self->coeffs[12] = 1.19f;
        self->coeffs[13] = 4.98e-08f;
        self->coeffs[14] = 18.7f;
        self->coeffs[15] = -0.000122f;
        self->coeffs[16] = 24.0f;
        break;
    case 1:
        self->coeffs[0] = 0.535f;
        self->coeffs[1] = 1.05f;
        self->coeffs[2] = 1.15f;
        self->coeffs[3] = 0.8f;
        self->coeffs[4] = 900.0f;
        self->coeffs[5] = 817.0f;
        self->coeffs[6] = 7.48f;
        self->coeffs[7] = 2455.0f;
        self->coeffs[8] = 1.857f;
        self->coeffs[9] = 3643.0f;
        self->coeffs[10] = 0.2f;
        self->coeffs[11] = -0.000257f;
        self->coeffs[12] = 1.19f;
        self->coeffs[13] = 2.64e-08f;
        self->coeffs[14] = 15.22f;
        self->coeffs[15] = -0.000195f;
        self->coeffs[16] = 24.0f;
        break;
    case 2:
        self->coeffs[0] = 1.0f;
        self->coeffs[1] = 0.34f;
        self->coeffs[2] = 0.57f;
        self->coeffs[3] = 0.32f;
        self->coeffs[4] = 980.0f;
        self->coeffs[5] = 1068.0f;
        self->coeffs[6] = 11.3f;
        self->coeffs[7] = 2442.73f;
        self->coeffs[8] = 0.31f;
        self->coeffs[9] = -1877.0f;
        self->coeffs[10] = 0.05f;
        self->coeffs[11] = -0.000169f;
        self->coeffs[12] = 1.04f;
        self->coeffs[13] = 1.69e-08f;
        self->coeffs[14] = 17.91f;
        self->coeffs[15] = -8e-05f;
        self->coeffs[16] = 24.0f;
        break;
    }
}

/* 0x001ecae0 (280 B) at rest, off the ground */
void TireModel_Reset(TireModel *self)
{
    self->onGround = 0;
    self->onTerrain = 0;
    self->onObject = 0;
    self->field_220 = 0.0f;
    self->field_1dc = 0.0f;
    self->spin = 0.0f;
    self->spinRate = 0.0f;
    self->field_1f4 = 0.0f;
    self->field_1f8 = 0.0f;
    self->field_200 = 0.0f;
    self->field_204 = 0.0f;
    memset(self->field_264, 0, sizeof(self->field_264));
    memset(self->field_26c, 0, sizeof(self->field_26c));
    self->torque = 0.0f;
    self->frictionTorque = 0.0f;
    self->field_234 = 0.0f;
    self->field_238 = 0.0f;
    self->compression = 0.0f;
    self->shownCompression = 0.0f;
    self->compressionRate = 0.0f;
    self->springForce = 0.0f;
    self->field_25c = 0.0f;
    self->field_258 = 0.0f;
    self->contact = s_origin;
    self->field_a0 = s_origin;
    self->velocity = s_origin;
    self->localVelocity = s_origin;
    self->driveForce = s_origin;
    self->field_f0 = s_origin;
    self->field_100 = s_origin;
    self->brakeTorque = s_origin;
    self->force = s_origin;
    self->point = s_origin;
    self->groundNormal = s_axisY;
}

/* 0x001ecc00 (64 B) GameObject slot 13 */
int TireModel_StepAll(TireModel *self, float dt)
{
    TireModel_Update(self, dt);
    TireModel_Step(self, dt);
    return 1;
}

/* v (by value) rotated by m into out, through a local (inlined) */
static inline void TM_Rotate(Vec4 *out, const Vec4 *m, Vec4 v)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_Rotate(&r, &v, m);
    *out = r;
}

/* v in the frame's space (its rows' transpose, VU0), as a temporary
   through a local (inlined) */
struct TM_FrameLocal : Vec4 {
    TM_FrameLocal(const Vec4 &v, const Vec4 *frame)
    {
        Vec4 r;

        VU0_SET_DEFAULT(&r);
        VU0_ToLocalDir(&r, &v, frame);
        *(Vec4 *)this = r;
    }
};

/* the body's centre of mass in the world (inlined) */
struct TM_WorldCentre : Vec4 {
    TM_WorldCentre(PhysicsRigidBody *b) { SoultreeObject_PointToWorld(this, b->model, &b->centreOfMass); }
};

/* x between lo and hi (inlined) */
static inline float TM_Clamp(float x, float lo, float hi)
{
    return FMIN(FMAX(x, lo), hi);
}

/* x, 0 when negative (inlined) */
static inline float TM_Positive(float x)
{
    return FMAX(x, 0.0f);
}

/* v's x, y and z scaled by k, w 1 (k read after v) */
struct Vec4KScaled : Vec4 {
    Vec4KScaled(float k, const Vec4 &v) { VEC4_SET(this, k * v.x, k * v.y, k * v.z, 1.0f); }
};

/* 0x001ecc40 (1768 B) the frame, the point's velocity, the friction and
   the spin (see the top) */
int TireModel_Update(TireModel *self, float dt)
{
    const Vec4 *m;
    Vec4 axle, axis, fwd, rel, w, oc, r;
    float s;

    (void)s_axisX;
    (void)s_axisZ;
    Vec4_Default(&axle);
    axle.x = self->node->local[0].x;
    axle.y = self->node->local[0].y;
    axle.z = self->node->local[0].z;
    Vec4_Default(&axis);
    m = self->node->parent->world;
    TM_Rotate(&axis, m, axle);
    Vec4_Default(&fwd);
    Vec4_Cross(&fwd, &axis, &self->groundNormal);
    self->frame[0].x = axis.x;
    self->frame[0].y = axis.y;
    self->frame[0].z = axis.z;
    self->frame[0].w = 0.0f;
    self->frame[1].x = self->groundNormal.x;
    self->frame[1].y = self->groundNormal.y;
    self->frame[1].z = self->groundNormal.z;
    self->frame[1].w = 0.0f;
    self->frame[2].x = fwd.x;
    self->frame[2].y = fwd.y;
    self->frame[2].z = fwd.z;
    self->frame[2].w = 0.0f;
    self->frame[3].x = 0.0f;
    self->frame[3].y = 0.0f;
    self->frame[3].z = 0.0f;
    self->frame[3].w = 1.0f;

    /* the point's velocity, less the ground's under it */
    rel = Vec4Diff(self->point, self->body->position);
    Vec4_Default(&w);
    Vec4_Cross(&w, &self->body->worldSpin, &rel);
    self->velocity = Vec4Sum(self->body->velocity, w);
    if (self->under != NULL) {
        oc = TM_WorldCentre(self->under);
        r = Vec4Diff(self->point, oc);
        TM_Cross(&w, RB_VEC(self->under, RB_SLOT_GET_SPIN), r);
        self->groundVelocity = Vec4Sum(RB_VEC(self->under, RB_SLOT_GET_VELOCITY), w);
        self->velocity = Vec4Diff(self->velocity, self->groundVelocity);
    }
    self->localVelocity = TM_FrameLocal(self->velocity, self->frame);

    /* the brake's friction against the roll (the surface's), in the air
       its torque; the bearing's */
    s = TM_Clamp(0.1f * self->localVelocity.z, -1.0f, 1.0f);
    self->frictionTorque = QUAD_SURFACES(self->scene)[self->surface].brakeGrip * (self->brakeFriction * (s * -TM_Positive(self->brake)));
    if (!self->onGround && self->brake > 0.0f) {
        self->brakeTorque = Vec4KScaled(self->brakeFriction, Vec4Make(1.0f, 0.0f, 0.0f, 1.0f));
    } else {
        self->brakeTorque = s_origin;
    }
    self->frictionTorque += -s * self->bearing;
    self->torque += self->frictionTorque;

    /* the spin */
    if (self->onGround) {
        self->driveForce.x = 0.0f;
        self->driveForce.y = 0.0f;
        self->driveForce.z = self->torque * self->invRadius;
        if (QUAD_SURFACES(self->scene)[self->surface].brakeGrip < 1.0f && self->brake > 0.0f) {
            self->spinRate = 0.0f;
        } else {
            float traction = QUAD_SURFACES(self->scene)[self->surface].traction;

            if (traction < 1.0f && traction > 0.0f && self->torque > 0.0f)
                self->spinRate = self->localVelocity.z * self->invRadius / traction;
            else
                self->spinRate = self->localVelocity.z * self->invRadius;
        }
    } else {
        if (self->brake > 0.0f) {
            self->spinRate = 0.0f;
        } else {
            {
                float spinK = TM_Clamp(0.1f * self->spinRate, -1.0f, 1.0f);

                self->spinRate += dt * (self->invInertia * (spinK * self->torque));
            }
        }
        self->driveForce = s_origin;
    }
    self->spin += self->spinRate * dt;
    self->spin = fmodf(self->spin, 6.2831855f);
    if (self->spin > 3.1415927f)
        self->spin -= 6.2831855f;
    if (self->spin < -3.1415927f)
        self->spin += 6.2831855f;
    self->torque = 0.0f;
    return 1;
}

/* 1 + (a - a0) s / span (inlined) */
static inline float TM_Tilt(float a, float a0, float s, float span)
{
    float d = a - a0;

    return 1.0f + d * s / span;
}

/* 0x001ed330 (2452 B) the suspension's push and the drive (see the top) */
int TireModel_Step(TireModel *self, float dt)
{
    Vec4 wheel, bottom, d, n, up, fwd, rel, w, lf, at;
    float k;

    (void)dt;
    if (!(self->body == NULL || self->node == NULL)) {
        self->onGround = 0;
        if (self->onTerrain || self->onObject) {
            /* the ground's height over the wheel's bottom, the point on it */
            wheel = TM_WorldPoint(self->bodyModel, self->offset);
            bottom = Vec4Diff(wheel, Vec4Scaled(self->groundNormal, self->radius));
            d = Vec4Diff(self->contact, bottom);
            self->compression = VU0_DOT3(&d, &self->groundNormal);
            self->point = Vec4Sum(bottom, Vec4Scaled(self->groundNormal, self->compression));
            Vec4_Default(&up);
            Vec4_Default(&fwd);
            SoultreeObject_GetLocalAxes(self->bodyModel, &fwd, &up);
            if (self->compression > 0.0f && VU0_DOT3(&up, &self->groundNormal) > 0.0f) {
                self->onGround = 1;
                self->compression = FMAX(FMIN(self->compression, self->travel), 0.0f);
                rel = Vec4Diff(self->point, self->body->position);
                VU0_SET_DEFAULT(&w);
                Vec4_Cross(&w, &self->body->worldSpin, &rel);
                self->velocity = Vec4Sum(self->body->velocity, w);
                if (self->under != NULL) {
                    self->velocity.x -= self->groundVelocity.x;
                    self->velocity.y -= self->groundVelocity.y;
                    self->velocity.z -= self->groundVelocity.z;
                }
                self->compressionRate = VU0_DOT3(&self->velocity, &self->groundNormal);
                self->springForce = self->compression * (self->springScale * self->springRate)
                                    - self->damping * self->compressionRate;
                self->springForce = FMAX(0.0f, self->springForce);
                self->force = Vec4Scaled(self->groundNormal, self->springForce);
                if (FABSF(fwd.y) < 0.5f) {
                    k = TM_Tilt(FastAcos(VU0_DOT3(&self->groundNormal, &up)), 0.8726645f, -1.0f, 0.17453295f);
                    if (k < 0.0f)
                        k = 0.0f;
                    else if (k > 1.0f)
                        k = 1.0f;
                    self->force.x *= k;
                    self->force.y *= k;
                    self->force.z *= k;
                }
                bool same0 = Vec4_Equal3(&self->forceOffset, &s_origin);

                if (same0) {
                    Body_AddForceAt(self->body, self->force, self->point);
                } else {
                    lf = TM_LocalDir(self->body->model, self->force);
                    Body_AddLocalForceAt(self->body, lf, Vec4Sum(self->body->centreOfMass, self->forceOffset));
                }
            }
        }
        if (!self->onGround) {
            self->onTerrain = 0;
            self->onObject = 0;
            self->compression = 0.0f;
            self->compressionRate = 0.0f;
            self->springForce = 0.0f;
            self->velocity = s_origin;
            self->force = s_origin;
            self->point = s_origin;
        }

        /* the drive, ahead under the centre of mass; in the air the brake */
        at = Vec4Diff(self->body->centreOfMass, Vec4Make(0.0f, 0.3f, 0.0f, 1.0f));
        Body_AddLocalForceAt(self->body, self->driveForce, at);
        TM_AddTorque(self->body, self->brakeTorque);
    }
    return 1;
}

/* 0x001edcd0 (388 B) the wheel's node along the suspension: compressing at
   once, extending at the decompression rate */
void TireModel_UpdateNode(TireModel *self, float dt)
{
    float c;

    if (!(self->body == NULL || self->node == NULL)) {
        V4 p;

        c = self->compression;
        if (c < self->shownCompression) {
            c = self->shownCompression - FMIN(self->shownCompression - c, self->decompressionRate * dt);
            self->compression = c;
            p = *(V4 *)&self->offset - *(V4 *)&self->down * c;
        } else {
            p = *(V4 *)&self->offset - *(V4 *)&self->down * c;
        }
        self->extension = 1.0f - self->compression * self->invTravel;
        SoultreeObject_SetPositionVal(self->node, &p);
        self->shownCompression = self->compression;
    }
}

/* 0x001ede60 (8 B) GameObject slot 16 */
int TireModel_Render3D(TireModel *self)
{
    return GameObject_Render3D(&self->base);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428890 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004288a8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004288b8 */
static const void *TireModel_typeinfo_bases[] = {            /* 0x004288c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TireModel_typeinfo[2] = { "TireModel", TireModel_typeinfo_bases };           /* 0x004288d8 */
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
void *TireModel_vtable[] = {                  /* 0x00456200 */
    (void *)TireModel_typeinfo, 0, (void *)TireModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)TireModel_StepAll,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)TireModel_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
