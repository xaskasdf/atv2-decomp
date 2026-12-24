/* QuadzillaCameraWreck.cpp - curated reconstruction of TU
 * "QuadzillaCameraWreck.cpp" (0x31c590-0x31f19f, asserts at 0x4450d0):
 * QuadzillaCameraWreck (vtable 0x460010 : CameraBehavior; see
 * curated/quadzilla_camera.h), the camera on a wreck: it frames the
 * bodies it tracks (the quad's and the rider's) - their center, the
 * farther ones less, their mean velocity - from its framing's angles
 * eased in, zooming to fit them, eased, kept above the ground and water
 * and out of the static objects. QuadzillaCameraTV.cpp ends before it;
 * QuadzillaCameraFirstPerson.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/fog.h"                /* Vec4_RotateAbout */
#include "curated/psx_render.h"         /* Mem_*, memset, memcpy */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern float PolyTan(float x);                                                  /* 0x001ab2a0 */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "QuadzillaCameraWreck.cpp";

#define WRECK_VTABLE            (QuadzillaWreckCamera_vtable)
#define WCALL(c, slot, T)       VIRTUAL_CALL((c), base.vptr, (slot), T)
#define FLT_BIG                 3.4028235e38f
#define PI                      3.1415927f
#define TWO_PI                  6.2831855f
#define DEG_TO_RAD              0.01745329f
#define MIN(a, b)               FMIN(a, b)                          /* min.s */
#define MAX(a, b)               FMAX(a, b)                          /* max.s */

/* the vector header (static initializer 0x00450af0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7f80 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7f90 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7fa0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7fb0 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = RSQRTF(1.0f, v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* the angle within -pi .. pi, once (inlined) */
static inline float Angle_Fold(float a)
{
    if (!(a <= PI))
        return a - TWO_PI;
    if (a < -PI)
        return TWO_PI + a;
    return a;
}

/* a filter at value, eased over time (its ctor, inlined) */
static inline CamFilter *CamFilter_New(float value, float time, int line)
{
    CamFilter *f = (CamFilter *)Mem_New(0x14, kFile, line);

    if (f != NULL) {
        f->value = value;
        f->time = time;
        f->max = FLT_BIG;
        f->min = -FLT_BIG;
        f->k = 1.0f;
    }
    return f;
}

/* f eased towards target for dt (inlined) */
static inline float CamFilter_Step(CamFilter *f, float target, float dt)
{
    float t = MIN(dt, f->time);

    f->k = t / f->time;
    f->value = f->value + f->k * (target - f->value);
    return f->value;
}

/* f's value and time from component i of values and times when given
   (FLT_MAX: kept) (inlined) */
static inline void CamFilter_Set(CamFilter *f, const float *values, const float *times, s32 i)
{
    float t, v;

    if (f != NULL) {
        t = (times != NULL) ? times[i] : FLT_BIG;
        v = (values != NULL) ? values[i] : FLT_BIG;
        if (v != FLT_BIG)
            f->value = v;
        if (t != FLT_BIG) {
            f->time = t;
            f->k = 1.0f;
        }
    }
}

/* f's value set to v unless FLT_MAX (inlined) */
#define CamFilter_Take(f, v) \
    do { \
    if ((f) != NULL && (v) != FLT_BIG) \
        (f)->value = (v); \
    } while (0)

/* f's value set to v unless FLT_MAX, f known (inlined) */
static inline void CamFilter_Put(CamFilter *f, float v)
{
    if (v != FLT_BIG)
        f->value = v;
}

/* f's value from *src when both are there and it is set (inlined) */
#define CamFilter_TakeFrom(f, src) \
    do { \
    if ((f) != NULL && (src) != NULL && *(src) != FLT_BIG) \
        (f)->value = *(src); \
    } while (0)

/* 0x0031c590 (276 B) */
QuadzillaCameraWreck *QuadzillaCameraWreck_ctor(QuadzillaCameraWreck *self)
{
    s32 i;

    CameraBehavior_ctor(&self->base);
    self->base.vptr = WRECK_VTABLE;
    Vec4_Default(&self->lastLook);
    VU0_SET_DEFAULT_ARRAY(&self->positions[0], &self->positions[WRECK_MAX_TRACKED]);
    Vec4_Default(&self->dir);
    Vec4_Default(&self->lastVel);
    self->fov = 80.0f;
    self->fovOffset = 0.0f;
    self->bodies = NULL;
    self->nodes = NULL;
    self->prevPos = NULL;
    self->lookF[0] = NULL;
    self->lookF[1] = NULL;
    self->lookF[2] = NULL;
    self->posF[0] = NULL;
    self->posF[1] = NULL;
    self->posF[2] = NULL;
    self->fovFilter = NULL;
    self->dist = 0.0f;
    self->distOffset = 0.0f;
    self->angleY = 0.0f;
    self->angleX = 0.0f;
    self->zoomTime = 0.0f;
    self->count = 0;
    self->active = 0;
    self->snap = 0;
    self->useBodies = 1;
    self->zooming = 1;
    self->alone = 0;
    for (i = 0; i < WRECK_MAX_TRACKED; i++)
        self->ignored[i] = 0;
    self->terrain = NULL;
    self->water = NULL;
    self->maxHeight = FLT_BIG;
    self->ray = NULL;
    self->blocked = 0;
    return self;
}

/* 0x0031c6b0 (452 B) the filters, the lists, the ray (released; dropped
   when that was the last reference) */
QuadzillaCameraWreck *QuadzillaCameraWreck_dtor(QuadzillaCameraWreck *self, short flag)
{
    CollisionObject *ray;
    s32 i;

    if (self != NULL) {
        self->base.vptr = WRECK_VTABLE;
        if (self->lookF[0] != NULL)
            Mem_Delete(self->lookF[0]);
        if (self->lookF[1] != NULL)
            Mem_Delete(self->lookF[1]);
        if (self->lookF[2] != NULL)
            Mem_Delete(self->lookF[2]);
        if (self->posF[0] != NULL)
            Mem_Delete(self->posF[0]);
        if (self->posF[1] != NULL)
            Mem_Delete(self->posF[1]);
        if (self->posF[2] != NULL)
            Mem_Delete(self->posF[2]);
        if (self->fovFilter != NULL)
            Mem_Delete(self->fovFilter);
        if (self->nodes != NULL)
            Mem_Free(self->nodes, kFile, 78);
        if (self->bodies != NULL)
            Mem_Free(self->bodies, kFile, 79);
        if (self->prevPos != NULL) {
            for (i = 0; i < self->count; i++) {
                if (self->prevPos[i] != NULL)
                    Mem_Delete(self->prevPos[i]);
            }
        }
        if (self->prevPos != NULL)
            Mem_Free(self->prevPos, kFile, 86);
        ray = self->ray;
        if (ray != NULL && ray != NULL &&
            VIRTUAL_CALL(&(ray)->node, vptr, 0x10, s32 (*)(GameObject *))(&ray->node) == 0) /* Release */
            self->ray = NULL;
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0031c880 (780 B) the filters (the field of view's from fov, the
   look-at's and position's over their times), the heights, the spread,
   the framing; the ray when wanted. 1 */
int QuadzillaCameraWreck_Init(QuadzillaCameraWreck *self, const WreckParams *params, s32 ray,
                              float fovTime, float maxHeight, float lookTime, float posTime,
                              float minHeight, float spread)
{
    WreckParams p = *params;
    CollisionObject *c;

    self->minHeight = minHeight;
    self->maxHeight = maxHeight;
    self->spread = spread;
    {
        CamFilter *f = (CamFilter *)Mem_New(0x14, kFile, 113);

        if (f != NULL) {
            f->value = self->fov;
            f->time = fovTime;
            f->max = FLT_BIG;
            f->min = -FLT_BIG;
            f->k = 1.0f;
        }
        self->fovFilter = f;
    }
    self->lookF[0] = CamFilter_New(0.0f, lookTime, 114);
    self->lookF[1] = CamFilter_New(0.0f, lookTime, 115);
    self->lookF[2] = CamFilter_New(0.0f, lookTime, 116);
    self->posF[0] = CamFilter_New(0.0f, posTime, 117);
    self->posF[1] = CamFilter_New(0.0f, posTime, 118);
    self->posF[2] = CamFilter_New(0.0f, posTime, 119);
    memcpy(&self->params, &p, 0x20);
    self->ray = NULL;
    if (ray) {
        c = (CollisionObject *)Mem_New(0x120, kFile, 129);
        if (c != NULL)
            c = DynamicRayCollisionObject_ctor(c, 1);
        self->ray = c;
        DynamicRayCollisionObject_SetFlags(self->ray, COLLF_ACTIVE);
        self->ray->owner = self;
        BIT_OF(self->ray->collFlags, 0, 0) = 1;
        DynamicRayCollisionObject_SetRays(self->ray, 1, NULL, NULL);
    }
    return 1;
}

/* 0x0031cb90 (148 B) another body tracked (none while nodes are) */
void QuadzillaCameraWreck_AddBody(QuadzillaCameraWreck *self, PhysicsRigidBody *body)
{
    if (!(self->useBodies == 0 && self->count > 0)) {
        self->bodies = (PhysicsRigidBody **)Mem_Realloc(self->bodies, (self->count + 1) * 4, kFile,
                                                        147);
        self->bodies[self->count] = body;
        self->count++;
        self->active = self->count;
        self->useBodies = 1;
    }
}

/* 0x0031cc30 (88 B) no bodies; 0 when nodes are tracked */
int QuadzillaCameraWreck_ClearBodies(QuadzillaCameraWreck *self)
{
    if (self->useBodies != 0) {
        if (self->bodies != NULL)
            Mem_Free(self->bodies, kFile, 299);
        self->bodies = NULL;
        self->count = 0;
        self->active = self->count;
        return 1;
    }
    return 0;
}

/* the look-at point and the camera position, as temporaries */
struct WreckLookAt : Vec4 {
    WreckLookAt(QuadzillaCameraWreck *self, const Vec4 *center, const Vec4 *vel, s32 moving, float ratio)
    {
        QuadzillaCameraWreck_GetLookAt(this, self, center, vel, moving, ratio);
    }
};
struct WreckPosition : Vec4 {
    WreckPosition(QuadzillaCameraWreck *self, const Vec4 *offset, const Vec4 *center, const Vec4 *vel,
                  const Vec4 *look)
    {
        QuadzillaCameraWreck_GetPosition(this, self, offset, center, vel, look);
    }
};

/* v at length 1 (the origin for a zero v), in place (inlined) */
static inline void Wreck_Normalize(V4 &v)
{
    float d = v.x * v.x + v.y * v.y + v.z * v.z;

    if (0.0f == d) {
        *(Vec4 *)&v = s_origin;
    } else {
        float k = RSQRTF(1.0f, d);

        v.x = v.x * k;
        v.y = v.y * k;
        v.z = v.z * k;
    }
}

/* 0x0031cc90 (1280 B) vtable slot 3: the zoom; the center and velocity of
   the framed (the last moving velocity while one stops, dir at first);
   the angles eased; the camera's direction (the level velocity turned up
   by angleX, around by angleY) eased; the look-at, the position and the
   field of view eased; the position kept when the line to it from the
   old one hits something */
void QuadzillaCameraWreck_GetView(QuadzillaCameraWreck *self, s32 *lookSet, float dt, Vec4 *pos,
                                  Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    V4 camPos, look, offset;
    V4 vel(0.0f, 0.0f, 0.0f, 1.0f);
    V4 center(0.0f, 0.0f, 0.0f, 1.0f);
    float fovOut, fovRatio;
    s32 moving;

    (void)lookSet;
    (void)up;
    (void)roll;
    if (self->zooming && !(self->zoomTime <= 0.0f))
        self->zoomTime = self->zoomTime - dt;
    QuadzillaCameraWreck_UpdateZoom(self);
    fovOut = QuadzillaCameraWreck_GetFov(self);
    QuadzillaCameraWreck_Track(self, dt, &center, &vel);
    if (0.0f != vel.x && 0.0f != vel.y && 0.0f != vel.z) {
        moving = 1;
        *(V4 *)&self->lastVel = vel;
    } else {
        bool none = Vec4_Equal3(&self->lastVel, &s_origin);

        if (none)
            self->lastVel = *dir;
        *(Vec4 *)&vel = self->lastVel;
        moving = 0;
    }
    fovRatio = fovOut / self->params.maxFov;
    QuadzillaCameraWreck_UpdateAngles(self);
    V4 h = vel;

    h.y = 0.0f;
    Wreck_Normalize(h);
    V4M side;

    Cross3(&side, &h, &s_axisY);
    Vec4_RotateAbout(&side, &h, &camPos, Angle_Fold(self->angleX));
    Vec4_RotateAbout(&s_axisY, &camPos, &offset, Angle_Fold(self->angleY));
    V4 d = offset - *(V4 *)&self->dir;

    d.x *= 0.1f;
    d.y *= 0.1f;
    d.z *= 0.1f;
    offset.x = offset.x + d.x;
    offset.y = offset.y + d.y;
    offset.z = offset.z + d.z;
    *(V4 *)&self->dir = offset;
    *(Vec4 *)&look = WreckLookAt(self, &center, &vel, moving, fovRatio);
    *(Vec4 *)&camPos = WreckPosition(self, &offset, &center, &vel, &look);
    QuadzillaCameraWreck_Filter(self, &camPos, &look, &fovOut, dt);
    if (pos != NULL) {
        if (self->blocked == 0)
            QuadzillaCameraWreck_CheckLine(self, pos, &camPos, 10.0f);
        if (self->blocked == 0)
            *pos = camPos;
    }
    if (lookAt != NULL)
        *lookAt = look;
    if (fov != NULL)
        *fov = fovOut;
}

/* 0x0031d190 (348 B) blocked when the ray from from length towards to hits
   something */
void QuadzillaCameraWreck_CheckLine(QuadzillaCameraWreck *self, const Vec4 *from, const Vec4 *to,
                                    float length)
{
    V4 f(V4_UNSET), t(V4_UNSET);

    VEC4_COPY_CTOR2(&f, from, &t, to);
    if (self->ray == NULL)
        return;
    V4 d = t - f;
    d.SetNormalized(d);
    V4 ends[2];
    ends[0] = f;
    ends[1] = f + d * length;
    DynamicRayCollisionObject_SetPath(self->ray, ends, NULL);
    CollisionObject_Collide(self->ray, 0);
    if (BIT_OF(self->ray->collFlags, 0, 5))
        self->blocked = 1;
}

/* 0x0031d2f0 (268 B) vtable slot 0: the field of view taken over and the
   zoom run when arg (else the narrowest), the angles taken over (around
   on the framing's side), the filters from the state (else they jump),
   the start */
void QuadzillaCameraWreck_Enter(QuadzillaCameraWreck *self, const CameraState *from, s32 arg)
{
    float s, t;

    if (arg) {
        self->fov = from->fov;
        self->zoomTime = 2.0f;
    } else {
        self->fov = self->params.minFov;
    }
    self->angleX = from->angleX;
    self->angleY = from->angleY;
    s = (self->params.angleY < 0.0f) ? -1.0f : 1.0f;
    t = (self->angleY < 0.0f) ? -1.0f : 1.0f;
    if (!(t == s))
        self->angleY = -self->angleY;
    self->zooming = arg;
    if (arg == 0 || !QuadzillaCameraWreck_TakeState(self, from))
        self->snap = 1;
    self->blocked = 0;
    WCALL(self, WRECK_SLOT_START, void (*)(QuadzillaCameraWreck *, const CameraState *))(self, from);
}

/* 0x0031d400 (144 B) vtable slot 1: the angles and the eased look-at for
   the next camera; none ignored */
void QuadzillaCameraWreck_Leave(QuadzillaCameraWreck *self, CameraState *state)
{
    s32 i;

    memset(state, 0, 0x60);
    state->angleX = self->angleX;
    state->angleY = self->angleY;
    state->lookX = (float *)self->lookF[0];
    state->lookY = (float *)self->lookF[1];
    state->lookZ = (float *)self->lookF[2];
    for (i = 0; i < self->count; i++)
        self->ignored[i] = 0;
    self->active = self->count;
}

/* 0x0031d490 (432 B) the position's filters from the camera left; its
   eased look-at (0 without one) and field of view */
int QuadzillaCameraWreck_TakeState(QuadzillaCameraWreck *self, const CameraState *from)
{
    int r = 1;

    CamFilter_Take(self->posF[0], from->pos.x);
    CamFilter_Take(self->posF[1], from->pos.y);
    CamFilter_Take(self->posF[2], from->pos.z);
    if (self->lookF[0] != NULL && from->lookX != NULL) {
        CamFilter_TakeFrom(self->lookF[0], from->lookX);
        CamFilter_TakeFrom(self->lookF[1], from->lookY);
        CamFilter_TakeFrom(self->lookF[2], from->lookZ);
    } else {
        r = 0;
    }
    CamFilter_Take(self->fovFilter, from->fov);
    return r;
}

/* 0x0031d640 (420 B) vtable slot 4: the distances; the distance and
   direction from the center of the tracked to the camera left; the last
   look-at its eased one; no zoom */
void QuadzillaCameraWreck_Start(QuadzillaCameraWreck *self, const CameraState *from)
{
    Vec4 c;
    float k, dx, dy, dz;
    s32 i;

    VEC4_SET(&c, 0.0f, 0.0f, 0.0f, 1.0f);
    QuadzillaCameraWreck_UpdateDistances(self);
    for (i = 0; i < self->count; i++) {
        c.x = c.x + self->positions[i].x;
        c.y = c.y + self->positions[i].y;
        c.z = c.z + self->positions[i].z;
    }
    k = 1.0f / (float)self->count;
    c.x = c.x * k;
    c.y = c.y * k;
    c.z = c.z * k;
    dx = c.x - from->pos.x;
    dy = c.y - from->pos.y;
    dz = c.z - from->pos.z;
    self->dist = SQRTF((dx * dx + dy * dy) + dz * dz);
    {
        Vec4 t;

        VEC4_SET(&t, from->pos.x - c.x, from->pos.y - c.y, from->pos.z - c.z, 1.0f);
        self->dir = t;
    }
    Normalized(&self->dir, &self->dir);
    self->lastLook.x = self->lookF[0]->value;
    self->lastLook.y = self->lookF[1]->value;
    self->lastLook.z = self->lookF[2]->value;
    self->distOffset = 0.0f;
    self->fovOffset = 0.0f;
}

/* a's x, y and z plus d's (taken by value), member by member (inlined) */
static inline void Track_AddTo(Vec4 *a, V4 d)
{
    a->x = a->x + d.x;
    a->y = a->y + d.y;
    a->z = a->z + d.z;
}

/* 0x0031d7f0 (1220 B) the framed: the first, and each other one not
   ignored nor past spread drawn towards it by how near it is and how
   late in the list; their center and mean velocity (level below 20
   ft/s) into center and vel; a node's velocity from its move. alone set
   when none past the first is framed */
void QuadzillaCameraWreck_Track(QuadzillaCameraWreck *self, float dt, Vec4 *center, Vec4 *vel)
{
    s32 skip[WRECK_MAX_TRACKED];
    Vec4 *prev;
    float speed;
    s32 i;
    V4 v;

    self->active = 0;
    for (i = 0; i < self->count; i++) {
        if (self->ignored[i] != 0) {
            skip[i] = 1;
        } else if (i != 0) {
            float f = 1.0f - (float)i / (float)(self->count + 1);
            float k = 1.0f - self->dists[0][i] / self->spread;

            k = FMAX(k, 0.0f);
            if (k <= 0.0f) {
                skip[i] = 1;
            } else {
                skip[i] = 0;
                self->active++;
                V4 d = ((V4 *)self->positions)[i] - *(V4 *)&self->positions[0];

                Track_AddTo(center, *(V4 *)&self->positions[0] + d * (f * k));
            }
        } else {
            center->x = center->x + self->positions[i].x;
            center->y = center->y + self->positions[i].y;
            center->z = center->z + self->positions[i].z;
            skip[i] = 0;
            self->active++;
        }
        if (self->useBodies != 0) {
            v = *(V4 *)&self->bodies[i]->velocity;
            speed = self->bodies[i]->speed;
        } else {
            if (self->prevPos[i] == NULL) {
                prev = (Vec4 *)Mem_New(0x10, kFile, 641);
                if (prev != NULL)
                    Vec4_Default(prev);
                self->prevPos[i] = prev;
                *self->prevPos[i] = ((__typeof__(self->positions[0]) *)self->positions)[i];
            }
            v = (((V4 *)self->positions)[i] - *(V4 *)self->prevPos[i]) / dt;
            speed = SQRTF((v.x * v.x + v.y * v.y) + v.z * v.z);
            *self->prevPos[i] = self->positions[i];
        }
        if (skip[i] == 0) {
            if (speed < 20.0f)
                v.y = 0.0f;
            vel->x = vel->x + v.x;
            vel->y = vel->y + v.y;
            vel->z = vel->z + v.z;
        }
    }
    {
        float inv = 1.0f / (float)self->active;

        center->x = center->x * inv;
        center->y = center->y * inv;
        center->z = center->z * inv;
    }
    {
        float inv = 1.0f / (float)self->active;

        vel->x = vel->x * inv;
        vel->y = vel->y * inv;
        vel->z = vel->z * inv;
    }
    self->alone = 1;
    for (i = 1; i < self->count; i++) {
        if (skip[i] == 0) {
            self->alone = 0;
            break;
        }
    }
}

/* 0x0031dcc0 (492 B) the tracked's positions (the bodies' models' or the
   nodes'); the distances between those not ignored */
void QuadzillaCameraWreck_UpdateDistances(QuadzillaCameraWreck *self)
{
    float dx, dy, dz, d;
    s32 i, j;

    for (i = 0; i < self->count; i++) {
        if (self->useBodies != 0) {
            SoultreeObject_GetPositionIn(self->bodies[i]->model, NULL, &self->positions[i]);
        } else {
            SoultreeObject_GetPositionIn(self->nodes[i], NULL, &self->positions[i]);
        }
        for (j = 0; j < self->count; j++)
            self->dists[i][j] = 0.0f;
    }
    for (i = 0; i < self->count; i++) {
        for (j = 1; j < self->count; j++) {
            if (self->ignored[i] != 0 || self->ignored[j] != 0)
                continue;
            if (!(0.0f == self->dists[j][i])) {
                self->dists[i][j] = self->dists[j][i];
            } else if (i != j) {
                dx = self->positions[j].x - self->positions[i].x;
                dy = self->positions[j].y - self->positions[i].y;
                dz = self->positions[j].z - self->positions[i].z;
                d = SQRTF((dx * dx + dy * dy) + dz * dz);
                self->dists[i][j] = d;
                self->dists[j][i] = d;
            }
        }
    }
}

/* 0x0031deb0 (996 B) the zoom: while zooming (the first two seconds) the
   field of view and distance move to the framing's, then they follow
   how the framed spread apart; the field of view, when it settles, the
   framing's for the distance; the distance pulled in so the framed fit */
void QuadzillaCameraWreck_UpdateZoom(QuadzillaCameraWreck *self)
{
    float fovStep = 0.0f, distStep = 0.0f, w = 0.0f;
    float change, s, d, a, t, need, e;
    float half;
    s32 i, j;

    if (self->zooming) {
        fovStep = 0.2f * (self->params.fov - (self->fov + self->fovOffset));
        distStep = 0.03f * (self->params.dist - self->dist);
        w = self->zoomTime / 2.0f;
        if (w < 0.0f) {
            self->zoomTime = 0.0f;
            w = 0.0f;
        }
    }
    float before = 0.0f, after = 0.0f;

    if (!(self->active <= 1)) {
            for (i = 0; i < self->count; i++) {
                for (j = 1; j < self->count; j++) {
                    if (self->ignored[i] == 0 && self->ignored[j] == 0 &&
                        !(self->dists[i][j] <= before))
                        before = self->dists[i][j];
                }
            }
    }
    QuadzillaCameraWreck_UpdateDistances(self);
    if (!(self->active <= 1)) {
        for (i = 0; i < self->count; i++) {
            for (j = 1; j < self->count; j++) {
                if (self->ignored[i] == 0 && self->ignored[j] == 0 &&
                    !(self->dists[i][j] <= after))
                    after = self->dists[i][j];
            }
        }
        change = after - before;
    } else {
        after = 1.5f * self->params.minDist;
        change = 0.0f;
    }
    s = (1.0f - w) * (change / 10.0f) + w * fovStep;
    if (FABSF(s) < 0.1f && !(self->fovOffset <= 0.0f)) {
        float dist = self->params.minDist + self->distOffset;
        float distRange = self->params.maxDist - self->params.minDist;
        float fovRange = self->params.maxFov - self->params.minFov;

        self->fovOffset = (self->params.minFov + fovRange * ((self->params.maxDist - dist) / distRange)) - self->fov;
    } else
        self->fovOffset = self->fovOffset + s;
    d = (1.0f - w) * (change / 10.0f) + w * distStep;
    if (!(change <= 1.0f)) {
        e = d;
    } else {
        a = FMAX((self->fov + self->fovOffset) - 20.0f, self->params.minFov);
        need = after / (2.0f * (PolyTan(DEG_TO_RAD * (half = (0.5f * a))))) - (self->params.minDist + self->distOffset);
        if (!(need <= 0.0f) || -need < self->distOffset)
            e = d + 0.05f * need;
        else
            e = d;
    }
    self->distOffset = self->distOffset + e;
}

/* 0x0031e2a0 (412 B) the look-at's filters: values and times (x, y, z)
   when given */
void QuadzillaCameraWreck_SetLookFilters(QuadzillaCameraWreck *self, const float *values,
                                         const float *times)
{
    CamFilter_Set(self->lookF[0], values, times, 0);
    CamFilter_Set(self->lookF[1], values, times, 1);
    CamFilter_Set(self->lookF[2], values, times, 2);
}

/* 0x0031e440 (412 B) the position's */
void QuadzillaCameraWreck_SetPosFilters(QuadzillaCameraWreck *self, const float *values,
                                        const float *times)
{
    CamFilter_Set(self->posF[0], values, times, 0);
    CamFilter_Set(self->posF[1], values, times, 1);
    CamFilter_Set(self->posF[2], values, times, 2);
}

/* 0x0031e5e0 (280 B) vtable slot 5: pos no higher than maxHeight, at least
   minHeight above the ground and water (1 with neither) - raised when
   adjust, else 0 */
int QuadzillaCameraWreck_CheckPos(QuadzillaCameraWreck *self, Vec4 *pos, s32 adjust)
{
    Vec4 ground, water;
    float above;

    ground = *pos;
    water = ground;

    if (self->terrain != NULL) {
        Terrain_GetGround(self->terrain, &ground, NULL, 0, NULL);
        if (self->water != NULL) {
            Water_GetHeight(self->water, &water, NULL, 0);
            if (ground.y < water.y)
                ground.y = water.y;
        }
    } else {
        if (self->water != NULL)
            Water_GetHeight(self->water, &ground, NULL, 0);
        else
            return 1;
    }
    pos->y = FMIN(pos->y, self->maxHeight);
    above = pos->y - ground.y;
    if (above < self->minHeight) {
        if (adjust) {
            pos->y = ground.y + self->minHeight;
            return 1;
        }
        return 0;
    }
    return 1;
}

/* 0x0031e700 (88 B) the field of view with the zoom's, within the
   framing's (the zoom's brought back: to the whole range at the top, as
   the original) */
float QuadzillaCameraWreck_GetFov(QuadzillaCameraWreck *self)
{
    float fov = self->fov + self->fovOffset;

    if (fov > self->params.maxFov) {
        fov = self->params.maxFov;
        self->fovOffset = self->params.maxFov - self->params.minFov;
    } else if (fov < self->params.minFov) {
        fov = self->params.minFov;
        self->fovOffset = 0.0f;
    }
    return fov;
}

/* 0x0031e760 (60 B) the angles eased to the framing's */
void QuadzillaCameraWreck_UpdateAngles(QuadzillaCameraWreck *self)
{
    self->angleX += (self->params.angleX - self->angleX) * 0.05f;
    self->angleY += (self->params.angleY - self->angleY) * 0.05f;
}

/* 0x0031e7a0 (1264 B) the look-at: the center (moving: led by 0.2 of the
   velocity, all of it while zooming, 0.76 framing one), drawn back
   towards the last look-at at the zoom's start (and to the second framed
   when alone, which cannot then happen) */
void QuadzillaCameraWreck_GetLookAt(Vec4 *ret, QuadzillaCameraWreck *self, const Vec4 *center,
                                    const Vec4 *vel, s32 moving, float fovRatio)
{
    Vec4 c_, v_;
    VEC4_COPY_CTOR2(&c_, center, &v_, vel);
#define c (*(V4 *)&c_)
#define v (*(V4 *)&v_)
    V4 look;
    V4 s(0.0f, 0.0f, 0.0f, 1.0f);

    (void)fovRatio;
    if (self->alone != 0 && self->active > 1) {
        V4 delta = *(V4 *)&self->positions[1] - *(V4 *)&self->positions[0];

        s = delta * (1.0f - self->spread / self->dists[0][1]);
    }
    if (self->zooming != 0) {
        float w = self->zoomTime / 2.0f;
        w = FMAX(0.0f, w);
        V4 t = (*(V4 *)&self->lastLook - c) * 0.2f;

        if (moving) {
            if (self->active > 1)
                look = ((c + v) + t * w) + s;
            else
                look = ((c + v * 0.76f) + t * w) + s;
        } else {
            look = (c + t * w) + s;
        }
    } else if (moving) {
        look = (c + v * 0.2f) + s;
    } else {
        look = c + s;
    }
    *(V4 *)&self->lastLook = look;
    *(V4 *)ret = look;
}
#undef c
#undef v

/* a's x, y and z plus b's (inlined) */
static inline void V4_Add3(V4 &a, const V4 &b)
{
    float x = a.x + b.x;
    float y = a.y + b.y;
    float z = a.z + b.z;

    a.x = x;
    a.y = y;
    a.z = z;
}

/* 0x0031ec90 (540 B) the position: the distance (the framing's least
   with the zoom's, within its range) from the center along offset (bent
   from the second framed when alone) */
void QuadzillaCameraWreck_GetPosition(Vec4 *ret, QuadzillaCameraWreck *self, const Vec4 *offset,
                                      const Vec4 *center, const Vec4 *vel, const Vec4 *look)
{
    Vec4 o_, c_, v_, l_;
    VEC4_COPY_CTOR4(&o_, offset, &c_, center, &v_, vel, &l_, look);
#define o (*(V4 *)&o_)
#define c (*(V4 *)&c_)
    V4 pos;
    V4 s(0.0f, 0.0f, 0.0f, 1.0f);
    float dist;

    if (self->alone != 0 && self->active > 1) {
        V4 delta = *(V4 *)&self->positions[0] - *(V4 *)&self->positions[1];

        s = delta * (1.0f - self->spread / self->dists[0][1]);
    }
    dist = self->params.minDist + self->distOffset;
    self->dist = dist;
    if (dist < self->params.minDist) {
        self->dist = self->params.minDist;
        self->distOffset = 0.0f;
    } else if (dist > self->params.maxDist) {
        self->dist = self->params.maxDist;
        self->distOffset = self->params.maxDist - self->params.minDist;
    }
    V4_Add3(o, s);
    o.SetNormalized(o);
    pos = c + o * self->dist;
    *(V4 *)ret = pos;
}
#undef o
#undef c

/* 0x0031eeb0 (740 B) pos, look and fov eased (the filters jumping to them
   after a snap); the position checked against the ground */
void QuadzillaCameraWreck_Filter(QuadzillaCameraWreck *self, Vec4 *pos, Vec4 *look, float *fov,
                                 float dt)
{
    Vec4 l, q;
    float f;

    Vec4_Default(&l);
    Vec4_Default(&q);
    if (self->snap == 0) {
        l.x = CamFilter_Step(self->lookF[0], look->x, dt);
        l.y = CamFilter_Step(self->lookF[1], look->y, dt);
        l.z = CamFilter_Step(self->lookF[2], look->z, dt);
        q.x = CamFilter_Step(self->posF[0], pos->x, dt);
        q.y = CamFilter_Step(self->posF[1], pos->y, dt);
        q.z = CamFilter_Step(self->posF[2], pos->z, dt);
        f = CamFilter_Step(self->fovFilter, *fov, dt);
        WCALL(self, WRECK_SLOT_CHECK_POS, int (*)(QuadzillaCameraWreck *, Vec4 *, s32))(self, &q, 1);
        *pos = q;
        *look = l;
        *fov = f;
        return;
    }
    WCALL(self, WRECK_SLOT_CHECK_POS, int (*)(QuadzillaCameraWreck *, Vec4 *, s32))(self, pos, 1);
    QuadzillaCameraWreck_SetLookFilters(self, &look->x, NULL);
    QuadzillaCameraWreck_SetPosFilters(self, &pos->x, NULL);
    CamFilter_Put(self->fovFilter, *fov);
    self->snap = 0;
    (void)s_axisX;
    (void)s_axisZ;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00445118 */
static const void *QuadzillaWreckCamera_typeinfo_bases[] = { /* 0x00445120 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *QuadzillaWreckCamera_typeinfo[2] = { "QuadzillaWreckCamera", QuadzillaWreckCamera_typeinfo_bases }; /* 0x00445130 */
void CameraBehavior_Update(struct CameraBehavior *);
void *QuadzillaWreckCamera_vtable[] = {       /* 0x00460010 */
    (void *)QuadzillaWreckCamera_typeinfo, 0, (void *)QuadzillaCameraWreck_Enter,
    (void *)QuadzillaCameraWreck_Leave, (void *)CameraBehavior_Update, (void *)QuadzillaCameraWreck_GetView,
    (void *)QuadzillaCameraWreck_Start, (void *)QuadzillaCameraWreck_CheckPos,
};
