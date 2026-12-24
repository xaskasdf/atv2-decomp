/* QuadzillaCameraHockey.cpp - curated reconstruction of TU
 * "QuadzillaCameraHockey.cpp" (0x337e60-0x338f5f, its name at 0x446800):
 * QuadzillaCameraHockey (vtable 0x460930 : CameraBehavior; see
 * curated/quadzilla_camera.h), hockey's camera: from one of two spots
 * at the rink's ends it looks at the mean of the puck and the quads (not
 * far below the puck's ground), its field of view widened until all of
 * them are in it, with a margin; position, look-at and field of view
 * eased by filters (Filters.h's). QuadzillaEventHockey.cpp ends before
 * it; QuadzillaMemoryCard.cpp follows at 0x338f60.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED                   /* the original's 16-byte aligned Vec4 (curated/collision_object.h) */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/quadzilla_vehicle.h"  /* QuadzillaVehicle.pos */
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/vec4_make.h"         /* the vector temporaries */
#include "curated/v4.h"

extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */

static const char kFile[] = "QuadzillaCameraHockey.cpp";
static const char kFiltersFile[] = "Filters.h";

#define HOCKEY_CAM_VTABLE       (QuadzillaHockeyCamera_vtable)
#define FLT_BIG                 3.4028235e38f
#define DEG_TO_RAD              0.01745329f
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */
#define EVENT_SCENE(e)          (*(u8 **)((u8 *)(e) + 0x3c))
#define EVENT_RACERS(e)         (*(u8 **)((u8 *)(e) + 0x40))    /* QuadzillaRacers */
#define RACERS_COUNT(r)         (*(s32 *)((r) + 0x88))
#define RACERS_VEHICLES(r)      (*(QuadzillaVehicle ***)((r) + 0x34))
#define SCENE_TERRAIN(s)        (*(struct Terrain **)((s) + 0x400))

/* the vector header (static initializer 0x00451300) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b83d0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b83e0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b83f0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8400 (not used) */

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

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* the angle between a and b (dot over the lengths; inlined) */
static inline float Hockey_Angle(const Vec4 *a, const Vec4 *b)
{
    float la = SQRTF(a->x * a->x + a->y * a->y + a->z * a->z);
    float lb = SQRTF(b->x * b->x + b->y * b->y + b->z * b->z);

    return FastAcos(VU0_DOT3(a, b) / (la * lb));
}

/* v / |v| as a temporary (a local normalized by VU0 RSQRT, then copied; inlined) */
struct Vec4NormR : Vec4 {
    Vec4NormR(const Vec4 &v)
    {
        Vec4 r;

        VU0_SET_DEFAULT(&r);
#ifdef __MWERKS__
        VU0_NORMALIZE(&r, &v);
#else
        Normalized(&r, &v);
#endif
        *(Vec4 *)this = r;
    }
};

/* a - b, w 1 (inlined) */
static inline Vec4 Sub3(const Vec4 *a, const Vec4 *b)
{
    Vec4 r;

    r.x = a->x - b->x;
    r.y = a->y - b->y;
    r.z = a->z - b->z;
    r.w = 1.0f;
    return r;
}

/* a filter at value, eased over time (its ctor, Filters.h's, inlined) */
#define CAMFILTER_NEW(dst, v_, t_, file_, line_)                              \
    do {                                                                      \
        CamFilter *f_ = (CamFilter *)Mem_New(0x14, (file_), (line_));         \
                                                                              \
        if (f_ != NULL) {                                                     \
            f_->value = (v_);                                                 \
            f_->time = (t_);                                                  \
            f_->max = FLT_BIG;                                                \
            f_->min = -FLT_BIG;                                               \
            f_->k = 1.0f;                                                     \
        }                                                                     \
        (dst) = f_;                                                           \
    } while (0)

/* three filters at v, eased over time (inlined twice) */
static inline CamFilter3 *CamFilter3_New(const Vec4 *v, float time, int line)
{
    CamFilter3 *t = (CamFilter3 *)Mem_New(0xc, kFile, line);

    if (t != NULL) {
        Vec4 c = *v;

        CAMFILTER_NEW(t->f[0], c.x, time, kFiltersFile, 154);
        CAMFILTER_NEW(t->f[1], c.y, time, kFiltersFile, 155);
        CAMFILTER_NEW(t->f[2], c.z, time, kFiltersFile, 156);
    }
    return t;
}

/* the three filters and their holder freed (its dtor, inlined twice) */
static inline void CamFilter3_Delete(CamFilter3 *t)
{
    if (t != NULL && t != NULL) {
        Mem_Delete(t->f[0]);
        Mem_Delete(t->f[1]);
        Mem_Delete(t->f[2]);
        Mem_Delete(t);
    }
}

/* f at v (FLT_MAX: kept), eased over time from here (inlined) */
static inline void CamFilter_Restart(CamFilter *f, float v, float time)
{
    if (v != FLT_BIG)
        f->value = v;
    f->time = time;
    f->k = 1.0f;
}

/* the three at p (inlined) */
static inline void CamFilter3_Restart(CamFilter3 *t, Vec4 v, float time)
{
    CamFilter_Restart(t->f[0], v.x, time);
    CamFilter_Restart(t->f[1], v.y, time);
    CamFilter_Restart(t->f[2], v.z, time);
}

/* f eased toward target over its time (inlined) */
static inline float CamFilter_Step(CamFilter *f, float target, float dt)
{
    float t = FMIN(dt, f->time);

    f->k = t / f->time;
    f->value = f->value + f->k * (target - f->value);
    return f->value;
}

/* the three eased toward p for dt, as a temporary (inlined) */
struct CamFilter3Stepped : Vec4 {
    CamFilter3Stepped(CamFilter3 *t, Vec4 v, float dt)
    {
        Vec4 r;

        VU0_SET_DEFAULT(&r);
        r.x = CamFilter_Step(t->f[0], v.x, dt);
        r.y = CamFilter_Step(t->f[1], v.y, dt);
        r.z = CamFilter_Step(t->f[2], v.z, dt);
        *(Vec4 *)this = r;
    }
};

/* 0x00337e60 (288 B) the two spots: (337.23, 140.85, 282.62) moving 10 in,
   11 .. 55 degrees; (315, 132, 380.5) moving 10 back, 15 .. 80 */
QuadzillaCameraHockey *QuadzillaCameraHockey_ctor(QuadzillaCameraHockey *self)
{
    s32 i;

    CameraBehavior_ctor(&self->base);
    self->base.vptr = HOCKEY_CAM_VTABLE;
    {
        __typeof__(&self->views[0]) v = &self->views[0];   /* the views' array constructed */

        do {
            Vec4_Default(&v->pos);
            v++;
        } while (v < &self->views[2]);
    }
    Vec4_Default(&self->rinkMin);
    Vec4_Default(&self->rinkMax);
    Vec4_Default(&self->center);
    self->puck = NULL;
    self->primed = 1;
    self->posFilters = NULL;
    self->lookFilters = NULL;
    self->fovFilter = NULL;
    {
        Vec4 t;

        t.x = 337.228f;
        t.y = 140.845f;
        t.z = 282.621f;
        t.w = 0.0f;
        self->views[0].pos = t;
    }
    self->views[0].dist = 10.0f;
    self->views[0].fovMin = 11.0f;
    self->views[0].fovMax = 55.0f;
    {
        Vec4 t;

        t.x = 315.0f;
        t.y = 132.0f;
        t.z = 380.5f;
        t.w = 0.0f;
        self->views[1].pos = t;
    }
    self->views[1].dist = -10.0f;
    self->views[1].fovMin = 15.0f;
    self->views[1].fovMax = 80.0f;
    self->view = 0;
    self->fov = 70.0f;
    return self;
}

/* 0x00337f80 (240 B) the filters */
QuadzillaCameraHockey *QuadzillaCameraHockey_dtor(QuadzillaCameraHockey *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = HOCKEY_CAM_VTABLE;
        CamFilter3_Delete(self->posFilters);
        CamFilter3_Delete(self->lookFilters);
        if (self->fovFilter != NULL)
            Mem_Delete(self->fovFilter);
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00338070 (816 B) the puck and the event's racers followed; the
   filters (the position's 0.3 s, the look-at's 0.1 s, the field of
   view's 0.3 s). 1 */
int QuadzillaCameraHockey_Init(QuadzillaCameraHockey *self, struct PhysicsRigidBody *puck,
                               void *event, const Vec4 *rinkMin, const Vec4 *rinkMax)
{
    Vec4 lo, hi;
    VEC4_COPY_SQD2(&lo, rinkMin, &hi, rinkMax);

    self->puck = puck;
    self->event = event;
    self->vehicles = RACERS_VEHICLES(EVENT_RACERS(self->event));
    self->rinkMin = lo;
    self->rinkMax = hi;
    self->posFilters = CamFilter3_New(&s_origin, 0.3f, 54);
    self->lookFilters = CamFilter3_New(&s_origin, 0.1f, 55);
    CAMFILTER_NEW(self->fovFilter, self->fov, 0.3f, kFile, 56);
    return 1;
}

/* 0x003383a0 (2432 B) vtable slot 3: the play's center (the puck and the
   quads averaged, lowered by 7 but not into the ground); the camera moved from its
   spot along the line to it; the field of view from the spot's least,
   a degree at a time until the puck and every quad are in it, plus 15,
   up to its most; eased (jumped to after Enter's arg 0) */
void QuadzillaCameraHockey_GetView(QuadzillaCameraHockey *self, s32 *lookSet, float dt,
                                   Vec4 *pos, Vec4 *lookAt, float *fov)
{
    static float s_margin;          /* 0x004b8410 (function-local, set once to 15) */
    static s8    s_marginSet;       /* 0x004615cc */
    HockeyView *v;
    Vec4 cam, puck, g, d, look, to;
    const Vec4 *p;
    float k, a;
    s32 i, n;

    Vec4_Default(&cam);
    Vec4_Default(&puck);
    SoultreeObject_GetPositionIn(self->puck->model, NULL, &puck);
    self->center = puck;
    for (i = 0; i < (n = RACERS_COUNT(EVENT_RACERS(self->event))); i++) {
        const Vec4 *vp = &self->vehicles[i]->pos;

        self->center.x += vp->x;
        self->center.y += vp->y;
        self->center.z += vp->z;
    }
    k = 1.0f / (float)(n + 1);
    self->center.x = self->center.x * k;
    self->center.y = self->center.y * k;
    self->center.z = self->center.z * k;
    g = self->center;
    Terrain_GetGround(SCENE_TERRAIN(EVENT_SCENE(self->event)), &g, NULL, 0, NULL);
    self->center.y = FMAX(g.y, self->center.y - 7.0f);
    v = &self->views[self->view];
    d = Vec4NormR(Vec4Diff(self->center, v->pos));
    cam = Vec4Sum(self->views[self->view].pos, Vec4Scaled(d, self->views[self->view].dist));
    Vec4_Default(&look);
    Vec4_Default(&to);
    look = Vec4NormR(Vec4Diff(self->center, cam));
    self->fov = self->views[self->view].fovMin;
    for (i = -1; i < RACERS_COUNT(EVENT_RACERS(self->event)); i++) {
        p = (i == -1) ? &puck : &self->vehicles[i]->pos;
        to = Vec4NormR(Vec4Diff(*p, cam));
        a = Hockey_Angle(&to, &look);
        while (a > self->fov * DEG_TO_RAD / 2.0f)
            self->fov += 1.0f;
    }
    if (!s_marginSet) {
        s_margin = 15.0f;
        s_marginSet = 1;
    }
    self->fov = FMIN(self->fov + s_margin, self->views[self->view].fovMax);
    if (self->primed != 0) {
        cam = CamFilter3Stepped(self->posFilters, cam, dt);
        self->center = CamFilter3Stepped(self->lookFilters, self->center, dt);
        self->fov = CamFilter_Step(self->fovFilter, self->fov, dt);
    } else {
        CamFilter3_Restart(self->posFilters, cam, 0.3f);
        CamFilter3_Restart(self->lookFilters, self->center, 0.3f);
        CamFilter_Restart(self->fovFilter, self->fov, 0.45f);
        self->primed = 1;
    }
    *lookSet = 1;
    if (pos != NULL)
        *pos = cam;
    if (lookAt != NULL)
        *lookAt = self->center;
    if (fov != NULL)
        *fov = self->fov;
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
}

/* 0x00338d20 (40 B) the other spot */
void QuadzillaCameraHockey_NextView(QuadzillaCameraHockey *self)
{
    if (++self->view >= 2)
        self->view = 0;
}

/* 0x00338d50 (520 B) vtable slot 0: the filters at the spot, the center
   and the field of view's middle (eased again); arg 0: they jump to the
   view at the next GetView */
void QuadzillaCameraHockey_Enter(QuadzillaCameraHockey *self, const CameraState *from, s32 arg)
{
    (void)from;
    if (self->posFilters != NULL)
        CamFilter3_Restart(self->posFilters, self->views[self->view].pos, 0.3f);
    if (self->lookFilters != NULL)
        CamFilter3_Restart(self->lookFilters, self->center, 0.3f);
    if (self->fovFilter != NULL)
        CamFilter_Restart(self->fovFilter,
                          (self->views[self->view].fovMin + self->views[self->view].fovMax) / 2.0f,
                          0.45f);
    self->primed = arg;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00446858 */
static const void *QuadzillaHockeyCamera_typeinfo_bases[] = { /* 0x00446860 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *QuadzillaHockeyCamera_typeinfo[2] = { "QuadzillaHockeyCamera", QuadzillaHockeyCamera_typeinfo_bases }; /* 0x00446870 */
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void *QuadzillaHockeyCamera_vtable[] = {      /* 0x00460930 */
    (void *)QuadzillaHockeyCamera_typeinfo, 0, (void *)QuadzillaCameraHockey_Enter,
    (void *)CameraBehavior_Leave, (void *)CameraBehavior_Update, (void *)QuadzillaCameraHockey_GetView,
};
