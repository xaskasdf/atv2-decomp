/* QuadzillaUIObjects.cpp - curated reconstruction of TU
 * "QuadzillaUIObjects.cpp" (0x33b4f0-0x33d2af, its name at 0x4469d0): the
 * front end's own controls (curated/quadzilla_ui_objects.h) - the
 * jukebox's song rows (QuadzillaUIJukeboxControl: seven widgets moved
 * and faded together), the lobby's game panel sliding in from the right
 * (QuadzillaUILobbyGameInfoPanel: the game's name and its riders'
 * numbers, names and pings) and the lobby's game rows
 * (QuadzillaUIGameListControl).
 * QuadzillaMemoryCard.cpp ends before it; the free ride event (no assert,
 * QuadzillaEventFreeRide.cpp here) follows at 0x33d2b0.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_ui_objects.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_pages.h" /* UIDamper */
#include "curated/quadzilla_ui_widgets.h" /* QuadzillaUIWidgetAnimatedIcon */
#include "curated/quadzilla_ui_profile.h" /* QuadzillaUIProfile */
#include "curated/quadzilla_settings.h" /* QuadzillaSettings, NetPeer */
#include "curated/quadzilla_game.h"     /* QuadzillaGame (the settings, the fonts) */
#include "curated/screen_text_font.h"   /* ScreenTextFontManager_*, FontNode */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, g_gameConfig */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8420 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8430 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b8440 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b8450 (not used) */

extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);      /* 0x0034d060 */

static const char kFile[] = "QuadzillaUIObjects.cpp";

#define JUKEBOX_CONTROL_VTABLE  (QuadzillaUIJukeboxControl_vtable)
#define GAME_INFO_PANEL_VTABLE  (QuadzillaUILobbyGameInfoPanel_vtable)
#define GAME_LIST_CONTROL_VTABLE (QuadzillaUIGameListControl_vtable)

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define STEXT_DO(t, slot, T)    VIRTUAL_CALL((t), vptr, (slot), T)

#define STEXT_SLOT_SET_POSITION 0x2c    /* 9 (this, float x, float y) */

/* a widget made by the front end's way: set up from pb's section, added to
   the control and to the manager */
#define WIDGET_INIT(w, kind, pb) \
    GO_CALL(w, UIWIDGET_SLOT_INIT, GameObject *(*)(GameObject *, s32, ParameterBlock *))(w, kind, pb)
#define MANAGER_ADD(m, w) \
    GO_CALL(m, UIM_SLOT_ADD_WIDGET, void (*)(UIManager *, GameObject *))(m, w)

#define UIWIDGET_ANIMATED_ICON  (-8)    /* "Animated_Icon" (QuadzillaUIWidgetAnimatedIcon) */

/* ---- QuadzillaUIJukeboxControl ---- */

/* 0x0033b4f0 (72 B) at 0, 0, opaque */
QuadzillaUIJukeboxControl *QuadzillaUIJukeboxControl_ctor(QuadzillaUIJukeboxControl *self,
                                                          int active)
{
    UIControl_ctor(&self->base, active);
    self->base.base.vptr = JUKEBOX_CONTROL_VTABLE;
    self->x = 0;
    self->y = 0;
    self->alpha = 0xff;
    self->off = 0;
    return self;
}

/* 0x0033b540 (96 B) */
QuadzillaUIJukeboxControl *QuadzillaUIJukeboxControl_dtor(QuadzillaUIJukeboxControl *self,
                                                          short flag)
{
    if (self != NULL) {
        self->base.base.vptr = JUKEBOX_CONTROL_VTABLE;
        UIControl_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0033b5a0 (964 B) its seven widgets from pb's "Widget <n>" sections:
   the song's name, its artist, an icon, two animated icons, an icon and
   the name again; each added to the manager too */
void QuadzillaUIJukeboxControl_Init(QuadzillaUIJukeboxControl *self, ParameterBlock *pb,
                                    const char *name, const char *artist, UIManager *manager)
{
    GameObject *w;
    void *p;

    ParameterBlock_SelectSection(pb, "Widget 1");
    w = (__typeof__(w))Mem_New(0x1b8, kFile, 77);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)UIWidgetOverlayText_ctor((UIWidgetOverlayText *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_OVERLAY_TEXT, pb);
    UIWidgetOverlayText_SetText((UIWidgetOverlayText *)w, (char *)name);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);

    ParameterBlock_SelectSection(pb, "Widget 2");
    w = (__typeof__(w))Mem_New(0x1b8, kFile, 86);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)UIWidgetOverlayText_ctor((UIWidgetOverlayText *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_OVERLAY_TEXT, pb);
    UIWidgetOverlayText_SetText((UIWidgetOverlayText *)w, (char *)artist);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);

    ParameterBlock_SelectSection(pb, "Widget 3");
    w = (__typeof__(w))Mem_New(0x78, kFile, 96);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)UIWidgetIcon_ctor((UIWidgetIcon *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_ICON, pb);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);

    ParameterBlock_SelectSection(pb, "Widget 4");
    w = (__typeof__(w))Mem_New(0x78, kFile, 105);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)QuadzillaUIWidgetAnimatedIcon_ctor( (QuadzillaUIWidgetAnimatedIcon *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_ANIMATED_ICON, pb);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);

    ParameterBlock_SelectSection(pb, "Widget 5");
    w = (__typeof__(w))Mem_New(0x78, kFile, 114);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)QuadzillaUIWidgetAnimatedIcon_ctor( (QuadzillaUIWidgetAnimatedIcon *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_ANIMATED_ICON, pb);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);

    ParameterBlock_SelectSection(pb, "Widget 6");
    w = (__typeof__(w))Mem_New(0x78, kFile, 123);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)UIWidgetIcon_ctor((UIWidgetIcon *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_ICON, pb);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);

    ParameterBlock_SelectSection(pb, "Widget 7");
    w = (__typeof__(w))Mem_New(0x1b8, kFile, 132);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)UIWidgetOverlayText_ctor((UIWidgetOverlayText *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_OVERLAY_TEXT, pb);
    UIWidgetOverlayText_SetText((UIWidgetOverlayText *)w, (char *)name);
    UIControl_AddWidget(&self->base, w);
    MANAGER_ADD(manager, w);
}

/* 0x0033b970 (272 B) the widgets moved by the way from the last place to
   x, y */
void QuadzillaUIJukeboxControl_SetPosition(QuadzillaUIJukeboxControl *self, s32 x, s32 y)
{
    GameObject *w;
    Vec4 pos;
    s32 i;

    for (i = 0; i < self->base.widgetCount; i++) {
        w = UIControl_Widget(&self->base, i);
        if (w != NULL) {
            pos = GO_CALL(w, UIWIDGET_SLOT_GET_POSITION, Vec4 (*)(GameObject *))(w);
            pos.x -= (float)self->x;
            pos.y -= (float)self->y;
            GO_CALL(w, UIWIDGET_SLOT_MOVE_TO, void (*)(GameObject *, s32, s32))(w, (s32)(pos.x + (float)x), (s32)(pos.y + (float)y));
        }
    }
    self->x = x;
    self->y = y;
}

/* 0x0033ba80 (124 B) the widgets' alpha */
void QuadzillaUIJukeboxControl_SetAlpha(QuadzillaUIJukeboxControl *self, s32 alpha)
{
    GameObject *w;
    s32 i;

    for (i = 0; i < self->base.widgetCount; i++) {
        w = UIControl_Widget(&self->base, i);
        if (w != NULL)
            GO_CALL(w, UIWIDGET_SLOT_SET_ALPHA, void (*)(GameObject *, s32))(w, alpha);
    }
    self->alpha = alpha;
}

/* ---- QuadzillaUILobbyGameInfoPanel ---- */

/* 0x0033bb00 (412 B) hidden at 640 (shown at 280), 28 down; the slide
   over; its texts and corners made */
QuadzillaUILobbyGameInfoPanel *QuadzillaUILobbyGameInfoPanel_ctor(QuadzillaUILobbyGameInfoPanel *volatile self,
                                                                  int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = GAME_INFO_PANEL_VTABLE;
    __construct_array(self->pingLabels, (void *)PSXScreenText_ctor, (void *)PSXScreenText_dtor,
                      sizeof(ScreenText), 4);
    __construct_array(self->riderLabels, (void *)PSXScreenText_ctor, (void *)PSXScreenText_dtor,
                      sizeof(ScreenText), 4);
    __construct_array(self->numbers, (void *)PSXScreenText_ctor, (void *)PSXScreenText_dtor,
                      sizeof(ScreenText), 4);
    __construct_array(self->corners, (void *)ScreenObject_ctor, (void *)ScreenObject_dtor,
                      sizeof(ScreenObject), 4);
    PSXScreenText_ctor(&self->title);
    __construct_array(self->names, (void *)PSXScreenText_ctor, (void *)PSXScreenText_dtor,
                      sizeof(ScreenText), 4);
    __construct_array(self->pings, (void *)PSXScreenText_ctor, (void *)PSXScreenText_dtor,
                      sizeof(ScreenText), 4);
    __construct_array(self->riders, (void *)PSXScreenText_ctor, (void *)PSXScreenText_dtor,
                      sizeof(ScreenText), 4);
    self->state = LGIP_HIDDEN;
    self->hiddenX = 640.0f;
    { QuadzillaUILobbyGameInfoPanel * s_ = self; s_->x = s_->hiddenX; }
    self->shownX = 280.0f;
    self->y = 28.0f;
    self->titleX = 10;
    self->titleY = 10;
    self->done = 1;
    self->ease = NULL;
    return self;
}

/* 0x0033bca0 (300 B) the slide's damper deleted */
QuadzillaUILobbyGameInfoPanel *QuadzillaUILobbyGameInfoPanel_dtor(QuadzillaUILobbyGameInfoPanel *self,
                                                                  short flag)
{
    if (self != NULL) {
        self->base.vptr = GAME_INFO_PANEL_VTABLE;
        if (self->ease != NULL)
            Mem_Delete(self->ease);
        __destroy_arr(self->riders, (void *)PSXScreenText_dtor, sizeof(ScreenText), 4);
        __destroy_arr(self->pings, (void *)PSXScreenText_dtor, sizeof(ScreenText), 4);
        __destroy_arr(self->names, (void *)PSXScreenText_dtor, sizeof(ScreenText), 4);
        PSXScreenText_dtor(&self->title, -1);
        __destroy_arr(self->corners, (void *)ScreenObject_dtor, sizeof(ScreenObject), 4);
        __destroy_arr(self->numbers, (void *)PSXScreenText_dtor, sizeof(ScreenText), 4);
        __destroy_arr(self->riderLabels, (void *)PSXScreenText_dtor, sizeof(ScreenText), 4);
        __destroy_arr(self->pingLabels, (void *)PSXScreenText_dtor, sizeof(ScreenText), 4);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a look of the "Text" section: <key>Color (40, 40, 40 the default) and
   <key>Alpha (0xff) made one colour, <key>FontName loaded, its
   <key>MaterialName (the font's name the default) (inlined) */
static inline ScreenTextFont *LobbyPanel_ReadLook(ParameterBlock *pb, const char *colorKey,
                                           const char *alphaKey, const char *fontKey,
                                           const char *materialKey, Vec4 *c, s32 *alpha,
                                           u32 *color, char *material)
{
    float def[4];
    char fontName[0x110];
    const char *names;
    FontNode *node;

    def[3] = 1.0f;
    def[0] = 40.0f;
    def[1] = 40.0f;
    def[2] = 40.0f;
    ParameterBlock_GetVector(pb, colorKey, def, &c->x);
    ParameterBlock_GetInt(pb, alphaKey, 0xff, alpha);
    *color = (u32)(s32)c->z | (u32)*alpha << 24 | (u32)(s32)c->x << 16 | (u32)(s32)c->y << 8;
    ParameterBlock_GetText(pb, fontKey, fontName, 0x104);
    ParameterBlock_GetString(pb, materialKey, fontName, material, 0x104);
    names = fontName;
    ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, &names, 0);
    node = ScreenTextFontManager_Find(GAME()->fonts, fontName);
    return (node != NULL) ? node->font : NULL;
}

/* LobbyPanel_ReadLook's colour and alpha into the caller's (inlined) */
static inline void LobbyPanel_ReadColor_In(ParameterBlock *pb, const char *colorKey, const char *alphaKey, Vec4 *c,
                                           s32 *alpha)
{
    float def[4];

    def[0] = 40.0f;
    def[1] = 40.0f;
    def[2] = 40.0f;
    def[3] = 1.0f;
    {
        float *d = def;

        ParameterBlock_GetVector(pb, colorKey, d, &c->x);
    }
    ParameterBlock_GetInt(pb, alphaKey, 0xff, alpha);
}

/* a font's name and material into the caller's buffers (inlined) */
static inline void LobbyPanel_ReadFontNames(char *fontName, ParameterBlock *pb, const char *fontKey,
                                            const char *materialKey, char *material)
{
    ParameterBlock_GetText(pb, fontKey, fontName, 0x104);
    ParameterBlock_GetString(pb, materialKey, fontName, material, 0x104);
}

/* the font (names: the one of a list of the caller's own, a zero template each) loaded and found */
static inline ScreenTextFont *LobbyPanel_LoadFont(const char **names, const char *fontName)
{
    FontNode *node;

    ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, names, 0);
    node = ScreenTextFontManager_Find(GAME()->fonts, fontName);
    return (node != NULL) ? node->font : NULL;
}

/* a corner's picture at 0, 0 (its y in a variable: the original loads it first) */
#define LOBBY_CORNER(i, name) \
    { \
        float y_ = 0.0f; \
 \
        ScreenObject_Setup(&self->corners[i], name, 0.0f, y_, 0); \
    }


/* 0x0033bdd0 (2616 B) vtable slot 10: "ui\frontend\uipages\lobby\panel.dat"'s
   "Text" section - the rows' labels and numbers ("Static" look), their
   names, pings and riders ("Info"), the game's name ("Title"); the
   corners at the hidden place; the offsets; the slide's damper (0.1 s)
   from the hidden place. Hidden */
QuadzillaUILobbyGameInfoPanel *QuadzillaUILobbyGameInfoPanel_Load(QuadzillaUILobbyGameInfoPanel *self)
{
    ParameterBlock pb;
    Vec4 c;
    char fontName[0x110];
    char material[0x110];
    char number[8];
    ScreenTextFont *font;
    UIDamper *d;
    u32 color;
    s32 alpha;
    s32 i;
    s32 i_2;

    self->state = LGIP_HIDDEN;
    self->done = 1;
    ParameterBlock_ctor(&pb);
    VU0_SET_DEFAULT(&c);
    ParameterBlock_Open(&pb, "ui\\frontend\\uipages\\lobby\\panel.dat", 0);
    ParameterBlock_SelectSection(&pb, "Text");

    LobbyPanel_ReadColor_In(&pb, "StaticColor", "StaticAlpha", &c, &alpha);
    color = (u32)alpha << 24 | (u32)(s32)c.x << 16 | (u32)(s32)c.y << 8 | (u32)(s32)c.z;
    LobbyPanel_ReadFontNames(fontName, &pb, "StaticFontName", "StaticMaterialName", material);
    {
        const char *names[1] = { fontName };

        font = LobbyPanel_LoadFont(names, fontName);
    }
    for (i = 0; i < 4; i++)
        self->shown[(u32)i] = 0;
    for (i_2 = 0; i_2 < 4; i_2++) {
        snprintf(number, 5, "%d.", i_2 + 1);
        STEXT_DO(&self->pingLabels[i_2], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->pingLabels[i_2], font, material, 10, "Ping: ");
        STEXT_DO(&self->riderLabels[i_2], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->riderLabels[i_2], font, material, 10, "Rider: ");
        STEXT_DO(&self->numbers[i_2], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->numbers[i_2], font, material, 5, number);
        STEXT_DO(&self->pingLabels[i_2], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->pingLabels[i_2], color);
        STEXT_DO(&self->riderLabels[i_2], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->riderLabels[i_2], color);
        STEXT_DO(&self->numbers[i_2], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->numbers[i_2], color);
        STEXT_DO(&self->pingLabels[i_2], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->pingLabels[i_2], (s16)alpha);
        STEXT_DO(&self->riderLabels[i_2], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->riderLabels[i_2], (s16)alpha);
        STEXT_DO(&self->numbers[i_2], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->numbers[i_2], (s16)alpha);
    }

    LobbyPanel_ReadColor_In(&pb, "InfoColor", "InfoAlpha", &c, &alpha);
    color = (u32)alpha << 24 | (u32)(s32)c.x << 16 | (u32)(s32)c.y << 8 | (u32)(s32)c.z;
    LobbyPanel_ReadFontNames(fontName, &pb, "InfoFontName", "InfoMaterialName", material);
    {
        const char *names[1] = { fontName };

        font = LobbyPanel_LoadFont(names, fontName);
    }
    for (i = 0; i < 4; i++) {
        STEXT_DO(&self->names[i], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->names[i], font, material, 0x20, "Player Name");
        STEXT_DO(&self->pings[i], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->pings[i], font, material, 10, "9999");
        STEXT_DO(&self->riders[i], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->riders[i], font, material, 100, "## Jersey Name");
        STEXT_DO(&self->names[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->names[i], color);
        STEXT_DO(&self->pings[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->pings[i], color);
        STEXT_DO(&self->riders[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->riders[i], color);
        STEXT_DO(&self->names[i], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->names[i], (s16)alpha);
        STEXT_DO(&self->pings[i], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->pings[i], (s16)alpha);
        STEXT_DO(&self->riders[i], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->riders[i], (s16)alpha);
    }

    {
        ScreenTextFont *titleFont;

        LobbyPanel_ReadColor_In(&pb, "TitleColor", "TitleAlpha", &c, &alpha);
        color = (u32)alpha << 24 | (u32)(s32)c.x << 16 | (u32)(s32)c.y << 8 | (u32)(s32)c.z;
        LobbyPanel_ReadFontNames(fontName, &pb, "TitleFontName", "TitleMaterialName", material);
        {
            const char *names[1] = { fontName };

            titleFont = LobbyPanel_LoadFont(names, fontName);
        }

        STEXT_DO(&self->title, STEXT_SLOT_INIT,
                 void (*)(ScreenText *, ScreenTextFont *, const char *, s32, const char *))(
            &self->title, titleFont, material, 0x40, "Game 01");
    }
    STEXT_DO(&self->title, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(&self->title, color);
    STEXT_DO(&self->title, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(&self->title,
                                                                             (s16)alpha);

    LOBBY_CORNER(0, "lobby_panelul")
    LOBBY_CORNER(1, "lobby_panelur")
    LOBBY_CORNER(2, "lobby_panelll")
    LOBBY_CORNER(3, "lobby_panellr")
    VEC2_SET(&self->corners[0], self->hiddenX, self->y);
    VEC2_SET(&self->corners[1], self->hiddenX + 256.0f, self->y);
    VEC2_SET(&self->corners[2], self->hiddenX, self->y + 256.0f);
    VEC2_SET(&self->corners[3], self->hiddenX + 256.0f, self->y + 256.0f);
    self->corners[0].alpha = 0xff;
    self->corners[1].alpha = 0xff;
    self->corners[2].alpha = 0xff;
    self->corners[3].alpha = 0xff;

    ParameterBlock_ReadInt(&pb, "GameNameXOffset", &self->titleX);
    ParameterBlock_ReadInt(&pb, "GameNameYOffset", &self->titleY);
    /* the name's y from the hidden x too (as the original); Draw places it */
    {
        float x_ = self->hiddenX + (float)self->titleX;
        float y_ = self->hiddenX + (float)self->titleY;

        STEXT_DO(&self->title, STEXT_SLOT_SET_POSITION, void (*)(ScreenText *, float, float))(
            &self->title, x_, y_);
    }
    ParameterBlock_ReadInt(&pb, "InfoLine1Xoffset", &self->line1X);
    ParameterBlock_ReadInt(&pb, "InfoLine1Yoffset", &self->line1Y);
    ParameterBlock_ReadInt(&pb, "InfoLine2Xoffset", &self->line2X);
    ParameterBlock_ReadInt(&pb, "InfoLine2Yoffset", &self->line2Y);
    ParameterBlock_ReadInt(&pb, "InfoLine3Xoffset", &self->line3X);
    ParameterBlock_ReadInt(&pb, "InfoLine3Yoffset", &self->line3Y);
    ParameterBlock_ReadInt(&pb, "InfoLineSpacing", &self->rowStep);
    ParameterBlock_ReadInt(&pb, "RiderXOffset", &self->riderLabelX);
    ParameterBlock_ReadInt(&pb, "DigitXOffset", &self->digitX);
    ParameterBlock_ReadInt(&pb, "PingXOffset", &self->pingLabelX);

    d = (UIDamper *)Mem_New(0x14, kFile, 462);
    if (d != NULL) {
        d->value = self->hiddenX;
        d->rate = 0.1f;
        d->max = 3.4028235e38f;
        d->min = -3.4028235e38f;
        d->gain = 1.0f;
    }
    self->ease = d;
    ParameterBlock_dtor(&pb, -1);
    return self;
}

/* a damper eased toward target over dt (inlined) */
static inline float UIDamper_Ease(UIDamper *d, float dt, float target)
{
    d->gain = FMIN(dt, d->rate) / d->rate;
    d->value = d->value + d->gain * (target - d->value);
    return d->value;
}

/* a damper set to value (FLT_MAX: kept) with its rate (inlined) */
static inline void UIDamper_Reset(UIDamper *d, float value, float rate)
{
    if (value != 3.4028235e38f)
        d->value = value;
    d->rate = rate;
    d->gain = 1.0f;
}

/* 0x0033c810 (444 B) the slide eased toward the hidden or the shown place
   (within a pixel: there, the slide over); the base's */
void QuadzillaUILobbyGameInfoPanel_Tick(QuadzillaUILobbyGameInfoPanel *self, float dt)
{
    switch (self->state) {
    case 0:
    case 2:
        break;
    case LGIP_SHOWING:
        self->x = UIDamper_Ease(self->ease, dt, self->shownX);
        if (self->x <= self->shownX + 1.0f) {
            self->x = self->shownX;
            UIDamper_Reset(self->ease, self->shownX, 0.1f);
            self->done = 1;
        }
        break;
    case LGIP_HIDING:
        self->x = UIDamper_Ease(self->ease, dt, self->hiddenX);
        if (self->x >= self->hiddenX - 1.0f) {
            self->x = self->hiddenX;
            UIDamper_Reset(self->ease, self->hiddenX, 0.1f);
            self->done = 1;
        }
        break;
    }
    GameObject_Tick(&self->base, dt);
}

/* 0x0033c9d0 (172 B) the frame and the texts drawn unless hidden; a slide
   over: hidden (hiding) or shown (showing) */
void QuadzillaUILobbyGameInfoPanel_Render(QuadzillaUILobbyGameInfoPanel *self)
{
    if (!(self->state == LGIP_HIDDEN)) {
        switch (self->state) {
        case LGIP_SHOWN:
            QuadzillaUILobbyGameInfoPanel_PlaceFrame(self);
            QuadzillaUILobbyGameInfoPanel_Draw(self);
            break;
        case LGIP_SHOWING:
            QuadzillaUILobbyGameInfoPanel_PlaceFrame(self);
            QuadzillaUILobbyGameInfoPanel_Draw(self);
            if (self->done)
                self->state = LGIP_SHOWN;
            break;
        case LGIP_HIDING:
            QuadzillaUILobbyGameInfoPanel_PlaceFrame(self);
            QuadzillaUILobbyGameInfoPanel_Draw(self);
            if (self->done)
                self->state = LGIP_HIDDEN;
            break;
        }
    }
}

/* 0x0033ca80 (16 B) slid out (seconds not used) */
void QuadzillaUILobbyGameInfoPanel_Hide(QuadzillaUILobbyGameInfoPanel *self, float seconds)
{
    self->state = LGIP_HIDING;
    self->done = 0;
}

/* 0x0033ca90 (16 B) slid in (seconds not used) */
void QuadzillaUILobbyGameInfoPanel_Show(QuadzillaUILobbyGameInfoPanel *self, float seconds)
{
    self->state = LGIP_SHOWING;
    self->done = 0;
}

/* 0x0033caa0 (860 B) the rows cleared, then filled from the peers (their
   racer numbers and tags, their pings) and this console (its profile's
   number and save name, ping 0); the texts placed at the slide's x; drawn
   unless hidden (a row's when filled) */
void QuadzillaUILobbyGameInfoPanel_Draw(QuadzillaUILobbyGameInfoPanel *self)
{
    QuadzillaSettings *s;
    NetPeer *peer;
    s32 i;

    for (i = 0; i < 4; i++)
        QuadzillaUILobbyGameInfoPanel_ClearRow(self, i);
    for (i = 0; i < 3; i++) {
        peer = &SETTINGS()->peers[i];
        if (peer->addrB > -1 && peer->id > -1 && peer->id < 4)
            QuadzillaUILobbyGameInfoPanel_SetRow(self, peer->id, peer->ping, peer->racerNumber, "",
                                                 peer->tag);
    }
    s = SETTINGS();
    peer = &s->local;
    if (peer->addrB > -1 && peer->id >= 0 && peer->id < 4)
        QuadzillaUILobbyGameInfoPanel_SetRow(self, peer->id, 0, s->profiles[0]->racerNumber, "",
                                             s->profiles[0]->saveName);

    STEXT_DO(&self->title, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
        &self->title, self->x + (float)self->titleX, self->y + (float)self->titleY);
    for (i = 0; i < 4; i++) {
        STEXT_DO(&self->numbers[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            &self->numbers[i], self->x + (float)self->digitX,
            self->y + (float)self->line1Y + (float)(self->rowStep * i));
        STEXT_DO(&self->pingLabels[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            &self->pingLabels[i], self->x + (float)self->pingLabelX,
            self->y + (float)self->line2Y + (float)(self->rowStep * i));
        STEXT_DO(&self->riderLabels[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            &self->riderLabels[i], self->x + (float)self->riderLabelX,
            self->y + (float)self->line1Y + (float)(self->rowStep * i));
        STEXT_DO(&self->pings[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            &self->pings[i], self->x + (float)self->line2X,
            self->y + (float)self->line2Y + (float)(self->rowStep * i));
        STEXT_DO(&self->riders[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            &self->riders[i], self->x + (float)self->line1X,
            self->y + (float)self->line1Y + (float)(self->rowStep * i));
    }
    if (self->state == LGIP_HIDDEN)
        return;
    STEXT_DO(&self->title, STEXT_SLOT_DRAW, void (*)(ScreenText *))(&self->title);
    for (i = 0; i < 4; i++) {
        if (self->shown[i]) {
            STEXT_DO(&self->pingLabels[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(
                &self->pingLabels[i]);
            STEXT_DO(&self->riderLabels[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(
                &self->riderLabels[i]);
            STEXT_DO(&self->numbers[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(&self->numbers[i]);
            STEXT_DO(&self->names[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(&self->names[i]);
            STEXT_DO(&self->pings[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(&self->pings[i]);
            STEXT_DO(&self->riders[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(&self->riders[i]);
        }
    }
}

/* 0x0033ce00 (160 B) the corners at the slide's x (256 apart); drawn
   unless hidden */
void QuadzillaUILobbyGameInfoPanel_PlaceFrame(QuadzillaUILobbyGameInfoPanel *self)
{
    VEC2_SET(&self->corners[0], self->x, self->y);
    VEC2_SET(&self->corners[1], self->x + 256.0f, self->y);
    VEC2_SET(&self->corners[2], self->x, self->y + 256.0f);
    VEC2_SET(&self->corners[3], self->x + 256.0f, self->y + 256.0f);
    if (self->state != LGIP_HIDDEN) {
        ScreenObject_Draw(&self->corners[0]);
        ScreenObject_Draw(&self->corners[1]);
        ScreenObject_Draw(&self->corners[2]);
        ScreenObject_Draw(&self->corners[3]);
    }
}

/* 0x0033cea0 (136 B) row's name, ping and rider ("<number> <tag>");
   filled */
void QuadzillaUILobbyGameInfoPanel_SetRow(QuadzillaUILobbyGameInfoPanel *self, s32 row, s32 ping,
                                          s32 number, const char *name, const char *tag)
{
    QuadzillaUILobbyGameInfoPanel_SetRowName(self, row, name);
    QuadzillaUILobbyGameInfoPanel_SetRowPing(self, row, ping);
    QuadzillaUILobbyGameInfoPanel_SetRowRider(self, row, number, tag);
    self->shown[row] = 1;
}

/* 0x0033cf30 (104 B) row emptied (ping 9999, rider 0); not filled */
void QuadzillaUILobbyGameInfoPanel_ClearRow(QuadzillaUILobbyGameInfoPanel *self, s32 row)
{
    QuadzillaUILobbyGameInfoPanel_SetRowName(self, row, "");
    QuadzillaUILobbyGameInfoPanel_SetRowPing(self, row, 9999);
    QuadzillaUILobbyGameInfoPanel_SetRowRider(self, row, 0, "");
    self->shown[row] = 0;
}

/* 0x0033cfa0 (36 B) shown or showing */
int QuadzillaUILobbyGameInfoPanel_Shown(QuadzillaUILobbyGameInfoPanel *self)
{
    return self->state == LGIP_SHOWN || self->state == LGIP_SHOWING;
}

/* 0x0033cfd0 (20 B) the game's name */
void QuadzillaUILobbyGameInfoPanel_SetTitle(QuadzillaUILobbyGameInfoPanel *self, const char *title)
{
    STEXT_DO(&self->title, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(&self->title,
                                                                                     title);
}

/* 0x0033cff0 (20 B) */
const char *QuadzillaUILobbyGameInfoPanel_Title(QuadzillaUILobbyGameInfoPanel *self)
{
    return STEXT_DO(&self->title, STEXT_SLOT_GET_TEXT, const char *(*)(ScreenText *))(&self->title);
}

/* 0x0033d010 (48 B) */
void QuadzillaUILobbyGameInfoPanel_SetRowName(QuadzillaUILobbyGameInfoPanel *self, s32 row,
                                              const char *name)
{
    STEXT_DO(&self->names[row], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
        &self->names[row], name);
}

/* 0x0033d040 (112 B) "<ping>" (4 digits) */
void QuadzillaUILobbyGameInfoPanel_SetRowPing(QuadzillaUILobbyGameInfoPanel *self, s32 row, s32 ping)
{
    char text[8];

    snprintf(text, 5, "%d", ping);
    STEXT_DO(&self->pings[row], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
        &self->pings[row], text);
}

/* 0x0033d0b0 (116 B) "<number> <tag>" */
void QuadzillaUILobbyGameInfoPanel_SetRowRider(QuadzillaUILobbyGameInfoPanel *self, s32 row,
                                               s32 number, const char *tag)
{
    char text[0x70];

    snprintf(text, 100, "%2d %s", number, tag);
    STEXT_DO(&self->riders[row], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
        &self->riders[row], text);
}

/* ---- QuadzillaUIGameListControl ---- */

/* 0x0033d130 (68 B) no game yet */
QuadzillaUIGameListControl *QuadzillaUIGameListControl_ctor(QuadzillaUIGameListControl *self,
                                                            int active)
{
    QuadzillaUIJukeboxControl_ctor(&self->base, active);
    self->base.base.base.vptr = GAME_LIST_CONTROL_VTABLE;
    self->id = -1;
    self->full = 1;
    return self;
}

/* 0x0033d180 (96 B) */
QuadzillaUIGameListControl *QuadzillaUIGameListControl_dtor(QuadzillaUIGameListControl *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = GAME_LIST_CONTROL_VTABLE;
        QuadzillaUIJukeboxControl_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0033d1e0 (180 B) the game's id; its one text from pb (the manager not
   used), a child too */
void QuadzillaUIGameListControl_Init(QuadzillaUIGameListControl *self, ParameterBlock *pb,
                                     const char *text, s32 id, UIManager *manager)
{
    GameObject *w;
    void *p;

    self->id = id;
    w = (__typeof__(w))Mem_New(0x1b8, kFile, 733);
    if (w != NULL)
        w = (__typeof__(w))(GameObject *)UIWidgetOverlayText_ctor((UIWidgetOverlayText *)w, NULL, 1);
    WIDGET_INIT(w, UIWIDGET_OVERLAY_TEXT, pb);
    UIWidgetOverlayText_SetText((UIWidgetOverlayText *)w, (char *)text);
    UIControl_AddWidget(&self->base.base, w);
    GameObject_AddChild(&self->base.base.base, w, 0xffffffff);
}

/* 0x0033d2a0 (8 B) vtable slot 16: the base's */
int QuadzillaUIGameListControl_Render3D(QuadzillaUIGameListControl *self)
{
    return GameObject_Render3D(&self->base.base.base);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const char kBaseObjectName[] = "BaseObject";                      /* 0x00446d40 */
static const void *BaseObject_typeinfo[2] = { kBaseObjectName, 0 };       /* 0x00446d50 */
static const char kGameObjectName[] = "GameObject";                      /* 0x00446d58 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446d68 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { kGameObjectName, GameObject_typeinfo_bases };          /* 0x00446d78 */
static const void *UIControl_typeinfo_bases[] = {            /* 0x00446d90 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIControl_typeinfo[2] = { "UIControl", UIControl_typeinfo_bases };           /* 0x00446da8 */
static const void *QuadzillaUIJukeboxControl_typeinfo_bases[] = { /* 0x00446dd0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIControl_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIJukeboxControl_typeinfo[2] = { "QuadzillaUIJukeboxControl", QuadzillaUIJukeboxControl_typeinfo_bases }; /* 0x00446df0 */
static const void *QuadzillaUIGameListControl_typeinfo_bases[] = { /* 0x00446e00 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIControl_typeinfo, 0, (void *)QuadzillaUIJukeboxControl_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIGameListControl_typeinfo[2] = { "QuadzillaUIGameListControl", QuadzillaUIGameListControl_typeinfo_bases }; /* 0x00446e28 */
static const void *QuadzillaUILobbyGameInfoPanel_typeinfo_bases[] = { /* 0x00446e50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUILobbyGameInfoPanel_typeinfo[2] = { "QuadzillaUILobbyGameInfoPanel", QuadzillaUILobbyGameInfoPanel_typeinfo_bases }; /* 0x00446e68 */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x00446ea0 */
static const void *BaseObject_typeinfo_446eb8[2] = { "BaseObject", 0 };          /* 0x00446eb8 */
static const void *GameObject_typeinfo_446ee0_bases[] = {    /* 0x00446ed0 */
    (void *)BaseObject_typeinfo_446eb8, 0, 0, 0,
};
static const void *GameObject_typeinfo_446ee0[2] = { "GameObject", GameObject_typeinfo_446ee0_bases };          /* 0x00446ee0 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x00446f00 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo_446eb8, 0, (void *)GameObject_typeinfo_446ee0, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x00446f20 */
static const void *FreeRideEvent_typeinfo_bases[] = {        /* 0x00446f30 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo_446eb8, 0, (void *)GameObject_typeinfo_446ee0, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *FreeRideEvent_typeinfo[2] = { "FreeRideEvent", FreeRideEvent_typeinfo_bases };       /* 0x00446f58 */
s64 BaseObject_RefCount(struct BaseObject *);
void FreeRideEvent_Exit(struct FreeRideEvent *, int);
int FreeRideEvent_OnFinish(struct FreeRideEvent *, struct RaceStatus *, void *);
int FreeRideEvent_OnFinishThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int FreeRideEvent_OnRaceOver(struct FreeRideEvent *);
int FreeRideEvent_OnRaceOverThunk(struct RaceStatusEventInterface *);
int FreeRideEvent_OnStuntsEnd(struct FreeRideEvent *, float, void *, int);
int FreeRideEvent_OnStuntsEndThunk(struct RaceStatusEventInterface *, float, void *, int);
int FreeRideEvent_ReadEventInfo(struct FreeRideEvent *, struct ParameterBlock *);
int FreeRideEvent_Restart(struct FreeRideEvent *);
int FreeRideEvent_ShowPopup(struct FreeRideEvent *);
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
int QuadzillaEvent_ActivateRacers(struct QuadzillaEvent *, int);
int QuadzillaEvent_ArenaCenter(struct QuadzillaEvent *, struct Vec4 *, float *);
int QuadzillaEvent_AttachTree(struct QuadzillaEvent *);
int QuadzillaEvent_Begin(struct QuadzillaEvent *);
int QuadzillaEvent_BuildEffects(struct QuadzillaEvent *);
int QuadzillaEvent_BuildScene(struct QuadzillaEvent *);
void QuadzillaEvent_CloseMenus(struct QuadzillaEvent *);
void QuadzillaEvent_CreateSounds(struct QuadzillaEvent *);
void QuadzillaEvent_End(struct QuadzillaEvent *);
void QuadzillaEvent_Finish(struct QuadzillaEvent *);
int QuadzillaEvent_Iface10(struct QuadzillaEvent *);
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11(struct QuadzillaEvent *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13(struct QuadzillaEvent *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14(struct QuadzillaEvent *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2(struct QuadzillaEvent *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5(struct QuadzillaEvent *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6(struct QuadzillaEvent *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8(struct QuadzillaEvent *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_LoadRacers(struct QuadzillaEvent *);
int QuadzillaEvent_LoadScene(struct QuadzillaEvent *);
int QuadzillaEvent_LoadShadows(struct QuadzillaEvent *);
int QuadzillaEvent_OnAirTime(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnAirTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnCountdown(struct QuadzillaEvent *, float, float, float);
int QuadzillaEvent_OnCountdownThunk(struct RaceStatusEventInterface *, float, float, float);
int QuadzillaEvent_OnGhostStart(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStop(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLap(struct QuadzillaEvent *, struct RaceStatus *, struct RaceRecord *);
int QuadzillaEvent_OnLapRecord(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTime(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositions(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceStart(struct QuadzillaEvent *, struct RaceStatus *);
int QuadzillaEvent_OnRaceStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *);
int QuadzillaEvent_OnResetTimer(struct QuadzillaEvent *, struct RaceStatus *, void *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnStunt(struct QuadzillaEvent *, void *);
int QuadzillaEvent_OnTrigger(struct QuadzillaEvent *, struct RaceStatus *, void *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
s32 QuadzillaEvent_PositionPoints(struct QuadzillaEvent *, int);
void QuadzillaEvent_Quit(struct QuadzillaEvent *);
int QuadzillaEvent_ReadTrackInfo(struct QuadzillaEvent *, struct ParameterBlock *);
void QuadzillaEvent_ResetReplays(struct QuadzillaEvent *);
void QuadzillaEvent_Scored(struct QuadzillaEvent *, void *);
void QuadzillaEvent_SetLayout(struct QuadzillaEvent *, int);
int QuadzillaEvent_ShowMenu(struct QuadzillaEvent *, int, int, struct GameObject *, int);
int QuadzillaEvent_Slot70(struct QuadzillaEvent *);
void QuadzillaEvent_Slot79(struct QuadzillaEvent *);
void QuadzillaEvent_Slot81(struct QuadzillaEvent *);
int QuadzillaEvent_Start(struct QuadzillaEvent *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *QuadzillaUIGameListControl_vtable[] = { /* 0x00460950 */
    (void *)QuadzillaUIGameListControl_typeinfo, 0, (void *)QuadzillaUIGameListControl_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)UIControl_DeactivateTree, (void *)GameObject_Activate,
    (void *)UIControl_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaUIGameListControl_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaUILobbyGameInfoPanel_vtable[] = { /* 0x004609d0 */
    (void *)QuadzillaUILobbyGameInfoPanel_typeinfo, 0, (void *)QuadzillaUILobbyGameInfoPanel_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)QuadzillaUILobbyGameInfoPanel_Load, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaUIJukeboxControl_vtable[] = {  /* 0x00460a50 */
    (void *)QuadzillaUIJukeboxControl_typeinfo, 0, (void *)QuadzillaUIJukeboxControl_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)UIControl_DeactivateTree, (void *)GameObject_Activate,
    (void *)UIControl_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *FreeRideEvent_vtable_30[] = {           /* 0x00460b44 */
    (void *)FreeRideEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)FreeRideEvent_OnFinishThunk, (void *)FreeRideEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)FreeRideEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)QuadzillaEvent_OnRaceStartThunk, (void *)QuadzillaEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)FreeRideEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers, (void *)QuadzillaEvent_BuildScene,
    (void *)QuadzillaEvent_BuildEffects, (void *)QuadzillaEvent_LoadShadows,
    (void *)QuadzillaEvent_AttachTree, (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin,
    (void *)QuadzillaEvent_Start, (void *)FreeRideEvent_Restart, (void *)QuadzillaEvent_ActivateRacers,
    (void *)QuadzillaEvent_Slot70, (void *)QuadzillaEvent_ResetReplays, (void *)FreeRideEvent_Exit,
    (void *)QuadzillaEvent_ArenaCenter, (void *)QuadzillaEvent_CloseMenus, (void *)FreeRideEvent_ShowPopup,
    (void *)QuadzillaEvent_Quit, (void *)QuadzillaEvent_Finish, (void *)QuadzillaEvent_End,
    (void *)QuadzillaEvent_Slot79, (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)QuadzillaEvent_Scored, (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)FreeRideEvent_OnFinish, (void *)FreeRideEvent_OnRaceOver,
    (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8,
    (void *)QuadzillaEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10,
    (void *)QuadzillaEvent_Iface11, (void *)FreeRideEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)QuadzillaEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)QuadzillaEvent_OnCountdown,
    (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaEvent_OnAirTime,
};
