/* QuadzillaCameraFirstPerson.cpp - curated reconstruction of TU
 * "QuadzillaCameraFirstPerson.cpp" (0x31f1a0-0x31fc7f, asserts at
 * 0x445160): QuadzillaCameraFirstPerson (vtable 0x460030 :
 * FirstPersonCamera; see curated/quadzilla_camera.h), the rider's view:
 * from the quad at its camera offset, turned into the steering and
 * rolled against it, from the rider's head while the rider is down, kept
 * above the ground and water. QuadzillaCameraWreck.cpp ends before it;
 * TireTrack.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_game.h"     /* the event */
#include "curated/fog.h"                /* Vec4_RotateAbout */
#include "curated/psx_render.h"         /* g_gameConfig, Mem_*, memset */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern float sqrtf(float x);                                                    /* VU0 rsqrt */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "QuadzillaCameraFirstPerson.cpp";

#define QFP_VTABLE              (QuadzillaFirstPersonCamera_vtable)
#define FLT_BIG                 3.4028235e38f
#define MIN(a, b)               FMIN(a, b)                          /* min.s */
#define MAX(a, b)               FMAX(a, b)                          /* max.s */
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define EVENT_LAYOUT()          (*(s32 *)((u8 *)GAME()->event + 0x88))
#define EVENT_REPLAY()          (*(s32 *)((u8 *)GAME()->event + 0x124))  /* the replay runs */
#define RIDER(v)                ((u8 *)(v)->rider)
#define RIDER_MODEL(v)          (*(SoultreeNode **)(RIDER(v) + 0x4))
#define RIDER_DOWN(v)           (*(s32 *)(*(u8 **)(RIDER(v) + 0x24c) + 0xd0))
#define RIDER_FIRST_PERSON(v)   (*(s32 *)(RIDER(v) + 0x4d0))    /* seen from inside */

/* the vector header (static initializer 0x00450b70) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7fc0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7fd0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7fe0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7ff0 (not used) */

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
    float k = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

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

/* f set to v unless v is the unset value (inlined) */
static inline void CamFilter_Take(CamFilter *f, float v)
{
    if (v != FLT_BIG)
        f->value = v;
}

/* f eased towards target for dt (inlined) */
static inline float CamFilter_Step(CamFilter *f, float target, float dt)
{
    float t = MIN(dt, f->time);

    f->k = t / f->time;
    f->value = f->value + f->k * (target - f->value);
    return f->value;
}

/* 0x0031f1a0 (96 B) */
QuadzillaCameraFirstPerson *QuadzillaCameraFirstPerson_ctor(QuadzillaCameraFirstPerson *self)
{
    FirstPersonCamera_ctor(&self->base);
    self->base.base.vptr = QFP_VTABLE;
    Vec4_Default(&self->offset);
    self->mode = QFP_MODE_QUAD;
    self->riderDown = 0;
    self->rollFilter = NULL;
    self->offset = s_origin;
    self->water = NULL;
    self->terrain = NULL;
    return self;
}

/* 0x0031f200 (112 B) */
QuadzillaCameraFirstPerson *QuadzillaCameraFirstPerson_dtor(QuadzillaCameraFirstPerson *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QFP_VTABLE;
        if (self->rollFilter != NULL)
            Mem_Delete(self->rollFilter);
        FirstPersonCamera_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0031f280 (180 B) FirstPersonCamera's with the presets of
   "FirstPersonCamPresets.pb" for the event's screen layout; the ground;
   the roll's filter (made once). 1 */
int QuadzillaCameraFirstPerson_Init(QuadzillaCameraFirstPerson *self, struct Terrain *terrain,
                                    const Vec4 *offset, FirstPersonCamera *copyFrom, float fov,
                                    float filterTime)
{
    Vec4 o;

    VEC4_COPY_SQ(&o, offset);
    CamFilter *f;

    FirstPersonCamera_Init(&self->base, &o, EVENT_LAYOUT(), "FirstPersonCamPresets.pb", copyFrom,
                           fov, filterTime);
    self->terrain = terrain;
    if (self->rollFilter == NULL) {
        f = (CamFilter *)Mem_New(0x14, kFile, 46);
        if (f != NULL) {
            f->value = 0.0f;
            f->time = 0.3f;
            f->max = FLT_BIG;
            f->min = -FLT_BIG;
            f->k = 1.0f;
        }
        self->rollFilter = f;
    }
    return 1;
}

/* 0x0031f340 (164 B) the quad: its body followed, its camera offset, its
   model and the rider's "Head" to look from */
void QuadzillaCameraFirstPerson_SetVehicle(QuadzillaCameraFirstPerson *self,
                                           struct QuadzillaVehicle *vehicle)
{
    self->vehicle = vehicle;
    FirstPersonCamera_SetTarget(&self->base, vehicle->base.base.body);
    self->offset = Vec4SumM(self->vehicle->cameraOffset, self->base.offset);
    self->quadModel = self->base.target->model;
    self->head = SoultreeObject_FindByName(RIDER_MODEL(self->vehicle), "Head");
    QuadzillaCameraFirstPerson_SetMode(self, self->mode);
}

/* 0x0031f3f0 (64 B) looked from the head (2) or the quad (1) */
void QuadzillaCameraFirstPerson_SetMode(QuadzillaCameraFirstPerson *self, s32 mode)
{
    self->mode = mode;
    switch (self->mode) {
    case QFP_MODE_QUAD:
        self->base.node = self->quadModel;
        break;
    case QFP_MODE_HEAD:
        self->base.node = self->head;
        break;
    }
}

/* a direction turned out of a model's frame, as a temporary built in place */
struct Vec4ToWorld : V4 {
    Vec4ToWorld(SoultreeNode *m, const Vec4 *v) : V4(V4_UNSET) { SoultreeObject_DirToWorld(this, m, v); }
};

/* 0x0031f430 (1620 B) vtable slot 3: the head's view while the rider is
   down, else the quad's (the quad's own frame in a replay); on the
   ground at speed it turns into the steering past a dead zone and rolls
   against it, else it turns toward targetYaw; the direction eased (or
   taken after Enter), the position at the offset (shaken, above the
   ground), the up square to it, the roll eased. No look-at (*lookSet 0) */
void QuadzillaCameraFirstPerson_GetView(QuadzillaCameraFirstPerson *self, s32 *lookSet, float dt,
                                        Vec4 *pos, Vec4 *lookAt, float *fov, Vec4 *dir,
                                        Vec4 *up, float *roll)
{
    FirstPersonCamera *fp = &self->base;
    Vec4 npos, ndir, nup, look;
    float rollTarget, rollOut, steer, a, yaw;

    (void)lookAt;
    Vec4_Default(&npos);
    Vec4_Default(&ndir);
    Vec4_Default(&nup);
    Vec4_Default(&look);
    rollTarget = 0.0f;
    if (self->riderDown != 0) {
        if (RIDER_DOWN(self->vehicle) == 0) {
            QuadzillaCameraFirstPerson_SetMode(self, QFP_MODE_QUAD);
            self->riderDown = 0;
        }
    } else if (RIDER_DOWN(self->vehicle) != 0) {
        QuadzillaCameraFirstPerson_SetMode(self, QFP_MODE_HEAD);
        self->riderDown = 1;
    }
    if (EVENT_REPLAY() != 0) {
        npos = self->vehicle->pos;
        ndir = self->vehicle->dir;
        nup = self->vehicle->up;
    } else {
        SoultreeObject_GetPositionIn(fp->node, NULL, &npos);
        SoultreeObject_GetAxesIn(fp->node, NULL, &ndir, &nup);
    }
    static float s_steerDead = 0.08f;    /* 0x004b8000 (function-local, set once to 0.08); gp-0x7940 */
    static float s_steerGain = 1.5f;    /* 0x004b8008 (function-local, set once to 1.5); gp-0x793c */
    static float s_rollGain = -0.075f;    /* 0x004b8010 (function-local, set once to -0.075); gp-0x7938 */
    if (self->mode == QFP_MODE_QUAD && self->vehicle->onGround != 0 &&
        !(FABSF(self->vehicle->base.base.steerAngle) <= s_steerDead) && 0.0f == fp->targetYaw) {
        steer = self->vehicle->base.base.steerAngle;
        if (!(steer <= s_steerDead)) {
            a = steer - s_steerDead;
            yaw = s_steerGain * a;
        } else {
            a = steer + s_steerDead;
            yaw = s_steerGain * a;
        }
        fp->yaw = yaw;
        Vec4_RotateAbout(&nup, &ndir, &look, yaw);
        rollTarget = fp->yaw * s_rollGain;
    } else {
        if (!(fp->yaw == fp->targetYaw)) {
            fp->yaw = (fp->yawRate > 0.0f) ? FMIN(*(volatile float *)&fp->targetYaw, fp->yaw + fp->yawRate) : FMAX(*(volatile float *)&fp->targetYaw, fp->yaw + fp->yawRate);
        }
        if (!(0.0f == fp->yaw))
            Vec4_RotateAbout(&nup, &ndir, &look, fp->yaw);
        else
            look = ndir;
    }
    rollOut = CamFilter_Step(self->rollFilter, rollTarget, dt);
    Normalized(&look, &look);
    if (fp->reset != 0) {
        CamFilter_Take(fp->filters[0], look.x);
        CamFilter_Take(fp->filters[1], look.y);
        CamFilter_Take(fp->filters[2], look.z);
        fp->reset = 0;
    } else {
        look.x = CamFilter_Step(fp->filters[0], look.x, dt);
        look.y = CamFilter_Step(fp->filters[1], look.y, dt);
        look.z = CamFilter_Step(fp->filters[2], look.z, dt);
    }
    if (pos != NULL) {
        if (self->mode == QFP_MODE_HEAD) {
            *pos = npos;
        } else {
            *(V4 *)pos = *(const V4 *)&npos + Vec4ToWorld(fp->node, &self->offset);
        }
        FirstPersonCamera_AddShake(fp, pos);
        QuadzillaCameraFirstPerson_KeepAbove(self, pos);
    }
    if (dir != NULL)
        *dir = look;
    if (up != NULL) {
        V4M side;

        side.SetCross(*(const V4 *)&look, *(const V4 *)&nup);
        *(V4 *)up = V4_Normalized(V4_Cross2(side, *(const V4 *)&look));
    }
    if (fov != NULL)
        *fov = fp->fov;
    if (roll != NULL)
        *roll = rollOut;
    *lookSet = 0;
}

/* 0x0031fa90 (36 B) vtable slot 0: the filters take the first direction
   unless arg; the rider seen from inside */
void QuadzillaCameraFirstPerson_Enter(QuadzillaCameraFirstPerson *self, const CameraState *from,
                                      s32 arg)
{
    (void)from;
    self->base.reset = !arg;
    RIDER_FIRST_PERSON(self->vehicle) = 1;
}

/* 0x0031fac0 (60 B) vtable slot 1: the rider seen from outside again */
void QuadzillaCameraFirstPerson_Leave(QuadzillaCameraFirstPerson *self, CameraState *state)
{
    memset(state, 0, 0x60);
    RIDER_FIRST_PERSON(self->vehicle) = 0;
}

/* 0x0031fb00 (188 B) pos at least 1.5 above the ground and water */
void QuadzillaCameraFirstPerson_KeepAbove(QuadzillaCameraFirstPerson *self, Vec4 *pos)
{
    Vec4 ground, water;

    ground = *pos;
    water = *pos;

    if (self->terrain != NULL)
        Terrain_GetGround(self->terrain, &ground, NULL, 0, NULL);
    if (self->water != NULL) {
        Water_GetHeight(self->water, &water, NULL, 0);
        ground.y = FMAX(water.y, ground.y);
    }
    pos->y = FMAX(pos->y, ground.y + 1.5f);
}

/* 0x0031fbc0 (188 B) the presets for screen layout (another layout's, or
   when force: copyFrom's, else the file's again) selected; the offset
   again */
void QuadzillaCameraFirstPerson_SetLayout(QuadzillaCameraFirstPerson *self, s32 layout,
                                          FirstPersonCamera *copyFrom, s32 force)
{
    if (self->base.field_44 != layout || force) {
        self->base.field_44 = layout;
        if (copyFrom != NULL)
        FirstPersonCamera_CopySettings(&self->base, copyFrom);
    else
        FirstPersonCamera_LoadConfig(&self->base, "FirstPersonCamPresets.pb");
    }
    FirstPersonCamera_SelectLayout(&self->base, layout);
    {
        Vec4 t;

        __typeof__(self->vehicle) h0 = self->vehicle;
        t.x = h0->cameraOffset.x + self->base.offset.x;
        t.y = h0->cameraOffset.y + self->base.offset.y;
        t.z = h0->cameraOffset.z + self->base.offset.z;
        t.w = 1.0f;
        self->offset = t;
    }
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x004451c0 */
static const void *FirstPersonCamera_typeinfo_bases[] = {    /* 0x004451e8 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *FirstPersonCamera_typeinfo[2] = { "FirstPersonCamera", FirstPersonCamera_typeinfo_bases };   /* 0x004451f8 */
static const void *QuadzillaFirstPersonCamera_typeinfo_bases[] = { /* 0x00445200 */
    (void *)CameraBehavior_typeinfo, 0, (void *)FirstPersonCamera_typeinfo, 0, 0, 0,
};
static const void *QuadzillaFirstPersonCamera_typeinfo[2] = { "QuadzillaFirstPersonCamera", QuadzillaFirstPersonCamera_typeinfo_bases }; /* 0x00445218 */
void CameraBehavior_Update(struct CameraBehavior *);
void *QuadzillaFirstPersonCamera_vtable[] = { /* 0x00460030 */
    (void *)QuadzillaFirstPersonCamera_typeinfo, 0, (void *)QuadzillaCameraFirstPerson_Enter,
    (void *)QuadzillaCameraFirstPerson_Leave, (void *)CameraBehavior_Update,
    (void *)QuadzillaCameraFirstPerson_GetView,
};
