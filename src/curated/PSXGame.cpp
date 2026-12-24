/* PSXGame.cpp - curated reconstruction of TU "PSXGame.cpp"
 * (0x1535d0-0x153a0f, asserts at 0x41f508): PSXGame (its vptr at +0x284 =
 * 0x452b00 : Game, the engine's game, curated/game.h), the PS2
 * platform's game: the video card made at Initialize, the video modes,
 * the render target, and the platform's answers to the engine's settings
 * queries (none kept: each gives its default). PSXControl.cpp ends before
 * it; the joystick device TU follows at 0x153a10. (This file replaces the
 * earlier PSXGame.cpp, which held Initialize alone and named the video
 * card PSXGame.)
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/psx_video_card.h"
#include "curated/psx_render.h"         /* Mem_*, strcpy, g_renderer, g_videoCard */
#include "curated/psx_game.h"           /* PSXGame, Game, Game_* */

extern PSXVideoCard *PSXVideoCard_ctor(PSXVideoCard *self);                     /* 0x0015dc50 */
extern PSXVideoCard *PSXVideoCard_Init(PSXVideoCard *self);                     /* 0x0015dee0 */
extern int   PSXVideoCard_SetModeIndex(PSXVideoCard *self, s32 index);          /* 0x0015e0e0 */
extern Renderer *PSXRenderTarget_ctor(Renderer *self);                          /* 0x00156c80 */
extern void  RenderTarget_SetCamera(RenderTarget *self, Camera *camera);       /* 0x00164190 */

static const char kFile[] = "PSXGame.cpp";

#define GAME_CALL(g, slot, T)   VIRTUAL_CALL((g), base.vptr, (slot), T)
#define RT_CALL(o, slot, T)     VIRTUAL_CALL((o), vtbl50, (slot), T)

PSXVideoCard *g_videoCard;                      /* 0x0048a1e0 */

int   PSXGame_PreInitialize(PSXGame *self);

/* 0x001535d0 (64 B) */
PSXGame *PSXGame_ctor(PSXGame *self)
{
    Game_ctor(&self->base);
    self->base.vptr = PSXGAME_VTABLE;
    self->field_294 = 3;
    return self;
}

/* 0x00153610 (96 B) vtable slot 0 */
PSXGame *PSXGame_dtor(PSXGame *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXGAME_VTABLE;
        Game_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00153670 (8 B) vtable slot 2: the base's (a tail call) */
int PSXGame_Startup(PSXGame *self)
{
    return Game_Startup(&self->base);
}

/* 0x00153680 (172 B) a video mode chosen (else error, if given, says so
   and 0), the video card made (g_videoCard) and set up, then the base's
   Initialize */
int PSXGame_Initialize(PSXGame *self, char *error)
{
    PSXVideoCard *card;

    PSXGame_PreInitialize(self);
    if (!GAME_CALL(self, GAME_SLOT_CHOOSE_MODE, int (*)(PSXGame *, s32))(self, 0)) {
        if (error != NULL)
            strcpy(error, "PSXGame::Initialize() didn't find a suitable mode");
        return 0;
    }
    card = (PSXVideoCard *)Mem_New(0x330, kFile, 71);
    if (card != NULL)
        card = PSXVideoCard_ctor(card);
    g_videoCard = card;
    PSXVideoCard_Init(card);
    return Game_Initialize(&self->base, error);
}

/* 0x00153730 (32 B) vtable slot 15: the base's KeyDown */
int PSXGame_KeyDown(PSXGame *self, s32 key, s32 b)
{
    return Game_KeyDown(&self->base, key, b) != 0;
}

/* 0x00153750 (240 B) vtable slot 20: video mode index mode (-1: none):
   the render target remade for it, keeping its camera and viewport */
int PSXGame_SetVideoMode(PSXGame *self, s32 mode)
{
    Renderer *r;
    Camera *cam;

    if (mode == -1)
        return 0;
    r = g_renderer;
    cam = (r != NULL) ? r->camera : NULL;
    if (r != NULL) {
        if (r != NULL)                                  /* (the delete's own test) */
            RT_CALL(r, 0x08, void (*)(Renderer *, short))(r, 1);
        g_renderer = NULL;
    }
    PSXVideoCard_SetModeIndex(g_videoCard, mode);
    if (!GAME_CALL(self, GAME_SLOT_CREATE_TARGET, int (*)(PSXGame *))(self))
        return 0;
    if (g_renderer != NULL) {
        if (cam != NULL) {
            RenderTarget_SetCamera((RenderTarget *)g_renderer, cam);
            RT_CALL(g_renderer, RT_SLOT_SET_VIEWPORT, void (*)(Renderer *, void *))(
                g_renderer, (u8 *)cam + 0x1f0);
        }
    }
    return 1;
}

/* 0x00153840 (8 B) vtable slot 36: a mode is always found */
int PSXGame_ChooseMode(PSXGame *self, s32 a)
{
    return 1;
}

/* 0x00153850 (8 B) vtable slot 8 */
int PSXGame_Slot8(PSXGame *self)
{
    return 1;
}

/* 0x00153860 (8 B) vtable slot 9: the base's (a tail call) */
int PSXGame_Slot9(PSXGame *self)
{
    return Game_Render(&self->base);
}

/* 0x00153870 (80 B) vtable slot 33: a PSXRenderTarget (it becomes
   g_renderer) set up on the video card */
int PSXGame_NewRenderTarget(PSXGame *self)
{
    Renderer *r = (Renderer *)Mem_New(0xe0, kFile, 221);

    if (r != NULL)
        r = PSXRenderTarget_ctor(r);
    return RT_CALL(r, 0x0c, int (*)(Renderer *, PSXVideoCard *))(r, g_videoCard);
}

/* 0x001538c0 (128 B) vtable slot 34: the 640x448 32-bit mode set, then
   the render target */
int PSXGame_InitVideo(PSXGame *self)
{
    if (!VIRTUAL_CALL(g_videoCard, base.vptr, VC_SLOT_SET_MODE, int (*)(PSXVideoCard *, s32, s32, s32, s32, s32, s32, s32))(g_videoCard, 640, 448, 32, 2, 0, 1,
                                                            1))
        return 0;
    return GAME_CALL(self, GAME_SLOT_CREATE_TARGET, int (*)(PSXGame *))(self) != 0;
}

/* 0x00153940 (8 B) (inlined nowhere; Initialize's first step) */
int PSXGame_PreInitialize(PSXGame *self)
{
    return 1;
}

/* the settings queries (vtable slots 21-30): no settings are kept, each
   answers its default */

/* 0x00153950 (8 B) vtable slot 21 */
s32 PSXGame_GetInt(PSXGame *self, const char *key, s32 def)
{
    return def;
}

/* 0x00153960 (8 B) vtable slot 22 */
float PSXGame_GetFloat(PSXGame *self, const char *key, float def)
{
    return def;
}

/* 0x00153970 (8 B) vtable slot 23 */
s32 PSXGame_GetBool(PSXGame *self, const char *key, s32 def)
{
    return def;
}

/* 0x00153980 (36 B) vtable slot 24 */
int PSXGame_GetString(PSXGame *self, const char *key, const char *def, char *out)
{
    strcpy(out, def);
    return 0;
}

/* 0x001539b0 (8 B) vtable slot 25 */
int PSXGame_Slot25(PSXGame *self)
{
    return 0;
}

/* 0x001539c0 (8 B) vtable slot 26 */
int PSXGame_Slot26(PSXGame *self)
{
    return 0;
}

/* 0x001539d0 (8 B) vtable slot 27 */
int PSXGame_Slot27(PSXGame *self)
{
    return 0;
}

/* 0x001539e0 (8 B) vtable slot 28 */
int PSXGame_Slot28(PSXGame *self)
{
    return 0;
}

/* 0x001539f0 (8 B) vtable slot 29 */
int PSXGame_Slot29(PSXGame *self)
{
    return 0;
}

/* 0x00153a00 (8 B) vtable slot 30 */
int PSXGame_Slot30(PSXGame *self)
{
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *Game_typeinfo[2] = { "Game", 0 };                /* 0x0041f528 */
static const void *PSXGame_typeinfo_bases[] = {              /* 0x0041f530 */
    (void *)Game_typeinfo, 0, 0, 0,
};
static const void *PSXGame_typeinfo[2] = { "PSXGame", PSXGame_typeinfo_bases };             /* 0x0041f540 */
void *PSXGame_vtable[] = {                    /* 0x00452b00 */
    (void *)PSXGame_typeinfo, 0, (void *)PSXGame_dtor, (void *)Game_Slot1, (void *)PSXGame_Startup,
    (void *)Game_Slot3, (void *)Game_ReadSettings, (void *)Game_Slot5, (void *)Game_Slot6, (void *)Game_Slot7,
    (void *)PSXGame_Slot8, (void *)PSXGame_Slot9, (void *)Game_Flush, (void *)Game_Tick, (void *)Game_Slot12,
    (void *)Game_HandleEvent, (void *)Game_KeyUp, (void *)PSXGame_KeyDown, (void *)Game_SetCameras,
    (void *)Game_GetCameras, (void *)Game_Shutdown, (void *)Game_MakePath, (void *)PSXGame_SetVideoMode,
    (void *)PSXGame_GetInt, (void *)PSXGame_GetFloat, (void *)PSXGame_GetBool, (void *)PSXGame_GetString,
    (void *)PSXGame_Slot25, (void *)PSXGame_Slot26, (void *)PSXGame_Slot27, (void *)PSXGame_Slot28,
    (void *)PSXGame_Slot29, (void *)PSXGame_Slot30, (void *)Game_GetString, (void *)Game_Stage,
    (void *)PSXGame_NewRenderTarget, (void *)PSXGame_InitVideo, (void *)Game_CreateRenderTarget,
    (void *)PSXGame_ChooseMode,
};
