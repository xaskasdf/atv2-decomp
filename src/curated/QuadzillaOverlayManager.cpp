/* QuadzillaOverlayManager.cpp - curated reconstruction of TU
 * "QuadzillaOverlayManager.cpp" (0x2ebc40-0x2efd2f, its name at 0x43ba50):
 * QuadzillaOverlayManager (curated/quadzilla_overlay_manager.h), the
 * event's overlays and in-game menus - "ui\ingame\Overlays\Overlays.pb"'s
 * overlay set for the event's kind and screen layout read, its groups'
 * overlays made ("OverlayObject-<n>": the display overlays, the
 * speedometer, the countdown, the info and stunt texts, the radar, the lap
 * times, the signs, the pad diagram, the compass, the position tree, the
 * hill markers), placed and justified; the menus made and hung on the
 * world; the overlays hidden and shown again around the menus, by kind,
 * rebuilt on Reload, drawn last over the whole screen. Its OverlaySet and
 * a ContainerList<MenuItem *> copy close the TU.
 * QuadzillaOverlays.cpp ends before it; RainbowPS2Snd.cpp follows (its
 * helpers from 0x2efd30).
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/quadzilla_overlay_manager.h"
#include "curated/quadzilla_overlays.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers */
#include "curated/ingame_menus.h"       /* the menus, MenuItem */
#include "curated/text_overlay.h"       /* ScreenText, ScreenObject, STEXT_SLOT_* */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/sound_emitters.h"     /* ResponseEmitter_*, SoundEmitterParams */
#include "curated/psx_audio.h"          /* PSXSoundGroup_DestroySound */
#include "curated/memory_pool.h"        /* Mem_Calloc, Mem_Check */
#include "curated/soultree.h"           /* SoultreeNode, ST_SLOT_* */
#include "curated/camera.h"             /* Camera (its viewport) */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, stricmp, g_renderer */
#include "curated/vu0.h"
#include "curated/v4.h"

/* PSXRenderTarget.cpp's viewport tweak (only what is used) */
typedef struct PSXViewportChangeTweak {
    PSXRenderQueueTweak base;       /* +0x0 */
} PSXViewportChangeTweak;

typedef struct ViewportState {
    s32         rect[4];            /* +0x00 x, y, width, height */
    float       field_10;           /* +0x10 */
    float       field_14;           /* +0x14 */
} ViewportState;

extern PSXViewportChangeTweak *PSXViewportChangeTweak_ctor(PSXViewportChangeTweak *self); /* 0x00158760 */
extern void  PSXViewportChangeTweak_Build(PSXViewportChangeTweak *self, s32 *rect,
                                          ViewportState *save, s32 clearZ);     /* 0x00158800 */
extern NamedTable *DynamicStringTable_ctor(NamedTable *self);                   /* 0x001ae6f0 */
extern int   GameObject_RenderPre3D(GameObject *self);                          /* 0x001062e0 */
extern int   GameObject_Render3D(GameObject *self);                             /* 0x00106370 */
extern ContainerList *ContainerList_GameObject_ctor(ContainerList *self);       /* 0x001a2400 */
extern int   ContainerList_GameObject_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x001a2430 */
extern int   ContainerList_GameObject_Add(ContainerList *self, GameObject *item); /* 0x001a24b0 */
extern GameObject *ContainerList_GameObject_Get(ContainerList *self, s32 i);    /* 0x001a2530 */
extern void  ContainerList_GameObject_Clear(ContainerList *self);               /* 0x001a2550 */
extern int   PtrList_Remove(struct PtrList *list, void *item);                  /* 0x001eb930 */
extern s32   g_resPackMounted;                  /* 0x004a97c8 a .res pack streams */
extern char  g_overlaysDir[];                   /* 0x00405bf0 "ui\ingame\Overlays\" */
extern char  g_trackPath[];                     /* 0x00406360 "tracks\<track>\" */

QuadzillaEvent *g_overlayEvent;                 /* 0x004a95e0 the event the overlays show */

static const char kFile[] = "QuadzillaOverlayManager.cpp";
static const char kListFile[] = "ContainerList.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define MENU_HIDE_TREE(m)       GO_CALL(m, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))( \
                                    (GameObject *)(m))
#define ST_CALL(n, slot)        VIRTUAL_CALL(((SoultreeNode *)(n)), vptr, (slot), void (*)(SoultreeNode *))( \
                                    (SoultreeNode *)(n))
#define NT_RELEASE(t)           VIRTUAL_CALL((t), vtbl, 0x10, void (*)(NamedTable *))(t)
#define NT_ADD(t, name, o)      VIRTUAL_CALL((t), vtbl, 0x24, void (*)(NamedTable *, const char *, void *))( \
                                    t, name, o)
/* a PSXRenderQueueTweak's (vptr at +0) */
#define TWEAK_CALL(t, slot, T)  VIRTUAL_CALL_AT(0, (slot), T)
#define TWEAK_SLOT_DTOR         0x08    /* (short flag) */
#define TWEAK_SLOT_SET_NAME     0x0c    /* (const char *) */
#define RENDERER_FILL_RECT(r)   VIRTUAL_CALL(g_renderer, vtbl50, 0x30, void (*)(Renderer *, s32 *, s32))(  g_renderer, r, 0)
#define OVL(o)                  ((QuadzillaOverlay *)(o))
/* an objective event's (QuadzillaObjectives.cpp, not yet curated): +0x1cc's +0x30 */
#define EVENT_OBJECTIVE_DONE(e) (*(s32 *)((u8 *)*(void **)((u8 *)(e) + 0x1cc) + 0x30))
#define BEHIND_COLOR            0xff1ed71e      /* in front or level */
#define AHEAD_COLOR             0xffc83c3c      /* behind the leader */

/* the vector header (static initializer 0x004501f0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a95a0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a95b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a95c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a95d0 (not used) */

/* the player an overlay is for: online this console's (inlined) */
static inline s32 Overlay_Player(s32 i)
{
    return SETTINGS()->network ? SETTINGS()->local.id : i;
}

/* 0x002ebc40 (440 B) empty: the hidden list, the place texts' list, the
   fill rect a three-view screen clears */
GameObject *QuadzillaOverlayManager_ctor(GameObject *volatile obj, int active)
{

    GameObject_ctor(&((QuadzillaOverlayManager *)obj)->base, active);
    ((QuadzillaOverlayManager *)obj)->base.vptr = OVERLAYMANAGER_VTABLE;
    ContainerList_GameObject_ctor(&((QuadzillaOverlayManager *)obj)->hidden);
    ContainerList_PlaceText_ctor(&((QuadzillaOverlayManager *)obj)->places);
    ContainerList_PlaceText_Init(&((QuadzillaOverlayManager *)obj)->places, 1, 0x10);
    QuadzillaOverlayManager_ClearSlots(((QuadzillaOverlayManager *)obj));
    ((QuadzillaOverlayManager *)obj)->pauseMenu = NULL;
    ((QuadzillaOverlayManager *)obj)->objectiveMenu = NULL;
    ((QuadzillaOverlayManager *)obj)->overlayMenu = NULL;
    ((QuadzillaOverlayManager *)obj)->padMenu = NULL;
    ((QuadzillaOverlayManager *)obj)->summary = NULL;
    ((QuadzillaOverlayManager *)obj)->continueMenu = NULL;
    ((QuadzillaOverlayManager *)obj)->objectiveResults = NULL;
    ((QuadzillaOverlayManager *)obj)->champStats = NULL;
    ((QuadzillaOverlayManager *)obj)->champResults = NULL;
    ((QuadzillaOverlayManager *)obj)->cardMenu = NULL;
    ((QuadzillaOverlayManager *)obj)->quitPrompt = NULL;
    ((QuadzillaOverlayManager *)obj)->ghostLoad = NULL;
    ((QuadzillaOverlayManager *)obj)->ghostSave = NULL;
    ((QuadzillaOverlayManager *)obj)->famePrompt = NULL;
    ((QuadzillaOverlayManager *)obj)->sounds = NULL;
    ((QuadzillaOverlayManager *)obj)->fillOn = 0;
    ((QuadzillaOverlayManager *)obj)->fillRect[0] = 320;
    ((QuadzillaOverlayManager *)obj)->fillRect[1] = 224;
    ((QuadzillaOverlayManager *)obj)->fillRect[2] = 640;
    ((QuadzillaOverlayManager *)obj)->fillRect[3] = 448;
    ((QuadzillaOverlayManager *)obj)->viewBegin = NULL;
    ((QuadzillaOverlayManager *)obj)->viewEnd = NULL;
    ((QuadzillaOverlayManager *)obj)->reloadPending = 0;
    ContainerList_GameObject_Init(&((QuadzillaOverlayManager *)obj)->hidden, 1, 0x10);
    ((QuadzillaOverlayManager *)obj)->path[0] = '\0';
    ((QuadzillaOverlayManager *)obj)->reloadArg = 0;
    ((QuadzillaOverlayManager *)obj)->textures = NULL;
    ((QuadzillaOverlayManager *)obj)->texts = NULL;
    ((QuadzillaOverlayManager *)obj)->beep = NULL;
    ((QuadzillaOverlayManager *)obj)->go = NULL;
    ((QuadzillaOverlayManager *)obj)->stopSound = NULL;
    ((QuadzillaOverlayManager *)obj)->counters[0] = NULL;
    ((QuadzillaOverlayManager *)obj)->counters[1] = NULL;
    ((QuadzillaOverlayManager *)obj)->counters[2] = NULL;
    ((QuadzillaOverlayManager *)obj)->counters[3] = NULL;
    ((QuadzillaOverlayManager *)obj)->layout = 0;
    ((QuadzillaOverlayManager *)obj)->placeMode = 1;
    ((QuadzillaOverlayManager *)obj)->hasPositionTexts = 1;
    return &((QuadzillaOverlayManager *)obj)->base;
}

/* 0x002ebe00 (1092 B) the view tweaks, the overlays and their table, the
   screen objects and the texts, the menus, the sounds released */
QuadzillaOverlayManager *QuadzillaOverlayManager_dtor(QuadzillaOverlayManager *self, short flag)
{
    NamedTable *t;
    void *o;
    s32 i;

    if (self != NULL) {
        self->base.vptr = OVERLAYMANAGER_VTABLE;
        /* (each tested twice, as the original) */
        if (self->viewBegin != NULL && self->viewBegin != NULL)
            TWEAK_CALL(self->viewBegin, TWEAK_SLOT_DTOR, void (*)(void *, short))(self->viewBegin, 1);
        if (self->viewEnd != NULL && self->viewEnd != NULL)
            TWEAK_CALL(self->viewEnd, TWEAK_SLOT_DTOR, void (*)(void *, short))(self->viewEnd, 1);
        for (i = 0; i < self->set->count; i++)
            Mem_Free(self->groups[i], kFile, 123);
        Mem_Free(self->groups, kFile, 125);
        for (i = 0; t = self->textures, i < t->count; i++)
            ScreenObject_dtor((ScreenObject *)t->entries[i].object, 1);
        NT_RELEASE(t);
        for (i = 0; t = self->texts, i < t->count; i++) {
            o = t->entries[i].object;
            if (o != NULL)
                GO_CALL(o, GO_SLOT_DTOR, void (*)(void *, short))(o, 1);
        }
        NT_RELEASE(t);
        if (self->set != NULL) {
            OverlaySet_dtor(self->set, 1);
            self->set = NULL;
        }
        if (self->sounds != NULL)
            GO_CALL(self->sounds, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->sounds);
        if (self->pauseMenu != NULL)
            GO_CALL(self->pauseMenu, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->pauseMenu);
        if (self->objectiveMenu != NULL)
            GO_CALL(self->objectiveMenu, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->objectiveMenu);
        if (self->overlayMenu != NULL)
            GO_CALL(self->overlayMenu, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->overlayMenu);
        if (self->padMenu != NULL)
            GO_CALL(self->padMenu, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->padMenu);
        if (self->summary != NULL)
            GO_CALL(self->summary, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->summary);
        if (self->champStats != NULL)
            GO_CALL(self->champStats, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->champStats);
        if (self->champResults != NULL)
            GO_CALL(self->champResults, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->champResults);
        if (self->cardMenu != NULL)
            GO_CALL(self->cardMenu, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->cardMenu);
        if (self->famePrompt != NULL)
            GO_CALL(self->famePrompt, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->famePrompt);
        if (self->quitPrompt != NULL)
            GO_CALL(self->quitPrompt, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->quitPrompt);
        if (self->continueMenu != NULL)
            GO_CALL(self->continueMenu, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->continueMenu);
        if (self->objectiveResults != NULL)
            GO_CALL(self->objectiveResults, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->objectiveResults);
        if (self->beep != NULL) {
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, self->beep);
            self->beep = NULL;
        }
        if (self->go != NULL) {
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, self->go);
            self->go = NULL;
        }
        for (i = 0; i < 4; i++) {
            if (self->counters[i] != NULL) {
                PSXSoundGroup_DestroySound(GAME()->sfxGroup, self->counters[i]);
                self->counters[i] = NULL;
            }
        }
        if (self->stopSound != NULL) {
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, self->stopSound);
            self->stopSound = NULL;
        }
        if (self->ghostLoad != NULL)
            GO_CALL(self->ghostLoad, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->ghostLoad);
        if (self->ghostSave != NULL)
            GO_CALL(self->ghostSave, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->ghostSave);
        if (&self->places != NULL)
            Mem_FreeUntagged(self->places.items);
        if (&self->hidden != NULL)
            Mem_FreeUntagged(self->hidden.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ec250 (180 B) no overlays, no set, every player's slot empty; the
   place texts' list emptied */
void QuadzillaOverlayManager_ClearSlots(QuadzillaOverlayManager *self)
{
    s32 i;

    self->groups = NULL;
    self->set = NULL;
    for (i = 0; i < 4; i++) {
        self->lapTexts[i] = NULL;
        self->positionTexts[i] = NULL;
        self->scoreTexts[i] = NULL;
        self->targetTexts[i] = NULL;
        self->targetTotalTexts[i] = NULL;
        self->foundTexts[i] = NULL;
        self->leftTexts[i] = NULL;
        self->field_1d4[i] = NULL;
        self->field_1e4[i] = NULL;
        self->comboTexts[i] = NULL;
        self->hillScoreTexts[i] = NULL;
        self->bestLapTexts[i] = NULL;
        self->tricks[i] = NULL;
        self->arrows[i] = NULL;
        self->offCourseTexts[i] = NULL;
        self->tagItTexts[i] = NULL;
        self->lapTimes[i] = NULL;
        self->respawnTexts[i] = NULL;
        self->comboTotalTexts[i] = NULL;
        self->signs[i] = NULL;
        self->speedometers[i] = NULL;
        self->compasses[i] = NULL;
        self->hillCapturedTexts[i] = NULL;
        self->hillHuds[i] = NULL;
        self->nextGroupTexts[i] = NULL;
        self->behindTexts[i] = NULL;
        self->placeTexts[i] = NULL;
    }
    self->infoText = NULL;
    self->gps = NULL;
    self->countdown = NULL;
    self->positionTree = NULL;
    self->controller = NULL;
    self->team1ScoreText = NULL;
    self->team2ScoreText = NULL;
    ContainerList_PlaceText_Clear(&self->places);
}

/* 0x002ec310 (3680 B) the event's overlays ("ui\ingame\Overlays\
   Overlays.pb": its set made, placed, children) and its menus - the pause
   menu by event kind, the overlay, pad-lost, race-over ("Championship..."
   in a championship; the hill, tag, hockey, treasure and freestyle
   events' own), continue, card, name entry and prompt menus, the
   championship's stats and results chained after the race over, a
   practice profile's ghost menus - hidden, hung on the world; the menu
   sounds, the view tweaks; the players' heading arrows. self */
GameObject *QuadzillaOverlayManager_Init(QuadzillaOverlayManager *self, QuadzillaEvent *event)
{
    QuadzillaSettings *s;
    void *p;
    ParameterBlock pb;
    char menuName[0x110];
    SoundEmitterParams params;                  /* not set (as the original) */
    s32 i;
    GameObject *world;
    QuadzillaVehicle *v;

    ParameterBlock_ctor(&pb);
    self->event = event;
    g_overlayEvent = event;
    self->layout = self->event->layout;
    p = Mem_New(0x28, kFile, 249);
    if (p != NULL)
        p = (__typeof__(p))DynamicStringTable_ctor((NamedTable *)p);
    self->textures = (__typeof__(self->textures))p;
    p = Mem_New(0x28, kFile, 250);
    if (p != NULL)
        p = (__typeof__(p))DynamicStringTable_ctor((NamedTable *)p);
    self->texts = (__typeof__(self->texts))p;
    snprintf(self->path, 0x104, "%sOverlays.pb", g_overlaysDir);
    ParameterBlock_Open(&pb, self->path, 0);
    QuadzillaOverlayManager_ReadSet(self, &pb, QuadzillaOverlayManager_SetType(self));
    QuadzillaOverlayManager_Create(self, &pb);
    QuadzillaOverlayManager_Place(self, &pb);
    QuadzillaOverlayManager_AddChildren(self);
    QuadzillaOverlayManager_UpdatePlaceMode(self);
    if (SETTINGS()->keepResults)
        strcpy(menuName, "ChampionshipRaceOver Menu");
    else
        strcpy(menuName, "RaceOver Menu");

/* (the original passes the ctors 1, the active flag Menu_ctor's
   GameObject_ctor takes) */
#define NEW_MENU(T, size, line, name) \
    (p = Mem_New(size, kFile, line), \
     p = (p != NULL) ? (__typeof__(p))T##_ctor((T *)p, 1) : p, T##_Load((T *)p, name, self->event->layout, &pb))
    switch (SETTINGS()->eventType) {
    case EVENT_OBJECTIVE:
        self->objectiveMenu = NEW_MENU(StuntObjectiveMenu, 0x170, 278, "Objectives Menu");
        self->objectiveResults = NEW_MENU(RaceOverMenu, 0x180, 279, "Objective Results Menu");
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 280, "Main Menu");
        Menu_Link(&self->objectiveResults->base, &self->objectiveMenu->base);
        self->objectiveResults->nextPage = 5;
        break;
    case EVENT_TREASURE_HUNT:
        strcpy(menuName, "TreasureOver Menu");
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 286, "Main Menu");
        break;
    case EVENT_KING_OF_THE_HILL:
        strcpy(menuName, "HillKingOver Menu");
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 290, "Main Menu");
        break;
    case EVENT_FREE_RIDE:
        strcpy(menuName, "ClassicFreeStyleOver Menu");
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 294, "Main Menu");
        break;
    case EVENT_TAG:
        strcpy(menuName, "TagOver Menu");
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 298, "Main Menu");
        break;
    case EVENT_HOCKEY:
        strcpy(menuName, "HockeyOver Menu");
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 302, "Main Menu");
        break;
    case EVENT_TRAINING:
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 305, "Training Menu");
        break;
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        if (SETTINGS()->editing != 0)
            self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 310, "Waypoint Pause Menu");
        else
            self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 312, "Main Menu");
        break;
    default:
        self->pauseMenu = NEW_MENU(InGameMenu, 0x148, 316, "Main Menu");
        break;
    }
    if (SETTINGS()->eventType != EVENT_TRAINING)
        self->overlayMenu = NEW_MENU(OverlayMenu, 0x140, 321, "Overlay Menu");
    self->padMenu = NEW_MENU(InGameMenu, 0x148, 324, "Controller Unplugged Menu");
    self->summary = NEW_MENU(RaceOverMenu, 0x180, 326, menuName);
    if (SETTINGS()->keepResults)
        self->summary->refund = 1;
    self->continueMenu = NEW_MENU(RaceOverMenu, 0x180, 331, "CONTINUE Menu");
    self->cardMenu = NEW_MENU(MemoryCardMenu, 0x168, 333, "Championship Memory Card");
    self->famePrompt = NEW_MENU(PromptMenu, 0x148, 335, "NameEntry Menu");
    self->quitPrompt = NEW_MENU(PromptMenu, 0x148, 337, "Prompt Menu");
    s = SETTINGS();
    if (s->keepResults) {
        if (s->eventType == EVENT_OBJECTIVE) {
            self->champResults = NEW_MENU(RaceOverMenu, 0x180, 341,
                                          "Objective Championship Results Menu");
        } else {
            self->champStats = NEW_MENU(RaceOverMenu, 0x180, 343, "ChampionshipStats Menu");
            Menu_Link(&self->summary->base, &self->champStats->base);
            self->champResults = NEW_MENU(RaceOverMenu, 0x180, 345, "ChampionshipResults Menu");
            Menu_Link(&self->champStats->base, &self->champResults->base);
            self->champStats->byStandings = 1;
            Menu_Link(&self->champResults->base, &self->quitPrompt->base);
        }
    } else {
        if (s->eventType != EVENT_OBJECTIVE)
            Menu_Link(&self->summary->base, &self->continueMenu->base);
    }
#undef NEW_MENU
    /* a practice with a profile: its ghost's menus */
    s = SETTINGS();
    if (s->mode == 2 && (&s->memoryCard)[s->profileSlot] != NULL && s->category != 0xf) {
        p = Mem_New(0x160, kFile, 355);
        if (p != NULL)
            p = (__typeof__(p))GhostMenu_ctor((GhostMenu *)p, 1);
        self->ghostLoad = GhostMenu_Load((GhostMenu *)p,
                                         "GhostLoad Menu", self->event->layout, &pb, 1);
        p = Mem_New(0x160, kFile, 356);
        if (p != NULL)
            p = (__typeof__(p))GhostMenu_ctor((GhostMenu *)p, 1);
        self->ghostSave = GhostMenu_Load((GhostMenu *)p,
                                         "GhostSave Menu", self->event->layout, &pb, 0);
    }
    p = Mem_New(0x220, kFile, 359);
    if (p != NULL)
        p = (__typeof__(p))ResponseEmitter_ctor((ResponseEmitter *)p, GAME()->base.base.sound, event->soundGroup, 6, 1, 1);
    self->sounds = (__typeof__(self->sounds))p;
    ResponseEmitter_Setup(self->sounds, &params, &s_origin, &s_origin, 2, 0, 1, 20.0f, 100.0f);
    ResponseEmitter_LoadFile(self->sounds, "menu.aud", "MENU", -1);
    if (self->pauseMenu != NULL)
        MENU_HIDE_TREE(self->pauseMenu);
    if (self->overlayMenu != NULL)
        MENU_HIDE_TREE(self->overlayMenu);
    if (self->padMenu != NULL)
        MENU_HIDE_TREE(self->padMenu);
    if (self->objectiveMenu != NULL)
        MENU_HIDE_TREE(self->objectiveMenu);
    if (self->cardMenu != NULL)
        MENU_HIDE_TREE(self->cardMenu);
    if (self->famePrompt != NULL)
        MENU_HIDE_TREE(self->famePrompt);
    if (self->summary != NULL)
        MENU_HIDE_TREE(self->summary);
    if (self->continueMenu != NULL)
        MENU_HIDE_TREE(self->continueMenu);
    if (self->objectiveResults != NULL)
        MENU_HIDE_TREE(self->objectiveResults);
    if (self->champStats != NULL)
        MENU_HIDE_TREE(self->champStats);
    if (self->champResults != NULL)
        MENU_HIDE_TREE(self->champResults);
    if (self->quitPrompt != NULL)
        MENU_HIDE_TREE(self->quitPrompt);
    if (self->ghostLoad != NULL)
        MENU_HIDE_TREE(self->ghostLoad);
    if (self->ghostSave != NULL)
        MENU_HIDE_TREE(self->ghostSave);
    p = Mem_New(0xc, kFile, 384);
    if (p != NULL)
        p = (__typeof__(p))PSXViewportChangeTweak_ctor((PSXViewportChangeTweak *)p);
    self->viewBegin = (__typeof__(self->viewBegin))p;
    TWEAK_CALL(self->viewBegin, TWEAK_SLOT_SET_NAME, void (*)(void *, const char *))(
        self->viewBegin, "ViewBegin");
    p = Mem_New(0xc, kFile, 386);
    if (p != NULL)
        p = (__typeof__(p))PSXViewportChangeTweak_ctor((PSXViewportChangeTweak *)p);
    self->viewEnd = (__typeof__(self->viewEnd))p;
    TWEAK_CALL(self->viewEnd, TWEAK_SLOT_SET_NAME, void (*)(void *, const char *))(
        self->viewEnd, "ViewEnd");
#define HANG(m) if ((m) != NULL) GameObject_AddChild((GAME()->base.base.world), (GameObject *)(m), 0xffffffff)
    HANG(self->pauseMenu);
    HANG(self->overlayMenu);
    HANG(self->padMenu);
    HANG(self->objectiveMenu);
    HANG(self->summary);
    HANG(self->champStats);
    HANG(self->champResults);
    HANG(self->cardMenu);
    HANG(self->famePrompt);
    HANG(self->quitPrompt);
    HANG(self->continueMenu);
    HANG(self->objectiveResults);
    HANG(self->ghostLoad);
    HANG(self->ghostSave);
#undef HANG
    for (i = 0; i < SETTINGS()->players; i++) {
        v = RACERS_VEHICLES(self->event->racers)[i];
        if (v != NULL)
            self->arrows[i] = v->arrow;
    }
    ParameterBlock_dtor(&pb, -1);
    return &self->base;
}

/* a set type's name (else 0), as a chain of compares (inlined in ReadSet) */
static inline s32 OverlaySet_TypeOfName(const char *type)
{
    if (stricmp(type, "Race") == 0)
        return 0;
    if (stricmp(type, "Stunt") == 0)
        return 1;
    if (stricmp(type, "ComboMambo") == 0)
        return 2;
    if (stricmp(type, "CherryPick") == 0)
        return 3;
    if (stricmp(type, "TreasureHunt") == 0)
        return 4;
    if (stricmp(type, "KingOfTheHill") == 0)
        return 5;
    if (stricmp(type, "Tag") == 0)
        return 6;
    if (stricmp(type, "Hockey") == 0)
        return 7;
    if (stricmp(type, "Training") == 0)
        return 8;
    if (stricmp(type, "Waypoint") == 0)
        return 9;
    if (stricmp(type, "Enduro") == 0)
        return 10;
    return 0;
}

/* 0x002ed170 (1132 B) "OverlaySets": the first "OverlaySet<n>" of type
   made the set, named for the screen layout ("<set>-ScreenLayout-...")
   with its group count; the layout's fill set */
void QuadzillaOverlayManager_ReadSet(QuadzillaOverlayManager *self, ParameterBlock *pb, s32 type)
{
    char section[0x110];
    char name[0x110];
    char key[0x104];
    s32 sets;
    s32 count;
    s32 i;
    s32 t;
    void *p;

    if (ParameterBlock_SelectSection(pb, "OverlaySets")) {
        ParameterBlock_GetInt(pb, "NumOverlaySets", 0, &sets);
        for (i = 0; i < sets; i++) {
            snprintf(section, 0x104, "OverlaySet%d", i + 1);
            if (!ParameterBlock_SelectSection(pb, section))
                continue;
            ParameterBlock_GetString(pb, "Type", "", name, 0x28);
            t = OverlaySet_TypeOfName(name);
            if (type != t)
                continue;
            switch (self->layout) {
            case 0:
                snprintf(section, 0x104, "%s-ScreenLayout-1Player", section);
                strcpy(key, "NumOverlays-ScreenLayout-1Player");
                break;
            case 1:
                snprintf(section, 0x104, "%s-ScreenLayout-2Player-Horiz", section);
                strcpy(key, "NumOverlays-ScreenLayout-2Player-Horiz");
                break;
            case 2:
                snprintf(section, 0x104, "%s-ScreenLayout-2Player-Vertical", section);
                strcpy(key, "NumOverlays-ScreenLayout-2Player-Vertical");
                break;
            case 3:
                snprintf(section, 0x104, "%s-ScreenLayout-3Player", section);
                strcpy(key, "NumOverlays-ScreenLayout-3Player");
                break;
            case 4:
                snprintf(section, 0x104, "%s-ScreenLayout-4Player", section);
                strcpy(key, "NumOverlays-ScreenLayout-4Player");
                break;
            default:
                snprintf(section, 0x104, "%s-ScreenLayout-1Player", section);
                strcpy(key, "NumOverlays-ScreenLayout-1Player");
                break;
            }
            ParameterBlock_GetInt(pb, key, 0, &count);
            p = Mem_New(0x8c, kFile, 527);
            if (p != NULL)
                p = (__typeof__(p))OverlaySet_ctor((OverlaySet *)p, (u8)count, t);
            self->set = (__typeof__(self->set))p;
            OverlaySet_SetName(self->set, section);
            break;
        }
    }
    QuadzillaOverlayManager_SetLayout(self, -1);
}

/* 0x002ed5e0 (804 B) each group's overlays placed ("<set>-Overlay<k>"'s
   "Overlay<i>"; an info text's lines each), their texts justified first
   ("AlterJustification": "Overlay<i>Text<j>Justification"); the lap times
   hidden */
void QuadzillaOverlayManager_Place(QuadzillaOverlayManager *self, ParameterBlock *pb)
{
    QuadzillaOverlay *o;
    MenuItem *item;
    char section[0x80];
    char key[0x110];
    float xy[2];
    s32 alter;
    char c[4];
    s32 i;
    s32 j;
    s32 k;

    for (k = 0; k < self->set->count; k++) {
        snprintf(section, 0x80, "%s-Overlay%d", self->set->name, k + 1);
        ParameterBlock_SelectSection(pb, section);
        for (i = 0; i < self->set->sizes[k]; i++) {
            o = OVL(self->groups[k][i]);
            if (o == NULL || o->kind == OVK_HILL_HUD)
                continue;
            switch (o->kind) {
            case OVK_INFO_TEXT:
                for (; i < self->set->sizes[k]; i++) {
                    snprintf(key, 0x104, "Overlay%d", i + 1);
                    ParameterBlock_GetFloats(pb, key, xy, 2);
                    QuadzillaInfoText_SetPos((QuadzillaInfoText *)self->groups[k][0], i, (s32)xy[0],
                                             (s32)xy[1]);
                }
                continue;
                break;
            }
            ParameterBlock_GetInt(pb, "AlterJustification", 0, &alter);
            if (alter != 0) {
                for (j = 0; j < OVL(self->groups[k][i])->parts->textCount; j++) {
                    snprintf(key, 0x104, "Overlay%dText%dJustification", i + 1, j + 1);
                    if (ParameterBlock_GetText(pb, key, c, 2)) {
                        GO_CALL((OVL(self->groups[k][i])->parts->texts[j])->text, STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(
                            (OVL(self->groups[k][i])->parts->texts[j])->text, QuadzillaUI_Justification(c[0]));
                    }
                }
            }
            snprintf(key, 0x104, "Overlay%d", i + 1);
            ParameterBlock_GetFloats(pb, key, xy, 2);
            o = OVL(self->groups[k][i]);
            GO_CALL(o, OVERLAY_SLOT_PLACE, void (*)(QuadzillaOverlay *, s32, s32))(o, (s32)xy[0],
                                                                                 (s32)xy[1]);
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->lapTimes[i] != NULL)
            QuadzillaLapTimeHistoryOverlay_Hide(self->lapTimes[i]);
    }
}

/* 0x002ed910 (516 B) the compasses: free ride's off with one racer;
   an objective's on while its targets aren't done (off when done with
   one racer), its cherries added */
void QuadzillaOverlayManager_InitCompasses(QuadzillaOverlayManager *self)
{
    s32 k;
    s32 i;
    s32 done;
    GameObject *c;
    QuadzillaEvent *event;

    for (k = 0; k < self->set->count; k++) {
        for (i = 0; i < self->set->sizes[k]; i++) {
            if (self->groups[k][i] == NULL)
                continue;
            switch (OVL(self->groups[k][i])->kind) {
            case OVK_COMPASS:
                switch (SETTINGS()->eventType) {
                case EVENT_OBJECTIVE:
                    c = (GameObject *)self->compasses[i];
                    event = self->event;
                    if (c != NULL) {
                        done = EVENT_OBJECTIVE_DONE(event);
                        switch (done) {
                        case 2:
                        case 1:
                            if (RACERS_COUNT(g_overlayEvent->racers) == 1)
                                GO_CALL(c, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(c);
                            break;
                        case 0:
                            GO_CALL(c, GO_SLOT_ACTIVATE, void (*)(GameObject *))(c);
                            break;
                        }
                        QuadzillaCompass_AddCherries((QuadzillaCompass *)(GameObject *)self->compasses[i], event);
                    }
                    break;
                case EVENT_FREE_RIDE:
                    c = (GameObject *)self->compasses[i];
                    if (c != NULL) {
                        if (!(RACERS_COUNT(g_overlayEvent->racers) != 1))
                            GO_CALL(c, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(c);
                        else
                            GO_CALL(c, GO_SLOT_ACTIVATE, void (*)(GameObject *))(c);
                    }
                    break;
                }
            }
        }
    }
}

/* 0x002edb20 (72 B) vtable slot 14: with the last view only */
int QuadzillaOverlayManager_PrepareGeom(QuadzillaOverlayManager *self)
{
    if (GAME()->base.base.curCamera != GAME()->base.base.cameraCount - 1)
        return 1;
    return GameObject_PrepareGeom(&self->base);
}

/* 0x002edb70 (332 B) vtable slot 15: three views' empty quarter cleared;
   a Reload due: the overlays rebuilt from the file ("Overlays" resources);
   with the last view, the children's */
int QuadzillaOverlayManager_RenderPre3D(QuadzillaOverlayManager *self)
{
    ParameterBlock pb;

    if (self->fillOn != 0)
        RENDERER_FILL_RECT(self->fillRect);
    if (self->reloadPending != 0) {
        ResourcePack_Open("Overlays", 0, 0, 0, 0, 0, 0);
        ParameterBlock_ctor(&pb);
        QuadzillaOverlayManager_Free(self);
        ParameterBlock_Open(&pb, self->path, 0);
        QuadzillaOverlayManager_ReadSet(self, &pb, QuadzillaOverlayManager_SetType(self));
        QuadzillaOverlayManager_Create(self, &pb);
        QuadzillaOverlayManager_Place(self, &pb);
        QuadzillaOverlayManager_InitCompasses(self);
        QuadzillaOverlayManager_UpdatePlaceMode(self);
        if (self->overlayMenu != NULL)
            OverlayMenu_UpdateSelectors(self->overlayMenu);
        QuadzillaOverlayManager_AddChildren(self);
        self->reloadPending = 0;
        ResourcePack_Close("Overlays", 0, 0, 0);
        ParameterBlock_dtor(&pb, -1);
    }
    if (GAME()->base.base.curCamera != GAME()->base.base.cameraCount - 1)
        return 1;
    return GameObject_RenderPre3D(&self->base);
}

/* 0x002edcc0 (356 B) vtable slot 16: the children (the behind texts
   coloured) - split: with the last view, over the whole screen and the
   view put back after */
int QuadzillaOverlayManager_Render3D(QuadzillaOverlayManager *self)
{
    static s32 s_lastFrame = -1;                /* 0x004a95e8 (guard gp-0x798c; not used) */
    ViewportState full;

    (void)s_lastFrame;
    if (GAME()->base.base.cameraCount < 2) {
        GameObject_Render3D(&self->base);
        QuadzillaOverlayManager_ColorBehind(self);
        return 1;
    }
    if (GAME()->base.base.curCamera != GAME()->base.base.cameraCount - 1)
        return 1;
    {
        Camera *cam;
        ViewportState saved;

        cam = g_renderer->camera;
        full.rect[0] = cam->vpX;
        full.rect[1] = cam->vpY;
        full.rect[2] = (s32)cam->vpW;
        full.rect[3] = (s32)cam->vpH;
        full.field_10 = cam->vpMinZ;
        full.field_14 = cam->vpMaxZ;
        saved.rect[0] = full.rect[0];
        saved.rect[1] = full.rect[1];
        saved.rect[2] = full.rect[2];
        saved.rect[3] = full.rect[3];
        saved.field_10 = full.field_10;
        saved.field_14 = full.field_14;
        full.rect[0] = 0;
        full.rect[1] = 0;
        full.rect[2] = 640;
        full.rect[3] = 448;
        PSXViewportChangeTweak_Build(self->viewBegin, full.rect, &saved, 0);
        PSXRenderQueueTweak_Submit(&self->viewBegin->base);
        GameObject_Render3D(&self->base);
        QuadzillaOverlayManager_ColorBehind(self);
        PSXViewportChangeTweak_Build(self->viewEnd, saved.rect, &full, 0);
        PSXRenderQueueTweak_Submit(&self->viewEnd->base);
    }
    return 1;
}

/* 0x002ede30 (208 B) a player's behind text in its colour: ahead of the
   leader's time (or level) or behind it */
void QuadzillaOverlayManager_ColorBehind(QuadzillaOverlayManager *self)
{
    MenuItem *item;
    RaceRecord *rec;
    s32 i;

    for (i = 0; i < 4; i++) {
        item = self->behindTexts[i];
        if (item == NULL)
            continue;
        rec = (RaceRecord *)RACERS_VEHICLES(g_overlayEvent->racers)[OVL(item->owner)->player]
                  ->base.base.driver;
        if (rec->behind <= 0.0f)
            GO_CALL(item->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(item->text,
                                                                                  BEHIND_COLOR);
        else
            GO_CALL(item->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(item->text,
                                                                                  AHEAD_COLOR);
    }
}

/* 0x002edf00 (4180 B) "OverlayObjects": each group of the set made from
   its "<set>-Overlay<k>" ("NumOverlay" of its "OverlayObject-<n>"'s
   "Type"), the manager's slots set for the ones the events reach; the
   editor's "wped_OL" resources open meanwhile. 1 */
int QuadzillaOverlayManager_Create(QuadzillaOverlayManager *self, ParameterBlock *pb)
{
    QuadzillaEvent *event;
    GameObject *o;
    char section[0x110];
    char objSection[0x80];
    char type[0x110];
    char texture[0x110];
    char marker[0x100];
    s32 markers;
    s32 object;
    s32 objects;
    s32 kind;
    s32 count;
    s32 i;
    s32 player;
    s32 k;
    void *p;

    objects = 0;
    if (SETTINGS()->editing != 0)
        ResourcePack_Open("wped_OL", 0x200, 0, 0, 0, 0, 0);
    ParameterBlock_SelectSection(pb, "OverlayObjects");
    ParameterBlock_GetInt(pb, "NumOverlayObjects", 0, &objects);
    self->groups = (GameObject ***)Mem_Calloc(self->set->count, 4, kFile, 799);
    for (k = 0; k < self->set->count; k++) {
        snprintf(section, 0x104, "%s-Overlay%d", self->set->name, k + 1);
        if (!ParameterBlock_SelectSection(pb, section))
            continue;
        ParameterBlock_GetInt(pb, "NumOverlay", 0, &self->set->sizes[k]);
        ParameterBlock_GetInt(pb, "OverlayObject", 0, &object);
        if (object < 0 || objects < object)
            object = 0;
        snprintf(objSection, 0x104, "OverlayObject-%d", object);
        ParameterBlock_SelectSection(pb, objSection);
        ParameterBlock_GetString(pb, "Type", "", type, 0x104);
        if (stricmp(type, "Display") == 0) {
            kind = 0;
        } else if (stricmp(type, "SpeedoFull") == 0) {
            kind = 1;
        } else if (stricmp(type, "Countdown") == 0) {
            kind = 2;
        } else if (stricmp(type, "Infotext") == 0) {
            kind = 3;
        } else if (stricmp(type, "StuntText") == 0) {
            kind = 4;
        } else if (stricmp(type, "Radar") == 0) {
            kind = 5;
        } else if (stricmp(type, "LapHistory") == 0) {
            kind = 6;
        } else if (stricmp(type, "Signage") == 0) {
            kind = 7;
        } else if (stricmp(type, "Controller") == 0) {
            kind = 8;
        } else if (stricmp(type, "Compass") == 0) {
            kind = 9;
        } else if (stricmp(type, "CheesyGPS") == 0) {
            kind = 10;
        } else if (stricmp(type, "KingOfTheHillHud") == 0) {
            kind = 12;
        } else if (stricmp(type, "PositionTree") == 0) {
            kind = 11;
        } else if (stricmp(type, "WayPointMenuFull") == 0) {
            kind = 13;
        } else if (stricmp(type, "WayPointMenuHidden") == 0) {
            kind = 14;
        } else if (stricmp(type, "PositionNumber") == 0) {
            kind = 15;
        }
        self->groups[k] = (GameObject **)Mem_Calloc(self->set->sizes[k], 4, kFile, 858);
        event = self->event;
        switch (kind) {
        case OVK_DISPLAY:
        case OVK_WAYPOINT_FULL:
        case OVK_WAYPOINT_HIDDEN:
        case OVK_POSITION_NUMBER:
            /* one racer (or a one-player free ride) has no position */
            if (!(kind == OVK_POSITION_NUMBER &&
                  (RACERS_COUNT(g_overlayEvent->racers) == 1 ||
                   (SETTINGS()->eventType == EVENT_FREE_RIDE && SETTINGS()->mode == 1)))) {
                for (i = 0; i < self->set->sizes[k]; i++) {
                    player = Overlay_Player(i);
                    p = Mem_New(0x60, kFile, 869);
                    if (p != NULL)
                        p = QuadzillaDisplayOverlay_ctor((QuadzillaDisplayOverlay *)p, &self->base, 1);
                    o = (GameObject *)QuadzillaDisplayOverlay_Load((QuadzillaDisplayOverlay *)p, pb, section, player);
                    self->groups[k][i] = o;
                    OVL(self->groups[k][i])->kind = kind;
                }
            } else {
                self->set->sizes[k] = 0;
            }
            break;
        case OVK_SPEEDOMETER:
            for (i = 0; i < self->set->sizes[k]; i++) {
                player = Overlay_Player(i);
                p = Mem_New(0x90, kFile, 880);
                if (p != NULL)
                    p = QuadzillaSpeedometerOverlay_ctor((QuadzillaSpeedometerOverlay *)p, &self->base, 1);
                o = (GameObject *)QuadzillaSpeedometerOverlay_Load((QuadzillaSpeedometerOverlay *)p, pb, section, player);
                self->groups[k][i] = o;
                self->speedometers[i] = (QuadzillaSpeedometerOverlay *)self->groups[k][i];
            }
            break;
        case OVK_COUNTDOWN:
            for (i = 0; i < self->set->sizes[k]; i++) {
                p = Mem_New(0x70, kFile, 888);
                if (p != NULL)
                    p = QuadzillaCountdownOverlay_ctor((QuadzillaCountdownOverlay *)p, &self->base, 0);
                o = (GameObject *)QuadzillaCountdownOverlay_Load((QuadzillaCountdownOverlay *)p, pb, section);
                self->groups[k][i] = o;
                self->countdown = (QuadzillaCountdownOverlay *)self->groups[k][i];
            }
            break;
        case OVK_INFO_TEXT:
            count = (SETTINGS()->eventType == EVENT_HOCKEY) ? 1 : self->event->players;
            p = Mem_New(0xb0, kFile, 894);
            if (p != NULL)
                p = QuadzillaInfoText_ctor((QuadzillaInfoText *)p, &self->base, 1);
            o = (GameObject *)QuadzillaInfoText_Load((QuadzillaInfoText *)p, pb, section, count);
            self->groups[k][0] = o;
            self->infoText = (QuadzillaInfoText *)self->groups[k][0];
            for (i = 1; i < self->set->sizes[k]; i++)
                self->groups[k][i] = NULL;
            break;
        case OVK_STUNT_TEXT:
            for (i = 0; i < self->set->sizes[k]; i++) {
                player = Overlay_Player(i);
                p = Mem_New(0xf8, kFile, 903);
                if (p != NULL)
                    p = QuadzillaStuntText_ctor((QuadzillaStuntText *)p, &self->base, 1);
                o = (GameObject *)QuadzillaStuntText_Load((QuadzillaStuntText *)p, pb, section, player);
                self->groups[k][i] = o;
                self->tricks[i] = (QuadzillaStuntText *)self->groups[k][i];
            }
            break;
        case OVK_POSITION_TREE:
            if (RACERS_COUNT(g_overlayEvent->racers) >= 2 || g_resPackMounted != 0) {
                for (i = 0; i < self->set->sizes[k]; i++) {
                    p = Mem_New(0x170, kFile, 912);
                    if (p != NULL)
                        p = QuadzillaPositionTree_ctor((QuadzillaPositionTree *)p, &self->base, 1);
                    o = (GameObject *)QuadzillaPositionTree_Load((QuadzillaPositionTree *)p, pb, section, -1);
                    self->groups[k][i] = o;
                    self->positionTree = (QuadzillaPositionTree *)self->groups[k][i];
                }
            } else {
                self->set->sizes[k] = 0;
            }
            break;
        case OVK_RADAR:
            for (i = 0; i < self->set->sizes[k]; i++) {
                if (self->event->radarTexture[0] != '\0') {
                    snprintf(texture, 0x104, "%s%s", g_trackPath, self->event->radarTexture);
                    QuadzillaRadar *obj = (QuadzillaRadar *)Mem_New(0xa0, kFile, 924);
                    if (obj != NULL)
                        obj = (QuadzillaRadar *)QuadzillaRadar_ctor(obj, &self->base, 1);
                    event = self->event;
                    QuadzillaRadar_Load(obj, pb, section, texture, *(const RadarRect *)&event->radarRect,
                                        event->players, event->racers);
                    self->groups[k][i] = (GameObject *)obj;
                } else {
                    self->groups[k][i] = NULL;
                }
            }
            break;
        case OVK_COMPASS:
            marker[0] = 0;
            markers = 0;
            for (i = 0; i < self->set->sizes[k]; i++) {
                /* the targets it points at: an objective's, the hills, the treasures
                   (as many as the scene's triggers); the ball; the next gate */
                switch (SETTINGS()->eventType) {
                case EVENT_SHORT_ENDURO:
                case EVENT_LONG_ENDURO:
                    markers = 1;
                    strcpy(marker, "RadarIcon_Gate");
                    break;
                case EVENT_TAG:
                    markers = 1;
                    strcpy(marker, "RadarIcon_Ball");
                    break;
                case EVENT_TREASURE_HUNT:
                    markers = self->event->scene->base.triggers->count;
                    strcpy(marker, "RadarIcon_Flag");
                    break;
                case EVENT_KING_OF_THE_HILL:
                    markers = self->event->scene->base.triggers->count;
                    strcpy(marker, "RadarIcon_Hill");
                    break;
                case EVENT_OBJECTIVE:
                    markers = self->event->scene->base.triggers->count;
                    strcpy(marker, "RadarIcon_Target");
                    break;
                }
                QuadzillaCompass *obj = (QuadzillaCompass *)Mem_New(0xd0, kFile, 965);
                if (obj != NULL)
                    obj = (QuadzillaCompass *)QuadzillaCompass_ctor(obj, &self->base, 1);
                player = Overlay_Player(i);
                event = self->event;
                QuadzillaCompass_Load(obj,
                                      (event->scene->crowdPresent != 0) ? 360.0f : 600.0f, pb, section, player,
                                      event->players, event->racers, markers, marker);
                self->groups[k][i] = (GameObject *)obj;
                self->compasses[i] = obj;
            }
            break;
        case OVK_LAP_HISTORY:
            for (i = 0; i < self->set->sizes[k]; i++) {
                player = Overlay_Player(i);
                p = Mem_New(0xe0, kFile, 982);
                if (p != NULL)
                    p = QuadzillaLapTimeHistoryOverlay_ctor((QuadzillaLapTimeHistoryOverlay *)p, &self->base, 1);
                o = (GameObject *)QuadzillaLapTimeHistoryOverlay_Load((QuadzillaLapTimeHistoryOverlay *)p, pb, section, player);
                self->groups[k][i] = o;
                self->lapTimes[Overlay_Player(i)] =
                    (QuadzillaLapTimeHistoryOverlay *)self->groups[k][i];
            }
            break;
        case OVK_SIGNAGE:
            for (i = 0; i < self->set->sizes[k]; i++) {
                player = Overlay_Player(i);
                p = Mem_New(0x88, kFile, 991);
                if (p != NULL)
                    p = QuadzillaSignageOverlay_ctor((QuadzillaSignageOverlay *)p, &self->base, 1);
                o = (GameObject *)QuadzillaSignageOverlay_Load((QuadzillaSignageOverlay *)p, pb, section, player);
                self->groups[k][i] = o;
                self->signs[i] = (QuadzillaSignageOverlay *)self->groups[k][i];
            }
            break;
        case OVK_CONTROLLER:
            for (i = 0; i < self->set->sizes[k]; i++) {
                p = Mem_New(0x80, kFile, 1000);
                if (p != NULL)
                    p = QuadzillaControllerOverlay_ctor((QuadzillaControllerOverlay *)p, &self->base, 1);
                o = (GameObject *)QuadzillaControllerOverlay_Load((QuadzillaControllerOverlay *)p, pb, section, i);
                self->groups[k][i] = o;
                self->controller = (QuadzillaControllerOverlay *)self->groups[k][i];
            }
            break;
        case OVK_GPS:
            self->set->sizes[k] = 0;
            self->gps = NULL;
            break;
        case OVK_HILL_HUD:
            for (i = 0; i < self->set->sizes[k]; i++) {
                p = Mem_New(0x180, kFile, 1018);
                if (p != NULL)
                    p = QuadzillaHillScoreHud_ctor((QuadzillaHillScoreHud *)p, &self->base, 1);
                o = (GameObject *)QuadzillaHillScoreHud_Load((QuadzillaHillScoreHud *)p, pb, section, i);
                self->groups[k][i] = o;
                self->hillHuds[i] = (QuadzillaHillScoreHud *)self->groups[k][i];
            }
            break;
        }
    }
    if (SETTINGS()->editing != 0)
        ResourcePack_Close("wped_OL", 0x200, 0, 0);
    return 1;
}

/* 0x002eef60 (16 B) the overlays rebuilt at the next RenderPre3D */
void QuadzillaOverlayManager_Reload(QuadzillaOverlayManager *self, s32 arg)
{
    self->reloadPending = 1;
    self->reloadArg = arg;
}

/* 0x002eef70 (196 B) every overlay a child */
void QuadzillaOverlayManager_AddChildren(QuadzillaOverlayManager *self)
{
    s32 k;
    s32 i;

    for (k = 0; k < self->set->count; k++) {
        for (i = 0; i < self->set->sizes[k]; i++) {
            if (self->groups[k][i] != NULL)
                GameObject_AddChild(&self->base, self->groups[k][i], 0xffffffff);
        }
    }
}

/* 0x002ef040 (304 B) every overlay released, the groups and the set
   freed, the slots cleared, the hidden list emptied */
void QuadzillaOverlayManager_Free(QuadzillaOverlayManager *self)
{
    GameObject *o;
    s32 k;
    s32 i;

    for (k = 0; k < self->set->count; k++) {
        for (i = 0; i < self->set->sizes[k]; i++) {
            Mem_Check();
            o = self->groups[k][i];
            if (o != NULL)
                GO_CALL(o, GO_SLOT_RELEASE, int (*)(GameObject *))(o);
            Mem_Check();
        }
        Mem_Free(self->groups[k], kFile, 1061);
    }
    Mem_Free(self->groups, kFile, 1063);
    if (self->set != NULL) {
        OverlaySet_dtor(self->set, 1);
        self->set = NULL;
    }
    QuadzillaOverlayManager_ClearSlots(self);
    ContainerList_GameObject_Clear(&self->hidden);
}

/* 0x002ef170 (196 B) every overlay refreshed */
void QuadzillaOverlayManager_RefreshAll(QuadzillaOverlayManager *self)
{
    s32 k;
    s32 i;

    for (k = 0; k < self->set->count; k++) {
        for (i = 0; i < self->set->sizes[k]; i++) {
            if (self->groups[k][i] != NULL)
                QuadzillaOverlay_Refresh(OVL(self->groups[k][i]));
        }
    }
}

/* 0x002ef240 (268 B) the groups of kind turned off (and out of the hidden
   list) */
void QuadzillaOverlayManager_ClearMode(QuadzillaOverlayManager *self, s32 kind)
{
    GameObject *o;
    s32 k;
    s32 i;

    for (k = 0; k < self->set->count; k++) {
        o = self->groups[k][0];
        if (o == NULL || kind != OVL(o)->kind)
            continue;
        for (i = 0; i < self->set->sizes[k]; i++) {
            o = self->groups[k][i];
            if (o != NULL) {
                GO_CALL(o, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(o);
                PtrList_Remove((struct PtrList *)&self->hidden, o);
            }
        }
    }
}

/* 0x002ef350 (296 B) the groups of kind turned on (those drawn) and
   unpaused */
void QuadzillaOverlayManager_SetMode(QuadzillaOverlayManager *self, s32 kind)
{
    GameObject *o;
    s32 k;
    s32 i;

    for (k = 0; k < self->set->count; k++) {
        o = self->groups[k][0];
        if (o == NULL || kind != OVL(o)->kind)
            continue;
        for (i = 0; i < self->set->sizes[k]; i++) {
            o = self->groups[k][i];
            if (o != NULL && (OVL(o)->flags & OVF_DRAWN)) {
                GO_CALL(o, GO_SLOT_ACTIVATE, void (*)(GameObject *))(o);
                o = self->groups[k][i];
                GO_CALL(o, GO_SLOT_PAUSE, void (*)(GameObject *, int))(o, 0);
            }
        }
    }
}

/* 0x002ef480 (376 B) every overlay shown (and drawn) turned off and kept
   in the hidden list, the players' heading arrows too (a menu up). Whether
   any was */
int QuadzillaOverlayManager_Clear(void *obj)
{
    QuadzillaOverlayManager *self = (QuadzillaOverlayManager *)obj;
    SoultreeNode *arrow;
    int any = 0;
    s32 k;
    s32 i;
    GameObject *o;

    for (k = 0; k < self->set->count; k++) {
        for (i = 0; i < self->set->sizes[k]; i++) {
            o = self->groups[k][i];
            if (o != NULL && (OVL(o)->flags & OVF_DRAWN) && (o->flags & GOFLAG_ACTIVE)) {
                ContainerList_GameObject_Add(&self->hidden, o);
                GO_CALL(o, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(o);
                any = 1;
            }
        }
    }
    for (i = 0; i < SETTINGS()->players; i++) {
        arrow = (SoultreeNode *)self->arrows[i];
        if (arrow != NULL && (arrow->go.flags & GOFLAG_ACTIVE)) {
            ContainerList_GameObject_Add(&self->hidden, UPCAST_M(arrow, go));
            ST_CALL(self->arrows[i], ST_SLOT_DEACTIVATE);
            any = 1;
        }
    }
    return any;
}

/* 0x002ef600 (136 B) Clear undone: the hidden ones on and unpaused */
void QuadzillaOverlayManager_Reset(GameObject *obj)
{
    s32 i;
    GameObject *o;
    QuadzillaOverlayManager *self = (QuadzillaOverlayManager *)obj;

    for (i = 0; i < self->hidden.count; i++) {
        o = ContainerList_GameObject_Get(&self->hidden, i);
        GO_CALL(o, GO_SLOT_ACTIVATE, void (*)(GameObject *))(o);
        GO_CALL(o, GO_SLOT_PAUSE, void (*)(GameObject *, int))(o, 0);
    }
    ContainerList_GameObject_Clear(&self->hidden);
}

/* 0x002ef690 (96 B) layout (-1: the event's): three views clear the empty
   quarter (in black) */
void QuadzillaOverlayManager_SetLayout(QuadzillaOverlayManager *self, s32 layout)
{
    if (layout == -1)
        layout = self->layout;
    if (layout != 3) {
        self->fillOn = 0;
        return;
    }
    self->fillOn = 1;
    g_renderer->fogColor = 0;
    self->fillRect[0] = 320;
    self->fillRect[1] = 224;
    self->fillRect[2] = 640;
    self->fillRect[3] = 448;
}

/* 0x002ef6f0 (148 B) a ScreenObject for texture name (once) */
void QuadzillaOverlayManager_UseTexture(QuadzillaOverlayManager *self, const char *name)
{
    ScreenObject *so;
    void *p;

    if (NamedTable_Find(self->textures, name, 0) != -1)
        return;
    p = Mem_New(0x4c, kFile, 1227);
    if (p != NULL)
        p = ScreenObject_ctor((ScreenObject *)p);
    so = ScreenObject_Setup((ScreenObject *)p, name, 0.0f, 0.0f, 0);
    NT_ADD(self->textures, name, so);
}

/* 0x002ef790 (212 B) the overlay set's type for the event (OVS_*; -1
   none): the enduros' (the editor's waypoint set), an objective's by its
   kind (2 combos, 1 stunts, 0 cherries), the races', training, the hill,
   tag, hockey, treasure; free ride the stunts' */
s32 QuadzillaOverlayManager_SetType(QuadzillaOverlayManager *self)
{
    QuadzillaSettings *s = SETTINGS();

    switch (s->eventType) {
    case EVENT_NATIONAL:
    case EVENT_STADIUM:
    case EVENT_SUPERCROSS:
        return OVS_RACE;
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
        switch (s->editing) {
        default:
            return OVS_WAYPOINT;
        case 0:
            return OVS_ENDURO;
        }
    case EVENT_FREE_RIDE:
        return OVS_STUNT;
    case EVENT_OBJECTIVE:
        switch (s->objective) {
        default:
            return -1;
        case 0:
            return OVS_CHERRY_PICK;
        case 1:
            return OVS_STUNT;
        case 2:
            return OVS_COMBO_MAMBO;
        }
    case EVENT_TREASURE_HUNT:
        return OVS_TREASURE_HUNT;
    case EVENT_KING_OF_THE_HILL:
        return OVS_KING_OF_THE_HILL;
    case EVENT_TAG:
        return OVS_TAG;
    case EVENT_HOCKEY:
        return OVS_HOCKEY;
    case EVENT_TRAINING:
        return OVS_TRAINING;
    }
    return -1;
}

/* 0x002ef870 (472 B) a restart: the countdown off, the tree's pulse
   cleared; each player's signs (hidden, unpaused) and stunt text out of
   the hidden list, the lap times and info text hidden; the quads' arrows
   and runway lights out of the list; every overlay refreshed */
void QuadzillaOverlayManager_Restart(QuadzillaOverlayManager *self)
{
    QuadzillaRacers *racers;
    QuadzillaVehicle *v;
    void *guide;
    s32 i;

    if (self->countdown != NULL)
        GO_CALL(self->countdown, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(
            (GameObject *)self->countdown);
    if (self->positionTree != NULL)
        QuadzillaPositionTree_ClearPulse(self->positionTree);
    for (i = 0; i < 4; i++) {
        if (self->signs[i] != NULL) {
            PtrList_Remove((struct PtrList *)&self->hidden, self->signs[i]);
            ((GameObject *)self->signs[i])->bits.paused = 0;
            QuadzillaSignageOverlay_HideMessages(self->signs[i]);
        }
        if (self->tricks[i] != NULL) {
            PtrList_Remove((struct PtrList *)&self->hidden, self->tricks[i]);
            ((GameObject *)self->tricks[i])->bits.paused = 0;
        }
        if (self->lapTimes[i] != NULL)
            QuadzillaLapTimeHistoryOverlay_Hide(self->lapTimes[i]);
        if (self->infoText != NULL)
            QuadzillaInfoText_Hide((GameObject *)self->infoText, i);
    }
    for (i = 0; racers = self->event->racers, i < racers->count; i++) {
        v = racers->vehicles[i];
        if (v != NULL && (guide = v->arrow) != NULL)
            PtrList_Remove((struct PtrList *)&self->hidden,
                           UPCAST_M((SoultreeNode *)guide, go));
        v = self->event->racers->vehicles[i];
        if (v != NULL && (guide = v->runway) != NULL)
            PtrList_Remove((struct PtrList *)&self->hidden,
                           UPCAST_M((SoultreeNode *)guide, go));
    }
    QuadzillaOverlayManager_RefreshAll(self);
}

/* 0x002efa50 (256 B) the places shown: by the position texts' overlays
   while there are some (the tree off), else by the tree (2 with no tree) */
void QuadzillaOverlayManager_UpdatePlaceMode(QuadzillaOverlayManager *self)
{
    s32 i;

    self->hasPositionTexts = 0;
    for (i = 0; i < 4; i++) {
        if (self->positionTexts[i] != NULL && self->positionTexts[i]->owner != NULL) {
            self->hasPositionTexts = 1;
            break;
        }
    }
    if (self->positionTree != NULL) {
        if (self->placeMode != 0) {
            for (i = 0; i < 4; i++) {
                if (self->positionTexts[i] != NULL && OVL(self->positionTexts[i]->owner) != NULL)
                    BIT_OF(OVL(self->positionTexts[i]->owner)->flags, 0, 0) = 0;
            }
        } else {
            if (self->hasPositionTexts != 0) {
                BIT_OF(((QuadzillaOverlay *)self->positionTree)->flags, 0, 0) = 0;
            } else {
                self->placeMode = 2;
            }
        }
    } else {
        if (self->hasPositionTexts != 0)
            self->placeMode = 2;
        else
            self->placeMode = 0;
    }
}

/* ---- OverlaySet ---- */

/* 0x002efb50 (28 B) */
OverlaySet *OverlaySet_ctor(OverlaySet *self, s32 count, s32 type)
{
    self->count = count & 0xff;
    self->sizes = NULL;
    self->type = type;
    self->name[0] = '\0';
    return self;
}

/* 0x002efb70 (104 B) */
OverlaySet *OverlaySet_dtor(OverlaySet *self, short flag)
{
    if (self != NULL) {
        if (self->sizes != NULL)
            Mem_Free(self->sizes, kFile, 1390);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002efbe0 (84 B) its group sizes made; name kept */
void OverlaySet_SetName(OverlaySet *self, const char *name)
{
    self->sizes = (s32 *)Mem_Calloc(self->count, 4, kFile, 1395);
    strcpy(self->name, name);
}

/* ---- ContainerList<MenuItem *> (ContainerList.h), emitted here ---- */

/* 0x002efc40 (48 B) */
ContainerList *ContainerList_PlaceText_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    BIT_OF(self->flags, 0, 0) = 0;
    return self;
}

/* 0x002efc70 (124 B) room for capacity, growing by growBy */
int ContainerList_PlaceText_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002efcf0 (56 B) */
void ContainerList_PlaceText_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043c278 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043c290 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043c2a0 */
static const void *QuadzillaOverlayManager_typeinfo_bases[] = { /* 0x0043c2b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaOverlayManager_typeinfo[2] = { "QuadzillaOverlayManager", QuadzillaOverlayManager_typeinfo_bases }; /* 0x0043c2c8 */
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
void *QuadzillaOverlayManager_vtable[] = {    /* 0x0045f310 */
    (void *)QuadzillaOverlayManager_typeinfo, 0, (void *)QuadzillaOverlayManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaOverlayManager_PrepareGeom,
    (void *)QuadzillaOverlayManager_RenderPre3D, (void *)QuadzillaOverlayManager_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
