/* QuadzillaInGameMenus.cpp - curated reconstruction of TU
 * "QuadzillaInGameMenus.cpp" (0x2b93b0-0x2c9aff, its name at 0x4378f0):
 * the in-game menus (curated/ingame_menus.h) - Menu, a screen menu read
 * from a parameter block ("NumText" lines of their kinds, "NumIcons",
 * the selection's icons, colours and font) that draws itself in its own
 * full-screen viewport and repeats held keys; InGameMenu (the pause
 * menu: the sounds paused, the music for the lines that want it),
 * PromptMenu (a question), StuntObjectiveMenu (the objectives picked),
 * OverlayMenu (the overlays shown), RaceOverMenu (the results),
 * MemoryCardMenu (the card's saves and loads) and GhostMenu (the card's
 * ghosts); the menu icon, the line (MenuItem) and its 22 kinds; the TU's
 * ContainerList copies.
 * ColorMapper.cpp ends before it; QuadzillaAudio.cpp follows (0x2c9b00).
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/ingame_menus.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/hall_of_fame.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_ui_text.h"  /* the value texts */
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController_SetMode */
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers_ActivateAll */
#include "curated/quadzilla_vehicle.h"  /* the ghost's lap (MemoryCardMenu_Tick) */
#include "curated/psx_control.h"        /* ControlEvent, ControlInterface */
#include "curated/psx_audio.h"          /* PSXSoundGroup, PSXMusic, GROUP_SLOT_SET_PAUSED */
#include "curated/jukebox.h"          /* Jukebox, UISoundList */
#include "curated/screen_text_font.h"   /* ScreenTextFontManager_*, ScreenTextFont_GetTexture */
#include "curated/sound_emitters.h"     /* ResponseEmitter_Trigger */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_render.h"         /* Mem_*, snprintf, g_renderer, DmaRenderItem_* */
#include "curated/icon.h"               /* PSXDynamicTextIcon_SetFont */
#include "curated/simple_vcr.h"         /* SimpleVCR_GetData */
#include "curated/quadzilla_memory_card.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a90d0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a90e0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a90f0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a9100 (not used) */

struct ViewportState;
extern int   PSXRenderTarget_BuildViewport(Renderer *self, s32 *rect, DmaRenderItem *list,
                                           struct ViewportState *save, s32 clearZ); /* 0x00157c80 */
extern int   ControlBinding_IsMapped(s32 action, s32 kind, const struct ControlBinding *b,
                                     u32 modifiers);                            /* 0x00121cb0 */
extern void  PSXMusic_PauseHard(PSXMusic *self, int pause);                     /* 0x0014fd40 */
extern void  PSXDialogue_PauseHard(struct PSXDialogue *self, int pause);        /* 0x00150cc0 */
extern "C" int   strncmp(const char *a, const char *b, u32 n);                      /* 0x0036ffa8 */

static const char kFile[] = "QuadzillaInGameMenus.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define INDEV_CALL(d, slot, T)  VIRTUAL_CALL((d), vptr, (slot), T)
#define INDEV_SLOT_PRESENT      0x48    /* 16 the pad plugged in */
#define CONTROL_HELD(code, pad) VIRTUAL_CALL(( \
                                    &GAME()->base.base.control->base), vptr, 0x14, int (*)(ControlInterface *, s32, s32, s32, s32))( \
                                    &GAME()->base.base.control->base, code, 2, 0x3f, pad)
#define MAPPED(code, ev)        ControlBinding_IsMapped(code, 2, (const struct ControlBinding *)(ev), \
                                                        0x80000000)
#define RENDERER_SYNC()         VIRTUAL_CALL(g_renderer, vtbl50, 0x24, void (*)(Renderer *, s32))(g_renderer, 1)
#define RENDERER_WAIT()         VIRTUAL_CALL(g_renderer, vtbl50, 0x28, void (*)(Renderer *))(g_renderer)

/* the camera's viewport (+0x1f0: x, y, width, height, the depth range) as
   the menus keep it, copied whole */
typedef struct MenuViewport {
    s32         x;
    s32         y;
    s32         width;
    s32         height;
    float       minZ;
    float       maxZ;
} MenuViewport;
#define MENU_VIEW(p)            (*(MenuViewport *)(p))
#define CAMERA_VIEW(c)          ((u8 *)(c) + 0x1f0)
#define GROUP_PAUSE(g, on, now) GO_CALL(g, GROUP_SLOT_SET_PAUSED, void (*)(GameObject *, s32, s32))( \
                                    (GameObject *)(g), on, now)
#define SCENE_SOUNDS()          (*(GameObject **)((u8 *)EVENT()->scene + 0x4e0)) /* the scene's
                                                                           sound group */
#define OV_MENU_SOUNDS(o)       (*(ResponseEmitter **)((u8 *)(o) + 0x110)) /* the menus' sounds */
#define OV_PAD_MENU(o)          OVERLAYS_FIELD(o, padMenu)   /* the pad-lost menu */
#define OV_PROMPT(o)            OVERLAYS_FIELD(o, quitPrompt)   /* the quit prompt */
#define OV_FAME(o)              OVERLAYS_FIELD(o, famePrompt)  /* the hall of fame's record (a PromptMenu,
                                                           its name entry line at +0x13c) */
#define OV_PAUSE(o)             OVERLAYS_FIELD(o, pauseMenu)   /* the pause menu */
#define OV_RESULTS(o)           OVERLAYS_FIELD(o, objectiveMenu)
#define OV_FONT_TEXTS(o)       OVERLAYS_FIELD(o, texts)   /* a NamedTable: a text per font */
#define MENU_SOUND(i)           ResponseEmitter_Trigger(OV_MENU_SOUNDS(EVENT()->overlays), i, 0, 0)
#define RGB(c)                  ((u32)(s32)(c)[2] | ((u32)(s32)(c)[0] << 16 | 0xff000000u | (u32)(s32)(c)[1] << 8))
/* the objective event's (QuadzillaEventObjective.cpp, not yet curated) */
#define OBJ_COUNT(e)            (*(s32 *)((u8 *)(e) + 0x1c0))
#define OBJ_LIST(e)             (*(u8 ***)((u8 *)(e) + 0x1c8))
#define OBJ_CURRENT(e)          (*(u8 **)((u8 *)(e) + 0x1cc))
#define OBJ_KIND(o)             (*(s32 *)((o) + 0x30))          /* 0 targets, 1 stunt, 2 combos */
#define OBJ_DONE(o)             (*(s32 *)((o) + 0xa0))
#define OBJ_SCORES(o)           (*(float **)((o) + 0xa8))
#define OBJ_SCORE_COUNT(o)      (*(s32 *)((o) + 0xac))
#define OBJ_SCORES_DONE(o)      (*(s32 *)((o) + 0xb0))
#define OBJEVENT_CONTROLLER(e)  (*(GameObject **)((u8 *)(e) + 0x1cc))
/* the network's (QuadzillaNetwork, not yet curated): the shared menu byte */
#define NET_MENU_SEL(n)         (*(u8 *)((u8 *)(n) + 0x7f00))   /* low 4 sel, high prev; 0x80 pressed */

static s32   s_menuSync = 1;                    /* 0x00408688 the renderer waited for first */

/* the texture's LOD kept at 10 (a menu's icons and fonts, inlined) */
static inline void Menu_ClampLod(PSXTexMap *tex)
{
    if (10.0f > tex->lodMin)
        tex->lodMin = 10.0f;
    if (10.0f < tex->lodMax || tex->lodMax > tex->lodMin)
        tex->lodMax = 10.0f;
}

int Menu_PrepareGeom(Menu *self);

/* the kinds' PrepareGeom (inlined into each): the fonts' and icons'
   textures at LOD 10, the set-up run once, then Menu's (as the original:
   Menu::PrepareGeom, the GameObject one through it) */
static inline int Menu_PrepareCommon(Menu *self)
{
    struct ScreenTextFont *font;
    s32 i;

    for (i = 0; i < self->fonts.count; i++) {
        font = ContainerList_MenuFont_Get(&self->fonts, i);
        if (font != NULL)
            Menu_ClampLod(ScreenTextFont_GetTexture((ScreenTextFont *)font));
    }
    for (i = 0; i < self->iconCount; i++)
        Menu_ClampLod((PSXTexMap *)ScreenObject_Texture(&self->icons[i]->base));
    if (self->setupPending) {
        MENU_CALL(self, MENU_SLOT_SETUP, void (*)(Menu *))(self);
        self->setupPending = 0;
    }
    return Menu_PrepareGeom(self);
}

/* an icon read from "<prefix>%dTexture", "...UVs", "...Height", "...Width"
   (inlined three times) */
static inline MenuIcon *Menu_ReadIcon(ParameterBlock *pb, const char *texKey, const char *uvKey,
                               const char *heightKey, const char *widthKey, s32 n, s32 line)
{
    char key[0x110];
    char name[0x110];
    float v[4];
    s32 iv;
    MenuIcon *icon;
    void *p;

    snprintf(key, 0x104, texKey, n);
    if (!ParameterBlock_GetText(pb, key, name, 0x104))
        return NULL;
    p = Mem_New(0x50, kFile, line);
    if (p != NULL)
        p = (__typeof__(p))MenuIcon_ctor((MenuIcon *)p);
    icon = (__typeof__(icon))p;
    ScreenObject_Setup(&icon->base, name, 0.0f, 0.0f, 0);
    snprintf(key, 0x104, uvKey, n);
    if (ParameterBlock_GetFloats(pb, key, v, 4)) {
        icon->base.rect[0] = v[0];
        icon->base.rect[1] = v[1];
        icon->base.rect[2] = v[2];
        icon->base.rect[3] = v[3];
        BIT_OF(icon->base.flags40, 0, 0) = 1;
    }
    if (heightKey != NULL) {
        snprintf(key, 0x104, heightKey, n);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            icon->base.h = (float)iv;
        snprintf(key, 0x104, widthKey, n);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            icon->base.w = (float)iv;
    }
    return icon;
}

/* Menu_ReadIcon into the caller's buffers (inlined) */
static inline MenuIcon *Menu_ReadIcon_In(char *key, char *name, float *v, ParameterBlock *pb, const char *texKey, const char *uvKey,
                               const char *heightKey, const char *widthKey, s32 n, s32 line)
{
    s32 iv;
    MenuIcon *icon;
    void *p;

    snprintf(key, 0x104, texKey, n);
    if (!ParameterBlock_GetText(pb, key, name, 0x104))
        return NULL;
    p = Mem_New(0x50, kFile, line);
    if (p != NULL)
        p = (__typeof__(p))MenuIcon_ctor((MenuIcon *)p);
    icon = (__typeof__(icon))p;
    ScreenObject_Setup(&icon->base, name, 0.0f, 0.0f, 0);
    snprintf(key, 0x104, uvKey, n);
    if (ParameterBlock_GetFloats(pb, key, v, 4)) {
        icon->base.rect[0] = v[0];
        icon->base.rect[1] = v[1];
        icon->base.rect[2] = v[2];
        icon->base.rect[3] = v[3];
        BIT_OF(icon->base.flags40, 0, 0) = 1;
    }
    if (heightKey != NULL) {
        snprintf(key, 0x104, heightKey, n);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            icon->base.h = (float)iv;
        snprintf(key, 0x104, widthKey, n);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            icon->base.w = (float)iv;
    }
    return icon;
}

/* 0x002b93b0 (280 B) a line's exit: the menus closed (ev's pad) - in an
   objective event the racers on, the overlays back, the start camera and
   the results menu; else the event restarted; then the menu hidden */
void Menu_ExitCallback(void *ev, Menu *menu)
{
    QuadzillaEvent *e;
    GameObject *m;

    GO_CALL(EVENT(), EVENT_SLOT_MENU, void (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
        EVENT(), 0, ((ControlEvent *)ev)->device, NULL, 0);
    if (SETTINGS()->eventType == EVENT_OBJECTIVE) {
        e = EVENT();
        GO_CALL(e, EVENT_SLOT_ACTIVATE_RACERS, void (*)(QuadzillaEvent *, s32))(e, 1);
        QuadzillaOverlayManager_Restart((QuadzillaOverlayManager *)e->overlays);
        if (!QuadzillaCameraController_SetMode(e->controllers[0], 5, -1, 0, 0, 0))
            e->startRequest = 1;
        GO_CALL(OBJEVENT_CONTROLLER(e), 0x88, void (*)(GameObject *))(OBJEVENT_CONTROLLER(e));
        e->ended = 0;
        m = OV_RESULTS(e->overlays);
        GO_CALL(m, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(m, 0, -1);
    } else {
        GO_CALL(EVENT(), EVENT_SLOT_RESTART, void (*)(QuadzillaEvent *))(EVENT());
    }
    MENU_CALL(menu, MENU_SLOT_HIDE, void (*)(Menu *))(menu);
}

/* 0x002b94d0 (680 B) nothing read; the renderer's viewport kept; the keys
   repeat after 0.5 s, every 0.1 s */
Menu *Menu_ctor(Menu *volatile self, s32 active)
{
    s32 *view;
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = MENU_VTABLE;
    ContainerList_MenuFont_ctor(&self->fonts);
    self->parent = NULL;
    self->child = NULL;
    self->layout = 0;
    self->setupPending = 1;
    self->shown = 0;
    self->viewBegin = NULL;
    self->viewEnd = NULL;
    self->player = 0;
    view = (s32 *)CAMERA_VIEW(g_renderer->camera);
    self->savedView[0] = view[0];
    self->savedView[1] = view[1];
    self->savedView[2] = view[2];
    self->savedView[3] = view[3];
    ((float *)self->savedView)[4] = ((float *)view)[4];
    ((float *)self->savedView)[5] = ((float *)view)[5];
    {
        Menu *s_ = self;

        s_->view[0] = s_->savedView[0];
        self->view[1] = s_->savedView[1];
        self->view[2] = s_->savedView[2];
        self->view[3] = s_->savedView[3];
        ((float *)self->view)[4] = ((float *)s_->savedView)[4];
        ((float *)self->view)[5] = ((float *)s_->savedView)[5];
    }
    ContainerList_MenuFont_Init(&self->fonts, 1, 0x10);
    self->items = NULL;
    self->itemCount = 0;
    self->icons = NULL;
    self->iconCount = 0;
    self->selectables = NULL;
    self->selCount = 0;
    self->stats = NULL;
    self->statCount = 0;
    self->lrIcons = NULL;
    self->lrIconCount = 0;
    self->x = 0;
    self->y = 0;
    self->selIconOffsets = NULL;
    self->lrIconOffsets = NULL;
    self->selIcons = NULL;
    self->selIconCount = 0;
    self->musicDelay = 0.0f;
    self->field_100 = 0;
    self->blocked = 0;
    self->hiddenShown = 0;
    self->link = NULL;
    self->iconShown = NULL;
    self->itemShown = NULL;
    self->sel = 0;
    self->prevSel = 0;
    self->selColor = 0xffffffff;
    self->unselColor = 0xffffffff;
    self->selAlpha = 0xff;
    self->unselAlpha = 0xff;
    self->selFont = NULL;
    self->repeatKeys = 1;
    self->held[0] = 0;
    self->repeatDelay[0] = 0.5f;
    self->repeatRate[0] = 0.1f;
    self->held[1] = 0;
    self->repeatDelay[1] = 0.5f;
    self->repeatRate[1] = 0.1f;
    self->held[2] = 0;
    self->repeatDelay[2] = 0.5f;
    self->repeatRate[2] = 0.1f;
    self->held[3] = 0;
    self->repeatDelay[3] = 0.5f;
    self->repeatRate[3] = 0.1f;
    self->pausing = 0;
    return self;
}

/* 0x002b9780 (1088 B) the view lists, the lines (by kind), the icons and
   the lists freed */
Menu *Menu_dtor(Menu *self, short flag)
{
    MenuItem *item;
    s32 i;

    if (self != NULL) {
        self->base.vptr = MENU_VTABLE;
        if (self->viewBegin != NULL) {
            DmaRenderItem_dtor(self->viewBegin, 1);
            self->viewBegin = NULL;
        }
        if (self->viewEnd != NULL) {
            DmaRenderItem_dtor(self->viewEnd, 1);
            self->viewEnd = NULL;
        }
        for (i = 0; i < self->itemCount; i++) {
            item = self->items[i];
            if (item == NULL)
                continue;
            switch (item->type) {
            case MIT_EXIT_MENU:         MenuItem_ExitMenu_dtor(item, 1); break;
            case MIT_RESTART_EVENT:     MenuItem_RestartEvent_dtor(item, 1); break;
            case MIT_MUSIC_TRACK:       MenuItem_MusicTrackChange_dtor(item, 1); break;
            case MIT_QUIT_EVENT:        MenuItem_QuitEvent_dtor(item, 1); break;
            case MIT_OBJECTIVE:         MenuItem_ObjectiveSelector_dtor(item, 1); break;
            case MIT_CAMERA_LOCK:       MenuItem_CameraLockSelector_dtor(item, 1); break;
            case MIT_VOLUME:            MenuItem_VolumeSelector_dtor(item, 1); break;
            case MIT_POSITION_OVERLAY:  MenuItem_PositionOverlaySelector_dtor(item, 1); break;
            case MIT_OVERLAY:           MenuItem_OverlaySelector_dtor(item, 1); break;
            case MIT_OVERLAY_MENU:      MenuItem_OverlayMenu_dtor(item, 1); break;
            case MIT_RACE_OVER_CONTROL: MenuItem_RaceOverMenuControl_dtor(item, 1); break;
            case MIT_CONTINUE_CHAMP:    MenuItem_ContinueChampionshipEvent_dtor(item, 1); break;
            case MIT_CHANGE_RIDER:      MenuItem_ChangeATVRider_dtor(item, 1); break;
            case MIT_QUIT_TO_MENU:      MenuItem_QuitToMenu_dtor(item, 1); break;
            case MIT_QUIT_TO_CHAMP:     MenuItem_QuitToChampionshipMenuPrompt_dtor(item, 1); break;
            case MIT_QUIT_TO_MAIN:      MenuItem_QuitToMainMenuPrompt_dtor(item, 1); break;
            case MIT_RETURN_TO_PARENT:  MenuItem_ReturnToParent_dtor(item, 1); break;
            case MIT_GOTO_NEXT_MENU:    MenuItem_GotoNextMenu_dtor(item, 1); break;
            case MIT_TRANSFER_GHOST:    MenuItem_TransferGhost_dtor(item, 1); break;
            case MIT_STATS:             MenuItem_EndOfRaceStats_dtor(item, 1); break;
            case MIT_NAME_ENTRY:        MenuItem_NameEntry_dtor(item, 1); break;
            case MIT_SAVE_WAYPOINTS:    MenuItem_SaveWaypointRace_dtor(item, 1); break;
            default:                    MenuItem_dtor(item, 1); break;
            }
        }
        for (i = 0; i < self->iconCount; i++) {
            if (self->icons[i] != NULL)
                MenuIcon_dtor(self->icons[i], 1);
        }
        if (self->selIcons != NULL) {
            for (i = 0; i < self->selIconCount; i++) {
                if (self->selIcons[i] != NULL)
                    MenuIcon_dtor(self->selIcons[i], 1);
            }
            Mem_Free(self->selIcons, kFile, 244);
        }
        if (self->selIconOffsets != NULL)
            Mem_Free(self->selIconOffsets, kFile, 247);
        if (self->lrIcons != NULL) {
            for (i = 0; i < self->lrIconCount; i++) {
                if (self->lrIcons[i] != NULL)
                    MenuIcon_dtor(self->lrIcons[i], 1);
            }
            Mem_Free(self->lrIcons, kFile, 253);
        }
        if (self->lrIconOffsets != NULL)
            Mem_Free(self->lrIconOffsets, kFile, 256);
        if (self->items != NULL)
            Mem_Free(self->items, kFile, 258);
        if (self->icons != NULL)
            Mem_Free(self->icons, kFile, 259);
        if (self->iconShown != NULL)
            Mem_Free(self->iconShown, kFile, 260);
        if (self->itemShown != NULL)
            Mem_Free(self->itemShown, kFile, 261);
        if (self->selectables != NULL)
            Mem_Free(self->selectables, kFile, 264);
        if (self->stats != NULL)
            Mem_Free(self->stats, kFile, 265);
        if (&self->fonts != NULL)                       /* ~ContainerList (inlined) */
            Mem_FreeUntagged(self->fonts.items);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b9bc0 (160 B) vtable slot 27: its view layout and position; the two view
   lists made */
Menu *Menu_Init(Menu *self, s32 layout, s32 x, s32 y)
{
    void *p;

    self->layout = layout;
    self->setupPending = 1;
    p = Mem_New(0x30, kFile, 279);
    if (p != NULL)
        p = (__typeof__(p))DmaRenderItem_ctor((DmaRenderItem *)p);
    self->viewBegin = (__typeof__(self->viewBegin))p;
    p = Mem_New(0x30, kFile, 280);
    if (p != NULL)
        p = (__typeof__(p))DmaRenderItem_ctor((DmaRenderItem *)p);
    self->viewEnd = (__typeof__(self->viewEnd))p;
    self->x = x;
    self->y = y;
    return self;
}

/* 0x002b9c60 (8 B) vtable slot 14 (GameObject's) */
int Menu_PrepareGeom(Menu *self)
{
    return GameObject_PrepareGeom(&self->base);
}

/* 0x002b9c70 (232 B) the renderer's viewport kept and the full screen
   (640 x 448) set */
void Menu_BeginView(Menu *self)
{
    MENU_VIEW(self->view) = MENU_VIEW(CAMERA_VIEW(g_renderer->camera));
    MENU_VIEW(self->savedView) = MENU_VIEW(self->view);
    self->view[0] = 0;
    self->view[1] = 0;
    self->view[2] = 0x280;
    self->view[3] = 0x1c0;
    DmaRenderItem_Init(self->viewBegin, 1, 0x80);
    PSXRenderTarget_BuildViewport(g_renderer, self->view, self->viewBegin,
                                  (struct ViewportState *)self->savedView, 1);
    DmaRenderItem_Close(self->viewBegin);
    Dma_AddTag(g_renderer, self->viewBegin);
}

/* 0x002b9d60 (100 B) the renderer's viewport back */
void Menu_EndView(Menu *self)
{
    DmaRenderItem_Init(self->viewEnd, 1, 0x80);
    PSXRenderTarget_BuildViewport(g_renderer, self->savedView, self->viewEnd,
                                  (struct ViewportState *)self->view, 1);
    DmaRenderItem_Close(self->viewEnd);
    Dma_AddTag(g_renderer, self->viewEnd);
}

/* 0x002b9dd0 (184 B) vtable slot 15: the lines' alphas set; then the
   children's */
int Menu_RenderPre3D(Menu *self)
{
    MenuItem *item;
    s32 i;

    for (i = 0; i < self->itemCount; i++) {
        item = self->items[i];
        if (BIT_OF(item->flags, 0, 5)) {
            STEXT_CALL(item->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(item->text,
                                                                                    item->alpha);
            BIT_OF(self->items[i]->flags, 0, 5) = 0;
        }
    }
    return GameObject_RenderPre3D(&self->base);
}

/* 0x002b9e90 (692 B) vtable slot 16: in the last view only, unless
   blocked: in its own viewport - the selection (all of it unselected on
   the first frame), the icons and lines shown, the selection's icons (or
   the left/right ones) beside it - and the children */
int Menu_Render3D(Menu *self)
{
    s32 i;

    if (!(self->blocked != 0 || !(GAME()->base.base.view == GAME()->base.base.cameraCount - 1))) {
        if (s_menuSync != 0 && self->layout != 0) {
            RENDERER_SYNC();
            RENDERER_WAIT();
        }
        Menu_BeginView(self);
        if (self->shown != 0)
        {
            self->shown = 0;
            MENU_CALL(self, MENU_SLOT_UNSELECT, void (*)(Menu *, s32))(self, 1);
        }
    else
        {
            MENU_CALL(self, MENU_SLOT_UNSELECT, void (*)(Menu *, s32))(self, 0);
        }
        MENU_CALL(self, MENU_SLOT_SELECT, void (*)(Menu *))(self);
        for (i = 0; i < self->iconCount; i++) {
            if (self->iconShown[i] != 0)
                ScreenObject_Draw(&self->icons[i]->base);
        }
        for (i = 0; i < self->itemCount; i++) {
            if (self->itemShown[i] != 0)
                STEXT_CALL(self->items[i]->text, STEXT_SLOT_DRAW, void (*)(ScreenText *))(
                    self->items[i]->text);
        }
        if (self->selIcons != NULL && self->selCount != 0 &&
            (BIT_OF(self->selectables[self->sel]->flags, 0, 3))) {
            for (i = 0; i < self->selIconCount; i++) {
                if (self->selIcons[i] != NULL)
                    ScreenObject_Draw(&self->selIcons[i]->base);
            }
        }
        if (self->lrIcons != NULL && self->selCount != 0 &&
            (BIT_OF(self->selectables[self->sel]->flags, 0, 4))) {
            for (i = 0; i < self->lrIconCount; i++) {
                if (self->lrIcons[i] != NULL)
                    ScreenObject_Draw(&self->lrIcons[i]->base);
            }
        }
        GameObject_Render3D(&self->base);
        Menu_EndView(self);
    }
    return 1;
}

/* 0x002ba150 (60 B) vtable slot 28: shown over parent (the menu it was
   opened from, or NULL) for player (-1: the last); the first frame
   unselects all; its tree on */
void Menu_Show(Menu *self, Menu *parent, s32 player)
{
    self->parent = parent;
    if (player != -1)
        self->player = player;
    if (self->link != NULL)
        *(s32 **)((u8 *)self->link + 8) = &self->player;
    self->shown = 1;
    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(Menu *))(self);
}

/* 0x002ba190 (8 B) vtable slot 29 */
void Menu_Hide(Menu *self)
{
}

/* 0x002ba1a0 (8 B) vtable slot 30 */
void Menu_Setup(Menu *self)
{
}

/* 0x002ba1b0 (392 B) the selectable lines listed again in order, the
   selection kept on the same lines */
void Menu_ListSelectables(Menu *self)
{
    MenuItem *sel;
    MenuItem *prev;
    MenuItem *it;
    s32 n;
    s32 i;

    self->selCount = 0;
    sel = self->selectables[self->sel];
    prev = self->selectables[self->prevSel];
    self->sel = 0;
    self->prevSel = 0;
    if (self->selectables != NULL)
        Mem_Free(self->selectables, kFile, 424);
    for (i = 0; i < self->itemCount; i++) {
        if (self->items[i]->flags & MIF_SELECTABLE)
            self->selCount++;
    }
    self->selectables = (MenuItem **)Mem_AllocTemp(self->selCount << 2, kFile, 434);
    self->selCount = 0;
    for (i = 0; i < self->itemCount; i++) {
        it = self->items[i];
        if (!(BIT_OF(it->flags, 0, 0)))
            continue;
        n = self->selCount++;
        self->selectables[n] = it;
        if (self->items[i] == sel)
            self->sel = self->selCount - 1;
        if (self->items[i] == prev)
            self->prevSel = self->selCount - 1;
    }
}

/* 0x002ba340 (800 B) vtable slot 12: a pad unplugged (the game not faded,
   no pad menu up): blocked, its pad menu shown; the held arrows repeated
   (after 0.5 s, every 0.1 s) to the world; then the object's */
int Menu_Tick(Menu *self, float dt)
{
    ControlEvent ev;
    PSXInputDevice *dev;
    GameObject *pad;
    QuadzillaEvent *e;
    s32 key;
    void *btn;
    s32 i;

    ev.kind = 2;
    ev.state = 1;
    ev.modifiers = 0x3f;
    ev.device = self->player;
    s32 keys[4] = { 12, 14, 15, 13 };     /* (its initialiser at 0x00408690) */
    if (self->blocked == 0 && !VideoFXManager_IsFaded(EVENT()->fx) &&
        !(OV_PAD_MENU(EVENT()->overlays)->flags & GOFLAG_ACTIVE)) {
        for (i = 0; i < SETTINGS()->players; i++) {
            dev = GAME()->base.base.control->base.devices[i];
            if (INDEV_CALL(dev, INDEV_SLOT_PRESENT, int (*)(PSXInputDevice *))(dev))
                continue;
            pad = OV_PAD_MENU(EVENT()->overlays);
            if (pad != NULL) {
                self->blocked = 1;
                EVENT()->padLost = 1;
                e = EVENT();
                GO_CALL(e, EVENT_SLOT_MENU, void (*)(QuadzillaEvent *, s32, s32, GameObject *, Menu *))(
                    e, 1, i, OV_PAD_MENU(e->overlays), self);
            }
            break;
        }
    }
    if (self->repeatKeys != 0 && self->blocked == 0) {
        for (i = 0; i < 4; i++) {
            if (CONTROL_HELD(keys[i], self->player)) {
                ev.code = keys[i];
                btn = (u8 *)GAME()->base.base.control->base.devices[ev.device] + ev.code * 0x18 + 800;
                if (self->held[i]) {
                    if (self->repeatDelay[i] >= 0.0f) {
                        self->repeatDelay[i] -= dt;
                        if (self->repeatDelay[i] < 0.0f) {
                            GO_CALL(GAME()->base.base.world, GO_SLOT_KEYDOWN,
                                    void (*)(GameObject *, ControlEvent *, void *))(
                                GAME()->base.base.world, &ev, btn);
                            self->repeatRate[i] = 0.1f;
                        }
                    } else if (self->repeatRate[i] >= 0.0f) {
                        self->repeatRate[i] -= dt;
                        if (self->repeatRate[i] < 0.0f) {
                            GO_CALL(GAME()->base.base.world, GO_SLOT_KEYDOWN,
                                    void (*)(GameObject *, ControlEvent *, void *))(
                                GAME()->base.base.world, &ev, btn);
                            self->repeatRate[i] = 0.1f;
                        }
                    }
                }
                self->held[i] = 1;
            } else {
                self->held[i] = 0;
                self->repeatDelay[i] = 0.5f;
                self->repeatRate[i] = 0.1f;
            }
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x002ba660 (8 B) vtable slot 23 */
int Menu_KeyDown(Menu *self, struct ControlEvent *ev, s32 a2)
{
    return 1;
}

/* 0x002ba670 (8 B) vtable slot 22 */
int Menu_KeyUp(Menu *self, struct ControlEvent *ev, s32 a2)
{
    return 1;
}

/* an icon's texture rectangle (u0, u1, v0, v1), in texels (inlined) */
static inline void Menu_SetRect(ScreenObject *o, float u0, float u1, float v0, float v1)
{
    o->rect[0] = u0;
    o->rect[1] = u1;
    o->rect[2] = v0;
    o->rect[3] = v1;
    BIT_OF(o->flags40, 0, 0) = 1;
}

/* 0x002ba680 (8472 B) vtable slot 34: the menu read from pb - the
   selection's icons ("NumSelectedIcons"), its colours, alphas and font,
   the left/right icons, the icons ("NumIcons": texture, UVs, offset,
   colour, alpha, depth, angle, pivot, scale, size, shown when hidden),
   the lines ("NumText": their kind made, then font, text or value,
   offset, colour, alpha, angle, pivot, depth, scale, justification,
   selectable, music, updates, shown when hidden / selected / left-right);
   the selection's icons placed beside the first selectable line */
void Menu_Read(Menu *self, ParameterBlock *pb)
{
    char key[0x110];
    char text[0x110];
    char fontName[0x110];
    float v[4];
    s32 iv;
    s32 len;
    float fv;
    FontNode *node;
    struct ScreenTextFont *font;
    ScreenText *t;
    MenuItem *item;
    MenuIcon *icon;
    void *p;
    s32 i;

    /* the selection's icons */
    if (ParameterBlock_ReadInt(pb, "NumSelectedIcons", &self->selIconCount)) {
        self->selIcons = (MenuIcon **)Mem_Calloc(self->selIconCount, 4, kFile, 557);
        self->selIconOffsets = (s32 *)Mem_Calloc(self->selIconCount, 8, kFile, 558);
        for (i = 0; i < self->selIconCount; i++) {
            snprintf(key, 0x104, "SelectedIcon%dTexture", i + 1);
            if (ParameterBlock_GetText(pb, key, text, 0x104)) {
                p = Mem_New(0x50, kFile, 562);
                if (p != NULL)
                    p = (__typeof__(p))MenuIcon_ctor((MenuIcon *)p);
                self->selIcons[i] = (MenuIcon *)p;
                ScreenObject_Setup(&self->selIcons[i]->base, text, 0.0f, 0.0f, 0);
                snprintf(key, 0x104, "SelectedIcon%dUVs", i + 1);
                if (ParameterBlock_GetFloats(pb, key, v, 4))
                    Menu_SetRect(&self->selIcons[i]->base, v[0], v[1], v[2], v[3]);
                snprintf(key, 0x104, "SelectedIcon%dHeight", i + 1);
                if (ParameterBlock_ReadInt(pb, key, &iv))
                    self->selIcons[i]->base.h = (float)iv;
                snprintf(key, 0x104, "SelectedIcon%dWidth", i + 1);
                if (ParameterBlock_ReadInt(pb, key, &iv))
                    self->selIcons[i]->base.w = (float)iv;
                snprintf(key, 0x104, "SelectedIcon%dOffset", i + 1);
                if (ParameterBlock_GetFloats(pb, key, v, 2)) {
                    self->selIconOffsets[i * 2] = (s32)v[0];
                    self->selIconOffsets[i * 2 + 1] = (s32)v[1];
                }
            }
        }
    }
    if (ParameterBlock_GetFloats(pb, "SelectedColor", v, 3))
        self->selColor = RGB(v);
    if (ParameterBlock_GetFloats(pb, "UnselectedColor", v, 3))
        self->unselColor = RGB(v);
    ParameterBlock_GetInt(pb, "SelectedAlpha", 0xff, &self->selAlpha);
    ParameterBlock_GetInt(pb, "UnselectedAlpha", 0xff, &self->unselAlpha);
    if (ParameterBlock_GetText(pb, "SelectedFont", text, 0x104)) {
        const char *names[1] = { text };

        ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, names, 0);
        node = ScreenTextFontManager_Find(GAME()->fonts, text);
        self->selFont = (node != NULL) ? (struct ScreenTextFont *)node->font : NULL;
        ContainerList_MenuFont_Add(&self->fonts, self->selFont);
        if (NamedTable_Find((NamedTable *)OV_FONT_TEXTS(EVENT()->overlays), text, 0) == -1) {
            node = ScreenTextFontManager_Find(GAME()->fonts, text);
            if (node != NULL)
                font = (struct ScreenTextFont *)node->font;
            else
                font = NULL;
            t = (__typeof__(t))Mem_New(0x4c, kFile, 612);
            if (t != NULL)
                t = (__typeof__(t))PSXScreenText_ctor(t);
            STEXT_CALL(t, STEXT_SLOT_INIT,
                       void (*)(ScreenText *, struct ScreenTextFont *, const char *, s32, const char *))(
                t, font, text, 0x28, NULL);
            GO_CALL(OV_FONT_TEXTS(EVENT()->overlays), 0x24, void (*)(GameObject *, const char *, ScreenText *))(
                OV_FONT_TEXTS(EVENT()->overlays), text, t);
        }
    }

    /* the left/right icons */
    if (ParameterBlock_ReadInt(pb, "NumLeftRightIcons", &self->lrIconCount)) {
        self->lrIcons = (MenuIcon **)Mem_Calloc(self->lrIconCount, 4, kFile, 619);
        self->lrIconOffsets = (s32 *)Mem_Calloc(self->lrIconCount, 8, kFile, 620);
        for (i = 0; i < self->lrIconCount; i++) {
            snprintf(key, 0x104, "LeftRightIcon%dTexture", i + 1);
            if (ParameterBlock_GetText(pb, key, text, 0x104)) {
                p = Mem_New(0x50, kFile, 624);
                if (p != NULL)
                    p = (__typeof__(p))MenuIcon_ctor((MenuIcon *)p);
                self->lrIcons[i] = (MenuIcon *)p;
                ScreenObject_Setup(&self->lrIcons[i]->base, text, 0.0f, 0.0f, 0);
                snprintf(key, 0x104, "LeftRightIcon%dUVs", i + 1);
                if (ParameterBlock_GetFloats(pb, key, v, 4))
                    Menu_SetRect(&self->lrIcons[i]->base, v[0], v[1], v[2], v[3]);
                snprintf(key, 0x104, "LeftRightIcon%dHeight", i + 1);
                if (ParameterBlock_ReadInt(pb, key, &iv))
                    self->lrIcons[i]->base.h = (float)iv;
                snprintf(key, 0x104, "LeftRightIcon%dWidth", i + 1);
                if (ParameterBlock_ReadInt(pb, key, &iv))
                    self->lrIcons[i]->base.w = (float)iv;
                snprintf(key, 0x104, "LeftRightIcon%dOffset", i + 1);
                if (ParameterBlock_GetFloats(pb, key, v, 2)) {
                    self->lrIconOffsets[i * 2] = (s32)v[0];
                    self->lrIconOffsets[i * 2 + 1] = (s32)v[1];
                }
            }
        }
    }

    /* the icons */
    ParameterBlock_GetInt(pb, "NumIcons", 0, &self->iconCount);
    if (self->iconCount != 0) {
        self->icons = (MenuIcon **)Mem_AllocTemp(self->iconCount << 2, kFile, 655);
        self->iconShown = (s32 *)Mem_Calloc(self->iconCount, 4, kFile, 656);
    }
    for (i = 0; i < self->iconCount; i++) {
        snprintf(key, 0x104, "Icon%dTexture", i + 1);
        if (!ParameterBlock_GetText(pb, key, text, 0x28))
            continue;
        p = Mem_New(0x50, kFile, 662);
        if (p != NULL)
            p = (__typeof__(p))MenuIcon_ctor((MenuIcon *)p);
        self->icons[i] = (__typeof__(self->icons[i]))p;
        ScreenObject_Setup(&self->icons[i]->base, text, 0.0f, 0.0f, 0);
        snprintf(key, 0x104, "Icon%dUVs", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 4)) {
            icon = self->icons[i];
            {
                float a, b, c, d;

                d = v[3];
                c = v[2];
                b = v[1];
                a = v[0];

                icon->base.rect[0] = a;
                icon->base.rect[1] = b;
                icon->base.rect[2] = c;
                icon->base.rect[3] = d;
            }
            BIT_OF(icon->base.flags40, 0, 0) = 1;
        }
        snprintf(key, 0x104, "Icon%dOffset", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 2)) {
            VEC2_SET(&self->icons[i]->base, (float)self->x + v[0], (float)self->y + v[1]);
        }
        snprintf(key, 0x104, "Icon%dColor", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 3))
            self->icons[i]->base.field_14 = (s32)RGB(v);
        snprintf(key, 0x104, "Icon%dAlpha", i + 1);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            self->icons[i]->base.alpha = (s16)iv;
        snprintf(key, 0x104, "Icon%dDepth", i + 1);
        if (ParameterBlock_ReadFloat(pb, key, &fv))
            self->icons[i]->base.depth = fv;
        snprintf(key, 0x104, "Icon%dAngle", i + 1);
        if (ParameterBlock_ReadFloat(pb, key, &fv))
            self->icons[i]->base.angle = fv;
        snprintf(key, 0x104, "Icon%dPivot", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 2)) {
            icon = self->icons[i];
            {
                float x = (float)self->x + v[0];
                float y = (float)self->y + v[1];

                icon->base.pivotX = x;
                icon->base.pivotY = y;
            }
        }
        snprintf(key, 0x104, "Icon%dScale", i + 1);
        if (ParameterBlock_ReadFloat(pb, key, &fv))
            self->icons[i]->base.field_2c = fv;
        snprintf(key, 0x104, "Icon%dWidth", i + 1);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            self->icons[i]->base.w = (float)iv;
        snprintf(key, 0x104, "Icon%dHeight", i + 1);
        if (ParameterBlock_ReadInt(pb, key, &iv))
            self->icons[i]->base.h = (float)iv;
        snprintf(key, 0x104, "Icon%dShowWhenHidden", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &iv);
        BIT_OF(self->icons[i]->flags, 0, 0) = iv;
        self->iconShown[i] = !(self->icons[i]->flags & 1);
    }

    /* the lines */
    ParameterBlock_GetInt(pb, "NumText", 0, &self->itemCount);
    if (self->itemCount != 0) {
        self->items = (MenuItem **)Mem_AllocTemp(self->itemCount << 2, kFile, 732);
        self->itemShown = (s32 *)Mem_Calloc(self->itemCount, 4, kFile, 733);
    }
    for (i = 0; i < self->itemCount; i++) {
        snprintf(key, 0x104, "Text%dType", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &iv);
#define MAKE(size, line, ctor) \
        p = Mem_New(size, kFile, line); \
        if (p != NULL) \
            p = ctor((MenuItem *)p, self); \
        self->items[i] = (MenuItem *)p; \
        MENUITEM_CALL(self->items[i], MENUITEM_SLOT_CREATE, void (*)(MenuItem *))(self->items[i])
        switch (iv) {
        case MIT_EXIT_MENU:
            MAKE(0x4c, 742, MenuItem_ExitMenu_ctor); break;
        case MIT_RESTART_EVENT:
            MAKE(0x48, 746, MenuItem_RestartEvent_ctor); break;
        case MIT_MUSIC_TRACK:
            MAKE(0x48, 750, MenuItem_MusicTrackChange_ctor); break;
        case MIT_QUIT_EVENT:
            MAKE(0x48, 754, MenuItem_QuitEvent_ctor); break;
        case MIT_OBJECTIVE:
            MAKE(0x4c, 758, MenuItem_ObjectiveSelector_ctor); break;
        case MIT_CAMERA_LOCK:
            MAKE(0x48, 762, MenuItem_CameraLockSelector_ctor); break;
        case MIT_VOLUME: {
            s32 n;

            snprintf(key, 0x104, "SoundGroup%dType", i + 1);
            ParameterBlock_ReadInt(pb, key, &n);
            switch (n) {
            case 0:
                p = Mem_New(0x5c, kFile, 775);
                if (p != NULL)
                    p = (__typeof__(p))MenuItem_VolumeSelector_ctor((MenuItem *)p, self, GAME()->musicGroup);
                self->items[i] = (__typeof__(self->items[i]))p;
                break;
            case 1:
                p = Mem_New(0x5c, kFile, 779);
                if (p != NULL)
                    p = (__typeof__(p))MenuItem_VolumeSelector_ctor((MenuItem *)p, self, GAME()->sfxGroup);
                self->items[i] = (__typeof__(self->items[i]))p;
                MenuItem_VolumeSelector_AddGroup(self->items[i],
                                                 (struct PSXSoundGroup *)SCENE_SOUNDS());
                MenuItem_VolumeSelector_AddGroup(self->items[i], EVENT()->soundGroup);
                break;
            }
            MENUITEM_CALL(self->items[i], MENUITEM_SLOT_CREATE, void (*)(MenuItem *))(self->items[i]);
            break;
        }
        case MIT_POSITION_OVERLAY:
            MAKE(0x4c, 791, MenuItem_PositionOverlaySelector_ctor); break;
        case MIT_OVERLAY:
            MAKE(0x4c, 795, MenuItem_OverlaySelector_ctor); break;
        case MIT_OVERLAY_MENU:
            MAKE(0x48, 799, MenuItem_OverlayMenu_ctor); break;
        case MIT_RACE_OVER_CONTROL:
            MAKE(0x48, 803, MenuItem_RaceOverMenuControl_ctor); break;
        case MIT_CONTINUE_CHAMP:
            MAKE(0x48, 807, MenuItem_ContinueChampionshipEvent_ctor); break;
        case MIT_CHANGE_RIDER:
            MAKE(0x48, 811, MenuItem_ChangeATVRider_ctor); break;
        case MIT_QUIT_TO_MENU:
            MAKE(0x50, 815, MenuItem_QuitToMenu_ctor); break;
        case MIT_QUIT_TO_MAIN:
            MAKE(0x4c, 819, MenuItem_QuitToMainMenuPrompt_ctor); break;
        case MIT_QUIT_TO_CHAMP:
            MAKE(0x48, 823, MenuItem_QuitToChampionshipMenuPrompt_ctor); break;
        case MIT_RETURN_TO_PARENT:
            MAKE(0x48, 827, MenuItem_ReturnToParent_ctor); break;
        case MIT_GOTO_NEXT_MENU:
            MAKE(0x48, 831, MenuItem_GotoNextMenu_ctor); break;
        case MIT_TRANSFER_GHOST:
            MAKE(0x4c, 835, MenuItem_TransferGhost_ctor); break;
        case MIT_NAME_ENTRY:
            MAKE(0x5c, 839, MenuItem_NameEntry_ctor); break;
        case MIT_SAVE_WAYPOINTS:
            MAKE(0x4c, 843, MenuItem_SaveWaypointRace_ctor); break;
        case MIT_STATS:
            MAKE(0x50, 847, MenuItem_EndOfRaceStats_ctor);
            item = self->items[i];
            snprintf(key, 0x104, "Text%dStatLabel", i + 1);
            ParameterBlock_GetInt(pb, key, 0, (s32 *)((u8 *)item + 0x4c));
            snprintf(key, 0x104, "Text%dStatColumn", i + 1);
            ParameterBlock_GetInt(pb, key, 1, (s32 *)((u8 *)item + 0x48));
            break;
        default:
            MAKE(0x48, 856, MenuItem_ctor); break;
        }
#undef MAKE
        self->items[i]->type = (s16)iv;
        if (self->items[i]->type == MIT_STAT_LINE) {
            self->statCount++;
            self->stats = (MenuItem **)Mem_Realloc(self->stats, self->statCount << 2, kFile, 864);
            self->stats[self->statCount - 1] = self->items[i];
        }
        snprintf(key, 0x104, "Text%dFont", i + 1);
        if (!ParameterBlock_GetText(pb, key, fontName, 0x104))
            continue;
        const char *names[1] = { fontName };

        ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, names, 0);
        node = ScreenTextFontManager_Find(GAME()->fonts, fontName);
        font = (node != NULL) ? (struct ScreenTextFont *)node->font : NULL;
        ContainerList_MenuFont_Add(&self->fonts, font);
        self->items[i]->font = font;
        snprintf(key, 0x104, "Text%dTextLength", i + 1);
        ParameterBlock_GetInt(pb, key, 0x28, &len);
        snprintf(key, 0x104, "Text%dText", i + 1);
        if (ParameterBlock_GetText(pb, key, text, len)) {
            t = self->items[i]->text;
            STEXT_CALL(t, STEXT_SLOT_INIT,
                       void (*)(ScreenText *, struct ScreenTextFont *, const char *, s32, const char *))(
                t, font, fontName, len, text);
        } else {
            snprintf(key, 0x104, "Text%dValue", i + 1);
            ParameterBlock_GetInt(pb, key, 0, &iv);
            t = self->items[i]->text;
            STEXT_CALL(t, STEXT_SLOT_INIT,
                       void (*)(ScreenText *, struct ScreenTextFont *, const char *, s32, const char *))(
                t, font, fontName, len, NULL);
            MenuValueText_SetValue(self->items[i], iv);
            snprintf(key, 0x104, "Text%dValueData", i + 1);
            ParameterBlock_GetInt(pb, key, -1, &self->items[i]->value);
            if (self->items[i]->value != -1)
                self->items[i]->valuePtr = &self->items[i]->value;
        }
        snprintf(key, 0x104, "Text%dOffset", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 2)) {
            self->items[i]->offsetX = v[0];
            self->items[i]->offsetY = v[1];
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                self->items[i]->text, (float)self->x + v[0], (float)self->y + v[1]);
        }
        snprintf(key, 0x104, "Text%dColor", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 3))
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                self->items[i]->text, RGB(v));
        snprintf(key, 0x104, "Text%dAlpha", i + 1);
        if (ParameterBlock_ReadInt(pb, key, &iv)) {
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s16))(
                self->items[i]->text, (s16)iv);
            self->items[i]->alpha = (u8)iv;
        }
        snprintf(key, 0x104, "Text%dAngle", i + 1);
        if (ParameterBlock_ReadFloat(pb, key, &fv))
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_ROTATION, void (*)(ScreenText *, float))(
                self->items[i]->text, fv);
        snprintf(key, 0x104, "Text%dPivot", i + 1);
        if (ParameterBlock_GetFloats(pb, key, v, 2))
            STEXT_CALL(self->items[i]->text, 0x4c, void (*)(ScreenText *, float, float))(
                self->items[i]->text, v[0], v[1]);
        snprintf(key, 0x104, "Text%dDepth", i + 1);
        if (ParameterBlock_ReadFloat(pb, key, &fv))
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))(
                self->items[i]->text, fv);
        snprintf(key, 0x104, "Text%dScale", i + 1);
        if (ParameterBlock_ReadFloat(pb, key, &fv))         /* the depth's slot (as the original) */
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))(
                self->items[i]->text, fv);
        snprintf(key, 0x104, "Text%dJustification", i + 1);
        if (ParameterBlock_GetText(pb, key, text, 2))
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(
                self->items[i]->text, QuadzillaUI_Justification(text[0]));
        snprintf(key, 0x104, "Text%dSelectable", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &iv);
        if (iv != 0) {
            self->selCount++;
            self->selectables = (MenuItem **)Mem_Realloc(self->selectables, self->selCount << 2,
                                                          kFile, 940);
            BIT_OF(self->items[i]->flags, 0, 0) = 1;
            self->selectables[self->selCount - 1] = self->items[i];
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                self->items[i]->text, self->unselColor);
            STEXT_CALL(self->items[i]->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s16))(
                self->items[i]->text, (s16)self->unselAlpha);
        }
        snprintf(key, 0x104, "Text%dMusicOn", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &iv);
        BIT_OF(self->items[i]->flags, 0, 1) = iv;
        snprintf(key, 0x104, "Text%dSendUpdateTo", i + 1);
        if (ParameterBlock_GetInt(pb, key, 0, &iv))
            self->items[i]->updateTo = &self->items[iv - 1];
        snprintf(key, 0x104, "Text%dAlsoShowSelected", i + 1);
        if (ParameterBlock_GetInt(pb, key, 0, &iv))
            self->items[i]->alsoShow = &self->items[iv - 1];
        snprintf(key, 0x104, "Text%dShowWhenHidden", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &iv);
        BIT_OF(self->items[i]->flags, 0, 2) = iv;
        self->itemShown[i] = !BIT_OF(self->items[i]->flags, 0, 2);
        snprintf(key, 0x104, "Text%dShowSelected", i + 1);
        ParameterBlock_GetInt(pb, key, 1, &iv);
        BIT_OF(self->items[i]->flags, 0, 3) = iv;
        snprintf(key, 0x104, "Text%dShowLeftRight", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &iv);
        BIT_OF(self->items[i]->flags, 0, 4) = iv;
    }

    /* the lines shown with others in the unselected look */
    for (i = 0; i < self->itemCount; i++) {
        if (self->items[i]->alsoShow == NULL)
            continue;
        t = (*self->items[i]->alsoShow)->text;
        STEXT_CALL(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, self->unselColor);
        t = (*self->items[i]->alsoShow)->text;
        STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s16))(t, (s16)self->unselAlpha);
    }

    /* the selection's and the left/right icons beside the first selectable */
    if (self->selIcons != NULL) {
        Vec4 pos;

        pos = STEXT_CALL((*self->selectables)->text, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))((*self->selectables)->text);
        for (i = 0; i < self->selIconCount; i++) {
            VEC2_SET(&self->selIcons[i]->base, pos.x + (float)self->selIconOffsets[i * 2], pos.y + (float)self->selIconOffsets[i * 2 + 1]);
        }
    }
    if (self->lrIcons != NULL) {
        Vec4 pos;

        pos = STEXT_CALL((*self->selectables)->text, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))((*self->selectables)->text);
        for (i = 0; i < self->lrIconCount; i++) {
            VEC2_SET(&self->lrIcons[i]->base, pos.x + (float)self->lrIconOffsets[i * 2], pos.y + (float)self->lrIconOffsets[i * 2 + 1]);
        }
    }
}

/* 0x002bc7a0 (128 B) vtable slot 31: the lines with a value refreshed */
void Menu_Refresh(Menu *self)
{
    MenuItem *item;
    s32 i;

    for (i = 0; i < self->itemCount; i++) {
        item = self->items[i];
        if (item->valueFn != NULL)
            MENUITEM_CALL(item, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(item, 0);
    }
}

/* 0x002bc820 (264 B) vtable slot 35: on: only the icons and lines shown
   when hidden; off: the others */
void Menu_ShowHidden(Menu *self, s32 on)
{
    s32 i;

    for (i = 0; i < self->iconCount; i++) {
        if (!(on == 0))
        self->iconShown[i] = self->icons[i]->flags & 1;
    else
        self->iconShown[i] = !(self->icons[i]->flags & 1);
    }
    for (i = 0; i < self->itemCount; i++) {
        if (!(on == 0))
        self->itemShown[i] = BIT_OF(self->items[i]->flags, 0, 2);
    else
        self->itemShown[i] = !(BIT_OF(self->items[i]->flags, 0, 2));
    }
    self->hiddenShown = on;
}

/* 0x002bc930 (164 B) vtable slot 32: the previous selection (all: every
   selectable) unselected */
void Menu_Unselect(Menu *self, s32 all)
{
    s32 i;

    switch (all) {
    default:
        for (i = 0; i < self->selCount; i++)
            MENUITEM_CALL(self->selectables[i], MENUITEM_SLOT_UNSELECT, void (*)(MenuItem *))(
                self->selectables[i]);
        break;
    case 0:
        MENUITEM_CALL(self->selectables[self->prevSel], MENUITEM_SLOT_UNSELECT, void (*)(MenuItem *))(
            self->selectables[self->prevSel]);
        break;
    }
}

/* 0x002bc9e0 (36 B) vtable slot 33: the selection's look */
void Menu_Select(Menu *self)
{
    MENUITEM_CALL(self->selectables[self->sel], MENUITEM_SLOT_SELECT, void (*)(MenuItem *))(
        self->selectables[self->sel]);
}

/* 0x002bca10 (32 B) next put right after it in the chain */
void Menu_InsertNext(Menu *self, Menu *next)
{
    Menu *old = self->child;

    if (next != old) {
        self->child = next;
        next->child = old;
        next->parent = self;
    }
}

/* 0x002bca30 (48 B) put at chain's end */
void Menu_Append(Menu *self, Menu *chain)
{
    while (chain->child != NULL)
        chain = chain->child;
    chain->child = self;
    self->parent = chain;
}

/* 0x002bca60 (36 B) taken out of its chain */
void Menu_Unlink(Menu *self)
{
    if (self->parent != NULL) {
        self->parent->child = self->child;
        self->parent = NULL;
        self->child = NULL;
    }
}

/* 0x002bca90 (12 B) next after it */
void Menu_Link(Menu *self, Menu *next)
{
    self->child = next;
    next->parent = self;
}

/* 0x002bcaa0 (120 B) the stat lines emptied */
void Menu_ClearStats(Menu *self)
{
    ScreenText *t;
    s32 i;

    for (i = 0; i < self->statCount; i++) {
        t = self->stats[i]->text;
        STEXT_CALL(t, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(t, "");
    }
}

/* ---- InGameMenu (vtable 0x45e050) ---- */

#define INGAMEMENU_VTABLE       (QuadzillaInGameMenu_vtable)

/* the line's music: off moving onto a line without it, on moving onto one
   with it (inlined) */
static inline void InGameMenu_MusicOnMove(Menu *self)
{
    u8 was;
    MenuItem **items = self->selectables;

    if ((was = BIT_OF(items[self->prevSel]->flags, 0, 1)) && !BIT_OF(items[self->sel]->flags, 0, 1)) {
        GROUP_PAUSE(GAME()->musicGroup, 1, 0);
        PSXMusic_PauseHard(GAME()->jukebox->music, 1);
    } else if (!was && BIT_OF(items[self->sel]->flags, 0, 1)) {
        GROUP_PAUSE(GAME()->musicGroup, 0, 0);
        PSXMusic_PauseHard(GAME()->jukebox->music, 0);
    }
    MENU_SOUND(1);
}

/* 0x002bcb20 (68 B) */
InGameMenu *InGameMenu_ctor(InGameMenu *self, s32 active)
{
    Menu_ctor(&self->base, active);
    self->base.base.vptr = INGAMEMENU_VTABLE;
    self->jukebox = NULL;
    self->songItem = NULL;
    self->songTime = 0.0f;
    self->keyDelay = 0.0f;
    return self;
}

/* 0x002bcb70 (100 B) */
InGameMenu *InGameMenu_dtor(InGameMenu *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = INGAMEMENU_VTABLE;
        self->jukebox = NULL;
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002bcbe0 (292 B) section pb ("Position") read; the game's jukebox,
   the song line found. NULL without them */
InGameMenu *InGameMenu_Load(InGameMenu *self, const char *section, s32 layout, ParameterBlock *pb)
{
    float v[4];
    s32 i;

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", v, 2))
        return NULL;
    Menu_Init(&self->base, layout, (s32)v[0], (s32)v[1]);
    self->jukebox = GAME()->jukebox;
    MENU_CALL(self, MENU_SLOT_READ, void (*)(InGameMenu *, ParameterBlock *))(self, pb);
    for (i = 0; i < self->base.itemCount; i++) {
        if (self->base.items[i]->valueFn != NULL &&
            self->base.items[i]->valueFn == QuadzillaUI_SongName) {
            self->songItem = self->base.items[i];
            break;
        }
    }
    return self;
}

/* 0x002bcd10 (404 B) vtable slot 14 */
int InGameMenu_PrepareGeom(InGameMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* 0x002bceb0 (464 B) vtable slot 12: unless blocked - the key delay run
   out; the music delay: at its end the jukebox resumed (paused again
   off a music line), just before it 0.3 s of key delay; a song over with
   no playlist stopped; the song line refreshed when its time went back;
   then the menu's */
int InGameMenu_Tick(InGameMenu *self, float dt)
{
    MenuItem *item;

    if (self->base.blocked == 0) {
        if (self->keyDelay > 0.0f) {
            self->keyDelay -= dt;
            if (self->keyDelay <= 0.0f)
                self->keyDelay = 0.0f;
        }
        if (self->base.musicDelay > 0.0f) {
            self->base.musicDelay -= dt;
            if (self->base.musicDelay <= 0.0f) {
                Jukebox_Resume(self->jukebox, 1);
                if (!(BIT_OF(self->base.selectables[self->base.sel]->flags, 0, 1))) {
                    GROUP_PAUSE(GAME()->musicGroup, 1, 1);
                    PSXMusic_PauseHard(GAME()->jukebox->music, 1);
                }
                self->base.musicDelay = 0.0f;
            } else if (self->base.musicDelay - dt <= 0.0f) {
                self->keyDelay = dt + 0.3f;
            }
        }
        if (self->jukebox->playlist.count == 0 &&
            GO_CALL(self->jukebox->music, MUSIC_SLOT_IS_PLAYING, int (*)(PSXMusic *))(self->jukebox->music))
            GO_CALL(self->jukebox->music, MUSIC_SLOT_STOP, void (*)(PSXMusic *, float))(
                self->jukebox->music, 0.0f);
        item = self->songItem;
        if (item != NULL && self->jukebox->music->elapsed < self->songTime)
            MENUITEM_CALL(item, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(item, 0);
        self->songTime = self->jukebox->music->elapsed;
    }
    return Menu_Tick(&self->base, dt);
}

/* 0x002bd080 (1256 B) vtable slot 23: unless blocked or in the key delay,
   its player's keys - up / down move the selection (the music following
   the lines), right, left, select and back go to the selection (back
   from the top); 0 while blocked */
int InGameMenu_KeyDown(InGameMenu *self, struct ControlEvent *ev, s32 a2)
{
    Menu *m = &self->base;
    MenuItem *item;

    if (m->blocked != 0)
        return 0;
    if (self->keyDelay > 0.0f)
        return 1;
    if (ev->device != m->player)
        return 1;
    if (MAPPED(MENUKEY_UP, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel--;
            if (m->sel < 0)
                m->sel = m->selCount - 1;
            InGameMenu_MusicOnMove(m);
        }
    } else if (MAPPED(MENUKEY_DOWN, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel = (m->sel + 1) % m->selCount;
            InGameMenu_MusicOnMove(m);
        }
    } else if (MAPPED(MENUKEY_RIGHT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 1, ev);
    } else if (MAPPED(MENUKEY_LEFT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 0, ev);
    } else if (MAPPED(MENUKEY_SELECT, ev)) {
        RENDERER_SYNC();
        RENDERER_WAIT();
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 4, ev);
    } else if (MAPPED(MENUKEY_BACK, ev)) {
        RENDERER_SYNC();
        RENDERER_WAIT();
        m->sel = 0;
        m->prevSel = 0;
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 4, ev);
    }
    Menu_KeyDown(m, ev, a2);
    return 1;
}

/* 0x002bd570 (1048 B) vtable slot 28: the game's sounds, the voice, the
   crowd and the music paused; the lap line marked when the overlays are
   off; the pause menu's restart and camera lines greyed when they can't
   be used (a race starting, online, hockey's camera lock); then shown,
   the values refreshed */
void InGameMenu_Show(InGameMenu *self, Menu *parent, s32 player)
{
    Menu *m = &self->base;
    MenuItem *item;
    GameObject *g;
    ScreenText *t;
    s32 cleared;
    s32 i;

    m->sel = 0;
    GROUP_PAUSE(GAME()->sfxGroup, 1, 1);
    GROUP_PAUSE(GAME()->soundGroup0, 1, 1);
    if (SETTINGS()->eventType == EVENT_TRAINING)
        PSXDialogue_PauseHard(((TrainingRaceEvent *)EVENT())->dialogue, 1);
    g = SCENE_SOUNDS();
    GO_CALL(g, GROUP_SLOT_SET_PAUSED, void (*)(GameObject *, s32, s32))(g, 1, 1);
    GROUP_PAUSE(GAME()->musicGroup, 1, 1);
    PSXMusic_PauseHard(GAME()->jukebox->music, 1);
    m->pausing = 1;
    cleared = QuadzillaOverlayManager_Clear(EVENT()->overlays);
    for (i = 0; i < m->itemCount; i++) {
        if (m->items[i]->type == MIT_EXIT_MENU && cleared) {
            m->items[i]->field_48 = 1;
            break;
        }
    }
    if ((GameObject *)m == OV_PAUSE(EVENT()->overlays)) {
        for (i = 0; i < m->itemCount; i++) {
            item = m->items[i];
            if (item->type == MIT_MUSIC_TRACK || item->type == MIT_RESTART_EVENT) {
                if (EVENT()->ended != 0)
        {
                    MENUITEM_CALL(item, MENUITEM_SLOT_UNSELECT, void (*)(MenuItem *))(item);
                    BIT_OF(m->items[i]->flags, 0, 0) = 0;
                    t = m->items[i]->text;
                    STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(t, 0x78);
                }
    else
        {
                    BIT_OF(item->flags, 0, 0) = 1;
                    t = m->items[i]->text;
                    STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(t,
                                                                                (s16)m->unselAlpha);
                }
            }
            item = m->items[i];
            if (item->type == MIT_RESTART_EVENT && SETTINGS()->network) {
                MENUITEM_CALL(item, MENUITEM_SLOT_UNSELECT, void (*)(MenuItem *))(item);
                BIT_OF(m->items[i]->flags, 0, 0) = 0;
                t = m->items[i]->text;
                STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(t, 0x78);
            }
            if (SETTINGS()->eventType == EVENT_HOCKEY) {
                item = m->items[i];
                if (item->type == MIT_CAMERA_LOCK) {
                    MENUITEM_CALL(item, MENUITEM_SLOT_UNSELECT, void (*)(MenuItem *))(item);
                    BIT_OF(m->items[i]->flags, 0, 0) = 0;
                    t = m->items[i]->text;
                    STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(t, 0x78);
                    t = (*m->items[i]->alsoShow)->text;
                    STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(t, 0x78);
                }
            }
        }
        Menu_ListSelectables(m);
    }
    Menu_Show(m, parent, player);
    MENU_CALL(m, MENU_SLOT_REFRESH, void (*)(Menu *))(m);
}

/* 0x002bd990 (376 B) vtable slot 29: a music delay running is cut short;
   unless the parent keeps the game paused, the sounds back; the music
   back unless the parent's selection keeps it; its tree off */
void InGameMenu_Hide(InGameMenu *self)
{
    Menu *m = &self->base;
    Menu *parent;
    GameObject *g;

    if (m->musicDelay > 0.0f && self->jukebox->playlist.count != 0) {
        Jukebox_Resume(self->jukebox, 1);
        m->musicDelay = 0.0f;
    }
    if (m->parent == NULL || m->parent->pausing == 0) {
        GROUP_PAUSE(GAME()->sfxGroup, 0, 1);
        g = SCENE_SOUNDS();
        GO_CALL(g, GROUP_SLOT_SET_PAUSED, void (*)(GameObject *, s32, s32))(g, 0, 1);
        GROUP_PAUSE(GAME()->soundGroup0, 0, 1);
        if (SETTINGS()->eventType == EVENT_TRAINING)
            PSXDialogue_PauseHard(((TrainingRaceEvent *)EVENT())->dialogue, 0);
    }
    parent = m->parent;
    if (parent == NULL || (BIT_OF(parent->selectables[parent->sel]->flags, 0, 1))) {
        GROUP_PAUSE(GAME()->musicGroup, 0, 1);
        PSXMusic_PauseHard(GAME()->jukebox->music, 0);
    }
    m->prevSel = m->sel;
    GO_CALL(m, GO_SLOT_DEACTIVATE_TREE, void (*)(Menu *))(m);
}

/* ---- PromptMenu (vtable 0x45dfb0) ---- */

#define PROMPTMENU_VTABLE       (QuadzillaPromptMenu_vtable)

/* 0x002bdb10 (60 B) */
PromptMenu *PromptMenu_ctor(PromptMenu *self, s32 active)
{
    Menu_ctor(&self->base, active);
    self->base.base.vptr = PROMPTMENU_VTABLE;
    self->field_138 = 0;
    self->nameItem = NULL;
    return self;
}

/* 0x002bdb50 (96 B) */
PromptMenu *PromptMenu_dtor(PromptMenu *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PROMPTMENU_VTABLE;
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002bdbb0 (292 B) read; the name entry line and the racer's name line
   found; the values shown. NULL without "Position" */
PromptMenu *PromptMenu_Load(PromptMenu *self, const char *section, s32 layout, ParameterBlock *pb)
{
    float v[4];
    s32 i;

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", v, 2))
        return NULL;
    Menu_Init(&self->base, layout, (s32)v[0], (s32)v[1]);
    MENU_CALL(self, MENU_SLOT_READ, void (*)(PromptMenu *, ParameterBlock *))(self, pb);
    for (i = 0; i < self->base.itemCount; i++) {
        if (self->base.items[i]->type == MIT_NAME_ENTRY)
            self->nameItem = self->base.items[i];
        else if (self->base.items[i]->valueFn == QuadzillaUI_RacerName)
            self->racerItem = self->base.items[i];
    }
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(PromptMenu *))(self);
    return self;
}

/* 0x002bdce0 (404 B) vtable slot 14 */
int PromptMenu_PrepareGeom(PromptMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* 0x002bde80 (8 B) vtable slot 12 (the menu's) */
int PromptMenu_Tick(PromptMenu *self, float dt)
{
    return Menu_Tick(&self->base, dt);
}

/* 0x002bde90 (704 B) vtable slot 23: unless blocked, its player's keys -
   up / down move the selection (and go to it), select, right and left
   go to the selection */
int PromptMenu_KeyDown(PromptMenu *self, struct ControlEvent *ev, s32 a2)
{
    Menu *m = &self->base;
    MenuItem *item;

    if (m->blocked != 0)
        return 0;
    if (ev->device != m->player)
        return 1;
    if (MAPPED(MENUKEY_UP, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel--;
            if (m->sel < 0)
                m->sel = m->selCount - 1;
            MENU_SOUND(1);
        }
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, MENUKEY_UP, ev);
    } else if (MAPPED(MENUKEY_DOWN, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel = (m->sel + 1) % m->selCount;
            MENU_SOUND(1);
        }
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, MENUKEY_DOWN, ev);
    } else if (MAPPED(MENUKEY_SELECT, ev)) {
        RENDERER_SYNC();
        RENDERER_WAIT();
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, MENUKEY_SELECT, ev);
    } else if (MAPPED(MENUKEY_RIGHT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, MENUKEY_RIGHT, ev);
    } else if (MAPPED(MENUKEY_LEFT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, MENUKEY_LEFT, ev);
    }
    Menu_KeyDown(m, ev, a2);
    return 1;
}

/* 0x002be150 (288 B) vtable slot 28: the record's prompt answers any pad;
   shown from the top (the previous selection kept); as the game's
   prompt the sounds, the crowd and (to the end) the music paused; the
   values refreshed */
void PromptMenu_Show(PromptMenu *self, Menu *parent, s32 player)
{
    Menu *m = &self->base;
    GameObject *g;

    if ((GameObject *)m == OV_FAME(EVENT()->overlays))
        player = -1;
    Menu_Show(m, parent, player);
    m->prevSel = m->sel;
    m->sel = 0;
    if ((GameObject *)m == OV_PROMPT(EVENT()->overlays)) {
        GROUP_PAUSE(GAME()->sfxGroup, 1, 1);
        GROUP_PAUSE(GAME()->soundGroup0, 1, 1);
        g = SCENE_SOUNDS();
        GO_CALL(g, GROUP_SLOT_SET_PAUSED, void (*)(GameObject *, s32, s32))(g, 1, 1);
        GROUP_PAUSE(GAME()->musicGroup, 1, 0);
        PSXMusic_PauseHard(GAME()->jukebox->music, 1);
        m->pausing = 1;
    }
    MENU_CALL(m, MENU_SLOT_REFRESH, void (*)(Menu *))(m);
}

/* 0x002be270 (228 B) vtable slot 29: as the game's prompt the sounds and
   the music back; its tree off */
void PromptMenu_Hide(PromptMenu *self)
{
    Menu *m = &self->base;
    GameObject *g;

    if ((GameObject *)m == OV_PROMPT(EVENT()->overlays)) {
        GROUP_PAUSE(GAME()->sfxGroup, 0, 1);
        GROUP_PAUSE(GAME()->soundGroup0, 0, 1);
        g = SCENE_SOUNDS();
        GO_CALL(g, GROUP_SLOT_SET_PAUSED, void (*)(GameObject *, s32, s32))(g, 0, 1);
        GROUP_PAUSE(GAME()->musicGroup, 0, 0);
        PSXMusic_PauseHard(GAME()->jukebox->music, 0);
    }
    GO_CALL(m, GO_SLOT_DEACTIVATE_TREE, void (*)(Menu *))(m);
}

/* 0x002be360 (8 B) vtable slot 15 (the menu's) */
int PromptMenu_RenderPre3D(PromptMenu *self)
{
    return Menu_RenderPre3D(&self->base);
}

/* 0x002be370 (80 B) the quit-to-menu lines' target */
void PromptMenu_SetQuitTarget(PromptMenu *self, s32 target)
{
    s32 i;
    MenuItem *item;

    for (i = 0; i < self->base.itemCount; i++) {
        if (self->base.items[i]->type == MIT_QUIT_TO_MENU)
            self->base.items[i]->field_48 = target;
    }
}

/* 0x002be3c0 (80 B) the quit-to-menu lines' argument (+0x4c) */
void PromptMenu_SetQuitArg(PromptMenu *self, s32 arg)
{
    s32 i;

    for (i = 0; i < self->base.itemCount; i++) {
        if (self->base.items[i]->type == MIT_QUIT_TO_MENU)
            *(s32 *)((u8 *)self->base.items[i] + 0x4c) = arg;
    }
}

/* ---- StuntObjectiveMenu (vtable 0x45df10) ---- */

#define STUNTOBJMENU_VTABLE     (QuadzillaStuntObjectiveMenu_vtable)

/* 0x002be410 (112 B) */
StuntObjectiveMenu *StuntObjectiveMenu_ctor(StuntObjectiveMenu *self, s32 active)
{
    s32 i;

    Menu_ctor(&self->base, active);
    self->base.base.vptr = STUNTOBJMENU_VTABLE;
    self->restartPending = 0;
    self->event = NULL;
    for (i = 0; i < 6; i++)
        self->objectives[i] = NULL;
    self->objectiveCount = 0;
    self->current = -1;
    self->marks = NULL;
    self->markCount = 0;
    self->markShown = NULL;
    self->keepRacers = 0;
    return self;
}

/* 0x002be480 (220 B) the marks freed */
StuntObjectiveMenu *StuntObjectiveMenu_dtor(StuntObjectiveMenu *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = STUNTOBJMENU_VTABLE;
        for (i = 0; i < self->markCount; i++) {
            if (self->marks[i] != NULL)
                ScreenObject_dtor(&self->marks[i]->base, 1);
        }
        Mem_Free(self->marks, kFile, 1664);
        Mem_Free(self->markShown, kFile, 1665);
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a completed mark placed (inlined: y is evaluated before x) */
static inline void StuntMark_Place(MenuIcon *icon, float x, float y)
{
    icon->base.x = x;
    icon->base.y = y;
}

/* the floats read from a parameter block: three (a Vec3, 12 bytes) */
typedef struct StuntFloats { float x, y, z; } StuntFloats;

/* 0x002be560 (1416 B) read for the game's objective event: an objective
   line per objective (the one in play current), the stat lines its
   scores ("Score %d Points", "SubObjectiveOffset" below it); a
   "CompletedIconTexture" mark per line and score
   ("CompletedIconOffset"). NULL without "Position" */
StuntObjectiveMenu *StuntObjectiveMenu_Load(StuntObjectiveMenu *self, const char *section, s32 layout,
                                            ParameterBlock *pb)
{
    char texture[0x104];
    char text[0x104];
    StuntFloats v;
    s32 step[2];
    s32 i;
    s32 objLine;
    s32 n;

    objLine = 0;
    self->event = GAME()->event;
    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", &v.x, 2))
        return NULL;
    Menu_Init(&self->base, layout, (s32)v.x, (s32)v.y);
    MENU_CALL(self, MENU_SLOT_READ, void (*)(StuntObjectiveMenu *, ParameterBlock *))(self, pb);
    n = 0;
    for (i = 0; i < self->base.itemCount; i++) {
        MenuItem *item;

        item = self->base.items[i];
        if (item->type != MIT_OBJECTIVE)
            continue;
        if (n < OBJ_COUNT(self->event)) {
            self->objectives[self->objectiveCount++] = item;
            *(s16 *)&item->field_48 = (s16)n;
            self->base.items[i]->valuePtr = &item->field_48;
            MENUITEM_CALL(self->base.items[i], MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(
                self->base.items[i], 0);
            if (OBJ_KIND(OBJ_LIST(self->event)[n]) == 1) {
                self->current = n;
                objLine = i;
            }
            self->markCount++;
        } else {
            BIT_OF(item->flags, 0, 0) = 0;
        }
        n++;
    }
    if (!(ParameterBlock_GetFloats(pb, "SubObjectiveOffset", &v.x, 2))) {
        step[0] = 0x1e;
        step[1] = 0x19;
    } else {
        FTOI_STORE_S(step[0], v.x);
        FTOI_STORE_S(step[1], v.y);
    }
    if (self->current >= 0) {
        u8 *obj;

        obj = OBJ_LIST(self->event)[self->current];
        for (n = 0; n < self->base.statCount; n++) {
            if (!(n < OBJ_SCORE_COUNT(obj)))
                break;
            snprintf(text, 0x104, "Score %d Points", FTOI_N(OBJ_SCORES(obj)[n]));
            STEXT_CALL(self->base.stats[n]->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
                self->base.stats[n]->text, text);
            self->base.stats[n]->offsetX = (float)step[0] + self->base.items[objLine]->offsetX;
            self->base.stats[n]->offsetY = self->base.items[objLine]->offsetY + (float)(step[1] * (n + 1));
            MenuValueText_Place(self->base.stats[n], self->base.x, self->base.y);
            STEXT_CALL(self->base.stats[n]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                self->base.stats[n]->text, self->base.unselColor);
            STEXT_CALL(self->base.stats[n]->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
                self->base.stats[n]->text, (s16)self->base.unselAlpha);
            self->markCount++;
        }
    }
    self->marks = (MenuIcon **)Mem_Calloc(self->markCount, 4, kFile, 1753);
    self->markShown = (s32 *)Mem_Calloc(self->markCount, 4, kFile, 1754);
    ParameterBlock_GetText(pb, "CompletedIconTexture", texture, 0x104);
    ParameterBlock_GetFloats(pb, "CompletedIconOffset", &v.x, 2);
    for (i = 0; i < self->markCount; i++) {
        MenuIcon *icon;
        void *p;

        p = Mem_New(0x50, kFile, 1766);
        if (p != NULL)
            p = (__typeof__(p))MenuIcon_ctor((MenuIcon *)p);
        self->marks[i] = (__typeof__(self->marks[i]))p;
        ScreenObject_Setup(&self->marks[i]->base, texture, 0.0f, 0.0f, 0);
        if (i < self->objectiveCount)
            StuntMark_Place(self->marks[i],
                            self->objectives[i]->offsetX + (float)self->base.x + (float)FTOI_N(v.x),
                            self->objectives[i]->offsetY + (float)self->base.y + (float)FTOI_N(v.y));
        else
            StuntMark_Place(self->marks[i],
                            self->base.stats[i - self->objectiveCount]->offsetX + (float)self->base.x +
                                (float)FTOI_N(v.x),
                            self->base.stats[i - self->objectiveCount]->offsetY + (float)self->base.y +
                                (float)FTOI_N(v.y));
    }
    Menu_ListSelectables(&self->base);
    return self;
}

/* 0x002beaf0 (404 B) vtable slot 14 */
int StuntObjectiveMenu_PrepareGeom(StuntObjectiveMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* 0x002bec90 (372 B) vtable slot 12: a restart asked for once the event's
   overlays allow; online the selection shared (the host's byte: low the
   selection, high the previous, 0x80 a select to replay); then the
   menu's */
int StuntObjectiveMenu_Tick(StuntObjectiveMenu *self, float dt)
{
    Menu *m = &self->base;
    MenuItem *item;
    s32 b;

    if (self->restartPending != 0 &&
        *(s32 *)((u8 *)((QuadzillaEvent *)self->event)->overlays + 0x13c) == 0) {
        GO_CALL(self->event, EVENT_SLOT_RESTART, void (*)(GameObject *))(self->event);
        self->restartPending = 0;
        MENU_CALL(self, MENU_SLOT_HIDE, void (*)(StuntObjectiveMenu *))(self);
    }
    if (SETTINGS()->network) {
        if (SETTINGS()->local.host != 0) {
            if (!(NET_MENU_SEL(GAME()->network) & 0x80)) {
                NET_MENU_SEL(GAME()->network) = (u8)(m->sel + m->prevSel * 0x10);
            }
        } else {
            b = NET_MENU_SEL(GAME()->network);
            if (b & 0x80) {
                RENDERER_SYNC();
                RENDERER_WAIT();
                item = m->selectables[m->sel];
                MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(
                    item, MENUKEY_SELECT, NULL);
                NET_MENU_SEL(GAME()->network) = 0;
            } else {
                m->sel = b & 0xf;
                m->prevSel = NET_MENU_SEL(GAME()->network) / 16;
            }
        }
    }
    return Menu_Tick(m, dt);
}

/* 0x002bee10 (928 B) vtable slot 23: its player's keys (online only the
   host's, a guest only start): up / down move the selection, right,
   left, select (online sent) and start go to the selection */
int StuntObjectiveMenu_KeyDown(StuntObjectiveMenu *self, struct ControlEvent *ev, s32 a2)
{
    Menu *m = &self->base;
    MenuItem *item;

    if (ev->device != m->player)
        return 1;
    if (SETTINGS()->network && SETTINGS()->local.host == 0) {
        if (MAPPED(MENUKEY_START, ev)) {
            RENDERER_SYNC();
            RENDERER_WAIT();
            item = m->selectables[m->sel];
            MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(
                item, MENUKEY_START, ev);
        }
        Menu_KeyDown(m, ev, a2);
    } else {
        if (MAPPED(MENUKEY_UP, ev)) {
            if (1 < m->selCount) {
                m->prevSel = m->sel;
                m->sel--;
                if (m->sel < 0)
                    m->sel = m->selCount - 1;
                MENU_SOUND(1);
            }
        } else if (MAPPED(MENUKEY_DOWN, ev)) {
            if (1 < m->selCount) {
                m->prevSel = m->sel;
                m->sel = (m->sel + 1) % m->selCount;
                MENU_SOUND(1);
            }
        } else if (MAPPED(MENUKEY_RIGHT, ev)) {
            item = m->selectables[m->sel];
            MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 1, ev);
        } else if (MAPPED(MENUKEY_LEFT, ev)) {
            item = m->selectables[m->sel];
            MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 0, ev);
        } else if (MAPPED(MENUKEY_SELECT, ev)) {
            if (SETTINGS()->local.host != 0)
                NET_MENU_SEL(GAME()->network) |= 0x80;
            RENDERER_SYNC();
            RENDERER_WAIT();
            item = m->selectables[m->sel];
            MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 4, ev);
        } else if (MAPPED(MENUKEY_START, ev)) {
            RENDERER_SYNC();
            RENDERER_WAIT();
            item = m->selectables[m->sel];
            MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(
                item, MENUKEY_START, ev);
        }
        Menu_KeyDown(m, ev, a2);
    }
    return 1;
}

/* 0x002bf1b0 (492 B) vtable slot 28: the marks of the objectives done
   (and, one player, of the current one's scores reached); the selection
   on the current objective; shown; the race status held (a menu up); the
   values refreshed */
void StuntObjectiveMenu_Show(StuntObjectiveMenu *self, Menu *parent, s32 player)
{
    Menu *m = &self->base;
    s32 i;
    u8 *cur;
    s32 last;

    m->sel = 0;
    self->keepRacers = 0;
    QuadzillaOverlayManager_Clear(((QuadzillaEvent *)self->event)->overlays);
    cur = NULL;
    if (self->current >= 0)
        cur = OBJ_LIST(self->event)[self->current];
    for (i = 0; i < self->markCount; i++) {
        last = self->objectiveCount - 1;
        if (i < last)
            self->markShown[i] = OBJ_DONE(OBJ_LIST(self->event)[*(s16 *)&self->objectives[i]->field_48]);
        else if (i == last)
            self->markShown[i] = 0;
        else if (cur != NULL)
            if (SETTINGS()->players == 1)
                self->markShown[i] = (OBJ_SCORES_DONE(cur) > i - self->objectiveCount) ? 1 : 0;
            else
                self->markShown[i] = 0;
    }
    for (i = 0; i < m->selCount; i++) {
        if (OBJ_LIST(self->event)[*(s16 *)&m->selectables[i]->field_48] == OBJ_CURRENT(self->event)) {
            m->sel = i;
            break;
        }
    }
    Menu_Show(m, parent, player);
    RS_S32(EVENT()->iface.status, RS_FLAGS) |= 8;          /* held: a menu up */
    MENU_CALL(m, MENU_SLOT_REFRESH, void (*)(Menu *))(m);
}

/* 0x002bf3a0 (168 B) vtable slot 16: the marks shown (the last view,
   not blocked); then the menu's */
int StuntObjectiveMenu_Render3D(StuntObjectiveMenu *self)
{
    s32 i;

    if (self->base.blocked == 0 && GAME()->base.base.view == GAME()->base.base.cameraCount - 1) {
        for (i = 0; i < self->markCount; i++) {
            if (self->markShown[i] != 0)
                ScreenObject_Draw(&self->marks[i]->base);
        }
    }
    return Menu_Render3D(&self->base);
}

/* 0x002bf450 (96 B) vtable slot 29: its tree off; unless kept off the
   racers on and the event restarted */
void StuntObjectiveMenu_Hide(StuntObjectiveMenu *self)
{
    self->base.prevSel = self->base.sel;
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(StuntObjectiveMenu *))(self);
    if (self->keepRacers == 0) {
        QuadzillaRacers_ActivateAll(((QuadzillaEvent *)self->event)->racers);
        GO_CALL(self->event, EVENT_SLOT_RESTART, void (*)(GameObject *))(self->event);
    }
}

/* ---- OverlayMenu (vtable 0x45de70) ---- */

#define OVERLAYMENU_VTABLE      (QuadzillaOverlayMenu_vtable)

/* 0x002bf4b0 (92 B) */
OverlaySelector *OverlaySelector_ctor(OverlaySelector *volatile self)
{
    ContainerList_Int_ctor(&self->objects);
    ContainerList_MenuOverlay_ctor(&self->overlays);
    ContainerList_Int_Init(&self->objects, 1, 0x10);
    ContainerList_MenuOverlay_Init(&self->overlays, 1, 0x10);
    self->kind = 0;
    return self;
}

/* 0x002bf510 (112 B) */
OverlaySelector *OverlaySelector_dtor(OverlaySelector *self, short flag)
{
    if (self != NULL) {
        if (&self->overlays != NULL)                    /* ~ContainerList (inlined) */
            Mem_FreeUntagged(self->overlays.items);
        if (self != NULL)
            Mem_FreeUntagged(self->objects.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002bf580 (56 B) */
OverlayMenu *OverlayMenu_ctor(OverlayMenu *self, s32 active)
{
    Menu_ctor(&self->base, active);
    self->base.base.vptr = OVERLAYMENU_VTABLE;
    self->selectors = NULL;
    return self;
}

/* 0x002bf5c0 (204 B) the selectors freed */
OverlayMenu *OverlayMenu_dtor(OverlayMenu *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = OVERLAYMENU_VTABLE;
        if (self->selectors != NULL) {
            for (i = 0; i < self->base.itemCount; i++) {
                if (self->selectors[i] != NULL)
                    OverlaySelector_dtor(self->selectors[i], 1);
            }
            Mem_Delete(self->selectors);
        }
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002bf690 (244 B) read (a selector per line); the values shown. NULL
   without "Position" */
OverlayMenu *OverlayMenu_Load(OverlayMenu *self, const char *section, s32 layout, ParameterBlock *pb)
{
    float v[2];
    s32 n;

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", v, 2))
        return NULL;
    ParameterBlock_GetInt(pb, "NumText", 0, &n);
    if (n != 0)
        self->selectors = (OverlaySelector **)Mem_Calloc(n, 4, kFile, 2058);
    Menu_Init(&self->base, layout, (s32)v[0], (s32)v[1]);
    MENU_CALL(self, MENU_SLOT_READ, void (*)(OverlayMenu *, ParameterBlock *))(self, pb);
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(OverlayMenu *))(self);
    return self;
}

/* 0x002bf790 (404 B) vtable slot 14 */
int OverlayMenu_PrepareGeom(OverlayMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* 0x002bf930 (8 B) vtable slot 12 (the menu's) */
int OverlayMenu_Tick(OverlayMenu *self, float dt)
{
    return Menu_Tick(&self->base, dt);
}

/* back to the parent (its keys again; back: from its top, the select
   replayed) or the menus closed; the sound, hidden (inlined twice) */
static inline void OverlayMenu_Leave(OverlayMenu *self, struct ControlEvent *ev, s32 back)
{
    Menu *m = &self->base;
    MenuItem *item;
    QuadzillaEvent *e;

    if (m->parent != NULL) {
        m->parent->blocked = 0;
        MENU_CALL(m->parent, MENU_SLOT_REFRESH, void (*)(Menu *))(m->parent);
        if (back) {
            m->parent->sel = 0;
            m->parent->prevSel = 0;
            item = m->parent->selectables[m->parent->sel];
            MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 4, ev);
        }
    } else {
        QuadzillaOverlayManager_Reset(EVENT()->overlays);
        e = EVENT();
        GO_CALL(e, EVENT_SLOT_MENU, void (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
            e, 0, ev->device, NULL, 0);
    }
    MENU_SOUND(2);
    MENU_CALL(m, MENU_SLOT_HIDE, void (*)(Menu *))(m);
}

/* 0x002bf940 (1024 B) vtable slot 23: unless blocked, its player's keys -
   up / down move the selection, right / left go to the selection, select
   applies it and leaves, back leaves (the parent's select replayed) */
int OverlayMenu_KeyDown(OverlayMenu *self, struct ControlEvent *ev, s32 a2)
{
    Menu *m = &self->base;
    MenuItem *item;

    if (m->blocked != 0)
        return 0;
    if (ev->device != m->player)
        return 1;
    if (MAPPED(MENUKEY_UP, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel--;
            if (m->sel < 0)
                m->sel = m->selCount - 1;
            MENU_SOUND(1);
        }
    } else if (MAPPED(MENUKEY_DOWN, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel = (m->sel + 1) % m->selCount;
            MENU_SOUND(1);
        }
    } else if (MAPPED(MENUKEY_RIGHT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 1, ev);
    } else if (MAPPED(MENUKEY_LEFT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(item, 0, ev);
    } else if (MAPPED(MENUKEY_SELECT, ev)) {
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, void (*)(MenuItem *, s32, ControlEvent *))(
            item, MENUKEY_APPLY, ev);
        OverlayMenu_Leave(self, ev, 0);
    } else if (MAPPED(MENUKEY_BACK, ev)) {
        RENDERER_SYNC();
        RENDERER_WAIT();
        OverlayMenu_Leave(self, ev, 1);
    }
    Menu_KeyDown(m, ev, a2);
    return 1;
}

/* 0x002bfd40 (160 B) vtable slot 28: from the top; the music paused;
   shown, the values refreshed */
void OverlayMenu_Show(OverlayMenu *self, Menu *parent, s32 player)
{
    Menu *m = &self->base;

    m->sel = 0;
    m->field_100 = 0;
    GROUP_PAUSE(GAME()->musicGroup, 1, 0);
    PSXMusic_PauseHard(GAME()->jukebox->music, 1);
    m->pausing = 1;
    Menu_Show(m, parent, player);
    MENU_CALL(m, MENU_SLOT_REFRESH, void (*)(Menu *))(m);
}

/* 0x002bfde0 (24 B) vtable slot 29 */
void OverlayMenu_Hide(OverlayMenu *self)
{
    self->base.prevSel = self->base.sel;
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(OverlayMenu *))(self);
}

/* 0x002bfe00 (1104 B) vtable slot 34: the menu's; for each overlay or
   position selector line a selector - its kind from the text's first
   three letters, "Selector%dNumOverlayObjects" objects
   ("Selector%dOverlayObject%d"), handed to the "Text%dSendUpdateTo" line
   (+8) and to its own (+0x48); then the selectors updated */
void OverlayMenu_Read(OverlayMenu *self, ParameterBlock *pb)
{
    char key[0x108];
    MenuItem *item;
    void *p;
    s32 count;
    s32 obj;
    s32 i;
    s32 j;

    Menu_Read(&self->base, pb);
    for (i = 0; i < self->base.itemCount; i++) {
        item = self->base.items[i];
        if (item->type != MIT_OVERLAY && item->type != MIT_POSITION_OVERLAY)
            continue;
        p = Mem_New(0x2c, kFile, 2228);
        if (p != NULL)
            p = (__typeof__(p))OverlaySelector_ctor((OverlaySelector *)p);
        self->selectors[i] = (__typeof__(self->selectors[i]))p;
        if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Tim", 3) == 0) {
            self->selectors[i]->kind = OVSEL_TIME;
        } else if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Lap", 3) == 0) {
            self->selectors[i]->kind = OVSEL_LAP;
        } else if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Score", 3) == 0) {
            self->selectors[i]->kind = OVSEL_SCORE;
        } else if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Pos", 3) == 0) {
            self->selectors[i]->kind = OVSEL_POSITION;
        } else if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Inf", 3) == 0) {
            self->selectors[i]->kind = OVSEL_INFO;
        } else if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Spe", 3) == 0) {
            self->selectors[i]->kind = OVSEL_SPEED;
        } else if (strncmp(STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_GET_TEXT,
                              const char *(*)(ScreenText *))(self->base.items[i]->text), "Rad", 3) == 0) {
            self->selectors[i]->kind = OVSEL_RADAR;
        }
        snprintf(key, 0x104, "Selector%dNumOverlayObjects", i + 1);
        ParameterBlock_ReadInt(pb, key, &count);
        for (j = 0; j < count; j++) {
            snprintf(key, 0x104, "Selector%dOverlayObject%d", i + 1, j + 1);
            ParameterBlock_ReadInt(pb, key, &obj);
            ContainerList_Int_Add(&self->selectors[i]->objects, obj - 1);
        }
        snprintf(key, 0x104, "Text%dSendUpdateTo", i + 1);
        ParameterBlock_ReadInt(pb, key, &obj);
        *(OverlaySelector **)((u8 *)self->base.items[obj - 1] + 8) = self->selectors[i];
        item = self->base.items[i];
        if (item->type == MIT_OVERLAY)
            item->field_48 = (s32)self->selectors[i];
        else
            item->field_48 = (s32)self->selectors[i];
    }
    OverlayMenu_UpdateSelectors(self);
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(OverlayMenu *))(self);
}

/* 0x002c0250 (1028 B) each selector's overlays found again: the overlay
   manager's objects of its kinds - shown as the settings' overlay bits
   say (positions: the player's own, all, or none, from the two position
   bits) - and its line selectable only with some found; the selectables
   listed again */
void OverlayMenu_UpdateSelectors(OverlayMenu *self)
{
    OverlaySelector *sel;
    MenuItem *line;
    u8 *obj;
    u8 bits;
    s32 kind;
    s32 show;
    s32 j;
    s32 i;
    s32 g;
    s32 k;
    u8 *ov;

    ov = (u8 *)EVENT()->overlays;
    for (i = 0; i < self->base.itemCount; i++) {
        sel = self->selectors[i];
        if (sel == NULL)
            continue;
        ContainerList_MenuOverlay_Clear(&sel->overlays);
        switch (self->selectors[i]->kind) {
        case 0:
            show = 1;
            break;
        case OVSEL_POSITION:
            /* the position mode: 1 the player's own, 2 all, 0 none */
            bits = SETTINGS()->field_1a15;
            if (bits & 8) {
                if (*(s32 *)(ov + 0x84) != 0)
                    *(s32 *)(ov + 0x128) = 1;
                else if (*(s32 *)(ov + 0x12c) != 0)
                    *(s32 *)(ov + 0x128) = 2;
                else
                    *(s32 *)(ov + 0x128) = 0;
            } else if (bits & 0x10) {
                if (*(s32 *)(ov + 0x12c) != 0)
                    *(s32 *)(ov + 0x128) = 2;
                else if (*(s32 *)(ov + 0x84) != 0)
                    *(s32 *)(ov + 0x128) = 1;
                else
                    *(s32 *)(ov + 0x128) = 0;
            } else {
                *(s32 *)(ov + 0x128) = 0;
            }
            break;
        default:
            show = ((SETTINGS()->field_1a15 & self->selectors[i]->kind) != 0) ? 1 : 0;
            break;
        }
        for (j = 0; j < self->selectors[i]->objects.count; j++) {
            kind = ContainerList_Int_Get(&self->selectors[i]->objects, j);
            for (g = 0; g < *(s32 *)(*(u8 **)(ov + 0x138) + 4); g++) {
                obj = **(u8 ***)(*(u8 **)(ov + 0x34) + g * 4);
                if (obj != NULL && *(s32 *)(obj + 0x48) == kind) {
                    for (k = 0; k < (*(s32 **)(*(u8 **)(ov + 0x138) + 8))[g]; k++) {
                        obj = (*(u8 ****)(ov + 0x34))[g][k];
                        if (obj == NULL)
                            continue;
                        if (self->selectors[i]->kind == OVSEL_POSITION) {
                            if (obj == *(u8 **)(ov + 0x84))
                                BIT_OF(obj[0x4c], 0, 0) = (*(s32 *)(ov + 0x128) == 1) ? 1 : 0;
                            else
                                BIT_OF(obj[0x4c], 0, 0) = (*(s32 *)(ov + 0x128) == 2) ? 1 : 0;
                        } else {
                            BIT_OF(obj[0x4c], 0, 0) = show;
                        }
                        ContainerList_MenuOverlay_Add(&self->selectors[i]->overlays, obj);
                    }
                }
                if (self->selectors[i]->overlays.count != 0) {
                    line = self->base.items[i];
                    BIT_OF(line->flags, 0, 0) = 1;
                    STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_SET_ALPHA,
                               void (*)(ScreenText *, s16))(self->base.items[i]->text,
                                                            (s16)self->base.selAlpha);
                } else {
                    line = self->base.items[i];
                    BIT_OF(line->flags, 0, 0) = 0;
                    STEXT_CALL(self->base.items[i]->text, STEXT_SLOT_SET_ALPHA,
                               void (*)(ScreenText *, s16))(self->base.items[i]->text, 0x78);
                }
            }
        }
    }
    Menu_ListSelectables(&self->base);
}

/* 0x002c0660 (40 B) qsort order: by the first word pointed at, the higher
   first */
int Menu_CompareItems(const void *a, const void *b)
{
    return (**(s32 **)a > **(s32 **)b) ? -1 : 1;
}

/* ======================================================== part B: the
   results, the memory card and the ghost menus */

#define OV_OVERLAY_MENU(o)      OVERLAYS_FIELD(o, overlayMenu)   /* the overlays' menu */
#define OV_CHAMP_RESULTS(o)     OVERLAYS_FIELD(o, champStats)   /* the championship's results */
#define OV_MEDAL(o)             OVERLAYS_FIELD(o, champResults)   /* the medal shown after them */
#define OV_CARD(o)              OVERLAYS_FIELD(o, cardMenu)   /* the MemoryCardMenu */
#define OV_OBJ_RESULTS(o)       OVERLAYS_FIELD(o, objectiveResults)  /* an objective's results */
#define OV_GHOST_LOAD(o)        OVERLAYS_FIELD(o, ghostLoad)  /* the GhostMenu (loading: before the
                                                           race, a ghost raced against) */
#define OV_GHOST_SAVE(o)        OVERLAYS_FIELD(o, ghostSave)  /* the GhostMenu (saving: a lap record
                                                           kept as a ghost) */
#define PROFILE0()              ((u8 *)SETTINGS()->profiles[0])
#define PROFILE_MEDAL(p, c, k)  (((__typeof__(((QuadzillaUIProfile *)0)->categories[0].medals[0]) *)((u8 *)(p) + OFFSET_OF(QuadzillaUIProfile, categories[0].medals[k])))[(c) * (sizeof(((QuadzillaUIProfile *)0)->categories[0]) / sizeof(__typeof__(((QuadzillaUIProfile *)0)->categories[0].medals[0])))])   /* a category's best medal
                                                                   (by class) */
#define PROFILE_CARD_SLOT(p)    (((QuadzillaUIProfile *)(p))->cardPort)            /* the card the profile is on */
#define PROFILE_CARD_INDEX(p)   (((QuadzillaUIProfile *)(p))->cardSlot)
#define PROFILE_AUTOSAVE(p)     (((QuadzillaUIProfile *)(p))->saved)
#define PROFILE_SFX(p)          (((QuadzillaUIProfile *)(p))->sfx)
#define PROFILE_MUSIC(p)        (((QuadzillaUIProfile *)(p))->music)
#define PROFILE_CAMERA_LOCK(p)  (((QuadzillaUIProfile *)(p))->cameraLock)
#define OBJ_FIRST_BIT(e)        (*(s32 *)((u8 *)(e) + 0x1c4))   /* its medal bit */
#define OBJ_MEDAL(e)            (*(u32 *)((u8 *)(e) + 0x1f0))
#define OBJC_SCORED(c)          (*(s32 *)((c) + 0x5c))
#define RACE_POINTS(e)          (((QuadzillaRaceEvent *)(e))->points)
#define PRERACE_HOLD(c)         (*(s32 *)((u8 *)(c)->preRace + 0x5c))
#define SET_TEXT(t, s)          STEXT_CALL(t, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(t, s)
#define GET_TEXT(t)             STEXT_CALL(t, STEXT_SLOT_GET_TEXT, const char *(*)(ScreenText *))(t)
#define SET_ALPHA(t, a)         STEXT_CALL(t, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(t, a)

/* the place lines' value texts (QuadzillaOverlays.cpp's, not yet curated):
   an objective's columns */
/* the profile's championships and ghosts (QuadzillaUIProfile.cpp, not yet
   curated) */
/* the card (QuadzillaMemoryCard.cpp), the hall of fame (HallOfFame.cpp), the
   objectives (QuadzillaEventObjective.cpp); not yet curated */
extern int   ControlBinding_Matches(s32 code, s32 kind, const struct ControlBinding *b,
                                    s32 modifiers);                             /* 0x00121c40 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern char  g_portNames[][4];                  /* 0x004084b0 "1", "2", "1-A" .. */

#define RACEOVERMENU_VTABLE     (QuadzillaRaceOverMenu_vtable)
#define MEMORYCARDMENU_VTABLE   (QuadzillaMemoryCardMenu_vtable)
#define GHOSTMENU_VTABLE        (QuadzillaGhostMenu_vtable)

/* 0x002c0690 (136 B) */
RaceOverMenu *RaceOverMenu_ctor(RaceOverMenu *volatile self, s32 active)
{
    Menu_ctor(&self->base, active);
    self->base.base.vptr = RACEOVERMENU_VTABLE;
    self->base.sel = 0;
    self->base.prevSel = 0;
    self->byStandings = 0;
    self->placeOf = NULL;
    self->racerOf = NULL;
    memset(self->standings, 0, sizeof(self->standings));
    self->columns = NULL;
    self->columnCount = 0;
    self->refund = 0;
    return self;
}

/* 0x002c0720 (168 B) the place lists and the columns freed */
RaceOverMenu *RaceOverMenu_dtor(RaceOverMenu *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = RACEOVERMENU_VTABLE;
        if (self->placeOf != NULL)
            Mem_Free(self->placeOf, kFile, 2396);
        if (self->racerOf != NULL)
            Mem_Free(self->racerOf, kFile, 2397);
        if (self->columns != NULL)
            __destroy_new_array(self->columns, (void *)ContainerList_MenuItem_dtor);
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c07d0 (84 B) a column's list (the columns' array dtor) */
ContainerList *ContainerList_MenuItem_dtor(ContainerList *self, short flag)
{
    if (self != NULL) {
        Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c0830 (192 B) read at "Position"; the values shown. NULL without
   it */
RaceOverMenu *RaceOverMenu_Load(RaceOverMenu *self, const char *section, s32 layout, ParameterBlock *pb)
{
    float v[4];

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", v, 2))
        return NULL;
    Menu_Init(&self->base, layout, (s32)v[0], (s32)v[1]);
    MENU_CALL(self, MENU_SLOT_READ, void (*)(RaceOverMenu *, ParameterBlock *))(self, pb);
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(RaceOverMenu *))(self);
    return self;
}

/* 0x002c08f0 (536 B) vtable slot 34: the menu's, then each line's place
   ("Text%dPlace"; past the racers hidden) and the "NumColumns" columns of
   the MIT_STATS lines ("Text%dStatColumn", from 1) */
void RaceOverMenu_Read(RaceOverMenu *self, ParameterBlock *pb)
{
    char key[0x10c];
    MenuItem *item;
    s32 place;
    s32 n;
    s32 i;
    s32 racers;

    Menu_Read(&self->base, pb);
    racers = QuadzillaSettings_RacerCount(SETTINGS());
    self->placeOf = (s32 *)Mem_Calloc(self->base.itemCount, 4, kFile, 2442);
    self->racerOf = (s32 *)Mem_Calloc(self->base.itemCount, 4, kFile, 2443);
    ParameterBlock_GetInt(pb, "NumColumns", 0, &self->columnCount);
    for (i = 0; i < self->base.itemCount; i++) {
        snprintf(key, 0x104, "Text%dPlace", i + 1);
        if (ParameterBlock_GetInt(pb, key, 0, &place) && racers < place)
            self->base.itemShown[i] = 0;
        self->placeOf[i] = place;
    }
    n = self->columnCount;
    if (n == 0)
        return;
    self->columns = (ContainerList *)__construct_new_array(
        Mem_Alloc(n * 0x14 + 0x10, kFile, 2458), (void *)ContainerList_MenuItem_ctor,
        (void *)ContainerList_MenuItem_dtor, 0x14, n);
    for (i = 0; i < self->columnCount; i++)
        ContainerList_MenuItem_Init(&self->columns[i], 1, 0x10);
    for (i = 0; i < self->base.itemCount; i++) {
        item = self->base.items[i];
        if (item->type == MIT_STATS)
            ContainerList_MenuItem_Add(&self->columns[item->field_48 - 1], item);
    }
}

/* 0x002c0b10 (180 B) vtable slot 35: the menu's; the place lines past the
   racers (online the race's) hidden again */
void RaceOverMenu_ShowHidden(RaceOverMenu *self, s32 on)
{
    s32 racers;
    s32 i;

    if (!SETTINGS()->network)
        racers = QuadzillaSettings_RacerCount(SETTINGS());
    else
        racers = EVENT()->iface.status->racerCount;
    Menu_ShowHidden(&self->base, on);
    for (i = 0; i < self->base.itemCount; i++) {
        if (racers < self->placeOf[i])
            self->base.itemShown[i] = 0;
    }
}

/* 0x002c0bd0 (404 B) vtable slot 14 */
int RaceOverMenu_PrepareGeom(RaceOverMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* 0x002c0d70 (8 B) vtable slot 12 (the menu's) */
int RaceOverMenu_Tick(RaceOverMenu *self, float dt)
{
    return Menu_Tick(&self->base, dt);
}

/* 0x002c0d80 (928 B) vtable slot 23: unless blocked, the first pad's keys -
   up / down move the selection, the others go to it (select after the
   renderer's frame); back with refund set leaves (the hall of fame's
   prompt unchained, the points taken back, the menus closed) */
int RaceOverMenu_KeyDown(RaceOverMenu *self, struct ControlEvent *ev, s32 a2)
{
    Menu *m = &self->base;
    MenuItem *item;
    QuadzillaSettings *s;

    if (m->blocked != 0)
        return 0;
    if (ev->device != 0)
        return 1;
#define TO_SEL(key) (item = m->selectables[m->sel], \
                     MENUITEM_CALL(item, MENUITEM_SLOT_KEY, int (*)(MenuItem *, s32, ControlEvent *))( \
                         item, key, ev))
    if (MAPPED(MENUKEY_UP, ev)) {
        if (m->selCount > 1) {
            m->prevSel = m->sel;
            m->sel--;
            if (m->sel < 0)
                m->sel = m->selCount - 1;
            MENU_SOUND(1);
        }
    } else if (MAPPED(MENUKEY_DOWN, ev)) {
        if (m->selCount > 1) {
            m->prevSel = m->sel;
            m->sel = (m->sel + 1) % m->selCount;
            MENU_SOUND(1);
        }
    } else if (MAPPED(MENUKEY_RIGHT, ev)) {
        TO_SEL(MENUKEY_RIGHT);
    } else if (MAPPED(MENUKEY_LEFT, ev)) {
        TO_SEL(MENUKEY_LEFT);
    } else if (MAPPED(MENUKEY_SELECT, ev)) {
        RENDERER_SYNC();
        RENDERER_WAIT();
        TO_SEL(MENUKEY_SELECT);
    } else if (MAPPED(0x20, ev)) {
        TO_SEL(0x20);
    } else if (MAPPED(MENUKEY_APPLY, ev)) {
        TO_SEL(MENUKEY_APPLY);
    } else if (ControlBinding_Matches(1, 2, (const struct ControlBinding *)ev, 0x80000000) &&
               self->refund != 0) {
        Menu_Unlink((Menu *)OV_FAME(EVENT()->overlays));
        if (SETTINGS()->keepResults)
            Profile_AddPoints(SETTINGS()->profiles[0], -EVENT()->earned, SETTINGS()->quads[0]);
        Menu_ExitCallback(ev, m);
        MENU_SOUND(2);
    }
#undef TO_SEL
    Menu_KeyDown(m, ev, a2);
    return 1;
}

/* an objective's column: its two label lines' texts, its value lines' text
   function (inlined) */
#define RACEOVER_COLUMN(column, top, bottom, value)       \
    do {                                                  \
        item = ContainerList_MenuItem_Get(column, 0);     \
        SET_TEXT(item->text, top);                        \
        item = ContainerList_MenuItem_Get(column, 1);     \
        SET_TEXT(item->text, bottom);                     \
        for (i = 0; i < (column)->count; i++) {           \
            item = ContainerList_MenuItem_Get(column, i); \
            if (*(s32 *)((u8 *)item + 0x4c) == 0)         \
                item->valueFn = value;                    \
        }                                                 \
    } while (0)

/* 0x002c1120 (2864 B) vtable slot 28: the results. An objective: its medal
   (this or a better one won, the medal menu next) and its columns labelled
   by its kind; a championship: this race's points added, its medal, the
   standings sorted. Then the menu's; each place line its racer (the
   race's or the standings'); online restart off */
void RaceOverMenu_Show(RaceOverMenu *self, Menu *parent, s32 player)
{
    s32 i;
    s32 best;
    MenuItem *item;
    GameObject *ov;
    QuadzillaSettings *s;
    ContainerList order;

    ContainerList_Place_ctor(&order);
    ov = EVENT()->overlays;
    QuadzillaOverlayManager_Clear(ov);
    if (SETTINGS()->keepResults && SETTINGS()->eventType != EVENT_OBJECTIVE) {
        ContainerList_Place_Init(&order, 5, 0x10);
        if (SETTINGS()->field_36e && (GameObject *)self == OV_CHAMP_RESULTS(ov)) {
            s32 cbest;
            u8 cmedal;

            if (SETTINGS()->champClass == 1)
                cbest = PROFILE_MEDAL((u8 *)SETTINGS()->profiles[0], SETTINGS()->category, 0);
            else
                cbest = PROFILE_MEDAL((u8 *)SETTINGS()->profiles[0], SETTINGS()->category, 1);
            Profile_AddChampPoints(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass,
                                   RACE_POINTS(EVENT()));
            s = SETTINGS();
            cmedal = Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
            if (cmedal != 0 && cmedal != 8) {
                s = SETTINGS();
                Profile_AwardMedal(s->profiles[0], cmedal, s->category, s->champClass);
                if (cmedal < cbest || cbest == 0)
                    SETTINGS()->field_1a0c[4] = (u8)(cmedal + 10);
                else
                    SETTINGS()->field_1a0c[4] = cmedal;
            }
        }
        for (i = 0; i < 5; i++) {
            u8 *pts;

            s = SETTINGS();
            if (s->field_36e) {
                self->standings[i].points = (Profile_ChampPoints(s->profiles[0], s->category, s->champClass))[i];
            } else {
                self->standings[i].points = RACE_POINTS(EVENT())[i] + (Profile_ChampPoints(s->profiles[0], s->category, s->champClass))[i];
            }
            self->standings[i].racer = i;
            ContainerList_Place_Add(&order, &self->standings[i]);
        }
        ContainerList_Place_Sort(&order, Menu_CompareItems);
    } else if (self->columnCount != 0) {
        switch (SETTINGS()->eventType) {
        case EVENT_OBJECTIVE: {
            s32 kind;
            s32 found;
            u8 *e;
            s32 medal;

            e = (u8 *)(EVENT());
            found = 0;
            if (SETTINGS()->keepResults && OBJC_SCORED((*(u8 **)(e + 0x1cc))) != 0 &&
                (GameObject *)self == OV_OBJ_RESULTS(ov)) {
                u8 *ctl;

                {
                    u32 bit = 1;

                    bit <<= *(s32 *)(e + 0x1c4);
                    best = PROFILE_MEDAL((u8 *)SETTINGS()->profiles[0], SETTINGS()->category, 0);
                    medal = Profile_ObjectiveMedal(SETTINGS()->profiles[0], SETTINGS()->category, bit);
                }
                ctl = (*(u8 **)(e + 0x1cc));
                if (OBJ_KIND(ctl) == 1) {
                    for (i = 1; i < OBJ_SCORES_DONE(ctl); i++)
                    {
                        u32 bit = 1;

                        bit <<= *(s32 *)(e + 0x1c4) + i;
                        medal |= Profile_ObjectiveMedal(SETTINGS()->profiles[0], SETTINGS()->category, bit);
                    }
                }
                if (medal != 0 && medal != 8) {
                    (*(u32 *)(e + 0x1f0)) = medal;
                    Menu_InsertNext(&self->base, (Menu *)OV_MEDAL(ov));
                    self->nextPage = 0x36;
                    if (medal < best || best == 0)
                        SETTINGS()->field_1a0c[4] = (u8)(medal + 10);
                    else
                        SETTINGS()->field_1a0c[4] = (u8)medal;
                    found = 1;
                }
            }
            if (!found && SETTINGS()->keepResults)
                Menu_Unlink((Menu *)OV_MEDAL(ov));
            kind = OBJ_KIND(OBJ_CURRENT(EVENT()));
            switch (kind) {
            case 0:
                RACEOVER_COLUMN(&self->columns[0], "Targets", "Collected", QuadzillaUI_ObjTargets);
                RACEOVER_COLUMN(&self->columns[1], "Stunt", "Score", QuadzillaUI_ObjScore);
                RACEOVER_COLUMN(&self->columns[2], "Profile", "Points", QuadzillaUI_ObjPoints);
                break;
            case 1:
                RACEOVER_COLUMN(&self->columns[0], "Stunt", "Score", QuadzillaUI_ObjScore);
                RACEOVER_COLUMN(&self->columns[1], "Profile", "Points", QuadzillaUI_ObjPoints);
                item = ContainerList_MenuItem_Get(&self->columns[2], 0);
                SET_TEXT(item->text, "");
                item = ContainerList_MenuItem_Get(&self->columns[2], 1);
                SET_TEXT(item->text, "");
                for (i = 0; i < self->columns[2].count; i++) {
                    item = ContainerList_MenuItem_Get(&self->columns[2], i);
                    if (*(s32 *)((u8 *)item + 0x4c) == 0) {
                        item->valueFn = NULL;
                        SET_TEXT(item->text, "");
                    }
                }
                break;
            case 2:
                RACEOVER_COLUMN(&self->columns[0], "Combos", "Made", QuadzillaUI_ObjCombos);
                RACEOVER_COLUMN(&self->columns[1], "Stunt", "Score", QuadzillaUI_ObjScore);
                RACEOVER_COLUMN(&self->columns[2], "Profile", "Points", QuadzillaUI_ObjPoints);
                break;
            }
            break;
        }
        }
    }
    Menu_Show(&self->base, parent, player);
    for (i = 0; i < self->base.itemCount; i++) {
        s32 place;
        RaceRecord *rec;

        place = self->placeOf[i];
        if (place == 0)
            continue;
        if (self->byStandings != 0 && SETTINGS()->eventType != EVENT_OBJECTIVE) {
            self->base.items[i]->value = ContainerList_Place_Get(&order, place - 1)->racer;
            self->base.items[i]->valuePtr = &self->base.items[i]->value;
            continue;
        }
        rec = RaceStatus_Find(EVENT()->iface.status, 1, place);
        if (rec != NULL) {
            self->racerOf[i] = rec->index;
            self->base.items[i]->valuePtr = &self->racerOf[i];
        } else {
            self->base.items[i]->valuePtr = NULL;
        }
    }
    if (SETTINGS()->network) {
        for (i = 0; i < self->base.itemCount; i++) {
            item = self->base.items[i];
            if (item->type == MIT_RESTART_EVENT) {
                MENUITEM_CALL(item, MENUITEM_SLOT_UNSELECT, void (*)(MenuItem *))(item);
                BIT_OF(self->base.items[i]->flags, 0, 0) = 0;
                SET_ALPHA(self->base.items[i]->text, 0x78);
            }
        }
        Menu_ListSelectables(&self->base);
    }
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(RaceOverMenu *))(self);
    Mem_FreeUntagged(order.items);
}

/* 0x002c1c50 (24 B) vtable slot 29: the selection kept; the tree off */
void RaceOverMenu_Hide(RaceOverMenu *self)
{
    self->base.prevSel = self->base.sel;
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(RaceOverMenu *))(self);
}

/* 0x002c1c70 (100 B) */
MemoryCardMenu *MemoryCardMenu_ctor(MemoryCardMenu *self, s32 active)
{
    Menu_ctor(&self->base, active);
    self->base.base.vptr = MEMORYCARDMENU_VTABLE;
    self->delay = 0;
    self->field_138 = 0;
    self->state = 1;
    self->op = 1;
    self->xIcon = -1;
    self->circleIcon = -1;
    self->noItem = -1;
    self->yesItem = -1;
    self->okItem = -1;
    self->arg = 0;
    return self;
}

/* 0x002c1ce0 (96 B) */
MemoryCardMenu *MemoryCardMenu_dtor(MemoryCardMenu *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = MEMORYCARDMENU_VTABLE;
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c1d40 (308 B) read at "Position" (the message from the "Line1"
   line, the answers found); the values shown. NULL without it */
MemoryCardMenu *MemoryCardMenu_Load(MemoryCardMenu *self, const char *section, s32 layout,
                                    ParameterBlock *pb)
{
    float v[4];
    MenuItem *item;
    s32 i;

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", v, 2))
        return NULL;
    Menu_Init(&self->base, layout, (s32)v[0], (s32)v[1]);
    Menu_Read(&self->base, pb);
    for (i = 0; i < self->base.itemCount; i++) {
        item = self->base.items[i];
        if (item->type == MIT_TEXT && strncmp(GET_TEXT(item->text), "Line1", 5) == 0)
            self->firstLine = i;
    }
    MemoryCardMenu_FindLines(self);
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
    return self;
}

/* 0x002c1e80 (404 B) vtable slot 14 */
int MemoryCardMenu_PrepareGeom(MemoryCardMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* the message's line n (from "Line1") shown with text (inlined) */
static inline void MemoryCardMenu_Line(MemoryCardMenu *self, s32 n, const char *text)
{
    self->base.itemShown[self->firstLine + n] = 1;
    SET_TEXT(self->base.items[self->firstLine + n]->text, text);
}

/* the profile's card slot's name in fmt (inlined) */
static inline void MemoryCardMenu_SlotText(char *out, const char *fmt)
{
    QuadzillaSettings *s = SETTINGS();

    snprintf(out, 0x40, fmt,
             g_portNames[QuadzillaSettings_PadIndex(s, PROFILE_CARD_SLOT((u8 *)s->profiles[0]))]);
}

/* 0x002c2020 (1176 B) vtable slot 12: once the delay is over, the
   operation asked runs - the autosave (the progress and the hall of fame),
   a ghost saved (this lap's replay with the hall of fame and the progress),
   the enduro's course saved, a ghost loaded (into the racers' replay), the
   card formatted - and its result shown; the menu's */
int MemoryCardMenu_Tick(MemoryCardMenu *self, float dt)
{
    static RacerReplay *s_unused;               /* (the replay is on the stack) */
    struct {
        RacerReplay head;
        s8 more[0x50010 - 4];
    } replay;
    QuadzillaSettings *s;
    QuadzillaEvent *e;
    u8 *profile;
    s32 r1;
    s32 r2;
    s32 len;

    (void)s_unused;
    if (self->state == MCM_AUTOSAVE && self->delay == 0) {
        s = SETTINGS();
        profile = (u8 *)s->profiles[0];
        r1 = QuadzillaSettings_CardSaveProfile(s, PROFILE_CARD_SLOT(profile), PROFILE_CARD_INDEX(profile));
        s = SETTINGS();
        profile = (u8 *)s->profiles[0];
        r2 = QuadzillaSettings_CardSaveHallOfFame(s, PROFILE_CARD_SLOT(profile),
                                                  PROFILE_CARD_INDEX(profile));
        if (r1 == 0 && r2 == 0)
            MemoryCardMenu_SaveResult(self, 0);
        else if (r1 == 0xc || r2 == 0xc)
            MemoryCardMenu_SaveResult(self, 0xc);
        else if (r1 == 1 || r2 == 1)
            MemoryCardMenu_SaveResult(self, 1);
        else if (r1 == 4 || r2 == 4)
            MemoryCardMenu_SaveResult(self, 4);
        else
            MemoryCardMenu_SaveResult(self, 9);
        MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
    } else if (self->state == MCM_SAVE && self->delay == 0) {
        replay.head.lapTime = REC_LAP_TIME(RACERS_GHOSTS(EVENT()->racers)[0]->base.base.driver);
        s = SETTINGS();
        *(u8 *)&replay.head.field_0 = Ghost_Encode(s->trackIndex, s->category);
        SimpleVCR_GetData(EVENT()->replays[0], replay.head.data, 0x50010, (s32 *)&replay.head.size,
                          0);
        s = SETTINGS();
        profile = (u8 *)s->profiles[0];
        r1 = QuadzillaSettings_CardSaveHallOfFame(s, PROFILE_CARD_SLOT(profile),
                                                  PROFILE_CARD_INDEX(profile));
        if (r1 == 0) {
            s = SETTINGS();
            profile = (u8 *)s->profiles[0];
            r1 = QuadzillaSettings_CardSaveProfile(s, PROFILE_CARD_SLOT(profile), PROFILE_CARD_INDEX(profile));
            if (r1 == 0) {
                s = SETTINGS();
                profile = (u8 *)s->profiles[0];
                r1 = QuadzillaSettings_CardSaveGhost(s, (s32)&replay, PROFILE_CARD_SLOT(profile),
                                                       PROFILE_CARD_INDEX(profile), self->arg);
            }
            MemoryCardMenu_SaveResult(self, r1);
        } else {
            MemoryCardMenu_SaveResult(self, r1);
        }
        MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
    } else if (self->state == MCM_SAVE_COURSE && self->delay == 0) {
        r1 = EnduroRaceEvent_SaveCourse((EnduroRaceEvent *)GAME()->event,
                                        PROFILE_CARD_SLOT((u8 *)SETTINGS()->profiles[0]), self->arg);
        MemoryCardMenu_SaveResult(self, r1);
        MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
    } else if (self->state == MCM_LOAD && self->delay == 0) {
        s = SETTINGS();
        profile = (u8 *)s->profiles[0];
        r1 = QuadzillaSettings_CardLoadGhost(s, (s32)&replay, PROFILE_CARD_SLOT(profile),
                                               PROFILE_CARD_INDEX(profile), self->arg);
        if (EVENT()->replays[0] != NULL && r1 == 0)
            QuadzillaRacers_SetReplay(EVENT()->racers, &replay.head);
        MemoryCardMenu_LoadResult(self, r1);
        MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
    } else if (self->state == MCM_FORMAT && self->delay == 0) {
        MemoryCardMenu_ClearLines(self);
        s = SETTINGS();
        if (QuadzillaMemoryCard_Format(s->memoryCard, PROFILE_CARD_SLOT((u8 *)s->profiles[0])) != 0) {
            MemoryCardMenu_Line(self, 3, "Format Successful.");
            self->state = MCM_FORMATTED;
        } else {
            MemoryCardMenu_Line(self, 3, "Format Failed! Please check memory card");
            MemoryCardMenu_Line(self, 4, "(8MB)(for PlayStation\2562) and try again.");
            self->state = MCM_FORMAT_FAILED;
        }
        MemoryCardMenu_Buttons(self, 1);
        MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
    }
    len = self->delay;
    if (len > 0)
        self->delay = len - 1;
    return Menu_Tick(&self->base, dt);
}

/* 0x002c24c0 (1492 B) a save's result shown: 0 saved (OK); 0xc the card
   removed; 1 no card (disable the autosave?); 4 no room (continue without
   saving?); else failed (try again?) */
void MemoryCardMenu_SaveResult(MemoryCardMenu *self, s32 result)
{
    char text[0x40];

    MemoryCardMenu_ClearLines(self);
    switch (result) {
    case 0:
        MemoryCardMenu_Line(self, 3, "Save Successful.");
        self->state = MCM_SAVED;
        MemoryCardMenu_Buttons(self, 1);
        break;
    case 4:
        MemoryCardMenu_Line(self, 1, "Insufficient space on memory card");
        MemoryCardMenu_Line(self, 2, "(8MB)(for PlayStation\2562) in");
        MemoryCardMenu_SlotText(text, "MEMORY CARD slot %s.");
        MemoryCardMenu_Line(self, 3, text);
        self->base.itemShown[self->firstLine + 4] = 1;
        snprintf(text, 0x40, "ATV Offroad Fury 2 requires %dKB",
                 QuadzillaMemoryCard_SaveSize(SETTINGS()->memoryCard));
        SET_TEXT(self->base.items[self->firstLine + 4]->text, text);
        MemoryCardMenu_Line(self, 5, "of free space to save data.");
        MemoryCardMenu_Line(self, 7, "Continue without saving?");
        self->state = MCM_NO_SPACE;
        MemoryCardMenu_Buttons(self, 2);
        break;
    case 0xc:
        MemoryCardMenu_CardRemoved(self);
        break;
    case 1:
        MemoryCardMenu_Line(self, 1, "No memory card (8MB)(for PlayStation\2562)");
        self->base.itemShown[self->firstLine + 2] = 1;
        MemoryCardMenu_SlotText(text, "inserted in MEMORY CARD slot %s.");
        SET_TEXT(self->base.items[self->firstLine + 2]->text, text);
        MemoryCardMenu_Line(self, 4, "Disable AutoSave and continue?");
        MemoryCardMenu_Line(self, 6, "To re-enable AutoSave and save your current progress,");
        MemoryCardMenu_Line(self, 7, "save your Profile in the Profile Editor.");
        self->state = MCM_NO_CARD;
        MemoryCardMenu_Buttons(self, 2);
        break;
    default:
        MemoryCardMenu_Line(self, 1, "Save Failed! Check memory card");
        MemoryCardMenu_Line(self, 2, "(8MB)(for PlayStation\2562) in");
        MemoryCardMenu_SlotText(text, "MEMORY CARD slot %s.");
        MemoryCardMenu_Line(self, 3, text);
        MemoryCardMenu_Line(self, 5, "Try again?");
        self->state = MCM_SAVE_FAILED;
        MemoryCardMenu_Buttons(self, 2);
        break;
    }
}

/* 0x002c2aa0 (548 B) a load's result shown: 0 loaded (OK); 1-3 the card
   removed; else failed (try again?) */
void MemoryCardMenu_LoadResult(MemoryCardMenu *self, s32 result)
{
    char text[0x40];

    MemoryCardMenu_ClearLines(self);
    switch (result) {
    case 0:
        MemoryCardMenu_Line(self, 3, "Load Successful.");
        self->state = MCM_LOADED;
        MemoryCardMenu_Buttons(self, 1);
        break;
    case 1:
    case 2:
    case 3:
        MemoryCardMenu_CardRemoved(self);
        break;
    default:
        MemoryCardMenu_Line(self, 2, "Load Failed! Please check memory card");
        MemoryCardMenu_Line(self, 3, "(8MB)(for PlayStation\2562) in");
        MemoryCardMenu_SlotText(text, "MEMORY CARD slot %s.");
        MemoryCardMenu_Line(self, 4, text);
        MemoryCardMenu_Line(self, 5, "Try Again?");
        self->state = MCM_LOAD_FAILED;
        MemoryCardMenu_Buttons(self, 2);
        break;
    }
}

/* back to the ghost menu (saving) after a save (inlined) */
#define MemoryCardMenu_BackTo(self, menu, parent) \
    do { \
    MENU_CALL((self), MENU_SLOT_HIDE, void (*)(MemoryCardMenu *))((self)); \
    GO_CALL((menu), MENU_SLOT_SHOW, void (*)(GameObject *, Menu *, s32))((menu), (parent), \
                                                                     (self)->base.player); \
    } while (0)

/* 0x002c2cd0 (1996 B) vtable slot 23: unless blocked, the first pad's
   answers - select (yes / OK) and cancel (0x28: no) per state; then the
   menu's */
int MemoryCardMenu_KeyDown(MemoryCardMenu *self, struct ControlEvent *ev, s32 a2)
{
    QuadzillaEvent *e;
    s32 slot;

    if (self->base.blocked != 0)
        return 0;
    if (ev->device != 0)
        return 1;
    if (MAPPED(MENUKEY_SELECT, ev)) {
        switch (self->state) {
        case MCM_NO_CARD:
            if (EVENT()->iface.status->mode == 3) {
                MemoryCardMenu_BackTo(self, OV_GHOST_SAVE(EVENT()->overlays), &self->base);
            } else {
                QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard, PROFILE_CARD_SLOT(PROFILE0()), &slot);
                if (!(slot == 0 || !QuadzillaMemoryCard_IsFormatted(SETTINGS()->memoryCard,
                                                                  PROFILE_CARD_SLOT(PROFILE0()), NULL)))
                    MemoryCardMenu_AskOverwrite(self, self->arg);
                else
                    MemoryCardMenu_StartAutoSave(self);
            }
            MENU_SOUND(2);
            break;
        case 8:
        case 0x10:
            MemoryCardMenu_CardChanged(self);
            MENU_SOUND(2);
            break;
        case MCM_ASK_FORMAT:
            if (self->op == MCM_SAVE) {
                MemoryCardMenu_BackTo(self, OV_GHOST_SAVE(EVENT()->overlays), &self->base);
            } else if (self->op == MCM_SAVE_COURSE) {
                MemoryCardMenu_BackTo(self, OV_CARD(EVENT()->overlays), &self->base);
            } else {
                MemoryCardMenu_CardChanged(self);
            }
            MENU_SOUND(2);
            break;
        case MCM_SAVE_FAILED:
        case MCM_NO_SPACE:
            if (self->op == MCM_SAVE)
                MemoryCardMenu_StartSave(self, self->arg);
            else if (self->op == MCM_SAVE_COURSE)
                MemoryCardMenu_StartSaveCourse(self, self->arg, 1);
            else
                MemoryCardMenu_StartAutoSave(self);
            MENU_SOUND(2);
            break;
        case MCM_SAVED:
        case MCM_CARD_CHANGED:
        case MCM_CARD_REMOVED:
            self->state = 0;
            if (self->op == MCM_LOAD)
                MENU_CALL(self, MENU_SLOT_HIDE, void (*)(MemoryCardMenu *))(self);
            else
                GO_CALL(EVENT(), EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(EVENT(), 1);
            MENU_SOUND(2);
            break;
        case MCM_FORMATTED:
        case MCM_FORMAT_FAILED:
            if (self->op == MCM_SAVE)
                MemoryCardMenu_BackTo(self, OV_GHOST_SAVE(EVENT()->overlays), &self->base);
            else
                MemoryCardMenu_StartAutoSave(self);
            MENU_SOUND(2);
            break;
        case MCM_LOADED:
        case MCM_LOAD_FAILED:
            self->state = 0;
            e = EVENT();
            GO_CALL(e, EVENT_SLOT_MENU, void (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
                e, 0, 0, NULL, 0);
            MENU_SOUND(2);
            MENU_CALL(self, MENU_SLOT_HIDE, void (*)(MemoryCardMenu *))(self);
            break;
        case MCM_OVERWRITE:
            if (self->op == MCM_SAVE)
                MemoryCardMenu_BackTo(self, OV_GHOST_SAVE(EVENT()->overlays), &self->base);
            else if (self->op == MCM_SAVE_COURSE) {
                MENU_CALL(self, MENU_SLOT_HIDE, void (*)(MemoryCardMenu *))(self);
                GO_CALL(OV_PAUSE(EVENT()->overlays), MENU_SLOT_SHOW, void (*)(GameObject *, Menu *, s32))(
                    OV_PAUSE(EVENT()->overlays), NULL, self->base.player);
            } else
                MemoryCardMenu_CardChanged(self);
            MENU_SOUND(2);
            break;
        }
    }
    if (MAPPED(0x28, ev)) {
        switch (self->state) {
        case MCM_ASK_FORMAT:
            MemoryCardMenu_StartFormat(self);
            MENU_SOUND(2);
            break;
        case 1:
        case 4:
        case 2:
            break;
        case MCM_OVERWRITE:
            if (self->op == MCM_SAVE)
                MemoryCardMenu_StartSave(self, self->arg);
            else if (self->op == MCM_SAVE_COURSE)
                MemoryCardMenu_StartSaveCourse(self, self->arg, 1);
            else
                MemoryCardMenu_StartAutoSave(self);
            MENU_SOUND(2);
            break;
        case MCM_NO_SPACE:
        case MCM_SAVE_FAILED:
            if (self->op == MCM_SAVE)
                MemoryCardMenu_BackTo(self, OV_GHOST_SAVE(EVENT()->overlays), &self->base);
            else if (self->op == MCM_SAVE_COURSE)
                MemoryCardMenu_BackTo(self, OV_CARD(EVENT()->overlays), &self->base);
            else
                MemoryCardMenu_CardChanged(self);
            MENU_SOUND(2);
            break;
        case MCM_NO_CARD:
            PROFILE_AUTOSAVE(PROFILE0()) = 0;
            self->state = 0;
            MENU_SOUND(2);
            GO_CALL(EVENT(), EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(EVENT(), 1);
            break;
        case MCM_LOAD_FAILED:
            MemoryCardMenu_StartLoad(self, self->arg);
            MENU_SOUND(2);
            break;
        }
    }
    Menu_KeyDown(&self->base, ev, a2);
    return 1;
}

/* 0x002c34a0 (268 B) vtable slot 28: the overlays cleared, the menu's;
   with the autosave on, the card checked - in place, it saves (in a ghost
   race (mode 3) shown from a menu, not from the ghost loaded nor with a
   lap record - the ghost menu saves those); gone, the card removed shown */
void MemoryCardMenu_Show(MemoryCardMenu *self, Menu *parent, s32 player)
{
    QuadzillaEvent *e;
    u8 *profile;
    s32 slot;

    QuadzillaOverlayManager_Clear(EVENT()->overlays);
    Menu_Show(&self->base, parent, player);
    profile = PROFILE0();
    if (PROFILE_AUTOSAVE(profile)) {
        QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard, PROFILE_CARD_SLOT(profile), &slot);
        e = EVENT();
        if ((e->iface.status->mode != 3 || parent == NULL ||
             ((GameObject *)parent != OV_GHOST_LOAD(e->overlays) && e->lapRecord == 0)) &&
            slot == 1)
            MemoryCardMenu_StartAutoSave(self);
        if (slot != 1)
            MemoryCardMenu_CardRemoved(self);
    }
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(MemoryCardMenu *))(self);
}

/* 0x002c35b0 (192 B) the message's eight lines hidden */
void MemoryCardMenu_ClearLines(MemoryCardMenu *self)
{
    s32 i;

    for (i = 0; i < 8; i++)
        self->base.itemShown[self->firstLine + i] = 0;
}

/* 0x002c3670 (448 B) the answers' icons (by their material's name) and
   lines ("OK", "Yes", "No") found */
void MemoryCardMenu_FindLines(MemoryCardMenu *self)
{
    char name[0x40];
    MenuItem *item;
    s32 i;

    for (i = 0; i < self->base.iconCount; i++) {
        strcpy(name, g_materialTable->entries[(*self->base.icons[i]->base.geom)->materialId].name);
        if (stricmp(name, "textures\\icon_x") == 0)
            self->xIcon = i;
        else if (stricmp(name, "textures\\icon_circle") == 0)
            self->circleIcon = i;
    }
    for (i = 0; i < self->base.itemCount; i++) {
        item = self->base.items[i];
        if (item->type != MIT_TEXT)
            continue;
        if (strcmp(GET_TEXT(item->text), "OK") == 0)
            self->okItem = i;
        else if (strcmp(GET_TEXT(self->base.items[i]->text), "Yes") == 0)
            self->yesItem = i;
        else if (strcmp(GET_TEXT(self->base.items[i]->text), "No") == 0)
            self->noItem = i;
    }
}

/* 0x002c3830 (356 B) the answers shown: 2 yes / no, 1 OK, 0 none */
void MemoryCardMenu_Buttons(MemoryCardMenu *self, s32 set)
{
    Menu *m = &self->base;

    switch (set) {
    case 0:
        m->iconShown[self->xIcon] = 0;
        m->iconShown[self->circleIcon] = 0;
        m->itemShown[self->okItem] = 0;
        m->itemShown[self->yesItem] = 0;
        m->itemShown[self->noItem] = 0;
        break;
    case 1:
        m->iconShown[self->xIcon] = 1;
        m->iconShown[self->circleIcon] = 0;
        m->itemShown[self->okItem] = 1;
        m->itemShown[self->yesItem] = 0;
        m->itemShown[self->noItem] = 0;
        break;
    case 2:
        m->iconShown[self->xIcon] = 1;
        m->iconShown[self->circleIcon] = 1;
        m->itemShown[self->okItem] = 0;
        m->itemShown[self->yesItem] = 1;
        m->itemShown[self->noItem] = 1;
        break;
    }
}

/* 0x002c39a0 (540 B) "the card has changed": the autosave off */
void MemoryCardMenu_CardChanged(MemoryCardMenu *self)
{
    char text[0x40];

    PROFILE_AUTOSAVE(PROFILE0()) = 0;
    MemoryCardMenu_Buttons(self, 1);
    MemoryCardMenu_ClearLines(self);
    MemoryCardMenu_Line(self, 1, "Data on memory card");
    MemoryCardMenu_Line(self, 2, "(8MB)(for PlayStation\2562) in");
    MemoryCardMenu_SlotText(text, "MEMORY CARD slot %s has changed.");
    MemoryCardMenu_Line(self, 3, text);
    MemoryCardMenu_Line(self, 5, "AutoSave has been disabled.");
    MemoryCardMenu_Line(self, 6, "To re-enable AutoSave and save your current progress,");
    MemoryCardMenu_Line(self, 7, "save your Profile in the Profile Editor.");
    self->state = MCM_CARD_CHANGED;
}

/* 0x002c3bc0 (392 B) "formatting ...": the format in two frames */
void MemoryCardMenu_StartFormat(MemoryCardMenu *self)
{
    char text[0x40];

    self->delay = 2;
    self->state = MCM_FORMAT;
    MemoryCardMenu_Buttons(self, 0);
    MemoryCardMenu_ClearLines(self);
    MemoryCardMenu_Line(self, 1, "Formatting memory card (8MB)(for PlayStation\2562)");
    MemoryCardMenu_SlotText(text, "in MEMORY CARD slot %s.");
    MemoryCardMenu_Line(self, 2, text);
    MemoryCardMenu_Line(self, 5, "Do not remove memory card (8MB)(for PlayStation\2562),");
    MemoryCardMenu_Line(self, 6, "reset, or switch off console.");
}

/* "<what> ... in MEMORY CARD slot %s. Do not remove ..." (inlined) */
static inline void MemoryCardMenu_Busy(MemoryCardMenu *self, const char *what)
{
    char text[0x40];

    MemoryCardMenu_Buttons(self, 0);
    MemoryCardMenu_ClearLines(self);
    MemoryCardMenu_Line(self, 1, what);
    MemoryCardMenu_SlotText(text, "in MEMORY CARD slot %s.");
    MemoryCardMenu_Line(self, 2, text);
    MemoryCardMenu_Line(self, 5, "Do not remove memory card (8MB)(for PlayStation\2562),");
    MemoryCardMenu_Line(self, 6, "reset, or switch off console.");
}

/* 0x002c3d50 (448 B) the autosave in two frames ("Autosaving ..."); the
   card gone: removed shown */
void MemoryCardMenu_StartAutoSave(MemoryCardMenu *self)
{
    s32 card;

    card = QuadzillaSettings_CardSlot(SETTINGS(), PROFILE_CARD_SLOT(PROFILE0()));
    self->delay = 2;
    self->state = MCM_AUTOSAVE;
    self->op = MCM_AUTOSAVE;
    if (!(card == 1))
        MemoryCardMenu_SaveResult(self, 0xc);
    else
        MemoryCardMenu_Busy(self, "Autosaving data to memory card (8MB)(for PlayStation\2562)");
}

/* 0x002c3f10 (332 B) ghost arg loaded in two frames ("Loading Data ...") */
void MemoryCardMenu_StartLoad(MemoryCardMenu *self, s32 arg)
{
    char text[0x40];

    self->delay = 2;
    self->state = MCM_LOAD;
    self->op = MCM_LOAD;
    self->arg = arg;
    MemoryCardMenu_Buttons(self, 0);
    MemoryCardMenu_ClearLines(self);
    MemoryCardMenu_Line(self, 2, "Loading Data. Do not remove memory card ");
    MemoryCardMenu_Line(self, 3, "(8MB)(for PlayStation\2562) in MEMORY CARD");
    MemoryCardMenu_SlotText(text, "slot %s, reset, or switch off the console.");
    MemoryCardMenu_Line(self, 4, text);
}

/* 0x002c4060 (468 B) the ghost saved over arg in two frames ("Saving
   data ..."); the card gone: removed shown */
void MemoryCardMenu_StartSave(MemoryCardMenu *self, s32 arg)
{
    s32 card;

    card = QuadzillaSettings_CardSlot(SETTINGS(), PROFILE_CARD_SLOT(PROFILE0()));
    self->delay = 2;
    self->state = MCM_SAVE;
    self->op = MCM_SAVE;
    self->arg = arg;
    if (!(card == 1))
        MemoryCardMenu_SaveResult(self, 0xc);
    else
        MemoryCardMenu_Busy(self, "Saving data to memory card (8MB)(for PlayStation\2562)");
}

/* a memory card's enduro course record (0x33c bytes; three per track, eight tracks) */
struct EnduroCardRecord {
    u8  pad0[0x18];
    s32 count;                          /* +0x18 > 0: the course is saved */
    u8  pad1c[0x320];
};

/* 0x002c4240 (596 B) the enduro's course saved as arg in two frames
   ("Saving data ..."); unless forced, a course already there asks first;
   the card gone: removed shown */
void MemoryCardMenu_StartSaveCourse(MemoryCardMenu *self, s32 arg, s32 force)
{
    EnduroCardRecord courses[8][3];

    self->delay = 2;
    self->state = MCM_SAVE_COURSE;
    self->op = MCM_SAVE_COURSE;
    self->arg = arg;
    if (QuadzillaSettings_CardSlot(SETTINGS(), PROFILE_CARD_SLOT(PROFILE0())) != 1) {
        MemoryCardMenu_SaveResult(self, 0xc);
        return;
    }
    if (force == 0 &&
        QuadzillaSettings_CardReadEnduros(SETTINGS(), PROFILE_CARD_SLOT((u8 *)SETTINGS()->profiles[0]),
                                          PROFILE_CARD_INDEX((u8 *)SETTINGS()->profiles[0]),
                                          (s32)courses) == 0 &&
        courses[SETTINGS()->field_24][SETTINGS()->field_28].count > 0)
        MemoryCardMenu_AskOverwrite(self, arg);
    else
        MemoryCardMenu_Busy(self, "Saving data to memory card (8MB)(for PlayStation\2562)");
}

/* 0x002c44a0 (644 B) "the card containing the Profile ... was removed":
   the autosave off */
void MemoryCardMenu_CardRemoved(MemoryCardMenu *self)
{
    char text[0x40];

    PROFILE_AUTOSAVE(PROFILE0()) = 0;
    MemoryCardMenu_Buttons(self, 1);
    MemoryCardMenu_ClearLines(self);
    MemoryCardMenu_Line(self, 0, "The memory card (8MB)(for PlayStation\2562)");
    snprintf(text, 0x40, "containing the Profile %s", ((QuadzillaUIProfile *)PROFILE0())->name);
    MemoryCardMenu_Line(self, 1, text);
    MemoryCardMenu_SlotText(text, "in MEMORY CARD slot %s was removed");
    MemoryCardMenu_Line(self, 2, text);
    MemoryCardMenu_Line(self, 3, "at some point.");
    MemoryCardMenu_Line(self, 5, "AutoSave has been disabled.");
    MemoryCardMenu_Line(self, 6, "To re-enable AutoSave and save your current progress,");
    MemoryCardMenu_Line(self, 7, "save your Profile in the Profile Editor.");
    self->state = MCM_CARD_REMOVED;
}

/* 0x002c4730 (128 B) "overwrite previous ... data?" for arg */
void MemoryCardMenu_AskOverwrite(MemoryCardMenu *self, s32 arg)
{
    self->state = MCM_OVERWRITE;
    self->arg = arg;
    MemoryCardMenu_Buttons(self, 2);
    MemoryCardMenu_ClearLines(self);
    MemoryCardMenu_Line(self, 3, "Overwrite previous ATV Offroad Fury 2 data?");
}

/* 0x002c47b0 (100 B) vtable slot 29: the selection kept, the tree off;
   after a ghost loaded the pre-race camera let go; no operation */
void MemoryCardMenu_Hide(MemoryCardMenu *self)
{
    self->base.prevSel = self->base.sel;
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(MemoryCardMenu *))(self);
    if (self->op == MCM_LOAD)
        PRERACE_HOLD(EVENT()->controllers[0]) = 0;
    self->op = 1;
}

/* 0x002c4820 (132 B) loading */
GhostMenu *GhostMenu_ctor(GhostMenu *volatile self, s32 active)
{
    Menu_ctor(&self->base, active);
    self->base.base.vptr = GHOSTMENU_VTABLE;
    ContainerList_Int_ctor(&self->lines);
    self->base.child = NULL;
    self->field_158 = 0;
    self->busy = 0;
    self->field_15c = 0;
    self->loading = 1;
    ContainerList_Int_Init(&self->lines, 1, 0x10);
    self->field_154 = 0;
    return self;
}

/* 0x002c48b0 (116 B) */
GhostMenu *GhostMenu_dtor(GhostMenu *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = GHOSTMENU_VTABLE;
        if (&self->lines != NULL)
            Mem_FreeUntagged(self->lines.items);
        Menu_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c4930 (312 B) read at "Position" (loading or saving; the busy value
   bound, the ghost lines listed); the values shown. NULL without it */
GhostMenu *GhostMenu_Load(GhostMenu *self, const char *section, s32 layout, ParameterBlock *pb,
                          s32 loading)
{
    float v[4];
    MenuItem *item;
    s32 i;

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    if (!ParameterBlock_GetFloats(pb, "Position", v, 2))
        return NULL;
    self->loading = loading;
    Menu_Init(&self->base, layout, (s32)v[0], (s32)v[1]);
    Menu_Read(&self->base, pb);
    for (i = 0; i < self->base.itemCount; i++) {
        item = self->base.items[i];
        if (item->valueFn == QuadzillaUI_Busy)
            item->valuePtr = &self->busy;
        if (self->base.items[i]->type == MIT_TRANSFER_GHOST)
            ContainerList_Int_Add(&self->lines, i);
    }
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(GhostMenu *))(self);
    return self;
}

/* 0x002c4a70 (404 B) vtable slot 14 */
int GhostMenu_PrepareGeom(GhostMenu *self)
{
    return Menu_PrepareCommon(&self->base);
}

/* 0x002c4c10 (784 B) vtable slot 23: unless blocked or busy, the first
   pad's keys - up / down move the selection, select goes to it; cancel
   leaves (saving: to the chained menu or the event's exit; loading: the
   pre-race camera let go) */
int GhostMenu_KeyDown(GhostMenu *self, struct ControlEvent *ev, s32 a2)
{
    Menu *m = &self->base;
    MenuItem *item;
    QuadzillaEvent *e;

    if (m->blocked != 0)
        return 0;
    if (self->busy != 0)
        return 1;
    if (ev->device != 0)
        return 1;
    if (MAPPED(MENUKEY_UP, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel--;
            if (m->sel < 0)
                m->sel = m->selCount - 1;
            MENU_SOUND(1);
        }
    } else if (MAPPED(MENUKEY_DOWN, ev)) {
        if (1 < m->selCount) {
            m->prevSel = m->sel;
            m->sel = (m->sel + 1) % m->selCount;
            MENU_SOUND(1);
        }
    } else if (MAPPED(MENUKEY_SELECT, ev)) {
        RENDERER_SYNC();
        RENDERER_WAIT();
        item = m->selectables[m->sel];
        MENUITEM_CALL(item, MENUITEM_SLOT_KEY, int (*)(MenuItem *, s32, ControlEvent *))(item, 4, ev);
    } else if (MAPPED(0x28, ev)) {
        if (self->loading)
        {
            MENU_CALL(self, MENU_SLOT_HIDE, void (*)(GhostMenu *))(self);
            PRERACE_HOLD(EVENT()->controllers[0]) = 0;
        }
    else
        {
            EVENT()->lapRecord = 0;
            if (m->child != NULL)
        {
                MENU_CALL(self, MENU_SLOT_HIDE, void (*)(GhostMenu *))(self);
                MENU_CALL(m->child, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(m->child, m,
                                                                                ev->device);
            }
    else
        {
                RENDERER_SYNC();
                RENDERER_WAIT();
                e = EVENT();
                GO_CALL(e, EVENT_SLOT_MENU, void (*)(QuadzillaEvent *, s32, s32, GameObject *, s32))(
                    e, 0, ev->device, NULL, 0);
                MENU_CALL(self, MENU_SLOT_HIDE, void (*)(GhostMenu *))(self);
                GO_CALL(EVENT(), EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(EVENT(), 0);
            }
        }
    }
    Menu_KeyDown(m, ev, a2);
    return 1;
}

/* 0x002c4f20 (140 B) vtable slot 28: the overlays cleared, the racers off;
   the menu's; not busy */
void GhostMenu_Show(GhostMenu *self, Menu *parent, s32 player)
{
    QuadzillaOverlayManager_Clear(EVENT()->overlays);
    QuadzillaRacers_DeactivateAll(EVENT()->racers);
    Menu_Show(&self->base, parent, player);
    self->field_158 = 0;
    self->busy = 0;
    self->field_15c = 0;
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(GhostMenu *))(self);
}

/* 0x002c4fb0 (76 B) vtable slot 29: the selection kept, the racers on, the
   tree off */
void GhostMenu_Hide(GhostMenu *self)
{
    self->base.prevSel = self->base.sel;
    QuadzillaRacers_ActivateAll(EVENT()->racers);
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GhostMenu *))(self);
}

/* a lap's time as "mm:ss.cc" ("--:--.--" none, "99:99.99" / "-99:99.99"
   past it; inlined twice) */
static inline void GhostMenu_FormatTime(char *out, float t)
{
    char *p = out;
    s32 n;

    if (t == 0.0f) {
        strcpy(p, "--:--.--");
    } else if (!(t <= 5999.99f)) {
        strcpy(p, "99:99.99");
    } else if (t < -5999.99f) {
        strcpy(p, "-99:99.99");
    } else {
        FTOI_STORE_F(n, t * 100.0f + 0.5f);
        if (n < 0) {
            *p++ = '-';
            n = (n < 0) ? -n : n;
        }
        p[0] = n / 60000 + '0';
        p[1] = (n / 6000) % 10 + '0';
        p[2] = ':';
        p[3] = ((n / 100) % 60) / 10 + '0';
        p[4] = (n / 100) % 10 + '0';
        p[5] = '.';
        p[6] = (n % 100) / 10 + '0';
        p[7] = n % 10 + '0';
        p[8] = '\0';
    }
}

/* a ghost's line text: its track, its category, its lap (inlined twice) */
static inline void GhostMenu_Text(char *out, const GhostSlot *g)
{
    QuadzillaSettings *s;
    EventCategory *c;
    char time[0x110];
    s32 track;
    s32 category;

    Ghost_Decode(g->id, &track, &category);
    GhostMenu_FormatTime(time, g->time);
    s = SETTINGS();
    c = &s->categories[category];
    snprintf(out, 0x104, "%s %s %s", c->tracks[track].name, c->name, time);
}

/* GhostMenu_Text into the caller's buffers (inlined) */
static inline void GhostMenu_Text_In(char *time, char *out, const GhostSlot *g, s32 *track,
                                     s32 *category)
{
    QuadzillaSettings *s;
    EventCategory *c;

    Ghost_Decode(g->id, track, category);
    GhostMenu_FormatTime(time, g->time);
    s = SETTINGS();
    c = &s->categories[*category];
    snprintf(out, 0x104, "%s %s %s", c->tracks[*track].name, c->name, time);
}

/* 0x002c5000 (2008 B) the three ghost lines from the card's: saving, each
   selectable ("Empty" for none); loading, only those of this track and
   category selectable (the others and the empty dimmed) */
void GhostMenu_SetGhosts(GhostMenu *self, const GhostSlot *ghosts)
{
    char text[0x110];
    char time[0x110];
    s32 track, category;
    MenuItem *item;
    s32 n;
    s32 i;

    if (self->loading) {
        s32 cur;

        cur = Ghost_Encode(SETTINGS()->trackIndex, SETTINGS()->category);
        for (i = 0; i < 3; i++) {
            n = ContainerList_Int_Get(&self->lines, i);
            item = self->base.items[n];
            if (ghosts[i].id != 0xff) {
                if ((u8)cur == ghosts[i].id) {
                    BIT_OF(item->flags, 0, 0) = 1;
                } else {
                    SET_ALPHA(item->text, 0x78);
                    BIT_OF(item->flags, 0, 0) = 0;
                }
                GhostMenu_Text_In(time, text, &ghosts[i], &track, &category);
                SET_TEXT(item->text, text);
                item->field_48 = i;
            } else {
                SET_TEXT(item->text, "Empty");
                SET_ALPHA(item->text, 0x78);
                BIT_OF(item->flags, 0, 0) = 0;
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            n = ContainerList_Int_Get(&self->lines, i);
            item = self->base.items[n];
            if (ghosts[i].id != 0xff) {
                GhostMenu_Text_In(time, text, &ghosts[i], &track, &category);
                SET_TEXT(item->text, text);
            } else {
                SET_TEXT(item->text, "Empty");
            }
            BIT_OF(item->flags, 0, 0) = 1;
            self->base.itemShown[ContainerList_Int_Get(&self->lines, i)] = 1;
            item->field_48 = i;
        }
    }
    Menu_ListSelectables(&self->base);
    MENU_CALL(self, MENU_SLOT_REFRESH, void (*)(GhostMenu *))(self);
}

/* ======================================================== the icons, the
   lines and their kinds */

#define MENUITEM_VTABLE         (QuadzillaMenuItem_vtable)
#define STEXT_SLOT_CHAR_X       0x70    /* 28 (this, s32 n): character n's x */
#define ITEM_FIELD_4C(i)        (*(s32 *)((u8 *)(i) + 0x4c))    /* the kinds' second word */
#define VOLSEL_GROUPS(i)        ((ContainerList *)&(i)->field_48) /* the groups it sets */
#define OVSEL(i)                ((OverlaySelector *)(i)->field_48) /* the overlays it turns on */
#define NAME_ENTRY(i)           ((MenuNameEntry *)(i))
#define OVL_FLAGS(o)            ((o)[0x4c])     /* an overlay's: bit 0 shown */
#define OVL_KIND(o)             (*(s32 *)((o) + 0x44))  /* 0xb: the player's own position */
#define OV_ACTIVATE_LIST(o)     ((ContainerList *)((u8 *)(o) + 0x38)) /* the overlays to bring
                                                                        back */
#define OV_POS_OWN(o)           (*(s32 *)((u8 *)(o) + 0x84))    /* the player's own position
                                                                   overlay */
#define OV_POS_MODE(o)          (*(s32 *)((u8 *)(o) + 0x128))   /* 0 none, 1 own, 2 all */
#define OV_POS_ALL(o)           (*(s32 *)((u8 *)(o) + 0x12c))   /* the others' */
#define EVENT_MENU(e, dev)      GO_CALL(e, EVENT_SLOT_MENU, void (*)(QuadzillaEvent *, s32, s32, \
                                        GameObject *, s32))(e, 0, dev, NULL, 0)
#define EVENT_EXIT(e)           GO_CALL(e, EVENT_SLOT_EXIT, void (*)(QuadzillaEvent *, s32))(e, 0)
#define SHOW(m, parent, player) GO_CALL(m, MENU_SLOT_SHOW, void (*)(GameObject *, Menu *, s32))( \
                                        (GameObject *)(m), parent, player)
#define HIDE(m)                 GO_CALL(m, MENU_SLOT_HIDE, void (*)(GameObject *))((GameObject *)(m))

extern void  PSXSoundGroup_AdjustVolume(PSXSoundGroup *self, s32 delta);        /* 0x001514d0 */

/* 0x002c57e0 (64 B) */
MenuIcon *MenuIcon_ctor(MenuIcon *self)
{
    ScreenObject_ctor(&self->base);
    BIT_OF(self->flags, 0, 0) = 0;
    return self;
}

/* 0x002c5820 (84 B) */
MenuIcon *MenuIcon_dtor(MenuIcon *self, short flag)
{
    if (self != NULL) {
        ScreenObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c5880 (244 B) a plain line of menu: shown selected, opaque */
MenuItem *MenuItem_ctor(MenuItem *self, Menu *menu)
{
    MenuValueText_ctor(self, 0);
    self->vptr = MENUITEM_VTABLE;
    self->menu = menu;
    self->type = -1;
    BIT_OF(self->flags, 0, 0) = 0;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 0;
    BIT_OF(self->flags, 0, 3) = 1;
    BIT_OF(self->flags, 0, 4) = 0;
    BIT_OF(self->flags, 0, 5) = 0;
    self->alpha = 0xff;
    self->updateTo = NULL;
    self->alsoShow = NULL;
    self->font = NULL;
    return self;
}

/* 0x002c5980 (96 B) */
MenuItem *MenuItem_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = MENUITEM_VTABLE;
        MenuValueText_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c59e0 (96 B) slot 1: its text (a PSXScreenText); NULL without */
MenuItem *MenuItem_Create(MenuItem *self)
{
    void *p;

    p = Mem_New(0x4c, kFile, 3944);
    if (p != NULL)
        p = (__typeof__(p))PSXScreenText_ctor(p);
    self->text = (__typeof__(self->text))p;
    if (self->text != NULL)
        return self;
    return NULL;
}

/* 0x002c5a40 (164 B) slot 2: the key's sound (select / back 2, the others
   3); the line it updates refreshed. Not taken */
int MenuItem_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    if (key == MENUKEY_SELECT || key == MENUKEY_BACK)
        MENU_SOUND(2);
    else
        MENU_SOUND(3);
    if (self->updateTo != NULL)
        MENUITEM_CALL(*self->updateTo, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(
            *self->updateTo, 0);
    return 0;
}

/* a line's text in a look: colour, alpha, the font (with the menu's
   selected font) (inlined) */
/* the text's font set when its icon takes it (ScreenText::SetFont, inlined) */
static inline void ScreenText_UseFont(ScreenText *t, struct ScreenTextFont *f)
{
    if (PSXDynamicTextIcon_SetFont(t->icon, f))
        t->font = f;
}

#define MenuItem_Look(self, T, COLOR, ALPHA, FONT) \
    do { \
        STEXT_CALL((T), STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))((T), (COLOR)); \
        STEXT_CALL((T), STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))((T), (ALPHA)); \
        if ((self)->menu->selFont != NULL) \
            ScreenText_UseFont((T), (FONT)); \
    } while (0)

/* 0x002c5af0 (288 B) slot 3: shown selected, back to the unselected look
   (its own font), and the line shown with it */
void MenuItem_Unselect(MenuItem *self)
{
    if (BIT_OF(self->flags, 0, 3))
        MenuItem_Look(self, self->text, self->menu->unselColor, (s16)self->menu->unselAlpha,
                      self->font);
    if (self->alsoShow != NULL)
        MenuItem_Look(self, (*self->alsoShow)->text, self->menu->unselColor,
                      (s16)self->menu->unselAlpha, self->font);
}

/* 0x002c5c10 (564 B) slot 4: the selection's and the left/right icons
   beside it; shown selected, the selected look (the menu's selected font),
   and the line shown with it */
void MenuItem_Select(MenuItem *self)
{
    Vec4 pos;
    s32 i;

    pos = STEXT_CALL(self->text, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(self->text);
    if (self->menu->selIcons != NULL) {
        for (i = 0; i < self->menu->selIconCount; i++) {
            VEC2_SET(&self->menu->selIcons[i]->base, pos.x + (float)self->menu->selIconOffsets[i * 2], pos.y + (float)self->menu->selIconOffsets[i * 2 + 1]);
        }
    }
    if (self->menu->lrIcons != NULL) {
        for (i = 0; i < self->menu->lrIconCount; i++) {
            VEC2_SET(&self->menu->lrIcons[i]->base, pos.x + (float)self->menu->lrIconOffsets[i * 2], pos.y + (float)self->menu->lrIconOffsets[i * 2 + 1]);
        }
    }
    if (BIT_OF(self->flags, 0, 3))
        MenuItem_Look(self, self->text, self->menu->selColor, (s16)self->menu->selAlpha,
                      self->menu->selFont);
    if (self->alsoShow != NULL)
        MenuItem_Look(self, (*self->alsoShow)->text, self->menu->selColor,
                      (s16)self->menu->selAlpha, self->menu->selFont);
}

#define EXITMENU_VTABLE         (QuadzillaMenuItem_ExitMenu_vtable)

/* 0x002c5e50 (56 B) MIT_EXIT_MENU (0x4c B): field_48 set, leaving resets
   the overlays (an overlay selector changed them) */
MenuItem *MenuItem_ExitMenu_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = EXITMENU_VTABLE;
    self->field_48 = 0;
    return self;
}

/* 0x002c5e90 (96 B) */
MenuItem *MenuItem_ExitMenu_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = EXITMENU_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c5ef0 (236 B) select: back to the menu it came from (unblocked,
   refreshed) or, the top one, out of the menus (the overlays reset when
   asked) */
int MenuItem_ExitMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    Menu *parent;

    if (key != MENUKEY_SELECT)
        return 0;
    parent = self->menu->parent;
    if (parent != NULL)
        {
        parent->blocked = 0;
        MENU_CALL(self->menu->parent, MENU_SLOT_REFRESH, void (*)(Menu *))(self->menu->parent);
    }
    else
        {
        if (self->field_48 != 0)
            QuadzillaOverlayManager_Reset(EVENT()->overlays);
    }
    EVENT_MENU(EVENT(), ev->device);
    HIDE(self->menu);
    MenuItem_Key(self, key, ev);
    return 1;
}

#define RESTARTEVENT_VTABLE     (QuadzillaMenuItem_RestartEvent_vtable)

/* 0x002c5fe0 (52 B) MIT_RESTART_EVENT */
MenuItem *MenuItem_RestartEvent_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = RESTARTEVENT_VTABLE;
    return self;
}

/* 0x002c6020 (96 B) */
MenuItem *MenuItem_RestartEvent_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = RESTARTEVENT_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6080 (104 B) select: the event restarted (the menus' exit) */
int MenuItem_RestartEvent_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    if (key != MENUKEY_SELECT)
        return 0;
    Menu_ExitCallback(ev, self->menu);
    MenuItem_Key(self, key, ev);
    return 1;
}

#define MUSICTRACK_VTABLE       (QuadzillaMenuItem_MusicTrackChange_vtable)

/* 0x002c60f0 (52 B) MIT_MUSIC_TRACK */
MenuItem *MenuItem_MusicTrackChange_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = MUSICTRACK_VTABLE;
    return self;
}

/* 0x002c6130 (96 B) */
MenuItem *MenuItem_MusicTrackChange_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = MUSICTRACK_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the jukebox's previous or next song, its name shown, the music
   restarted in 1.5 s (inlined twice) */
static inline void MenuItem_MusicSkip(MenuItem *self, s32 next)
{
    if (GAME()->jukebox->playlist.count != 0) {
        Jukebox_Skip(GAME()->jukebox, next, 1);
        MENUITEM_CALL(self, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32))(self, 0);
        self->menu->musicDelay = 1.5f;
    }
}

/* 0x002c6190 (248 B) left / right: the previous / next song */
int MenuItem_MusicTrackChange_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    switch (key) {
    case MENUKEY_RIGHT:
        MenuItem_MusicSkip(self, 1);
        MenuItem_Key(self, key, ev);
        return 1;
    case MENUKEY_LEFT:
        MenuItem_MusicSkip(self, 0);
        MenuItem_Key(self, key, ev);
        return 1;
    }
    return 0;
}

#define QUITEVENT_VTABLE        (QuadzillaMenuItem_QuitEvent_vtable)

/* 0x002c6290 (52 B) MIT_QUIT_EVENT */
MenuItem *MenuItem_QuitEvent_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = QUITEVENT_VTABLE;
    return self;
}

/* 0x002c62d0 (96 B) */
MenuItem *MenuItem_QuitEvent_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = QUITEVENT_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6330 (252 B) select: the quit prompt (to the championship's menu
   with its results kept, else the main menu's) */
int MenuItem_QuitEvent_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    if (key != MENUKEY_SELECT)
        return 0;
    HIDE(self->menu);
    if (SETTINGS()->keepResults)
        PromptMenu_SetQuitTarget((PromptMenu *)OV_PROMPT(EVENT()->overlays), 5);
    else
        PromptMenu_SetQuitTarget((PromptMenu *)OV_PROMPT(EVENT()->overlays), 6);
    PromptMenu_SetQuitArg((PromptMenu *)OV_PROMPT(EVENT()->overlays), 0);
    SHOW(OV_PROMPT(EVENT()->overlays), self->menu, self->menu->player);
    MenuItem_Key(self, key, ev);
    return 1;
}

#define CONTINUECHAMP_VTABLE    (QuadzillaMenuItem_ContinueChampionshipEvent_vtable)

/* 0x002c6430 (52 B) MIT_CONTINUE_CHAMP */
MenuItem *MenuItem_ContinueChampionshipEvent_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = CONTINUECHAMP_VTABLE;
    return self;
}

/* 0x002c6470 (96 B) */
MenuItem *MenuItem_ContinueChampionshipEvent_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = CONTINUECHAMP_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c64d0 (476 B) select: the championship goes on - the event again
   (field_36e clear, or its medal won) or the next round's track loaded
   (the event left at loading state 5) */
int MenuItem_ContinueChampionshipEvent_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    QuadzillaSettings *s;
    s32 again;
    s32 medal;
    u8 round;

    if (key != MENUKEY_SELECT)
        return 0;
    again = SETTINGS()->field_36e;
    medal = Profile_ChampMedal(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass);
    if (again != 0 && medal == 0) {
        EVENT_MENU(EVENT(), ev->device);
        HIDE(self->menu);
        s = SETTINGS();
        round = Profile_ChampRound(s->profiles[0], s->category, s->champClass);
        strcpy(SETTINGS()->track, (char *)SETTINGS()->results[2] + round * 0x100);
        SETTINGS()->trackIndex++;
        EVENT()->loadState = 5;
        EVENT_EXIT(EVENT());
        MenuItem_Key(self, key, ev);
        return 1;
    }
    GO_CALL(EVENT(), EVENT_SLOT_RESTART, void (*)(QuadzillaEvent *))(EVENT());
    QuadzillaOverlayManager_Reset(EVENT()->overlays);
    EVENT_MENU(EVENT(), ev->device);
    HIDE(self->menu);
    MenuItem_Key(self, key, ev);
    return 1;
}

#define CHANGERIDER_VTABLE      (QuadzillaMenuItem_ChangeATVRider_vtable)

/* 0x002c66b0 (52 B) MIT_CHANGE_RIDER */
MenuItem *MenuItem_ChangeATVRider_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = CHANGERIDER_VTABLE;
    return self;
}

/* 0x002c66f0 (96 B) */
MenuItem *MenuItem_ChangeATVRider_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = CHANGERIDER_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6750 (244 B) select: out of the event (with the results kept, to
   the front end's rider page, 7) */
int MenuItem_ChangeATVRider_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    if (key != MENUKEY_SELECT)
        return 0;
    EVENT_MENU(EVENT(), ev->device);
    HIDE(self->menu);
    if (SETTINGS()->keepResults) {
        EVENT()->resultsPage = 7;
        EVENT_EXIT(EVENT());
    } else
        EVENT_EXIT(EVENT());
    MenuItem_Key(self, key, ev);
    return 1;
}

#define QUITTOMENU_VTABLE       (QuadzillaMenuItem_QuitToMenu_vtable)

/* 0x002c6850 (64 B) MIT_QUIT_TO_MENU (0x50 B): the front end's page
   (field_48, 6) */
MenuItem *MenuItem_QuitToMenu_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = QUITTOMENU_VTABLE;
    self->field_48 = 6;
    ITEM_FIELD_4C(self) = 0;
    return self;
}

/* 0x002c6890 (96 B) */
MenuItem *MenuItem_QuitToMenu_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = QUITTOMENU_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c68f0 (240 B) select: the results let go, out of the event to the
   line's page (the championship's medal looked up first when asked) */
int MenuItem_QuitToMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    QuadzillaSettings *s;

    if (key != MENUKEY_SELECT)
        return 0;
    s = SETTINGS();
    if (s->keepResults && ITEM_FIELD_4C(self) != 0 && s->field_36e)
        Profile_ChampMedal(s->profiles[0], s->category, s->champClass);
    SETTINGS()->keepResults = 0;
    HIDE(self->menu);
    EVENT()->resultsPage = self->field_48;
    EVENT_EXIT(EVENT());
    MenuItem_Key(self, key, ev);                /* key (MENUKEY_SELECT here), as the original */
    return 1;
}

#define QUITTOMAIN_VTABLE       (QuadzillaMenuItem_QuitToMainMenuPrompt_vtable)

/* 0x002c69e0 (56 B) MIT_QUIT_TO_MAIN (0x4c B): field_48 set, straight to
   the medal page */
MenuItem *MenuItem_QuitToMainMenuPrompt_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = QUITTOMAIN_VTABLE;
    self->field_48 = 0;
    return self;
}

/* 0x002c6a20 (96 B) */
MenuItem *MenuItem_QuitToMainMenuPrompt_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = QUITTOMAIN_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6a80 (500 B) select (with a chained menu): the chained prompt to
   the main menu (the championship reset at its last round); or, field_48
   set, the prompt dropped, the front end's medal page next (the
   championship reset outside categories 2 and 3); then the chained menu or
   out of the event */
int MenuItem_QuitToMainMenuPrompt_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    QuadzillaSettings *s;
    Menu *next;
    s32 round;
    s32 rounds;
    Menu *prompt;
    Menu *menu;

    round = Profile_ChampRound(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass);
    s = SETTINGS();
    rounds = Profile_ChampRounds(s->profiles[0], s->category, s->champClass);
    menu = self->menu;
    prompt = menu->child;
    switch (key) {
    case MENUKEY_SELECT:
        if (prompt != NULL) {
            MENU_CALL(menu, MENU_SLOT_HIDE, void (*)(Menu *))(menu);
            switch (self->field_48) {
            default:
                EVENT()->resultsPage = 0x36;
                Menu_Unlink(menu->child);
                if (menu->child == prompt)
                    menu->child = NULL;
                s = SETTINGS();
                if (s->category != 3 && s->category != 2)
                    Profile_ResetChamp(s->profiles[0], s->category, s->champClass);
                break;
            case 0:
                PromptMenu_SetQuitTarget((PromptMenu *)menu->child, 1);
                if (SETTINGS()->keepResults)
                    PromptMenu_SetQuitArg((PromptMenu *)menu->child, 1);
                if (round == rounds) {
                    s = SETTINGS();
                    Profile_ResetChamp(s->profiles[0], s->category, s->champClass);
                }
                break;
            }
            next = menu->child;
            if (next != NULL)
                MENU_CALL(next, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(next, menu,
                                                                             self->menu->player);
            else
                EVENT_EXIT(EVENT());
            MenuItem_Key(self, key, ev);
        }
        return 1;
    }
    return 0;
}

#define QUITTOCHAMP_VTABLE      (QuadzillaMenuItem_QuitToChampionshipMenuPrompt_vtable)

/* 0x002c6c80 (52 B) MIT_QUIT_TO_CHAMP */
MenuItem *MenuItem_QuitToChampionshipMenuPrompt_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = QUITTOCHAMP_VTABLE;
    return self;
}

/* 0x002c6cc0 (96 B) */
MenuItem *MenuItem_QuitToChampionshipMenuPrompt_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = QUITTOCHAMP_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6d20 (208 B) select: the chained prompt to the championship's
   menu (5) */
int MenuItem_QuitToChampionshipMenuPrompt_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    Menu *menu;

    if (key != MENUKEY_SELECT)
        return 0;
    menu = self->menu;
    if (menu->child != NULL) {
        MENU_CALL(menu, MENU_SLOT_HIDE, void (*)(Menu *))(menu);
        PromptMenu_SetQuitTarget((PromptMenu *)menu->child, 5);
        if (SETTINGS()->keepResults)
            PromptMenu_SetQuitArg((PromptMenu *)menu->child, 1);
        MENU_CALL(menu->child, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(menu->child, menu,
                                                                            self->menu->player);
        MenuItem_Key(self, key, ev);
    }
    return 1;
}

#define RETURNTOPARENT_VTABLE   (QuadzillaMenuItem_ReturnToParent_vtable)

/* 0x002c6df0 (52 B) MIT_RETURN_TO_PARENT */
MenuItem *MenuItem_ReturnToParent_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = RETURNTOPARENT_VTABLE;
    return self;
}

/* 0x002c6e30 (96 B) */
MenuItem *MenuItem_ReturnToParent_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = RETURNTOPARENT_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6e90 (180 B) select: back to the menu it came from (drawn again,
   any pad) */
int MenuItem_ReturnToParent_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    Menu *parent;

    switch (key) {
    case MENUKEY_SELECT:
        if (self->menu->parent != NULL) {
            HIDE(self->menu);
            self->menu->parent->base.events |= GOEVENT_RENDER_PRE3D | GOEVENT_RENDER3D |
                                               GOEVENT_RENDER_POST3D;
            parent = self->menu->parent;
            MENU_CALL(parent, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(parent, parent->parent, -1);
            MenuItem_Key(self, key, ev);
            return 1;
        }
        break;
    }
    return 0;
}

#define OBJSELECTOR_VTABLE      (QuadzillaMenuItem_ObjectiveSelector_vtable)

/* 0x002c6f50 (60 B) MIT_OBJECTIVE (0x4c B): its objective (s16 at
   field_48, -1) */
MenuItem *MenuItem_ObjectiveSelector_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = OBJSELECTOR_VTABLE;
    *(s16 *)&self->field_48 = -1;
    return self;
}

/* 0x002c6f90 (96 B) */
MenuItem *MenuItem_ObjectiveSelector_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = OBJSELECTOR_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c6ff0 (468 B) start: the quit prompt over the results (the racers
   left off; with the results kept, to the objective results' next page);
   select (not a network client's pad): its objective played, the event
   restarted once the menus are down */
int MenuItem_ObjectiveSelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    GameObject *event = GAME()->event;
    GameObject *ov;
    QuadzillaSettings *s;

    switch (key) {
    case MENUKEY_SELECT:
        s = SETTINGS();
        if (!s->network || (s->network && s->local.host) || (s->network && ev == NULL)) {
            QuadzillaObjectiveEvent_Select((QuadzillaObjectiveEvent *)event, *(s16 *)&self->field_48);
            ((QuadzillaEvent *)event)->ended = 0;
            if (ev != NULL)
                EVENT_MENU((QuadzillaEvent *)event, ev->device);
            ((StuntObjectiveMenu *)self->menu)->restartPending = 1;
            MenuItem_Key(self, key, ev);
            return 1;
        }
        break;
    case MENUKEY_START:
        ((StuntObjectiveMenu *)self->menu)->keepRacers = 1;
        if (SETTINGS()->keepResults) {
            SETTINGS()->keepResults = 0;
            ov = EVENT()->overlays;
            PromptMenu_SetQuitTarget((PromptMenu *)OV_PROMPT(ov),
                                     ((RaceOverMenu *)OV_OBJ_RESULTS(ov))->nextPage);
        } else {
            PromptMenu_SetQuitTarget((PromptMenu *)OV_PROMPT(EVENT()->overlays), 6);
        }
        PromptMenu_SetQuitArg((PromptMenu *)OV_PROMPT(EVENT()->overlays), 0);
        ov = EVENT()->overlays;
        SHOW(OV_PROMPT(ov), (Menu *)OV_RESULTS(ov), self->menu->player);
        HIDE(self->menu);
        MenuItem_Key(self, key, ev);
        return 1;
    }
    return 0;
}

#define VOLSELECTOR_VTABLE      (QuadzillaMenuItem_VolumeSelector_vtable)

/* 0x002c71d0 (112 B) MIT_VOLUME (0x5c B): the sound groups it sets, from
   group */
MenuItem *MenuItem_VolumeSelector_ctor(MenuItem *volatile self, Menu *menu, PSXSoundGroup *group)
{
    MenuItem_ctor(self, menu);
    self->vptr = VOLSELECTOR_VTABLE;
    ContainerList_SoundGroup_ctor(VOLSEL_GROUPS(self));
    ContainerList_SoundGroup_Init(VOLSEL_GROUPS(self), 1, 0x10);
    ContainerList_SoundGroup_Add(VOLSEL_GROUPS(self), group);
    return self;
}

/* 0x002c7240 (116 B) the groups' list freed */
MenuItem *MenuItem_VolumeSelector_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = VOLSELECTOR_VTABLE;
        if (VOLSEL_GROUPS(self) != NULL)
            Mem_FreeUntagged(VOLSEL_GROUPS(self)->items);
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c72c0 (396 B) left / right: the volume down / up by 5 */
int MenuItem_VolumeSelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    PSXSoundGroup *g;
    s32 i;

    switch (key) {
    case MENUKEY_RIGHT:
        for (i = 0; i < VOLSEL_GROUPS(self)->count; i++) {
            g = ContainerList_SoundGroup_Get(VOLSEL_GROUPS(self), i);
            PSXSoundGroup_AdjustVolume(g, 5);
            if (PROFILE0() != NULL) {
                if (g == GAME()->sfxGroup)
                    PROFILE_SFX(PROFILE0()) = GAME()->sfxGroup->base.volume;
                else if (g == GAME()->musicGroup)
                    PROFILE_MUSIC(PROFILE0()) = GAME()->musicGroup->base.volume;
            }
        }
        MenuItem_Key(self, key, ev);
        return 1;
    case MENUKEY_LEFT:
        for (i = 0; i < VOLSEL_GROUPS(self)->count; i++) {
            g = ContainerList_SoundGroup_Get(VOLSEL_GROUPS(self), i);
            PSXSoundGroup_AdjustVolume(g, -5);
            if (PROFILE0() != NULL) {
                if (g == GAME()->sfxGroup)
                    PROFILE_SFX(PROFILE0()) = GAME()->sfxGroup->base.volume;
                else if (g == GAME()->musicGroup)
                    PROFILE_MUSIC(PROFILE0()) = GAME()->musicGroup->base.volume;
            }
        }
        MenuItem_Key(self, key, ev);
        return 1;
    }
    return 0;
}

/* 0x002c7450 (8 B) another group it sets (once) */
void MenuItem_VolumeSelector_AddGroup(MenuItem *self, PSXSoundGroup *group)
{
    ContainerList_SoundGroup_AddUnique(VOLSEL_GROUPS(self), group);
}

#define OVSELECTOR_VTABLE       (QuadzillaMenuItem_OverlaySelector_vtable)

/* 0x002c7460 (56 B) MIT_OVERLAY (0x4c B): its set (field_48, the
   OverlayMenu's) */
MenuItem *MenuItem_OverlaySelector_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = OVSELECTOR_VTABLE;
    self->field_48 = 0;
    return self;
}

/* 0x002c74a0 (96 B) */
MenuItem *MenuItem_OverlaySelector_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = OVSELECTOR_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* an overlay just shown while active: off for now, brought back with the
   menus down (inlined twice) */
static inline void MenuItem_OverlayShown(GameObject *ov, u8 *obj)
{
    if ((OVL_FLAGS(obj) & 1) && (((GameObject *)obj)->flags & GOFLAG_ACTIVE)) {
        GO_CALL(obj, GO_SLOT_DEACTIVATE, void (*)(GameObject *))((GameObject *)obj);
        ContainerList_GameObject_AddUnique(OV_ACTIVATE_LIST(ov), (GameObject *)obj);
    }
}

/* 0x002c7500 (508 B) left / right: its overlays toggled, the settings'
   overlay bits by the first */
int MenuItem_OverlaySelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    GameObject *ov;
    u8 *obj;
    s32 i;
    s32 changed;

    if (key != MENUKEY_LEFT && key != MENUKEY_RIGHT)
        return 0;
    changed = 0;
    ov = EVENT()->overlays;
    for (i = 0; i < OVSEL(self)->overlays.count; i++) {
        obj = (u8 *)ContainerList_MenuOverlay_Get(&OVSEL(self)->overlays, i);
        if (obj == NULL)
            continue;
        BIT_OF(OVL_FLAGS(obj), 0, 0) = !(OVL_FLAGS(obj) & 1);
        changed = 1;
        MenuItem_OverlayShown(ov, obj);
    }
    if (changed) {
        for (i = 0; i < ((Menu *)OV_PAUSE(ov))->itemCount; i++) {
            if (((Menu *)OV_PAUSE(ov))->items[i]->type == MIT_EXIT_MENU) {
                ((Menu *)OV_PAUSE(ov))->items[i]->field_48 = 1;
                break;
            }
        }
    }
    obj = (u8 *)ContainerList_MenuOverlay_Get(&OVSEL(self)->overlays, 0);
    if (!(!(OVL_FLAGS(obj) & 1)))
        SETTINGS()->field_1a15 |= OVSEL(self)->kind;
    else
        SETTINGS()->field_1a15 &= ~OVSEL(self)->kind;
    MenuItem_Key(self, key, ev);
    return 1;
}

#define POSSELECTOR_VTABLE      (QuadzillaMenuItem_PositionOverlaySelector_vtable)

/* 0x002c7700 (56 B) MIT_POSITION_OVERLAY (0x4c B): its set (field_48) */
MenuItem *MenuItem_PositionOverlaySelector_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = POSSELECTOR_VTABLE;
    self->field_48 = 0;
    return self;
}

/* 0x002c7740 (96 B) */
MenuItem *MenuItem_PositionOverlaySelector_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = POSSELECTOR_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* an overlay's shown bit */
static inline void MenuOverlay_SetOn(u8 *obj, s32 on)
{
    BIT_OF(OVL_FLAGS(obj), 0, 0) = on;
}

/* 0x002c77a0 (956 B) left / right: the position overlays' mode cycled
   (none, the player's own, all - those there), its overlays shown by it,
   the settings' bits (8 own, 0x10 all) */
int MenuItem_PositionOverlaySelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    QuadzillaOverlayManager *ov;
    u8 *obj;
    s32 i;
    s32 changed;
    s32 mode;

    if (key != MENUKEY_LEFT && key != MENUKEY_RIGHT)
        return 0;
    ov = (QuadzillaOverlayManager *)EVENT()->overlays;
    changed = 0;
    if (key == MENUKEY_RIGHT) {
        mode = ov->placeMode;
        switch (mode) {
        case 0:
            if (OV_POS_OWN(ov) != 0)
                ov->placeMode = 1;
            else if (ov->hasPositionTexts != 0)
                ov->placeMode = 2;
            break;
        case 1:
            if (ov->hasPositionTexts != 0)
                ov->placeMode = 2;
            else
                ov->placeMode = 0;
            break;
        case 2:
            ov->placeMode = 0;
            break;
        }
    } else {
        mode = ov->placeMode;
        switch (mode) {
        case 0:
            if (ov->hasPositionTexts != 0)
                ov->placeMode = 2;
            else if (OV_POS_OWN(ov) != 0)
                ov->placeMode = 1;
            break;
        case 1:
            ov->placeMode = 0;
            break;
        case 2:
            if (OV_POS_OWN(ov) != 0)
                ov->placeMode = 1;
            else
                ov->placeMode = 0;
            break;
        }
    }
    for (i = 0; i < OVSEL(self)->overlays.count; i++) {
        obj = (u8 *)ContainerList_MenuOverlay_Get(&OVSEL(self)->overlays, i);
        if (obj == NULL)
            continue;
        changed = 1;
        if (OVL_KIND(obj) == 0xb) {
            if (ov->placeMode == 1)
                MenuOverlay_SetOn(obj, 1);
            else
                MenuOverlay_SetOn(obj, 0);
        } else {
            if (ov->placeMode == 2)
                MenuOverlay_SetOn(obj, 1);
            else
                MenuOverlay_SetOn(obj, 0);
        }
        MenuItem_OverlayShown((GameObject *)ov, obj);
    }
    if (changed) {
        for (i = 0; i < ((Menu *)OV_PAUSE(ov))->itemCount; i++) {
            if (((Menu *)OV_PAUSE(ov))->items[i]->type == MIT_EXIT_MENU) {
                ((Menu *)OV_PAUSE(ov))->items[i]->field_48 = 1;
                break;
            }
        }
    }
    mode = ov->placeMode;
    switch (mode) {
    case 1:
        SETTINGS()->field_1a15 |= 8;
        SETTINGS()->field_1a15 &= ~0x10;
        break;
    case 2:
        SETTINGS()->field_1a15 &= ~8;
        SETTINGS()->field_1a15 |= 0x10;
        break;
    case 0:
        SETTINGS()->field_1a15 &= ~8;
        SETTINGS()->field_1a15 &= ~0x10;
        break;
    }
    MenuItem_Key(self, key, ev);
    return 1;
}

#define OVERLAYMENU_ITEM_VTABLE (QuadzillaMenuItem_OverlayMenu_vtable)

/* 0x002c7b60 (52 B) MIT_OVERLAY_MENU */
MenuItem *MenuItem_OverlayMenu_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = OVERLAYMENU_ITEM_VTABLE;
    return self;
}

/* 0x002c7ba0 (96 B) */
MenuItem *MenuItem_OverlayMenu_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = OVERLAYMENU_ITEM_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c7c00 (144 B) select: the overlays' menu over this one (blocked) */
int MenuItem_OverlayMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    switch (key) {
    case MENUKEY_SELECT:
        self->menu->blocked = 1;
        SHOW(OV_OVERLAY_MENU(EVENT()->overlays), self->menu, self->menu->player);
        MenuItem_Key(self, key, ev);
        return 1;
    }
    return 0;
}

#define CAMERALOCK_VTABLE       (QuadzillaMenuItem_CameraLockSelector_vtable)

/* 0x002c7c90 (52 B) MIT_CAMERA_LOCK */
MenuItem *MenuItem_CameraLockSelector_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = CAMERALOCK_VTABLE;
    return self;
}

/* 0x002c7cd0 (96 B) */
MenuItem *MenuItem_CameraLockSelector_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = CAMERALOCK_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c7d30 (168 B) left / right: the menu's player's camera lock
   toggled (the first player's kept in the profile) */
int MenuItem_CameraLockSelector_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    u8 *profile;
    s32 pad;

    switch (key) {
    case MENUKEY_RIGHT:
    case MENUKEY_LEFT:
        if (self->menu->link != NULL) {
            pad = **(s32 **)((u8 *)self->menu->link + 8);
            if (!(pad < 0)) {
                if (!(4 < pad)) {
                    SETTINGS()->field_650[pad] = (SETTINGS()->field_650[pad] != 0) ^ 1;
                    profile = PROFILE0();
                    if (profile != NULL && pad == 0)
                        PROFILE_CAMERA_LOCK(profile) = SETTINGS()->field_650[0];
                    MenuItem_Key(self, key, ev);
                }
            }
        }
        return 1;
    }
    return 0;
}

#define RACEOVERCONTROL_VTABLE  (QuadzillaMenuItem_RaceOverMenuControl_vtable)

/* 0x002c7de0 (52 B) MIT_RACE_OVER_CONTROL */
MenuItem *MenuItem_RaceOverMenuControl_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = RACEOVERCONTROL_VTABLE;
    return self;
}

/* 0x002c7e20 (96 B) */
MenuItem *MenuItem_RaceOverMenuControl_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = RACEOVERCONTROL_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c7e80 (476 B) 0x20: the menu's hidden lines shown / hidden again;
   select: the chained menu, or out of the event (online the host only) */
int MenuItem_RaceOverMenuControl_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    Menu *menu;

    switch (key) {
    case MENUKEY_SELECT:
        menu = self->menu;
        if (menu->child != NULL) {
            MENU_CALL(menu, MENU_SLOT_HIDE, void (*)(Menu *))(menu);
            MENU_CALL(menu->child, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(menu->child, menu,
                                                                                self->menu->player);
            MenuItem_Key(self, key, ev);
        } else {
            if (SETTINGS()->network) {
                if (SETTINGS()->local.host) {
                    EVENT_MENU(EVENT(), ev->device);
                    HIDE(self->menu);
                    EVENT_EXIT(EVENT());
                }
            } else {
                EVENT_MENU(EVENT(), ev->device);
                HIDE(self->menu);
                EVENT_EXIT(EVENT());
            }
            MenuItem_Key(self, key, ev);
        }
        return 1;
    case 0x20:
        MENU_CALL(self->menu, MENU_SLOT_SHOW_HIDDEN, void (*)(Menu *, s32))(self->menu, (u8)!self->menu->hiddenShown);
        MENU_SOUND(2);
        return 1;
    }
    return 0;
}

#define GOTONEXT_VTABLE         (QuadzillaMenuItem_GotoNextMenu_vtable)

/* 0x002c8060 (52 B) MIT_GOTO_NEXT_MENU */
MenuItem *MenuItem_GotoNextMenu_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = GOTONEXT_VTABLE;
    return self;
}

/* 0x002c80a0 (96 B) */
MenuItem *MenuItem_GotoNextMenu_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = GOTONEXT_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c8100 (156 B) select: the chained menu */
int MenuItem_GotoNextMenu_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    Menu *menu;

    switch (key) {
    case MENUKEY_SELECT:
        if (self->menu->child != NULL) {
            HIDE(self->menu);
            menu = self->menu;
            MENU_CALL(menu->child, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(menu->child, menu,
                                                                                menu->player);
            MenuItem_Key(self, key, ev);
            return 1;
        }
        break;
    }
    return 0;
}

#define TRANSFERGHOST_VTABLE    (QuadzillaMenuItem_TransferGhost_vtable)

/* 0x002c81a0 (56 B) MIT_TRANSFER_GHOST (0x4c B): its card slot
   (field_48) */
MenuItem *MenuItem_TransferGhost_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = TRANSFERGHOST_VTABLE;
    self->field_48 = 0;
    return self;
}

/* 0x002c81e0 (96 B) */
MenuItem *MenuItem_TransferGhost_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = TRANSFERGHOST_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c8240 (572 B) select: the card's menu - saving, this lap into the
   slot ("Empty") or over it (asked first); loading, the slot's ghost - the
   card removed shown without it */
int MenuItem_TransferGhost_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    s32 slot;

    if (key != MENUKEY_SELECT)
        return 0;
    {
        if (((GhostMenu *)self->menu)->loading) {
            QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard, PROFILE_CARD_SLOT(PROFILE0()), &slot);
            SHOW((MemoryCardMenu *)OV_CARD(EVENT()->overlays), self->menu, self->menu->player);
            ((MemoryCardMenu *)OV_CARD(EVENT()->overlays))->op = MCM_LOAD;
            if (slot != 1)
                MemoryCardMenu_CardRemoved((MemoryCardMenu *)OV_CARD(EVENT()->overlays));
            else
                MemoryCardMenu_StartLoad((MemoryCardMenu *)OV_CARD(EVENT()->overlays), self->field_48);
            HIDE(self->menu);
        } else {
            QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard, PROFILE_CARD_SLOT(PROFILE0()), &slot);
            SHOW((MemoryCardMenu *)OV_CARD(EVENT()->overlays), self->menu, self->menu->player);
            ((MemoryCardMenu *)OV_CARD(EVENT()->overlays))->op = MCM_SAVE;
            if (slot != 1)
                MemoryCardMenu_CardRemoved((MemoryCardMenu *)OV_CARD(EVENT()->overlays));
            else if (stricmp(GET_TEXT(self->text), "Empty") == 0)
                MemoryCardMenu_StartSave((MemoryCardMenu *)OV_CARD(EVENT()->overlays), self->field_48);
            else
                MemoryCardMenu_AskOverwrite((MemoryCardMenu *)OV_CARD(EVENT()->overlays), self->field_48);
            HIDE(self->menu);
        }
        MenuItem_Key(self, key, ev);
        return 1;
    }
}

#define ENDOFRACESTATS_VTABLE   (QuadzillaMenuItem_EndOfRaceStats_vtable)

/* 0x002c8480 (64 B) MIT_STATS (0x50 B): its column (field_48, from 1) and
   ITEM_FIELD_4C (1; 0 a value line) */
MenuItem *MenuItem_EndOfRaceStats_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = ENDOFRACESTATS_VTABLE;
    self->field_48 = 0;
    ITEM_FIELD_4C(self) = 1;
    return self;
}

/* 0x002c84c0 (96 B) */
MenuItem *MenuItem_EndOfRaceStats_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = ENDOFRACESTATS_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c8520 (16 B) no keys */
int MenuItem_EndOfRaceStats_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    return 0;
}

#define NAMEENTRY_VTABLE        (QuadzillaMenuItem_NameEntry_vtable)

/* 0x002c8530 (148 B) MIT_NAME_ENTRY (0x5c B, a MenuNameEntry) */
MenuItem *MenuItem_NameEntry_ctor(MenuItem *self, Menu *menu)
{
    MenuNameEntry *n = NAME_ENTRY(self);
    s32 i;

    MenuItem_ctor(self, menu);
    self->vptr = NAMEENTRY_VTABLE;
    for (i = 0; i <= 8; i++)
        n->name[i] = 0;
    n->cursor = 0;
    n->racer = 0;
    return self;
}

/* 0x002c85d0 (96 B) */
MenuItem *MenuItem_NameEntry_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = NAMEENTRY_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c8630 (1428 B) select: the name kept in the hall of fame (and as
   the pad's profile's while it is the default "PLAYERn"), then the next
   record's place (its racer's name, its lines) or, none left, the menu
   unchained and the next one (or out of the event); left / right: a letter
   fewer / more (8 at most, a new one "A"); up / down: the letter cycled
   (A-Z, 0-9) */
int MenuItem_NameEntry_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    MenuNameEntry *n = NAME_ENTRY(self);
    ContainerList lines;
    char name[0xf];
    char tag[4];
    Menu *next;
    char *profile;
    u32 len;
    s32 place;
    s32 used;
    s32 i;

    ContainerList_String_ctor(&lines);
    switch (key) {
    case MENUKEY_UP:
        n->name[n->cursor]++;
        if ('Z' < n->name[n->cursor])
            n->name[n->cursor] = '0';
        else if ('9' < n->name[n->cursor] && n->name[n->cursor] < 'A')
            n->name[n->cursor] = 'A';
        SET_TEXT(self->text, n->name);
        MenuItem_Key(self, key, ev);
        Mem_FreeUntagged(lines.items);
        return 1;
    case MENUKEY_DOWN:
        n->name[n->cursor]--;
        if (n->name[n->cursor] < 'A' && '9' < n->name[n->cursor])
            n->name[n->cursor] = '9';
        else if (n->name[n->cursor] < '0')
            n->name[n->cursor] = 'Z';
        SET_TEXT(self->text, n->name);
        MenuItem_Key(self, key, ev);
        Mem_FreeUntagged(lines.items);
        return 1;
    case MENUKEY_LEFT:
        if (n->cursor > 0) {
            n->name[n->cursor] = 0;
            n->cursor--;
            SET_TEXT(self->text, n->name);
            MENUITEM_CALL(self, MENUITEM_SLOT_SELECT, void (*)(MenuItem *))(self);
        }
        MenuItem_Key(self, key, ev);
        Mem_FreeUntagged(lines.items);
        return 1;
    case MENUKEY_RIGHT:
        if (n->cursor < 7) {
            n->cursor++;
            n->name[n->cursor] = 'A';
            SET_TEXT(self->text, n->name);
            MENUITEM_CALL(self, MENUITEM_SLOT_SELECT, void (*)(MenuItem *))(self);
        }
        MenuItem_Key(self, key, ev);
        Mem_FreeUntagged(lines.items);
        return 1;
    case MENUKEY_SELECT:
        snprintf(tag, 3, "@%d", n->racer);
        HallOfFame_SetName(SETTINGS()->hallOfFame, HallOfFame_Kind(), tag, n->name);
        used = 0;
        for (place = 0; place < 4; place++) {
            if (SETTINGS()->padUsed[place])
                used++;
            if (used > ev->device)
                break;
        }
        snprintf(name, 9, "PLAYER%d", place + 1);
        if (stricmp((char *)SETTINGS()->profiles[place], name) == 0) {
            len = strlen(n->name);
            len = (8 < (s32)len) ? 8 : len;
            profile = (char *)SETTINGS()->profiles[place];
            strncpy(profile, n->name, len);
            SETTINGS()->profiles[place]->saveName[len] = 0;
        }
        for (place = n->racer + 1; place < 4; place++) {
            if (HallOfFame_IsRecord((SETTINGS())->hallOfFame, HallOfFame_Kind(), place)) {
                n->racer = place;
                self->menu->player = place;
                MenuItem_NameEntry_SetName(self, QuadzillaUI_RacerName(&place));
                ContainerList_String_Init(&lines, 5, 0x10);
                Menu_ClearStats(self->menu);
                HallOfFame_GetLines(SETTINGS()->hallOfFame, HallOfFame_Kind(), place, &lines);
                for (i = 0; i < lines.count; i++) {
                    SET_TEXT(self->menu->stats[i]->text, ContainerList_String_Get(&lines, i));
                }
                MENU_CALL(self->menu, MENU_SLOT_REFRESH, void (*)(Menu *))(self->menu);
                MenuItem_Key(self, key, ev);
                Mem_FreeUntagged(lines.items);
                return 1;
            }
        }
        next = self->menu->child;
        Menu_Unlink(self->menu);
        HIDE(self->menu);
        if (next != NULL)
            MENU_CALL(next, MENU_SLOT_SHOW, void (*)(Menu *, Menu *, s32))(next, self->menu, -1);
        else
            EVENT_EXIT(EVENT());
        MenuItem_Key(self, key, ev);
        Mem_FreeUntagged(lines.items);
        return 1;
    default:
        Mem_FreeUntagged(lines.items);
        return 0;
    }
    return 1;
}

/* 0x002c8bd0 (148 B) the name edited from name ("A" and blanks without),
   the cursor on its last letter (left there without); selected again */
void MenuItem_NameEntry_SetName(MenuItem *self, const char *name)
{
    MenuNameEntry *n = NAME_ENTRY(self);

    if (name != NULL)
        {
        strncpy(n->name, name, 8);
        n->cursor = strlen(n->name) - 1;
    }
    else
        {
        n->name[0] = 'A';
        n->name[1] = ' ';
        n->name[2] = ' ';
        n->name[3] = ' ';
        n->name[4] = ' ';
        n->name[5] = ' ';
        n->name[6] = ' ';
        n->name[7] = ' ';
    }
    n->name[8] = 0;
    SET_TEXT(self->text, n->name);
    MENUITEM_CALL(self, MENUITEM_SLOT_SELECT, void (*)(MenuItem *))(self);
}

/* 0x002c8c70 (224 B) slot 4: the selection's icons at the letter edited */
void MenuItem_NameEntry_Select(MenuItem *self)
{
    Vec4 pos;
    s32 x;
    float fx;
    s32 i;

    pos = STEXT_CALL(self->text, STEXT_SLOT_GET_POS, Vec4 (*)(ScreenText *))(self->text);
    x = STEXT_CALL(self->text, STEXT_SLOT_CHAR_X, s32 (*)(ScreenText *, s32))(
        self->text, NAME_ENTRY(self)->cursor);
    pos.x = (fx = (float)x) + pos.x;
    if (self->menu->selIcons != NULL) {
        for (i = 0; i < self->menu->selIconCount; i++) {
            VEC2_SET(&self->menu->selIcons[i]->base, pos.x + (float)self->menu->selIconOffsets[i * 2], pos.y + (float)self->menu->selIconOffsets[i * 2 + 1]);
        }
    }
}

#define SAVEWAYPOINTS_VTABLE    (QuadzillaMenuItem_SaveWaypointRace_vtable)

/* 0x002c8d50 (56 B) MIT_SAVE_WAYPOINTS (0x4c B): the course's slot
   (field_48) */
MenuItem *MenuItem_SaveWaypointRace_ctor(MenuItem *self, Menu *menu)
{
    MenuItem_ctor(self, menu);
    self->vptr = SAVEWAYPOINTS_VTABLE;
    self->field_48 = 0;
    return self;
}

/* 0x002c8d90 (96 B) */
MenuItem *MenuItem_SaveWaypointRace_dtor(MenuItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = SAVEWAYPOINTS_VTABLE;
        MenuItem_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002c8df0 (260 B) select: the card's menu saving the enduro's course
   (the card removed shown without it) */
int MenuItem_SaveWaypointRace_Key(MenuItem *self, s32 key, struct ControlEvent *ev)
{
    MemoryCardMenu *card;
    s32 slot;

    if (key != MENUKEY_SELECT)
        return 0;
    QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard, PROFILE_CARD_SLOT(PROFILE0()), &slot);
    card = (MemoryCardMenu *)OV_CARD(EVENT()->overlays);
    SHOW(card, self->menu, self->menu->player);
    if (slot != 1) {
        card = (MemoryCardMenu *)OV_CARD(EVENT()->overlays);
        MemoryCardMenu_CardRemoved(card);
    } else {
        card = (MemoryCardMenu *)OV_CARD(EVENT()->overlays);
        MemoryCardMenu_StartSaveCourse(card, self->field_48, 0);
    }
    HIDE(self->menu);
    MenuItem_Key(self, key, ev);
    return 1;
}

/* ======================================================== the TU's
   ContainerList copies (ContainerList.h's template, a copy per item type) */

static const char kListFile[] = "ContainerList.h";

extern int   ContainerList_GameObject_Grow(ContainerList *self, s32 capacity);  /* 0x001a2590
                                                                                   (SearchMethod.cpp's) */

/* 0x002c8f00 (48 B) */
ContainerList *ContainerList_Place_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002c8f30 (124 B) room for capacity, growing by growBy */
int ContainerList_Place_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002c8fb0 (124 B) item added (grown first when full) */
int ContainerList_Place_Add(ContainerList *self, RacePlace *item)
{
    if (self->count >= self->capacity
        && ContainerList_Place_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = (void *)item;
    self->count++;
    return 1;
}

/* 0x002c9030 (20 B) */
RacePlace *ContainerList_Place_Get(ContainerList *self, s32 i)
{
    return (RacePlace *)self->items[i];
}

/* 0x002c9050 (20 B) the items sorted by compare */
void ContainerList_Place_Sort(ContainerList *self, int (*compare)(const void *, const void *))
{
    qsort(self->items, self->count, 4, compare);
}

/* 0x002c9070 (48 B) */
ContainerList *ContainerList_MenuItem_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002c90a0 (124 B) room for capacity, growing by growBy */
int ContainerList_MenuItem_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002c9120 (124 B) item added (grown first when full) */
int ContainerList_MenuItem_Add(ContainerList *self, MenuItem *item)
{
    if (self->count >= self->capacity
        && ContainerList_MenuItem_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = (void *)item;
    self->count++;
    return 1;
}

/* 0x002c91a0 (20 B) */
MenuItem *ContainerList_MenuItem_Get(ContainerList *self, s32 i)
{
    return (MenuItem *)self->items[i];
}

/* 0x002c91c0 (48 B) */
ContainerList *ContainerList_MenuFont_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002c91f0 (124 B) room for capacity, growing by growBy */
int ContainerList_MenuFont_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002c9270 (196 B) item added unless there already (grown first when full) */
int ContainerList_MenuFont_Add(ContainerList *self, struct ScreenTextFont *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == (void *)item)
            return 0;
    }
    if (!(self->count < self->capacity || ContainerList_MenuFont_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = (void *)item;
        self->count++;
        return 1;
}

/* 0x002c9340 (20 B) */
struct ScreenTextFont *ContainerList_MenuFont_Get(ContainerList *self, s32 i)
{
    return (struct ScreenTextFont *)self->items[i];
}

/* 0x002c9360 (48 B) */
ContainerList *ContainerList_SoundGroup_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002c9390 (124 B) room for capacity, growing by growBy */
int ContainerList_SoundGroup_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002c9410 (124 B) item added (grown first when full) */
int ContainerList_SoundGroup_Add(ContainerList *self, PSXSoundGroup *item)
{
    if (self->count >= self->capacity
        && ContainerList_SoundGroup_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = (void *)item;
    self->count++;
    return 1;
}

/* 0x002c9490 (196 B) item added unless there already (grown first when full) */
int ContainerList_SoundGroup_AddUnique(ContainerList *self, PSXSoundGroup *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == (void *)item)
            return 0;
    }
    if (!(self->count < self->capacity || ContainerList_SoundGroup_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = (void *)item;
        self->count++;
        return 1;
}

/* 0x002c9560 (20 B) */
PSXSoundGroup *ContainerList_SoundGroup_Get(ContainerList *self, s32 i)
{
    return (PSXSoundGroup *)self->items[i];
}

/* 0x002c9580 (48 B) */
ContainerList *ContainerList_MenuOverlay_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002c95b0 (124 B) room for capacity, growing by growBy */
int ContainerList_MenuOverlay_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, kListFile, 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002c9630 (124 B) item added (grown first when full) */
int ContainerList_MenuOverlay_Add(ContainerList *self, void *item)
{
    if (self->count >= self->capacity
        && ContainerList_MenuOverlay_Grow(self, self->count + self->growBy) == 0)
        return 0;
    self->items[self->count] = (void *)item;
    self->count++;
    return 1;
}

/* 0x002c96b0 (20 B) */
void *ContainerList_MenuOverlay_Get(ContainerList *self, s32 i)
{
    return (void *)self->items[i];
}

/* 0x002c96d0 (56 B) emptied (the slots zeroed) */
void ContainerList_MenuOverlay_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x002c9710 (196 B) item added unless there already (grown first when full) */
int ContainerList_GameObject_AddUnique(ContainerList *self, GameObject *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == (void *)item)
            return 0;
    }
    if (!(self->count < self->capacity || ContainerList_GameObject_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = (void *)item;
        self->count++;
        return 1;
}

/* 0x002c97e0 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_Place_Grow(ContainerList *self, s32 n)
{
    void **items;
    void **old;

    if (n <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(n << 2, kListFile, 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* 0x002c9880 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_MenuItem_Grow(ContainerList *self, s32 n)
{
    void **items;
    void **old;

    if (n <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(n << 2, kListFile, 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* 0x002c9920 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_MenuFont_Grow(ContainerList *self, s32 n)
{
    void **items;
    void **old;

    if (n <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(n << 2, kListFile, 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* 0x002c99c0 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_SoundGroup_Grow(ContainerList *self, s32 n)
{
    void **items;
    void **old;

    if (n <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(n << 2, kListFile, 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* 0x002c9a60 (152 B) capacity raised to n (0 when it is already, or the
   block is not had) */
int ContainerList_MenuOverlay_Grow(ContainerList *self, s32 n)
{
    void **items;
    void **old;

    if (n <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(n << 2, kListFile, 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *QuadzillaOverlayTextItem_typeinfo[2] = { "QuadzillaOverlayTextItem", 0 }; /* 0x00438750 */
static const void *QuadzillaMenuItem_typeinfo_bases[] = {    /* 0x00438778 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_typeinfo[2] = { "QuadzillaMenuItem", QuadzillaMenuItem_typeinfo_bases };   /* 0x00438788 */
static const void *QuadzillaMenuItem_SaveWaypointRace_typeinfo_bases[] = { /* 0x00438790 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_SaveWaypointRace_typeinfo[2] = { "QuadzillaMenuItem_SaveWaypointRace", QuadzillaMenuItem_SaveWaypointRace_typeinfo_bases }; /* 0x004387a8 */
static const void *QuadzillaMenuItem_NameEntry_typeinfo_bases[] = { /* 0x004387d0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_NameEntry_typeinfo[2] = { "QuadzillaMenuItem_NameEntry", QuadzillaMenuItem_NameEntry_typeinfo_bases }; /* 0x004387e8 */
static const void *QuadzillaMenuItem_EndOfRaceStats_typeinfo_bases[] = { /* 0x00438820 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_EndOfRaceStats_typeinfo[2] = { "QuadzillaMenuItem_EndOfRaceStats", QuadzillaMenuItem_EndOfRaceStats_typeinfo_bases }; /* 0x00438838 */
static const void *QuadzillaMenuItem_TransferGhost_typeinfo_bases[] = { /* 0x00438860 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_TransferGhost_typeinfo[2] = { "QuadzillaMenuItem_TransferGhost", QuadzillaMenuItem_TransferGhost_typeinfo_bases }; /* 0x00438878 */
static const void *QuadzillaMenuItem_GotoNextMenu_typeinfo_bases[] = { /* 0x004388a0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_GotoNextMenu_typeinfo[2] = { "QuadzillaMenuItem_GotoNextMenu", QuadzillaMenuItem_GotoNextMenu_typeinfo_bases }; /* 0x004388b8 */
static const void *QuadzillaMenuItem_RaceOverMenuControl_typeinfo_bases[] = { /* 0x004388f0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_RaceOverMenuControl_typeinfo[2] = { "QuadzillaMenuItem_RaceOverMenuControl", QuadzillaMenuItem_RaceOverMenuControl_typeinfo_bases }; /* 0x00438908 */
static const void *QuadzillaMenuItem_CameraLockSelector_typeinfo_bases[] = { /* 0x00438940 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_CameraLockSelector_typeinfo[2] = { "QuadzillaMenuItem_CameraLockSelector", QuadzillaMenuItem_CameraLockSelector_typeinfo_bases }; /* 0x00438958 */
static const void *QuadzillaMenuItem_OverlayMenu_typeinfo_bases[] = { /* 0x00438980 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_OverlayMenu_typeinfo[2] = { "QuadzillaMenuItem_OverlayMenu", QuadzillaMenuItem_OverlayMenu_typeinfo_bases }; /* 0x00438998 */
static const void *QuadzillaMenuItem_PositionOverlaySelector_typeinfo_bases[] = { /* 0x004389d0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_PositionOverlaySelector_typeinfo[2] = { "QuadzillaMenuItem_PositionOverlaySelector", QuadzillaMenuItem_PositionOverlaySelector_typeinfo_bases }; /* 0x004389e8 */
static const void *QuadzillaMenuItem_OverlaySelector_typeinfo_bases[] = { /* 0x00438a20 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_OverlaySelector_typeinfo[2] = { "QuadzillaMenuItem_OverlaySelector", QuadzillaMenuItem_OverlaySelector_typeinfo_bases }; /* 0x00438a38 */
static const void *QuadzillaMenuItem_VolumeSelector_typeinfo_bases[] = { /* 0x00438a70 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_VolumeSelector_typeinfo[2] = { "QuadzillaMenuItem_VolumeSelector", QuadzillaMenuItem_VolumeSelector_typeinfo_bases }; /* 0x00438a88 */
static const void *QuadzillaMenuItem_ObjectiveSelector_typeinfo_bases[] = { /* 0x00438ac0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_ObjectiveSelector_typeinfo[2] = { "QuadzillaMenuItem_ObjectiveSelector", QuadzillaMenuItem_ObjectiveSelector_typeinfo_bases }; /* 0x00438ad8 */
static const void *QuadzillaMenuItem_ReturnToParent_typeinfo_bases[] = { /* 0x00438b10 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_ReturnToParent_typeinfo[2] = { "QuadzillaMenuItem_ReturnToParent", QuadzillaMenuItem_ReturnToParent_typeinfo_bases }; /* 0x00438b28 */
static const void *QuadzillaMenuItem_QuitToChampionshipMenuPrompt_typeinfo_bases[] = { /* 0x00438b60 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_QuitToChampionshipMenuPrompt_typeinfo[2] = { "QuadzillaMenuItem_QuitToChampionshipMenuPrompt", QuadzillaMenuItem_QuitToChampionshipMenuPrompt_typeinfo_bases }; /* 0x00438b78 */
static const void *QuadzillaMenuItem_QuitToMainMenuPrompt_typeinfo_bases[] = { /* 0x00438bb0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_QuitToMainMenuPrompt_typeinfo[2] = { "QuadzillaMenuItem_QuitToMainMenuPrompt", QuadzillaMenuItem_QuitToMainMenuPrompt_typeinfo_bases }; /* 0x00438bc8 */
static const void *QuadzillaMenuItem_QuitToMenu_typeinfo_bases[] = { /* 0x00438bf0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_QuitToMenu_typeinfo[2] = { "QuadzillaMenuItem_QuitToMenu", QuadzillaMenuItem_QuitToMenu_typeinfo_bases }; /* 0x00438c08 */
static const void *QuadzillaMenuItem_ChangeATVRider_typeinfo_bases[] = { /* 0x00438c40 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_ChangeATVRider_typeinfo[2] = { "QuadzillaMenuItem_ChangeATVRider", QuadzillaMenuItem_ChangeATVRider_typeinfo_bases }; /* 0x00438c58 */
static const void *QuadzillaMenuItem_ContinueChampionshipEvent_typeinfo_bases[] = { /* 0x00438c90 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_ContinueChampionshipEvent_typeinfo[2] = { "QuadzillaMenuItem_ContinueChampionshipEvent", QuadzillaMenuItem_ContinueChampionshipEvent_typeinfo_bases }; /* 0x00438ca8 */
static const void *QuadzillaMenuItem_QuitEvent_typeinfo_bases[] = { /* 0x00438cd0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_QuitEvent_typeinfo[2] = { "QuadzillaMenuItem_QuitEvent", QuadzillaMenuItem_QuitEvent_typeinfo_bases }; /* 0x00438ce8 */
static const void *QuadzillaMenuItem_MusicTrackChange_typeinfo_bases[] = { /* 0x00438d20 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_MusicTrackChange_typeinfo[2] = { "QuadzillaMenuItem_MusicTrackChange", QuadzillaMenuItem_MusicTrackChange_typeinfo_bases }; /* 0x00438d38 */
static const void *QuadzillaMenuItem_RestartEvent_typeinfo_bases[] = { /* 0x00438d60 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_RestartEvent_typeinfo[2] = { "QuadzillaMenuItem_RestartEvent", QuadzillaMenuItem_RestartEvent_typeinfo_bases }; /* 0x00438d78 */
static const void *QuadzillaMenuItem_ExitMenu_typeinfo_bases[] = { /* 0x00438da0 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)QuadzillaMenuItem_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenuItem_ExitMenu_typeinfo[2] = { "QuadzillaMenuItem_ExitMenu", QuadzillaMenuItem_ExitMenu_typeinfo_bases }; /* 0x00438db8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00438de8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00438e00 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00438e10 */
static const void *QuadzillaMenu_typeinfo_bases[] = {        /* 0x00438e30 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMenu_typeinfo[2] = { "QuadzillaMenu", QuadzillaMenu_typeinfo_bases };       /* 0x00438e48 */
static const void *QuadzillaGhostMenu_typeinfo_bases[] = {   /* 0x00438e50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaGhostMenu_typeinfo[2] = { "QuadzillaGhostMenu", QuadzillaGhostMenu_typeinfo_bases };  /* 0x00438e70 */
static const void *QuadzillaMemoryCardMenu_typeinfo_bases[] = { /* 0x00438ea0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaMemoryCardMenu_typeinfo[2] = { "QuadzillaMemoryCardMenu", QuadzillaMemoryCardMenu_typeinfo_bases }; /* 0x00438ec0 */
static const void *QuadzillaRaceOverMenu_typeinfo_bases[] = { /* 0x00438ef0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRaceOverMenu_typeinfo[2] = { "QuadzillaRaceOverMenu", QuadzillaRaceOverMenu_typeinfo_bases }; /* 0x00438f10 */
static const void *QuadzillaOverlayMenu_typeinfo_bases[] = { /* 0x00438f40 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaOverlayMenu_typeinfo[2] = { "QuadzillaOverlayMenu", QuadzillaOverlayMenu_typeinfo_bases }; /* 0x00438f60 */
static const void *QuadzillaStuntObjectiveMenu_typeinfo_bases[] = { /* 0x00438f90 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaStuntObjectiveMenu_typeinfo[2] = { "QuadzillaStuntObjectiveMenu", QuadzillaStuntObjectiveMenu_typeinfo_bases }; /* 0x00438fb0 */
static const void *QuadzillaPromptMenu_typeinfo_bases[] = {  /* 0x00438fe0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaPromptMenu_typeinfo[2] = { "QuadzillaPromptMenu", QuadzillaPromptMenu_typeinfo_bases }; /* 0x00439000 */
static const void *QuadzillaInGameMenu_typeinfo_bases[] = {  /* 0x00439030 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaMenu_typeinfo, 0, 0, 0,
};
static const void *QuadzillaInGameMenu_typeinfo[2] = { "QuadzillaInGameMenu", QuadzillaInGameMenu_typeinfo_bases }; /* 0x00439050 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *QuadzillaMenuItem_SaveWaypointRace_vtable[] = { /* 0x0045d9b0 */
    (void *)QuadzillaMenuItem_SaveWaypointRace_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_SaveWaypointRace_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_NameEntry_vtable[] = { /* 0x0045d9d0 */
    (void *)QuadzillaMenuItem_NameEntry_typeinfo, 0, (void *)MenuValueText_Refresh, (void *)MenuItem_Create,
    (void *)MenuItem_NameEntry_Key, (void *)MenuItem_Unselect, (void *)MenuItem_NameEntry_Select,
};
void *QuadzillaMenuItem_EndOfRaceStats_vtable[] = { /* 0x0045d9f0 */
    (void *)QuadzillaMenuItem_EndOfRaceStats_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_EndOfRaceStats_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_TransferGhost_vtable[] = { /* 0x0045da10 */
    (void *)QuadzillaMenuItem_TransferGhost_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_TransferGhost_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_GotoNextMenu_vtable[] = { /* 0x0045da30 */
    (void *)QuadzillaMenuItem_GotoNextMenu_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_GotoNextMenu_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_RaceOverMenuControl_vtable[] = { /* 0x0045da50 */
    (void *)QuadzillaMenuItem_RaceOverMenuControl_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_RaceOverMenuControl_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_CameraLockSelector_vtable[] = { /* 0x0045da70 */
    (void *)QuadzillaMenuItem_CameraLockSelector_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_CameraLockSelector_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_OverlayMenu_vtable[] = { /* 0x0045da90 */
    (void *)QuadzillaMenuItem_OverlayMenu_typeinfo, 0, (void *)MenuValueText_Refresh, (void *)MenuItem_Create,
    (void *)MenuItem_OverlayMenu_Key, (void *)MenuItem_Unselect, (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_PositionOverlaySelector_vtable[] = { /* 0x0045dab0 */
    (void *)QuadzillaMenuItem_PositionOverlaySelector_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_PositionOverlaySelector_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_OverlaySelector_vtable[] = { /* 0x0045dad0 */
    (void *)QuadzillaMenuItem_OverlaySelector_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_OverlaySelector_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_VolumeSelector_vtable[] = { /* 0x0045daf0 */
    (void *)QuadzillaMenuItem_VolumeSelector_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_VolumeSelector_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_ObjectiveSelector_vtable[] = { /* 0x0045db10 */
    (void *)QuadzillaMenuItem_ObjectiveSelector_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_ObjectiveSelector_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_ReturnToParent_vtable[] = { /* 0x0045db30 */
    (void *)QuadzillaMenuItem_ReturnToParent_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_ReturnToParent_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_QuitToChampionshipMenuPrompt_vtable[] = { /* 0x0045db50 */
    (void *)QuadzillaMenuItem_QuitToChampionshipMenuPrompt_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_QuitToChampionshipMenuPrompt_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_QuitToMainMenuPrompt_vtable[] = { /* 0x0045db70 */
    (void *)QuadzillaMenuItem_QuitToMainMenuPrompt_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_QuitToMainMenuPrompt_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_QuitToMenu_vtable[] = { /* 0x0045db90 */
    (void *)QuadzillaMenuItem_QuitToMenu_typeinfo, 0, (void *)MenuValueText_Refresh, (void *)MenuItem_Create,
    (void *)MenuItem_QuitToMenu_Key, (void *)MenuItem_Unselect, (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_ChangeATVRider_vtable[] = { /* 0x0045dbb0 */
    (void *)QuadzillaMenuItem_ChangeATVRider_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_ChangeATVRider_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_ContinueChampionshipEvent_vtable[] = { /* 0x0045dbd0 */
    (void *)QuadzillaMenuItem_ContinueChampionshipEvent_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_ContinueChampionshipEvent_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_QuitEvent_vtable[] = { /* 0x0045dbf0 */
    (void *)QuadzillaMenuItem_QuitEvent_typeinfo, 0, (void *)MenuValueText_Refresh, (void *)MenuItem_Create,
    (void *)MenuItem_QuitEvent_Key, (void *)MenuItem_Unselect, (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_MusicTrackChange_vtable[] = { /* 0x0045dc10 */
    (void *)QuadzillaMenuItem_MusicTrackChange_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_MusicTrackChange_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_RestartEvent_vtable[] = { /* 0x0045dc30 */
    (void *)QuadzillaMenuItem_RestartEvent_typeinfo, 0, (void *)MenuValueText_Refresh,
    (void *)MenuItem_Create, (void *)MenuItem_RestartEvent_Key, (void *)MenuItem_Unselect,
    (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_ExitMenu_vtable[] = { /* 0x0045dc50 */
    (void *)QuadzillaMenuItem_ExitMenu_typeinfo, 0, (void *)MenuValueText_Refresh, (void *)MenuItem_Create,
    (void *)MenuItem_ExitMenu_Key, (void *)MenuItem_Unselect, (void *)MenuItem_Select,
};
void *QuadzillaMenuItem_vtable[] = {          /* 0x0045dc70 */
    (void *)QuadzillaMenuItem_typeinfo, 0, (void *)MenuValueText_Refresh, (void *)MenuItem_Create,
    (void *)MenuItem_Key, (void *)MenuItem_Unselect, (void *)MenuItem_Select,
};
void *QuadzillaGhostMenu_vtable[] = {         /* 0x0045dc90 */
    (void *)QuadzillaGhostMenu_typeinfo, 0, (void *)GhostMenu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)Menu_Tick, (void *)GameObject_Slot13,
    (void *)GhostMenu_PrepareGeom, (void *)Menu_RenderPre3D, (void *)Menu_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)Menu_KeyUp, (void *)GhostMenu_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)Menu_Init, (void *)GhostMenu_Show, (void *)GhostMenu_Hide, (void *)Menu_Setup,
    (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select, (void *)Menu_Read,
    (void *)Menu_ShowHidden,
};
void *QuadzillaMemoryCardMenu_vtable[] = {    /* 0x0045dd30 */
    (void *)QuadzillaMemoryCardMenu_typeinfo, 0, (void *)MemoryCardMenu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)MemoryCardMenu_Tick, (void *)GameObject_Slot13,
    (void *)MemoryCardMenu_PrepareGeom, (void *)Menu_RenderPre3D, (void *)Menu_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)Menu_KeyUp,
    (void *)MemoryCardMenu_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Menu_Init, (void *)MemoryCardMenu_Show,
    (void *)MemoryCardMenu_Hide, (void *)Menu_Setup, (void *)Menu_Refresh, (void *)Menu_Unselect,
    (void *)Menu_Select, (void *)Menu_Read, (void *)Menu_ShowHidden,
};
void *QuadzillaRaceOverMenu_vtable[] = {      /* 0x0045ddd0 */
    (void *)QuadzillaRaceOverMenu_typeinfo, 0, (void *)RaceOverMenu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)RaceOverMenu_Tick, (void *)GameObject_Slot13,
    (void *)RaceOverMenu_PrepareGeom, (void *)Menu_RenderPre3D, (void *)Menu_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)Menu_KeyUp,
    (void *)RaceOverMenu_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Menu_Init, (void *)RaceOverMenu_Show, (void *)RaceOverMenu_Hide,
    (void *)Menu_Setup, (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select,
    (void *)RaceOverMenu_Read, (void *)RaceOverMenu_ShowHidden,
};
void *QuadzillaOverlayMenu_vtable[] = {       /* 0x0045de70 */
    (void *)QuadzillaOverlayMenu_typeinfo, 0, (void *)OverlayMenu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)OverlayMenu_Tick, (void *)GameObject_Slot13,
    (void *)OverlayMenu_PrepareGeom, (void *)Menu_RenderPre3D, (void *)Menu_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)Menu_KeyUp,
    (void *)OverlayMenu_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Menu_Init, (void *)OverlayMenu_Show, (void *)OverlayMenu_Hide,
    (void *)Menu_Setup, (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select,
    (void *)OverlayMenu_Read, (void *)Menu_ShowHidden,
};
void *QuadzillaStuntObjectiveMenu_vtable[] = { /* 0x0045df10 */
    (void *)QuadzillaStuntObjectiveMenu_typeinfo, 0, (void *)StuntObjectiveMenu_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)StuntObjectiveMenu_Tick,
    (void *)GameObject_Slot13, (void *)StuntObjectiveMenu_PrepareGeom, (void *)Menu_RenderPre3D,
    (void *)StuntObjectiveMenu_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)Menu_KeyUp, (void *)StuntObjectiveMenu_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)Menu_Init,
    (void *)StuntObjectiveMenu_Show, (void *)StuntObjectiveMenu_Hide, (void *)Menu_Setup,
    (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select, (void *)Menu_Read,
    (void *)Menu_ShowHidden,
};
void *QuadzillaPromptMenu_vtable[] = {        /* 0x0045dfb0 */
    (void *)QuadzillaPromptMenu_typeinfo, 0, (void *)PromptMenu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PromptMenu_Tick, (void *)GameObject_Slot13,
    (void *)PromptMenu_PrepareGeom, (void *)PromptMenu_RenderPre3D, (void *)Menu_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)Menu_KeyUp,
    (void *)PromptMenu_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Menu_Init, (void *)PromptMenu_Show, (void *)PromptMenu_Hide,
    (void *)Menu_Setup, (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select, (void *)Menu_Read,
    (void *)Menu_ShowHidden,
};
void *QuadzillaInGameMenu_vtable[] = {        /* 0x0045e050 */
    (void *)QuadzillaInGameMenu_typeinfo, 0, (void *)InGameMenu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)InGameMenu_Tick, (void *)GameObject_Slot13,
    (void *)InGameMenu_PrepareGeom, (void *)Menu_RenderPre3D, (void *)Menu_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)Menu_KeyUp,
    (void *)InGameMenu_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Menu_Init, (void *)InGameMenu_Show, (void *)InGameMenu_Hide,
    (void *)Menu_Setup, (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select, (void *)Menu_Read,
    (void *)Menu_ShowHidden,
};
void *QuadzillaMenu_vtable[] = {              /* 0x0045e0f0 */
    (void *)QuadzillaMenu_typeinfo, 0, (void *)Menu_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)Menu_Tick, (void *)GameObject_Slot13, (void *)Menu_PrepareGeom,
    (void *)Menu_RenderPre3D, (void *)Menu_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)Menu_KeyUp, (void *)Menu_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)Menu_Init, (void *)Menu_Show,
    (void *)Menu_Hide, (void *)Menu_Setup, (void *)Menu_Refresh, (void *)Menu_Unselect, (void *)Menu_Select,
    (void *)Menu_Read, (void *)Menu_ShowHidden,
};
