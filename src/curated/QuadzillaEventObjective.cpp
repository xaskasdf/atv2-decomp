/* QuadzillaEventObjective.cpp - curated reconstruction of TU
 * "QuadzillaEventObjective.cpp" (0x2fc6c0-0x2fdf5f, its name at 0x43cab0):
 * QuadzillaObjectiveEvent (curated/quadzilla_event.h), the event of the
 * track's objectives ("tracks\<track>.obj": QuadzillaObjectives.cpp's
 * CherryPick, Stunt and ComboMambo goals), one at a time: the current one
 * told of the racers' stunts, scores, finishes and target hits; the time
 * bonus and the results at its end; the hall of fame and the profile's
 * objective records. Its interface thunks close the TU.
 * QuadzillaObjectives.cpp ends before it; PSXEcoSystem.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/quadzilla_objectives.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_settings.h"
#include "curated/hall_of_fame.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController_SetMode */
#include "curated/quadzilla_overlay_manager.h"
#include "curated/ingame_menus.h"       /* Menu_InsertNext, Menu_Append, MENU_SLOT_SHOW */
#include "curated/psx_audio.h"          /* PSXSoundGroup_DestroySound */
#include "curated/psx_render.h"         /* Mem_*, snprintf, memcpy */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a96f0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9700 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a9710 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a9720 (not used) */

extern "C" int   stricmp(const char *a, const char *b);                             /* FUN_0036f6b0 */
extern char  g_trackPath[];                     /* 0x00406360 "tracks\<track>\" (Initialize) */

static const char kFile[] = "QuadzillaEventObjective.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define OVM(e)                  ((QuadzillaOverlayManager *)(e)->base.overlays)
#define RACER_REC(e, i)         ((RaceRecord *)RACERS_VEHICLES((e)->base.racers)[i]->base.base.driver)
#define OBJ_CALL(o, slot)       GO_CALL(o, slot, void (*)(QuadzillaObjective *))(o)
#define PROFILE_SAVED(p)        (((QuadzillaUIProfile *)(p))->saved)
#define TIME_LIMIT_RECORDS      120.0f  /* only the 2-minute objectives make records */

/* racer (the local players counted) to its pad */
static inline s32 PadOf(s32 racer)
{
    s32 pad;

    for (pad = 0; pad < 4 && racer != 0; pad++) {
        if (SETTINGS()->padUsed[pad])
            racer--;
    }
    return pad;
}

/* 0x002fc6c0 (200 B) the profiles' records read */
QuadzillaObjectiveEvent *QuadzillaObjectiveEvent_ctor(QuadzillaObjectiveEvent *volatile self, int active)
{
    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = OBJECTIVEEVENT_VTABLE;
    self->base.iface.vptr = OBJECTIVEEVENT_VTABLE2;
    self->objectives = NULL;
    self->current = NULL;
    self->count = 0;
    self->currentIndex = 0;
    self->holdStart = 1;
    self->field_1f0 = 8;
    self->firstCherry = -1;
    self->finished = 0;
    self->hitSound = NULL;
    self->order[0] = 0;
    self->order[1] = 1;
    self->order[2] = 2;
    self->order[3] = 3;
    QuadzillaObjectiveEvent_LoadRecords(self);
    return self;
}

/* 0x002fc790 (164 B) the objectives' list freed (they are children) */
QuadzillaObjectiveEvent *QuadzillaObjectiveEvent_dtor(QuadzillaObjectiveEvent *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = OBJECTIVEEVENT_VTABLE;
        self->base.iface.vptr = OBJECTIVEEVENT_VTABLE2;
        if (self->objectives != NULL)
            Mem_Free(self->objectives, kFile, 77);
        if (self->hitSound != NULL)
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->hitSound);
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002fc840 (532 B) vtable slot 10: the hit sound; the event's (the
   scene's starts dropped: each objective has its own); the first
   CherryPick (or the first) selected, every objective off; with a
   championship's record, the ones done (a Stunt: its levels passed)
   marked; the overlays a child. NULL on a failure */
GameObject *QuadzillaObjectiveEvent_Initialize(QuadzillaObjectiveEvent *self)
{
    u32 bit;
    s32 k;
    s32 failed = 0;
    s32 i;
    s32 off;
    QuadzillaObjective *o;
    u32 *rec;

    QuadzillaAudio_LoopSound(&self->hitSound, "iconhit.vag", 1, GAME()->sfxGroup);
    if (QuadzillaEvent_Initialize(&self->base) == NULL)
        failed = 1;
    if (!failed && !QuadzillaEvent_AttachTreeEx(&self->base, 0))
        failed = 1;
    if (self->base.scene->base.start != NULL) {
        Mem_Delete(self->base.scene->base.start);
        self->base.scene->base.start = NULL;
    }
    QuadzillaObjectiveEvent_Select(self, (self->firstCherry >= 0) ? self->firstCherry : 0);
    RetrieveTweak_Run((RetrieveTweak *)1);                 /* (as the original) */
    for (i = 0; i < self->count; i++) {
        if (self->objectives[i] != NULL)
            OBJ_CALL(self->objectives[i], OBJ_SLOT_DEACTIVATE);
    }
    rec = (u32 *)self->base.records[0];
    if (rec != NULL && SETTINGS()->keepResults) {
        bit = 1;
        for (i = 0, off = 0; i < self->count; off += 4, i++) {
            o = *(QuadzillaObjective **)((u8 *)self->objectives + off);
            if (o->kind == OBJKIND_STUNT) {
                for (k = 0; k < ((StuntObjective *)o)->levelCount; k++) {
                    if (*rec & bit)
                        ((StuntObjective *)o)->reached++;
                    bit <<= 1;
                }
                if (!(((StuntObjective *)o)->reached < ((StuntObjective *)o)->levelCount))
                    o->completed = 1;
            } else {
                o->completed = *rec & bit;
                bit <<= 1;
            }
        }
    }
    GameObject_AddChild(&self->base.base, self->base.overlays, 0xffffffff);
    return failed ? NULL : &self->base.base;
}

/* 0x002fca60 (804 B) path's "Objectives" ("NumObjectives" of
   "Objective<n>", each by its "Type": "CherryPick", "Stunt", "ComboMambo")
   made and loaded, children. 0 when it can't be read */
int QuadzillaObjectiveEvent_ReadObjectives(QuadzillaObjectiveEvent *self, const char *path)
{
    ParameterBlock *pb;
    QuadzillaObjective *o;
    char section[0x20];
    char type[0x40];
    void *p;
    s32 i;

    pb = (__typeof__(pb))Mem_New(0x440, kFile, 169);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    if (!ParameterBlock_Open(pb, path, 0)) {
        ParameterBlock_dtor(pb, 1);
        return 0;
    }
    ParameterBlock_SelectSection(pb, "Objectives");
    if (!ParameterBlock_GetInt(pb, "NumObjectives", 0, &self->count)) {
        ParameterBlock_dtor(pb, 1);
        return 0;
    }
    self->objectives = (QuadzillaObjective **)Mem_AllocTemp(self->count << 2, kFile, 185);
    for (i = 0; i < self->count; i++)
        self->objectives[i] = NULL;
    for (i = 0; i < self->count; i++) {
        snprintf(section, 0x20, "Objective%d", i);
        ParameterBlock_SelectSection(pb, section);
        ParameterBlock_GetText(pb, "Type", type, 0x40);
        if (stricmp(type, "CherryPick") == 0) {
            o = (__typeof__(o))Mem_New(0xe8, kFile, 210);
            if (o != NULL)
                o = (__typeof__(o))&CherryPickObjective_ctor((CherryPickObjective *)o, 0)->base;
            self->objectives[i] = o;
            if (CherryPickObjective_Load((CherryPickObjective *)self->objectives[i], pb,
                                         self->base.scene, self)) {
                GameObject_AddChild(&self->base.base, &self->objectives[i]->base, GOEVENT_TICK);
                if (self->firstCherry == -1)
                    self->firstCherry = i;
            }
        } else if (stricmp(type, "Stunt") == 0) {
            o = (__typeof__(o))Mem_New(0xb8, kFile, 221);
            if (o != NULL)
                o = (__typeof__(o))&StuntObjective_ctor((StuntObjective *)o, 0)->base;
            self->objectives[i] = o;
            if (StuntObjective_Load((StuntObjective *)self->objectives[i], pb, self->base.scene,
                                    self))
                GameObject_AddChild(&self->base.base, &self->objectives[i]->base, GOEVENT_TICK);
        } else if (stricmp(type, "ComboMambo") == 0) {
            o = (__typeof__(o))Mem_New(0x260, kFile, 229);
            if (o != NULL)
                o = (__typeof__(o))&ComboMamboObjective_ctor((ComboMamboObjective *)o, 0)->base;
            self->objectives[i] = o;
            if (ComboMamboObjective_Load((ComboMamboObjective *)self->objectives[i], pb,
                                         self->base.scene, self))
                GameObject_AddChild(&self->base.base, &self->objectives[i]->base, GOEVENT_TICK);
        }
    }
    ParameterBlock_dtor(pb, 1);
    return 1;
}

/* 0x002fcd90 (8 B) vtable slot 61: the event's */
int QuadzillaObjectiveEvent_BuildScene(QuadzillaObjectiveEvent *self)
{
    return QuadzillaEvent_BuildScene(&self->base);
}

/* 0x002fcda0 (96 B) vtable slot 62: "tracks\<track>.obj" read; the
   event's */
int QuadzillaObjectiveEvent_BuildEffects(QuadzillaObjectiveEvent *self)
{
    char path[0x110];

    snprintf(path, 0x104, "%s%s.obj", g_trackPath, SETTINGS()->track);
    QuadzillaObjectiveEvent_ReadObjectives(self, path);
    return QuadzillaEvent_BuildEffects(&self->base);
}

/* the results shown: the racers off, the menus closed, the results menu */
static inline void QuadzillaObjectiveEvent_ShowResults(QuadzillaObjectiveEvent *self)
{
    GameObject *menu;

    QuadzillaRacers_DeactivateAll(self->base.racers);
    GO_CALL(self, EVENT_SLOT_CLOSE_MENUS, void (*)(QuadzillaObjectiveEvent *))(self);
    menu = (GameObject *)OVM(self)->objectiveResults;
    GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, 0, -1);
    self->finished = 1;
}

/* 0x002fce00 (1012 B) vtable slot 12: once ended - the objective decided
   and the end's wait over: the time bonus, the points and records (the
   2-minute objectives), the results; its time out undecided: decided now
   (one player: a winner completes it); at the start the racers held and
   the objectives menu shown; the event's */
int QuadzillaObjectiveEvent_Tick(QuadzillaObjectiveEvent *self, float dt)
{
    char name[4];

    if (self->base.ended != 0) {
        QuadzillaObjective *cur;

        cur = self->current;
        if (!(cur == NULL || cur->done != 0 || self->base.endTime > 0.0f))
        {
            QuadzillaCameraController_SetMode(self->base.controllers[0], 5, -1, 0, 0, 0);
            if (!self->finished) {
                if (SETTINGS()->players > 1) {
                    OBJ_CALL(self->current, OBJ_SLOT_DECIDE);
                } else {
                    if (self->current->winner[0] != 0)
                        self->current->done = 1;
                }
                QuadzillaObjectiveEvent_ShowResults(self);
            }
        }
    else
        {
            if (cur != NULL && cur->done != 0 && self->base.endTime <= 0.0f && !self->finished) {
                s32 pts;
                QuadzillaSettings *s;
                s32 i;
                s32 points;
                s32 off;

                QuadzillaObjectiveEvent_AddTimeBonus(self);
                s = SETTINGS();
                if (s->players == 1 && self->base.records[0] != NULL) {
                    {
                        float pf = RACER_REC(self, 0)->points;

                        asm { cvt.w.s $f8, pf; mfc1 pts, $f8 }
                    }

                    if (s->profiles[0] != NULL) {
                        self->base.earned += FTOI_N((float)(pts / 1000));
                        Profile_AddPoints(SETTINGS()->profiles[0], self->base.earned,
                                          SETTINGS()->quads[0]);
                    }
                }
                for (i = 0, off = 0; i < self->base.players; off += 4, i++) {
                    s32 famous;
                    s32 *record;

                    record = *(s32 **)((u8 *)self + off + 0x8c);
                    if (record == NULL || SETTINGS()->timeLimit != TIME_LIMIT_RECORDS)
                        continue;
                    {
                        float pf = ((RaceRecord *)(*(struct QuadzillaVehicle **)((u8 *)RACERS_VEHICLES(self->base.racers) + off))->base.base.driver)->points;

                        asm { cvt.w.s $f8, pf; mfc1 points, $f8 }
                    }
                    snprintf(name, 3, "@%d", i);
                    famous = HallOfFame_CheckObjPoints(SETTINGS()->hallOfFame, name,
                                                       *(s32 *)((u8 *)SETTINGS() + off + 0x514), points, 1, i);
                    s = SETTINGS();
                    if (s->players == 1 && i == 0) {
                        Profile_CheckObjPoints(s->profiles[0], (ProfileObjectiveRecord *)record, points, s->quads[0],
                                               (famous != 0) ^ 1, 0);
                        Profile_SaveRecord(SETTINGS()->profiles[0], 2, 0, 0, record,
                                           SETTINGS()->quads[0]);
                        self->base.recordSaved = 1;
                    }
                }
                QuadzillaCameraController_SetMode(self->base.controllers[0], 5, -1, 0, 0, 0);
                QuadzillaObjectiveEvent_ShowResults(self);
            }
        }
    }
    if (self->holdStart != 0) {
        GameObject *menu;

        QuadzillaRacers_DeactivateAll(self->base.racers);
        menu = (GameObject *)OVM(self)->objectiveMenu;
        GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, 0, -1);
        self->holdStart = 0;
    }
    return QuadzillaEvent_Tick(&self->base, dt);
}

/* 0x002fd200 (336 B) objective index the current one: the previous off,
   it on (its kind the settings' objective: the overlays reloaded for a
   new kind, else the compasses) and reset. Its kind (-1: none) */
s32 QuadzillaObjectiveEvent_Select(QuadzillaObjectiveEvent *self, s32 index)
{
    QuadzillaObjective *o;

    if (self->count > index) {
        self->currentIndex = index;
        if (self->current != NULL)
            OBJ_CALL(self->current, OBJ_SLOT_DEACTIVATE);
        o = self->objectives[index];
        if (o != NULL) {
            self->current = o;
            index = 0;
            if (self->current->kind != SETTINGS()->objective)
                index = 1;
            SETTINGS()->objective = *(volatile s32 *)&self->current->kind;
            OBJ_CALL(self->current, OBJ_SLOT_ACTIVATE);
            if (index)
                {
                switch (self->current->kind) {
                case OBJKIND_COMBO_MAMBO:
                    QuadzillaOverlayManager_Reload(OVM(self), 2);
                    break;
                case OBJKIND_STUNT:
                    QuadzillaOverlayManager_Reload(OVM(self), 1);
                    break;
                case OBJKIND_CHERRY_PICK:
                    QuadzillaOverlayManager_Reload(OVM(self), 3);
                    break;
                }
            }
            else
                {
                QuadzillaOverlayManager_InitCompasses(OVM(self));
            }
            OBJ_CALL(self->current, OBJ_SLOT_RESET);
            return self->current->kind;
        }
    }
    return -1;
}

/* 0x002fd350 (572 B) vtable slot 95 (interface slot 12): a player's
   landed stunts checked for the objective records (the points x
   multiplier, the combo; a combo's links earn points); the current
   objective's, its ranking; the event's */
int QuadzillaObjectiveEvent_OnStuntsEnd(QuadzillaObjectiveEvent *self, float multiplier,
                                        RaceRecord *rec, s32 landed)
{
    QuadzillaSettings *s;
    s32 score;
    s32 *record;
    char name[4];
    float points;
    s32 famous;
    s32 pad;
    s32 index = rec->index;

    if ((rec->flags & RECF_PLAYER) && landed != 0) {
        pad = PadOf(index);
        record = self->base.records[pad];
        if (record != NULL) {
            points = rec->trickPoints * multiplier;
            asm { cvt.w.s $f8, points; mfc1 score, $f8 }
            snprintf(name, 3, "@%d", rec->index);
            famous = HallOfFame_CheckObjStunt(SETTINGS()->hallOfFame, name, SETTINGS()->quads[pad],
                                              score, 1, rec->index);
            s = SETTINGS();
            if (s->players == 1)
                Profile_CheckObjStunt(s->profiles[pad], (ProfileObjectiveRecord *)record, score,
                                      s->quads[pad], (u8)((famous != 0) ^ 1), rec->index);
            famous = HallOfFame_CheckObjCombo(SETTINGS()->hallOfFame, name, SETTINGS()->quads[pad],
                                              rec->combo, 1, rec->index);
            s = SETTINGS();
            if (s->players == 1) {
                Profile_CheckObjCombo(s->profiles[pad], (ProfileObjectiveRecord *)record, rec->combo, s->quads[pad],
                                      (u8)((famous != 0) ^ 1), rec->index);
                if (1 < rec->combo)
                    self->base.earned += rec->combo - 1;
            }
        }
    }
    if (self->current != NULL) {
        GO_CALL(self->current, OBJ_SLOT_ON_STUNTS_END,
                void (*)(QuadzillaObjective *, RaceRecord *, s32, float))(self->current, rec,
                                                                         landed,
                                                                         multiplier);
        OBJ_CALL(self->current, OBJ_SLOT_RANK);
    }
    return QuadzillaEvent_OnStuntsEnd(&self->base, rec, landed, multiplier);
}

/* 0x002fd590 (552 B) vtable slot 86 (interface slot 3): a player
   finished - the points record (the 2-minute objectives), the record
   saved, its points earned; the current objective's; the event's */
int QuadzillaObjectiveEvent_OnFinish(QuadzillaObjectiveEvent *self, struct RaceStatus *status,
                                     RaceRecord *rec)
{
    QuadzillaSettings *s;
    s32 points;
    s32 *record;
    char name[4];
    s32 famous;
    s32 pad;
    s32 index = rec->index;

    if (rec->flags & RECF_PLAYER) {
        pad = PadOf(index);
        record = self->base.records[pad];
        if (record != NULL) {
            points = rec->points;
            if (SETTINGS()->timeLimit == TIME_LIMIT_RECORDS) {
                snprintf(name, 3, "@%d", rec->index);
                famous = HallOfFame_CheckObjPoints(SETTINGS()->hallOfFame, name,
                                                   SETTINGS()->quads[pad], points, 1,
                                                   rec->index);
                s = SETTINGS();
                if (s->players == 1)
                    Profile_CheckObjPoints(s->profiles[pad], (ProfileObjectiveRecord *)record, points, s->quads[pad],
                                           (famous != 0) ^ 1, rec->index);
            }
            s = SETTINGS();
            if (s->players == 1) {
                Profile_SaveRecord(s->profiles[pad], 2, 0, 0, record, s->quads[pad]);
                self->base.recordSaved = 1;
                self->base.earned += FTOI_N(rec->points / 1000.0f);
                Profile_AddPoints(SETTINGS()->profiles[pad], self->base.earned,
                                  SETTINGS()->quads[pad]);
            }
        }
    }
    if (self->current != NULL)
        GO_CALL(self->current, OBJ_SLOT_ON_FINISH,
                int (*)(QuadzillaObjective *, struct RaceStatus *, RaceRecord *))(self->current,
                                                                                status, rec);
    return QuadzillaEvent_OnFinish(&self->base, status, rec);
}

/* 0x002fd7c0 (332 B) vtable slot 106: a player's jump checked for the air
   records; the event's */
int QuadzillaObjectiveEvent_OnAirTime(QuadzillaObjectiveEvent *self, struct RaceStatus *status,
                                      RaceRecord *rec)
{
    QuadzillaSettings *s;
    s32 *record;
    char name[4];
    s32 famous;
    s32 pad;
    s32 index = rec->index;

    if (rec->flags & RECF_PLAYER) {
        pad = PadOf(index);
        record = self->base.records[pad];
        if (record != NULL) {
            snprintf(name, 3, "@%d", rec->index);
            famous = HallOfFame_CheckObjAir(SETTINGS()->hallOfFame, rec->bestJumpDist, name,
                                            SETTINGS()->quads[pad], 1, rec->index);
            s = SETTINGS();
            if (s->players == 1)
                Profile_CheckObjAir(s->profiles[pad], rec->bestJumpDist, record, s->quads[pad],
                                    !(famous != 0), rec->index);
        }
    }
    return QuadzillaEvent_OnAirTime(&self->base, status, rec);
}

/* 0x002fd910 (100 B) vtable slot 82: the current objective told, its
   ranking; the event's */
void QuadzillaObjectiveEvent_Scored(QuadzillaObjectiveEvent *self, RaceRecord *rec)
{
    if (self->current != NULL) {
        GO_CALL(self->current, OBJ_SLOT_ON_SCORE, void (*)(QuadzillaObjective *, RaceRecord *))(
            self->current, rec);
        OBJ_CALL(self->current, OBJ_SLOT_RANK);
    }
    QuadzillaEvent_Scored(&self->base, rec);
}

/* 0x002fd980 (156 B) a racer who reached the objective: 100 points a
   second left */
void QuadzillaObjectiveEvent_AddTimeBonus(QuadzillaObjectiveEvent *self)
{
    s32 i;

    for (i = 0; i < SETTINGS()->players; i++) {
        if (self->current->won[i] != 0) {
            RACER_REC(self, i)->points += (float)(FTOI_N(RACER_REC(self, i)->timeLeft) * 100);
        }
    }
}

/* 0x002fda20 (88 B) racer (not finished) hit target: the current
   objective's */
void QuadzillaObjectiveEvent_TargetHit(QuadzillaObjectiveEvent *self, s32 racer, s32 tricking,
                                       TriggerObject *target)
{
    if (!(RACER_REC(self, racer)->flags & RECF_DONE)) {
        if (self->current != NULL)
            GO_CALL(self->current, OBJ_SLOT_ON_TARGET,
                    void (*)(QuadzillaObjective *, s32, s32, TriggerObject *))(self->current, racer,
                                                                               tricking, target);
    }
}

/* 0x002fda80 (252 B) vtable slot 78: the current objective's slot 34; the
   event's; a championship's result (its count passed for the points, as
   the original) - its points, its medal */
void QuadzillaObjectiveEvent_End(QuadzillaObjectiveEvent *self)
{
    QuadzillaSettings *s;
    u8 medal;

    if (self->current != NULL)
        OBJ_CALL(self->current, OBJ_SLOT_34);
    QuadzillaEvent_End(&self->base);
    s = SETTINGS();
    if (!s->keepResults)
        return;
    SETTINGS()->field_36e =
        Profile_ChampResult(s->profiles[0], s->category, s->champClass,
                            (s32 *)((QuadzillaObjectiveEvent *)GAME()->event)->count);
    s = SETTINGS();
    if (s->field_36e == 0)
        return;
    Profile_AddChampPoints(s->profiles[0], s->category, s->champClass,
                           (s32 *)((QuadzillaObjectiveEvent *)GAME()->event)->count);
    s = SETTINGS();
    medal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
    if (medal != 0 && medal != 8) {
        s = SETTINGS();
        Profile_AwardMedal(s->profiles[0], medal, s->category, s->champClass);
    }
}

/* 0x002fdb80 (124 B) vtable slot 72: a plain exit shows the popup first
   (then no exit); the event's */
void QuadzillaObjectiveEvent_Exit(QuadzillaObjectiveEvent *self, s32 reason)
{
    if (reason != 0) {
        QuadzillaEvent_Exit(&self->base, reason);
        return;
    }
    if (self->base.popupPending != 0) {
        if (GO_CALL(self, EVENT_SLOT_SHOW_POPUP, int (*)(QuadzillaObjectiveEvent *))(self)) {
            self->base.popupPending = 0;
            return;
        }
        self->base.popupPending = 0;
    }
    QuadzillaEvent_Exit(&self->base, reason);
}

/* 0x002fdc00 (308 B) vtable slot 75: the one player's record saved (once);
   the hall of fame's name entry first in the popups; the championship's
   memory card menu (a profile saved before) with the rest; the event's */
int QuadzillaObjectiveEvent_ShowPopup(QuadzillaObjectiveEvent *self)
{
    QuadzillaSettings *s = SETTINGS();
    GameObject *card;

    if (s->players == 1 && self->base.records[0] != NULL && !self->base.recordSaved)
        Profile_SaveRecord(s->profiles[0], 2, 0, 0, self->base.records[0], s->quads[0]);
    if (QuadzillaEvent_ShowHallOfFame(&self->base)) {
        if (self->base.popup != NULL) {
            Menu_InsertNext((Menu *)OVM(self)->famePrompt, (Menu *)self->base.popup);
            self->base.popup = (GameObject *)OVM(self)->famePrompt;
        } else {
            self->base.popup = (GameObject *)OVM(self)->famePrompt;
        }
    }
    s = SETTINGS();
    if (s->players == 1 && s->profiles[0] != NULL && PROFILE_SAVED(s->profiles[0]) &&
        self->base.overlays != NULL && (card = (GameObject *)OVM(self)->cardMenu) != NULL &&
        s->mode != 1) {
        if (self->base.popup != NULL)
            Menu_Append((Menu *)card, (Menu *)self->base.popup);
        else
            self->base.popup = card;
    }
    return QuadzillaEvent_ShowPopup(&self->base);
}

/* 0x002fdd40 (8 B) vtable slot 76: the event's */
void QuadzillaObjectiveEvent_Quit(QuadzillaObjectiveEvent *self)
{
    QuadzillaEvent_Quit(&self->base);
}

/* 0x002fdd50 (112 B) vtable slot 68: the objective reset, the race's menu
   hold off; the event's */
int QuadzillaObjectiveEvent_Restart(QuadzillaObjectiveEvent *self)
{
    if (self->current != NULL)
        OBJ_CALL(self->current, OBJ_SLOT_RESET);
    self->finished = 0;
    self->base.iface.status->flags &= ~RSF_MENU;
    self->field_1f0 = 8;
    return QuadzillaEvent_Restart(&self->base);
}

/* 0x002fddc0 (48 B) vtable slot 23: the keys held off until the start's
   menu (1); the event's */
int QuadzillaObjectiveEvent_KeyDown(QuadzillaObjectiveEvent *self, struct ControlEvent *ev, s32 a2)
{
    if (self->holdStart != 0)
        return 1;
    return QuadzillaEvent_KeyDown(&self->base, ev, a2);
}

/* 0x002fddf0 (236 B) each pad's profile record of this objective track
   copied (a championship's, or outside the modes) */
void QuadzillaObjectiveEvent_LoadRecords(QuadzillaObjectiveEvent *self)
{
    QuadzillaSettings *s;
    s32 i;

    for (i = 0; i < 4; i++) {
        s = SETTINGS();
        if (!(s->profiles[i] == NULL || (!s->keepResults && s->mode != 0)))
        {
            self->base.records[i] = (s32 *)Mem_AllocTemp(0x28, kFile, 666);
            s = SETTINGS();
            memcpy(self->base.records[i],
                   Profile_FindRecord(s->profiles[i], s->category, s->trackIndex, s->champClass),
                   0x28);
        }
    else
        {
            self->base.records[i] = NULL;
        }
    }
}

/* 0x002fdee0 (72 B) vtable slot 74: the hall of fame's name entry after
   the results; the event's */
void QuadzillaObjectiveEvent_CloseMenus(QuadzillaObjectiveEvent *self)
{
    if (QuadzillaEvent_ShowHallOfFame(&self->base))
        Menu_InsertNext((Menu *)OVM(self)->objectiveResults, (Menu *)OVM(self)->famePrompt);
    QuadzillaEvent_CloseMenus(&self->base);
}

/* 0x002fdf30 (8 B) */
int QuadzillaObjectiveEvent_OnAirTimeThunk(RaceStatusEventInterface *iface,
                                           struct RaceStatus *status, RaceRecord *rec)
{
    return QuadzillaObjectiveEvent_OnAirTime((QuadzillaObjectiveEvent *)((u8 *)iface - 0x30),
                                             status, rec);
}

/* 0x002fdf40 (8 B) */
int QuadzillaObjectiveEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                             RaceRecord *rec, s32 landed)
{
    return QuadzillaObjectiveEvent_OnStuntsEnd((QuadzillaObjectiveEvent *)((u8 *)iface - 0x30),
                                               multiplier,
                                               rec, landed);
}

/* 0x002fdf50 (8 B) */
int QuadzillaObjectiveEvent_OnFinishThunk(RaceStatusEventInterface *iface,
                                          struct RaceStatus *status, RaceRecord *rec)
{
    return QuadzillaObjectiveEvent_OnFinish((QuadzillaObjectiveEvent *)((u8 *)iface - 0x30),
                                            status, rec);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0043cba0 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043cbb8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043cbd0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043cbe0 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0043cc00 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0043cc20 */
static const void *QuadzillaObjectiveEvent_typeinfo_bases[] = { /* 0x0043cc30 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *QuadzillaObjectiveEvent_typeinfo[2] = { "QuadzillaObjectiveEvent", QuadzillaObjectiveEvent_typeinfo_bases }; /* 0x0043cc58 */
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
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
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
int QuadzillaEvent_OnRaceOverThunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnRaceStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *QuadzillaObjectiveEvent_vtable[] = {    /* 0x0045f690 */
    (void *)QuadzillaObjectiveEvent_typeinfo, 0, (void *)QuadzillaObjectiveEvent_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)QuadzillaEvent_Deactivate, (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)QuadzillaObjectiveEvent_Initialize, (void *)GameObject_TickInactive,
    (void *)QuadzillaObjectiveEvent_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)QuadzillaObjectiveEvent_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaObjectiveEvent_vtable_30[] = { /* 0x0045f704 */
    (void *)QuadzillaObjectiveEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaObjectiveEvent_OnFinishThunk, (void *)QuadzillaEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)QuadzillaObjectiveEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)QuadzillaEvent_OnRaceStartThunk, (void *)QuadzillaObjectiveEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)QuadzillaEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers,
    (void *)QuadzillaObjectiveEvent_BuildScene, (void *)QuadzillaObjectiveEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)QuadzillaEvent_Start,
    (void *)QuadzillaObjectiveEvent_Restart, (void *)QuadzillaEvent_ActivateRacers,
    (void *)QuadzillaEvent_Slot70, (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaObjectiveEvent_Exit,
    (void *)QuadzillaEvent_ArenaCenter, (void *)QuadzillaObjectiveEvent_CloseMenus,
    (void *)QuadzillaObjectiveEvent_ShowPopup, (void *)QuadzillaObjectiveEvent_Quit,
    (void *)QuadzillaEvent_Finish, (void *)QuadzillaObjectiveEvent_End, (void *)QuadzillaEvent_Slot79,
    (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)QuadzillaObjectiveEvent_Scored, (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)QuadzillaObjectiveEvent_OnFinish,
    (void *)QuadzillaEvent_OnRaceOver, (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5,
    (void *)QuadzillaEvent_Iface8, (void *)QuadzillaEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions,
    (void *)QuadzillaEvent_Iface10, (void *)QuadzillaEvent_Iface11,
    (void *)QuadzillaObjectiveEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)QuadzillaEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)QuadzillaEvent_OnCountdown,
    (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaObjectiveEvent_OnAirTime,
};
