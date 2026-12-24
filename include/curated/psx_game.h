/* psx_game.h - the PS2 platform's game (TU PSXGame.cpp, 0x1535d0-0x153a0f),
 * for the curated TUs: PSXGame, a Game (curated/game.h) with the video
 * card, the video modes and the render target; QuadzillaGame
 * (curated/quadzilla_game.h) derives from it.
 */
#ifndef CURATED_PSX_GAME_H
#define CURATED_PSX_GAME_H

#include "curated/game.h"
#include "curated/vtables.h"

/* PSXGame (0x298 B; its vptr at +0x284 = 0x452b00; QuadzillaGame's fields
   follow) */
typedef struct PSXGame {
    Game        base;               /* +0x000 (its vptr at +0x284) */
    u8          pad288[0xc];
    s32         field_294;          /* +0x294 3 */
} PSXGame;

#define PSXGAME_VTABLE          (PSXGame_vtable)

PSXGame *PSXGame_ctor(PSXGame *self);                                           /* 0x001535d0 */
PSXGame *PSXGame_dtor(PSXGame *self, short flag);                               /* 0x00153610 */
int   PSXGame_Startup(PSXGame *self);                                           /* 0x00153670 */
int   PSXGame_Initialize(PSXGame *self, char *error);                           /* 0x00153680 */
int   PSXGame_KeyDown(PSXGame *self, s32 key, s32 b);                           /* 0x00153730 */
int   PSXGame_SetVideoMode(PSXGame *self, s32 mode);                            /* 0x00153750 */

#endif /* CURATED_PSX_GAME_H */
