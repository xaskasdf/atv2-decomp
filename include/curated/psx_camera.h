/* psx_camera.h - PSXCamera (TU PSXCamera.cpp, 0x152320-0x152daf), for the
 * curated TUs: the engine Camera (camera.h) taken to the GS's
 * coordinates, a 4096 square with the screen in its middle. The game's
 * cameras derive from it.
 */
#ifndef CURATED_PSX_CAMERA_H
#define CURATED_PSX_CAMERA_H

#include "curated/camera.h"             /* Camera */
#include "curated/psx_render.h"         /* Vec4 */

/* PSXCamera (vtable 0x452a40 : Camera : GameObject; 0x350 B, embedded
   by its subclasses) */
typedef struct PSXCamera {
    Camera      base;               /* +0x000 */
    Vec4        projScreen[4];      /* +0x260 viewProj x screen */
    Vec4        viewScaled[4];      /* +0x2a0 proj, its x and y columns scaled by ratioX, ratioY */
    Vec4        field_2e0[4];       /* +0x2e0 view x viewScaled */
    float       near;               /* +0x320 1 */
    float       far;                /* +0x324 */
    float       x0;                 /* +0x328 the screen's left in GS coordinates */
    float       x1;                 /* +0x32c right */
    float       y0;                 /* +0x330 top */
    float       y1;                 /* +0x334 bottom */
    float       scaleX;             /* +0x338 1 */
    float       scaleY;             /* +0x33c 1 */
    float       angle;              /* +0x340 CalcAngle's, in whole degrees x 2 */
    float       ratioX;             /* +0x344 the screen's half width over its margin */
    float       ratioY;             /* +0x348 */
    u8          pad34c[4];
} PSXCamera;

PSXCamera *PSXCamera_ctor(PSXCamera *self, int active);                         /* 0x00152320 */
PSXCamera *PSXCamera_Init(PSXCamera *self, s32 width, s32 height,
                          float aspectScale);                                  /* 0x00152360 */
PSXCamera *PSXCamera_dtor(PSXCamera *self, short flag);                         /* 0x00152d50 */

/* PSXCamera_Init as a member call. MWCC evaluates the object of a member
   call at another point than a first argument when the object is an
   assignment: `(cameras[i] = new PSXCamera)->Init(..)` loads the constant
   arguments before the store (QuadzillaEvent_CreateCameras), which no call
   of PSXCamera_Init(cameras[i] = .., ..) does. The member's symbol is an
   alias of PSXCamera_Init for the link (config/symbol_aliases.csv). */
struct PSXCameraM {
    PSXCamera *Init(s32 width, s32 height, float aspectScale);
};

#endif /* CURATED_PSX_CAMERA_H */
