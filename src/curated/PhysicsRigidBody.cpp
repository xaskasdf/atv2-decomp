/* PhysicsRigidBody.cpp - curated reconstruction of the code at
 * 0x1465f0-0x147b3f (no asserts; named after its class): PhysicsRigidBody
 * (vtable 0x4526d0 : PhysicsBody, 0x340 B; typeinfo 0x41f050; see
 * curated/physics_object.h). Step turns the forces and torques of the step
 * into accelerations, integrates velocity, position, spin and orientation
 * (each with the body's integrator and the last step's derivatives), holds
 * the axes it is told to, limits speed and spin, and moves the soultree
 * model; a profiler section marks each stage. PhysicsBody.cpp ends before
 * it; Pixtrans.cpp follows at 0x147b40. (Only the ctor was compiled
 * without optimization.)
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/physics_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/hires_meter.h"        /* g_profiler, Profiler_Section */
#include "curated/psx_render.h"         /* Mem_*, memset */
#include "curated/v4.h"
#include "curated/vec4_make.h"
#include "curated/quat_matrix.h"

extern PhysicsRigidBody *PhysicsBody_ctor(PhysicsRigidBody *self, int active); /* 0x00145c00 */
extern PhysicsRigidBody *PhysicsBody_dtor(PhysicsRigidBody *self, short flag); /* 0x00145ee0 */
extern float FastAtan2(float y, float x);                                       /* 0x001ab880 */
extern void  SoultreeObject_SetMatrix(SoultreeObject *self, SoultreeObject *space, Vec4 *m); /* 0x00164c00 */
extern void  SoultreeObject_TranslateIn(SoultreeObject *self, SoultreeObject *space,
                                        const Vec4 *d);                         /* 0x00165a10 */
extern void  SoultreeObject_Rotate(SoultreeObject *self, const Vec4 *axis, float angle); /* 0x00165fc0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *v); /* 0x00166400 */
extern void  SoultreeObject_UpdateSearch(SoultreeObject *self);                 /* 0x00168120 */
extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncat(char *dst, const char *src, u32 n);                        /* FUN_0036fdf8 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */

#define PHYSICSRIGIDBODY_VTABLE (PhysicsRigidBody_vtable)
#define RB_VCALL(b, slot, T)    VIRTUAL_CALL((b), base.vptr, (slot), T)


/* the vector header's origin (static initializer 0x44ce00; its X, Y and Z
   axes, 0x00486590-0x004865b0, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486580 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00486590 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004865a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004865b0 (not used) */

extern Quat g_quat_00408a30;                    /* (0, 0, 0, 0) */

/* a model point in world space, as a temporary (inlined) */
struct RB_WorldPoint : Vec4 {
    RB_WorldPoint(SoultreeObject *m, const Vec4 &p) { SoultreeObject_PointToWorld(this, m, &p); }
};

/* a world direction of the model, as a temporary */
struct RB_WorldDir : Vec4 {
    RB_WorldDir(SoultreeObject *m, const Vec4 &v) { SoultreeObject_DirToWorld(this, m, &v); }
};

/* a's x, y or z differs from b's (inlined) */
static inline bool RB_Differs(const Vec4 &a, const Vec4 &b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

/* the angular acceleration: the inverse inertia times t (t by value; inlined) */
static inline void RB_SetAngularAccel(PhysicsRigidBody *self, Vec4 t)
{
    Vec4 r;

    VU0_SET_DEFAULT(&r);
    VU0_ROTATE(&r, &t, self->invInertia);
    self->field_90 = r;
}

/* q's derivative for the spin w, (0, w) q / 2 (inlined) */
static inline Quat Quat_Deriv(const Quat *q, const Vec4 *w)
{
    Quat r;

    r.w = -0.5f * (q->x * w->x + q->y * w->y + q->z * w->z);
    r.x = 0.5f * (q->w * w->x + q->y * w->z - q->z * w->y);
    r.y = 0.5f * (q->w * w->y + q->z * w->x - q->x * w->z);
    r.z = 0.5f * (q->w * w->z + q->x * w->y - q->y * w->x);
    return r;
}

/* q / |q| over all four components (VU0 rsqrt; inlined) */
static inline Quat Quat_Normalized(const Quat *q)
{
    Quat r;

#ifdef __MWERKS__
    __asm__ __volatile__(
    "lqc2 $vf1, 0(%1)\n"
    "vmul.wxyz $vf2, $vf1, $vf1\n"
    "vaddax.w $ACC, $vf2, $vf2x\n"
    "vmadday.w $ACC, $vf0, $vf2y\n"
    "vmaddz.w $vf3, $vf0, $vf2z\n"
    "vrsqrt $Q, $vf0w, $vf3w\n"
    "vwaitq\n"
    "vmulq.wxyz $vf4, $vf1, $Q\n"
    "sqc2 $vf4, 0(%0)\n"
        : : "r"(&r), "r"(q) : "memory");
#else
    float k = 1.0f / sqrtf(q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z);

    r.w = q->w * k;
    r.x = q->x * k;
    r.y = q->y * k;
    r.z = q->z * k;
#endif
    return r;
}

/* four floats as a quaternion temporary (w, x, y, z) */
struct QuatK : Quat {
    QuatK(float a, float b, float c, float d) { w = a; x = b; y = c; z = d; }
};
/* a rotation matrix's quaternion: the largest of the four trial values
   gives the others (inlined) */
static inline Quat Quat_FromMatrix(const Vec4 *m)
{
    float w = 0.25f * (m[2].z + ((1.0f + m[0].x) + m[1].y));
    float x = 0.25f * (((1.0f + m[0].x) - m[1].y) - m[2].z);
    float y = 0.25f * (((1.0f - m[0].x) + m[1].y) - m[2].z);
    float z = 0.25f * (m[2].z + ((1.0f - m[0].x) - m[1].y));
    Quat r;
    QuatK t(w, x, y, z);

    if (t.w > t.x && t.w > t.y && t.w > t.z) {
        r.w = SQRTF(w);
        float k = 0.25f / r.w;
        r.x = k * (m[1].z - m[2].y);
        r.y = k * (m[2].x - m[0].z);
        r.z = k * (m[0].y - m[1].x);
    } else if (t.x > t.y && t.x > t.z) {
        r.x = SQRTF(x);
        float k = 0.25f / r.x;
        r.w = k * (m[1].z - m[2].y);
        r.y = k * (m[0].y + m[1].x);
        r.z = k * (m[0].z + m[2].x);
    } else if (t.y > t.z) {
        r.y = SQRTF(y);
        float k = 0.25f / r.y;
        r.w = k * (m[2].x - m[0].z);
        r.x = k * (m[0].y + m[1].x);
        r.z = k * (m[1].z + m[2].y);
    } else {
        r.z = SQRTF(z);
        float k = 0.25f / r.z;
        r.w = k * (m[0].y - m[1].x);
        r.x = k * (m[0].z + m[2].x);
        r.y = k * (m[1].z + m[2].y);
    }
    return r;
}

/* the matrix value type and Quat_ToMatrix: curated/quat_matrix.h */
typedef QuatMatrix RB_Mat;

/* 0x001465f0 (140 B); active passed on (to GameObject's) */
PhysicsRigidBody *PhysicsRigidBody_ctor(PhysicsRigidBody *volatile self, int active)
{
    PhysicsBody_ctor(self, active);
    self->base.vptr = PHYSICSRIGIDBODY_VTABLE;
    self->field_1c0 = 0;
    self->moveAxes[0] = 1;
    self->moveAxes[1] = 1;
    self->moveAxes[2] = 1;
    self->spinAxes[0] = 1;
    self->spinAxes[1] = 1;
    self->spinAxes[2] = 1;
    RB_VCALL(self, RB_SLOT_47, void (*)(PhysicsRigidBody *))(self);
    self->field_338 = 0;
    return self;
}

/* 0x00146680 (96 B) vtable slot 0 */
PhysicsRigidBody *PhysicsRigidBody_dtor(PhysicsRigidBody *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PHYSICSRIGIDBODY_VTABLE;
        PhysicsBody_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001466e0 (16 B) which world axes it may move along (0: held) */
void PhysicsRigidBody_SetMoveAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z)
{
    self->moveAxes[0] = x;
    self->moveAxes[1] = y;
    self->moveAxes[2] = z;
}

/* 0x001466f0 (16 B) which axes it may spin about (0: held) */
void PhysicsRigidBody_SetSpinAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z)
{
    self->spinAxes[0] = x;
    self->spinAxes[1] = y;
    self->spinAxes[2] = z;
}

/* 0x00146700 (116 B) vtable slot 47: at rest, the history cleared */
void PhysicsRigidBody_Reset(PhysicsRigidBody *self)
{
    self->force = s_origin;
    self->torque = s_origin;
    self->field_80 = s_origin;
    self->field_90 = s_origin;
    self->velocity = s_origin;
    self->localVelocity = s_origin;
    self->lastVelocity = s_origin;
    self->spin = s_origin;
    self->speed = 0.0f;
    RB_VCALL(self, RB_SLOT_CLEAR_HISTORY, void (*)(PhysicsRigidBody *))(self);
}

/* 0x00146780 (200 B) vtable slot 42: the integrators' derivatives */
void PhysicsRigidBody_ClearHistory(PhysicsRigidBody *self)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        memset(self->velocityHist[i], 0, sizeof(self->velocityHist[i]));
        self->spinHist[i] = g_quat_00408a30;
        memset(self->accelHist[i], 0, sizeof(self->accelHist[i]));
        memset(self->angAccelHist[i], 0, sizeof(self->angAccelHist[i]));
    }
}

/* q's Euler angles: pitch in x, yaw in y, roll in z, each negated (inlined) */
static inline V4 Quat_Angles(const Quat *q)
{
    V4 r;
    float rollY = 2.0f * (q->x * q->y + q->w * q->z);
    float rollX = 1.0f - 2.0f * (q->x * q->x + q->z * q->z);
    float yawY = 2.0f * (q->x * q->z + q->w * q->y);
    float pitchY = 2.0f * (q->y * q->z - q->w * q->x);
    float yawX = 1.0f - 2.0f * (q->x * q->x + q->y * q->y);

    r.y = -FastAtan2(yawY, yawX);
    r.z = -FastAtan2(rollY, rollX);
    r.x = -FastAtan2(-pitchY, SQRTF(rollY * rollY + rollX * rollX));
    return r;
}

/* 0x00146850 (388 B) vtable slot 12: steps it unless its owner does, then
   the orientation as angles and the speed */
int PhysicsRigidBody_Tick(PhysicsRigidBody *self, float dt)
{
    float v2, len;

    if (!self->field_338)
        RB_VCALL(self, RB_SLOT_STEP, int (*)(PhysicsRigidBody *, float))(self, dt);
    *(V4 *)&self->angles = Quat_Angles(&self->orientation);
    len = 0.0f;
    v2 = self->velocity.x * self->velocity.x + self->velocity.y * self->velocity.y +
         self->velocity.z * self->velocity.z;
    if (v2 == 0.0f) {
        self->speed = len;
    } else {
        len = 1.0f / (RSQRTF(1.0f, v2));                    /* (rsqrt.s) */
        self->speed = len;
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x001469e0 (4320 B) vtable slot 13: the step of dt (asleep: only the
   forces and corrections cleared) */
int PhysicsRigidBody_Step(PhysicsRigidBody *self, float dt)
{
    RB_Mat rows;
    Vec4 axis, d;
    float v2, k, angle, inv;

    if (self->awake) {
        static s32 s_profQuat = Profiler_Section("CurrentQuaternion");     /* 0x004865c0, guarded */
        (void)s_profQuat;
        self->lastVelocity = self->velocity;
        self->position = RB_WorldPoint(self->model, self->centreOfMass);
        self->orientation = Quat_FromMatrix(self->model->world);

        static s32 s_profAccel = Profiler_Section("Acceleration");         /* 0x004865c8, guarded */
        (void)s_profAccel;
        self->field_80 = Vec4Make(self->invMass * self->force.x, self->invMass * self->force.y, self->invMass * self->force.z, 1.0f);
        if (!self->moveAxes[0]) {
            self->velocity.x = 0.0f;
            self->field_80.x = 0.0f;
            self->accelHist[1][0] = 0.0f;
        }
        if (!self->moveAxes[1]) {
            self->velocity.y = 0.0f;
            self->field_80.y = 0.0f;
            self->accelHist[1][1] = 0.0f;
        }
        if (!self->moveAxes[2]) {
            self->velocity.z = 0.0f;
            self->field_80.z = 0.0f;
            self->accelHist[1][2] = 0.0f;
        }
        self->accelHist[0][0] = self->field_80.x;
        self->accelHist[0][1] = self->field_80.y;
        self->accelHist[0][2] = self->field_80.z;

        static s32 s_profIntegrate = Profiler_Section("Integrate");        /* 0x004865d0, guarded */
        (void)s_profIntegrate;
        self->integrate(dt, 3, &self->velocity.x, self->accelHist[0]);

        static s32 s_profVelocity = Profiler_Section("Velocity");          /* 0x004865d8, guarded */
        (void)s_profVelocity;
        v2 =VU0_DOT3(&self->velocity, &self->velocity);
        if (!(v2 <= self->maxSpeed2)) {
            k = SQRTF(self->maxSpeed2 / v2);
            self->velocity.x = self->velocity.x * k;
            self->velocity.y = self->velocity.y * k;
            self->velocity.z = self->velocity.z * k;
        }
        self->velocityHist[0][0] = self->velocity.x;
        self->velocityHist[0][1] = self->velocity.y;
        self->velocityHist[0][2] = self->velocity.z;
        self->integrate(dt, 3, &self->position.x, self->velocityHist[0]);

        static s32 s_profAngAccel = Profiler_Section("AngularAcceleration"); /* 0x004865e0, guarded */
        (void)s_profAngAccel;
        RB_SetAngularAccel(self, self->torque);
        if (!self->spinAxes[0]) {
            self->spin.x = 0.0f;
            self->field_90.x = 0.0f;
            self->angAccelHist[1][0] = 0.0f;
        }
        if (!self->spinAxes[1]) {
            self->spin.y = 0.0f;
            self->field_90.y = 0.0f;
            self->angAccelHist[1][1] = 0.0f;
        }
        if (!self->spinAxes[2]) {
            self->spin.z = 0.0f;
            self->field_90.z = 0.0f;
            self->angAccelHist[1][2] = 0.0f;
        }
        self->angAccelHist[0][0] = self->field_90.x;
        self->angAccelHist[0][1] = self->field_90.y;
        self->angAccelHist[0][2] = self->field_90.z;
        self->integrate(dt, 3, &self->spin.x, self->angAccelHist[0]);

        static s32 s_profAngRate = Profiler_Section("AngularRate");        /* 0x004865e8, guarded */
        (void)s_profAngRate;
        v2 =VU0_DOT3(&self->spin, &self->spin);
        if (!(v2 <= self->maxSpin2)) {
            k = SQRTF(self->maxSpin2 / v2);
            self->spin.x = self->spin.x * k;
            self->spin.y = self->spin.y * k;
            self->spin.z = self->spin.z * k;
        }
        if (!(self->spin.x <= self->maxSpin.x))
            self->spin.x = self->maxSpin.x;
        else if (self->spin.x < self->minSpin.x)
            self->spin.x = self->minSpin.x;
        if (!(self->spin.y <= self->maxSpin.y))
            self->spin.y = self->maxSpin.y;
        else if (self->spin.y < self->minSpin.y)
            self->spin.y = self->minSpin.y;
        if (!(self->spin.z <= self->maxSpin.z))
            self->spin.z = self->maxSpin.z;
        else if (self->spin.z < self->minSpin.z)
            self->spin.z = self->minSpin.z;

        /* the orientation's derivative, (0, spin) q / 2 */
        self->spinHist[0] = Quat_Deriv(&self->orientation, &self->spin);
        self->integrate(dt, 4, &self->orientation.w, &self->spinHist[0].w);

        static s32 s_profSoultree = Profiler_Section("UpdateSoultree");    /* 0x004865f0, guarded */
        (void)s_profSoultree;
        self->orientation = Quat_Normalized(&self->orientation);
        rows = Quat_ToMatrix(&self->orientation);
        SoultreeObject_SetMatrix(self->model, NULL, rows.r);
        if (RB_Differs(self->turn, s_origin) != 0) {
            VU0_SET_DEFAULT(&axis);
            axis = RB_WorldDir(self->model, self->turn);
            angle = SQRTF(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
            if (angle != 0.0f) {
                inv = 1.0f / angle;
                axis.x = axis.x * inv;
                axis.y = axis.y * inv;
                axis.z = axis.z * inv;
                SoultreeObject_Rotate(self->model, &axis, angle);
            }
        }
        self->position.x += self->shift.x;
        self->position.y += self->shift.y;
        self->position.z += self->shift.z;
        /* the model's origin: the centre of mass less its turned offset */
        d = Vec4Diff(self->position, RB_WorldDir(self->model, self->centreOfMass));
        SoultreeObject_TranslateIn(self->model, NULL, &d);
        SoultreeObject_UpdateSearch(self->model);
        self->localVelocity = RB_VCALL(self, RB_SLOT_GET_LOCAL_VELOCITY, Vec4 (*)(PhysicsRigidBody *))(self);
        self->worldSpin = RB_VCALL(self, RB_SLOT_GET_SPIN, Vec4 (*)(PhysicsRigidBody *))(self);
    }
    self->force = s_origin;
    self->torque = s_origin;
    self->field_180 = s_origin;
    self->field_190 = s_origin;
    self->shift = s_origin;
    self->turn = s_origin;
    RB_VCALL(self, RB_SLOT_CLEAR_HANDLED, void (*)(PhysicsRigidBody *))(self);
    return 1;
}

/* 0x00147ac0 (48 B) vtable slot 46: the spin in world terms */
Vec4 *PhysicsRigidBody_GetSpin(Vec4 *out, PhysicsRigidBody *self)
{
    SoultreeObject_DirToWorld(out, self->model, &self->spin);
    return out;
}

/* 0x00147af0 (48 B) vtable slot 43: the velocity in the body's frame */
Vec4 *PhysicsRigidBody_GetLocalVelocity(Vec4 *out, PhysicsRigidBody *self)
{
    SoultreeObject_DirToLocal(out, self->model, &self->velocity);
    return out;
}

/* 0x00147b20 (12 B) vtable slot 44 */
void PhysicsRigidBody_GetVelocity(Vec4 *out, PhysicsRigidBody *self)
{
    *out = self->velocity;
}

/* 0x00147b30 (12 B) vtable slot 45: the spin in the body's frame */
void PhysicsRigidBody_GetLocalSpin(Vec4 *out, PhysicsRigidBody *self)
{
    *out = self->spin;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041efc8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041efe0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041eff0 */
static const void *PhysicsBody_typeinfo_bases[] = {          /* 0x0041f010 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsBody_typeinfo[2] = { "PhysicsBody", PhysicsBody_typeinfo_bases };         /* 0x0041f028 */
static const void *PhysicsRigidBody_typeinfo_bases[] = {     /* 0x0041f030 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)PhysicsBody_typeinfo, 0, 0, 0,
};
static const void *PhysicsRigidBody_typeinfo[2] = { "PhysicsRigidBody", PhysicsRigidBody_typeinfo_bases };    /* 0x0041f050 */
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
void PhysicsBody_AddHandled(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
void PhysicsBody_AddTouching(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
void PhysicsBody_ClearHandled(struct PhysicsRigidBody *);
void PhysicsBody_ClearTouching(struct PhysicsRigidBody *);
int PhysicsBody_IsHandled(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
int PhysicsBody_Render3D(struct PhysicsRigidBody *);
void PhysicsBody_SetAwake(struct PhysicsRigidBody *, int);
void PhysicsBody_SetField260(struct PhysicsRigidBody *, float);
void PhysicsBody_SetField40(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetField50(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetFieldB0(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetInertia(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetMass(struct PhysicsRigidBody *, float);
void PhysicsBody_SetMaxSpeed(struct PhysicsRigidBody *, float);
void PhysicsBody_SetMaxSpin(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetModel(struct PhysicsRigidBody *, struct SoultreeNode *);
void *PhysicsRigidBody_vtable[] = {           /* 0x004526d0 */
    (void *)PhysicsRigidBody_typeinfo, 0, (void *)PhysicsRigidBody_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PhysicsRigidBody_Tick, (void *)PhysicsRigidBody_Step,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)PhysicsBody_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PhysicsBody_SetModel, (void *)PhysicsBody_SetMass,
    (void *)PhysicsBody_SetInertia, (void *)PhysicsBody_SetMaxSpeed, (void *)PhysicsBody_SetMaxSpin,
    (void *)PhysicsBody_SetField260, (void *)PhysicsBody_SetFieldB0, (void *)PhysicsBody_SetField40,
    (void *)PhysicsBody_SetField50, (void *)PhysicsBody_SetAwake, (void *)PhysicsBody_ClearTouching,
    (void *)PhysicsBody_AddTouching, (void *)PhysicsBody_ClearHandled, (void *)PhysicsBody_AddHandled,
    (void *)PhysicsBody_IsHandled, (void *)PhysicsRigidBody_ClearHistory,
    (void *)PhysicsRigidBody_GetLocalVelocity, (void *)PhysicsRigidBody_GetVelocity,
    (void *)PhysicsRigidBody_GetLocalSpin, (void *)PhysicsRigidBody_GetSpin, (void *)PhysicsRigidBody_Reset,
};
