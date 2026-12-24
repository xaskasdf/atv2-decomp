/* FirstPersonCam.cpp - curated reconstruction of TU "FirstPersonCam.cpp"
 * (0x1afd70-0x1b0e0f, asserts at 0x4231f0): FirstPersonCamera (vtable
 * 0x454730 : CameraBehavior; see curated/camera_behavior.h), the rider's
 * view. SimpleCutSceneCamera.cpp ends before it; PSXRenderableObject.cpp
 * follows at 0x1b0e10.
 *
 * The camera sits at offset from the target's model (in the model's
 * frame, plus a random shake) and looks along the model's forward axis
 * turned about its up axis by yaw. While yaw is 0 the turn follows the
 * target's turning (mapped to at most pi/6 either way); TurnTo sets a
 * yaw it then moves to at yawRate a frame. Each direction component is
 * smoothed by its own filter. The settings per screen layout come from a
 * parameter file.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/camera_behavior.h"
#include "curated/vtables.h"
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498aa0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498ab0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498ac0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498ad0 (not used) */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

typedef struct ParameterBlock { u8 opaque[0x440]; } ParameterBlock;
extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* 0x00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* 0x00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern int   ParameterBlock_GetVector(ParameterBlock *pb, const char *key, const float *def,
                                      float *out);                              /* FUN_00142250 */

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern int   Vec4_RotateAbout(const Vec4 *axis, const Vec4 *v, Vec4 *out, float angle); /* 0x0012b550 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "FirstPersonCam.cpp";

#define FP_PI                   3.14159274f
#define FP_FLT_MAX              3.4028235e38f
/* the target's turning (PhysicsRigidBody +0x294) */
#define RB_TURN(rb)             (*(float *)((u8 *)(rb) + 0x294))

FPCamSetting *FPCamSetting_ctor(FPCamSetting *self);

/* a filter with time (inlined) */
static inline CamFilter *CamFilter_New(float time, s32 line)
{
    CamFilter *f = (CamFilter *)Mem_New(0x14, kFile, line);

    if (f != NULL) {
        f->value = 0.0f;
        f->time = time;
        f->max = FP_FLT_MAX;
        f->min = -FP_FLT_MAX;
        f->k = 1.0f;
    }
    return f;
}

/* a filter given its time (gain 1) unless the time is the "none" mark (inlined) */
static inline void CamFilter_SetTime(CamFilter *f, float time)
{
    if (time != FP_FLT_MAX) {
        f->time = time;
        f->k = 1.0f;
    }
}

/* f set to v unless v is the unset value (inlined) */
static inline void CamFilter_Take(CamFilter *f, float v)
{
    if (v != FP_FLT_MAX)
        f->value = v;
}

/* one filter step toward in (inlined) */
static inline float CamFilter_Step(CamFilter *f, float in, float dt)
{
    f->k = FMIN(dt, f->time) / f->time;
    f->value = f->value + f->k * (in - f->value);
    return f->value;
}

/* v from inLo .. inHi to outLo .. outHi, clamped to the latter (either
   way round) (inlined) */
static inline float Remap(float v, float inLo, float inHi, float outLo, float outHi)
{
    float v_;

    if (!(inHi == inLo)) {
        v_ = outLo + ((v - inLo) * (outHi - outLo)) / (inHi - inLo);
        if (!(outHi <= outLo)) {
            if (!(v_ <= outHi))
                v_ = outHi;
            else if (v_ < outLo)
                v_ = outLo;
        } else {
            if (v_ < outHi)
                v_ = outHi;
            else if (!(v_ <= outLo))
                v_ = outLo;
        }
        return v_;
    }
    return 0.0f;
}

/* x, y, z scaled to length 1, w kept (VU0) (inlined) */
static inline void Vec4_Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float inv = RSQRTF(1.0f, (v->x * v->x + v->y * v->y) + v->z * v->z);    /* rsqrt */

    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
#endif
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(r, a, b);
#else
    r->x = a->y * b->z - b->y * a->z;
    r->y = a->z * b->x - b->z * a->x;
    r->z = a->x * b->y - b->x * a->y;
    r->w = 0.0f;
#endif
}

/* 0x001afd70 (128 B) */
FirstPersonCamera *FirstPersonCamera_ctor(FirstPersonCamera *self)
{
    CameraBehavior_ctor(&self->base);
    self->base.vptr = FirstPersonCamera_vtable;
    VU0_SET_DEFAULT(&self->offset);   /* (vf0) */
    self->fov = 80.0f;
    self->target = NULL;
    self->node = NULL;
    self->shakePercentage = 0.0f;
    self->shakeMagnitude = 0.0f;
    self->filters[0] = NULL;
    self->filters[1] = NULL;
    self->filters[2] = NULL;
    self->reset = 0;
    self->settings = NULL;
    self->field_44 = 0;
    self->targetYaw = 0.0f;
    self->yaw = 0.0f;
    self->yawRate = 0.52359873f;                            /* pi/6 */
    return self;
}

/* 0x001afdf0 (188 B) the filters and settings freed */
FirstPersonCamera *FirstPersonCamera_dtor(FirstPersonCamera *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = FirstPersonCamera_vtable;
        if (self->filters[0] != NULL)
            Mem_Delete(self->filters[0]);
        if (self->filters[1] != NULL)
            Mem_Delete(self->filters[1]);
        if (self->filters[2] != NULL)
            Mem_Delete(self->filters[2]);
        if (self->settings != NULL && self->settings != NULL)  /* delete[] */
            Mem_FreeUntagged((u8 *)self->settings - 0x10);
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001afeb0 (396 B) the offset, field of view and filters (filterTime
   each); the settings copied from copyFrom, else read from config (0 when
   that fails) */
int FirstPersonCamera_Init(FirstPersonCamera *self, const Vec4 *offset, s32 field_44,
                           const char *config, FirstPersonCamera *copyFrom, float fov,
                           float filterTime)
{
    Vec4 off;
    VEC4_COPY_SQ(&off, offset);

    self->field_44 = field_44;
    self->fov = fov;
    self->offset = off;
    if (self->filters[0] == NULL)
        self->filters[0] = CamFilter_New(filterTime, 70);
    if (self->filters[1] == NULL)
        self->filters[1] = CamFilter_New(filterTime, 75);
    if (self->filters[2] == NULL)
        self->filters[2] = CamFilter_New(filterTime, 80);
    if (copyFrom != NULL) {
        FirstPersonCamera_CopySettings(self, copyFrom);
    } else {
        if (config != NULL && !FirstPersonCamera_LoadConfig(self, config))
            return 0;
    }
    return 1;
}

/* 0x001b0040 (8 B) */
void FirstPersonCamera_SetTarget(FirstPersonCamera *self, PhysicsRigidBody *target)
{
    self->target = target;
}

/* a direction turned out of a model's frame, as a temporary built in place */
struct Vec4ToWorld : V4 {
    Vec4ToWorld(SoultreeNode *m, const Vec4 *v) : V4(V4_UNSET) { SoultreeObject_DirToWorld(this, m, v); }
};

/* 0x001b0050 (1628 B) vtable slot 3: the view from the target's model
   (each pointer but lookSet may be NULL); a direction and up of its own
   (*lookSet 0) */
void FirstPersonCamera_GetView(FirstPersonCamera *self, s32 *lookSet, float dt, Vec4 *pos,
                               Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    V4 body, fwd, mup, d;
    SoultreeNode *node;
    float turn, climb, yaw, pitch;

    (void)lookAt;
    (void)roll;
    if (self->target != NULL) {
        node = self->target->model;
        turn = -RB_TURN(self->target);
        climb = -self->target->velocity.y;
    }
    if (self->node != NULL) {
        turn = 0.0f;
        node = self->node;
        climb = turn;
    }
    SoultreeObject_GetPositionIn(node, NULL, &body);
    SoultreeObject_GetAxesIn(node, NULL, &fwd, &mup);
    static float s_turnRange = 2.0f;                        /* 0x00498ae0, guarded */
    static float s_climbRange = 100.0f;                     /* 0x00498ae8, guarded */
    static float s_maxYaw = 0.52359873f;                     /* 0x00498af0, guarded */
    static float s_maxPitch = 0.52359873f;                   /* 0x00498af8, guarded */

    if (self->yaw == 0.0f) {
        yaw = Remap(turn, -s_turnRange, s_turnRange, s_maxYaw, -s_maxYaw);
        pitch = Remap(climb, -s_climbRange, s_climbRange, -s_maxPitch, s_maxPitch);
        (void)pitch;                                        /* (not used) */
        Vec4_RotateAbout(&mup, &fwd, &d, yaw);
    } else {
        if (self->yaw != self->targetYaw) {
            self->yaw = (self->yawRate > 0.0f) ? FMIN(*(volatile float *)&self->targetYaw, self->yaw + self->yawRate)
                                               : FMAX(*(volatile float *)&self->targetYaw, self->yaw + self->yawRate);
        }
        if (self->yaw != 0.0f)
            Vec4_RotateAbout(&mup, &fwd, &d, self->yaw);
        else
            d = fwd;
    }
    Vec4_Normalize3(&d);

    if (self->reset == 0) {
        d.x = CamFilter_Step(self->filters[0], d.x, dt);
        d.y = CamFilter_Step(self->filters[1], d.y, dt);
        d.z = CamFilter_Step(self->filters[2], d.z, dt);
    } else {
        CamFilter_Take(self->filters[0], d.x);
        CamFilter_Take(self->filters[1], d.y);
        CamFilter_Take(self->filters[2], d.z);
        self->reset = 0;
    }

    if (pos != NULL) {
        *(V4 *)pos = *(const V4 *)&body + Vec4ToWorld(node, &self->offset);
        FirstPersonCamera_AddShake(self, pos);
    }
    if (dir != NULL)
        *dir = d;
    if (up != NULL) {
        V4M side;

        side.SetCross(*(const V4 *)&d, *(const V4 *)&mup);
        *(V4 *)up = V4_Normalized(V4_Cross2(side, *(const V4 *)&d));
    }
    if (fov != NULL)
        *fov = self->fov;
    *lookSet = 0;
}

/* 0x001b06b0 (12 B) vtable slot 0 (Enter): the filters start over */
void FirstPersonCamera_Enter(FirstPersonCamera *self, const CameraState *from, s32 arg)
{
    (void)from;
    (void)arg;
    self->reset = 1;
}

/* 0x001b06c0 (284 B) the yaw to turn to; at once with snap. Otherwise a
   jump of more than 3pi/2 is ignored and the aim is clamped to
   -pi .. pi, yawRate turned toward it. */
void FirstPersonCamera_TurnTo(FirstPersonCamera *self, s32 snap, float angle)
{
    if (!(self->yaw == angle)) {
        if (snap != 0) {
            self->yaw = angle;
            self->targetYaw = angle;
            self->reset = 1;
            return;
        }
        if (!(FABSF(self->yaw - angle) <= 4.712389f))
            return;
        {
            float t;

            if (!(angle <= 0.0f))
                t = FMIN(angle, FP_PI);
            else
                t = FMAX(angle, -FP_PI);
            self->targetYaw = t;
        }
        self->yawRate = (self->targetYaw > self->yaw) ? FABSF(self->yawRate) : -FABSF(self->yawRate);
    }
}

/* 0x001b07e0 (372 B) pos moved along a random unit vector by
   shakeMagnitude x shakePercentage */
void FirstPersonCamera_AddShake(FirstPersonCamera *self, Vec4 *pos)
{
    Vec4 v;
    float r1, r2, r3;

    r1 = 4.65661287e-10f * (float)rand();                  /* rand / 2^31 */
    r2 = 4.65661287e-10f * (float)rand();
    r3 = 4.65661287e-10f * (float)rand();
    v.x = r1 - (1.0f - r1);
    v.y = r2 - (1.0f - r2);
    v.z = r3 - (1.0f - r3);
    v.w = 1.0f;
    Vec4_Normalize3(&v);
    Vec4Scaled s(Vec4Scaled(v, self->shakeMagnitude), self->shakePercentage);
    pos->x += s.x;
    pos->y += s.y;
    pos->z += s.z;
}

/* 0x001b0960 (296 B) the setting for the number of players (0 or less: 1,
   1: 2h, 2: 2v, 3 and more: 3): field of view, offset, the filter times
   given (not FLT_MAX), shake */
void FirstPersonCamera_SelectLayout(FirstPersonCamera *self, s32 players)
{
    s32 i;

    if (self->settings != NULL) {
        i = (players <= 0) ? 0 : (players < 2) ? 1 : (players < 3) ? 2 : 3;
        self->fov = self->settings[i].fov;
        self->offset = self->settings[i].offset;
        CamFilter_SetTime(self->filters[0], self->settings[i].lookFilter.x);
        CamFilter_SetTime(self->filters[1], self->settings[i].lookFilter.y);
        CamFilter_SetTime(self->filters[2], self->settings[i].lookFilter.z);
        self->shakePercentage = self->settings[i].shakePercentage;
        self->shakeMagnitude = self->settings[i].shakeMagnitude;
    }
}

/* 0x001b0a90 (560 B) the four layouts' settings from file (the current
   values the defaults; the look filters 0.1); 0 when it or a section is
   missing */
int FirstPersonCamera_LoadConfig(FirstPersonCamera *self, const char *file)
{
    ParameterBlock pb;
    char section[0x10];
    const char *layout;
    s32 i;
    s32 ok;

    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, file, 0)) {
        ok = 0;
        ParameterBlock_dtor(&pb, -1);
        return ok;
    }
    if (self->settings == NULL)
        self->settings = (FPCamSetting *)__construct_new_array(
            Mem_Alloc(4 * sizeof(FPCamSetting) + 0x10, kFile, 329), (void *)FPCamSetting_ctor,
            NULL, sizeof(FPCamSetting), 4);
    V4 def;
    for (i = 0; i < 4; i++) {
        if (i == 0)
            layout = "1";
        else if (i == 1)
            layout = "2h";
        else if (i == 2)
            layout = "2v";
        else
            layout = "3";
        snprintf(section, 0x10, "%sPlayer", layout);
        if (!ParameterBlock_SelectSection(&pb, section)) {
            ok = 0;
            ParameterBlock_dtor(&pb, -1);
            return ok;
        }
        ParameterBlock_GetFloat(&pb, "FOV", self->fov, &self->settings[i].fov);
        ParameterBlock_GetVector(&pb, "OffsetFromBodyPoint", &self->offset.x,
                                 &self->settings[i].offset.x);
        def = V4(0.1f, 0.1f, 0.1f, 0.1f);
        ParameterBlock_GetVector(&pb, "LookFilter", &def.x, &self->settings[i].lookFilter.x);
        ParameterBlock_GetFloat(&pb, "ShakeMagnitude", self->shakeMagnitude,
                                &self->settings[i].shakeMagnitude);
        ParameterBlock_GetFloat(&pb, "ShakePercentage", self->shakePercentage,
                                &self->settings[i].shakePercentage);
    }
    ok = 1;
    ParameterBlock_dtor(&pb, -1);
    return ok;
}

/* 0x001b0cc0 (24 B) */
FPCamSetting *FPCamSetting_ctor(FPCamSetting *self)
{
    VU0_SET_DEFAULT(&self->offset);   /* (vf0) */
    VU0_SET_DEFAULT(&self->lookFilter);   /* (vf0: constructed, not copied) */
    return self;
}

/* a layout's settings copied (the class's assignment, inlined) */
static inline void FPCamSetting_Copy(FPCamSetting *d, const FPCamSetting *s)
{
    d->fov = s->fov;
    d->offset = s->offset;
    d->lookFilter = s->lookFilter;
    d->shakePercentage = s->shakePercentage;
    d->shakeMagnitude = s->shakeMagnitude;
}

/* 0x001b0ce0 (300 B) from's four settings copied */
int FirstPersonCamera_CopySettings(FirstPersonCamera *self, FirstPersonCamera *from)
{
    if (self->settings == NULL)
        self->settings = (FPCamSetting *)__construct_new_array(
            Mem_Alloc(4 * sizeof(FPCamSetting) + 0x10, kFile, 368), (void *)FPCamSetting_ctor,
            NULL, sizeof(FPCamSetting), 4);
    FPCamSetting_Copy(&self->settings[0], &from->settings[0]);
    FPCamSetting_Copy(&self->settings[1], &from->settings[1]);
    FPCamSetting_Copy(&self->settings[2], &from->settings[2]);
    FPCamSetting_Copy(&self->settings[3], &from->settings[3]);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x004232b8 */
static const void *FirstPersonCamera_typeinfo_bases[] = {    /* 0x004232c0 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *FirstPersonCamera_typeinfo[2] = { "FirstPersonCamera", FirstPersonCamera_typeinfo_bases };   /* 0x004232d0 */
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void *FirstPersonCamera_vtable[] = {          /* 0x00454730 */
    (void *)FirstPersonCamera_typeinfo, 0, (void *)FirstPersonCamera_Enter, (void *)CameraBehavior_Leave,
    (void *)CameraBehavior_Update, (void *)FirstPersonCamera_GetView,
};
