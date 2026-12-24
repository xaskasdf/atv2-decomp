/* quadzilla_overlay_manager.h - the event's overlays and in-game menus (TU
 * QuadzillaOverlayManager.cpp, 0x2ebc40-0x2efd2f), for the curated TUs:
 * QuadzillaOverlayManager reads "ui\ingame\Overlays\Overlays.pb" - the
 * overlay set of the event's kind for its screen layout, each group's
 * overlays ("OverlayObject-<n>") made, placed and justified - makes the
 * in-game menus (the pause, objective, overlay, pad-lost, race-over,
 * championship, card, prompt and ghost menus) and keeps a slot for each
 * player's value texts so the overlays find them.
 */
#ifndef CURATED_QUADZILLA_OVERLAY_MANAGER_H
#define CURATED_QUADZILLA_OVERLAY_MANAGER_H

#include "curated/game_object.h"        /* GameObject, ContainerList */
#include "curated/vtables.h"

struct QuadzillaEvent;
struct ParameterBlock;
struct NamedTable;
struct ResponseEmitter;
struct PSXSound;
struct MenuItem;
struct QuadzillaInfoText;
struct QuadzillaStuntText;
struct QuadzillaLapTimeHistoryOverlay;
struct QuadzillaCountdownOverlay;
struct QuadzillaPositionTree;
struct QuadzillaSignageOverlay;
struct QuadzillaSpeedometerOverlay;
struct QuadzillaCompass;
struct QuadzillaHillScoreHud;
struct QuadzillaControllerOverlay;
struct InGameMenu;
struct StuntObjectiveMenu;
struct OverlayMenu;
struct RaceOverMenu;
struct MemoryCardMenu;
struct PromptMenu;
struct GhostMenu;
struct PSXViewportChangeTweak;

/* an event kind's overlays for one screen layout ("OverlaySet<n>", 0x8c B) */
typedef struct OverlaySet {
    s32         type;               /* +0x00 OVS_* ("Type") */
    s32         count;              /* +0x04 its groups ("NumOverlays-ScreenLayout-...", a byte) */
    s32        *sizes;              /* +0x08 [count] a group's overlays ("NumOverlay") */
    char        name[0x80];         /* +0x0c "OverlaySet<n>-ScreenLayout-<layout>" */
} OverlaySet;

/* the sets' types (OverlaySet.type, QuadzillaOverlayManager_SetType) */
#define OVS_RACE                0       /* "Race" */
#define OVS_STUNT               1       /* "Stunt" */
#define OVS_COMBO_MAMBO         2       /* "ComboMambo" */
#define OVS_CHERRY_PICK         3       /* "CherryPick" */
#define OVS_TREASURE_HUNT       4       /* "TreasureHunt" */
#define OVS_KING_OF_THE_HILL    5       /* "KingOfTheHill" */
#define OVS_TAG                 6       /* "Tag" */
#define OVS_HOCKEY              7       /* "Hockey" */
#define OVS_TRAINING            8       /* "Training" */
#define OVS_WAYPOINT            9       /* "Waypoint" (the enduro editor) */
#define OVS_ENDURO              10      /* "Enduro" */

/* QuadzillaOverlayManager (vtable 0x45f310 : GameObject, 0x3c8 B) */
typedef struct QuadzillaOverlayManager {
    GameObject  base;               /* +0x000 */
    struct QuadzillaEvent *event;   /* +0x030 Init's */
    GameObject ***groups;           /* +0x034 [set->count][set->sizes[k]] the overlays */
    ContainerList hidden;           /* +0x038 the overlays Clear took off (Reset puts them back) */
    struct QuadzillaInfoText *infoText;                 /* +0x04c */
    struct QuadzillaStuntText *tricks[4];               /* +0x050 a player's stunt text */
    void       *arrows[4];          /* +0x060 the players' quads' HeadingArrows (SoultreeNodes) */
    struct QuadzillaLapTimeHistoryOverlay *lapTimes[4]; /* +0x070 */
    struct QuadzillaCountdownOverlay *countdown;        /* +0x080 */
    struct QuadzillaPositionTree *positionTree;         /* +0x084 */
    struct QuadzillaSignageOverlay *signs[4];           /* +0x088 */
    struct QuadzillaSpeedometerOverlay *speedometers[4]; /* +0x098 */
    struct QuadzillaCompass *compasses[4];              /* +0x0a8 */
    struct QuadzillaHillScoreHud *hillHuds[4];          /* +0x0b8 */
    struct QuadzillaControllerOverlay *controller;      /* +0x0c8 the training's pad diagram */
    GameObject *gps;                /* +0x0cc "CheesyGPS" (never made) */
    struct NamedTable *textures;    /* +0x0d0 a ScreenObject per texture used (UseTexture) */
    struct NamedTable *texts;       /* +0x0d4 the fonts' texts by name */
    struct InGameMenu *pauseMenu;   /* +0x0d8 "Main Menu" (training's, the editor's) */
    struct StuntObjectiveMenu *objectiveMenu; /* +0x0dc "Objectives Menu" */
    struct OverlayMenu *overlayMenu; /* +0x0e0 "Overlay Menu" (not in training) */
    struct InGameMenu *padMenu;     /* +0x0e4 "Controller Unplugged Menu" */
    struct RaceOverMenu *summary;   /* +0x0e8 the event over ("RaceOver Menu" ...) */
    struct RaceOverMenu *champStats; /* +0x0ec "ChampionshipStats Menu" */
    struct RaceOverMenu *champResults; /* +0x0f0 "ChampionshipResults Menu" (the objectives':
                                       "Objective Championship Results Menu") */
    struct MemoryCardMenu *cardMenu; /* +0x0f4 "Championship Memory Card" */
    struct PromptMenu *quitPrompt;  /* +0x0f8 "Prompt Menu" */
    struct RaceOverMenu *continueMenu; /* +0x0fc "CONTINUE Menu" */
    struct RaceOverMenu *objectiveResults; /* +0x100 "Objective Results Menu" */
    struct GhostMenu *ghostLoad;    /* +0x104 "GhostLoad Menu" (practice with a profile) */
    struct GhostMenu *ghostSave;    /* +0x108 "GhostSave Menu" */
    struct PromptMenu *famePrompt;  /* +0x10c "NameEntry Menu" */
    struct ResponseEmitter *sounds; /* +0x110 "menu.aud" */
    s32         fillOn;             /* +0x114 three views: the empty quarter cleared */
    s32         fillRect[4];        /* +0x118 its x, y, width, height (320, 224, 640, 448) */
    s32         placeMode;          /* +0x128 the places shown: 0 by the position texts'
                                       overlays (the tree not drawn), else by the tree (the
                                       texts' overlays not drawn); UpdatePlaceMode makes it 2
                                       with the texts and no tree, or a tree and no texts */
    s32         hasPositionTexts;   /* +0x12c an overlay owns a position text (1) */
    struct PSXViewportChangeTweak *viewBegin; /* +0x130 "ViewBegin": the whole screen */
    struct PSXViewportChangeTweak *viewEnd;   /* +0x134 "ViewEnd": the view back */
    OverlaySet *set;                /* +0x138 */
    s32         reloadPending;      /* +0x13c Reload's: the next RenderPre3D rebuilds them */
    s32         reloadArg;          /* +0x140 Reload's argument */
    s32         layout;             /* +0x144 the event's: 0 one view, 1 two (horizontal), 2 two
                                       (vertical), 3 three, 4 four */
    struct PSXSound *beep;          /* +0x148 "beep01.vag" (the countdown's) */
    struct PSXSound *go;            /* +0x14c "go.vag" */
    struct PSXSound *counters[4];   /* +0x150 a player's "counterl.vag" */
    struct PSXSound *stopSound;     /* +0x160 "stop.vag" */
    /* each player's value texts, the overlays' (MenuValueText_SetValue) */
    struct MenuItem *lapTexts[4];           /* +0x164 */
    struct MenuItem *positionTexts[4];      /* +0x174 */
    struct MenuItem *scoreTexts[4];         /* +0x184 the objective's score (the stunt
                                               text's combo) */
    struct MenuItem *targetTexts[4];        /* +0x194 */
    struct MenuItem *targetTotalTexts[4];   /* +0x1a4 */
    struct MenuItem *foundTexts[4];         /* +0x1b4 treasures found */
    struct MenuItem *leftTexts[4];          /* +0x1c4 treasures left */
    struct MenuItem *field_1d4[4];          /* +0x1d4 */
    struct MenuItem *field_1e4[4];          /* +0x1e4 */
    struct MenuItem *comboTexts[4];         /* +0x1f4 */
    struct MenuItem *hillScoreTexts[4];     /* +0x204 */
    struct MenuItem *team1ScoreText;         /* +0x214 hockey's first team's score */
    struct MenuItem *team2ScoreText;         /* +0x218 the second's */
    ContainerList places;                   /* +0x21c the place texts (UIVAL_PLACES) */
    struct MenuItem *bestLapTexts[4];       /* +0x230 */
    struct MenuItem *offCourseTexts[4];     /* +0x240 */
    struct MenuItem *tagItTexts[4];         /* +0x250 */
    struct MenuItem *respawnTexts[4];       /* +0x260 */
    struct MenuItem *comboTotalTexts[4];    /* +0x270 */
    struct MenuItem *hillCapturedTexts[4];  /* +0x280 */
    struct MenuItem *nextGroupTexts[4];     /* +0x290 */
    struct MenuItem *behindTexts[4];        /* +0x2a0 coloured by the time behind */
    struct MenuItem *placeTexts[4];         /* +0x2b0 */
    char        path[0x104];        /* +0x2c0 "ui\ingame\Overlays\Overlays.pb" */
    u8          pad3c4[4];
} QuadzillaOverlayManager;

#define OVERLAYMANAGER_VTABLE   (QuadzillaOverlayManager_vtable)

GameObject *QuadzillaOverlayManager_ctor(GameObject *self, int active);         /* 0x002ebc40 */
QuadzillaOverlayManager *QuadzillaOverlayManager_dtor(QuadzillaOverlayManager *self,
                                                      short flag);              /* 0x002ebe00 */
void  QuadzillaOverlayManager_ClearSlots(QuadzillaOverlayManager *self);        /* 0x002ec250 */
GameObject *QuadzillaOverlayManager_Init(QuadzillaOverlayManager *self, struct QuadzillaEvent *event); /* 0x002ec310 */
void  QuadzillaOverlayManager_ReadSet(QuadzillaOverlayManager *self, struct ParameterBlock *pb,
                                      s32 type);                                /* 0x002ed170 */
void  QuadzillaOverlayManager_Place(QuadzillaOverlayManager *self,
                                    struct ParameterBlock *pb);                 /* 0x002ed5e0 */
void  QuadzillaOverlayManager_InitCompasses(QuadzillaOverlayManager *self);     /* 0x002ed910 */
int   QuadzillaOverlayManager_PrepareGeom(QuadzillaOverlayManager *self);       /* 0x002edb20 */
int   QuadzillaOverlayManager_RenderPre3D(QuadzillaOverlayManager *self);       /* 0x002edb70 */
int   QuadzillaOverlayManager_Render3D(QuadzillaOverlayManager *self);          /* 0x002edcc0 */
void  QuadzillaOverlayManager_ColorBehind(QuadzillaOverlayManager *self);       /* 0x002ede30 */
int   QuadzillaOverlayManager_Create(QuadzillaOverlayManager *self, struct ParameterBlock *pb); /* 0x002edf00 */
void  QuadzillaOverlayManager_Reload(QuadzillaOverlayManager *self, s32 arg);   /* 0x002eef60 */
void  QuadzillaOverlayManager_AddChildren(QuadzillaOverlayManager *self);       /* 0x002eef70 */
void  QuadzillaOverlayManager_Free(QuadzillaOverlayManager *self);              /* 0x002ef040 */
void  QuadzillaOverlayManager_RefreshAll(QuadzillaOverlayManager *self);        /* 0x002ef170 */
void  QuadzillaOverlayManager_ClearMode(struct QuadzillaOverlayManager *self, s32 kind);            /* 0x002ef240 */
void  QuadzillaOverlayManager_SetMode(struct QuadzillaOverlayManager *self, s32 kind);              /* 0x002ef350 */
int   QuadzillaOverlayManager_Clear(void *self);                    /* 0x002ef480 */
void  QuadzillaOverlayManager_Reset(GameObject *self);                          /* 0x002ef600 */
void  QuadzillaOverlayManager_SetLayout(QuadzillaOverlayManager *self, s32 layout); /* 0x002ef690 */
void  QuadzillaOverlayManager_UseTexture(GameObject *self, const char *name);   /* 0x002ef6f0 */
s32   QuadzillaOverlayManager_SetType(QuadzillaOverlayManager *self);           /* 0x002ef790 */
void  QuadzillaOverlayManager_Restart(QuadzillaOverlayManager *self);                        /* 0x002ef870 */
void  QuadzillaOverlayManager_UpdatePlaceMode(QuadzillaOverlayManager *self);   /* 0x002efa50 */
OverlaySet *OverlaySet_ctor(OverlaySet *self, s32 count, s32 type);             /* 0x002efb50 */
OverlaySet *OverlaySet_dtor(OverlaySet *self, short flag);                      /* 0x002efb70 */
void  OverlaySet_SetName(OverlaySet *self, const char *name);                   /* 0x002efbe0 */
ContainerList *ContainerList_PlaceText_ctor(ContainerList *self);               /* 0x002efc40 */
int   ContainerList_PlaceText_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002efc70 */
void  ContainerList_PlaceText_Clear(ContainerList *self);                       /* 0x002efcf0 */

extern struct QuadzillaEvent *g_overlayEvent;   /* 0x004a95e0 the event the overlays show */

#endif /* CURATED_QUADZILLA_OVERLAY_MANAGER_H */
