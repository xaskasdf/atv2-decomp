/* SimpleThrillCamera.cpp - curated reconstruction of the TU of
 * SimpleThrillCamera (0x1aa3f0-0x1aab4f, no asserts; the name is the
 * class's): the jump camera (vtable 0x4543b0 : CameraBehavior; see
 * curated/camera_behavior.h). Quad2D.cpp ends before it; fastmath.cpp
 * follows at 0x1aab50.
 *
 * When placed, the camera goes three quarters of the way along the
 * target's jump (the time up from its upward speed and 32.2 ft/s^2,
 * longer when the ground falls away), a little back and to the side,
 * half as high above it. Its field of view goes from nearFov to farFov
 * with the distance across x/z.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/camera_behavior.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vec4_make.h"

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

/* the vector header's origin (static initializer 0x0044de20; its X, Y and
   Z axes follow, not used) */
#include "curated/v4.h"
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004987a0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004987b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004987c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004987d0 (not used) */

#define CAM_CALL(c, slot, T)    VIRTUAL_CALL((c), base.vptr, (slot), T)

/* x, y and z equal (inlined) */
static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* 0x001aa3f0 (112 B) */
SimpleThrillCamera *SimpleThrillCamera_ctor(SimpleThrillCamera *self)
{
    CameraBehavior_ctor(&self->base);
    self->base.vptr = SimpleThrillCamera_vtable;
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->prevTarget);
    self->field_0c = 80.0f;
    self->target = NULL;
    self->node = NULL;
    self->prevTarget = s_origin;                            /* (after vf0) */
    self->speed = 0.0f;
    self->height = 3.0f;
    self->placed = 0;
    return self;
}

/* 0x001aa460 (96 B) */
SimpleThrillCamera *SimpleThrillCamera_dtor(SimpleThrillCamera *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SimpleThrillCamera_vtable;
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001aa4c0 (40 B) the target followed; mph to ft/s */
void SimpleThrillCamera_Set(SimpleThrillCamera *self, PhysicsRigidBody *target, float height,
                            float mph)
{
    self->target = target;
    self->node = NULL;
    self->speed = 1.46666f * mph;
    self->height = height;
}

/* v scaled by k (v first), w 1, as a temporary */
struct Vec4ScaledR : Vec4 {
    Vec4ScaledR(const Vec4 &v, float k) { VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};

/* 0x001aa4f0 (564 B) vtable slot 3: the camera (placed the first time),
   where it looks and its field of view (each pointer may be NULL);
   following a node, its velocity is its move over dt */
void SimpleThrillCamera_GetView(SimpleThrillCamera *self, s32 *lookSet, float dt, Vec4 *pos,
                                Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    Vec4 look, tpos, vel;
    float inv, f;

    (void)lookSet;                                          /* (not set) */
    (void)dir;
    (void)up;
    (void)roll;
    VU0_SET_DEFAULT(&look);   /* (vf0) */
    VU0_SET_DEFAULT(&tpos);   /* (vf0: constructed, not copied) */
    VU0_SET_DEFAULT(&vel);   /* (vf0) */
    if (self->target != NULL) {
        SoultreeObject_GetPositionIn(self->target->model, NULL, &tpos);
        vel = self->target->velocity;
    } else {
        SoultreeObject_GetPositionIn(self->node, NULL, &tpos);
        bool same = Vec4_Equal3(&self->prevTarget, &s_origin);

        if (same) {
            VEC4_SET(&vel, 0.0f, 0.0f, 0.0f, 1.0f);
        } else {
            inv = 1.0f / dt;
            vel = Vec4ScaledR(Vec4Diff(tpos, self->prevTarget), inv);
        }
        self->prevTarget = tpos;
    }
    look = CAM_CALL(self, STC_SLOT_GET_LOOK_AT,
                    Vec4 (*)(SimpleThrillCamera *, const Vec4 *))(self, &tpos);
    if (self->placed == 0) {
        self->pos = CAM_CALL(self, STC_SLOT_GET_POSITION,
                             Vec4 (*)(SimpleThrillCamera *, const Vec4 *, const Vec4 *))(
            self, &tpos, &vel);
        self->placed = 1;
    }
    f = CAM_CALL(self, STC_SLOT_GET_FOV, float (*)(SimpleThrillCamera *, const Vec4 *))(self, &tpos);
    if (pos != NULL)
        *pos = self->pos;
    if (lookAt != NULL)
        *lookAt = look;
    if (fov != NULL)
        *fov = f;
}

/* 0x001aa730 (8 B) vtable slot 0 (Enter): placed again on the next view */
void SimpleThrillCamera_Enter(SimpleThrillCamera *self, const CameraState *from, s32 arg)
{
    (void)from;
    (void)arg;
    self->placed = 0;
}

/* 0x001aa740 (8 B) vtable slot 4: p kept clear of the ground (lifted when
   lift), 1 when it was; nothing here */
int SimpleThrillCamera_FitPoint(SimpleThrillCamera *self, Vec4 *p, s32 lift)
{
    (void)self;
    (void)p;
    (void)lift;
    return 1;
}

/* 0x001aa750 (176 B) vtable slot 5: the field of view for the distance
   across x/z to the target, clamped */
float SimpleThrillCamera_GetFov(SimpleThrillCamera *self, const Vec4 *target)
{
    Vec4 t;

    VEC4_COPY_CTOR(&t, target);
    float dx, dz, fov, range;

    t.y += 3.0f;                                            /* (not used) */
    dx = self->pos.x - t.x;
    dz = self->pos.z - t.z;
    fov = SQRTF(dx * dx + dz * dz);
    fov = (self->farDist - fov) / (self->farDist - self->nearDist);
    range = self->nearFov - self->farFov;
    fov = self->farFov + range * fov;
    if (fov < self->farFov)
        fov = self->farFov;
    if (!(fov <= self->nearFov))
        fov = self->nearFov;
    return fov;
}

/* 0x001aa800 (68 B) vtable slot 6: 3 above the target */
void SimpleThrillCamera_GetLookAt(Vec4 *out, SimpleThrillCamera *self, const Vec4 *target)
{
    Vec4 t, r;

    (void)self;
    VEC4_COPY_CTOR(&t, target);
    VU0_SET_DEFAULT(&r);
    r = t;
    r.y += 3.0f;
    *out = r;
}

#include "curated/v4.h"

/* 0x001aa850 (768 B) vtable slot 7: where the camera goes for the target
   at tp moving at v */
void SimpleThrillCamera_GetPosition(Vec4 *ret, SimpleThrillCamera *self, const Vec4 *target,
                                    const Vec4 *velocity)
{
    V4 tp(V4_UNSET), v(V4_UNSET), land(V4_UNSET), flat(V4_UNSET), cam(V4_UNSET);
    float up, t, y, drop;

    VEC4_COPY_CTOR2(&tp, target, &v, velocity);
    VU0_SET_DEFAULT(&land);
    VU0_SET_DEFAULT(&flat);
    VU0_SET_DEFAULT(&cam);
    {
        float climb = 1.5f;

        up = 0.0310559f * v.y;                                  /* time to the top: v.y / 32.2 */
        t = climb * up;
        flat = v;
        flat.y = 0.0f;
        land = tp + flat * (2.0f * up);
    }
    y = land.y;
    CAM_CALL(self, STC_SLOT_FIT_POINT, int (*)(SimpleThrillCamera *, Vec4 *, s32))(self, &land, 1);
    drop = y - land.y;
    if (!(drop <= 1.0f))
        t += 0.5f * (drop / FABSF(v.y));
    cam = tp + v * t + v * -0.2f + V4(v.z, 0.0f, -v.x, 1.0f) * 0.45f;
    CAM_CALL(self, STC_SLOT_FIT_POINT, int (*)(SimpleThrillCamera *, Vec4 *, s32))(self, &cam, 1);
    cam.y = tp.y - 0.5f * (tp.y - cam.y);
    *ret = cam;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00422388 */
static const void *SimpleThrillCamera_typeinfo_bases[] = {   /* 0x00422390 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleThrillCamera_typeinfo[2] = { "SimpleThrillCamera", SimpleThrillCamera_typeinfo_bases };  /* 0x004223a0 */
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void *SimpleThrillCamera_vtable[] = {         /* 0x004543b0 */
    (void *)SimpleThrillCamera_typeinfo, 0, (void *)SimpleThrillCamera_Enter, (void *)CameraBehavior_Leave,
    (void *)CameraBehavior_Update, (void *)SimpleThrillCamera_GetView, (void *)SimpleThrillCamera_FitPoint,
    (void *)SimpleThrillCamera_GetFov, (void *)SimpleThrillCamera_GetLookAt,
    (void *)SimpleThrillCamera_GetPosition,
};
