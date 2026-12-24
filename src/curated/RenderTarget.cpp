/* RenderTarget.cpp - curated reconstruction of TU "RenderTarget.cpp"
 * (0x1640d0-0x16421f): RenderTarget (vtable 0x452dc0, no base), what a
 * frame is drawn into. PSXRenderTarget (vtable 0x452c70) implements it and
 * is g_renderer. Quadtree.cpp ends before it; SelectiveGravityModel.cpp
 * follows at 0x164220.
 *
 * It replaces the earlier stub of this name, whose entries came from the
 * shifted readable module RenderTarget.c.gen: the Quadtree.cpp ones are
 * curated there, the rest are PSXVideoCard.cpp's. Slots 7, 9 and
 * 13 (0x1641f0-0x16421f) are missing from the catalog. Checked against the
 * disassembly.
 */
#include "curated/psx_render.h"                /* RenderTarget, Mem_Delete */
#include "curated/vtables.h"
#include "curated/camera.h"                    /* Camera_SetScreen */

#define CAM_SCREEN_W(c)         CAM_S32(c, 0x214)
#define CAM_SCREEN_H(c)         CAM_S32(c, 0x218)

/* 0x001640d0 (60 B) RenderTarget::RenderTarget */
RenderTarget *RenderTarget_ctor(RenderTarget *self)
{
    self->vptr = RenderTarget_vtable;
    self->camera = NULL;
    self->field_2c = 0;
    self->bufferCount = 0;
    self->bufferIndex = 0;
    self->frameCount = 0;
    self->field_20 = 0;
    self->field_30[0] = 0;
    self->field_30[1] = 0;
    self->field_30[2] = 0;
    self->field_30[3] = 0;
    return self;
}

/* 0x00164110 (76 B) RenderTarget::~RenderTarget (vtable slot 0) */
RenderTarget *RenderTarget_dtor(RenderTarget *self, short flag)
{
    if (self != NULL) {
        self->vptr = RenderTarget_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00164160 (44 B) a frame is done: the next buffer, round robin */
void RenderTarget_NextFrame(RenderTarget *self)
{
    if (++self->bufferIndex == self->bufferCount)
        self->bufferIndex = 0;
    self->frameCount++;
}

/* 0x00164190 (96 B) draws from camera (or none); a camera whose screen
   size differs from the target's is set to 640x448 at 4:3 (fixed, as in
   the original) */
void RenderTarget_SetCamera(RenderTarget *self, Camera *camera)
{
    self->camera = camera;
    if (self->camera == NULL)
        return;
    if (self->screenWidth != CAM_SCREEN_W(self->camera) ||
        self->screenHeight != CAM_SCREEN_H(self->camera))
        Camera_SetScreen(self->camera, 4.0f / 3.0f, 640, 448);
}

/* 0x001641f0 (8 B, missing from the catalog) vtable slot 7: nothing to wait
   for */
int RenderTarget_Sync(RenderTarget *self, int arg)
{
    return 0;
}

/* 0x00164200 (8 B, missing from the catalog) vtable slot 9 (empty; it is
   not overridden by PSXRenderTarget) */
void RenderTarget_virtual_9(RenderTarget *self)
{
}

/* 0x00164210 (12 B, missing from the catalog) vtable slot 13: the fog's
   distance range (PSXRenderTarget also derives its VU1 fog constants) */
void RenderTarget_SetFogRange(RenderTarget *self, float start, float end)
{
    self->fogEnd = end;
    self->fogStart = start;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RenderTarget_typeinfo[2] = { "RenderTarget", 0 };        /* 0x0041fc60 */
void *RenderTarget_vtable[] = {               /* 0x00452dc0 */
    (void *)RenderTarget_typeinfo, 0, (void *)RenderTarget_dtor, 0, 0, 0, 0, 0, 0, (void *)RenderTarget_Sync,
    0, (void *)RenderTarget_virtual_9, 0, 0, 0, (void *)RenderTarget_SetFogRange,
};
