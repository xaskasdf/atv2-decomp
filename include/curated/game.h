/* game.h - the engine's game (TU Game.cpp, 0x103fb0-0x105b2f), for the
 * curated TUs: Game, the base of PSXGame (and QuadzillaGame through it;
 * the game instance is g_gameConfig). It owns the object tree's roots,
 * the sound world, the input, the debug console, the frame loop (Tick,
 * then Render through up to four cameras) and the general settings.
 */
#ifndef CURATED_GAME_H
#define CURATED_GAME_H

#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/camera.h"

struct AuralScape;
struct PSXControl;

/* Game (0x288 B: its vptr at +0x284, vtable 0x451900) */
typedef struct Game {
    struct AuralScape *sound;       /* +0x000 the sound world (under root, last) */
    struct PSXControl *control;     /* +0x004 the input (Startup); its vptr at +0xd20 */
    s32         field_08;           /* +0x008 1 */
    s32         view;               /* +0x00c the camera being rendered (0 .. 3) */
    GameObject *world;              /* +0x010 the world (under root): the texture cache,
                                       the lights, the game's objects */
    void       *console;            /* +0x014 the debug console */
    s32         field_18;           /* +0x018 */
    char        name[0x104];        /* +0x01c "" */
    s32         paused;             /* +0x120 */
    s32         pauseNext;          /* +0x124 paused from the next Tick */
    char        dir[0x104];         /* +0x128 the directory slot 19 builds paths in */
    u8          flags;              /* +0x22c GAMEF_* */
    u8          flags2;             /* +0x22d GAMEF2_* */
    u8          pad22e[2];
    s32         stage;              /* +0x230 GAMESTAGE_*: the dispatch running */
    u32         now;                /* +0x234 ms, this Tick */
    u32         last;               /* +0x238 ms, the last */
    float       fps;                /* +0x23c frames shown a second (the debug overlay) */
    float       frameTime;          /* +0x240 the Tick's dt (clamped) */
    float       frameRate;          /* +0x244 1 / frameTime */
    float       field_248;          /* +0x248 1 */
    float       field_24c;          /* +0x24c 1 */
    float       field_250;          /* +0x250 0 */
    float       field_254;          /* +0x254 0.05 */
    float       avgFrameTime;       /* +0x258 the last ten frames' mean */
    Camera     *cameras[4];         /* +0x25c the views (SetCameras) */
    s32         cameraCount;        /* +0x26c */
    s32         curCamera;          /* +0x270 */
    GameObject *root;               /* +0x274 the object tree's root */
    s32         lastPolys;          /* +0x278 the last frame's polys */
    s32         polys;              /* +0x27c the renderer's statA summed over the views */
    s32         field_280;          /* +0x280 */
    void      **vptr;               /* +0x284 */
} Game;

/* Game.flags */
#define GAMEF_STARTED           0x01    /* Initialize set the world up */
#define GAMEF_02                0x02
#define GAMEF_DEBUG             0x04    /* the debug keys and overlay */
#define GAMEF_FROZEN            0x08    /* no logic: Tick only renders, keys go nowhere */
#define GAMEF_SHUTDOWN          0x10
#define GAMEF_20                0x20
#define GAMEF_40                0x40
#define GAMEF_PRINT_FOPEN       0x80    /* "General" PrintFOPEN */

/* Game.flags2 */
#define GAMEF2_PRINT_FPS        0x01    /* "General" PrintFPS */
#define GAMEF2_VIBRATION        0x02    /* "General" VibrateControllers */

/* Game.stage */
#define GAMESTAGE_INIT          1
#define GAMESTAGE_TICK          2
#define GAMESTAGE_PREPARE       3
#define GAMESTAGE_PRE3D         4
#define GAMESTAGE_3D            5
#define GAMESTAGE_POST3D        6

/* Game vtable slots (byte offsets in the vtable) */
#define GAME_SLOT_DTOR          0x08    /* 0 */
#define GAME_SLOT_STARTUP       0x10    /* 2 */
#define GAME_SLOT_INIT_LOGIC    0x14    /* 3 Initialize: 1 */
#define GAME_SLOT_READ_SETTINGS 0x18    /* 4 (ParameterBlock *) */
#define GAME_SLOT_INIT_GAME     0x1c    /* 5 Initialize: 1 */
#define GAME_SLOT_RENDER_EXTRA  0x28    /* 8 pure: drawn before the 3D pass */
#define GAME_SLOT_RENDER        0x2c    /* 9 */
#define GAME_SLOT_FLUSH         0x30    /* 10 */
#define GAME_SLOT_TICK          0x34    /* 11 */
#define GAME_SLOT_HANDLE_EVENT  0x3c    /* 13 */
#define GAME_SLOT_KEYUP         0x40    /* 14 */
#define GAME_SLOT_KEYDOWN       0x44    /* 15 */
#define GAME_SLOT_SET_CAMERAS   0x48    /* 16 (c0, c1, c2, c3) */
#define GAME_SLOT_GET_CAMERAS   0x4c    /* 17 (Camera *out[4]) */
#define GAME_SLOT_SHUTDOWN      0x50    /* 18 */
#define GAME_SLOT_MAKE_PATH     0x54    /* 19 (name, out) */
#define GAME_SLOT_GET_STRING    0x84    /* 31 (key, out) */
#define GAME_SLOT_STAGE         0x88    /* 32 (stage): 1 */
#define GAME_SLOT_NEW_TARGET    0x8c    /* 33 pure: the render target */
#define GAME_SLOT_INIT_VIDEO    0x90    /* 34 pure */
#define GAME_SLOT_CREATE_TARGET 0x94    /* 35: g_renderer from slot 33 */
#define GAME_SLOT_CHOOSE_MODE   0x98    /* 36 pure (int) */

#define GAME_VTABLE             (Game_vtable)

Game *Game_ctor(Game *self);                                                    /* 0x00103fb0 */
int   Game_Slot1(Game *self);                                                   /* 0x00104200 */
int   Game_Startup(Game *self);                                                 /* 0x00104210 */
int   Game_Initialize(Game *self, char *error);                                 /* 0x00104290 */
int   Game_Slot5(Game *self);                                                   /* 0x00104640 */
int   Game_Slot3(Game *self);                                                   /* 0x00104650 */
int   Game_Slot6(Game *self);                                                   /* 0x00104660 */
int   Game_Slot7(Game *self);                                                   /* 0x00104670 */
int   Game_CreateRenderTarget(Game *self);                                      /* 0x00104680 */
int   Game_SetCameras(Game *self, Camera *c0, Camera *c1, Camera *c2, Camera *c3); /* 0x001046c0 */
void  Game_GetCameras(Game *self, Camera **out);                                /* 0x00104710 */
int   Game_Render(Game *self);                                                  /* 0x00104740 */
int   Game_Flush(Game *self);                                                   /* 0x00104fc0 */
int   Game_Tick(Game *self);                                                    /* 0x00105010 */
void  Game_Unref_001054e0(void *obj);                                           /* 0x001054e0 */
void  Game_ResetClock(Game *self);                                              /* 0x001054f0 */
int   Game_Slot12(Game *self);                                                  /* 0x001055e0 */
int   Game_HandleEvent(Game *self, s32 a, s32 b);                               /* 0x001055f0 */
int   Game_KeyUp(Game *self, s32 key, s32 b);                                   /* 0x00105620 */
int   Game_KeyDown(Game *self, s32 key, s32 b);                                 /* 0x00105670 */
Game *Game_dtor(Game *self, short flag);                                        /* 0x00105750 */
int   Game_Shutdown(Game *self);                                                /* 0x00105860 */
int   Game_MakePath(Game *self, const char *name, char *out);                   /* 0x00105990 */
int   Game_GetString(Game *self, const char *key, char *out);                   /* 0x001059f0 */
void  Game_PostSetup(Game *self);                                               /* 0x00105a20 */
int   Game_Stage(Game *self, s32 stage);                                        /* 0x00105a30 */
void  Game_ReadSettings(Game *self, void *settings);                            /* 0x00105a40 */

#endif /* CURATED_GAME_H */
