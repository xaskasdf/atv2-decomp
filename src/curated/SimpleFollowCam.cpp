/* SimpleFollowCam.cpp - curated reconstruction of TU "SimpleFollowCam.cpp"
 * (0x2ffc00-0x302f6f, asserts at 0x43cd70): SimpleFollowCam (vtable
 * 0x45f8d0 : CameraBehavior; curated/simple_follow_cam.h), the chase
 * camera: presets from a parameter file, the look-at ahead of the target
 * by its speed and swung by its turning, the camera behind it along the
 * preset's angles (pulled back while reversing), each coordinate eased,
 * a ray keeping it out of the static objects; the pad turns, zooms and
 * widens it. QuadzillaUIEventHandler.cpp ends before it; PSXNetwork.cpp
 * follows.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED                   /* the original's 16-byte aligned Vec4 (curated/collision_object.h) */
#include "curated/vu0.h"
#include "curated/simple_follow_cam.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/parameter_block.h"
#include "curated/fog.h"                /* Vec4_RotateAbout */
#include "curated/psx_render.h"         /* Mem_*, memset, memcpy, snprintf */
#include "curated/v4.h"

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern void  Angle_Wrap(float *angle);                                          /* 0x001aba30 */
extern u32   g_collStaticObject;                /* 0x00462d38 "STATICOBJECT" */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "SimpleFollowCam.cpp";

#define SFC_VTABLE              (SimpleFollowCamera_vtable)
#define SFC_CALL(c, slot, T)    VIRTUAL_CALL((c), base.vptr, (slot), T)
#define FLT_BIG                 3.4028235e38f
#define PI                      3.1415927f
#define TWO_PI                  6.2831855f
#define HALF_PI                 1.5707964f
#define MAX_PITCH               1.4835324f      /* 85 degrees */
#define SIDE_ANGLE              1.1780972f      /* 67.5 degrees */
#define DEG_TO_RAD              0.01745329f
#define MIN(a, b)               FMIN(a, b)                          /* min.s */
#define MAX(a, b)               FMAX(a, b)                          /* max.s */

/* the vector header (static initializer 0x004505f0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9920 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9930 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9940 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a9950 (not used) */

/* max.s into $f8 stored through a local, without the nop of FMAX (GetLookAt's level: the original's
   beqz sits between the two) */
static inline float FMAX_NN(float a, float b)
{
    float r;

    __asm__ __volatile__("max.s $f8, %1, %2\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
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

/* a filter at value, eased over time (its ctor, inlined) */
static inline CamFilter *CamFilter_ctor(CamFilter *f, float value, float time)
{
    f->value = value;
    f->time = time;
    f->max = FLT_BIG;
    f->min = -FLT_BIG;
    f->k = 1.0f;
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

/* the same with the value read into a local once the filter is known to be
   there, and no loop around it (no alignment nops: SimpleFollowCam_TakeState) */
#define CamFilter_TakeV(f, v) \
    { \
        if ((f) != NULL) { \
            float t_ = (v); \
            if (t_ != FLT_BIG) \
                (f)->value = t_; \
        } \
    }

/* f's value from *src when both are there and it is set (inlined) */
#define CamFilter_TakeFrom(f, src) \
    do { \
    if ((f) != NULL && (src) != NULL && *(src) != FLT_BIG) \
        (f)->value = *(src); \
    } while (0)

/* 0x002ffc00 (60 B) the ray's onContact: a static object hit, where */
static void SimpleFollowCam_OnContact(CollisionObject *self, CollisionObject *other)
{
    SimpleFollowCam *cam;
    CollisionHit *hit;

    if (other->field_80 & g_collStaticObject) {
        cam = (SimpleFollowCam *)self->owner;
        hit = (CollisionHit *)self->hit;
        cam->hitPoint = hit->points[0];
        cam->hitNormal = hit->normal;
        cam->hit = 1;
    }
}

/* 0x002ffc50 (292 B) */
SimpleFollowCam *SimpleFollowCam_ctor(SimpleFollowCam *self)
{
    CameraBehavior_ctor(&self->base);
    self->base.vptr = SFC_VTABLE;
    Vec4_Default(&self->prevPos);
    Vec4_Default(&self->prevDir);
    Vec4_Default(&self->hitPoint);
    Vec4_Default(&self->hitNormal);
    self->fov = 80.0f;
    self->target = NULL;
    self->node = NULL;
    self->ray = NULL;
    self->look[0] = NULL;
    self->look[1] = NULL;
    self->look[2] = NULL;
    self->pos[0] = NULL;
    self->pos[1] = NULL;
    self->pos[2] = NULL;
    self->field_40[0] = NULL;
    self->field_40[1] = NULL;
    self->field_40[2] = NULL;
    self->fovFilter = NULL;
    self->rollFilter = NULL;
    self->dist = 0.0f;
    self->distOffset = 0.0f;
    self->yawOffset = 0.0f;
    self->pitchOffset = 0.0f;
    self->fovOffset = 0.0f;
    self->saved[0] = 0.0f;
    self->saved[1] = 0.0f;
    self->saved[2] = 0.0f;
    self->saved[3] = 0.0f;
    self->revAngle = 0.0f;
    self->revDist = 0.0f;
    self->revLook = 0.0f;
    self->speed = 0.0f;
    self->height = 3.0f;
    self->angleY = 0.0f;
    self->angleX = 0.0f;
    self->cameraSwing = 1.0f;
    self->lookSwing = 1.0f;
    self->presetCount = 0;
    self->preset = 0;
    self->presets = NULL;
    self->snap = 0;
    self->noPitchDown = 0;
    self->hit = 0;
    self->hitPoint = s_origin;
    self->prevPos = s_origin;
    self->prevDir = s_origin;
    self->presetKind = 0;
    return self;
}

/* 0x002ffd80 (384 B) the filters, the presets, the ray (released) */
SimpleFollowCam *SimpleFollowCam_dtor(SimpleFollowCam *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SFC_VTABLE;
        if (self->look[0] != NULL)
            Mem_Delete(self->look[0]);
        if (self->look[1] != NULL)
            Mem_Delete(self->look[1]);
        if (self->look[2] != NULL)
            Mem_Delete(self->look[2]);
        if (self->pos[0] != NULL)
            Mem_Delete(self->pos[0]);
        if (self->pos[1] != NULL)
            Mem_Delete(self->pos[1]);
        if (self->pos[2] != NULL)
            Mem_Delete(self->pos[2]);
        if (self->field_40[0] != NULL)
            Mem_Delete(self->field_40[0]);
        if (self->field_40[1] != NULL)
            Mem_Delete(self->field_40[1]);
        if (self->field_40[2] != NULL)
            Mem_Delete(self->field_40[2]);
        if (self->fovFilter != NULL)
            Mem_Delete(self->fovFilter);
        if (self->rollFilter != NULL)
            Mem_Delete(self->rollFilter);
        if (self->presets != NULL)
            Mem_Free(self->presets, kFile, 110);
        if (self->ray != NULL) {
            CollisionObject_Remove(self->ray);
            VIRTUAL_CALL(&(self->ray)->node, vptr, 0x10, s32 (*)(GameObject *))(&self->ray->node); /* Release */
        }
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002fff00 (1296 B) the filters (made once: the field of view's and the
   roll's over the times given, the look-at's and position's over 0.1),
   the presets (count of them copied when given, else copyFrom's, else
   file's: 0 when it cannot be read), the first one, the ray placed when
   wanted */
int SimpleFollowCam_Init(SimpleFollowCam *self, const Vec4 *pos, void *space, s32 count,
                         const FollowPreset *presets, const char *file, s32 place, s32 kind,
                         SimpleFollowCam *copyFrom, float fovTime, float rollTime,
                         float reverseSpeed)
{
    Vec4 p = *pos;
    CamFilter *f;
    s32 n;

    self->presetKind = kind;
    if (self->fovFilter == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 137);
        if (f != NULL)
            f = CamFilter_ctor(f, self->fov, fovTime);
        self->fovFilter = f;
    }
    if (self->rollFilter == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 138);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, rollTime);
        self->rollFilter = f;
    }
    if (self->look[0] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 139);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, 0.1f);
        self->look[0] = f;
    }
    if (self->look[1] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 140);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, 0.1f);
        self->look[1] = f;
    }
    if (self->look[2] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 141);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, 0.1f);
        self->look[2] = f;
    }
    if (self->pos[0] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 142);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, 0.1f);
        self->pos[0] = f;
    }
    if (self->pos[1] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 143);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, 0.1f);
        self->pos[1] = f;
    }
    if (self->pos[2] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 144);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.0f, 0.1f);
        self->pos[2] = f;
    }
    if (self->field_40[0] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 145);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.4f, 0.3f);
        self->field_40[0] = f;
    }
    if (self->field_40[1] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 146);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.4f, 0.3f);
        self->field_40[1] = f;
    }
    if (self->field_40[2] == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 147);
        if (f != NULL)
            f = CamFilter_ctor(f, 0.4f, 0.3f);
        self->field_40[2] = f;
    }
    self->reverseSpeed = reverseSpeed;
    if (count > 0) {
        self->presetCount = count;
        if (self->presets == NULL) {
            n = self->presetCount * 0x90;
            self->presets = (FollowPreset *)Mem_AllocTemp(n, kFile, 164);
            memcpy(self->presets, presets, n);
        }
    }
    if (copyFrom != NULL) {
        SimpleFollowCam_Copy(self, copyFrom);
    } else if (file != NULL &&
               !SFC_CALL(self, SFC_SLOT_LOAD, int (*)(SimpleFollowCam *, const char *))(self, file)) {
        return 0;
    }
    SimpleFollowCam_SetPreset(self, 0);
    if (place)
        SFC_CALL(self, SFC_SLOT_PLACE, void (*)(SimpleFollowCam *, const Vec4 *, void *))(self, &p,
                                                                                         space);
    return 1;
}

/* 0x00300410 (268 B) vtable slot 4: the ray (made the first time: from
   the target to the camera, its contacts with the static objects kept)
   placed in space at pos */
void SimpleFollowCam_Place(SimpleFollowCam *self, const Vec4 *pos, void *space)
{
    Vec4 p;

    VEC4_COPY_CTOR(&p, pos);
    Vec4 ends[2];
    CollisionObject *c;

    if (self->ray == NULL) {
        c = (CollisionObject *)Mem_New(0x120, kFile, 203);
        if (c != NULL)
            c = DynamicRayCollisionObject_ctor(c, 1);
        self->ray = c;
        DynamicRayCollisionObject_SetFlags(self->ray, COLLF_ACTIVE);
        self->ray->owner = self;
        self->ray->onContact = SimpleFollowCam_OnContact;
        CollisionObject_SetPaired(self->ray, 0);
        BIT_OF(self->ray->collFlags, 0, 0) = 1;
        DynamicRayCollisionObject_SetRays(self->ray, 1, NULL, NULL);
        Vec4_Default(&ends[0]);
        Vec4_Default(&ends[1]);
        ends[0] = ends[1] = p;
        DynamicRayCollisionObject_SetPath(self->ray, ends, NULL);
    }
    CollisionObject_Remove(self->ray);
    CollisionObject_Place(self->ray, space, 2);
}

/* 0x00300520 (204 B) vtable slot 5: the preset with id (the pad's offsets
   kept first when save, back after when restore); the old index */
s32 SimpleFollowCam_SelectPreset(SimpleFollowCam *self, s32 id, s32 save, s32 restore)
{
    s32 old = self->preset;
    s32 i;

    if (save != 0 && restore == 0)
        SimpleFollowCam_SaveOffsets(self);
    for (i = 0; i < self->presetCount; i++) {
        if (id == self->presets[i].id) {
            SimpleFollowCam_SetPreset(self, i);
            break;
        }
    }
    if (restore != 0 && save == 0)
        SimpleFollowCam_RestoreOffsets(self);
    return old;
}

/* 0x003005f0 (32 B) */
s32 SimpleFollowCam_GetPresetId(SimpleFollowCam *self)
{
    return self->presets[self->preset].id;
}

/* 0x00300610 (164 B) vtable slot 6: the next preset cycled through
   (round) */
void SimpleFollowCam_NextPreset(SimpleFollowCam *self)
{
    s32 found = 0;
    s32 count = self->presetCount;
    s32 i = self->preset + 1;

    if (count == 1) {
        SimpleFollowCam_SetPreset(self, 0);
        return;
    }
    do {
        if (i < count && self->presets[i].cycle != 0)
            found = 1;
        else if ((i < count) == 0)
            i = 0;
        else
            i++;
    } while (!found);
    SimpleFollowCam_SetPreset(self, i);
}

/* 0x003006c0 (108 B) vtable slot 7: the one before */
void SimpleFollowCam_PrevPreset(SimpleFollowCam *self)
{
    s32 found = 0;
    s32 i = self->preset - 1;

    do {
        if (i >= 0 && self->presets[i].cycle != 0)
            found = 1;
        else if (i < 0)
            i = self->presetCount - 1;
        else
            i--;
    } while (!found);
    SimpleFollowCam_SetPreset(self, i);
}

/* 0x00300730 (36 B) */
void SimpleFollowCam_SaveOffsets(SimpleFollowCam *self)
{
    self->saved[0] = self->distOffset;
    self->saved[1] = self->yawOffset;
    self->saved[2] = self->pitchOffset;
    self->saved[3] = self->fovOffset;
}

/* 0x00300760 (36 B) */
void SimpleFollowCam_RestoreOffsets(SimpleFollowCam *self)
{
    self->distOffset = self->saved[0];
    self->yawOffset = self->saved[1];
    self->pitchOffset = self->saved[2];
    self->fovOffset = self->saved[3];
}

/* 0x00300790 (20 B) */
void SimpleFollowCam_ClearOffsets(SimpleFollowCam *self)
{
    self->distOffset = 0.0f;
    self->yawOffset = 0.0f;
    self->pitchOffset = 0.0f;
    self->fovOffset = 0.0f;
}

/* 0x003007b0 (40 B) the target, the look-at's height above it, its full
   speed in mph */
void SimpleFollowCam_Set(SimpleFollowCam *self, PhysicsRigidBody *target, float height, float mph)
{
    self->target = target;
    self->node = NULL;
    self->speed = 1.46666f * mph;
    self->height = height;
}

/* 0x003007e0 (452 B) vtable slot 2: the pad - the stick's y zooms (zoom
   held) or widens (widen held); else it turns the camera around (x) and
   above (y; not down while noPitchDown) the target, within -pi .. pi */
void SimpleFollowCam_Input(SimpleFollowCam *self, const CameraInput *in)
{
    float d;

    if (in->zoom != 0 || in->widen != 0) {
        if (in->zoom != 0)
            self->distOffset = self->distOffset + -0.3f * in->y;
        if (in->widen != 0)
            self->fovOffset = self->fovOffset + -0.5f * in->y;
    } else {
        self->yawOffset = self->yawOffset + 0.05f * in->x;
        if (!(self->yawOffset <= PI))
            self->yawOffset -= TWO_PI;
        else if (self->yawOffset < -PI)
            self->yawOffset += TWO_PI;
        d = 0.05f * in->y;
        if (d < 0.0f) {
            if (self->noPitchDown == 0)
                self->pitchOffset = self->pitchOffset + d;
        } else {
            self->pitchOffset = self->pitchOffset + d;
        }
        if (!(self->pitchOffset <= PI))
            self->pitchOffset -= TWO_PI;
        else if (self->pitchOffset < -PI)
            self->pitchOffset += TWO_PI;
    }
}

/* |v| over x, y and z (inlined) */
static inline float Vec4_Length3(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* 0x003009b0 (1968 B) vtable slot 3: the target's position, level
   heading, up, velocity and turning (a node's from its moves since the
   last frame); the reverse offsets and the angles (swung by the turning,
   less at narrow fields of view); the camera's direction from the
   target (its heading turned up by angleX, then around by angleY); the
   distance (the preset's, the pad's zoom and the reverse offset twice,
   the zoom kept within the preset's range); the look-at and the
   position, eased; the position brought 2 short of the static object the
   ray from above the target hit. The look-at is always set (lookSet is
   the caller's); no direction, up or roll */
void SimpleFollowCam_GetView(SimpleFollowCam *self, s32 *lookSet, float dt, Vec4 *pos,
                             Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    Vec4 camPos, look, tpos, tdir, tup, offset, vel, cross, side, ends[2], d;
    SoultreeNode *model;
    float fovOut, rollOut, turn, inv, fovRatio, swing, speed, len2, k;
    s32 reversing;

    (void)lookSet;
    (void)dir;
    (void)up;
    (void)roll;
    VU0_SET_DEFAULT(&camPos);
    VU0_SET_DEFAULT(&look);
    VU0_SET_DEFAULT(&tpos);
    VU0_SET_DEFAULT(&tdir);
    VU0_SET_DEFAULT(&tup);
    VU0_SET_DEFAULT(&offset);
    VU0_SET_DEFAULT(&vel);
    fovOut = SimpleFollowCam_GetFov(self);
    if (self->target != NULL) {
        model = self->target->model;
        SoultreeObject_GetPositionIn(model, NULL, &tpos);
        SoultreeObject_GetAxesIn(model, NULL, &tdir, &tup);
        tdir.y = 0.0f;
        Normalized(&tdir, &tdir);
        vel = self->target->velocity;
        turn = -self->target->worldSpin.y;
    } else {
        model = self->node;
        SoultreeObject_GetPositionIn(model, NULL, &tpos);
        SoultreeObject_GetAxesIn(self->node, NULL, &tdir, &tup);
        tdir.y = 0.0f;
        Normalized(&tdir, &tdir);
        bool still = Vec4_Equal3(&self->prevPos, &s_origin);

        if (still) {
            vel.x = 0.0f;
            vel.w = 1.0f;
            vel.y = 0.0f;
            vel.z = 0.0f;
        } else {
            *(V4 *)&vel = (*(const V4 *)&tpos - *(const V4 *)&self->prevPos) / dt;
        }
        bool straight = Vec4_Equal3(&self->prevDir, &s_origin);

        if (straight) {
            turn = 0.0f;
        } else {
            VU0_SET_DEFAULT(&cross);
            Cross3(&cross, &tdir, &self->prevDir);
            turn = cross.y / dt;
        }
        self->prevPos = tpos;
        self->prevDir = tdir;
    }
    fovRatio = fovOut / self->presets[self->preset].maxFov;
    swing = fovRatio * ((0.21f * self->cameraSwing) * turn);
    speed = Vec4_Length3(&vel);
    reversing = SimpleFollowCam_UpdateReverse(self, &tdir, &vel, speed);
    SFC_CALL(self, SFC_SLOT_UPDATE_ANGLES, void (*)(SimpleFollowCam *, float))(self, swing);
    VU0_SET_DEFAULT(&side);
    Cross3(&side, &tdir, &s_axisY);
    Vec4_RotateAbout(&side, &tdir, &camPos, self->angleX);
    Vec4_RotateAbout(&s_axisY, &camPos, &offset, self->angleY);
    self->dist = self->revDist + (self->distOffset + self->presets[self->preset].followDist);
    if (self->dist < self->presets[self->preset].minFollowDist) {
        self->dist = self->presets[self->preset].minFollowDist;
        self->distOffset = self->dist - self->presets[self->preset].followDist;
    } else if (!(self->dist <= self->presets[self->preset].maxFollowDist)) {
        self->dist = self->presets[self->preset].maxFollowDist;
        self->distOffset = self->dist - self->presets[self->preset].followDist;
    }
    self->dist += self->revDist;
    *(V4 *)&look = SFC_CALL(self, SFC_SLOT_GET_LOOK_AT, V4 (*)(SimpleFollowCam *, const Vec4 *, const Vec4 *, const Vec4 *, s32, float, float, float))(self, &tpos, &tdir, &vel, reversing, speed, fovRatio, swing);
    *(V4 *)&camPos = SimpleFollowCam_GetPosition(self, offset, tpos, tdir, look, side, vel);
    rollOut = 0.0f;
    SimpleFollowCam_Filter(self, &camPos, &look, &fovOut, &rollOut, dt);
    if (self->ray != NULL) {
        Vec4_Default(&ends[0]);
        Vec4_Default(&ends[1]);
        *(V4 *)&ends[0] = *(const V4 *)&tpos + *(const V4 *)&tup * 2.0f;
        ends[1] = camPos;
        self->hit = 0;
        CollisionObject_Update(self->ray);
        DynamicRayCollisionObject_SetPath(self->ray, ends, NULL);
        CollisionObject_Collide(self->ray, 0);
        if (self->hit) {
            *(V4 *)&d = *(const V4 *)&ends[1] - *(const V4 *)&ends[0];
            len2 = d.x * d.x + d.y * d.y + d.z * d.z;
            if (0.0f == len2) {
                d = s_origin;
            } else {
                k = RSQRTF(1.0f, len2);
                d.x = d.x * k;
                d.y = d.y * k;
                d.z = d.z * k;
            }
            *(V4 *)&camPos = *(const V4 *)&self->hitPoint - *(const V4 *)&d * 2.0f;
        }
    }
    if (pos != NULL)
        *pos = camPos;
    if (lookAt != NULL)
        *lookAt = look;
    if (fov != NULL)
        *fov = fovOut;
}

/* 0x00301160 (60 B) vtable slot 0: the state taken over when arg (else,
   or when it cannot be, the filters jump) */
void SimpleFollowCam_Enter(SimpleFollowCam *self, const CameraState *from, s32 arg)
{
    if (arg == 0 || !SimpleFollowCam_TakeState(self, from))
        self->snap = 1;
}

/* 0x003011a0 (116 B) vtable slot 1: the angles with the pad's, the eased
   look-at for the next camera */
void SimpleFollowCam_Leave(SimpleFollowCam *self, CameraState *state)
{
    memset(state, 0, 0x60);
    state->angleX = self->angleX + self->pitchOffset;
    state->angleY = self->angleY + self->yawOffset;
    state->lookX = (float *)self->look[0];
    state->lookY = (float *)self->look[1];
    state->lookZ = (float *)self->look[2];
}

/* 0x00301220 (832 B) the filters started from the camera left: its
   position, its eased look-at (else its position plus the look-ahead
   along its direction), its field of view and roll (FLT_MAX: kept). 1 */
int SimpleFollowCam_TakeState(SimpleFollowCam *self, const CameraState *from)
{
    float ahead;
    s32 ok = 1;

    CamFilter_TakeV(self->pos[0], from->pos.x);
    CamFilter_TakeV(self->pos[1], from->pos.y);
    CamFilter_TakeV(self->pos[2], from->pos.z);
    if (self->look[0] != NULL && from->lookX != NULL) {
        CamFilter_TakeFrom(self->look[0], from->lookX);
        CamFilter_TakeFrom(self->look[1], from->lookY);
        CamFilter_TakeFrom(self->look[2], from->lookZ);
    } else {
        ahead = self->presets[self->preset].lookAhead;
        V4 look = *(const V4 *)&from->pos + V4_Normalized(*(const V4 *)&from->dir) * ahead;

        CamFilter_TakeV(self->look[0], look.x);
        CamFilter_TakeV(self->look[1], look.y);
        CamFilter_TakeV(self->look[2], look.z);
    }
    CamFilter_TakeV(self->fovFilter, from->fov);
    CamFilter_TakeV(self->rollFilter, from->roll);
    return ok;
}

/* 0x00301560 (288 B) preset i: its angles, distance, field of view,
   swings and filter times; the pad's offsets cleared (the filters jump
   when it is filtered and the old one was not) */
void SimpleFollowCam_SetPreset(SimpleFollowCam *self, s32 i)
{
    if (self->presets[self->preset].filter == 0 && self->presets[i].filter == 1)
        self->snap = 1;
    self->preset = i;
    self->angleY = self->presets[i].angleY;
    self->angleX = self->presets[i].angleX;
    self->dist = self->presets[i].followDist;
    self->fov = self->presets[i].fov;
    self->cameraSwing = self->presets[i].cameraSwing;
    self->lookSwing = self->presets[i].lookSwing;
    SimpleFollowCam_SetLookFilters(self, NULL, &self->presets[i].lookFilters.x);
    SimpleFollowCam_SetPosFilters(self, NULL, &self->presets[i].posFilters.x);
    self->distOffset = 0.0f;
    self->yawOffset = 0.0f;
    self->pitchOffset = 0.0f;
    self->fovOffset = 0.0f;
}

/* 0x00301680 (412 B) the look-at's filters: values and times (x, y, z)
   when given */
void SimpleFollowCam_SetLookFilters(SimpleFollowCam *self, const float *values, const float *times)
{
    CamFilter_Set(self->look[0], values, times, 0);
    CamFilter_Set(self->look[1], values, times, 1);
    CamFilter_Set(self->look[2], values, times, 2);
}

/* 0x00301820 (412 B) the position's */
void SimpleFollowCam_SetPosFilters(SimpleFollowCam *self, const float *values, const float *times)
{
    CamFilter_Set(self->pos[0], values, times, 0);
    CamFilter_Set(self->pos[1], values, times, 1);
    CamFilter_Set(self->pos[2], values, times, 2);
}

/* 0x003019c0 (8 B) vtable slot 8 */
int SimpleFollowCam_CheckPos(SimpleFollowCam *self, Vec4 *pos, s32 a, s32 b)
{
    (void)self;
    (void)pos;
    (void)a;
    (void)b;
    return 1;
}

/* 0x003019d0 (8 B) vtable slot 9 */
float SimpleFollowCam_GroundOffset(SimpleFollowCam *self, const Vec4 *p)
{
    (void)self;
    (void)p;
    (void)s_axisX;
    (void)s_axisZ;
    return 0.0f;
}

/* 0x003019e0 (108 B) the field of view with the pad's, within the
   preset's (the pad's brought back) */
float SimpleFollowCam_GetFov(SimpleFollowCam *self)
{
    float fov = self->fov + self->fovOffset;

    if (!(fov <= self->presets[self->preset].maxFov)) {
        fov = self->presets[self->preset].maxFov;
        self->fovOffset = fov - self->fov;
    } else if (fov < self->presets[self->preset].minFov) {
        fov = self->presets[self->preset].minFov;
        self->fovOffset = fov - self->fov;
    }
    return fov;
}

/* 0x00301a50 (784 B) reversing: moving more than 90 degrees off the
   heading faster than reverseSpeed. The reverse offsets eased in by the
   preset's switch speed (the angle's and the look-ahead's a twentieth of
   it) up to the preset's, or out to 0 (the distance's and look-ahead's
   by all of it) */
int SimpleFollowCam_UpdateReverse(SimpleFollowCam *self, const Vec4 *dir, const Vec4 *vel,
                                  float speed)
{
    Vec4 d, v;
    VEC4_COPY_CTOR2(&d, dir, &v, vel);
    float angle;

    Normalized(&v, &v);
    angle = FastAcos(VU0_DOT3(&d, &v));
    if (!(angle <= HALF_PI) && angle < 4.712389f && !(speed <= self->reverseSpeed)) {
        self->revAngle = self->revAngle + 0.05f * self->presets[self->preset].switchSpeed;
        self->revAngle = FMIN(self->presets[self->preset].revAngleX, self->revAngle);
        self->revDist = self->revDist + self->presets[self->preset].switchSpeed;
        self->revDist = FMIN(self->presets[self->preset].revFollow, self->revDist);
        self->revLook = self->revLook + 0.05f * self->presets[self->preset].switchSpeed;
        self->revLook = FMIN(self->presets[self->preset].revLookAhead, self->revLook);
        return 1;
    }
    if (!(0.0f == self->revDist)) {
        self->revAngle = self->revAngle - 0.05f * self->presets[self->preset].switchSpeed;
        self->revAngle = FMAX(0.0f, self->revAngle);
        self->revDist = self->revDist - self->presets[self->preset].switchSpeed;
        self->revDist = FMAX(0.0f, self->revDist);
        self->revLook = self->revLook - self->presets[self->preset].switchSpeed;
        self->revLook = FMAX(0.0f, self->revLook);
    }
    return 0;
}

/* 0x00301d60 (312 B) vtable slot 10: around - the preset's less the
   pad's, less the swing (within -pi .. pi); above - the preset's with the
   pad's, less the reverse offset, within 85 degrees (the pad's brought
   back) */
void SimpleFollowCam_UpdateAngles(SimpleFollowCam *self, float swing)
{
    self->angleY = self->presets[self->preset].angleY - self->yawOffset;
    self->angleY -= self->cameraSwing * swing;
    Angle_Wrap(&self->angleY);
    self->angleX = self->pitchOffset + self->presets[self->preset].angleX;
    self->angleX -= self->revAngle;
    if (self->angleX < -MAX_PITCH) {
        self->angleX = -MAX_PITCH;
        self->pitchOffset = self->revAngle + (-MAX_PITCH - self->presets[self->preset].angleX);
    } else if (!(self->angleX <= MAX_PITCH)) {
        self->angleX = MAX_PITCH;
        self->pitchOffset = (MAX_PITCH - self->presets[self->preset].angleX) - self->revAngle;
    }
}

/* k * v, the vector worked out first (inlined) */
static inline V4 operator*(float k, const V4 &v)
{
    return V4(k * v.x, k * v.y, k * v.z, 1.0f);
}

/* 0x00301ea0 (1240 B) vtable slot 11: the look-at - ahead of the target
   by the share of the full speed it goes forward (more at wide fields of
   view, less far away; less going up or down steeply), times the
   preset's look-ahead (the reverse offset instead while reversing),
   along its heading swung by the turning; raised by part of its climb,
   the ground's offset ahead and the height. A look-back preset's is
   behind it by the look-ahead */
void SimpleFollowCam_GetLookAt(Vec4 *ret, SimpleFollowCam *self, const Vec4 *tpos,
                                const Vec4 *tdir, const Vec4 *vel, s32 reversing, float speed,
                                float fovRatio, float swing)
{
    V4 p(V4_UNSET), d(V4_UNSET), v(V4_UNSET);
    float tp;
    __typeof__(self->height) ht;
    VEC4_COPY_CTOR3(&p, tpos, &d, tdir, &v, vel);
    Vec4 look, turned, probe;
    float k, a, t, ahead, pitch, level, h;

    Vec4_Default(&look);
    Vec4_Default(&turned);
    k = FMIN(1.0f, VU0_DOT3(&v, &d) / self->speed);
    a = 1.0f + (self->dist * fovRatio) / 90.0f;
    t = k * (a * ((1.8f * (1.0f - self->dist / 600.0f)) * a));
    if (!(0.0f == speed)) {
        if (v.y < -5.0f)
            t = t * (1.0f + v.y / speed);
        else if (!(v.y <= 5.0f))
            t = t * (1.0f - v.y / speed);
    }
    {
        float zero = 0.0f;
        float hp = HALF_PI;
        tp = TWO_PI;

        tp = tp - hp;
        if (self->angleY >= zero && self->angleY < hp) {
            pitch = pitch;
        } else {
            if (self->angleY <= tp)
                pitch = pitch;
        }
        pitch = self->angleX;           /* (the quadrants pick the same angle, as the original) */
    }
    float pitchc = FABSF(pitch);
    level = FMAX_NN(0.0f, 1.0f - pitchc / HALF_PI);
    (void)level;
    if (reversing)
        ahead = self->revLook;
    else
        ahead = t * self->presets[self->preset].lookAhead;
    if (self->presets[self->preset].lookBack == 0) {
        swing = swing * (-0.7f * self->lookSwing);
        Vec4_RotateAbout(&s_axisY, &d, &turned, swing);
        Normalized(&turned, &turned);
        *(V4 *)&look = p + *(const V4 *)&turned * ahead;
        look.y = look.y + (1.0f - fovRatio) * (0.25f * v.y);
        h = 0.3f + 1.2f * (FABSF(self->angleX) / HALF_PI);
        *(V4 *)&probe = *(const V4 *)&turned * h + p;
        look.y = look.y +
                 SFC_CALL(self, SFC_SLOT_GROUND_OFFSET, float (*)(SimpleFollowCam *, const Vec4 *))(
                     self, &probe);
        look.y = look.y + (ht = self->height);
    } else {
        *(V4 *)&look = p + self->presets[self->preset].lookAhead * -d;
    }
    *ret = look;
}

/* a vector with one value in x, y and z (inlined) */
struct SFC_V4All : V4 {
    SFC_V4All(float f) : V4(V4_UNSET) { x = y = z = f; w = 1.0f; }
};

/* 0x00302380 (636 B) the position: the distance along offset from the
   target. (A sideways shift for the angles near straight behind, and the
   look-at's offset, are worked out and not used, as the original.) The six
   vectors come by value, the function copies them in; tdir and vel are not
   read. k stays unset when the angle is in neither band, as the original */
V4 SimpleFollowCam_GetPosition(SimpleFollowCam *self, Vec4 offset, Vec4 tpos, Vec4 tdir, Vec4 look,
                               Vec4 side, Vec4 vel)
{
    float t = 0.0f;             /* (its zero is the one the first test and the look-back case use) */
    float sa = SIDE_ANGLE;
    float lim = TWO_PI - sa;
    Vec4 shift, r, toLook;
    float k;

    Vec4_Default(&shift);
    Vec4_Default(&r);
    if (self->presets[self->preset].lookBack == 0) {
        if (!(self->angleY < 0.0f) && self->angleY < sa) {
            t = 1.0f - self->angleY / sa;
            k = 1.0f - t;
            *(V4 *)&shift = *(const V4 *)&side * k;
        } else if (!(self->angleY <= lim)) {
            float range = TWO_PI - lim;
            t = 1.0f - (TWO_PI - self->angleY) / range;
            k = 1.0f - t;
            *(V4 *)&shift = *(const V4 *)&side * -k;
        }
    } else {
        k = 0.0f;
    }
    *(V4 *)&toLook = (*(const V4 *)&look - *(const V4 *)&tpos) + SFC_V4All(k);
    (void)shift;
    (void)toLook;
    *(V4 *)&r = *(const V4 *)&tpos + *(const V4 *)&offset * self->dist;
    return *(const V4 *)&r;
}

/* f's value set to v unless FLT_MAX (inlined) */
static inline void CamFilter_SetValue(CamFilter *f, float v)
{
    if (v != FLT_BIG)
        f->value = v;
}

/* 0x00302600 (920 B) pos, look, fov and roll eased by the filters (the
   filters jumping to them instead after a snap; nothing eased for a
   preset that is not filtered); slot 8 asked about the position */
void SimpleFollowCam_Filter(SimpleFollowCam *self, Vec4 *pos, Vec4 *look, float *fov, float *roll,
                            float dt)
{
    Vec4 l, q;
    float f, r;

    SFC_CALL(self, SFC_SLOT_CHECK_POS, int (*)(SimpleFollowCam *, Vec4 *, s32, s32))(self, pos, 1,
                                                                                    1);
    Vec4_Default(&l);
    Vec4_Default(&q);
    if (self->snap) {
        SimpleFollowCam_SetLookFilters(self, &look->x, NULL);
        SimpleFollowCam_SetPosFilters(self, &pos->x, NULL);
        CamFilter_SetValue(self->fovFilter, *fov);
        CamFilter_SetValue(self->rollFilter, *roll);
        self->snap = 0;
    } else if (self->presets[self->preset].filter != 0) {
        l.x = CamFilter_Step(self->look[0], look->x, dt);
        l.y = CamFilter_Step(self->look[1], look->y, dt);
        l.z = CamFilter_Step(self->look[2], look->z, dt);
        q.x = CamFilter_Step(self->pos[0], pos->x, dt);
        q.y = CamFilter_Step(self->pos[1], pos->y, dt);
        q.z = CamFilter_Step(self->pos[2], pos->z, dt);
        f = CamFilter_Step(self->fovFilter, *fov, dt);
        r = CamFilter_Step(self->rollFilter, *roll, dt);
        SFC_CALL(self, SFC_SLOT_CHECK_POS, int (*)(SimpleFollowCam *, Vec4 *, s32, s32))(self, &q, 1, 0);
        *pos = q;
        *look = l;
        *fov = f;
        *roll = r;
    }
}

/* 0x003029a0 (1288 B) vtable slot 12: the presets from file's
   "NumberOfPresets" and "Preset<n>" sections (the kind's suffix; their
   angles in degrees). 0 when it cannot be read or has none */
int SimpleFollowCam_Load(SimpleFollowCam *self, const char *file)
{
    ParameterBlock pb;
    char section[0x10];
    s32 count, n, i;

    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, file, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    ParameterBlock_SelectSection(&pb, "NumberOfPresets");
    ParameterBlock_GetInt(&pb, "NumberOfPresets", self->presetCount, &count);
    if (count < 1) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    if (count != self->presetCount) {
        self->presetCount = count;
        if (self->presets != NULL)
            Mem_Free(self->presets, kFile, 1184);
        n = self->presetCount * 0x90;
        self->presets = (FollowPreset *)Mem_AllocTemp(n, kFile, 1187);
        memset(self->presets, 0, n);
    }
    for (i = 0; i < self->presetCount; i++) {
        switch (self->presetKind) {
        case 0:
            snprintf(section, sizeof(section), "Preset%d", i + 1);
            break;
        case 1:
            snprintf(section, sizeof(section), "Preset%dh", i + 1);
            break;
        case 2:
            snprintf(section, sizeof(section), "Preset%dv", i + 1);
            break;
        default:
            snprintf(section, sizeof(section), "Preset%dq", i + 1);
            break;
        }
        if (!ParameterBlock_SelectSection(&pb, section))
            continue;
        ParameterBlock_GetInt(&pb, "ID", self->presets[i].id, &self->presets[i].id);
        ParameterBlock_GetString(&pb, "Name", section, self->presets[i].name, 0x20);
        if (ParameterBlock_GetFloat(&pb, "AngleY", self->presets[i].angleY,
                                    &self->presets[i].angleY))
            self->presets[i].angleY *= DEG_TO_RAD;
        if (ParameterBlock_GetFloat(&pb, "AngleX", self->presets[i].angleX,
                                    &self->presets[i].angleX))
            self->presets[i].angleX *= DEG_TO_RAD;
        ParameterBlock_GetFloat(&pb, "FollowingDistance", self->presets[i].followDist, &self->presets[i].followDist);
        ParameterBlock_GetFloat(&pb, "MinFollowingDistance", self->presets[i].minFollowDist, &self->presets[i].minFollowDist);
        ParameterBlock_GetFloat(&pb, "MaxFollowingDistance", self->presets[i].maxFollowDist, &self->presets[i].maxFollowDist);
        ParameterBlock_GetFloat(&pb, "FOV", self->presets[i].fov, &self->presets[i].fov);
        ParameterBlock_GetFloat(&pb, "MinFOV", self->presets[i].minFov, &self->presets[i].minFov);
        ParameterBlock_GetFloat(&pb, "MaxFOV", self->presets[i].maxFov, &self->presets[i].maxFov);
        ParameterBlock_GetFloat(&pb, "LookAheadDistance", self->presets[i].lookAhead, &self->presets[i].lookAhead);
        ParameterBlock_GetInt(&pb, "CycleThruThisPreset", self->presets[i].cycle, &self->presets[i].cycle);
        ParameterBlock_GetInt(&pb, "FilterThisPreset", self->presets[i].filter, &self->presets[i].filter);
        ParameterBlock_GetInt(&pb, "IsLookBackCam", self->presets[i].lookBack, &self->presets[i].lookBack);
        ParameterBlock_GetFloat(&pb, "CameraSwing", self->presets[i].cameraSwing, &self->presets[i].cameraSwing);
        ParameterBlock_GetFloat(&pb, "LookSwing", self->presets[i].lookSwing, &self->presets[i].lookSwing);
        ParameterBlock_GetVector(&pb, "LookFilters", &self->presets[i].lookFilters.x, &self->presets[i].lookFilters.x);
        ParameterBlock_GetVector(&pb, "PosFilters", &self->presets[i].posFilters.x, &self->presets[i].posFilters.x);
        ParameterBlock_GetFloat(&pb, "ReverseAngleXOffset", self->presets[i].revAngleX, &self->presets[i].revAngleX);
        ParameterBlock_GetFloat(&pb, "ReverseFollowingOffset", self->presets[i].revFollow, &self->presets[i].revFollow);
        ParameterBlock_GetFloat(&pb, "ReverseLookAheadOffset", self->presets[i].revLookAhead,
                                &self->presets[i].revLookAhead);
        ParameterBlock_GetFloat(&pb, "ForwardReverseSwitchSpeed", self->presets[i].switchSpeed,
                                &self->presets[i].switchSpeed);
    }
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* 0x00302eb0 (180 B) from's presets copied; the current index selected
   again as an id (as the original). 1 */
int SimpleFollowCam_Copy(SimpleFollowCam *self, const SimpleFollowCam *from)
{
    if (from->presetCount != self->presetCount) {
        self->presetCount = from->presetCount;
        if (self->presets != NULL)
            Mem_Free(self->presets, kFile, 1288);
        self->presets = (FollowPreset *)Mem_AllocTemp(self->presetCount * 0x90, kFile, 1290);
    }
    memcpy(self->presets, from->presets, self->presetCount * 0x90);
    SFC_CALL(self, SFC_SLOT_SELECT_PRESET, s32 (*)(SimpleFollowCam *, s32, s32, s32))(
        self, self->preset, 0, 0);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x0043cfc8 */
static const void *SimpleFollowCamera_typeinfo_bases[] = {   /* 0x0043cfd0 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleFollowCamera_typeinfo[2] = { "SimpleFollowCamera", SimpleFollowCamera_typeinfo_bases };  /* 0x0043cfe0 */
void *SimpleFollowCamera_vtable[] = {         /* 0x0045f8d0 */
    (void *)SimpleFollowCamera_typeinfo, 0, (void *)SimpleFollowCam_Enter, (void *)SimpleFollowCam_Leave,
    (void *)SimpleFollowCam_Input, (void *)SimpleFollowCam_GetView, (void *)SimpleFollowCam_Place,
    (void *)SimpleFollowCam_SelectPreset, (void *)SimpleFollowCam_NextPreset,
    (void *)SimpleFollowCam_PrevPreset, (void *)SimpleFollowCam_CheckPos,
    (void *)SimpleFollowCam_GroundOffset, (void *)SimpleFollowCam_UpdateAngles,
    (void *)SimpleFollowCam_GetLookAt, (void *)SimpleFollowCam_Load,
};
