/* quadzilla_ui_widgets.h - the game's own front-end widgets (TU
 * QuadzillaUIWidgets.cpp, 0x2aca00-0x2b470f), for the curated TUs: text
 * lines in a font, icons lit by keys, animated and slider icons, a text
 * scrolled a line at a time, the riders (Soultree characters dressed in
 * the profile's gear, the ambient rider) and the jukebox's and game list's
 * movement controls. They derive from the engine's widgets (curated/ui.h).
 */
#ifndef CURATED_QUADZILLA_UI_WIDGETS_H
#define CURATED_QUADZILLA_UI_WIDGETS_H

#include "curated/ui.h"
#include "curated/psx_audio.h"       /* ContainerQueue */

struct ScreenTextFont;
struct Character;
struct CharacterMotion;
struct ControlEvent;

/* QuadzillaWidgetText (vtable 0x45d850 : UIWidget, 0x138 B): text in a
   ScreenText font, one line or several split at '@' */
typedef struct QuadzillaWidgetText {
    UIWidget    base;               /* +0x000 */
    ScreenText **texts;             /* +0x068 [count] */
    struct ScreenTextFont *font;    /* +0x06c "FontName"'s */
    s32         textId;             /* +0x070 "TextID" (-1) */
    char        fontName[0x80];     /* +0x074 "FontName" */
    s32         count;              /* +0x0f4 the lines */
    s32         justify;            /* +0x0f8 "JustificationID" */
    u32         color;              /* +0x0fc "Color" (40, 40, 40) */
    s32         x;                  /* +0x100 "XPosition" */
    s32         y;                  /* +0x104 "YPosition" */
    s32         height;             /* +0x108 "Height": nonzero, lines split at '@' this far
                                       apart */
    s32         maxChars;           /* +0x10c "MaxCharacters" (0: the text's length) */
    float       scale;              /* +0x110 "Scale" (1) */
    s32         hasHighlight;       /* +0x114 "HighlightColor" given */
    u32         highlightColor;     /* +0x118 */
    s32         field_11c;          /* +0x11c */
    s32         alphaEnabled;       /* +0x120 "AlphaEnabled" */
    s32         alpha;              /* +0x124 "Alpha" (0xff) */
    s32         depthEnabled;       /* +0x128 "DepthEnabled" */
    float       depth;              /* +0x12c "Depth" (0) */
    s32         shown;              /* +0x130 drawn */
    u8          pad134[4];
} QuadzillaWidgetText;

/* QuadzillaWidgetHighlightIcon (vtable 0x45d790 : UIWidget, 0xd0 B): an
   image, shown lit HighlightTime when one of its keys is pressed */
typedef struct QuadzillaWidgetHighlightIcon {
    UIWidget    base;               /* +0x00 */
    ScreenObject *lit;              /* +0x68 "MaterialSelect" ("TextureSelect") */
    ScreenObject *unlit;            /* +0x6c "MaterialDeselect" ("TextureDeselect") */
    s32         litMaterial;        /* +0x70 its geometry's (-1) */
    s32         unlitMaterial;      /* +0x74 (-1) */
    s32         field_78;           /* +0x78 */
    s32         flashing;           /* +0x7c a key pressed: lit */
    s32         keys[16];           /* +0x80 the "MAPKEY_<n>" given (-1 the rest) */
    float       highlightTime;      /* +0xc0 "HighlightTime" (1) */
    float       flashTime;          /* +0xc4 */
    s32         lightable;          /* +0xc8 (1) Light / Unlight */
    u8          padcc[4];
} QuadzillaWidgetHighlightIcon;

/* QuadzillaUIWidgetAnimatedIcon (vtable 0x45d6d0 : UIWidgetIcon, 0x78 B):
   its material's maps played forward on focus, backward after */
typedef struct QuadzillaUIWidgetAnimatedIcon {
    UIWidgetIcon base;              /* +0x00 */
} QuadzillaUIWidgetAnimatedIcon;

/* QuadzillaUIWidgetSliderIcon (vtable 0x45d610 : UIWidgetIcon, 0xf0 B): an
   icon moved in steps between two travels by two keys */
typedef struct QuadzillaUIWidgetSliderIcon {
    UIWidgetIcon base;              /* +0x00 */
    float       value;              /* +0x78 -1 .. 1 */
    s32         x0;                 /* +0x7c the rest place */
    s32         y0;                 /* +0x80 */
    s32         maxX;               /* +0x84 x0 + the positive travel */
    s32         maxY;               /* +0x88 */
    s32         minX;               /* +0x8c x0 - the negative travel */
    s32         minY;               /* +0x90 */
    s32         curX;               /* +0x94 drawn at */
    s32         curY;               /* +0x98 */
    float       posTravelX;         /* +0x9c "PosTravelDistX" */
    float       posTravelY;         /* +0xa0 "PosTravelDistY" */
    float       posTravelTime;      /* +0xa4 "PosTravelTime" */
    float       negTravelX;         /* +0xa8 "NegTravelDistX" */
    float       negTravelY;         /* +0xac "NegTravelDistY" */
    float       negTravelTime;      /* +0xb0 "NegTravelTime" */
    s32         field_b4;           /* +0xb4 */
    s32         posKey;             /* +0xb8 "PosMapkey" (-1) */
    s32         negKey;             /* +0xbc "NegMapkey" (-1) */
    s32         field_c0[4];        /* +0xc0 */
    s32         field_d0;           /* +0xd0 */
    s32         posSteps;           /* +0xd4 "NumPosIncrements" */
    s32         posStep;            /* +0xd8 */
    s32         negSteps;           /* +0xdc "NumNegIncrements" */
    s32         negStep;            /* +0xe0 */
    s32         active;             /* +0xe4 (1; 0 with one key for both) SetState */
    s32         field_e8;           /* +0xe8 (1) */
    u8          padec[4];
} QuadzillaUIWidgetSliderIcon;

/* QuadzillaUIWidgetScrollText (vtable 0x45d550 : UIWidget, 0x1e8 B): a text
   wrapped at MaxLineLength, NumberOfRows lines shown, scrolled by two keys */
typedef struct QuadzillaUIWidgetScrollText {
    UIWidget    base;               /* +0x000 */
    ContainerQueue lines;           /* +0x068 TextOverlay *, the top line at the head */
    s32         field_74;           /* +0x074 */
    char        fontName[0x80];     /* +0x078 "FontName" */
    char        materialName[0x80]; /* +0x0f8 "MaterialName" (the font's) */
    s32         rows;               /* +0x178 "NumberOfRows" (1) */
    s32         lineLength;         /* +0x17c "MaxLineLength" */
    s32         justify;            /* +0x180 "Justification" (UIOT_*) */
    float       leading;            /* +0x184 "LeadingFactor" (1) */
    s32         scrollDown;         /* +0x188 asked (the down key) */
    s32         scrollUp;           /* +0x18c asked (the up key) */
    s32         reflow;             /* +0x190 the text set: wrapped and shown again */
    u32         color;              /* +0x194 "Color" (40, 40, 40) */
    s32         x;                  /* +0x198 "XPosition" */
    s32         y;                  /* +0x19c "YPosition" */
    s32         height;             /* +0x1a0 "Height": the lines' spacing */
    s32         alpha;              /* +0x1a4 "Alpha" (0xff) */
    float       depth;              /* +0x1a8 "Depth" (1) */
    u32         highlightColor;     /* +0x1ac "HighlightColor" (255, 255, 255) */
    u32         disabledColor;      /* +0x1b0 "DisabledColor" (128, 128, 128) */
    s32         field_1b4;          /* +0x1b4 */
    s32         upKey;              /* +0x1b8 "PosMapkey" (-1) */
    s32         downKey;            /* +0x1bc "NegMapkey" (-1) */
    s32         upHeld;             /* +0x1c0 */
    s32         downHeld;           /* +0x1c4 */
    s32         field_1c8;          /* +0x1c8 */
    s32         field_1cc;          /* +0x1cc */
    s32         active;             /* +0x1d0 (1; 0 with one key for both) */
    char       *text;               /* +0x1d4 the text (set by the pages; Reflow wraps a copy) */
    char       *textEnd;            /* +0x1d8 */
    char       *top;                /* +0x1dc the first character shown */
    char       *bottom;             /* +0x1e0 after the last */
    u8          pad1e4[4];
} QuadzillaUIWidgetScrollText;

/* QuadzillaUIWidgetSoultreeCharacter (vtable 0x45d480 : UIWidget, 0x4d0 B):
   a rider (an .mcf from the UI's anim folder) in a pose - breathing, the
   pose's intros and random idles, an outro to the next - with dependant
   characters (its gear) attached to its bones */
typedef struct QuadzillaUIWidgetSoultreeCharacter {
    UIWidget    base;               /* +0x000 */
    u8          pad68[8];
    Vec4        position;           /* +0x070 "Position" */
    Vec4        look;               /* +0x080 "LookVector" */
    Vec4        up;                 /* +0x090 "UpVector" */
    char        mcf[0x104];         /* +0x0a0 its path */
    char        baseName[0x40];     /* +0x1a4 the .mcf, no extension */
    char        selName[0x40];      /* +0x1e4 "<base>_sel" */
    char        motionName[0x40];   /* +0x224 "<base>_<pose>_breathe"; the first motion */
    char        lastIdle[0x40];     /* +0x264 the idle played last ("NONE") */
    s32         loaded;             /* +0x2a4 */
    s32         field_2a8;          /* +0x2a8 nonzero: no animation picked */
    s32         breathing;          /* +0x2ac */
    void       *space;              /* +0x2b0 the search node it is in (Insert) */
    struct Character *character;    /* +0x2b4 */
    s32         dynamicLoad;        /* +0x2b8 "DynamicLoad": loaded on focus, unloaded after */
    s32         looped;             /* +0x2bc past loopPoint of the motion this time round */
    float       loopPoint;          /* +0x2c0 (0.95) the fraction a motion ends at */
    s32         breathesBeforeIdle; /* +0x2c4 (2) */
    float       field_2c8;          /* +0x2c8 (0.06) */
    char        poses[7][0x40];     /* +0x2cc "None", "body", "helmet", "gloves", "boots",
                                       "None", "name" */
    s32         pose;               /* +0x48c (1) */
    char       *poseName;           /* +0x490 poses[pose] */
    s32         idleCount;          /* +0x494 the pose's idles (5) */
    s32         introCount;         /* +0x498 its intros */
    s32         introsPlayed;       /* +0x49c */
    struct Character **dependants;  /* +0x4a0 [dependantCount] */
    char      **attachTo;           /* +0x4a4 "ObjectToAttachTo<n>": the parent's bone */
    char      **dependantMcf;       /* +0x4a8 "DependantMCF<n>" (in the anim folder) */
    char      **dependantName;      /* +0x4ac "DependantNameBase<n>": its motions' prefix */
    s32        *hasTranslation;     /* +0x4b0 "ParentHasTranslation<n>": its motions offset */
    s32        *parentId;           /* +0x4b4 "ParentCharacterID<n>" (0: the rider) */
    Vec4       *offsets;            /* +0x4b8 "OffsetFromObject<n>" (new[]) */
    s32         dependantCount;     /* +0x4bc "NumDependantCharacters" (-1) */
    s32         breathes;           /* +0x4c0 since the last idle */
    struct CharacterMotion *current; /* +0x4c4 */
    u8          pad4c8[8];
} QuadzillaUIWidgetSoultreeCharacter;

/* QuadzillaUIWidgetAmbientCharacter (vtable 0x45d3b0 :
   QuadzillaUIWidgetSoultreeCharacter, 0x600 B): a rider playing its motions
   in a random order, each from its place ("PositionFile"), a random while
   apart */
typedef struct QuadzillaUIWidgetAmbientCharacter {
    QuadzillaUIWidgetSoultreeCharacter base; /* +0x000 */
    s32        *played;             /* +0x4d0 [motionCount] */
    float       waitLeft;           /* +0x4d4 (-1) */
    float       initialWait;        /* +0x4d8 "InitialWaitTime" (2) */
    float       randomMax;          /* +0x4dc "RandomWaitMaxTime" (10) */
    float       randomMin;          /* +0x4e0 "RandomWaitMinTime" (5) */
    s32         lastPicked;         /* +0x4e4 (-1) */
    s32         currentIndex;       /* +0x4e8 */
    char        positionFile[0x104]; /* +0x4ec "PositionFile" ("NONE") */
    Vec4       *positions;          /* +0x5f0 [motionCount] "Motion <n>": "Position" */
    Vec4       *looks;              /* +0x5f4 "Look" */
    Vec4       *ups;                /* +0x5f8 "Up" */
    u8          pad5fc[4];
} QuadzillaUIWidgetAmbientCharacter;

/* QuadzillaUIWidgetJukeboxMovementControl (vtable 0x45d2f0 :
   UIWidgetMovementControl, 0xc8 B): the jukebox list moved through,
   NumberOfLines rows shown */
typedef struct QuadzillaUIWidgetJukeboxMovementControl {
    UIWidgetMovementControl base;   /* +0x00 */
    s32         x;                  /* +0xb0 "XPos" */
    s32         y;                  /* +0xb4 "YPos" */
    s32         rowHeight;          /* +0xb8 "ListItemsHeight" */
    s32         rows;               /* +0xbc "NumberOfLines" */
    s32         alpha;              /* +0xc0 "Alpha" (0xff) */
    s32         cursor;             /* +0xc4 the selection's row (1) */
} QuadzillaUIWidgetJukeboxMovementControl;

/* QuadzillaUIWidgetGameListMovementControl (vtable 0x45d230 :
   QuadzillaUIWidgetJukeboxMovementControl, 0xd0 B): an online game list
   (its ends ask the server for the next or the previous page) */
typedef struct QuadzillaUIWidgetGameListMovementControl {
    QuadzillaUIWidgetJukeboxMovementControl base; /* +0x00 */
    s32         locked;             /* +0xc8 its keys ignored */
    u8          padcc[4];
} QuadzillaUIWidgetGameListMovementControl;

#define QUW_ENUM_NONE           (-1)

QuadzillaWidgetText *QuadzillaWidgetText_ctor(QuadzillaWidgetText *self, GameObject *owner,
                                              int active);                      /* 0x002aca00 */
QuadzillaWidgetText *QuadzillaWidgetText_dtor(QuadzillaWidgetText *self, short flag); /* 0x002aca70 */
QuadzillaWidgetText *QuadzillaWidgetText_Init(QuadzillaWidgetText *self, s32 kind,
                                              ParameterBlock *pb);              /* 0x002acb50 */
int   QuadzillaWidgetText_Render3D(QuadzillaWidgetText *self);                  /* 0x002acf80 */
int   QuadzillaWidgetText_Shutdown(QuadzillaWidgetText *self);                  /* 0x002acfc0 */
void  QuadzillaWidgetText_SetLines(QuadzillaWidgetText *self, char *text);      /* 0x002ad1f0 */
void  QuadzillaWidgetText_Focus(QuadzillaWidgetText *self);                     /* 0x002ad410 */
void  QuadzillaWidgetText_Unfocus(QuadzillaWidgetText *self);                   /* 0x002ad460 */
void  QuadzillaWidgetText_Press(QuadzillaWidgetText *self);                     /* 0x002ad4b0 */
int   QuadzillaWidgetText_Draw(QuadzillaWidgetText *self);                      /* 0x002ad4e0 */
void  QuadzillaWidgetText_SetColor(QuadzillaWidgetText *self, u32 color);       /* 0x002ad560 */

QuadzillaWidgetHighlightIcon *QuadzillaWidgetHighlightIcon_ctor(QuadzillaWidgetHighlightIcon *self,
                                                                GameObject *owner,
                                                                int active);    /* 0x002ad5e0 */
QuadzillaWidgetHighlightIcon *QuadzillaWidgetHighlightIcon_dtor(QuadzillaWidgetHighlightIcon *self,
                                                                short flag);    /* 0x002ad640 */
QuadzillaWidgetHighlightIcon *QuadzillaWidgetHighlightIcon_Init(QuadzillaWidgetHighlightIcon *self,
                                                                s32 kind,
                                                                ParameterBlock *pb); /* 0x002ad6c0 */
int   QuadzillaWidgetHighlightIcon_Render3D(QuadzillaWidgetHighlightIcon *self); /* 0x002ae220 */
void  QuadzillaWidgetHighlightIcon_Focus(QuadzillaWidgetHighlightIcon *self);   /* 0x002ae280 */
void  QuadzillaWidgetHighlightIcon_Unfocus(QuadzillaWidgetHighlightIcon *self); /* 0x002ae290 */
void  QuadzillaWidgetHighlightIcon_Ready(QuadzillaWidgetHighlightIcon *self);   /* 0x002ae370 */
int   QuadzillaWidgetHighlightIcon_Tick(QuadzillaWidgetHighlightIcon *self, float dt); /* 0x002ae3b0 */
void  QuadzillaWidgetHighlightIcon_OnKey(QuadzillaWidgetHighlightIcon *self,
                                         struct ControlEvent *ev, s32 a2, s32 pad,
                                         s32 key);                              /* 0x002ae400 */
void  QuadzillaWidgetHighlightIcon_Light(GameObject *self);                     /* 0x002ae540 */
void  QuadzillaWidgetHighlightIcon_Unlight(GameObject *self);                   /* 0x002ae550 */

QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_ctor(QuadzillaUIWidgetAnimatedIcon *self,
                                                                  GameObject *owner,
                                                                  int active);  /* 0x002ae560 */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_dtor(QuadzillaUIWidgetAnimatedIcon *self,
                                                                  short flag);  /* 0x002ae5a0 */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_Init(QuadzillaUIWidgetAnimatedIcon *self,
                                                                  s32 kind,
                                                                  ParameterBlock *pb); /* 0x002ae600 */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_InitDefault(
    QuadzillaUIWidgetAnimatedIcon *self, s32 kind);                             /* 0x002ae630 */
int   QuadzillaUIWidgetAnimatedIcon_Render3D(QuadzillaUIWidgetAnimatedIcon *self); /* 0x002ae660 */
void  QuadzillaUIWidgetAnimatedIcon_Focus(QuadzillaUIWidgetAnimatedIcon *self); /* 0x002ae670 */
void  QuadzillaUIWidgetAnimatedIcon_Unfocus(QuadzillaUIWidgetAnimatedIcon *self); /* 0x002ae750 */
int   QuadzillaUIWidgetAnimatedIcon_Tick(QuadzillaUIWidgetAnimatedIcon *self, float dt); /* 0x002ae830 */

QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_ctor(QuadzillaUIWidgetSliderIcon *self,
                                                              GameObject *owner,
                                                              int active);      /* 0x002ae840 */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_dtor(QuadzillaUIWidgetSliderIcon *self,
                                                              short flag);      /* 0x002ae8f0 */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_Init(QuadzillaUIWidgetSliderIcon *self,
                                                              s32 kind,
                                                              ParameterBlock *pb); /* 0x002ae950 */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_InitDefault(
    QuadzillaUIWidgetSliderIcon *self, s32 kind);                               /* 0x002aebc0 */
int   QuadzillaUIWidgetSliderIcon_RenderPre3D(QuadzillaUIWidgetSliderIcon *self); /* 0x002aebf0 */
int   QuadzillaUIWidgetSliderIcon_Tick(QuadzillaUIWidgetSliderIcon *self, float dt); /* 0x002aec10 */
int   QuadzillaUIWidgetSliderIcon_KeyDown(QuadzillaUIWidgetSliderIcon *self, s32 a, s32 b); /* 0x002aec20 */
void  QuadzillaUIWidget_SetState(GameObject *self, s32 state);                  /* 0x002aec30 */
void  QuadzillaUIWidgetSlider_MoveTo(GameObject *self, float x, float y);       /* 0x002aec40 */
void  QuadzillaUIWidgetSliderIcon_OnKey(QuadzillaUIWidgetSliderIcon *self, struct ControlEvent *ev,
                                        s32 a2, s32 pad, s32 key);              /* 0x002aed20 */
void  QuadzillaUIWidgetSlider_SetValue(GameObject *self, s32 v);                /* 0x002aefa0 */
s32   QuadzillaUIWidgetSliderIcon_MapKey(QuadzillaUIWidgetSliderIcon *self, const char *name); /* 0x002af060 */

QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_ctor(QuadzillaUIWidgetScrollText *self,
                                                              GameObject *owner,
                                                              int active);      /* 0x002af250 */
QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_dtor(QuadzillaUIWidgetScrollText *self,
                                                              short flag);      /* 0x002af370 */
QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_Init(QuadzillaUIWidgetScrollText *self,
                                                              s32 kind,
                                                              ParameterBlock *pb); /* 0x002af400 */
QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_InitDefault(
    QuadzillaUIWidgetScrollText *self, s32 kind);                               /* 0x002af7c0 */
int   QuadzillaUIWidgetScrollText_RenderPre3D(QuadzillaUIWidgetScrollText *self); /* 0x002af7d0 */
int   QuadzillaUIWidgetScrollText_Tick(QuadzillaUIWidgetScrollText *self, float dt); /* 0x002af840 */
int   QuadzillaUIWidgetScrollText_KeyDown(QuadzillaUIWidgetScrollText *self,
                                          struct ControlEvent *ev, s32 a2);     /* 0x002af920 */
s32   QuadzillaUIWidgetScrollText_MapKey(QuadzillaUIWidgetScrollText *self, const char *name); /* 0x002af990 */
char *QuadzillaUIWidgetScrollText_FindBack(QuadzillaUIWidgetScrollText *self, char *from,
                                           char *stop, char c);                 /* 0x002afb80 */
void  QuadzillaUIWidgetScrollText_ScrollUp(QuadzillaUIWidgetScrollText *self);  /* 0x002afbf0 */
void  QuadzillaUIWidgetScrollText_ScrollDown(QuadzillaUIWidgetScrollText *self); /* 0x002afec0 */
void  QuadzillaUIWidgetScrollText_Reflow(QuadzillaUIWidgetScrollText *self);    /* 0x002b01c0 */

QuadzillaUIWidgetSoultreeCharacter *QuadzillaUIWidgetSoultreeCharacter_ctor(
    QuadzillaUIWidgetSoultreeCharacter *self, GameObject *owner, int active);   /* 0x002b05a0 */
QuadzillaUIWidgetSoultreeCharacter *QuadzillaUIWidgetSoultreeCharacter_dtor(
    QuadzillaUIWidgetSoultreeCharacter *self, short flag);                      /* 0x002b0a00 */
void  QuadzillaUIWidgetSoultreeCharacter_FreeAnims(GameObject *self);           /* 0x002b0a70 */
s32   QuadzillaUIWidgetSoultreeCharacter_Release(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b0bd0 */
GameObject *QuadzillaUIWidgetSoultreeCharacter_Insert(QuadzillaUIWidgetSoultreeCharacter *self,
                                                      s32 kind, const char *mcf, void *space,
                                                      ParameterBlock *pb);      /* 0x002b0c00 */
struct Character *QuadzillaUIWidgetSoultreeCharacter_ParentOf(
    QuadzillaUIWidgetSoultreeCharacter *self, s32 i);                           /* 0x002b1210 */
int   QuadzillaUIWidgetSoultreeCharacter_Load(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1250 */
int   QuadzillaUIWidgetSoultreeCharacter_Unload(struct QuadzillaUIWidgetSoultreeCharacter *self);              /* 0x002b18a0 */
void  QuadzillaUIWidgetSoultreeCharacter_Ready(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1a00 */
void  QuadzillaUIWidgetSoultreeCharacter_Focus(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1a10 */
void  QuadzillaUIWidgetSoultreeCharacter_Unfocus(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1a70 */
void  QuadzillaUIWidgetSoultreeCharacter_Press(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1ad0 */
int   QuadzillaUIWidgetSoultreeCharacter_Tick(QuadzillaUIWidgetSoultreeCharacter *self, float dt); /* 0x002b1b20 */
void  QuadzillaUIWidgetSoultreeCharacter_Animate(QuadzillaUIWidgetSoultreeCharacter *self, float dt); /* 0x002b1b90 */
int   QuadzillaUIWidgetSoultreeCharacter_Render3D(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1d60 */
int   QuadzillaUIWidgetSoultreeCharacter_LoopDone(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1d70 */
void  QuadzillaUIWidgetSoultreeCharacter_SetPose(QuadzillaUIWidgetSoultreeCharacter *self, s32 pose, s32 force); /* 0x002b1e10 */
void  QuadzillaUIWidgetSoultreeCharacter_NextAnim(QuadzillaUIWidgetSoultreeCharacter *self); /* 0x002b1f10 */
void  QuadzillaUIWidgetSoultreeCharacter_PlayOutro(QuadzillaUIWidgetSoultreeCharacter *self,
                                                   s32 pose);                   /* 0x002b2280 */
void  QuadzillaUIWidgetSoultreeCharacter_SetBasis(QuadzillaUIWidgetSoultreeCharacter *self,
                                                  UIVecArg fwd, UIVecArg up);   /* 0x002b2450 */
void  QuadzillaUIWidgetSoultreeCharacter_GetRotation(GameObject *self, Vec4 *q); /* 0x002b2790 */
void  QuadzillaUIWidgetSoultreeCharacter_GetAxes(QuadzillaUIWidgetSoultreeCharacter *self,
                                                 Vec4 *fwd, Vec4 *up);          /* 0x002b2b70 */
void  QuadzillaUIWidgetSoultreeCharacter_SetRotation(GameObject *self, const Vec4 *q); /* 0x002b2b90 */

QuadzillaUIWidgetAmbientCharacter *QuadzillaUIWidgetAmbientCharacter_ctor(
    QuadzillaUIWidgetAmbientCharacter *self, GameObject *owner, int active);    /* 0x002b2d30 */
QuadzillaUIWidgetAmbientCharacter *QuadzillaUIWidgetAmbientCharacter_dtor(
    QuadzillaUIWidgetAmbientCharacter *self, short flag);                       /* 0x002b2de0 */
GameObject *QuadzillaUIWidgetAmbientCharacter_Insert(QuadzillaUIWidgetAmbientCharacter *self,
                                                     s32 kind, const char *mcf, void *space,
                                                     ParameterBlock *pb);       /* 0x002b2eb0 */
int   QuadzillaUIWidgetAmbientCharacter_Tick(QuadzillaUIWidgetAmbientCharacter *self, float dt); /* 0x002b2fb0 */
int   QuadzillaUIWidgetAmbientCharacter_Load(QuadzillaUIWidgetAmbientCharacter *self); /* 0x002b30b0 */
void  QuadzillaUIWidgetAmbientCharacter_NextAnim(QuadzillaUIWidgetAmbientCharacter *self); /* 0x002b3430 */
void  QuadzillaUIWidgetAmbientCharacter_Play(QuadzillaUIWidgetAmbientCharacter *self, s32 i); /* 0x002b3710 */
void  QuadzillaUIWidgetAmbientCharacter_Refresh(QuadzillaUIWidgetAmbientCharacter *self);              /* 0x002b37f0 */

QuadzillaUIWidgetJukeboxMovementControl *QuadzillaUIWidgetJukeboxMovementControl_ctor(
    QuadzillaUIWidgetJukeboxMovementControl *self, GameObject *owner, int active); /* 0x002b3930 */
QuadzillaUIWidgetJukeboxMovementControl *QuadzillaUIWidgetJukeboxMovementControl_dtor(
    QuadzillaUIWidgetJukeboxMovementControl *self, short flag);                 /* 0x002b3970 */
UIWidgetMovementControl *QuadzillaUIWidgetJukeboxMovementControl_Init(
    QuadzillaUIWidgetJukeboxMovementControl *self, s32 kind, ParameterBlock *pb); /* 0x002b39d0 */
void  QuadzillaUIWidgetJukeboxMovementControl_MarkRow(
    QuadzillaUIWidgetJukeboxMovementControl *self, UIControl *control);         /* 0x002b3a90 */
void  QuadzillaUIWidgetJukeboxMovementControl_OnButton(
    QuadzillaUIWidgetJukeboxMovementControl *self, s32 i, s32 pad);             /* 0x002b3b30 */
void  QuadzillaUIWidgetJukeboxMovementControl_ScrollDown(
    QuadzillaUIWidgetJukeboxMovementControl *self, s32 pad);                    /* 0x002b3ce0 */
void  QuadzillaUIWidgetJukeboxMovementControl_ScrollUp(
    QuadzillaUIWidgetJukeboxMovementControl *self, s32 pad);                    /* 0x002b3e40 */
QuadzillaUIWidgetGameListMovementControl *QuadzillaUIWidgetGameListMovementControl_ctor(
    QuadzillaUIWidgetGameListMovementControl *self, GameObject *owner, int active); /* 0x002b3fb0 */
QuadzillaUIWidgetGameListMovementControl *QuadzillaUIWidgetGameListMovementControl_dtor(
    QuadzillaUIWidgetGameListMovementControl *self, short flag);                /* 0x002b3ff0 */
void  QuadzillaUIWidgetGameListMovementControl_MarkRow(
    QuadzillaUIWidgetGameListMovementControl *self, UIControl *control);        /* 0x002b4050 */
void  QuadzillaUIWidgetGameListMovementControl_OnButton(
    QuadzillaUIWidgetGameListMovementControl *self, s32 i, s32 pad);            /* 0x002b4060 */
void  QuadzillaUIWidgetGameListMovementControl_ScrollDown(
    QuadzillaUIWidgetGameListMovementControl *self, s32 pad);                   /* 0x002b42a0 */
void  QuadzillaUIWidgetGameListMovementControl_ScrollUp(
    QuadzillaUIWidgetGameListMovementControl *self, s32 pad);                   /* 0x002b4390 */
void  QuadzillaUIWidgetGameListMovementControl_OnKey(
    QuadzillaUIWidgetGameListMovementControl *self, struct ControlEvent *ev, s32 a2, s32 pad,
    s32 key);                                                                   /* 0x002b4480 */

ContainerQueue *ContainerQueue_Ptr_ctor(ContainerQueue *self);                  /* 0x002b44b0 */
void  ContainerQueue_Ptr_Clear(ContainerQueue *self);                           /* 0x002b44d0 */
void *ContainerQueue_Ptr_PopTail(ContainerQueue *self);                         /* 0x002b4510 */
void *ContainerQueue_Ptr_Pop(ContainerQueue *self);                             /* 0x002b4580 */
void  ContainerQueue_Ptr_PushHead(ContainerQueue *self, void *item);            /* 0x002b45f0 */
void  ContainerQueue_Ptr_Push(ContainerQueue *self, void *item);                /* 0x002b4680 */

#endif /* CURATED_QUADZILLA_UI_WIDGETS_H */
