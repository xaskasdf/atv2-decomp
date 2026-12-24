/* Game.cpp - curated reconstruction of TU "Game.cpp" (0x103fb0-0x105b2f,
 * asserts at 0x41d678): Game (curated/game.h; vtable 0x451900), the
 * engine's game - its construction (the file reader, the fast-math
 * tables, two obfuscated registry strings decoded), Startup (the input),
 * Initialize (the object tree: root, world, sound world, texture cache,
 * lights; a random seed from the clock; the platform's video), the frame
 * loop - Tick (the mean of the last ten frame times as dt) and Render
 * (the tree's render passes once per camera, the debug console's FPS and
 * memory pages) - the key dispatch with its debug keys, Shutdown and the
 * "General" settings. The Mem_* layer ends before it; GameObject.cpp
 * follows at 0x105b30.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/game.h"
#include "curated/debug_console.h"      /* DebugConsole_* */
#include "curated/psx_render.h"         /* Mem_*, g_renderer, g_videoCard, g_fileReader,
                                           g_textureTable, strcpy */
#include "curated/psx_video_card.h"     /* PSXVideoCard, VC_SLOT_* */
#include "curated/psx_control.h"        /* PSXControl_ctor, PSXControl_Init */
#include "curated/sound_emitters.h"     /* AuralScape_ctor, AuralScape_Init */
#include "curated/texture_cache.h"      /* PSXTextureMapManager_ctor, g_textureCache */
#include "curated/light.h"              /* LightManager_ctor */
#include "curated/data_access.h"        /* DataAccess_ctor */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/hires_meter.h"        /* g_profiler */
#include "curated/psx_audio.h"          /* PSXSoundInterface */
#include "curated/rainbow_ps2_snd.h"    /* RainbowPS2Snd_Flush */
#include "curated/memory_pool.h"        /* g_memPools */
#include "curated/psx_file_io.h"       /* fclose */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461bb0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00461bc0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00461bd0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00461be0 (not used) */

extern void  FastMath_Init(void);                                               /* 0x001ab960 */
extern void  FastMath_Shutdown(void);                                           /* 0x001ab990 */
extern int   PSXRenderTarget_IsIdle(Renderer *self);                            /* 0x00157b70 */
extern void  RenderTarget_NextFrame(RenderTarget *self);                        /* 0x00164160 */
extern void  RenderTarget_SetCamera(RenderTarget *self, Camera *camera);       /* 0x00164190 */
extern DataAccess *DataAccess_ctor(DataAccess *self);                          /* 0x0017e630 */
extern PSXTextureMapManager *PSXTextureMapManager_ctor(PSXTextureMapManager *self); /* 0x00176b60 */
extern int   ControlBinding_Matches(s32 code, s32 kind, const struct ControlBinding *b,
                                    s32 modifiers);                             /* 0x00121c40 */
extern void  TextureTable_Nop(NamedTable *self, s32 a, s32 b);                 /* 0x001d2f90 */
extern "C" char *strcat(char *dst, const char *src);                               /* 0x0036f788 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern void  srand(u32 seed);                                                   /* 0x0036e788 */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */


/* the debug console (a GameObject; TU 0x126fd0-, not curated) */
#define CONSOLE_CHANNELS(c)     (*(s32 *)((u8 *)(c) + 0x1940))  /* the pages registered */
#define CONSOLE_CURRENT(c)      (*(s32 *)((u8 *)(c) + 0x1944))  /* the page shown */

#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define GAME_CALL(g, slot, T)   VIRTUAL_CALL((g), vptr, (slot), T)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL((o), vptr, (slot), T)
#define RT_CALL(r, slot, T)     VIRTUAL_CALL((r), vtbl50, (slot), T)
#define VC_CALL(v, slot, T)     VIRTUAL_CALL((v), base.vptr, (slot), T)

/* Renderer vtable slots used here (byte offsets) */
#define RT_SLOT_DTOR            0x08
#define RT_SLOT_BEGIN_FRAME     0x10    /* 0: no frame */
#define RT_SLOT_END_FRAME       0x14    /* 0: failed */

/* PSXVideoCard vtable slots used here */
#define VC_SLOT_DTOR            0x08
#define VC_SLOT_WAIT_VSYNC      0x14    /* 3 */

/* PSXControl's vtable (at +0xd20) slots used here */
#define CTRL_SLOT_DTOR          0x08
#define CTRL_SLOT_UPDATE        0x10    /* (float dt) */
#define CTRL_VPTR(c)            (*(void ***)((u8 *)(c) + 0xd20))

static const char kFile[] = "Game.cpp";

s32   g_slowMotion;                             /* 0x00461bf0 the debug key 0x3c caps dt at
                                                   1/30 */
static void *s_logFile;                         /* 0x00461bf8 closed at the end, never
                                                   opened */
static s32  s_fpsChannel = -1;                  /* 0x00404520 the console's FPS page (never
                                                   registered) */
static s32  s_memChannel = -1;                  /* 0x00404528 its memory page */
static char s_regKey[0x20] = "\x08\x14\x1d\x0f\x0c\x1a\x09\x1e\x07\x09:2594,{\x08/.?24(\x07";
                                                /* 0x00404530 "SOFTWARE\Rainbow Studios\"
                                                   xor 0x5b */
static char s_regValue[8] = "\x0f>(/\x10>\"";   /* 0x00404550 "TestKey" xor 0x5b */

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* the renderer destroyed (inlined) */
static inline void Game_FreeRenderer(void)
{
    if (g_renderer != NULL) {
        if (g_renderer != NULL)
            RT_CALL(g_renderer, RT_SLOT_DTOR, void (*)(Renderer *, short))(g_renderer, 1);
        g_renderer = NULL;
    }
}

/* the video card shut down and destroyed (inlined) */
static inline void Game_FreeVideoCard(void)
{
    if (g_videoCard != NULL) {
        VC_CALL(g_videoCard, VC_SLOT_SHUTDOWN, void (*)(PSXVideoCard *))(g_videoCard);
        if (g_videoCard != NULL)
            VC_CALL(g_videoCard, VC_SLOT_DTOR, void (*)(PSXVideoCard *, short))(g_videoCard, 1);
        g_videoCard = NULL;
    }
}

/* 0x00103fb0 (592 B) Game::Game: the file reader made, the fast-math
   tables built, all empty, no cameras, and the registry strings decoded */
Game *Game_ctor(Game *self)
{
    DataAccess *reader;
    char *p;

    self->vptr = GAME_VTABLE;
    reader = (DataAccess *)Mem_New(0x148, kFile, 0x42);
    if (reader != NULL)
        reader = (__typeof__(reader))DataAccess_ctor(reader);
    g_fileReader = (__typeof__(g_fileReader))reader;
    FastMath_Init();
    self->sound = NULL;
    g_renderer = NULL;
    g_videoCard = NULL;
    self->control = NULL;
    self->world = NULL;
    self->root = NULL;
    self->field_08 = 1;
    self->view = 0;
    BIT_OF(self->flags, 0, 6) = 1;
    BIT_OF(self->flags, 0, 1) = 1;
    BIT_OF(self->flags, 0, 2) = 0;
    self->console = NULL;
    self->field_18 = 0;
    s_logFile = NULL;
    strcpy(self->name, "");
    BIT_OF(self->flags, 0, 3) = 0;
    BIT_OF(self->flags, 0, 4) = 0;
    self->last = 0;
    self->now = 0;
    self->field_248 = 1.0f;
    self->paused = 0;
    self->pauseNext = 0;
    BIT_OF(self->flags, 0, 5) = 1;
    GAME_CALL(self, GAME_SLOT_SET_CAMERAS,
              int (*)(Game *, Camera *, Camera *, Camera *, Camera *))(self, NULL, NULL, NULL,
                                                                        NULL);
    self->cameraCount = 1;
    self->curCamera = 0;
    self->field_280 = 0;
    self->lastPolys = 0;
    self->polys = 0;
    self->field_24c = 1.0f;
    self->field_250 = 0.0f;
    self->field_254 = 0.05f;
    self->avgFrameTime = 0.0f;
    self->frameTime = 0.0f;
    for (p = s_regKey; *p != '\0'; p++)
        *p ^= 0x5b;
    for (p = s_regValue; *p != '\0'; p++)
        *p ^= 0x5b;
    BIT_OF(self->flags, 0, 7) = 1;
    BIT_OF(self->flags2, 0, 0) = 1;
    BIT_OF(self->flags2, 0, 1) = 1;
    return self;
}

/* 0x00104200 (8 B) vtable slot 1 */
int Game_Slot1(Game *self)
{
    return 1;
}

/* 0x00104210 (120 B) vtable slot 2: the input made (8 devices, both
   multitaps) once */
int Game_Startup(Game *self)
{
    PSXControl *c;

    if (self->control == NULL) {
        c = (PSXControl *)Mem_New(0xd3c, kFile, 0xd0);
        if (c != NULL)
            c = (__typeof__(c))PSXControl_ctor(c);
        self->control = (__typeof__(self->control))c;
        if (!PSXControl_Init(self->control, 8, 1, 1))
            return 0;
    }
    return 1;
}

/* 0x00104290 (936 B) the object tree built - the root, the world under it
   - and the sound world; rand seeded from the clock and run on by its low
   byte; then the platform's video (slot 34), the texture cache and the
   lights in the world, the game's own setup (slots 3 and 5), the sound
   world last under the root */
int Game_Initialize(Game *self, char *error)
{
    GameObject *o;
    AuralScape *s;
    PSXTextureMapManager *tc;
    LightManager *lm;
    u32 n;

    self->stage = GAMESTAGE_INIT;
    o = (GameObject *)Mem_New(0x30, kFile, 0xf5);
    if (o != NULL)
        o = (__typeof__(o))GameObject_ctor(o, 1);
    self->root = (__typeof__(self->root))o;
    o = (GameObject *)Mem_New(0x30, kFile, 0xfa);
    if (o != NULL)
        o = (__typeof__(o))GameObject_ctor(o, 1);
    self->world = (__typeof__(self->world))o;
    GameObject_AddChild(self->root, self->world, (u32)-1);
    s = (AuralScape *)Mem_New(200, kFile, 0x103);
    if (s != NULL)
        s = (__typeof__(s))AuralScape_ctor(s, 0);
    self->sound = (__typeof__(self->sound))s;
    AuralScape_Init(self->sound, 0, 4, 0);
    BIT_OF(self->sound->flags, 0, 0) = 0;
    srand(Timer_Ms());
    n = Timer_Ms() & 0xff;
    do
        rand();
    while (n-- != 0);
    BIT_OF(self->flags, 0, 2) = 0;
    if (!GAME_CALL(self, GAME_SLOT_INIT_VIDEO, int (*)(Game *))(self))
        return 0;
    tc = (PSXTextureMapManager *)Mem_New(0x150, kFile, 0x13f);
    if (tc != NULL)
        tc = (__typeof__(tc))PSXTextureMapManager_ctor(tc);
    g_textureCache = (__typeof__(g_textureCache))tc;
    GO_CALL(&tc->base.base, 0x30, void (*)(GameObject *))(&tc->base.base);
    GameObject_AddChild(self->world, &g_textureCache->base.base, (u32)-1);
    lm = (LightManager *)Mem_New(0xb0, kFile, 0x146);
    if (lm != NULL)
        lm = (__typeof__(lm))LightManager_ctor(lm);
    GameObject_AddChild(self->world, (GameObject *)lm, 0x402);
    BIT_OF(self->flags, 0, 0) = 1;
    if (!GAME_CALL(self, GAME_SLOT_INIT_LOGIC, int (*)(Game *))(self))
        return 0;
    Game_PostSetup(self);
    if (!GAME_CALL(self, GAME_SLOT_INIT_GAME, int (*)(Game *))(self))
        return 0;
    GameObject_AddChild(self->root, (GameObject *)self->sound, (u32)-1);
    return 1;
}

/* 0x00104640 (8 B) vtable slot 5 */
int Game_Slot5(Game *self)
{
    return 1;
}

/* 0x00104650 (8 B) vtable slot 3 */
int Game_Slot3(Game *self)
{
    return 1;
}

/* 0x00104660 (8 B) vtable slot 6 */
int Game_Slot6(Game *self)
{
    return 1;
}

/* 0x00104670 (8 B) vtable slot 7 */
int Game_Slot7(Game *self)
{
    return 1;
}

/* 0x00104680 (60 B) vtable slot 35: g_renderer from the platform (slot 33) */
int Game_CreateRenderTarget(Game *self)
{
    g_renderer = GAME_CALL(self, GAME_SLOT_NEW_TARGET, Renderer *(*)(Game *))(self);
    return ((*(Renderer *volatile *)&g_renderer) == NULL) ^ 1;
}

/* 0x001046c0 (80 B) vtable slot 16: the views, counted */
int Game_SetCameras(Game *self, Camera *c0, Camera *c1, Camera *c2, Camera *c3)
{
    s32 i;

    self->cameras[0] = c0;
    self->cameras[1] = c1;
    self->cameras[2] = c2;
    self->cameras[3] = c3;
    self->cameraCount = 0;
    for (i = 0; i < 4; i++) {
        if (self->cameras[i] != NULL)
            self->cameraCount++;
    }
    return 1;
}

/* 0x00104710 (36 B) vtable slot 17 */
void Game_GetCameras(Game *self, Camera **out)
{
    out[0] = self->cameras[0];
    out[1] = self->cameras[1];
    out[2] = self->cameras[2];
    out[3] = self->cameras[3];
}

/* a new console channel (inlined) */
static inline s32 Console_AddChannel(void *con)
{
    return CONSOLE_CHANNELS(con)++;
}

/* Timer_Ms() into v, as a block (Game_Render's fps counter) */
#define TIMER_MS_TO(v)                                                        {                                                                             u32 n_, c_;                                                                                                                                         DIntr();                                                                  n_ = g_timer0Overflows;                                                   c_ = T0_COUNT;                                                            EIntr();                                                                  (v) = (u32)((float)(n_ * 57600 + c_) * 0.0017361111f);                }

/* 0x00104740 (2176 B) vtable slot 9: the cameras deactivated; for each
   view, its camera activated and set on the renderer, the tree's
   PrepareGeom, the frame begun, Pre3D, the platform's extra drawing,
   3D, the console drawn (view 0), the frame ended; then the cameras
   activated again, Post3D, and with GAMEF_DEBUG the console's FPS and
   memory pages filled. The FPS is measured from the video card's flips
   over a second */
int Game_Render(Game *self)
{
    static s32 s_unused0 = -1;          /* 0x00461c00, guarded */
    static s32 s_unused1 = -1;          /* 0x00461c08, guarded */
    static s32 s_unused2 = -1;          /* 0x00461c10, guarded */
    static s32 s_unused3 = -1;          /* 0x00461c18, guarded */
    static s32 s_unused4 = -1;          /* 0x00461c20, guarded */
    static s32 s_unused5 = -1;          /* 0x00461c28, guarded */
    static s32 s_unused6 = -1;          /* 0x00461c30, guarded */
    static s32 s_unused7 = -1;          /* 0x00461c38, guarded */
    static s32 s_unused8 = 0;           /* 0x00461c40, guarded */
    static u32 s_fpsTime = 0;           /* 0x00461c48, guarded */
    static s32 s_fpsFlips = 0;          /* 0x00461c50, guarded */
    static s32 s_rendered = 0;          /* 0x00461c58, guarded */
    void *con;
    Camera *cam;
    u32 now;
    u32 dt;
    s32 frames;
    s32 i, n, total, debug;

    (void)s_unused0;
    (void)s_unused1;
    (void)s_unused2;
    (void)s_unused3;
    (void)s_unused4;
    (void)s_unused5;
    (void)s_unused6;
    (void)s_unused7;
    (void)s_unused8;
    self->lastPolys = self->polys;
    self->polys = 0;
    self->field_280 = 0;
    for (i = 0; i < 4; i++) {
        cam = self->cameras[i];
        if (cam != NULL)
            GO_CALL(&cam->base, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&cam->base);
    }
    for (self->view = 0; self->view < 4; self->view++) {
        if (self->cameras[self->view] == NULL)
            continue;
        self->curCamera = self->view;
        if (self->view > 0) {
            cam = self->cameras[self->view - 1];
            GO_CALL(&cam->base, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&cam->base);
        }
        RenderTarget_SetCamera((RenderTarget *)g_renderer, self->cameras[self->view]);
        cam = self->cameras[self->view];
        GO_CALL(&cam->base, GO_SLOT_ACTIVATE, void (*)(GameObject *))(&cam->base);
        if (PSXRenderTarget_IsIdle(g_renderer) == 1)
            RT_CALL(g_renderer, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        self->stage = GAMESTAGE_PREPARE;
        GO_CALL(self->root, GO_SLOT_PREPARE_GEOM, void (*)(GameObject *))(self->root);
        self->stage = 0;
        RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        RT_CALL(g_renderer, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        if (self->view == 0 && s_rendered != 0) {
            VC_CALL(g_videoCard, VC_SLOT_WAIT_VSYNC, void (*)(PSXVideoCard *))(g_videoCard);
            TIMER_MS_TO(now);
            dt = now - s_fpsTime;
            if (dt > 1000) {
                frames = g_videoCard->frameCount;
                self->fps = (1000.0f * (float)(u32)(frames - s_fpsFlips)) / (float)dt;
                s_fpsTime = now;
                s_fpsFlips = frames;
            }
        }
        Camera_ApplyViewport(g_renderer->camera);
        self->stage = GAMESTAGE_PRE3D;
        GO_CALL(self->root, GO_SLOT_RENDER_PRE3D, void (*)(GameObject *))(self->root);
        self->stage = 0;
        if (!RT_CALL(g_renderer, RT_SLOT_BEGIN_FRAME, int (*)(Renderer *))(g_renderer))
            goto fail;
        GAME_CALL(self, GAME_SLOT_RENDER_EXTRA, void (*)(Game *))(self);
        GAME_CALL(self, GAME_SLOT_STAGE, int (*)(Game *, s32))(self, 3);
        self->stage = GAMESTAGE_3D;
        GO_CALL(self->root, GO_SLOT_RENDER3D, void (*)(GameObject *))(self->root);
        if (self->view == 0 && self->console != NULL)
            DebugConsole_Draw(self->console);
        self->stage = 0;
        s_rendered = 1;
        if (!RT_CALL(g_renderer, RT_SLOT_END_FRAME, int (*)(Renderer *))(g_renderer))
            goto fail;
        self->polys += g_renderer->statA;
    }
    for (i = 0; i < 4; i++) {
        cam = self->cameras[i];
        if (cam != NULL)
            GO_CALL(&cam->base, GO_SLOT_ACTIVATE, void (*)(GameObject *))(&cam->base);
    }
    self->stage = GAMESTAGE_POST3D;
    GO_CALL(self->root, GO_SLOT_RENDER_POST3D, void (*)(GameObject *))(self->root);
    self->stage = 0;
    if (!(!(BIT_OF(self->flags, 0, 2)) || (con = self->console) == NULL)) {
        if ((((GameObject *)con)->flags & GOFLAG_ACTIVE) && s_fpsChannel == CONSOLE_CURRENT(con)) {
            DebugConsole_Title(con, s_fpsChannel, "%c %d x %d %d bit(x%d)", 'R', 640, 448,
                               g_videoCard->base.bpp, g_videoCard->base.field_24);
            DebugConsole_Print(self->console, s_fpsChannel, "FPS:   %2.1f", (double)self->fps);
        }
        if (s_memChannel < 0) {
            s_memChannel = Console_AddChannel(self->console);
        }
        con = self->console;
        if ((((GameObject *)con)->flags & GOFLAG_ACTIVE) && s_memChannel == CONSOLE_CURRENT(con)) {
            DebugConsole_Title(con, s_memChannel, "Memory");
            DebugConsole_Print(self->console, s_memChannel, "  Size       Area");
            total = 0;
            debug = 0;
            n = g_memPools->count;
            for (i = 0; i < n; i += 2) {
                if (i + 1 < n) {
                    DebugConsole_Print(self->console, s_memChannel, "    %8d %24s    %8d %24s",
                                       g_memPools->sizes[i], g_memPools->names[i],
                                       g_memPools->sizes[i + 1], g_memPools->names[i + 1]);
                    total += g_memPools->sizes[i + 1];
                    if (strcmp(g_memPools->names[i + 1], "Debug") == 0)
                        debug = g_memPools->sizes[i + 1];
                } else {
                    DebugConsole_Print(self->console, s_memChannel, "    %8d %24s",
                                       g_memPools->sizes[i], g_memPools->names[i]);
                }
                total += g_memPools->sizes[i];
                if (strcmp(g_memPools->names[i], "Debug") == 0)
                    debug = g_memPools->sizes[i];
            }
            DebugConsole_Print(self->console, s_memChannel, "Total - Debug %08d", total - debug);
        }
    }
    return 1;
fail:
    return 0;
}

/* 0x00104fc0 (80 B) vtable slot 10: the renderer's DMA and a vsync waited
   for */
int Game_Flush(Game *self)
{
    RT_CALL(g_renderer, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    VC_CALL(g_videoCard, VC_SLOT_WAIT_VSYNC, void (*)(PSXVideoCard *))(g_videoCard);
    return 1;
}

/* 0x00105010 (1232 B) vtable slot 11: the frame - dt from the clock (the
   first frame's 0; one over 0.1 s counts as 0.033 and restarts the
   history), averaged over the last ten, capped at 0.06 (1/30 in slow
   motion); the input updated; unless GAMEF_FROZEN the tree ticked
   (stage 2, between the platform's stage calls 1 and 2) and rendered
   (slot 9), the renderer's next frame; the audio updated; a pause asked
   for taking effect */
int Game_Tick(Game *self)
{
    static s32 s_unused0 = -1;          /* 0x00461c60, guarded */
    static s32 s_unused1 = -1;          /* 0x00461c68, guarded */
    static float s_history[10];         /* 0x00461c70 */
    float dt, mean;
    s32 i;
    s32 j;

    (void)s_unused0;
    (void)s_unused1;
    if (self->last == 0)
        Game_ResetClock(self);
    else
        self->now = Timer_Ms();
    dt = (float)(u32)(self->now - self->last) * 0.001f;
    static s32 s_next = 0;              /* 0x00461c98, guarded */
    static s32 s_filled = 0;            /* 0x00461ca0, guarded */
    if (dt > 0.1f) {
        dt = 0.033f;
        s_filled = 0;
    }
    if (s_filled == 0) {
        s_filled = 1;
        for (j = 0; j < 10; j++)
            s_history[j] = dt;
    }
    s_history[s_next] = dt;
    s_next = (s_next + 1) % 10;
    mean = 0.0f;
    for (i = 0; i < 10; i++)
        mean += s_history[i];
    mean /= 10.0f;
    self->avgFrameTime = mean;
    dt = (mean > 0.06f) ? 0.06f : mean;
    if (g_slowMotion != 0 && !(dt <= 0.03333f))
        dt = 0.03333f;
    VIRTUAL_CALL_AT(0xd20, CTRL_SLOT_UPDATE, void (*)(PSXControl *, float))(self->control,
                                                                                  dt);
    GAME_CALL(self, GAME_SLOT_STAGE, int (*)(Game *, s32))(self, 1);
    if (!BIT_OF(self->flags, 0, 3)) {
        if (PSXRenderTarget_IsIdle(g_renderer) == 1)
            RT_CALL(g_renderer, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        self->stage = GAMESTAGE_TICK;
        self->frameTime = dt;
        if (dt > 0.0f)
            self->frameRate = 1.0f / dt;
        GO_CALL(self->root, GO_SLOT_TICK, void (*)(GameObject *, float))(self->root, dt);
        self->stage = 0;
        GAME_CALL(self, GAME_SLOT_STAGE, int (*)(Game *, s32))(self, 2);
        GAME_CALL(self, GAME_SLOT_RENDER, int (*)(Game *))(self);
        RenderTarget_NextFrame((RenderTarget *)g_renderer);
    }
    VIRTUAL_CALL(self->sound->audio, base.vptr, 0x40, void (*)(PSXSoundInterface *))(self->sound->audio);
    self->last = self->now;
    if (self->pauseNext != 0) {
        self->paused = 1;
        self->pauseNext = 0;
    }
    return 1;
}

/* 0x001054e0 (8 B) an unreferenced inline: a sound interface's driver's
   commands sent (PSXSoundInterface's, inlined) */
void Game_Unref_001054e0(void *obj)
{
    RainbowPS2Snd_Flush(SND_DRIVER(obj));
}

/* 0x001054f0 (232 B) both clock readings set to now */
void Game_ResetClock(Game *self)
{
    u32 t = Timer_Ms();

    self->last = t;
    self->now = t;
}

/* 0x001055e0 (8 B) vtable slot 12 */
int Game_Slot12(Game *self)
{
    return 0;
}

/* 0x001055f0 (44 B) vtable slot 13: to the tree */
int Game_HandleEvent(Game *self, s32 a, s32 b)
{
    return GO_CALL(self->root, GO_SLOT_HANDLE_EVENT, int (*)(GameObject *, s32, s32))(self->root,
                                                                                      a, b) != 0;
}

/* 0x00105620 (72 B) vtable slot 14: to the tree unless frozen */
int Game_KeyUp(Game *self, s32 key, s32 b)
{
    if (BIT_OF(self->flags, 0, 3))
        return 1;
    return GO_CALL(self->root, GO_SLOT_KEYUP, int (*)(GameObject *, s32, s32))(self->root, key,
                                                                               b) != 0;
}

/* 0x00105670 (220 B) vtable slot 15: to the tree unless frozen; with
   GAMEF_DEBUG first the debug keys - 0x10 the memory report, 0x3c slow
   motion toggled (key is the event's binding) */
int Game_KeyDown(Game *self, s32 key, s32 b)
{
    if (BIT_OF(self->flags, 0, 3))
        return 1;
    if (BIT_OF(self->flags, 0, 2)) {
        if (ControlBinding_Matches(0x10, 0, (const struct ControlBinding *)key, 0x80)) {
            Mem_Report();
            TextureTable_Nop(g_textureTable, 1, 0);
        }
        if (ControlBinding_Matches(0x3c, 0, (const struct ControlBinding *)key, 0x80))
            g_slowMotion = 1 - g_slowMotion;
    }
    return GO_CALL(self->root, GO_SLOT_KEYDOWN, int (*)(GameObject *, s32, s32))(self->root, key,
                                                                                 b) != 0;
}

/* 0x00105750 (264 B) Game::~Game (vtable slot 0): the renderer and the
   video card destroyed, the log closed, the file reader's slot 2, the
   fast-math tables freed */
Game *Game_dtor(Game *self, short flag)
{
    if (self != NULL) {
        self->vptr = GAME_VTABLE;
        Game_FreeRenderer();
        Game_FreeVideoCard();
        if (s_logFile != NULL)
            fclose(s_logFile);
        BASEOBJECT_RELEASE(&((DataAccess *)g_fileReader)->base);
        FastMath_Shutdown();
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00105860 (300 B) vtable slot 18: the renderer and the video card
   destroyed, the profiler unlinked (when shown, with a console), the tree
   released, the input destroyed */
int Game_Shutdown(Game *self)
{
    GameObject *root;
    PSXControl *c;

    Game_FreeRenderer();
    Game_FreeVideoCard();
    BIT_OF(self->flags, 0, 4) = 1;
    if (g_profiler != NULL && self->console != NULL && g_profiler->enabled != 0)
        GameObject_Unlink(&g_profiler->base);
    if ((root = self->root) != NULL) {
        GO_CALL(root, 0x10, s32 (*)(GameObject *))(root);   /* GameObject_Release */
        self->root = NULL;
    }
    if ((c = self->control) != NULL) {
        if (c != NULL)
            VIRTUAL_CALL_AT(0xd20, CTRL_SLOT_DTOR, void (*)(PSXControl *, short))(c, 1);
        self->control = NULL;
    }
    return 1;
}

/* 0x00105990 (88 B) vtable slot 19: dir\name */
int Game_MakePath(Game *self, const char *name, char *out)
{
    strcpy(out, self->dir);
    strcat(out, "\\");
    strcat(out, name);
    return 1;
}

/* 0x001059f0 (40 B) vtable slot 31: no strings here */
int Game_GetString(Game *self, const char *key, char *out)
{
    strcpy(out, "No Strings Available");
    return 0;
}

/* 0x00105a20 (8 B) Initialize's hook between the logic and the game
   setup: nothing */
void Game_PostSetup(Game *self)
{
}

/* 0x00105a30 (8 B) vtable slot 32: told of the stages */
int Game_Stage(Game *self, s32 stage)
{
    return 1;
}

/* 0x00105a40 (228 B) vtable slot 4: the "General" settings */
void Game_ReadSettings(Game *self, void *settings)
{
    ParameterBlock *pb = (ParameterBlock *)settings;
    s32 fps, fopen, vibrate;

    if (!ParameterBlock_SelectSection(pb, "General"))
        return;
    ParameterBlock_GetInt(pb, "PrintFPS", 1, &fps);
    ParameterBlock_GetInt(pb, "PrintFOPEN", 1, &fopen);
    ParameterBlock_GetInt(pb, "VibrateControllers", 1, &vibrate);
    BIT_OF(self->flags2, 0, 0) = fps;
    BIT_OF(self->flags, 0, 7) = fopen;
    BIT_OF(self->flags2, 0, 1) = vibrate;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *Game_typeinfo[2] = { "Game", 0 };                /* 0x0041d7a0 */
void *Game_vtable[] = {                       /* 0x00451900 */
    (void *)Game_typeinfo, 0, (void *)Game_dtor, (void *)Game_Slot1, (void *)Game_Startup, (void *)Game_Slot3,
    (void *)Game_ReadSettings, (void *)Game_Slot5, (void *)Game_Slot6, (void *)Game_Slot7, 0,
    (void *)Game_Render, (void *)Game_Flush, (void *)Game_Tick, (void *)Game_Slot12, (void *)Game_HandleEvent,
    (void *)Game_KeyUp, (void *)Game_KeyDown, (void *)Game_SetCameras, (void *)Game_GetCameras,
    (void *)Game_Shutdown, (void *)Game_MakePath, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (void *)Game_GetString,
    (void *)Game_Stage, 0, 0, (void *)Game_CreateRenderTarget,
};
