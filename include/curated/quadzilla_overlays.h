/* quadzilla_overlays.h - the race's overlays (TU QuadzillaOverlays.cpp,
 * 0x2e02e0-0x2ebc3f), for the curated TUs: QuadzillaOverlay, a set of
 * pictures (OverlayPicture) and value texts (MenuValueText) read from an
 * "OverlayObject-<n>" section and drawn at a place, and its kinds - the
 * display overlays that fade, the speedometer (and its preload meter),
 * the info text (a player's queue of messages), the stunt text, the
 * position tree, the radar, the compass, the countdown, the lap times,
 * the signage, the controller diagram, the hill score markers - and the
 * 3D guides the quads carry (the heading arrow, the runway and marker
 * lights).
 */
#ifndef CURATED_QUADZILLA_OVERLAYS_H
#define CURATED_QUADZILLA_OVERLAYS_H

#include "curated/game_object.h"
#include "curated/quadzilla_ui_text.h"  /* OverlayPicture */
#include "curated/search_node.h"        /* Vec2 */
#include "curated/renderable_object.h"  /* PSXRenderableObject (the 3D guides) */

#ifndef CURATED_VEC4_DEFINED
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#include "curated/vec4_arg.h"
#endif

struct MenuItem;
struct ScreenText;
struct ParameterBlock;
struct ContainerList;
struct ScreenObject;
struct Camera;
struct Terrain;
struct QuadzillaVehicle;
struct QuadzillaRacers;
struct QuadzillaEvent;
struct KingOfTheHillEvent;
struct EnduroRaceEvent;
struct TriggerObject;
struct Waypoint;
struct KingHill;

/* an overlay's parts (0x20 B) */
typedef struct OverlayParts {
    OverlayPicture **pictures;      /* +0x00 [pictureCount] ("Icon<n>...") */
    struct MenuItem **texts;        /* +0x04 [textCount] MenuValueTexts ("Text<n>...") */
    s32         pictureCount;       /* +0x08 "NumIcons" */
    s32         textCount;          /* +0x0c "NumText" */
    s32        *pictureShown;       /* +0x10 [pictureCount] (1) */
    s32        *textShown;          /* +0x14 [textCount] (1) */
    struct MenuItem **live;         /* +0x18 [textCount] the texts refreshed each frame */
    s32         liveCount;          /* +0x1c */
} OverlayParts;

/* QuadzillaOverlay (vtable 0x45f280 : GameObject, 0x50 B) */
typedef struct QuadzillaOverlay {
    GameObject  base;               /* +0x00 */
    s32         x;                  /* +0x30 Place's */
    s32         y;                  /* +0x34 */
    s32         player;             /* +0x38 the view's (-1: all) */
    OverlayParts *parts;            /* +0x3c */
    GameObject *manager;            /* +0x40 the QuadzillaOverlayManager */
    s32         kind;               /* +0x44 OVK_* (-1) */
    s32         index;              /* +0x48 its "OverlayObject" - 1 (-1) */
    u8          flags;              /* +0x4c bit 0: drawn */
    u8          pad4d[3];
} QuadzillaOverlay;

/* the kinds (QuadzillaOverlay.kind; the "OverlayObject-<n>" "Type"s,
   QuadzillaOverlayManager_Create) */
#define OVK_DISPLAY             0       /* "Display" */
#define OVK_SPEEDOMETER         1       /* "SpeedoFull" */
#define OVK_COUNTDOWN           2       /* "Countdown" */
#define OVK_INFO_TEXT           3       /* "Infotext" */
#define OVK_STUNT_TEXT          4       /* "StuntText" */
#define OVK_RADAR               5       /* "Radar" */
#define OVK_LAP_HISTORY         6       /* "LapHistory" */
#define OVK_SIGNAGE             7       /* "Signage" */
#define OVK_CONTROLLER          8       /* "Controller" */
#define OVK_COMPASS             9       /* "Compass" */
#define OVK_GPS                 10      /* "CheesyGPS" (never made) */
#define OVK_POSITION_TREE       0xb     /* "PositionTree" */
#define OVK_HILL_HUD            0xc     /* "KingOfTheHillHud" */
#define OVK_WAYPOINT_FULL       0xd     /* "WayPointMenuFull" (a display overlay) */
#define OVK_WAYPOINT_HIDDEN     0xe     /* "WayPointMenuHidden" (a display overlay) */
#define OVK_POSITION_NUMBER     0xf     /* "PositionNumber" (a display overlay) */

#define OVF_DRAWN               0x01    /* QuadzillaOverlay.flags */

/* QuadzillaOverlay's own vtable slot */
#define OVERLAY_SLOT_PLACE      0x74    /* 27 (s32 x, s32 y) */

/* QuadzillaDisplayOverlay (vtable 0x45f200 : QuadzillaOverlay, 0x60 B): one
   that fades its parts in or out */
typedef struct QuadzillaDisplayOverlay {
    QuadzillaOverlay base;          /* +0x00 */
    float       fadeLeft;           /* +0x50 (-1: none) */
    float       fadeTime;           /* +0x54 */
    s32         fadeOut;            /* +0x58 (1) */
    s32         restore;            /* +0x5c the full alphas put back at the next draw */
} QuadzillaDisplayOverlay;

/* QuadzillaSpeedometerOverlay (vtable 0x45f180 : QuadzillaOverlay, 0x90
   B, the manager's new): the speed (its first text) and the preload meter
   (two pictures) */
typedef struct QuadzillaSpeedometerOverlay {
    QuadzillaOverlay base;          /* +0x00 */
    s32         preloadBack;        /* +0x50 "textures\preloadblue"'s picture (-1) */
    s32         preloadBar;         /* +0x54 "textures\preloadorange"'s (-1) */
    float       showTime;           /* +0x58 the meter's left shown (2 s) */
    float       preload;            /* +0x5c the last preload (0 .. 1) */
    float       barHeight;          /* +0x60 the bar's full height */
    u8          pad64[0xc];
    Vec4        barPos;             /* +0x70 its place (taken at the first update) */
    s32         wasPreloading;      /* +0x80 */
    s32         backAlpha;          /* +0x84 the back's alpha (0xff) */
    u8          pad88[8];
} QuadzillaSpeedometerOverlay;

/* an info text's line (0x4c B; three in a ring per player) */
typedef struct InfoTextLine {
    char        text[0x40];         /* +0x00 */
    float       time;               /* +0x40 shown for (0: free) */
    float       elapsed;            /* +0x44 */
    struct InfoTextLine *next;      /* +0x48 */
} InfoTextLine;

/* QuadzillaInfoText (vtable 0x45f100 : QuadzillaOverlay, 0xb0 B, the
   manager's new): a player's messages, three queued, each shown its time */
typedef struct QuadzillaInfoText {
    QuadzillaOverlay base;          /* +0x00 */
    struct ScreenText *texts[4];    /* +0x50 a player's (made like the first text part) */
    s32         count;              /* +0x60 the players */
    float       scale;              /* +0x64 (1) */
    s32         field_68[4];        /* +0x68 */
    InfoTextLine *lines[4];         /* +0x78 a player's ring */
    InfoTextLine *current[4];       /* +0x88 the line shown */
    s32         pending[4];         /* +0x98 the lines queued */
    u8          padA8[8];
} QuadzillaInfoText;

/* the stunt text's and the position tree's scale pulse states */
#define STUNT_GROWING           0
#define STUNT_HOLDING           1
#define STUNT_SHRINKING         2
#define STUNT_IDLE              3

/* QuadzillaStuntText (vtable 0x45f080 : QuadzillaDisplayOverlay, 0xf8 B): a
   player's trick names and points - a pulse when landed, a red fade and
   a shake when fallen, the counter sound while the points grow */
typedef struct QuadzillaStuntText {
    QuadzillaDisplayOverlay base;   /* +0x00 */
    float       showTime;           /* +0x60 2 s after a trick shown */
    float       baseScale;          /* +0x64 the points text's (taken at the first clear) */
    float       scaleRate;          /* +0x68 (1) */
    float       scale;              /* +0x6c (1) */
    s32         state;              /* +0x70 STUNT_* (idle) */
    s32         shrink;             /* +0x74 back down after holding */
    float       stateTime;          /* +0x78 */
    s32         scaleDirty;         /* +0x7c */
    float       scaleUpTime;        /* +0x80 "ScaleUpTime" (0.1) */
    float       scaleStayTime;      /* +0x84 "ScaleStayTime" (0.3) */
    float       scaleDownTime;      /* +0x88 "ScaleDownTime" (0.1) */
    float       scaleSize;          /* +0x8c "ScaleSize" (1.6) */
    float       color[3];           /* +0x90 the texts' (taken at the first clear) */
    float       colorRate[3];       /* +0x9c */
    float       curColor[3];        /* +0xa8 */
    float       colorTime;          /* +0xb4 */
    s32         colorDirty;         /* +0xb8 */
    float       colorChangeTime;    /* +0xbc "ColorChangeTime" (1) */
    float       colorChange[3];     /* +0xc0 "ColorChange" (255, 0, 0) */
    s32         alpha;              /* +0xcc the texts' (taken at the first clear) */
    float       alphaRate;          /* +0xd0 */
    float       curAlpha;           /* +0xd4 */
    float       alphaTime;          /* +0xd8 */
    s32         alphaDirty;         /* +0xdc */
    float       alphaOutTime;       /* +0xe0 "AlphaOutChangeTime" (2) */
    float       shakeTime;          /* +0xe4 */
    struct QuadzillaVehicle *quad;  /* +0xe8 the player's */
    s32         sounding;           /* +0xec the counter sound on */
    s32         tagOnly;            /* +0xf0 tag: only the carrier's tricks */
    struct QuadzillaVehicle **carrier; /* +0xf4 the TagEvent's */
} QuadzillaStuntText;

/* QuadzillaPositionTree (vtable 0x45f000 : QuadzillaDisplayOverlay, 0x170
   B): the racers' names in place order, moved when the places change,
   the player's coloured and its place pulsed */
typedef struct QuadzillaPositionTree {
    QuadzillaDisplayOverlay base;   /* +0x000 */
    Vec2        namePos[5];         /* +0x060 a place's name position */
    s32         nameText[5];        /* +0x088 the racers' name texts */
    s32         placeText[5];       /* +0x09c the place numbers' texts ("1" .. "5") */
    s32         count;              /* +0x0b0 the racers */
    s32         playerText;         /* +0x0b4 */
    s32         playerRacer;        /* +0x0b8 */
    s32        *playerPlace;        /* +0x0bc its record's position */
    float       moveTime;           /* +0x0c0 (0.3) */
    u32         playerColor;        /* +0x0c4 "PlayerColor" (yellow) */
    u32         placeColor;         /* +0x0c8 the place numbers' (-1: taken) */
    Vec2        curPos[5];          /* +0x0cc a racer's name now */
    s32         target[5];          /* +0x0f4 its place - 1 */
    s32         moving[5];          /* +0x108 */
    float       moveLeft[5];        /* +0x11c */
    s32         colorPending;       /* +0x130 */
    s32         refresh;            /* +0x134 the place numbers' colours and scales back */
    u32         color;              /* +0x138 (-1) */
    s32         colorText;          /* +0x13c */
    float       baseScale;          /* +0x140 the pulse's: the player's name's scale */
    float       scaleRate;          /* +0x144 (1) */
    float       scale;              /* +0x148 (1) */
    s32         state;              /* +0x14c STUNT_* (idle) */
    s32         shrink;             /* +0x150 */
    float       stateTime;          /* +0x154 */
    s32         scaleDirty;         /* +0x158 */
    s32         field_15c;          /* +0x15c */
    float       scaleUpTime;        /* +0x160 "ScaleUpTime" */
    float       scaleStayTime;      /* +0x164 */
    float       scaleDownTime;      /* +0x168 */
    float       scaleSize;          /* +0x16c */
} QuadzillaPositionTree;

/* HeadingArrow (vtables 0x45ef30 at +0x168, 0x45ef38 at +0x10 :
   PSXRenderableObject, 0x210 B): the arrow ("arrow.slt") floating in
   front of a player's camera, turned the way to go (dir, which the quad
   sets: the driver's target, or the tag ball). Drawn in its player's view
   only */
typedef struct HeadingArrow {
    PSXRenderableObject base;       /* +0x000 */
    u32         flags;              /* +0x1d0 HAF_* */
    s32         player;             /* +0x1d4 */
    struct Camera *camera;          /* +0x1d8 the player's */
    float       scale;              /* +0x1dc (0.28 split screen) */
    Vec4        dir;                /* +0x1e0 the way to point (the z axis) */
    float       pitchCos;           /* +0x1f0 HAF_PITCH's tilt */
    float       pitchSin;           /* +0x1f4 */
    float       offset[3];          /* +0x1f8 in the camera's frame: (0, 1.5, 3) */
    u8          pad204[0xc];
} HeadingArrow;

#define HAF_FOLLOW_DIR          0x01    /* tilted with dir's height */
#define HAF_PITCH               0x02    /* tilted by the pitch */

/* RunwayLights (vtables 0x45ee60 at +0x168, 0x45ee68 at +0x10 :
   PSXRenderableObject, 0x210 B): a light ("runwayarrow.slt") running along
   the ground from the start the way of the start's heading, from the
   start again every 0.9 s. Drawn in its player's view only */
typedef struct RunwayLights {
    PSXRenderableObject base;       /* +0x000 */
    Vec4        start;              /* +0x1d0 (the origin) Place's */
    Vec4        pos;                /* +0x1e0 the light's now */
    Vec4        dir;                /* +0x1f0 (the z axis) */
    float       time;               /* +0x200 since it left the start (0.9) */
    s32         player;             /* +0x204 */
    struct Terrain *terrain;        /* +0x208 the ground followed */
    u8          pad20c[4];
} RunwayLights;

/* QuadzillaRadar (vtable 0x45ede0 : QuadzillaOverlay, 0xa0 B): a map of
   the arena from above (a texture covering bounds) with the racers' icons
   on it */
typedef struct QuadzillaRadar {
    QuadzillaOverlay base;          /* +0x00 */
    struct ScreenObject *map;       /* +0x50 */
    struct ScreenObject *icons[5];  /* +0x54 a racer's ("RadarIcon_Racer", its color) */
    ContainerList racers;           /* +0x68 ContainerList<QuadzillaVehicle *> */
    float       bounds[4];          /* +0x7c the map's: x and z at its top left, x and z
                                       at its bottom right */
    float       left;               /* +0x8c Place's */
    float       top;                /* +0x90 */
    float       right;              /* +0x94 */
    float       bottom;             /* +0x98 */
    float       scale;              /* +0x9c the world's units a pixel */
} QuadzillaRadar;

/* QuadzillaCompass (vtable 0x45ed60 : QuadzillaOverlay, 0xd0 B): a dial
   turned with the player's heading, the other racers and the targets
   (the tag ball, the hills, the treasures, the cherries; the enduro's
   next gate, turned its way) placed around it by their bearing and
   distance */
typedef struct QuadzillaCompass {
    QuadzillaOverlay base;          /* +0x00 */
    struct ScreenObject *dial;      /* +0x50 "CompassBkg" (turned) */
    struct ScreenObject *needle;    /* +0x54 "CompassArrow" (the player's color) */
    struct ScreenObject *icons[5];  /* +0x58 a racer's ("RadarIcon_Racer") */
    struct ScreenObject **markers;  /* +0x6c [markerCount] the targets' (the hills', the
                                       next gate's the first) */
    struct QuadzillaVehicle *quad;  /* +0x70 the player's */
    u8          pad74[4];
    ContainerList racers;           /* +0x78 ContainerList<QuadzillaVehicle *> */
    ContainerList targets;          /* +0x8c ContainerList<Vec4 *>: the positions shown */
    struct Waypoint **waypoints;    /* +0xa0 the enduro's course (its next gate shown) */
    s32         markerCount;        /* +0xa4 */
    u8          padA8[8];
    Vec4        center;             /* +0xb0 Place's */
    float       range;              /* +0xc0 the distance at the rim (333) */
    float       radius;             /* +0xc4 the rim's, in pixels (33) */
    float       unitsPerPixel;      /* +0xc8 range / radius */
    u8          padCC[4];
} QuadzillaCompass;

/* QuadzillaCountdownOverlay (vtable 0x45ece0 : QuadzillaOverlay, 0x70 B):
   the start lights - three red lamps and a green one, pictures whose
   materials ("textures\321ron" ...) are swapped as the countdown goes,
   a beep each red, "go.vag" with the green */
typedef struct QuadzillaCountdownOverlay {
    QuadzillaOverlay base;          /* +0x00 */
    s32         light;              /* +0x50 the reds lit (0 .. 3), 4 the green */
    s32         dirty;              /* +0x54 the lamps to set */
    float       goTime;             /* +0x58 the green's left shown (1 s), then hidden */
    s32         redOn;              /* +0x5c the materials (-1) */
    s32         redOff;             /* +0x60 */
    s32         greenOn;            /* +0x64 */
    s32         greenOff;           /* +0x68 */
    u8          pad6c[4];
} QuadzillaCountdownOverlay;

/* a lap time shown: the racer's and the lap's number (MenuItem.valuePtr) */
typedef struct LapTimeEntry {
    s32         player;             /* +0x0 */
    s32         lap;                /* +0x4 from 1 */
} LapTimeEntry;

/* QuadzillaLapTimeHistoryOverlay (vtable 0x45ec60 : QuadzillaDisplayOverlay,
   0xe0 B): a player's last laps' times ("Lap <n>" and the split), slid
   in from the right for 5 s at the line, the best lap coloured; another
   overlay group ("OverlayToHide") faded out meanwhile */
typedef struct QuadzillaLapTimeHistoryOverlay {
    QuadzillaDisplayOverlay base;   /* +0x00 */
    s32         count;              /* +0x60 the laps shown (the split texts) */
    LapTimeEntry laps[6];           /* +0x64 */
    struct MenuItem *labels[6];     /* +0x94 the texts without a value ("Lap <n>") */
    struct MenuItem *times[6];      /* +0xac the QuadzillaUI_SplitTime texts */
    s32         hideGroup;          /* +0xc4 "OverlayToHide" - 1 (-1: none) */
    u32         bestColor;          /* +0xc8 "BestLapColor" (yellow) */
    u32         color;              /* +0xcc the first time text's */
    float       showTime;           /* +0xd0 5 s at Show */
    s32         recolor;            /* +0xd4 the best lap's colour to set */
    s32         othersBack;         /* +0xd8 the hidden group faded back in (1) */
    u8          padDC[4];
} QuadzillaLapTimeHistoryOverlay;

/* QuadzillaSignageOverlay (vtable 0x45ebe0 : QuadzillaOverlay, 0x88 B):
   a player's signs ("<SignageName>Sign-<n>" sections, each a set of
   parts with a "Priority"), one shown at a time: a sign shown for a
   while, or held (-1) - a held one pushed aside by a higher one comes
   back when that one goes */
typedef struct QuadzillaSignageOverlay {
    QuadzillaOverlay base;          /* +0x00 its parts the sign shown */
    ContainerList signs;            /* +0x50 ContainerList<OverlayParts *> */
    s32         current;            /* +0x64 the sign shown (-1) */
    s32        *priorities;         /* +0x68 [signs] */
    ContainerList waiting;          /* +0x6c ContainerList<int>: the held signs pushed aside */
    float       time;               /* +0x80 the sign's left (-1: held) */
    u8          pad84[4];
} QuadzillaSignageOverlay;

/* QuadzillaControllerOverlay (vtable 0x45eb60 : QuadzillaOverlay, 0x80 B):
   the training's pad diagram - the buttons lit as the rider uses them
   (the gas, the brake, the trick buttons), the left stick's animations
   shown by the lessons. The parts' picture indices (-1 none) */
typedef struct QuadzillaControllerOverlay {
    QuadzillaOverlay base;          /* +0x00 */
    s32         circle;             /* +0x50 "textures\tr_circle" */
    s32         square;             /* +0x54 "...tr_square" (the brake, reverse) */
    s32         triangle;           /* +0x58 "...tr_triangle" */
    s32         cross;              /* +0x5c "...tr_x" (the gas) */
    s32         l1;                 /* +0x60 */
    s32         l2;                 /* +0x64 */
    s32         r1;                 /* +0x68 */
    s32         r2;                 /* +0x6c */
    s32         stickPreload;       /* +0x70 "...tr_leftanalogstick_preload_full" (animated) */
    s32         stickLeft;          /* +0x74 "...tr_leftanalogstick_left" */
    s32         stickPitch;         /* +0x78 "...tr_leftanalogstick_pitch" */
    u8          pad7c[4];
} QuadzillaControllerOverlay;

/* the controller overlay's sticks (ShowStick, FreezeStick) */
#define PAD_STICK_LEFT          0
#define PAD_STICK_PRELOAD       1
#define PAD_STICK_PITCH         2

/* MarkerLights (vtables 0x45ea90 at +0x168, 0x45ea98 at +0x10 :
   PSXRenderableObject, 0x230 B): an arrow ("arrow.slt") at a target,
   pointing its way: it moves on along it and back every 0.9 s, rolling
   over as it goes. Drawn in its player's view only (its destructor is
   QuadzillaEventTraining.cpp's copy, 0x2250e0) */
typedef struct MarkerLights {
    PSXRenderableObject base;       /* +0x000 */
    Vec4        start;              /* +0x1d0 (the origin) SetTarget's */
    Vec4        pos;                /* +0x1e0 now */
    Vec4        dir;                /* +0x1f0 unit (the z axis) */
    Vec4        up;                 /* +0x200 unit, square to dir */
    Vec4        side;               /* +0x210 */
    float       time;               /* +0x220 since it left the start (0.9) */
    s32         player;             /* +0x224 */
    struct Terrain *terrain;        /* +0x228 (not used) */
    float       scale;              /* +0x22c (1) the model's, not below 0 */
} MarkerLights;

/* QuadzillaHillScoreHud (vtable 0x45ea10 : QuadzillaDisplayOverlay, 0x180
   B): king of the hill's markers - a pill ("koh_pillbkg") per hill in its
   holder's colour around the best stunt jumped off it */
typedef struct QuadzillaHillScoreHud {
    QuadzillaDisplayOverlay base;   /* +0x000 */
    struct KingHill *hills;         /* +0x060 Init's */
    char        font[0x104];        /* +0x064 "Font" */
    u32         colors[4];          /* +0x168 "Player<n>Color": a holder's */
    u32         textColor;          /* +0x178 white */
    u8          pad17c[4];
} QuadzillaHillScoreHud;

/* QuadzillaOverlay */
QuadzillaOverlay *QuadzillaOverlay_ctor(QuadzillaOverlay *self, GameObject *manager,
                                        int active);                            /* 0x002e0480 */
QuadzillaOverlay *QuadzillaOverlay_dtor(QuadzillaOverlay *self, short flag);    /* 0x002e0500 */
QuadzillaOverlay *QuadzillaOverlay_Create(QuadzillaOverlay *self, s32 pictures, s32 texts,
                                          s32 player);                          /* 0x002e0580 */
QuadzillaOverlay *QuadzillaOverlay_Load(QuadzillaOverlay *self, struct ParameterBlock *pb,
                                        const char *section, s32 player);       /* 0x002e06c0 */
void  QuadzillaOverlay_Read(QuadzillaOverlay *self, struct ParameterBlock *pb,
                            const char *section);                               /* 0x002e0770 */
int   QuadzillaOverlay_PrepareGeom(QuadzillaOverlay *self);                     /* 0x002e1430 */
int   QuadzillaOverlay_RenderPre3D(QuadzillaOverlay *self);                     /* 0x002e1520 */
int   QuadzillaOverlay_Render3D(QuadzillaOverlay *self);                        /* 0x002e15a0 */
void  QuadzillaOverlay_Place(QuadzillaOverlay *self, s32 x, s32 y);             /* 0x002e16b0 */
void  QuadzillaOverlay_Refresh(QuadzillaOverlay *self);                         /* 0x002e1770 */
OverlayParts *OverlayParts_ctor(OverlayParts *self);                            /* 0x002e02e0 */
OverlayParts *OverlayParts_dtor(OverlayParts *self, short flag);                /* 0x002e0310 */
/* QuadzillaDisplayOverlay */
QuadzillaDisplayOverlay *QuadzillaDisplayOverlay_ctor(QuadzillaDisplayOverlay *self,
                                                      GameObject *manager, int active); /* 0x002e1800 */
QuadzillaDisplayOverlay *QuadzillaDisplayOverlay_dtor(QuadzillaDisplayOverlay *self,
                                                      short flag);              /* 0x002e1850 */
QuadzillaDisplayOverlay *QuadzillaDisplayOverlay_Load(QuadzillaDisplayOverlay *self,
                                                      struct ParameterBlock *pb,
                                                      const char *section, s32 player); /* 0x002e18b0 */
void  QuadzillaDisplayOverlay_Fade(QuadzillaDisplayOverlay *self, float time, s32 out); /* 0x002e1b50 */
void  QuadzillaDisplayOverlay_Restore(QuadzillaDisplayOverlay *self);           /* 0x002e1c50 */
int   QuadzillaDisplayOverlay_Tick(QuadzillaDisplayOverlay *self, float dt);    /* 0x002e1c70 */
int   QuadzillaDisplayOverlay_RenderPre3D(QuadzillaDisplayOverlay *self);       /* 0x002e1cb0 */
/* QuadzillaSpeedometerOverlay */
QuadzillaSpeedometerOverlay *QuadzillaSpeedometerOverlay_ctor(QuadzillaSpeedometerOverlay *self,
                                                              GameObject *manager,
                                                              int active);      /* 0x002e1f60 */
QuadzillaSpeedometerOverlay *QuadzillaSpeedometerOverlay_dtor(QuadzillaSpeedometerOverlay *self,
                                                              short flag);      /* 0x002e1fd0 */
QuadzillaSpeedometerOverlay *QuadzillaSpeedometerOverlay_Load(QuadzillaSpeedometerOverlay *self,
                                                              struct ParameterBlock *pb,
                                                              const char *section,
                                                              s32 player);      /* 0x002e2030 */
int   QuadzillaSpeedometerOverlay_RenderPre3D(QuadzillaSpeedometerOverlay *self); /* 0x002e2260 */
void  QuadzillaSpeedometerOverlay_Update(QuadzillaSpeedometerOverlay *self);    /* 0x002e2290 */
int   QuadzillaSpeedometerOverlay_Tick(QuadzillaSpeedometerOverlay *self, float dt); /* 0x002e25b0 */
void  QuadzillaSpeedometerOverlay_HidePreload(QuadzillaSpeedometerOverlay *self); /* 0x002e25e0 */
/* QuadzillaInfoText */
QuadzillaInfoText *QuadzillaInfoText_ctor(QuadzillaInfoText *self, GameObject *manager,
                                          int active);                          /* 0x002e2620 */
QuadzillaInfoText *QuadzillaInfoText_dtor(QuadzillaInfoText *self, short flag); /* 0x002e26b0 */
QuadzillaInfoText *QuadzillaInfoText_Load(QuadzillaInfoText *self, struct ParameterBlock *pb,
                                          const char *section, s32 count);      /* 0x002e27e0 */
void  QuadzillaInfoText_SetPos(QuadzillaInfoText *self, s32 player, s32 x, s32 y); /* 0x002e2b30 */
int   QuadzillaInfoText_PrepareGeom(QuadzillaInfoText *self);                   /* 0x002e2b80 */
int   QuadzillaInfoText_Render3D(QuadzillaInfoText *self);                      /* 0x002e2b90 */
int   QuadzillaInfoText_Tick(QuadzillaInfoText *self, float dt);                /* 0x002e2c30 */
void  QuadzillaInfoText_Show(GameObject *self, float time, const char *text, s32 player, s32 clear, float scale, s32 except);                /* 0x002e2cf0 */
void  QuadzillaInfoText_Next(QuadzillaInfoText *self, s32 player);              /* 0x002e2f80 */
void  QuadzillaInfoText_Hide(GameObject *self, s32 player);                     /* 0x002e3080 */
/* QuadzillaStuntText */
QuadzillaStuntText *QuadzillaStuntText_ctor(QuadzillaStuntText *self, GameObject *manager,
                                            int active);                        /* 0x002e30d0 */
QuadzillaStuntText *QuadzillaStuntText_dtor(QuadzillaStuntText *self, short flag); /* 0x002e3220 */
QuadzillaStuntText *QuadzillaStuntText_Load(QuadzillaStuntText *self, struct ParameterBlock *pb,
                                            const char *section, s32 player);   /* 0x002e3280 */
int   QuadzillaStuntText_Tick(QuadzillaStuntText *self, float dt);              /* 0x002e3640 */
void  QuadzillaStuntText_ShowTrick(QuadzillaStuntText *self, const char *text);              /* 0x002e3b70 */
void  QuadzillaStuntText_EndTrick(void *self, s32 scored, s32 count);          /* 0x002e3c70 */
void  QuadzillaStuntText_ScaleTo(QuadzillaStuntText *self, float size, float time,
                                 s32 shrink);                                   /* 0x002e3d70 */
void  QuadzillaStuntText_ColorTo(QuadzillaStuntText *self, float time, const float *rgb); /* 0x002e3e00 */
void  QuadzillaStuntText_AlphaTo(QuadzillaStuntText *self, float time, s32 alpha); /* 0x002e3f60 */
void  QuadzillaStuntText_Shake(QuadzillaStuntText *self, float time);           /* 0x002e3ff0 */
void  QuadzillaStuntText_ClearTrick(void *self);                                /* 0x002e4000 */
int   QuadzillaStuntText_RenderPre3D(QuadzillaStuntText *self);                 /* 0x002e42d0 */
void  QuadzillaStuntText_Deactivate(QuadzillaStuntText *self);                  /* 0x002e4490 */
/* QuadzillaPositionTree */
QuadzillaPositionTree *QuadzillaPositionTree_ctor(QuadzillaPositionTree *self,
                                                  GameObject *manager, int active); /* 0x002e44c0 */
QuadzillaPositionTree *QuadzillaPositionTree_dtor(QuadzillaPositionTree *self,
                                                  short flag);                  /* 0x002e46a0 */
void  QuadzillaPositionTree_Place(QuadzillaPositionTree *self, s32 x, s32 y);   /* 0x002e4700 */
QuadzillaPositionTree *QuadzillaPositionTree_Load(QuadzillaPositionTree *self,
                                                  struct ParameterBlock *pb, const char *section,
                                                  s32 player);                  /* 0x002e4cc0 */
void  QuadzillaPositionTree_Reset(GameObject *self);                            /* 0x002e4ef0 */
void  QuadzillaPositionTree_MarkPlace(QuadzillaPositionTree *self, s32 place);  /* 0x002e5010 */
int   QuadzillaPositionTree_Tick(QuadzillaPositionTree *self, float dt);        /* 0x002e5150 */
void  QuadzillaPositionTree_SetRacer(GameObject *self, s32 racer, s32 place, s32 animate); /* 0x002e5440 */
void  QuadzillaPositionTree_Pulse(QuadzillaPositionTree *self, float size, float time,
                                  s32 shrink);                                  /* 0x002e5530 */
void  QuadzillaPositionTree_ClearPulse(QuadzillaPositionTree *self);            /* 0x002e5560 */
int   QuadzillaPositionTree_RenderPre3D(QuadzillaPositionTree *self);           /* 0x002e55f0 */
/* HeadingArrow */
HeadingArrow *HeadingArrow_ctor(HeadingArrow *self, int active);                /* 0x002e57e0 */
HeadingArrow *HeadingArrow_dtor(HeadingArrow *self, short flag);                /* 0x002e5830 */
GameObject *HeadingArrow_Init(HeadingArrow *self, const char *model, struct Camera *camera,
                              u32 flags, s32 player, float scale, float pitch); /* 0x002e58a0 */
int   HeadingArrow_Tick(HeadingArrow *self, float dt);                          /* 0x002e5a90 */
int   HeadingArrow_Render3D(HeadingArrow *self);                                /* 0x002e5d40 */
/* RunwayLights */
RunwayLights *RunwayLights_ctor(RunwayLights *self, int active);                /* 0x002e5d80 */
GameObject *RunwayLights_Init(RunwayLights *self, const char *model, struct Terrain *terrain,
                              s32 player);                                      /* 0x002e5e10 */
int   RunwayLights_Tick(RunwayLights *self, float dt);                          /* 0x002e5e60 */
int   RunwayLights_Render3D(RunwayLights *self);                                /* 0x002e5f90 */
void  RunwayLights_Place(RunwayLights *self, const Vec4 *pos, const Vec4 *dir); /* 0x002e5fd0 */
/* QuadzillaRadar */
QuadzillaRadar *QuadzillaRadar_ctor(QuadzillaRadar *self, GameObject *manager, int active); /* 0x002e5ff0 */
QuadzillaRadar *QuadzillaRadar_dtor(QuadzillaRadar *self, short flag);          /* 0x002e6080 */
/* the radar's rectangle, passed by value as one quadword (the callee copies it with lq / sq) */
typedef unsigned int RadarQ128 __attribute__((mode(TI)));
typedef union RadarRect { RadarQ128 q; struct { float x, y, z, w; } v; } RadarRect;
QuadzillaRadar *QuadzillaRadar_Load(QuadzillaRadar *self, struct ParameterBlock *pb,
                                    const char *section, const char *texture,
                                    RadarRect bounds, s32 humans,
                                    struct QuadzillaRacers *racers);            /* 0x002e6160 */
void  QuadzillaRadar_AddRacer(QuadzillaRadar *self, struct QuadzillaVehicle *quad, u32 color); /* 0x002e6390 */
void  QuadzillaRadar_Place(QuadzillaRadar *self, s32 x, s32 y);                 /* 0x002e6450 */
int   QuadzillaRadar_RenderPre3D(QuadzillaRadar *self);                         /* 0x002e64b0 */
int   QuadzillaRadar_Render3D(QuadzillaRadar *self);                            /* 0x002e65d0 */
/* QuadzillaCompass */
QuadzillaCompass *QuadzillaCompass_ctor(QuadzillaCompass *self, GameObject *manager,
                                        int active);                            /* 0x002e6680 */
QuadzillaCompass *QuadzillaCompass_dtor(QuadzillaCompass *self, short flag);    /* 0x002e6790 */
QuadzillaCompass *QuadzillaCompass_Load(QuadzillaCompass *self, float range,
                                        struct ParameterBlock *pb, const char *section,
                                        s32 player, s32 humans, struct QuadzillaRacers *racers,
                                        s32 markerCount, const char *marker);   /* 0x002e68e0 */
void  QuadzillaCompass_AddRacer(QuadzillaCompass *self, struct QuadzillaVehicle *quad,
                                u32 color);                                     /* 0x002e6cc0 */
void  QuadzillaCompass_Place(QuadzillaCompass *self, s32 x, s32 y);             /* 0x002e6d80 */
void  QuadzillaCompass_SetScale(QuadzillaCompass *self, float scale);           /* 0x002e6dd0 */
int   QuadzillaCompass_Render3D(QuadzillaCompass *self);                        /* 0x002e6e80 */
int   QuadzillaCompass_AddTarget(GameObject *self, const Vec4 *pos);            /* 0x002e7580 */
void  QuadzillaCompass_SetTargets(QuadzillaCompass *self, struct ContainerList *targets); /* 0x002e7590
                                                                                   TreasureTargets */
void  QuadzillaCompass_AddHills(QuadzillaCompass *self, struct KingOfTheHillEvent *event); /* 0x002e7610 */
void  QuadzillaCompass_ColorHills(GameObject *self, struct KingOfTheHillEvent *event); /* 0x002e76e0 */
void  QuadzillaCompass_SetWaypoints(GameObject *self, struct EnduroRaceEvent *event); /* 0x002e77a0 */
void  QuadzillaCompass_AddCherries(QuadzillaCompass *self, struct QuadzillaEvent *event); /* 0x002e77f0 */
void  QuadzillaCompass_RemoveTarget(GameObject *self, struct TriggerObject *trigger); /* 0x002e78d0 */
/* QuadzillaCountdownOverlay */
QuadzillaCountdownOverlay *QuadzillaCountdownOverlay_ctor(QuadzillaCountdownOverlay *self,
                                                          GameObject *manager,
                                                          int active);          /* 0x002e78e0 */
QuadzillaCountdownOverlay *QuadzillaCountdownOverlay_dtor(QuadzillaCountdownOverlay *self,
                                                          short flag);          /* 0x002e7940 */
QuadzillaCountdownOverlay *QuadzillaCountdownOverlay_Load(QuadzillaCountdownOverlay *self,
                                                          struct ParameterBlock *pb,
                                                          const char *section); /* 0x002e79a0 */
int   QuadzillaCountdownOverlay_RenderPre3D(QuadzillaCountdownOverlay *self);   /* 0x002e7d00 */
void  QuadzillaCountdownOverlay_Deactivate(QuadzillaCountdownOverlay *self);    /* 0x002e81c0 */
void  QuadzillaCountdownOverlay_SetLight(GameObject *self, s32 light);          /* 0x002e81d0 */
int   QuadzillaCountdownOverlay_Tick(QuadzillaCountdownOverlay *self, float dt); /* 0x002e81f0 */
/* QuadzillaLapTimeHistoryOverlay */
QuadzillaLapTimeHistoryOverlay *QuadzillaLapTimeHistoryOverlay_ctor(
    QuadzillaLapTimeHistoryOverlay *self, GameObject *manager, int active);     /* 0x002e8260 */
QuadzillaLapTimeHistoryOverlay *QuadzillaLapTimeHistoryOverlay_dtor(
    QuadzillaLapTimeHistoryOverlay *self, short flag);                          /* 0x002e8320 */
QuadzillaLapTimeHistoryOverlay *QuadzillaLapTimeHistoryOverlay_Load(
    QuadzillaLapTimeHistoryOverlay *self, struct ParameterBlock *pb, const char *section,
    s32 player);                                                                /* 0x002e8380 */
void  QuadzillaLapTimeHistoryOverlay_Show(struct QuadzillaLapTimeHistoryOverlay *self);                          /* 0x002e85c0 */
void  QuadzillaLapTimeHistoryOverlay_Hide(QuadzillaLapTimeHistoryOverlay *self); /* 0x002e88c0 */
int   QuadzillaLapTimeHistoryOverlay_Tick(QuadzillaLapTimeHistoryOverlay *self, float dt); /* 0x002e8a10 */
int   QuadzillaLapTimeHistoryOverlay_RenderPre3D(QuadzillaLapTimeHistoryOverlay *self); /* 0x002e8e40 */
/* QuadzillaSignageOverlay */
QuadzillaSignageOverlay *QuadzillaSignageOverlay_ctor(QuadzillaSignageOverlay *self,
                                                      GameObject *manager, int active); /* 0x002e8f80 */
QuadzillaSignageOverlay *QuadzillaSignageOverlay_dtor(QuadzillaSignageOverlay *self,
                                                      short flag);              /* 0x002e9020 */
QuadzillaSignageOverlay *QuadzillaSignageOverlay_Load(QuadzillaSignageOverlay *self,
                                                      struct ParameterBlock *pb,
                                                      const char *section, s32 player); /* 0x002e9110 */
int   QuadzillaSignageOverlay_Tick(QuadzillaSignageOverlay *self, float dt);    /* 0x002e94a0 */
void  QuadzillaSignageOverlay_ShowMessage(QuadzillaSignageOverlay *self, s32 sign, float seconds); /* 0x002e9510 */
int   QuadzillaSignageOverlay_SetMessageText(void *self, s32 line, const char *text); /* 0x002e9650 */
void  QuadzillaSignageOverlay_HideMessage(void *self, s32 sign);                /* 0x002e96b0 */
void  QuadzillaSignageOverlay_HideMessages(void *self);                         /* 0x002e97f0 */
void  QuadzillaSignageOverlay_Place(QuadzillaSignageOverlay *self, s32 x, s32 y); /* 0x002e9830 */
/* QuadzillaControllerOverlay */
QuadzillaControllerOverlay *QuadzillaControllerOverlay_ctor(QuadzillaControllerOverlay *self,
                                                            GameObject *manager,
                                                            int active);        /* 0x002e9920 */
QuadzillaControllerOverlay *QuadzillaControllerOverlay_dtor(QuadzillaControllerOverlay *self,
                                                            short flag);        /* 0x002e9990 */
QuadzillaControllerOverlay *QuadzillaControllerOverlay_Load(QuadzillaControllerOverlay *self,
                                                            struct ParameterBlock *pb,
                                                            const char *section,
                                                            s32 player);        /* 0x002e99f0 */
int   QuadzillaControllerOverlay_Tick(QuadzillaControllerOverlay *self, float dt); /* 0x002e9c90 */
void  QuadzillaControllerOverlay_ShowStick(GameObject *self, s32 stick, s32 on); /* 0x002ea060 */
void  QuadzillaControllerOverlay_FreezeStick(GameObject *self, s32 stick, s32 frozen); /* 0x002ea140 */
void  QuadzillaControllerOverlay_Reset(GameObject *self);                       /* 0x002ea260 */
/* MarkerLights */
MarkerLights *MarkerLights_ctor(MarkerLights *self, int active);                /* 0x002ea3d0 */
GameObject *MarkerLights_Init(MarkerLights *self, const char *model, struct Terrain *terrain,
                              s32 player, float scale);                         /* 0x002ea490 */
int   MarkerLights_Tick(MarkerLights *self, float dt);                          /* 0x002ea500 */
int   MarkerLights_Render3D(MarkerLights *self);                                /* 0x002ea840 */
void  MarkerLights_SetTarget(void *self, const Vec4 *pos, const Vec4 *dir);     /* 0x002ea880 */
/* QuadzillaHillScoreHud */
QuadzillaHillScoreHud *QuadzillaHillScoreHud_ctor(QuadzillaHillScoreHud *self,
                                                  GameObject *manager, int active); /* 0x002eaa00 */
QuadzillaHillScoreHud *QuadzillaHillScoreHud_dtor(QuadzillaHillScoreHud *self,
                                                  short flag);                  /* 0x002eaa60 */
QuadzillaHillScoreHud *QuadzillaHillScoreHud_Load(QuadzillaHillScoreHud *self,
                                                  struct ParameterBlock *pb, const char *section,
                                                  s32 player);                  /* 0x002eaac0 */
void  QuadzillaHillScoreHud_Init(GameObject *self, s32 count, struct KingHill *hills); /* 0x002eac20 */
void  QuadzillaHillScoreHud_SetPos(GameObject *self, s32 hill, s32 x, s32 y);  /* 0x002eafc0 */
void  QuadzillaHillScoreHud_Show(GameObject *self, s32 hill, s32 on);          /* 0x002eb0b0 */
void  QuadzillaHillScoreHud_SetOwner(GameObject *self, s32 hill, s32 owner);   /* 0x002eb0e0 */
/* the TU's tail */
RunwayLights *RunwayLights_dtor(RunwayLights *self, short flag);                /* 0x002eb220 */
int   ContainerList_PlaceText_AddUnique(ContainerList *self, struct MenuItem *item); /* 0x002eb290 */
/* the ContainerList instantiations */
ContainerList *ContainerList_Parts_ctor(ContainerList *self);                   /* 0x002eb360 */
int   ContainerList_Parts_Init(ContainerList *self, s32 capacity, s32 growBy);  /* 0x002eb390 */
int   ContainerList_Parts_Add(ContainerList *self, OverlayParts *item);         /* 0x002eb410 */
int   ContainerList_Parts_RemoveAt(ContainerList *self, s32 i);                 /* 0x002eb490 */
OverlayParts *ContainerList_Parts_Get(ContainerList *self, s32 i);              /* 0x002eb4f0 */
ContainerList *ContainerList_Point_ctor(ContainerList *self);                   /* 0x002eb510 */
int   ContainerList_Point_Init(ContainerList *self, s32 capacity, s32 growBy);  /* 0x002eb540 */
int   ContainerList_Point_Add(ContainerList *self, const Vec4 *item);           /* 0x002eb5c0 */
int   ContainerList_Point_Remove(ContainerList *self, const Vec4 *item);        /* 0x002eb640 */
const Vec4 *ContainerList_Point_Get(ContainerList *self, s32 i);                /* 0x002eb6c0 */
void  ContainerList_Point_Clear(ContainerList *self);                           /* 0x002eb6e0 */
ContainerList *ContainerList_Vehicle_ctor(ContainerList *self);                 /* 0x002eb720 */
int   ContainerList_Vehicle_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002eb750 */
int   ContainerList_Vehicle_Add(ContainerList *self, struct QuadzillaVehicle *item); /* 0x002eb7d0 */
struct QuadzillaVehicle *ContainerList_Vehicle_Get(ContainerList *self, s32 i); /* 0x002eb850 */
s32   QuadzillaUI_Justification(char c);                                       /* 0x002ebb80 */

#endif /* CURATED_QUADZILLA_OVERLAYS_H */
