/* QuadzillaCameraPreRace.cpp - curated reconstruction of TU
 * "QuadzillaCameraPreRace.cpp" (0x30b040-0x30fccf, its name at
 * 0x43d420): QuadzillaCameraPreRace (vtable 0x45fa90 :
 * SimpleCutSceneCamera; see curated/quadzilla_camera.h), the first
 * player's camera before the start. It plays the track's flyover for the
 * event (up to four .vub segments, made from .vue files when missing);
 * without one it pans between four corners placed at random around the
 * two racers farthest apart, or orbits them (or the crowd's camera
 * flashes); the flyover over, it swings round onto the player's camera
 * and starts the race. In a replay it freezes the game while it swings
 * round the rider (QuadzillaCameraController's jump shots). The view is
 * eased by filters. SignatureWave.cpp ends before it; PSXLoadingIcon.cpp
 * follows (0x30fcd0, its DMA handler first).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/quadzilla_game.h"     /* the settings, the event */
#include "curated/quadzilla_overlay_manager.h" /* QuadzillaOverlayManager_Clear */
#include "curated/quadzilla_vehicle.h"
#include "curated/sound_emitters.h"     /* AuralScape: the listeners */
#include "curated/data_access.h"        /* File_* */
#include "curated/fog.h"                /* Vec4_RotateAbout */
#include "curated/game_random.h"        /* Random_Range, rand */
#include "curated/quadzilla_settings.h"  /* QuadzillaSettings padUsed */
#include "curated/vec4_make.h"
#include "curated/psx_render.h"         /* g_gameConfig, Mem_*, snprintf, Stream_Read */
#include "curated/v4.h"                 /* V4: the vector class */

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern "C" char *strcat(char *dst, const char *src);                                /* 0x0036f788 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern s32   QuadzillaSettings_GetEventCode(struct QuadzillaSettings *self, char *out,
                                            s32 event);                         /* 0x0021ca20 */
extern int   QuadzillaScene_CrowdCenter(struct QuadzillaScene *self, Vec4 *center,
                                        float *radius);                         /* 0x0020af90 */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */

static const char kFile[] = "QuadzillaCameraPreRace.cpp";

#define PRC_VTABLE              (QuadzillaPreRaceCamera_vtable)
#define FLT_BIG                 3.4028235e38f
#define PI                      3.1415927f
#define TWO_PI                  6.2831855f
#define INV_TWO_PI              0.15915494f
#define DEG_TO_RAD              0.01745329f
#define RAND_UNIT               4.656613e-10f   /* 1 / 2^31 */
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              ((u8 *)GAME()->settings)
#define SET_EVENT_TYPE()        (*(s32 *)(SETTINGS() + 0x4))
#define SET_HUMAN(i)            (GAME()->settings->padUsed[i]) /* u8 per racer (+0x554) */
#define SET_TRACK()             ((char *)SETTINGS() + 0x584)  /* the track's name */
#define SET_CAM_MODE(p)         (((s32 *)(SETTINGS() + 0x630))[p])
#define SET_FOLLOWED()          (*(s32 *)(SETTINGS() + 0x78c)) /* the racer the attract mode follows */
#define SET_ATTRACT()           (SETTINGS()[0x7d8])           /* only the human racers framed */
#define EVENT_U8(e)             ((u8 *)(e))
#define EVENT_STATE(e)          (*(u8 **)(EVENT_U8(e) + 0x30))
#define EVENT_SCENE(e)          (*(u8 **)(EVENT_U8(e) + 0x3c))
#define EVENT_RACERS(e)         (*(u8 **)(EVENT_U8(e) + 0x40))    /* QuadzillaRacers */
#define EVENT_OVERLAYS(e)       (*(void **)(EVENT_U8(e) + 0xc0))
#define EVENT_STARTED(e)        (*(s32 *)(EVENT_U8(e) + 0x154))   /* the countdown runs */
#define EVENT_INTRO_DONE(e)     (*(s32 *)(EVENT_U8(e) + 0x20c))
#define STATE_FLAGS(s)          (*(u32 *)((s) + 0x5c))
#define RACERS_COUNT(r)         (*(s32 *)((r) + 0x88))
#define RACERS_VEHICLE(r, i)    ((*(QuadzillaVehicle ***)((r) + 0x34))[i])
#define VEHICLE_MODEL(v)        ((v)->base.base.body->model)
#define RIDER_FIRST_PERSON(v)   (*(s32 *)((u8 *)(v)->rider + 0x4d0))  /* seen from inside */
#define SCENE_TERRAIN(s)        (*(struct Terrain **)((s) + 0x400))

/* the vector header (static initializer 0x004507f0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7d40 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7d50 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7d60 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7d70 (not used) */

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
    float k = RSQRTF(1.0f, v->y * v->y + v->x * v->x + v->z * v->z);

    out->x = k * v->x;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    Vec4 r;

    VEC4_SET(&r, a->y * b->z - a->z * b->y, a->z * b->x - a->x * b->z,
             a->x * b->y - a->y * b->x, 0.0f);
    *out = r;
}

/* a - b, w 1 (inlined) */
static inline Vec4 Sub3(const Vec4 *a, const Vec4 *b)
{
    Vec4 r;

    VEC4_SET(&r, a->x - b->x, a->y - b->y, a->z - b->z, 1.0f);
    return r;
}

/* (a + b) / 2, w 1 (inlined) */
static inline Vec4 Mid3(const Vec4 *a, const Vec4 *b)
{
    Vec4 r;

    VEC4_SET(&r, (a->x + b->x) * 0.5f, (a->y + b->y) * 0.5f, (a->z + b->z) * 0.5f, 1.0f);
    return r;
}

/* p + k v, w 1 (inlined) */
static inline Vec4 AddScaled3(const Vec4 *p, float k, const Vec4 *v)
{
    Vec4 s, r;

    VEC4_SET(&s, k * v->x, k * v->y, k * v->z, 1.0f);
    VEC4_SET(&r, p->x + s.x, p->y + s.y, p->z + s.z, 1.0f);
    return r;
}

/* 1 / sqrt(sq), the reciprocal square root (inlined) */
static inline float CPR_RSqrt(float sq)
{
    return RSQRTF(1.0f, sq);
}

/* |v| by its reciprocal square root, 0 for none (inlined) */
static inline float Length3(const Vec4 *v)
{
    float sq = v->x * v->x + v->y * v->y + v->z * v->z;

    if (sq == 0.0f)
        return 0.0f;
    return 1.0f / CPR_RSqrt(sq);
}

/* |v| by its reciprocal square root (the intrinsic), 0 for none (inlined) */
static inline float Length3I(const Vec4 *v)
{
    float sq = v->x * v->x + v->y * v->y + v->z * v->z;

    if (sq == 0.0f)
        return 0.0f;
    return 1.0f / (RSQRTF_INTR(1.0f, sq));
}

/* |v| of a temporary (inlined) */
static inline float Length3(const Vec4 &v)
{
    float sq = v.x * v.x + v.y * v.y + v.z * v.z;

    if (sq == 0.0f)
        return 0.0f;
    return 1.0f / CPR_RSqrt(sq);
}

/* |v| (sqrt.s) (inlined) */
static inline float Dist3(const Vec4 *a, const Vec4 *b)
{
    Vec4Diff d(*a, *b);

    return SQRTF(d.x * d.x + d.y * d.y + d.z * d.z);
}

/* |a - b| with the difference a temporary at the caller's level (the
   operator's result, in statement order) */
static inline float Dist3V(const V4 &d)
{
    return SQRTF(d.x * d.x + d.y * d.y + d.z * d.z);
}
#define Dist3T(a, b) Dist3V(*(const V4 *)(a) - *(const V4 *)(b))

/* |d| one inline deeper (its sqrt slot after the depth-2 ones) */
static inline float Dist3W(const V4 &d)
{
    return Dist3V(d);
}
#define Dist3TW(a, b) Dist3W(*(const V4 *)(a) - *(const V4 *)(b))

/* 0 .. k, not seeded (inlined) */
static inline float Rand_Scaled(float k)
{
    return (float)rand() * RAND_UNIT * k;
}

/* a in -pi .. pi (inlined) */
static inline float Angle_Wrapped(float a)
{
    float r = a - (float)FTOI(a * INV_TWO_PI) * TWO_PI;

    if (!(r <= PI))
        r = r - TWO_PI;
    else if (r < -PI)
        r = TWO_PI + r;
    return r;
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

/* f eased toward target over its time (inlined) */
static inline float CamFilter_Step(CamFilter *f, float target, float dt)
{
    float t = FMIN(dt, f->time);

    f->k = t / f->time;
    f->value = f->value + f->k * (target - f->value);
    return f->value;
}

/* f at v (FLT_MAX: kept) (inlined) */
static inline void CamFilter_Jump(CamFilter *f, float v)
{
    if (v != FLT_BIG)
        f->value = v;
}

/* f at v (FLT_MAX: kept), eased over time from here (inlined) */
static inline void CamFilter_Restart(CamFilter *f, float v, float time)
{
    if (v != FLT_BIG)
        f->value = v;
    f->time = time;
    f->k = 1.0f;
}

/* the position filters at p, eased over time (inlined) */
static inline void PreRace_RestartPos(QuadzillaCameraPreRace *self, const Vec4 *p, float time)
{
    CamFilter_Restart(self->filters[PRC_FILTER_X], p->x, time);
    CamFilter_Restart(self->filters[PRC_FILTER_Y], p->y, time);
    CamFilter_Restart(self->filters[PRC_FILTER_Z], p->z, time);
}

/* p kept 2 above the ground (inlined) */
static inline void PreRace_AboveGround(QuadzillaCameraPreRace *self, Vec4 *p)
{
    Vec4 g;

    Vec4_Default(&g);
    g = *p;
    Terrain_GetGround(self->terrain, &g, NULL, 0, NULL);
    p->y = FMAX(p->y, g.y + 2.0f);
}

/* the swing's axis: across the line from the center to to, in the
   vertical plane, through the vector class: a block macro, its
   temporaries take their slots in statement order at the caller's level */
#define PreRace_SwingAxisV(self) \
    { \
        *(V4 *)&(self)->center = (*(V4 *)&(self)->to + *(V4 *)&(self)->from) / 2.0f; \
        *(V4 *)&(self)->axis = V4_Cross2(V4_Cross2(V4_Normalized(*(V4 *)&(self)->to - *(V4 *)&(self)->center), *(V4 *)&s_axisY), \
                                        V4_Normalized(*(V4 *)&(self)->to - *(V4 *)&(self)->center)); \
        (self)->angle = PI; \
    }

/* 0x0030b040 (336 B) */
QuadzillaCameraPreRace *QuadzillaCameraPreRace_ctor(QuadzillaCameraPreRace *self)
{
    s32 i;

    SimpleCutSceneCamera_ctor(&self->base);
    self->base.base.vptr = PRC_VTABLE;
    Vec4_Default(&self->spanA);
    Vec4_Default(&self->spanB);
    Vec4_Default(&self->pos);
    VU0_SET_DEFAULT_ARRAY(&self->corners[0], &self->corners[4]);
    Vec4_Default(&self->from);
    Vec4_Default(&self->to);
    Vec4_Default(&self->dir);
    Vec4_Default(&self->lookAt);
    Vec4_Default(&self->center);
    Vec4_Default(&self->axis);
    Vec4_Default(&self->lookFrom);
    self->handOff = 1;
    self->shot = PRC_SHOT_TRACK;
    self->corner = 0;
    self->segCount = 1;
    self->seg = 0;
    self->firstSeg = 0;
    for (i = 0; i < 4; i++)
        self->segStart[i] = 0;
    self->speed = 6.0f;
    self->step = 1;
    self->period = 8.0f;
    self->duration = 1.0f;
    self->timeLeft = 0.0f;
    self->angle = 0.0f;
    self->fovFrom = 85.0f;
    self->base.fov = 85.0f;
    self->fovTo = 85.0f;
    self->field_1e8 = 0;
    self->event = NULL;
    self->terrain = NULL;
    self->filters[0] = NULL;
    self->filters[1] = NULL;
    self->filters[2] = NULL;
    self->filters[3] = NULL;
    self->filters[4] = NULL;
    self->filters[5] = NULL;
    self->filters[6] = NULL;
    self->filtered = 1;
    self->primed = 0;
    return self;
}

/* 0x0030b190 (240 B) vtable slot 4: the filters */
QuadzillaCameraPreRace *QuadzillaCameraPreRace_dtor(QuadzillaCameraPreRace *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PRC_VTABLE;
        if (self->filters[0] != NULL)
            Mem_Delete(self->filters[0]);
        if (self->filters[1] != NULL)
            Mem_Delete(self->filters[1]);
        if (self->filters[2] != NULL)
            Mem_Delete(self->filters[2]);
        if (self->filters[3] != NULL)
            Mem_Delete(self->filters[3]);
        if (self->filters[4] != NULL)
            Mem_Delete(self->filters[4]);
        if (self->filters[5] != NULL)
            Mem_Delete(self->filters[5]);
        if (self->filters[6] != NULL)
            Mem_Delete(self->filters[6]);
        SimpleCutSceneCamera_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0030b280 (752 B) smooth playing, the filters (the look-at's slower),
   the event's flyover "tracks\<track><event code><n>.vub" (a5, a6 not
   used); loop: the flyover's segment again and again */
int QuadzillaCameraPreRace_Init(QuadzillaCameraPreRace *self, void *event,
                                struct QuadzillaCameraController *controller, s32 handOff,
                                s32 loop, s32 a5, s32 a6)
{
    char path[0x108];
    char code[8];

    (void)a5;
    (void)a6;
    SimpleCutSceneCamera_Play2(&self->base, NULL, 0, NULL, 1);
    self->filters[PRC_FILTER_X] = CamFilter_New(0.0f, 0.3f, 81);
    self->filters[PRC_FILTER_Y] = CamFilter_New(0.0f, 0.3f, 82);
    self->filters[PRC_FILTER_Z] = CamFilter_New(0.0f, 0.3f, 83);
    self->filters[PRC_FILTER_LOOK_X] = CamFilter_New(0.0f, 0.6f, 84);
    self->filters[PRC_FILTER_LOOK_Y] = CamFilter_New(0.0f, 0.6f, 85);
    self->filters[PRC_FILTER_LOOK_Z] = CamFilter_New(0.0f, 0.6f, 86);
    self->filters[PRC_FILTER_FOV] = CamFilter_New(0.0f, 0.4f, 87);
    self->event = event;
    self->controller = controller;
    self->handOff = handOff;
    self->terrain = SCENE_TERRAIN(EVENT_SCENE(event));
    QuadzillaSettings_GetEventCode(GAME()->settings, code, -1);
    snprintf(path, 0x104, "%s%s%s", "tracks\\", SET_TRACK(), code);
    QuadzillaCameraPreRace_LoadSegments(self, path, NULL);
    self->base.loop = loop;
    return 1;
}

/* a vector's xyz stored member by member (inlined) */
static inline void Vec3_FromV4(Vec3 *d, const Vec4 &s)
{
    d->x = s.x;
    d->y = s.y;
    d->z = s.z;
}

/* 0x0030b570 (1356 B) the segments base1.vub .. base4.vub (each made from
   its .vue first when missing; up to the first missing or of another
   version) as one track, every position offset by offset, each
   segment's first frame kept. 0 without any. The frames add to those
   counted before (as the original). */
int QuadzillaCameraPreRace_LoadSegments(QuadzillaCameraPreRace *self, const char *base,
                                        const Vec4 *offset)
{
    Vec4 off;
    char path[0x110], vue[0x110];
    char *dot;
    Vec4 a, b, c;
    s32 header[3], k, i, j, m, done, n;
    s64 f;

    k = 0;
    off = s_origin;
    if (offset != NULL)
        off = *offset;
    SimpleCutSceneCamera_FreeTrack(&self->base);
    self->segCount = 0;
    done = 0;
    while (!done) {
        if (self->segCount >= 4) {
            done = 1;
            continue;
        }
        snprintf(path, 0x104, "%s%d.vub", base, self->segCount + 1);
        if (File_Exists(g_fileReader, path)) {
            self->segCount++;
        } else {
            strcpy(vue, path);
            {
                char *s;

                for (s = dot = vue; *dot++ != '\0';)          /* one past the NUL */
                    ;
                do {
                    dot--;
                } while (dot != s && *dot != '.');
            }
            dot = (*dot == '.') ? dot : NULL;
            if (dot != NULL)
                strcpy(dot, ".vue");
            else
                strcat(vue, ".vue");
            if (File_Exists(g_fileReader, vue))
                SimpleCutSceneCamera_ConvertVue(&self->base, vue, path);
            else
                done = 1;
            continue;
        }
        f = File_Open(g_fileReader, path, "rb");
        Stream_Read(g_fileReader, f, header, 12, 1);
        if (header[0] != 2) {
            File_Close(g_fileReader, f);
            done = 1;
        } else {
            File_Close(g_fileReader, f);
            self->base.frameCount += header[1];
        }
    }
    if (self->segCount != 0) {
        n = (s32)self->base.frameCount;
        self->base.dirs = (Vec3 *)__construct_new_array(Mem_Alloc(n * 12 + 0x10, kFile, 179),
                                                        (void *)Vec3_ctor, NULL, 12, n);
        n = (s32)self->base.frameCount;
        self->base.ups = (Vec3 *)__construct_new_array(Mem_Alloc(n * 12 + 0x10, kFile, 180),
                                                       (void *)Vec3_ctor, NULL, 12, n);
        n = (s32)self->base.frameCount;
        self->base.positions = (Vec3 *)__construct_new_array(Mem_Alloc(n * 12 + 0x10, kFile, 181),
                                                             (void *)Vec3_ctor, NULL, 12, n);
        self->base.fovs = (float *)Mem_Alloc((s32)self->base.frameCount << 2, kFile, 182);
    } else {
        return 0;
    }
    for (i = 0; i < self->segCount; i++) {
        self->segStart[i] = k;
        snprintf(path, 0x104, "%s%d.vub", base, i + 1);
        s32 hdr[3];
        s32 rows, cols;
        s64 f;

        f = File_Open(g_fileReader, path, "rb");
        Stream_Read(g_fileReader, f, hdr, 12, 1);
        rows = hdr[1];
        cols = hdr[2];
        Vec4_Default(&a);
        Vec4_Default(&b);
        Vec4_Default(&c);
        for (j = 0; j < rows; j++) {
            for (m = 0; m < cols; m++) {
                Stream_Read(g_fileReader, f, &a, 12, 1);
                Stream_Read(g_fileReader, f, &b, 12, 1);
                Stream_Read(g_fileReader, f, &c, 12, 1);
                Stream_Read(g_fileReader, f, &self->base.fovs[k], 4, 1);
                c.x += off.x;
                c.y += off.y;
                c.z += off.z;
                Vec3_FromV4(&self->base.dirs[k], a);
                Vec3_FromV4(&self->base.ups[k], b);
                Vec3_FromV4(&self->base.positions[k], c);
                k++;
            }
        }
        File_Close(g_fileReader, f);
    }
    return 1;
}

/* a track frame's vector, toward the next by t (inlined three times):
   the original's v[frame] + (v[next] - v[frame]) * t through 3-vector
   temporaries, v[frame] read again for the sum */
/* the 3-vector temporaries (a class each, inlined) */
struct Vec3Diff : Vec3 {
    Vec3Diff(const Vec3 &a, const Vec3 &b) { VEC3_SET(this, a.x - b.x, a.y - b.y, a.z - b.z); }
};
struct Vec3Scaled : Vec3 {
    Vec3Scaled(const Vec3 &v, float k) { VEC3_SET(this, k * v.x, k * v.y, k * v.z); }
};
struct Vec3Sum : Vec3 {
    Vec3Sum(const Vec3 &a, const Vec3 &b) { VEC3_SET(this, a.x + b.x, a.y + b.y, a.z + b.z); }
};

/* p as a vector, w 1 (inlined) */
static inline void Vec4_From3(Vec4 *out, const Vec3 &p)
{
    out->x = p.x;
    out->y = p.y;
    out->z = p.z;
    out->w = 1.0f;
}

/* the track's frame lerped toward next: v[frame] + (v[next] - v[frame]) t
   through 3-vector temporaries, v[frame] read again for the sum (inlined) */
static inline void Track_Lerp(Vec4 *out, Vec3 *const *arr, const s32 *frame, s32 next, float t)
{
    Vec4_From3(out, Vec3Sum((*arr)[*frame], Vec3Scaled(Vec3Diff((*arr)[next], (*arr)[*frame]), t)));
}


/* the original's vector temporaries (by value, inlined: each use has its
   own): k v, w 1 */
static inline void Vec4_Scaled(Vec4 *r, const Vec4 *v, float k)
{
    VEC4_SET(r, k * v->x, k * v->y, k * v->z, 1.0f);
}

/* a - b, w 1 */
static inline void Vec4_Diff(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
    VEC4_SET(r, a->x - b->x, a->y - b->y, a->z - b->z, 1.0f);
}

/* p += v speed dt (through two temporaries) */
static inline void PreRace_AddTo(Vec4 *p, const Vec4 &b)
{
    p->x = p->x + b.x;
    p->y = p->y + b.y;
    p->z = p->z + b.z;
}

/* p += v speed dt (through two temporaries) */
static inline void PreRace_Move(Vec4 *p, const Vec4 *v, float speed, float dt)
{
    PreRace_AddTo(p, Vec4Scaled(Vec4Scaled(*v, speed), dt));
}

/* |a - b| (of a temporary) */
static inline float PreRace_Dist(const Vec4 *a, const Vec4 *b)
{
    Vec4 d;

    Vec4_Diff(&d, a, b);
    return Length3(&d);
}

/* a vector divided by d */
struct Vec4Over : Vec4 {
    Vec4Over(const Vec4 &v, float d) { float k = 1.0f / d; VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};

/* 0x0030bac0 (5080 B) vtable slot 3, by shot: the flyover's frame for the
   time (kept in its segment, the next one entered; between frames by
   lerp, its direction and up given); the pan along to its corner (kept
   2 above the ground; the next corner at the corner or past it); the
   orbit round the center (a turn in pi period / 2 s); the swing round onto the player's camera (the race started 2.2 s
   before its end, the first-person rider shown at it; kept above the
   ground and falling no faster than to 0.7 of its height a frame); a
   freeze's swing. The view eased by the filters (taken as it is the
   first frame). The next shot after the flyover or a freeze. */
void QuadzillaCameraPreRace_GetView(QuadzillaCameraPreRace *self, s32 *lookSet, float dt,
                                    Vec4 *pos, Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up,
                                    float *roll)
{
    SimpleCutSceneCamera *cs = &self->base;
    Vec4 d, look, upv;
    float t, a, dist, y, inv;
    s32 done, next, lo, f, e;

    Vec4_Default(&d);
    Vec4_Default(&look);
    upv = s_axisY;
    done = 0;
    switch (self->shot) {
    case PRC_SHOT_TRACK:
        cs->time = cs->time + dt;
        cs->frame = (s32)(u64)(cs->time * cs->fps);       /* __fixunssfdi */
        f = cs->frame;
        e = cs->endFrame;
        lo = self->segStart[self->seg];
        f = (lo < f) ? f : lo;
        cs->frame = f = (f < e) ? f : e;
        if (self->segCount > self->seg + 1 && cs->frame >= self->segStart[self->seg + 1]) {
            self->seg = self->seg + 1;
            self->primed = 0;
        }
        if (cs->frame >= cs->endFrame)
            done = 1;
        next = cs->frame + 1;
        if (next > cs->endFrame ||
            (self->segCount > self->seg + 1 && next >= self->segStart[self->seg + 1])) {
            next = cs->frame - 1;
            t = -(cs->time * cs->fps - (float)cs->frame);
        } else {
            t = cs->time * cs->fps - (float)cs->frame;
        }
        Vec4_From3(&d, Vec3Sum(cs->dirs[cs->frame], Vec3Scaled(Vec3Diff(cs->dirs[next], cs->dirs[cs->frame]), t)));
        Vec4_From3(&upv, Vec3Sum(cs->ups[cs->frame], Vec3Scaled(Vec3Diff(cs->ups[next], cs->ups[cs->frame]), t)));
        Vec4_From3(&self->pos, Vec3Sum(cs->positions[cs->frame], Vec3Scaled(Vec3Diff(cs->positions[next], cs->positions[cs->frame]), t)));
        cs->fov = cs->fovs[cs->frame];
        *lookSet = 0;
        break;
    case PRC_SHOT_PAN: {
        Vec4 g;

        PreRace_AddTo(&self->pos, Vec4Scaled(Vec4Scaled(self->dir, self->speed), dt));
        Vec4_Default(&g);
        g = self->pos;
        Terrain_GetGround(self->terrain, &g, NULL, 0, NULL);
        if (self->pos.y < g.y + 2.0f) {
            self->pos.y = g.y + 2.0f;
            QuadzillaCameraPreRace_SetPath(self, &self->pos, &self->to, 0);
        }
        if (Length3(Vec4Diff(self->to, self->pos)) < 0.2f ||
            Length3(Vec4Diff(self->pos, self->from)) > Length3(Vec4Diff(self->to, self->from)))
            QuadzillaCameraPreRace_SetPath(self, NULL, NULL, 1);
        look = self->lookAt;
        *lookSet = 1;
        cs->fov = self->fovTo;
        break;
    }
    case PRC_SHOT_ORBIT: {
        Vec4 n;

        self->pos.y = self->from.y;
        n = Vec4Diff(self->pos, self->center);
        dist = Length3(&n);
        Normalized(&n, &n);
        a = Angle_Wrapped(dt / 0.25f / self->period);
        Vec4_RotateAbout(&s_axisY, &n, &n, a);
        self->pos = Vec4Sum(self->center, Vec4Scaled(n, dist));
        {
            Vec4 g;                                 /* PreRace_AboveGround's, written out */

            Vec4_Default(&g);
            g = self->pos;
            Terrain_GetGround(self->terrain, &g, NULL, 0, NULL);
            self->pos.y = FMAX(self->pos.y, g.y + 2.0f);
        }
        look = self->lookAt;
        *lookSet = 1;
        cs->fov = self->fovTo;
        break;
    }
    case PRC_SHOT_TO_PLAYER:
        self->timeLeft = FMAX(self->timeLeft - dt, 0.0f);
        static float s_startAt = 2.2f;    /* 0x004b7d80 (function-local, set once to 2.2); gp-0x796c */
        if (self->timeLeft < s_startAt && (STATE_FLAGS(EVENT_STATE(self->event)) & 0x80) == 0 &&
            SET_ATTRACT() == 0)
            EVENT_STARTED(self->event) = 1;
        a = self->angle * (self->timeLeft / self->duration);
        if (a <= 0.0f) {
            self->pos = self->to;
            look = self->lookAt;
            cs->fov = self->fovTo;
            if (SET_CAM_MODE(0) == QCC_MODE_FIRST_PERSON)
                {
                    u8 *rider = (u8 *)RACERS_VEHICLE(EVENT_RACERS(self->event), 0)->rider;

                    *(s32 *)(rider + 0x4d0) = 1;
                }
        } else {
            Vec4 n, p, g;

            n = Vec4Diff(self->to, self->center);
            dist = Length3(&n);
            Vec4_RotateAbout(&self->axis, &n, &n, a);
            Normalized(&n, &n);
            p = Vec4Sum(self->center, Vec4Scaled(n, dist));
            g = p;
            Terrain_GetGround(self->terrain, &g, NULL, 0, NULL);
            y = FMAX(p.y, g.y + 2.0f);
            p.y = FMAX(y, self->pos.y * 0.7f);
            self->pos = p;
            look = Vec4Over(Vec4Sum(Vec4Scaled(self->lookAt, self->duration - self->timeLeft),
                                      Vec4Scaled(self->lookFrom, self->timeLeft)),
                              self->duration);
            cs->fov = (self->fovFrom * self->timeLeft +
                       self->fovTo * (self->duration - self->timeLeft)) / self->duration;
        }
        *lookSet = 1;
        break;
    case PRC_SHOT_FREEZE:
        self->timeLeft = FMAX(self->timeLeft - dt, 0.0f);
        a = self->angle * (self->timeLeft / self->duration);
        if (a <= 0.0f) {
            self->pos = self->to;
            done = 1;
            look = self->lookAt;
            cs->fov = self->fovTo;
        } else {
            Vec4 n;

            n = Vec4Diff(self->to, self->center);
            dist = Length3(&n);
            Vec4_RotateAbout(&self->axis, &n, &n, a);
            Normalized(&n, &n);
            self->pos = Vec4Sum(self->center, Vec4Scaled(n, dist));
            look = Vec4Over(Vec4Sum(Vec4Scaled(self->lookAt, self->duration - self->timeLeft),
                                      Vec4Scaled(self->lookFrom, self->timeLeft)),
                              self->duration);
            cs->fov = (self->fovFrom * self->timeLeft +
                       self->fovTo * (self->duration - self->timeLeft)) / self->duration;
        }
        *lookSet = 1;
        break;
    case PRC_SHOT_PLAY:
    case 3:
        break;
    }
    if (self->filtered != 0) {
        switch (self->primed) {
        default:
            self->pos.x = CamFilter_Step(self->filters[PRC_FILTER_X], self->pos.x, dt);
            self->pos.y = CamFilter_Step(self->filters[PRC_FILTER_Y], self->pos.y, dt);
            self->pos.z = CamFilter_Step(self->filters[PRC_FILTER_Z], self->pos.z, dt);
            look.x = CamFilter_Step(self->filters[PRC_FILTER_LOOK_X], look.x, dt);
            look.y = CamFilter_Step(self->filters[PRC_FILTER_LOOK_Y], look.y, dt);
            look.z = CamFilter_Step(self->filters[PRC_FILTER_LOOK_Z], look.z, dt);
            cs->fov = CamFilter_Step(self->filters[PRC_FILTER_FOV], cs->fov, dt);
            break;
        case 0:
            CamFilter_Jump(self->filters[PRC_FILTER_X], self->pos.x);
            CamFilter_Jump(self->filters[PRC_FILTER_Y], self->pos.y);
            CamFilter_Jump(self->filters[PRC_FILTER_Z], self->pos.z);
            CamFilter_Jump(self->filters[PRC_FILTER_LOOK_X], look.x);
            CamFilter_Jump(self->filters[PRC_FILTER_LOOK_Y], look.y);
            CamFilter_Jump(self->filters[PRC_FILTER_LOOK_Z], look.z);
            CamFilter_Jump(self->filters[PRC_FILTER_FOV], cs->fov);
            self->primed = 1;
            break;
        }
    }
    if (pos != NULL)
        *pos = self->pos;
    if (dir != NULL)
        *dir = d;
    if (up != NULL)
        *up = upv;
    if (fov != NULL)
        *fov = cs->fov;
    if (roll != NULL)
        *roll = 0.0f;
    *lookAt = look;
    if (done)
        QuadzillaCameraPreRace_Next(self, dt);
}

/* 0x0030cea0 (612 B) the shot over: a loop's segment again; in training
   the intro over; after a freeze the replay's camera back (snapped,
   named); after the flyover the swing onto the player's camera, or
   (handOff 0) a pan (5 in 6, when the racers are within 150) or an
   orbit */
void QuadzillaCameraPreRace_Next(QuadzillaCameraPreRace *self, float dt)
{
    if (self->base.loop != 0) {
        QuadzillaCameraPreRace_Restart(self);
        return;
    }
    if (SET_EVENT_TYPE() == EVENT_TRAINING) {
        EVENT_INTRO_DONE(GAME()->event) = 1;
    } else {
        switch (self->shot) {
        case PRC_SHOT_TRACK:
            if (self->handOff != 0) {
                QuadzillaCameraPreRace_Cue(self, PRC_SHOT_TO_PLAYER, 1, 0, dt);
            } else {
                if (Dist3(&self->spanA, &self->spanB) < 150.0f) {
                    QuadzillaCameraPreRace_Cue(self, (Random_Range(0, 5) != 0) ? PRC_SHOT_PAN : PRC_SHOT_ORBIT,
                                               1, 0, 0.0f);
                } else {
                    QuadzillaCameraPreRace_Cue(self, PRC_SHOT_ORBIT, 1, 0, 0.0f);
                }
            }
            break;
        case PRC_SHOT_FREEZE:
            {
                s32 mode = self->mode;

                QuadzillaCameraController_SetMode(self->controller, mode, self->preset, 1, 1, 0);
            }
            break;
        }
    }
}

/* 0x0030d110 (40 B) the loop's segment from its start */
void QuadzillaCameraPreRace_Restart(QuadzillaCameraPreRace *self)
{
    self->seg = self->firstSeg;
    self->base.time = (float)self->base.startFrame / self->base.fps;
    self->primed = 0;
}

/* 0x0030d140 (48 B) the corners placed, the camera at the first */
void QuadzillaCameraPreRace_Prime(QuadzillaCameraPreRace *self)
{
    QuadzillaCameraPreRace_PlaceCorners(self);
    self->from = self->pos = self->corners[0];
}

/* a racer's position (inlined) */
#define Racer_Position(racers, i, p) \
    do { \
    SoultreeObject_GetPosition(VEHICLE_MODEL(RACERS_VEHICLE((racers), (i))), (p)); \
    } while (0)

/* p + side k3 +- fwd k2 + up k1, the scales random at least 8, 8 and
   lift (drawn up, fwd, side) (inlined four times) */
/* FMAX one and two inlines deeper: a corner's three clamps take their result slots in that depth order */
static inline float CPR_FMax2(float a, float b)
{
    return FMAX(a, b);
}

static inline float CPR_FMax3(float a, float b)
{
    return CPR_FMax2(a, b);
}

static inline void Corner_PlaceAhead(V4 *out, const V4 &p, const V4 &side, const V4 &fwd, const V4 &upv,
                              float lift, s32 ahead)
{
    float ku, kf, ks;

    ku = FMAX(Rand_Scaled(15.0f), lift);
    V4 u(ku * upv.x, ku * upv.y, ku * upv.z, 1.0f);

    kf = CPR_FMax2(Rand_Scaled(30.0f), 8.0f);
    V4 f(kf * fwd.x, kf * fwd.y, kf * fwd.z, 1.0f);

    ks = CPR_FMax3(Rand_Scaled(25.0f), 8.0f);
    V4 s(ks * side.x, ks * side.y, ks * side.z, 1.0f);

    V4 a(p.x + s.x, p.y + s.y, p.z + s.z, 1.0f);
    V4 b(a.x + f.x, a.y + f.y, a.z + f.z, 1.0f);
    V4 c(b.x + u.x, b.y + u.y, b.z + u.z, 1.0f);

    *out = c;
}

static inline void Corner_PlaceBehind(V4 *out, const V4 &p, const V4 &side, const V4 &fwd, const V4 &upv,
                              float lift, s32 ahead)
{
    float ku, kf, ks;

    ku = FMAX(Rand_Scaled(15.0f), lift);
    V4 u(ku * upv.x, ku * upv.y, ku * upv.z, 1.0f);

    kf = CPR_FMax2(Rand_Scaled(30.0f), 8.0f);
    V4 f(kf * fwd.x, kf * fwd.y, kf * fwd.z, 1.0f);

    ks = CPR_FMax3(Rand_Scaled(25.0f), 8.0f);
    V4 s(ks * side.x, ks * side.y, ks * side.z, 1.0f);

    V4 a(p.x + s.x, p.y + s.y, p.z + s.z, 1.0f);
    V4 b(a.x - f.x, a.y - f.y, a.z - f.z, 1.0f);
    V4 c(b.x + u.x, b.y + u.y, b.z + u.z, 1.0f);

    *out = c;
}

static inline void Corner_SetAhead(V4 *out, const V4 &p, const V4 &side, const V4 &fwd, const V4 &upv, float lift, s32 ahead)
{
    Corner_PlaceAhead(out, p, side, fwd, upv, lift, ahead);
}

static inline void Corner_SetBehind(V4 *out, const V4 &p, const V4 &side, const V4 &fwd, const V4 &upv, float lift, s32 ahead)
{
    Corner_PlaceBehind(out, p, side, fwd, upv, lift, ahead);
}

/* 0x0030d170 (3224 B) the two racers farthest apart (the human ones in
   the attract mode; else the first, or the last human one's place), the
   second on the first's right; four corners around them, each to the
   outside of its racer (ahead of both, then behind), above the ground */
void QuadzillaCameraPreRace_PlaceCorners(QuadzillaCameraPreRace *self)
{
    Vec4 fwdA, upA, sideA, fwdB, upB, sideB, pa, pb, a, b, t;
    s32 i, j;
    QuadzillaVehicle *va, *vb, *tv;
    u8 *racers;
    float best, len;

    Vec4_Default(&fwdA);
    Vec4_Default(&upA);
    Vec4_Default(&sideA);
    Vec4_Default(&fwdB);
    Vec4_Default(&upB);
    Vec4_Default(&sideB);
    Vec4_Default(&pa);
    Vec4_Default(&pb);
    Vec4_Default(&a);
    Vec4_Default(&b);
    best = 0.0f;
    va = vb = NULL;
    for (i = 0; i < RACERS_COUNT(EVENT_RACERS(self->event)) - 1; i++) {
        if (SET_ATTRACT() != 0 && SET_HUMAN(i) == 0)
            continue;
        Racer_Position(EVENT_RACERS(self->event), i, &pa);
        for (j = i + 1; j < RACERS_COUNT(EVENT_RACERS(self->event)); j++) {
            if (SET_ATTRACT() != 0 && SET_HUMAN(j) == 0)
                continue;
            Racer_Position(EVENT_RACERS(self->event), j, &pb);
            len = Length3(Vec4Diff(pb, pa));
            if (len > best) {
                va = RACERS_VEHICLE(EVENT_RACERS(self->event), i);
                a = pa;
                vb = RACERS_VEHICLE(EVENT_RACERS(self->event), j);
                b = pb;
                best = len;
            }
        }
    }
    if (va == NULL || vb == NULL) {
        racers = EVENT_RACERS(self->event);
        va = vb = RACERS_VEHICLE(racers, 0);
        if (SET_ATTRACT() != 0) {
            s32 k;

            i = 0;
            for (k = 0; k < RACERS_COUNT(racers); k++) {
                if (SET_HUMAN(k) != 0)
                    i = k;
            }
        }
        /* else i as the search left it (as the original) */
        Racer_Position(EVENT_RACERS(self->event), i, &pa);
        a = b = pa;
    }
    t = VEHICLE_MODEL(va)->world[0];
    if (VU0_DOT3(&(const Vec4 &)Vec4Diff(b, a), &t) < 0.0f) {                    /* b on a's left: swapped */
        pa = a;
        a = b;
        b = pa;
        tv = va;
        va = vb;
        vb = tv;
    }
    SoultreeObject_GetAxesIn(VEHICLE_MODEL(va), NULL, &fwdA, &upA);
    Vec4_RotateAbout(&upA, &fwdA, &sideA, -1.5707964f);
    SoultreeObject_GetAxesIn(VEHICLE_MODEL(vb), NULL, &fwdB, &upB);
    Vec4_RotateAbout(&upB, &fwdB, &sideB, 1.5707964f);
    Corner_SetAhead((V4 *)&self->corners[0], (V4 &)a, (V4 &)sideA, (V4 &)fwdA, (V4 &)upA, 2.0f, 1);
    Corner_SetAhead((V4 *)&self->corners[1], (V4 &)b, (V4 &)sideB, (V4 &)fwdB, (V4 &)upB, 2.0f, 1);
    Corner_SetBehind((V4 *)&self->corners[2], (V4 &)b, (V4 &)sideB, (V4 &)fwdB, (V4 &)upB, 4.0f, 0);
    Corner_SetBehind((V4 *)&self->corners[3], (V4 &)a, (V4 &)sideA, (V4 &)fwdA, (V4 &)upA, 4.0f, 0);
    {
        Vec4 g;

        Vec4_Default(&g);
        for (i = 0; i < 4; i++) {
            *(V4 *)&g = ((V4 *)self->corners)[i];
            Terrain_GetGround(self->terrain, &g, NULL, 0, NULL);
            self->corners[i].y = FMAX(self->corners[i].y, g.y + 2.0f);
        }
    }
    self->spanA = a;
    self->spanB = b;
}

/* 0x0030de10 (232 B) the pan from .. to; next: from here to the next
   corner the pan's way round */
void QuadzillaCameraPreRace_SetPath(QuadzillaCameraPreRace *self, const Vec4 *from,
                                    const Vec4 *to, s32 next)
{
    Vec4 d;

    if (next != 0) {
        self->corner = self->corner + self->step;
        if (self->corner > 3)
            self->corner = 0;
        if (self->corner < 0)
            self->corner = 3;
        self->from = self->pos;
        self->to = self->corners[self->corner];
    } else {
        self->from = *from;
        self->to = *to;
    }
    VEC4_SET(&d, self->to.x - self->from.x, self->to.y - self->from.y, self->to.z - self->from.z, 1.0f);
    self->dir = d;
    VU0_NORMALIZE(&self->dir, &self->dir);
    self->pos = self->from;
}

/* 0x0030df00 (5808 B) shot cued (the filters eased again): the flyover
   (restart: from the start; 0 without one); the plain track; a pan from
   a random corner (nearest: from here, toward the nearest) the way round
   at random; an orbit of 12 .. 25 s round the racers' middle or the
   crowd's flashes (in the attract mode round the racers within 150, or
   the followed one), from a random side and height; the swing from 18
   behind the first racer's left onto the player's camera (2.5 s); a
   freeze (unfiltered, set up by Freeze). 1 */
int QuadzillaCameraPreRace_Cue(QuadzillaCameraPreRace *self, s32 shot, s32 restart,
                               s32 nearest, float dt)
{
    Vec4 flash, d, g, p, fwd, upv, back, ground;
    SoultreeNode *model;
    float best, len, dist, lo, hi, minD, maxD, y;
    s32 i, j, found;
    s32 off;

    self->filtered = 1;
    self->primed = 0;
    switch (shot) {
    case PRC_SHOT_TRACK:
        if (self->base.positions == NULL)
            return 0;
        if (restart != 0) {
            SimpleCutSceneCamera_Start(&self->base, NULL);
            self->seg = 0;
            self->firstSeg = 0;
        }
        CamFilter_Restart(self->filters[PRC_FILTER_X], self->base.positions[0].x, 0.3f);
        CamFilter_Restart(self->filters[PRC_FILTER_Y], self->base.positions[0].y, 0.3f);
        CamFilter_Restart(self->filters[PRC_FILTER_Z], self->base.positions[0].z, 0.3f);
        break;
    case PRC_SHOT_PLAY:
        SimpleCutSceneCamera_Start(&self->base, NULL);
        break;
    case PRC_SHOT_PAN:
        self->step = (Random_Range(0, 1) != 0) ? 1 : -1;
        if (nearest) {
            best = 9999.0f;
            for (j = 0; j < 4; j++) {
                Vec4 diff;

                VEC4_SET(&diff, self->corners[j].x - self->pos.x, self->corners[j].y - self->pos.y,
                         self->corners[j].z - self->pos.z, 1.0f);
                len = Length3(&diff);
                if (len < best) {
                    self->corner = j;
                    best = len;
                }
            }
            self->from = self->pos;
        } else {
            {
                s32 pick = Random_Range(0, 3);
                self->from = ((Vec4 *)((u8 *)self + 0xd0))[pick];
                pick += self->step;
                self->corner = pick;
            }
            if (self->corner > 3)
                self->corner = 0;
            if (self->corner < 0)
                self->corner = 3;
        }
        *(V4 *)&self->lookAt = (*(V4 *)&self->spanA + *(V4 *)&self->spanB) / 2.0f;
        self->lookAt.y += 3.0f;
        self->speed = 6.0f;
        self->fovTo = 80.0f;
        QuadzillaCameraPreRace_SetPath(self, &self->from, &self->corners[self->corner], 0);
        PreRace_RestartPos(self, &self->from, 0.025f);
        break;
    case PRC_SHOT_ORBIT:
        self->fovTo = 80.0f;
        self->period = (float)Random_Range(12, 25);
        Vec4_Default(&flash);
        found = QuadzillaScene_CrowdCenter((struct QuadzillaScene *)EVENT_SCENE(self->event), &flash,
                                           &dist);
        if (SET_ATTRACT() != 0) {
            if (Dist3TW(&self->spanA, &self->spanB) < 150.0f) {
                *(V4 *)&self->lookAt = (*(V4 *)&self->spanA + *(V4 *)&self->spanB) / 2.0f;
                self->lookAt.y += 3.0f;
                self->center = self->lookAt;
                minD = found ? Dist3TW(&self->spanA, &self->lookAt) + 4.0f : 10.0f;
                maxD = (found) ? Dist3TW(&self->spanA, &self->lookAt) + 10.0f : 120.0f;
            } else {
                Racer_Position(EVENT_RACERS(self->event), SET_FOLLOWED(), &self->lookAt);
                self->lookAt.y += 3.0f;
                minD = 8.0f;
                self->center = self->lookAt;
                maxD = (float)(found ? 14 : 100);
            }
            dist = (float)Random_Range((s32)minD, (s32)maxD);
            lo = 0.0f;
            hi = 5.0f;
        } else {
            *(V4 *)&self->lookAt = (*(V4 *)&self->spanA + *(V4 *)&self->spanB) / 2.0f;
            if (found) {
                self->center = flash;
                i = Random_Range(0, (s32)(dist / 2.0f));
                i = (i > 30) ? i : 30;
                dist = (float)i;
            } else {
                self->center = self->lookAt;
                {
                    s32 corner = Random_Range(0, 3);


                    dist = Dist3T(&self->corners[corner], &self->center);
                }
            }
            lo = -30.0f;
            hi = 60.0f;
        }
        Vec4_Default(&d);
        Vec4_RotateAbout(&s_axisY, &s_axisX, &d,
                         Angle_Wrapped((float)Random_Range(0, 360) * DEG_TO_RAD));
        Normalized(&d, &d);
        g = (V4 &)self->from = (V4 &)self->center + (V4 &)d * dist;
        Terrain_GetGround(self->terrain, &g, NULL, 0, NULL);
        self->from.y += (float)Random_Range((s32)lo, (s32)hi);
        self->from.y = FMAX(self->from.y, g.y + 2.0f);
        self->pos = self->from;
        PreRace_RestartPos(self, &self->from, 0.025f);
        break;
    case PRC_SHOT_TO_PLAYER:
        model = VEHICLE_MODEL(RACERS_VEHICLE(EVENT_RACERS(self->event), 0));
        Vec4_Default(&p);
        Vec4_Default(&fwd);
        Vec4_Default(&upv);
        SoultreeObject_GetPosition(model, &p);
        SoultreeObject_GetAxesIn(model, NULL, &fwd, &upv);
        Normalized(&fwd, &fwd);
        QuadzillaCameraController_GetView(self->controller, -1, -1, &self->to, &self->lookAt,
                                          &self->fovTo, dt);
        Vec4_Default(&back);
        Vec4_RotateAbout(&s_axisY, &fwd, &back, -0.78539807f);
        Normalized(&back, &back);
        static float s_behind = 18.0f;                   /* 0x004b7d88, guarded */
        static float s_lift = 2.0f;                      /* 0x004b7d90, guarded */
        (V4 &)self->from = (V4 &)p + (V4 &)back * s_behind;
        ground = self->from;
        Terrain_GetGround(self->terrain, &ground, NULL, 0, NULL);
        y = FMAX(self->from.y + s_lift, ground.y);
        self->from.y = y;
        self->from.y = y + s_lift;
        self->pos = self->from;
        static float s_lookLift = 3.0f;                  /* 0x004b7d98, guarded */
        self->lookFrom = p;
        self->lookFrom.y = self->lookFrom.y + s_lookLift;
        self->fovFrom = 90.0f;
        static float s_swing = 2.5f;                     /* 0x004b7da0, guarded */
        self->timeLeft = self->duration = s_swing;
        PreRace_SwingAxisV(self);
        PreRace_RestartPos(self, &self->from, 0.5f);
        break;
    case PRC_SHOT_FREEZE:
        self->filtered = 0;
        break;
    }
    self->shot = shot;
    return 1;
}

/* 0x0030f5b0 (196 B) the flyover's segment seg (offset), played to its
   end */
void QuadzillaCameraPreRace_PlaySegment(QuadzillaCameraPreRace *self, s32 seg,
                                        const Vec4 *offset)
{
    s32 start;
    s64 last;

    self->seg = seg;
    self->firstSeg = seg;
    start = self->segStart[seg];
    if (self->segCount > seg + 1)
        last = self->segStart[seg + 1] - 1;
    else
        last = (u64)self->base.frameCount - 1;
    QuadzillaCameraPreRace_Cue(self, PRC_SHOT_TRACK, 0, 0, 0.0f);
    SimpleCutSceneCamera_StartRange(&self->base, start, last, offset);
}


/* 0x0030f680 (764 B) a freeze set up: the swing from camera's view onto
   the controller's view in mode and preset (afterwards its camera),
   over duration */
void QuadzillaCameraPreRace_Freeze(QuadzillaCameraPreRace *self, Camera *camera, s32 mode,
                                   s32 preset, float dt, float duration)
{
    QuadzillaCameraController_GetView(self->controller, mode, preset, &self->to, &self->lookAt,
                                      &self->fovTo, dt);
    self->mode = mode;
    self->preset = preset;
    self->pos = self->from = camera->pos;
    *(V4 *)&self->lookFrom = *(V4 *)&camera->pos + V4_Normalized(*(V4 *)&camera->dir) * 30.0f;
    self->fovFrom = camera->fov;
    self->duration = duration;
    self->timeLeft = duration;
    PreRace_SwingAxisV(self);
}

/* 0x0030f980 (632 B) vtable slot 0: a freeze pauses the game; else the
   corners placed and the flyover (none: a pan or an orbit), the overlays
   cleared, only the first listener heard */
void QuadzillaCameraPreRace_Enter(QuadzillaCameraPreRace *self, const CameraState *from,
                                  s32 arg)
{
    s32 i;

    (void)from;
    (void)arg;
    if (self->shot == PRC_SHOT_FREEZE) {
        ((Game *)g_gameConfig)->paused = 1;
        return;
    }
    QuadzillaCameraPreRace_Prime(self);
    if (!QuadzillaCameraPreRace_Cue(self, PRC_SHOT_TRACK, 1, 0, 0.0f)) {
        if (Dist3(&self->spanA, &self->spanB) < 150.0f)
            QuadzillaCameraPreRace_Cue(self, (Random_Range(0, 5) != 0) ? PRC_SHOT_PAN : PRC_SHOT_ORBIT,
                                       1, 0, 0.0f);
        else
            QuadzillaCameraPreRace_Cue(self, PRC_SHOT_ORBIT, 1, 0, 0.0f);
    }
    if (EVENT_OVERLAYS(self->event) != NULL)
        QuadzillaOverlayManager_Clear(EVENT_OVERLAYS(self->event));
    for (i = 1; i < ((Game *)g_gameConfig)->sound->listenerCount; i++) {
        if (((Game *)g_gameConfig)->sound->listeners[i] != NULL)
            ((Game *)g_gameConfig)->sound->listeners[i]->enabled = 0;
    }
}

/* 0x0030fc00 (208 B) vtable slot 1: the state's look-at the filters'; a
   freeze unpauses the game and cues the flyover again; else the
   listeners heard again */
void QuadzillaCameraPreRace_Leave(QuadzillaCameraPreRace *self, CameraState *state)
{
    s32 i;
    AuralScape *sound;

    memset(state, 0, 0x60);
    state->lookX = &self->filters[PRC_FILTER_LOOK_X]->value;
    state->lookY = &self->filters[PRC_FILTER_LOOK_Y]->value;
    state->lookZ = &self->filters[PRC_FILTER_LOOK_Z]->value;
    if (self->shot == PRC_SHOT_FREEZE) {
        ((Game *)g_gameConfig)->paused = 0;
        QuadzillaCameraPreRace_Cue(self, PRC_SHOT_TRACK, 1, 0, 0.0f);
        return;
    }
    {
        for (i = 1; i < ((Game *)g_gameConfig)->sound->listenerCount; i++) {
            sound = ((Game *)g_gameConfig)->sound;
            if (sound->listeners[i] != NULL)
                sound->listeners[i]->enabled = 1;
        }
    }
    (void)s_axisZ;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x0043d4d8 */
static const void *SimpleCutSceneCamera_typeinfo_bases[] = { /* 0x0043d4f8 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleCutSceneCamera_typeinfo[2] = { "SimpleCutSceneCamera", SimpleCutSceneCamera_typeinfo_bases }; /* 0x0043d508 */
static const void *QuadzillaPreRaceCamera_typeinfo_bases[] = { /* 0x0043d510 */
    (void *)CameraBehavior_typeinfo, 0, (void *)SimpleCutSceneCamera_typeinfo, 0, 0, 0,
};
static const void *QuadzillaPreRaceCamera_typeinfo[2] = { "QuadzillaPreRaceCamera", QuadzillaPreRaceCamera_typeinfo_bases }; /* 0x0043d528 */
void CameraBehavior_Update(struct CameraBehavior *);
void *QuadzillaPreRaceCamera_vtable[] = {     /* 0x0045fa90 */
    (void *)QuadzillaPreRaceCamera_typeinfo, 0, (void *)QuadzillaCameraPreRace_Enter,
    (void *)QuadzillaCameraPreRace_Leave, (void *)CameraBehavior_Update,
    (void *)QuadzillaCameraPreRace_GetView, (void *)QuadzillaCameraPreRace_dtor,
};
