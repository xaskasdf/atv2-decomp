/* SimpleTVCamera.cpp - curated reconstruction of TU "SimpleTVCamera.cpp"
 * (0x1ac0d0-0x1acaff, asserts at 0x422440): the TV camera (vtable
 * 0x454430 : CameraBehavior; see curated/camera_behavior.h). SearchList.cpp
 * ends before it; Mesh.cpp follows at 0x1acb00.
 *
 * The camera sits on the nearest of its spots (one that sees the target,
 * when checkSight), looks 'height' above the target and zooms from the
 * spot's nearFov to farFov with the distance. It stays on a spot at least
 * minHold seconds; on each change of spot, holdChance percent of the time
 * it holds that spot's own shot (its direction and up, no zoom) instead.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/camera_behavior.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern float sqrtf(float x);                                                    /* sqrt.s */

static const char kFile[] = "SimpleTVCamera.cpp";

/* the vector header's origin (static initializer 0x0044dea0; its X, Y and
   Z axes follow, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498940 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498950 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498960 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498970 (not used) */

#define CAM_CALL(c, slot, T)    VIRTUAL_CALL((c), base.vptr, (slot), T)

/* x, y and z equal (inlined) */
static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* 0x001ac0d0 (152 B) */
SimpleTVCamera *SimpleTVCamera_ctor(SimpleTVCamera *self)
{
    CameraBehavior_ctor(&self->base);
    self->base.vptr = SimpleTVCamera_vtable;
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->prevTarget);
    VU0_SET_DEFAULT(&self->targetPos);
    VU0_SET_DEFAULT(&self->targetVel);
    self->fov = 60.0f;
    self->target = NULL;
    self->node = NULL;
    self->prevTarget = s_origin;                            /* (after vf0) */
    self->spot = -1;
    self->spotCount = 0;
    self->lastSpot = 0;
    self->spotCapacity = 0;
    self->spots = NULL;
    self->holdShot = 0;
    self->checkSight = 0;
    self->holdTime = 0.0f;
    self->minHold = 0.0f;
    return self;
}

/* 0x001ac170 (124 B) the spots freed */
SimpleTVCamera *SimpleTVCamera_dtor(SimpleTVCamera *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SimpleTVCamera_vtable;
        if (self->spots != NULL)
            Mem_Free(self->spots, kFile, 42);
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ac1f0 (40 B) the target followed; mph to ft/s */
void SimpleTVCamera_Set(SimpleTVCamera *self, PhysicsRigidBody *target, float height, float mph)
{
    self->target = target;
    self->node = NULL;
    self->speed = 1.46666f * mph;
    self->height = height;
}

/* 0x001ac220 (8 B) vtable slot 0 (Enter): nothing */
void SimpleTVCamera_Enter(SimpleTVCamera *self, const CameraState *from, s32 arg)
{
    (void)self;
    (void)from;
    (void)arg;
}

/* v scaled by k (v first), w 1, as a temporary */
struct Vec4ScaledR : Vec4 {
    Vec4ScaledR(const Vec4 &v, float k) { VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};

/* 0x001ac230 (688 B) vtable slot 3: the camera on its spot, the look-at
   (*lookSet 1) or, holding the spot's shot, its direction and up (*lookSet
   0; roll untouched),
   and the field of view (each pointer but lookSet may be NULL);
   following a node, its velocity is its move over dt */
void SimpleTVCamera_GetView(SimpleTVCamera *self, s32 *lookSet, float dt, Vec4 *pos,
                            Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    Vec4 look;
    float inv;

    (void)roll;

    VU0_SET_DEFAULT(&look);   /* (vf0) */
    if (self->target != NULL) {
        SoultreeObject_GetPositionIn(self->target->model, NULL, &self->targetPos);
        self->targetVel = self->target->velocity;
    } else {
        SoultreeObject_GetPositionIn(self->node, NULL, &self->targetPos);
        bool same = Vec4_Equal3(&self->prevTarget, &s_origin);

        if (same) {
            VEC4_SET(&self->targetVel, 0.0f, 0.0f, 0.0f, 1.0f);
        } else {
            inv = 1.0f / dt;
            self->targetVel = Vec4ScaledR(Vec4Diff(self->targetPos, self->prevTarget), inv);
        }
        self->prevTarget = self->targetPos;
    }
    look = CAM_CALL(self, TVC_SLOT_GET_LOOK_AT, Vec4 (*)(SimpleTVCamera *, const Vec4 *))(
        self, &self->targetPos);
    self->pos = CAM_CALL(self, TVC_SLOT_GET_POSITION,
                         Vec4 (*)(SimpleTVCamera *, const Vec4 *, const Vec4 *, float))(
        self, &self->targetPos, &self->targetVel, dt);
    self->fov = CAM_CALL(self, TVC_SLOT_GET_FOV, float (*)(SimpleTVCamera *, const Vec4 *))(
        self, &look);
    if (pos != NULL)
        *pos = self->pos;
    if (fov != NULL)
        *fov = self->fov;
    if (self->holdShot != 0) {
        if (dir != NULL)
            *dir = self->spots[self->spot].dir;
        if (up != NULL)
            *up = self->spots[self->spot].up;
        *lookSet = 0;
    } else {
        if (lookAt != NULL)
            *lookAt = look;
        *lookSet = 1;
    }
}

/* 0x001ac4e0 (64 B) vtable slot 4: height above the target */
void SimpleTVCamera_GetLookAt(Vec4 *out, SimpleTVCamera *self, const Vec4 *target)
{
    Vec4 t, r;

    VEC4_COPY_CTOR(&t, target);
    VU0_SET_DEFAULT(&r);
    r = t;
    r.y += self->height;
    *out = r;
}

/* 0x001ac520 (92 B) vtable slot 5: the spot ChooseSpot settles on (the
   velocity copied, not used) */
void SimpleTVCamera_GetPosition(Vec4 *out, SimpleTVCamera *self, const Vec4 *target,
                                const Vec4 *velocity, float dt)
{
    Vec4 t, v, r;
    VEC4_COPY_CTOR2(&t, target, &v, velocity);

    (void)v;
    VU0_SET_DEFAULT(&r);   /* (vf0) */
    CAM_CALL(self, TVC_SLOT_CHOOSE_SPOT, int (*)(SimpleTVCamera *, const Vec4 *, Vec4 *, float))(
        self, &t, &r, dt);
    *out = r;
}

/* 0x001ac580 (236 B) vtable slot 6: the spot's field of view for the
   distance across x/z to the look-at, clamped; 70 without a spot, the
   near one holding a shot */
float SimpleTVCamera_GetFov(SimpleTVCamera *self, const Vec4 *look)
{
    Vec4 t;

    VEC4_COPY_CTOR(&t, look);
    float dx, dz, dist, fov;
    float farFov;
    float nearFov;
    float farDist;
    float nearDist;

    if (self->spot < 0)
        return 70.0f;
    farFov = self->spots[self->spot].farFov;
    nearFov = self->spots[self->spot].nearFov;
    farDist = self->spots[self->spot].farDist;
    nearDist = self->spots[self->spot].nearDist;
    if (farFov == nearFov)
        return farFov;
    fov = nearFov;
    if (self->holdShot == 0) {
        dx = self->pos.x - t.x;
        dz = self->pos.z - t.z;
        dist = SQRTF(dx * dx + dz * dz);
        {
            float d = farDist - nearDist;
            float k = nearFov - farFov;

            dist = (farDist - dist) / d;
            fov = farFov + k * dist;
        }
        if (fov < farFov)
            fov = farFov;
        if (!(fov <= nearFov))
            fov = nearFov;
    }
    return fov;
}

/* rand / 2^31 (inlined) */
static inline float Rand01(void)
{
    return 4.65661287e-10f * (float)rand();
}

/* |a - b| squared over x, y, z (inlined) */
static inline float Vec4_DistSq(const Vec4 *a, const Vec4 *b)
{
    float dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;

    return (dx * dx + dy * dy) + dz * dz;
}

/* 0x001ac670 (864 B) vtable slot 7: the nearest spot (that sees the
   target, with checkSight; all spotCapacity of them, as the original)
   taken unless the current one is held for less than minHold; its
   position into out. On a new spot, whether to hold its shot: 1 then,
   else 0. */
int SimpleTVCamera_ChooseSpot(SimpleTVCamera *self, const Vec4 *target, Vec4 *out, float dt)
{
    Vec4 ray[2], d, dir, hit, normal;                       /* (vf0) */
    TVSpot *s;
    float best2, d2, len, inv;
    s32 i, best, blocked;

    VU0_SET_DEFAULT(&ray[0]);
    VU0_SET_DEFAULT(&ray[1]);
    VU0_SET_DEFAULT(&d);
    VU0_SET_DEFAULT(&dir);
    VU0_SET_DEFAULT(&hit);
    VU0_SET_DEFAULT(&normal);
    best = self->spot;
    best2 = 3.4028235e38f;
    for (i = 0; i < self->spotCapacity; i++) {
        blocked = 0;
        if (self->checkSight != 0) {
            s = &self->spots[i];
            {
                Vec4 t_;
                VEC4_SET(&t_, target->x - s->pos.x, target->y - s->pos.y, target->z - s->pos.z, 1.0f);
                d = t_;
            }
            VU0_Normalize(&dir, &d);
            len = SQRTF((d.x * d.x + d.y * d.y) + d.z * d.z);
            dir.x *= len;                                   /* (d again, as the original) */
            dir.y *= len;
            dir.z *= len;
            ray[0] = self->spots[i].pos;
            {
                Vec4 t_;
                VEC4_SET(&t_, ray[0].x + dir.x, ray[0].y + dir.y, ray[0].z + dir.z, 1.0f);
                ray[1] = t_;
            }
            if (Collision_RayCast(ray, &hit, &normal, 1, 0, NULL, 0xffffffff, NULL, 1))
                blocked = 1;
        }
        s = &self->spots[i];
        d2 = Vec4_DistSq(target, &s->pos);
        if (!(best2 <= d2) && !blocked) {
            best2 = d2;
            best = i;
        }
    }
    if (best != self->spot) {
        if (self->holdTime >= self->minHold || self->spot == -1) {
            self->spot = best;
            self->holdTime = 0.0f;
        } else {
            self->holdTime = self->holdTime + dt;
        }
    }
    *out = self->spots[self->spot].pos;
    if (self->spot != self->lastSpot) {
        self->lastSpot = self->spot;
        if (100.0f * Rand01() < self->spots[self->spot].holdChance)
            self->holdShot = 1;
        else
            self->holdShot = 0;
        return 1;
    }
    return 0;
}

/* 0x001ac9d0 (304 B) the next spot filled; 0 when they are all used */
int SimpleTVCamera_AddSpot(SimpleTVCamera *self, const Vec4 *pos, float nearFov, float farFov,
                           float farDist, float nearDist, float holdChance, s32 field_44,
                           const Vec4 *dir, const Vec4 *up)
{
    if (!(self->spotCount < self->spotCapacity))
        return 0;
    self->spots[self->spotCount].pos = *pos;
    self->spots[self->spotCount].nearFov = nearFov;
    self->spots[self->spotCount].farFov = farFov;
    self->spots[self->spotCount].farDist = farDist;
    self->spots[self->spotCount].nearDist = nearDist;
    self->spots[self->spotCount].field_44 = field_44;
    self->spots[self->spotCount].dir = *dir;
    self->spots[self->spotCount].up = *up;
    self->spots[self->spotCount++].holdChance = holdChance;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00422478 */
static const void *SimpleTVCamera_typeinfo_bases[] = {       /* 0x00422480 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleTVCamera_typeinfo[2] = { "SimpleTVCamera", SimpleTVCamera_typeinfo_bases };      /* 0x00422490 */
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void *SimpleTVCamera_vtable[] = {             /* 0x00454430 */
    (void *)SimpleTVCamera_typeinfo, 0, (void *)SimpleTVCamera_Enter, (void *)CameraBehavior_Leave,
    (void *)CameraBehavior_Update, (void *)SimpleTVCamera_GetView, (void *)SimpleTVCamera_GetLookAt,
    (void *)SimpleTVCamera_GetPosition, (void *)SimpleTVCamera_GetFov, (void *)SimpleTVCamera_ChooseSpot,
};
