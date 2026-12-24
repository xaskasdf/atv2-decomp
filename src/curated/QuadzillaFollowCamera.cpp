/* QuadzillaFollowCamera.cpp - curated reconstruction of the game's chase
 * camera's TU (0x319b10-0x31ac1f, no asserts; our name; the strings
 * "FollowCamPresets.pb", "CAMERA::CamData", "CAMERA::LookPt"):
 * QuadzillaFollowCamera (vtable 0x45ff70 : SimpleFollowCam; see
 * curated/quadzilla_camera.h) kept above the ground and the water, its
 * look-at raised over the rises ahead, its angle lowered at low speed.
 * QuadzillaUINetworkManager.cpp's code ends before it;
 * QuadzillaThrillCamera.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_game.h"     /* the event's screen layout */
#include "curated/fog.h"                /* Vec4_RotateAbout */
#include "curated/hires_meter.h"        /* Profiler_Section */
#include "curated/psx_render.h"         /* g_gameConfig, Mem_* */
#include "curated/v4.h"

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern void  Angle_Wrap(float *angle);                                          /* 0x001aba30 */
extern float sqrtf(float x);                                                    /* rsqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

#define QFC_VTABLE              (QuadzillaFollowCamera_vtable)
#define CALL(c, slot, T)        VIRTUAL_CALL((c), base.base.vptr, (slot), T)
#define FLT_BIG                 3.4028235e38f
#define PI                      3.1415927f
#define TWO_PI                  6.2831855f
#define HALF_PI                 1.5707964f
#define MAX_PITCH               1.4835324f      /* 85 degrees */
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */
#define EVENT_LAYOUT()          (*(s32 *)((u8 *)((QuadzillaGame *)g_gameConfig)->event + 0x88))
#define PRESET(c)               (&(c)->base.presets[(c)->base.preset])

/* the vector header (static initializer 0x00450970) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7e80 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7e90 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7ea0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7eb0 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = RSQRTF(1.0f, v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = k * v->x;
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

/* 0x00319b10 (88 B) */
QuadzillaFollowCamera *QuadzillaFollowCamera_ctor(QuadzillaFollowCamera *self)
{
    SimpleFollowCam_ctor(&self->base);
    self->base.base.vptr = QFC_VTABLE;
    self->vehicle = NULL;
    self->terrain = NULL;
    self->water = NULL;
    self->groundOffset = 0.0f;
    self->minHeight = 3.0f;
    self->maxHeight = FLT_BIG;
    return self;
}

/* 0x00319b70 (160 B) the ground and water, the presets ("FollowCamPresets.pb"
   for the event's screen layout, else count of them or copyFrom's; a
   reverse speed of 5); the heights. 0 when the presets cannot be had */
int QuadzillaFollowCamera_Init(QuadzillaFollowCamera *self, const Vec4 *pos, void *space,
                               s32 count, const FollowPreset *presets, struct Terrain *terrain,
                               struct Water *water, SimpleFollowCam *copyFrom, float fovTime,
                               float maxHeight, float rollTime, float minHeight)
{
    Vec4 p;
    Vec4 *pp = &p;                          /* the copy's `this`, passed on */

    VEC4_COPY_SQD(pp, pos);

    self->terrain = terrain;
    self->water = water;
    if (!SimpleFollowCam_Init(&self->base, pp, space, count, presets, "FollowCamPresets.pb", 0,
                              EVENT_LAYOUT(), copyFrom, fovTime, rollTime, 5.0f))
        return 0;
    self->minHeight = minHeight;
    self->maxHeight = maxHeight;
    return 1;
}

/* 0x00319c10 (32 B) the quad followed: its body, the look-at 3 above it,
   its full speed 70 mph */
void QuadzillaFollowCamera_SetVehicle(QuadzillaFollowCamera *self,
                                      struct QuadzillaVehicle *vehicle)
{
    self->vehicle = vehicle;
    SimpleFollowCam_Set(&self->base, vehicle->base.base.body, 3.0f, 70.0f);
}

/* 0x00319c30 (284 B) vtable slot 8: pos no higher than maxHeight, at least
   minHeight above the ground and water - raised when adjust, else 0;
   noPitchDown kept as whether it was too low when track */
int QuadzillaFollowCamera_CheckPos(QuadzillaFollowCamera *self, Vec4 *pos, s32 adjust, s32 track)
{
    Vec4 ground, water;

    ground = *pos;
    water = ground;

    Terrain_GetGround(self->terrain, &ground, NULL, 0, NULL);
    if (self->water != NULL) {
        Water_GetHeight(self->water, &water, NULL, 0);
        ground.y = FMAX(ground.y, water.y);
    }
    pos->y = FMIN(pos->y, self->maxHeight);
    if (pos->y - ground.y < self->minHeight) {
        if (track)
            self->base.noPitchDown = 1;
        if (adjust) {
            pos->y = ground.y + self->minHeight;
            return 1;
        }
        return 0;
    }
    if (track)
        self->base.noPitchDown = 0;
    return 1;
}

/* 0x00319d50 (180 B) vtable slot 9: 0.6 of how far the ground is above p,
   else the last offset decaying */
float QuadzillaFollowCamera_GroundOffset(QuadzillaFollowCamera *self, const Vec4 *p)
{
    Vec4 q;

    VEC4_COPY_SQ(&q, p);
    Vec4 ground;
    static float s_decay = 0.02f;    /* 0x004b7ec0, guarded (gp-0x7958) */

    ground = q;
    Terrain_GetGround(self->terrain, &ground, NULL, 0, NULL);
    if (!(ground.y <= q.y))
        self->groundOffset = 0.6f * (ground.y - q.y);
    else
        self->groundOffset = self->groundOffset * s_decay;
    return self->groundOffset;
}

/* a vector turned into the model's frame, as a temporary built in place */
struct Vec4ToLocal : Vec4 {
    Vec4ToLocal(SoultreeNode *m, const Vec4 *v) { SoultreeObject_DirToLocal(this, m, v); }
};

/* the camera's position, as a temporary built in place */
struct FollowPosition : V4 {
    FollowPosition(QuadzillaFollowCamera *c, const Vec4 *offset, const Vec4 *tpos, s32 reversing) : V4(V4_UNSET)
    {
        QuadzillaFollowCamera_GetPosition(this, c, offset, tpos, reversing);
    }
};

/* 0x00319e10 (1568 B) vtable slot 3: SimpleFollowCam's for the quad -
   reversing while it moves backwards (on the ground, or within 2 of it);
   the angles by QuadzillaFollowCamera_UpdateAngles; no reverse distance
   and no ray; the look-at's target ahead of the quad by its velocity over
   the frame (0.2 s at most) */
void QuadzillaFollowCamera_GetView(QuadzillaFollowCamera *self, s32 *lookSet, float dt, Vec4 *pos,
                                   Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    SimpleFollowCam *sfc = &self->base;
    PhysicsRigidBody *body;
    Vec4 camPos, look, tpos, tdir, unused, vel, tup, ground, side, offset, ahead, lv;
    float fovOut, rollOut, fovRatio, swing, speed, a, k;
    s32 reversing;

    Vec4_Default(&camPos);
    Vec4_Default(&look);
    Vec4_Default(&tpos);
    Vec4_Default(&tdir);
    Vec4_Default(&unused);
    Vec4_Default(&vel);
    Vec4_Default(&tup);
    reversing = 0;
    static s32 s_prof = Profiler_Section("CAMERA::CamData"); /* 0x004b7ec8, guarded */

    (void)s_prof;
    (void)lookSet;
    (void)dir;
    (void)up;
    (void)roll;
    (void)unused;
    fovOut = SimpleFollowCam_GetFov(sfc);
    fovRatio = fovOut / PRESET(self)->maxFov;
    SoultreeObject_GetPositionIn(sfc->target->model, NULL, &tpos);
    SoultreeObject_GetAxesIn(sfc->target->model, NULL, &tdir, &tup);
    tdir.y = 0.0f;
    Normalized(&tdir, &tdir);
    vel = sfc->target->velocity;
    body = sfc->target;
    speed = body->speed;
    SoultreeObject_DirToLocal(&lv, body->model, &body->velocity);
    if (lv.z < 0.0f) {
        if (self->vehicle->onGround != 0) {
            reversing = 1;
        } else {
            ground = tpos;
            Terrain_GetGround(self->terrain, &ground, NULL, 0, NULL);
            if (tpos.y < 2.0f + ground.y)
                reversing = 1;
        }
    }
    swing = (0.21f * -sfc->target->worldSpin.y) * fovRatio;
    QuadzillaFollowCamera_UpdateAngles(self, reversing, swing, speed);
    VU0_SET_DEFAULT(&side);
    Cross3(&side, &tdir, &s_axisY);
    VU0_SET_DEFAULT(&offset);
    a = Angle_Fold(sfc->angleX);
    Vec4_RotateAbout(&side, &tdir, &offset, a);
    a = Angle_Fold(sfc->angleY);
    Vec4_RotateAbout(&s_axisY, &offset, &offset, a);
    sfc->dist = sfc->distOffset + PRESET(self)->followDist;
    if (sfc->dist < PRESET(self)->minFollowDist) {
        sfc->dist = PRESET(self)->minFollowDist;
        sfc->distOffset = sfc->dist - PRESET(self)->followDist;
    } else if (!(sfc->dist <= PRESET(self)->maxFollowDist)) {
        sfc->dist = PRESET(self)->maxFollowDist;
        sfc->distOffset = sfc->dist - PRESET(self)->followDist;
    }
    k = FMIN(0.2f, dt);
    *(V4 *)&ahead = *(const V4 *)&tpos + *(const V4 *)&vel * k;
    *(V4 *)&look = CALL(self, SFC_SLOT_GET_LOOK_AT, V4 (*)(QuadzillaFollowCamera *, const Vec4 *, const Vec4 *, const Vec4 *, s32, float, float, float))(self, &ahead, &tdir, &vel, reversing, speed, fovRatio, swing);
    *(V4 *)&camPos = FollowPosition(self, &offset, &ahead, reversing);
    rollOut = 0.0f;
    SimpleFollowCam_Filter(sfc, &camPos, &look, &fovOut, &rollOut, dt);
    if (pos != NULL)
        *pos = camPos;
    if (lookAt != NULL)
        *lookAt = look;
    if (fov != NULL)
        *fov = fovOut;
}

/* 0x0031a440 (408 B) the angles as SimpleFollowCam's (no reverse offset),
   the angle above lowered below 30 ft/s (to 0.6 of it stopped or
   reversing) */
void QuadzillaFollowCamera_UpdateAngles(QuadzillaFollowCamera *self, s32 reversing, float swing,
                                        float speed)
{
    SimpleFollowCam *sfc = &self->base;

    sfc->angleY = PRESET(self)->angleY - sfc->yawOffset;
    sfc->angleY -= sfc->cameraSwing * swing;
    Angle_Wrap(&sfc->angleY);
    sfc->angleX = sfc->pitchOffset + PRESET(self)->angleX;
    if (sfc->angleX < -MAX_PITCH) {
        sfc->angleX = -MAX_PITCH;
        sfc->pitchOffset = sfc->angleX - PRESET(self)->angleX;
    } else if (!(sfc->angleX <= MAX_PITCH)) {
        sfc->angleX = MAX_PITCH;
        sfc->pitchOffset = sfc->angleX - PRESET(self)->angleX;
    }
    if (reversing)
        speed = 0.0f;
    if (speed < 30.0f)
        sfc->angleX = sfc->angleX * (0.6f + 0.39999998f * (speed / 30.0f));
}

/* 0x0031a5e0 (1160 B) vtable slot 11: SimpleFollowCam's look-at, the
   look-ahead by the share of the full speed (backwards while reversing,
   except with preset 3; less falling fast; none for a look-back preset),
   along the heading swung by the turning, raised by part of the climb,
   the ground's rise ahead and the height */
void QuadzillaFollowCamera_GetLookAt(Vec4 *ret, QuadzillaFollowCamera *self, const Vec4 *tpos,
                                      const Vec4 *tdir, const Vec4 *vel, s32 reversing,
                                      float speed, float fovRatio, float swing)
{
    SimpleFollowCam *sfc = &self->base;
    V4 p(V4_UNSET), d(V4_UNSET), v(V4_UNSET);
    VEC4_COPY_CTOR3(&p, tpos, &d, tdir, &v, vel);
    V4 look, turned;
    Vec4 probe;
    float a, k, ahead, s, h, g, t;

    static s32 s_prof = Profiler_Section("CAMERA::LookPt"); /* 0x004b7ed0, guarded */

    (void)s_prof;
    a = 1.0f + (sfc->dist * fovRatio) / 90.0f;
    k = FMIN(1.0f, speed / sfc->speed);
    t = k * (a * ((1.8f * (1.0f - sfc->dist / 600.0f)) * a));
    if (reversing && sfc->preset != 3)
        t = -1.0f * t;
    if (v.y < -9.0f)
        t = t * (1.0f + (v.y / speed) / 1.8f);
    if (PRESET(self)->lookBack != 0)
        ahead = 0.0f;
    else
        ahead = t * PRESET(self)->lookAhead;
    swing = Angle_Fold(swing * (-0.7f * sfc->lookSwing));
    Vec4_RotateAbout(&s_axisY, &d, &turned, swing);
    *(V4 *)&look = p + *(const V4 *)&turned * ahead;
    look.y = look.y + (1.0f - fovRatio) * (0.25f * v.y);
    h = 0.3f + 1.2f * (FABSF(sfc->angleX) / HALF_PI);
    *(V4 *)&probe = *(const V4 *)&turned * h + p;
    g = CALL(self, SFC_SLOT_GROUND_OFFSET, float (*)(QuadzillaFollowCamera *, const Vec4 *))(
        self, &probe);
    look.y = look.y + (sfc->height + g);
    *ret = look;
}

/* 0x0031aa70 (300 B) the position: the distance along offset from tpos
   (reversing, longer the faster the quad backs: by its backward speed
   over 33) */
Vec4 *QuadzillaFollowCamera_GetPosition(Vec4 *ret, QuadzillaFollowCamera *self,
                                        const Vec4 *offset, const Vec4 *tpos, s32 reversing)
{
    SimpleFollowCam *sfc = &self->base;
    Vec4 c, p, local;
    VEC4_COPY_SQD2(&c, offset, &p, tpos);
    float d, k;

    if (reversing && PRESET(self)->lookBack == 0) {
        d = sfc->dist;
        SoultreeObject_DirToLocal(&local, sfc->target->model, &sfc->target->velocity);
        k = d + d * (local.z / -33.0f);
        ret->x = p.x + k * (float)c.x;
        ret->y = p.y + k * (float)c.y;
        ret->z = p.z + k * (float)c.z;
        ret->w = 1.0f;
        return ret;
    }
    d = sfc->dist;
    ret->x = p.x + d * (float)c.x;
    ret->y = p.y + d * (float)c.y;
    ret->z = p.z + d * (float)c.z;
    ret->w = 1.0f;
    return ret;
}

/* 0x0031aba0 (124 B) the presets for screen layout (another layout's,
   or when force: copyFrom's, else the file's again), the current index
   selected again as an id (as SimpleFollowCam_Copy) */
void QuadzillaFollowCamera_SetLayout(QuadzillaFollowCamera *self, s32 layout,
                                     SimpleFollowCam *copyFrom, s32 force)
{
    if (!(self->base.presetKind == layout && !force)) {
        self->base.presetKind = layout;
        if (copyFrom != NULL)
            SimpleFollowCam_Copy(&self->base, copyFrom);
        else
            CALL(self, SFC_SLOT_LOAD, int (*)(QuadzillaFollowCamera *, const char *))(
                self, "FollowCamPresets.pb");
        CALL(self, SFC_SLOT_SELECT_PRESET, s32 (*)(QuadzillaFollowCamera *, s32, s32, s32))(
            self, self->base.preset, 0, 0);
        (void)s_origin;
        (void)s_axisX;
        (void)s_axisZ;
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00444de8 */
static const void *SimpleFollowCamera_typeinfo_bases[] = {   /* 0x00444e08 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleFollowCamera_typeinfo[2] = { "SimpleFollowCamera", SimpleFollowCamera_typeinfo_bases };  /* 0x00444e18 */
static const void *QuadzillaFollowCamera_typeinfo_bases[] = { /* 0x00444e20 */
    (void *)CameraBehavior_typeinfo, 0, (void *)SimpleFollowCamera_typeinfo, 0, 0, 0,
};
static const void *QuadzillaFollowCamera_typeinfo[2] = { "QuadzillaFollowCamera", QuadzillaFollowCamera_typeinfo_bases }; /* 0x00444e38 */
static const char kCameraBehaviorTypeName[] = "CameraBehavior";          /* 0x00444e58 */
static const void *CameraBehavior_typeinfo_444e68[2] = { kCameraBehaviorTypeName, 0 };      /* 0x00444e68 */
static const void *SimpleThrillCamera_typeinfo_bases[] = {   /* 0x00444e88 */
    (void *)CameraBehavior_typeinfo_444e68, 0, 0, 0,
};
static const void *SimpleThrillCamera_typeinfo[2] = { "SimpleThrillCamera", SimpleThrillCamera_typeinfo_bases };  /* 0x00444e98 */
static const void *QuadzillaThrillCamera_typeinfo_bases[] = { /* 0x00444ea0 */
    (void *)CameraBehavior_typeinfo_444e68, 0, (void *)SimpleThrillCamera_typeinfo, 0, 0, 0,
};
static const void *QuadzillaThrillCamera_typeinfo[2] = { "QuadzillaThrillCamera", QuadzillaThrillCamera_typeinfo_bases }; /* 0x00444eb8 */
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void SimpleThrillCamera_Enter(struct SimpleThrillCamera *, struct CameraState const *, int);
int SimpleThrillCamera_FitPoint(struct SimpleThrillCamera *, struct Vec4 *, int);
float SimpleThrillCamera_GetFov(struct SimpleThrillCamera *, struct Vec4 const *);
void SimpleThrillCamera_GetLookAt(struct Vec4 *, struct SimpleThrillCamera *, struct Vec4 const *);
void SimpleThrillCamera_GetView(struct SimpleThrillCamera *, int *, float, struct Vec4 *, struct Vec4 *, float *, struct Vec4 *, struct Vec4 *, float *);
void *QuadzillaFollowCamera_vtable[] = {      /* 0x0045ff70 */
    (void *)QuadzillaFollowCamera_typeinfo, 0, (void *)SimpleFollowCam_Enter, (void *)SimpleFollowCam_Leave,
    (void *)SimpleFollowCam_Input, (void *)QuadzillaFollowCamera_GetView, (void *)SimpleFollowCam_Place,
    (void *)SimpleFollowCam_SelectPreset, (void *)SimpleFollowCam_NextPreset,
    (void *)SimpleFollowCam_PrevPreset, (void *)QuadzillaFollowCamera_CheckPos,
    (void *)QuadzillaFollowCamera_GroundOffset, (void *)SimpleFollowCam_UpdateAngles,
    (void *)QuadzillaFollowCamera_GetLookAt, (void *)SimpleFollowCam_Load,
};
void *QuadzillaThrillCamera_vtable[] = {      /* 0x0045ffb0 */
    (void *)QuadzillaThrillCamera_typeinfo, 0, (void *)SimpleThrillCamera_Enter, (void *)CameraBehavior_Leave,
    (void *)CameraBehavior_Update, (void *)SimpleThrillCamera_GetView, (void *)SimpleThrillCamera_FitPoint,
    (void *)SimpleThrillCamera_GetFov, (void *)SimpleThrillCamera_GetLookAt,
    (void *)QuadzillaThrillCamera_GetPosition,
};
