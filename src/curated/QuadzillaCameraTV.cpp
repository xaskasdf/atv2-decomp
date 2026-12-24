/* QuadzillaCameraTV.cpp - curated reconstruction of TU
 * "QuadzillaCameraTV.cpp" (0x31b3d0-0x31c58f, asserts at 0x444ec0):
 * QuadzillaCameraTV (vtable 0x45ffe0 : SimpleTVCamera; see
 * curated/quadzilla_camera.h), the track's TV cameras read from its ".tv"
 * file: cuts to the nearest of the cameras listed after the current one
 * (to the nearest of all when its time is up), the odds of the chase
 * cameras taking over, a shake when a racer roars past, the field of view
 * eased; only the first listener heard meanwhile. QuadzillaThrillCamera.cpp
 * ends before it; QuadzillaCameraWreck.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/quadzilla_game.h"     /* the event, the settings */
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/sound_emitters.h"     /* AuralScape: the listeners */
#include "curated/parameter_block.h"
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* g_gameConfig, Mem_*, snprintf */
#include "curated/v4.h"

extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0 */
extern s32   QuadzillaSettings_GetEventCode(struct QuadzillaSettings *self, char *out,
                                            s32 event);                         /* 0x0021ca20 */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */

static const char kFile[] = "QuadzillaCameraTV.cpp";

#define TV_VTABLE               (QuadzillaTVCamera_vtable)
#define FLT_BIG                 3.4028235e38f
#define RAND_UNIT               4.656613e-10f   /* 1 / 2^31 */
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS_U8(off)        (*(u8 *)((u8 *)GAME()->settings + (off)))
#define SETTINGS_TRACK          ((char *)GAME()->settings + 0x584)  /* the track's name */
#define EVENT_RACERS()          (*(u8 **)((u8 *)GAME()->event + 0x40))   /* QuadzillaRacers */
#define RACERS_COUNT(r)         (*(s32 *)((r) + 0x88))
#define RACERS_VEHICLE(r, i)    ((*(QuadzillaVehicle ***)((r) + 0x34))[i])

/* the vector header (static initializer 0x00450a70) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7f20 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7f30 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7f40 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7f50 (not used) */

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

/* the squared distance from t to p (inlined) */
static inline float Dist2(const Vec4 *t, const Vec4 *p)
{
    float dx = t->x - p->x, dy = t->y - p->y, dz = t->z - p->z;

    return (dx * dx + dy * dy) + dz * dz;
}

/* 0x0031b3d0 (140 B) */
QuadzillaCameraTV *QuadzillaCameraTV_ctor(QuadzillaCameraTV *self)
{
    Vec4 none;

    SimpleTVCamera_ctor(&self->base);
    self->base.base.vptr = TV_VTABLE;
    Vec4_Default(&self->spotPos);
    Vec4_Default(&self->shake);
    self->odds = NULL;
    self->links = NULL;
    self->fovFilter = NULL;
    none.w = 1.0f;
    none.x = 0.0f;
    none.y = 0.0f;
    none.z = 0.0f;
    self->shake = none;
    self->shakeTime = 0.0f;
    self->shakeElapsed = 0.0f;
    self->shaking = 0;
    self->shakeMag = 0.0f;
    self->shakeRacer = -1;
    self->switchTimer = -1.0f;
    self->snapFov = 0;
    return self;
}

/* 0x0031b460 (236 B) the odds, the cuts, the filter */
QuadzillaCameraTV *QuadzillaCameraTV_dtor(QuadzillaCameraTV *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = TV_VTABLE;
        if (self->odds != NULL)
            Mem_Free(self->odds, kFile, 44);
        if (self->links != NULL) {
            for (i = 0; i < self->base.spotCapacity; i++) {
                if (self->links[i].next != NULL)
                    Mem_FreeUntagged(self->links[i].next);
            }
            Mem_FreeUntagged(self->links);
        }
        if (self->fovFilter != NULL)
            Mem_Delete(self->fovFilter);
        SimpleTVCamera_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0031b550 (1488 B) the cameras (once) from "<dir><track><event>.tv":
   "NumberOfCameras" spots - their position, fields of view, zone, shot,
   hold chance, cuts and odds; the wait times. 0 when the file cannot be
   read or a camera has no cuts */
int QuadzillaCameraTV_Load(QuadzillaCameraTV *self, const char *dir)
{
    char path[0x104];
    ParameterBlock pb;
    Vec4 pos;
    char section[0x10];
    char key[0x40];
    Vec4 look, up;
    Vec4 def;
    char event[8];
    float nearFov, farFov, farDist, nearDist;
    s32 zone;
    float hold;
    CamFilter *f;
    s32 i, j;
    s32 r;

    ParameterBlock_ctor(&pb);
    if (self->base.spotCapacity != 0) {
        r = 1;
        ParameterBlock_dtor(&pb, -1);
        return r;
    }
    {
        QuadzillaSettings_GetEventCode(GAME()->settings, event, -1);
        snprintf(path, sizeof(path), "%s%s%s.tv", dir, SETTINGS_TRACK, event);
        if (!ParameterBlock_Open(&pb, path, 0)) {
            r = 0;
            ParameterBlock_dtor(&pb, -1);
            return r;
        }
        ParameterBlock_SelectSection(&pb, "CameraPositions");
        ParameterBlock_GetInt(&pb, "NumberOfCameras", 0, &self->base.spotCapacity);
        ParameterBlock_GetFloat(&pb, "CameraSwitchMinWaitTimer", 2.0f, &self->minWait);
        ParameterBlock_GetFloat(&pb, "CameraSwitchMaxWaitTimer", 8.0f, &self->maxWait);
        self->base.spots = (TVSpot *)Mem_AllocTemp(self->base.spotCapacity * 0x50, kFile, 88);
        self->odds = (TVModeOdds *)Mem_AllocTemp(self->base.spotCapacity << 5, kFile, 89);
        self->links = (TVLinks *)Mem_Alloc(self->base.spotCapacity << 3, kFile, 90);
        f = (CamFilter *)Mem_New(0x14, kFile, 92);
        if (f != NULL) {
            f->value = 0.0f;
            f->time = 0.4f;
            f->max = FLT_BIG;
            f->min = -FLT_BIG;
            f->k = 1.0f;
        }
        self->fovFilter = f;
        Vec4_Default(&pos);
        for (i = 0; i < self->base.spotCapacity; i++) {
            snprintf(section, sizeof(section), "Camera%d", i + 1);
            ParameterBlock_SelectSection(&pb, section);
            {
                float *d;

                def.w = 1.0f;
                d = &def.x;
                def.x = 0.0f;
                def.y = 0.0f;
                def.z = 0.0f;
                ParameterBlock_GetVector(&pb, "Position", d, &pos.x);
            }
            ParameterBlock_GetFloat(&pb, "FOV", -1.0f, &nearFov);
            if (-1.0f == nearFov) {
                ParameterBlock_GetFloat(&pb, "MaxFOV", 70.0f, &nearFov);
                ParameterBlock_GetFloat(&pb, "MinFOV", 10.0f, &farFov);
            } else {
                farFov = nearFov;
            }
            ParameterBlock_GetFloat(&pb, "MaxFOVDistance", 200.0f, &farDist);
            ParameterBlock_GetFloat(&pb, "MinFOVDistance", 20.0f, &nearDist);
            ParameterBlock_GetInt(&pb, "InitialZone", -1, &zone);
            ParameterBlock_GetInt(&pb, "NumNextCameras", 0, &self->links[i].count);
            if (self->links[i].count > 0) {
                self->links[i].next = (s32 *)Mem_Alloc(self->links[i].count << 2, kFile, 125);
                for (j = 0; j < self->links[i].count; j++) {
                    snprintf(key, sizeof(key), "NextCamera%d", j + 1);
                    ParameterBlock_GetInt(&pb, key, -1, &self->links[i].next[j]);
                    self->links[i].next[j]--;
                }
            } else {
                r = 0;
                ParameterBlock_dtor(&pb, -1);
                return r;
            }
            Vec4_Default(&look);
            Vec4_Default(&up);
            ParameterBlock_GetVector(&pb, "Look", &s_origin.x, &look.x);
            ParameterBlock_GetVector(&pb, "Up", &s_origin.x, &up.x);
            ParameterBlock_GetFloat(&pb, "Stationary", 0.0f, &hold);
            SimpleTVCamera_AddSpot(&self->base, &pos, nearFov, farFov, farDist, nearDist, hold, zone, &look, &up);
            ParameterBlock_GetInt(&pb, "Chase1", 0, &self->odds[i].odds[0]);
            ParameterBlock_GetInt(&pb, "Chase2", 0, &self->odds[i].odds[1]);
            ParameterBlock_GetInt(&pb, "Slot1", 0, &self->odds[i].odds[2]);
            ParameterBlock_GetInt(&pb, "Slot2", 0, &self->odds[i].odds[3]);
            ParameterBlock_GetInt(&pb, "Classic", 0, &self->odds[i].odds[4]);
            ParameterBlock_GetInt(&pb, "LookBack", 0, &self->odds[i].odds[5]);
            ParameterBlock_GetInt(&pb, "FirstPerson", 0, &self->odds[i].odds[6]);
            ParameterBlock_GetInt(&pb, "Blur", 0, &self->odds[i].odds[7]);
        }
        r = 1;
        ParameterBlock_dtor(&pb, -1);
        return r;
    }
}

/* 0x0031bb30 (20 B) no camera yet, its time up */
void QuadzillaCameraTV_Reset(QuadzillaCameraTV *self)
{
    self->base.spot = -1;
    self->switchTimer = -1.0f;
}

/* 0x0031bb50 (996 B) SimpleTVCamera vtable slot 7, once minWait has
   passed on a camera: the nearest of its cuts while its time lasts (taken
   when nearer than it), else the nearest of all (the last cut found
   instead when within twice its distance; the first camera at the
   start). On a cut: no shake, the field of view jumps, the shot held by
   the camera's odds, the time reset. Its position into out; 1 on a cut */
int QuadzillaCameraTV_ChooseSpot(QuadzillaCameraTV *self, const Vec4 *target, Vec4 *out, float dt)
{
    SimpleTVCamera *tv = &self->base;
    s32 changed;
    s32 next, i;
    float best2, d2;

    static float s_cutDist2 = FLT_BIG;    /* 0x004b7f60 (function-local, set once to FLT_MAX); gp-0x794c */
    static s32 s_cut = -1;    /* 0x004b7f68 (function-local, set once to -1); gp-0x7948 */
    static s32 s_nearest = -1;    /* 0x004b7f70 (function-local, set once to -1); gp-0x7944 */
    self->switchTimer = self->switchTimer - dt;
    if (self->maxWait - self->switchTimer < self->minWait)
        return 0;
    changed = 0;
    if (tv->spot < 0 || self->switchTimer < 0.0f) {
        if (tv->spot == -1) {
            next = 0;
        } else {
            s_nearest = -1;
            best2 = FLT_BIG;
            for (i = 0; i < tv->spotCapacity; i++) {
                d2 = Dist2(target, &tv->spots[i].pos);
                if (!(best2 <= d2)) {
                    best2 = d2;
                    s_nearest = i;
                }
            }
            if (s_cutDist2 < 2.0f * best2)
                next = s_cut;
            else
                next = s_nearest;
        }
        if (next != tv->spot) {
            tv->lastSpot = tv->spot;
            changed = 1;
            tv->spot = next;
        }
    } else {
        s_cutDist2 = FLT_BIG;
        s_cut = -1;
        for (i = 0; i < self->links[tv->spot].count; i++) {
            d2 = Dist2(target, &tv->spots[self->links[tv->spot].next[i]].pos);
            if (d2 < s_cutDist2) {
                s_cutDist2 = d2;
                s_cut = self->links[tv->spot].next[i];
            }
        }
        d2 = Dist2(target, &tv->spots[tv->spot].pos);
        if (!(d2 <= s_cutDist2)) {
            tv->lastSpot = tv->spot;
            changed = 1;
            tv->spot = s_cut;
        }
    }
    self->spotPos = tv->spots[tv->spot].pos;
    *out = tv->spots[tv->spot].pos;
    if (changed) {
        self->shakeTime = 0.0f;
        self->shakeElapsed = 0.0f;
        self->shaking = 0;
        self->shakeMag = 0.0f;
        self->shakeRacer = -1;
        self->snapFov = 1;
        {
            float r = RAND_UNIT * (float)rand();

            tv->holdShot = 100.0f * r < tv->spots[tv->spot].holdChance;
        }
        self->switchTimer = self->maxWait;
    }
    return changed;
}

/* f's value set to v unless FLT_MAX (inlined) */
static inline void CamFilter_SetValue(CamFilter *f, float v)
{
    if (v != FLT_BIG)
        f->value = v;
}

/* f eased towards target for dt (inlined) */
static inline float CamFilter_Step(CamFilter *f, float target, float dt)
{
    float t = FMIN(dt, f->time);

    f->k = t / f->time;
    f->value = f->value + f->k * (target - f->value);
    return f->value;
}

/* 0x0031bf40 (648 B) vtable slot 3: SimpleTVCamera's; then a shake (a
   random offset fading over its length, every other frame, the camera
   back on its spot between) and the field of view eased (jumping after a
   cut) */
void QuadzillaCameraTV_GetView(QuadzillaCameraTV *self, s32 *lookSet, float dt, Vec4 *pos,
                               Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    float x, y, k;

    SimpleTVCamera_GetView(&self->base, lookSet, dt, pos, lookAt, fov, dir, up, roll);
    QuadzillaCameraTV_CheckShake(self);
    if (self->shaking) {
        if (0.0f != self->shake.x) {
            *pos = self->spotPos;
            self->shake.x = 0.0f;
        } else {
            x = RAND_UNIT * (float)rand();
            y = RAND_UNIT * (float)rand();
            {
                V4 r(x, y, RAND_UNIT * (float)rand(), 1.0f);

                Normalized(&r, &r);
                k = 1.0f - self->shakeElapsed / self->shakeTime;
                *(V4 *)&self->shake = (r * k) * self->shakeMag;
            }
            pos->x += self->shake.x;
            pos->y += self->shake.y;
            pos->z += self->shake.z;
        }
        self->shakeElapsed = self->shakeElapsed + dt;
        if (!(self->shakeElapsed < self->shakeTime)) {
            self->shakeTime = 0.0f;
            self->shakeElapsed = 0.0f;
            self->shaking = 0;
            self->shakeMag = 0.0f;
            self->shakeRacer = -1;
        }
    }
    if (self->snapFov != 0) {
        CamFilter_SetValue(self->fovFilter, *fov);
        self->snapFov = 0;
    } else {
        *fov = CamFilter_Step(self->fovFilter, *fov, dt);
    }
}

/* 0x0031c1d0 (196 B) the current camera's odds of the chase cameras */
void QuadzillaCameraTV_GetOdds(QuadzillaCameraTV *self, s32 *out)
{
    out[0] = self->odds[self->base.spot].odds[0];
    out[1] = self->odds[self->base.spot].odds[1];
    out[2] = self->odds[self->base.spot].odds[2];
    out[3] = self->odds[self->base.spot].odds[3];
    out[4] = self->odds[self->base.spot].odds[4];
    out[5] = self->odds[self->base.spot].odds[5];
    out[6] = self->odds[self->base.spot].odds[6];
    out[7] = self->odds[self->base.spot].odds[7];
}

/* 0x0031c2a0 (36 B) SimpleTVCamera vtable slot 5: the current camera (the
   controller chooses it) */
void QuadzillaCameraTV_GetPosition(Vec4 *out, QuadzillaCameraTV *self, const Vec4 *target,
                                   const Vec4 *velocity, float dt)
{
    (void)target;
    (void)velocity;
    (void)dt;
    *out = self->base.spots[self->base.spot].pos;
}

/* |v| (inlined) */
static inline float Len3(const Vec4 *v)
{
    return SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z);
}

/* 0x0031c2d0 (476 B) a shake from the first racer (a human one unless
   all are) within 55 of the camera at 170 ft/s or more, not the last one
   to shake it: up to 0.45 s and 14, more the faster and nearer */
void QuadzillaCameraTV_CheckShake(QuadzillaCameraTV *self)
{
    s32 i;
    u8 *racers = EVENT_RACERS();
    QuadzillaVehicle *v;
    Vec4 p, vel;
    float speed, d2, k;
    float nearK, fastK;
    float dx, dy, dz;

    for (i = 0; i < RACERS_COUNT(racers); i++) {
        if (GAME()->settings->network != 0 && GAME()->settings->padUsed[i] == 0)
            continue;
        v = RACERS_VEHICLE(racers, i);
        if (v->wreckState != 0)
            continue;
        Vec4_Default(&p);
        SoultreeObject_GetPosition(v->base.base.body->model, &p);
        vel = v->base.base.body->velocity;
        dx = self->spotPos.x - p.x;
        dy = self->spotPos.y - p.y;
        dz = self->spotPos.z - p.z;
        speed = Len3(&vel);
        d2 = (dx * dx + dy * dy) + dz * dz;
        if (d2 <= 3025.0f && !(speed < 170.0f) && i != self->shakeRacer) {
            nearK = 1.0f - d2 / 3025.0f;
            fastK = (speed - 170.0f) / 170.0f;
            k = fastK * nearK;
            k = FMIN(1.0f, k);
            self->shakeTime = 0.45f * k;
            self->shakeElapsed = 0.0f;
            self->shaking = 1;
            self->shakeMag = 14.0f * k;
            self->shakeRacer = i;
            return;
        }
    }
}

/* 0x0031c4b0 (72 B) vtable slot 0: only the first listener heard */
void QuadzillaCameraTV_Enter(QuadzillaCameraTV *self, const CameraState *from, s32 arg)
{
    s32 i;

    (void)self;
    (void)from;
    (void)arg;
    for (i = 1; i < ((Game *)g_gameConfig)->sound->listenerCount; i++) {
        if (((Game *)g_gameConfig)->sound->listeners[i] != NULL)
            ((Game *)g_gameConfig)->sound->listeners[i]->enabled = 0;
    }
}

/* 0x0031c500 (140 B) vtable slot 1: no shake; the listeners heard again */
void QuadzillaCameraTV_Leave(QuadzillaCameraTV *self, CameraState *state)
{
    s32 i;

    memset(state, 0, 0x60);
    self->shakeTime = 0.0f;
    self->shakeElapsed = 0.0f;
    self->shaking = 0;
    self->shakeMag = 0.0f;
    self->shakeRacer = -1;
    for (i = 1; i < ((Game *)g_gameConfig)->sound->listenerCount; i++) {
        if (((Game *)g_gameConfig)->sound->listeners[i] != NULL)
            ((Game *)g_gameConfig)->sound->listeners[i]->enabled = 1;
    }
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00445078 */
static const void *SimpleTVCamera_typeinfo_bases[] = {       /* 0x00445090 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleTVCamera_typeinfo[2] = { "SimpleTVCamera", SimpleTVCamera_typeinfo_bases };      /* 0x004450a0 */
static const void *QuadzillaTVCamera_typeinfo_bases[] = {    /* 0x004450b0 */
    (void *)CameraBehavior_typeinfo, 0, (void *)SimpleTVCamera_typeinfo, 0, 0, 0,
};
static const void *QuadzillaTVCamera_typeinfo[2] = { "QuadzillaTVCamera", QuadzillaTVCamera_typeinfo_bases };   /* 0x004450c8 */
void CameraBehavior_Update(struct CameraBehavior *);
float SimpleTVCamera_GetFov(struct SimpleTVCamera *, struct Vec4 const *);
void SimpleTVCamera_GetLookAt(struct Vec4 *, struct SimpleTVCamera *, struct Vec4 const *);
void *QuadzillaTVCamera_vtable[] = {          /* 0x0045ffe0 */
    (void *)QuadzillaTVCamera_typeinfo, 0, (void *)QuadzillaCameraTV_Enter, (void *)QuadzillaCameraTV_Leave,
    (void *)CameraBehavior_Update, (void *)QuadzillaCameraTV_GetView, (void *)SimpleTVCamera_GetLookAt,
    (void *)(void (*)(struct Vec4 *, struct QuadzillaCameraTV *, struct Vec4 const *, struct Vec4 const *, float))QuadzillaCameraTV_GetPosition,
    (void *)SimpleTVCamera_GetFov, (void *)QuadzillaCameraTV_ChooseSpot,
};
