/* RaceStatus.cpp - curated reconstruction of TU "RaceStatus.cpp"
 * (0x247570-0x24ebaf, its name at 0x42fc20): RaceStatus (vtable 0x4594c0 :
 * GameObject; curated/race_status.h), the race's bookkeeping - each
 * racer's record (AddRacer: its place on the track or at its gates, its
 * laps, times and position), the gates and triggers crossed, the
 * countdown, the race's end, by the kind of event (laps of a track, an
 * enduro's gates, a game's points, the time left, turns, a hold game),
 * and the tricks of a jump with their points and the jumps' distances,
 * heights and air times. It tells the event (RaceStatusEventInterface) and
 * each racer (RaceStatusVehicleInterface) what happened.
 * QuadzillaEventTag.cpp ends before it; VehicleAI.cpp follows (0x24ebb0,
 * an interface slot of VehicleAI's).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/vcall.h"
#include "curated/race_status.h"
#include "curated/quadzilla_event.h"    /* RaceStatusEventInterface */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, memset */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

extern float sqrtf(float x);                                                    /* sqrt.s */
extern float fabsf(float x);                                                    /* abs.s */

static const char kFile[] = "RaceStatus.cpp";

/* the event's and a racer's interface calls */
#define EVENT_CALL(s, slot, T)  VIRTUAL_CALL(((RaceStatusEventInterface *)(s)->event), vptr, (slot), T)
#define LINK_CALL(l, slot, T)   VIRTUAL_CALL((l), vptr, (slot), T)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define GATE_NEXT(g)            (*(GateClass **)&(g)->field_88)

typedef int (*RecFn)(RaceStatusVehicleInterface *, RaceStatus *, RaceRecord *);
typedef int (*EvRecFn)(RaceStatusEventInterface *, RaceStatus *, RaceRecord *);
typedef int (*LinkGateFn)(RaceStatusVehicleInterface *, RaceStatus *, GateClass *);
typedef int (*EvGateFn)(RaceStatusEventInterface *, RaceStatus *, RaceRecord *, GateClass *);
typedef int (*LinkPosFn)(RaceStatusVehicleInterface *, RaceStatus *, RaceRecord *, RaceRecord *,
                         s32);
typedef int (*EvPosFn)(RaceStatusEventInterface *, RaceStatus *, RaceRecord *, RaceRecord *,
                       s32);
typedef int (*LinkTargetFn)(RaceStatusVehicleInterface *, const Vec4 *, const Vec4 *);
typedef int (*EvFn)(RaceStatusEventInterface *, RaceStatus *);

/* a racer's interface told (status, rec) (inlined; a macro, the slot is a
   virtual function's) */
#define Link_Tell(self, rec, slot) \
    if ((rec)->link != NULL) \
        LINK_CALL((rec)->link, slot, RecFn)((rec)->link, (self), (rec))

/* the event told (status, rec) (inlined; a macro too) */
#define Event_Tell(self, rec, slot) \
    if ((self)->event != NULL) \
        EVENT_CALL((self), slot, EvRecFn)((RaceStatusEventInterface *)(self)->event, (self), \
                                          (rec))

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

/* v at length 1, its w kept (VU0 RSQRT; inlined) */
static inline void Vec4_Normalize(Vec4 *r, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(r, v);
#else
    float d = v->x * v->x + v->y * v->y + v->z * v->z;
    float k = d > 0.0f ? 1.0f / SQRTF(d) : 3.4028235e38f;

    r->x = v->x * k;
    r->y = v->y * k;
    r->z = v->z * k;
    r->w = v->w;
#endif
}

/* RSF_OVER unless a player (or a peer playing) still races; done the
   flags that end a racer's race (a block in the caller, walking its rec) */
#define RACESTATUS_SETOVER(self, rec, done)                                                      \
    {                                                                                            \
        (self)->flags |= RSF_OVER;                                                               \
        (rec) = (self)->records;                                                                 \
        while ((rec) != NULL) {                                                                  \
            if (!((rec)->flags & (done)) && ((rec)->flags & RECF_RACING) &&                      \
                ((rec)->flags & (RECF_PLAYER | RECF_REMOTE)) && !((rec)->flags & RECF_ABSENT)) { \
                (rec) = NULL;                                                                    \
                (self)->flags &= ~RSF_OVER;                                                      \
            } else {                                                                             \
                (rec) = (rec)->next;                                                             \
            }                                                                                    \
        }                                                                                        \
    }
/* the same testing RECF_RACING first (the timed races) */
#define RACESTATUS_SETOVER2(self, rec, done)                                                      \
    {                                                                                            \
        (self)->flags |= RSF_OVER;                                                               \
        (rec) = (self)->records;                                                                 \
        while ((rec) != NULL) {                                                                  \
            if (((rec)->flags & RECF_RACING) && !((rec)->flags & (done)) &&                      \
                ((rec)->flags & (RECF_PLAYER | RECF_REMOTE)) && !((rec)->flags & RECF_ABSENT)) { \
                (rec) = NULL;                                                                    \
                (self)->flags &= ~RSF_OVER;                                                      \
            } else {                                                                             \
                (rec) = (rec)->next;                                                             \
            }                                                                                    \
        }                                                                                        \
    }

/* the triggers rec crossed this tick, either way, told (a block in the
   caller) */
#define RACESTATUS_CHECKTRIGGERS(self, rec)                                                             \
    if (((self)->flags & RSF_TRIGGERS) && (self)->triggers != NULL) {                                   \
        GateClass *t;                                                                                   \
        s32 c, i;                                                                                       \
                                                                                                        \
        for (t = (self)->triggers, i = 0; t != NULL; t = GATE_NEXT(t), i++) {                           \
            if (!(t->field_30 & GATE_ACTIVE))                                                           \
                continue;                                                                               \
            c = GateClass_Crossed(t, &(rec)->pos, &(rec)->prevPos);                                     \
            if (c == 1) {                                                                               \
                if ((rec)->link != NULL)                                                                \
                    LINK_CALL((rec)->link, RSVI_SLOT_TRIGGER, LinkGateFn)((rec)->link, (self), t);      \
                if ((self)->event != NULL)                                                              \
                    EVENT_CALL((self), RSEI_SLOT_TRIGGER, EvGateFn)(                                    \
                        (RaceStatusEventInterface *)(self)->event, (self), (rec), t);                   \
            } else if (c == 2) {                                                                        \
                if ((rec)->link != NULL)                                                                \
                    LINK_CALL((rec)->link, RSVI_SLOT_TRIGGER_BACK, LinkGateFn)((rec)->link, (self), t); \
                if ((self)->event != NULL)                                                              \
                    EVENT_CALL((self), RSEI_SLOT_TRIGGER_BACK, EvGateFn)(                               \
                        (RaceStatusEventInterface *)(self)->event, (self), (rec), t);                   \
            }                                                                                           \
        }                                                                                               \
    }

/* the gates rec has not passed, crossed this tick (RSF_GATES), told and
   marked - at its gateIndex, not the gate's (as the original); byNext:
   each tested as rec's next gate (as the original) (a block in
   the caller) */
#define RACESTATUS_CHECKGATES(self, rec, byNext)                                                     \
    if (((self)->flags & RSF_GATES) && (self)->gates != NULL) {                                      \
        GateClass *g;                                                                                \
        s32 c, i;                                                                                    \
                                                                                                     \
        for (g = (self)->gates, i = 0; g != NULL; g = GATE_NEXT(g), i++) {                           \
            if (!(g->field_30 & GATE_ACTIVE))                                                        \
                continue;                                                                            \
            if ((rec)->gatesPassed != NULL && (rec)->gatesPassed[i] != 0)                            \
                continue;                                                                            \
            c = GateClass_Crossed((byNext) ? (rec)->nextGate : g, &(rec)->pos, &(rec)->prevPos);     \
            if (c == 1) {                                                                            \
                if ((rec)->link != NULL)                                                             \
                    LINK_CALL((rec)->link, RSVI_SLOT_GATE, LinkGateFn)((rec)->link, (self), g);      \
                if ((self)->event != NULL)                                                           \
                    EVENT_CALL((self), RSEI_SLOT_GATE, EvGateFn)(                                    \
                        (RaceStatusEventInterface *)(self)->event, (self), (rec), g);                \
                (rec)->gatesPassed[(rec)->gateIndex] = 1;                                            \
            } else if (c == 2) {                                                                     \
                if ((rec)->link != NULL)                                                             \
                    LINK_CALL((rec)->link, RSVI_SLOT_GATE_BACK, LinkGateFn)((rec)->link, (self), g); \
                if ((self)->event != NULL)                                                           \
                    EVENT_CALL((self), RSEI_SLOT_GATE_BACK, EvGateFn)(                               \
                        (RaceStatusEventInterface *)(self)->event, (self), (rec), g);                \
                (rec)->gatesPassed[(rec)->gateIndex] = 1;                                            \
            }                                                                                        \
        }                                                                                            \
    }

/* rec past the last lap (not practising, not split screen): finished
   (inlined) */
static inline int RaceStatus_CheckFinish(RaceStatus *self, RaceRecord *rec)
{
    if (self->mode != 3 && self->mode != 2 && self->laps <= rec->lap) {
        rec->flags |= RECF_DONE;
        self->flags |= RSF_FINISHED;
        Link_Tell(self, rec, RSVI_SLOT_FINISH);
        Event_Tell(self, rec, RSEI_SLOT_FINISH);
    }
    return 1;
}

/* a player finished: overDelay later every racer done (a block in the caller,
   walking its rec) */
#define RACESTATUS_WAITOVER(self, rec, dt)                                                    \
    {                                                                                         \
        u32 flags_ = (self)->flags;                                                           \
                                                                                              \
        if ((flags_ & RSF_PLAYER_DONE) && !(flags_ & RSF_OVER) && (self)->overDelay > 0.0f) { \
            if ((self)->overTime >= (self)->overDelay) {                                      \
                (self)->flags = flags_ | RSF_OVER;                                            \
                for ((rec) = (self)->records; (rec) != NULL; (rec) = (rec)->next)             \
                    (rec)->flags |= RECF_DONE;                                                \
            } else {                                                                          \
                (self)->overTime += (dt);                                                     \
            }                                                                                 \
        }                                                                                     \
    }

/* the race over (once): spread, the racers left behind get times just
   after the one ahead; each racer and the event told (a block in the
   caller, walking its rec) */
#define RACESTATUS_ENDRACE(self, rec, spread)                                                       \
    if (!(!((self)->flags & RSF_OVER) || ((self)->flags & RSF_OVER_SENT))) {                        \
        (self)->flags |= RSF_OVER_SENT;                                                             \
        for ((rec) = (self)->records; (rec) != NULL; (rec) = (rec)->next) {                         \
            if ((spread) && (rec)->next != NULL && (rec)->raceTime > (rec)->next->raceTime)         \
                (rec)->next->raceTime = (rec)->raceTime + 4.656613e-10f * (float)rand();            \
            if ((rec)->link != NULL)                                                                \
                LINK_CALL((rec)->link, RSVI_SLOT_RACE_OVER, int (*)(RaceStatusVehicleInterface *))( \
                    (rec)->link);                                                                   \
        }                                                                                           \
        if ((self)->event != NULL)                                                                  \
            EVENT_CALL((self), RSEI_SLOT_RACE_OVER, int (*)(RaceStatusEventInterface *))(           \
                (RaceStatusEventInterface *)(self)->event);                                         \
    }

/* the records sorted: one found ahead (AHEAD(q, p), a comparison macro) of p
   moved before it; skipDone: the finished left where they are (a block in
   the caller: the comparison is its branch) */
#define RACESTATUS_SORT(self, AHEAD, skipDone)                \
    {                                                         \
        RaceRecord *q;                                        \
        RaceRecord **qq;                                      \
        RaceRecord **pp = &(self)->records;                   \
                                                              \
        while (*pp != NULL && (*pp)->next != NULL) {          \
            if (!(skipDone) || !((*pp)->flags & RECF_DONE)) { \
                qq = &(*pp)->next;                            \
                while (*qq != NULL) {                         \
                    q = *qq;                                  \
                    if (AHEAD(q, *pp)) {                      \
                        *qq = q->next;                        \
                        q->next = *pp;                        \
                        *pp = q;                              \
                    }                                         \
                    if (*qq != NULL)                          \
                        qq = &(*qq)->next;                    \
                }                                             \
            }                                                 \
            if (*pp != NULL)                                  \
                pp = &(*pp)->next;                            \
        }                                                     \
    }

/* the positions by the order: the racers passed and passing told, the new
   leader too (inlined) */
static inline void RaceStatus_Renumber(RaceStatus *self)
{
    RaceRecord *rec;
    s32 place = 1;
    RaceRecord *prev = NULL;
    s32 old;

    for (rec = self->records; rec != NULL; rec = rec->next) {
        old = rec->position;
        rec->position = place;
        if (old < place) {
            if (rec->link != NULL)
                LINK_CALL(rec->link, RSVI_SLOT_POSITION, LinkPosFn)(rec->link, self, rec, prev, 1);
            if (self->event != NULL)
                EVENT_CALL(self, RSEI_SLOT_POSITION, EvPosFn)(
                    (RaceStatusEventInterface *)self->event, self, rec, prev, 1);
        } else if (place < old) {
            if (rec->link != NULL)
                LINK_CALL(rec->link, RSVI_SLOT_POSITION, LinkPosFn)(rec->link, self, rec,
                                                                    rec->next, 0);
            if (self->event != NULL)
                EVENT_CALL(self, RSEI_SLOT_POSITION, EvPosFn)(
                    (RaceStatusEventInterface *)self->event, self, rec, rec->next, 0);
        }
        if (place == 1 && old != 1) {
            Link_Tell(self, rec, RSVI_SLOT_LEAD);
            Event_Tell(self, rec, RSEI_SLOT_LEAD);
        }
        place++;
        prev = rec;
    }
}

/* split screen: a player's time behind its ghost at the same progress
   (inlined) */
static inline void RaceStatus_GhostBehind(RaceStatus *self)
{
    RaceRecord *rec;
    RaceRecord *g;

    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (!(rec->flags & RECF_PLAYER) || rec->link == NULL || (g = rec->link->linked) == NULL ||
            !(g->flags & RECF_RACING) || !(rec->lapTime <= g->bestLap))
            continue;
        if (!(g->progress <= 0.0f)) {
            float k = 1.0f / g->progress;

            rec->behind = rec->raceTime - k * (g->raceTime * rec->progress);
        }
        else
            rec->behind = 0.0f;
    }
}

/* each racer's time behind the leader at its progress (the leader's: its
   lead over the second, negative) (inlined). A plain block: inside a
   do { } while (0) MWCC aligns every label, as in a loop */
#define RaceStatus_TimesBehind(self) \
    { \
    RaceRecord *lead = (self)->records; \
    RaceRecord *rec; \
    float k; \
    float b; \
 \
    if (!(lead->progress <= 0.0f)) \
        k = 1.0f / lead->progress; \
    else \
        k = 0.0f; \
    for (rec = (self)->records->next; rec != NULL; rec = rec->next) { \
        if (!(rec->flags & RECF_DONE)) { \
            b = rec->raceTime - k * ((self)->records->raceTime * rec->progress); \
            rec->behind = b; \
            if (b < 0.0f) \
                rec->behind = 0.0f; \
        } \
    } \
    lead = (self)->records; \
    if (lead->next != NULL) \
        lead->behind = -lead->next->behind; \
    else \
        lead->behind = 0.0f; \
    }

/* 0x00247570 (604 B) no racers, gates or triggers; the trick pool (100);
   the defaults (no countdown, no limits) */
RaceStatus *RaceStatus_ctor(RaceStatus *volatile self, int active)
{
    RaceTrick *t;
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = RACESTATUS_VTABLE;
    self->records = NULL;
    self->dropped = NULL;
    self->flags = RSF_RANKED;
    self->mode = 0;
    self->kind = 0;
    self->track = NULL;
    self->gates = NULL;
    { RaceStatus * s_ = self; s_->gateTail = &s_->gates; }
    self->triggers = NULL;
    { RaceStatus * s_ = self; s_->triggerTail = &s_->triggers; }
    self->triggerCount = 0;
    self->gateCount = 0;
    self->laps = 0;
    self->overTime = 0.0f;
    self->overDelay = -1.0f;
    self->current = NULL;
    self->event = NULL;
    self->timeLimit = 0.0f;
    self->pointsStep = 1.0f;
    self->trickPool = (RaceTrick *)Mem_Calloc(100, sizeof(RaceTrick), kFile, 55);
    { RaceStatus * s_ = self; s_->freeTricks = s_->trickPool; }
    t = self->freeTricks;
    for (i = 0; i < 99; i++) {
        t->next = t + 1;
        t++;
    }
    self->maxHeight = -1.0f;
    self->trickTolerance = 0.2f;
    self->countdown = -1.0f;
    self->countdownStep = 1.0f;
    self->offCourseDelay = -1.0f;
    self->offCourseBlink = -1.0f;
    self->respawnDelay = 5.0f;
    self->wrongWayDelay = -1.0f;
    self->wrongWayBlink = -1.0f;
    self->handOverTime = 1.0f;
    self->nearDist = 50.0f;
    self->field_40 = NULL;
    self->countdownTime = 0.0f;
    self->countdownTick = 0.0f;
    self->splitCount = 0;
    self->splitsMade = 0;
    self->splitPool = NULL;
    self->freeSplits = NULL;
    self->racerCount = 0;
    self->ghostRuns = 1;
    self->landedTime = 0.0f;
    return self;
}

/* 0x002477d0 (12 B) */
RaceStatus *RaceStatus_Init(RaceStatus *self, struct RaceStatusEventInterface *event)
{
    self->event = event;
    return self;
}

/* 0x002477e0 (280 B) the records, gates, triggers and pools freed */
RaceStatus *RaceStatus_dtor(RaceStatus *self, short flag)
{
    GateClass *g;

    if (self != NULL) {
        self->base.vptr = RACESTATUS_VTABLE;
        if (self->records != NULL)
            RaceStatus_FreeRecords(self, &self->records);
        if (self->dropped != NULL)
            RaceStatus_FreeRecords(self, &self->dropped);
        while ((g = self->gates) != NULL) {
            self->gates = GATE_NEXT(g);
            GO_CALL(g, GO_SLOT_RELEASE, int (*)(GateClass *))(g);
        }
        while ((g = self->triggers) != NULL) {
            self->triggers = GATE_NEXT(g);
            GO_CALL(g, GO_SLOT_RELEASE, int (*)(GateClass *))(g);
        }
        if (self->trickPool != NULL)
            Mem_Free(self->trickPool, kFile, 113);
        if (self->splitPool != NULL)
            Mem_Free(self->splitPool, kFile, 116);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* out = a - b, w 1 (inlined) */
static inline void Vec4_Diff(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    Vec4 t;

    VEC4_SET(&t, a->x - b->x, a->y - b->y, a->z - b->z, 1.0f);
    *out = t;
}

/* 0x00247900 (1420 B) rec back at the start: its flags but the racer's
   kind cleared (on the ground; the track's start-behind and practice
   rules), its laps, times, points, tricks and splits; its place on the
   track (a track race) or the lap's length round the gates (an enduro);
   the computer's driver and the guides told. 0 when the gate marks can't
   be had */
int RaceStatus_ResetRecord(RaceStatus *self, RaceRecord *rec)
{
    RaceTrick *t;
    RaceSplit *s;
    GateClass *g;
    u8 *p;

    if (rec == NULL)
        return 0;
    rec->flags &= RECF_PLAYER | RECF_AI | RECF_OUT | RECF_REMOTE | RECF_AIR | RECF_KEEP_BEST;
    rec->flags |= RECF_WAS_ON_GROUND;
    if (self->track != NULL) {
        if (self->track->flags & 4)
            rec->flags |= RECF_START_BEHIND;
        if (self->track->flags & 8)
            rec->flags |= RECF_PRACTICE;
    }
    rec->lineDist = 1000000.0f;
    rec->dist = 1000000.0f;
    rec->along = 0.0f;
    rec->progress = 0.0f;
    rec->position = 0;
    rec->lap = 0;
    rec->runs = 0;
    rec->gates = 0;
    rec->field_38 = 0;
    rec->lastLap = 0.0f;
    rec->lapStart = 0.0f;
    if (!(rec->flags & RECF_KEEP_BEST))
        rec->bestLap = 0.0f;
    rec->bestLapNo = -1;
    rec->raceTime = 0.0f;
    rec->lapTime = 0.0f;
    rec->behind = 0.0f;
    rec->offTrackTime = 0.0f;
    rec->combo = 0;
    rec->trickTime = 0.0f;
    rec->points = 0.0f;
    rec->trickPoints = 0.0f;
    rec->timeLeft = self->timeLimit;
    rec->turns = 0;
    rec->gateIndex = 0;
    rec->nextGate = self->gates;
    if (self->flags & RSF_GATES) {
        if (rec->gatesPassed == NULL && self->gateCount > 0) {
            if ((rec->gatesPassed = (s32 *)Mem_Calloc(self->gateCount, 4, kFile, 179)) == NULL)
                return 0;
        } else {
            memset(rec->gatesPassed, 0, self->gateCount << 2);
        }
    }
    while (rec->tricks != NULL) {
        t = rec->tricks;
        rec->tricks = t->next;
        if (t != NULL) {
            t->next = self->freeTricks;
            self->freeTricks = t;
        }
    }
    LINK_CALL(rec->link, RSVI_SLOT_GET_STATE, int (*)(RaceStatusVehicleInterface *, RaceRecord *))(
        rec->link, rec);
    rec->prevPos = rec->pos;
    if (self->track != NULL && self->kind == RSKIND_TRACK) {
        Track_FindNearest(self->track, &rec->pos, &rec->place, NULL, 1);
        rec->keptPlace = rec->place;
        rec->aheadPlace = rec->keptPlace;
        {
            float lim = -1.0f;

            rec->onTrack = Track_Locate(self->track, -1.0f, lim, &rec->pos, &rec->keptPlace, NULL,
                                        NULL, NULL);
        }
        Track_Direction(self->track, rec->place.node, &rec->trackDir);
        if (!(self->track->gates[1] == NULL))
        rec->lapLength = Track_Distance(self->track, &rec->place,
                                            self->track->gates[1]->trackPos, 1);
    else
        rec->lapLength = self->track->lapLength;
    rec->lapsDist = 0.0f;
    } else if (self->kind == RSKIND_ENDURO) {
        rec->place.segment = NULL;
        rec->keptPlace.segment = NULL;
        rec->aheadPlace.segment = NULL;
        for (g = self->gates; g != NULL && GATE_NEXT(g) != NULL; g = GATE_NEXT(g))
            ;
        if (g != NULL)
            rec->lapLength = Vec4_Distance(&self->gates->pos, &g->pos);
        rec->lapsDist = rec->lapLength;
    }
    rec->jumps = 0;
    rec->jumpDist = 0.0f;
    rec->bestJumpDist = 0.0f;
    rec->jumpHeight = 0.0f;
    rec->bestJumpHeight = 0.0f;
    rec->airTime = 0.0f;
    rec->bestAirTime = 0.0f;
    rec->height = 0.0f;
    rec->speed = 0.0f;
    VEC4_SET(&rec->velocity, 0.0f, 0.0f, 0.0f, 1.0f);
    VEC4_SET(&rec->heading, 0.0f, 0.0f, 0.0f, 1.0f);
    VEC4_SET(&rec->trackDir, 0.0f, 0.0f, 0.0f, 1.0f);
    rec->offCourseTime = 0.0f;
    rec->offCourseBlink = 0.0f;
    rec->backTime = 0.0f;
    rec->backBlink = 0.0f;
    rec->holdTime = 0.0f;
    rec->score = 0.0f;
    rec->bestHold = 0.0f;
    rec->field_190 = 0.0f;
    rec->field_194 = 0.0f;
    rec->groundTime = 0.0f;
    if (self->kind == RSKIND_ENDURO && self->gates != NULL) {
        Vec4_Diff(&rec->target, &self->gates->pos, &rec->pos);
    } else {
        rec->target.x = 0.0f;
        rec->target.y = 0.0f;
        rec->target.z = 1.0f;
    }
    VEC4_SET(&rec->takeoffPos, 0.0f, 0.0f, 0.0f, 1.0f);
    VEC4_SET(&rec->landPos, 0.0f, 0.0f, 0.0f, 1.0f);
    rec->field_1d8 = 0;
    if (self->mode == 4) {
        for (p = (u8 *)self->field_40; p != NULL; p = *(u8 **)(p + 0x90))
            (*(RaceRecord **)(*(u8 **)(p + 0x88) + 4))->flags |= RECF_IT | RECF_HOLDING;
    }
    while (rec->splits != NULL) {
        s = rec->splits;
        rec->splits = s->next;
        if (s != NULL) {
            s->next = self->freeSplits;
            self->freeSplits = s;
        }
    }
    if ((rec->flags & RECF_AI) && rec->link != NULL)
        LINK_CALL(rec->link, RSVI_SLOT_RESET, RecFn)(rec->link, self, rec);
    if (self->event != NULL)
        EVENT_CALL(self, RSEI_SLOT_GUIDES, EvRecFn)((RaceStatusEventInterface *)self->event, self, rec);
    if (rec->link != NULL)
        LINK_CALL(rec->link, RSVI_SLOT_GUIDES, RecFn)(rec->link, self, rec);
    return 1;
}

/* 0x00247e90 (400 B) the race from the start: the flags of a run
   cleared, every record reset, the gates armed; turns: the first racer's
   turn; the split pool made for the racers (RSF_SPLITS). 0 when it can't
   be */
int RaceStatus_Start(RaceStatus *self)
{
    RaceRecord *rec;
    GateClass *g;
    RaceSplit *s;
    s32 i;

    self->flags &= 0x5fe0;
    self->overTime = 0.0f;
    self->countdownTime = 0.0f;
    self->countdownTick = 0.0f;
    self->current = NULL;
    for (rec = self->records; rec != NULL; rec = rec->next)
        RaceStatus_ResetRecord(self, rec);
    for (g = self->gates; g != NULL; g = GATE_NEXT(g))
        g->field_30 |= GATE_ACTIVE;
    if (self->kind == RSKIND_TURNS && (rec = self->records) != NULL) {
        rec->flags |= RECF_IT | RECF_HOLDING;
        self->current = self->records;
        if (self->event != NULL)
            EVENT_CALL(self, RSEI_SLOT_TURN, int (*)(RaceStatusEventInterface *, RaceRecord *))(
                (RaceStatusEventInterface *)self->event, self->current);
    }
    if ((self->flags & RSF_SPLITS) && self->splitsMade != self->splitCount) {
        if (self->splitPool != NULL)
            Mem_Free(self->splitPool, kFile, 329);
        if ((self->splitPool = (RaceSplit *)Mem_Calloc(self->splitCount * self->racerCount,
                                                  sizeof(RaceSplit), kFile, 331)) == NULL)
            return 0;
        self->freeSplits = self->splitPool;
        s = self->splitPool;
        for (i = 0; i < self->splitCount * self->racerCount - 1; i++, s++)
            s->next = s + 1;
        self->splitsMade = self->splitCount;
    }
    return 1;
}

/* 0x00248020 (576 B) vtable slot 12: before the race the countdown (the
   event told each step; at its end the race on, every racer told); while
   it runs (no menu up) the kind's tick, the first player found, the
   tricks' points; then the children */
int RaceStatus_Tick(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    u32 flags = self->flags;
    float step;

    if (!(!(flags & RSF_RUNNING) || (flags & RSF_MENU)))
        {
        switch (self->kind) {
        case RSKIND_TRACK:
            RaceStatus_TickTrack(self, dt);
            break;
        case RSKIND_ENDURO:
            RaceStatus_TickEnduro(self, dt);
            break;
        case RSKIND_TIME:
            RaceStatus_TickTime(self, dt);
            break;
        case RSKIND_TURNS:
            RaceStatus_TickTurns(self, dt);
            break;
        case RSKIND_GAME:
            RaceStatus_TickGame(self, dt);
            break;
        case RSKIND_HOLD:
            RaceStatus_TickHold(self, dt);
            break;
        }
        if (self->kind != RSKIND_TURNS)
            RaceStatus_FindPlayer(self);
        RaceStatus_UpdateTricks(self, dt);
    }
    else
        {
        if (flags & RSF_COUNTDOWN) {
            step = self->countdownStep;
            if (step > 0.0f && self->event != NULL) {
                if (self->countdownTick > step || self->countdownTick == 0.0f) {
                    if (self->countdownTick > step)
                        self->countdownTick -= step;
                    EVENT_CALL(self, RSEI_SLOT_COUNTDOWN,
                               int (*)(float, float, float, RaceStatusEventInterface *))(
                        self->countdown, self->countdownTime, self->countdownStep,
                        (RaceStatusEventInterface *)self->event);
                }
                self->countdownTick += dt;
            }
            if (self->countdownTime >= self->countdown) {
                self->flags &= ~RSF_COUNTDOWN;
                self->flags |= RSF_RUNNING;
                RaceStatus_ActivateRecords(self);
                if (self->event != NULL)
                    EVENT_CALL(self, RSEI_SLOT_RACE_START, EvFn)(
                        (RaceStatusEventInterface *)self->event, self);
                for (rec = self->records; rec != NULL; rec = rec->next)
                    Link_Tell(self, rec, RSVI_SLOT_GO);
            }
            self->countdownTime += dt;
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x00248260 (508 B) a record for the racer behind link (its own if it
   has one; index -1: in order), its link pointed back; a track race
   places it on the track; turns: the first racer has the turn. NULL when
   it can't be had */
RaceRecord *RaceStatus_AddRacer(RaceStatus *self, RaceStatusVehicleInterface *link, u32 flags,
                                s32 index)
{
    RaceRecord *rec;
    RaceRecord **pp;
    s32 n;

    if (link == NULL)
        return NULL;
    if ((rec = RaceStatus_FindLink(self, link)) == NULL) {
        for (pp = &self->records, n = 0; *pp != NULL; pp = &(*pp)->next)
            n++;
        self->racerCount++;
        if ((rec = (RaceRecord *)Mem_Calloc(1, sizeof(RaceRecord), kFile, 410)) == NULL)
            return NULL;
        rec->flags = (s64)(s32)flags;
        rec->link = link;
        if (link != NULL)
            link->status = self;
        rec->nextGate = self->gates;
        if (index >= 0)
            rec->index = index;
        else
            rec->index = n;
        rec->position = n + 1;
        rec->gateIndex = 0;
        if (self->kind == RSKIND_TRACK && self->track != NULL) {
            LINK_CALL(link, RSVI_SLOT_GET_STATE, int (*)(RaceStatusVehicleInterface *, RaceRecord *))(
                link, rec);
            rec->prevPos = rec->pos;
            Track_FindNearest(self->track, &rec->pos, &rec->place, NULL, 1);
            rec->keptPlace = rec->place;
            rec->onTrack = Track_Locate(self->track, -1.0f, -1.0f, &rec->pos, &rec->keptPlace, NULL,
                                        NULL, NULL);
        } else if (self->kind == RSKIND_TURNS && self->records == NULL) {
            rec->flags |= RECF_IT | RECF_HOLDING;
            rec->timeLeft = self->timeLimit;
            self->current = rec;
            if (self->event != NULL)
                EVENT_CALL(self, RSEI_SLOT_TURN, int (*)(RaceStatusEventInterface *, RaceRecord *))(
                    (RaceStatusEventInterface *)self->event, self->current);
        }
        *pp = rec;
    }
    return rec;
}

/* 0x00248460 (92 B) a record for link linked to rec's racer (its ghost) */
RaceRecord *RaceStatus_AddLinked(RaceStatus *self, RaceRecord *rec,
                                 RaceStatusVehicleInterface *link, u32 flags)
{
    RaceRecord *r;

    if (rec == NULL || rec->link == NULL || link == NULL)
        return NULL;
    r = RaceStatus_AddRacer(self, link, flags, -1);
    rec->link->linked = r;
    return r;
}

/* 0x002484c0 (112 B) the record in position n (byPosition 1) or of racer n
   (0); else the first */
RaceRecord *RaceStatus_Find(RaceStatus *self, s32 byPosition, s32 n)
{
    RaceRecord *rec = self->records;

    switch (byPosition) {
    case 0:
        while (rec != NULL && rec->index != n)
            rec = rec->next;
        break;
    case 1:
        while (rec != NULL && rec->position != n)
            rec = rec->next;
        break;
    }
    return rec;
}

/* 0x00248530 (208 B) the countdown on (if any), else the race on at once:
   every racer racing, the event and the racers told. 1 */
int RaceStatus_Begin(RaceStatus *self)
{
    RaceRecord *rec;

    if (self->countdown > 0.0f) {
        self->flags |= RSF_COUNTDOWN;
        self->countdownTime = 0.0f;
        self->countdownTick = 0.0f;
    } else {
        self->flags &= ~RSF_COUNTDOWN;
        self->flags |= RSF_RUNNING;
        RaceStatus_ActivateRecords(self);
        if (self->event != NULL)
            EVENT_CALL(self, RSEI_SLOT_RACE_START, EvFn)((RaceStatusEventInterface *)self->event,
                                                         self);
        for (rec = self->records; rec != NULL; rec = rec->next)
            Link_Tell(self, rec, RSVI_SLOT_GO);
    }
    return 1;
}

/* 0x00248600 (280 B) a gate at pos facing dir, size its line's (GateClass
   flags kind; f70 and height its, f78 and range), last in the order, placed
   on the track (one the track won't take: NULL, left in the list, as the
   original) */
GateClass *RaceStatus_AddGate(RaceStatus *self, float f70, float height, float f78, float range,
                              s32 kind, const Vec4 *pos, const Vec4 *dir, const Vec4 *size)
{
    Vec4 p, d, s;
    GateClass *g;
    void *mem;

    VEC4_COPY_SQD3(&p, pos, &d, dir, &s, size);
    if (self->gateTail == NULL)
        return NULL;
    mem = Mem_New(0x90, kFile, 658);
    if (mem != NULL)
        mem = (__typeof__(mem))GateClass_ctor((GateClass *)mem, 1);
    g = (__typeof__(g))mem;
    g = GateClass_Set(g, kind, &p, &d, &s, &f70, &height);
    g->field_78 = f78;
    g->range = range;
    *self->gateTail = g;
    self->gateTail = &GATE_NEXT(g);
    if (self->track != NULL && !Track_PlaceGate(self->track, g))
        return NULL;
    self->gateCount++;
    return g;
}

/* 0x00248720 (160 B) gate out of the order and released. 1, 0 when it is
   not there */
int RaceStatus_RemoveGate(RaceStatus *self, GateClass *gate)
{
    GateClass **pp = &self->gates;
    GateClass *g;

    while ((g = *pp) != NULL && g != gate)
        pp = &GATE_NEXT(g);
    if (g != NULL) {
        *pp = GATE_NEXT(g);
        GO_CALL(g, GO_SLOT_RELEASE, int (*)(GateClass *))(g);
        self->gateTail = &self->gates;
        while (*self->gateTail != NULL)
            self->gateTail = &GATE_NEXT(*self->gateTail);
        self->gateCount--;
        return 1;
    }
    return 0;
}

/* 0x002487c0 (236 B) a trigger (as AddGate's gate, not on the track) */
GateClass *RaceStatus_AddTrigger(RaceStatus *self, float f70, float height, float f78,
                                 float range, s32 kind, const Vec4 *pos, const Vec4 *dir,
                                 const Vec4 *size)
{
    Vec4 p, d, s;
    GateClass *g;
    void *mem;

    VEC4_COPY_SQD3(&p, pos, &d, dir, &s, size);
    if (self->triggerTail == NULL)
        return NULL;
    mem = Mem_New(0x90, kFile, 721);
    if (mem != NULL)
        mem = (__typeof__(mem))GateClass_ctor((GateClass *)mem, 1);
    g = (__typeof__(g))mem;
    g = GateClass_Set(g, kind, &p, &d, &s, &f70, &height);
    g->field_78 = f78;
    g->range = range;
    *self->triggerTail = g;
    self->triggerTail = &GATE_NEXT(g);
    self->triggerCount++;
    return g;
}

static inline RaceSplit *RaceStatus_NewSplit(RaceStatus *self)
{
    RaceSplit *s = NULL;
    RaceSplit *p = self->freeSplits;

    if (p != NULL) {
        self->freeSplits = p->next;
        s = p;
        memset(p, 0, sizeof(RaceSplit));
        p->next = NULL;
    }
    return s;
}

static inline RaceSplit *RaceRecord_TakeOldest(RaceRecord *rec)
{
    RaceSplit *s;
    RaceSplit *p;
    RaceSplit **pp;
    RaceSplit **last = &rec->splits;

    while ((p = *last) != NULL && *(pp = &p->next) != NULL)
        last = pp;
    if (p != NULL) {
        *last = NULL;
        s = p;
    }
    return s;
}

/* 0x002488b0 (268 B) rec's lap kept (its time, start, speed, number and
   position): a new split while the racer has fewer than splitCount, else
   its oldest reused. 1 */
int RaceStatus_AddSplit(RaceStatus *self, RaceRecord *rec)
{
    RaceSplit *s;
    s32 lap;
    RaceSplit *p;
    RaceSplit **last;
    RaceSplit **pp;

    do {
        if (self->mode == 3)
            lap = rec->runs + 1;
        else
            lap = rec->lap;
    } while (0);
    if (lap < self->splitCount) {
        s = RaceStatus_NewSplit(self);
    } else {
        s = RaceRecord_TakeOldest(rec);
    }
    if (s != NULL) {
        s->lapTime = rec->lastLap;
        s->lapStart = rec->lapStart;
        s->speed = rec->speed;
        s->lap = lap;
        s->position = rec->position;
        s->next = rec->splits;
        rec->splits = s;
    }
    return 1;
}

/* 0x002489c0 (60 B) the record of link's racer */
RaceRecord *RaceStatus_FindLink(RaceStatus *self, RaceStatusVehicleInterface *link)
{
    RaceRecord *rec;

    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link == link)
            return rec;
    }
    return NULL;
}

/* 0x00248a00 (152 B) the absent racers' records moved to the dropped
   list; the rest numbered in order. 1 */
int RaceStatus_DropAbsent(RaceStatus *self)
{
    RaceRecord **pp;
    s32 place = 1;
    RaceRecord *rec;

    pp = &self->records;
    while (pp != NULL && (rec = *pp) != NULL) {
        if (rec->flags & RECF_ABSENT) {
            *pp = rec->next;
            rec->next = self->dropped;
            self->dropped = rec;
            self->racerCount--;
        } else {
            pp = &rec->next;
        }
    }
    for (rec = self->records; rec != NULL; rec = rec->next)
        rec->position = place++;
    return 1;
}

/* 0x00248aa0 (120 B) list's records (and their gate marks) freed. 0 */
int RaceStatus_FreeRecords(RaceStatus *self, RaceRecord **list)
{
    RaceRecord *rec;

    if (list == NULL)
        return 0;
    while ((rec = *list) != NULL) {
        *list = rec->next;
        if (rec->gatesPassed != NULL)
            Mem_Free(rec->gatesPassed, kFile, 1244);
        Mem_Free(rec, kFile, 1246);
    }
    return 0;
}

/* the orders the kinds rank by: q ahead of p */
#define AHEAD_PROGRESS(q, p) ((q)->progress > (p)->progress)

#define AHEAD_GATES(q, p) ((p)->gates < (q)->gates || ((q)->gates == (p)->gates && (q)->dist < (p)->dist))

#define AHEAD_TIMELEFT(q, p) ((q)->timeLeft > (p)->timeLeft)

#define AHEAD_SCORE(q, p) ((q)->score > (p)->score)

#define AHEAD_POINTS(q, p) ((q)->points > (p)->points)

typedef int (*EvGhostFn)(RaceStatusEventInterface *, RaceStatus *, RaceRecord *, RaceRecord *);

/* the records ranked by progress and renumbered; 0 without records or
   track (inlined) */
static inline int RaceStatus_RankProgress(RaceStatus *self)
{
    RaceRecord **pp;
    RaceRecord **qq;
    RaceRecord *q;

    if (self->records == NULL || self->track == NULL)
        return 0;
    pp = &self->records;
    while (*pp != NULL && (*pp)->next != NULL) {
        if (!((*pp)->flags & RECF_DONE)) {
            qq = &(*pp)->next;
            while (*qq != NULL) {
                q = *qq;
                if (AHEAD_PROGRESS(q, *pp)) {
                    *qq = q->next;
                    q->next = *pp;
                    *pp = q;
                }
                if (*qq != NULL)
                    qq = &(*qq)->next;
            }
        }
        if (*pp != NULL)
            pp = &(*pp)->next;
    }
    RaceStatus_Renumber(self);
    return 1;
}

/* the records ranked by gates and renumbered; 0 when there are none
   (inlined) */
static inline int RaceStatus_RankGates(RaceStatus *self)
{
    RaceRecord *q;
    RaceRecord **pp;
    RaceRecord **qq;
    s32 pg;

    if (self->records == NULL)
        return 0;
    pp = &self->records;
    while (*pp != NULL && (*pp)->next != NULL) {
        if (!((*pp)->flags & RECF_DONE)) {
            pg = (*pp)->gates;
            qq = &(*pp)->next;
            while (*qq != NULL) {
                s32 ng = (*qq)->gates;

                if (ng > pg || (ng == pg && (*qq)->dist < (*pp)->dist)) {
                    q = *qq;
                    *qq = q->next;
                    q->next = *pp;
                    *pp = q;
                    pg = (*pp)->gates;
                }
                if (*qq != NULL)
                    qq = &(*qq)->next;
            }
        }
        if (*pp != NULL)
            pp = &(*pp)->next;
    }
    {
    s32 place = 1;
    RaceRecord *prev = NULL;
    s32 old;
    for (q = self->records; q != NULL; q = q->next) {
        old = q->position;
        q->position = place;
        if (old < place) {
            if (q->link != NULL)
                LINK_CALL(q->link, RSVI_SLOT_POSITION, LinkPosFn)(q->link, self, q, prev, 1);
            if (self->event != NULL)
                EVENT_CALL(self, RSEI_SLOT_POSITION, EvPosFn)(
                    (RaceStatusEventInterface *)self->event, self, q, prev, 1);
        } else if (place < old) {
            if (q->link != NULL)
                LINK_CALL(q->link, RSVI_SLOT_POSITION, LinkPosFn)(q->link, self, q,
                                                                    q->next, 0);
            if (self->event != NULL)
                EVENT_CALL(self, RSEI_SLOT_POSITION, EvPosFn)(
                    (RaceStatusEventInterface *)self->event, self, q, q->next, 0);
        }
        if (place == 1 && old != 1) {
            Link_Tell(self, q, RSVI_SLOT_LEAD);
            Event_Tell(self, q, RSEI_SLOT_LEAD);
        }
        place++;
        prev = q;
    }
    }
    return 1;
}

/* the times behind the leader; 0 when there are no records (inlined) */
static inline int RaceStatus_LeaderBehind(RaceStatus *self)
{
    if (self->records == NULL)
        return 0;
    RaceStatus_TimesBehind(self);
    return 1;
}

/* the times behind the ghosts; 0 when there are no records (inlined) */
static inline int RaceStatus_GhostsBehind(RaceStatus *self)
{
    if (self->records == NULL)
        return 0;
    RaceStatus_GhostBehind(self);
    return 1;
}

/* a track racer at the line: crossed forward (a lap: best lap, splits,
   the finish, the ghost, the tellings) 1; crossed back or not 0
   (inlined) */
static inline int RaceStatus_TrackLap(RaceStatus *self, RaceRecord *rec)
{
    RaceRecord *g;
    const TrackPos *fp;
    s32 c;

    if (rec == NULL || (rec->flags & RECF_OUT))
        return 0;
    s32 &lap = rec->lap;
    float &lastLap = rec->lastLap;
    float &lapTime = rec->lapTime;
    float &lapStart = rec->lapStart;
    float &raceTime = rec->raceTime;
    float &bestLap = rec->bestLap;
    c = GateClass_Crossed(self->track->gates[1], &rec->pos, &rec->prevPos);
    if (c == 1) {
        if (!(rec->flags & RECF_START_BEHIND)) {
            if (rec->link != NULL)
                LINK_CALL(rec->link, RSVI_SLOT_GATE, LinkGateFn)(
                    rec->link, self, self->track->gates[1]);
            if (self->event != NULL)
                EVENT_CALL(self, RSEI_SLOT_GATE, EvGateFn)(
                    (RaceStatusEventInterface *)self->event, self, rec,
                    self->track->gates[1]);
            lap++;
            lapTime = 0.0f;
            lastLap = raceTime - lapStart;
            if (lastLap < 0.0f) {
                lastLap = 0.0f;
                return 0;
            }
            if (!(rec->flags & RECF_PRACTICE) &&
                (bestLap == 0.0f || lastLap < bestLap)) {
                bestLap = lastLap;
                if (self->mode != 3)
                    rec->bestLapNo = lap - 1;
                else
                    rec->bestLapNo = rec->runs;
                Link_Tell(self, rec, RSVI_SLOT_BEST_LAP);
                Event_Tell(self, rec, RSEI_SLOT_BEST_LAP);
            }
            lapStart = raceTime;
            if (self->flags & RSF_SPLITS)
                RaceStatus_AddSplit(self, rec);
            if (self->mode != 3 && self->mode != 2 && lap >= self->laps) {
                rec->flags |= RECF_DONE;
                self->flags |= RSF_FINISHED;
                Link_Tell(self, rec, RSVI_SLOT_FINISH);
                Event_Tell(self, rec, RSEI_SLOT_FINISH);
            }
            if (self->mode == 3) {
                /* split screen: the ghost on the best lap again */
                if (rec->link != NULL && (g = rec->link->linked) != NULL) {
                    Event_Tell(self, g, RSEI_SLOT_GHOST_STOP);
                    if ((bestLap < g->bestLap || g->bestLap == 0.0f) &&
                        bestLap != 0.0f) {
                        g->bestLap = bestLap;
                        if (self->event != NULL)
                            EVENT_CALL(self, RSEI_SLOT_LAP_RECORD, EvGhostFn)(
                                (RaceStatusEventInterface *)self->event,
                                self, rec, g);
                    }
                    rec->lapTime = 0.0f;
                    rec->lapStart = 0.0f;
                    rec->raceTime = 0.0f;
                    rec->progress = 0.0f;
                    rec->lapsDist = 0.0f;
                    rec->lap = 0;
                    rec->runs++;
                    g->lastLap = 0.0f;
                    g->lapTime = 0.0f;
                    g->lapStart = 0.0f;
                    g->raceTime = 0.0f;
                    g->progress = 0.0f;
                    g->lapsDist = 0.0f;
                    g->lapLength = self->track->lapLength;
                    g->lap = 0;
                    fp = self->track->gates[1]->trackPos;
                    g->keptPlace = *fp;
                    g->keptPlace.t += 1e-05f;
                    g->place = g->keptPlace;
                    g->dist = self->track->lapLength;
                    g->onTrack = 1;
                    if (rec->runs >= self->ghostRuns && g->bestLap != 0.0f) {
                        g->flags |= RECF_RACING;
                        Event_Tell(self, rec->link->linked,
                                   RSEI_SLOT_GHOST_START);
                    }
                }
            } else if (self->mode == 4) {
                rec->flags &= ~RECF_IT;
            }
            if (rec->gatesPassed != NULL)
                memset(rec->gatesPassed, 0, self->gateCount << 2);
            Link_Tell(self, rec, RSVI_SLOT_LAP);
            Event_Tell(self, rec, RSEI_SLOT_LAP);
        } else {
            rec->flags &= ~RECF_START_BEHIND;
        }
        if (rec->flags & RECF_PRACTICE)
            rec->flags &= ~RECF_PRACTICE;
        return 1;
    } else if (c == 2) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GATE_BACK, LinkGateFn)(
                rec->link, self, self->track->gates[1]);
        if (self->event != NULL)
            EVENT_CALL(self, RSEI_SLOT_GATE_BACK, EvGateFn)(
                (RaceStatusEventInterface *)self->event, self, rec,
                self->track->gates[1]);
    }
    return 0;
}

/* a.xyz -= v.xyz (inlined) */
static inline void RS_SubFrom(Vec4 *a, const V4 &v)
{
    a->x -= v.x;
    a->y -= v.y;
    a->z -= v.z;
}

/* 0x00248b20 (6508 B) a track race's tick (laps of the track): each
   racer's state; where on the track it is (off it below maxHeight, or
   past the line backwards); the gates and triggers; crossing the line a
   lap (its time, a best lap, a split, the finish; split screen: the ghost
   restarted on the player's best); its progress; its clock; the way on
   (a target ahead along the track; off it, back toward the track, and a
   respawn after respawnDelay); off course and wrong way; the time left.
   Then the race's end, the positions and the times behind. 0 without
   racers or track */
int RaceStatus_TickTrack(RaceStatus *self, float dt)
{
    Track *track;
    RaceRecord *rec;
    RaceRecord *g;
    TrackSegment *seg;
    TrackNode *node;
    TrackWalk *path;
    const TrackPos *fp;
    GateClass *fin;
    Vec4 d;
    Vec4 a;
    Vec4 b;
    float t;
    float k;
    s32 crossed;
    s32 c;

    VU0_SET_DEFAULT(&d);
    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    static s32 s_unused = -1;                   /* 0x004a7bc8 (guard 0x004614f4) */
    (void)s_unused;
    if (self->records == NULL || self->track == NULL)
        return 0;
    if (self->mode != 2 && self->mode != 3)
        RACESTATUS_SETOVER2(self, rec, RECF_DONE | RECF_TIME_UP);
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GET_STATE,
                      int (*)(RaceStatusVehicleInterface *, RaceRecord *))(rec->link, rec);
        if ((rec->flags & RECF_RACING) && (self->mode != 4 || (rec->flags & RECF_IT)) &&
            !(rec->flags & (RECF_DONE | RECF_TIME_UP))) {
            if (rec->flags & RECF_AIR)
                RaceStatus_UpdateAir(self, dt, rec);
            Track_Direction(self->track, rec->place.node, &rec->trackDir);
            rec->onTrack = Track_Locate(self->track, self->track->field_34, self->track->field_38, &rec->pos,
                                        &rec->keptPlace, NULL, &rec->place, &rec->along);
            if (self->maxHeight > 0.0f &&
                rec->place.node->center.y - rec->pos.y > self->maxHeight)
                rec->onTrack = 0;
            if ((rec->flags & RECF_PLAYER) && (seg = rec->keptPlace.segment) != NULL &&
                (seg->flags & TRACKSEG_40) && (node = rec->keptPlace.node->next) != NULL &&
                node->next == NULL)
                seg->flags &= ~TRACKSEG_40;
            RACESTATUS_CHECKGATES(self, rec, 0);
            RACESTATUS_CHECKTRIGGERS(self, rec);
            if (rec->onTrack != 0) {
                rec->lineDist = Track_Distance(self->track, &rec->keptPlace, self->track->gates[1]->trackPos, 1);
                rec->dist = Track_Distance(self->track, &rec->place,
                                           self->track->gates[1]->trackPos, 1);
                if (rec->lineDist != 0.0f && rec->lineDist < self->track->field_34 &&
                    rec->dist - rec->lineDist > self->track->field_38) {
                    /* the line just ahead: past it backwards is off the track */
                    rec->dist = rec->lineDist;
                    fin = self->track->gates[1];
                    {
                        Vec4 t_;

                        VEC4_SET(&t_, rec->pos.x - fin->pos.x, rec->pos.y - fin->pos.y, rec->pos.z - fin->pos.z, 1.0f);
                        if (VU0_DOT3(&t_, &self->track->gates[1]->dir) > 0.0f)
                            rec->onTrack = 0;
                    }
                }
                if ((self->track->field_34 < 0.0f ||
                     (rec->lineDist >= 0.0f && rec->lineDist < self->track->field_34)) &&
                    rec->prevPos.x >= 0.0f) {
                    /* the line crossed: a lap */
                    if (RaceStatus_TrackLap(self, rec)) {
                        fp = self->track->gates[1]->trackPos;
                        rec->keptPlace = *fp;
                        rec->keptPlace.t += 1e-05f;
                        rec->place = rec->keptPlace;
                        rec->lineDist = self->track->lapLength;
                        rec->dist = self->track->lapLength;
                        if (self->mode != 3)
                            rec->lapsDist += rec->lapLength;
                        rec->lapLength = self->track->lapLength;
                        rec->onTrack = 1;
                    }
                    if (self->mode != 3 && (rec->flags & RECF_DONE) &&
                        ((rec->flags & RECF_PLAYER) || (rec->flags & RECF_REMOTE)))
                        self->flags |= RSF_PLAYER_DONE;
                }
                if (((rec->along > 0.0f && rec->along < self->track->field_34) || rec->onTrack == 2) &&
                    (rec->along < rec->lineDist || rec->lineDist == 0.0f)) {
                    rec->progress = (rec->lapsDist + rec->lapLength) - rec->dist;
                    rec->keptPlace = rec->place;
                }
                if (rec->onTrack != 0)
                    rec->offTrackTime = 0.0f;
                else
                    rec->offTrackTime += dt;
            } else {
                rec->offTrackTime += dt;
            }
            rec->prevPos.x = rec->pos.x;
            rec->prevPos.y = rec->pos.y;
            rec->prevPos.z = rec->pos.z;
            if (!(self->mode == 3 || !(self->flags & RSF_OVER) || (rec->flags & RECF_DONE))) {
                /* the race over: the racer's time made up at its pace */
                rec->raceTime = self->records->raceTime + rec->behind;
                rec->lastLap = (rec->behind + rec->lapStart) / (float)(self->laps - rec->lap);
                if (rec->lastLap < rec->bestLap || rec->bestLap == 0.0f)
                    rec->bestLap = rec->lastLap;
                if (rec->raceTime < (float)self->laps * rec->bestLap)
                    rec->bestLap = rec->raceTime / (float)self->laps;
                rec->lap = self->laps;
                rec->flags |= RECF_DONE;
            } else {
                if (!(rec->flags & RECF_DONE)) {
                    rec->raceTime += dt;
                    rec->lapTime += dt;
                }
            }
            if (self->mode == 4 && (rec->flags & RECF_HOLDING))
                rec->holdTime += dt;
        } else {
            if (self->mode == 4)
                rec->onTrack = 1;
        }

        if (rec->flags & RECF_RACING && !(rec->flags & (RECF_DONE | RECF_TIME_UP))) {
            /* the way on: the track's next unmarked node ahead (10 ft back
               near the line) */
            if (rec->onTrack != 0 && rec->keptPlace.segment != NULL && rec->keptPlace.node != NULL &&
                rec->keptPlace.node->next != NULL) {
                TrackPos tp;

                tp.segment = rec->keptPlace.segment;
                tp.node = rec->keptPlace.node;
                tp.t = rec->keptPlace.t;
                while (tp.node != NULL && tp.node->next != NULL && (tp.node->field_4 & 1) &&
                       tp.node != self->track->gates[1]->trackPos->node) {
                    tp.node = tp.node->next;
                    tp.t = 0.0f;
                }
                if (tp.node->next == NULL) {
                    tp.node = tp.node->prev;
                    tp.t = 1.0f;
                }
                rec->aheadPlace.segment = tp.segment;
                rec->aheadPlace.node = tp.node;
                rec->aheadPlace.t = tp.t;
                if (!Track_PlaceOf(self->track, &tp, &a))
                    a = rec->pos;
                if (!Track_Direction(self->track, tp.node, &b)) {
                    VEC4_SET(&b, 0.0f, 0.0f, 0.0f, 1.0f);
                }
                if (rec->lineDist < 10.0f) {
                    RS_SubFrom(&a, (V4 &)b * (10.0f - rec->lineDist));
                }
                if (rec->link != NULL)
                    LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &a, &b);
            }
            if (rec->onTrack == 0) {
                TrackPos tp;

                /* back toward the track; a respawn after respawnDelay */
                track = self->track;
                if (!(track->field_34 <= 0.0f || rec->lineDist <= track->field_34)) {
                    Track_ShortestPath(track, &rec->keptPlace, track->gates[1]->trackPos, &path, NULL,
                                       1);
                    if (!Track_Advance(self->track, self->track->field_34 * 0.5f, &rec->keptPlace, &tp,
                                       &path, 0))
                        tp = rec->keptPlace;
                    Track_FreeWalkList(self->track, &path, 0);
                } else {
                    tp = rec->keptPlace;
                }
                Track_PlaceOf(self->track, &tp, &rec->target);
                rec->target.x -= rec->pos.x;
                rec->target.y -= rec->pos.y;
                rec->target.z -= rec->pos.z;
                Vec4_Normalize(&rec->target, &rec->target);
                if ((self->flags & RSF_RESPAWN) && rec->offTrackTime >= self->respawnDelay) {
                    rec->offTrackTime = 0.0f;
                    Event_Tell(self, rec, RSEI_SLOT_RESPAWN);
                    Link_Tell(self, rec, RSVI_SLOT_RESPAWN);
                }
            }
            if (self->flags & RSF_OFF_COURSE)
                RaceStatus_CheckOffCourse(self, dt, rec);
            if (self->flags & RSF_WRONG_WAY)
                RaceStatus_CheckWrongWay(self, dt, rec);
            if (self->timeLimit > 0.0f && rec->timeLeft > 0.0f && (rec->flags & RECF_RACING) &&
                !(rec->flags & (RECF_DONE | RECF_TIME_UP))) {
                if (!(rec->flags & RECF_CLOCK_HELD))
                    rec->timeLeft -= dt;
                if (rec->timeLeft <= 0.0f) {
                    rec->flags |= RECF_TIME_UP;
                    rec->timeLeft = 0.0f;
                    Link_Tell(self, rec, RSVI_SLOT_OUT_OF_TIME);
                    Event_Tell(self, rec, RSEI_SLOT_OUT_OF_TIME);
                }
            }
        } else {
            if ((rec->flags & (RECF_DONE | RECF_TIME_UP)) && rec->link != NULL)
                LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &rec->pos,
                                                                     &rec->heading);
        }
    }

    if (self->mode != 3)
        RACESTATUS_WAITOVER(self, rec, dt);
    RACESTATUS_ENDRACE(self, rec, 1);
    if (self->mode != 3) {
        if ((self->flags & RSF_RANKED) && !RaceStatus_RankProgress(self))
            return 0;
        if (!(self->flags & RSF_FINISHED) && !RaceStatus_LeaderBehind(self))
            return 0;
    } else {
        if (!(self->flags & RSF_FINISHED) && !RaceStatus_GhostsBehind(self))
            return 0;
    }
    return 1;
}

/* |v| of a vector made at the call (0 for 0; inlined) */
static inline float Vec4_LengthV(const V4 &v)
{
    float d, r;

    d = v.x * v.x + v.y * v.y + v.z * v.z;
    if (d == 0.0f)
        r = 0.0f;
    else
        r = 1.0f / RSQRTF(1.0f, d);
    return r;
}

/* a racer at its next gate: crossed (laps, best lap, the ghost, the
   tellings) or crossed back; 0 without a gate or on a negative lap
   (inlined) */
static inline int RaceStatus_EnduroGate(RaceStatus *self, RaceRecord *rec)
{
    float start;
    s32 c;
    RaceRecord *g;
    Vec4 unused;
    Vec4 *unusedAt = &unused;                   /* (never read: the vector keeps its slot) */

    if (rec == NULL || rec->nextGate == NULL)
        return 0;
    start = rec->raceTime;
    float &lapTime = rec->lapTime;
    GateClass *&next = rec->nextGate;
    s32 &gates = rec->gates;
    s32 &lap = rec->lap;
    s64 &flags = rec->flags;
    float &lastLap = rec->lastLap;
    float &bestLap = rec->bestLap;
    float &lapStart = rec->lapStart;

    c = GateClass_Crossed(rec->nextGate, &rec->pos, &rec->prevPos);
    if (c == 1) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GATE, LinkGateFn)(rec->link, self,
                                                             next);
        if (self->event != NULL)
            EVENT_CALL(self, RSEI_SLOT_GATE, EvGateFn)(
                (RaceStatusEventInterface *)self->event, self, rec, next);
        if (GATE_NEXT(next) != NULL)
            rec->lapsDist += Vec4_LengthV(V4(GATE_NEXT(next)->pos.x - next->pos.x,
                                             GATE_NEXT(next)->pos.y - next->pos.y,
                                             GATE_NEXT(next)->pos.z - next->pos.z, 1.0f));
        else
            rec->lapsDist += Vec4_LengthV(V4(self->gates->pos.x - next->pos.x,
                                             self->gates->pos.y - next->pos.y,
                                             self->gates->pos.z - next->pos.z, 1.0f));
        next = GATE_NEXT(next);
        rec->gateIndex++;
        if (next == NULL) {
            /* a lap */
            next = self->gates;
            rec->gateIndex = 0;
            lap++;
            lapTime = 0.0f;
            lastLap = start - lapStart;
            if (lastLap < 0.0f) {
                lastLap = 0.0f;
                return 0;
            }
            if (lastLap < bestLap || bestLap <= 0.0f) {
                bestLap = lastLap;
                if (self->mode != 3)
                    rec->bestLapNo = lap - 1;
                else
                    rec->bestLapNo = rec->runs;
                Link_Tell(self, rec, RSVI_SLOT_BEST_LAP);
                if (self->event != NULL)
                    VIRTUAL_CALL_ON2(self->event, RaceStatusEventInterface, vptr, RSEI_SLOT_BEST_LAP,
                                     int, RaceStatus *, RaceRecord *)(self, rec);
            }
            lapStart = start;
            if (self->flags & RSF_SPLITS)
                RaceStatus_AddSplit(self, rec);
            if (self->mode == 3 && rec->link != NULL &&
                (g = rec->link->linked) != NULL) {
                /* split screen: the ghost on the best lap again */
                Event_Tell(self, g, RSEI_SLOT_GHOST_STOP);
                if ((bestLap < g->bestLap || g->bestLap == 0.0f) &&
                    bestLap != 0.0f) {
                    g->bestLap = bestLap;
                    if (self->event != NULL)
                        EVENT_CALL(self, RSEI_SLOT_LAP_RECORD, EvGhostFn)(
                            (RaceStatusEventInterface *)self->event, self, rec, g);
                }
                rec->lapTime = 0.0f;
                rec->lapStart = 0.0f;
                rec->raceTime = 0.0f;
                rec->progress = 0.0f;
                rec->lapsDist = rec->lapLength;
                rec->lap = 0;
                rec->runs++;
                rec->nextGate = self->gates;
                rec->gates = 0;
                g->lastLap = 0.0f;
                g->lapTime = 0.0f;
                g->lapStart = 0.0f;
                g->raceTime = 0.0f;
                g->progress = 0.0f;
                g->lapsDist = rec->lapLength;
                g->nextGate = self->gates;
                g->gates = 0;
                g->lap = 0;
                if (rec->runs >= self->ghostRuns) {
                    g->flags |= RECF_RACING;
                    Event_Tell(self, rec->link->linked, RSEI_SLOT_GHOST_START);
                }
            }
            Link_Tell(self, rec, RSVI_SLOT_LAP);
            Event_Tell(self, rec, RSEI_SLOT_LAP);
        } else if (self->mode == 4) {
            rec->flags &= ~RECF_IT;
        }
        gates++;
        Link_Tell(self, rec, RSVI_SLOT_GATE_DONE);
        Event_Tell(self, rec, RSEI_SLOT_GATE_DONE);
    } else if (c == 2) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GATE_BACK, LinkGateFn)(rec->link, self,
                                                                  next);
        if (self->event != NULL)
            EVENT_CALL(self, RSEI_SLOT_GATE_BACK, EvGateFn)(
                (RaceStatusEventInterface *)self->event, self, rec, next);
    }
    if (self->mode != 2 && self->mode != 3 && !(lap < self->laps)) {
        flags |= RECF_DONE;
        self->flags |= RSF_FINISHED;
        Link_Tell(self, rec, RSVI_SLOT_FINISH);
        Event_Tell(self, rec, RSEI_SLOT_FINISH);
    }
    return 1;
}

/* 0x0024a490 (5484 B) an enduro's tick (gates in order): each racer's
   state; its next gate crossed (the lap's length grown; past the last a
   lap: its time, a best lap, a split, split screen the ghost restarted);
   the finish; the triggers; the way on (at the gate, turned toward the one
   after within 50 ft); its progress and clock; the time left; the way on
   told. Then the race's end, the positions (by gates, then the distance
   to the next) and the times behind. 0 without racers or gates (or on a
   negative lap) */
int RaceStatus_TickEnduro(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    GateClass *gate;
    Vec4 u0, u1, u2;

    VU0_SET_DEFAULT(&u0);
    VU0_SET_DEFAULT(&u1);
    VU0_SET_DEFAULT(&u2);
    static s32 s_unused = -1;                   /* 0x004a7bd0 (guard 0x004614f8) */
    (void)s_unused;
    if (self->records == NULL || self->gates == NULL)
        return 0;
    if (self->mode != 2 && self->mode != 3)
        RACESTATUS_SETOVER2(self, rec, RECF_DONE | RECF_TIME_UP);
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GET_STATE,
                      int (*)(RaceStatusVehicleInterface *, RaceRecord *))(rec->link, rec);
        if ((rec->flags & RECF_RACING) && (self->mode != 4 || (rec->flags & RECF_IT)) &&
            !(rec->flags & (RECF_DONE | RECF_TIME_UP))) {
            if (rec->flags & RECF_AIR)
                RaceStatus_UpdateAir(self, dt, rec);
            if (rec->prevPos.x >= 0.0f) {
                if (!RaceStatus_EnduroGate(self, rec))
                    return 0;
                if ((rec->flags & RECF_DONE) && ((rec->flags & RECF_PLAYER) || (rec->flags & RECF_REMOTE)))
                    self->flags |= RSF_PLAYER_DONE;
                RACESTATUS_CHECKTRIGGERS(self, rec);
            }
            /* the way on: at the next gate, turned toward the one after
               within 50 ft of it */
            gate = rec->nextGate;
            rec->lineDist = Vec4_LengthV(V4(gate->pos.x - rec->prevPos.x, gate->pos.y - rec->prevPos.y,
                                            gate->pos.z - rec->prevPos.z, 1.0f));
            rec->dist = Vec4_LengthV(V4(rec->nextGate->pos.x - rec->pos.x, rec->nextGate->pos.y - rec->pos.y,
                                        rec->nextGate->pos.z - rec->pos.z, 1.0f));
            if (rec->lineDist > 50.0f) {
                (V4 &)rec->target = (V4 &)rec->nextGate->pos - (V4 &)rec->pos;
            } else if (GATE_NEXT(rec->nextGate) != NULL) {
                (V4 &)u2 = (V4 &)GATE_NEXT(rec->nextGate)->pos - (V4 &)rec->nextGate->pos;
                (V4 &)rec->target = (V4 &)rec->nextGate->pos +
                                    (V4 &)u2 * (0.02f * (50.0f - rec->lineDist)) - (V4 &)rec->pos;
            } else {
                (V4 &)u2 = (V4 &)self->gates->pos - (V4 &)rec->nextGate->pos;
                (V4 &)rec->target = (V4 &)rec->nextGate->pos +
                                    (V4 &)u2 * (0.02f * (50.0f - rec->lineDist)) - (V4 &)rec->pos;
            }
            const V4 &unused = V4(V4_UNSET);    /* (never read; its slot is the original's) */
            Vec4_Normalize(&rec->target, &rec->target);
            rec->progress = rec->lapsDist - rec->dist;
            rec->prevPos.x = rec->pos.x;
            rec->prevPos.y = rec->pos.y;
            rec->prevPos.z = rec->pos.z;
            if (self->flags & RSF_OVER && !(rec->flags & RECF_DONE)) {
                /* the race over: the racer's time made up at its pace */
                rec->raceTime = self->records->raceTime + rec->behind;
                if (rec->lap < self->laps)
                    rec->lastLap = (rec->raceTime - rec->lapStart) / (float)(self->laps - rec->lap);
                else
                    rec->lastLap = rec->raceTime - rec->lapStart;
                if (rec->lastLap < rec->bestLap || rec->bestLap == 0.0f)
                    rec->bestLap = rec->lastLap;
                if (rec->raceTime < (float)self->laps * rec->bestLap)
                    rec->bestLap = rec->raceTime / (float)self->laps;
                rec->lap = self->laps;
                rec->flags |= RECF_DONE;
            } else {
                if (!(rec->flags & RECF_DONE)) {
                    rec->raceTime += dt;
                    rec->lapTime += dt;
                }
            }
            if (self->mode == 4 && (rec->flags & RECF_HOLDING))
                rec->holdTime += dt;
        } else {
            if ((rec->flags & (RECF_DONE | RECF_TIME_UP)) && rec->link != NULL)
                LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &rec->pos,
                                                                     &rec->heading);
        }
        if ((rec->flags & RECF_RACING) && self->timeLimit > 0.0f && rec->timeLeft > 0.0f &&
            !(rec->flags & (RECF_DONE | RECF_TIME_UP))) {
            if (!(rec->flags & RECF_CLOCK_HELD))
                rec->timeLeft -= dt;
            if (rec->timeLeft <= 0.0f) {
                rec->flags |= RECF_TIME_UP;
                rec->timeLeft = 0.0f;
                Link_Tell(self, rec, RSVI_SLOT_OUT_OF_TIME);
                Event_Tell(self, rec, RSEI_SLOT_OUT_OF_TIME);
            }
        }
        LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &rec->pos, &rec->target);
    }

    RACESTATUS_WAITOVER(self, rec, dt);
    RACESTATUS_ENDRACE(self, rec, 1);
    if (self->mode != 3) {
        if ((self->flags & RSF_RANKED) && !RaceStatus_RankGates(self))
            return 0;
        if (!(self->flags & RSF_FINISHED) && !RaceStatus_LeaderBehind(self))
            return 0;
    } else {
        if (!(self->flags & RSF_FINISHED) && !RaceStatus_GhostsBehind(self))
            return 0;
    }
    return 1;
}

/* the records ranked by time left and renumbered; 0 when there are none
   (inlined) */
static inline int RaceStatus_RankTimeLeft(RaceStatus *self)
{
    RaceRecord **pp;
    RaceRecord **qq;
    RaceRecord *q;

    if (self->records == NULL)
        return 0;
    pp = &self->records;
    while (*pp != NULL && (*pp)->next != NULL) {
        if (!((*pp)->flags & RECF_DONE)) {
            qq = &(*pp)->next;
            while (*qq != NULL) {
                q = *qq;
                if (AHEAD_TIMELEFT(q, *pp)) {
                    *qq = q->next;
                    q->next = *pp;
                    *pp = q;
                }
                if (*qq != NULL)
                    qq = &(*qq)->next;
            }
        }
        if (*pp != NULL)
            pp = &(*pp)->next;
    }
    RaceStatus_Renumber(self);
    return 1;
}

/* 0x0024ba00 (2232 B) the time left's tick (RSKIND_TIME): each racing
   racer's gates (against its next gate, as the original) and triggers;
   its time running out finishes it; its clock. Then the race's end, the
   positions by the time left and the times behind (the time left's
   lead). 0 without racers */
int RaceStatus_TickTime(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    Vec4 holder;

    VU0_SET_DEFAULT(&holder);
    if (self->records == NULL)
        return 0;
    RACESTATUS_SETOVER(self, rec, RECF_DONE);
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GET_STATE,
                      int (*)(RaceStatusVehicleInterface *, RaceRecord *))(rec->link, rec);
        if (!(rec->flags & RECF_DONE) && (rec->flags & RECF_RACING)) {
            if (rec->flags & RECF_AIR)
                RaceStatus_UpdateAir(self, dt, rec);
            RACESTATUS_CHECKGATES(self, rec, 1);
            RACESTATUS_CHECKTRIGGERS(self, rec);
            if (!(rec->flags & RECF_CLOCK_HELD))
                rec->timeLeft -= dt;
            if (rec->timeLeft <= 0.0f) {
                rec->timeLeft = 0.0f;
                rec->flags |= RECF_DONE;
                self->flags |= RSF_FINISHED;
                Event_Tell(self, rec, RSEI_SLOT_FINISH);
                Link_Tell(self, rec, RSVI_SLOT_FINISH);
            }
            if ((rec->flags & RECF_DONE) && ((rec->flags & RECF_PLAYER) || (rec->flags & RECF_REMOTE)))
                self->flags |= RSF_PLAYER_DONE;
            rec->prevPos = rec->pos;
            if (self->flags & RSF_OVER && !(rec->flags & RECF_DONE)) {
                rec->raceTime = self->records->raceTime + rec->behind;
                rec->flags |= RECF_DONE;
            } else {
                if (!(rec->flags & RECF_DONE))
                    rec->raceTime += dt;
            }
        }
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &rec->pos, NULL);
    }
    RACESTATUS_WAITOVER(self, rec, dt);
    RACESTATUS_ENDRACE(self, rec, 0);
    if ((self->flags & RSF_RANKED) && !RaceStatus_RankTimeLeft(self))
        return 0;
    if (!(self->flags & RSF_FINISHED)) {
        for (rec = self->records; rec != NULL; rec = rec->next) {
            if (rec == self->records && rec->next != NULL)
                rec->behind = rec->next->timeLeft - rec->timeLeft;
            else
                rec->behind = self->records->timeLeft - rec->timeLeft;
        }
    }
    if (self->records->flags & RECF_DONE)
        self->flags |= RSF_FINISHED;
    return 1;
}

/* 0x0024c2c0 (144 B) RSF_OVER unless two racers race, a player among
   them; its bit */
u32 RaceStatus_CheckOver(RaceStatus *self)
{
    RaceRecord *rec;
    s32 racing = 0;
    s32 players = 0;
    u64 f;

    self->flags |= RSF_OVER;
    for (rec = self->records; rec != NULL; rec = rec->next) {
        f = rec->flags;
        if ((f & RECF_RACING) && !(f & RECF_DONE) && !(f & RECF_ABSENT)) {
            racing++;
            if (f & (RECF_PLAYER | RECF_REMOTE))
                players++;
        }
    }
    if (1 < racing && players > 0)
        self->flags &= ~RSF_OVER;
    return self->flags & RSF_OVER;
}

/* 0x0024c350 (364 B) the turn to the next racer still in (the finished
   skipped; hold: the holders' tricks dropped on the way), its time
   restarted, the event told; hold: it holds */
int RaceStatus_NextTurn(RaceStatus *self, s32 hold)
{
    RaceRecord *rec;
    RaceRecord *n;
    u64 f;

    for (rec = self->records; rec != NULL && !(rec->flags & RECF_IT); rec = rec->next)
        ;
    if (rec != NULL) {
        if (hold)
            rec->flags &= ~RECF_HOLDING;
        if (rec->next != NULL)
            n = rec->next;
        else
            n = self->records;
        while (n != rec && ((f = n->flags) & RECF_DONE || (f & RECF_HOLDING))) {
            if (f & RECF_HOLDING) {
                hold = 1;
                n->flags &= ~RECF_HOLDING;
                RaceStatus_ClearTricks(self, n);
            }
            n = n->next;
            if (n == NULL)
                n = self->records;
        }
        if (n != rec) {
            rec->flags &= ~RECF_IT;
            n->flags |= RECF_IT;
        }
        n->timeLeft = self->timeLimit;
        if (hold) {
            n->flags |= RECF_HOLDING;
            self->current = n;
        }
        if (self->event != NULL)
            EVENT_CALL(self, RSEI_SLOT_TURN, int (*)(RaceStatusEventInterface *, RaceRecord *))(
                (RaceStatusEventInterface *)self->event, n);
    }
    return 1;
}

/* 0x0024c4c0 (1144 B) the turns' tick (RSKIND_TURNS): the racer whose
   turn it is - its time running out ends the turn (counted unless holding;
   maxTurns finish it), its tricks dropped, the turn passed on (unless the
   game is over); its triggers and clock. Then the race's end. 0 without
   racers */
int RaceStatus_TickTurns(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    Vec4 holder;

    VU0_SET_DEFAULT(&holder);
    if (self->records == NULL)
        return 0;
    if (self->flags & RSF_OVER)
        return 1;
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GET_STATE,
                      int (*)(RaceStatusVehicleInterface *, RaceRecord *))(rec->link, rec);
        if ((rec->flags & RECF_DONE) || !(rec->flags & RECF_IT) || !(rec->flags & RECF_RACING))
            continue;
        if (rec->flags & RECF_AIR)
            RaceStatus_UpdateAir(self, dt, rec);
        if (!(rec->flags & RECF_CLOCK_HELD))
            rec->timeLeft -= dt;
        if (rec->timeLeft <= 0.0f) {
            rec->timeLeft = 0.0f;
            if (!(rec->flags & RECF_HOLDING))
                rec->turns++;
            if ((float)rec->turns >= self->maxTurns) {
                rec->flags |= RECF_DONE;
                self->flags |= RSF_PLAYER_DONE;
                Event_Tell(self, rec, RSEI_SLOT_FINISH);
                Link_Tell(self, rec, RSVI_SLOT_FINISH);
            }
            *(s64 *)&rec->flags &= ~(RECF_TRICKS | RECF_TRICK | RECF_TRICK_HELD);
            RaceStatus_ClearTricks(self, rec);
            if (!RaceStatus_CheckOver(self))
                RaceStatus_NextTurn(self, (s32)(rec->flags & RECF_HOLDING));
        }
        RACESTATUS_CHECKTRIGGERS(self, rec);
        rec->prevPos = rec->pos;
        if (self->flags & RSF_OVER && !(rec->flags & RECF_DONE)) {
            rec->flags |= RECF_DONE;
        } else {
            if (!(rec->flags & RECF_DONE))
                rec->raceTime += dt;
        }
    }
    RACESTATUS_WAITOVER(self, rec, dt);
    RACESTATUS_ENDRACE(self, rec, 0);
    return 1;
}

/* 0x0024c940 (1700 B) the hold game's tick (RSKIND_HOLD): the holder's
   time (and best) grows; the others aim at it (the last holder's place
   met, from (0, 0, 0) before it, as the original); the time left; the
   triggers. Then the positions by score and the race's end. 1 */
int RaceStatus_TickHold(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    Vec4 holder;
    float d, k;
    float t;

    VU0_SET_DEFAULT(&holder);
    RACESTATUS_SETOVER(self, rec, RECF_DONE);
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GET_STATE,
                      int (*)(RaceStatusVehicleInterface *, RaceRecord *))(rec->link, rec);
        if ((rec->flags & RECF_RACING) && !(rec->flags & RECF_DONE)) {
            if (rec->flags & RECF_AIR)
                RaceStatus_UpdateAir(self, dt, rec);
            if ((rec->flags & RECF_HOLDING))
        {
                t = rec->holdTime + dt;
                rec->holdTime = t;
                if (t > rec->bestHold)
                    rec->bestHold = t;
                rec->field_190 += dt / rec->field_194;
                holder = rec->pos;
                rec->targetDist = 0.0f;
                VEC4_SET(&rec->target, 0.0f, 0.0f, 0.0f, 1.0f);
            }
    else
        {
                rec->holdTime = 0.0f;
                {
                    Vec4 t;

                    VEC4_SET(&t, holder.x - rec->pos.x, holder.y - rec->pos.y, holder.z - rec->pos.z, 1.0f);
                    rec->target = t;
                }
                d = rec->target.x * rec->target.x + rec->target.y * rec->target.y + rec->target.z * rec->target.z;
                rec->targetDist = (0.0f == d) ? 0.0f : 1.0f / (RSQRTF(1.0f, d));
                if (rec->targetDist > 0.0f) {
                    k = 1.0f / rec->targetDist;
                    rec->target.x *= k;
                    rec->target.y *= k;
                    rec->target.z *= k;
                }
            }
            if (self->timeLimit > 0.0f) {
                if (!(rec->flags & RECF_CLOCK_HELD))
                    rec->timeLeft -= dt;
                if (rec->timeLeft <= 0.0f) {
                    rec->flags |= RECF_DONE;
                    self->flags |= RSF_FINISHED;
                    rec->timeLeft = 0.0f;
                }
            }
            RACESTATUS_CHECKTRIGGERS(self, rec);
        }
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &rec->pos,
                                                                 &rec->heading);
    }
    if ((self->flags & RSF_RANKED) && self->records != NULL) {
        RACESTATUS_SORT(self, AHEAD_SCORE, 1);
        RaceStatus_Renumber(self);
    }
    RACESTATUS_ENDRACE(self, rec, 0);
    return 1;
}

/* 0x0024cff0 (664 B) a touches b (relay: a runner near the start with its
   team-mate; else a hold game): the holding passed on after handOverTime
   held. 1 when it was */
int RaceStatus_TagPassed(RaceStatus *self, RaceRecord *a, RaceRecord *b)
{
    s32 passed = 0;

    if (self->mode == 4) {
        if ((a->flags & RECF_HOLDING) && !(b->flags & RECF_HOLDING)) {
            if (a->holdTime >= self->handOverTime && !(a->flags & RECF_IT) &&
                RaceStatus_NearStart(self, a) && RaceStatus_NearStart(self, b) &&
                a->team == b->team) {
                b->flags |= RECF_HOLDING;
                b->flags |= RECF_IT;
                a->flags &= ~RECF_HOLDING;
                a->holdTime = 0.0f;
                b->lap = a->lap;
                b->keptPlace = a->keptPlace;
                b->lastLap = a->lastLap;
                passed = 1;
            }
        } else if (!(a->flags & RECF_HOLDING) && (b->flags & RECF_HOLDING)) {
            if (b->holdTime >= self->handOverTime && !(b->flags & RECF_IT) &&
                RaceStatus_NearStart(self, a) && RaceStatus_NearStart(self, b) &&
                a->team == b->team) {
                a->flags |= RECF_HOLDING;
                a->flags |= RECF_IT;
                b->flags &= ~RECF_HOLDING;
                b->holdTime = 0.0f;
                a->lap = b->lap;
                a->keptPlace = b->keptPlace;
                a->lastLap = b->lastLap;
                passed = 1;
            }
        }
    } else {
        if ((a->flags & RECF_HOLDING) && !(b->flags & RECF_HOLDING)) {
            if (a->holdTime >= self->handOverTime) {
                b->flags |= RECF_HOLDING;
                a->flags &= ~RECF_HOLDING;
                a->holdTime = 0.0f;
                passed = 1;
            }
        } else if (!(a->flags & RECF_HOLDING) && (b->flags & RECF_HOLDING)) {
            if (b->holdTime >= self->handOverTime) {
                a->flags |= RECF_HOLDING;
                b->flags &= ~RECF_HOLDING;
                b->holdTime = 0.0f;
                passed = 1;
            }
        }
    }
    return passed;
}

/* 0x0024d290 (400 B) rec within nearDist of the start (the track's line,
   an enduro's first gate) */
int RaceStatus_NearStart(RaceStatus *self, RaceRecord *rec)
{
    GateClass *g;
    float d;

    if (self->kind == RSKIND_TRACK) {
        if (self->track != NULL && (g = self->track->gates[1]) != NULL) {
            d = Vec4_Distance(&g->pos, &rec->pos);
            if (d <= self->nearDist)
                return 1;
        }
    } else if (self->kind == RSKIND_ENDURO && (g = self->gates) != NULL) {
        d = Vec4_Distance(&g->pos, &rec->pos);
        if (d <= self->nearDist)
            return 1;
    }
    return 0;
}

/* 0x0024d420 (76 B) current: the first player's record */
int RaceStatus_FindPlayer(RaceStatus *self)
{
    self->current = self->records;
    while (self->current != NULL && !(self->current->flags & RECF_PLAYER))
        self->current = self->current->next;
    if (!(self->current != NULL))
        return 0;
    return 1;
}

/* 0x0024d470 (56 B) every racer in the race racing. 1 */
int RaceStatus_ActivateRecords(RaceStatus *self)
{
    RaceRecord *rec;

    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (!(rec->flags & RECF_OUT))
            rec->flags |= RECF_RACING;
    }
    return 1;
}

/* 0x0024d4b0 (260 B) vtable slot 16: (RSF_DRAW: the gates' lines, not in
   this build) the children's */
int RaceStatus_Render3D(RaceStatus *self)
{
    Vec4 a, b;
    GateClass *g;

    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    if ((self->flags & RSF_DRAW)) {
        for (g = self->gates; g != NULL; g = GATE_NEXT(g)) {
            a = g->pos;
            b = Vec4Diff(a, g->size);
            b.y += 10.0f;
            a.y += 2.5f;
            b = Vec4Sum(a, g->size);
            b.y += 2.5f;
        }
    }
    return GameObject_Render3D(&self->base);
}

/* 0x0024d5c0 (128 B) rec's jump begun: its tricks counted while the race
   runs (turns: on its turn). 0 without a record */
int RaceStatus_StartTricks(RaceStatus *self, RaceRecord *rec)
{
    u64 f;

    if (rec == NULL)
        return 0;
    if ((self->flags & RSF_RUNNING) && !(self->flags & RSF_MENU) &&
        (self->kind != RSKIND_TURNS || (rec->flags & RECF_IT))) {
        f = rec->flags;
        if ((f & RECF_RACING) && !(f & RECF_DONE)) {
            rec->flags = f | RECF_TRICKS;
            rec->trickTime = 0.0f;
            rec->combo = 0;
        }
    }
    return 1;
}

/* 0x0024d640 (68 B) rec's tricks back in the pool. 0 without a record */
int RaceStatus_ClearTricks(RaceStatus *self, RaceRecord *rec)
{
    RaceTrick *t;

    if (rec == NULL)
        return 0;
    while ((t = rec->tricks) != NULL) {
        rec->tricks = t->next;
        if (t != NULL) {
            t->next = self->freeTricks;
            self->freeTricks = t;
        }
    }
    rec->combo = 0;
    return 1;
}

/* a value brought down to a multiple of step, and to the nearest one:
   the original's inline asm (the quotient kept in $f5) */
static inline float Float_FloorTo(float value, float step)
{
    float r;

    asm { div.s $f5, value, step; cvt.w.s $f5, $f5; cvt.s.w $f5, $f5; mul.s r, $f5, step }
    return r;
}

static inline float Float_RoundTo(float value, float step)
{
    float r;

    asm { div.s $f5, value, step; lui $v0, 0x3f00; mtc1 $v0, $f0; add.s $f5, $f0, $f5; cvt.w.s $f5, $f5; cvt.s.w $f5, $f5; mul.s r, $f5, step }
    return r;
}

/* 0x0024d690 (868 B) rec's jump over (landed or not): unless the event or
   the racer takes it, its tricks' points (x multiplier when landed) to
   its points, rounded down to pointsStep; turns: a turn used unless the
   tricks matched the holder's (a fall loses the hold), maxTurns finish
   it, the turn passed on (or the game over). 0 when not tricking */
int RaceStatus_EndTricks(RaceStatus *self, float multiplier, RaceRecord *rec, s32 landed)
{
    RaceTrick *b;
    RaceTrick *a;
    s32 handled = 0;
    s32 hold = 0;

    if (rec == NULL || !(rec->flags & RECF_TRICKS))
        return 0;
    rec->flags &= ~(RECF_TRICKS | RECF_TRICK | RECF_TRICK_HELD);
    if (self->event != NULL)
        handled = EVENT_CALL(self, RSEI_SLOT_TRICKS_END,
                             int (*)(RaceStatusEventInterface *, float, RaceRecord *, s32))(
            (RaceStatusEventInterface *)self->event, multiplier, rec, landed);
    if (rec->link != NULL && !handled)
        handled = LINK_CALL(rec->link, RSVI_SLOT_TRICKS_END,
                            int (*)(RaceStatusVehicleInterface *, RaceRecord *, s32, float))(
            rec->link, rec, landed, multiplier);
    if (!handled) {
        rec->trickPoints = 0.0f;
        for (b = rec->tricks; b != NULL; b = b->next)
            rec->trickPoints += b->points;
        if (landed)
            rec->points += rec->trickPoints * multiplier;
        rec->trickPoints = 0.0f;
        rec->points = Float_FloorTo(rec->points, self->pointsStep);
    }
    if (self->kind == RSKIND_TURNS) {
        if (rec->flags & RECF_IT) {
            if (!(rec->flags & RECF_HOLDING)) {
            if (landed) {
                if (self->current != NULL) {
                    /* matching the holder's tricks keeps the turn */
                    a = self->current->tricks;
                    b = rec->tricks;
                    while (a != NULL && b != NULL) {
                        if (a->id != b->id ||
                            ((a->flags & RTRICK_TIMED) &&
                             FABSF(a->held - b->held) >= self->trickTolerance)) {
                            b = NULL;
                            rec->turns++;
                        } else {
                            a = a->next;
                            b = b->next;
                            if (a == NULL && b != NULL)
                                rec->turns++;
                            else if (a != NULL && b == NULL)
                                rec->turns++;
                        }
                    }
                }
            } else {
                rec->turns++;
            }
                RaceStatus_ClearTricks(self, rec);
            } else if (!landed) {
                rec->flags = rec->flags & ~RECF_HOLDING;
                hold = 1;
                RaceStatus_ClearTricks(self, rec);
            }
            if ((float)rec->turns >= self->maxTurns) {
                rec->flags |= RECF_DONE;
                self->flags |= RSF_PLAYER_DONE;
                Event_Tell(self, rec, RSEI_SLOT_FINISH);
                Link_Tell(self, rec, RSVI_SLOT_FINISH);
            }
            if (!(RaceStatus_CheckOver(self))) {
                RaceStatus_NextTurn(self, hold);
            } else {
                if (!(self->flags & RSF_OVER_SENT)) {
                    self->flags |= RSF_OVER_SENT;
                    if (self->event != NULL)
                        EVENT_CALL(self, RSEI_SLOT_RACE_OVER, int (*)(RaceStatusEventInterface *))(
                            (RaceStatusEventInterface *)self->event);
                }
            }
        }
    } else {
        RaceStatus_ClearTricks(self, rec);
    }
    return 1;
}

/* 0x0024da00 (304 B) a trick added to rec's jump (base x multiplier
   points; rate more a second held; rounded to step); a trick on. 0 when
   not tricking or the pool is empty */
int RaceStatus_AddTrick(float base, float f18, float rate, float multiplier, float step,
                        RaceStatus *self, RaceRecord *rec, s32 id, u32 flags)
{
    RaceTrick *t;
    RaceTrick *p;

    if (rec == NULL || !(rec->flags & RECF_TRICKS))
        return 0;
    p = self->freeTricks;
    t = NULL;
    if (p != NULL) {
        self->freeTricks = p->next;
        t = p;
        memset(p, 0, sizeof(RaceTrick));
        p->next = NULL;
    }
    if (t == NULL)
        return 0;
    t->id = id;
    t->base = base;
    t->field_18 = f18;
    t->rate = rate;
    t->multiplier = multiplier;
    t->points = t->base * multiplier;
    t->step = step;
    t->flags = flags | RTRICK_COUNTED;
    t->next = rec->tricks;
    rec->tricks = t;
    rec->combo++;
    rec->flags |= RECF_TRICK;
    return 1;
}

/* the trick's points rounded to its step (inlined) */
static inline void RaceTrick_Round(RaceTrick *t)
{
    float step = t->step;

    if (step > 0.0f) {
        if (t->flags & RTRICK_FLOOR)
            t->points = Float_FloorTo(t->points, step);
        else if (t->flags & RTRICK_ROUND)
            t->points = Float_RoundTo(t->points, step);
    }
}

/* 0x0024db30 (380 B) rec's trick over: unless the event or the racer
   takes it, landed its points x multiplier (rounded), else not counted.
   0 when none was on */
int RaceStatus_EndTrick(RaceStatus *self, float multiplier, RaceRecord *rec, s32 landed)
{
    RaceTrick *t;
    s32 handled = 0;

    if (rec == NULL || !(rec->flags & RECF_TRICK) || !(rec->flags & RECF_TRICKS))
        return 0;
    if (self->event != NULL)
        handled = EVENT_CALL(self, RSEI_SLOT_TRICK_END,
                             int (*)(RaceStatusEventInterface *, float, RaceRecord *, s32))(
            (RaceStatusEventInterface *)self->event, multiplier, rec, landed);
    if (rec->link != NULL && !handled)
        handled = LINK_CALL(rec->link, RSVI_SLOT_TRICK_END,
                            int (*)(RaceStatusVehicleInterface *, RaceRecord *, s32, float))(
            rec->link, rec, landed, multiplier);
    t = rec->tricks;
    if (t != NULL && !handled) {
        if (landed) {
            t->points *= multiplier;
            RaceTrick_Round(rec->tricks);
        } else {
            t->flags &= ~RTRICK_COUNTED;
        }
    }
    rec->flags &= ~(RECF_TRICK | RECF_TRICK_HELD);
    return 1;
}

/* 0x0024dcb0 (80 B) rec's trick held (its points growing) or let go. 0
   without a record */
int RaceStatus_HoldTrick(RaceStatus *self, RaceRecord *rec, s32 on)
{
    if (rec == NULL)
        return 0;
    if (on) {
        if (rec->flags & RECF_TRICK)
            rec->flags |= RECF_TRICK_HELD;
    } else {
        rec->flags &= ~RECF_TRICK_HELD;
    }
    return 1;
}

/* 0x0024dd00 (508 B) each tricking racer's jump time; a held trick's
   points grown (unless an earlier racer's were taken, as the original);
   the jump's counted points (rounded down to pointsStep) to the event,
   else the racer. 1 */
int RaceStatus_UpdateTricks(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    RaceTrick *t;
    u32 f;
    s32 handled = 0;

    for (rec = self->records; rec != NULL; rec = rec->next) {
        f = (u32)rec->flags;
        t = rec->tricks;
        if (!(f & RECF_RACING) || !(f & RECF_TRICKS))
            continue;
        rec->trickTime += dt;
        if ((f & RECF_TRICK) && (f & RECF_TRICK_HELD) && t != NULL && !handled) {
            t->held += dt;
            t->points = t->base + t->held * t->rate;
            t->points *= t->multiplier;
            RaceTrick_Round(rec->tricks);
        }
        rec->trickPoints = 0.0f;
        for (; t != NULL; t = t->next) {
            if ((t->flags & 0x1))
                rec->trickPoints += t->points;
        }
        rec->trickPoints = Float_FloorTo(rec->trickPoints, self->pointsStep);
        if (self->event != NULL)
            handled = EVENT_CALL(self, RSEI_SLOT_TRICKS, EvRecFn)(
                (RaceStatusEventInterface *)self->event, self, rec);
        if (rec->link != NULL && !handled)
            handled = LINK_CALL(rec->link, RSVI_SLOT_TRICKS, RecFn)(rec->link, self, rec);
    }
    return 1;
}

/* 0x0024df00 (100 B) rec's time left set to t (how 2), less t (1) or more
   (0). 0 without a record */
int RaceStatus_SetTime(RaceStatus *self, float t, RaceRecord *rec, s32 how)
{
    if (rec == NULL)
        return 0;
    switch (how) {
    case 0:
        rec->timeLeft += t;
        break;
    case 1:
        rec->timeLeft -= t;
        break;
    case 2:
        rec->timeLeft = t;
        break;
    }
    return 1;
}

/* 0x0024df70 (716 B) rec's jumps: in the air its height and air time (a
   takeoff: its place kept, a jump counted); on the ground its time there
   (a landing: the jump's distance); landedTime after a landing the
   farthest, highest and longest jumps told (the flag cleared on the
   status, not the record, as the original). 1 */
int RaceStatus_UpdateAir(RaceStatus *self, float dt, RaceRecord *rec)
{
    if (rec->flags & RECF_ON_GROUND) {
        rec->groundTime += dt;
        if (!(rec->flags & RECF_WAS_ON_GROUND)) {
            rec->landPos = rec->pos;
            rec->jumpDist = Vec4_Distance(&rec->landPos, &rec->takeoffPos);
            rec->flags |= RECF_JUMP;
        }
        rec->flags |= RECF_WAS_ON_GROUND;
    } else {
        rec->groundTime = 0.0f;
        if (rec->flags & RECF_WAS_ON_GROUND) {
            rec->takeoffPos = rec->pos;
            rec->jumpHeight = 0.0f;
            rec->jumps++;
        }
        if (rec->height > rec->jumpHeight)
            rec->jumpHeight = rec->height;
        rec->airTime += dt;
        rec->flags &= ~RECF_WAS_ON_GROUND;
    }
    if ((rec->flags & RECF_JUMP) && rec->groundTime >= self->landedTime) {
        if (rec->jumpDist > rec->bestJumpDist) {
            rec->bestJumpDist = rec->jumpDist;
            Event_Tell(self, rec, RSEI_SLOT_JUMP_DIST);
            Link_Tell(self, rec, RSVI_SLOT_JUMP_DIST);
        }
        if (rec->jumpHeight > rec->bestJumpHeight) {
            rec->bestJumpHeight = rec->jumpHeight;
            Event_Tell(self, rec, RSEI_SLOT_JUMP_HEIGHT);
            Link_Tell(self, rec, RSVI_SLOT_JUMP_HEIGHT);
        }
        if (rec->airTime > rec->bestAirTime) {
            rec->bestAirTime = rec->airTime;
            Event_Tell(self, rec, RSEI_SLOT_AIR_TIME);
            Link_Tell(self, rec, RSVI_SLOT_AIR_TIME);
        }
        rec->airTime = 0.0f;
        self->flags &= ~RSF_JUMP;
    }
    return 1;
}

/* 0x0024e240 (376 B) rec off the track offCourseDelay: RECF_OFF_COURSE
   (blinking every offCourseBlink); back on it cleared; a change told. 0
   without a record */
int RaceStatus_CheckOffCourse(RaceStatus *self, float dt, RaceRecord *rec)
{
    s32 changed = 0;
    float t;

    if (rec == NULL)
        return 0;
    if (rec->onTrack == 0) {
        t = rec->offCourseTime + dt;
        rec->offCourseTime = t;
        if (t >= self->offCourseDelay) {
            if (self->offCourseBlink > 0.0f) {
                rec->offCourseBlink = rec->offCourseBlink + dt;
                if (rec->offCourseBlink >= self->offCourseBlink)
                    rec->offCourseBlink = 0.0f;
                if (rec->offCourseBlink == 0.0f) {
                    if (rec->flags & RECF_OFF_COURSE) {
                        rec->flags &= ~RECF_OFF_COURSE;
                        changed = 1;
                    } else {
                        rec->flags |= RECF_OFF_COURSE;
                        changed = 1;
                    }
                }
            } else {
                changed = 1;
                rec->flags |= RECF_OFF_COURSE;
            }
        }
    } else {
        rec->offCourseTime = 0.0f;
        rec->offCourseBlink = 0.0f;
        if (rec->flags & RECF_OFF_COURSE) {
            changed = 1;
            rec->flags &= ~RECF_OFF_COURSE;
        }
    }
    if (changed) {
        Event_Tell(self, rec, RSEI_SLOT_GUIDES);
        Link_Tell(self, rec, RSVI_SLOT_GUIDES);
    }
    return 1;
}

/* 0x0024e3c0 (480 B) rec heading against the track wrongWayDelay:
   RECF_WRONG_WAY (blinking every wrongWayBlink); else cleared - and told
   each tick (as the original). 0 without a record */
int RaceStatus_CheckWrongWay(RaceStatus *self, float dt, RaceRecord *rec)
{
    s32 changed = 0;

    if (rec == NULL)
        return 0;
    if ((rec->flags & RECF_RACING) &&VU0_DOT3(&rec->heading, &rec->trackDir) <= 0.0f) {
        rec->backTime += dt;
        if (rec->backTime >= self->wrongWayDelay || self->wrongWayDelay < 0.0f) {
            if (self->wrongWayBlink > 0.0f) {
                rec->backBlink += dt;
                if (rec->backBlink >= self->wrongWayBlink)
                    rec->backBlink = 0.0f;
                if (rec->backBlink == 0.0f) {
                    if (rec->flags & RECF_WRONG_WAY)
                        rec->flags &= ~RECF_WRONG_WAY;
                    else
                        rec->flags |= RECF_WRONG_WAY;
                    changed = 1;
                }
            } else if (!(rec->flags & RECF_WRONG_WAY)) {
                changed = 1;
                rec->flags |= RECF_WRONG_WAY;
            }
        }
    } else {
        rec->backTime = 0.0f;
        rec->backBlink = 0.0f;
        if (rec->flags & RECF_WRONG_WAY) {
            changed = 1;
            rec->flags &= ~RECF_WRONG_WAY;
        } else {
            changed = 1;
            rec->flags &= ~RECF_WRONG_WAY;
        }
    }
    if (changed) {
        Event_Tell(self, rec, RSEI_SLOT_WRONG_WAY);
        Link_Tell(self, rec, RSVI_SLOT_WRONG_WAY);
    }
    return 1;
}

/* 0x0024e5a0 (1420 B) a game's tick (points): each racer's jumps, clock
   and time left (its end finishes it), triggers, its place told. Then the
   positions by points (all of them) and the race's end. 1 */
int RaceStatus_TickGame(RaceStatus *self, float dt)
{
    RaceRecord *rec;
    Vec4 holder;

    VU0_SET_DEFAULT(&holder);
    RACESTATUS_SETOVER(self, rec, RECF_DONE);
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_GET_STATE,
                      int (*)(RaceStatusVehicleInterface *, RaceRecord *))(rec->link, rec);
        if (!(rec->flags & RECF_RACING) || ((rec->flags & 0x1)))
            continue;
        if (rec->flags & RECF_AIR)
            RaceStatus_UpdateAir(self, dt, rec);
        rec->raceTime += dt;
        if (self->timeLimit > 0.0f) {
            if (!(rec->flags & RECF_CLOCK_HELD))
                rec->timeLeft -= dt;
            if (rec->timeLeft <= 0.0f) {
                rec->flags |= RECF_DONE;
                self->flags |= RSF_FINISHED;
                rec->timeLeft = 0.0f;
                Link_Tell(self, rec, RSVI_SLOT_FINISH);
                Event_Tell(self, rec, RSEI_SLOT_FINISH);
            }
        }
        RACESTATUS_CHECKTRIGGERS(self, rec);
        if (rec->link != NULL)
            LINK_CALL(rec->link, RSVI_SLOT_TARGET, LinkTargetFn)(rec->link, &rec->pos,
                                                                 &rec->heading);
    }
    if ((self->flags & RSF_RANKED) && self->records != NULL) {
        RACESTATUS_SORT(self, AHEAD_POINTS, 0);
        RaceStatus_Renumber(self);
    }
    RACESTATUS_ENDRACE(self, rec, 0);
    return 1;
}

/* 0x0024eb30 (120 B) the positions: the racing first, in order */
void RaceStatus_NumberPositions(RaceStatus *self)
{
    s32 place = 1;
    RaceRecord *rec;

    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (rec->flags & RECF_RACING)
            rec->position = place++;
    }
    for (rec = self->records; rec != NULL; rec = rec->next) {
        if (!(rec->flags & RECF_RACING))
            rec->position = place++;
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042fc70 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042fc88 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042fc98 */
static const void *RaceStatusClass_typeinfo_bases[] = {      /* 0x0042fca0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *RaceStatusClass_typeinfo[2] = { "RaceStatusClass", RaceStatusClass_typeinfo_bases };     /* 0x0042fcb8 */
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
void *RaceStatusClass_vtable[] = {            /* 0x004594c0 */
    (void *)RaceStatusClass_typeinfo, 0, (void *)RaceStatus_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)RaceStatus_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)RaceStatus_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
