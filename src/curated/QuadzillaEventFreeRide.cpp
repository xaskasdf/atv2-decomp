/* QuadzillaEventFreeRide.cpp - curated reconstruction of the free ride
 * event (0x33d2b0-0x33d95f; no assert names its TU, the name is ours):
 * FreeRideEvent (curated/quadzilla_event.h), a QuadzillaEvent with no
 * race - the compasses on, the music shuffled again on a practice
 * restart; a lone player's combos (one point a linked stunt) and stunt
 * points (one a thousand) go to the profile at the finish; online the
 * others' results are copied when the event is over. The interface
 * thunks close it. QuadzillaUIObjects.cpp ends before it;
 * BuoyancyModel.cpp follows at 0x33d960.
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_network.h" /* QuadzillaNetwork_CopyResults */
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers_* */
#include "curated/quadzilla_ui_profile.h" /* Profile_AddPoints */
#include "curated/ingame_menus.h"       /* Menu, Menu_Append, MENU_SLOT_* */
#include "curated/jukebox.h"            /* Jukebox (the music) */
#include "curated/psx_audio.h"          /* PSXMusic, MUSIC_* */
#include "curated/psx_render.h"         /* Mem_Delete */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8480 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8490 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b84a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b84b0 (not used) */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define QNET()                  ((QuadzillaNetwork *)GAME()->network)
#define OVERLAYS(e)             ((QuadzillaOverlayManager *)(e)->base.overlays)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)

/* the others' results copied (online; inlined) */
static inline void FreeRideEvent_CopyResults(FreeRideEvent *self)
{
    s32 i;

    for (i = 0; i < RACERS_COUNT(self->base.racers); i++) {
        if (SETTINGS()->padUsed[i] && i != QNET()->player)
            QuadzillaNetwork_CopyResults(QNET(), RACERS_VEHICLES(self->base.racers)[i]);
    }
}

/* 0x0033d2b0 (64 B) */
FreeRideEvent *FreeRideEvent_ctor(FreeRideEvent *self, int active)
{
    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = FREERIDEEVENT_VTABLE;
    self->base.iface.vptr = FREERIDEEVENT_VTABLE2;
    return self;
}

/* 0x0033d2f0 (108 B) */
FreeRideEvent *FreeRideEvent_dtor(FreeRideEvent *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = FREERIDEEVENT_VTABLE;
        self->base.iface.vptr = FREERIDEEVENT_VTABLE2;
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0033d360 (120 B) vtable slot 10: the event's, the tree attached; the
   compasses set up (either way). NULL when either failed */
GameObject *FreeRideEvent_Initialize(FreeRideEvent *self)
{
    int failed = 0;

    if (QuadzillaEvent_Initialize(&self->base) == NULL)
        failed = 1;
    if (!failed && GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(FreeRideEvent *))(self) == 0)
        failed = 1;
    QuadzillaOverlayManager_InitCompasses(OVERLAYS(self));
    if (failed)
        return NULL;
    return &self->base.base;
}

/* 0x0033d3e0 (8 B) vtable slot 59: the event's */
int FreeRideEvent_ReadEventInfo(FreeRideEvent *self, ParameterBlock *pb)
{
    return QuadzillaEvent_ReadEventInfo(&self->base, pb);
}

/* 0x0033d3f0 (344 B) vtable slot 12: the end come (ended, no time left):
   the racers stopped, the results shown (online behind the unplugged
   pad's menu when it is up: blocked, its parent), the others' results
   copied (online); the event's */
int FreeRideEvent_Tick(FreeRideEvent *self, float dt)
{
    RaceOverMenu *summary;
    InGameMenu *padMenu;

    if (self->base.ended && self->base.endTime == 0.0f) {
        QuadzillaRacers_DeactivateAll(self->base.racers);
        summary = OVERLAYS(self)->summary;
        GO_CALL(summary, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(&summary->base, NULL, -1);
        if (SETTINGS()->network) {
            padMenu = OVERLAYS(self)->padMenu;
            if (padMenu->base.base.flags & GOFLAG_ACTIVE) {
                OVERLAYS(self)->summary->base.blocked = 1;
                OVERLAYS(self)->padMenu->base.parent = &OVERLAYS(self)->summary->base;
            }
        }
        self->base.ended = 0;
        if (SETTINGS()->network)
            FreeRideEvent_CopyResults(self);
    }
    return QuadzillaEvent_Tick(&self->base, dt);
}

/* 0x0033d550 (124 B) vtable slot 68: the racers on; the event's; in
   practice an idle music played again (shuffled) */
int FreeRideEvent_Restart(FreeRideEvent *self)
{
    PSXMusic *music;
    int r;

    QuadzillaRacers_ActivateAll(self->base.racers);
    r = QuadzillaEvent_Restart(&self->base);
    if (SETTINGS()->mode == 1 && (music = GAME()->jukebox->music)->mode == MUSIC_IDLE)
        GO_CALL(music, MUSIC_SLOT_PLAY_RANDOM, void (*)(PSXMusic *, s32))(music, 1);
    return r;
}

/* 0x0033d5d0 (124 B) vtable slot 95 (interface slot 12): a landed jump's
   stunts (walked, nothing done) - a lone player earns a point a linked
   stunt past the first; the event's */
int FreeRideEvent_OnStuntsEnd(FreeRideEvent *self, float multiplier, void *rec, s32 landed)
{
    u8 *stunt;

    if (landed != 0) {
        for (stunt = REC_STUNTS(rec); stunt != NULL; stunt = STUNT_NEXT(stunt))
            ;
        if (SETTINGS()->players == 1 && SETTINGS()->profiles[0] != NULL && REC_COMBO(rec) > 1)
            self->base.earned += REC_COMBO(rec) - 1;
    }
    return QuadzillaEvent_OnStuntsEnd(&self->base, rec, landed, multiplier);
}

/* 0x0033d650 (272 B) vtable slot 87 (interface slot 4): the event's;
   online the others' results copied and, with a menu up here, the
   event's menu taken down and the pause menu hidden */
int FreeRideEvent_OnRaceOver(FreeRideEvent *self)
{
    int r;

    r = QuadzillaEvent_OnRaceOver(&self->base);
    if (SETTINGS()->network) {
        FreeRideEvent_CopyResults(self);
        if (QNET()->menu) {
            GO_CALL(EVENT(), EVENT_SLOT_MENU, int (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
                EVENT(), 0, 0, NULL, 0);
            GO_CALL(OVERLAYS(self)->pauseMenu, MENU_SLOT_HIDE, void (*)(Menu *))(
                &OVERLAYS(self)->pauseMenu->base);
        }
    }
    return r;
}

/* 0x0033d760 (176 B) vtable slot 86 (interface slot 3): a lone player's
   stunt points (one a thousand) earned, the earnings given to the
   profile (its quad's); the event's */
int FreeRideEvent_OnFinish(FreeRideEvent *self, struct RaceStatus *status, void *rec)
{
    if (SETTINGS()->players == 1 && SETTINGS()->profiles[0] != NULL) {
        self->base.earned += FTOI(REC_POINTS(rec) / 1000.0f);
        Profile_AddPoints(SETTINGS()->profiles[0], self->base.earned, SETTINGS()->quads[0]);
    }
    return QuadzillaEvent_OnFinish(&self->base, status, rec);
}

/* 0x0033d810 (160 B) vtable slot 75: the card's menu chained to the popups
   when a lone player's profile autosaves (not in practice); the event's */
int FreeRideEvent_ShowPopup(FreeRideEvent *self)
{
    QuadzillaSettings *s = SETTINGS();
    MemoryCardMenu *card;

    if (s->players == 1 && s->profiles[0] != NULL && s->profiles[0]->saved &&
        self->base.overlays != NULL && (card = OVERLAYS(self)->cardMenu) != NULL &&
        s->mode != 1) {
        if (self->base.popup != NULL)
            Menu_Append(&card->base, (Menu *)self->base.popup);
        else
            self->base.popup = &card->base.base;
    }
    return QuadzillaEvent_ShowPopup(&self->base);
}

/* 0x0033d8b0 (124 B) vtable slot 72: a plain exit shows the pending popup
   first (once; then it exits itself) */
void FreeRideEvent_Exit(FreeRideEvent *self, s32 how)
{
    if (how != 0) {
        QuadzillaEvent_Exit(&self->base, how);
        return;
    }
    if (self->base.popupPending != 0) {
        if (GO_CALL(self, EVENT_SLOT_SHOW_POPUP, int (*)(FreeRideEvent *))(self)) {
            self->base.popupPending = 0;
            return;
        }
        self->base.popupPending = 0;
    }
    QuadzillaEvent_Exit(&self->base, how);   /* how (0 here), as the original */
}

/* ---- the interface thunks (this - 0x30) ---- */

#define FREE_RIDE_OF(iface)     ((FreeRideEvent *)((u8 *)(iface) - 0x30))

/* 0x0033d930 (8 B) interface slot 12 */
int FreeRideEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier, void *rec,
                                   s32 landed)
{
    return FreeRideEvent_OnStuntsEnd(FREE_RIDE_OF(iface), multiplier, rec, landed);
}

/* 0x0033d940 (8 B) interface slot 4 */
int FreeRideEvent_OnRaceOverThunk(RaceStatusEventInterface *iface)
{
    return FreeRideEvent_OnRaceOver(FREE_RIDE_OF(iface));
}

/* 0x0033d950 (8 B) interface slot 3 */
int FreeRideEvent_OnFinishThunk(RaceStatusEventInterface *iface, struct RaceStatus *status,
                                void *rec)
{
    return FreeRideEvent_OnFinish(FREE_RIDE_OF(iface), status, rec);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x00446ea0 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00446eb8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446ed0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00446ee0 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x00446f00 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x00446f20 */
static const void *FreeRideEvent_typeinfo_bases[] = {        /* 0x00446f30 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *FreeRideEvent_typeinfo[2] = { "FreeRideEvent", FreeRideEvent_typeinfo_bases };       /* 0x00446f58 */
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
void *FreeRideEvent_vtable[] = {              /* 0x00460ad0 */
    (void *)FreeRideEvent_typeinfo, 0, (void *)FreeRideEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)FreeRideEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)FreeRideEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
