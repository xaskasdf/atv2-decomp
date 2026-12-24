/* ui_load_manager.h - the game's loading screens (TU
 * QuadzillaUILoadManager.cpp, 0x255cd0-0x25b9ff), for the curated TUs:
 * QuadzillaUILoadManager, the state machine between the front end and the
 * events (the splash images, the movies, the loading screens with their
 * records and tips), and its screens.
 */
#ifndef CURATED_UI_LOAD_MANAGER_H
#define CURATED_UI_LOAD_MANAGER_H

#include "curated/psx_render.h"         /* GameObject, TextureMap */

struct VideoFXManager;
struct PSXCamera;
struct PSXMediaControl;
struct ScreenText;
struct ScreenTextFont;
struct QuadzillaScreen;

/* QuadzillaUILoadManager (vtable 0x459a20 : GameObject, 0xd0 B): what is
   shown between the front end and the events, a state each (LM_STATE_*),
   switched at the next Tick; it lives under the world while one runs */
typedef struct QuadzillaUILoadManager {
    GameObject  base;               /* +0x00 */
    u8          pad30[0x80];
    struct QuadzillaScreen *screen; /* +0xb0 the screen shown (a child) */
    struct VideoFXManager *fader;   /* +0xb4 the fades (under the world) */
    struct PSXCamera *camera;       /* +0xb8 the screens' (640 x 448) */
    u8          padbc[4];
    s32         uiKind;             /* +0xc0 the front end's page manager (6 pre-game) */
    s32         uiPage;             /* +0xc4 its page (1) */
    s32         pending;            /* +0xc8 the state asked for (0 none) */
    s32         state;              /* +0xcc the state shown */
} QuadzillaUILoadManager;

/* the states */
#define LM_STATE_NONE           0
#define LM_STATE_TO_UI          1       /* the event ended: the front end back */
#define LM_STATE_START_EVENT    2
#define LM_STATE_TITLE          3       /* "title.pst" (the front end loaded under it) */
#define LM_STATE_LOAD_UI        4       /* "ld_ui.pst" with a tip */
#define LM_STATE_LOAD_EVENT     5       /* the event's loading screen */
#define LM_STATE_RAINBOW        6       /* "Rainbow.pss" */
#define LM_STATE_7              7
#define LM_STATE_NEW_LEVEL      8       /* "next_lv.tga" */
#define LM_STATE_LEGAL          9       /* "legal.pst" (the info loaded under it) */
#define LM_STATE_INTRO          10      /* "Intro.pss" */
#define LM_STATE_RESET_UI       11      /* the front end set up again */
#define LM_STATE_CLOSE          12
#define LM_STATE_SCEA           13      /* "scea.pst" (the motions loaded under it) */
#define LM_STATE_SHOW_UI        14      /* the front end shown */

/* QuadzillaScreen (vtable 0x4599a0 : GameObject, 0x3c B): an image over
   the screen ("ui\frontend\textures\<name>") */
typedef struct QuadzillaScreen {
    GameObject  base;               /* +0x00 */
    QuadzillaUILoadManager *owner;  /* +0x30 */
    TextureMap *image;              /* +0x34 */
    float       time;               /* +0x38 shown for (s) */
    u8          pad3c[4];
} QuadzillaScreen;

/* QuadzillaScreenSplash (vtable 0x459920 : QuadzillaScreen, 0x158 B): an
   image for a while, then the next state (a key skips it when skippable);
   some work done under it (LM_STATE_SCEA, _LEGAL, _TITLE) */
typedef struct QuadzillaScreenSplash {
    QuadzillaScreen base;           /* +0x000 */
    char        name[0x104];        /* +0x040 the image */
    float       duration;           /* +0x144 (1) */
    s32         skippable;          /* +0x148 (1) */
    s32         next;               /* +0x14c the state after (-1) */
    s32         frames;             /* +0x150 drawn (the fade in after the buffers') */
    s32         loaded;             /* +0x154 the work done */
} QuadzillaScreenSplash;

/* QuadzillaScreenLoadEvent (vtable 0x4598a0 : QuadzillaScreen, 0x60 B):
   the event's loading screen ("ld_<track>"): "Now Loading...", the track's
   records or the championship's standing, two tips */
typedef struct QuadzillaScreenLoadEvent {
    QuadzillaScreen base;           /* +0x00 */
    s32         frames;             /* +0x40 drawn: the event starts once the buffers are */
    s32         textCount;          /* +0x44 */
    struct ScreenText **texts;      /* +0x48 [textCount] */
    struct ScreenTextFont *body;    /* +0x4c "tradegothic_boldcondensed_22s" */
    struct ScreenTextFont *info;    /* +0x50 (the same) */
    struct ScreenTextFont *track;   /* +0x54 (the same) */
    struct ScreenTextFont *heading; /* +0x58 "tradegothic_bci_neg1fs_32ds" */
    struct ScreenTextFont *value;   /* +0x5c "tradegothic_boldcondensed_32s" */
} QuadzillaScreenLoadEvent;

/* QuadzillaScreenLoadUI (vtable 0x459820 : QuadzillaScreen, 0x58 B): the
   front end's loading screen ("ld_ui.pst") with a tip */
typedef struct QuadzillaScreenLoadUI {
    QuadzillaScreen base;           /* +0x00 */
    s32         frames;             /* +0x40 */
    struct ScreenText *texts[3];    /* +0x44 the tip's two lines, "TIP:" */
    struct ScreenTextFont *font;    /* +0x50 "tradegothic_boldcondensed_22s" */
    u8          pad54[4];
} QuadzillaScreenLoadUI;

/* QuadzillaScreenLoadNewLevel (vtable 0x4597a0 : QuadzillaScreen, 0x48 B):
   "next_lv.tga", then the event */
typedef struct QuadzillaScreenLoadNewLevel {
    QuadzillaScreen base;           /* +0x00 */
    s32         field_40;           /* +0x40 */
    u8          pad44[4];
} QuadzillaScreenLoadNewLevel;

/* QuadzillaScreenVideo (vtable 0x459720 : QuadzillaScreen, 0x158 B): a
   movie, then the next state */
typedef struct QuadzillaScreenVideo {
    QuadzillaScreen base;           /* +0x000 (its owner and image unused) */
    QuadzillaUILoadManager *owner;  /* +0x040 */
    struct PSXMediaControl *media;  /* +0x044 (a child) */
    s32         skippable;          /* +0x048 (1) */
    char        path[0x104];        /* +0x04c */
    s32         next;               /* +0x150 the state after (-1) */
    u8          pad154[4];
} QuadzillaScreenVideo;

QuadzillaUILoadManager *QuadzillaUILoadManager_ctor(QuadzillaUILoadManager *self, int active); /* 0x00255cd0 */
QuadzillaUILoadManager *QuadzillaUILoadManager_dtor(QuadzillaUILoadManager *self, short flag); /* 0x00255d30 */
QuadzillaUILoadManager *QuadzillaUILoadManager_Initialize(QuadzillaUILoadManager *self); /* 0x00255d90 */
int   QuadzillaUILoadManager_CreateFader(QuadzillaUILoadManager *self);         /* 0x00255f30 */
int   QuadzillaUILoadManager_DestroyFader(QuadzillaUILoadManager *self);        /* 0x00256040 */
int   QuadzillaUILoadManager_LoadImage(QuadzillaUILoadManager *self, const char *path,
                                       TextureMap **image);                     /* 0x002560a0 */
int   QuadzillaUILoadManager_Tick(QuadzillaUILoadManager *self, float dt);      /* 0x00256110 */
void  QuadzillaUILoadManager_SetState(QuadzillaUILoadManager *self, s32 state); /* 0x00256a20 */
s32   QuadzillaUILoadManager_GetState(QuadzillaUILoadManager *self);            /* 0x00256a60 */
void  QuadzillaUILoadManager_RemoveScreen(QuadzillaUILoadManager *self);        /* 0x00256a70 */
QuadzillaScreen *QuadzillaScreen_ctor(QuadzillaScreen *self, int active);       /* 0x00256ac0 */
QuadzillaScreen *QuadzillaScreen_dtor(QuadzillaScreen *self, short flag);       /* 0x00256b00 */
QuadzillaScreen *QuadzillaScreen_SetImage(QuadzillaScreen *self, QuadzillaUILoadManager *owner,
                                          const char *name);                    /* 0x00256b90 */
int   QuadzillaScreen_Tick(QuadzillaScreen *self, float dt);                    /* 0x00256c00 */
void  QuadzillaScreen_Draw(QuadzillaScreen *self);                              /* 0x00256c10 */
QuadzillaScreenSplash *QuadzillaScreenSplash_ctor(QuadzillaScreenSplash *self, int active); /* 0x00256c50 */
QuadzillaScreenSplash *QuadzillaScreenSplash_dtor(QuadzillaScreenSplash *self, short flag); /* 0x00256cb0 */
QuadzillaScreenSplash *QuadzillaScreenSplash_Init(QuadzillaScreenSplash *self, float duration,
                                                  QuadzillaUILoadManager *owner, const char *name,
                                                  s32 next, s32 skippable);     /* 0x00256d20 */
int   QuadzillaScreenSplash_Tick(QuadzillaScreenSplash *self, float dt);        /* 0x00256df0 */
int   QuadzillaScreenSplash_RenderPre3D(QuadzillaScreenSplash *self);           /* 0x00257670 */
int   QuadzillaScreenSplash_KeyDown(QuadzillaScreenSplash *self, s32 a, s32 b); /* 0x00257700 */
QuadzillaScreenLoadEvent *QuadzillaScreenLoadEvent_ctor(QuadzillaScreenLoadEvent *self,
                                                        int active);            /* 0x00257770 */
QuadzillaScreenLoadEvent *QuadzillaScreenLoadEvent_dtor(QuadzillaScreenLoadEvent *self,
                                                        short flag);            /* 0x002577c0 */
QuadzillaScreenLoadEvent *QuadzillaScreenLoadEvent_Init(QuadzillaScreenLoadEvent *self,
                                                        QuadzillaUILoadManager *owner); /* 0x00257910 */
void  QuadzillaScreenLoadEvent_NowLoading(QuadzillaScreenLoadEvent *self);      /* 0x00257ee0 */
void  QuadzillaScreenLoadEvent_TrackInfo(QuadzillaScreenLoadEvent *self, u8 bonus, s32 practice,
                                         struct ParameterBlock *tips);          /* 0x002580c0 */
void  QuadzillaScreenLoadEvent_RaceRecords(QuadzillaScreenLoadEvent *self);     /* 0x002585c0 */
void  QuadzillaScreenLoadEvent_Championship(QuadzillaScreenLoadEvent *self);    /* 0x002591f0 */
void  QuadzillaScreenLoadEvent_ObjectiveRecords(QuadzillaScreenLoadEvent *self); /* 0x00259a50 */
void  QuadzillaScreenLoadEvent_Objectives(QuadzillaScreenLoadEvent *self);      /* 0x0025a100 */
int   QuadzillaScreenLoadEvent_RenderPre3D(QuadzillaScreenLoadEvent *self);     /* 0x0025a6d0 */
int   QuadzillaScreenLoadEvent_Render3D(QuadzillaScreenLoadEvent *self);        /* 0x0025a710 */
void  QuadzillaScreenLoadEvent_LoadPending(QuadzillaScreenLoadEvent *self);     /* 0x0025a830 */
int   QuadzillaScreenLoadEvent_PrepareGeom(QuadzillaScreenLoadEvent *self);     /* 0x0025a870 */
int   QuadzillaScreenLoadEvent_Tick(QuadzillaScreenLoadEvent *self, float dt);  /* 0x0025a880 */
void  QuadzillaScreenLoadEvent_LoadTips(QuadzillaScreenLoadEvent *self,
                                        struct ParameterBlock *pb);             /* 0x0025a8e0 */
s32   QuadzillaScreenLoadEvent_TipVariant(QuadzillaScreenLoadEvent *self, s32 tip); /* 0x0025ab90 */
QuadzillaScreenLoadUI *QuadzillaScreenLoadUI_ctor(QuadzillaScreenLoadUI *self, int active); /* 0x0025abd0 */
QuadzillaScreenLoadUI *QuadzillaScreenLoadUI_dtor(QuadzillaScreenLoadUI *self, short flag); /* 0x0025ac20 */
QuadzillaScreenLoadUI *QuadzillaScreenLoadUI_Init(QuadzillaScreenLoadUI *self,
                                                  QuadzillaUILoadManager *owner); /* 0x0025acf0 */
int   QuadzillaScreenLoadUI_RenderPre3D(QuadzillaScreenLoadUI *self);           /* 0x0025aeb0 */
int   QuadzillaScreenLoadUI_Render3D(QuadzillaScreenLoadUI *self);              /* 0x0025aef0 */
int   QuadzillaScreenLoadUI_Tick(QuadzillaScreenLoadUI *self, float dt);        /* 0x0025b000 */
void  QuadzillaScreenLoadUI_LoadPending(QuadzillaScreenLoadUI *self);           /* 0x0025b060 */
void  QuadzillaScreenLoadUI_MakeTexts(QuadzillaScreenLoadUI *self, struct ParameterBlock *pb); /* 0x0025b0a0 */
void  QuadzillaScreenLoadUI_LoadTip(QuadzillaScreenLoadUI *self, struct ParameterBlock *pb); /* 0x0025b350 */
s32   QuadzillaScreenLoadUI_TipVariant(QuadzillaScreenLoadUI *self, s32 tip);  /* 0x0025b590 */
QuadzillaScreenLoadNewLevel *QuadzillaScreenLoadNewLevel_ctor(QuadzillaScreenLoadNewLevel *self,
                                                              int active);      /* 0x0025b5d0 */
QuadzillaScreenLoadNewLevel *QuadzillaScreenLoadNewLevel_dtor(QuadzillaScreenLoadNewLevel *self,
                                                              short flag);      /* 0x0025b610 */
QuadzillaScreenLoadNewLevel *QuadzillaScreenLoadNewLevel_Init(QuadzillaScreenLoadNewLevel *self,
                                                              QuadzillaUILoadManager *owner); /* 0x0025b680 */
int   QuadzillaScreenLoadNewLevel_Tick(QuadzillaScreenLoadNewLevel *self, float dt); /* 0x0025b6b0 */
QuadzillaScreenVideo *QuadzillaScreenVideo_ctor(QuadzillaScreenVideo *self, int active); /* 0x0025b700 */
QuadzillaScreenVideo *QuadzillaScreenVideo_dtor(QuadzillaScreenVideo *self, short flag); /* 0x0025b760 */
QuadzillaScreenVideo *QuadzillaScreenVideo_Init(QuadzillaScreenVideo *self,
                                                QuadzillaUILoadManager *owner, const char *path,
                                                s32 next, s32 skippable);       /* 0x0025b7c0 */
int   QuadzillaScreenVideo_Tick(QuadzillaScreenVideo *self, float dt);          /* 0x0025b900 */
int   QuadzillaScreenVideo_KeyDown(QuadzillaScreenVideo *self, s32 a, s32 b);   /* 0x0025b970 */

#endif /* CURATED_UI_LOAD_MANAGER_H */
