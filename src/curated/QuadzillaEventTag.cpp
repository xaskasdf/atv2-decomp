/* QuadzillaEventTag.cpp - curated reconstruction of TU
 * "QuadzillaEventTag.cpp" (0x244ac0-0x24756f, its name at 0x42f990): tag
 * (curated/quadzilla_event.h) - TagEvent, a QuadzillaEvent with a ball
 * (TagBall, a PhysicsObject) the racers chase: the carrier ("it") scores
 * 250 points a second; a touch takes the ball from it (it is safe for 2
 * s, its last holder half a second after a drop); a wreck or a long time
 * under water loses it; a ball off the terrain is thrown back, one lost in
 * the water put back on land. Its interface thunks close the TU.
 * Toy.cpp ends before it; RaceStatus.cpp follows.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers_* */
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController, QCC_MODE_FIRST_PERSON */
#include "curated/psx_audio.h"          /* PSXSoundGroup_DestroySound, SOUND_SLOT_PLAY */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf, g_renderer */
#include "curated/v4.h"
#include "curated/vec4_make.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fmodf(float x, float y);                                           /* 0x003694d8 */
extern float fabsf(float x);                                                    /* abs.s */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern int   Vec4_RotateAbout(const Vec4 *axis, const Vec4 *v, Vec4 *out, float angle); /* 0x0012b550 */
extern void  CollisionObject_AddContact(CollisionObject *self, CollisionObject *other); /* 0x00120220 */
extern void  CollisionObject_ClearContacts(CollisionObject *self);              /* 0x00120360 */
extern void  SoultreeObject_SetOrientation(SoultreeNode *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, const Vec4 *p);   /* 0x001657c0 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern int   Terrain_Intersect(struct Terrain *self, const Vec4 *from, const Vec4 *to,
                               Vec4 *hit, void *a4, void *a5, void *a6);        /* 0x00169b60 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern int   PhysicsObject_Tick(PhysicsObject *self, float dt);                 /* 0x00170ca0 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
/* the overlays' (QuadzillaOverlays.cpp) and the objectives' comparisons
   (QuadzillaObjectives.cpp; not yet curated) */
extern int   Objectives_ComparePoints(const void *a, const void *b);            /* 0x002fa120 the
                                                                                   records' points
                                                                                   (+0x104), the
                                                                                   higher first */
extern int   Objectives_CompareIndex(const void *a, const void *b);             /* 0x002fa200 the
                                                                                   lower first */

static const char kFile[] = "QuadzillaEventTag.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RB_CALL(b, slot, T)     VIRTUAL_CALL((b), base.vptr, (slot), T)
#define ST_CALL(n, slot)        VIRTUAL_CALL(((SoultreeNode *)(n)), vptr, (slot), void (*)(SoultreeNode *))( \
                                    (SoultreeNode *)(n))
/* a collision object's search interface (its vptr at +0x10) */
#define CO_ICALL(c, slot)       VIRTUAL_CALL_AT(8, (slot), void (*)(void *))(  (u8 *)(c) + 8)
#define CO_ISLOT_ON             0x18
#define CO_ISLOT_OFF            0x20
#define RENDERER_SYNC() \
    (VIRTUAL_CALL_AT(0x50, 0x24, void (*)(void *, int))(g_renderer, 0))
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define TAG_POINTS              250     /* a whole second with the ball */
#define TAG_SAFE                2.0f    /* s the carrier can't be tagged */
#define TAG_REGRAB_MS           500.0f  /* the last holder's wait after a drop */
#define SOULTREE_HIDDEN         0x04    /* SoultreeNode.search.flags */
#define RIDER_TRICK_TIME(r)     (*(float *)((u8 *)(r) + 0x3fc)) /* the rider's (QuadzillaRider) */
#define RIDER_WEIGHTS_A(r)      ((float *)((u8 *)(r) + 0x4f4))  /* [0x18] its pose's */
#define RIDER_WEIGHTS_B(r)      ((float *)((u8 *)(r) + 0x554))  /* [0x18] the rest pose's */

/* the overlay manager's (QuadzillaOverlayManager, not yet curated) */
#define OVERLAYS_INFO_TEXT(o)   OVERLAYS_FIELD(o, infoText)
#define OVERLAYS_TRICKS(o)      ((GameObject **)((QuadzillaOverlayManager *)((o)))->tricks)   /* a player's trick text */
#define OVERLAYS_TRICKS_AT(o, i)      ((GameObject *)((QuadzillaOverlayManager *)((o)))->tricks[i])
#define OVERLAYS_COMPASSES(o)   ((GameObject **)((QuadzillaOverlayManager *)((o)))->compasses)
#define OVERLAYS_COMPASSES_AT(o, i)   ((GameObject *)((QuadzillaOverlayManager *)((o)))->compasses[i])
#define OVERLAYS_MENU(o)        OVERLAYS_FIELD(o, summary)
#define OVERLAYS_BALL(o)        ((GameObject **)((QuadzillaOverlayManager *)((o)))->tagItTexts)  /* a player's ball arrow */
#define OVERLAYS_BALL_AT(o, i)        ((GameObject *)((QuadzillaOverlayManager *)((o)))->tagItTexts[i])

/* the vector header (static initializer 0x0044fa50) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7b60 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7b70 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7b80 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7b90 (not used) */

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined; as
   Game.cpp's) */
static inline u32 Timer_Ms(void)
{
    u32 c, n;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* v at length 1, its w kept (VU0 RSQRT; inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = !(d <= 0.0f) ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* (0, 0, 0, 1) (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* |a - b| (0 for a == b; inlined) */
static inline float Vec4_Distance(const Vec4 *a, const Vec4 *b)
{
    Vec4 v;
    float d, r;

    VEC4_SET(&v, a->x - b->x, a->y - b->y, a->z - b->z, 1.0f);
    d = v.x * v.x + v.y * v.y + v.z * v.z;
    if (d == 0.0f)
        r = 0.0f;
    else
        r = 1.0f / RSQRTF(1.0f, d);
    return r;
}

/* x in -pi .. pi (inlined) */
static inline float WrapPi(float x)
{
    float r = x - (float)FTOI(x * 0.15915494f) * 6.2831855f;

    if (!(r <= 3.1415927f))
        return r - 6.2831855f;
    if (r < -3.1415927f)
        return 6.2831855f + r;
    return r;
}

/* 0x00244ac0 (420 B) no ball yet: it on the rack 0.5 ft back and 2.5 up */
TagEvent *TagEvent_ctor(TagEvent *volatile self, int active)
{
    s32 i;

    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = TAGEVENT_VTABLE;
    self->base.iface.vptr = TAGEVENT_VTABLE2;
    Vec4_Default(&self->ballStart);
    self->ball = NULL;
    self->carrier = NULL;
    self->it = 0;
    self->ballBack = -0.5f;
    self->ballUp = 2.5f;
    self->lastChange = Timer_Ms();
    for (i = 0; i < 4; i++) {
        self->stats[i].hold = 0.0f;
        self->stats[i].total = 0.0f;
        self->stats[i].best = 0.0f;
        self->stats[i].scored = 0.0f;
    }
    self->order = NULL;
    self->beep = NULL;
    return self;
}

/* 0x00244c70 (164 B) */
TagEvent *TagEvent_dtor(TagEvent *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = TAGEVENT_VTABLE;
        self->base.iface.vptr = TAGEVENT_VTABLE2;
        if (self->order != NULL)
            Mem_Free(self->order, kFile, 62);
        if (self->beep != NULL)
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->beep);
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00244d20 (452 B) vtable slot 10: the event's, then the beep, the ball
   (with a shadow; a child), the order and the radars pointed at it. NULL
   on a failure */
GameObject *TagEvent_Initialize(TagEvent *self)
{
    QuadzillaScene *scene;
    void *p;
    s32 zone;
    s32 i;

    if (QuadzillaEvent_Initialize(&self->base) != NULL) {
        if (!(!GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(TagEvent *))(self))) {
            QuadzillaAudio_LoopSound(&self->beep, "tagBeep.vag", 1, GAME()->sfxGroup);
            p = Mem_New(0x1b0, kFile, 83);
            if (p != NULL)
                p = (__typeof__(p))TagBall_ctor((TagBall *)p, 1);
            self->ball = (__typeof__(self->ball))p;
            scene = self->base.scene;
            zone = scene->base.zone;
            if (TagBall_Create(self->ball, s_origin, s_axisX, s_axisY, scene->base.terrain,
                               scene->base.water, scene->base.visSpaces[zone],
                               scene->base.collSpaces[zone]) != NULL) {
                QuadzillaScene_AssignShadow(self->base.scene, self->ball->base.body->model, NULL,
                                            self->base.scene->field_654);
                GameObject_AddChild(&self->base.base, &self->ball->base.base, GOEVENT_TICK);
                self->order = (s32 *)Mem_AllocTemp(self->base.players << 2, kFile, 104);
                for (i = 0; i < self->base.players; i++)
                    self->order[i] = i;
                for (i = 0; i < self->base.players; i++) {
                    if (OVERLAYS_COMPASSES_AT(self->base.overlays, i) != NULL)
                        QuadzillaCompass_AddTarget(OVERLAYS_COMPASSES_AT(self->base.overlays, i),
                                                   &self->ball->base.body->position);
                }
                RetrieveTweak_Run(NULL);
                return &self->base.base;
            }
        }
    }
    return NULL;
}

/* a vector constructed as the VU0 default (0, 0, 0, 1): a static of this type is guarded */
struct TagVec4 : Vec4 {
    TagVec4() { VU0_SET_DEFAULT(this); }
};

/* v += d (x, y, z; inlined) */
static inline void Tag_AddTo(Vec4 *v, const Vec4 &d)
{
    v->x += d.x;
    v->y += d.y;
    v->z += d.z;
}

/* a - b (x, y, z, w 1) as a temporary that measures itself */
struct TagSpan : Vec4 {
    TagSpan(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x - b.x, a.y - b.y, a.z - b.z, 1.0f); }
    float Length() const
    {
        float d, r;

        d = x * x + y * y + z * z;
        if (d == 0.0f)
            r = 0.0f;
        else
            r = 1.0f / RSQRTF(1.0f, d);
        return r;
    }
};

/* 0x00244ef0 (2688 B) vtable slot 12: the event's; a ball off the terrain
   thrown back. With a carrier: its time and points; a wreck drops the
   ball; mid-stunt it may pop loose (1 in 4); a loose ball is pulled within
   2.3 ft of it and picked up once low and slower; a held one rides its
   rack. Then (the carrier past its 2 s) a racer touching the ball or the
   carrier takes it - not its last holder for 0.5 s. 1 */
int TagEvent_Tick(TagEvent *self, float dt)
{
    float dist;
    QuadzillaVehicle *v;
    s32 i;

    QuadzillaEvent_Tick(&self->base, dt);
    if (QuadzillaScene_IsOffTerrain(self->base.scene,
                                    self->base.scene->crowdPresent ? 0.0f : 110.0f, &self->ball->base.body->position))
        TagBall_ThrowBack(self->ball, self->base.scene);

    if (self->carrier != NULL) {
        QuadzillaVehicle *quad;
        TagStats *st;

        st = &((TagStats *)self->stats)[self->it];
        st->hold += dt;
        self->stats[self->it].total += dt;
        st = &((TagStats *)self->stats)[self->it];
        if ((s32)st->scored != (s32)st->total * TAG_POINTS) {
            REC_POINTS(RACERS_VEHICLES(self->base.racers)[self->it]->base.base.driver) =
                REC_POINTS(RACERS_VEHICLES(self->base.racers)[self->it]->base.base.driver) +
                (float)((s32)st->total * TAG_POINTS - (s32)st->scored);
            st = &((TagStats *)self->stats)[self->it];
            st->scored = (float)((s32)st->total * TAG_POINTS);
            GO_CALL(self, EVENT_SLOT_SCORED, void (*)(TagEvent *, void *))(
                self, self->carrier->base.base.driver);
        }
        quad = self->carrier;
        if (quad->wreckState != 0) {
            TagEvent_DropBall(self, 1, NULL);
        } else if ((REC_FLAGS(quad->base.base.driver) & RECF_TRICK) && self->ball->held &&
                   RIDER_TRICK_TIME(quad->rider) <= dt &&
                   !((float)rand() * 4.656613e-10f <= 0.75f)) {
            Vec4 p;
            Vec4 q;

            /* knocked loose mid-stunt */
            Vec4_Default(&p);
            Vec4_Default(&q);
            static float s_popLift = 3.0f;      /* 0x004a7ba0 (guard 0x004614e4) */

            SoultreeObject_GetPositionIn(self->ball->base.body->model, NULL, &p);
            SoultreeObject_GetPositionIn(self->carrier->base.base.body->model, NULL, &q);
            p.y = q.y + 2.0f;
            SoultreeObject_SetPositionVal(self->ball->base.model, &p);
            self->ball->base.body->velocity = self->carrier->base.base.body->velocity;
            self->ball->base.body->velocity.y += s_popLift;
            self->ball->held = 0;
            CO_ICALL(self->ball->base.shapeColl, CO_ISLOT_OFF);
        } else if (!self->ball->held) {
            float savedY;
            Vec4 p;
            Vec4 q;

            /* pulled to the carrier; picked up once below its top and
               slower up */
            Vec4_Default(&p);
            Vec4_Default(&q);
            SoultreeObject_GetPositionIn(self->ball->base.body->model, NULL, &p);
            SoultreeObject_GetPositionIn(self->carrier->base.base.body->model, NULL, &q);
            static float s_reach = 2.3f;        /* 0x004a7ba8 (guard 0x004614e8) */

            savedY = p.y;
            p.y = q.y;
            dist = TagSpan(p, q).Length();
            if (!(dist <= s_reach)) {
                Vec4 d;

                *(V4 *)&d = *(const V4 *)&p - *(const V4 *)&q;
                Vec4_Normalize(&d, &d);
                *(V4 *)&p = *(const V4 *)&q + *(const V4 *)&d * s_reach;
            }
            p.y = savedY;
            SoultreeObject_SetPositionVal(self->ball->base.model, &p);
            if (p.y < q.y + 3.0f &&
                self->ball->base.body->velocity.y < self->carrier->base.base.body->velocity.y) {
                TagEvent_PlaceBall(self, &p);
                self->ball->held = 1;
                CO_ICALL(self->ball->base.shapeColl, CO_ISLOT_ON);
            }
        } else {
            static TagVec4 s_rackPos;           /* 0x004a7bb0 (guard 0x004614ec) */

            /* on the rack: over the rear axle, ballUp up and ballBack along */
            SoultreeObject_GetPositionIn(self->carrier->base.rearAxle, NULL, &s_rackPos);
            Tag_AddTo(&s_rackPos,
                      Vec4Sum(Vec4Make(self->ballBack * self->carrier->dir.x,
                                       self->ballBack * self->carrier->dir.y,
                                       self->ballBack * self->carrier->dir.z, 1.0f),
                              Vec4Make(self->ballUp * self->carrier->up.x,
                                       self->ballUp * self->carrier->up.y,
                                       self->ballUp * self->carrier->up.z, 1.0f)));
            SoultreeObject_SetPositionVal(self->ball->base.model, &s_rackPos);
            SoultreeObject_SetOrientation(self->ball->base.model, &self->carrier->dir,
                                          &self->carrier->up, 0, 1, 0);
        }
        if (self->stats[self->it].hold < TAG_SAFE)
            return 1;
    }

    /* a touch takes the ball */
    i = -1;
    while (++i < RACERS_COUNT(self->base.racers)) {
        s32 k;

        v = RACERS_VEHICLES(self->base.racers)[i];
        if (v == self->carrier || v->base.base.body->touchCount == 0 || v->wreckState != 0)
            continue;
        for (k = 0; k < v->base.base.body->touchCount; k++) {
            PhysicsRigidBody *t;
            Vec4 p;

            t = v->base.base.body->touching[k];
            if (t != self->ball->base.body &&
                (self->carrier == NULL || t != self->carrier->base.base.body))
                continue;
            if (self->it == i) {
                if (FABSF((float)(Timer_Ms() - self->lastChange)) < TAG_REGRAB_MS)
                    continue;
            }
            TagEvent_DropBall(self, 0, NULL);
            TagEvent_GiveBall(self, v, i);
            i = RACERS_COUNT(self->base.racers);
            Vec4_Default(&p);
            SoultreeObject_GetPositionIn(self->ball->base.body->model, NULL, &p);
            if (self->ball->wetTime > 0.0f) {
                TagEvent_PlaceBall(self, &p);
                self->ball->held = 1;
            } else {
                Vec4 q;

                Vec4_Default(&q);
                static float s_takeLift = 11.0f;    /* 0x004a7bc0 (guard 0x004614f0) */

                SoultreeObject_GetPositionIn(self->carrier->base.base.body->model, NULL, &q);
                p.y = q.y + 3.0f;
                SoultreeObject_SetPositionVal(self->ball->base.model, &p);
                self->ball->base.body->velocity = self->carrier->base.base.body->velocity;
                self->ball->base.body->velocity.y += s_takeLift;
                self->ball->held = 0;
                CO_ICALL(self->ball->base.shapeColl, CO_ISLOT_OFF);
            }
            self->ball->wetTime = 0.0f;
            break;
        }
        RB_CALL(self->ball->base.body, RB_SLOT_CLEAR_TOUCHING, void (*)(PhysicsRigidBody *))(
            self->ball->base.body);
        RB_CALL(v->base.base.body, RB_SLOT_CLEAR_TOUCHING, void (*)(PhysicsRigidBody *))(
            v->base.base.body);
    }
    return 1;
}

/* 0x00245970 (148 B) vtable slot 14: the ball hidden in its carrier's own
   first person view; then the children's (GameObject's) */
int TagEvent_PrepareGeom(TagEvent *self)
{
    if (self->carrier != NULL &&
        self->base.controllers[self->it]->mode == QCC_MODE_FIRST_PERSON &&
        GAME()->base.base.curCamera == self->it)
        BIT_OF(self->ball->base.body->model->search.flags, 0, 2) = 1;
    else
        BIT_OF(self->ball->base.body->model->search.flags, 0, 2) = 0;
    return GameObject_PrepareGeom(&self->base.base);
}

/* 0x00245a10 (1024 B) vtable slot 67: the race on, the ball free; the
   players' arrows (online this console's), the times cleared; the ball
   thrown up 25 ft ahead of the racers' mean place, somewhere within 90
   degrees of their heading, spinning; the quads' collision lists searched
   again */
int TagEvent_Start(TagEvent *self)
{
    struct QuadzillaRacers *racers;
    Vec4 fwd;
    Vec4 dir;
    Vec4 p;
    float sy;
    float sx;
    s32 i;
    float lo;
    float pi;

    QuadzillaEvent_Start(&self->base);
    TagEvent_DropBall(self, 0, NULL);
    if (SETTINGS()->network) {
        ST_CALL(RACERS_VEHICLES(self->base.racers)[SETTINGS()->local.id]->arrow, ST_SLOT_ACTIVATE);
    } else {
        for (i = 0; i < SETTINGS()->players; i++) {
            if (RACERS_VEHICLES(self->base.racers)[i]->arrow != NULL)
                ST_CALL(RACERS_VEHICLES(self->base.racers)[i]->arrow, ST_SLOT_ACTIVATE);
        }
    }
    for (i = 0; i < 4; i++) {
        self->stats[i].hold = 0.0f;
        self->stats[i].total = 0.0f;
        self->stats[i].best = 0.0f;
        self->stats[i].scored = 0.0f;
    }
    Vec4_Default(&fwd);
    QuadzillaRacers_AveragePose(self->base.racers, &self->ballStart, &fwd);
    *(V4 *)&self->ball->base.position = *(const V4 *)&self->ballStart + *(const V4 *)&fwd * 25.0f;
    Terrain_GetGround(self->base.scene->base.terrain, &self->ball->base.position, NULL, 0, NULL);
    self->ball->base.position.y += 10.0f;
    GO_CALL(self->ball, PO_SLOT_PLACE, void (*)(TagBall *))(self->ball);
    Vec4_Default(&dir);
    {
        float r_ = (float)rand() * 4.656613e-10f;

        Vec4_RotateAbout(&s_axisY, &fwd, &dir, (lo = -1.5707964f) + (pi = 3.1415927f) * r_);
    }
    Vec4_Normalize(&dir, &dir);
    GO_CALL(self->ball, GO_SLOT_ACTIVATE, void (*)(TagBall *))(self->ball);
    *(V4 *)&self->ball->base.body->velocity = V4(12.0f * dir.x, 12.0f + dir.y, 12.0f * dir.z, 1.0f);
    sx = 6.0f * ((float)rand() * 4.656613e-10f);
    sy = 6.0f * ((float)rand() * 4.656613e-10f);
    *(V4 *)&self->ball->base.body->spin = V4(6.0f * ((float)rand() * 4.656613e-10f), sy, sx, 1.0f);
    RB_CALL(self->ball->base.body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(
        self->ball->base.body, 1);
    racers = EVENT()->racers;
    for (i = 0; i < RACERS_COUNT(racers); i++) {
        if (SETTINGS()->network && !SETTINGS()->padUsed[i])
            continue;
        RACERS_VEHICLES(racers)[i]->base.base.candidates->valid = 0;
    }
    return 1;
}

/* a vector's length, 0 for the zero vector (inlined) */
static inline float Vec4_Length(const Vec4 &v)
{
    float d, r;

    d = v.x * v.x + v.y * v.y + v.z * v.z;
    if (d == 0.0f)
        r = 0.0f;
    else
        r = 1.0f / RSQRTF(1.0f, d);
    return r;
}

/* 0x00245e10 (488 B) the ball's place on the carrier picked up at ball:
   measured from 2 ft ahead and behind - either way 0.7 back (as the
   original) */
void TagEvent_PlaceBall(TagEvent *self, const Vec4 *ball)
{
    (void)Vec4_Length(Vec4Diff(*ball, Vec4Sum(self->carrier->pos, Vec4Scaled(self->carrier->dir, 2.0f))));
    (void)Vec4_Length(Vec4Diff(*ball, Vec4Diff(self->carrier->pos, Vec4Scaled(self->carrier->dir, 2.0f))));
    self->ballBack = -0.7f;
}

/* 0x00246000 (776 B) the carrier loses the ball: its hold's time kept (the
   best), the ball loose (woken, its contacts off, its shadow its own), the
   carrier's arrow back and its boost off, the ball arrows off; announce:
   "<name> dropped the ball!" (and message to it) */
void TagEvent_DropBall(TagEvent *self, s32 announce, const char *message)
{
    TagStats *st;
    QuadzillaVehicle *quad;
    GameObject *o;
    GameObject *info;
    char text[0x4c];
    s32 i;

    if (self->carrier != NULL) {
        self->lastChange = Timer_Ms();
        (&self->stats[self->it])->best = FMAX((&self->stats[self->it])->hold, (&self->stats[self->it])->best);
        self->stats[self->it].hold = 0.0f;
        self->ball->base.wakeOnHit = 1;
        RB_CALL(self->ball->base.body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(
            self->ball->base.body, 1);
        CollisionObject_ClearContacts(self->carrier->arRay);
        CollisionObject_ClearContacts(self->ball->base.meshColl);
        if (self->carrier->arrow != NULL)
            ST_CALL(self->carrier->arrow, ST_SLOT_ACTIVATE);
        self->ball->held = 0;
        CO_ICALL(self->ball->base.shapeColl, CO_ISLOT_OFF);
        QuadzillaScene_AssignShadow(self->base.scene, self->ball->base.body->model, NULL,
                                    self->base.scene->field_654);
        quad = self->carrier;
        quad->base.base.engine->boost = 0.0f;
        self->carrier->base.base.engine->boostSpeed = 0.0f;
        self->carrier = NULL;
        for (i = 0; i < 4; i++) {
            o = OVERLAYS_BALL(self->base.overlays)[i];
            if (o != NULL)
                OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
        }
        if (announce && OVERLAYS_INFO_TEXT(self->base.overlays) != NULL) {
            snprintf(text, 0x40, "%s dropped the ball!", SETTINGS()->playerNames[self->it]);
            QuadzillaInfoText_Show(OVERLAYS_INFO_TEXT(self->base.overlays), 2.0f, text, -1, 1, -1.0f, self->it);
            if (message &&
                (info = OVERLAYS_INFO_TEXT(EVENT()->overlays)) != NULL)
                QuadzillaInfoText_Show(info, 1.6f, message, self->it, 1, -1.0f, -1);
        }
    }
}

/* 0x00246310 (496 B) quad (racer i) takes the ball: its arrow off, the
   ball's shadow on it, the ball's contacts with it, the beep; "You are
   it!" to it and "<name> has the ball!" to all; its top speed up and a
   boost of -0.34 (slower) */
void TagEvent_GiveBall(TagEvent *self, QuadzillaVehicle *quad, s32 i)
{
    CarEngineModel *eng;
    GameObject *o;
    GameObject *info;
    char text[0x40];
    s32 k;

    self->carrier = quad;
    self->it = i;
    if (!(self->carrier->arrow == NULL))
        ST_CALL(self->carrier->arrow, ST_SLOT_DEACTIVATE);
    QuadzillaScene_AssignShadow(self->base.scene, self->ball->base.body->model,
                                self->carrier->base.base.body->model,
                                self->base.scene->shadowLod);
    CollisionObject_AddContact(quad->arRay, self->ball->base.shapeColl);
    CollisionObject_AddContact(self->ball->base.meshColl, quad->bodyColl);
    GO_CALL(self->beep, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->beep, 0);
    if (OVERLAYS_INFO_TEXT(self->base.overlays) != NULL) {
        for (k = 0; k < 4; k++) {
            o = OVERLAYS_BALL_AT(self->base.overlays, k);
            if (o)
                OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
        }
        strcpy(text, "You are it!");
        info = OVERLAYS_INFO_TEXT(EVENT()->overlays);
        if (info != NULL)
            QuadzillaInfoText_Show(info, 1.6f, text, i, 1, -1.0f, -1);
        snprintf(text, 0x40, "%s has the ball!", SETTINGS()->playerNames[i]);
        QuadzillaInfoText_Show(OVERLAYS_INFO_TEXT(self->base.overlays), 2.0f, text, -1, 1, -1.0f, i);
    }
    eng = self->carrier->base.base.engine;
    eng->boostSpeed = eng->limitHi + eng->speedBonus;
    self->carrier->base.base.engine->boost = -0.34f;
}

/* v's x, y and z times k (v first), w 1, as a temporary */
struct TagScaledR : Vec4 {
    TagScaledR(const Vec4 &v, float k) { VEC4_SET(this, v.x * k, v.y * k, v.z * k, 1.0f); }
};

/* 0x00246500 (1772 B) a ball lost in the water thrown toward the nearest
   shore within 300 ft (eighteen rays from a random heading, the first
   under 100 ft taken), at least 40 ft further, spinning; none: put back
   10 ft over the start */
void TagEvent_RespawnBall(TagEvent *self)
{
    Vec4 v;

    if (!(self->ball->wetTime <= 0.0f)) {
        s32 found;
        float range;
        float bestDist;
        float step;
        float heading;
        float turned;
        float dist;
        Vec4 from;
        Vec4 to;
        Vec4 hit;
        Vec4 best;
        Vec4 dir;

        Vec4_Default(&from);
        Vec4_Default(&to);
        Vec4_Default(&hit);
        Vec4_Default(&best);
        Vec4_Default(&dir);
        range = 300.0f;
        bestDist = range + 1.0f;
        step = 20.0f;
        heading = (float)rand() * 4.656613e-10f * 360.0f;
        found = 0;
        turned = 0.0f;
        SoultreeObject_GetPositionIn(self->ball->base.body->model, NULL, &from);
        for (; !found && turned < 360.0f; turned += step) {
            Vec4_RotateAbout(&s_axisY, &s_axisX, &dir, WrapPi(heading * 0.01745329f));
            to = Vec4Sum(from, Vec4Scaled(dir, range));
            if (Terrain_Intersect(self->base.scene->base.terrain, &from, &to, &hit, NULL, NULL,
                                  NULL)) {
                dist = Vec4_Length(Vec4Diff(hit, from));
                if (dist < bestDist) {
                    best = hit;
                    bestDist = dist;
                    if (dist < 100.0f)
                        found = 1;
                }
            }
            heading = fmodf(heading + step, 360.0f);
        }
        if (bestDist < range) {
            float sz;
            float sy;
            float sx;
            float r;

            dist = Vec4_Length(Vec4Diff(best, from));
            dir = Vec4Diff(best, from);
            Vec4_Normalize(&dir, &dir);
            {
                float half = 0.5f;

                dir = TagScaledR(Vec4Sum(dir, s_axisY), half);
            }
            {
                float rr = dist * ((float)rand() * 4.656613e-10f);

                sx = dist + FMAX(40.0f, rr);
            }
            {
                float rr = dist * ((float)rand() * 4.656613e-10f);

                sy = dist + FMAX(40.0f, rr);
            }
            {
                float rr = dist * ((float)rand() * 4.656613e-10f);

                sz = dist + FMAX(40.0f, rr);
            }
            self->ball->base.body->velocity = Vec4Make(sx * dir.x, sy * dir.y, sz * dir.z, 1.0f);
            self->ball->base.body->spin = Vec4Make((float)rand() * 4.656613e-10f * 16.0f, (float)rand() * 4.656613e-10f * 16.0f,
                                                   (float)rand() * 4.656613e-10f * 16.0f, 1.0f);
            RB_CALL(self->ball->base.body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(
                self->ball->base.body, 1);
        } else {
            self->ball->base.position = self->ballStart;
            Terrain_GetGround(self->base.scene->base.terrain, &self->ball->base.position, NULL, 0,
                              NULL);
            self->ball->base.position.y += 10.0f;
            GO_CALL(self->ball, PO_SLOT_PLACE, void (*)(TagBall *))(self->ball);
            RB_CALL(self->ball->base.body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(
                self->ball->base.body, 1);
        }
    }
}

/* 0x00246bf0 (84 B) vtable slot 63: the event's shadows, and two empty
   ones (four past two players) */
int TagEvent_LoadShadows(TagEvent *self)
{
    QuadzillaEvent_LoadShadows(&self->base);
    QuadzillaScene_AddEmptyShadows(self->base.scene, 1, SETTINGS()->players > 2 ? 4 : 2);
    return 1;
}

/* 0x00246c50 (60 B) */
TagBall *TagBall_ctor(TagBall *self, int active)
{
    PhysicsObject_ctor(&self->base, active);
    self->base.base.vptr = TAGBALL_VTABLE;
    self->held = 0;
    self->wetTime = 0.0f;
    return self;
}

/* 0x00246c90 (268 B) "tagball.psg" at pos: 10 lb, bouncy, floating; it
   never sleeps off-screen. NULL when it fails */
TagBall *TagBall_Create(TagBall *self, Vec4 pos, Vec4 axisA, Vec4 axisB,
                        void *detectArg, void *water, void *renderSpace, void *collisionSpace)
{
    /* unused here as in the original: MWCC drops them, but their number decides
       the order of the call's constant arguments */
    s32 i, j, k, n, c, d, e, f, g;

    if (PhysicsObject_Create(&self->base, pos, axisA, axisB, detectArg, water, "tagball.psg",
                             renderSpace, collisionSpace) == NULL)
        return NULL;
    GO_CALL(self, PO_SLOT_SET_PHYSICS,
            void (*)(TagBall *, float, float, float, float, float, float, float, float, float,
                     float, float, float, float, float, float, float))(
        self, 10.0f, 1.0f, 2.0f, 0.0f, 0.0f, 0.2f, 0.0f, 1.0f, 0.6f, 0.0f, 0.05f, 0.05f, 0.2f,
        2.0f, 0.0f, 0.0f);
    self->base.springs->useSprings = 0;
    self->base.springs->pushOut = 1;
    self->base.sleepOffscreen = 0;
    self->base.sleepMaxSpin = 10.0f;
    return self;
}

/* 0x00246da0 (288 B) vtable slot 12: the physics; under water (once its
   attached bodies were woken) a held ball is lost after 2.5 s and the
   ball put back after 5. 1 */
int TagBall_Tick(TagBall *self, float dt)
{
    Vec4 p;

    PhysicsObject_Tick(&self->base, dt);
    if (!(self->base.water == NULL || !self->base.body->wokeAttached)) {
        p = self->base.body->position;
        Water_GetHeight((struct Water *)self->base.water, &p, NULL, 0);
        if (!(p.y + 1.0f < self->base.body->position.y)) {
            self->wetTime += dt;
            if (self->held && self->wetTime > 2.5f) {
                TagEvent_DropBall((TagEvent *)GAME()->event, 1, "You have lost the ball!");
                self->wetTime = 0.0f;
            }
            if (self->wetTime > 5.0f) {
                TagEvent_RespawnBall((TagEvent *)GAME()->event);
                self->wetTime = 0.0f;
            }
        } else {
            self->wetTime = 0.0f;
        }
    }
    return 1;
}

/* 0x00246ec0 (516 B) a ball off the terrain thrown back toward its middle:
   950 ft along the flat heading and 125 up, under 32.2 ft/s2 */
void TagBall_ThrowBack(TagBall *self, QuadzillaScene *scene)
{
    EnvironmentInfo *env = scene->base.environment;
    float cx = 128.0f * env->terrainWidth * env->widthScale;
    V4 v = V4(cx, self->base.body->position.y, 128.0f * env->terrainBreadth * env->breadthScale, 1.0f) - *(V4 *)&self->base.body->position;
    float d, k, t, speed;

    d = v.x * v.x + v.y * v.y + v.z * v.z;
    if (d == 0.0f) {
        *(Vec4 *)&v = s_origin;
    } else {
        k = RSQRTF(1.0f, d);
        v.x *= k;
        v.y *= k;
        v.z *= k;
    }
    t = 2.0f * SQRTF(2.0f * 125.0f / 32.2f);
    speed = 950.0f / t;
    *(V4 *)&self->base.body->velocity = v * speed + V4(0.0f, 125.0f / t + 16.1f * t, 0.0f, 1.0f);
    RB_CALL(self->base.body, RB_SLOT_SET_AWAKE, void (*)(PhysicsRigidBody *, int))(
        self->base.body, 1);
}

/* 0x002470d0 (96 B) vtable slot 87 (interface slot 4): the race over -
   the ball and the quads off, the menu put away; then the event's */
int TagEvent_OnRaceOver(TagEvent *self)
{
    GameObject *menu;

    GO_CALL(self->ball, GO_SLOT_DEACTIVATE, void (*)(TagBall *))(self->ball);
    QuadzillaRacers_DeactivateAll(self->base.racers);
    menu = OVERLAYS_MENU(self->base.overlays);
    GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, 0, -1);
    return QuadzillaEvent_OnRaceOver(&self->base);
}

/* 0x00247130 (48 B) vtable slot 68: the quads back on; the event's */
int TagEvent_Restart(TagEvent *self)
{
    QuadzillaRacers_ActivateAll(self->base.racers);
    return QuadzillaEvent_Restart(&self->base);
}

/* 0x00247160 (480 B) the players ranked by points (ties by index), their
   positions set, the timers' overlays put away */
void TagEvent_Rank(TagEvent *self)
{
    GameObject *o;
    float points;
    s32 start;
    s32 count;
    s32 i;

    qsort(self->order, SETTINGS()->players, 4, Objectives_ComparePoints);
    start = 0;
    points = REC_POINTS(RACERS_VEHICLES(self->base.racers)[self->order[0]]->base.base.driver);
    for (i = 1; i < (count = SETTINGS()->players); i++) {
        if (points != REC_POINTS(RACERS_VEHICLES(self->base.racers)[self->order[i]]->base.base.driver)) {
            qsort(self->order + start, i - start, 4, Objectives_CompareIndex);
            points = REC_POINTS(RACERS_VEHICLES(self->base.racers)[self->order[i]]->base.base.driver);
            start = i;
        }
    }
    qsort(self->order + start, count - start, 4, Objectives_CompareIndex);
    for (i = 0; i < SETTINGS()->players; i++)
        REC_POSITION(RACERS_VEHICLES(self->base.racers)[self->order[i]]->base.base.driver) = i + 1;
    for (i = 0; i < 4; i++) {
        o = OVERLAY_TIMER(self->base.overlays, i);
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
}

/* 0x00247340 (48 B) vtable slot 94 (interface slot 11): only the
   carrier's stunts score; the event's */
int TagEvent_Iface11(TagEvent *self, struct RaceStatus *status, void *rec)
{
    if (self->carrier == NULL || REC_INDEX(rec) != self->it)
        REC_STUNT_POINTS(rec) = 0.0f;
    return QuadzillaEvent_Iface11(&self->base);
}

/* 0x00247370 (304 B) vtable slot 95 (interface slot 12): a racer's stunts
   over - not the carrier's: a fall ends a player's trick text; the
   rider's pose weights reset. 1 (the carrier: 0) */
int TagEvent_OnStuntsEnd(TagEvent *self, float multiplier, void *rec, s32 landed)
{
    void *rider;
    s32 i;
    s32 k;

    if (self->carrier != NULL && REC_INDEX(rec) == self->it)
        return 0;
    if (!landed) {
        i = SETTINGS()->network ? 0 : REC_INDEX(rec);
        if ((REC_FLAGS(rec) & RECF_PLAYER) && OVERLAYS_TRICKS(self->base.overlays)[i] != NULL)
            QuadzillaStuntText_EndTrick(OVERLAYS_TRICKS(self->base.overlays)[i], 0, 1);
    }
    rider = RACERS_VEHICLES(self->base.racers)[REC_INDEX(rec)]->rider;
    for (k = 0; k < 0x18; k++)
        *(float *)((u8 *)rider + 0x4f4 + k * 4) = *(float *)((u8 *)rider + 0x554 + k * 4);
    return 1;
}

/* 0x002474a0 (60 B) vtable slot 82: the players ranked again; the
   event's */
void TagEvent_Scored(TagEvent *self, void *rec)
{
    TagEvent_Rank(self);
    QuadzillaEvent_Scored(&self->base, rec);
}

/* 0x002474e0 (96 B) */
TagBall *TagBall_dtor(TagBall *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = TAGBALL_VTABLE;
        PhysicsObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00247540 (8 B) */
int TagEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier, void *rec,
                              s32 landed)
{
    return TagEvent_OnStuntsEnd((TagEvent *)((u8 *)iface - 0x30), multiplier, rec, landed);
}

/* 0x00247550 (8 B) */
int TagEvent_Iface11Thunk(RaceStatusEventInterface *iface, struct RaceStatus *status, void *rec)
{
    return TagEvent_Iface11((TagEvent *)((u8 *)iface - 0x30), status, rec);
}

/* 0x00247560 (8 B) */
int TagEvent_OnRaceOverThunk(RaceStatusEventInterface *iface)
{
    return TagEvent_OnRaceOver((TagEvent *)((u8 *)iface - 0x30));
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0042fa58 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042fa70 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042fa88 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042fa98 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x0042fac0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x0042fae0 */
static const void *PhysicsObject_typeinfo_bases[] = {        /* 0x0042fb00 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsObject_typeinfo[2] = { "PhysicsObject", PhysicsObject_typeinfo_bases };       /* 0x0042fb28 */
static const void *TagBall_typeinfo_bases[] = {              /* 0x0042fb30 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, (void *)PhysicsObject_typeinfo, 0, 0, 0,
};
static const void *TagBall_typeinfo[2] = { "TagBall", TagBall_typeinfo_bases };             /* 0x0042fb60 */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0042fba0 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0042fbc0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0042fbe0 */
static const void *TagEvent_typeinfo_bases[] = {             /* 0x0042fbf0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *TagEvent_typeinfo[2] = { "TagEvent", TagEvent_typeinfo_bases };            /* 0x0042fc18 */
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
void PhysicsObject_Activate(struct PhysicsObject *);
void PhysicsObject_Deactivate(struct PhysicsObject *);
void PhysicsObject_Place(struct PhysicsObject *);
int PhysicsObject_PrepareGeom(struct PhysicsObject *);
void PhysicsObject_SetPhysics(struct PhysicsObject *, float, float, float, float, float, float, float, float, float, float, float, float, float, float, float, float);
void PhysicsObject_Step(struct PhysicsObject *, float);
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnCountdownThunk(struct RaceStatusEventInterface *, float, float, float);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *TagBall_vtable[] = {                    /* 0x00459280 */
    (void *)TagBall_typeinfo, 0, (void *)TagBall_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)PhysicsObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)PhysicsObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)TagBall_Tick, (void *)GameObject_Slot13, (void *)PhysicsObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)PhysicsObject_SetPhysics, (void *)PhysicsObject_Step, (void *)PhysicsObject_Place,
};
void *TagEvent_vtable[] = {                   /* 0x00459300 */
    (void *)TagEvent_typeinfo, 0, (void *)TagEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TagEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)TagEvent_Tick, (void *)GameObject_Slot13,
    (void *)TagEvent_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *TagEvent_vtable_30[] = {                /* 0x00459374 */
    (void *)TagEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaEvent_OnFinishThunk, (void *)TagEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)TagEvent_Iface11Thunk, (void *)TagEvent_OnStuntsEndThunk, (void *)QuadzillaEvent_Iface13Thunk,
    (void *)QuadzillaEvent_Iface14Thunk, (void *)QuadzillaEvent_OnGhostStartThunk,
    (void *)QuadzillaEvent_OnGhostStopThunk, (void *)QuadzillaEvent_OnLapRecordThunk,
    (void *)QuadzillaEvent_OnCountdownThunk, (void *)RaceStatusEventInterface_Slot19,
    (void *)RaceStatusEventInterface_Slot20, (void *)RaceStatusEventInterface_Slot21,
    (void *)QuadzillaEvent_OnOutOfTimeThunk, (void *)QuadzillaEvent_OnRaceStartThunk,
    (void *)QuadzillaEvent_OnAirTimeThunk, (void *)RaceStatusEventInterface_Slot25,
    (void *)RaceStatusEventInterface_Slot26, (void *)QuadzillaEvent_SetLayout,
    (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)QuadzillaEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers,
    (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects, (void *)TagEvent_LoadShadows,
    (void *)QuadzillaEvent_AttachTree, (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin,
    (void *)TagEvent_Start, (void *)TagEvent_Restart, (void *)QuadzillaEvent_ActivateRacers,
    (void *)QuadzillaEvent_Slot70, (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaEvent_Exit,
    (void *)QuadzillaEvent_ArenaCenter, (void *)QuadzillaEvent_CloseMenus, (void *)QuadzillaEvent_ShowPopup,
    (void *)QuadzillaEvent_Quit, (void *)QuadzillaEvent_Finish, (void *)QuadzillaEvent_End,
    (void *)QuadzillaEvent_Slot79, (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)TagEvent_Scored, (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)QuadzillaEvent_OnFinish, (void *)TagEvent_OnRaceOver,
    (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8,
    (void *)QuadzillaEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10,
    (void *)TagEvent_Iface11, (void *)TagEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)QuadzillaEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)QuadzillaEvent_OnCountdown,
    (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaEvent_OnAirTime,
};
