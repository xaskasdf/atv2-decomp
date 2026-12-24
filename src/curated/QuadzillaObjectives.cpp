/* QuadzillaObjectives.cpp - curated reconstruction of TU
 * "QuadzillaObjectives.cpp" (0x2fa0d0-0x2fc6bf, its name at 0x43c7f0): the
 * objective event's goals (curated/quadzilla_objectives.h) -
 * QuadzillaObjective (its own starts, its description and toy file, the
 * winners) and its kinds: CherryPickObjective (the toy file's targets:
 * each hit gives points and time; the most hits win), StuntObjective (the
 * track's point levels; the most points win) and ComboMamboObjective
 * ("CombosToWin" different combos; the most combos win); the racers'
 * orderings (qsort comparisons) and the targets' trigger action.
 * Jukebox.cpp ends before it; QuadzillaEventObjective.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/quadzilla_objectives.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"
#include "curated/quadzilla_rider.h"    /* QuadzillaRider.trick */
#include "curated/quadzilla_overlay_manager.h"
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show, signs, compasses */
#include "curated/trigger_object.h"     /* TriggerObject_AddPair/RemovePair */
#include "curated/psx_audio.h"          /* SOUND_SLOT_PLAY */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy */
#include "curated/vu0.h"
#include "curated/v4.h"

extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */

static const char kFile[] = "QuadzillaObjectives.cpp";

#define OBJECTIVE_VTABLE        (QuadzillaObjective_vtable)
#define CHERRYPICK_VTABLE       (CherryPickObjective_vtable)
#define STUNTOBJECTIVE_VTABLE   (StuntObjective_vtable)
#define COMBOMAMBO_VTABLE       (ComboMamboObjective_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define OBJ_EVENT()             ((QuadzillaObjectiveEvent *)GAME()->event)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define OVM(e)                  ((QuadzillaOverlayManager *)(e)->base.overlays)
#define MI_HIDE(o)              OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(void *, s32))(o, 0)
#define RACER_REC(e, i)         ((RaceRecord *)RACERS_VEHICLES((e)->base.racers)[i]->base.base.driver)
#define TOY_CHARACTER(m)        (*(GameObject **)((KeyFramedModel *)(m))->character) /* its vbase */
#define MAX_COMBO_TRICKS        25

/* the vector header (static initializer 0x00450370) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a96b0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a96c0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a96d0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a96e0 */

/* the quad's collision objects a target's trigger ignores or not */
static inline void Objective_PairQuad(TriggerObject *trig, QuadzillaVehicle *v, int add)
{
    int (*pair)(TriggerObject *, CollisionObject *) =
        add ? TriggerObject_AddPair : TriggerObject_RemovePair;

    pair(trig, v->bodyColl);
    pair(trig, v->arRay);
    pair(trig, v->aoRay);
    pair(trig, v->base.base.ray);
    pair(trig, v->bodyColl);
    pair(trig, &v->base.base.tireColls[0]->base);
    pair(trig, &v->base.base.tireColls[1]->base);
    pair(trig, &v->base.base.tireColls[2]->base);
    pair(trig, &v->base.base.tireColls[3]->base);
}

/* the racers' places from the event's order (from 1) */
static inline void Objective_SetPlaces(QuadzillaObjective *self)
{
    s32 i;

    for (i = 0; i < SETTINGS()->players; i++)
        RACER_REC(self->event, self->event->order[i])->position = i + 1;
}

/* 0x002fa0d0 (72 B) qsort: the current CherryPick's hits, the most first */
int CherryPick_CompareHits(const void *a, const void *b)
{
    CherryPickObjective *cur = (CherryPickObjective *)OBJ_EVENT()->current;

    return (cur->hits[*(const s32 *)a] > cur->hits[*(const s32 *)b]) ? -1 : 1;
}

/* 0x002fa120 (112 B) qsort: the racers' points, the most first */
int Objectives_ComparePoints(const void *a, const void *b)
{
    QuadzillaEvent *ev = (QuadzillaEvent *)GAME()->event;
    float pa = ((RaceRecord *)RACERS_VEHICLES(ev->racers)[*(const s32 *)a]->base.base.driver)->points;
    float pb = ((RaceRecord *)RACERS_VEHICLES(ev->racers)[*(const s32 *)b]->base.base.driver)->points;

    return (!(pa > pb)) ? 1 : -1;
}

/* 0x002fa190 (112 B) qsort: the current ComboMambo's combos, the most first */
int ComboMambo_CompareCount(const void *a, const void *b)
{
    ComboMamboObjective *cur = (ComboMamboObjective *)OBJ_EVENT()->current;

    return (cur->racers[*(const s32 *)a].count > cur->racers[*(const s32 *)b].count) ? -1 : 1;
}

/* 0x002fa200 (32 B) qsort: the lower index first */
int Objectives_CompareIndex(const void *a, const void *b)
{
    return (*(const s32 *)a < *(const s32 *)b) ? -1 : 1;
}

/* 0x002fa220 (180 B) */
QuadzillaObjective *QuadzillaObjective_ctor(QuadzillaObjective *volatile self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = OBJECTIVE_VTABLE;
    self->kind = OBJKIND_BASE;
    self->start = NULL;
    self->event = NULL;
    self->done = 0;
    self->completed = 0;
    strcpy(self->description, "No Description");
    for (i = 0; i < 4; i++) {
        self->won[i] = 0;
        self->winner[i] = 0;
    }
    return self;
}

/* 0x002fa2e0 (124 B) its starts deleted */
QuadzillaObjective *QuadzillaObjective_dtor(QuadzillaObjective *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = OBJECTIVE_VTABLE;
        if (self->start != NULL) {
            QuadzillaPlayerStart_dtor(self->start, 1);
            self->start = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002fa360 (96 B) the event's; its starts and its section read (slot
   33) */
int QuadzillaObjective_Load(QuadzillaObjective *self, ParameterBlock *pb, QuadzillaScene *scene,
                            QuadzillaObjectiveEvent *event)
{
    self->event = event;
    QuadzillaObjective_ReadStart(self, pb);
    GO_CALL(self, OBJ_SLOT_READ, void (*)(QuadzillaObjective *, ParameterBlock *,
                                          QuadzillaScene *))(self, pb, scene);
    return (int)GameObject_Self(&self->base);
}

/* 0x002fa3c0 (476 B) its own starts: "DefaultStartPosition" (none: no
   starts), "DefaultStartDirection", "NumStartPositions" of "Start<n>" /
   "Direction<n>" (the first the default) */
void QuadzillaObjective_ReadStart(QuadzillaObjective *self, ParameterBlock *pb)
{
    QuadzillaPlayerStart *s;
    char key[0x110];
    void *p;
    s32 i;

    if (pb != NULL) {
        p = Mem_New(0x40, kFile, 102);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaPlayerStart_ctor((QuadzillaPlayerStart *)p);
        self->start = (__typeof__(self->start))p;
        if (!ParameterBlock_GetVector(pb, "DefaultStartPosition", &s_origin.x,
                                      &self->start->base.pos.x)) {
            QuadzillaPlayerStart_dtor(self->start, 1);
            self->start = NULL;
            return;
        }
        ParameterBlock_GetVector(pb, "DefaultStartDirection", &s_axisZ.x, &self->start->base.dir.x);
        ParameterBlock_GetInt(pb, "NumStartPositions", 0, &self->start->count);
        if (self->start->count == 0)
            return;
        self->start->positions = (Vec4 *)Mem_Calloc(self->start->count, 0x10, kFile, 120);
        self->start->directions = (Vec4 *)Mem_Calloc(self->start->count, 0x10, kFile, 121);
        for (i = 0; s = self->start, i < s->count; i++) {
            snprintf(key, 0x104, "Start%d", i + 1);
            ParameterBlock_GetVector(pb, key, &s_origin.x, &self->start->positions[i].x);
            snprintf(key, 0x104, "Direction%d", i + 1);
            ParameterBlock_GetVector(pb, key, &s_axisZ.x, &self->start->directions[i].x);
        }
        s->base.pos = s->positions[0];
        self->start->base.dir = self->start->directions[0];
    }
}

/* 0x002fa5a0 (160 B) vtable slot 33: "Description"; "TOYFile" loaded in
   the scene */
void QuadzillaObjective_Read(QuadzillaObjective *self, ParameterBlock *pb, QuadzillaScene *scene)
{
    char toy[0x110];

    ParameterBlock_GetText(pb, "Description", self->description, 0x40);
    if (!ParameterBlock_GetText(pb, "TOYFile", toy, -1))
        return;
    if (GO_CALL(scene, SCENE_SLOT_OPEN_TOY, int (*)(QuadzillaScene *, const char *))(scene, toy)) {
        GO_CALL(scene, SCENE_SLOT_LOAD_TOY, int (*)(QuadzillaScene *))(scene);
        GO_CALL(scene, SCENE_SLOT_CLOSE_TOY, int (*)(QuadzillaScene *))(scene);
    }
}

/* 0x002fa640 (8 B) vtable slot 35. 1 */
int QuadzillaObjective_OnFinish(QuadzillaObjective *self, struct RaceStatus *status,
                                RaceRecord *rec)
{
    return 1;
}

/* 0x002fa650 (8 B) vtable slot 27 */
void QuadzillaObjective_OnStuntsEnd(QuadzillaObjective *self, RaceRecord *rec, s32 landed,
                                    float multiplier)
{
}

/* 0x002fa660 (8 B) vtable slot 28 */
void QuadzillaObjective_OnScore(QuadzillaObjective *self, RaceRecord *rec)
{
}

/* 0x002fa670 (8 B) vtable slot 29 */
void QuadzillaObjective_OnTarget(QuadzillaObjective *self, s32 racer, s32 tricking,
                                 TriggerObject *target)
{
}

/* 0x002fa680 (40 B) vtable slot 30: its starts the scene's; on */
void QuadzillaObjective_Activate(QuadzillaObjective *self)
{
    if (self->start != NULL)
        self->event->base.scene->base.start = &self->start->base;
    GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(QuadzillaObjective *))(self);
}

/* 0x002fa6b0 (16 B) vtable slot 31: off */
void QuadzillaObjective_Deactivate(QuadzillaObjective *self)
{
    GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(QuadzillaObjective *))(self);
}

/* 0x002fa6c0 (32 B) vtable slot 32: no winners, undecided */
void QuadzillaObjective_Reset(QuadzillaObjective *self)
{
    self->winner[0] = 0;
    self->winner[1] = 0;
    self->winner[2] = 0;
    self->winner[3] = 0;
    self->done = 0;
    self->result = OBJRES_NONE;
}

/* 0x002fa6e0 (8 B) vtable slot 34 */
void QuadzillaObjective_Slot34(QuadzillaObjective *self)
{
}

/* 0x002fa6f0 (112 B) vtable slot 37: the position texts refreshed */
void QuadzillaObjective_Rank(QuadzillaObjective *self)
{
    struct MenuItem *o;
    s32 i;

    for (i = 0; i < 4; i++) {
        o = OVM(self->event)->positionTexts[i];
        if (o != NULL)
            MI_HIDE(o);
    }
}

/* ---- CherryPickObjective ---- */

/* 0x002fa760 (116 B) */
CherryPickObjective *CherryPickObjective_ctor(CherryPickObjective *self, int active)
{
    QuadzillaObjective_ctor(&self->base, active);
    self->base.base.vptr = CHERRYPICK_VTABLE;
    self->hits[0] = 0;
    self->hits[1] = 0;
    self->hits[2] = 0;
    self->hits[3] = 0;
    self->targets = 0;
    self->left = 0;
    self->field_d4 = 0;
    self->best = 0;
    self->bonusPoints = 0;
    self->bonusTime = 0;
    self->firstModel = 0;
    self->firstTrigger = 0;
    self->models = NULL;
    self->triggers = NULL;
    self->base.kind = OBJKIND_CHERRY_PICK;
    self->rcp = 0;
    return self;
}

/* 0x002fa7e0 (96 B) */
CherryPickObjective *CherryPickObjective_dtor(CherryPickObjective *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = CHERRYPICK_VTABLE;
        QuadzillaObjective_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002fa840 (372 B) its targets are the toy file's (the models and
   triggers it adds to the scene): "BonusPointsPerTarget" (1000),
   "BonusTimePerTargetInSec" (2), "NumberOfTargets"; an "RCP" toy file's
   messages differ */
int CherryPickObjective_Load(CherryPickObjective *self, ParameterBlock *pb, QuadzillaScene *scene,
                             QuadzillaObjectiveEvent *event)
{
    char toy[0x110];
    char *c;
    int ok;

    self->models = scene->base.dynamicModels;
    self->triggers = scene->base.triggers;
    if (self->models != NULL)
        self->firstModel = self->models->count;
    if (self->triggers != NULL)
        self->firstTrigger = self->triggers->count;
    ParameterBlock_GetInt(pb, "BonusPointsPerTarget", 1000, &self->bonusPoints);
    ParameterBlock_GetInt(pb, "BonusTimePerTargetInSec", 2, &self->bonusTime);
    ParameterBlock_GetInt(pb, "NumberOfTargets", 0, &self->targets);
    ParameterBlock_GetString(pb, "TOYFile", "", toy, -1);
    for (c = toy; *c != '\0'; c++) {
        char ch = *c;

        if (ch >= 'a' && ch <= 'z')
            *c -= 0x20;
    }
    if (strstr(toy, "RCP") != NULL)
        self->rcp = 1;
    else
        self->rcp = 0;
    self->left = self->targets;
    ok = QuadzillaObjective_Load(&self->base, pb, scene, event);
    self->models = scene->base.dynamicModels;
    self->triggers = scene->base.triggers;
    return ok;
}

/* 0x002fa9c0 (68 B) vtable slot 30: reset, on */
void CherryPickObjective_Activate(CherryPickObjective *self)
{
    GO_CALL(self, OBJ_SLOT_RESET, void (*)(CherryPickObjective *))(self);
    GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(CherryPickObjective *))(self);
    QuadzillaObjective_Activate(&self->base);
}

/* 0x002faa10 (292 B) vtable slot 31: its targets' models and triggers off;
   off (twice, as the original) */
void CherryPickObjective_Deactivate(CherryPickObjective *self)
{
    BasicDynamicModel *m;
    s32 last;
    s32 i;
    s32 j;

    last = self->firstModel + self->targets;
    if (self->models->count >= last) {
        for (i = self->firstModel; i < last; i++) {
            m = (BasicDynamicModel *)self->models->items[i];
            if (m->kind == TOY_KEYFRAMED)
                GO_CALL(TOY_CHARACTER(m), GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
                    TOY_CHARACTER(m));
        }
    }
    last = self->firstTrigger + self->targets;
    if (self->triggers->count >= last) {
        for (j = self->firstTrigger; j < last; j++)
            GO_CALL(((BasicTrigger *)self->triggers->items[j])->object, GO_SLOT_DEACTIVATE,
                    void (*)(TriggerObject *))(((BasicTrigger *)self->triggers->items[j])->object);
    }
    GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(CherryPickObjective *))(self);
    QuadzillaObjective_Deactivate(&self->base);
}

/* 0x002fab40 (800 B) vtable slot 29: racer hit a target - its points and
   time bonus, the hit sound and sign, the counts refreshed, the target off
   the compasses; the last one decides (the most hits win, the first such
   alone, a tie otherwise) */
void CherryPickObjective_OnTarget(CherryPickObjective *self, s32 racer, s32 tricking,
                                  TriggerObject *target)
{
    RaceRecord *rec;
    struct MenuItem *o;
    void *sign;
    s32 i;

    self->hits[racer]++;
    self->best = (self->best < self->hits[racer]) ? self->hits[racer] : self->best;
    rec = RACER_REC(self->base.event, racer);
    rec->points += (float)self->bonusPoints;
    if (SETTINGS()->mode != 1)
        RaceStatus_SetTime(self->base.event->base.iface.status, (float)self->bonusTime,
                           RACER_REC(self->base.event, racer), 0);
    self->left--;
    GO_CALL(self->base.event->hitSound, SOUND_SLOT_PLAY, void (*)(void *, s32))(
        self->base.event->hitSound, 0);
    sign = ((struct QuadzillaSignageOverlay **)((u8 *)OVM(self->base.event) + 0x88))[racer];
    if (sign != NULL)
        QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)sign, (self->rcp == 1) ? 7 : 8, 1.0f);
    o = ((struct MenuItem **)((u8 *)OVM(self->base.event) + 0x184))[racer];
    if (o != NULL)
        MI_HIDE(o);
    o = ((struct MenuItem **)((u8 *)OVM(self->base.event) + 0x194))[racer];
    if (o != NULL)
        MI_HIDE(o);
    for (i = 0; i < 4; i++) {
        o = OVM(self->base.event)->targetTotalTexts[i];
        if (o != NULL)
            MI_HIDE(o);
        o = OVM(self->base.event)->comboTotalTexts[i];
        if (o != NULL)
            MI_HIDE(o);
        if (OVM(self->base.event)->compasses[i] != NULL)
            QuadzillaCompass_RemoveTarget((GameObject *)OVM(self->base.event)->compasses[i], target);
    }
    GO_CALL(self, OBJ_SLOT_RANK, void (*)(CherryPickObjective *))(self);
    if (self->left != 0)
        return;
    for (i = 0; i < 4; i++) {
        sign = OVM(self->base.event)->signs[i];
        if (sign != NULL)
            QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)sign, (self->rcp == 1) ? 9 : 10, 5.0f);
        self->base.won[i] = 0 < self->hits[i];
        if (self->hits[i] == self->best) {
            self->base.winner[i] = 1;
            if (self->base.result == OBJRES_NONE)
                self->base.result = OBJRES_WINNER;
            else if (self->base.result == OBJRES_WINNER)
                self->base.result = OBJRES_TIE;
        } else {
            self->base.winner[i] = 0;
        }
    }
    if (self->base.event->base.players == 1)
        self->base.completed = 1;
    self->base.done = 1;
    GO_CALL(self->base.event, EVENT_SLOT_FINISH, void (*)(QuadzillaObjectiveEvent *))(
        self->base.event);
}

/* 0x002fae60 (572 B) vtable slot 32: no hits; the targets' models and
   triggers on again (not fired, every racer's quad counted again) */
void CherryPickObjective_Reset(CherryPickObjective *self)
{
    QuadzillaSettings *st;
    struct QuadzillaRacers *racers;
    BasicDynamicModel *m;
    s32 last;
    s32 i;
    s32 j;
    s32 k;
    QuadzillaVehicle *v;
    TriggerObject *trig;

    self->hits[0] = 0;
    self->hits[1] = 0;
    self->hits[2] = 0;
    self->hits[3] = 0;
    self->left = self->targets;
    self->field_d4 = 0;
    self->best = 0;
    last = self->firstModel + self->targets;
    if (self->models->count >= last) {
        for (i = self->firstModel; i < last; i++) {
            m = (BasicDynamicModel *)self->models->items[i];
            if (m->kind == TOY_KEYFRAMED)
                GO_CALL(TOY_CHARACTER(m), GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(
                    TOY_CHARACTER(m));
        }
    }
    last = self->firstTrigger + self->targets;
    if (self->triggers->count >= last) {
        for (j = self->firstTrigger; j < last; j++) {
            trig = ((BasicTrigger *)self->triggers->items[j])->object;
            GO_CALL(trig, GO_SLOT_ACTIVATE, void (*)(TriggerObject *))(trig);
            BIT_OF(trig->flags, 0, 4) = 0;
            for (k = 0; racers = self->base.event->base.racers, k < RACERS_COUNT(racers); k++) {
                st = SETTINGS();
                if (!st->network || st->padUsed[k]) {
                    v = RACERS_VEHICLES(racers)[k];
                    Objective_PairQuad(trig, v, 0);
                }
            }
        }
    }
    QuadzillaObjective_Reset(&self->base);
}

/* 0x002fb0a0 (396 B) vtable slot 35: a finished racer's quad ignored by
   the targets; with fewer than two racers left the event finishes. 1 */
int CherryPickObjective_OnFinish(CherryPickObjective *self, struct RaceStatus *status,
                                 RaceRecord *rec)
{
    QuadzillaVehicle *v;
    s32 left;
    s32 last;
    s32 i;

    v = RACERS_VEHICLES(self->base.event->base.racers)[rec->index];
    last = self->firstTrigger + self->targets;
    if (self->triggers->count >= last) {
        for (i = self->firstTrigger; i < last; i++)
            Objective_PairQuad(((BasicTrigger *)self->triggers->items[i])->object, v, 1);
    }
    left = 0;
    for (i = 0; i < RACERS_COUNT(self->base.event->base.racers); i++) {
        if (!(((RaceRecord *)RACERS_VEHICLES(self->base.event->base.racers)[i]->base.base.driver)->flags & RECF_DONE))
            left++;
    }
    if (left < 2)
        GO_CALL(self->base.event, EVENT_SLOT_FINISH, void (*)(QuadzillaObjectiveEvent *))(
            self->base.event);
    return 1;
}

/* 0x002fb230 (336 B) vtable slot 36: the most hits win; tied on hits, the
   ones with the leader's points too (a tie) */
void CherryPickObjective_Decide(CherryPickObjective *self)
{
    s32 n;
    s32 i;
    s32 players = SETTINGS()->players;

    n = 1;
    for (i = 0; i + 1 < players &&
                self->hits[self->base.event->order[i]] == self->hits[self->base.event->order[i + 1]]; i++)
        n++;
    self->base.result = OBJRES_WINNER;
    if (n > 1) {
        self->base.winner[self->base.event->order[0]] = 1;
        for (i = 1; i < n; i++) {
            if (!(RACER_REC(self->base.event, self->base.event->order[i])->points == RACER_REC(self->base.event, self->base.event->order[0])->points))
                break;
            self->base.winner[self->base.event->order[i]] = 1;
            self->base.result = OBJRES_TIE;
        }
    } else {
        self->base.winner[self->base.event->order[0]] = 1;
        self->base.result = OBJRES_WINNER;
    }
    self->base.done = 1;
}

/* 0x002fb380 (388 B) vtable slot 37: the players by hits, ties by points;
   their places; the base's */
void CherryPickObjective_Rank(CherryPickObjective *self)
{
    s32 start;
    s32 hits;
    s32 count;
    s32 i;

    qsort(self->base.event->order, SETTINGS()->players, 4, CherryPick_CompareHits);
    start = 0;
    hits = self->hits[self->base.event->order[0]];
    for (i = 1; i < (count = SETTINGS()->players); i++) {
        if (self->hits[self->base.event->order[i]] != hits) {
            qsort(self->base.event->order + start, i - start, 4, Objectives_ComparePoints);
            hits = self->hits[self->base.event->order[i]];
            start = i;
        }
    }
    qsort(self->base.event->order + start, count - start, 4, Objectives_ComparePoints);
    for (i = 0; i < SETTINGS()->players; i++)
        RACER_REC(self->base.event, self->base.event->order[i])->position = i + 1;
    QuadzillaObjective_Rank(&self->base);
}

/* ---- StuntObjective ---- */

/* 0x002fb510 (76 B) */
StuntObjective *StuntObjective_ctor(StuntObjective *self, int active)
{
    QuadzillaObjective_ctor(&self->base, active);
    self->base.base.vptr = STUNTOBJECTIVE_VTABLE;
    self->levels = NULL;
    self->base.kind = OBJKIND_STUNT;
    self->levelCount = 0;
    self->reached = 0;
    self->savedReached = 0;
    return self;
}

/* 0x002fb560 (124 B) */
StuntObjective *StuntObjective_dtor(StuntObjective *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = STUNTOBJECTIVE_VTABLE;
        if (self->levels != NULL)
            Mem_Free(self->levels, kFile, 568);
        QuadzillaObjective_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002fb5e0 (320 B) the levels: the current track's "pointObjective<n>"
   (the freestyle track looked up first when asked) */
int StuntObjective_Load(StuntObjective *self, ParameterBlock *pb, QuadzillaScene *scene,
                        QuadzillaObjectiveEvent *event)
{
    QuadzillaSettings *s;
    s32 i;

    if (GAME()->field_2b4 != 0)
        QuadzillaSettings_FindFreestyleTrack(SETTINGS(), SETTINGS()->track);
    s = SETTINGS();
    TrackInfo info = s->categories[s->category].tracks[s->trackIndex];

    self->levelCount = info.objectiveCount;
    self->levels = (float *)Mem_Calloc(self->levelCount, 4, kFile, 585);
    for (i = 0; i < self->levelCount; i++)
        self->levels[i] = (float)info.objectivePoints[i];
    return QuadzillaObjective_Load(&self->base, pb, scene, event);
}

/* "N Point Level Reached" on the event's info text, if there is one
   (inlined) */
static inline void Stunt_ShowLevel(RaceRecord *rec, char *text, float level)
{
    QuadzillaInfoText *info;

    snprintf(text, 0x104, "%d Point Level Reached", FTOI_N(level));
    info = OVM(OBJ_EVENT())->infoText;
    if (info != NULL)
        QuadzillaInfoText_Show((GameObject *)info, 4.0f, text, rec->index, 0, -1.0f, -1);
}

/* 0x002fb720 (560 B) vtable slot 28: the racer's points passing levels
   ("<n> Point Level Reached"); the last one alone wins (one player); then
   the base's */
void StuntObjective_OnScore(StuntObjective *self, RaceRecord *rec)
{
    QuadzillaObjectiveEvent *event = self->base.event;
    char text[0x110];
    s32 racer = rec->index;

    if (event->base.ended != 0 && !(event->base.endTime > 0.0f)) {
        QuadzillaObjective_OnScore(&self->base, rec);
        return;
    }
    if (self->reached < self->levelCount && !(rec->points < self->levels[self->reached])) {
        self->reached++;
        while (!(rec->points < self->levels[self->reached]) && self->reached < self->levelCount) {
            Stunt_ShowLevel(rec, text, self->levels[self->reached - 1]);
            self->reached++;
        }
        Stunt_ShowLevel(rec, text, self->levels[self->reached - 1]);
        if (self->base.event->base.players == 1) {
            self->base.winner[racer] = 1;
            self->base.result = OBJRES_WINNER;
        }
    } else {
        if (rec->points >= self->levels[self->levelCount - 1] && event->base.players == 1) {
            self->base.winner[racer] = 1;
            self->base.result = OBJRES_WINNER;
        }
    }
    QuadzillaObjective_OnScore(&self->base, rec);
}

/* 0x002fb950 (12 B) vtable slot 30: the levels passed kept for a restart;
   the base's */
void StuntObjective_Activate(StuntObjective *self)
{
    self->savedReached = self->reached;
    QuadzillaObjective_Activate(&self->base);
}

/* 0x002fb960 (592 B) vtable slot 36: one player - every level passed wins
   (never true here: OnScore decides, as the original); else the most
   points win, every one tied with them too */
void StuntObjective_Decide(StuntObjective *self)
{
    s32 n;
    s32 i;
    s32 players = SETTINGS()->players;

    if (self->base.event->base.players == 1) {
        if (self->reached > self->levelCount) {
            self->base.won[0] = 1;
            self->base.winner[0] = 1;
            self->base.result = OBJRES_WINNER;
            self->base.done = 1;
            if (self->base.event->base.players == 1)
                self->base.completed = 1;
        }
    } else {
        n = 1;
        for (i = 0; i + 1 < players &&
                    RACER_REC(self->base.event, self->base.event->order[i])->points == RACER_REC(self->base.event, self->base.event->order[i + 1])->points; i++)
            n++;
        self->base.result = OBJRES_WINNER;
        if (n > 1) {
            for (i = 0; i < n; i++)
                self->base.winner[self->base.event->order[i]] = 1;
            self->base.result = OBJRES_TIE;
        } else {
            self->base.winner[self->base.event->order[0]] = 1;
            self->base.result = OBJRES_WINNER;
        }
        self->base.done = 1;
    }
}

/* 0x002fbbb0 (172 B) vtable slot 37: the players by points; their places;
   the base's */
void StuntObjective_Rank(StuntObjective *self)
{
    qsort(self->base.event->order, SETTINGS()->players, 4, Objectives_ComparePoints);
    Objective_SetPlaces(&self->base);
    QuadzillaObjective_Rank(&self->base);
}

/* 0x002fbc60 (12 B) vtable slot 32: the levels passed back to the
   activation's; the base's */
void StuntObjective_Reset(StuntObjective *self)
{
    self->reached = self->savedReached;
    QuadzillaObjective_Reset(&self->base);
}

/* ---- ComboMamboObjective ---- */

/* 0x002fbc70 (204 B) */
ComboMamboObjective *ComboMamboObjective_ctor(ComboMamboObjective *self, int active)
{
    s32 p;
    s32 k;

    QuadzillaObjective_ctor(&self->base, active);
    self->base.base.vptr = COMBOMAMBO_VTABLE;
    for (p = 0; p < 4; p++) {
        self->racers[p].count = 0;
        self->racers[p].lengths = NULL;
        for (k = 0; k < MAX_COMBO_TRICKS; k++)
            self->racers[p].tricks[k] = NULL;
    }
    self->combosToWin = 0;
    self->best = 0;
    self->base.kind = OBJKIND_COMBO_MAMBO;
    return self;
}

/* 0x002fbd40 (240 B) the combos' tables freed */
ComboMamboObjective *ComboMamboObjective_dtor(ComboMamboObjective *self, short flag)
{
    s32 p;
    s32 k;

    if (self != NULL) {
        self->base.base.vptr = COMBOMAMBO_VTABLE;
        for (p = 0; p < 4; p++) {
            Mem_Free(self->racers[p].lengths, kFile, 729);
            for (k = 0; k < MAX_COMBO_TRICKS; k++)
                Mem_Free(self->racers[p].tricks[k], kFile, 733);
        }
        QuadzillaObjective_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002fbe30 (324 B) "CombosToWin" (10): each racer's tables for that many
   combos of up to 25 tricks */
int ComboMamboObjective_Load(ComboMamboObjective *self, ParameterBlock *pb, QuadzillaScene *scene,
                             QuadzillaObjectiveEvent *event)
{
    s32 p;
    s32 i;

    ParameterBlock_GetInt(pb, "CombosToWin", 10, &self->combosToWin);
    for (p = 0; p < 4; p++) {
        self->racers[p].lengths = (s32 *)Mem_AllocTemp(self->combosToWin << 2, kFile, 745);
        for (i = 0; i < self->combosToWin; i++)
            self->racers[p].lengths[i] = 0;
        for (i = 0; i < MAX_COMBO_TRICKS; i++)
            self->racers[p].tricks[i] = (s32 *)Mem_AllocTemp(self->combosToWin << 2, kFile, 754);
    }
    return QuadzillaObjective_Load(&self->base, pb, scene, event);
}

/* 0x002fbf80 (208 B) the racer's last jump is none of its combos so far
   (the same tricks in the same order). 1: new */
int ComboMamboObjective_IsNew(ComboMamboObjective *self, RaceRecord *rec)
{
    RaceTrick *t;
    s32 i;
    s32 k;

    for (i = 0; i < self->racers[rec->index].count; i++) {
        k = 0;
        for (t = rec->tricks; t != NULL && k < self->racers[rec->index].lengths[i]; t = t->next, k++) {
            s32 *p = &self->racers[rec->index].tricks[k][i];

            if (*p != t->id)
                break;
        }
        if (t == NULL && k >= self->racers[rec->index].lengths[i])
            return 0;
    }
    return 1;
}

/* 0x002fc050 (544 B) vtable slot 27: a landed combo (two tricks or more):
   a repeat is told; a new one kept and counted - "CombosToWin" of them win;
   then the base's */
void ComboMamboObjective_OnStuntsEnd(ComboMamboObjective *self, float multiplier, RaceRecord *rec,
                                     s32 landed)
{
    QuadzillaInfoText *info;
    ComboRecord *r;
    RaceTrick *t;
    struct MenuItem *o;
    s32 **tricks;
    s32 *len;

    if (landed && rec->tricks->next != NULL) {
        if (ComboMamboObjective_IsNew(self, rec))
        {
            t = rec->tricks;
            tricks = self->racers[rec->index].tricks;
            r = &self->racers[rec->index];
            len = &r->lengths[r->count];
            while (t != NULL && *len < MAX_COMBO_TRICKS) {
                tricks[*len][r->count] = t->id;
                t = t->next;
                (*len)++;
            }
            r->count++;
            self->best = (r->count < self->best) ? self->best : r->count;
            GO_CALL(self, OBJ_SLOT_RANK, void (*)(ComboMamboObjective *))(self);
            o = ((struct MenuItem **)OVM(self->base.event)->comboTexts)[rec->index];
            if (o != NULL)
                MI_HIDE(o);
            if (r->count >= self->combosToWin) {
                self->base.won[rec->index] = 1;
                self->base.done = 1;
                self->base.winner[rec->index] = 1;
                self->base.result = OBJRES_WINNER;
                if (self->base.event->base.players == 1)
                    self->base.completed = 1;
                GO_CALL(self->base.event, EVENT_SLOT_FINISH,
                        void (*)(QuadzillaObjectiveEvent *))(self->base.event);
            }
        }
    else
        {
            info = OVM(OBJ_EVENT())->infoText;
            if (info != NULL)
                QuadzillaInfoText_Show((GameObject *)info, 1.5f, "Repeated Combos Do Not Count", rec->index, 0, -1.0f, -1);
        }
    }
    QuadzillaObjective_OnStuntsEnd(&self->base, rec, landed, multiplier);
}

/* 0x002fc270 (8 B) vtable slot 30 */
void ComboMamboObjective_Activate(ComboMamboObjective *self)
{
    QuadzillaObjective_Activate(&self->base);
}

/* 0x002fc280 (96 B) vtable slot 32: no combos; the base's */
void ComboMamboObjective_Reset(ComboMamboObjective *self)
{
    s32 p;
    s32 i;

    for (p = 0; p < 4; p++) {
        self->racers[p].count = 0;
        for (i = 0; i < self->combosToWin; i++)
            self->racers[p].lengths[i] = 0;
    }
    QuadzillaObjective_Reset(&self->base);
}

/* 0x002fc2e0 (368 B) vtable slot 36: the most combos win; tied on combos,
   the ones with the leader's points too (a tie) */
void ComboMamboObjective_Decide(ComboMamboObjective *self)
{
    s32 i;
    s32 players = SETTINGS()->players;
    s32 n;

    n = 1;
    for (i = 0; i + 1 < players &&
                self->racers[self->base.event->order[i]].count == self->racers[self->base.event->order[i + 1]].count; i++)
        n++;
    self->base.result = OBJRES_WINNER;
    if (n > 1) {
        self->base.winner[self->base.event->order[0]] = 1;
        for (i = 1; i < n; i++) {
            if (!(RACER_REC(self->base.event, self->base.event->order[i])->points == RACER_REC(self->base.event, self->base.event->order[0])->points))
                break;
            self->base.winner[self->base.event->order[i]] = 1;
            self->base.result = OBJRES_TIE;
        }
    } else {
        self->base.winner[self->base.event->order[0]] = 1;
        self->base.result = OBJRES_WINNER;
    }
    self->base.done = 1;
}

/* 0x002fc450 (436 B) vtable slot 37: the players by combos, ties by
   points; their places; the base's */
void ComboMamboObjective_Rank(ComboMamboObjective *self)
{
    s32 start;
    s32 combos;
    s32 count;
    s32 i;

    qsort(self->base.event->order, SETTINGS()->players, 4, ComboMambo_CompareCount);
    start = 0;
    combos = self->racers[self->base.event->order[0]].count;
    for (i = 1; i < (count = SETTINGS()->players); i++) {
        if (self->racers[self->base.event->order[i]].count != combos) {
            qsort(self->base.event->order + start, i - start, 4, Objectives_ComparePoints);
            combos = self->racers[self->base.event->order[i]].count;
            start = i;
        }
    }
    qsort(self->base.event->order + start, count - start, 4, Objectives_ComparePoints);
    for (i = 0; i < SETTINGS()->players; i++)
        RACER_REC(self->base.event, self->base.event->order[i])->position = i + 1;
    QuadzillaObjective_Rank(&self->base);
}

/* 0x002fc610 (164 B) a target trigger's action: the quad entering (by its
   springs' body) hit it - tricking or not */
void CherryPick_TargetAction(CollisionObject *other, TriggerObject *trigger, void *data,
                             int entering)
{
    struct QuadzillaRacers *racers;
    QuadzillaVehicle *v;
    s32 i = 0;

    if (entering) {
        racers = ((QuadzillaEvent *)GAME()->event)->racers;
        for (; i < RACERS_COUNT(racers); i++) {
            v = RACERS_VEHICLES(racers)[i];
            if (v->base.base.springs->body == other->field_7c) {
                QuadzillaObjectiveEvent_TargetHit(OBJ_EVENT(), i,
                                                  ((QuadzillaRider *)RACERS_VEHICLES(racers)[i]->rider)->trick >= 0,
                                                  trigger);
                break;
            }
        }
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043c978 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043c990 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043c9a0 */
static const void *QuadzillaObjective_typeinfo_bases[] = {   /* 0x0043c9d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaObjective_typeinfo[2] = { "QuadzillaObjective", QuadzillaObjective_typeinfo_bases };  /* 0x0043c9e8 */
static const void *ComboMamboObjective_typeinfo_bases[] = {  /* 0x0043c9f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaObjective_typeinfo, 0, 0, 0,
};
static const void *ComboMamboObjective_typeinfo[2] = { "ComboMamboObjective", ComboMamboObjective_typeinfo_bases }; /* 0x0043ca10 */
static const void *StuntObjective_typeinfo_bases[] = {       /* 0x0043ca30 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaObjective_typeinfo, 0, 0, 0,
};
static const void *StuntObjective_typeinfo[2] = { "StuntObjective", StuntObjective_typeinfo_bases };      /* 0x0043ca50 */
static const void *CherryPickObjective_typeinfo_bases[] = {  /* 0x0043ca80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaObjective_typeinfo, 0, 0, 0,
};
static const void *CherryPickObjective_typeinfo[2] = { "CherryPickObjective", CherryPickObjective_typeinfo_bases }; /* 0x0043caa0 */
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
void *ComboMamboObjective_vtable[] = {        /* 0x0045f410 */
    (void *)ComboMamboObjective_typeinfo, 0, (void *)ComboMamboObjective_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ComboMamboObjective_OnStuntsEnd,
    (void *)QuadzillaObjective_OnScore, (void *)QuadzillaObjective_OnTarget,
    (void *)ComboMamboObjective_Activate, (void *)QuadzillaObjective_Deactivate,
    (void *)ComboMamboObjective_Reset, (void *)QuadzillaObjective_Read, (void *)QuadzillaObjective_Slot34,
    (void *)QuadzillaObjective_OnFinish, (void *)ComboMamboObjective_Decide, (void *)ComboMamboObjective_Rank,
};
void *StuntObjective_vtable[] = {             /* 0x0045f4b0 */
    (void *)StuntObjective_typeinfo, 0, (void *)StuntObjective_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaObjective_OnStuntsEnd, (void *)StuntObjective_OnScore,
    (void *)QuadzillaObjective_OnTarget, (void *)StuntObjective_Activate,
    (void *)QuadzillaObjective_Deactivate, (void *)StuntObjective_Reset, (void *)QuadzillaObjective_Read,
    (void *)QuadzillaObjective_Slot34, (void *)QuadzillaObjective_OnFinish, (void *)StuntObjective_Decide,
    (void *)StuntObjective_Rank,
};
void *CherryPickObjective_vtable[] = {        /* 0x0045f550 */
    (void *)CherryPickObjective_typeinfo, 0, (void *)CherryPickObjective_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaObjective_OnStuntsEnd,
    (void *)QuadzillaObjective_OnScore, (void *)CherryPickObjective_OnTarget,
    (void *)CherryPickObjective_Activate, (void *)CherryPickObjective_Deactivate,
    (void *)CherryPickObjective_Reset, (void *)QuadzillaObjective_Read, (void *)QuadzillaObjective_Slot34,
    (void *)CherryPickObjective_OnFinish, (void *)CherryPickObjective_Decide,
    (void *)CherryPickObjective_Rank,
};
void *QuadzillaObjective_vtable[] = {         /* 0x0045f5f0 */
    (void *)QuadzillaObjective_typeinfo, 0, (void *)QuadzillaObjective_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaObjective_OnStuntsEnd,
    (void *)QuadzillaObjective_OnScore, (void *)QuadzillaObjective_OnTarget,
    (void *)QuadzillaObjective_Activate, (void *)QuadzillaObjective_Deactivate,
    (void *)QuadzillaObjective_Reset, (void *)QuadzillaObjective_Read, (void *)QuadzillaObjective_Slot34,
    (void *)QuadzillaObjective_OnFinish, 0, (void *)QuadzillaObjective_Rank,
};
