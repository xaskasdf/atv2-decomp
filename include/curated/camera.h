/* camera.h - Camera (TU Camera.cpp, 0x11a3e0-0x11b64f), for the curated
 * TUs: the engine's camera, a searchable GameObject placed in the search
 * nodes at its position. It keeps a view (pos, dir, up, roll), a
 * perspective (fov in degrees, near, far, aspect) and a viewport, and
 * builds the matrices from them (slot UPDATE). The renderer draws from
 * one camera (RenderTarget.camera); its frame buffers are refreshed by
 * the changed / viewportDirty countdowns (the buffer count + 1 each).
 * PSXCamera (psx_camera.h) derives from it.
 */
#ifndef CURATED_CAMERA_H
#define CURATED_CAMERA_H

#include "curated/collision_object.h"  /* SearchableObject, GameObject, Vec4 */

typedef struct Camera Camera;
struct SearchNode;

/* Camera (vtable 0x451ca0 : GameObject, 0x260 B) */
struct Camera {
    GameObject  base;               /* +0x000 */
    SearchableObject search;        /* +0x030 */
    SearchPlacement *placement;     /* +0x034 Place's */
    struct SearchNode *node;        /* +0x038 the node it is in */
    u8          pad3c[4];
    Vec4        field_40[4];        /* +0x040 identity */
    Vec4        proj[4];            /* +0x080 the perspective */
    Vec4        view[4];            /* +0x0c0 the world to the view */
    Vec4        viewProj[4];        /* +0x100 view x proj */
    Vec4        screen[4];          /* +0x140 the perspective to the screen (identity;
                                       PSXCamera's: to GS coordinates) */
    Vec4        pos;                /* +0x180 (0, 0, 0, 1) */
    Vec4        dir;                /* +0x190 unit (0, 0, 1, 1) */
    Vec4        up;                 /* +0x1a0 unit (0, 1, 0, 1) */
    Vec4        prevPos;            /* +0x1b0 at the last Tick */
    Vec4        prevDir;            /* +0x1c0 */
    Vec4        velocity;           /* +0x1d0 pos - prevPos at the last Tick */
    float       fov;                /* +0x1e0 degrees (77) */
    float       roll;               /* +0x1e4 */
    float       focal;              /* +0x1e8 the viewport's half width over tan(fov / 2) */
    float       aspectScale;        /* +0x1ec Init's */
    u32         vpX;                /* +0x1f0 the viewport */
    u32         vpY;                /* +0x1f4 */
    u32         vpW;                /* +0x1f8 */
    u32         vpH;                /* +0x1fc */
    float       vpMinZ;             /* +0x200 0 */
    float       vpMaxZ;             /* +0x204 1 */
    float       aspect;             /* +0x208 the viewport's h / w over aspectScale x the
                                       screen's */
    float       nearZ;              /* +0x20c 1 */
    float       farZ;               /* +0x210 100000 */
    s32         width;              /* +0x214 the screen's */
    s32         height;             /* +0x218 */
    s32         viewportDirty;      /* +0x21c frames the viewport is still cleared */
    s32         changed;            /* +0x220 frames still to redraw */
    s32         field_224;          /* +0x224 1 */
    s32         field_228;          /* +0x228 1 */
    float       field_22c;          /* +0x22c 109 */
    float       field_230;          /* +0x230 10 */
    void       *file;               /* +0x234 fclose'd by the dtor */
    s32         field_238;          /* +0x238 */
    s32         field_23c;          /* +0x23c */
    s32         field_240;          /* +0x240 */
    s32         field_244;          /* +0x244 */
    s32         field_248;          /* +0x248 */
    s32         field_24c;          /* +0x24c */
    float       moved;              /* +0x250 |velocity| */
    float       turned;             /* +0x254 the angle between dir and prevDir */
    u8          pad258[8];
};

/* Camera's own vtable slots (byte offsets; GameObject's to 0x70) */
#define CAM_SLOT_SCREENSHOT     0x74    /* 27 (empty) */
#define CAM_SLOT_UPDATE         0x78    /* 28 the matrices */
#define CAM_SLOT_SET_DEPTH      0x7c    /* 29 (float near, float far) */
#define CAM_SLOT_LOOK_AT        0x80    /* 30 (const Vec4 *target) */

Camera *Camera_ctor(Camera *self, int active);                                  /* 0x0011a3e0 */
Camera *Camera_Init(Camera *self, s32 width, s32 height, float aspectScale);    /* 0x0011a680 */
void  Camera_Place(Camera *cam, void *space, s32 mode);                         /* 0x0011a730 */
void  Camera_Unplace(Camera *cam);                                              /* 0x0011a7c0 */
int   Camera_SetScreen(Camera *self, float aspectScale, s32 width, s32 height); /* 0x0011a810 */
int   Camera_SetViewportRect(Camera *self, s32 x, s32 y, s32 w, s32 h);         /* 0x0011a850 */
int   Camera_ApplyViewport(Camera *self);                                       /* 0x0011a8d0 */
int   Camera_RenderPre3D(Camera *self);                                         /* 0x0011a920 */
int   Camera_Tick(Camera *self, float dt);                                      /* 0x0011a9b0 */
int   Camera_ResetClip(Camera *cam);                                            /* 0x0011ab50 */
int   Camera_PrepareGeom(Camera *self);                                         /* 0x0011abd0 */
int   Camera_Render3D(Camera *self);                                            /* 0x0011ac20 */
int   Camera_CopyViewport(Camera *self, const Camera *from);                    /* 0x0011acd0 */
void  Camera_SetFov(Camera *self, float fov);                                   /* 0x0011acf0 */
void  Camera_SetClip(Camera *cam, float nearZ, float farZ);                     /* 0x0011ad20 */
void  Camera_SetView(Camera *cam, const Vec4 *pos, const Vec4 *dir, const Vec4 *up,
                     const float *roll, const float *fov);                      /* 0x0011ad90 */
void  Camera_GetView(Camera *cam, Vec4 *pos, Vec4 *dir, Vec4 *up, float *roll,
                     float *fov);                                               /* 0x0011ae30 */
int   Camera_LookAt(Camera *self, const Vec4 *target);                          /* 0x0011ae90 */
void  Camera_Update(Camera *self);                                              /* 0x0011b070 */
void  Camera_SetDepth(Camera *self, float nearZ, float farZ);                   /* 0x0011b220 */
Camera *Camera_dtor(Camera *self, short flag);                                  /* 0x0011b2d0 */
void  Camera_Activate(Camera *self);                                            /* 0x0011b3f0 */
void  Camera_Deactivate(Camera *self);                                          /* 0x0011b440 */
int   Camera_Restore(Camera *self);                                             /* 0x0011b450 */
int   Camera_KeyDown(Camera *self, s32 a, s32 b);                               /* 0x0011b490 */
int   Camera_SetViewportClamped(Camera *self, s32 x, s32 y, s32 w, s32 h);      /* 0x0011b4b0 */
void  Camera_GetViewportRect(Camera *self, s32 *out);                           /* 0x0011b500 */
void  Camera_GetViewportSize(Camera *self, s32 *out);                           /* 0x0011b540 */
void  Camera_SetViewport(Camera *cam, const s32 *vp, s32 *saved);               /* 0x0011b5d0 */
void  Camera_Screenshot(Camera *self);                                          /* 0x0011b640 */

#endif /* CURATED_CAMERA_H */
