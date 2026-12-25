/* QuadzillaUILoadManager.cpp - curated reconstruction of TU
 * "QuadzillaUILoadManager.cpp" (0x255cd0-0x25b9ff, its name at
 * 0x4301d0): QuadzillaUILoadManager (curated/ui_load_manager.h), the
 * states between the front end and the events - the boot's splash images
 * and movies (SCEA, Rainbow, legal, intro, title; the front end and the
 * rider data loaded under them), the front end's loading screen with a tip,
 * the event's loading screen (the track's records, the championship's
 * standing or the objectives, with two tips), the next level's - and the
 * QuadzillaScreen classes that show them.
 * QuadzillaUIGlobalManager.cpp ends before it; QuadzillaUIPages.cpp
 * follows (its bit-packing helpers at 0x25ba00).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/hall_of_fame.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/ui_load_manager.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/ui.h"                 /* QuadzillaUIGlobalManager, UIGM_SLOT_* */
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/text_overlay.h"       /* ScreenText, STEXT_* */
#include "curated/screen_text_font.h"   /* ScreenTextFontManager_* */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/psx_camera.h"         /* PSXCamera_* */
#include "curated/media_control.h"      /* PSXMediaControl */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, strlen, g_renderer */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7cd0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7ce0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7cf0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7d00 (not used) */

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern PSXMediaControl *PSXMediaControl_Load(PSXMediaControl *self, const char *path, s32 arg,
                                             s32 x, s32 y, s32 width, s32 height, s32 unused8, s32 unused9,
                                             float z);                          /* 0x0018a510 */
extern PSXSurfaceShaderList *PSXSurfaceShaderList_ctor(PSXSurfaceShaderList *self); /* 0x001bab60 */
extern void  MaterialTable_RebuildShaders(NamedTable *self);                    /* 0x001d29c0 */
extern struct VideoFXManager *VideoFXManager_ctor(struct VideoFXManager *self, int active); /* 0x001d3a40 */
extern struct VideoFXManager *VideoFXManager_Init(struct VideoFXManager *self, s32 viewports); /* 0x001d3b90 */
extern void  VideoFXManager_InitFades(struct VideoFXManager *self);             /* 0x001d3d20 */
extern int   VideoFXManager_FadeOut(struct VideoFXManager *self, s32 ms, int smooth); /* 0x001d3e20 */
extern int   VideoFXManager_FadeIn(struct VideoFXManager *self, s32 ms, int smooth); /* 0x001d3eb0 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
/* the profiles' and the hall of fame's (QuadzillaUIProfile.cpp, HallOfFame.cpp; not yet
   curated) */

extern char  g_geometryPath[];                  /* 0x004068b0 "geometry\" */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern char  g_uiTextureDir[260];                  /* 0x00406cf0 "ui\frontend\textures\" */
extern char  g_uiGeometryDir[];                 /* 0x00406e00 "ui\frontend\geometry\" */
extern char  g_uiDir[];                         /* 0x00407680 "ui\frontend\" */
extern char  g_startEvtDir[];                   /* 0x00405260 "StartEvt\" */
extern const char *g_loadEventFonts[3];         /* 0x00408640 the event's loading screen's */
/* three font names, copied whole (a 12-byte struct assignment) */
typedef struct FontNames3 { const char *n[3]; } FontNames3;
/* the front end's font list: one name (copied whole) */
typedef struct LoadUIFonts { const char *names[1]; } LoadUIFonts;
LoadUIFonts g_loadUIFont = { { "tradegothic_boldcondensed_22s" } }; /* 0x00408650 the front end's */

static const char kFile[] = "QuadzillaUILoadManager.cpp";

#define QULM_VTABLE             (QuadzillaUILoadManager_vtable)
#define SCREEN_VTABLE           (QuadzillaScreen_vtable)
#define SPLASH_VTABLE           (QuadzillaScreenSplash_vtable)
#define LOADEVENT_VTABLE        (QuadzillaScreenLoadEvent_vtable)
#define LOADUI_VTABLE           (QuadzillaScreenLoadUI_vtable)
#define NEWLEVEL_VTABLE         (QuadzillaScreenLoadNewLevel_vtable)
#define VIDEO_VTABLE            (QuadzillaScreenVideo_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RT_CALL(slot, T)        VIRTUAL_CALL(g_renderer, vtbl50, (slot), T)
#define RT_SLOT_DRAW_TEXTURE    0x18    /* 4 (dst, tex, src, unused) */
#define NT_CALL(t, slot, T)     VIRTUAL_CALL((t), vtbl, (slot), T)
#define TEX_RELEASE(t)          VIRTUAL_CALL((t), vtbl, 0x10, void (*)(TextureMap *))(t)
#define SSL_SLOT_DTOR           0x08    /* the shader list's (vptr at +0x400c) */
#define MC_CALL(m, slot, T)     VIRTUAL_CALL(((GameObject *)(m)), vptr, (slot), T)
#define MC_SLOT_OPEN            0x8c    /* 33: the movie loaded opened and started */
#define MC_SLOT_STOP            0x90    /* 34 */
#define MC_SLOT_IS_PLAYING      0x98    /* 36 */
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define TEXT_LABEL              0xffdac01f      /* a heading's colour */
#define TEXT_WHITE              0xffffffff
#define TEXT_MAX                0x40

/* the profile's fields read here (QuadzillaUIProfile, 0x6c8 B) */
#define PROF_U8(p, off)         (*(u8 *)((u8 *)(p) + (off)))
#define PROF_S32(p, off)        (*(s32 *)((u8 *)(p) + (off)))
#define PROF_OBJECTIVES(p, cat) (((u8 *)((cat) * 0x3c + (u32)(p)))[0x1e0]) /* a category's done */
#define PROF_OBJECTIVES_ALL(p)  PROF_U8(p, 0x294)
#define PROF_TIP28(p)           PROF_S32(p, 0x694)
#define PROF_FEET(p)            PROF_U8(p, 0x6b0)   /* distances in feet */
#define PROF_POINTS(p)          PROF_S32(p, 0x6bc)
#define PROF_TRAINED(p)         PROF_U8(p, 0x6c6)   /* the training done */
/* a hall of fame record (HallOfFame_Find): the fields by offset */
#define HOF_F32(r, off)         (*(float *)((r) + (off)))
#define HOF_S32(r, off)         (*(s32 *)((r) + (off)))
#define HOF_STR(r, off)         ((const char *)((r) + (off)))

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined; as
   Game.cpp's) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

static inline float Timer_MsF(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (float)(n * 57600 + c) * 0.0017361111f;
}

/* the texture and geometry paths saved and set to the front end's
   (inlined) */
static inline void Paths_SetUI(char *savedTex, char *savedGeom)
{
    strcpy(savedTex, g_texturePath);
    strcpy(savedGeom, g_geometryPath);
    snprintf(g_texturePath, 0x104, "%s", g_uiTextureDir);
    snprintf(g_geometryPath, 0x104, "%s", g_uiGeometryDir);
}

/* (inlined) */
static inline void Paths_Restore(const char *savedTex, const char *savedGeom)
{
    strcpy(g_texturePath, savedTex);
    strcpy(g_geometryPath, savedGeom);
}

/* a time as "m:ss.cc" (and the record's limits) (inlined) */
static inline void FormatTime(char *out, float t)
{
    char *p = out;
    s32 cs;

    if (t == 0.0f) {
        strcpy(p, "--:--.--");
    } else if (!(t <= 5999.99f)) {
        strcpy(p, "99:99.99");
    } else if (t < -5999.99f) {
        strcpy(p, "-99:99.99");
    } else {
        FTOI_STORE(cs, t * 100.0f + 0.5f);
        if (cs < 0) {
            *p++ = '-';
            cs = (cs < 0) ? -cs : cs;
        }
        p[0] = (cs / 60000) + '0';
        p[1] = ((cs / 6000) % 10) + '0';
        p[2] = ':';
        p[3] = (((cs / 100) % 60) / 10) + '0';
        p[4] = ((cs / 100) % 10) + '0';
        p[5] = '.';
        p[6] = ((cs % 100) / 10) + '0';
        p[7] = (cs % 10) + '0';
        p[8] = '\0';
    }
}

/* a line of a screen's text: a PSXScreenText made (line: its new) and set
   up at x, y (inlined in each list) */
static inline ScreenText *Text_Make(s32 line, struct ScreenTextFont *font, const char *text, s32 len,
                             float x, float y, s32 justify, u32 color)
{
    ScreenText *t;
    void *p;

    p = Mem_New(0x4c, kFile, line);
    if (p != NULL)
        p = (__typeof__(p))PSXScreenText_ctor(p);
    t = (__typeof__(t))p;
    STEXT_CALL(t, STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
        t, font, NULL, len, text);
    STEXT_CALL(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(t, x, y);
    STEXT_CALL(t, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(t, 1.0f);
    STEXT_CALL(t, STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(t, justify);
    STEXT_CALL(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, color);
    return t;
}

/* a screen text made for a list's line (its new, inlined) */
static inline ScreenText *Text_New(s32 line)
{
    void *p = Mem_New(0x4c, kFile, line);

    if (p != NULL)
        p = (__typeof__(p))PSXScreenText_ctor(p);
    return (ScreenText *)p;
}

/* *dst = (x, y, z, w) through the vector constructor's temporary (inlined) */
static inline void Vec4_Assign(Vec4 *dst, float x, float y, float z, float w)
{
    Vec4 t;

    VEC4_SET(&t, x, y, z, w);
    *dst = t;
}

/* a text's position: the virtual call's arguments in the order the
   original evaluates them (the last first) (inlined) */
static inline void Text_SetPos(float y, float x, ScreenText *t)
{
    STEXT_CALL(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(t, x, y);
}

/* a font's (the font manager's node) (inlined) */
static inline struct ScreenTextFont *Font_Get(const char *name)
{
    FontNode *n = ScreenTextFontManager_Find(GAME()->fonts, name);

    return (n != NULL) ? n->font : NULL;
}

/* the screens' camera on and made the game's (inlined) */
static inline void Camera_Use(QuadzillaUILoadManager *self)
{
    GO_CALL(self->camera, GO_SLOT_ACTIVATE, void (*)(GameObject *))((GameObject *)self->camera);
    VIRTUAL_CALL(&(GAME())->base.base, vptr, GAME_SLOT_SET_CAMERAS, void (*)(Game *, Camera *, Camera *, Camera *, Camera *))(&GAME()->base.base, (Camera *)self->camera, NULL, NULL, NULL);
}

/* ---- QuadzillaUILoadManager ---- */

/* 0x00255cd0 (88 B) the pre-game front end's first page next */
QuadzillaUILoadManager *QuadzillaUILoadManager_ctor(QuadzillaUILoadManager *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = QULM_VTABLE;
    self->screen = NULL;
    self->pending = LM_STATE_NONE;
    self->state = LM_STATE_NONE;
    self->camera = NULL;
    self->uiKind = 6;
    self->uiPage = 1;
    self->fader = NULL;
    return self;
}

/* 0x00255d30 (96 B) */
QuadzillaUILoadManager *QuadzillaUILoadManager_dtor(QuadzillaUILoadManager *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = QULM_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00255d90 (408 B) vtable slot 10: the screens' camera (off), the front
   end's materials, the fades, the game's QuadzillaUIGlobalManager (under
   the world, at the kind and page asked for), faded out */
QuadzillaUILoadManager *QuadzillaUILoadManager_Initialize(QuadzillaUILoadManager *self)
{
    QuadzillaUIGlobalManager *ui;
    char path[0x110];
    void *p;

    p = Mem_New(0x350, kFile, 44);
    if (p != NULL)
        p = (__typeof__(p))PSXCamera_ctor((PSXCamera *)p, 1);
    self->camera = (__typeof__(self->camera))p;
    PSXCamera_Init(self->camera, 640, 448, 1.3333334f);
    GO_CALL(self->camera, GO_SLOT_DEACTIVATE, void (*)(GameObject *))((GameObject *)self->camera);
    snprintf(path, 0x104, "%s%s", g_uiDir, "uimatstr.txt");
    NT_CALL(g_materialTable, NT_SLOT_LOAD_WORDS, void (*)(NamedTable *, const char *))(
        g_materialTable, path);
    GAME()->uiMaterialsLoaded = 1;
    QuadzillaUILoadManager_CreateFader(self);
    snprintf(g_texturePath, 0x104, "%s", g_uiTextureDir);
    snprintf(g_geometryPath, 0x104, "%s", g_uiGeometryDir);
    p = Mem_New(0x198, kFile, 62);
    if (p != NULL)
        p = (__typeof__(p))QuadzillaUIGlobalManager_ctor((QuadzillaUIGlobalManager *)p, 1);
    ui = (__typeof__(ui))p;
    GAME()->uiManager = (GameObject *)ui;
    GO_CALL(GAME()->uiManager, UIGM_SLOT_INIT, void (*)(GameObject *, s32, s32, s32))(
        GAME()->uiManager, self->uiKind, self->uiPage, -1);
    GameObject_AddChild(GAME()->base.base.world, GAME()->uiManager, 0xffffffff);
    VideoFXManager_FadeOut(self->fader, 0, 0);
    GameObject_Self(&self->base);
    return self;
}

/* 0x00255f30 (268 B) the fades made (with the front end's paths), under
   the world. Whether there are */
int QuadzillaUILoadManager_CreateFader(QuadzillaUILoadManager *self)
{
    char savedTex[0x110];
    char savedGeom[0x110];
    void *p;

    if (self->fader == NULL) {
        Paths_SetUI(savedTex, savedGeom);
        p = Mem_New(0x90, kFile, 83);
        if (p != NULL)
            p = (__typeof__(p))VideoFXManager_ctor((struct VideoFXManager *)p, 1);
        if ((self->fader = VideoFXManager_Init((struct VideoFXManager *)p, 1)) != NULL) {
            VideoFXManager_InitFades(self->fader);
            GameObject_AddChild(GAME()->base.base.world, (GameObject *)self->fader, 0xffffffff);
        }
        Paths_Restore(savedTex, savedGeom);
    }
    return self->fader != NULL;
}

/* 0x00256040 (88 B) the fades unlinked and released. Whether they are
   gone */
int QuadzillaUILoadManager_DestroyFader(QuadzillaUILoadManager *self)
{
    if (self->fader != NULL) {
        GameObject_Unlink((GameObject *)self->fader);
        GO_CALL(self->fader, GO_SLOT_RELEASE, int (*)(GameObject *))((GameObject *)self->fader);
        self->fader = NULL;
    }
    return self->fader == NULL;
}

/* 0x002560a0 (112 B) *image (released first) read from path (8888). Whether
   it was */
int QuadzillaUILoadManager_LoadImage(QuadzillaUILoadManager *self, const char *path,
                                     TextureMap **image)
{
    if (*image != NULL)
        TEX_RELEASE(*image);
    *image = PSXTexMap_Load(path, TEXFMT_8888, 0);
    if (*image != NULL)
        return 1;
    return 0;
}

/* 0x00256110 (2316 B) vtable slot 12: a state asked for begun (the
   renderer synced first): the screen shown before removed, the next one
   made (the resource packs its images are in opened around it), the
   front end, the event and the camera switched; a state with nothing to
   show unlinks the manager */
int QuadzillaUILoadManager_Tick(QuadzillaUILoadManager *self, float dt)
{
    char path[0x110];
    s32 quick;
    void *p;

    if (self->pending != LM_STATE_NONE) {
        self->state = self->pending;
        self->pending = LM_STATE_NONE;
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        switch (self->state) {
        case LM_STATE_CLOSE:
            QuadzillaUILoadManager_RemoveScreen(self);
            GameObject_Unlink(&self->base);
            break;
        case LM_STATE_TO_UI:
            QuadzillaUILoadManager_RemoveScreen(self);
            GO_CALL(self->camera, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
                (GameObject *)self->camera);
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            QuadzillaSettings_BackPage(SETTINGS(), &self->uiKind, &self->uiPage);
            quick = QuadzillaGame_StartUI(GAME(), self->uiKind, self->uiPage);
            QuadzillaGame_ShowPage(GAME(), self->uiKind, self->uiPage, quick);
            GameObject_Unlink(&self->base);
            break;
        case LM_STATE_RESET_UI:
            QuadzillaUILoadManager_RemoveScreen(self);
            GO_CALL(self->camera, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
                (GameObject *)self->camera);
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            GO_CALL(GAME()->uiManager, UIGM_SLOT_SHUTDOWN, void (*)(GameObject *))(GAME()->uiManager);
            GO_CALL(GAME()->uiManager, UIGM_SLOT_SETUP, void (*)(GameObject *, s32, s32))(
                GAME()->uiManager, self->uiKind, self->uiPage);
            GameObject_Unlink(&self->base);
            break;
        case LM_STATE_START_EVENT:
            QuadzillaUILoadManager_RemoveScreen(self);
            GO_CALL(self->camera, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
                (GameObject *)self->camera);
            if (GAME()->uiManager != NULL)
                QuadzillaGame_EndUI(GAME());
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            ResourcePack_Mark(0x20, NULL);
            QuadzillaGame_StartEvent(GAME());
            GameObject_Unlink(&self->base);
            break;
        case LM_STATE_LEGAL:
            QuadzillaUILoadManager_RemoveScreen(self);
            Camera_Use(self);
            ResourcePack_Open("ui\\Resource\\legal", 0x4000, 0, 0, 0, 0, 0);
            p = Mem_New(0x158, kFile, 216);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenSplash_ctor((QuadzillaScreenSplash *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenSplash_Init((QuadzillaScreenSplash *)self->screen, 5.0f, self, "legal.pst",
                                       LM_STATE_TITLE, 0);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            ResourcePack_Close("ui\\Resource\\legal", 0x4000, 0, 0);
            break;
        case LM_STATE_TITLE:
            QuadzillaUILoadManager_RemoveScreen(self);
            ResourcePack_Open("ui\\Resource\\title", 0x8000, 0, 0, 0, 0, 0);
            p = Mem_New(0x158, kFile, 228);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenSplash_ctor((QuadzillaScreenSplash *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenSplash_Init((QuadzillaScreenSplash *)self->screen, 5.0f, self, "title.pst",
                                       LM_STATE_INTRO, 0);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            ResourcePack_Close("ui\\Resource\\title", 0x8000, 0, 0);
            break;
        case LM_STATE_LOAD_UI:
            QuadzillaUILoadManager_RemoveScreen(self);
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            Camera_Use(self);
            GAME()->base.base.stage = GAMESTAGE_INIT;
            ResourcePack_Open("ui\\Resource\\loadui", 0x10000, 0, 0, 0, 0, 0);
            p = Mem_New(0x58, kFile, 249);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenLoadUI_ctor((QuadzillaScreenLoadUI *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenLoadUI_Init((QuadzillaScreenLoadUI *)self->screen, self);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            ResourcePack_Close("ui\\Resource\\loadui", 0x10000, 0, 0);
            GAME()->base.base.stage = GAMESTAGE_TICK;
            break;
        case LM_STATE_SHOW_UI:
            QuadzillaUILoadManager_RemoveScreen(self);
            GO_CALL(self->camera, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
                (GameObject *)self->camera);
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            QuadzillaGame_ShowPage(GAME(), self->uiKind, self->uiPage, 1);
            GO_CALL(GAME()->uiManager, GO_SLOT_ACTIVATE, void (*)(GameObject *))(GAME()->uiManager);
            GameObject_Unlink(&self->base);
            break;
        case LM_STATE_LOAD_EVENT:
            /* (the screen shown is not removed, as the original) */
            if (GAME()->uiManager != NULL)
                QuadzillaGame_EndUI(GAME());
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
            QuadzillaUILoadManager_DestroyFader(self);
            ResourcePack_Open("StartEvt", 4, 0, 0, 0, 1, 0);
            snprintf(path, 0x104, "%smatstr.txt", g_startEvtDir);
            NT_CALL(g_materialTable, NT_SLOT_LOAD_WORDS, void (*)(NamedTable *, const char *))(
                g_materialTable, path);
            GAME()->uiMaterialsLoaded = 0;
            Camera_Use(self);
            p = Mem_New(0x60, kFile, 301);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenLoadEvent_ctor((QuadzillaScreenLoadEvent *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenLoadEvent_Init((QuadzillaScreenLoadEvent *)self->screen, self);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            break;
        case LM_STATE_SCEA:
            QuadzillaUILoadManager_RemoveScreen(self);
            GO_CALL(GAME()->uiManager, UIGM_SLOT_SHUTDOWN, void (*)(GameObject *))(GAME()->uiManager);
            self->uiKind = 5;
            Camera_Use(self);
            ResourcePack_Open("ui\\Resource\\scea", 0x100000, 0, 0, 0, 0, 0);
            p = Mem_New(0x158, kFile, 318);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenSplash_ctor((QuadzillaScreenSplash *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenSplash_Init((QuadzillaScreenSplash *)self->screen, 3.0f, self, "scea.pst",
                                       LM_STATE_RAINBOW, 0);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            ResourcePack_Close("ui\\Resource\\scea", 0x100000, 0, 0);
            break;
        case LM_STATE_RAINBOW:
            QuadzillaUILoadManager_RemoveScreen(self);
            p = Mem_New(0x158, kFile, 328);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenVideo_ctor((QuadzillaScreenVideo *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenVideo_Init((QuadzillaScreenVideo *)self->screen, self,
                                      "ui\\frontend\\video\\Rainbow.pss", LM_STATE_LEGAL, 1);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            break;
        case LM_STATE_INTRO:
            QuadzillaUILoadManager_RemoveScreen(self);
            p = Mem_New(0x158, kFile, 336);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenVideo_ctor((QuadzillaScreenVideo *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenVideo_Init((QuadzillaScreenVideo *)self->screen, self,
                                      "ui\\frontend\\video\\Intro.pss", LM_STATE_SHOW_UI, 1);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            break;
        case LM_STATE_NEW_LEVEL:
            /* (the screen shown is not removed, as the original) */
            if (GAME()->event != NULL)
                QuadzillaGame_EndEvent(GAME());
            if (GAME()->uiManager != NULL)
                GameObject_Unlink(GAME()->uiManager);
            Camera_Use(self);
            p = Mem_New(0x48, kFile, 353);
            if (p != NULL)
                p = (__typeof__(p))&QuadzillaScreenLoadNewLevel_ctor((QuadzillaScreenLoadNewLevel *)p, 1)->base;
            self->screen = (__typeof__(self->screen))p;
            QuadzillaScreenLoadNewLevel_Init((QuadzillaScreenLoadNewLevel *)self->screen, self);
            GameObject_AddChild(&self->base, &self->screen->base, 0xffffffff);
            break;
        case LM_STATE_NONE:
        case LM_STATE_7:
            break;
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x00256a20 (56 B) state begun at the next Tick (the manager put back
   under the world) */
void QuadzillaUILoadManager_SetState(QuadzillaUILoadManager *self, s32 state)
{
    self->pending = state;
    if (self->base.parent == NULL)
        GameObject_AddChild(GAME()->base.base.world, &self->base, 0xffffffff);
}

/* 0x00256a60 (8 B) */
s32 QuadzillaUILoadManager_GetState(QuadzillaUILoadManager *self)
{
    return self->state;
}

/* 0x00256a70 (76 B) the screen shown unlinked and released */
void QuadzillaUILoadManager_RemoveScreen(QuadzillaUILoadManager *self)
{
    if (self->screen != NULL) {
        GameObject_Unlink(&self->screen->base);
        GO_CALL(self->screen, GO_SLOT_RELEASE, int (*)(GameObject *))(&self->screen->base);
        self->screen = NULL;
    }
}

/* ---- QuadzillaScreen ---- */

/* 0x00256ac0 (64 B) */
QuadzillaScreen *QuadzillaScreen_ctor(QuadzillaScreen *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SCREEN_VTABLE;
    self->owner = NULL;
    self->image = NULL;
    self->time = 0.0f;
    return self;
}

/* 0x00256b00 (132 B) the image released */
QuadzillaScreen *QuadzillaScreen_dtor(QuadzillaScreen *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SCREEN_VTABLE;
        if (self->image != NULL) {
            TEX_RELEASE(self->image);
            self->image = NULL;
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00256b90 (100 B) owner's; "ui\frontend\textures\<name>" read; the
   renderer's clear left to the image */
QuadzillaScreen *QuadzillaScreen_SetImage(QuadzillaScreen *self, QuadzillaUILoadManager *owner,
                                          const char *name)
{
    char path[0x110];

    g_renderer->field_2c = 0;
    self->owner = owner;
    snprintf(path, 0x104, "%s%s", g_uiTextureDir, name);
    QuadzillaUILoadManager_LoadImage(self->owner, path, &self->image);
    return self;
}

/* 0x00256c00 (8 B) vtable slot 12 (the inline's copy) */
int QuadzillaScreen_Tick(QuadzillaScreen *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* 0x00256c10 (60 B) the image drawn over the screen */
void QuadzillaScreen_Draw(QuadzillaScreen *self)
{
    if (self->image != NULL)
        RT_CALL(RT_SLOT_DRAW_TEXTURE, int (*)(Renderer *, s32 *, TextureMap *, s32 *, s32))(
            g_renderer, NULL, self->image, NULL, 0);
}

/* ---- QuadzillaScreenSplash ---- */

/* 0x00256c50 (84 B) */
QuadzillaScreenSplash *QuadzillaScreenSplash_ctor(QuadzillaScreenSplash *self, int active)
{
    QuadzillaScreen_ctor(&self->base, active);
    self->base.base.vptr = SPLASH_VTABLE;
    self->frames = 0;
    self->next = -1;
    self->duration = 1.0f;
    self->skippable = 1;
    self->loaded = 0;
    return self;
}

/* 0x00256cb0 (108 B) the screen's dtor run twice (as the original) */
QuadzillaScreenSplash *QuadzillaScreenSplash_dtor(QuadzillaScreenSplash *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SPLASH_VTABLE;
        QuadzillaScreen_dtor(&self->base, -1);
        QuadzillaScreen_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00256d20 (204 B) name shown for duration s, then next (a key skips
   to it when skippable); faded out until drawn */
QuadzillaScreenSplash *QuadzillaScreenSplash_Init(QuadzillaScreenSplash *self, float duration,
                                                  QuadzillaUILoadManager *owner, const char *name,
                                                  s32 next, s32 skippable)
{
    u32 n;

    n = strlen(name);
    n = (0x103 < (s32)n) ? 0x103 : n;
    strncpy(self->name, name, n);
    self->name[n] = '\0';
    self->duration = duration;
    self->skippable = skippable;
    self->next = next;
    QuadzillaScreen_SetImage(&self->base, owner, self->name);
    VideoFXManager_FadeOut(self->base.owner->fader, 0, 0);
    return self;
}

/* the work done under a splash once it is up, its time not counted
   against the splash (inlined three times) */
static inline void Splash_Work(QuadzillaScreenSplash *self, s32 state)
{
    char savedTex[0x110];
    char savedGeom[0x110];
    u32 start;
    u32 end;

    start = Timer_Ms();
    if (state == LM_STATE_SCEA)
        QuadzillaGame_LoadRiderMotions(GAME());
    Paths_SetUI(savedTex, savedGeom);
    GAME()->base.base.stage = GAMESTAGE_INIT;
    if (state == LM_STATE_SCEA) {
        QuadzillaGame_LoadInfo(GAME(), 0, 0, 1);
    } else if (state == LM_STATE_LEGAL) {
        QuadzillaGame_LoadInfo(GAME(), 1, 1, 0);
    } else {
        QuadzillaSettings_BackPage(SETTINGS(), &self->base.owner->uiKind,
                                   &self->base.owner->uiPage);
        QuadzillaGame_StartUI(GAME(), self->base.owner->uiKind, self->base.owner->uiPage);
        GO_CALL(GAME()->uiManager, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(GAME()->uiManager);
    }
    self->loaded = 1;
    Paths_Restore(savedTex, savedGeom);
    GAME()->base.base.stage = GAMESTAGE_TICK;
    end = Timer_Ms();
    self->base.time += (float)(end - start) / 1000.0f;
}

/* Splash_Work into the caller's buffers (inlined) */
static inline void Splash_Work_In(char *savedTex, char *savedGeom, QuadzillaScreenSplash *self, s32 state)
{
    u32 start;
    u32 end;

    start = Timer_MsF();
    if (state == LM_STATE_SCEA)
        QuadzillaGame_LoadRiderMotions(GAME());
    Paths_SetUI(savedTex, savedGeom);
    GAME()->base.base.stage = GAMESTAGE_INIT;
    if (state == LM_STATE_SCEA) {
        QuadzillaGame_LoadInfo(GAME(), 0, 0, 1);
    } else if (state == LM_STATE_LEGAL) {
        QuadzillaGame_LoadInfo(GAME(), 1, 1, 0);
    } else {
        QuadzillaSettings_BackPage(SETTINGS(), &self->base.owner->uiKind,
                                   &self->base.owner->uiPage);
        QuadzillaGame_StartUI(GAME(), self->base.owner->uiKind, self->base.owner->uiPage);
        GO_CALL(GAME()->uiManager, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(GAME()->uiManager);
    }
    self->loaded = 1;
    Paths_Restore(savedTex, savedGeom);
    GAME()->base.base.stage = GAMESTAGE_TICK;
    end = Timer_MsF();
    self->base.time += (float)(end - start) / 1000.0f;
}

/* 0x00256df0 (2176 B) vtable slot 12: once drawn (each buffer), under
   SCEA the riders' motions and the info, under legal the info, under the
   title the front end; past its duration the next state, faded out */
int QuadzillaScreenSplash_Tick(QuadzillaScreenSplash *self, float dt)
{
    char savedTex[0x110];
    char savedGeom[0x110];
    s32 state;

    if (self->frames >= g_renderer->bufferCount) {
        state = QuadzillaUILoadManager_GetState(self->base.owner);
        if (state == LM_STATE_SCEA && !self->loaded) {
            Splash_Work_In(savedTex, savedGeom, self, LM_STATE_SCEA);
        } else {
            state = QuadzillaUILoadManager_GetState(self->base.owner);
            if (state == LM_STATE_LEGAL && !self->loaded) {
                Splash_Work_In(savedTex, savedGeom, self, LM_STATE_LEGAL);
            } else {
                state = QuadzillaUILoadManager_GetState(self->base.owner);
                if (state == LM_STATE_TITLE && !self->loaded)
                    Splash_Work_In(savedTex, savedGeom, self, LM_STATE_TITLE);
            }
        }
    }
    self->base.time += dt;
    if (self->base.time > self->duration) {
        QuadzillaUILoadManager_SetState(self->base.owner, self->next);
        VideoFXManager_FadeOut(self->base.owner->fader, 500, 0);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x00257670 (136 B) vtable slot 15: the image drawn into each buffer;
   faded in at the last but one */
int QuadzillaScreenSplash_RenderPre3D(QuadzillaScreenSplash *self)
{
    if (self->frames < g_renderer->bufferCount) {
        QuadzillaScreen_Draw(&self->base);
        self->frames++;
        if (self->frames == g_renderer->bufferCount - 1)
            VideoFXManager_FadeIn(self->base.owner->fader, 500, 0);
    }
    return GameObject_RenderPre3D(&self->base.base);
}

/* 0x00257700 (112 B) vtable slot 23: skippable, a key moves on */
int QuadzillaScreenSplash_KeyDown(QuadzillaScreenSplash *self, s32 a, s32 b)
{
    if (self->skippable) {
        QuadzillaUILoadManager_SetState(self->base.owner, self->next);
        VideoFXManager_FadeOut(self->base.owner->fader, 500, 0);
    }
    return GameObject_KeyDown(&self->base.base, a, b);
}

/* ---- QuadzillaScreenLoadEvent ---- */

/* 0x00257770 (80 B) */
QuadzillaScreenLoadEvent *QuadzillaScreenLoadEvent_ctor(QuadzillaScreenLoadEvent *self,
                                                        int active)
{
    QuadzillaScreen_ctor(&self->base, active);
    self->base.base.vptr = LOADEVENT_VTABLE;
    self->frames = 0;
    self->texts = NULL;
    self->body = NULL;
    self->info = NULL;
    self->track = NULL;
    self->heading = NULL;
    self->textCount = 0;
    return self;
}

/* 0x002577c0 (324 B) the texts deleted, the surface shader list and the
   fonts dropped */
QuadzillaScreenLoadEvent *QuadzillaScreenLoadEvent_dtor(QuadzillaScreenLoadEvent *self,
                                                        short flag)
{
    ScreenText *t;
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = LOADEVENT_VTABLE;
        QuadzillaScreen_dtor(&self->base, -1);
        if (self->texts != NULL) {
            for (i = 0; i < self->textCount; i++) {
                t = self->texts[i];
                if (t != NULL) {
                    if (t != NULL)
                        STEXT_CALL(t, STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(t, 1);
                    self->texts[i] = NULL;
                }
            }
        }
        if (self->texts != NULL) {
            Mem_Free(self->texts, kFile, 728);
            self->texts = NULL;
        }
        if (g_surfaceShaderList != NULL) {
            if (g_surfaceShaderList != NULL)
                VIRTUAL_CALL(g_surfaceShaderList, vptr, SSL_SLOT_DTOR, void (*)(PSXSurfaceShaderList *, s32))(
                    g_surfaceShaderList, 1);
            g_surfaceShaderList = NULL;
        }
        ScreenTextFontManager_Clear(GAME()->fonts);
        QuadzillaScreen_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00257910 (1488 B) the fades, the surface shaders, the fonts; the
   texts by the event: "Now Loading..." only (no profile or hall of fame,
   or the training not done), the objectives' scores or progress, the
   track's info and tips (the variants and the other kinds), the race
   records or the championship's standing; the image "ld_<track>" (the
   freestyle tracks share "_nat" and "_ob" ones; the training track's
   when it is next) from the "LdScreen" pack */
QuadzillaScreenLoadEvent *QuadzillaScreenLoadEvent_Init(QuadzillaScreenLoadEvent *self,
                                                        QuadzillaUILoadManager *owner)
{
    QuadzillaSettings *s;
    u8 bonus;
    s32 single;
    ParameterBlock *tips;
    char name[0x108];
    char *p;
    void *mem;
    void *prof;
    s32 type;
    u8 training;

    GAME()->base.base.stage = GAMESTAGE_INIT;
    QuadzillaUILoadManager_CreateFader(owner);
    if (g_surfaceShaderList == NULL && (mem = Mem_New(0x402c, kFile, 753)) != NULL)
        PSXSurfaceShaderList_ctor((PSXSurfaceShaderList *)mem);
    tips = (__typeof__(tips))Mem_New(0x440, kFile, 756);
    if (tips != NULL)
        tips = (__typeof__(tips))ParameterBlock_ctor((ParameterBlock *)tips);
    ParameterBlock_Open(tips, "ui\\frontend\\etips.txt", 0);
    const char *names[3] = { "tradegothic_boldcondensed_22s", "tradegothic_bci_neg1fs_32ds",
                             "tradegothic_boldcondensed_32s" };
    ScreenTextFontManager_LoadFonts(GAME()->fonts, 3, names, 0);
    self->body = Font_Get(names[0]);
    self->info = Font_Get(names[0]);
    self->track = Font_Get(names[0]);
    self->heading = Font_Get(names[1]);
    self->value = Font_Get(names[2]);

    s = SETTINGS();
    type = s->eventType;
    bonus = type == EVENT_LONG_ENDURO && s->field_1c == 1;
    single = s->mode == 1;
    if (s->hallOfFame != NULL && (prof = s->profiles[0]) != NULL) {
        if (type == EVENT_OBJECTIVE) {
            if (s->keepResults) {
                self->textCount = 11;
                self->texts = (ScreenText **)Mem_Calloc(11, 4, kFile, 779);
                QuadzillaScreenLoadEvent_Objectives(self);
            } else {
                if (!PROF_TRAINED(prof)) {
                    self->textCount = 1;
                    self->texts = (ScreenText **)Mem_Calloc(1, 4, kFile, 785);
                    QuadzillaScreenLoadEvent_NowLoading(self);
                } else {
                    self->textCount = 16;
                    self->texts = (ScreenText **)Mem_Calloc(16, 4, kFile, 790);
                    QuadzillaScreenLoadEvent_ObjectiveRecords(self);
                }
            }
        } else if (!bonus && !single && ((u32)type <= EVENT_LONG_ENDURO || type == EVENT_NATIONAL || type == EVENT_SUPERCROSS || type == EVENT_STADIUM)) {
            if (s->keepResults) {
                self->textCount = 16;
                self->texts = (ScreenText **)Mem_Calloc(16, 4, kFile, 803);
                QuadzillaScreenLoadEvent_Championship(self);
            } else if (!PROF_TRAINED(prof)) {
                self->textCount = 1;
                self->texts = (ScreenText **)Mem_Calloc(1, 4, kFile, 809);
                QuadzillaScreenLoadEvent_NowLoading(self);
            } else {
                self->textCount = 17;
                self->texts = (ScreenText **)Mem_Calloc(17, 4, kFile, 814);
                QuadzillaScreenLoadEvent_RaceRecords(self);
            }
        } else {
            if (!PROF_TRAINED(prof) || s->category == 13) {
                self->textCount = 1;
                self->texts = (ScreenText **)Mem_Calloc(1, 4, kFile, 821);
                QuadzillaScreenLoadEvent_NowLoading(self);
            } else {
                self->textCount = 14;
                self->texts = (ScreenText **)Mem_Calloc(14, 4, kFile, 826);
                QuadzillaScreenLoadEvent_TrackInfo(self, bonus, single, tips);
            }
        }
    }
    if (tips != NULL)
        ParameterBlock_dtor(tips, 1);
    RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    VideoFXManager_FadeOut(owner->fader, 0, 0);
    ResourcePack_Suspend(1, 0);
    ResourcePack_Open("LdScreen", 0, 0, 0, 0, 0, 0);
    strcpy(name, "ld_");
    prof = SETTINGS()->profiles[0];
    training = 0;
    if (prof != NULL && !PROF_TRAINED(prof) && !SETTINGS()->keepResults) {
        training = 1;
        GAME()->training = 1;
    }
    QuadzillaSettings_GetTrackName(SETTINGS(), name + 3, 0x104);
    p = strstr(name, "_fr");
    if (p != NULL) {
        strcpy(p, (strstr(name, "ld_n") != NULL || strstr(name, "ld_s") != NULL) ? "_nat" : "_ob");
    }
    if (training)
        strcpy(name, "ld_t00_tr");
    QuadzillaScreen_SetImage(&self->base, owner, name);
    ResourcePack_Close("LdScreen", 0, 0, 0);
    ResourcePack_Resume(1, 0);
    QuadzillaScreenLoadEvent_LoadPending(self);
    return self;
}

/* 0x00257ee0 (476 B) "Now Loading..." at the top left */
void QuadzillaScreenLoadEvent_NowLoading(QuadzillaScreenLoadEvent *self)
{
    s32 justify;
    u32 color;
    s32 i;
    struct ScreenTextFont *font;
    char text[TEXT_MAX];
    Vec4 pos;
    float scale;

    VU0_SET_DEFAULT(&pos);
    for (i = 0; i < self->textCount; i++) {
        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        color = TEXT_WHITE;
        font = self->body;
        switch (i) {
        case 0:
            snprintf(text, TEXT_MAX, "Now Loading...");
            font = self->heading;
            Vec4_Assign(&pos, 25.0f, 24.0f, 0.0f, 1.0f);
            break;
        }
        self->texts[i] = Text_New(902);
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, strlen(text) + 1, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], color);
    }
}

/* 0x002580c0 (1276 B) the track's screen: its name and category, "Now
   Loading...", the difficulty (or a bonus race's number), "Tips:" and two
   tips' lines (the four of each below it) */
void QuadzillaScreenLoadEvent_TrackInfo(QuadzillaScreenLoadEvent *self, u8 bonus, s32 practice,
                                        struct ParameterBlock *tips)
{
    s32 size;
    QuadzillaSettings *s;
    char text[TEXT_MAX];
    Vec4 pos;
    float scale;
    s32 justify;
    u32 color;
    s32 i;
    struct ScreenTextFont *font;
    u32 n;

    VU0_SET_DEFAULT(&pos);
    for (i = 0; i < self->textCount; i++) {
        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        font = self->body;
        color = TEXT_WHITE;
        switch (i) {
        case 8:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[1]);
            Vec4_Assign(&pos, 385.0f, 73.0f, 0.0f, 1.0f);
            font = self->track;
            break;
        case 9:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[0]);
            Vec4_Assign(&pos, 25.0f, 267.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        case 10:
            snprintf(text, TEXT_MAX, "Now Loading...");
            font = self->heading;
            Vec4_Assign(&pos, 25.0f, 24.0f, 0.0f, 1.0f);
            break;
        case 11:
            snprintf(text, TEXT_MAX, "Track:");
            Vec4_Assign(&pos, 324.0f, 73.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            font = self->track;
            break;
        case 12:
            snprintf(text, TEXT_MAX, "Tips:");
            Vec4_Assign(&pos, 334.0f, 116.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 13:
            if (bonus) {
                snprintf(text, TEXT_MAX, "Race %d", SETTINGS()->field_28 + 1);
            } else {
                s = SETTINGS();
                if (!(s->field_1a08 == 0 && s->eventType != EVENT_OBJECTIVE && !practice &&
                    (s->eventType != EVENT_FREE_RIDE || s->mode != 0)))
                    strcpy(text, "");
                else
                    snprintf(text, TEXT_MAX, "%s Difficulty",
                             SETTINGS()->difficultyNames[SETTINGS()->champClass]);
            }
            Vec4_Assign(&pos, 25.0f, 290.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        default:
            /* a tip's line: two tips of four */
            snprintf(text, TEXT_MAX, "");
            {
                s32 row;

                Vec4_Assign(&pos, 334.0f, 146.0f, 0.0f, 1.0f);
                row = i / 4;
                pos.y += (float)(row * 99);
                pos.y += (float)((i - row * 4) * 23);
            }
            break;
        }
        self->texts[i] = Text_New(989);
        n = strlen(text);
        size = (n == 0) ? 0x28 : (s32)n + 1;
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, size, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], color);
    }
    QuadzillaScreenLoadEvent_LoadTips(self, tips);
}

/* 0x002585c0 (3108 B) the track's records (the hall of fame's): the
   fastest lap, the fastest race (3 laps for the enduros, 5 else), the best
   stunt score, the longest jump (in feet or meters as the first profile
   likes), each holder's name; the track, "Now Loading...", the
   difficulty ("Lap Attack" in mode 2) */
void QuadzillaScreenLoadEvent_RaceRecords(QuadzillaScreenLoadEvent *self)
{
    u32 color;
    s32 i;
    struct ScreenTextFont *font;
    char text[TEXT_MAX];
    u8 *rec;
    Vec4 pos;
    float scale;
    s32 justify;
    float d;
    u8 meters;

    VU0_SET_DEFAULT(&pos);
    rec = HallOfFame_Find(SETTINGS()->hallOfFame, SETTINGS()->category, SETTINGS()->trackIndex, SETTINGS()->champClass);
    meters = (PROF_FEET(SETTINGS()->profiles[0]) != 0) ^ 1;
    for (i = 0; i < self->textCount; i++) {
        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        font = self->body;
        color = TEXT_WHITE;
        switch (i) {
        case 0:
            snprintf(text, TEXT_MAX, "Fastest Lap");
            Vec4_Assign(&pos, 334.0f, 116.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 1:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0xc));
            Vec4_Assign(&pos, 334.0f, 139.0f, 0.0f, 1.0f);
            break;
        case 2:
            FormatTime(text, HOF_F32(rec, 0x0));
            Vec4_Assign(&pos, 474.0f, 139.0f, 0.0f, 1.0f);
            break;
        case 3:
            if (SETTINGS()->eventType == EVENT_SHORT_ENDURO ||
                SETTINGS()->eventType == EVENT_LONG_ENDURO)
                snprintf(text, TEXT_MAX, "Fastest 3-Lap Race");
            else
                snprintf(text, TEXT_MAX, "Fastest 5-Lap Race");
            Vec4_Assign(&pos, 334.0f, 169.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 4:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x40));
            Vec4_Assign(&pos, 334.0f, 192.0f, 0.0f, 1.0f);
            break;
        case 5:
            FormatTime(text, HOF_F32(rec, 0x34));
            Vec4_Assign(&pos, 474.0f, 192.0f, 0.0f, 1.0f);
            break;
        case 6:
            snprintf(text, TEXT_MAX, "Highest Stunt Score");
            Vec4_Assign(&pos, 334.0f, 222.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 7:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x94));
            Vec4_Assign(&pos, 334.0f, 245.0f, 0.0f, 1.0f);
            break;
        case 8:
            snprintf(text, TEXT_MAX, "%d", HOF_S32(rec, 0x90));
            Vec4_Assign(&pos, 474.0f, 245.0f, 0.0f, 1.0f);
            break;
        case 9:
            snprintf(text, TEXT_MAX, "Longest Jump");
            Vec4_Assign(&pos, 334.0f, 275.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 10:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x6c));
            Vec4_Assign(&pos, 334.0f, 298.0f, 0.0f, 1.0f);
            break;
        case 11:
            snprintf(text, TEXT_MAX, "%d %s",
                     meters ? FTOI(0.3048f * HOF_F32(rec, 0x68)) : FTOI(HOF_F32(rec, 0x68)),
                     meters ? "Meters" : "Feet");
            Vec4_Assign(&pos, 474.0f, 298.0f, 0.0f, 1.0f);
            break;
        case 12:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[1]);
            Vec4_Assign(&pos, 385.0f, 73.0f, 0.0f, 1.0f);
            font = self->track;
            break;
        case 13:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[0]);
            Vec4_Assign(&pos, 25.0f, 267.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        case 14:
            snprintf(text, TEXT_MAX, "Now Loading...");
            font = self->heading;
            Vec4_Assign(&pos, 25.0f, 24.0f, 0.0f, 1.0f);
            break;
        case 15:
            snprintf(text, TEXT_MAX, "Track:");
            Vec4_Assign(&pos, 324.0f, 73.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            font = self->track;
            break;
        case 16:
                    if (SETTINGS()->field_1a08 != 0) {
                snprintf(text, TEXT_MAX, " ");
            } else if (SETTINGS()->mode == 2) {
                strcpy(text, "Lap Attack");
            } else {
                snprintf(text, TEXT_MAX, "%s Difficulty", SETTINGS()->difficultyNames[SETTINGS()->champClass]);
            }
            Vec4_Assign(&pos, 25.0f, 290.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        }
        self->texts[i] = Text_New(1120);
        if (strcmp(text, "") == 0)
            snprintf(text, TEXT_MAX, "<Nobody>");
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, strlen(text) + 1, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], color);
    }
}

/* 0x002591f0 (2132 B) the championship's standing (the first profile's,
   right-justified on the right): the race of the rounds, the points, those
   needed and the place needed to advance (N/A in the last round), the
   track and category, "Now Loading...", the difficulty, the profile's
   points */
void QuadzillaScreenLoadEvent_Championship(QuadzillaScreenLoadEvent *self)
{
    char text[0x80];
    Vec4 pos;
    float scale;
    s32 justify;
    s32 color;
    s32 i;
    struct ScreenTextFont *font;
    s32 place;
    u32 round;
    u32 rounds;

    VU0_SET_DEFAULT(&pos);
    round = Profile_ChampRound(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass);
    rounds = Profile_ChampRounds(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass);
    for (i = 0; i < self->textCount; i++) {
        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        font = self->body;
        color = -1;
        switch (i) {
        case 0:
            snprintf(text, 0x80, "You Are Currently On Track:");
            Vec4_Assign(&pos, 470.0f, 110.0f, 0.0f, 1.0f);
            color = (s32)TEXT_LABEL;
            justify = 1;
            break;
        case 1:
            snprintf(text, 0x80, "%d of %d", round + 1, rounds);
            Vec4_Assign(&pos, 470.0f, 135.0f, 0.0f, 1.0f);
            font = self->value;
            justify = 1;
            break;
        case 2:
            snprintf(text, 0x80, "Current Championship Points:");
            Vec4_Assign(&pos, 470.0f, 175.0f, 0.0f, 1.0f);
            color = (s32)TEXT_LABEL;
            justify = 1;
            break;
        case 3:
            snprintf(text, 0x80, "%d", *Profile_ChampPoints(SETTINGS()->profiles[0], SETTINGS()->category,
                                                            SETTINGS()->champClass));
            Vec4_Assign(&pos, 470.0f, 200.0f, 0.0f, 1.0f);
            font = self->value;
            justify = 1;
            break;
        case 4:
            snprintf(text, 0x80, "Points Required to Advance:");
            Vec4_Assign(&pos, 470.0f, 240.0f, 0.0f, 1.0f);
            color = (s32)TEXT_LABEL;
            justify = 1;
            break;
        case 5:
            place = Profile_ChampPointsNeeded(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass);
            if (round + 1 == rounds)
                strcpy(text, "N/A");
            else
                snprintf(text, 0x80, "%d", place);
            Vec4_Assign(&pos, 470.0f, 265.0f, 0.0f, 1.0f);
            font = self->value;
            justify = 1;
            break;
        case 6:
            snprintf(text, 0x80, "Place Required to Advance:");
            Vec4_Assign(&pos, 470.0f, 305.0f, 0.0f, 1.0f);
            color = (s32)TEXT_LABEL;
            justify = 1;
            break;
        case 7:
            place = Profile_ChampPlaceNeeded(SETTINGS()->profiles[0], SETTINGS()->category, SETTINGS()->champClass);
            if (round + 1 == rounds)
                place = color;              /* -1 (as the original) */
            switch (place) {
            case 1:
                snprintf(text, 0x80, "%dst", place);
                break;
            case 2:
                snprintf(text, 0x80, "%dnd", place);
                break;
            case 3:
                snprintf(text, 0x80, "%drd", place);
                break;
            case 4:
            case 5:
                snprintf(text, 0x80, "%dth", place);
                break;
            default:
                strcpy(text, "N/A");
                break;
            }
            Vec4_Assign(&pos, 470.0f, 330.0f, 0.0f, 1.0f);
            font = self->value;
            justify = 1;
            break;
        case 8:
            snprintf(text, 0x80, "Championship");
            font = self->info;
            Vec4_Assign(&pos, 25.0f, 290.0f, 0.0f, 1.0f);
            break;
        case 9:
            snprintf(text, 0x80, (const char *)((u8 *)SETTINGS()->results[2] + SETTINGS()->trackIndex * 0x100 + 0x80));
            Vec4_Assign(&pos, 385.0f, 73.0f, 0.0f, 1.0f);
            font = self->track;
            break;
        case 10:
            snprintf(text, 0x80, (const char *)SETTINGS()->results[0]);
            Vec4_Assign(&pos, 25.0f, 267.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        case 11:
            snprintf(text, 0x80, "Now Loading...");
            font = self->heading;
            Vec4_Assign(&pos, 25.0f, 24.0f, 0.0f, 1.0f);
            break;
        case 12:
            snprintf(text, 0x80, "Track:");
            Vec4_Assign(&pos, 324.0f, 73.0f, 0.0f, 1.0f);
            color = (s32)TEXT_LABEL;
            font = self->track;
            break;
        case 13:
            snprintf(text, 0x80, "%s Difficulty", SETTINGS()->difficultyNames[SETTINGS()->champClass]);
            Vec4_Assign(&pos, 25.0f, 313.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        case 14:
            snprintf(text, 0x80, "Current Profile Points:");
            Vec4_Assign(&pos, 25.0f, 351.0f, 0.0f, 1.0f);
            color = (s32)TEXT_LABEL;
            font = self->info;
            break;
        case 15:
            snprintf(text, 0x80, "%d", PROF_POINTS(SETTINGS()->profiles[0]));
            Vec4_Assign(&pos, 229.0f, 351.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        }
        self->texts[i] = Text_New(1277);
        if (strcmp(text, "") == 0)
            snprintf(text, 0x80, "<Nobody>");
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, strlen(text) + 1, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], (u32)color);
    }
}

/* 0x00259a50 (1708 B) an objective track's high scores (the hall of
   fame's): the most points, the best stunt score, the most combos, the
   longest jump, each holder's name; the track, "Now Loading..." */
void QuadzillaScreenLoadEvent_ObjectiveRecords(QuadzillaScreenLoadEvent *self)
{
    u32 color;
    s32 i;
    struct ScreenTextFont *font;
    char text[TEXT_MAX];
    u8 *rec;
    Vec4 pos;
    float scale;
    s32 justify;
    float d;
    u8 meters;

    VU0_SET_DEFAULT(&pos);
    rec = HallOfFame_Find(SETTINGS()->hallOfFame, SETTINGS()->category, SETTINGS()->trackIndex, SETTINGS()->champClass);
    meters = (PROF_FEET(SETTINGS()->profiles[0]) != 0) ^ 1;
    for (i = 0; i < self->textCount; i++) {
        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        font = self->body;
        color = TEXT_WHITE;
        switch (i) {
        case 0:
            snprintf(text, TEXT_MAX, "Objective High Scores");
            Vec4_Assign(&pos, 334.0f, 116.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 1:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x20));
            Vec4_Assign(&pos, 334.0f, 139.0f, 0.0f, 1.0f);
            break;
        case 2:
            snprintf(text, TEXT_MAX, "%d", HOF_S32(rec, 0x14));
            Vec4_Assign(&pos, 474.0f, 139.0f, 0.0f, 1.0f);
            break;
        case 3:
            snprintf(text, TEXT_MAX, "Highest Stunt Score");
            Vec4_Assign(&pos, 334.0f, 169.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 4:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x68));
            Vec4_Assign(&pos, 334.0f, 192.0f, 0.0f, 1.0f);
            break;
        case 5:
            snprintf(text, TEXT_MAX, "%d", HOF_S32(rec, 0x5c));
            Vec4_Assign(&pos, 474.0f, 192.0f, 0.0f, 1.0f);
            break;
        case 6:
            snprintf(text, TEXT_MAX, "Most Combos");
            Vec4_Assign(&pos, 334.0f, 222.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            break;
        case 7:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x4c));
            Vec4_Assign(&pos, 334.0f, 245.0f, 0.0f, 1.0f);
            break;
        case 8:
            snprintf(text, TEXT_MAX, "%d", HOF_S32(rec, 0x48));
            Vec4_Assign(&pos, 474.0f, 245.0f, 0.0f, 1.0f);
            break;
        case 9:
            snprintf(text, TEXT_MAX, "Longest Jump");
            color = TEXT_LABEL;
            Vec4_Assign(&pos, 334.0f, 275.0f, 0.0f, 1.0f);
            break;
        case 10:
            snprintf(text, TEXT_MAX, HOF_STR(rec, 0x4));
            Vec4_Assign(&pos, 334.0f, 298.0f, 0.0f, 1.0f);
            break;
        case 11:
            snprintf(text, TEXT_MAX, "%d %s",
                     meters ? FTOI(0.3048f * HOF_F32(rec, 0x0)) : FTOI(HOF_F32(rec, 0x0)),
                     meters ? "Meters" : "Feet");
            Vec4_Assign(&pos, 474.0f, 298.0f, 0.0f, 1.0f);
            break;
        case 12:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[1]);
            Vec4_Assign(&pos, 385.0f, 73.0f, 0.0f, 1.0f);
            font = self->track;
            break;
        case 13:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[0]);
            Vec4_Assign(&pos, 25.0f, 267.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        case 14:
            snprintf(text, TEXT_MAX, "Now Loading...");
            font = self->heading;
            Vec4_Assign(&pos, 25.0f, 24.0f, 0.0f, 1.0f);
            break;
        case 15:
            snprintf(text, TEXT_MAX, "Track:");
            Vec4_Assign(&pos, 324.0f, 73.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            font = self->track;
            break;
        }
        self->texts[i] = Text_New(1387);
        if (strcmp(text, "") == 0)
            snprintf(text, TEXT_MAX, "<Nobody>");
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, strlen(text) + 1, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], color);
    }
}

/* 0x0025a100 (1488 B) an objective championship's progress: the course's
   objectives done (of 6), the category's (of 36 in category 3, else of
   30); the track, "Now Loading...", "Championship", the profile's points */
void QuadzillaScreenLoadEvent_Objectives(QuadzillaScreenLoadEvent *self)
{
    QuadzillaSettings *s;
    char text[TEXT_MAX];
    void *prof;
    u32 got;
    Vec4 pos;
    float scale;
    s32 justify;
    u32 color;
    u32 bit;
    s32 done;
    s32 i;

    VU0_SET_DEFAULT(&pos);
    done = 0;
    bit = 1;
    got = *(u32 *)Profile_FindRecord((SETTINGS())->profiles[0], (SETTINGS())->category, (SETTINGS())->trackIndex, (SETTINGS())->champClass);
    for (i = 0; i < 6; i++) {
        if (bit & got)
            done++;
        bit <<= 1;
    }
    for (i = 0; i < self->textCount; i++) {
        struct ScreenTextFont *font;

        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        font = self->body;
        color = TEXT_WHITE;
        switch (i) {
        case 0:
            snprintf(text, TEXT_MAX, "Completed Course Objectives:");
            Vec4_Assign(&pos, 470.0f, 110.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            justify = 1;
            break;
        case 1:
            snprintf(text, TEXT_MAX, "%d of 6", done);
            Vec4_Assign(&pos, 470.0f, 135.0f, 0.0f, 1.0f);
            font = self->value;
            justify = 1;
            break;
        case 2:
            snprintf(text, TEXT_MAX, "Completed Total Objectives:");
            Vec4_Assign(&pos, 470.0f, 175.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            justify = 1;
            break;
        case 3:
            s = SETTINGS();
            if (s->category == 3) {
                prof = s->profiles[0];
                snprintf(text, TEXT_MAX, "%d of 36", ((u8 *)(s->category * 0x3c) + (u32)prof)[0x1e0]);
            } else {
                snprintf(text, TEXT_MAX, "%d of 30", ((u8 (*)[0x3c])((u8 *)s->profiles[0] + 0x1e0))[s->category][0]);
            }
            Vec4_Assign(&pos, 470.0f, 200.0f, 0.0f, 1.0f);
            font = self->value;
            justify = 1;
            break;
        case 4:
            snprintf(text, TEXT_MAX, "Championship");
            font = self->info;
            Vec4_Assign(&pos, 25.0f, 290.0f, 0.0f, 1.0f);
            break;
        case 5:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[1]);
            Vec4_Assign(&pos, 385.0f, 73.0f, 0.0f, 1.0f);
            font = self->track;
            break;
        case 6:
            snprintf(text, TEXT_MAX, (const char *)SETTINGS()->results[0]);
            Vec4_Assign(&pos, 25.0f, 267.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        case 7:
            snprintf(text, TEXT_MAX, "Track:");
            Vec4_Assign(&pos, 324.0f, 73.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            font = self->track;
            break;
        case 8:
            snprintf(text, TEXT_MAX, "Now Loading...");
            font = self->heading;
            Vec4_Assign(&pos, 25.0f, 24.0f, 0.0f, 1.0f);
            break;
        case 9:
            snprintf(text, TEXT_MAX, "Current Profile Points:");
            Vec4_Assign(&pos, 25.0f, 351.0f, 0.0f, 1.0f);
            color = TEXT_LABEL;
            font = self->info;
            break;
        case 10:
            snprintf(text, TEXT_MAX, "%d", PROF_POINTS(SETTINGS()->profiles[0]));
            Vec4_Assign(&pos, 229.0f, 351.0f, 0.0f, 1.0f);
            font = self->info;
            break;
        }
        self->texts[i] = Text_New(1499);
        if (strcmp(text, "") == 0)
            snprintf(text, TEXT_MAX, "<Nobody>");
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, strlen(text) + 1, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], color);
    }
}

/* 0x0025a6d0 (56 B) vtable slot 15: the image drawn, counted */
int QuadzillaScreenLoadEvent_RenderPre3D(QuadzillaScreenLoadEvent *self)
{
    QuadzillaScreen_Draw(&self->base);
    self->frames++;
    return GameObject_RenderPre3D(&self->base.base);
}

/* 0x0025a710 (276 B) vtable slot 16: the texts drawn (the renderer synced
   around them); faded in once every buffer has the image */
int QuadzillaScreenLoadEvent_Render3D(QuadzillaScreenLoadEvent *self)
{
    ScreenText *t;
    s32 i;

    if (self->texts != NULL) {
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        for (i = 0; i < self->textCount; i++) {
            t = self->texts[i];
            if (t != NULL)
                STEXT_CALL(t, STEXT_SLOT_DRAW, void (*)(ScreenText *))(t);
        }
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    if (self->frames == g_renderer->bufferCount)
        VideoFXManager_FadeIn(self->base.owner->fader, 500, 0);
    return GameObject_Render3D(&self->base.base);
}

/* 0x0025a830 (56 B) the materials and textures waiting loaded, the
   shaders rebuilt */
void QuadzillaScreenLoadEvent_LoadPending(QuadzillaScreenLoadEvent *self)
{
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    MaterialTable_RebuildShaders(g_materialTable);
}

/* 0x0025a870 (8 B) vtable slot 14 (the inline's copy) */
int QuadzillaScreenLoadEvent_PrepareGeom(QuadzillaScreenLoadEvent *self)
{
    return GameObject_PrepareGeom(&self->base.base);
}

/* 0x0025a880 (96 B) vtable slot 12: drawn into every buffer, the event
   starts */
int QuadzillaScreenLoadEvent_Tick(QuadzillaScreenLoadEvent *self, float dt)
{
    if (self->frames >= g_renderer->bufferCount)
        QuadzillaUILoadManager_SetState(self->base.owner, LM_STATE_START_EVENT);
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x0025a8e0 (676 B) two different tips of "General"'s "NumLoadingTips"
   (at random; a tip's variant by the profile), each "Tip<n>"'s lines into
   texts[0..3] and [4..7] */
void QuadzillaScreenLoadEvent_LoadTips(QuadzillaScreenLoadEvent *self, struct ParameterBlock *pb)
{
    char section[TEXT_MAX];
    char key[TEXT_MAX];
    char line[TEXT_MAX];
    s32 count;
    s32 variants;
    s32 lines;
    s32 j;
    s32 prev;
    s32 tip;
    s32 base;
    s32 variant;
    s32 k;

    tip = -1;
    prev = tip;
    ParameterBlock_SelectSection(pb, "General");
    ParameterBlock_GetInt(pb, "NumLoadingTips", 0, &count);
    for (k = 0, base = 0; k < 2; k++) {
        while (tip == prev)
            tip = Random_Range(1, count);
        prev = tip;
        snprintf(section, TEXT_MAX, "Tip%d", tip);
        ParameterBlock_SelectSection(pb, section);
        ParameterBlock_GetInt(pb, "NumTips", 1, &variants);
        variant = 1;
        if (1 < variants)
            variant = QuadzillaScreenLoadEvent_TipVariant(self, tip);
        snprintf(key, TEXT_MAX, "NumLines_%d", variant);
        ParameterBlock_GetInt(pb, key, 0, &lines);
        for (j = 0; j < lines; j++) {
            snprintf(key, TEXT_MAX, "Line%d_%d", j + 1, variant);
            ParameterBlock_GetString(pb, key, "", line, -1);
            STEXT_CALL(self->texts[j + base], STEXT_SLOT_SET_TEXT,
                       void (*)(ScreenText *, const char *))(self->texts[j + base], line);
        }
        base += 4;
    }
}

/* 0x0025ab90 (64 B) tip 28's second variant for a profile with its
   field_694 at 4 */
s32 QuadzillaScreenLoadEvent_TipVariant(QuadzillaScreenLoadEvent *self, s32 tip)
{
    s32 r = 1;

    switch (tip) {
    case 28:
        if (PROF_TIP28(SETTINGS()->profiles[0]) == 4)
            r = 2;
        break;
    }
    return r;
}

/* ---- QuadzillaScreenLoadUI ---- */

/* 0x0025abd0 (68 B) */
QuadzillaScreenLoadUI *QuadzillaScreenLoadUI_ctor(QuadzillaScreenLoadUI *self, int active)
{
    QuadzillaScreen_ctor(&self->base, active);
    self->base.base.vptr = LOADUI_VTABLE;
    self->frames = 0;
    self->texts[0] = NULL;
    self->texts[1] = NULL;
    self->texts[2] = NULL;
    return self;
}

/* 0x0025ac20 (208 B) the texts deleted (the screen's dtor run twice, as
   the original) */
QuadzillaScreenLoadUI *QuadzillaScreenLoadUI_dtor(QuadzillaScreenLoadUI *self, short flag)
{
    ScreenText *t;
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = LOADUI_VTABLE;
        QuadzillaScreen_dtor(&self->base, -1);
        for (i = 0; i < 3; i++) {
            t = self->texts[i];
            if (t != NULL) {
                if (t != NULL)
                    STEXT_CALL(t, STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(t, 1);
                self->texts[i] = NULL;
            }
        }
        QuadzillaScreen_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0025acf0 (436 B) "ld_ui.pst"; the front end's materials (once), the
   fades (out), the surface shaders, the font; a tip from
   "ui\frontend\utips.txt" */
QuadzillaScreenLoadUI *QuadzillaScreenLoadUI_Init(QuadzillaScreenLoadUI *self,
                                                  QuadzillaUILoadManager *owner)
{
    ParameterBlock *pb;
    LoadUIFonts fonts;
    char path[0x104];
    void *mem;

    QuadzillaScreen_SetImage(&self->base, owner, "ld_ui.pst");
    if (GAME()->uiMaterialsLoaded == 0) {
        QuadzillaUILoadManager_DestroyFader(self->base.owner);
        snprintf(path, 0x104, "%s%s", g_uiDir, "uimatstr.txt");
        NT_CALL(g_materialTable, NT_SLOT_LOAD_WORDS, void (*)(NamedTable *, const char *))(
            g_materialTable, path);
        GAME()->uiMaterialsLoaded = 1;
    }
    QuadzillaUILoadManager_CreateFader(self->base.owner);
    VideoFXManager_FadeOut(self->base.owner->fader, 0, 0);
    if (g_surfaceShaderList == NULL && (mem = Mem_New(0x402c, kFile, 1701)) != NULL)
        PSXSurfaceShaderList_ctor((PSXSurfaceShaderList *)mem);
    fonts = g_loadUIFont;
    ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, fonts.names, 0);
    self->font = Font_Get(fonts.names[0]);
    pb = (__typeof__(pb))Mem_New(0x440, kFile, 1710);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
    ParameterBlock_Open(pb, "ui\\frontend\\utips.txt", 0);
    QuadzillaScreenLoadUI_MakeTexts(self, pb);
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
    QuadzillaScreenLoadUI_LoadPending(self);
    return self;
}

/* 0x0025aeb0 (56 B) vtable slot 15: the image drawn, counted */
int QuadzillaScreenLoadUI_RenderPre3D(QuadzillaScreenLoadUI *self)
{
    QuadzillaScreen_Draw(&self->base);
    self->frames++;
    return GameObject_RenderPre3D(&self->base.base);
}

/* 0x0025aef0 (272 B) vtable slot 16: the tip drawn (the renderer synced
   around it); faded in once every buffer has the image */
int QuadzillaScreenLoadUI_Render3D(QuadzillaScreenLoadUI *self)
{
    ScreenText *t;
    s32 i;

    if (self->texts != NULL) {                  /* always (as the original) */
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        for (i = 0; i < 3; i++) {
            t = self->texts[i];
            if (t != NULL)
                STEXT_CALL(t, STEXT_SLOT_DRAW, void (*)(ScreenText *))(t);
        }
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    if (self->frames == g_renderer->bufferCount)
        VideoFXManager_FadeIn(self->base.owner->fader, 500, 0);
    return GameObject_Render3D(&self->base.base);
}

/* 0x0025b000 (96 B) vtable slot 12: once drawn past the buffers, back to
   the front end */
int QuadzillaScreenLoadUI_Tick(QuadzillaScreenLoadUI *self, float dt)
{
    if (self->frames - 1 > g_renderer->bufferCount)
        QuadzillaUILoadManager_SetState(self->base.owner, LM_STATE_TO_UI);
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x0025b060 (56 B) the materials and textures waiting loaded, the
   shaders rebuilt (QuadzillaScreenLoadEvent's copy) */
void QuadzillaScreenLoadUI_LoadPending(QuadzillaScreenLoadUI *self)
{
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    MaterialTable_RebuildShaders(g_materialTable);
}

/* 0x0025b0a0 (680 B) the tip's two lines and "TIP:" (none when the
   settings' field_1a14 is set: no tip) */
void QuadzillaScreenLoadUI_MakeTexts(QuadzillaScreenLoadUI *self, struct ParameterBlock *pb)
{
    char text[TEXT_MAX];
    Vec4 pos;
    float scale;
    s32 justify;
    u32 color;
    u32 n;
    s32 i;
    s32 len;
    __typeof__(self->font) font;

    VU0_SET_DEFAULT(&pos);
    for (i = 0; i < 3; i++) {
        Vec4_Assign(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
        scale = 1.0f;
        justify = 0;
        color = TEXT_WHITE;
        font = self->font;
        switch (i) {
        case 2:
            if (SETTINGS()->field_1a14 == 0)
                snprintf(text, TEXT_MAX, "TIP:");
            else
                snprintf(text, TEXT_MAX, "");
            color = TEXT_LABEL;
            Vec4_Assign(&pos, 110.0f, 315.0f, 0.0f, 1.0f);
            break;
        default:
            snprintf(text, TEXT_MAX, "");
            Vec4_Assign(&pos, 148.0f, 315.0f, 0.0f, 1.0f);
            pos.y += (float)(i * 23);
            break;
        }
        self->texts[i] = Text_New(1829);
        n = strlen(text);
        len = (n == 0) ? 0x32 : (s32)n + 1;
        STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32, const char *))(
            self->texts[i], font, NULL, len, text);
        Text_SetPos(pos.y, pos.x, self->texts[i]);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], scale);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], justify);
        STEXT_CALL(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[i], color);
    }
    if (SETTINGS()->field_1a14 == 0)
        QuadzillaScreenLoadUI_LoadTip(self, pb);
}

/* 0x0025b350 (576 B) a tip of "General"'s "NumLoadingTips" at random (its
   variant by the profile), its lines into the texts */
void QuadzillaScreenLoadUI_LoadTip(QuadzillaScreenLoadUI *self, struct ParameterBlock *pb)
{
    char section[TEXT_MAX];
    char key[TEXT_MAX];
    char line[TEXT_MAX];
    s32 count;
    s32 variants;
    s32 lines;
    s32 j;
    s32 tip;
    s32 variant;

    ParameterBlock_SelectSection(pb, "General");
    ParameterBlock_GetInt(pb, "NumLoadingTips", 0, &count);
    tip = Random_Range(1, count);
    snprintf(section, TEXT_MAX, "Tip%d", tip);
    ParameterBlock_SelectSection(pb, section);
    ParameterBlock_GetInt(pb, "NumTips", 1, &variants);
    variant = 1;
    if (1 < variants)
        variant = QuadzillaScreenLoadUI_TipVariant(self, tip);
    snprintf(key, TEXT_MAX, "NumLines_%d", variant);
    ParameterBlock_GetInt(pb, key, 0, &lines);
    for (j = 0; j < lines; j++) {
        snprintf(key, TEXT_MAX, "Line%d_%d", j + 1, variant);
        ParameterBlock_GetString(pb, key, "", line, -1);
        STEXT_CALL(self->texts[j], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
            self->texts[j], line);
    }
}

/* 0x0025b590 (64 B) (QuadzillaScreenLoadEvent_TipVariant's copy) */
s32 QuadzillaScreenLoadUI_TipVariant(QuadzillaScreenLoadUI *self, s32 tip)
{
    s32 r = 1;

    switch (tip) {
    case 28:
        if (PROF_TIP28(SETTINGS()->profiles[0]) == 4)
            r = 2;
        break;
    }
    return r;
}

/* ---- QuadzillaScreenLoadNewLevel ---- */

/* 0x0025b5d0 (56 B) */
QuadzillaScreenLoadNewLevel *QuadzillaScreenLoadNewLevel_ctor(QuadzillaScreenLoadNewLevel *self,
                                                              int active)
{
    QuadzillaScreen_ctor(&self->base, active);
    self->base.base.vptr = NEWLEVEL_VTABLE;
    self->field_40 = 0;
    return self;
}

/* 0x0025b610 (108 B) (the screen's dtor run twice, as the original) */
QuadzillaScreenLoadNewLevel *QuadzillaScreenLoadNewLevel_dtor(QuadzillaScreenLoadNewLevel *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.base.vptr = NEWLEVEL_VTABLE;
        QuadzillaScreen_dtor(&self->base, -1);
        QuadzillaScreen_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0025b680 (48 B) "next_lv.tga" */
QuadzillaScreenLoadNewLevel *QuadzillaScreenLoadNewLevel_Init(QuadzillaScreenLoadNewLevel *self,
                                                              QuadzillaUILoadManager *owner)
{
    QuadzillaScreen_SetImage(&self->base, owner, "next_lv.tga");
    return self;
}

/* 0x0025b6b0 (68 B) vtable slot 12: the event next */
int QuadzillaScreenLoadNewLevel_Tick(QuadzillaScreenLoadNewLevel *self, float dt)
{
    QuadzillaUILoadManager_SetState(self->base.owner, LM_STATE_START_EVENT);
    return GameObject_Tick(&self->base.base, dt);
}

/* ---- QuadzillaScreenVideo ---- */

/* 0x0025b700 (84 B) */
QuadzillaScreenVideo *QuadzillaScreenVideo_ctor(QuadzillaScreenVideo *self, int active)
{
    QuadzillaScreen_ctor(&self->base, active);
    self->base.base.vptr = VIDEO_VTABLE;
    self->owner = NULL;
    self->media = NULL;
    self->path[0] = '0';
    self->skippable = 1;
    self->next = -1;
    return self;
}

/* 0x0025b760 (96 B) */
QuadzillaScreenVideo *QuadzillaScreenVideo_dtor(QuadzillaScreenVideo *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = VIDEO_VTABLE;
        QuadzillaScreen_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0025b7c0 (320 B) the movie at path played (faded in), then next (a
   key skips to it when skippable). NULL when it can't be made (or one is
   already, as the original) */
QuadzillaScreenVideo *QuadzillaScreenVideo_Init(QuadzillaScreenVideo *self,
                                                QuadzillaUILoadManager *owner, const char *path,
                                                s32 next, s32 skippable)
{
    void *p;
    u32 n;

    g_renderer->field_2c = 0;
    self->owner = owner;
    VideoFXManager_FadeIn(self->owner->fader, 0, 0);
    n = strlen(path);
    n = (0x103 < (s32)n) ? 0x103 : n;
    strncpy(self->path, path, n);
    self->path[n] = '\0';
    self->skippable = skippable;
    self->next = next;
    if (self->media == NULL) {
        p = Mem_New(0x208, kFile, 1963);
        if (p != NULL)
            p = (__typeof__(p))PSXMediaControl_ctor((PSXMediaControl *)p, 1);
        self->media = (__typeof__(self->media))p;
        if (self->media != NULL) {
            GameObject_AddChild(&self->base.base, (GameObject *)self->media, 0xffffffff);
            PSXMediaControl_Load(self->media, self->path, 0, 0, 0, 0, 0, 0, 0, 0.0f);
            MC_CALL(self->media, MC_SLOT_OPEN, int (*)(PSXMediaControl *, s32))(self->media, 100);
            return self;
        }
    }
    return NULL;
}

/* 0x0025b900 (112 B) vtable slot 12: the movie over, the next state */
int QuadzillaScreenVideo_Tick(QuadzillaScreenVideo *self, float dt)
{
    if (!MC_CALL(self->media, MC_SLOT_IS_PLAYING, int (*)(PSXMediaControl *))(self->media)) {
        MC_CALL(self->media, MC_SLOT_STOP, void (*)(PSXMediaControl *))(self->media);
        QuadzillaUILoadManager_SetState(self->owner, self->next);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x0025b970 (140 B) vtable slot 23: skippable, a key stops the movie and
   moves on (faded out) */
int QuadzillaScreenVideo_KeyDown(QuadzillaScreenVideo *self, s32 a, s32 b)
{
    if (self->skippable && self->media != NULL) {
        MC_CALL(self->media, MC_SLOT_STOP, void (*)(PSXMediaControl *))(self->media);
        QuadzillaUILoadManager_SetState(self->owner, self->next);
        VideoFXManager_FadeOut(self->owner->fader, 500, 0);
    }
    return GameObject_KeyDown(&self->base.base, a, b);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004308c8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004308e0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004308f0 */
static const void *QuadzillaScreen_typeinfo_bases[] = {      /* 0x00430910 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScreen_typeinfo[2] = { "QuadzillaScreen", QuadzillaScreen_typeinfo_bases };     /* 0x00430928 */
static const void *QuadzillaScreenVideo_typeinfo_bases[] = { /* 0x00430930 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaScreen_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScreenVideo_typeinfo[2] = { "QuadzillaScreenVideo", QuadzillaScreenVideo_typeinfo_bases }; /* 0x00430950 */
static const void *QuadzillaScreenLoadNewLevel_typeinfo_bases[] = { /* 0x00430980 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaScreen_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScreenLoadNewLevel_typeinfo[2] = { "QuadzillaScreenLoadNewLevel", QuadzillaScreenLoadNewLevel_typeinfo_bases }; /* 0x004309a0 */
static const void *QuadzillaScreenLoadUI_typeinfo_bases[] = { /* 0x004309d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaScreen_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScreenLoadUI_typeinfo[2] = { "QuadzillaScreenLoadUI", QuadzillaScreenLoadUI_typeinfo_bases }; /* 0x004309f0 */
static const void *QuadzillaScreenLoadEvent_typeinfo_bases[] = { /* 0x00430a20 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaScreen_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScreenLoadEvent_typeinfo[2] = { "QuadzillaScreenLoadEvent", QuadzillaScreenLoadEvent_typeinfo_bases }; /* 0x00430a40 */
static const void *QuadzillaScreenSplash_typeinfo_bases[] = { /* 0x00430a70 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaScreen_typeinfo, 0, 0, 0,
};
static const void *QuadzillaScreenSplash_typeinfo[2] = { "QuadzillaScreenSplash", QuadzillaScreenSplash_typeinfo_bases }; /* 0x00430a90 */
static const void *QuadzillaUILoadManager_typeinfo_bases[] = { /* 0x00430ac0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUILoadManager_typeinfo[2] = { "QuadzillaUILoadManager", QuadzillaUILoadManager_typeinfo_bases }; /* 0x00430ad8 */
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
void *QuadzillaScreenVideo_vtable[] = {       /* 0x00459720 */
    (void *)QuadzillaScreenVideo_typeinfo, 0, (void *)QuadzillaScreenVideo_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaScreenVideo_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaScreenVideo_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaScreenLoadNewLevel_vtable[] = { /* 0x004597a0 */
    (void *)QuadzillaScreenLoadNewLevel_typeinfo, 0, (void *)QuadzillaScreenLoadNewLevel_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaScreenLoadNewLevel_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaScreenLoadUI_vtable[] = {      /* 0x00459820 */
    (void *)QuadzillaScreenLoadUI_typeinfo, 0, (void *)QuadzillaScreenLoadUI_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaScreenLoadUI_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)QuadzillaScreenLoadUI_RenderPre3D,
    (void *)QuadzillaScreenLoadUI_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *QuadzillaScreenLoadEvent_vtable[] = {   /* 0x004598a0 */
    (void *)QuadzillaScreenLoadEvent_typeinfo, 0, (void *)QuadzillaScreenLoadEvent_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaScreenLoadEvent_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaScreenLoadEvent_PrepareGeom,
    (void *)QuadzillaScreenLoadEvent_RenderPre3D, (void *)QuadzillaScreenLoadEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaScreenSplash_vtable[] = {      /* 0x00459920 */
    (void *)QuadzillaScreenSplash_typeinfo, 0, (void *)QuadzillaScreenSplash_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaScreenSplash_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)QuadzillaScreenSplash_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaScreenSplash_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaScreen_vtable[] = {            /* 0x004599a0 */
    (void *)QuadzillaScreen_typeinfo, 0, (void *)QuadzillaScreen_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaScreen_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *QuadzillaUILoadManager_vtable[] = {     /* 0x00459a20 */
    (void *)QuadzillaUILoadManager_typeinfo, 0, (void *)QuadzillaUILoadManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)QuadzillaUILoadManager_Initialize, (void *)GameObject_TickInactive,
    (void *)QuadzillaUILoadManager_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
