/* ingame_menus.h - the in-game menus (TU QuadzillaInGameMenus.cpp,
 * 0x2b93b0-0x2c9aff), for the curated TUs: Menu (vtable 0x45e0f0 :
 * GameObject), a screen menu read from a parameter block - its text lines
 * (MenuItem and its kinds), icons, the selection's icons and colours, the
 * key repeat - and its kinds: InGameMenu (the pause menu), PromptMenu (a
 * question), StuntObjectiveMenu (the stunt objectives), OverlayMenu (the
 * overlays shown), RaceOverMenu (the results), MemoryCardMenu (the
 * card's saves and loads) and GhostMenu (the ghosts on the card).
 */
#ifndef CURATED_INGAME_MENUS_H
#define CURATED_INGAME_MENUS_H

#include "curated/text_overlay.h"       /* ScreenObject, ScreenText */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/parameter_block.h"    /* ParameterBlock */
#include "curated/game_object.h"        /* GameObject, ContainerList */

struct Menu;
struct ScreenTextFont;
struct DmaRenderItem;
struct ControlEvent;
struct PSXSoundGroup;

/* a menu's icon (ScreenObject, 0x50 B) */
typedef struct MenuIcon {
    ScreenObject base;              /* +0x00 */
    u8          flags;              /* +0x4c bit 0: drawn while the menu's hidden ones are
                                       ("ShowWhenHidden") */
    u8          pad4d[3];
} MenuIcon;

/* a menu's text line (vptr at +0x2c; 0x48 B made, its kinds more - field_48
   is theirs): its text and
   value (the first 0x2c bytes are QuadzillaOverlays.cpp's value text) */
typedef struct MenuItem {
    ScreenText *text;               /* +0x00 */
    const char *(*valueFn)(s32 *value); /* +0x04 the value's text ("Text%dValue") */
    s32        *valuePtr;           /* +0x08 the value shown (&value with "Text%dValueData") */
    s32         value;              /* +0x0c "Text%dValueData" (-1) */
    GameObject *owner;              /* +0x10 the overlay owning it (MenuValueText_SetValue
                                       hooks it there; NULL for a menu line) */
    float       offsetX;            /* +0x14 "Text%dOffset" (from the menu's position) */
    float       offsetY;            /* +0x18 */
    float       pivotX;             /* +0x1c the pivot's offset (0, 0: none) */
    float       pivotY;             /* +0x20 */
    s32         field_24;           /* +0x24 0xff */
    s32         field_28;           /* +0x28 */
    void      **vptr;               /* +0x2c MENUITEM_SLOT_* */
    u8          flags;              /* +0x30 MIF_* */
    u8          alpha;              /* +0x31 "Text%dAlpha" (0xff) */
    u8          pad32[2];
    struct Menu *menu;              /* +0x34 */
    s16         type;               /* +0x38 "Text%dType" (MIT_*) */
    u8          pad3a[2];
    struct ScreenTextFont *font;    /* +0x3c "Text%dFont" */
    struct MenuItem **updateTo;     /* +0x40 "Text%dSendUpdateTo": refreshed with it */
    struct MenuItem **alsoShow;     /* +0x44 "Text%dAlsoShowSelected" */
    s32         field_48;           /* +0x48 the kinds' (a selector's state ...) */
} MenuItem;

/* MenuItem.flags */
#define MIF_SELECTABLE          0x01    /* "Text%dSelectable" */
#define MIF_MUSIC_ON            0x02    /* "Text%dMusicOn": the music plays while selected */
#define MIF_SHOW_HIDDEN         0x04    /* "Text%dShowWhenHidden" */
#define MIF_SHOW_SELECTED       0x08    /* "Text%dShowSelected" (1) */
#define MIF_SHOW_LEFT_RIGHT     0x10    /* "Text%dShowLeftRight" */
#define MIF_ALPHA_DIRTY         0x20    /* RenderPre3D sets the text's alpha */

/* MenuItem's slots (its vptr at +0x2c) */
#define MENUITEM_SLOT_REFRESH   0x08    /* 0 (s32): the value's text again */
#define MENUITEM_SLOT_CREATE    0x0c    /* 1: its ScreenText made */
#define MENUITEM_SLOT_KEY       0x10    /* 2 (s32 key, ev) */
#define MENUITEM_SLOT_UNSELECT  0x14    /* 3 */
#define MENUITEM_SLOT_SELECT    0x18    /* 4 */
#define MENUITEM_CALL(i, slot, T) VIRTUAL_CALL(((MenuItem *)(i)), vptr, (slot), T)

/* MenuItem.type ("Text%dType"): the kinds */
#define MIT_TEXT                0       /* MenuItem */
#define MIT_EXIT_MENU           1
#define MIT_RESTART_EVENT       2
#define MIT_MUSIC_TRACK         4
#define MIT_QUIT_EVENT          5
#define MIT_OBJECTIVE           8       /* ObjectiveSelector */
#define MIT_VOLUME              9       /* VolumeSelector ("SoundGroup%dType": 0 music, 1 sfx) */
#define MIT_OVERLAY             10      /* OverlaySelector */
#define MIT_OVERLAY_MENU        11
#define MIT_CAMERA_LOCK         12
#define MIT_RACE_OVER_CONTROL   13
#define MIT_CONTINUE_CHAMP      14
#define MIT_CHANGE_RIDER        15
#define MIT_QUIT_TO_MENU        16
#define MIT_QUIT_TO_CHAMP       17
#define MIT_QUIT_TO_MAIN        18
#define MIT_RETURN_TO_PARENT    19
#define MIT_GOTO_NEXT_MENU      20
#define MIT_TRANSFER_GHOST      21
#define MIT_STATS               22      /* EndOfRaceStats ("Text%dStatLabel", "...Column") */
#define MIT_NAME_ENTRY          23
#define MIT_STAT_LINE           24      /* a plain line listed in Menu.stats */
#define MIT_SAVE_WAYPOINTS      25
#define MIT_POSITION_OVERLAY    26      /* PositionOverlaySelector */

/* the keys a menu answers (ControlBinding_IsMapped's actions, kind 2) */
#define MENUKEY_LEFT            0
#define MENUKEY_RIGHT           1
#define MENUKEY_UP              2
#define MENUKEY_DOWN            3
#define MENUKEY_SELECT          4
#define MENUKEY_BACK            6
#define MENUKEY_APPLY           0x21    /* an overlay selector's choice taken */
#define MENUKEY_START           0x22

/* Menu (vtable 0x45e0f0 : GameObject, 0x138 B) */
typedef struct Menu {
    GameObject  base;               /* +0x000 */
    s32         layout;             /* +0x030 Init's: the event's view layout (QuadzillaEvent.
                                       layout; split views: the renderer synced first) */
    struct Menu *parent;            /* +0x034 the menu it came from (the chain's previous) */
    struct Menu *child;             /* +0x038 the chain's next */
    s32         setupPending;       /* +0x03c (1): PrepareGeom runs slot 30 once */
    s32         shown;              /* +0x040 Show's: the next Render3D unselects them all */
    s32         repeatKeys;         /* +0x044 (1): held keys repeat */
    s32         sel;                /* +0x048 the selection (in selectables) */
    s32         prevSel;            /* +0x04c */
    struct DmaRenderItem *viewBegin; /* +0x050 the full-screen viewport set */
    struct DmaRenderItem *viewEnd;  /* +0x054 the renderer's put back */
    s32         view[6];            /* +0x058 the viewport drawn in (0, 0, 640, 448 ...) */
    s32         savedView[6];       /* +0x070 the renderer's */
    s32         player;             /* +0x088 the pad it answers */
    ContainerList fonts;            /* +0x08c the fonts its lines use */
    MenuItem  **items;              /* +0x0a0 "NumText" */
    s32         itemCount;          /* +0x0a4 */
    MenuIcon  **icons;              /* +0x0a8 "NumIcons" */
    s32         iconCount;          /* +0x0ac */
    MenuItem  **selectables;        /* +0x0b0 the "Selectable" lines in order */
    s32         selCount;           /* +0x0b4 */
    MenuItem  **stats;              /* +0x0b8 the MIT_STAT_LINE lines */
    s32         statCount;          /* +0x0bc */
    MenuIcon  **selIcons;           /* +0x0c0 "NumSelectedIcons": beside the selection */
    s32         selIconCount;       /* +0x0c4 */
    struct ScreenTextFont *selFont; /* +0x0c8 "SelectedFont" */
    MenuIcon  **lrIcons;            /* +0x0cc "NumLeftRightIcons": beside a left/right line */
    s32         lrIconCount;        /* +0x0d0 */
    s32        *iconShown;          /* +0x0d4 [iconCount] */
    s32        *itemShown;          /* +0x0d8 [itemCount] */
    s32         x;                  /* +0x0dc "Position" */
    s32         y;                  /* +0x0e0 */
    s32        *selIconOffsets;     /* +0x0e4 [selIconCount][2] "SelectedIcon%dOffset" */
    s32        *lrIconOffsets;      /* +0x0e8 [lrIconCount][2] */
    u32         selColor;           /* +0x0ec "SelectedColor" (-1) */
    u32         unselColor;         /* +0x0f0 "UnselectedColor" (-1) */
    s32         selAlpha;           /* +0x0f4 "SelectedAlpha" (0xff) */
    s32         unselAlpha;         /* +0x0f8 "UnselectedAlpha" (0xff) */
    float       musicDelay;         /* +0x0fc the jukebox restarted when it runs out */
    s32         field_100;          /* +0x100 */
    s32         blocked;            /* +0x104 a pad lost (its menu up): no keys, no drawing */
    s32         hiddenShown;        /* +0x108 slot 35's */
    s32         pausing;            /* +0x10c the game paused by it */
    void       *link;               /* +0x110 its +8 pointed at player by Show */
    u8          held[4];            /* +0x114 the repeated keys held */
    float       repeatDelay[4];     /* +0x118 0.5 s before the first repeat */
    float       repeatRate[4];      /* +0x128 0.1 s between */
} Menu;

/* Menu's own slots (byte offsets from vptr at +0x08) */
#define MENU_SLOT_INIT          0x74    /* 27 (s32 layout, s32 x, s32 y) */
#ifndef MENU_SLOT_SHOW
#define MENU_SLOT_SHOW          0x78    /* 28 (Menu *parent, s32 player) */
#endif
#define MENU_SLOT_HIDE          0x7c    /* 29 */
#define MENU_SLOT_SETUP         0x80    /* 30: once, before the first frame */
#define MENU_SLOT_REFRESH       0x84    /* 31: the lines' values again */
#define MENU_SLOT_UNSELECT      0x88    /* 32 (int all): the previous selection (or all) */
#define MENU_SLOT_SELECT        0x8c    /* 33 */
#define MENU_SLOT_READ          0x90    /* 34 (ParameterBlock *) */
#define MENU_SLOT_SHOW_HIDDEN   0x94    /* 35 (int on) */
#define MENU_CALL(m, slot, T)   VIRTUAL_CALL(((GameObject *)(m)), vptr, (slot), T)

#define MENU_VTABLE             (QuadzillaMenu_vtable)

/* InGameMenu (vtable 0x45e050 : Menu, 0x148 B): the pause menu - the game's
   sounds paused while up, the music with the lines that want it */
typedef struct InGameMenu {
    Menu        base;               /* +0x000 */
    struct Jukebox *jukebox;        /* +0x138 the game's */
    MenuItem   *songItem;           /* +0x13c the line showing the song (QuadzillaUI_SongName) */
    float       songTime;           /* +0x140 the song's time at the last frame */
    float       keyDelay;           /* +0x144 keys ignored until it runs out */
} InGameMenu;

/* PromptMenu (vtable 0x45dfb0 : Menu, 0x148 B): a yes/no question */
typedef struct PromptMenu {
    Menu        base;               /* +0x000 */
    s32         field_138;          /* +0x138 */
    MenuItem   *nameItem;           /* +0x13c the MIT_NAME_ENTRY line */
    MenuItem   *racerItem;          /* +0x140 the line showing a racer's name */
    u8          pad144[4];
} PromptMenu;

/* StuntObjectiveMenu (vtable 0x45df10 : Menu, 0x170 B): the objectives to
   pick (the event's), each with its marks */
typedef struct StuntObjectiveMenu {
    Menu        base;               /* +0x000 */
    GameObject *event;              /* +0x138 the objective event */
    s32         restartPending;     /* +0x13c the event restarted once its menus are down */
    s32         keepRacers;         /* +0x140 Hide leaves the racers off */
    MenuItem   *objectives[6];      /* +0x144 the MIT_OBJECTIVE lines in use */
    s32         objectiveCount;     /* +0x15c */
    s32         current;            /* +0x160 the objective chosen (-1) */
    MenuIcon  **marks;              /* +0x164 a completed mark per line, then per score */
    s32         markCount;          /* +0x168 */
    s32        *markShown;          /* +0x16c [markCount] */
} StuntObjectiveMenu;

/* an overlay selector's set (0x2c B): the overlays an MIT_OVERLAY line
   turns on */
typedef struct OverlaySelector {
    ContainerList objects;          /* +0x00 "Selector%dOverlayObject%d" (ints, from 1) */
    ContainerList overlays;         /* +0x14 the overlays found */
    u8          kind;               /* +0x28 OVSEL_* from the line's text */
    u8          pad29[3];
} OverlaySelector;

#define OVSEL_TIME              0x01    /* "Tim..." */
#define OVSEL_LAP               0x02    /* "Lap..." */
#define OVSEL_SCORE             0x04    /* "Score" */
#define OVSEL_POSITION          0x08    /* "Pos..." */
#define OVSEL_INFO              0x20    /* "Inf..." */
#define OVSEL_SPEED             0x40    /* "Spe..." */
#define OVSEL_RADAR             0x80    /* "Rad..." */

/* OverlayMenu (vtable 0x45de70 : Menu, 0x140 B): the overlays shown */
typedef struct OverlayMenu {
    Menu        base;               /* +0x000 */
    OverlaySelector **selectors;    /* +0x138 [itemCount] the selector lines' */
    u8          pad13c[4];
} OverlayMenu;

void  Menu_ExitCallback(void *item, Menu *menu);                                /* 0x002b93b0 */
Menu *Menu_ctor(Menu *self, s32 active);                                        /* 0x002b94d0 */
Menu *Menu_dtor(Menu *self, short flag);                                        /* 0x002b9780 */
Menu *Menu_Init(Menu *self, s32 layout, s32 x, s32 y);                           /* 0x002b9bc0 */
int   Menu_PrepareGeom(Menu *self);                                             /* 0x002b9c60 */
void  Menu_BeginView(Menu *self);                                               /* 0x002b9c70 */
void  Menu_EndView(Menu *self);                                                 /* 0x002b9d60 */
int   Menu_RenderPre3D(Menu *self);                                             /* 0x002b9dd0 */
int   Menu_Render3D(Menu *self);                                                /* 0x002b9e90 */
void  Menu_Show(Menu *self, Menu *parent, s32 player);                               /* 0x002ba150 */
void  Menu_Hide(Menu *self);                                                    /* 0x002ba190 */
void  Menu_Setup(Menu *self);                                                   /* 0x002ba1a0 */
void  Menu_ListSelectables(Menu *self);                                         /* 0x002ba1b0 */
int   Menu_Tick(Menu *self, float dt);                                          /* 0x002ba340 */
int   Menu_KeyDown(Menu *self, struct ControlEvent *ev, s32 a2);                /* 0x002ba660 */
int   Menu_KeyUp(Menu *self, struct ControlEvent *ev, s32 a2);                  /* 0x002ba670 */
void  Menu_Read(Menu *self, ParameterBlock *pb);                                /* 0x002ba680 */
void  Menu_Refresh(Menu *self);                                                 /* 0x002bc7a0 */
void  Menu_ShowHidden(Menu *self, s32 on);                                      /* 0x002bc820 */
void  Menu_Unselect(Menu *self, s32 all);                                       /* 0x002bc930 */
void  Menu_Select(Menu *self);                                                  /* 0x002bc9e0 */
void  Menu_InsertNext(Menu *self, Menu *next);                                  /* 0x002bca10 */
void  Menu_Append(Menu *self, Menu *chain);                                     /* 0x002bca30 */
void  Menu_Unlink(Menu *self);                                                  /* 0x002bca60 */
void  Menu_Link(Menu *self, Menu *next);                                        /* 0x002bca90 */
void  Menu_ClearStats(Menu *self);                                              /* 0x002bcaa0 */
InGameMenu *InGameMenu_ctor(InGameMenu *self, s32 active);                      /* 0x002bcb20 */
InGameMenu *InGameMenu_dtor(InGameMenu *self, short flag);                      /* 0x002bcb70 */
InGameMenu *InGameMenu_Load(InGameMenu *self, const char *section, s32 layout, ParameterBlock *pb); /* 0x002bcbe0 */
int   InGameMenu_PrepareGeom(InGameMenu *self);                                 /* 0x002bcd10 */
int   InGameMenu_Tick(InGameMenu *self, float dt);                              /* 0x002bceb0 */
int   InGameMenu_KeyDown(InGameMenu *self, struct ControlEvent *ev, s32 a2);    /* 0x002bd080 */
void  InGameMenu_Show(InGameMenu *self, Menu *parent, s32 player);                   /* 0x002bd570 */
void  InGameMenu_Hide(InGameMenu *self);                                        /* 0x002bd990 */
PromptMenu *PromptMenu_ctor(PromptMenu *self, s32 active);                      /* 0x002bdb10 */
PromptMenu *PromptMenu_dtor(PromptMenu *self, short flag);                      /* 0x002bdb50 */
PromptMenu *PromptMenu_Load(PromptMenu *self, const char *section, s32 layout, ParameterBlock *pb); /* 0x002bdbb0 */
int   PromptMenu_PrepareGeom(PromptMenu *self);                                 /* 0x002bdce0 */
int   PromptMenu_Tick(PromptMenu *self, float dt);                              /* 0x002bde80 */
int   PromptMenu_KeyDown(PromptMenu *self, struct ControlEvent *ev, s32 a2);    /* 0x002bde90 */
void  PromptMenu_Show(PromptMenu *self, Menu *parent, s32 player);                   /* 0x002be150 */
void  PromptMenu_Hide(PromptMenu *self);                                        /* 0x002be270 */
int   PromptMenu_RenderPre3D(PromptMenu *self);                                 /* 0x002be360 */
void  PromptMenu_SetQuitTarget(PromptMenu *self, s32 target);                   /* 0x002be370 */
void  PromptMenu_SetQuitArg(PromptMenu *self, s32 arg);                         /* 0x002be3c0 */
StuntObjectiveMenu *StuntObjectiveMenu_ctor(StuntObjectiveMenu *self, s32 active); /* 0x002be410 */
StuntObjectiveMenu *StuntObjectiveMenu_dtor(StuntObjectiveMenu *self, short flag); /* 0x002be480 */
StuntObjectiveMenu *StuntObjectiveMenu_Load(StuntObjectiveMenu *self, const char *section, s32 layout,
                                            ParameterBlock *pb);               /* 0x002be560 */
int   StuntObjectiveMenu_PrepareGeom(StuntObjectiveMenu *self);                 /* 0x002beaf0 */
int   StuntObjectiveMenu_Tick(StuntObjectiveMenu *self, float dt);              /* 0x002bec90 */
int   StuntObjectiveMenu_KeyDown(StuntObjectiveMenu *self, struct ControlEvent *ev, s32 a2); /* 0x002bee10 */
void  StuntObjectiveMenu_Show(StuntObjectiveMenu *self, Menu *parent, s32 player);   /* 0x002bf1b0 */
int   StuntObjectiveMenu_Render3D(StuntObjectiveMenu *self);                    /* 0x002bf3a0 */
void  StuntObjectiveMenu_Hide(StuntObjectiveMenu *self);                        /* 0x002bf450 */
OverlaySelector *OverlaySelector_ctor(OverlaySelector *self);                   /* 0x002bf4b0 */
OverlaySelector *OverlaySelector_dtor(OverlaySelector *self, short flag);       /* 0x002bf510 */
OverlayMenu *OverlayMenu_ctor(OverlayMenu *self, s32 active);                   /* 0x002bf580 */
OverlayMenu *OverlayMenu_dtor(OverlayMenu *self, short flag);                   /* 0x002bf5c0 */
OverlayMenu *OverlayMenu_Load(OverlayMenu *self, const char *section, s32 layout, ParameterBlock *pb); /* 0x002bf690 */
int   OverlayMenu_PrepareGeom(OverlayMenu *self);                               /* 0x002bf790 */
int   OverlayMenu_Tick(OverlayMenu *self, float dt);                            /* 0x002bf930 */
int   OverlayMenu_KeyDown(OverlayMenu *self, struct ControlEvent *ev, s32 a2);  /* 0x002bf940 */
void  OverlayMenu_Show(OverlayMenu *self, Menu *parent, s32 player);                 /* 0x002bfd40 */
void  OverlayMenu_Hide(OverlayMenu *self);                                      /* 0x002bfde0 */
void  OverlayMenu_Read(OverlayMenu *self, ParameterBlock *pb);                  /* 0x002bfe00 */
void  OverlayMenu_UpdateSelectors(OverlayMenu *self);                           /* 0x002c0250 */
int   Menu_CompareItems(const void *a, const void *b);                          /* 0x002c0660 */

/* a racer's championship standing (8 B) */
typedef struct RacePlace {
    s32         points;             /* +0x0 */
    s32         racer;              /* +0x4 */
} RacePlace;

/* RaceOverMenu (vtable 0x45ddd0 : Menu, 0x180 B): the results - a
   "Text%dPlace" line the racer of that place (the race's, or the
   championship's standings), the MIT_STATS lines in "NumColumns" columns
   (an objective's: their labels and values by its kind) */
typedef struct RaceOverMenu {
    Menu        base;               /* +0x000 */
    s32         field_138;          /* +0x138 */
    RacePlace   standings[5];       /* +0x13c the championship's, with this race's points */
    s32        *placeOf;            /* +0x164 [itemCount] a line's place ("Text%dPlace", 0 none) */
    s32        *racerOf;            /* +0x168 [itemCount] the racer a place line shows */
    s32         byStandings;        /* +0x16c the places are the championship's (the overlay
                                       manager sets it) */
    ContainerList *columns;         /* +0x170 [columnCount] a column's MIT_STATS lines */
    s32         columnCount;        /* +0x174 "NumColumns" */
    s32         nextPage;           /* +0x178 the front end's page after (0x36 the medal) */
    s32         refund;             /* +0x17c the back key leaves, the event's points taken
                                       back */
} RaceOverMenu;

/* MemoryCardMenu (vtable 0x45dd30 : Menu, 0x168 B): the card's saves and
   loads - its message lines (from "Line1"), the OK or Yes/No answers */
typedef struct MemoryCardMenu {
    Menu        base;               /* +0x000 */
    s32         field_138;          /* +0x138 */
    s32         delay;              /* +0x13c frames before the operation runs (2) */
    s32         firstLine;          /* +0x140 the "Line1" line (8 lines from it) */
    s32         xIcon;              /* +0x144 "textures\icon_x"'s icon (-1) */
    s32         circleIcon;         /* +0x148 "textures\icon_circle"'s */
    s32         noItem;             /* +0x14c the "No" line */
    s32         yesItem;            /* +0x150 the "Yes" line */
    s32         okItem;             /* +0x154 the "OK" line */
    s32         arg;                /* +0x158 the operation's (the save's index) */
    s32         state;              /* +0x15c MCM_* (1) */
    s32         op;                 /* +0x160 the operation asked: MCM_AUTOSAVE, _SAVE, _LOAD,
                                       _SAVE_COURSE (1) */
    s32         field_164;          /* +0x164 */
} MemoryCardMenu;

/* MemoryCardMenu.state (and .op) */
#define MCM_AUTOSAVE            2       /* the progress saved */
#define MCM_SAVE                3       /* a ghost (the replay) saved */
#define MCM_FORMAT              4
#define MCM_ASK_FORMAT          5       /* the card unformatted: format it? */
#define MCM_FORMATTED           6
#define MCM_FORMAT_FAILED       7
#define MCM_SAVED               9
#define MCM_SAVE_FAILED         10      /* try again? */
#define MCM_LOAD                11      /* a ghost loaded */
#define MCM_LOADED              12
#define MCM_OVERWRITE           13      /* overwrite the save? */
#define MCM_LOAD_FAILED         14      /* try again? */
#define MCM_SAVE_COURSE         15      /* the enduro's course saved */
#define MCM_NO_CARD             17      /* disable the autosave? */
#define MCM_CARD_CHANGED        18
#define MCM_CARD_REMOVED        19
#define MCM_NO_SPACE            20

/* a ghost on the card (8 B; GhostMenu_SetGhosts') */
typedef struct GhostSlot {
    u8          id;                 /* +0x0 Ghost_Encode's track and category (0xff empty) */
    u8          pad1[3];
    float       time;               /* +0x4 its lap */
} GhostSlot;

/* GhostMenu (vtable 0x45dc90 : Menu, 0x160 B): the card's three ghosts -
   one loaded, or this lap saved over one */
typedef struct GhostMenu {
    Menu        base;               /* +0x000 */
    s32         busy;               /* +0x138 no keys (a line's value) */
    s32         loading;            /* +0x13c Load's: loading (1: before the race, only this
                                       track's ghosts) or saving (0: a lap record, any slot) */
    ContainerList lines;            /* +0x140 the MIT_TRANSFER_GHOST lines' indices */
    s32         field_154;          /* +0x154 */
    s32         field_158;          /* +0x158 */
    s32         field_15c;          /* +0x15c */
} GhostMenu;

/* MIT_NAME_ENTRY's line (0x5c B) */
typedef struct MenuNameEntry {
    u8          item[0x48];         /* +0x00 MenuItem's */
    char        name[9];            /* +0x48 the letters (A-Z, 0-9) */
    u8          pad51[3];
    s32         cursor;             /* +0x54 the letter edited */
    s32         racer;              /* +0x58 the record's place */
} MenuNameEntry;

/* ---- part B (0x2c0690-0x2c9aff): the other menus, the lines' kinds, the
   TU's ContainerList copies ---- */
RaceOverMenu *RaceOverMenu_ctor(RaceOverMenu *self, s32 active);                /* 0x002c0690 */
RaceOverMenu *RaceOverMenu_dtor(RaceOverMenu *self, short flag);                /* 0x002c0720 */
ContainerList *ContainerList_MenuItem_dtor(ContainerList *self, short flag);    /* 0x002c07d0 */
RaceOverMenu *RaceOverMenu_Load(RaceOverMenu *self, const char *section, s32 layout, ParameterBlock *pb); /* 0x002c0830 */
void  RaceOverMenu_Read(RaceOverMenu *self, ParameterBlock *pb);                /* 0x002c08f0 */
void  RaceOverMenu_ShowHidden(RaceOverMenu *self, s32 on);                      /* 0x002c0b10 */
int   RaceOverMenu_PrepareGeom(RaceOverMenu *self);                             /* 0x002c0bd0 */
int   RaceOverMenu_Tick(RaceOverMenu *self, float dt);                          /* 0x002c0d70 */
int   RaceOverMenu_KeyDown(RaceOverMenu *self, struct ControlEvent *ev, s32 a2); /* 0x002c0d80 */
void  RaceOverMenu_Show(RaceOverMenu *self, Menu *parent, s32 player);          /* 0x002c1120 */
void  RaceOverMenu_Hide(RaceOverMenu *self);                                    /* 0x002c1c50 */
MemoryCardMenu *MemoryCardMenu_ctor(MemoryCardMenu *self, s32 active);          /* 0x002c1c70 */
MemoryCardMenu *MemoryCardMenu_dtor(MemoryCardMenu *self, short flag);          /* 0x002c1ce0 */
MemoryCardMenu *MemoryCardMenu_Load(MemoryCardMenu *self, const char *section, s32 layout,
                                    ParameterBlock *pb);                       /* 0x002c1d40 */
int   MemoryCardMenu_PrepareGeom(MemoryCardMenu *self);                         /* 0x002c1e80 */
int   MemoryCardMenu_Tick(MemoryCardMenu *self, float dt);                      /* 0x002c2020 */
void  MemoryCardMenu_SaveResult(MemoryCardMenu *self, s32 result);              /* 0x002c24c0 */
void  MemoryCardMenu_LoadResult(MemoryCardMenu *self, s32 result);              /* 0x002c2aa0 */
int   MemoryCardMenu_KeyDown(MemoryCardMenu *self, struct ControlEvent *ev, s32 a2); /* 0x002c2cd0 */
void  MemoryCardMenu_Show(MemoryCardMenu *self, Menu *parent, s32 player);      /* 0x002c34a0 */
void  MemoryCardMenu_ClearLines(MemoryCardMenu *self);                          /* 0x002c35b0 */
void  MemoryCardMenu_FindLines(MemoryCardMenu *self);                           /* 0x002c3670 */
void  MemoryCardMenu_Buttons(MemoryCardMenu *self, s32 set);                    /* 0x002c3830 */
void  MemoryCardMenu_CardChanged(MemoryCardMenu *self);                         /* 0x002c39a0 */
void  MemoryCardMenu_StartFormat(MemoryCardMenu *self);                         /* 0x002c3bc0 */
void  MemoryCardMenu_StartAutoSave(MemoryCardMenu *self);                       /* 0x002c3d50 */
void  MemoryCardMenu_StartLoad(MemoryCardMenu *self, s32 arg);                  /* 0x002c3f10 */
void  MemoryCardMenu_StartSave(MemoryCardMenu *self, s32 arg);                  /* 0x002c4060 */
void  MemoryCardMenu_StartSaveCourse(MemoryCardMenu *self, s32 arg, s32 force); /* 0x002c4240 */
void  MemoryCardMenu_CardRemoved(MemoryCardMenu *self);                         /* 0x002c44a0 */
void  MemoryCardMenu_AskOverwrite(MemoryCardMenu *self, s32 arg);               /* 0x002c4730 */
void  MemoryCardMenu_Hide(MemoryCardMenu *self);                                /* 0x002c47b0 */
GhostMenu *GhostMenu_ctor(GhostMenu *self, s32 active);                         /* 0x002c4820 */
GhostMenu *GhostMenu_dtor(GhostMenu *self, short flag);                         /* 0x002c48b0 */
GhostMenu *GhostMenu_Load(GhostMenu *self, const char *section, s32 layout, ParameterBlock *pb,
                          s32 loading);                                         /* 0x002c4930 */
int   GhostMenu_PrepareGeom(GhostMenu *self);                                   /* 0x002c4a70 */
int   GhostMenu_KeyDown(GhostMenu *self, struct ControlEvent *ev, s32 a2);      /* 0x002c4c10 */
void  GhostMenu_Show(GhostMenu *self, Menu *parent, s32 player);                /* 0x002c4f20 */
void  GhostMenu_Hide(GhostMenu *self);                                          /* 0x002c4fb0 */
void  GhostMenu_SetGhosts(GhostMenu *self, const GhostSlot *ghosts);            /* 0x002c5000 */
MenuItem *MenuItem_Create(MenuItem *self);                                      /* 0x002c59e0 */
int   MenuItem_Key(MenuItem *self, s32 key, struct ControlEvent *ev);           /* 0x002c5a40 */
void  MenuItem_Unselect(MenuItem *self);                                        /* 0x002c5af0 */
void  MenuItem_Select(MenuItem *self);                                          /* 0x002c5c10 */
MenuIcon *MenuIcon_ctor(MenuIcon *self);                                        /* 0x002c57e0 */
MenuIcon *MenuIcon_dtor(MenuIcon *self, short flag);                            /* 0x002c5820 */
MenuItem *MenuItem_ctor(MenuItem *self, Menu *menu);                            /* 0x002c5880 */
MenuItem *MenuItem_dtor(MenuItem *self, short flag);                            /* 0x002c5980 */
MenuItem *MenuItem_ExitMenu_ctor(MenuItem *self, Menu *menu);                   /* 0x002c5e50 */
MenuItem *MenuItem_ExitMenu_dtor(MenuItem *self, short flag);                   /* 0x002c5e90 */
MenuItem *MenuItem_RestartEvent_ctor(MenuItem *self, Menu *menu);               /* 0x002c5fe0 */
MenuItem *MenuItem_RestartEvent_dtor(MenuItem *self, short flag);               /* 0x002c6020 */
MenuItem *MenuItem_MusicTrackChange_ctor(MenuItem *self, Menu *menu);           /* 0x002c60f0 */
MenuItem *MenuItem_MusicTrackChange_dtor(MenuItem *self, short flag);           /* 0x002c6130 */
MenuItem *MenuItem_QuitEvent_ctor(MenuItem *self, Menu *menu);                  /* 0x002c6290 */
MenuItem *MenuItem_QuitEvent_dtor(MenuItem *self, short flag);                  /* 0x002c62d0 */
MenuItem *MenuItem_ContinueChampionshipEvent_ctor(MenuItem *self, Menu *menu);  /* 0x002c6430 */
MenuItem *MenuItem_ContinueChampionshipEvent_dtor(MenuItem *self, short flag);  /* 0x002c6470 */
MenuItem *MenuItem_ChangeATVRider_ctor(MenuItem *self, Menu *menu);             /* 0x002c66b0 */
MenuItem *MenuItem_ChangeATVRider_dtor(MenuItem *self, short flag);             /* 0x002c66f0 */
MenuItem *MenuItem_QuitToMenu_ctor(MenuItem *self, Menu *menu);                 /* 0x002c6850 */
MenuItem *MenuItem_QuitToMenu_dtor(MenuItem *self, short flag);                 /* 0x002c6890 */
MenuItem *MenuItem_QuitToMainMenuPrompt_ctor(MenuItem *self, Menu *menu);       /* 0x002c69e0 */
MenuItem *MenuItem_QuitToMainMenuPrompt_dtor(MenuItem *self, short flag);       /* 0x002c6a20 */
MenuItem *MenuItem_QuitToChampionshipMenuPrompt_ctor(MenuItem *self, Menu *menu); /* 0x002c6c80 */
MenuItem *MenuItem_QuitToChampionshipMenuPrompt_dtor(MenuItem *self, short flag); /* 0x002c6cc0 */
MenuItem *MenuItem_ReturnToParent_ctor(MenuItem *self, Menu *menu);             /* 0x002c6df0 */
MenuItem *MenuItem_ReturnToParent_dtor(MenuItem *self, short flag);             /* 0x002c6e30 */
MenuItem *MenuItem_ObjectiveSelector_ctor(MenuItem *self, Menu *menu);          /* 0x002c6f50 */
MenuItem *MenuItem_ObjectiveSelector_dtor(MenuItem *self, short flag);          /* 0x002c6f90 */
MenuItem *MenuItem_VolumeSelector_ctor(MenuItem *self, Menu *menu,
                                       struct PSXSoundGroup *group);           /* 0x002c71d0 */
MenuItem *MenuItem_VolumeSelector_dtor(MenuItem *self, short flag);             /* 0x002c7240 */
void  MenuItem_VolumeSelector_AddGroup(MenuItem *self, struct PSXSoundGroup *group); /* 0x002c7450 */
MenuItem *MenuItem_OverlaySelector_ctor(MenuItem *self, Menu *menu);            /* 0x002c7460 */
MenuItem *MenuItem_OverlaySelector_dtor(MenuItem *self, short flag);            /* 0x002c74a0 */
MenuItem *MenuItem_PositionOverlaySelector_ctor(MenuItem *self, Menu *menu);    /* 0x002c7700 */
MenuItem *MenuItem_PositionOverlaySelector_dtor(MenuItem *self, short flag);    /* 0x002c7740 */
MenuItem *MenuItem_OverlayMenu_ctor(MenuItem *self, Menu *menu);                /* 0x002c7b60 */
MenuItem *MenuItem_OverlayMenu_dtor(MenuItem *self, short flag);                /* 0x002c7ba0 */
MenuItem *MenuItem_CameraLockSelector_ctor(MenuItem *self, Menu *menu);         /* 0x002c7c90 */
MenuItem *MenuItem_CameraLockSelector_dtor(MenuItem *self, short flag);         /* 0x002c7cd0 */
MenuItem *MenuItem_RaceOverMenuControl_ctor(MenuItem *self, Menu *menu);        /* 0x002c7de0 */
MenuItem *MenuItem_RaceOverMenuControl_dtor(MenuItem *self, short flag);        /* 0x002c7e20 */
MenuItem *MenuItem_GotoNextMenu_ctor(MenuItem *self, Menu *menu);               /* 0x002c8060 */
MenuItem *MenuItem_GotoNextMenu_dtor(MenuItem *self, short flag);               /* 0x002c80a0 */
MenuItem *MenuItem_TransferGhost_ctor(MenuItem *self, Menu *menu);              /* 0x002c81a0 */
MenuItem *MenuItem_TransferGhost_dtor(MenuItem *self, short flag);              /* 0x002c81e0 */
MenuItem *MenuItem_EndOfRaceStats_ctor(MenuItem *self, Menu *menu);             /* 0x002c8480 */
MenuItem *MenuItem_EndOfRaceStats_dtor(MenuItem *self, short flag);             /* 0x002c84c0 */
MenuItem *MenuItem_NameEntry_ctor(MenuItem *self, Menu *menu);                  /* 0x002c8530 */
MenuItem *MenuItem_NameEntry_dtor(MenuItem *self, short flag);                  /* 0x002c85d0 */
MenuItem *MenuItem_SaveWaypointRace_ctor(MenuItem *self, Menu *menu);           /* 0x002c8d50 */
MenuItem *MenuItem_SaveWaypointRace_dtor(MenuItem *self, short flag);           /* 0x002c8d90 */
ContainerList *ContainerList_MenuFont_ctor(ContainerList *self);                /* 0x002c91c0 */
int   ContainerList_MenuFont_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002c91f0 */
int   ContainerList_MenuFont_Add(ContainerList *self, struct ScreenTextFont *item); /* 0x002c9270 once */
struct ScreenTextFont *ContainerList_MenuFont_Get(ContainerList *self, s32 i);  /* 0x002c9340 */
ContainerList *ContainerList_MenuOverlay_ctor(ContainerList *self);             /* 0x002c9580 */
int   ContainerList_MenuOverlay_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002c95b0 */
int   ContainerList_MenuOverlay_Add(ContainerList *self, void *item);           /* 0x002c9630 */
void  ContainerList_MenuOverlay_Clear(ContainerList *self);                     /* 0x002c96d0 */

/* the kinds' key slot (MENUITEM_SLOT_KEY) */
int   MenuItem_ExitMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev);   /* 0x002c5ef0 */
int   MenuItem_RestartEvent_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6080 */
int   MenuItem_MusicTrackChange_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6190 */
int   MenuItem_QuitEvent_Key(MenuItem *self, s32 key, struct ControlEvent *ev);  /* 0x002c6330 */
int   MenuItem_ContinueChampionshipEvent_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c64d0 */
int   MenuItem_ChangeATVRider_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6750 */
int   MenuItem_QuitToMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c68f0 */
int   MenuItem_QuitToMainMenuPrompt_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6a80 */
int   MenuItem_QuitToChampionshipMenuPrompt_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6d20 */
int   MenuItem_ReturnToParent_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6e90 */
int   MenuItem_ObjectiveSelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c6ff0 */
int   MenuItem_VolumeSelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c72c0 */
int   MenuItem_OverlaySelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c7500 */
int   MenuItem_PositionOverlaySelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c77a0 */
int   MenuItem_OverlayMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c7c00 */
int   MenuItem_CameraLockSelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c7d30 */
int   MenuItem_RaceOverMenuControl_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c7e80 */
int   MenuItem_GotoNextMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c8100 */
int   MenuItem_TransferGhost_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c8240 */
int   MenuItem_EndOfRaceStats_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c8520 */
int   MenuItem_NameEntry_Key(MenuItem *self, s32 key, struct ControlEvent *ev);  /* 0x002c8630 */
int   MenuItem_SaveWaypointRace_Key(MenuItem *self, s32 key, struct ControlEvent *ev); /* 0x002c8df0 */
void  MenuItem_NameEntry_SetName(MenuItem *self, const char *name);            /* 0x002c8bd0 */
void  MenuItem_NameEntry_Select(MenuItem *self);                                /* 0x002c8c70 */
ContainerList *ContainerList_Place_ctor(ContainerList *self);                   /* 0x002c8f00 */
int   ContainerList_Place_Init(ContainerList *self, s32 capacity, s32 growBy);  /* 0x002c8f30 */
int   ContainerList_Place_Add(ContainerList *self, RacePlace *item);            /* 0x002c8fb0 */
RacePlace *ContainerList_Place_Get(ContainerList *self, s32 i);                 /* 0x002c9030 */
void  ContainerList_Place_Sort(ContainerList *self, int (*compare)(const void *, const void *)); /* 0x002c9050 */
ContainerList *ContainerList_MenuItem_ctor(ContainerList *self);                /* 0x002c9070 */
int   ContainerList_MenuItem_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002c90a0 */
int   ContainerList_MenuItem_Add(ContainerList *self, MenuItem *item);          /* 0x002c9120 */
MenuItem *ContainerList_MenuItem_Get(ContainerList *self, s32 i);               /* 0x002c91a0 */
ContainerList *ContainerList_SoundGroup_ctor(ContainerList *self);              /* 0x002c9360 */
int   ContainerList_SoundGroup_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x002c9390 */
int   ContainerList_SoundGroup_Add(ContainerList *self, struct PSXSoundGroup *item); /* 0x002c9410 */
int   ContainerList_SoundGroup_AddUnique(ContainerList *self, struct PSXSoundGroup *item); /* 0x002c9490 */
struct PSXSoundGroup *ContainerList_SoundGroup_Get(ContainerList *self, s32 i); /* 0x002c9560 */
void *ContainerList_MenuOverlay_Get(ContainerList *self, s32 i);                /* 0x002c96b0 */
int   ContainerList_GameObject_AddUnique(ContainerList *self, GameObject *item); /* 0x002c9710 */
int   ContainerList_Place_Grow(ContainerList *self, s32 capacity);              /* 0x002c97e0 */
int   ContainerList_MenuItem_Grow(ContainerList *self, s32 capacity);           /* 0x002c9880 */
int   ContainerList_MenuFont_Grow(ContainerList *self, s32 capacity);           /* 0x002c9920 */
int   ContainerList_SoundGroup_Grow(ContainerList *self, s32 capacity);         /* 0x002c99c0 */
int   ContainerList_MenuOverlay_Grow(ContainerList *self, s32 capacity);        /* 0x002c9a60 */

#endif /* CURATED_INGAME_MENUS_H */
