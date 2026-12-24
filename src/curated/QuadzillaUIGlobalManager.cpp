/* QuadzillaUIGlobalManager.cpp - curated reconstruction of TU
 * "QuadzillaUIGlobalManager.cpp" (0x254a50-0x255ccf, its name at
 * 0x42fe80): QuadzillaUIGlobalManager (curated/ui.h), the game's
 * UIGlobalManager - the network manager and the 3D widgets' search node
 * made at Init, the page managers (QuadzillaUIPreGameManager for the
 * front end, QuadzillaUISoloManager), the game's widget kinds ("Quadzilla_
 * Text", "Scroll_Text", the jukebox and game list movement controls, the
 * riders, the panel icons), the UI's sounds ("UI\ui.aud") and music, the
 * ambient rider, the profiles and the info textures released and
 * restored around an event.
 * ObjectShadow.cpp ends before it; QuadzillaUILoadManager.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/ui.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_ui_widgets.h"
#include "curated/quadzilla_ui_managers.h" /* the page managers */
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_ui_info.h"  /* the info objects' selections */
#include "curated/jukebox.h"          /* UISoundList */
#include "curated/sound_emitters.h"     /* ResponseEmitter_*, AuralScape_DestroyAllEmitters */
#include "curated/search_node.h"        /* SearchNode_* */
#include "curated/quadtree.h"           /* SearchList_ctor */
#include "curated/psx_audio.h"          /* PSXSoundInterface */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, strcmp */
#include "curated/vu0.h"
#include "curated/v4.h"                 /* V4: the vector class (the static vectors, built by __sinit) */

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
struct PSXViewportChangeTweak;
extern struct PSXViewportChangeTweak *PSXViewportChangeTweak_ctor(
    struct PSXViewportChangeTweak *self);                                       /* 0x00158760 */
/* the game's network (QuadzillaUINetworkManager.cpp); not yet curated */
extern void  Network_Update(s32 arg);                                          /* 0x00309070 */
struct QuadzillaUINetworkManager;
extern struct QuadzillaUINetworkManager *QuadzillaUINetworkManager_ctor(
    struct QuadzillaUINetworkManager *self, int active);                        /* 0x003140a0 */
extern void  QuadzillaUINetworkManager_Reset(GameObject *self);                 /* 0x003144a0 */
extern void  MediusConnection_Reset(GameObject *self);                          /* 0x00316e70 */

extern GameObject *g_networkUI;                 /* 0x004b7e60 the QuadzillaUINetworkManager */
extern char  g_uiDir[0x110];                         /* 0x00407680 "ui\frontend\" */
extern s32   g_dat_004a2440;                    /* 0x004a2440 */

static const char kFile[] = "QuadzillaUIGlobalManager.cpp";

#define QUIGM_VTABLE            (QuadzillaUIGlobalManager_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
/* a PSXRenderQueueTweak's (vptr at +0) */
#define TWEAK_CALL(t, slot, T)  VIRTUAL_CALL_AT(0, (slot), T)
#define TWEAK_SLOT_DTOR         0x08    /* 2 (short flag) */
#define TWEAK_SLOT_SET_NAME     0x0c    /* 3 (const char *) */
/* the sound interface's (its vptr at +0x2c) */
#define AUDIO_CALL(a, slot)     VIRTUAL_CALL_AT(0x2c, (\
                                    (slot)), void (*)(PSXSoundInterface *))(a)
#define AUDIO_SLOT_20           0x20    /* after the audio pack's banks are read */
#define QUIGM_WIDGET_MCF        0x104   /* "MCF"'s room */

/* the vector header (static initializer 0x0044fbd0) */
/* the origin built by __sinit like the other three, but kept as one quadword (not a class object):
   with a class-typed s_origin the 20.0f / 100.0f loads of the ResponseEmitter_Setup call in _Init swap */
typedef unsigned int UgQ128 __attribute__((mode(TI)));
static UgQ128 s_origin = *(const UgQ128 *)&(const V4 &)V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7c90 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7ca0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7cb0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7cc0 (not used) */

/* 0x00254a50 (140 B) */
QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_ctor(QuadzillaUIGlobalManager *self,
                                                        int active)
{
    s32 i;

    UIGlobalManager_ctor(&self->base, active);
    self->base.base.vptr = QUIGM_VTABLE;
    self->sounds = NULL;
    self->field_158 = NULL;
    self->music = NULL;
    self->space = NULL;
    self->listA = NULL;
    self->listB = NULL;
    for (i = 0; i < 4; i++)
        self->field_180[i] = -1;
    g_networkUI = NULL;
    self->viewBegin = NULL;
    self->viewEnd = NULL;
    self->field_17d = 1;
    self->kind = 2;
    self->field_17c = 0;
    self->field_194 = 0;
    self->ambient = NULL;
    return self;
}

/* 0x00254ae0 (340 B) its objects released, the music list and the view
   tweaks deleted; every sound emitter destroyed */
QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_dtor(QuadzillaUIGlobalManager *self,
                                                        short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QUIGM_VTABLE;
        g_dat_004a2440 = 0;
        if (self->field_158 != NULL) {
            GO_CALL(self->field_158, GO_SLOT_RELEASE, int (*)(GameObject *))(self->field_158);
            self->field_158 = NULL;
        }
        if (self->sounds != NULL)
            GO_CALL(self->sounds, GO_SLOT_RELEASE, int (*)(GameObject *))(
                (GameObject *)self->sounds);
        if (self->music != NULL)
            UISoundList_dtor(self->music, 1);
        if (self->listA != NULL)
            GO_CALL(self->listA, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->listA);
        self->listA = NULL;
        if (self->listB != NULL)
            GO_CALL(self->listB, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->listB);
        self->listB = NULL;
        if (self->viewBegin != NULL && self->viewBegin != NULL)
            TWEAK_CALL(self->viewBegin, TWEAK_SLOT_DTOR, void (*)(void *, short))(self->viewBegin, 1);
        if (self->viewEnd != NULL && self->viewEnd != NULL)
            TWEAK_CALL(self->viewEnd, TWEAK_SLOT_DTOR, void (*)(void *, short))(self->viewEnd, 1);
        AuralScape_DestroyAllEmitters(GAME()->base.base.sound);
        UIGlobalManager_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00254c40 (772 B) vtable slot 27: the network manager (a child; page
   11 resets it and the connection); the 3D widgets' search node with its
   two lists, the view tweaks; then the base's (from "ui\frontend\"); the
   sound world on, the UI's sounds read */
QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_Init(QuadzillaUIGlobalManager *self, s32 a1,
                                                        s32 a2, s32 page)
{
    ParameterBlock pb;
    SoundEmitterParams params;                  /* not set (as the original) */
    void *p;

    ParameterBlock_ctor(&pb);
    p = Mem_New(0x78, kFile, 101);
    if (p != 0)
        p = (__typeof__(p))(GameObject *)QuadzillaUINetworkManager_ctor((struct QuadzillaUINetworkManager *)p, 1);
    g_networkUI = (__typeof__(g_networkUI))p;
    GO_CALL((GameObject *)p, GO_SLOT_SELF, GameObject *(*)(GameObject *))((GameObject *)p);
    GameObject_AddChild(&self->base.base, g_networkUI, 0xffffffff);
    if (!(a2 != 11)) {
        GAME()->settings->local.id = 0;
        if (g_networkUI != NULL)
            QuadzillaUINetworkManager_Reset(g_networkUI);
        if (g_mediusConnection != NULL)
            MediusConnection_Reset(g_mediusConnection);
    }
    p = Mem_New(0x50, kFile, 114);
    if (p != NULL)
        p = (__typeof__(p))SearchList_ctor((SearchList *)p, 0x400);
    self->listA = (__typeof__(self->listA))p;
    p = Mem_New(0x50, kFile, 115);
    if (p != NULL)
        p = (__typeof__(p))SearchList_ctor((SearchList *)p, 0x400);
    self->listB = (__typeof__(self->listB))p;
    p = Mem_New(0xb0, kFile, 116);
    if (p != NULL)
        p = (__typeof__(p))SearchNode_ctor((SearchNode *)p, self->base.base.flags & GOFLAG_ACTIVE);
    self->space = (__typeof__(self->space))p;
    self->space->id = 0;
    GameObject_AddChild(&self->base.base, (GameObject *)self->space, GOEVENT_TICK);
    SearchNode_SetMethod1(self->space, (SearchMethod *)self->listA);
    SearchNode_SetMethod2(self->space, (SearchMethod *)self->listB);
    p = Mem_New(0xc, kFile, 128);
    if (p != NULL)
        p = (__typeof__(p))PSXViewportChangeTweak_ctor((struct PSXViewportChangeTweak *)p);
    self->viewBegin = (__typeof__(self->viewBegin))p;
    TWEAK_CALL(self->viewBegin, TWEAK_SLOT_SET_NAME, void (*)(void *, const char *))(
        self->viewBegin, "viewBegin");
    p = Mem_New(0xc, kFile, 130);
    if (p != NULL)
        p = (__typeof__(p))PSXViewportChangeTweak_ctor((struct PSXViewportChangeTweak *)p);
    self->viewEnd = (__typeof__(self->viewEnd))p;
    TWEAK_CALL(self->viewEnd, TWEAK_SLOT_SET_NAME, void (*)(void *, const char *))(
        self->viewEnd, "viewEnd");
    strcpy(self->base.dir, g_uiDir);
    UIGlobalManager_Init(&self->base, a1, a2, page);
    GO_CALL(GAME()->base.base.sound, GO_SLOT_ACTIVATE, void (*)(GameObject *))(
        (GameObject *)GAME()->base.base.sound);
    p = Mem_New(0x220, kFile, 141);
    if (p != NULL)
        p = (__typeof__(p))ResponseEmitter_ctor((ResponseEmitter *)p, GAME()->base.base.sound, GAME()->sfxGroup, 6, 1, 1);
    self->sounds = (__typeof__(self->sounds))p;
    ResponseEmitter_Setup(self->sounds, &params, (const Vec4 *)&s_origin, (const Vec4 *)&s_origin, 2, 0, 1, 20.0f, 100.0f);
    ResponseEmitter_LoadFile(self->sounds, "UI\\ui.aud", "UI", -1);
    ParameterBlock_dtor(&pb, -1);
    return self;
}

/* 0x00254f50 (372 B) vtable slot 28: the page manager of kind (6 the
   pre-game front end, 5 the solo pages) made from "ui\frontend\UIPages\"
   ("UIScene"), a child shown as the page; the widgets told. Whether there
   is one */
int QuadzillaUIGlobalManager_Setup(QuadzillaUIGlobalManager *self, s32 kind, s32 a2)
{
    char saved[0x110];
    void *p;
    GameObject *m;

    strcpy(saved, g_uiDir);
    self->kind = kind;
    switch (kind) {
    case QUIGM_KIND_SOLO:
        strcpy(g_uiDir, "ui\\frontend\\UIPages\\");
        p = Mem_New(0x3f0, kFile, 174);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUISoloManager_ctor( (QuadzillaUISoloManager *)p, 1);
        m = (__typeof__(m))p;
        m = (GameObject *)QuadzillaUISoloManager_Init((QuadzillaUISoloManager *)m, "UIScene",
                                                      -1, self);
        self->base.page = GameObject_AddChild(&self->base.base, m, 0xffffffff);
        break;
    case QUIGM_KIND_PREGAME:
        strcpy(g_uiDir, "ui\\frontend\\UIPages\\");
        p = Mem_New(0x3f0, kFile, 179);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIPreGameManager_ctor( (QuadzillaUIPreGameManager *)p, 1);
        m = (__typeof__(m))p;
        m = (GameObject *)QuadzillaUIPreGameManager_Init((QuadzillaUIPreGameManager *)m,
                                                         "UIScene", -1, self);
        self->base.page = GameObject_AddChild(&self->base.base, m, 0xffffffff);
        break;
    }
    strcpy(g_uiDir, saved);
    UIGlobalManager_SetWidgetsPage(&self->base);
    return self->base.page != NULL;
}

/* 0x002550d0 (176 B) the manager of kind shown at page (the solo pages'
   resources marked first); other kinds only kept. 1 */
int QuadzillaUIGlobalManager_SetPage(QuadzillaUIGlobalManager *self, s32 kind, s32 page)
{
    switch (kind) {
    case QUIGM_KIND_SOLO:
        ResourcePack_Mark(0x800, GAME());
        QuadzillaUISoloManager_SetPage((QuadzillaUISoloManager *)self->base.page, page);
        GO_CALL(self->base.page, UIM_SLOT_START_PAGE, void (*)(GameObject *, s32))(
            self->base.page, page);
        break;
    case QUIGM_KIND_PREGAME:
        QuadzillaUIPreGameManager_SetPage((QuadzillaUIPreGameManager *)self->base.page, page);
        GO_CALL(self->base.page, UIM_SLOT_START_PAGE, void (*)(GameObject *, s32))(
            self->base.page, page);
        break;
    }
    self->kind = kind;
    return 1;
}

/* 0x00255180 (40 B) a UI sound ("UI\ui.aud"'s index) */
void QuadzillaUIGlobalManager_PlaySound(QuadzillaUIGlobalManager *self, s32 index, int restart)
{
    if (self->sounds != NULL)
        ResponseEmitter_Trigger(self->sounds, index, restart, 0);
}

/* 0x002551b0 (1616 B) vtable slot 30: the game's widget kinds, made and
   set up from pb (the riders in the 3D widgets' space, with their "MCF");
   the others the base's. The widget (the set-up's answer) */
GameObject *QuadzillaUIGlobalManager_CreateWidget(QuadzillaUIGlobalManager *self,
                                                  ParameterBlock *pb, const char *type)
{
    char mcf2[0x110];
    char mcf[0x10c];
    s32 searchNode;
    GameObject *w;
    void *p;

#define INIT_WIDGET(kind)   GO_CALL(w, UIWIDGET_SLOT_INIT, \
                                GameObject *(*)(GameObject *, s32, ParameterBlock *))(w, kind, pb)
    if (strcmp(type, "Quadzilla_Text") == 0) {
        p = Mem_New(0x138, kFile, 270);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaWidgetText_ctor( (QuadzillaWidgetText *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-2);
    }
    if (strcmp(type, "Scroll_Text") == 0) {
        p = Mem_New(0x1e8, kFile, 275);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetScrollText_ctor( (QuadzillaUIWidgetScrollText *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-16);
    }
    if (strcmp(type, "Q_Jukebox_Movement_Control") == 0) {
        p = Mem_New(200, kFile, 280);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetJukeboxMovementControl_ctor( (QuadzillaUIWidgetJukeboxMovementControl *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-17);
    }
    if (strcmp(type, "Q_Gamelist_Movement_Control") == 0) {
        p = Mem_New(0xd0, kFile, 285);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetGameListMovementControl_ctor( (QuadzillaUIWidgetGameListMovementControl *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-18);
    }
    if (strcmp(type, "Soultree_Rotate") == 0) {
        ParameterBlock_GetInt(pb, "SearchNodeID", 0, &searchNode);  /* not used (as the original) */
        p = Mem_New(0x270, kFile, 294);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetSoultreeRotate_ctor((UIWidgetSoultreeRotate *)p, NULL, 1);
        w = (__typeof__(w))p;
        return (GameObject *)UIWidgetSoultreeRotate_Init((UIWidgetSoultreeRotate *)w, self->space, 12,
                                                         pb);
    }
    if (strcmp(type, "Q_Soultree_Character") == 0) {
        if (GAME()->settings->network)
            Network_Update(1);
        ParameterBlock_GetInt(pb, "SearchNodeID", 0, &searchNode);
        ParameterBlock_GetText(pb, "MCF", mcf2, QUIGM_WIDGET_MCF);
        p = Mem_New(0x4d0, kFile, 307);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetSoultreeCharacter_ctor( (QuadzillaUIWidgetSoultreeCharacter *)p, NULL, 1);
        w = (__typeof__(w))p;
        return GO_CALL(w, UIWIDGET_SLOT_INSERT,
                       GameObject *(*)(GameObject *, s32, const char *, void *, ParameterBlock *))(
            w, -5, mcf2, self->space, pb);
    }
    if (strcmp(type, "Q_Ambient_Character") == 0) {
        ParameterBlock_GetInt(pb, "SearchNodeID", 0, &searchNode);
        ParameterBlock_GetText(pb, "MCF", mcf, QUIGM_WIDGET_MCF);
        p = Mem_New(0x600, kFile, 319);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetAmbientCharacter_ctor( (QuadzillaUIWidgetAmbientCharacter *)p, NULL, 1);
        w = (__typeof__(w))p;
        return GO_CALL(w, UIWIDGET_SLOT_INSERT,
                       GameObject *(*)(GameObject *, s32, const char *, void *, ParameterBlock *))(
            w, -19, mcf, self->space, pb);
    }
    if (strcmp(type, "Animated_Icon") == 0) {
        p = Mem_New(0x78, kFile, 327);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetAnimatedIcon_ctor( (QuadzillaUIWidgetAnimatedIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-8);
    }
    if (strcmp(type, "Highlight_Icon") == 0) {
        p = Mem_New(0xd0, kFile, 332);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaWidgetHighlightIcon_ctor( (QuadzillaWidgetHighlightIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-9);
    }
    if (strcmp(type, "Slider_Icon") == 0) {
        p = Mem_New(0xf0, kFile, 337);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetSliderIcon_ctor( (QuadzillaUIWidgetSliderIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-10);
    }
    if (strcmp(type, "Panel_Icon") == 0) {
        p = Mem_New(0x78, kFile, 342);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetIcon_ctor((UIWidgetIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-11);
    }
    if (strcmp(type, "Panel_Overlay_Text") == 0) {
        p = Mem_New(0x1b8, kFile, 347);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetOverlayText_ctor((UIWidgetOverlayText *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-12);
    }
    if (strcmp(type, "Panel_Animated_Icon") == 0) {
        p = Mem_New(0x78, kFile, 352);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetAnimatedIcon_ctor( (QuadzillaUIWidgetAnimatedIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-13);
    }
    if (strcmp(type, "Panel_Highlight_Icon") == 0) {
        p = Mem_New(0xd0, kFile, 357);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaWidgetHighlightIcon_ctor( (QuadzillaWidgetHighlightIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-14);
    }
    if (strcmp(type, "Panel_Slider_Icon") == 0) {
        p = Mem_New(0xf0, kFile, 362);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIWidgetSliderIcon_ctor( (QuadzillaUIWidgetSliderIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return INIT_WIDGET(-15);
    }
#undef INIT_WIDGET
    return UIGlobalManager_CreateWidget(&self->base, pb, type);
}

/* 0x00255800 (124 B) the UI, quad and rider info's textures released (an
   event's memory); the settings remember it */
void QuadzillaUIGlobalManager_ReleaseInfo(QuadzillaUIGlobalManager *self)
{
    if (GAME()->uiInfo != NULL)
        QuadzillaUIInfo_SaveSelection(GAME()->uiInfo);
    if (GAME()->quadInfo != NULL)
        QuadInfo_SaveSelection(GAME()->quadInfo);
    if (GAME()->rideInfo != NULL)
        RideInfo_SaveSelection(GAME()->rideInfo);
    GAME()->settings->field_1934 = 1;
}

/* 0x00255880 (100 B) ReleaseInfo undone */
void QuadzillaUIGlobalManager_RestoreInfo(QuadzillaUIGlobalManager *self)
{
    if (GAME()->settings->field_1934 != 0) {
        QuadzillaUIInfo_RestoreSelection(GAME()->uiInfo);
        QuadInfo_RestoreSelection(GAME()->quadInfo);
        RideInfo_RestoreSelection(GAME()->rideInfo);
        GAME()->settings->field_1934 = 0;
    }
}

/* 0x002558f0 (220 B) "ui\frontend\globalanim.dat"'s "GlobalAmbientWidget"
   made (a Q_Ambient_Character), a child. 0 when it can't be read */
int QuadzillaUIGlobalManager_LoadConfig(QuadzillaUIGlobalManager *self)
{
    ParameterBlock *pb;
    void *p;

    pb = (__typeof__(pb))Mem_New(0x440, kFile, 394);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    if (ParameterBlock_Open(pb, "ui\\frontend\\globalanim.dat", 0) &&
        ParameterBlock_SelectSection(pb, "GlobalAmbientWidget")) {
        self->ambient = GO_CALL(self, UIGM_SLOT_CREATE_WIDGET,
                                GameObject *(*)(QuadzillaUIGlobalManager *, ParameterBlock *,
                                                const char *))(self, pb, "Q_Ambient_Character");
        GameObject_AddChild(&self->base.base, self->ambient, 0xffffffff);
        ParameterBlock_dtor(pb, 1);
        return 1;
    }
    ParameterBlock_dtor(pb, 1);
    return 0;
}

/* 0x002559d0 (104 B) the ambient rider on or off (its tree), refreshed */
void QuadzillaUIGlobalManager_ShowAmbient(QuadzillaUIGlobalManager *self, s32 on)
{
    if (self->ambient != NULL) {
        if (!(!on))
            GO_CALL(self->ambient, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(self->ambient);
        else
            GO_CALL(self->ambient, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(self->ambient);
        QuadzillaUIWidgetAmbientCharacter_Refresh((QuadzillaUIWidgetAmbientCharacter *)self->ambient);
    }
}

/* 0x00255a40 (260 B) a profile for each pad without one: "PLAYER<n>"
   named, its pad n */
void QuadzillaUIGlobalManager_CreateProfiles(QuadzillaUIGlobalManager *self)
{
    void *p;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (GAME()->settings->profiles[i] != NULL)
            continue;
        p = Mem_New(0x6c8, kFile, 433);
        if (p != NULL)
            p = (__typeof__(p))QuadzillaUIProfile_ctor((QuadzillaUIProfile *)p);
        GAME()->settings->profiles[i] = (__typeof__(GAME()->settings->profiles[i]))p;
        snprintf((char *)GAME()->settings->profiles[i], 9, "PLAYER%d", i + 1);
        snprintf((char *)GAME()->settings->profiles[i] + 9, 9, "PLAYER%d", i + 1);
        GAME()->settings->profiles[i]->racerNumber = (u8)(i + 1);
    }
}

/* 0x00255b50 (384 B) the UI's music list ("audio\UI\uimusic.aud"'s
   "UIMusic": "Track<n>" of "NumTracks"); the audio pack's banks read */
int QuadzillaUIGlobalManager_LoadSounds(QuadzillaUIGlobalManager *self)
{
    ParameterBlock pb;
    char name[0x110];
    char key[0x10c];
    s32 count;
    s32 i;
    void *p;

    ParameterBlock_ctor(&pb);
    p = Mem_New(0x20, kFile, 454);
    if (p != NULL)
        p = (__typeof__(p))UISoundList_ctor((UISoundList *)p, GAME()->base.base.sound->audio, GAME()->musicGroup, 1);
    self->music = (__typeof__(self->music))p;
    if (ParameterBlock_Open(&pb, "audio\\UI\\uimusic.aud", 0) &&
        ParameterBlock_SelectSection(&pb, "UIMusic")) {
        ParameterBlock_GetInt(&pb, "NumTracks", 0, &count);
        for (i = 1; i <= count; i++) {
            snprintf(key, 0x104, "Track%d", i);
            if (ParameterBlock_GetText(&pb, key, name, -1))
                UISoundList_Add(self->music, name, 1);
        }
    }
    ResourcePack_Open("audio\\audio", 0, 0, 0, 0, 0, 0);
    AUDIO_CALL(GAME()->base.base.sound->audio, AUDIO_SLOT_20);
    ResourcePack_Close("audio\\audio", 0, 0, 0);
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00430140 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00430158 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00430168 */
static const void *UIGlobalManager_typeinfo_bases[] = {      /* 0x00430180 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIGlobalManager_typeinfo[2] = { "UIGlobalManager", UIGlobalManager_typeinfo_bases };     /* 0x00430198 */
static const void *QuadzillaUIGlobalManager_typeinfo_bases[] = { /* 0x004301a0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIGlobalManager_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIGlobalManager_typeinfo[2] = { "QuadzillaUIGlobalManager", QuadzillaUIGlobalManager_typeinfo_bases }; /* 0x004301c0 */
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
void *QuadzillaUIGlobalManager_vtable[] = {   /* 0x00459690 */
    (void *)QuadzillaUIGlobalManager_typeinfo, 0, (void *)QuadzillaUIGlobalManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIGlobalManager_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaUIGlobalManager_Init,
    (void *)QuadzillaUIGlobalManager_Setup, (void *)UIGlobalManager_Shutdown,
    (void *)QuadzillaUIGlobalManager_CreateWidget,
};
