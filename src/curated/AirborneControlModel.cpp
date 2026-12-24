/* AirborneControlModel.cpp - curated reconstruction of the TU at
 * 0x1f0960-0x1f12cf (no asserts; the name is the class's):
 * AirborneControlModel (vtable 0x456300 : GameObject, see
 * curated/quad_vehicle.h), the rider's control of the quad. wrecker2.cpp
 * ends before it; QuadzillaRaceEvent.cpp follows at 0x1f12d0.
 *
 * Each physics step (Step, GameObject slot 13). In the air: the lean
 * pitches and the steer yaws and rolls the quad (AeroMoment times each
 * axis's scale, halved in a stunt) against AeroDamping of the spin, and
 * the steer pushes it sideways (AeroForce along the model's x, level);
 * with the bars straight and the quad near level it unrolls. On the
 * ground: with the throttle on at over 5 ft/s, no brake and leaning back,
 * a PI wheelie torque holds the pitch at the lean's share of MaxWheelie,
 * faded out towards TopWheelieSpeed; rising at over 30 ft/s, a lean back
 * (preloading for a quarter second) then thrown forward fast enough
 * pushes the quad up for a quarter second, MaxPreload times how fast
 * (PreloadMinAxisRate to PreloadMaxAxisRate).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Mem_Delete */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* rsqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

#define AIR_VTABLE              (AirborneControlModel_vtable)

/* the vector header (static initializer 0x0044ee10) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7240 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7250 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7260 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7270 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* min.s / max.s (inlined) */
static inline float FMin(float a, float b)
{
    return (!(a >= b)) ? a : b;
}

static inline float FMax(float a, float b)
{
    return (!(a <= b)) ? a : b;
}

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
}

/* 0x001f0960 (240 B) */
AirborneControlModel *AirborneControlModel_ctor(AirborneControlModel *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = AIR_VTABLE;
    Vec4_Default(&self->momentScale);
    self->field_34 = 0;
    self->onGround = 1;
    self->throttle = 0;
    self->braking = 0;
    self->jumping = 0;
    self->preloading = 0;
    self->field_40 = 0;
    self->field_50 = 0;
    self->stunt = 0;
    self->wheelie = 0;
    self->steer = 0.0f;
    self->lean = 0.0f;
    self->leanRate = 0.0f;
    self->aeroForce = 400.0f;
    self->aeroMoment = 250.0f;
    self->aeroDamping = -20.0f;
    self->unrollGain = 10.0f;
    self->maxWheelie = 0.78539807f;
    self->wheelieGain = 3.0f;
    self->invTopWheelie = 0.01f;
    self->preloadTime = 0.0f;
    self->preload = 0.0f;
    self->preloadMinRate = 40.0f;
    self->preloadMaxRate = 60.0f;
    self->maxPreload = 1000.0f;
    self->wheelieSum = 0.0f;
    self->momentScale.x = -0.5f;
    self->momentScale.y = 0.5f;
    self->momentScale.z = -0.25f;
    return self;
}

/* 0x001f0a50 (96 B) */
AirborneControlModel *AirborneControlModel_dtor(AirborneControlModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = AIR_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001f0ab0 (8 B) slot 27 */
void AirborneControlModel_SetBody(AirborneControlModel *self, PhysicsRigidBody *body)
{
    self->body = body;
}

/* 0x001f0ac0 (24 B) slot 28: the rider's input this frame */
void AirborneControlModel_Control(AirborneControlModel *self, float steer, s32 onGround,
                                  s32 stunt, float lean, float leanRate)
{
    self->onGround = onGround;
    self->stunt = stunt;
    self->steer = steer;
    self->lean = lean;
    self->leanRate = leanRate;
}

/* the body's torque / force plus v (v by value; inlined) */
static inline void Body_AddTorqueV(PhysicsRigidBody *b, Vec4 v)
{
    b->torque.x += v.x;
    b->torque.y += v.y;
    b->torque.z += v.z;
}

static inline void Body_AddForceV(PhysicsRigidBody *b, Vec4 v)
{
    b->force.x += v.x;
    b->force.y += v.y;
    b->force.z += v.z;
}

/* x mapped from [lo, hi] onto [k0, k1], clamped; 0 for an empty range (inlined) */
static inline float Ramp(float x, float lo, float hi, float k0, float k1)
{
    float k;

    if (hi != lo) {
        k = ((x - lo) * (k1 - k0)) / (hi - lo) + k0;
        if (!(k <= 1.0f))
            k = 1.0f;
        else if (k < 0.0f)
            k = 0.0f;
        return k;
    }
    return 0.0f;
}

/* t plus d (inlined) */
static inline void AC_AddTo(Vec4 *t, const Vec4 &d)
{
    t->x = t->x + d.x;
    t->y = t->y + d.y;
    t->z = t->z + d.z;
}

/* v / |v|, the origin for a zero v (rsqrt.s; inlined) */
static inline void AC_SafeNormalize(Vec4 *v)
{
    float len2 = v->x * v->x + v->y * v->y + v->z * v->z;

    if (0.0f == len2) {
        *v = s_origin;
    } else {
        float inv = RSQRTF(1.0f, len2);

        v->x = v->x * inv;
        v->y = v->y * inv;
        v->z = v->z * inv;
    }
}

/* 0x001f0ae0 (2028 B) GameObject slot 13 (see the top). The velocity
   along the push is computed and not used (as the original) */
int AirborneControlModel_Step(AirborneControlModel *self, float dt)
{
    PhysicsRigidBody *b;
    Vec4 t, h, f, lift;
    float e, k, len2, inv;

    (void)s_axisX;
    (void)s_axisZ;
    VU0_SET_DEFAULT(&t);
    self->wheelie = 0;
    if (self->onGround) {
        /* the wheelie: the pitch held at the lean's share of maxWheelie */
        if (self->throttle && self->body->localVelocity.z > 5.0f && !self->braking && !self->field_40 &&
            self->lean > 0.5f) {
            e = self->wheelieGain * (self->body->angles.x - (2.0f * self->lean * self->maxWheelie -
                                                     self->maxWheelie))
                - self->body->spin.x;
            self->wheelieSum += 500.0f * e * dt;
            {
                float factor = FMAX(FMIN(1.0f - self->body->localVelocity.z * self->invTopWheelie, 1.0f), 0.0f);

                t.x = factor * (1000.0f * e + self->wheelieSum);
            }
            t.y = 0.0f;
            t.z = 0.0f;
            self->wheelie = 1;
            Body_AddTorqueV(self->body, t);
        } else {
            self->wheelieSum = 0.0f;
        }

        /* the preload: leaned back rising fast, then thrown forward */
        if (!self->jumping && self->body->velocity.y > 5.0f && self->body->localVelocity.z > 30.0f && dt > 0.0f) {
            self->field_50 = 1;
            if (self->lean > 0.8f) {
                self->preloading = 1;
                self->preloadTime = 0.25f;
            }
            if (self->preloading && self->lean < -0.2f && self->leanRate < -self->preloadMinRate) {
                self->jumping = 1;
                self->preloadTime = 0.25f;
                self->preload = Ramp(self->leanRate, -self->preloadMinRate, -self->preloadMaxRate, 0.0f, 1.0f);
            }
        } else {
            self->field_50 = 0;
        }
    } else {
        if (self->preload <= 0.0f)
            self->field_50 = 0;
        t.x = self->lean * (self->momentScale.x * self->aeroMoment);
        t.y = self->steer * (self->momentScale.y * self->aeroMoment);
        t.z = self->steer * (self->momentScale.z * self->aeroMoment);
        if (self->stunt) {
            t.x *= 0.5f;
            t.y *= 0.5f;
            t.z *= 0.5f;
        }
        {
            PhysicsRigidBody *rb = self->body;
            AC_AddTo(&t, Vec4Scaled(rb->spin, self->aeroDamping));
            Body_AddTorqueV(self->body, t);

            /* sideways: along the model's x, level */
            Vec4_Default(&h);
            h.x = self->body->model->world[0].x;
            h.y = 0.0f;
            h.z = self->body->model->world[0].z;
            AC_SafeNormalize(&h);
            (void)VU0_DOT3(&self->body->velocity, &h);
            {
                float factor = self->aeroForce * self->steer;

                f = Vec4Scaled(h, factor);
            }
            Body_AddForceV(self->body, f);

            /* the bars straight, near level: unroll */
            if (FABSF(self->steer) < 0.1f && FABSF(self->body->angles.x) < 0.78f &&
                FABSF(self->body->angles.z) < 1.04f) {
                {
                    PhysicsRigidBody *body3 = self->body;
                    t.z = 100.0f * (body3->spin.z - -self->unrollGain * body3->angles.z);
                    t.x = 0.0f;
                }
                t.y = 0.0f;
                Body_AddTorqueV(self->body, t);
            }
        }
        self->preloading = 0;
    }

    if (self->jumping) {
        self->preloadTime -= dt;
        if (self->preloadTime > 0.0f) {
            {
                float k_2 = self->maxPreload * self->preload;
                lift = Vec4Scaled(s_axisY, k_2);
                Body_AddForceV(self->body, lift);
            }
        } else {
            self->jumping = 0;
        }
        self->field_50 = 1;
        self->preloading = 0;
    } else {
        self->preload = 0.0f;
    }
    if (self->preloading) {
        self->preloadTime -= dt;
        if (self->preloadTime < 0.0f) {
            self->preloading = 0;
            self->preloadTime = 0.0f;
        }
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428988 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004289a0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004289b0 */
static const void *AirborneControlModel_typeinfo_bases[] = { /* 0x004289c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *AirborneControlModel_typeinfo[2] = { "AirborneControlModel", AirborneControlModel_typeinfo_bases }; /* 0x004289d8 */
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
void *AirborneControlModel_vtable[] = {       /* 0x00456300 */
    (void *)AirborneControlModel_typeinfo, 0, (void *)AirborneControlModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)AirborneControlModel_Step,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)AirborneControlModel_SetBody,
    (void *)AirborneControlModel_Control,
};
