/* QuadzillaRaceEvent.cpp - the races' event (0x1f12d0-0x1f2aff):
 * QuadzillaRaceEvent, the QuadzillaEvent the races (nationals, enduros)
 * derive from: the local players' profile records of the track (their
 * races and wins, best lap, race, stunt, combo and air) and the hall of
 * fame checked as the race goes, a championship's points by position, the
 * autosave's and the records' popups, the replay of the players' run at
 * the end. The TU also emitted the RaceStatusEventInterface defaults it
 * needed and the interface thunks of QuadzillaEvent's functions.
 */
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_network.h" /* QuadzillaNetwork_* */
#include "curated/quadzilla_settings.h"
#include "curated/hall_of_fame.h"
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController, QuadzillaCameraPreRace */
#include "curated/quadzilla_vehicle.h"
#include "curated/ingame_menus.h"      /* Menu_* */
#include "curated/quadzilla_racers.h"
#include "curated/simple_vcr.h"         /* SimpleVCR_* */
#include "curated/renderable_object.h"  /* PSXRenderableObject_SetNearDistance */
#include "curated/psx_render.h"         /* Mem_*, snprintf, g_renderer */
#include "curated/quadzilla_memory_card.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7280 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7290 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a72a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a72b0 (not used) */

extern int   VideoFXManager_FadeOut(VideoFXManager *self, s32 ms, int smooth);  /* 0x001d3e20 */
extern int   VideoFXManager_FadeIn(VideoFXManager *self, s32 ms, int smooth);   /* 0x001d3eb0 */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */

static const char kFile[] = "QuadzillaRaceEvent.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define NET()                   (GAME()->network)
#define QNET()                  ((QuadzillaNetwork *)GAME()->network)
#define NET_PLAYER              0x7a84  /* the local player's racer */
#define SETTINGS()              (GAME()->settings)
#define PROFILE_AUTOSAVE(p)     (((QuadzillaUIProfile *)(p))->saved)
#define PROFILE_CARD_PORT(p)    (((QuadzillaUIProfile *)(p))->cardPort)
/* the in-game menus of the overlay manager */
#define OVERLAYS_SUMMARY(o)     OVERLAYS_FIELD(o, summary)   /* the results */
#define OVERLAYS_NET_WAIT(o)    OVERLAYS_FIELD(o, padMenu)
#define OVERLAYS_CARD(o)        OVERLAYS_FIELD(o, cardMenu)   /* the memory card's (autosave off) */
#define OVERLAYS_GHOST_LOAD(o)  OVERLAYS_FIELD(o, ghostLoad)  /* the ghost loaded (a GhostMenu) */
#define OVERLAYS_GHOST_SAVE(o)  OVERLAYS_FIELD(o, ghostSave)  /* the lap saved as a ghost (a GhostMenu) */
#define OVERLAYS_FAME(o)        OVERLAYS_FIELD(o, famePrompt)  /* the hall of fame's */
#define MENU_STATE(m)           (((MemoryCardMenu *)(m))->op)
#define MENU_UP(m)              (*((u8 *)(m) + 0x29) & 1)

/* the championship's points by place (0x408450) */

/* the pad slot of a local racer: past as many used slots as its index (as
   the original) */
static inline s32 QuadzillaRaceEvent_PadOf(s32 racer)
{
    s32 pad;

    for (pad = 0; pad < 4 && racer != 0; pad++) {
        if (SETTINGS()->padUsed[pad])
            racer--;
    }
    return pad;
}

/* 0x001f12d0 (188 B) the points none, the profiles' records of the track
   read */
QuadzillaRaceEvent *QuadzillaRaceEvent_ctor(QuadzillaRaceEvent *volatile self, int active)
{
    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = QUADZILLARACEEVENT_VTABLE;
    self->base.iface.vptr = QUADZILLARACEEVENT_VTABLE2;
    self->base.iface.track = NULL;
    self->points = (s32 *)Mem_Alloc(0x14, kFile, 69);
    self->points[0] = 0;
    self->points[1] = 0;
    self->points[2] = 0;
    self->points[3] = 0;
    self->points[4] = 0;
    self->field_1c4 = 0;
    self->field_1c8 = 0;
    QuadzillaRaceEvent_LoadRecords(self);
    return self;
}

/* 0x001f1390 (136 B) */
QuadzillaRaceEvent *QuadzillaRaceEvent_dtor(QuadzillaRaceEvent *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QUADZILLARACEEVENT_VTABLE;
        self->base.iface.vptr = QUADZILLARACEEVENT_VTABLE2;
        if (self->points != NULL) {
            Mem_FreeUntagged(self->points);
            self->points = NULL;
        }
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001f1420 (284 B) vtable slot 10: the event's; with the autosave on,
   the flyover looped while the ghost menu is up (the card's ghosts, one
   of this track there)
   or, without the card, the card's menu */
GameObject *QuadzillaRaceEvent_Initialize(QuadzillaRaceEvent *self)
{
    GhostSlot ghosts[3];
    GameObject *m;
    s32 slot;

    QuadzillaEvent_Initialize(&self->base);
    if (OVERLAYS_GHOST_LOAD(self->base.overlays) != NULL &&
        PROFILE_AUTOSAVE(SETTINGS()->profiles[0])) {
        self->base.controllers[0]->preRace->base.loop = 1;
        QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard,
                                 PROFILE_CARD_PORT(SETTINGS()->profiles[0]), &slot);
        if (slot != 1)
        {
            MemoryCardMenu_CardRemoved((MemoryCardMenu *)OVERLAYS_CARD(self->base.overlays));
            MENU_STATE(OVERLAYS_CARD(self->base.overlays)) = 11;
            m = OVERLAYS_CARD(self->base.overlays);
            GO_CALL(m, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(m, 0, -1);
        }
    else
        {
            if (Profile_GetGhosts(SETTINGS()->profiles[0], ghosts)) {
                GhostMenu_SetGhosts((GhostMenu *)OVERLAYS_GHOST_LOAD(self->base.overlays), ghosts);
                m = OVERLAYS_GHOST_LOAD(self->base.overlays);
                GO_CALL(m, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(m, 0, -1);
            }
        }
    }
    return &self->base.base;
}

/* 0x001f1540 (32 B) vtable slot 12 */
int QuadzillaRaceEvent_Tick(QuadzillaRaceEvent *self, float dt)
{
    QuadzillaEvent_Tick(&self->base, dt);
    return 1;
}

/* 0x001f1560 (88 B) vtable slot 6: the sound world back on (once loaded) */
void QuadzillaRaceEvent_Activate(QuadzillaRaceEvent *self)
{
    struct AuralScape *sound = GAME()->base.base.sound;

    if (sound != NULL && self->base.loading == 0)
        GO_CALL(sound, GO_SLOT_ACTIVATE, void (*)(struct AuralScape *))(sound);
    GameObject_Activate(&self->base.base);
}

/* 0x001f15c0 (100 B) vtable slot 4: the renderer's DMA waited for, the
   sound world off */
void QuadzillaRaceEvent_Deactivate(QuadzillaRaceEvent *self)
{
    struct AuralScape *sound;

    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    sound = GAME()->base.base.sound;
    if (sound != NULL)
        GO_CALL(sound, GO_SLOT_DEACTIVATE, void (*)(struct AuralScape *))(sound);
    GameObject_Deactivate(&self->base.base);
}

/* 0x001f1630 (144 B) the racers' championship points by their places
   (with a profile) */
void QuadzillaRaceEvent_SavePoints(QuadzillaRaceEvent *self)
{
    s32 i;

    if (SETTINGS()->profiles[0] != NULL) {
        for (i = 0; i < 5; i++)
            self->points[i] = GO_CALL(self, EVENT_SLOT_POSITION_POINTS,
                                      s32 (*)(QuadzillaRaceEvent *, s32))(
                self, REC_POSITION(RACERS_VEHICLES(self->base.racers)[i]->base.base.driver));
    }
}

/* 0x001f16c0 (124 B) vtable slot 72: a plain exit shows the pending popup
   first (once; then it exits itself) */
void QuadzillaRaceEvent_Exit(QuadzillaRaceEvent *self, s32 how)
{
    if (how != 0) {
        QuadzillaEvent_Exit(&self->base, how);
        return;
    }
    if (self->base.popupPending != 0) {
        if (GO_CALL(self, EVENT_SLOT_SHOW_POPUP, int (*)(QuadzillaRaceEvent *))(self)) {
            self->base.popupPending = 0;
            return;
        }
        self->base.popupPending = 0;
    }
    QuadzillaEvent_Exit(&self->base, how);   /* how (0 here), as the original */
}

/* 0x001f1740 (576 B) vtable slot 75: one player's record saved (if the
   finish did not); the popups chained: the hall of fame's, the records'
   save (the profile named; without the card the card's menu) after a lap
   record, the card's when the profile autosaves outside a championship's
   unfinished events (not in practice); then the event's */
int QuadzillaRaceEvent_ShowPopup(QuadzillaRaceEvent *self)
{
    QuadzillaSettings *s = SETTINGS();
    GhostSlot ghosts[3];
    GameObject *m;
    s32 slot;

    if (s->players == 1 && self->base.records[0] != NULL && self->base.recordSaved == 0)
        Profile_SaveRecord(s->profiles[0], 1, 0, 0, self->base.records[0], s->quads[0]);
    if (QuadzillaEvent_ShowHallOfFame(&self->base)) {
        if (self->base.popup != NULL) {
            Menu_InsertNext((Menu *)OVERLAYS_FAME(self->base.overlays), (Menu *)self->base.popup);
            self->base.popup = OVERLAYS_FAME(self->base.overlays);
        } else {
            self->base.popup = OVERLAYS_FAME(self->base.overlays);
        }
    }
    if (self->base.lapRecord != 0 && self->base.overlays != NULL &&
        OVERLAYS_GHOST_SAVE(self->base.overlays) != NULL &&
        PROFILE_AUTOSAVE(SETTINGS()->profiles[0])) {
        QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard,
                                 PROFILE_CARD_PORT(SETTINGS()->profiles[0]), &slot);
        if (slot != 1)
        {
            if (self->base.popup != NULL)
                Menu_Append((Menu *)OVERLAYS_CARD(self->base.overlays), (Menu *)self->base.popup);
            else
                self->base.popup = OVERLAYS_CARD(self->base.overlays);
            MemoryCardMenu_CardRemoved((MemoryCardMenu *)OVERLAYS_CARD(self->base.overlays));
            MENU_STATE(OVERLAYS_CARD(self->base.overlays)) = 3;
        }
    else
        {
            Profile_GetGhosts(SETTINGS()->profiles[0], ghosts);
            GhostMenu_SetGhosts((GhostMenu *)OVERLAYS_GHOST_SAVE(self->base.overlays), ghosts);
            if (self->base.popup != NULL)
                Menu_Append((Menu *)OVERLAYS_GHOST_SAVE(self->base.overlays), (Menu *)self->base.popup);
            else
                self->base.popup = OVERLAYS_GHOST_SAVE(self->base.overlays);
        }
    }
    if (((SETTINGS()->keepResults && SETTINGS()->field_36e) || !SETTINGS()->keepResults) && SETTINGS()->profiles[0] != NULL &&
        PROFILE_AUTOSAVE(SETTINGS()->profiles[0]) && self->base.overlays != NULL &&
        (m = OVERLAYS_CARD(self->base.overlays)) != NULL && SETTINGS()->mode != 1) {
        if (self->base.popup != NULL)
            Menu_Append((Menu *)m, (Menu *)self->base.popup);
        else
            self->base.popup = m;
    }
    return QuadzillaEvent_ShowPopup(&self->base);
}

/* 0x001f1980 (8 B) vtable slot 76 */
void QuadzillaRaceEvent_Quit(QuadzillaRaceEvent *self)
{
    QuadzillaEvent_Quit(&self->base);
}

/* a recorder's channel switched (those it has) */
static inline void SimpleVCR_EnableChannel(SimpleVCR *vcr, u32 ch, s32 on)
{
    if (ch < vcr->channelCount)
        vcr->enabled[ch] = on;
}

/* 0x001f1990 (1056 B) vtable slot 78: a championship's points kept; a
   race's end (online the others told): the players' runs replayed from
   the start (the leading local player's view, a fade), the profile told
   the championship's event; the menus closed, the results shown (online
   behind the wait) */
void QuadzillaRaceEvent_End(QuadzillaRaceEvent *self)
{
    QuadzillaSettings *s;
    QuadzillaVehicle *quad;
    SimpleVCR *vcr;
    GameObject *ov;
    GameObject *m;
    void *markers;
    float best;
    float place;
    s32 view;
    s32 i;
    s32 j;
    s32 k;

    QuadzillaEvent_End(&self->base);
    if (SETTINGS()->keepResults)
        QuadzillaRaceEvent_SavePoints(self);
    if ((s = SETTINGS())->mode != 0 && s->mode != 5)
        return;
    if (s->network)
        QuadzillaNetwork_SendState(QNET(), 0x10, 1, 0);
    if (self->base.replay == 0) {
        best = 6.0f;
        view = -1;
        s = SETTINGS();
        if (s->network) {
            view = 0;
        } else {
            for (j = 0; j < self->base.players; j++) {
                if (!s->network || s->padUsed[j]) {
                    place = (float)REC_POSITION(
                        RACERS_VEHICLES(self->base.racers)[j]->base.base.driver);
                    if (place < best) {
                        best = place;
                        view = j;
                    }
                    if (view == -1)
                        view = 0;
                }
            }
        }
        for (i = 0; i < RACERS_COUNT(self->base.racers); i++) {
            if (SETTINGS()->network && !SETTINGS()->padUsed[i])
                continue;
            if (self->base.replays[i] != NULL) {
                SimpleVCR_SaveBackup(self->base.replays[i]);
                self->base.replay = 1;
            }
        }
        QuadzillaRacers_Unfade(self->base.racers);
        if (self->base.replay != 0) {
            for (i = 0; i < RACERS_COUNT(self->base.racers); i++) {
                if (SETTINGS()->network && !SETTINGS()->padUsed[i])
                    continue;
                vcr = self->base.replays[i];
                if (vcr != NULL) {
                    for (k = 0; k < (s32)vcr->channelCount; k++)
                        SimpleVCR_EnableChannel(vcr, k, 1);
                    REC_FLAGS(RACERS_VEHICLES(self->base.racers)[i]->base.base.driver) |= RECF_OUT;
                    vcr->recording = 0;
                    vcr->playing = 1;
                    SimpleVCR_Play(vcr, 1e-06f);
                }
                quad = RACERS_VEHICLES(self->base.racers)[i];
                PSXRenderableObject_SetNearDistance(300.0f);
                markers = quad->markers;
                if (markers != NULL)
                    VIRTUAL_CALL_AT(0x168, ST_SLOT_DEACTIVATE, void (*)(void *))(
                        markers);
            }
            if (self->base.fx != NULL) {
                VideoFXManager_FadeOut(self->base.fx, 100, 0);
                VideoFXManager_FadeIn(self->base.fx, 250, 1);
            }
        }
        QuadzillaEvent_UpdateLayout(&self->base, 1);
        if (0 > view)
            view = 0;
        GO_CALL(self, EVENT_SLOT_SET_LAYOUT, void (*)(QuadzillaRaceEvent *, s32))(self, view);
    }
    s = SETTINGS();
    if (s->keepResults)
        SETTINGS()->field_36e = Profile_ChampResult(s->profiles[0], s->category, s->champClass,
                                                    ((QuadzillaRaceEvent *)GAME()->event)->points);
    GO_CALL(self, EVENT_SLOT_CLOSE_MENUS, void (*)(QuadzillaRaceEvent *))(self);
    m = OVERLAYS_SUMMARY(self->base.overlays);
    GO_CALL(m, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(m, 0, 0);
    if (SETTINGS()->network) {
        ov = self->base.overlays;
        if (MENU_UP(OVERLAYS_NET_WAIT(ov))) {
            *(s32 *)((u8 *)OVERLAYS_SUMMARY(ov) + 0x104) = 1;
            *(GameObject **)((u8 *)OVERLAYS_NET_WAIT(self->base.overlays) + 0x34) =
                OVERLAYS_SUMMARY(self->base.overlays);
        }
    }
}

/* 0x001f1db0 (76 B) vtable slot 80: a place's championship points (7, 4,
   2, 1, 0; none past 5th) */
s32 QuadzillaRaceEvent_PositionPoints(QuadzillaRaceEvent *self, s32 position)
{
    s32 table[5] = { 7, 4, 2, 1, 0 };

    if (position > 0 && position < 6)
        return table[position - 1];
    return 0;
}

/* 0x001f1e00 (44 B) vtable slot 68: the event's, not ended */
int QuadzillaRaceEvent_Restart(QuadzillaRaceEvent *self)
{
    QuadzillaEvent_Restart(&self->base);
    self->base.ended = 0;
    return 1;
}

/* 0x001f1e30 (1128 B) interface slot 3: a local player finished - a
   three lap race (five off the enduros) checked for the hall of fame and
   the record; with one player the record counts the race (a win by quad
   too) and the points earned (1, 5, 10 by place; a championship's by its
   table) plus a thousandth of the stunt points go to the profile (none
   for 5th) */
int QuadzillaRaceEvent_OnFinish(QuadzillaRaceEvent *self, struct RaceStatus *status, void *rec)
{
    char name[4];
    s32 *record;
    s32 pad;
    int famous;
    s32 place;
    int won;
    s32 hard;
    s32 pro;
    float *r = (float *)rec;
    s32 index = REC_INDEX(rec);

    famous = 0;
    won = 0;
    if (REC_FLAGS(rec) & RECF_PLAYER) {
        for (pad = 0; pad < 4 && index != 0; pad++) {
            if (SETTINGS()->padUsed[pad])
                index--;
        }
        if (self->base.records[pad] != NULL) {
            record = self->base.records[pad];
            place = REC_POSITION(rec);
            if (SETTINGS()->eventType == EVENT_SHORT_ENDURO ||
                SETTINGS()->eventType == EVENT_LONG_ENDURO) {
                if (SETTINGS()->laps == 3)
                    famous = 1;
            } else if (SETTINGS()->laps == 5) {
                famous = 1;
            }
            if (famous) {
                snprintf(name, 3, "@%d", REC_INDEX(rec));
                famous = HallOfFame_CheckRace(SETTINGS()->hallOfFame, r[0xe4 / 4], name,
                                              SETTINGS()->quads[pad], 1, REC_INDEX(rec));
                if (SETTINGS()->players == 1)
                    Profile_CheckRace(SETTINGS()->profiles[pad], r[0xe4 / 4], record,
                                      SETTINGS()->quads[pad], (u8)((famous != 0) ^ 1), REC_INDEX(rec));
            }
            if (SETTINGS()->players == 1) {
                record[0]++;
                if (SETTINGS()->keepResults) {
                    hard = (SETTINGS()->champClass == 2) ? 1 : 0;
                    pro = QuadzillaSettings_IsPro(SETTINGS()) ? 1 : 0;
                    switch (place) {
                    case 1:
                        record[1]++;
                        record[SETTINGS()->quads[pad] + 1]++;
                        self->base.earned += ((s32 (*)[2][5])self->base.scene->amNormalPoints)[hard][pro][0];
                        won = 1;
                        break;
                    case 2:
                        self->base.earned += ((s32 (*)[2][5])self->base.scene->amNormalPoints)[hard][pro][1];
                        break;
                    case 3:
                        self->base.earned += ((s32 (*)[2][5])self->base.scene->amNormalPoints)[hard][pro][2];
                        break;
                    }
                } else {
                    switch (place) {
                    case 1:
                        record[1]++;
                        record[SETTINGS()->quads[pad] + 1]++;
                        self->base.earned += 10;
                        won = 1;
                        break;
                    case 2:
                        self->base.earned += 5;
                        break;
                    case 3:
                        self->base.earned += 1;
                        break;
                    }
                }
                if (SETTINGS()->profiles[pad] != NULL && place != 5) {
                    self->base.earned += FTOI_N(REC_POINTS(rec) / 1000.0f);
                    Profile_AddPoints(SETTINGS()->profiles[pad], self->base.earned,
                                      SETTINGS()->quads[pad]);
                } else {
                    self->base.earned = 0;
                }
                Profile_SaveRecord(SETTINGS()->profiles[pad], 1, won, 1, record,
                                   SETTINGS()->quads[pad]);
                self->base.recordSaved = 1;
            }
        }
    }
    return QuadzillaEvent_OnFinish(&self->base, status, rec);
}

/* a pad's record of the event (inlined) */
static inline s32 *QuadzillaEvent_PadRecord(QuadzillaEvent *event, s32 pad)
{
    return event->records[pad];
}

/* 0x001f22a0 (520 B) interface slot 12: a local player's landed stunts
   checked for the hall of fame and the record (their points x multiplier,
   the combo; a combo's links earn points) */
int QuadzillaRaceEvent_OnStuntsEnd(QuadzillaRaceEvent *self, float multiplier, void *rec,
                                   s32 landed)
{
    RaceRecord *r = (RaceRecord *)rec;
    s32 racer = r->index;
    char name[4];
    s32 points;
    s32 *record;
    s32 pad;
    int famous;

    points = FTOI_N(r->trickPoints * multiplier);
    if ((r->flags & RECF_PLAYER) && landed != 0) {
        pad = QuadzillaRaceEvent_PadOf(racer);
        record = QuadzillaEvent_PadRecord(&self->base, pad);
        if (record != NULL) {
            snprintf(name, 3, "@%d", r->index);
            famous = HallOfFame_CheckStunt(SETTINGS()->hallOfFame, name, SETTINGS()->quads[pad],
                                           points, 1, r->index);
            if (SETTINGS()->players == 1)
                Profile_CheckStunt(SETTINGS()->profiles[pad], (ProfileRaceRecord *)record, points,
                                   SETTINGS()->quads[pad], !(famous != 0), r->index);
            famous = HallOfFame_CheckCombo(SETTINGS()->hallOfFame, name, SETTINGS()->quads[pad],
                                           r->combo, 1, r->index);
            if (SETTINGS()->players == 1) {
                Profile_CheckCombo(SETTINGS()->profiles[pad], (ProfileRaceRecord *)record, r->combo,
                                   SETTINGS()->quads[pad], !(famous != 0), r->index);
                if (1 < r->combo)
                    self->base.earned += r->combo - 1;
            }
        }
    }
    return QuadzillaEvent_OnStuntsEnd(&self->base, rec, landed, multiplier);
}

/* 0x001f24b0 (344 B) interface slot 0: a local player's lap (not a
   practice one) checked for the hall of fame and the record */
int QuadzillaRaceEvent_OnLap(QuadzillaRaceEvent *self, struct RaceStatus *status, void *rec)
{
    char name[4];
    s32 *record;
    s32 pad;
    int famous;
    float *r = (float *)rec;
    s32 index = REC_INDEX(rec);

    if ((REC_FLAGS(rec) & RECF_PLAYER) && !(REC_FLAGS(rec) & RECF_PRACTICE)) {
        pad = QuadzillaRaceEvent_PadOf(index);
        record = self->base.records[pad];
        if (record != NULL) {
            snprintf(name, 3, "@%d", REC_INDEX(rec));
            famous = HallOfFame_CheckLap(SETTINGS()->hallOfFame, r[0x44 / 4], name,
                                         SETTINGS()->quads[pad], 1, REC_INDEX(rec));
            if (SETTINGS()->players == 1)
                Profile_CheckLap(SETTINGS()->profiles[pad], r[0x44 / 4], record,
                                 SETTINGS()->quads[pad], (u8)((famous != 0) ^ 1), REC_INDEX(rec));
        }
    }
    return QuadzillaEvent_OnLap(&self->base, status, (RaceRecord *)rec);
}

/* 0x001f2610 (332 B) interface slot 24: a local player's air checked for
   the hall of fame and the record */
int QuadzillaRaceEvent_OnAirTime(QuadzillaRaceEvent *self, struct RaceStatus *status, void *rec)
{
    char name[4];
    s32 *record;
    s32 pad;
    int famous;
    float *r = (float *)rec;
    s32 index = REC_INDEX(rec);

    if (REC_FLAGS(rec) & RECF_PLAYER) {
        pad = QuadzillaRaceEvent_PadOf(index);
        record = self->base.records[pad];
        if (record != NULL) {
            snprintf(name, 3, "@%d", REC_INDEX(rec));
            famous = HallOfFame_CheckAir(SETTINGS()->hallOfFame, r[0x118 / 4], name,
                                         SETTINGS()->quads[pad], 1, REC_INDEX(rec));
            if (SETTINGS()->players == 1)
                Profile_CheckAir(SETTINGS()->profiles[pad], r[0x118 / 4], record,
                                 SETTINGS()->quads[pad], (u8)((famous != 0) ^ 1), REC_INDEX(rec));
        }
    }
    return QuadzillaEvent_OnAirTime(&self->base, status, rec);
}

/* 0x001f2760 (260 B) each pad's profile's record of the track copied
   (a race or split screen, or a championship's) */
void QuadzillaRaceEvent_LoadRecords(QuadzillaRaceEvent *self)
{
    QuadzillaSettings *s;
    s32 *found;
    s32 i;

    for (i = 0; i < 4; i++) {
        s = SETTINGS();
        if (!(s->profiles[i] == NULL || (!s->keepResults && s->mode != 0 && s->mode != 2)))
        {
            self->base.records[i] = (s32 *)Mem_AllocTemp(0x94, kFile, 633);
            s = SETTINGS();
            found = Profile_FindRecord(s->profiles[i], s->category, s->trackIndex, s->champClass);
            if (!(found == NULL))
        memcpy(self->base.records[i], found, 0x94);
    else
        self->base.records[i] = NULL;
        }
    else
        {
            self->base.records[i] = NULL;
        }
    }
}

/* 0x001f2870 (216 B) vtable slot 74: the hall of fame's popup after the
   results; online the others' results copied; then the event's */
void QuadzillaRaceEvent_CloseMenus(QuadzillaRaceEvent *self)
{
    s32 i;

    if (SETTINGS()->network)
        {
        for (i = 0; i < RACERS_COUNT(self->base.racers); i++) {
            if (SETTINGS()->padUsed[i] && i != *(s32 *)((u8 *)NET() + NET_PLAYER))
                QuadzillaNetwork_CopyResults(QNET(), RACERS_VEHICLES(self->base.racers)[i]);
        }
    }
    else
        {
        if (QuadzillaEvent_ShowHallOfFame(&self->base))
            Menu_InsertNext((Menu *)OVERLAYS_SUMMARY(self->base.overlays),
                            (Menu *)OVERLAYS_FAME(self->base.overlays));
    }
    QuadzillaEvent_CloseMenus(&self->base);
}

/* ---- the RaceStatusEventInterface defaults the TU emitted ---- */

/* 0x001f2950 (8 B) interface slot 19 */
int RaceStatusEventInterface_Slot19(RaceStatusEventInterface *self)
{
    return 0;
}

/* 0x001f2960 (8 B) interface slot 20 */
int RaceStatusEventInterface_Slot20(RaceStatusEventInterface *self)
{
    return 0;
}

/* 0x001f2970 (8 B) interface slot 21 */
int RaceStatusEventInterface_Slot21(RaceStatusEventInterface *self)
{
    return 0;
}

/* 0x001f2980 (8 B) interface slot 25 */
int RaceStatusEventInterface_Slot25(RaceStatusEventInterface *self)
{
    return 0;
}

/* 0x001f2990 (8 B) interface slot 26 */
int RaceStatusEventInterface_Slot26(RaceStatusEventInterface *self)
{
    return 0;
}

/* ---- the interface thunks (this - 0x30) ---- */

#define EVENT_OF(iface)         ((QuadzillaEvent *)((u8 *)(iface) - 0x30))
#define RACE_EVENT_OF(iface)    ((QuadzillaRaceEvent *)((u8 *)(iface) - 0x30))

/* 0x001f29a0 (8 B) interface slot 24 */
int QuadzillaRaceEvent_OnAirTimeThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                      void *rec)
{
    return QuadzillaRaceEvent_OnAirTime(RACE_EVENT_OF(iface), status, rec);
}

/* 0x001f29b0 (8 B) interface slot 23 */
int QuadzillaEvent_OnRaceStartThunk(RaceStatusEventInterface *iface, struct RaceStatus *status)
{
    return QuadzillaEvent_OnRaceStart(EVENT_OF(iface), status);
}

/* 0x001f29c0 (8 B) interface slot 22 */
int QuadzillaEvent_OnOutOfTimeThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                    void *rec)
{
    return QuadzillaEvent_OnOutOfTime(EVENT_OF(iface), status, rec);
}

/* 0x001f29d0 (8 B) interface slot 18 */
int QuadzillaEvent_OnCountdownThunk(RaceStatusEventInterface *iface, float total, float elapsed, float arg3)
{
    return QuadzillaEvent_OnCountdown(EVENT_OF(iface), total, elapsed, arg3);
}

/* 0x001f29e0 (8 B) interface slot 17 */
int QuadzillaEvent_OnLapRecordThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                    void *rec)
{
    return QuadzillaEvent_OnLapRecord(EVENT_OF(iface), status, rec);
}

/* 0x001f29f0 (8 B) interface slot 16 */
int QuadzillaEvent_OnGhostStopThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                    void *rec)
{
    return QuadzillaEvent_OnGhostStop(EVENT_OF(iface), status, rec);
}

/* 0x001f2a00 (8 B) interface slot 15 */
int QuadzillaEvent_OnGhostStartThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                     void *rec)
{
    return QuadzillaEvent_OnGhostStart(EVENT_OF(iface), status, rec);
}

/* 0x001f2a10 (8 B) interface slot 14 */
int QuadzillaEvent_Iface14Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface14(EVENT_OF(iface));
}

/* 0x001f2a20 (8 B) interface slot 13 */
int QuadzillaEvent_Iface13Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface13(EVENT_OF(iface));
}

/* 0x001f2a30 (8 B) interface slot 12 */
int QuadzillaRaceEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                        void *rec, s32 landed)
{
    return QuadzillaRaceEvent_OnStuntsEnd(RACE_EVENT_OF(iface), multiplier, rec, landed);
}

/* 0x001f2a40 (8 B) interface slot 11 */
int QuadzillaEvent_Iface11Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface11(EVENT_OF(iface));
}

/* 0x001f2a50 (8 B) interface slot 10 */
int QuadzillaEvent_Iface10Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface10(EVENT_OF(iface));
}

/* 0x001f2a60 (8 B) interface slot 9 */
int QuadzillaEvent_OnPositionsThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                    void *rec)
{
    return QuadzillaEvent_OnPositions(EVENT_OF(iface), status, rec);
}

/* 0x001f2a70 (8 B) interface slot 8 */
int QuadzillaEvent_Iface8Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface8(EVENT_OF(iface));
}

/* 0x001f2a80 (8 B) interface slot 7 */
int QuadzillaEvent_OnTriggerThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                  void *rec, void *trigger)
{
    return QuadzillaEvent_OnTrigger(EVENT_OF(iface), status, rec, trigger);
}

/* 0x001f2a90 (8 B) interface slot 6 */
int QuadzillaEvent_Iface6Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface6(EVENT_OF(iface));
}

/* 0x001f2aa0 (8 B) interface slot 5 */
int QuadzillaEvent_Iface5Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface5(EVENT_OF(iface));
}

/* 0x001f2ab0 (8 B) interface slot 4 */
int QuadzillaEvent_OnRaceOverThunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_OnRaceOver(EVENT_OF(iface));
}

/* 0x001f2ac0 (8 B) interface slot 3 */
int QuadzillaRaceEvent_OnFinishThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                     void *rec)
{
    return QuadzillaRaceEvent_OnFinish(RACE_EVENT_OF(iface), status, rec);
}

/* 0x001f2ad0 (8 B) interface slot 2 */
int QuadzillaEvent_Iface2Thunk(RaceStatusEventInterface *iface)
{
    return QuadzillaEvent_Iface2(EVENT_OF(iface));
}

/* 0x001f2ae0 (8 B) interface slot 1 */
int QuadzillaEvent_OnResetTimerThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                     void *rec)
{
    return QuadzillaEvent_OnResetTimer(EVENT_OF(iface), status, rec);
}

/* 0x001f2af0 (8 B) interface slot 0 */
int QuadzillaRaceEvent_OnLapThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                  void *rec)
{
    return QuadzillaRaceEvent_OnLap(RACE_EVENT_OF(iface), status, rec);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x00428a40 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00428a58 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00428a70 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00428a80 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x00428aa0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x00428ac0 */
static const void *QuadzillaRaceEvent_typeinfo_bases[] = {   /* 0x00428ad0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRaceEvent_typeinfo[2] = { "QuadzillaRaceEvent", QuadzillaRaceEvent_typeinfo_bases };  /* 0x00428af8 */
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
void *QuadzillaRaceEvent_vtable[] = {         /* 0x00456380 */
    (void *)QuadzillaRaceEvent_typeinfo, 0, (void *)QuadzillaRaceEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaRaceEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaRaceEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)QuadzillaRaceEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)QuadzillaRaceEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaRaceEvent_vtable_30[] = {      /* 0x004563f4 */
    (void *)QuadzillaRaceEvent_typeinfo, (void *)-48, (void *)QuadzillaRaceEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaRaceEvent_OnFinishThunk, (void *)QuadzillaEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)QuadzillaRaceEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)QuadzillaEvent_OnRaceStartThunk, (void *)QuadzillaRaceEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)QuadzillaEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers,
    (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)QuadzillaEvent_Start,
    (void *)QuadzillaRaceEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaRaceEvent_Exit, (void *)QuadzillaEvent_ArenaCenter,
    (void *)QuadzillaRaceEvent_CloseMenus, (void *)QuadzillaRaceEvent_ShowPopup,
    (void *)QuadzillaRaceEvent_Quit, (void *)QuadzillaEvent_Finish, (void *)QuadzillaRaceEvent_End,
    (void *)QuadzillaEvent_Slot79, (void *)QuadzillaRaceEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)QuadzillaEvent_Scored, (void *)QuadzillaRaceEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)QuadzillaRaceEvent_OnFinish, (void *)QuadzillaEvent_OnRaceOver,
    (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8,
    (void *)QuadzillaEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10,
    (void *)QuadzillaEvent_Iface11, (void *)QuadzillaRaceEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)QuadzillaEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)QuadzillaEvent_OnCountdown,
    (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaRaceEvent_OnAirTime,
};
