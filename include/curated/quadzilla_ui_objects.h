/* quadzilla_ui_objects.h - the front end's own controls (TU
 * QuadzillaUIObjects.cpp, 0x33b4f0-0x33d2af), for the curated TUs: the
 * jukebox's song rows (QuadzillaUIJukeboxControl, the lobby's game rows
 * built on them: QuadzillaUIGameListControl) and the lobby's game panel
 * sliding in from the right (QuadzillaUILobbyGameInfoPanel: the game's
 * name and its four riders' numbers, names and pings).
 */
#ifndef CURATED_QUADZILLA_UI_OBJECTS_H
#define CURATED_QUADZILLA_UI_OBJECTS_H

#include "curated/ui.h"                 /* UIControl, UIManager, ParameterBlock */
#include "curated/text_overlay.h"       /* ScreenText, ScreenObject */

struct UIDamper;

/* QuadzillaUIJukeboxControl (vtable 0x460a50 : UIControl, 0x78 B): a row
   of widgets ("Widget 1" .. "Widget 7") moved and faded together */
typedef struct QuadzillaUIJukeboxControl {
    UIControl   base;               /* +0x00 (0x68 B) */
    s32         x;                  /* +0x68 where its widgets were put (SetPosition) */
    s32         y;                  /* +0x6c */
    s32         off;                /* +0x70 the jukebox's song left out of the playlist
                                       (the lobby's rows: their own flag) */
    s32         alpha;              /* +0x74 the widgets' (0xff) */
} QuadzillaUIJukeboxControl;

/* QuadzillaUIGameListControl (vtable 0x460950 : QuadzillaUIJukeboxControl,
   0xc0 B): a game of the lobby's list (one text) */
typedef struct QuadzillaUIGameListControl {
    QuadzillaUIJukeboxControl base; /* +0x00 */
    s32         id;                 /* +0x78 the game's (-1) */
    char        name[0x40];         /* +0x7c the game's (the lobby pages write it) */
    s32         full;               /* +0xbc (1) */
} QuadzillaUIGameListControl;

/* the panel's states */
#define LGIP_HIDDEN             0
#define LGIP_SHOWING            1       /* sliding in to shownX */
#define LGIP_SHOWN              2
#define LGIP_HIDING             3       /* sliding out to hiddenX */

/* QuadzillaUILobbyGameInfoPanel (vtable 0x4609d0 : GameObject, 0x930 B):
   "ui\frontend\uipages\lobby\panel.dat" - four corner pictures (256 x 256
   each) with the game's name and a row per rider: the row's number,
   "Rider: " and the racer number with the name, "Ping: " and the ping */
typedef struct QuadzillaUILobbyGameInfoPanel {
    GameObject  base;               /* +0x000 */
    u8          shown[4];           /* +0x030 a row filled (its texts drawn) */
    s32         done;               /* +0x034 the slide over (1) */
    s32         field_38;           /* +0x038 */
    struct UIDamper *ease;          /* +0x03c the slide's (0.1 s; new'd by Load) */
    u8          state;              /* +0x040 LGIP_* */
    u8          pad41[3];
    float       hiddenX;            /* +0x044 640: off the screen */
    float       shownX;             /* +0x048 280 */
    float       x;                  /* +0x04c the slide's */
    float       y;                  /* +0x050 28 */
    s32         titleX;             /* +0x054 "GameNameXOffset" (10) */
    s32         titleY;             /* +0x058 "GameNameYOffset" (10) */
    s32         field_5c[3];        /* +0x05c */
    s32         rowStep;            /* +0x068 "InfoLineSpacing" */
    s32         line1X;             /* +0x06c "InfoLine1Xoffset": the rider */
    s32         line1Y;             /* +0x070 "InfoLine1Yoffset": the number, the rider */
    s32         line2X;             /* +0x074 "InfoLine2Xoffset": the ping */
    s32         line2Y;             /* +0x078 "InfoLine2Yoffset": the ping */
    s32         line3X;             /* +0x07c "InfoLine3Xoffset" (not used) */
    s32         line3Y;             /* +0x080 "InfoLine3Yoffset" (not used) */
    s32         riderLabelX;        /* +0x084 "RiderXOffset" */
    s32         digitX;             /* +0x088 "DigitXOffset": the row's number */
    s32         pingLabelX;         /* +0x08c "PingXOffset" */
    ScreenText  pingLabels[4];      /* +0x090 "Ping: " ("Static" look) */
    ScreenText  riderLabels[4];     /* +0x1c0 "Rider: " */
    ScreenText  numbers[4];         /* +0x2f0 "<n>." */
    ScreenObject corners[4];        /* +0x420 "lobby_panelul", "...ur", "...ll", "...lr" */
    ScreenText  title;              /* +0x550 the game's name ("Title" look) */
    ScreenText  names[4];           /* +0x59c ("Info" look; emptied, never placed) */
    ScreenText  pings[4];           /* +0x6cc "<ping>" */
    ScreenText  riders[4];          /* +0x7fc "<number> <name>" */
} QuadzillaUILobbyGameInfoPanel;

QuadzillaUIJukeboxControl *QuadzillaUIJukeboxControl_ctor(QuadzillaUIJukeboxControl *self,
                                                          int active);          /* 0x0033b4f0 */
QuadzillaUIJukeboxControl *QuadzillaUIJukeboxControl_dtor(QuadzillaUIJukeboxControl *self,
                                                          short flag);          /* 0x0033b540 */
void  QuadzillaUIJukeboxControl_Init(QuadzillaUIJukeboxControl *self, ParameterBlock *pb,
                                     const char *name, const char *artist,
                                     UIManager *manager);                       /* 0x0033b5a0 */
void  QuadzillaUIJukeboxControl_SetPosition(QuadzillaUIJukeboxControl *self, s32 x, s32 y); /* 0x0033b970 */
void  QuadzillaUIJukeboxControl_SetAlpha(QuadzillaUIJukeboxControl *self, s32 alpha); /* 0x0033ba80 */

QuadzillaUILobbyGameInfoPanel *QuadzillaUILobbyGameInfoPanel_ctor(QuadzillaUILobbyGameInfoPanel *self,
                                                                  int active);  /* 0x0033bb00 */
QuadzillaUILobbyGameInfoPanel *QuadzillaUILobbyGameInfoPanel_dtor(QuadzillaUILobbyGameInfoPanel *self,
                                                                  short flag);  /* 0x0033bca0 */
QuadzillaUILobbyGameInfoPanel *QuadzillaUILobbyGameInfoPanel_Load(
    QuadzillaUILobbyGameInfoPanel *self);                                       /* 0x0033bdd0 */
void  QuadzillaUILobbyGameInfoPanel_Tick(QuadzillaUILobbyGameInfoPanel *self, float dt); /* 0x0033c810 */
void  QuadzillaUILobbyGameInfoPanel_Render(QuadzillaUILobbyGameInfoPanel *self);  /* 0x0033c9d0 */
void  QuadzillaUILobbyGameInfoPanel_Hide(QuadzillaUILobbyGameInfoPanel *self, float seconds); /* 0x0033ca80 */
void  QuadzillaUILobbyGameInfoPanel_Show(QuadzillaUILobbyGameInfoPanel *self, float seconds); /* 0x0033ca90 */
void  QuadzillaUILobbyGameInfoPanel_Draw(QuadzillaUILobbyGameInfoPanel *self);    /* 0x0033caa0 */
void  QuadzillaUILobbyGameInfoPanel_PlaceFrame(QuadzillaUILobbyGameInfoPanel *self); /* 0x0033ce00 */
void  QuadzillaUILobbyGameInfoPanel_SetRow(QuadzillaUILobbyGameInfoPanel *self, s32 row, s32 ping,
                                           s32 number, const char *name,
                                           const char *tag);                    /* 0x0033cea0 */
void  QuadzillaUILobbyGameInfoPanel_ClearRow(QuadzillaUILobbyGameInfoPanel *self, s32 row); /* 0x0033cf30 */
int   QuadzillaUILobbyGameInfoPanel_Shown(QuadzillaUILobbyGameInfoPanel *self);   /* 0x0033cfa0 */
void  QuadzillaUILobbyGameInfoPanel_SetTitle(QuadzillaUILobbyGameInfoPanel *self,
                                             const char *title);                /* 0x0033cfd0 */
const char *QuadzillaUILobbyGameInfoPanel_Title(QuadzillaUILobbyGameInfoPanel *self); /* 0x0033cff0 */
void  QuadzillaUILobbyGameInfoPanel_SetRowName(QuadzillaUILobbyGameInfoPanel *self, s32 row,
                                               const char *name);               /* 0x0033d010 */
void  QuadzillaUILobbyGameInfoPanel_SetRowPing(QuadzillaUILobbyGameInfoPanel *self, s32 row,
                                               s32 ping);                       /* 0x0033d040 */
void  QuadzillaUILobbyGameInfoPanel_SetRowRider(QuadzillaUILobbyGameInfoPanel *self, s32 row,
                                                s32 number, const char *tag);   /* 0x0033d0b0 */

QuadzillaUIGameListControl *QuadzillaUIGameListControl_ctor(QuadzillaUIGameListControl *self,
                                                            int active);        /* 0x0033d130 */
QuadzillaUIGameListControl *QuadzillaUIGameListControl_dtor(QuadzillaUIGameListControl *self,
                                                            short flag);        /* 0x0033d180 */
void  QuadzillaUIGameListControl_Init(QuadzillaUIGameListControl *self, ParameterBlock *pb,
                                      const char *text, s32 id,
                                      UIManager *manager);                      /* 0x0033d1e0 */
int   QuadzillaUIGameListControl_Render3D(QuadzillaUIGameListControl *self);      /* 0x0033d2a0 */

#endif /* CURATED_QUADZILLA_UI_OBJECTS_H */
