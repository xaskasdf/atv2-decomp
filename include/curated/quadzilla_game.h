/* quadzilla_game.h - the game (TU QuadzillaGame.cpp, 0x1def10-0x1e1aaf),
 * for the curated TUs: QuadzillaGame, the PS2 game (PSXGame : Game) with
 * ATV Offroad Fury 2's parts - the settings, the event running, the front
 * end's managers, the fonts, the sound groups and jukebox, the network and
 * the loading screen. The one instance is a global (0x486110) that
 * g_gameConfig points at.
 */
#ifndef CURATED_QUADZILLA_GAME_H
#define CURATED_QUADZILLA_GAME_H

#include "curated/psx_game.h"
#include "curated/vtables.h"

struct QuadzillaSettings;
struct ScreenTextFontManager;
struct Localization;
struct PSXSoundGroup;
struct PSXLoadingIcon;

/* QuadzillaGame (0x340 B; vtable 0x455f40 at +0x284) */
typedef struct QuadzillaGame {
    PSXGame     base;               /* +0x000 */
    struct QuadzillaSettings *settings; /* +0x298 the options, the profiles, the event
                                       chosen (0x1de8 B, made by InitGame) */
    GameObject *event;              /* +0x29c the event running (StartEvent .. EndEvent) */
    GameObject *track;              /* +0x2a0 the event's track (it sets it) */
    struct ScreenTextFontManager *fonts; /* +0x2a4 */
    struct Localization *localization; /* +0x2a8 */
    GameObject *uiManager;          /* +0x2ac the QuadzillaUIGlobalManager (StartUI .. EndUI) */
    GameObject *loadManager;        /* +0x2b0 the QuadzillaUILoadManager */
    s32         field_2b4;          /* +0x2b4 never set by the game: nonzero starts the front
                                       end at state 5 (a network game possible) */
    struct PSXLoadingIcon *loadIcon; /* +0x2b8 the loading screen's icon */
    s32         riderAnimsLoaded;   /* +0x2bc LoadRiderMotions done */
    s32         uiMaterialsLoaded;  /* +0x2c0 "uimatstr.txt" read */
    s32         training;           /* +0x2c4 the next event loads as the training track
                                       ("t00_tr"), once */
    struct QuadzillaUIInfo *uiInfo; /* +0x2c8 (0x4e04 B; curated/quadzilla_ui_info.h) */
    struct QuadInfo *quadInfo;      /* +0x2cc (0x1c B) "ui\Resource\quadinfo" */
    struct RideInfo *rideInfo;      /* +0x2d0 (0x214 B) "ui\Resource\rideinfo" */
    struct PSXSoundGroup *soundGroup0; /* +0x2d4 volume 90 */
    struct PSXSoundGroup *musicGroup; /* +0x2d8 70: the jukebox's */
    struct PSXSoundGroup *sfxGroup; /* +0x2dc 90: the vehicles' */
    struct Jukebox *jukebox;        /* +0x2e0 "audio\music.pb" (curated/jukebox.h) */
    GameObject *network;            /* +0x2e4 the QuadzillaNetwork (its mode at +0x60) */
    char        startTrack[0xf];    /* +0x2e8 the quick-start options the settings read
                                       (cleared here, never set): the track */
    char        startEvent[0xf];    /* +0x2f7 the event ("king", "hock", "tag", "thunt",
                                       "send", "lend", "sx", "train", "nat", "st", "free") */
    char        startRacers[0xa];   /* +0x306 the racers ("<n>[q..][r..]") */
    char        startMode[0xf];     /* +0x310 */
    char        startExtra[0x9];    /* +0x31f */
    float       loadShown;          /* +0x328 ms, the loading icon shown */
    float       loadHidden;         /* +0x32c ms, hidden */
    float       ridersLoadStart;    /* +0x330 ms, QuadzillaRacers_Load's riders */
    float       ridersLoadEnd;      /* +0x334 */
    float       quadsLoadStart;     /* +0x338 its quads */
    float       quadsLoadEnd;       /* +0x33c */
#ifdef __cplusplus
    /* the original's constructor and destructor: 0x001def10 / 0x001defa0, compiled from QuadzillaGame_ctor
       / _dtor (config/symbol_aliases.csv); g_quadzillaGame (an engine TU's, Orientation.cpp) is built by the
       static initializer 0x0044cc40, which registers the destructor */
    QuadzillaGame();
    ~QuadzillaGame();
#endif
} QuadzillaGame;

/* QuadzillaSettings.eventType (+0x4): the events */
#define EVENT_SHORT_ENDURO      0       /* "send" */
#define EVENT_LONG_ENDURO       1       /* "lend" */
#define EVENT_OBJECTIVE         2
#define EVENT_NATIONAL          3       /* "nat" */
#define EVENT_STADIUM           4       /* "st" */
#define EVENT_SUPERCROSS        5       /* "sx" */
#define EVENT_TRAINING          6       /* "train" */
#define EVENT_KING_OF_THE_HILL  7       /* "king" */
#define EVENT_TAG               8       /* "tag" */
#define EVENT_HOCKEY            9       /* "hock" */
#define EVENT_TREASURE_HUNT     10      /* "thunt" */
#define EVENT_FREE_RIDE         11      /* "free" */

/* the QuadzillaNetwork's mode (+0x60) */
#define NETMODE_NONE            0
#define NETMODE_ONLINE          1       /* Medius and MGCL connections */
#define NETMODE_LAN             2

#define QUADZILLAGAME_VTABLE    (QuadzillaGame_vtable)

/* the network's connections (QuadzillaUINetworkManager.cpp, not yet
   curated) */
extern GameObject *g_mediusConnection;          /* 0x004b7e68 */
extern GameObject *g_mgclConnection;            /* 0x004b7e70 */
extern GameObject *g_lanConnection;             /* 0x004b7e78 */

/* the resource packs (ResourcePack.cpp, 0x2ff360-0x2ff81f): an archive
   ("<name>.res") mounted for a stage, or built from the files it reads */
void  ResourcePack_Open(const char *name, s32 mask, s32 build, s32 start, s32 discOnly,
                        s32 reset, s32 data);                                   /* 0x002ff360 */
void  ResourcePack_Close(const char *name, s32 mask, s32 build, s32 discOnly);  /* 0x002ff570 */
void  ResourcePack_Mark(s32 mask, void *owner);                                 /* 0x002ff730 */
void  ResourcePack_Suspend(int keepClosed, int discOnly);                       /* 0x002ff740 */
void  ResourcePack_Resume(int keepClosed, int discOnly);                        /* 0x002ff7b0 */

extern QuadzillaGame g_quadzillaGame;   /* 0x00486110 (g_gameConfig points at it) */

QuadzillaGame *QuadzillaGame_ctor(QuadzillaGame *self);                         /* 0x001def10 */
QuadzillaGame *QuadzillaGame_dtor(QuadzillaGame *self, short flag);             /* 0x001defa0 */
int   QuadzillaGame_Startup(QuadzillaGame *self);                               /* 0x001df080 */
int   QuadzillaGame_KeyDown(QuadzillaGame *self, s32 key, s32 b);               /* 0x001df2b0 */
int   QuadzillaGame_InitGame(QuadzillaGame *self);                              /* 0x001df2c0 */
int   QuadzillaGame_StartNetwork(QuadzillaGame *self, s32 mode);                /* 0x001df710 */
int   QuadzillaGame_StopNetwork(QuadzillaGame *self);                           /* 0x001df8f0 */
void  QuadzillaGame_CreateTexturePool(QuadzillaGame *self);                     /* 0x001df9e0 */
void  QuadzillaGame_DestroyTexturePool(QuadzillaGame *self);                    /* 0x001df9f0 */
int   QuadzillaGame_Shutdown(QuadzillaGame *self);                              /* 0x001dfa00 */
int   QuadzillaGame_MakePath(QuadzillaGame *self, const char *name, char *out); /* 0x001dfa40 */
int   QuadzillaGame_StartEvent(QuadzillaGame *self);                            /* 0x001dfb00 */
int   QuadzillaGame_EndEvent(QuadzillaGame *self);                              /* 0x001e0180 */
int   QuadzillaGame_Stage(QuadzillaGame *self, s32 stage);                      /* 0x001e0390 */
int   QuadzillaGame_StartUI(QuadzillaGame *self, s32 page, s32 arg);            /* 0x001e0470 */
int   QuadzillaGame_ShowPage(QuadzillaGame *self, s32 page, s32 arg, int quick); /* 0x001e0810 */
void  QuadzillaGame_EndUI(QuadzillaGame *self);                                 /* 0x001e08b0 */
int   QuadzillaGame_InitLogic(QuadzillaGame *self);                             /* 0x001e0a30 */
void  QuadzillaGame_ShowLoadIcon(QuadzillaGame *self, const char *name, s32 step); /* 0x001e0a40 */
void  QuadzillaGame_HideLoadIcon(QuadzillaGame *self);                          /* 0x001e0bd0 */
void  QuadzillaGame_LoadProgress(QuadzillaGame *self, s32 step);                /* 0x001e0d10 */
int   QuadzillaGame_KeepMotion(QuadzillaGame *self, const char *name, const char *prefix); /* 0x001e0fb0 */
int   QuadzillaGame_LoadRiderMotions(QuadzillaGame *self);                      /* 0x001e1020 */
int   QuadzillaGame_KeepRiderMotions(QuadzillaGame *self, const char *prefix);  /* 0x001e11e0 */
void  QuadzillaGame_LoadInfo(QuadzillaGame *self, int ui, int ride, int quad);  /* 0x001e1830 */
void  QuadzillaGame_LoadFonts(QuadzillaGame *self);                             /* 0x001e19c0 */

#endif /* CURATED_QUADZILLA_GAME_H */
