/* AnimatedQuadVehicle.cpp - curated reconstruction of TU
 * "AnimatedQuadVehicle.cpp" (0x1d5120-0x1d83ff, asserts at 0x426710):
 * AnimatedQuadVehicle (vtable 0x4557f0 : QuadVehicle, see
 * curated/quad_vehicle.h) and the inline virtuals of the quad's two
 * interfaces, VehicleAIInterface and RaceStatusVehicleInterface, emitted
 * here. PSXInstanceMaster.cpp ends before it; ArcadeTireModel follows at
 * 0x1d8400.
 *
 * Init finds the model's bones (the handlebars, the wheels, the front
 * suspension's holders, arms, tie rods and shocks, the exhausts, the
 * swingarm and the rear axle) and the frames they turn in, then makes the
 * particle effects (unless three or more play): each rear tire's dust,
 * dirt chunks and spray, the wheels' and the body's water spray, the
 * splashes (with water) and the exhaust smoke (two pipes on three
 * models). AnimateQuad poses the bones from the physics each frame;
 * UpdateEffects places and starts the effects.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/quad_vehicle.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"
#include "curated/hires_meter.h"        /* g_profiler, Profiler_Section */
#include "curated/psx_render.h"         /* Mem_*, strcpy, g_gameConfig */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncat(char *dst, const char *src, u32 n);                        /* FUN_0036fdf8 */
extern "C" int   stricmp(const char *a, const char *b);                             /* FUN_0036f6b0 */
extern "C" u32   strlen(const char *s);                                             /* FUN_0036fb98 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */
extern float sqrtf(float x);                                                    /* sqrt.s, (VU0 RSQRT) */
extern float fabsf(float x);                                                    /* abs.s */
extern void  GameObject_DeactivateTree(GameObject *self);                       /* 0x00105dd0 */
extern void  GameObject_ActivateTree(GameObject *self);                         /* 0x00105e60 */
extern int   QuadVehicle_Render3D(QuadVehicle *self);                           /* 0x001dd430 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_GetLocalAxes(SoultreeNode *self, Vec4 *fwd, Vec4 *up); /* 0x00165330 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0: local */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_PositionIn(Vec4 *out, SoultreeNode *self, SoultreeNode *space); /* 0x00165b90 */
extern void  SoultreeObject_SetPositionIn(SoultreeNode *self, SoultreeNode *space,
                                          const Vec4 *p);                       /* 0x001658e0 */
extern void  SoultreeObject_SetOrientation(SoultreeNode *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_SetOrientationIn(SoultreeNode *self, SoultreeNode *space,
                                             const Vec4 *fwd, const Vec4 *up, s32 mode,
                                             s32 keep, s32 exact);              /* 0x00164f60 */
extern void  SoultreeObject_Rotate(SoultreeNode *self, const Vec4 *axis, float angle); /* 0x00165fc0 */
extern void  SoultreeObject_SetAxisAngleV(SoultreeNode *self, const Vec4 *axis, float angle); /* 0x001662b0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *p); /* 0x00166510 */
extern void  PolySinCosTan(float x, float *s, float *c, float *t);              /* 0x001ab580 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
struct QuadzillaCollisionSoundEmitter;
extern int   QuadzillaCollisionSoundEmitter_Splash(struct QuadzillaCollisionSoundEmitter *self,
                                                   float volume);  /* 0x002cdad0 */

static const char kFile[] = "AnimatedQuadVehicle.cpp";

#define AQV_VTABLE              (AnimatedQuadVehicle_vtable)
#define AQV_RACE_VTABLE         (AnimatedQuadVehicle_vtable_30)
#define AQV_AI_VTABLE           (AnimatedQuadVehicle_vtable_40)

#define PI                      3.1415927f
#define TWO_PI                  6.2831855f

/* the game settings (g_gameConfig +0x298) */
#define SETTINGS()              (*(u8 **)((u8 *)g_gameConfig + 0x298))
#define SETTINGS_MODE()         (*(s32 *)(SETTINGS() + 0x4))
#define SETTINGS_PLAYERS()      (*(s32 *)(SETTINGS() + 0x10))
#define SETTINGS_DIRT()         (*(u8 *)(SETTINGS() + 0x679))   /* the dirt effects */
/* the subclass's (QuadzillaVehicle) collision sound emitter, used here as
   the original */
#define QUADZILLA_SOUND(q)      (*(void **)((u8 *)(q) + 0x9d4))

#define PE_INIT(e, group) \
    (VIRTUAL_CALL(((GameObject *)(e)), vptr, PE_SLOT_INIT, ParticleEmitter *(*)(void *, Particles *, SoultreeNode *, const Vec4 *))((e), (group), NULL, NULL))
#define PE_START(e)             (BIT_OF((e)->flags, 0, 2) = 1)
#define PE_HALT(e)              (BIT_OF((e)->flags, 0, 2) = 0)


/* the vector header (static initializer) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2570 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a2580 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a2590 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a25a0 */

void  AnimatedQuadVehicle_ExhaustEffects(AnimatedQuadVehicle *self);
void  AnimatedQuadVehicle_BodySplash(AnimatedQuadVehicle *self, s32 i);
void  AnimatedQuadVehicle_RearWheelEffects(AnimatedQuadVehicle *self, SoultreeNode *node,
                                           s32 side, s32 tire);
void  AnimatedQuadVehicle_FrontWheelEffects(AnimatedQuadVehicle *self, SoultreeNode *node,
                                            s32 side, s32 tire);

/* a . b (VU0) (inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return b->x * a->x + a->y * b->y + a->z * b->z;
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

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = 1.0f / SQRTF(v->x * v->x + v->z * v->z + v->y * v->y);

    out->x = k * v->x;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* v in m's frame: its dot with each of m's rows, w 1 (VU0) (inlined) */
static inline void ToFrame(Vec4 *out, const Vec4 *m, const Vec4 *v)
{
    Vec4 r;

    r.x = Dot3(v, &m[0]);
    r.y = Dot3(v, &m[1]);
    r.z = Dot3(v, &m[2]);
    r.w = 1.0f;
    *out = r;
}

/* a Vec4 member's default, (0, 0, 0, 1) from vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a rotation (and position) from fwd (z) and up (y), as soultree.cpp's
   (mode 1: up made square to fwd, or fwd to up with keep 1) (inlined) */
static inline void BuildBasis(Vec4 *out, const Vec4 *fwd, const Vec4 *up, const Vec4 *pos, s32 mode,
                       s32 keep, s32 exact)
{
    Vec4 y, z, x, p;
    VEC4_COPY_CTOR3(&y, up, &z, fwd, &p, pos);

    if (mode == 0 && exact != 0) {
        Cross3(&x, &y, &z);
        y.w = 0.0f;
        z.w = 0.0f;
        p.w = 1.0f;
        out[0] = x;
        out[1] = y;
        out[2] = z;
        out[3] = p;
        return;
    }
    if (mode == 1) {
        Cross3(&x, &y, &z);
        if (keep == 1)
            Cross3(&y, &z, &x);
        else
            Cross3(&z, &x, &y);
    }
    Normalized(&y, &y);
    Normalized(&z, &z);
    Cross3(&x, &y, &z);
    y.w = 0.0f;
    z.w = 0.0f;
    p.w = 1.0f;
    out[0] = x;
    out[1] = y;
    out[2] = z;
    out[3] = p;
}

/* the last '.' of path, NULL with none (inlined) */
static inline char *Path_FindExtension(char *path)
{
    return strrchr(path, '.');
}

/* 0x001d5120 (240 B) */
AnimatedQuadVehicle *AnimatedQuadVehicle_ctor(AnimatedQuadVehicle *self, int active)
{
    QuadVehicle_ctor(&self->base, active);
    self->base.base.vptr = AQV_VTABLE;
    self->base.raceVptr = AQV_RACE_VTABLE;
    self->base.aiVptr = AQV_AI_VTABLE;
    Vec4_Default(&self->holderUpL);
    Vec4_Default(&self->holderUpR);
    Vec4_Default(&self->wheelFR);
    Vec4_Default(&self->wheelFL);
    Vec4_Default(&self->wheelRR);
    Vec4_Default(&self->wheelRL);
    Vec4_Default(&self->handlebarsUp);
    self->lastTime = 0.0f;
    self->dust[0] = NULL;
    self->dust[1] = NULL;
    self->chunks[0] = NULL;
    self->chunks[1] = NULL;
    self->dirtSpray[0] = NULL;
    self->dirtSpray[1] = NULL;
    self->exhaust[0] = NULL;
    self->exhaust[1] = NULL;
    self->smoke[0] = NULL;
    self->smoke[1] = NULL;
    self->field_658 = 0;
    self->time = 0.0f;
    self->field_660 = 0;
    self->field_664 = 0;
    self->effects = NULL;
    self->particles = NULL;
    self->puffArmed = 1;
    self->waterSpray[0] = NULL;
    self->waterSpray[1] = NULL;
    self->waterSpray[2] = NULL;
    self->waterSpray[3] = NULL;
    self->waterSpray[4] = NULL;
    self->splash[0] = NULL;
    self->splash[1] = NULL;
    self->inWater = 1;
    return self;
}

/* 0x001d5210 (128 B) vtable slot 0 */
AnimatedQuadVehicle *AnimatedQuadVehicle_dtor(AnimatedQuadVehicle *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = AQV_VTABLE;
        self->base.raceVptr = AQV_RACE_VTABLE;
        self->base.aiVptr = AQV_AI_VTABLE;
        QuadVehicle_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a node's position / a point in a node's frame, as temporaries */
struct AQ_PosIn : Vec4 {
    AQ_PosIn(SoultreeNode *n) { SoultreeObject_PositionIn(this, n, NULL); }
};
struct AQ_PointToWorld : Vec4 {
    AQ_PointToWorld(SoultreeNode *n, const Vec4 &p) { SoultreeObject_PointToWorld(this, n, &p); }
};
/* a . b (x, y, z), the operands temporaries (VU0; inlined) */
static inline float AQ_Dot(const Vec4 &a, const Vec4 &b)
{
    return VU0_DOT3(&a, &b);
}
struct AQ_DirToWorld : Vec4 {
    AQ_DirToWorld(SoultreeNode *n, const Vec4 &v) { SoultreeObject_DirToWorld(this, n, &v); }
};
struct AQ_PosInM : Vec4 {
    AQ_PosInM(SoultreeNode *n, SoultreeNode *in) { SoultreeObject_PositionIn(this, n, in); }
};
/* a node's position in its own frame, as a temporary */
struct AQ_PosInOwn : Vec4 {
    AQ_PosInOwn(SoultreeNode *n) { SoultreeObject_PositionIn(this, n, n); }
};
/* m * v (a point), by value; v in m's frame (rows 0-2) (VU0; inlined).
   The original's helper took (out, matrix, vector), the order of
   sceVu0ApplyMatrix, and its two inputs were CALLS (its classes' accessors
   or conversions, here AQ_Ptr): an inline's argument that is a call gets a
   parameter object, created after the asm's operand temporaries and
   assigned last argument first. That loads the vector's address before
   the matrix's and colours the output's pointer before both */
static inline const Vec4 *AQ_Ptr(const Vec4 *p)
{
    return p;
}
static inline void AQ_ApplyMatrix(Vec4 *out, const Vec4 *m, const Vec4 *v)
{
    VU0_TRANSFORM(out, v, m);
}
static inline V4 AQ_Transform(const Vec4 *m, const Vec4 &v)
{
    V4 r;

    AQ_ApplyMatrix(&r, AQ_Ptr(m), AQ_Ptr(&v));
    return r;
}
static inline void AQ_ToFrame(Vec4 *out, const Vec4 *m, Vec4 v)
{
    Vec4 r;

    Vec4_Default(&r);
    VU0_TOLOCALDIR(&r, &v, m);
    *out = r;
}
/* -v (x, y, z; w 1), as a temporary */
struct AQ_Neg : Vec4 {
    AQ_Neg(const Vec4 &v) { VEC4_SET(this, -v.x, -v.y, -v.z, 1.0f); }
};
/* v / |v|, as a temporary (normalised into a local, copied) */
struct AQ_Normalized : Vec4 {
    AQ_Normalized(const Vec4 &v)
    {
        Vec4 r;

        Vec4_Default(&r);
        VU0_NORMALIZE(&r, &v);
        *(Vec4 *)this = r;
    }
};
/* v += d (x, y, z), d a temporary (inlined) */
static inline void AQ_AddTo(Vec4 *v, const Vec4 &d)
{
    v->x = v->x + d.x;
    v->y = v->y + d.y;
    v->z = v->z + d.z;
}
struct AQ_PointToLocal : Vec4 {
    AQ_PointToLocal(SoultreeNode *n, const Vec4 &p) { SoultreeObject_PointToLocal(this, n, &p); }
};

/* out = v / |v| and out = a x b, the operands temporaries (VU0; inlined) */
static inline void AQ_Normalize(Vec4 *out, const Vec4 &v)
{
    VU0_NORMALIZE(out, &v);
}
static inline void AQ_Cross(Vec4 *out, const Vec4 &a, const Vec4 &b)
{
    VU0_CROSS(out, &a, &b);
}

/* the rotation [up x fwd, up, fwd] at pos (mode 1: made square, keep 1: fwd
   stays): x (the cross, constructed in place), fwd and up taken by value (VU0) */
static inline void AQ_BasisV(Vec4 *out, V4 x, Vec4 fwd, Vec4 up, const Vec4 *pos, s32 mode, s32 keep)
{
    VU0_BASIS(out, &x, &up, &fwd, pos, mode, keep);
}

/* the same at the origin (0, 0, 0, 0) (inlined) */
/* the rotation [up x fwd, up, fwd] at pos (mode 1 squares them first, keep 1 keeping fwd):
   the matrix class's builder, inlined */
/* VU0_BASIS with its operands listed keep, y, z, out, pos, mode, x: the register
   choice of the original here (keep a3, y a2, z a1, out a0) */
#define VU0_BASIS_K(out, x, y, z, pos, mode, keep) \
    __asm__ __volatile__( \
    "lqc2 $vf1, 0(%6)\n" \
    "lqc2 $vf2, 0(%2)\n" \
    "lqc2 $vf3, 0(%3)\n" \
    "lqc2 $vf4, 0(%5)\n" \
    "addi $9, $0, 1\n" \
    "addi $8, $0, 2\n" \
    "bne %0, $9, vu0_basis_k_norm\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf2, $vf3\n" \
    "vopmsub.xyz $vf5, $vf3, $vf2\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "bne %1, $9, vu0_basis_k_keep\n" \
    "nop\n" \
    "vopmula.xyz $ACC, $vf3, $vf5\n" \
    "vopmsub.xyz $vf2, $vf5, $vf3\n" \
    "vsub.w $vf2, $vf2, $vf2\n" \
    "b vu0_basis_k_norm\n" \
    "nop\n" \
    "vu0_basis_k_keep:\n" \
    "vopmula.xyz $ACC, $vf5, $vf2\n" \
    "vopmsub.xyz $vf3, $vf2, $vf5\n" \
    "vsub.w $vf3, $vf3, $vf3\n" \
    "b vu0_basis_k_norm\n" \
    "nop\n" \
    "vu0_basis_k_norm:\n" \
    "vmul.xyz $vf5, $vf2, $vf2\n" \
    "vaddy.x $vf5, $vf5, $vf5y\n" \
    "vaddz.x $vf5, $vf5, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vsub.wxyz $vf6, $vf0, $vf0\n" \
    "vaddw.wxyz $vf6, $vf6, $vf2w\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf6, $vf2, $Q\n" \
    "vmul.xyz $vf5, $vf3, $vf3\n" \
    "vaddy.x $vf5, $vf5, $vf5y\n" \
    "vaddz.x $vf5, $vf5, $vf5z\n" \
    "vrsqrt $Q, $vf0w, $vf5x\n" \
    "vsub.wxyz $vf7, $vf0, $vf0\n" \
    "vaddw.wxyz $vf7, $vf7, $vf3w\n" \
    "vwaitq\n" \
    "vmulq.xyz $vf7, $vf3, $Q\n" \
    "vopmula.xyz $ACC, $vf6, $vf7\n" \
    "vopmsub.xyz $vf5, $vf7, $vf6\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "vsub.w $vf5, $vf5, $vf5\n" \
    "vsub.w $vf6, $vf6, $vf6\n" \
    "vsub.w $vf7, $vf7, $vf7\n" \
    "vsub.w $vf4, $vf4, $vf4\n" \
    "vadd.w $vf4, $vf4, $vf0\n" \
    "sqc2 $vf5, 0(%4)\n" \
    "sqc2 $vf6, 16(%4)\n" \
    "sqc2 $vf7, 32(%4)\n" \
    "sqc2 $vf4, 48(%4)\n" \
    : : "r"(mode), "r"(keep), "r"(y), "r"(z), "r"(out), "r"(pos), "r"(x) : "$8", "$9", "memory")

static inline void AQ_MatBasis(Vec4 *m, const Vec4 &pos, const Vec4 *look, const Vec4 *up, s32 mode, s32 keep)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *look;
    y = *up;
    VU0_BASIS_K(m, &x, &y, &z, &pos, mode, keep);
}

static inline void AQ_Basis(Vec4 *out, const Vec4 &fwd, const Vec4 &up, s32 mode, s32 keep)
{
    AQ_MatBasis(out, Vec4Make(0.0f, 0.0f, 0.0f, 0.0f), &fwd, &up, mode, keep);
}

/* 0x001d5290 (4192 B) the quad (QuadVehicle_Init), its bones and their
   frames, put on the ground; then, unless three or more play (in any
   mode but 9), the effects under a GameObject of their own: the
   particles (particles, else made with texture for viewport), the
   splashes (with water), the wheels' and body's water spray, each rear
   tire's dust, dirt chunks and spray, and the exhaust smoke (a second
   pipe on quad\atv10, atv21 and atv07) */
AnimatedQuadVehicle *AnimatedQuadVehicle_Init(AnimatedQuadVehicle *self, const char *name,
                                              const Vec4 *pos, const Vec4 *dir,
                                              const Vec4 *vel, const Vec4 *spin,
                                              struct Terrain *terrain, struct Water *water,
                                              SoultreeNode *model,
                                              QuadzillaParticleManager *particles,
                                              const char *texture, s32 viewport)
{
    Vec4 p = *pos, d = *dir, v = *vel, s = *spin;
    Vec4 axisL, axisR, axisS;
    GameObject *g;
    QuadzillaParticleManager *m;
    void *e;
    char buf[0x80];
    char *ext;
    s32 i;

    QuadVehicle_Init(&self->base, name, &p, &d, &v, &s, terrain, water, model);

    /* the handlebars turn about their own up */
    self->handlebars = SoultreeObject_FindByName(self->base.body->model, "handlebars");
    SoultreeObject_GetLocalAxes(self->handlebars, NULL, &self->handlebarsUp);
    AQ_Basis(self->handlebarsBasis, s_axisZ, self->handlebarsUp, 1, 0);

    /* the left front: the steering axis across the tie rod */
    self->wheels[0] = SoultreeObject_FindByName(self->base.body->model, "wheelfrontleft");
    self->wheels[1] = SoultreeObject_FindByName(self->base.body->model, "wheelfrontright");
    self->wheels[2] = SoultreeObject_FindByName(self->base.body->model, "wheelrearleft");
    self->wheels[3] = SoultreeObject_FindByName(self->base.body->model, "wheelrearright");
    self->holderL = SoultreeObject_FindByName(self->base.body->model, "wheelholderleft");
    self->armTopL = SoultreeObject_FindByName(self->base.body->model, "armtopleft");
    self->armBottomL = SoultreeObject_FindByName(self->base.body->model, "armbottomleft");
    self->tierodL = SoultreeObject_FindByName(self->base.body->model, "tierodleft");
    self->shockTopL = SoultreeObject_FindByName(self->base.body->model, "shocktopleft");
    self->shockBottomL = SoultreeObject_FindByName(self->base.body->model, "shockbottomleft");
    SoultreeObject_GetAxesIn(self->holderL, NULL, NULL, &self->holderUpL);
    Vec4_Default(&axisL);
    AQ_Normalize(&axisL, Vec4Diff(AQ_PosIn(self->tierodL), AQ_PosIn(self->holderL)));
    AQ_Cross(&axisL, Vec4Make(0.0f, 0.0f, 1.0f, 1.0f), axisL);
    AQ_Basis(self->holderBasisL, s_axisZ, axisL, 0, 1);
    SoultreeObject_GetPositionIn(self->wheels[0], NULL, &self->wheelFL);
    self->wheelFL = AQ_PointToLocal(self->holderL, self->wheelFL);

    /* the right front (mirrored) */
    self->holderR = SoultreeObject_FindByName(self->base.body->model, "wheelholderRight");
    self->armTopR = SoultreeObject_FindByName(self->base.body->model, "armtopRight");
    self->armBottomR = SoultreeObject_FindByName(self->base.body->model, "armbottomRight");
    self->tierodR = SoultreeObject_FindByName(self->base.body->model, "tierodRight");
    self->shockTopR = SoultreeObject_FindByName(self->base.body->model, "shocktopRight");
    self->shockBottomR = SoultreeObject_FindByName(self->base.body->model, "shockbottomRight");
    self->exhaust[0] = SoultreeObject_FindByName(self->base.body->model, "exhaust1");
    self->exhaust[1] = SoultreeObject_FindByName(self->base.body->model, "exhaust2");
    SoultreeObject_GetAxesIn(self->holderR, NULL, NULL, &self->holderUpR);
    Vec4_Default(&axisR);
    AQ_Normalize(&axisR, Vec4Diff(AQ_PosIn(self->holderR), AQ_PosIn(self->tierodR)));
    AQ_Cross(&axisR, Vec4Make(0.0f, 0.0f, 1.0f, 1.0f), axisR);
    AQ_Basis(self->holderBasisR, s_axisZ, axisR, 0, 1);
    SoultreeObject_GetPositionIn(self->wheels[1], NULL, &self->wheelFR);
    self->wheelFR = AQ_PointToLocal(self->holderR, self->wheelFR);

    /* the rear: the swingarm from the axle */
    self->swingarm = SoultreeObject_FindByName(self->base.body->model, "swingarm");
    self->rearAxle = SoultreeObject_FindByName(self->base.body->model, "rearaxle");
    Vec4_Default(&axisS);
    AQ_Normalize(&axisS, Vec4Diff(AQ_PosIn(self->swingarm), AQ_PosIn(self->rearAxle)));
    AQ_Basis(self->swingarmBasis, axisS, s_axisY, 1, 1);
    SoultreeObject_GetPositionIn(self->wheels[2], NULL, &self->wheelRL);
    SoultreeObject_GetPositionIn(self->wheels[3], NULL, &self->wheelRR);
    self->wheelRL = AQ_PointToLocal(self->rearAxle, self->wheelRL);
    self->wheelRR = AQ_PointToLocal(self->rearAxle, self->wheelRR);
    QuadVehicle_Place(&self->base, NULL, NULL, NULL);

    /* the effects */
    if (!(!(SETTINGS_PLAYERS() < 3) && SETTINGS_MODE() != 9)) {
        g = (GameObject *)Mem_New(sizeof(GameObject), kFile, 178);
        if (g != NULL)
            g = (GameObject *)GameObject_ctor(g, 1);
        self->effects = g;
        if (particles != NULL) {
            self->particles = particles;
        } else {
            m = (QuadzillaParticleManager *)Mem_New(sizeof(QuadzillaParticleManager), kFile, 184);
            if (m != NULL)
                m = (QuadzillaParticleManager *)QuadzillaParticleManager_ctor(m, 1);
            self->particles = m;
            if (!QuadzillaParticleManager_Init(self->particles, texture, 600, viewport)) {
                VIRTUAL_CALL(self->particles, base.base.vptr, 0x10, void (*)(void *))(self->particles);
                self->particles = NULL;
            }
            GameObject_AddChild(self->effects, (GameObject *)self->particles, (u32)-1);
        }
        if (self->particles != NULL) {
            if (water != NULL) {
                for (i = 0; i < 2;) {
                    e = Mem_New(sizeof(QuadWaterSplashParticleEmitter), kFile, 210);
                    if (e != NULL)
                        e = (void *)QuadWaterSplashParticleEmitter_ctor((QuadWaterSplashParticleEmitter *)e, 1);
                    self->splash[i] = (QuadWaterSplashParticleEmitter *)e;
                    PE_INIT(self->splash[i], &self->particles->base);
                    if (self->splash[i] != NULL)
                        GameObject_AddChild(self->effects, &self->splash[i]->base.base, (u32)-1);
                    PE_START(&self->splash[i++]->base);
                }
            }
            for (i = 0; i < 4; i++) {
                e = Mem_New(sizeof(QuadWaterSprayParticleEmitter), kFile, 223);
                if (e != NULL)
                    e = (void *)QuadWaterSprayParticleEmitter_ctor((QuadWaterSprayParticleEmitter *)e, 1);
                self->waterSpray[i] = (QuadWaterSprayParticleEmitter *)e;
                PE_INIT(self->waterSpray[i], &self->particles->base);
                if (self->waterSpray[i] != NULL)
                    GameObject_AddChild(self->effects, &self->waterSpray[i]->base.base, (u32)-1);
            }
            e = Mem_New(sizeof(QuadWaterSprayParticleEmitter), kFile, 231);
            if (e != NULL)
                e = (void *)QuadWaterSprayParticleEmitter_ctor((QuadWaterSprayParticleEmitter *)e, 1);
            self->waterSpray[4] = (QuadWaterSprayParticleEmitter *)e;
            PE_INIT(self->waterSpray[4], &self->particles->base);
            if (self->waterSpray[4] != NULL)
                GameObject_AddChild(self->effects, &self->waterSpray[4]->base.base, (u32)-1);

            /* the rear tires' dust, chunks and spray (the second of each a copy;
               Init's results kept unchecked, as the original) */
            e = Mem_New(sizeof(QuadRearTireDustParticleEmitter), kFile, 238);
            self->dust[0] = QuadRearTireDustParticleEmitter_Init(
                (e != NULL) ? QuadRearTireDustParticleEmitter_ctor((QuadRearTireDustParticleEmitter *)e, 1) :
                              (QuadRearTireDustParticleEmitter *)e,
                &self->particles->base, NULL, NULL, NULL);
            e = Mem_New(sizeof(QuadRearTireDustParticleEmitter), kFile, 239);
            if (e != NULL)
                e = (void *)QuadRearTireDustParticleEmitter_ctor((QuadRearTireDustParticleEmitter *)e, 1);
            self->dust[1] = (QuadRearTireDustParticleEmitter *)e;
            QuadRearTireDustParticleEmitter_Copy(self->dust[1], self->dust[0], 0);
            e = Mem_New(sizeof(QuadDirtParticleEmitter), kFile, 242);
            if (e != NULL)
                e = (void *)QuadDirtChunkParticleEmitter_ctor((QuadDirtParticleEmitter *)e, 1);
            self->chunks[0] = (QuadDirtParticleEmitter *)PE_INIT(e, &self->particles->base);
            e = Mem_New(sizeof(QuadDirtParticleEmitter), kFile, 243);
            if (e != NULL)
                e = (void *)QuadDirtChunkParticleEmitter_ctor((QuadDirtParticleEmitter *)e, 1);
            self->chunks[1] = (QuadDirtParticleEmitter *)e;
            MassParticleEmitter_Copy(&self->chunks[1]->base, &self->chunks[0]->base, 0);
            e = Mem_New(sizeof(QuadDirtParticleEmitter), kFile, 246);
            if (e != NULL)
                e = (void *)QuadDirtSprayParticleEmitter_ctor((QuadDirtParticleEmitter *)e, 1);
            self->dirtSpray[0] = (QuadDirtParticleEmitter *)PE_INIT(e, &self->particles->base);
            e = Mem_New(sizeof(QuadDirtParticleEmitter), kFile, 247);
            if (e != NULL)
                e = (void *)QuadDirtSprayParticleEmitter_ctor((QuadDirtParticleEmitter *)e, 1);
            self->dirtSpray[1] = (QuadDirtParticleEmitter *)e;
            MassParticleEmitter_Copy(&self->dirtSpray[1]->base, &self->dirtSpray[0]->base, 0);
            for (i = 0; i < 2; i++) {
                if (self->dust[i] != NULL) {
                    GameObject_AddChild(self->effects, &self->dust[i]->base.base, 0x402);
                    PE_START(&self->dust[i]->base);
                }
                GameObject_AddChild(self->effects, &self->chunks[i]->base.base.base, 0x402);
                if (self->chunks[i] != NULL)
                    PE_START(&self->chunks[i]->base.base);
                GameObject_AddChild(self->effects, &self->dirtSpray[i]->base.base.base, 0x402);
                if (self->dirtSpray[i] != NULL)
                    PE_START(&self->dirtSpray[i]->base.base);
            }

            /* the exhaust smoke */
            e = Mem_New(sizeof(QuadSmokeParticleEmitter), kFile, 283);
            if (e != NULL)
                e = (void *)QuadSmokeParticleEmitter_ctor((QuadSmokeParticleEmitter *)e, 1);
            self->smoke[0] = (QuadSmokeParticleEmitter *)e;
            GameObject_AddChild(self->effects, (GameObject *)PE_INIT(e, &self->particles->base), 0x402);
            if (self->smoke[0] != NULL) {
                PE_START(&self->smoke[0]->base);
                QuadSmokeParticleEmitter_Puff(self->smoke[0]);
            }
            strcpy(buf, model->name);
            ext = Path_FindExtension(buf);
            if (ext != NULL)
                memset(ext, 0, strlen(ext));
            if (stricmp(buf, "quad\\atv10") == 0 || stricmp(buf, "quad\\atv21") == 0 ||
                stricmp(buf, "quad\\atv07") == 0) {
                e = Mem_New(sizeof(QuadSmokeParticleEmitter), kFile, 293);
                if (e != NULL)
                    e = (void *)QuadSmokeParticleEmitter_ctor((QuadSmokeParticleEmitter *)e, 1);
                self->smoke[1] = (QuadSmokeParticleEmitter *)e;
                GameObject_AddChild(self->effects, (GameObject *)PE_INIT(e, &self->particles->base), 0x402);
                if (self->smoke[1] != NULL) {
                    PE_START(&self->smoke[1]->base);
                    QuadSmokeParticleEmitter_Puff(self->smoke[1]);
                }
            }
        }
    }
    return self;
}

/* -v (z, y, x), w 1, as a temporary */
struct Vec4NegZ : Vec4 {
    Vec4NegZ(const Vec4 &v) { z = -v.z; y = -v.y; x = -v.x; w = 1.0f; }
};

/* k v (z, y, x), w 1, as a temporary */
struct Vec4ScaledZ : Vec4 {
    Vec4ScaledZ(const Vec4 &v, float k) { z = k * v.z; y = k * v.y; x = k * v.x; w = 1.0f; }
};

/* 0x001d62f0 (704 B) the smoke at the pipes: off above 40 ft/s or while
   placing; revving (field_4c 0, throttle on) a steady stream back out of
   the pipe at 10 ft/s; else a puff at each throttle blip (re-armed when
   the throttle is shut) */
void AnimatedQuadVehicle_ExhaustEffects(AnimatedQuadVehicle *self)
{
    Vec4 pos, fwd, up, vel;

    Vec4_Default(&pos);
    Vec4_Default(&fwd);
    Vec4_Default(&up);
    SoultreeObject_GetAxesIn(self->exhaust[0], NULL, &fwd, &up);
    SoultreeObject_GetPositionIn(self->exhaust[0], NULL, &pos);
    ParticleEmitter_SetPosition(&self->smoke[0]->base, &pos);
    if (self->smoke[1] != NULL) {
        SoultreeObject_GetPositionIn(self->exhaust[1], NULL, &pos);
        ParticleEmitter_SetPosition(&self->smoke[1]->base, &pos);
    }
    if (self->base.engine->throttle == 0.0f)
        self->puffArmed = 1;
    if (!(self->base.body->speed <= 40.0f) || self->base.placing) {
        self->smoke[0]->timeLeft = 0.0f;
        if (self->smoke[1] != NULL)
            self->smoke[1]->timeLeft = 0.0f;
        return;
    }
    if (self->base.engine->field_4c == 0.0f && !(self->base.engine->throttle <= 0.0f)) {
        self->smoke[0]->useFixed = 1;
        self->smoke[0]->fixedVelocity = Vec4ScaledZ(Vec4NegZ(fwd), 10.0f);
        QuadSmokeParticleEmitter_Puff(self->smoke[0]);
        self->smoke[0]->timeLeft = 0.0001f;
        if (self->smoke[1] == NULL)
            return;
        self->smoke[1]->useFixed = 1;
        self->smoke[1]->fixedVelocity = Vec4ScaledZ(Vec4NegZ(fwd), 10.0f);
        QuadSmokeParticleEmitter_Puff(self->smoke[1]);
        self->smoke[1]->timeLeft = 0.0001f;
        return;
    }
    self->smoke[0]->useFixed = 0;
    if (self->smoke[1] != NULL)
        self->smoke[1]->useFixed = 0;
    if (!(self->base.engine->throttle <= 0.0f) && self->puffArmed) {
        self->puffArmed = 0;
        QuadSmokeParticleEmitter_Puff(self->smoke[0]);
        if (self->smoke[1] != NULL)
            QuadSmokeParticleEmitter_Puff(self->smoke[1]);
    }
}

/* 0x001d65b0 (8 B) vtable slot 12: the quad's (a tail call) */
int AnimatedQuadVehicle_Tick(AnimatedQuadVehicle *self, float dt)
{
    return QuadVehicle_Tick(&self->base, dt);
}

/* v / |v|, the origin for a zero v (rsqrt.s; inlined) */
static inline void AQ_SafeNormalize(Vec4 *v)
{
    float len2 = v->x * v->x + v->y * v->y + v->z * v->z;

    if (len2 == 0.0f) {
        *v = s_origin;
    } else {
        float k = RSQRTF(1.0f, len2);

        v->x = v->x * k;
        v->y = v->y * k;
        v->z = v->z * k;
    }
}

/* 0x001d65c0 (3056 B) the bones posed from the physics: the handlebars
   turned by steerAngle; each front side's arms and tie rod along the line
   from the wheel to the tie rod (in the steering axis's frame), the
   shocks along their ends, the holder upright with the body, the wheel
   on it, steered and rolled; the swingarm down to the lower rear wheel,
   the rear wheels on the axle, rolled together (the faster's angle) */
void AnimatedQuadVehicle_AnimateQuad(AnimatedQuadVehicle *self)
{
    static s32 s_profAnimate = Profiler_Section("AnimateQuad");     /* 0x004a25b0, guarded */
    Vec4 up, fwd, rr, rl, d, top, bottom, shock, v, piv;
    float tanv, spin;

    (void)s_profAnimate;
    Vec4_Default(&up);
    Vec4_Default(&fwd);
    up = AQ_DirToWorld(self->base.body->model, s_axisY);
    fwd = AQ_DirToWorld(self->base.body->model, s_axisZ);
    Vec4_Default(&rr);
    Vec4_Default(&rl);
    Vec4_Default(&d);
    Vec4_Default(&top);
    Vec4_Default(&bottom);
    Vec4_Default(&shock);
    Vec4_Default(&v);

    /* the handlebars */
    v.y = 0.0f;
    AQ_Basis(self->handlebarsBasis, s_axisZ, self->handlebarsUp, 1, 0);
    PolySinCosTan(self->base.steerAngle, &v.x, &v.z, &tanv);
    (V4 &)v = AQ_Transform(self->handlebarsBasis, v);
    SoultreeObject_SetOrientation(self->handlebars, &v, &self->handlebarsUp, 0, 1, 1);

    /* the left front */
    d = Vec4Diff(AQ_PosInM(self->tierodL, self->base.body->model),
                 AQ_PosInM(self->wheels[0], self->base.body->model));
    d.z = 0.0f;
    Normalized(&d, &d);
    AQ_ToFrame(&d, self->holderBasisL, d);
    Cross3(&d, &s_axisZ, &d);
    SoultreeObject_SetOrientation(self->armTopL, &s_axisZ, &d, 0, 1, 1);
    SoultreeObject_SetOrientation(self->armBottomL, &s_axisZ, &d, 0, 1, 1);
    SoultreeObject_SetOrientationIn(self->tierodL, self->base.body->model, &s_axisZ, &d, 0, 1, 1);
    SoultreeObject_GetPositionIn(self->shockTopL, NULL, &top);
    SoultreeObject_GetPositionIn(self->shockBottomL, NULL, &bottom);
    shock = Vec4Diff(top, bottom);
    AQ_SafeNormalize(&shock);
    SoultreeObject_SetOrientationIn(self->shockTopL, NULL, &fwd, &shock, 0, 1, 1);
    SoultreeObject_SetOrientationIn(self->shockBottomL, NULL, &fwd, &shock, 0, 1, 1);
    SoultreeObject_SetOrientationIn(self->holderL, NULL, &fwd, &up, 0, 1, 1);
    rl = AQ_PointToWorld(self->holderL, self->wheelFL);
    SoultreeObject_SetPositionIn(self->wheels[0], NULL, &rl);
    SoultreeObject_SetOrientation(self->wheels[0], &s_axisZ, &self->holderUpL, 0, 1, 1);
    SoultreeObject_Rotate(self->wheels[0], &s_axisY, self->base.steerAngle);
    SoultreeObject_Rotate(self->wheels[0], &s_axisX, self->base.tires[0]->spin);

    /* the right front (mirrored) */
    d = Vec4Diff(AQ_PosInM(self->wheels[1], self->base.body->model),
                 AQ_PosInM(self->tierodR, self->base.body->model));
    d.z = 0.0f;
    Normalized(&d, &d);
    AQ_ToFrame(&d, self->holderBasisR, d);
    Cross3(&d, &s_axisZ, &d);
    SoultreeObject_SetOrientation(self->armTopR, &s_axisZ, &d, 0, 1, 1);
    SoultreeObject_SetOrientation(self->armBottomR, &s_axisZ, &d, 0, 1, 1);
    SoultreeObject_SetOrientationIn(self->tierodR, self->base.body->model, &s_axisZ, &d, 0, 1, 1);
    SoultreeObject_GetPositionIn(self->shockTopR, NULL, &top);
    SoultreeObject_GetPositionIn(self->shockBottomR, NULL, &bottom);
    shock = Vec4Diff(top, bottom);
    AQ_SafeNormalize(&shock);
    SoultreeObject_SetOrientationIn(self->shockTopR, NULL, &fwd, &shock, 0, 1, 1);
    SoultreeObject_SetOrientationIn(self->shockBottomR, NULL, &fwd, &shock, 0, 1, 1);
    SoultreeObject_SetOrientationIn(self->holderR, NULL, &fwd, &up, 0, 1, 1);
    rr = AQ_PointToWorld(self->holderR, self->wheelFR);
    SoultreeObject_SetPositionIn(self->wheels[1], NULL, &rr);
    SoultreeObject_SetOrientation(self->wheels[1], &s_axisZ, &self->holderUpR, 0, 1, 1);
    SoultreeObject_Rotate(self->wheels[1], &s_axisY, self->base.steerAngle);
    SoultreeObject_Rotate(self->wheels[1], &s_axisX, self->base.tires[0]->spin);

    /* the swingarm: towards the higher rear wheel's height (local) */
    SoultreeObject_GetPosition(self->wheels[3], &rr);
    SoultreeObject_GetPosition(self->wheels[2], &rl);
    float yc = FMAX(rr.y, rl.y);
    Vec4_Default(&piv);
    piv = AQ_PosInOwn(self->swingarm);
    d.y = yc;
    d.z = rr.z;
    d.x = piv.x;
    AQ_Normalize(&d, Vec4Diff(piv, d));
    AQ_ToFrame(&d, self->swingarmBasis, d);
    SoultreeObject_SetOrientation(self->swingarm, &d, &s_axisY, 1, 1, 1);

    /* the rear wheels on the axle, rolled by the faster's angle, wrapped
       to -pi .. pi */
    rr = AQ_PointToWorld(self->rearAxle, self->wheelRR);
    rl = AQ_PointToWorld(self->rearAxle, self->wheelRL);
    SoultreeObject_SetPositionIn(self->wheels[3], NULL, &rr);
    SoultreeObject_SetPositionIn(self->wheels[2], NULL, &rl);
    spin = FMAX(self->base.tires[3]->spin, self->base.tires[2]->spin);
    if (!(spin <= PI))
        spin = spin - TWO_PI;
    else if (spin < -PI)
        spin = spin + TWO_PI;
    SoultreeObject_SetAxisAngleV(self->wheels[2], &s_axisX, spin);
    SoultreeObject_SetAxisAngleV(self->wheels[3], &s_axisX, spin);
    SoultreeObject_SetAxisAngleV(self->rearAxle, &s_axisX, spin);
    SoultreeObject_Rotate(self->holderR, &s_axisY, self->base.steerAngle);
    SoultreeObject_Rotate(self->holderL, &s_axisY, self->base.steerAngle);
}

/* 0x001d71b0 (208 B) the effects, with particles: the rear tires' (left,
   right), the front tires' water, the exhaust and the body's water */
void AnimatedQuadVehicle_UpdateEffects(AnimatedQuadVehicle *self)
{
    static s32 s_unused = -1;                   /* 0x004a25b8, guarded */

    (void)s_unused;
    if (self->particles == NULL)
        return;
    self->elapsed = self->time - self->lastTime;
    AnimatedQuadVehicle_RearWheelEffects(self, self->wheels[2], 0, 2);
    AnimatedQuadVehicle_RearWheelEffects(self, self->wheels[3], 1, 3);
    AnimatedQuadVehicle_FrontWheelEffects(self, self->wheels[0], 0, 0);
    AnimatedQuadVehicle_FrontWheelEffects(self, self->wheels[1], 1, 1);
    AnimatedQuadVehicle_ExhaustEffects(self);
    AnimatedQuadVehicle_BodySplash(self, 4);
    self->lastTime = self->time;
}

/* a vector from its four components, as a temporary */
struct BodyVec4 : Vec4 {
    BodyVec4(float x_, float y_, float z_, float w_) { VEC4_SET(this, x_, y_, z_, w_); }
};

/* 0x001d7280 (928 B) the body in the water (waterSpray[i]): entering it
   falling (the velocity more than 0.3 down), a splash and its sound; and
   while 1.3 (single player under the driver's bit 4: -2) to 3.5 ft deep
   after 7 s, a ring of spray about the body on the surface */
void AnimatedQuadVehicle_BodySplash(AnimatedQuadVehicle *self, s32 i)
{
    QuadWaterSprayParticleEmitter *spray;
    Vec4 o, ground, pos, surf;
    float depth, lo, hi;
    s32 inWater;

    VU0_SET_DEFAULT(&o);
    VU0_SET_DEFAULT(&ground);
    VU0_SET_DEFAULT(&pos);
    VU0_SET_DEFAULT(&surf);
    spray = self->waterSpray[i];
    if (spray == NULL)
        return;
    PE_HALT(&spray->base);
    SoultreeObject_GetPositionIn(self->base.body->model, NULL, &pos);
    ground = pos;
    Terrain_GetGround(self->base.terrain, &ground, NULL, 0, NULL);
    depth = pos.y - ground.y;
    inWater = 0;
    if (self->base.water != NULL) {
        surf = pos;
        Water_GetHeight(self->base.water, &surf, NULL, 0);
        depth = pos.y - surf.y;
        inWater = (depth < 0.0f);
    }
    if ((self->base.driver[1] & 4) && SETTINGS_PLAYERS() == 1) {
        lo = -2.0f;
        hi = -3.5f;
    } else {
        lo = 1.3f;
        hi = -3.5f;
    }
    if (inWater) {
        if (!self->inWater) {
            static float s_minDown = 0.3f;              /* 0x004a25c0, guarded */
            Vec4 dir;

            VU0_SET_DEFAULT(&dir);
            Normalized(&dir, &self->base.body->velocity);
            if (!(AQ_Dot(dir, Vec4Make(-s_axisY.x, -s_axisY.y, -s_axisY.z, 1.0f)) <= s_minDown)) {
                static float s_splashScale = 2.5f;      /* 0x004a25c8, guarded */
                QuadWaterSplashParticleEmitter_Splash(self->splash[0], &surf,
                                                      &self->base.body->velocity, s_splashScale);
                QuadzillaCollisionSoundEmitter_Splash(
                    (struct QuadzillaCollisionSoundEmitter *)QUADZILLA_SOUND(self), 100.0f);
            }
        }
        if (depth < lo && !(depth < hi) && !(self->time <= 7.0f)) {
            Vec4 centre;
            Vec4 at;

            centre = BodyVec4(0.0f, 0.0f, 0.0f, 1.0f);
            at = AQ_PointToWorld(self->base.body->model, centre);
            at.y = surf.y;
            QuadWaterSprayParticleEmitter_SetLook(spray, 0, 7, 5);
            {
                float radius = 2.0f;

                QuadWaterSprayParticleEmitter_SetSpray(spray, &at, &self->base.body->velocity,
                                                       &self->base.body->field_80, radius);
            }
            spray->base.initialSize = 0.5f;
            spray->base.growth = 2.0f;
            spray->spread = 6.0f;
            PE_START(&spray->base);
        }
    }
    self->inWater = inWater;
}

/* the wheel's water spray at p (on the surface; at the mud's, coarser, when its
   ray met "MUD") (inlined twice) */
static inline void WheelSpray(AnimatedQuadVehicle *self, QuadWaterSprayParticleEmitter *spray,
                       s32 tire, const Vec4 *pos, const Vec4 *surf)
{
    TireCollisionModel *coll;
    Vec4 p;

    VEC4_SET(&p, pos->x, surf->y, pos->z, 1.0f);
    coll = self->base.tireColls[tire];
    if (coll->inMud) {
        p.y = coll->mudPoint.y;
        QuadWaterSprayParticleEmitter_SetLook(spray, 8, 15, 10);
        spray->base.initialSize = 0.75f;
        spray->base.growth = 1.5f;
        spray->spread = 1.0f;
    } else {
        QuadWaterSprayParticleEmitter_SetLook(spray, 0, 7, 5);
        spray->base.initialSize = 0.5f;
        spray->base.growth = 2.0f;
        spray->spread = 6.0f;
    }
    QuadWaterSprayParticleEmitter_SetSpray(spray, &p, &self->base.body->velocity,
                                           &self->base.body->field_80, 0.5f);
    PE_START(&spray->base);
}

/* |v| (sqrt.s; inlined) */
static inline float AQ_Length(const Vec4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* 0x001d7620 (2176 B) a rear tire's effects: in water (its ray met mud,
   or the surface above the ground and the tire from 1.6 under to 1.3
   over), single player under the driver's bit 4 after 7 s, the spray;
   else, on the ground (within 1.3 ft, not placing) the dust (after 0.5 s)
   and, with the dirt on (and the driver's bit 4 or 0x8000), throttle on,
   over 45 ft/s and (after 10 s) steering, the chunks and spray thrown
   back up to 115 ft/s, the chunks jittered */
void AnimatedQuadVehicle_RearWheelEffects(AnimatedQuadVehicle *self, SoultreeNode *node, s32 side,
                                          s32 tire)
{
    QuadRearTireDustParticleEmitter *dust;
    QuadDirtParticleEmitter *chunk, *dspray;
    QuadWaterSprayParticleEmitter *spray;
    Vec4 pos, at, ground, surf, fwd, up;
    float gh, wh, speed, e, k;
    __typeof__(self->base.driver[1]) d1;

    Vec4_Default(&pos);
    Vec4_Default(&at);
    Vec4_Default(&ground);
    Vec4_Default(&surf);
    dust = self->dust[side];
    chunk = self->chunks[side];
    dspray = self->dirtSpray[side];
    spray = self->waterSpray[side + 2];
    PE_HALT(&dust->base);
    PE_HALT(&chunk->base.base);
    PE_HALT(&dspray->base.base);
    if (spray != NULL)
        PE_HALT(&spray->base);
    Vec4_Default(&fwd);
    Vec4_Default(&up);
    SoultreeObject_GetAxesIn(self->base.body->model, NULL, &fwd, &up);
    SoultreeObject_GetPositionIn(node, NULL, &pos);
    ground = pos;
    Terrain_GetGround(self->base.terrain, &ground, NULL, 0, NULL);
    at = ground;
    gh = pos.y - ground.y;
    wh = gh;
    QuadRearTireDustParticleEmitter_SetSurface(dust, &at, self->base.tires[tire]->surface, 3.0f);
    if (self->base.water != NULL) {
        surf = pos;
        Water_GetHeight(self->base.water, &surf, NULL, 0);
        wh = pos.y - surf.y;
    }

    if (self->base.tireColls[tire]->inMud ||
        (wh < gh && wh <= 1.3f && !(wh < -1.6f))) {
        if (!((d1 = self->base.driver[1]) & 4))
            return;
        if (SETTINGS_PLAYERS() != 1)
            return;
        if (self->time <= 7.0f)
            return;
        {
            TireCollisionModel *coll;
            Vec4 p;

            VEC4_SET(&p, pos.x, surf.y, pos.z, 1.0f);
            coll = self->base.tireColls[tire];
            if (coll->inMud) {
                p.y = coll->mudPoint.y;
                QuadWaterSprayParticleEmitter_SetLook(spray, 8, 15, 10);
                spray->base.initialSize = 0.75f;
                spray->base.growth = 1.5f;
                spray->spread = 1.0f;
            } else {
                QuadWaterSprayParticleEmitter_SetLook(spray, 0, 7, 5);
                spray->base.initialSize = 0.5f;
                spray->base.growth = 2.0f;
                spray->spread = 6.0f;
            }
            QuadWaterSprayParticleEmitter_SetSpray(spray, &p, &self->base.body->velocity,
                                                   &self->base.body->field_80, 0.5f);
            PE_START(&spray->base);
        }
        return;
    }

    if (!(gh <= 1.3f))
        return;
    if (self->base.placing)
        return;
    if (!(self->time <= 0.5f))
        PE_START(&dust->base);
    if (!SETTINGS_DIRT())
        return;
    if (!(self->base.driver[1] & 4) && !(self->base.driver[1] & 0x8000))
        return;
    QuadDirtChunkParticleEmitter_SetSurface(chunk, &at, self->base.tires[tire]->surface);
    QuadDirtSprayParticleEmitter_SetSurface(dspray, &at, self->base.tires[tire]->surface);
    speed = AQ_Length(self->base.body->field_80);
    if (self->base.engine->throttle <= 0.0f)
        return;
    if (speed <= 45.0f)
        return;
    if (!(self->time < 10.0f) && FABSF(self->base.steer) <= 0.2f)
        return;
    k = 20.0f * (self->time * self->time / 20.0f);         /* (not used, as the original) */
    k = FMIN(k, 1.0f);
    (void)k;

    /* thrown back against the motion */
    {
        Vec4 b2, jit;

        b2 = AQ_Normalized(AQ_Neg(self->base.body->field_80));
        e = AQ_Length(self->base.body->field_80);

        if (e <= 45.0f)
            return;
        if (!(e <= 115.0f))
            e = 115.0f;
        e = e - 45.0f;
        dspray->base.emitVelocity = Vec4Scaled(Vec4Scaled(b2, e), 0.1f);
        dspray->base.emitVelocity.y = 0.2f * e;

        /* the chunks: jittered by two of the random numbers */
        static s32 s_randIdx = 0;               /* 0x004a25d0, guarded */
        Vec4_Default(&jit);
        jit.x = 1.0f - 2.0f * g_quadRandom[s_randIdx];
        jit.z = 1.0f - 2.0f * g_quadRandom[s_randIdx + 1];
        s_randIdx = (s_randIdx + 2) % 16;
        static float s_jitter = 0.6f;           /* 0x004a25d8, guarded */
        AQ_AddTo(&b2, Vec4Scaled(jit, s_jitter));
        chunk->base.emitVelocity = Vec4Scaled(Vec4Scaled(AQ_Normalized(b2), e), 0.15f);
    }
    chunk->base.emitVelocity.y = 0.2f * e;
    chunk->base.base.life = 1000.0f * chunk->base.emitVelocity.y / 16.0f;
    dspray->base.base.life = 2.0f * chunk->base.base.life;
    dspray->base.base.ageAtBirth = chunk->base.base.life;
    PE_START(&dspray->base.base);
    PE_START(&chunk->base.base);
}

/* 0x001d7ea0 (656 B) a front tire's water spray (1 ft under the wheel
   node), as the rear's */
void AnimatedQuadVehicle_FrontWheelEffects(AnimatedQuadVehicle *self, SoultreeNode *node,
                                           s32 side, s32 tire)
{
    QuadWaterSprayParticleEmitter *spray;
    Vec4 pos, unused, ground, surf;
    float gh, wh;

    Vec4_Default(&pos);
    Vec4_Default(&unused);
    Vec4_Default(&ground);
    Vec4_Default(&surf);
    spray = self->waterSpray[side];
    if (spray != NULL)
        PE_HALT(&spray->base);
    SoultreeObject_GetPositionIn(node, NULL, &pos);
    pos.y = pos.y - 1.0f;
    ground = pos;
    Terrain_GetGround(self->base.terrain, &ground, NULL, 0, NULL);
    gh = pos.y - ground.y;
    wh = gh;
    if (self->base.water != NULL) {
        surf = pos;
        Water_GetHeight(self->base.water, &surf, NULL, 0);
        wh = pos.y - surf.y;
    }
    if (self->base.tireColls[tire]->inMud ||
        (wh < gh && wh <= 1.3f && !(wh < -1.6f))) {
        if (!(self->base.driver[1] & 4))
            return;
        if (SETTINGS_PLAYERS() != 1)
            return;
        if (self->time <= 7.0f)
            return;
        WheelSpray(self, spray, tire, &pos, &surf);
    }
}

/* 0x001d8130 (8 B) vtable slot 16: the quad's (a tail call) */
int AnimatedQuadVehicle_Render3D(AnimatedQuadVehicle *self)
{
    return QuadVehicle_Render3D(&self->base);
}

/* 0x001d8140 (68 B) vtable slot 5: the effects too */
void AnimatedQuadVehicle_DeactivateTree(AnimatedQuadVehicle *self)
{
    if (self->effects != NULL)
        GO_VCALL0(self->effects, GO_SLOT_DEACTIVATE_TREE);
    GameObject_DeactivateTree(&self->base.base);
}

/* 0x001d8190 (68 B) vtable slot 7: the effects too */
void AnimatedQuadVehicle_ActivateTree(AnimatedQuadVehicle *self)
{
    if (self->effects != NULL)
        GO_VCALL0(self->effects, GO_SLOT_ACTIVATE_TREE);
    GameObject_ActivateTree(&self->base.base);
}

/* the interfaces' inline virtuals, emitted here (16 B each): every one
   answers 0 but RaceStatusVehicleInterface's slot 21 (1) */

/* 0x001d81e0 (8 B) */
int VehicleAIInterface_0(void *self)
{
    return 0;
}

/* 0x001d81f0 (8 B) */
int VehicleAIInterface_1(void *self)
{
    return 0;
}

/* 0x001d8200 (8 B) */
int VehicleAIInterface_2(void *self)
{
    return 0;
}

/* 0x001d8210 (8 B) */
int VehicleAIInterface_3(void *self)
{
    return 0;
}

/* 0x001d8220 (8 B) */
int VehicleAIInterface_4(void *self)
{
    return 0;
}

/* 0x001d8230 (8 B) */
int VehicleAIInterface_5(void *self)
{
    return 0;
}

/* 0x001d8240 (8 B) */
int VehicleAIInterface_6(void *self)
{
    return 0;
}

/* 0x001d8250 (8 B) */
int VehicleAIInterface_7(void *self)
{
    return 0;
}

/* 0x001d8260 (8 B) */
int RaceStatusVehicleInterface_0(void *self)
{
    return 0;
}

/* 0x001d8270 (8 B) */
int RaceStatusVehicleInterface_1(void *self)
{
    return 0;
}

/* 0x001d8280 (8 B) */
int RaceStatusVehicleInterface_2(void *self)
{
    return 0;
}

/* 0x001d8290 (8 B) */
int RaceStatusVehicleInterface_3(void *self)
{
    return 0;
}

/* 0x001d82a0 (8 B) */
int RaceStatusVehicleInterface_4(void *self)
{
    return 0;
}

/* 0x001d82b0 (8 B) */
int RaceStatusVehicleInterface_5(void *self)
{
    return 0;
}

/* 0x001d82c0 (8 B) */
int RaceStatusVehicleInterface_6(void *self)
{
    return 0;
}

/* 0x001d82d0 (8 B) */
int RaceStatusVehicleInterface_7(void *self)
{
    return 0;
}

/* 0x001d82e0 (8 B) */
int RaceStatusVehicleInterface_8(void *self)
{
    return 0;
}

/* 0x001d82f0 (8 B) */
int RaceStatusVehicleInterface_9(void *self)
{
    return 0;
}

/* 0x001d8300 (8 B) */
int RaceStatusVehicleInterface_10(void *self)
{
    return 0;
}

/* 0x001d8310 (8 B) */
int RaceStatusVehicleInterface_11(void *self)
{
    return 0;
}

/* 0x001d8320 (8 B) */
int RaceStatusVehicleInterface_12(void *self)
{
    return 0;
}

/* 0x001d8330 (8 B) */
int RaceStatusVehicleInterface_13(void *self)
{
    return 0;
}

/* 0x001d8340 (8 B) */
int RaceStatusVehicleInterface_14(void *self)
{
    return 0;
}

/* 0x001d8350 (8 B) */
int RaceStatusVehicleInterface_15(void *self)
{
    return 0;
}

/* 0x001d8360 (8 B) */
int RaceStatusVehicleInterface_16(void *self)
{
    return 0;
}

/* 0x001d8370 (8 B) */
int RaceStatusVehicleInterface_17(void *self)
{
    return 0;
}

/* 0x001d8380 (8 B) */
int RaceStatusVehicleInterface_18(void *self)
{
    return 0;
}

/* 0x001d8390 (8 B) */
int RaceStatusVehicleInterface_19(void *self)
{
    return 0;
}

/* 0x001d83a0 (8 B) */
int RaceStatusVehicleInterface_20(void *self)
{
    return 0;
}

/* 0x001d83b0 (8 B) */
int RaceStatusVehicleInterface_21(void *self)
{
    return 1;
}

/* 0x001d83c0 (8 B) */
int RaceStatusVehicleInterface_22(void *self)
{
    return 0;
}

/* 0x001d83d0 (8 B) */
int RaceStatusVehicleInterface_23(void *self)
{
    return 0;
}

/* 0x001d83e0 (8 B) */
int RaceStatusVehicleInterface_24(void *self)
{
    return 0;
}

/* 0x001d83f0 (8 B) */
int RaceStatusVehicleInterface_25(void *self)
{
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *VehicleAIInterface_typeinfo[2] = { "VehicleAIInterface", 0 };  /* 0x004267a8 */
static const void *RaceStatusVehicleInterface_typeinfo[2] = { "RaceStatusVehicleInterface", 0 }; /* 0x004267d0 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004267e8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00426800 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00426810 */
static const void *QuadVehicle_typeinfo_bases[] = {          /* 0x00426830 */
    (void *)VehicleAIInterface_typeinfo, (void *)64, (void *)RaceStatusVehicleInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadVehicle_typeinfo[2] = { "QuadVehicle", QuadVehicle_typeinfo_bases };         /* 0x00426858 */
static const void *AnimatedQuadVehicle_typeinfo_bases[] = {  /* 0x00426860 */
    (void *)VehicleAIInterface_typeinfo, (void *)64, (void *)RaceStatusVehicleInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadVehicle_typeinfo, 0, 0, 0,
};
static const void *AnimatedQuadVehicle_typeinfo[2] = { "AnimatedQuadVehicle", AnimatedQuadVehicle_typeinfo_bases }; /* 0x00426890 */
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
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
int VehicleAIInterface_Preload(struct VehicleAIInterface *, float);
void *AnimatedQuadVehicle_vtable[] = {        /* 0x004557f0 */
    (void *)AnimatedQuadVehicle_typeinfo, 0, (void *)AnimatedQuadVehicle_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)AnimatedQuadVehicle_DeactivateTree, (void *)GameObject_Activate,
    (void *)AnimatedQuadVehicle_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)AnimatedQuadVehicle_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)AnimatedQuadVehicle_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *AnimatedQuadVehicle_vtable_30[] = {     /* 0x00455864 */
    (void *)AnimatedQuadVehicle_typeinfo, (void *)-48, (void *)RaceStatusVehicleInterface_0,
    (void *)RaceStatusVehicleInterface_1, (void *)RaceStatusVehicleInterface_2,
    (void *)RaceStatusVehicleInterface_3, (void *)RaceStatusVehicleInterface_4,
    (void *)RaceStatusVehicleInterface_5, (void *)RaceStatusVehicleInterface_6,
    (void *)RaceStatusVehicleInterface_7, (void *)RaceStatusVehicleInterface_8,
    (void *)RaceStatusVehicleInterface_9, (void *)RaceStatusVehicleInterface_10,
    (void *)RaceStatusVehicleInterface_11, (void *)RaceStatusVehicleInterface_12,
    (void *)RaceStatusVehicleInterface_13, (void *)RaceStatusVehicleInterface_14,
    (void *)RaceStatusVehicleInterface_15, (void *)RaceStatusVehicleInterface_16,
    (void *)RaceStatusVehicleInterface_17, (void *)RaceStatusVehicleInterface_18,
    (void *)RaceStatusVehicleInterface_19, (void *)RaceStatusVehicleInterface_20,
    (void *)RaceStatusVehicleInterface_21, (void *)RaceStatusVehicleInterface_22,
    (void *)RaceStatusVehicleInterface_23, (void *)RaceStatusVehicleInterface_24,
    (void *)RaceStatusVehicleInterface_25,
};
void *AnimatedQuadVehicle_vtable_40[] = {     /* 0x004558d4 */
    (void *)AnimatedQuadVehicle_typeinfo, (void *)-64, (void *)VehicleAIInterface_0,
    (void *)VehicleAIInterface_1, (void *)VehicleAIInterface_2, (void *)VehicleAIInterface_3,
    (void *)VehicleAIInterface_4, (void *)VehicleAIInterface_5, (void *)VehicleAIInterface_6,
    (void *)VehicleAIInterface_7, (void *)VehicleAIInterface_Preload,
};
