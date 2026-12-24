/* IKChain.cpp - curated reconstruction of an assert-less TU (our name;
 * 0x2b7070-0x2b8e5f): IKChain (curated/ik_chain.h), a two-bone chain
 * bent to put its end on a target by the law of cosines - about a hinge
 * axis of the mid node (its rest angle in the plane across the axis kept
 * from the ctor), or freely in the bones' plane - the root then turned so
 * the end points at the target; Reach also gives the end the target's
 * orientation. With debug set each solve is timed (the profiler's "IK
 * Solution") and its errors printed on the debug console.
 * PSXScreenObjects.cpp ends before it; ColorMapper.cpp follows.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/ik_chain.h"
#include "curated/game.h"               /* Game (the console) */
#include "curated/debug_console.h"      /* DebugConsole_*, pageCount */
#include "curated/hires_meter.h"        /* g_profiler, HiResTimer */
#include "curated/psx_render.h"         /* g_gameConfig */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern float PolyCos(float x);                                                  /* 0x001ab0e0 */
extern float PolySin(float x);                                                  /* 0x001ab180 */
extern float FastAcosPrecise(float x);                                          /* 0x001ab720 */
extern void  SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode,
                                             s32 keep, s32 exact);              /* 0x00164f60 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_GetPosition(SoultreeObject *self, Vec4 *p);         /* 0x00165ad0 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_SetLocal(SoultreeObject *self, const Vec4 *m);      /* 0x00165c70 */
extern void  SoultreeObject_RotateCS(SoultreeObject *self, const Vec4 *axis, float c,
                                     float s);                                  /* 0x00165e60 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166510 */

#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define CONSOLE()               ((DebugConsole *)((Game *)g_gameConfig)->console)

/* the vector header (static initializer 0x0044fdf0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9070 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9080 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9090 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a90a0 (not used) */

/* the solvers' console pages and profiler timers (guarded statics) */

/* timer 0's counts now (inlined) */
static inline u32 Timer_Counts(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return c + n * 0xe100;
}

/* |v| (0 for a zero v; inlined) */
static inline float Vec4_Length(const Vec4 *v)
{
    float d = v->y * v->y + v->x * v->x + v->z * v->z;

    if (d == 0.0f)
        return 0.0f;
    return 1.0f / RSQRTF(1.0f, d);
}

/* v at length 1, its w kept (VU0 RSQRT; a zero v stays zero; inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = d > 0.0f ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = k * v->x;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* v at length 1 (s_origin for a zero v; inlined) */
static inline void Vec4_NormalizeOr0(Vec4 *v)
{
    float d = v->z * v->z + v->x * v->x + v->y * v->y;

    if (d == 0.0f) {
        *v = s_origin;
    } else {
        d = RSQRTF(1.0f, d);
        v->x *= d;
        v->y *= d;
        v->z *= d;
        v->w = 1.0f;
    }
}

/* a . b (xyz; inlined) */
static inline float Vec4_Dot(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return a->x * b->x + a->y * b->y + a->z * b->z;
#endif
}

/* a x b, w 0 (VU0 OPMULA/OPMSUB; inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS2(r, a, b);
#else
    Vec4 t;

    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    t.w = 0.0f;
    *r = t;
#endif
}

/* a - b, w 1 (inlined) */
static inline void Vec4_Sub(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
    r->x = a->x - b->x;
    r->y = a->y - b->y;
    r->z = a->z - b->z;
    r->w = 1.0f;
}

/* the profiler's "IK Solution" timer started: its page (the console's
   next, once) and timer (found or added, once) (inlined) */
/* name's timer on the console page pg, added when new (past 150, the last); it
   becomes the current one (inlined; Profiler_Section with a page) */
static inline s32 IK_Section(const char *name, s32 pg)
{
    HiResMeter *p = g_profiler;
    s32 i;

    for (i = 0; i < p->count; i++) {
        if (strcmp(p->timers[i].name, name) == 0) {
            p->current = i;
            return i;
        }
    }
    if (!(p->count < HIRES_TIMERS))
        return HIRES_TIMERS - 1;
    p->timers[i].page = pg;
    strncat(p->timers[p->count].name, name, 0x1f);
    p->current = p->count;
    p->count++;
    return p->count - 1;
}

static inline void IKChain_StartTimer(s32 *page, s32 *timer)
{
    if (*page < 0)
    {
        s32 n = CONSOLE()->pageCount++;

        *page = n;
    }
    if (*timer == -1)
        *timer = IK_Section("IK Solution", *page);
    {
        s32 n = *timer;
        HiResMeter *m = g_profiler;

        m->timers[n].start = (u64)Timer_Counts();
    }
}

/* the timer stopped: its calls and ms, this call's, the peak (inlined) */
static inline void IKChain_StopTimer(s32 timer)
{
    HiResMeter *p = g_profiler;
    u64 now = (u64)Timer_Counts();
    HiResTimer *t = &p->timers[timer];
    float ms = p->msPerCount * (float)(s64)(now - t->start);

    t->calls += 1.0f;
    t->ms += ms;
    t->callsThisTick += 1.0f;
    t->msThisTick += ms;
    *(float *)t->pad20 = ms;
    if (ms > t->peak || t->peak > 2000.0f)
        t->peak = ms;
}

/* |v| over x, y and z (x first), 0 for a zero v (inlined; the lengths below go
   through it, so its root is one inline deeper, as the original) */
static inline float IK_Len3(const V4 &v)
{
    float d = (v.x * v.x + v.y * v.y) + v.z * v.z;

    if (d == 0.0f)
        return 0.0f;
    return 1.0f / RSQRTF(1.0f, d);
}

/* |v| (inlined) */
static inline float V4_Len(const V4 &v)
{
    return IK_Len3(v);
}

/* sqrt(d) (inlined) */
static inline float IK_Root(float d)
{
    return 1.0f / RSQRTF(1.0f, d);
}

/* IK_Len3 with the root an inline of its own (for the product below: the
   root's slot order) */
static inline float V4_LenOf(const V4 &v)
{
    float d = (v.x * v.x + v.y * v.y) + v.z * v.z;

    if (d == 0.0f)
        return 0.0f;
    return IK_Root(d);
}

/* v at length 1 over x, y and z, the origin for a zero v; w untouched (inlined) */
static inline void V4_NormalizeOr0(V4 &v)
{
    float d = (v.x * v.x + v.y * v.y) + v.z * v.z;

    if (d == 0.0f) {
        *(Vec4 *)&v = s_origin;
    } else {
        float r = RSQRTF(1.0f, d);

        v.x *= r;
        v.y *= r;
        v.z *= r;
    }
}

/* |v| (inlined) */
static inline float V4_LenX(const V4 &v)
{
    return IK_Len3(v);
}

/* sin from cos (inlined) */
static inline float Sin_FromCos(float c)
{
    return SQRTF(1.0f - c * c);
}

/* a point / a direction in a node's frame, as temporaries built in place */
struct V4PointToLocal : V4 {
    V4PointToLocal(SoultreeNode *m, const Vec4 *p) : V4(V4_UNSET) { SoultreeObject_PointToLocal(this, m, p); }
};
struct V4DirToLocal : V4 {
    V4DirToLocal(SoultreeNode *m, const Vec4 *v) : V4(V4_UNSET) { SoultreeObject_DirToLocal(this, m, v); }
};

/* 0x002b7070 (2536 B) root, mid, end and the hinge axis (in mid's frame):
   the bones' lengths for the free solve; the bones in the plane across
   the axis (the root and the end in mid's frame less their parts along
   it, and the offset between those parts) for the hinged one, and their
   angle there now, signed by the axis */
IKChain *IKChain_ctor(IKChain *self, SoultreeNode *root, SoultreeNode *mid, SoultreeNode *end,
                      const Vec4 *axis)
{
    Vec4 ax;
    VEC4_COPY_SQD(&ax, axis);
    Vec4 p0;
    Vec4 p1;
    Vec4 p2;
    Vec4 l0;
    Vec4 l2;
    float a;
    float b2;
    float d0;
    float d2;
    float off;
    float len0;
    float len2;
    s32 s0;
    s32 s2;

    VU0_SET_DEFAULT(&self->midPos);
    VU0_SET_DEFAULT(&self->axis);
    self->root = root;
    self->mid = mid;
    self->end = end;
    VU0_SET_DEFAULT(&p0);
    VU0_SET_DEFAULT(&p1);
    VU0_SET_DEFAULT(&p2);
    SoultreeObject_GetPositionIn(self->root, NULL, &p0);
    SoultreeObject_GetPositionIn(self->mid, NULL, &p1);
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    SoultreeObject_GetPosition(self->mid, &self->midPos);
    self->axis = ax;

    /* the free solve's: a = |mid - end|, b = |root - mid| */
    a = V4_Len(*(const V4 *)&p1 - *(const V4 *)&p2);
    a *= a;
    b2 = V4_Len(*(const V4 *)&p0 - *(const V4 *)&p1);
    self->lenSum = a + b2 * b2;
    self->inv2ab = 1.0f / (2.0f * V4_LenOf(*(const V4 *)&p1 - *(const V4 *)&p2) *
                           V4_LenOf(*(const V4 *)&p0 - *(const V4 *)&p1));

    /* the hinged one's: in mid's frame, across the axis */
    *(V4 *)&l0 = V4PointToLocal(self->mid, &p0);
    *(V4 *)&l2 = V4PointToLocal(self->mid, &p2);
    V4 v0;
    d0 = FABSF(VU0_DOT3(&l0, &self->axis));
    if (VU0_DOT3(&l0, &self->axis) > 0.0f)
        v0 = *(const V4 *)&l0 - *(const V4 *)&self->axis * d0;
    else
        v0 = *(const V4 *)&l0 + *(const V4 *)&self->axis * d0;
    len0 = V4_LenX(v0);
    V4 v2;
    d2 = FABSF(VU0_DOT3(&l2, &self->axis));
    if (VU0_DOT3(&l2, &self->axis) > 0.0f)
        v2 = *(const V4 *)&l2 - *(const V4 *)&self->axis * d2;
    else
        v2 = *(const V4 *)&l2 + *(const V4 *)&self->axis * d2;
    len2 = V4_LenX(v2);
    s0 = VU0_DOT3(&l0, &self->axis) < 0.0f ? -1 : 1;
    s2 = VU0_DOT3(&l2, &self->axis) < 0.0f ? -1 : 1;
    off = (s0 != s2) ? d0 + d2 : d0 - d2;
    float len2sq = len2 * len2;
    self->hingeLenSum = len2sq + (len0 * len0 + off * off);
    self->hingeInv2ab = 1.0f / (2.0f * (len2 * len0));

    /* the angle now */
    V4_NormalizeOr0(v0);
    Vec4 e;
    *(V4 *)&e = *(const V4 *)&p1 - *(const V4 *)&p2;
    V4_Normalized(*(const V4 *)&e);             /* not used (as the original) */
    *(V4 *)&e = V4DirToLocal(self->mid, &e);
    V4_NormalizeOr0(v2);
    self->cosRest = VU0_DOT3(&v0, &e);
    v2 = -v2;
    self->cosRest = VU0_DOT3(&v0, &v2);
    self->sinRest = Sin_FromCos(self->cosRest);
    self->angleRest = FastAcosPrecise(self->cosRest);
    Vec4 cr;
    *(V4 *)&cr = V4_Cross2(v0, *(const V4 *)&e);
    if (VU0_DOT3(&self->axis, &cr) > 0.0f)
        self->angleRest = -self->angleRest;
    self->debug = 0;
    self->hinge = 1;
    return self;
}

static inline float DP_SqrtF(float x)
{
    return SQRTF(x);
}
static inline float DP_RSqrtF(float a, float b)
{
    return RSQRTF(a, b);
}

/* the axis rsqrt one or more inlines deeper (its slot after the aim's) */
static inline float IK_RSq1(float a, float b)
{
    return DP_RSqrtF(a, b);
}

/* a direction out of a node's frame, as a temporary built in place */
struct V4DirToWorld : V4 {
    V4DirToWorld(SoultreeNode *m, const Vec4 *v) : V4(V4_UNSET) { SoultreeObject_DirToWorld(this, m, v); }
};

/* |v| over x, y and z (inlined) */
static inline float IK_DistOf(const Vec4 &v)
{
    return DP_SqrtF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* |v|, x first (0 for a zero v; inlined) */
static inline float IK_LengthIn(const Vec4 *v)
{
    float d = v->x * v->x + v->y * v->y + v->z * v->z;

    if (d == 0.0f)
        return 0.0f;
    return 1.0f / RSQRTF(1.0f, d);
}

/* the same one inline deeper (its rsqrt slot after the target distance's) */
static inline float Vec4_LengthX(const Vec4 *v)
{
    return IK_LengthIn(v);
}

/* m as the turn of cosine cs and sine sn about the axis (x, y, z), at the
   origin (inlined; the axis and cs numbered in this order, after them the
   target distance's root, two inlines deep) */
static inline void IK_AxisCS(Vec4 *m, float x, float y, float z, float cs, float sn)
{
    float tt;
    float sx;
    float sy;
    float sz;
    float k;
    float t;

    k = IK_RSq1(1.0f, x * x + y * y + z * z);
    t = 1.0f - cs;
    x *= k;
    y *= k;
    z *= k;
    sx = sn * x;
    sy = sn * y;
    sz = sn * z;
    tt = t * x;
    m[0].x = cs + tt * x;
    m[0].y = sz + tt * y;
    m[0].z = tt * z - sy;
    m[0].w = 0.0f;
    tt = t * y;
    m[1].x = tt * x - sz;
    m[1].y = cs + tt * y;
    m[1].z = sx + tt * z;
    m[1].w = 0.0f;
    tt = t * z;
    m[2].x = sy + tt * x;
    m[2].y = tt * y - sx;
    m[2].z = cs + tt * z;
    m[2].w = 0.0f;
    m[3].x = 0.0f;
    m[3].y = 0.0f;
    m[3].z = 0.0f;
    m[3].w = 1.0f;
}

/* m as the turn by ang about the axis (x, y, z), at the origin (inlined) */
static inline void IK_AxisTurn(Vec4 *m, float x, float y, float z, float ang)
{
    float cs = PolyCos(ang);
    float sn = PolySin(ang);

    IK_AxisCS(m, x, y, z, cs, sn);
}

/* 0x002b7a60 (2544 B) the end put on target: hinged, mid's local matrix
   rebuilt - the rest angle plus the bend the target's distance asks for,
   about the axis, at mid's place; then the root aimed. Free chains go to
   SolveFree. Timed and printed with debug */
void IKChain_Solve(IKChain *self, const Vec4 *target)
{
    Vec4 t;
    VEC4_COPY_CTOR(&t, target);
    Vec4 p0;
    Vec4 d;
    Vec4 m[4];
    Vec4 ax;
    Vec4 p2;
    Vec4 e;
    Vec4 pm;
    float dist;
    float c;
    float s;
    float initial;
    float final;
    float current;
    float ang;

    if (self->hinge == 0) {
        IKChain_SolveFree(self, t);
        return;
    }
    static s32 s_hingePage = (s32)-1.0f;        /* 0x004a90b0 (guarded) */
    static s32 s_hingeTimer = (s32)-1.0f;       /* 0x004a90b8 (guarded) */
    if (self->debug)
        IKChain_StartTimer(&s_hingePage, &s_hingeTimer);
    VU0_SET_DEFAULT(&p0);
    SoultreeObject_GetPositionIn(self->root, NULL, &p0);
    VU0_SET_DEFAULT(&d);
    d = Vec4Diff(t, p0);
    dist = IK_DistOf(d);
    c = self->hingeInv2ab * (dist * dist - self->hingeLenSum);
    if (!(c <= 1.0f))
        c = 1.0f;
    else if (!(c >= -1.0f))
        c = -1.0f;
    ang = FastAcosPrecise(c);
    ang += self->angleRest;
    IK_AxisTurn(m, self->axis.x, self->axis.y, self->axis.z, ang);
    VEC3_SET(&m[3], self->midPos.x, self->midPos.y, self->midPos.z);
    SoultreeObject_SetLocal(self->mid, m);
    VU0_SET_DEFAULT(&ax);
    VU0_SET_DEFAULT(&p2);
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    VU0_SET_DEFAULT(&e);
    e = Vec4Diff(p2, p0);
    Vec4_Normalize(&e, &e);
    Vec4_Normalize(&d, &d);
    VU0_CROSS(&ax, &e, &d);
    Vec4_Normalize(&ax, &ax);
    ax = V4DirToLocal(self->root, &ax);
    c = Vec4_Dot(&e, &d);
    if (!(c * c < 1.0f))
        s = 0.0f;
    else
        s = SQRTF(1.0f - c * c);
    SoultreeObject_RotateCS(self->root, &ax, c, s);
    if (!self->debug)
        return;
    IKChain_StopTimer(s_hingeTimer);
    VU0_SET_DEFAULT(&pm);
    ax = V4DirToWorld(self->mid, &self->axis);
    SoultreeObject_GetPositionIn(self->mid, NULL, &pm);
    ax = Vec4Sum(pm, Vec4Scaled(ax, 3.0f));     /* the axis' tip (its drawing compiled out) */
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    e = Vec4Diff(p2, p0);
    initial = Vec4_LengthX(&e) - dist;
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    e = Vec4Diff(p2, p0);
    final = Vec4_LengthX(&e) - dist;
    current = IK_DistOf(Vec4Diff(p0, p2));
    DebugConsole_Title(CONSOLE(), s_hingePage, self->end->name);
    DebugConsole_Print(CONSOLE(), s_hingePage, "Initial Error %f", (double)initial);
    DebugConsole_Print(CONSOLE(), s_hingePage, "Final Error %f", (double)final);
    DebugConsole_Print(CONSOLE(), s_hingePage, "Target Distance  %f", (double)dist);
    DebugConsole_Print(CONSOLE(), s_hingePage, "Current Distance %f", (double)current);
    DebugConsole_Print(CONSOLE(), s_hingePage, "Distance Error   %f", (double)(dist - current));
}

/* |v| over x, y and z (inlined) */
static inline float IK_Dist(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* v at length 1 (x, y, z; s_origin for a zero v; inlined) */
static inline void IK_NormalizeOr0(Vec4 *v)
{
    float d = v->x * v->x + v->y * v->y + v->z * v->z;

    if (0.0f == d) {
        *v = s_origin;
    } else {
        d = RSQRTF(1.0f, d);
        v->x *= d;
        v->y *= d;
        v->z *= d;
    }
}

/* |v| (x, y and z; 0 for a zero v; inlined) */
static inline float IK_Length(const Vec4 *v)
{
    float len;
    float d = v->x * v->x + v->y * v->y + v->z * v->z;

    if (0.0f == d)
        len = 0.0f;
    else
        len = 1.0f / RSQRTF(1.0f, d);
    return len;
}

/* 0x002b8450 (2428 B) the end put on target freely: mid turned in the
   bones' plane from the angle there now to the one the target's distance
   asks for; then the root aimed. Timed and printed with debug */
void IKChain_SolveFree(IKChain *self, Vec4 t)
{
    static s32 s_freePage = (s32)-1.0f;         /* 0x004a90c0 (guard 0x00461524) */
    static s32 s_freeTimer = (s32)-1.0f;        /* 0x004a90c8 (guard 0x00461528) */
    Vec4 p0;
    Vec4 p1;
    Vec4 p2;
    Vec4 d;
    Vec4 u;
    Vec4 v;
    Vec4 un;
    Vec4 vn;
    Vec4 n;
    Vec4 e;
    float dist;
    float cWant;
    float sWant;
    float cNow;
    float sNow;
    float k;
    float c;
    float s;
    float ca;
    float sa;
    float initial;
    float final;

    if (self->debug)
        IKChain_StartTimer(&s_freePage, &s_freeTimer);
    VU0_SET_DEFAULT(&p0);
    VU0_SET_DEFAULT(&p1);
    VU0_SET_DEFAULT(&p2);
    SoultreeObject_GetPositionIn(self->root, NULL, &p0);
    SoultreeObject_GetPositionIn(self->mid, NULL, &p1);
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    VU0_SET_DEFAULT(&d);
    d = Vec4Diff(t, p0);
    dist = IK_Dist(&d);
    {
        float d2 = dist * dist;

        cWant = self->inv2ab * (self->lenSum - d2);
    }
    if (!(cWant <= 1.0f))
        cWant = 1.0f;
    else if (cWant < -1.0f)
        cWant = -1.0f;
    sWant = SQRTF(1.0f - cWant * cWant);
    u = Vec4Diff(p0, p1);
    v = Vec4Diff(p2, p1);
    VU0_SET_DEFAULT(&un);
    VU0_SET_DEFAULT(&vn);
    Vec4_Normalize(&un, &u);
    Vec4_Normalize(&vn, &v);
    cNow = VU0_DOT3(&un, &vn);
    sNow = SQRTF(1.0f - cNow * cNow);
    *(V4 *)&n = V4_Cross2(*(const V4 *)&un, *(const V4 *)&vn);
    k = n.x * n.x + n.y * n.y + n.z * n.z;
    if (0.0f == k) {
        n = s_origin;
    } else {
        float r = RSQRTF(1.0f, k);

        n.x *= r;
        n.y *= r;
        n.z *= r;
    }
    c = cNow * cWant + sNow * sWant;            /* cos(now - want) */
    s = SQRTF(1.0f - c * c);
    if (cNow < cWant)
        *(V4 *)&n = *(V4 *)&n * -1.0f;
    *(V4 *)&n = V4DirToLocal(self->mid, &n);
    SoultreeObject_RotateCS(self->mid, &n, c, s);

    /* the root turned so the end points at the target */
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    VU0_SET_DEFAULT(&e);
    e = Vec4Diff(p2, p0);
    Vec4_Normalize(&e, &e);
    Vec4_Normalize(&d, &d);
    VU0_CROSS(&n, &e, &d);
    Vec4_Normalize(&n, &n);
    *(V4 *)&n = V4DirToLocal(self->root, &n);
    ca = VU0_DOT3(&e, &d);
    sa = SQRTF(1.0f - ca * ca);
    SoultreeObject_RotateCS(self->root, &n, ca, sa);
    if (!self->debug)
        return;
    IKChain_StopTimer(s_freeTimer);
    e = Vec4Diff(p2, p0);
    initial = IK_Length(&e) - dist;
    SoultreeObject_GetPositionIn(self->end, NULL, &p2);
    e = Vec4Diff(p2, p0);
    final = IK_Length(&e) - dist;
    DebugConsole_Title(CONSOLE(), s_freePage, self->end->name);
    DebugConsole_Print(CONSOLE(), s_freePage, "Initial Error %f", (double)initial);
    DebugConsole_Print(CONSOLE(), s_freePage, "Final Error %f", (double)final);
}

/* 0x002b8dd0 (136 B) the end put on target's place and given its
   orientation */
void IKChain_Reach(IKChain *self, SoultreeNode *target)
{
    Vec4 p;

    VU0_SET_DEFAULT(&p);
    SoultreeObject_GetPositionIn(target, NULL, &p);
    IKChain_Solve(self, &p);
    Vec4 fwd;
    VU0_SET_DEFAULT(&fwd);
    Vec4 up;
    VU0_SET_DEFAULT(&up);

    SoultreeObject_GetAxesIn(target, NULL, &fwd, &up);
    SoultreeObject_SetOrientationIn(self->end, NULL, &fwd, &up, 0, 1, 0);
}
