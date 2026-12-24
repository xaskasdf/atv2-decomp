/* fog.h - curated: Fog (TU fog.cpp, 0x12b110-0x12b6cf), the level's
 * distance fog: a GameObject that sets the camera's far clip and the
 * renderer's fog range each frame, and sends the fog colour to the GS
 * (FOGCOL) when it changes. The game layer makes one per level (Mem_New
 * 0x68, Fog_ctor(1), Fog_Init).
 */
#ifndef CURATED_FOG_H
#define CURATED_FOG_H

#include "curated/game_object.h"        /* GameObject */
#include "curated/psx_render.h"         /* DmaRenderItem, Vec4 */

/* Fog (vtable 0x452120 : GameObject, 0x68 B) */
typedef struct Fog {
    GameObject  base;               /* +0x00 */
    u32         color;              /* +0x30 0xffRRGGBB (the alpha forced) */
    float       start;              /* +0x34 the renderer's fog range */
    float       end;                /* +0x38 and the camera's far clip */
    float       blend;              /* +0x3c the end from near (0) to far (1) */
    float       density;            /* +0x40 at most 1: the start from end - depth (0) to
                                       0 (1) */
    s32         field_44;           /* +0x44 0 */
    s32         field_48;           /* +0x48 1 */
    s32         field_4c;           /* +0x4c 0 */
    float       far;                /* +0x50 the end at blend 1 */
    float       near;               /* +0x54 the end at blend 0 */
    float       depth;              /* +0x58 */
    DmaRenderItem *packet;          /* +0x5c the FOGCOL packet */
    s32         dirty;              /* +0x60 the colour to send */
    u8          pad64[4];
} Fog;

Fog  *Fog_ctor(Fog *self, int active);                                          /* 0x0012b110 */
Fog  *Fog_dtor(Fog *self, short flag);                                          /* 0x0012b160 */
Fog  *Fog_Init(Fog *self, u32 color, float blend, float density, float far, float near,
               float depth);                                                    /* 0x0012b1e0 */
void  Fog_SetColor(Fog *self, u32 color, float blend, float density, s32 unused); /* 0x0012b2a0 */
void  Fog_SetRange(Fog *self, float far, float near, float depth);              /* 0x0012b330 */
int   Vec4_RotateAbout(const Vec4 *axis, const Vec4 *v, Vec4 *out, float angle); /* 0x0012b550 */

#endif /* CURATED_FOG_H */
