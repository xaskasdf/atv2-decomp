/* quadzilla_ui_pages.h - the game's front-end pages (TU QuadzillaUIPages.cpp,
 * 0x25ba00-0x2ac9ff, its name at 0x430c60), for the curated TUs:
 * QuadzillaUIPage (a UIPage) - the base of every page: the loading frame,
 * the message box (its last group), the memory card operations it runs,
 * the pad keys repeated, the page history, the slide in and out - and
 * the pages derived from it.
 *
 * Curated in parts (one source file, src/curated/QuadzillaUIPages.cpp):
 *   1) 0x25ba00-0x264bef the helpers, QuadzillaUIPage, QuadzillaUIPageMain's ctor
 *   2) 0x264bf0- Main, SinglePlayer, MultiPlayer, Attract, MultiPlayerSelect,
 *      Championship (to ~0x26a5ff)
 *   3) TrackSelect, ATVRiderSelect, MultiATVRiderSelect (to ~0x2807ff)
 *   4) WPEditor, HOF, Options_Main, Jukebox, Settings_Game, ControllerSelect,
 *      ControllerSettings, Credits (to ~0x2894ff)
 *   5) Profile_Main .. ProfileView_Main (to ~0x2946xx)
 *   6) ProfileView_* (to ~0x29a6xx)
 *   7) ProfileStore_* (to ~0x2a14xx)
 *   8) Settings_Connection, Lobby, LANParty (to ~0x2a95xx)
 *   9) OnlineLegal, Trophy, MemoryCard, HockeyTeamSelect, the ContainerList.h
 *      copies (to 0x2ac9ff)
 * All nine parts are curated (the TU 0x25ba00-0x2ac9ff).
 */
#ifndef CURATED_QUADZILLA_UI_PAGES_H
#define CURATED_QUADZILLA_UI_PAGES_H

#include "curated/psx_network.h"       /* NetTimer, PSXNetwork */
#include "curated/vtables.h"
#include "curated/ui.h"
#include "curated/ui_load_manager.h"    /* QuadzillaUILoadManager */
#include "curated/quadzilla_settings.h" /* QuadzillaSettings, PageEntry */
#include "curated/text_overlay.h"       /* ScreenObject, ScreenText, TextOverlay */

/* QuadzillaUIPage (vtable 0x45d130 : UIPage, 0x560 B) */
typedef struct QuadzillaUIPage {
    UIPage      base;               /* +0x000 */
    s32         kind;               /* +0x380 Load's (7, 8, 0x14: the championship's pages) */
    s32         keepPlace;          /* +0x384 (1) the selection kept in the history */
    s32         placeGroup;         /* +0x388 (1) the selection when shown fresh */
    s32         placeIndex;         /* +0x38c (1) */
    s32         netQuitting;        /* +0x390 online: the quit sent */
    float       netResend;          /* +0x394 s to the next quit message */
    float       netTimeout;         /* +0x398 s before the quit is forced (< 0: none) */
    char        caption[0x44];      /* +0x39c SetCaption's: control 0's widget 1 when shown */
    s32         keySound;           /* +0x3e0 a key's sound due (OnKey plays it) */
    s32         showAmbient;        /* +0x3e4 the ambient rider shown with the page */
    s32         transitionFrames;   /* +0x3e8 Transitioned's count once slid */
    float       slideTime;          /* +0x3ec 0.3 in, 0.2 out */
    float       frameX;             /* +0x3f0 650: the frame widget's x */
    s32         slideIn;            /* +0x3f4 (1) the frame slides in next */
    ScreenObject *frame[6];         /* +0x3f8 the loading frame's (Load with a frame) */
    ScreenText *loadingText;        /* +0x410 "Loading..." */
    ContainerList sounds;           /* +0x414 ContainerList<int> (2, 0x10) */
    s32         message;            /* +0x428 the message box shown (0: none) */
    s32         msgReturn;          /* +0x42c the group selected after it */
    s32         cardOp;             /* +0x430 3 format, 5 save (Tick runs it) */
    s32         cardOpDelay;        /* +0x434 frames before it */
    s32         msgArgA;            /* +0x438 the card slot */
    s32         msgArgB;            /* +0x43c the profile save */
    s32         msgPad;             /* +0x440 the pad the box took */
    float       msgTimer;           /* +0x444 s before it closes itself (< 0: never) */
    char        title[0x64];        /* +0x448 the box's title as loaded */
    PageEntry   back;               /* +0x4ac the history entry popped (the place to restore) */
    u8          held[4][4];         /* +0x4c0 a pad's direction held (repeated) */
    float       repeatDelay[4][4];  /* +0x4d0 0.5 s before the first repeat */
    float       repeatRate[4][4];   /* +0x510 0.1 s between repeats */
    s32         resetPending;       /* +0x550 a championship reset asked (message 0x8b) */
    s32         quitAsked;          /* +0x554 online: the quit asked once */
    GameObject *events;             /* +0x558 its QuadzillaUIEventHandler (the base's handler) */
    QuadzillaSettings *settings;    /* +0x55c */
} QuadzillaUIPage;

#define QUIPAGE_VTABLE          (QuadzillaUIPage_vtable)

/* QuadzillaUIPage's own slots (byte offsets from the vptr) */
#define QUIP_SLOT_46            0xc0    /* 46 (0x2ac120) */
#define QUIP_SLOT_GO_TO         0xc4    /* 47 (s32 page, s32 keepSel, s32 kind) */
#define QUIP_SLOT_BACK          0xc8    /* 48 (s32 n): n pages back */
#define QUIP_SLOT_ON_PACKET     0xcc    /* 49 (const u8 *packet): a network message (0) */
#define QUIP_SLOT_SEND          0xd0    /* 50 (u8 final, u8 a2): the page's state sent (1) */
#define QUIP_SLOT_NET_JOIN      0xd4    /* 51 (u8 ready) */
#define QUIP_SLOT_NET_LEAVE     0xd8    /* 52 */
#define QUIP_SLOT_SET_FRAME_X   0xdc    /* 53 (float x) */
#define QUIP_SLOT_SET_WIDGETS_X 0xe0    /* 54 (float x) */
#define QUIP_SLOT_FRAME_WIDGET  0xe4    /* 55 */
#define QUIP_SLOT_SLID          0xe8    /* 56: the slide over */
#define QUIP_SLOT_SHOW_MESSAGE  0xec    /* 57 (msg, buttons, pad, group after, select) */
#define QUIP_SLOT_HIDE_MESSAGE  0xf0    /* 58 (pad, group, select) */
#define QUIP_SLOT_QUIT          0xf4    /* 59 */

/* the message box's buttons (ShowMessage's) */
#define QUIP_BUTTONS_NONE       2
#define QUIP_BUTTONS_OK         4
#define QUIP_BUTTONS_YES_NO     3
#define QUIP_BUTTONS_5          5
#define QUIP_BUTTONS_7          7


/* QuadzillaUIPageMain (vtable 0x45d030 : QuadzillaUIPage, 0x568 B): the
   main menu - single player, multiplayer, quick race, options, profiles,
   the waypoint editor; 30 s idle shows the attract; the first profile
   autoloaded from the memory card */
typedef struct QuadzillaUIPageMain {
    QuadzillaUIPage base;           /* +0x000 */
    float       idle;               /* +0x560 s without a key */
    s32         field_564;          /* +0x564 1 once started */
} QuadzillaUIPageMain;

/* QuadzillaUIPageSinglePlayer (vtable 0x45cf30 : QuadzillaUIPage, 0x560 B) */
typedef struct QuadzillaUIPageSinglePlayer {
    QuadzillaUIPage base;           /* +0x000 */
} QuadzillaUIPageSinglePlayer;

/* QuadzillaUIPageMultiPlayer (vtable 0x45ce30 : QuadzillaUIPage, 0x568 B):
   split screen (one pad plugged in: off), online, LAN */
typedef struct QuadzillaUIPageMultiPlayer {
    QuadzillaUIPage base;           /* +0x000 */
    s32         onePad;             /* +0x560 only the first pad plugged in */
    s32         alpha;              /* +0x564 control 1's icon's alpha to set (-1 none) */
} QuadzillaUIPageMultiPlayer;

/* QuadzillaUIPageAttract (vtable 0x45cd30 : QuadzillaUIPage, 0x698 B): the
   attract movies ("attract<n>.pss", each once before a repeat) */
typedef struct QuadzillaUIPageAttract {
    QuadzillaUIPage base;           /* +0x000 */
    char        savedDir[0x104];    /* +0x560 g_uiTextureDir while shown */
    s32         played[8];          /* +0x664 */
    s32         lastMovie;          /* +0x684 (-1) */
    s32         leaving;            /* +0x688 a key: back */
    u8          pad68c[4];
    float       fadeTime;           /* +0x690 3 s: the logo fades in */
    u8          pad694[4];
} QuadzillaUIPageAttract;

/* QuadzillaUIPageMultiPlayerSelect (vtable 0x45cc30 : QuadzillaUIPage,
   0x580 B): the multiplayer game kind (online the game room / the host's
   choice) */
typedef struct QuadzillaUIPageMultiPlayerSelect {
    QuadzillaUIPage base;           /* +0x000 */
    s32         netState;           /* +0x560 online: the lobby steps (1 .. 7) */
    s32         netArg;             /* +0x564 the kind chosen */
    NetTimer    timer;              /* +0x568 a client's wait for the host (30 s) */
} QuadzillaUIPageMultiPlayerSelect;

/* QuadzillaUIPageChampionship (vtable 0x45cb30 : QuadzillaUIPage, 0x568 B):
   a championship's category, difficulty (or freestyle round), standings
   and medals */
typedef struct QuadzillaUIPageChampionship {
    QuadzillaUIPage base;           /* +0x000 */
    s32         byDifficulty;       /* +0x560 the class chosen (not a freestyle round) */
} QuadzillaUIPageChampionship;

void  QuadzillaUIPages_PackBits(u32 *out, const u8 *bits, s32 count);           /* 0x0025ba00 */
void  QuadzillaUIPages_UnpackBits(u32 value, u8 *bits, s32 count);              /* 0x0025ba50 */
s32   QuadzillaUIPages_ClampSlot(s32 i);                                        /* 0x0025bb10 */
s32   QuadzillaUIPages_ClampSlot2(s32 i);                                       /* 0x0025bb60 */
void  UISoultreeRotateInfo_Read(UISoultreeRotateInfo *self, ParameterBlock *pb); /* 0x0025bbb0 */
s32   QuadzillaUIPages_ClassOf(u32 i, s32 pro);                                 /* 0x0025bda0 */
QuadzillaUIPage *QuadzillaUIPage_ctor(QuadzillaUIPage *self, int active);       /* 0x0025be60 */
QuadzillaUIPage *QuadzillaUIPage_dtor(QuadzillaUIPage *self, short flag);       /* 0x0025c090 */
QuadzillaUIPage *QuadzillaUIPage_Load(QuadzillaUIPage *self, const char *name, const char *path,
                                      UIManager *manager, s32 kind, s32 frame); /* 0x0025c1a0 */
GameObject *QuadzillaUIPage_FrameWidget(QuadzillaUIPage *self);                 /* 0x0025c500 */
int   QuadzillaUIPage_OnKey(QuadzillaUIPage *self, s32 pad, s32 key);           /* 0x0025c510 */
int   QuadzillaUIPage_PrepareGeom(QuadzillaUIPage *self);                       /* 0x0025c670 */
int   QuadzillaUIPage_Render3D(QuadzillaUIPage *self);                          /* 0x0025c680 */
int   QuadzillaUIPage_Tick(QuadzillaUIPage *self, float dt);                    /* 0x0025c750 */
void  QuadzillaUIPage_NetTick(QuadzillaUIPage *self, float dt);                 /* 0x0025d0c0 */
int   QuadzillaUIPage_Slot50(QuadzillaUIPage *self, s32 a1, s32 a2);            /* 0x0025d1e0 */
void  QuadzillaUIPage_Quit(QuadzillaUIPage *self);                              /* 0x0025d1f0 */
void  QuadzillaUIPage_NetJoin(QuadzillaUIPage *self, u8 ready);                 /* 0x0025d280 */
void  QuadzillaUIPage_NetLeave(QuadzillaUIPage *self);                          /* 0x0025d320 */
void  QuadzillaUIPage_NetSetTimers(QuadzillaUIPage *self, s32 timeout);         /* 0x0025d3a0 */
void  QuadzillaUIPage_Nothing(void);                                            /* 0x0025d420 */
void  QuadzillaUIPage_Start(QuadzillaUIPage *self);                             /* 0x0025d430 */
void  QuadzillaUIPage_SetCaption(QuadzillaUIPage *self, const char *text);      /* 0x0025d700 */
void  QuadzillaUIPage_GoTo(QuadzillaUIPage *self, s32 page, s32 keepSel, s32 kind); /* 0x0025d760 */
void  QuadzillaUIPage_Back(QuadzillaUIPage *self, s32 n);                       /* 0x0025d8b0 */
int   QuadzillaUIPage_BackTo(QuadzillaUIPage *self, s32 id);                    /* 0x0025d950 */
int   QuadzillaUIPage_Pause(QuadzillaUIPage *self, int paused);                 /* 0x0025d9a0 */
int   QuadzillaUIPage_CreateHandler(QuadzillaUIPage *self);                     /* 0x0025d9c0 */
int   QuadzillaUIPage_Slot49(QuadzillaUIPage *self, const u8 *packet);      /* 0x0025da30 */
int   QuadzillaUIPage_Transition(QuadzillaUIPage *self, s32 dir);               /* 0x0025da40 */
void  QuadzillaUIPage_SetFrameX(QuadzillaUIPage *self, float x);                /* 0x0025da80 */
void  QuadzillaUIPage_SetWidgetsX(QuadzillaUIPage *self, float x);              /* 0x0025db20 */
int   QuadzillaUIPage_Transitioned(QuadzillaUIPage *self, float dt);            /* 0x0025dc20 */
void  QuadzillaUIPage_Slid(QuadzillaUIPage *self);                              /* 0x0025e110 */
void  QuadzillaUIPage_ShowMessage(QuadzillaUIPage *self, s32 message, s32 buttons, s32 pad,
                                  s32 after, s32 select);                       /* 0x0025e120 */
void  QuadzillaUIPage_HideMessage(QuadzillaUIPage *self, s32 pad, s32 group, s32 select); /* 0x00264610 */
void  QuadzillaUIPage_FormatCard(QuadzillaUIPage *self);                        /* 0x002646c0 */
void  QuadzillaUIPage_SaveCard(QuadzillaUIPage *self);                          /* 0x002646e0 */
void  QuadzillaUIPage_OnDeviceAdded(QuadzillaUIPage *self, struct PSXInputDevice *dev, s32 slot); /* 0x00264700 */
void  QuadzillaUIPage_OnDeviceRemoved(QuadzillaUIPage *self, struct PSXInputDevice *dev,
                                      s32 slot);                                /* 0x00264740 */
void  QuadzillaUIPage_IconsToPage(QuadzillaUIPage *self);                       /* 0x00264820 */
void  QuadzillaUIPage_IconsToMessage(QuadzillaUIPage *self);                    /* 0x002649e0 */
QuadzillaUIPageMain *QuadzillaUIPageMain_ctor(QuadzillaUIPageMain *self, int active); /* 0x00264ba0 */
QuadzillaUIPageMain *QuadzillaUIPageMain_dtor(QuadzillaUIPageMain *self, short flag); /* 0x00264bf0 */
QuadzillaUIPageMain *QuadzillaUIPageMain_Load(QuadzillaUIPageMain *self, const char *name,
                                              const char *path, UIManager *manager,
                                              s32 kind);                        /* 0x00264c50 */
void  QuadzillaUIPageMain_Slid(QuadzillaUIPageMain *self);                      /* 0x00264ca0 */
void  QuadzillaUIPageMain_Start(QuadzillaUIPageMain *self);                     /* 0x00264ce0 */
void  QuadzillaUIPageMain_StartAutoload(QuadzillaUIPageMain *self);             /* 0x00264da0 */
int   QuadzillaUIPageMain_PrepareGeom(QuadzillaUIPageMain *self);               /* 0x00264db0 */
int   QuadzillaUIPageMain_OnKey(QuadzillaUIPageMain *self, s32 pad, s32 key);   /* 0x00264dc0 */
int   QuadzillaUIPageMain_Tick(QuadzillaUIPageMain *self, float dt);            /* 0x00265080 */
int   QuadzillaUIPageMain_KeyDown(QuadzillaUIPageMain *self, s32 a, s32 b);     /* 0x00265600 */
int   QuadzillaUIPageMain_Render3D(QuadzillaUIPageMain *self);                  /* 0x00265610 */
void  QuadzillaUIPageMain_QuickRace(QuadzillaUIPageMain *self);                 /* 0x00265620 */
QuadzillaUIPageSinglePlayer *QuadzillaUIPageSinglePlayer_ctor(QuadzillaUIPageSinglePlayer *self,
                                                              int active);      /* 0x002657a0 */
QuadzillaUIPageSinglePlayer *QuadzillaUIPageSinglePlayer_dtor(QuadzillaUIPageSinglePlayer *self,
                                                              short flag);      /* 0x002657e0 */
void  QuadzillaUIPageSinglePlayer_Start(QuadzillaUIPageSinglePlayer *self);     /* 0x00265840 */
QuadzillaUIPageSinglePlayer *QuadzillaUIPageSinglePlayer_Load(QuadzillaUIPageSinglePlayer *self,
                                                              const char *name, const char *path,
                                                              UIManager *manager, s32 kind); /* 0x00265850 */
int   QuadzillaUIPageSinglePlayer_PrepareGeom(QuadzillaUIPageSinglePlayer *self); /* 0x002658a0 */
int   QuadzillaUIPageSinglePlayer_OnKey(QuadzillaUIPageSinglePlayer *self, s32 pad, s32 key); /* 0x002658b0 */
int   QuadzillaUIPageSinglePlayer_Tick(QuadzillaUIPageSinglePlayer *self, float dt); /* 0x00265b50 */
int   QuadzillaUIPageSinglePlayer_Render3D(QuadzillaUIPageSinglePlayer *self);  /* 0x00265b60 */
QuadzillaUIPageMultiPlayer *QuadzillaUIPageMultiPlayer_ctor(QuadzillaUIPageMultiPlayer *self,
                                                            int active);        /* 0x00265b70 */
QuadzillaUIPageMultiPlayer *QuadzillaUIPageMultiPlayer_dtor(QuadzillaUIPageMultiPlayer *self,
                                                            short flag);        /* 0x00265bb0 */
QuadzillaUIPageMultiPlayer *QuadzillaUIPageMultiPlayer_Load(QuadzillaUIPageMultiPlayer *self,
                                                            const char *name, const char *path,
                                                            UIManager *manager, s32 kind); /* 0x00265c10 */
void  QuadzillaUIPageMultiPlayer_Start(QuadzillaUIPageMultiPlayer *self);       /* 0x00265c60 */
int   QuadzillaUIPageMultiPlayer_OnKey(QuadzillaUIPageMultiPlayer *self, s32 pad, s32 key); /* 0x00265fd0 */
int   QuadzillaUIPageMultiPlayer_Render3D(QuadzillaUIPageMultiPlayer *self);    /* 0x002663b0 */
void  QuadzillaUIPageMultiPlayer_OnDeviceAdded(QuadzillaUIPageMultiPlayer *self,
                                               struct PSXInputDevice *dev, s32 slot); /* 0x00266420 */
void  QuadzillaUIPageMultiPlayer_OnDeviceRemoved(QuadzillaUIPageMultiPlayer *self,
                                                 struct PSXInputDevice *dev, s32 slot); /* 0x00266500 */
QuadzillaUIPageAttract *QuadzillaUIPageAttract_ctor(QuadzillaUIPageAttract *self, int active); /* 0x00266630 */
QuadzillaUIPageAttract *QuadzillaUIPageAttract_dtor(QuadzillaUIPageAttract *self, short flag); /* 0x002666e0 */
QuadzillaUIPageAttract *QuadzillaUIPageAttract_Load(QuadzillaUIPageAttract *self, const char *name,
                                                    const char *path, UIManager *manager,
                                                    s32 kind);                  /* 0x00266760 */
void  QuadzillaUIPageAttract_Start(QuadzillaUIPageAttract *self);               /* 0x00266790 */
void  QuadzillaUIPageAttract_PlayNext(QuadzillaUIPageAttract *self);            /* 0x00266800 */
int   QuadzillaUIPageAttract_OnKey(QuadzillaUIPageAttract *self, s32 pad, s32 key); /* 0x00266ab0 */
int   QuadzillaUIPageAttract_Tick(QuadzillaUIPageAttract *self, float dt);      /* 0x00266b30 */
int   QuadzillaUIPageAttract_Render3D(QuadzillaUIPageAttract *self);            /* 0x00266bf0 */
void  QuadzillaUIPageAttract_Slid(QuadzillaUIPageAttract *self);                /* 0x00266d00 */
QuadzillaUIPageMultiPlayerSelect *QuadzillaUIPageMultiPlayerSelect_ctor(
    QuadzillaUIPageMultiPlayerSelect *self, int active);                        /* 0x00266d30 */
QuadzillaUIPageMultiPlayerSelect *QuadzillaUIPageMultiPlayerSelect_dtor(
    QuadzillaUIPageMultiPlayerSelect *self, short flag);                        /* 0x00266d80 */
QuadzillaUIPageMultiPlayerSelect *QuadzillaUIPageMultiPlayerSelect_Load(
    QuadzillaUIPageMultiPlayerSelect *self, const char *name, const char *path, UIManager *manager,
    s32 kind);                                                                  /* 0x00266de0 */
void  QuadzillaUIPageMultiPlayerSelect_Start(QuadzillaUIPageMultiPlayerSelect *self); /* 0x00266e80 */
int   QuadzillaUIPageMultiPlayerSelect_OnKey(QuadzillaUIPageMultiPlayerSelect *self, s32 pad,
                                             s32 key);                          /* 0x002670a0 */
int   QuadzillaUIPageMultiPlayerSelect_OnPacket(QuadzillaUIPageMultiPlayerSelect *self,
                                                const u8 *packet);              /* 0x002675a0 */
int   QuadzillaUIPageMultiPlayerSelect_Send(QuadzillaUIPageMultiPlayerSelect *self, u8 final,
                                            u8 a2);                             /* 0x00267700 */
int   QuadzillaUIPageMultiPlayerSelect_Tick(QuadzillaUIPageMultiPlayerSelect *self, float dt); /* 0x00267810 */
void  QuadzillaUIPageMultiPlayerSelect_Leave(QuadzillaUIPageMultiPlayerSelect *self); /* 0x00267ad0 */
QuadzillaUIPageChampionship *QuadzillaUIPageChampionship_ctor(QuadzillaUIPageChampionship *self,
                                                              int active);      /* 0x00267b50 */
QuadzillaUIPageChampionship *QuadzillaUIPageChampionship_dtor(QuadzillaUIPageChampionship *self,
                                                              short flag);      /* 0x00267b90 */
QuadzillaUIPageChampionship *QuadzillaUIPageChampionship_Load(QuadzillaUIPageChampionship *self,
                                                              const char *name, const char *path,
                                                              UIManager *manager, s32 kind); /* 0x00267bf0 */
void  QuadzillaUIPageChampionship_Start(QuadzillaUIPageChampionship *self);     /* 0x00267c40 */
int   QuadzillaUIPageChampionship_OnKey(QuadzillaUIPageChampionship *self, s32 pad, s32 key); /* 0x00267ca0 */
void  QuadzillaUIPageChampionship_ShowChoice(QuadzillaUIPageChampionship *self, s32 open); /* 0x002683b0 */
int   QuadzillaUIPageChampionship_ShowLocks(QuadzillaUIPageChampionship *self); /* 0x002684f0 */
void  QuadzillaUIPageChampionship_ShowClass(QuadzillaUIPageChampionship *self); /* 0x00269930 */
void  QuadzillaUIPageChampionship_ShowTrackName(QuadzillaUIPageChampionship *self); /* 0x002699c0 */
void  QuadzillaUIPageChampionship_ShowCategory(QuadzillaUIPageChampionship *self); /* 0x00269a10 */
void  QuadzillaUIPageChampionship_Refresh(QuadzillaUIPageChampionship *self);   /* 0x00269a60 */
void  QuadzillaUIPageChampionship_ShowStandings(QuadzillaUIPageChampionship *self); /* 0x00269c40 */
void  QuadzillaUIPageChampionship_ShowObjectives(QuadzillaUIPageChampionship *self); /* 0x0026a010 */

/* QuadzillaUIPageTrackSelect (vtable 0x45ca30 : QuadzillaUIPage, 0x5c8 B):
   the race set-up - the category (its tracks' previews streamed), the
   track, the race type, the class, the laps or the limit, a user enduro's
   course; online the host's choice sent to the clients */
typedef struct QuadzillaUIPageTrackSelect {
    QuadzillaUIPage base;           /* +0x000 */
    void       *stream;             /* +0x560 (only nulled) */
    void       *streamData;         /* +0x564 (only nulled) */
    s32        *materials;          /* +0x568 [materialCount][2] the previews' ("a", "b") */
    s32         materialCount;      /* +0x56c the category's tracks */
    u8          pad570[4];
    s32         limits;             /* +0x574 the limit's groups shown (not the class, laps) */
    float       streamDelay;        /* +0x578 s before the previews load (< 0: none) */
    s32         categoryChanged;    /* +0x57c the previews not loaded yet */
    GameObject *arrows[5];          /* +0x580 the options' arrows */
    s32         arrowAlpha[5];      /* +0x594 to set (-1 none) */
    s32         raceType;           /* +0x5a8 kept across the categories */
    s8          flags;              /* +0x5ac TSF_* */
    u8          pad5ad[3];
    NetTimer    timer;              /* +0x5b0 a client's wait for the host (30 s) */
} QuadzillaUIPageTrackSelect;

#define TSF_HOST_LOCKED         0x01    /* a client: the host's track locked */
#define TSF_LEAVING             0x02    /* the page left */
#define TSF_NET_LEFT            0x04    /* split screen: the network game left */
#define TSF_READY               0x08    /* split screen: another console joined */

QuadzillaUIPageTrackSelect *QuadzillaUIPageTrackSelect_ctor(QuadzillaUIPageTrackSelect *self,
                                                            int active);        /* 0x0026a510 */
QuadzillaUIPageTrackSelect *QuadzillaUIPageTrackSelect_dtor(QuadzillaUIPageTrackSelect *self,
                                                            short flag);        /* 0x0026a600 */
QuadzillaUIPageTrackSelect *QuadzillaUIPageTrackSelect_Load(QuadzillaUIPageTrackSelect *self,
                                                            const char *name, const char *path,
                                                            UIManager *manager, s32 kind); /* 0x0026a6b0 */
void  QuadzillaUIPageTrackSelect_Start(QuadzillaUIPageTrackSelect *self);       /* 0x0026a720 */
void  QuadzillaUIPageTrackSelect_ShowOptions(QuadzillaUIPageTrackSelect *self); /* 0x0026af30 */
void  QuadzillaUIPageTrackSelect_Apply(QuadzillaUIPageTrackSelect *self);       /* 0x0026b7a0 */
int   QuadzillaUIPageTrackSelect_OnKey(QuadzillaUIPageTrackSelect *self, s32 pad, s32 key); /* 0x0026ba60 */
void  QuadzillaUIPageTrackSelect_ShowGroups(QuadzillaUIPageTrackSelect *self);  /* 0x0026cae0 */
void  QuadzillaUIPageTrackSelect_NextRaceType(QuadzillaUIPageTrackSelect *self); /* 0x0026d010 */
void  QuadzillaUIPageTrackSelect_PrevRaceType(QuadzillaUIPageTrackSelect *self); /* 0x0026d150 */
void  QuadzillaUIPageTrackSelect_NextCategory(QuadzillaUIPageTrackSelect *self); /* 0x0026d290 */
void  QuadzillaUIPageTrackSelect_PrevCategory(QuadzillaUIPageTrackSelect *self); /* 0x0026d520 */
int   QuadzillaUIPageTrackSelect_ShowLocks(QuadzillaUIPageTrackSelect *self);   /* 0x0026d7b0 */
void  QuadzillaUIPageTrackSelect_ShowCourses(QuadzillaUIPageTrackSelect *self, s32 fresh); /* 0x0026dae0 */
void  QuadzillaUIPageTrackSelect_FixLimit(QuadzillaUIPageTrackSelect *self, s32 oldType); /* 0x0026dec0 */
void  QuadzillaUIPageTrackSelect_ShowValues(QuadzillaUIPageTrackSelect *self);  /* 0x0026df60 */
void  QuadzillaUIPageTrackSelect_ShowTrack(QuadzillaUIPageTrackSelect *self);   /* 0x0026e330 */
void  QuadzillaUIPageTrackSelect_FreePreview(QuadzillaUIPageTrackSelect *self); /* 0x0026e710 */
void  QuadzillaUIPageTrackSelect_LoadPreviews(QuadzillaUIPageTrackSelect *self); /* 0x0026e7b0 */
int   QuadzillaUIPageTrackSelect_Render3D(QuadzillaUIPageTrackSelect *self);    /* 0x0026ea10 */
int   QuadzillaUIPageTrackSelect_OnPacket(QuadzillaUIPageTrackSelect *self, const u8 *packet); /* 0x0026eab0 */
void  QuadzillaUIPageTrackSelect_HideMessage(QuadzillaUIPageTrackSelect *self, s32 pad, s32 group,
                                             s32 select);                       /* 0x0026ee20 */
int   QuadzillaUIPageTrackSelect_Tick(QuadzillaUIPageTrackSelect *self, float dt); /* 0x0026eeb0 */
void  QuadzillaUIPageTrackSelect_Leave(QuadzillaUIPageTrackSelect *self);       /* 0x0026f570 */
int   QuadzillaUIPageTrackSelect_Send(QuadzillaUIPageTrackSelect *self, u8 final, u8 a2); /* 0x0026f680 */
void  QuadzillaUIPageTrackSelect_SetWidgetsX(QuadzillaUIPageTrackSelect *self, float x); /* 0x0026f7d0 */

/* a camera key of the ATV page's (0x30 B; new[]'d with a 0x10 B header):
   where a view puts the quad or the riders */
typedef struct UICameraKey {
    Vec4        pos;                /* +0x00 "Position" */
    union {
        float   quat[4];            /* +0x10 w, x, y, z: the frame of "LookVector" and
                                       "UpVector" */
        struct UIQuat { float w, x, y, z; } q;  /* (the same, copied as a whole) */
    };
    s32         active;             /* +0x20 a view: the key set (the widgets eased to it) */
    u8          pad24[0xc];
} UICameraKey;

/* a value eased toward a target (0x14 B, new'd) */
typedef struct UIDamper {
    float       value;              /* +0x00 0 .. 1 */
    float       rate;               /* +0x04 s to reach the target */
    float       gain;               /* +0x08 the last step's (1) */
    float       max;                /* +0x0c FLT_MAX */
    float       min;                /* +0x10 -FLT_MAX */
} UIDamper;

/* QuadzillaUIPageATVRiderSelect (vtable 0x45c920 : QuadzillaUIPage, 0xa60
   B): the quad (each a rotating 3D widget, its pack streamed; three
   tuning sliders), the rider (two models: the man, the woman) and the
   five gear parts, the profile's name and number (painted on the
   jersey); the locked choices shown (the light dimmed); the cameras eased
   between their keys */
typedef struct QuadzillaUIPageATVRiderSelect {
    QuadzillaUIPage base;           /* +0x000 */
    UICameraKey *quadKeys;          /* +0x560 "uiQuadAnim.txt"'s */
    UICameraKey *riderKeys;         /* +0x564 "uiRiderAnim.txt"'s */
    u8          pad568[8];
    UICameraKey riderView[4];       /* +0x570 a pad's riders' key */
    UICameraKey quadView[4];        /* +0x630 its quad's */
    s32         quadKeyCount;       /* +0x6f0 */
    s32         riderKeyCount;      /* +0x6f4 */
    u8          pad6f8[8];
    Vec4        sliderPos[4];       /* +0x700 the first slider's place (x, y) */
    Vec4        labelPos[4];        /* +0x740 the sliders' labels' */
    s32         field_780[7];       /* +0x780 (only cleared) */
    char        name[0xc];          /* +0x79c the name edited ('0' .. '9', 'A' .. 'Z'; 8) */
    s32         digits[2];          /* +0x7a8 the number edited: tens, ones */
    struct PSXTexMap *jerseyBackup; /* +0x7b0 the jersey's texture as loaded (a copy) */
    struct PSXTexMap *jersey;       /* +0x7b4 the rider's jersey texture (painted) */
    s32         digitCursor;        /* +0x7b8 the digit edited */
    s32         nameCursor;         /* +0x7bc the letter edited (the name's last) */
    UIDamper   *riderDamper[4];     /* +0x7c0 a pad's riders' way to their key (0.2 s) */
    UIDamper   *quadDamper[4];      /* +0x7d0 its quad's */
    Vec4        riderFrom[4];       /* +0x7e0 where the riders started */
    Vec4        riderFromQuat[4];   /* +0x820 their rotation */
    Vec4        quadFrom[4];        /* +0x860 the quad's */
    Vec4        quadFromQuat[4];    /* +0x8a0 */
    s32         riderKey[4];        /* +0x8e0 a pad's riders' key (riderKeys) */
    s32         quadKey[4];         /* +0x8f0 its quad's (quadKeys) */
    Vec4        enterPos;           /* +0x900 "EnterPosition": a new quad comes from */
    Vec4        exitPos;            /* +0x910 "ExitPosition": the old one leaves to */
    UIControl  *selected[4];        /* +0x920 a pad's quad control (the next one shown) */
    s32         dark;               /* +0x930 a locked choice shown: the light dimmed */
    UIDamper   *lightDamper;        /* +0x934 the light's way (0.18 s) */
    float       savedAmbient[3];    /* +0x938 the light manager's at the start */
    u8          pad944[4];
    Vec4        dimAmbient;         /* +0x948 dimmed (DimColor) */
    float       savedSun[3];        /* +0x958 the sun's diffuse color */
    u8          pad964[4];
    Vec4        dimSun;             /* +0x968 */
    s32         chosen;             /* +0x978 the choices stored (the sliders reset when
                                       freed) */
    GameObject *oldQuad[4];         /* +0x97c a pad's quad leaving */
    s32         leaving[4];         /* +0x98c */
    u8          pad99c[4];
    Vec4        oldQuadFrom[4];     /* +0x9a0 where it left from */
    float      *viewportX;          /* +0x9e0 split screen: a key's x offset a pad */
    s32         lockedView[4];      /* +0x9e4 a pad steps through the locked choices */
    s32         firstLockedQuad;    /* +0x9f4 -1 none */
    s32         lastLockedQuad;     /* +0x9f8 -1 none (the last one, the pros' only when
                                       open, creating) */
    s32         lastOpenQuad;       /* +0x9fc */
    s32         firstLockedGear[7]; /* +0xa00 a gear part's */
    s32         lastLockedGear[7];  /* +0xa1c */
    s32         lastOpenGear[7];    /* +0xa38 */
    float       pulse;              /* +0xa54 the names' color pulse (0.5 s each way) */
    s32         pulseUp;            /* +0xa58 */
    s32         exiting;            /* +0xa5c going on (or back): the old quads leave */
} QuadzillaUIPageATVRiderSelect;

/* the page's own vtable slots (byte offsets) */
#define ATVS_SLOT_OPEN_TUNING   0xf8    /* 60 (s32 pad): the sliders */
#define ATVS_SLOT_CLOSE_TUNING  0xfc    /* 61 (s32 pad): their values kept */
#define ATVS_SLOT_SHOW_GEAR_ICON 0x100  /* 62 (s32 pad, s32 part) */
#define ATVS_SLOT_SHOW_QUAD_ICON 0x104  /* 63 (s32 pad) */
#define ATVS_SLOT_PLACE_SLIDERS 0x108   /* 64 (s32 pad): by the quad's offsets */
#define ATVS_SLOT_RESET_SLIDERS 0x10c   /* 65 (s32 pad) */

QuadzillaUIPageATVRiderSelect *QuadzillaUIPageATVRiderSelect_ctor(QuadzillaUIPageATVRiderSelect *self,
                                                                  int active);  /* 0x0026f9f0 */
QuadzillaUIPageATVRiderSelect *QuadzillaUIPageATVRiderSelect_dtor(QuadzillaUIPageATVRiderSelect *self,
                                                                  short flag);  /* 0x0026fd00 */
QuadzillaUIPageATVRiderSelect *QuadzillaUIPageATVRiderSelect_Load(QuadzillaUIPageATVRiderSelect *self,
                                                                  const char *name, const char *path,
                                                                  UIManager *manager, s32 kind); /* 0x0026ff00 */
void  QuadzillaUIPageATVRiderSelect_CreateWidgets(QuadzillaUIPageATVRiderSelect *self); /* 0x00270120 */
s32   QuadzillaUIPageATVRiderSelect_LoadKeys(QuadzillaUIPageATVRiderSelect *self, ParameterBlock *pb,
                                             UICameraKey **keys);               /* 0x00270490 */
UICameraKey *UICameraKey_ctor(UICameraKey *self);                               /* 0x00270b10 */
void  QuadzillaUIPageATVRiderSelect_Slid(QuadzillaUIPageATVRiderSelect *self);  /* 0x00270b20 */
void  QuadzillaUIPageATVRiderSelect_Start(QuadzillaUIPageATVRiderSelect *self); /* 0x00270b60 */
Vec4  QuadzillaUIPageATVRiderSelect_DimColor(QuadzillaUIPageATVRiderSelect *self,
                                             const float *c);                   /* 0x002718a0 */
void  QuadzillaUIPageATVRiderSelect_FadeLights(QuadzillaUIPageATVRiderSelect *self, float dt); /* 0x002719f0 */
int   QuadzillaUIPageATVRiderSelect_Render3D(QuadzillaUIPageATVRiderSelect *self); /* 0x00271cb0 */
int   QuadzillaUIPageATVRiderSelect_Tick(QuadzillaUIPageATVRiderSelect *self, float dt); /* 0x00271ed0 */
int   QuadzillaUIPageATVRiderSelect_OnKey(QuadzillaUIPageATVRiderSelect *self, s32 pad, s32 key); /* 0x002727f0 */
void  QuadzillaUIPageATVRiderSelect_NextQuad(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x002740c0 */
void  QuadzillaUIPageATVRiderSelect_PrevQuad(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00274420 */
void  QuadzillaUIPageATVRiderSelect_NextGear(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                             s32 part);                         /* 0x00274780 */
void  QuadzillaUIPageATVRiderSelect_PrevGear(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                             s32 part);                         /* 0x00274c10 */
int   QuadzillaUIPageATVRiderSelect_GearRowDown(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                                s32 part, s32 who);             /* 0x002750a0 */
int   QuadzillaUIPageATVRiderSelect_GearRowUp(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                              s32 part, s32 who);               /* 0x00275140 */
void  QuadzillaUIPageATVRiderSelect_ShowNameNumber(QuadzillaUIPageATVRiderSelect *self); /* 0x002751e0 */
void  QuadzillaUIPageATVRiderSelect_OpenTuning(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00275270 */
void  QuadzillaUIPageATVRiderSelect_CloseTuning(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x002753a0 */
void  QuadzillaUIPageATVRiderSelect_EditName(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x002755b0 */
void  QuadzillaUIPageATVRiderSelect_NameDone(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x002755c0 */
void  QuadzillaUIPageATVRiderSelect_EditNumber(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x002755f0 */
void  QuadzillaUIPageATVRiderSelect_NumberDone(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00275600 */
int   QuadzillaUIPageATVRiderSelect_GearOpen(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                             s32 part);                         /* 0x00275630 */
void  QuadzillaUIPageATVRiderSelect_DressRiders(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                                s32 changedOnly);               /* 0x002757c0 */
void  QuadzillaUIPageATVRiderSelect_FindJersey(QuadzillaUIPageATVRiderSelect *self,
                                               struct SoultreeNode *model);     /* 0x00275a40 */
void  QuadzillaUIPageATVRiderSelect_RestoreJersey(QuadzillaUIPageATVRiderSelect *self); /* 0x00275b20 */
void  QuadzillaUIPageATVRiderSelect_ToggleRider(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00275c10 */
void  QuadzillaUIPageATVRiderSelect_ShowGearIcon(QuadzillaUIPageATVRiderSelect *self, s32 pad,
                                                 s32 part);                     /* 0x00275cb0 */
int   QuadzillaUIPageATVRiderSelect_QuadOpen(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00275ee0 */
void  QuadzillaUIPageATVRiderSelect_ShowQuadIcon(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00276060 */
void  QuadzillaUIPageATVRiderSelect_MoveRiderCamera(QuadzillaUIPageATVRiderSelect *self, s32 how,
                                                    s32 pad, s32 key);          /* 0x002760e0 */
void  QuadzillaUIPageATVRiderSelect_MoveQuadCamera(QuadzillaUIPageATVRiderSelect *self, s32 how,
                                                   s32 pad, s32 key);           /* 0x00276380 */
void  QuadzillaUIPageATVRiderSelect_PlaceSliders(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x002765a0 */
void  QuadzillaUIPageATVRiderSelect_ResetSliders(QuadzillaUIPageATVRiderSelect *self, s32 pad); /* 0x00276970 */
void  QuadzillaUIPageATVRiderSelect_InitCursors(QuadzillaUIPageATVRiderSelect *self); /* 0x00276d00 */
void  QuadzillaUIPageATVRiderSelect_ToggleDigit(QuadzillaUIPageATVRiderSelect *self); /* 0x00276dd0 */
void  QuadzillaUIPageATVRiderSelect_DigitUp(QuadzillaUIPageATVRiderSelect *self, s32 i); /* 0x00276eb0 */
void  QuadzillaUIPageATVRiderSelect_DigitDown(QuadzillaUIPageATVRiderSelect *self, s32 i); /* 0x00276ee0 */
void  QuadzillaUIPageATVRiderSelect_AddLetter(QuadzillaUIPageATVRiderSelect *self); /* 0x00276f10 */
void  QuadzillaUIPageATVRiderSelect_DeleteLetter(QuadzillaUIPageATVRiderSelect *self); /* 0x00276fe0 */
void  QuadzillaUIPageATVRiderSelect_LetterUp(QuadzillaUIPageATVRiderSelect *self, s32 i); /* 0x002770a0 */
void  QuadzillaUIPageATVRiderSelect_LetterDown(QuadzillaUIPageATVRiderSelect *self, s32 i); /* 0x00277100 */
void  QuadzillaUIPageATVRiderSelect_ApplyName(QuadzillaUIPageATVRiderSelect *self); /* 0x00277150 */
void  QuadzillaUIPageATVRiderSelect_PaintJersey(QuadzillaUIPageATVRiderSelect *self, const char *name,
                                                const char *number);            /* 0x00277220 */
void  QuadzillaUIPageATVRiderSelect_ShowSliders(QuadzillaUIPageATVRiderSelect *self); /* 0x00277440 */
void  QuadzillaUIPageATVRiderSelect_HideSliders(QuadzillaUIPageATVRiderSelect *self); /* 0x002774d0 */
void  QuadzillaUIPageATVRiderSelect_StartChamp(QuadzillaUIPageATVRiderSelect *self); /* 0x00277560 */
void  QuadzillaUIPageATVRiderSelect_ApplyChoices(QuadzillaUIPageATVRiderSelect *self); /* 0x00277950 */
void  QuadzillaUIPageATVRiderSelect_GoRace(QuadzillaUIPageATVRiderSelect *self); /* 0x00277bc0 */

/* a card slot as the split screen ATV page saw it (0x78 B) */
typedef struct MultiCardSlot {
    s32         slot;               /* +0x00 the card's (QuadzillaMemoryCard_Slot's; 0: none) */
    s32         field_4;            /* +0x04 */
    s32         used[4];            /* +0x08 a profile saved there */
    struct {
        s32     field_0;            /* +0x00 */
        char    name[0x14];         /* +0x04 */
    } profiles[4];                  /* +0x18 their names (ReadCard) */
} MultiCardSlot;

/* QuadzillaUIPageMultiATVRiderSelect (vtable 0x45c810 :
   QuadzillaUIPageATVRiderSelect, 0xd10 B): split screen or online, each
   pad's own nine rows (pad 9 n + 1 the quad, 2 the rider, 3 .. 7 the
   gear, 8 the sliders, 9 its join box - split screen its card panels for
   loading a profile); the pads readied, the race begun once two are (the
   host may force it online) */
typedef struct QuadzillaUIPageMultiATVRiderSelect {
    QuadzillaUIPageATVRiderSelect base; /* +0x000 */
    s32        *groupPad;           /* +0xa60 [groups + 1] a group's pad ("PanelID" - 1) */
    s32         ready[4];           /* +0xa64 a pad's choice done */
    s32         started;            /* +0xa74 the race begun */
    s32         canStart;           /* +0xa78 two playing */
    s32         scanSlot;           /* +0xa7c the card slot looked at next */
    s32         hostQuad;           /* +0xa80 online: the quad readied with (-1 split) */
    MultiCardSlot cards[4];         /* +0xa84 */
    float       scanTimer;          /* +0xc64 s to the next card look (0.25) */
    s32         cardSlotCount;      /* +0xc68 2, 4 with the multitap */
    s32         padCard[4];         /* +0xc6c a pad's card slot (-1) */
    s32         padProfile[4];      /* +0xc7c its profile there (-1) */
    s32         loadPending[4];     /* +0xc8c a profile to load */
    s32         loadDelay[4];       /* +0xc9c frames before (2) */
    s8          flags;              /* +0xcac MATF_* */
    u8          padcad[3];
    s32         cardChoice[4];      /* +0xcb0 a pad's panel choice: yes 1, no 2; a list's
                                       entry + 1 */
    NetTimer    forceTimer;         /* +0xcc0 the host's wait before it may force (10 s) */
    NetTimer    forcingTimer;       /* +0xcd8 forcing to forced (10 s) */
    NetTimer    hostTimer;          /* +0xcf0 a client's wait for the host (30 s) */
    ScreenText *forceText;          /* +0xd08 "Host is forcing game start!" */
    u8          padd0c[4];
} QuadzillaUIPageMultiATVRiderSelect;

#define MATF_SCANNED            0x01    /* the cards' profiles read this frame */
#define MATF_FORCED             0x02    /* the start forced */
#define MATF_FORCE_ALLOWED      0x04    /* the host may force the start */
#define MATF_FORCING            0x08    /* the host forcing it (the text shown) */

QuadzillaUIPageMultiATVRiderSelect *QuadzillaUIPageMultiATVRiderSelect_ctor(
    QuadzillaUIPageMultiATVRiderSelect *self, int active);                      /* 0x00277c20 */
QuadzillaUIPageMultiATVRiderSelect *QuadzillaUIPageMultiATVRiderSelect_dtor(
    QuadzillaUIPageMultiATVRiderSelect *self, short flag);                      /* 0x00277d10 */
QuadzillaUIPageMultiATVRiderSelect *QuadzillaUIPageMultiATVRiderSelect_Load(
    QuadzillaUIPageMultiATVRiderSelect *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x00277dc0 */
void  ScreenText_SetPosition(ScreenText *self, float x, float y);               /* 0x00278200 */
void  QuadzillaUIPageMultiATVRiderSelect_AcquireMaterials(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x00278210 */
void  QuadzillaUIPageMultiATVRiderSelect_ReleaseMaterials(struct QuadzillaUIPageMultiATVRiderSelect *self); /* 0x00278370 */
void  QuadzillaUIPageMultiATVRiderSelect_Slid(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x00278460 */
void  QuadzillaUIPageMultiATVRiderSelect_CreateWidgets(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x002784a0 */
int   QuadzillaUIPageMultiATVRiderSelect_GearRowDown(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad,
                                                     s32 part, s32 who);        /* 0x00278500 */
int   QuadzillaUIPageMultiATVRiderSelect_GearRowUp(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad,
                                                   s32 part, s32 who);          /* 0x002785d0 */
void  QuadzillaUIPageMultiATVRiderSelect_NextGroup(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad); /* 0x002786a0 */
void  QuadzillaUIPageMultiATVRiderSelect_PrevGroup(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad); /* 0x00278790 */
int   QuadzillaUIPageMultiATVRiderSelect_GearOpen(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad,
                                                  s32 part);                    /* 0x00278880 */
int   QuadzillaUIPageMultiATVRiderSelect_QuadOpen(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad); /* 0x00278a70 */
void  QuadzillaUIPageMultiATVRiderSelect_Start(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x00278c50 */
int   QuadzillaUIPageMultiATVRiderSelect_OnKey(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad,
                                               s32 key);                        /* 0x0027a0a0 */
void  QuadzillaUIPageMultiATVRiderSelect_LoadProfile(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad); /* 0x0027b520 */
int   QuadzillaUIPageMultiATVRiderSelect_CardKey(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad,
                                                 s32 key);                      /* 0x0027b540 */
s32   QuadzillaUIPageMultiATVRiderSelect_ScanCards(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x0027b930 */
void  QuadzillaUIPageMultiATVRiderSelect_ShowCardPanel(QuadzillaUIPageMultiATVRiderSelect *self,
                                                       s32 pad, s32 index);     /* 0x0027ba00 */
void  QuadzillaUIPageMultiATVRiderSelect_ShowCardChoice(QuadzillaUIPageMultiATVRiderSelect *self,
                                                        s32 pad);               /* 0x0027baf0 */
void  QuadzillaUIPageMultiATVRiderSelect_CardChoiceUp(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      s32 pad);                 /* 0x0027c7a0 */
void  QuadzillaUIPageMultiATVRiderSelect_CardChoiceDown(QuadzillaUIPageMultiATVRiderSelect *self,
                                                        s32 pad);               /* 0x0027ca10 */
int   QuadzillaUIPageMultiATVRiderSelect_Render3D(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x0027cc90 */
int   QuadzillaUIPageMultiATVRiderSelect_OnPacket(QuadzillaUIPageMultiATVRiderSelect *self,
                                                  const u8 *packet);            /* 0x0027ccf0 */
void  QuadzillaUIPageMultiATVRiderSelect_ForceStart(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x0027d1c0 */
int   QuadzillaUIPageMultiATVRiderSelect_Transitioned(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      float dt); /* 0x0027d250 */
int   QuadzillaUIPageMultiATVRiderSelect_Tick(QuadzillaUIPageMultiATVRiderSelect *self, float dt); /* 0x0027d300 */
void  QuadzillaUIPageMultiATVRiderSelect_Quit(QuadzillaUIPageMultiATVRiderSelect *self, s32 host); /* 0x0027dca0 */
int   QuadzillaUIPageMultiATVRiderSelect_Send(QuadzillaUIPageMultiATVRiderSelect *self, s32 final,
                                              u8 a2);                           /* 0x0027dda0 */
s32   QuadzillaUIPageMultiATVRiderSelect_ReadyCount(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x0027e230 */
void  QuadzillaUIPageMultiATVRiderSelect_Begin(QuadzillaUIPageMultiATVRiderSelect *self); /* 0x0027e360 */
void  QuadzillaUIPageMultiATVRiderSelect_Join(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad); /* 0x0027e780 */
void  QuadzillaUIPageMultiATVRiderSelect_Ready(QuadzillaUIPageMultiATVRiderSelect *self, s32 pad); /* 0x0027eb70 */
void  QuadzillaUIPageMultiATVRiderSelect_OnDeviceAdded(QuadzillaUIPageMultiATVRiderSelect *self,
                                                       struct PSXInputDevice *dev, s32 slot); /* 0x0027ebe0 */
void  QuadzillaUIPageMultiATVRiderSelect_OnDeviceRemoved(QuadzillaUIPageMultiATVRiderSelect *self,
                                                         struct PSXInputDevice *dev, s32 slot); /* 0x0027f000 */
void  QuadzillaUIPageMultiATVRiderSelect_ShowGearIcon(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      s32 pad, s32 part);       /* 0x0027f370 */
void  QuadzillaUIPageMultiATVRiderSelect_ShowQuadIcon(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      s32 pad);                 /* 0x0027f5b0 */
void  QuadzillaUIPageMultiATVRiderSelect_PlaceSliders(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      s32 pad);                 /* 0x0027f6a0 */
void  QuadzillaUIPageMultiATVRiderSelect_ResetSliders(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      s32 pad);                 /* 0x0027faa0 */
void  QuadzillaUIPageMultiATVRiderSelect_OpenTuning(QuadzillaUIPageMultiATVRiderSelect *self,
                                                    s32 pad);                   /* 0x0027fe40 */
void  QuadzillaUIPageMultiATVRiderSelect_CloseTuning(QuadzillaUIPageMultiATVRiderSelect *self,
                                                     s32 pad);                  /* 0x0027ffa0 */
void  QuadzillaUIPageMultiATVRiderSelect_TickCards(QuadzillaUIPageMultiATVRiderSelect *self, float dt); /* 0x002801f0 */
void  QuadzillaUIPageMultiATVRiderSelect_CardInserted(QuadzillaUIPageMultiATVRiderSelect *self,
                                                      s32 slot);                /* 0x002804d0 */
void  QuadzillaUIPageMultiATVRiderSelect_CardRemoved(QuadzillaUIPageMultiATVRiderSelect *self,
                                                     s32 slot);                 /* 0x002805d0 */
s32   QuadzillaUIPageMultiATVRiderSelect_ReadCard(QuadzillaUIPageMultiATVRiderSelect *self, s32 slot); /* 0x00280670 */

/* ---- part 4: the editor, records, options, controller and credits pages ---- */

/* QuadzillaUIPageWPEditor (vtable 0x45c710 : QuadzillaUIPage, 0x568 B): the
   waypoint editor's track and course choice */
typedef struct QuadzillaUIPageWPEditor {
    QuadzillaUIPage base;           /* +0x000 */
    s32        *materials;          /* +0x560 the tracks' previews ("<image>a", "<image>b") */
    s32         materialCount;      /* +0x564 */
} QuadzillaUIPageWPEditor;

/* QuadzillaUIPageHOF (vtable 0x45c610 : QuadzillaUIPage, 0x568 B): the hall
   of fame */
typedef struct QuadzillaUIPageHOF {
    QuadzillaUIPage base;           /* +0x000 */
    s32         raceView;           /* +0x560 the times' groups (4, 6), else the stunts' (5) */
    s32         classAlpha;         /* +0x564 the class's alpha due (-1 none) */
} QuadzillaUIPageHOF;

QuadzillaUIPageWPEditor *QuadzillaUIPageWPEditor_ctor(QuadzillaUIPageWPEditor *self,
                                                      int active);              /* 0x002807e0 */
QuadzillaUIPageWPEditor *QuadzillaUIPageWPEditor_dtor(QuadzillaUIPageWPEditor *self,
                                                      short flag);              /* 0x00280820 */
QuadzillaUIPageWPEditor *QuadzillaUIPageWPEditor_Load(QuadzillaUIPageWPEditor *self,
                                                      const char *name, const char *path,
                                                      UIManager *manager, s32 kind); /* 0x002808a0 */
void  QuadzillaUIPageWPEditor_Start(QuadzillaUIPageWPEditor *self);             /* 0x002808f0 */
int   QuadzillaUIPageWPEditor_OnKey(QuadzillaUIPageWPEditor *self, s32 pad, s32 key); /* 0x002809b0 */
void  QuadzillaUIPageWPEditor_ShowTrack(QuadzillaUIPageWPEditor *self);         /* 0x00280f80 */
void  QuadzillaUIPageWPEditor_FreePreviews(QuadzillaUIPageWPEditor *self);      /* 0x002811e0 */
void  QuadzillaUIPageWPEditor_LoadPreviews(QuadzillaUIPageWPEditor *self);      /* 0x00281280 */
s32   QuadzillaUIPageWPEditor_ShowLock(QuadzillaUIPageWPEditor *self);          /* 0x002814b0 */
void  QuadzillaUIPageWPEditor_SetWidgetsX(QuadzillaUIPageWPEditor *self, float x); /* 0x002817a0 */
int   QuadzillaUIPageWPEditor_Tick(QuadzillaUIPageWPEditor *self, float dt);    /* 0x00281960 */
QuadzillaUIPageHOF *QuadzillaUIPageHOF_ctor(QuadzillaUIPageHOF *self, int active); /* 0x00281dd0 */
QuadzillaUIPageHOF *QuadzillaUIPageHOF_dtor(QuadzillaUIPageHOF *self, short flag); /* 0x00281e10 */
QuadzillaUIPageHOF *QuadzillaUIPageHOF_Load(QuadzillaUIPageHOF *self, const char *name,
                                            const char *path, UIManager *manager,
                                            s32 kind);                          /* 0x00281e70 */
void  QuadzillaUIPageHOF_Start(QuadzillaUIPageHOF *self);                       /* 0x00281ec0 */
int   QuadzillaUIPageHOF_OnKey(QuadzillaUIPageHOF *self, s32 pad, s32 key);     /* 0x00281f20 */
int   QuadzillaUIPageHOF_Render3D(QuadzillaUIPageHOF *self);                    /* 0x00282270 */
void  QuadzillaUIPageHOF_ShowTrack(QuadzillaUIPageHOF *self);                   /* 0x002822e0 */
void  QuadzillaUIPageHOF_ShowGroup(QuadzillaUIPageHOF *self);                   /* 0x00282510 */
void  QuadzillaUIPageHOF_ShowRecords(QuadzillaUIPageHOF *self);                 /* 0x00282600 */
void  QuadzillaUIPageHOF_ShowTimes(QuadzillaUIPageHOF *self);                   /* 0x00282640 */
void  QuadzillaUIPageHOF_ShowStunts(QuadzillaUIPageHOF *self);                  /* 0x00283140 */

/* QuadzillaUIPageOptions_Main (vtable 0x45c510) and
   QuadzillaUIPageControllerSelect (vtable 0x45c210) add nothing to
   QuadzillaUIPage (0x560 B) */

/* QuadzillaUIPageJukebox (vtable 0x45c410 : QuadzillaUIPage, 0x578 B): the
   songs in and out of the playlist, one heard */
typedef struct QuadzillaUIPageJukebox {
    QuadzillaUIPage base;           /* +0x000 */
    s32         alpha;              /* +0x560 the songs off (the mover's) (0xff) */
    float       previewWait;        /* +0x564 s before another song is heard */
    s32         alphaDirty;         /* +0x568 the alphas to set (RenderPre3D) */
    s32         changed;            /* +0x56c the playlist changed */
    u32         songs;              /* +0x570 the playlist's songs as bits (the first highest) */
} QuadzillaUIPageJukebox;

/* QuadzillaUIPageSettings_Game (vtable 0x45c310 : QuadzillaUIPage, 0x578 B):
   the volumes, the sound mode, the units, the video mode, the vegetation */
typedef struct QuadzillaUIPageSettings_Game {
    QuadzillaUIPage base;           /* +0x000 */
    float       confirmTime;        /* +0x560 s the video mode is tried (< 0: none) */
    s32         changed;           /* +0x564 */
    s32         videoChanged;       /* +0x568 the video mode to put back on back */
    s32         savedMusic;         /* +0x56c the volumes and mode at the start */
    s32         savedSfx;           /* +0x570 */
    s32         savedMode;          /* +0x574 */
} QuadzillaUIPageSettings_Game;

/* QuadzillaUIPageControllerSettings (vtable 0x45c110 : QuadzillaUIPage,
   0x990 B): a pad's control scheme and vibration */
typedef struct QuadzillaUIPageControllerSettings {
    QuadzillaUIPage base;           /* +0x000 */
    s32         scheme;             /* +0x560 1 .. 4 */
    s32         view;               /* +0x564 1 .. 3: the scheme's picture */
    s32         padGroup;           /* +0x568 the pad's group (7 + the pad) */
    s32         changed;            /* +0x56c */
    char        backgroundNames[4][0x104]; /* +0x570 "<background>_<n>.pst" */
    TextureMap *backgrounds[4];     /* +0x980 */
} QuadzillaUIPageControllerSettings;

QuadzillaUIPage *QuadzillaUIPageOptions_Main_ctor(QuadzillaUIPage *self, int active); /* 0x002835b0 */
QuadzillaUIPage *QuadzillaUIPageOptions_Main_dtor(QuadzillaUIPage *self, short flag); /* 0x002835f0 */
QuadzillaUIPage *QuadzillaUIPageOptions_Main_Load(QuadzillaUIPage *self, const char *name,
                                                  const char *path, UIManager *manager,
                                                  s32 kind);                    /* 0x00283650 */
int   QuadzillaUIPageOptions_Main_OnKey(QuadzillaUIPage *self, s32 pad, s32 key); /* 0x002836a0 */
QuadzillaUIPageJukebox *QuadzillaUIPageJukebox_ctor(QuadzillaUIPageJukebox *self,
                                                    int active);                /* 0x00283820 */
QuadzillaUIPageJukebox *QuadzillaUIPageJukebox_dtor(QuadzillaUIPageJukebox *self,
                                                    short flag);                /* 0x00283870 */
QuadzillaUIPageJukebox *QuadzillaUIPageJukebox_Load(QuadzillaUIPageJukebox *self,
                                                    const char *name, const char *path,
                                                    UIManager *manager, s32 kind); /* 0x002838f0 */
int   QuadzillaUIPageJukebox_RenderPre3D(QuadzillaUIPageJukebox *self);         /* 0x00283980 */
int   QuadzillaUIPageJukebox_Tick(QuadzillaUIPageJukebox *self, float dt);      /* 0x00283a30 */
void  QuadzillaUIPageJukebox_Start(QuadzillaUIPageJukebox *self);               /* 0x00283e10 */
void  QuadzillaUIPageJukebox_CreateControls(QuadzillaUIPageJukebox *self);      /* 0x002842b0 */
void  QuadzillaUIPageJukebox_AddSong(QuadzillaUIPageJukebox *self, s32 i);      /* 0x00284440 */
void  QuadzillaUIPageJukebox_RemoveSong(QuadzillaUIPageJukebox *self, s32 i);   /* 0x00284580 */
int   QuadzillaUIPageJukebox_OnKey(QuadzillaUIPageJukebox *self, s32 pad, s32 key); /* 0x002846c0 */
void  QuadzillaUIPageJukebox_OnDeviceAdded(QuadzillaUIPageJukebox *self,
                                           struct PSXInputDevice *dev, s32 slot); /* 0x00284db0 */
void  QuadzillaUIPageJukebox_OnDeviceRemoved(QuadzillaUIPageJukebox *self,
                                             struct PSXInputDevice *dev, s32 slot); /* 0x00284df0 */
QuadzillaUIPageSettings_Game *QuadzillaUIPageSettings_Game_ctor(QuadzillaUIPageSettings_Game *self,
                                                                int active);    /* 0x00284ed0 */
QuadzillaUIPageSettings_Game *QuadzillaUIPageSettings_Game_dtor(QuadzillaUIPageSettings_Game *self,
                                                                short flag);    /* 0x00284f10 */
QuadzillaUIPageSettings_Game *QuadzillaUIPageSettings_Game_Load(QuadzillaUIPageSettings_Game *self,
                                                                const char *name,
                                                                const char *path,
                                                                UIManager *manager,
                                                                s32 kind);      /* 0x00284f70 */
void  QuadzillaUIPageSettings_Game_Start(QuadzillaUIPageSettings_Game *self);   /* 0x00284fc0 */
int   QuadzillaUIPageSettings_Game_OnKey(QuadzillaUIPageSettings_Game *self, s32 pad,
                                         s32 key);                              /* 0x002852b0 */
void  QuadzillaUIPageSettings_Game_ShowVolumes(QuadzillaUIPageSettings_Game *self); /* 0x00285f20 */
void  QuadzillaUIPageSettings_Game_SetWidgetsX(QuadzillaUIPageSettings_Game *self, float x); /* 0x00285ff0 */
int   QuadzillaUIPageSettings_Game_Tick(QuadzillaUIPageSettings_Game *self, float dt); /* 0x00286220 */
QuadzillaUIPage *QuadzillaUIPageControllerSelect_ctor(QuadzillaUIPage *self, int active); /* 0x00286330 */
QuadzillaUIPage *QuadzillaUIPageControllerSelect_dtor(QuadzillaUIPage *self, short flag); /* 0x00286370 */
QuadzillaUIPage *QuadzillaUIPageControllerSelect_Load(QuadzillaUIPage *self, const char *name,
                                                      const char *path, UIManager *manager,
                                                      s32 kind);                /* 0x002863d0 */
int   QuadzillaUIPageControllerSelect_OnKey(QuadzillaUIPage *self, s32 pad, s32 key); /* 0x00286420 */
int   QuadzillaUIPageControllerSelect_Tick(QuadzillaUIPage *self, float dt);    /* 0x00286510 */
QuadzillaUIPageControllerSettings *QuadzillaUIPageControllerSettings_ctor(
    QuadzillaUIPageControllerSettings *self, int active);                       /* 0x002865c0 */
QuadzillaUIPageControllerSettings *QuadzillaUIPageControllerSettings_dtor(
    QuadzillaUIPageControllerSettings *self, short flag);                       /* 0x00286620 */
QuadzillaUIPageControllerSettings *QuadzillaUIPageControllerSettings_Load(
    QuadzillaUIPageControllerSettings *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x002866d0 */
void  QuadzillaUIPageControllerSettings_Start(QuadzillaUIPageControllerSettings *self); /* 0x00286880 */
int   QuadzillaUIPageControllerSettings_OnKey(QuadzillaUIPageControllerSettings *self, s32 pad,
                                              s32 key);                         /* 0x00286b70 */
void  QuadzillaUIPageControllerSettings_ShowScheme(QuadzillaUIPageControllerSettings *self,
                                                   s32 scheme, s32 view);       /* 0x00287150 */
void  QuadzillaUIPageControllerSettings_StepScheme(QuadzillaUIPageControllerSettings *self,
                                                   s32 next);                   /* 0x00287210 */
void  QuadzillaUIPageControllerSettings_StepView(QuadzillaUIPageControllerSettings *self,
                                                 s32 next);                     /* 0x00287260 */
void  QuadzillaUIPageControllerSettings_Apply(QuadzillaUIPageControllerSettings *self, s32 pad,
                                              s32 scheme);                      /* 0x002872b0 */
void  QuadzillaUIPageControllerSettings_OnDeviceAdded(QuadzillaUIPageControllerSettings *self,
                                                      struct PSXInputDevice *dev, s32 slot); /* 0x002873a0 */
void  QuadzillaUIPageControllerSettings_OnDeviceRemoved(QuadzillaUIPageControllerSettings *self,
                                                        struct PSXInputDevice *dev,
                                                        s32 slot);              /* 0x00287410 */

/* QuadzillaUIPageCredits (vtable 0x45c010 : QuadzillaUIPage, 0x5b8 B): the
   credits' roll over random shots of five random quads, faded in and out */
typedef struct QuadzillaUIPageCredits {
    QuadzillaUIPage base;           /* +0x000 */
    GameObject *scroller;           /* +0x560 a TextScroller ("ui\frontend\credits.txt") */
    ScreenObject *fade;             /* +0x564 "credits_fade_overlay" */
    float       fadeAlpha;          /* +0x568 0 .. 255 (255) */
    float       fadeTime;           /* +0x56c s left of the fade (< 0: none) */
    s32         fadeIn;             /* +0x570 the fade from black (1), else to it */
    float       rollTime;           /* +0x574 s left of the roll */
    UICameraKey **shots;            /* +0x578 [shotCount] two keys each */
    s32         shotCount;          /* +0x57c "NumSets" */
    s32         shot;               /* +0x580 the one shown */
    s32         model;              /* +0x584 the quad shown */
    SoultreeNode *models[5];        /* +0x588 */
    s32         quads[5];           /* +0x59c their quads (-1) */
    UIDamper   *ease;               /* +0x5b0 the shot's camera (4 s) */
} QuadzillaUIPageCredits;

QuadzillaUIPageCredits *QuadzillaUIPageCredits_ctor(QuadzillaUIPageCredits *self,
                                                    int active);                /* 0x002874d0 */
QuadzillaUIPageCredits *QuadzillaUIPageCredits_dtor(QuadzillaUIPageCredits *self,
                                                    short flag);                /* 0x00287570 */
QuadzillaUIPageCredits *QuadzillaUIPageCredits_Load(QuadzillaUIPageCredits *self,
                                                    const char *name, const char *path,
                                                    UIManager *manager, s32 kind); /* 0x002876a0 */
void  QuadzillaUIPageCredits_LoadModels(QuadzillaUIPageCredits *self);          /* 0x00287870 */
void  QuadzillaUIPageCredits_Start(QuadzillaUIPageCredits *self);               /* 0x002879f0 */
s32   QuadzillaUIPageCredits_PickQuad(QuadzillaUIPageCredits *self, s32 i);     /* 0x00287a20 */
int   QuadzillaUIPageCredits_Tick(QuadzillaUIPageCredits *self, float dt);      /* 0x00287c50 */
int   QuadzillaUIPageCredits_Render3D(QuadzillaUIPageCredits *self);            /* 0x002883e0 */
void  QuadzillaUIPageCredits_Slid(QuadzillaUIPageCredits *self);                /* 0x00288430 */
int   QuadzillaUIPageCredits_LoadShots(QuadzillaUIPageCredits *self, const char *path); /* 0x00288490 */
void  QuadzillaUIPageCredits_NextShot(QuadzillaUIPageCredits *self);            /* 0x00288ec0 */
int   QuadzillaUIPageCredits_OnKey(QuadzillaUIPageCredits *self, s32 pad, s32 key); /* 0x00289490 */

/* ==== part 5: the profile pages ==== */

/* QuadzillaUIPageProfile_Main (vtable 0x45bf10 : QuadzillaUIPage, 0x560 B):
   the profile editor's menu - a new profile, the name, load, save, copy,
   delete, view, the cheats */
QuadzillaUIPage *QuadzillaUIPageProfile_Main_ctor(QuadzillaUIPage *self, int active); /* 0x00289510 */
QuadzillaUIPage *QuadzillaUIPageProfile_Main_dtor(QuadzillaUIPage *self, short flag); /* 0x00289550 */
QuadzillaUIPage *QuadzillaUIPageProfile_Main_Load(QuadzillaUIPage *self, const char *name,
                                                  const char *path, UIManager *manager,
                                                  s32 kind);                    /* 0x002895b0 */
int   QuadzillaUIPageProfile_Main_OnKey(QuadzillaUIPage *self, s32 pad, s32 key); /* 0x00289600 */

/* QuadzillaUIPageMemCard (vtable 0x45bcf0 : QuadzillaUIPage, 0x760 B): a
   page that watches the memory cards - each card's slot state and the
   profiles saved on it, polled every 0.25 s (a card being chosen: 1 s
   and its insertion/removal told) */
typedef struct QuadzillaUIPageMemCard {
    QuadzillaUIPage base;           /* +0x000 */
    s32         card;               /* +0x560 the card polled (or chosen) */
    MultiCardSlot cards[4];         /* +0x564 */
    s32         mode;               /* +0x744 MEMCARD_MODE_*: the list shown */
    s32         poll;               /* +0x748 MEMCARD_POLL_* */
    float       pollTimer;          /* +0x74c s to the next poll (< 0: none) */
    s32         cardCount;          /* +0x750 2, 4 with a multitap */
    s32         savedMode;          /* +0x754 kept while a pad is unplugged */
    s32         savedPoll;          /* +0x758 */
    u8          pad75c[4];
} QuadzillaUIPageMemCard;

#define MEMCARD_MODE_NONE       0
#define MEMCARD_MODE_CARDS      1       /* the cards (slot 60 each frame) */
#define MEMCARD_MODE_SAVES      2       /* a card's saves (slot 61) */
#define MEMCARD_POLL_NONE       0
#define MEMCARD_POLL_CHOSEN     1       /* the chosen card watched: in or out */
#define MEMCARD_POLL_ALL        2       /* each card read in turn */

/* QuadzillaUIPageMemCard's own slots (byte offsets) */
#define MEMCARD_SLOT_SHOW_CARDS 0xf8    /* 60 */
#define MEMCARD_SLOT_SHOW_SAVES 0xfc    /* 61 */
#define MEMCARD_SLOT_INSERTED   0x100   /* 62 (s32 card) */
#define MEMCARD_SLOT_REMOVED    0x104   /* 63 (s32 card) */
#define MEMCARD_SLOT_READ_CARD  0x108   /* 64 (s32 card): the profiles found */
#define MEMCARD_SLOT_CARD_COUNT 0x10c   /* 65: the cards in */

/* QuadzillaUIPageProfileNameEntry (vtable 0x45be00 : QuadzillaUIPageMemCard,
   0x780 B): the profile's name typed (or a cheat), then saved to a card */
typedef struct QuadzillaUIPageProfileNameEntry {
    QuadzillaUIPageMemCard base;    /* +0x000 */
    char        name[9];            /* +0x760 the letters typed (8) */
    char        oldName[0xb];       /* +0x769 the profile's at the start */
    s32         cursor;             /* +0x774 the letter edited */
    float       cheatTimer;         /* +0x778 s the cheat's answer shown (< 0: none) */
    u8          pad77c[4];
} QuadzillaUIPageProfileNameEntry;

QuadzillaUIPageProfileNameEntry *QuadzillaUIPageProfileNameEntry_ctor(
    QuadzillaUIPageProfileNameEntry *self, int active);                         /* 0x002899f0 */
QuadzillaUIPageProfileNameEntry *QuadzillaUIPageProfileNameEntry_dtor(
    QuadzillaUIPageProfileNameEntry *self, short flag);                         /* 0x00289a30 */
QuadzillaUIPageProfileNameEntry *QuadzillaUIPageProfileNameEntry_Load(
    QuadzillaUIPageProfileNameEntry *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x00289a90 */
void  QuadzillaUIPageProfileNameEntry_Slid(QuadzillaUIPageProfileNameEntry *self); /* 0x00289b00 */
void  QuadzillaUIPageProfileNameEntry_Start(QuadzillaUIPageProfileNameEntry *self); /* 0x00289b40 */
void  QuadzillaUIPageProfileNameEntry_SetupRace(QuadzillaUIPageProfileNameEntry *self); /* 0x00289d50 */
void  QuadzillaUIPageProfileNameEntry_GoRace(QuadzillaUIPageProfileNameEntry *self); /* 0x0028a150 */
void  QuadzillaUIPageProfileNameEntry_CardInserted(QuadzillaUIPageProfileNameEntry *self,
                                                   s32 card);                   /* 0x0028a1b0 */
void  QuadzillaUIPageProfileNameEntry_CardRemoved(QuadzillaUIPageProfileNameEntry *self,
                                                  s32 card);                    /* 0x0028a220 */
void  QuadzillaUIPageProfileNameEntry_OnDeviceAdded(QuadzillaUIPageProfileNameEntry *self,
                                                    struct PSXInputDevice *dev, s32 slot); /* 0x0028a2d0 */
void  QuadzillaUIPageProfileNameEntry_ShowCards(QuadzillaUIPageProfileNameEntry *self); /* 0x0028a390 */
void  QuadzillaUIPageProfileNameEntry_ShowSaves(QuadzillaUIPageProfileNameEntry *self); /* 0x0028a8e0 */
void  QuadzillaUIPageProfileNameEntry_ShowTitles(QuadzillaUIPageProfileNameEntry *self); /* 0x0028abd0 */
int   QuadzillaUIPageProfileNameEntry_OnKey(QuadzillaUIPageProfileNameEntry *self, s32 pad,
                                            s32 key);                           /* 0x0028adb0 */
int   QuadzillaUIPageProfileNameEntry_Tick(QuadzillaUIPageProfileNameEntry *self, float dt); /* 0x0028bd50 */
void  QuadzillaUIPageProfileNameEntry_ShowName(QuadzillaUIPageProfileNameEntry *self); /* 0x0028c3b0 */
void  QuadzillaUIPageProfileNameEntry_PlaceCursor(QuadzillaUIPageProfileNameEntry *self); /* 0x0028c3f0 */
void  QuadzillaUIPageProfileNameEntry_AddLetter(QuadzillaUIPageProfileNameEntry *self); /* 0x0028c4c0 */
void  QuadzillaUIPageProfileNameEntry_DeleteLetter(QuadzillaUIPageProfileNameEntry *self); /* 0x0028c590 */
void  QuadzillaUIPageProfileNameEntry_LetterUp(QuadzillaUIPageProfileNameEntry *self, s32 i); /* 0x0028c650 */
void  QuadzillaUIPageProfileNameEntry_LetterDown(QuadzillaUIPageProfileNameEntry *self,
                                                 s32 i);                        /* 0x0028c6b0 */
QuadzillaUIPageMemCard *QuadzillaUIPageMemCard_ctor(QuadzillaUIPageMemCard *self, int active); /* 0x0028c700 */
QuadzillaUIPageMemCard *QuadzillaUIPageMemCard_dtor(QuadzillaUIPageMemCard *self, short flag); /* 0x0028c740 */
void  QuadzillaUIPageMemCard_Start(QuadzillaUIPageMemCard *self);               /* 0x0028c7a0 */
int   QuadzillaUIPageMemCard_Tick(QuadzillaUIPageMemCard *self, float dt);      /* 0x0028c880 */
void  QuadzillaUIPageMemCard_CardInserted(QuadzillaUIPageMemCard *self, s32 card); /* 0x0028ca40 */
void  QuadzillaUIPageMemCard_CardRemoved(QuadzillaUIPageMemCard *self, s32 card); /* 0x0028ca50 */
int   QuadzillaUIPageMemCard_Render3D(QuadzillaUIPageMemCard *self);            /* 0x0028ca60 */
void  QuadzillaUIPageMemCard_ShowSaves(QuadzillaUIPageMemCard *self);           /* 0x0028cad0 */
void  QuadzillaUIPageMemCard_ShowCards(QuadzillaUIPageMemCard *self);           /* 0x0028cae0 */
s32   QuadzillaUIPageMemCard_ReadCard(QuadzillaUIPageMemCard *self, s32 card);  /* 0x0028caf0 */
s32   QuadzillaUIPageMemCard_CardCount(QuadzillaUIPageMemCard *self);           /* 0x0028cc10 */
void  QuadzillaUIPageMemCard_OnDeviceAdded(QuadzillaUIPageMemCard *self,
                                           struct PSXInputDevice *dev, s32 slot); /* 0x0028cc50 */
void  QuadzillaUIPageMemCard_OnDeviceRemoved(QuadzillaUIPageMemCard *self,
                                             struct PSXInputDevice *dev, s32 slot); /* 0x0028cc70 */

/* QuadzillaUIPageProfileCopy (vtable 0x45bbe0 : QuadzillaUIPageMemCard,
   0x778 B): a profile copied from a card's save to another */
typedef struct QuadzillaUIPageProfileCopy {
    QuadzillaUIPageMemCard base;    /* +0x000 */
    s32         srcCard;            /* +0x760 */
    s32         srcSave;            /* +0x764 */
    s32         dstCard;            /* +0x768 */
    s32         dstSave;            /* +0x76c */
    s32         choosingSource;     /* +0x770 (1) the source chosen, else the destination */
    s32         copied;             /* +0x774 the copy done (1) */
} QuadzillaUIPageProfileCopy;

QuadzillaUIPageProfileCopy *QuadzillaUIPageProfileCopy_ctor(QuadzillaUIPageProfileCopy *self,
                                                            int active);        /* 0x0028cd00 */
QuadzillaUIPageProfileCopy *QuadzillaUIPageProfileCopy_dtor(QuadzillaUIPageProfileCopy *self,
                                                            short flag);        /* 0x0028cd50 */
QuadzillaUIPageProfileCopy *QuadzillaUIPageProfileCopy_Load(QuadzillaUIPageProfileCopy *self,
                                                            const char *name, const char *path,
                                                            UIManager *manager, s32 kind); /* 0x0028cdb0 */
void  QuadzillaUIPageProfileCopy_Start(QuadzillaUIPageProfileCopy *self);       /* 0x0028ce40 */
int   QuadzillaUIPageProfileCopy_Tick(QuadzillaUIPageProfileCopy *self, float dt); /* 0x0028cf30 */
void  QuadzillaUIPageProfileCopy_CardInserted(QuadzillaUIPageProfileCopy *self, s32 card); /* 0x0028d870 */
void  QuadzillaUIPageProfileCopy_CardRemoved(QuadzillaUIPageProfileCopy *self, s32 card); /* 0x0028d990 */
void  QuadzillaUIPageProfileCopy_OnDeviceAdded(QuadzillaUIPageProfileCopy *self,
                                               struct PSXInputDevice *dev, s32 slot); /* 0x0028da10 */
void  QuadzillaUIPageProfileCopy_OnDeviceRemoved(QuadzillaUIPageProfileCopy *self,
                                                 struct PSXInputDevice *dev, s32 slot); /* 0x0028da70 */
void  QuadzillaUIPageProfileCopy_ShowCards(QuadzillaUIPageProfileCopy *self);   /* 0x0028dba0 */
void  QuadzillaUIPageProfileCopy_ShowSaves(QuadzillaUIPageProfileCopy *self);   /* 0x0028df40 */
void  QuadzillaUIPageProfileCopy_StartCopy(QuadzillaUIPageProfileCopy *self);   /* 0x0028e310 */
void  QuadzillaUIPageProfileCopy_ShowTitles(QuadzillaUIPageProfileCopy *self);  /* 0x0028e5e0 */
int   QuadzillaUIPageProfileCopy_OnKey(QuadzillaUIPageProfileCopy *self, s32 pad, s32 key); /* 0x0028e8d0 */

/* QuadzillaUIPageProfileDelete (vtable 0x45bad0) and
   QuadzillaUIPageProfileLoad (vtable 0x45b9c0): QuadzillaUIPageMemCard
   pages (0x760 B, no fields of their own) - a card's save chosen and
   deleted, or loaded as the first profile */
QuadzillaUIPageMemCard *QuadzillaUIPageProfileDelete_ctor(QuadzillaUIPageMemCard *self, int active); /* 0x0028f390 */
QuadzillaUIPageMemCard *QuadzillaUIPageProfileDelete_dtor(QuadzillaUIPageMemCard *self, short flag); /* 0x0028f3d0 */
QuadzillaUIPageMemCard *QuadzillaUIPageProfileDelete_Load(QuadzillaUIPageMemCard *self,
                                                          const char *name, const char *path,
                                                          UIManager *manager, s32 kind); /* 0x0028f430 */
void  QuadzillaUIPageProfileDelete_Start(QuadzillaUIPageMemCard *self);         /* 0x0028f4c0 */
int   QuadzillaUIPageProfileDelete_Tick(QuadzillaUIPageMemCard *self, float dt); /* 0x0028f5a0 */
void  QuadzillaUIPageProfileDelete_CardInserted(QuadzillaUIPageMemCard *self, s32 card); /* 0x0028f890 */
void  QuadzillaUIPageProfileDelete_CardRemoved(QuadzillaUIPageMemCard *self, s32 card); /* 0x0028f990 */
void  QuadzillaUIPageProfileDelete_OnDeviceAdded(QuadzillaUIPageMemCard *self,
                                                 struct PSXInputDevice *dev, s32 slot); /* 0x0028fa20 */
void  QuadzillaUIPageProfileDelete_OnDeviceRemoved(QuadzillaUIPageMemCard *self,
                                                   struct PSXInputDevice *dev, s32 slot); /* 0x0028fa80 */
void  QuadzillaUIPageProfileDelete_ShowCards(QuadzillaUIPageMemCard *self);     /* 0x0028fbb0 */
void  QuadzillaUIPageProfileDelete_ShowSaves(QuadzillaUIPageMemCard *self);     /* 0x0028ff50 */
void  QuadzillaUIPageProfileDelete_StartDelete(QuadzillaUIPageMemCard *self);   /* 0x002902b0 */
void  QuadzillaUIPageProfileDelete_ShowTitles(QuadzillaUIPageMemCard *self);    /* 0x00290410 */
int   QuadzillaUIPageProfileDelete_OnKey(QuadzillaUIPageMemCard *self, s32 pad, s32 key); /* 0x00290510 */
void  QuadzillaUIPageProfileDelete_ShowMessage(QuadzillaUIPageMemCard *self, s32 msg, s32 buttons,
                                               s32 pad, s32 after, s32 select); /* 0x00290a50 */
QuadzillaUIPageMemCard *QuadzillaUIPageProfileLoad_ctor(QuadzillaUIPageMemCard *self, int active); /* 0x00291420 */
QuadzillaUIPageMemCard *QuadzillaUIPageProfileLoad_dtor(QuadzillaUIPageMemCard *self, short flag); /* 0x00291460 */
QuadzillaUIPageMemCard *QuadzillaUIPageProfileLoad_Load(QuadzillaUIPageMemCard *self,
                                                        const char *name, const char *path,
                                                        UIManager *manager, s32 kind); /* 0x002914c0 */
void  QuadzillaUIPageProfileLoad_Start(QuadzillaUIPageMemCard *self);           /* 0x00291550 */
int   QuadzillaUIPageProfileLoad_Tick(QuadzillaUIPageMemCard *self, float dt);  /* 0x00291630 */
void  QuadzillaUIPageProfileLoad_OnDeviceAdded(QuadzillaUIPageMemCard *self,
                                               struct PSXInputDevice *dev, s32 slot); /* 0x00291a10 */
void  QuadzillaUIPageProfileLoad_OnDeviceRemoved(QuadzillaUIPageMemCard *self,
                                                 struct PSXInputDevice *dev, s32 slot); /* 0x00291a70 */
void  QuadzillaUIPageProfileLoad_CardInserted(QuadzillaUIPageMemCard *self, s32 card); /* 0x00291ba0 */
void  QuadzillaUIPageProfileLoad_CardRemoved(QuadzillaUIPageMemCard *self, s32 card); /* 0x00291ca0 */
void  QuadzillaUIPageProfileLoad_ShowCards(QuadzillaUIPageMemCard *self);       /* 0x00291d30 */
void  QuadzillaUIPageProfileLoad_ShowSaves(QuadzillaUIPageMemCard *self);       /* 0x002920d0 */
void  QuadzillaUIPageProfileLoad_StartLoad(QuadzillaUIPageMemCard *self);       /* 0x00292430 */
void  QuadzillaUIPageProfileLoad_ShowTitles(QuadzillaUIPageMemCard *self);      /* 0x00292580 */
int   QuadzillaUIPageProfileLoad_OnKey(QuadzillaUIPageMemCard *self, s32 pad, s32 key); /* 0x00292680 */
void  QuadzillaUIPageProfileLoad_ShowMessage(QuadzillaUIPageMemCard *self, s32 msg, s32 buttons,
                                             s32 pad, s32 after, s32 select);   /* 0x00292bb0 */

/* QuadzillaUIPageProfileView_Menu (vtable 0x45b8c0 : QuadzillaUIPage,
   0x560 B, no fields of its own): the profile's views chosen */
QuadzillaUIPage *QuadzillaUIPageProfileView_Menu_ctor(QuadzillaUIPage *self, int active); /* 0x002935a0 */
QuadzillaUIPage *QuadzillaUIPageProfileView_Menu_dtor(QuadzillaUIPage *self, short flag); /* 0x002935e0 */
QuadzillaUIPage *QuadzillaUIPageProfileView_Menu_Load(QuadzillaUIPage *self, const char *name,
                                                      const char *path, UIManager *manager,
                                                      s32 kind);                /* 0x00293640 */
int   QuadzillaUIPageProfileView_Menu_OnKey(QuadzillaUIPage *self, s32 pad, s32 key); /* 0x002936c0 */

/* QuadzillaUIPageProfileView_Common (vtable 0x45b7c0 : QuadzillaUIPage,
   0x570 B): the profile views' base - the place kept going to another
   view. QuadzillaUIPageProfileView_Main (vtable 0x45b6c0, 0x570 B) has no
   fields of its own */
typedef struct QuadzillaUIPageProfileView_Common {
    QuadzillaUIPage base;           /* +0x000 */
    s32         placeKept;          /* +0x560 (1) placeGroup, placeIndex set by GoTo */
    s32         placeGroup;         /* +0x564 the pad's group left (-1) */
    s32         placeIndex;         /* +0x568 its selection (-1) */
    u8          pad56c[4];
} QuadzillaUIPageProfileView_Common;

QuadzillaUIPageProfileView_Common *QuadzillaUIPageProfileView_Common_ctor(
    QuadzillaUIPageProfileView_Common *self, int active);                       /* 0x00293880 */
QuadzillaUIPageProfileView_Common *QuadzillaUIPageProfileView_Common_dtor(
    QuadzillaUIPageProfileView_Common *self, short flag);                       /* 0x002938d0 */
QuadzillaUIPageProfileView_Common *QuadzillaUIPageProfileView_Common_Load(
    QuadzillaUIPageProfileView_Common *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x00293930 */
void  QuadzillaUIPageProfileView_Common_Start(QuadzillaUIPageProfileView_Common *self); /* 0x00293970 */
int   QuadzillaUIPageProfileView_Common_OnKey(QuadzillaUIPageProfileView_Common *self, s32 pad,
                                              s32 key);                         /* 0x00293ae0 */
void  QuadzillaUIPageProfileView_Common_GoTo(QuadzillaUIPageProfileView_Common *self, s32 page,
                                             s32 pad);                          /* 0x00293bb0 */
QuadzillaUIPageProfileView_Common *QuadzillaUIPageProfileView_Main_ctor(
    QuadzillaUIPageProfileView_Common *self, int active);                       /* 0x00293c20 */
QuadzillaUIPageProfileView_Common *QuadzillaUIPageProfileView_Main_dtor(
    QuadzillaUIPageProfileView_Common *self, short flag);                       /* 0x00293c60 */
QuadzillaUIPageProfileView_Common *QuadzillaUIPageProfileView_Main_Load(
    QuadzillaUIPageProfileView_Common *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x00293cc0 */
void  QuadzillaUIPageProfileView_Main_ShowStats(QuadzillaUIPageProfileView_Common *self); /* 0x00293d10 */
void  QuadzillaUIPageProfileView_Main_DressRider(QuadzillaUIPageProfileView_Common *self); /* 0x002941e0 */
void  QuadzillaUIPageProfileView_Main_LoadQuad(QuadzillaUIPageProfileView_Common *self); /* 0x00294480 */
void  QuadzillaUIPageProfileView_Main_Start(QuadzillaUIPageProfileView_Common *self); /* 0x00294610 */

/* QuadzillaUIPageProfileView_Champ (vtable 0x45b5c0 : ProfileView_Common,
   0x600 B): "Trophies" - each category's medals, the amateur and pro
   classes' (a gold, silver or bronze row lit, else "none"); back from a
   championship (settings field_1a0c[7] 2) the medal won blinks */
typedef struct QuadzillaUIPageProfileView_Champ {
    QuadzillaUIPageProfileView_Common base; /* +0x000 */
    EventCategory category;         /* +0x570 the championship's (back from one) */
    s32         champClass;         /* +0x5ec its class: 1 amateur (and freestyle), 2 pro */
    GameObject *medal;              /* +0x5f0 the medal won (NULL) */
    float       blink;              /* +0x5f4 the fade's time left (-1 none) */
    s32         blinkIn;            /* +0x5f8 fading in (else out) */
    u8          pad5fc[4];
} QuadzillaUIPageProfileView_Champ;

QuadzillaUIPageProfileView_Champ *QuadzillaUIPageProfileView_Champ_ctor(
    QuadzillaUIPageProfileView_Champ *self, int active);                        /* 0x00294670 */
QuadzillaUIPageProfileView_Champ *QuadzillaUIPageProfileView_Champ_dtor(
    QuadzillaUIPageProfileView_Champ *self, short flag);                        /* 0x002946b0 */
QuadzillaUIPageProfileView_Champ *QuadzillaUIPageProfileView_Champ_Load(
    QuadzillaUIPageProfileView_Champ *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x00294710 */
void  QuadzillaUIPageProfileView_Champ_ListCategories(QuadzillaUIPageProfileView_Champ *self); /* 0x00294760 */
void  QuadzillaUIPageProfileView_Champ_ShowMedals(QuadzillaUIPageProfileView_Champ *self); /* 0x002947f0 */
void  QuadzillaUIPageProfileView_Champ_ClearMedals(QuadzillaUIPageProfileView_Champ *self); /* 0x00294cf0 */
void  QuadzillaUIPageProfileView_Champ_Start(QuadzillaUIPageProfileView_Champ *self); /* 0x00295030 */
int   QuadzillaUIPageProfileView_Champ_Render3D(QuadzillaUIPageProfileView_Champ *self); /* 0x00295870 */
int   QuadzillaUIPageProfileView_Champ_Tick(QuadzillaUIPageProfileView_Champ *self, float dt); /* 0x00295a20 */
int   QuadzillaUIPageProfileView_Champ_OnKey(QuadzillaUIPageProfileView_Champ *self, s32 pad,
                                             s32 key);                          /* 0x00295a80 */
void  QuadzillaUIPageProfileView_Champ_OnDeviceAdded(QuadzillaUIPageProfileView_Champ *self,
                                                     struct PSXInputDevice *dev, s32 slot); /* 0x00295d60 */
void  QuadzillaUIPageProfileView_Champ_OnDeviceRemoved(QuadzillaUIPageProfileView_Champ *self,
                                                       struct PSXInputDevice *dev, s32 slot); /* 0x00295da0 */

/* QuadzillaUIPageProfileView_Event (vtable 0x45b4c0 : ProfileView_Common,
   0x6a0 B): a category's tracks (ten rows shown at a time) and the chosen
   one's records - the amateur and pro classes' summed (races, wins, the
   best lap and race, the longest jump, the favorite quad); in the store
   (the global's field_17d 2) the locked tracks listed, bought with the
   profile's points. Its subclasses pick the category (and L1/R1 the
   neighbouring categories' pages) */
typedef struct QuadzillaUIPageProfileView_Event {
    QuadzillaUIPageProfileView_Common base; /* +0x000 */
    Vec4        rowPos;             /* +0x570 the first row's place (widget 1) */
    s32         rows;               /* +0x580 the tracks listed (-1) */
    s32         firstRow;           /* +0x584 the first one's track (-1) */
    s32         lastRow;            /* +0x588 the last one's (-1) */
    s32        *rowShown;           /* +0x58c [rows] in the ten shown */
    char        bgName[0x104];      /* +0x590 "<background>_r.pst" */
    TextureMap *bgLocked;           /* +0x694 the page's background (a locked track) */
    TextureMap *bgOpen;             /* +0x698 "<background>_r.pst" (an open one) */
    u8          pad69c[4];
} QuadzillaUIPageProfileView_Event;

#define QUIPV_EVENT_ROWS        10      /* rows shown at a time */
#define QUIPV_EVENT_ROW_Y       25      /* a row's height */

QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_Event_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00295e80 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_Event_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x00295ee0 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_Event_Load(
    QuadzillaUIPageProfileView_Event *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x00295f90 */
void  QuadzillaUIPageProfileView_Event_Start(QuadzillaUIPageProfileView_Event *self); /* 0x002960d0 */
void  QuadzillaUIPageProfileView_Event_ListTracks(QuadzillaUIPageProfileView_Event *self); /* 0x00296730 */
void  QuadzillaUIPageProfileView_Event_BuyTrack(QuadzillaUIPageProfileView_Event *self); /* 0x00296ca0 */
int   QuadzillaUIPageProfileView_Event_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                             s32 key);                          /* 0x00296e60 */
void  QuadzillaUIPageProfileView_Event_ShowTrack(QuadzillaUIPageProfileView_Event *self); /* 0x002971f0 */
void  QuadzillaUIPageProfileView_Event_ScrollRows(QuadzillaUIPageProfileView_Event *self,
                                                  s32 unused);                  /* 0x00297ea0 */
void  QuadzillaUIPageProfileView_Event_OnDeviceAdded(QuadzillaUIPageProfileView_Event *self,
                                                     struct PSXInputDevice *dev, s32 slot); /* 0x002981e0 */
void  QuadzillaUIPageProfileView_Event_OnDeviceRemoved(QuadzillaUIPageProfileView_Event *self,
                                                       struct PSXInputDevice *dev, s32 slot); /* 0x00298220 */

/* the category views (QuadzillaUIPageProfileView_Event, 0x6a0 B, no fields of their own):
   ctor, dtor, Start (slot 27: their category), OnKey (slot 28: L1/R1 the
   neighbouring views) */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmNats_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00298300 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmNats_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x00298350 */
void  QuadzillaUIPageProfileView_AmNats_Start(QuadzillaUIPageProfileView_Event *self); /* 0x002983b0 */
int   QuadzillaUIPageProfileView_AmNats_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                              s32 key);                         /* 0x00298410 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProNats_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00298550 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProNats_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x002985a0 */
void  QuadzillaUIPageProfileView_ProNats_Start(QuadzillaUIPageProfileView_Event *self); /* 0x00298600 */
int   QuadzillaUIPageProfileView_ProNats_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                               s32 key);                        /* 0x00298640 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmEnduro_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00298780 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmEnduro_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x002987d0 */
void  QuadzillaUIPageProfileView_AmEnduro_Start(QuadzillaUIPageProfileView_Event *self); /* 0x00298830 */
int   QuadzillaUIPageProfileView_AmEnduro_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                                s32 key);                       /* 0x00298870 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProEnduro_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x002989b0 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProEnduro_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x00298a00 */
void  QuadzillaUIPageProfileView_ProEnduro_Start(QuadzillaUIPageProfileView_Event *self); /* 0x00298a60 */
int   QuadzillaUIPageProfileView_ProEnduro_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                                 s32 key);                      /* 0x00298aa0 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmSx_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00298be0 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmSx_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x00298c30 */
void  QuadzillaUIPageProfileView_AmSx_Start(QuadzillaUIPageProfileView_Event *self); /* 0x00298c90 */
int   QuadzillaUIPageProfileView_AmSx_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                            s32 key);                           /* 0x00298cd0 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProSx_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00298e10 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProSx_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x00298e60 */
void  QuadzillaUIPageProfileView_ProSx_Start(QuadzillaUIPageProfileView_Event *self); /* 0x00298ec0 */
int   QuadzillaUIPageProfileView_ProSx_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                             s32 key);                          /* 0x00298f00 */

/* QuadzillaUIPageProfileView_FreestyleEvent (vtable 0x45adc0 :
   ProfileView_Event, 0x6a0 B, no fields of its own): a freestyle
   category's tracks and the amateur class's stunt records */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_FreestyleEvent_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x00299040 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_FreestyleEvent_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x00299080 */
void  QuadzillaUIPageProfileView_FreestyleEvent_Start(QuadzillaUIPageProfileView_Event *self); /* 0x002990e0 */
int   QuadzillaUIPageProfileView_FreestyleEvent_OnKey(QuadzillaUIPageProfileView_Event *self,
                                                      s32 pad, s32 key);        /* 0x00299790 */
void  QuadzillaUIPageProfileView_FreestyleEvent_ShowTrack(QuadzillaUIPageProfileView_Event *self); /* 0x002999d0 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmStunt_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x0029a030 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_AmStunt_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x0029a080 */
void  QuadzillaUIPageProfileView_AmStunt_Start(QuadzillaUIPageProfileView_Event *self); /* 0x0029a0e0 */
int   QuadzillaUIPageProfileView_AmStunt_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                               s32 key);                        /* 0x0029a120 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProStunt_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x0029a250 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ProStunt_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x0029a2a0 */
void  QuadzillaUIPageProfileView_ProStunt_Start(QuadzillaUIPageProfileView_Event *self); /* 0x0029a300 */
int   QuadzillaUIPageProfileView_ProStunt_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                                s32 key);                       /* 0x0029a340 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ShTracks_ctor(
    QuadzillaUIPageProfileView_Event *self, int active);                        /* 0x0029a470 */
QuadzillaUIPageProfileView_Event *QuadzillaUIPageProfileView_ShTracks_dtor(
    QuadzillaUIPageProfileView_Event *self, short flag);                        /* 0x0029a4c0 */
void  QuadzillaUIPageProfileView_ShTracks_Start(QuadzillaUIPageProfileView_Event *self); /* 0x0029a520 */
int   QuadzillaUIPageProfileView_ShTracks_OnKey(QuadzillaUIPageProfileView_Event *self, s32 pad,
                                                s32 key);                       /* 0x0029a580 */

/* ---- the store (QuadzillaUIPageProfileStore_*): the profile's points
   spent on locked events, quads and gear; in the views (field_1a0c[6] 1)
   the same pages list what is owned ---- */

/* QuadzillaUIPageProfileStore_Games (vtable 0x45a9c0 : ProfileView_Common,
   0x6a0 B): the four categories (an event's open costs its field_4c) */
typedef struct QuadzillaUIPageProfileStore_Games {
    QuadzillaUIPageProfileView_Common base; /* +0x000 */
    Vec4        rowPos;             /* +0x570 the first row's place (widget 1) */
    s32         rows;               /* +0x580 the categories listed (-1) */
    s32         firstRow;           /* +0x584 the first one's (-1) */
    s32         lastRow;            /* +0x588 the last one's (-1) */
    char        bgName[0x104];      /* +0x58c "<background>_r.pst" */
    TextureMap *bgLocked;           /* +0x690 the page's background */
    TextureMap *bgOpen;             /* +0x694 "<background>_r.pst" */
    u8          pad698[8];
} QuadzillaUIPageProfileStore_Games;

/* QuadzillaUIPageProfileStore_ATV (vtable 0x45a8c0 : ProfileView_Common,
   0x6c0 B): the quads (ten rows shown at a time), their stat bars */
typedef struct QuadzillaUIPageProfileStore_ATV {
    QuadzillaUIPageProfileView_Common base; /* +0x000 */
    s32         field_570;          /* +0x570 1 */
    u8          pad574[0xc];
    Vec4        rowPos;             /* +0x580 the first row's place (widget 1) */
    Vec4        barPos;             /* +0x590 the stat labels' place (other widget 0xf) */
    s32         savedQuad;          /* +0x5a0 the first pad's quad shown before (the dtor
                                       selects it again) */
    s32         rows;               /* +0x5a4 the quads listed (-1) */
    s32         firstRow;           /* +0x5a8 (-1) */
    s32         lastRow;            /* +0x5ac (-1) */
    s32        *rowShown;           /* +0x5b0 [rows] in the ten shown */
    char        bgName[0x104];      /* +0x5b4 "<background>_r.pst" */
    TextureMap *bgLocked;           /* +0x6b8 */
    TextureMap *bgOpen;             /* +0x6bc */
} QuadzillaUIPageProfileStore_ATV;

/* QuadzillaUIPageProfileStore_Gear (vtable 0x45a7c0 : ProfileView_Common,
   0x6b0 B): a gear part's items (ten rows shown at a time), the item's
   icon; its subclasses (Jersey, Helmet, Goggle, Glove, Boot; no fields of
   their own) pick the part and L1/R1 the neighbouring parts' pages */
typedef struct QuadzillaUIPageProfileStore_Gear {
    QuadzillaUIPageProfileView_Common base; /* +0x000 */
    s32         field_570;          /* +0x570 1 */
    s32         savedItem;          /* +0x574 the first pad's item of the part before
                                       (the subclass's dtor sets it again) */
    u8          pad578[8];
    Vec4        rowPos;             /* +0x580 the first row's place (widget 1) */
    s32         rows;               /* +0x590 the items listed (-1) */
    s32         firstRow;           /* +0x594 (-1) */
    s32         lastRow;            /* +0x598 (-1) */
    s32        *rowShown;           /* +0x59c [rows] in the ten shown */
    char        bgName[0x104];      /* +0x5a0 "<background>_r.pst" */
    TextureMap *bgLocked;           /* +0x6a4 */
    TextureMap *bgOpen;             /* +0x6a8 */
    u8          pad6ac[4];
} QuadzillaUIPageProfileStore_Gear;

#define QUIPS_ROWS              10      /* rows shown at a time */
#define QUIPS_ROW_Y             25      /* a row's height */
/* the gear pages (the page manager's ids, GoTo's) */
#define QUIPS_PAGE_JERSEY       0x30
#define QUIPS_PAGE_HELMET       0x31
#define QUIPS_PAGE_GOGGLE       0x32
#define QUIPS_PAGE_GLOVE        0x33
#define QUIPS_PAGE_BOOT         0x34
/* the ride info's parts */
#define RIDE_PART_HELMET        0
#define RIDE_PART_JERSEY        1       /* with 6 and 5, the set's other parts */
#define RIDE_PART_GLOVE         2
#define RIDE_PART_BOOT          3
#define RIDE_PART_GOGGLE        4

QuadzillaUIPageProfileStore_Games *QuadzillaUIPageProfileStore_Games_ctor(
    QuadzillaUIPageProfileStore_Games *self, int active);                       /* 0x0029a6c0 */
QuadzillaUIPageProfileStore_Games *QuadzillaUIPageProfileStore_Games_dtor(
    QuadzillaUIPageProfileStore_Games *self, short flag);                       /* 0x0029a720 */
QuadzillaUIPageProfileStore_Games *QuadzillaUIPageProfileStore_Games_Load(
    QuadzillaUIPageProfileStore_Games *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x0029a7c0 */
void  QuadzillaUIPageProfileStore_Games_Start(QuadzillaUIPageProfileStore_Games *self); /* 0x0029a8f0 */
int   QuadzillaUIPageProfileStore_Games_OnKey(QuadzillaUIPageProfileStore_Games *self, s32 pad,
                                              s32 key);                         /* 0x0029add0 */
void  QuadzillaUIPageProfileStore_Games_ListCategories(QuadzillaUIPageProfileStore_Games *self); /* 0x0029b080 */
void  QuadzillaUIPageProfileStore_Games_Buy(QuadzillaUIPageProfileStore_Games *self); /* 0x0029b3b0 */
void  QuadzillaUIPageProfileStore_Games_ShowCategory(QuadzillaUIPageProfileStore_Games *self); /* 0x0029b520 */
QuadzillaUIPageProfileStore_ATV *QuadzillaUIPageProfileStore_ATV_ctor(
    QuadzillaUIPageProfileStore_ATV *self, int active);                         /* 0x0029b8f0 */
QuadzillaUIPageProfileStore_ATV *QuadzillaUIPageProfileStore_ATV_dtor(
    QuadzillaUIPageProfileStore_ATV *self, short flag);                         /* 0x0029b980 */
QuadzillaUIPageProfileStore_ATV *QuadzillaUIPageProfileStore_ATV_Load(
    QuadzillaUIPageProfileStore_ATV *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x0029ba50 */
void  QuadzillaUIPageProfileStore_ATV_Start(QuadzillaUIPageProfileStore_ATV *self); /* 0x0029bb80 */
void  QuadzillaUIPageProfileStore_ATV_ListQuads(QuadzillaUIPageProfileStore_ATV *self); /* 0x0029c100 */
void  QuadzillaUIPageProfileStore_ATV_Buy(QuadzillaUIPageProfileStore_ATV *self); /* 0x0029c4d0 */
int   QuadzillaUIPageProfileStore_ATV_OnKey(QuadzillaUIPageProfileStore_ATV *self, s32 pad,
                                            s32 key);                           /* 0x0029c660 */
void  QuadzillaUIPageProfileStore_ATV_ScrollRows(QuadzillaUIPageProfileStore_ATV *self,
                                                 s32 unused);                   /* 0x0029c950 */
void  QuadzillaUIPageProfileStore_ATV_ShowQuad(QuadzillaUIPageProfileStore_ATV *self); /* 0x0029cc90 */
void  QuadzillaUIPageProfileStore_ATV_ShowBars(QuadzillaUIPageProfileStore_ATV *self); /* 0x0029cfe0 */
void  QuadzillaUIPageProfileStore_ATV_ClearBars(QuadzillaUIPageProfileStore_ATV *self); /* 0x0029d180 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Gear_ctor(
    QuadzillaUIPageProfileStore_Gear *self, int active);                        /* 0x0029d2f0 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Gear_dtor(
    QuadzillaUIPageProfileStore_Gear *self, short flag);                        /* 0x0029d360 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Gear_Load(
    QuadzillaUIPageProfileStore_Gear *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x0029d410 */
void  QuadzillaUIPageProfileStore_Gear_Start(QuadzillaUIPageProfileStore_Gear *self); /* 0x0029d540 */
void  QuadzillaUIPageProfileStore_Gear_ListItems(QuadzillaUIPageProfileStore_Gear *self, s32 part); /* 0x0029d610 */
void  QuadzillaUIPageProfileStore_Gear_Buy(QuadzillaUIPageProfileStore_Gear *self, s32 part); /* 0x0029daa0 */
int   QuadzillaUIPageProfileStore_Gear_OnKey(QuadzillaUIPageProfileStore_Gear *self, s32 pad,
                                             s32 key);                          /* 0x0029dd10 */
void  QuadzillaUIPageProfileStore_Gear_ShowItem(QuadzillaUIPageProfileStore_Gear *self, s32 part); /* 0x0029dd20 */
void  QuadzillaUIPageProfileStore_Gear_ScrollRows(QuadzillaUIPageProfileStore_Gear *self,
                                                  s32 unused);                  /* 0x0029e1e0 */

/* the gear part pages (QuadzillaUIPageProfileStore_Gear, 0x6b0 B, no fields
   of their own): ctor (the caption), dtor (the part's item set back),
   Start (slot 27: the part listed), OnKey (slot 28: L1/R1 the neighbouring
   parts' pages, the rows, X the item bought) */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Jersey_ctor(
    QuadzillaUIPageProfileStore_Gear *self, int active);                  /* 0x0029e520 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Jersey_dtor(
    QuadzillaUIPageProfileStore_Gear *self, short flag);                  /* 0x0029e570 */
void  QuadzillaUIPageProfileStore_Jersey_Start(QuadzillaUIPageProfileStore_Gear *self); /* 0x0029e630 */
int   QuadzillaUIPageProfileStore_Jersey_OnKey(QuadzillaUIPageProfileStore_Gear *self, s32 pad,
                                            s32 key);                          /* 0x0029eb20 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Helmet_ctor(
    QuadzillaUIPageProfileStore_Gear *self, int active);                  /* 0x0029ef00 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Helmet_dtor(
    QuadzillaUIPageProfileStore_Gear *self, short flag);                  /* 0x0029ef50 */
void  QuadzillaUIPageProfileStore_Helmet_Start(QuadzillaUIPageProfileStore_Gear *self); /* 0x0029efd0 */
int   QuadzillaUIPageProfileStore_Helmet_OnKey(QuadzillaUIPageProfileStore_Gear *self, s32 pad,
                                            s32 key);                          /* 0x0029f470 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Goggle_ctor(
    QuadzillaUIPageProfileStore_Gear *self, int active);                  /* 0x0029f7b0 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Goggle_dtor(
    QuadzillaUIPageProfileStore_Gear *self, short flag);                  /* 0x0029f800 */
void  QuadzillaUIPageProfileStore_Goggle_Start(QuadzillaUIPageProfileStore_Gear *self); /* 0x0029f880 */
int   QuadzillaUIPageProfileStore_Goggle_OnKey(QuadzillaUIPageProfileStore_Gear *self, s32 pad,
                                            s32 key);                          /* 0x0029fd20 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Glove_ctor(
    QuadzillaUIPageProfileStore_Gear *self, int active);                   /* 0x002a0060 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Glove_dtor(
    QuadzillaUIPageProfileStore_Gear *self, short flag);                   /* 0x002a00b0 */
void  QuadzillaUIPageProfileStore_Glove_Start(QuadzillaUIPageProfileStore_Gear *self); /* 0x002a0130 */
int   QuadzillaUIPageProfileStore_Glove_OnKey(QuadzillaUIPageProfileStore_Gear *self, s32 pad,
                                            s32 key);                          /* 0x002a05d0 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Boot_ctor(
    QuadzillaUIPageProfileStore_Gear *self, int active);                    /* 0x002a0910 */
QuadzillaUIPageProfileStore_Gear *QuadzillaUIPageProfileStore_Boot_dtor(
    QuadzillaUIPageProfileStore_Gear *self, short flag);                    /* 0x002a0960 */
void  QuadzillaUIPageProfileStore_Boot_Start(QuadzillaUIPageProfileStore_Gear *self); /* 0x002a09e0 */
int   QuadzillaUIPageProfileStore_Boot_OnKey(QuadzillaUIPageProfileStore_Gear *self, s32 pad,
                                            s32 key);                          /* 0x002a0e80 */

/* QuadzillaUIPageProfileStore_Menu (vtable 0x45a1c0 : QuadzillaUIPage,
   0x560 B, no fields of its own): "Unlock Items" - the store's pages;
   back, a complete profile's reward (once) */
QuadzillaUIPage *QuadzillaUIPageProfileStore_Menu_ctor(QuadzillaUIPage *self, int active); /* 0x002a11c0 */
QuadzillaUIPage *QuadzillaUIPageProfileStore_Menu_dtor(QuadzillaUIPage *self, short flag); /* 0x002a1200 */
QuadzillaUIPage *QuadzillaUIPageProfileStore_Menu_Load(QuadzillaUIPage *self, const char *name,
                                                       const char *path, UIManager *manager,
                                                       s32 kind);              /* 0x002a1260 */
void  QuadzillaUIPageProfileStore_Menu_Start(QuadzillaUIPage *self);           /* 0x002a12c0 */
int   QuadzillaUIPageProfileStore_Menu_OnKey(QuadzillaUIPage *self, s32 pad, s32 key); /* 0x002a1310 */

/* ---- part 8: the network pages ---- */

/* QuadzillaUIPageSettings_Connection (vtable 0x45a0c0 : QuadzillaUIPage,
   0x580 B): the network configurations on the memory card ("mc0:"); X
   connects with the one chosen - online (the hardware, then the Medius
   and MGCL logins) or on a LAN */
typedef struct QuadzillaUIPageSettings_Connection {
    QuadzillaUIPage base;           /* +0x000 */
    s32         configUsed[6];      /* +0x560 a row's configuration there */
    s32         state;              /* +0x578 QUIPC_STATE_* */
    s32         loginState;         /* +0x57c online: QUIPC_LOGIN_* */
} QuadzillaUIPageSettings_Connection;

#define QUIPC_STATE_IDLE        0
#define QUIPC_STATE_CONNECTING  1       /* the hardware brought up */
#define QUIPC_STATE_DISCONNECTING 2
#define QUIPC_STATE_LOGGING_IN  3
#define QUIPC_STATE_CONNECTED   9       /* on to the LAN page */
#define QUIPC_LOGIN_MEDIUS      4       /* the Medius login asked */
#define QUIPC_LOGIN_MGCL        5
#define QUIPC_LOGIN_MGCL_WAIT   6
#define QUIPC_LOGIN_DONE        7       /* on to the lobby */
#define QUIPC_LOGIN_FAILED      8
#define QUIPC_LOGIN_OVER        9

QuadzillaUIPageSettings_Connection *QuadzillaUIPageSettings_Connection_ctor(
    QuadzillaUIPageSettings_Connection *self, int active);                      /* 0x002a1540 */
QuadzillaUIPageSettings_Connection *QuadzillaUIPageSettings_Connection_dtor(
    QuadzillaUIPageSettings_Connection *self, short flag);                      /* 0x002a1580 */
QuadzillaUIPageSettings_Connection *QuadzillaUIPageSettings_Connection_Load(
    QuadzillaUIPageSettings_Connection *self, const char *name, const char *path,
    UIManager *manager, s32 kind);                                              /* 0x002a15e0 */
void  QuadzillaUIPageSettings_Connection_Start(QuadzillaUIPageSettings_Connection *self); /* 0x002a1630 */
s32   QuadzillaUIPageSettings_Connection_ListConfigs(QuadzillaUIPageSettings_Connection *self); /* 0x002a1690 */
s32   QuadzillaUIPageSettings_Connection_ShowConfigs(QuadzillaUIPageSettings_Connection *self); /* 0x002a1990 */
void  QuadzillaUIPageSettings_Connection_Back(QuadzillaUIPageSettings_Connection *self, s32 n); /* 0x002a1b40 */
int   QuadzillaUIPageSettings_Connection_OnKey(QuadzillaUIPageSettings_Connection *self, s32 pad,
                                               s32 key);                        /* 0x002a1b60 */
void  QuadzillaUIPageSettings_Connection_PollConnect(QuadzillaUIPageSettings_Connection *self); /* 0x002a1f40 */
void  QuadzillaUIPageSettings_Connection_PollDisconnect(QuadzillaUIPageSettings_Connection *self); /* 0x002a2150 */
void  QuadzillaUIPageSettings_Connection_PollLogin(QuadzillaUIPageSettings_Connection *self); /* 0x002a21a0 */
int   QuadzillaUIPageSettings_Connection_Tick(QuadzillaUIPageSettings_Connection *self, float dt); /* 0x002a23d0 */
void  QuadzillaUIPageSettings_Connection_ShowMessage(QuadzillaUIPageSettings_Connection *self,
                                                     s32 message, s32 buttons, s32 pad, s32 after,
                                                     s32 select);               /* 0x002a2740 */

/* the lobby chat's message log (0x24 B): a ring of lines, each a name
   (gold) and its message, wrapped */
typedef struct LobbyChatLog {
    ScreenText **texts;             /* +0x00 [lines] the messages */
    ScreenText **names;             /* +0x04 [lines] */
    s32         lineHeight;         /* +0x08 the font's "A" */
    s32         lines;              /* +0x0c */
    s32         top;                /* +0x10 */
    s32         x;                  /* +0x14 */
    s32         width;              /* +0x18 */
    s32         first;              /* +0x1c the ring's top line */
    s32         used;               /* +0x20 */
} LobbyChatLog;

/* the chat's input line (0x14 B): the text typed, wrapped over its lines */
typedef struct LobbyChatInput {
    ScreenText **lines;             /* +0x00 [count] */
    s32         count;              /* +0x04 */
    s32         top;                /* +0x08 */
    s32         x;                  /* +0x0c */
    s32         width;              /* +0x10 */
} LobbyChatInput;

/* the lobby's chat (0x94 B; the Medius connection's chat holder's +0x70):
   the log, the line typed (on the pad, a character cycled; or a USB
   keyboard, keys repeated), the birth year asked first (no chat under 14) */
typedef struct LobbyChat {
    void       *input;              /* +0x00 the connection's chat line (ChatInput_*) */
    s32         active;             /* +0x04 */
    char        name[0x20];         /* +0x08 */
    s32         group;              /* +0x28 the page's group it takes (-1) */
    UIPage     *page;               /* +0x2c */
    LobbyChatLog *log;              /* +0x30 Build's */
    LobbyChatInput *line;           /* +0x34 */
    ScreenText *playerName;         /* +0x38 the first profile's */
    ScreenText *label;              /* +0x3c "Chat:" */
    ScreenText *prompt;             /* +0x40 the birth year asked */
    ScreenText *notice[2];          /* +0x44 the age check's answer */
    u8          askYear;            /* +0x4c (1) the year asked before chatting */
    u8          pad4d[3];
    s32         ageResult;          /* +0x50 LOBBYCHAT_AGE_* */
    float       noticeTime;         /* +0x54 s the answer stays (-1) */
    u32         charset;            /* +0x58 LOBBYCHAT_CHARS_* offered (1: digits) */
    s32         repeating;          /* +0x5c a keyboard key held */
    s32         key[5];             /* +0x60 its event */
    s32         key2[6];            /* +0x74 */
    float       repeatDelay;        /* +0x8c 0.3 s before the first repeat */
    float       repeatRate;         /* +0x90 0.06 s between repeats */
} LobbyChat;

#define LOBBYCHAT_CHARS_DIGITS  0x01
#define LOBBYCHAT_CHARS_UPPER   0x02
#define LOBBYCHAT_CHARS_LOWER   0x04
#define LOBBYCHAT_CHARS_PUNCT   0x08
#define LOBBYCHAT_CHARS_SPACE   0x10
#define LOBBYCHAT_AGE_TIMEOUT   1       /* the clock not read */
#define LOBBYCHAT_AGE_NO_CLOCK  2       /* its battery dead */
#define LOBBYCHAT_AGE_INVALID   3
#define LOBBYCHAT_AGE_FUTURE    4
#define LOBBYCHAT_AGE_YOUNG     5       /* under 14 */
#define LOBBYCHAT_AGE_OK        6

LobbyChatLog *LobbyChatLog_ctor(LobbyChatLog *self, s32 top, s32 x, s32 width, s32 height); /* 0x002a2820 */
LobbyChatLog *LobbyChatLog_dtor(LobbyChatLog *self, short flag);                /* 0x002a2a90 */
void  LobbyChatLog_Scroll(LobbyChatLog *self, s32 first);                       /* 0x002a2b70 */
s32   LobbyChatLog_NextLine(LobbyChatLog *self);                                /* 0x002a2c40 */
void  LobbyChatLog_Add(LobbyChatLog *self, const char *name, const char *text); /* 0x002a2ca0 */
void  LobbyChatLog_Clear(LobbyChatLog *self);                                   /* 0x002a2df0 */
int   LobbyChatLog_Render(LobbyChatLog *self);                                  /* 0x002a2ea0 */
LobbyChatInput *LobbyChatInput_ctor(LobbyChatInput *self, s32 top, s32 x, s32 width,
                                    s32 height);                                /* 0x002a2f40 */
LobbyChatInput *LobbyChatInput_dtor(LobbyChatInput *self, short flag);          /* 0x002a3120 */
void  LobbyChatInput_SetText(LobbyChatInput *self, const char *text);           /* 0x002a31d0 */
int   LobbyChatInput_Render(LobbyChatInput *self);                              /* 0x002a32b0 */
LobbyChat *LobbyChat_ctor(LobbyChat *self, const char *name, void *input);      /* 0x002a3330 */
LobbyChat *LobbyChat_dtor(LobbyChat *self, short flag);                         /* 0x002a33b0 */
void  LobbyChat_Build(LobbyChat *self);                                         /* 0x002a3410 */
void  LobbyChat_ShowName(LobbyChat *self);                                      /* 0x002a3820 */
void  LobbyChat_Close(LobbyChat *self);                                         /* 0x002a3860 */
void  LobbyChat_SetPage(LobbyChat *self, UIPage *page, s32 group);              /* 0x002a39a0 */
int   LobbyChat_OnKey(LobbyChat *self, s32 pad, s32 key);                       /* 0x002a39e0 */
void  LobbyChat_NextChar(LobbyChat *self);                                      /* 0x002a3fa0 */
void  LobbyChat_PrevChar(LobbyChat *self);                                      /* 0x002a40a0 */
int   LobbyChat_CharAllowed(LobbyChat *self, u8 c);                             /* 0x002a41a0 */
s32   LobbyChat_CheckYear(LobbyChat *self, const char *text);                   /* 0x002a42f0 */
int   LobbyChat_KeyDown(LobbyChat *self, s32 *ev, s32 *ev2);                    /* 0x002a4430 */
int   LobbyChat_TypeKey(LobbyChat *self, s32 *ev, s32 *ev2);                    /* 0x002a44e0 */
int   LobbyChat_Render(LobbyChat *self);                                        /* 0x002a4780 */
int   LobbyChat_Tick(LobbyChat *self, float dt);                                /* 0x002a48a0 */
void  LobbyChat_Show(LobbyChat *self);                                          /* 0x002a4a10 */
void  LobbyChat_Hide(LobbyChat *self);                                          /* 0x002a4ae0 */
void  LobbyChat_Add(LobbyChat *self, const char *name, const char *text);       /* 0x002a4b20 */
void  LobbyChat_Clear(LobbyChat *self);                                         /* 0x002a4b50 */

/* QuadzillaUIPageLobby (vtable 0x459fc0 : QuadzillaUIPage, 0x5b0 B): the
   online games list (Medius), its chat; a game joined or hosted (MGCL),
   its panel; the host starts it */
typedef struct QuadzillaUIPageLobby {
    QuadzillaUIPage base;           /* +0x000 */
    NetTimer    timer;              /* +0x560 10 s: the connection's state 5 cleared */
    s32         alpha;              /* +0x578 the rows' with the panel up (0x60) */
    s32         field_57c;          /* +0x57c */
    s32         panelOn;            /* +0x580 the game's panel shown */
    u8          mode;               /* +0x584 QUIPL_* */
    u8          pad585[3];
    void       *shownList;          /* +0x588 the connection's games list shown */
    ParameterBlock *rowStyle;       /* +0x58c "ui\frontend\uiGmLst.txt"'s "Widget 1" */
    ScreenText *title;              /* +0x590 "Active Games:" */
    ScreenText *count;              /* +0x594 their number */
    s32         joinDelay;          /* +0x598 frames before the join (30) */
    s32         hostDelay;          /* +0x59c frames before the game is made (30) */
    s32         actPad;             /* +0x5a0 the pad that asked */
    UIControl  *actRow;             /* +0x5a4 the row joined */
    struct QuadzillaUILobbyGameInfoPanel *panel; /* +0x5a8 the game's panel (0x930 B) */
    u8          pad5ac[4];
} QuadzillaUIPageLobby;

#define QUIPL_BROWSING          0
#define QUIPL_JOINING           1
#define QUIPL_HOSTING           2
#define QUIPL_IN_GAME           3
#define QUIPL_STARTED           4

QuadzillaUIPageLobby *QuadzillaUIPageLobby_ctor(QuadzillaUIPageLobby *self, int active); /* 0x002a4bb0 */
QuadzillaUIPageLobby *QuadzillaUIPageLobby_dtor(QuadzillaUIPageLobby *self, short flag); /* 0x002a4c40 */
s32   QuadzillaUIPageLobby_Release(QuadzillaUIPageLobby *self);                 /* 0x002a4cf0 */
QuadzillaUIPageLobby *QuadzillaUIPageLobby_Load(QuadzillaUIPageLobby *self, const char *name,
                                                const char *path, UIManager *manager,
                                                s32 kind);                     /* 0x002a4d30 */
int   QuadzillaUIPageLobby_Render3D(QuadzillaUIPageLobby *self);                /* 0x002a4f60 */
void  QuadzillaUIPageLobby_Start(QuadzillaUIPageLobby *self);                   /* 0x002a5390 */
void  QuadzillaUIPageLobby_LoadRowStyle(QuadzillaUIPageLobby *self);            /* 0x002a56b0 */
void  QuadzillaUIPageLobby_ListGames(QuadzillaUIPageLobby *self);               /* 0x002a5720 */
void  QuadzillaUIPageLobby_SetButtons(QuadzillaUIPageLobby *self, s32 kind);    /* 0x002a5910 */
int   QuadzillaUIPageLobby_OnKey(QuadzillaUIPageLobby *self, s32 pad, s32 key); /* 0x002a5fd0 */
int   QuadzillaUIPageLobby_KeyDown(QuadzillaUIPageLobby *self, s32 *ev, s32 *ev2); /* 0x002a6610 */
void  QuadzillaUIPageLobby_GoTo(QuadzillaUIPageLobby *self, s32 page, s32 keepSel, s32 kind); /* 0x002a6680 */
void  QuadzillaUIPageLobby_Back(QuadzillaUIPageLobby *self, s32 n);             /* 0x002a66f0 */
int   QuadzillaUIPageLobby_Tick(QuadzillaUIPageLobby *self, float dt);          /* 0x002a6740 */
int   QuadzillaUIPageLobby_OnPacket(QuadzillaUIPageLobby *self, const u8 *packet); /* 0x002a6ae0 */
void  QuadzillaUIPageLobby_TakePeers(QuadzillaUIPageLobby *self);               /* 0x002a6c40 */

/* a LAN game's answer to a query (0x5c B) */
typedef struct LanGameInfo {
    char        addr[0x10];         /* +0x00 the host's */
    s32         closed;             /* +0x10 no joining */
    s32         players;            /* +0x14 */
    char        name[0x40];         /* +0x18 */
    s32         kind;               /* +0x58 1 race (the LAN connection's) */
} LanGameInfo;

/* a LAN game found (0x78 B) */
typedef struct LanGame {
    char        addr[0x10];         /* +0x00 the host's (the key) */
    s32         field_10;           /* +0x10 */
    s32         queried;            /* +0x14 its info asked */
    s32         answered;           /* +0x18 info filled */
    LanGameInfo info;               /* +0x1c */
} LanGame;

/* QuadzillaUIPageLANParty (vtable 0x459ea0 : QuadzillaUIPage, the LAN
   connection's listener at +0x560 (0x459f98); 0x5e0 B): the LAN games
   found (each asked for its info), one joined or hosted with its panel;
   the host starts it */
typedef struct QuadzillaUIPageLANParty {
    QuadzillaUIPage base;           /* +0x000 */
    void      **listener;           /* +0x560 the LAN connection's (its vptr) */
    ContainerList games;            /* +0x564 ContainerList<LanGame> (5, 0x10) */
    NetTimer    joinTimer;          /* +0x578 15 s for a join's answer */
    NetTimer    timer;              /* +0x590 */
    s32         alpha;              /* +0x5a8 the rows' with the panel up (0xff) */
    s32         field_5ac;          /* +0x5ac */
    s32         panelOn;            /* +0x5b0 */
    u8          mode;               /* +0x5b4 QUIPN_* */
    u8          pad5b5[3];
    s32         dirty;              /* +0x5b8 the games to list again */
    ParameterBlock *rowStyle;       /* +0x5bc */
    s32         joinIndex;          /* +0x5c0 the game asked to join (-1) */
    ContainerList replies;          /* +0x5c4 the peers' packets (2) not placed yet (0x2c B
                                       each) */
    struct QuadzillaUILobbyGameInfoPanel *panel; /* +0x5d8 the game's panel */
    u8          pad5dc[4];
} QuadzillaUIPageLANParty;

#define QUIPN_BROWSING          0
#define QUIPN_HOST_STARTING     1
#define QUIPN_HOSTING           2
#define QUIPN_JOIN_ASKED        3       /* the host's answer waited for */
#define QUIPN_JOINED            4
#define QUIPN_JOIN_FAILED       5
#define QUIPN_JOIN_OK           6       /* the join made next */
#define QUIPN_LEAVING           7

QuadzillaUIPageLANParty *QuadzillaUIPageLANParty_ctor(QuadzillaUIPageLANParty *self, int active); /* 0x002a6d70 */
QuadzillaUIPageLANParty *QuadzillaUIPageLANParty_dtor(QuadzillaUIPageLANParty *self, short flag); /* 0x002a6e80 */
s32   QuadzillaUIPageLANParty_Release(QuadzillaUIPageLANParty *self);           /* 0x002a6f50 */
QuadzillaUIPageLANParty *QuadzillaUIPageLANParty_Load(QuadzillaUIPageLANParty *self,
                                                      const char *name, const char *path,
                                                      UIManager *manager, s32 kind); /* 0x002a6f90 */
int   QuadzillaUIPageLANParty_Render3D(QuadzillaUIPageLANParty *self);          /* 0x002a7050 */
void  QuadzillaUIPageLANParty_Start(QuadzillaUIPageLANParty *self);             /* 0x002a73a0 */
void  QuadzillaUIPageLANParty_LoadRowStyle(QuadzillaUIPageLANParty *self);      /* 0x002a7610 */
void  QuadzillaUIPageLANParty_ListGames(QuadzillaUIPageLANParty *self);         /* 0x002a7680 */
int   QuadzillaUIPageLANParty_OnKey(QuadzillaUIPageLANParty *self, s32 pad, s32 key); /* 0x002a7830 */
int   QuadzillaUIPageLANParty_Tick(QuadzillaUIPageLANParty *self, float dt);    /* 0x002a7e10 */
void  QuadzillaUIPageLANParty_FreeReplies(QuadzillaUIPageLANParty *self);       /* 0x002a81e0 */
void  QuadzillaUIPageLANParty_ApplyReplies(QuadzillaUIPageLANParty *self);      /* 0x002a8230 */
int   QuadzillaUIPageLANParty_TakeReply(QuadzillaUIPageLANParty *self, const u8 *packet); /* 0x002a82c0 */
int   QuadzillaUIPageLANParty_OnPacket(QuadzillaUIPageLANParty *self, const u8 *packet); /* 0x002a8350 */
void  QuadzillaUIPageLANParty_TakePeers(QuadzillaUIPageLANParty *self);         /* 0x002a8480 */
void  QuadzillaUIPageLANParty_Refresh(QuadzillaUIPageLANParty *self);           /* 0x002a8550 */
void  QuadzillaUIPageLANParty_OnGameFound(QuadzillaUIPageLANParty *self, const s32 *addr); /* 0x002a8590 */
void  QuadzillaUIPageLANParty_OnGameInfo(QuadzillaUIPageLANParty *self, const LanGameInfo *info); /* 0x002a8600 */
void  QuadzillaUIPageLANParty_SetButtons(QuadzillaUIPageLANParty *self, s32 kind); /* 0x002a8810 */

/* a scrolled text's view (0x28 B; QuadzillaUIOnlineLegal's): the text
   broken into lines, a window of them shown in a ring of screen texts */
typedef struct UITextView {
    ScreenText **texts;             /* +0x00 [count] */
    s32         lineHeight;         /* +0x04 */
    s32         count;              /* +0x08 */
    s32         top;                /* +0x0c */
    s32         x;                  /* +0x10 */
    s32         width;              /* +0x14 */
    s32         first;              /* +0x18 the ring's top */
    s32         scroll;             /* +0x1c the first line shown */
    ContainerList *lines;           /* +0x20 ContainerList<char *> (0x32, 0x10) */
    ScreenTextFont *font;           /* +0x24 */
} UITextView;

UITextView *UITextView_ctor(UITextView *self, s32 top, s32 x, s32 width, s32 height); /* 0x002a8e80 */
UITextView *UITextView_dtor(UITextView *self, short flag);                      /* 0x002a9090 */
void  UITextView_Place(UITextView *self, s32 first);                            /* 0x002a9190 */
void  UITextView_SetText(UITextView *self, const char *text);                   /* 0x002a9220 */
void  UITextView_Up(UITextView *self);                                          /* 0x002a9380 */
void  UITextView_Down(UITextView *self);                                        /* 0x002a9410 */
s32   UITextView_Positions(UITextView *self);                                   /* 0x002a94d0 */
int   UITextView_Render(UITextView *self);                                      /* 0x002a9500 */

/* ==== part 9: the online legal page, the trophy, the memory card alert, the
   hockey teams, the TU's tail ==== */

/* QuadzillaUIOnlineLegal (vtable 0x459da0 : QuadzillaUIPage, 0x2c88 B): the
   service's usage policy (Accept / Decline) asked for online, then its
   announcements, in a scrolled view */
typedef struct QuadzillaUIOnlineLegal {
    QuadzillaUIPage base;           /* +0x0000 */
    UITextView *view;               /* +0x0560 */
    char        text[0x2710];       /* +0x0564 the policy's / announcements' (10000) */
    u8          pad2c74[4];
    s32         length;             /* +0x2c78 */
    s32         announcements;      /* +0x2c7c the announcements added */
    s32         state;              /* +0x2c80 QUIOL_STATE_* */
    u8          pad2c84[4];
} QuadzillaUIOnlineLegal;

#define QUIOL_STATE_NONE        0
#define QUIOL_STATE_POLICY_ASKED 1      /* the policy asked for */
#define QUIOL_STATE_POLICY      2       /* shown: Accept or Decline */
#define QUIOL_STATE_NEWS_ASKED  3       /* accepted: the announcements asked for */
#define QUIOL_STATE_NEWS        4       /* shown: Next goes on */
#define QUIOL_STATE_FAILED      5

/* a Medius policy / announcements request (0x2c B) */
typedef struct MediusTextRequest {
    char        messageId[0x15];    /* +0x00 "1" */
    char        sessionKey[0x13];   /* +0x15 */
    s32         arg;                /* +0x28 the policy kind (0 usage) / the application (0x282c) */
} MediusTextRequest;

/* QuadzillaUIPageTrophy (vtable 0x459ca0 : QuadzillaUIPage, 0x568 B): a
   championship won (settings field_1a0c[4]: 0xb / 1 first, 0xc / 2 second,
   0xe / 4 third; 8 the isles opened), its turning trophy and the points */
typedef struct QuadzillaUIPageTrophy {
    QuadzillaUIPage base;           /* +0x000 */
    GameObject *trophy;             /* +0x560 the medal's UIWidgetSoultreeRotate */
    float       turnBack;           /* +0x564 s the turn is held reversed */
} QuadzillaUIPageTrophy;

/* QuadzillaUIPageMemoryCard (vtable 0x459ba0 : QuadzillaUIPage, 0x568 B): the
   start-up check for a card with room for the save */
typedef struct QuadzillaUIPageMemoryCard {
    QuadzillaUIPage base;           /* +0x000 */
    s32         frames;             /* +0x560 drawn (the fade in after the buffers') */
    u8          pad564[4];
} QuadzillaUIPageMemoryCard;

/* QuadzillaUIPageHockeyTeamSelect (vtable 0x459aa0 : QuadzillaUIPage,
   0x5f8 B): each pad's rider moved left (team 0) or right (team 1) */
typedef struct QuadzillaUIPageHockeyTeamSelect {
    QuadzillaUIPage base;           /* +0x000 */
    float       fromX[4];           /* +0x560 a pad's rider's x as it set off */
    float       toX[4];             /* +0x570 its x to reach (-8.5, 0, 8.5) */
    s32         connected[4];       /* +0x580 */
    s32         team[4];            /* +0x590 -1 none */
    s32         alpha[4];           /* +0x5a0 the name's (0xeb; 0x60 unplugged) */
    float       nameFromX[4];       /* +0x5b0 */
    float       nameToX[4];         /* +0x5c0 (72, 288, 504) */
    UIDamper   *damper[4];          /* +0x5d0 the move's (0.17 s) */
    ScreenObject *names[4];         /* +0x5e0 "playername<n>_h" */
    s32         started;            /* +0x5f0 Apply done */
    u8          pad5f4[4];
} QuadzillaUIPageHockeyTeamSelect;

QuadzillaUIOnlineLegal *QuadzillaUIOnlineLegal_ctor(QuadzillaUIOnlineLegal *self, int active); /* 0x002a9590 */
QuadzillaUIOnlineLegal *QuadzillaUIOnlineLegal_dtor(QuadzillaUIOnlineLegal *self, short flag); /* 0x002a9600 */
QuadzillaUIOnlineLegal *QuadzillaUIOnlineLegal_Load(QuadzillaUIOnlineLegal *self, const char *name,
                                                    const char *path, UIManager *manager,
                                                    s32 kind);                  /* 0x002a9670 */
void  QuadzillaUIOnlineLegal_Start(QuadzillaUIOnlineLegal *self);               /* 0x002a96c0 */
int   QuadzillaUIOnlineLegal_OnKey(QuadzillaUIOnlineLegal *self, s32 pad, s32 key); /* 0x002a98d0 */
void  QuadzillaUIOnlineLegal_Append(QuadzillaUIOnlineLegal *self, const char *text, s32 max); /* 0x002a9cf0 */
int   QuadzillaUIOnlineLegal_Tick(QuadzillaUIOnlineLegal *self, float dt);      /* 0x002a9d50 */
int   QuadzillaUIOnlineLegal_Render3D(QuadzillaUIOnlineLegal *self);            /* 0x002a9d60 */
void  QuadzillaUIOnlineLegal_AddPolicy(QuadzillaUIOnlineLegal *self, const char *text, s32 last); /* 0x002a9d70 */
void  QuadzillaUIOnlineLegal_AddAnnouncement(QuadzillaUIOnlineLegal *self, const char *text); /* 0x002a9e10 */
void  QuadzillaUIOnlineLegal_ShowAnnouncements(QuadzillaUIOnlineLegal *self);   /* 0x002a9e70 */
void  QuadzillaUIOnlineLegal_Fail(QuadzillaUIOnlineLegal *self);                /* 0x002a9f30 */
QuadzillaUIPageTrophy *QuadzillaUIPageTrophy_ctor(QuadzillaUIPageTrophy *self, int active); /* 0x002a9f40 */
QuadzillaUIPageTrophy *QuadzillaUIPageTrophy_dtor(QuadzillaUIPageTrophy *self, short flag); /* 0x002a9f80 */
QuadzillaUIPageTrophy *QuadzillaUIPageTrophy_Load(QuadzillaUIPageTrophy *self, const char *name,
                                                  const char *path, UIManager *manager,
                                                  s32 kind);                    /* 0x002a9fe0 */
void  QuadzillaUIPageTrophy_Start(QuadzillaUIPageTrophy *self);                 /* 0x002aa030 */
void  QuadzillaUIPageTrophy_ShowText(QuadzillaUIPageTrophy *self);              /* 0x002aa310 */
int   QuadzillaUIPageTrophy_Tick(QuadzillaUIPageTrophy *self, float dt);        /* 0x002aa990 */
int   QuadzillaUIPageTrophy_OnKey(QuadzillaUIPageTrophy *self, s32 pad, s32 key); /* 0x002aab70 */
QuadzillaUIPageMemoryCard *QuadzillaUIPageMemoryCard_ctor(QuadzillaUIPageMemoryCard *self,
                                                          int active);          /* 0x002aac70 */
QuadzillaUIPageMemoryCard *QuadzillaUIPageMemoryCard_dtor(QuadzillaUIPageMemoryCard *self,
                                                          short flag);          /* 0x002aacb0 */
QuadzillaUIPageMemoryCard *QuadzillaUIPageMemoryCard_Load(QuadzillaUIPageMemoryCard *self,
                                                          const char *name, const char *path,
                                                          UIManager *manager, s32 kind); /* 0x002aad30 */
int   QuadzillaUIPageMemoryCard_OnKey(QuadzillaUIPageMemoryCard *self, s32 pad, s32 key); /* 0x002aad70 */
void  QuadzillaUIPageMemoryCard_Start(QuadzillaUIPageMemoryCard *self);         /* 0x002aaf80 */
int   QuadzillaUIPageMemoryCard_Render3D(QuadzillaUIPageMemoryCard *self);      /* 0x002ab070 */
QuadzillaUIPageHockeyTeamSelect *QuadzillaUIPageHockeyTeamSelect_ctor(
    QuadzillaUIPageHockeyTeamSelect *self, int active);                         /* 0x002ab0d0 */
QuadzillaUIPageHockeyTeamSelect *QuadzillaUIPageHockeyTeamSelect_dtor(
    QuadzillaUIPageHockeyTeamSelect *self, short flag);                         /* 0x002ab180 */
QuadzillaUIPageHockeyTeamSelect *QuadzillaUIPageHockeyTeamSelect_Load(
    QuadzillaUIPageHockeyTeamSelect *self, const char *name, const char *path, UIManager *manager,
    s32 kind);                                                                  /* 0x002ab250 */
void  QuadzillaUIPageHockeyTeamSelect_Start(QuadzillaUIPageHockeyTeamSelect *self); /* 0x002ab3d0 */
void  QuadzillaUIPageHockeyTeamSelect_Slid(QuadzillaUIPageHockeyTeamSelect *self); /* 0x002ab570 */
int   QuadzillaUIPageHockeyTeamSelect_OnKey(QuadzillaUIPageHockeyTeamSelect *self, s32 pad,
                                            s32 key);                           /* 0x002ab5b0 */
int   QuadzillaUIPageHockeyTeamSelect_Tick(QuadzillaUIPageHockeyTeamSelect *self, float dt); /* 0x002ab900 */
int   QuadzillaUIPageHockeyTeamSelect_Render3D(QuadzillaUIPageHockeyTeamSelect *self); /* 0x002abe10 */
int   QuadzillaUIPageHockeyTeamSelect_CanStart(QuadzillaUIPageHockeyTeamSelect *self); /* 0x002abe80 */
void  QuadzillaUIPageHockeyTeamSelect_Apply(QuadzillaUIPageHockeyTeamSelect *self); /* 0x002abf20 */

/* the TU's tail: the pages' inline slot copies, the ContainerList.h
   templates, the LAN listener's thunks */
void  QuadzillaUIPage_Slot46(QuadzillaUIPage *self);                            /* 0x002ac120 */
void  QuadzillaUIPageMemoryCard_SetFrameX(QuadzillaUIPageMemoryCard *self, float x); /* 0x002ac130 */
void  QuadzillaUIPageMemoryCard_SetWidgetsX(QuadzillaUIPageMemoryCard *self, float x); /* 0x002ac140 */
GameObject *QuadzillaUIPageMemoryCard_FrameWidget(QuadzillaUIPageMemoryCard *self); /* 0x002ac150 */
void  QuadzillaUIPageSettings_Connection_Quit(QuadzillaUIPageSettings_Connection *self); /* 0x002ac160 */
void  QuadzillaUIPageCredits_SetWidgetsX(QuadzillaUIPageCredits *self, float x); /* 0x002ac170 */
GameObject *QuadzillaUIPageCredits_FrameWidget(QuadzillaUIPageCredits *self);   /* 0x002ac180 */
void  QuadzillaUIPageMultiATVRiderSelect_SetWidgetsX(QuadzillaUIPageMultiATVRiderSelect *self,
                                                     float x);                  /* 0x002ac190 */
GameObject *QuadzillaUIPageMultiATVRiderSelect_FrameWidget(
    QuadzillaUIPageMultiATVRiderSelect *self);                                  /* 0x002ac1a0 */
void  QuadzillaUIPageAttract_SetWidgetsX(QuadzillaUIPageAttract *self, float x); /* 0x002ac1b0 */
GameObject *QuadzillaUIPageAttract_FrameWidget(QuadzillaUIPageAttract *self);   /* 0x002ac1c0 */
ContainerList *ContainerList_LanGame_ctor(ContainerList *self);                 /* 0x002ac1d0 */
int   ContainerList_LanGame_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002ac200 */
LanGame ContainerList_LanGame_Get(ContainerList *self, s32 i);  /* 0x002ac2b0 */
void  ContainerList_LanGame_Clear(ContainerList *self);                         /* 0x002ac340 */
ContainerList *ContainerList_Ptr_ctor(ContainerList *self);                     /* 0x002ac380 */
int   ContainerList_Ptr_Init(ContainerList *self, s32 capacity, s32 growBy);    /* 0x002ac3b0 */
int   ContainerList_Ptr_Add(ContainerList *self, void *item);                   /* 0x002ac430 */
s32   ContainerList_Ptr_Remove(ContainerList *self, s32 i);                     /* 0x002ac4b0 */
void *ContainerList_Ptr_Get(ContainerList *self, s32 i);                        /* 0x002ac510 */
s32  *ContainerList_Game_Get(void *self, s32 i);                                /* 0x002ac530 */
s32   ContainerList_String_Remove(ContainerList *self, s32 i);                  /* 0x002ac550 */
s32   ContainerList_Int_Find(ContainerList *self, s32 value);                   /* 0x002ac5b0 */
s32   ContainerList_LanGame_Set(ContainerList *self, const LanGame *game, s32 i); /* 0x002ac600 (0 out of range, 1 set) */
int   ContainerList_LanGame_AddUnique(ContainerList *self, const LanGame *game); /* 0x002ac6f0 */
LanGame *LanGame_ctor(LanGame *self);                                           /* 0x002ac860 */
int   ContainerList_LanGame_Grow(ContainerList *self, s32 n);                   /* 0x002ac870 */
int   ContainerList_Ptr_Grow(ContainerList *self, s32 n);                       /* 0x002ac940 */
void  QuadzillaUIPageLANParty_OnGameInfoThunk(void *listener, const LanGameInfo *info); /* 0x002ac9e0 */
void  QuadzillaUIPageLANParty_OnGameFoundThunk(void *listener, const s32 *addr); /* 0x002ac9f0 */

#endif /* CURATED_QUADZILLA_UI_PAGES_H */
