/* ProjectedScreen.cpp - curated reconstruction of TU "ProjectedScreen.cpp"
 * (0x333840-0x333bef, asserts at 0x4461e0): ProjectedScreen (vtable
 * 0x460530 : GameObject, 0x40 B), rectangles of the frame read back from
 * the GS into textures' pixels (the training event's screens). The
 * QuadzillaUIHallOfFame code ends before it; the IOP module loader
 * follows.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* PSXTexMap, g_renderer, Mem_* */
#include "curated/texture_cache.h"      /* g_textureCache */
#include "curated/hires_meter.h"        /* Profiler_Section */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b82a0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b82b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b82c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b82d0 (not used) */

extern void  TextureTransfer_ReadVramSync(TextureTransfer *self, void *dst, s32 sbp, s32 bufWidth,
                                          s32 width, s32 height, s32 x, s32 y, u32 psm,
                                          s32 bytes);                           /* 0x00186ca0 */

static const char kFile[] = "ProjectedScreen.cpp";

#define PROJECTEDSCREEN_VTABLE  (ProjectedScreen_vtable)
#define SOURCE_BUF_WIDTH(s)     (*(s32 *)((u8 *)(s) + 0x214))   /* the source's frame width */

/* a rectangle read back (0x10 B) */
typedef struct ScreenRect {
    void       *pixels;             /* +0x00 the texture's */
    u16         width;              /* +0x04 */
    u16         height;             /* +0x06 */
    u16         x;                  /* +0x08 in the frame */
    u16         y;                  /* +0x0a */
    u16         bytes;              /* +0x0c per pixel: 4 */
    u8          pade[2];
} ScreenRect;

/* ProjectedScreen (0x40 B) */
typedef struct ProjectedScreen {
    GameObject  base;               /* +0x00 */
    void       *source;             /* +0x30 set by its owner: its +0x214 the frame's width */
    s32         count;              /* +0x34 */
    ScreenRect *rects;              /* +0x38 Mem_AllocTemp'd */
    u8          pad3c[4];
} ProjectedScreen;

/* 0x00333840 (64 B) */
ProjectedScreen *ProjectedScreen_ctor(ProjectedScreen *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = PROJECTEDSCREEN_VTABLE;
    self->source = NULL;
    self->count = 0;
    self->rects = NULL;
    return self;
}

/* 0x00333880 (124 B) GameObject vtable slot 0 */
ProjectedScreen *ProjectedScreen_dtor(ProjectedScreen *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PROJECTEDSCREEN_VTABLE;
        if (self->rects != NULL)
            Mem_Free(self->rects, kFile, 18);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00333900 (76 B) room for count rectangles */
ProjectedScreen *ProjectedScreen_Init(ProjectedScreen *self, s32 count)
{
    self->count = count;
    self->rects = (ScreenRect *)Mem_AllocTemp(self->count << 4, kFile, 24);
    return self;
}

/* 0x00333950 (196 B) rectangle i (from 1): the frame's at x, y into tex
   (its size) */
void ProjectedScreen_SetRect(ProjectedScreen *self, s32 i, PSXTexMap *tex, s32 x, s32 y)
{
    void *pixels = VIRTUAL_CALL(tex, vtbl, PSXTEXMAP_SLOT_GET_PIXELS, void *(*)(PSXTexMap *, s32, s32, s32))(tex, 0, 0, 0);

    self->rects[i - 1].pixels = pixels;
    self->rects[i - 1].width = (s16)tex->width;
    self->rects[i - 1].height = (s16)tex->height;
    self->rects[i - 1].bytes = 4;
    self->rects[i - 1].x = x;
    self->rects[i - 1].y = y;
}

/* 0x00333a20 (444 B) the rectangles read back from the frame drawn (the
   DMA waited for; the "GS->EE" profiler section named) */
void ProjectedScreen_Read(ProjectedScreen *self)
{
    s32 i;

    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    {
        static s32 s_prof = Profiler_Section("GS->EE");     /* 0x004b82e0, guarded */

        (void)s_prof;
    }
    for (i = 0; i < self->count; i++) {
        TextureTransfer_ReadVramSync(g_textureCache->readXfer,
                                     (void *)(((u32)self->rects[i].pixels & 0x0fffffff) |
                                              0x20000000),
                                     PSXVideoCard_GetDrawFbp(g_videoCard) << 5,
                                     SOURCE_BUF_WIDTH(self->source), self->rects[i].width, self->rects[i].height, self->rects[i].x,
                                     self->rects[i].y, 0, self->rects[i].bytes);
    }
}

/* 0x00333be0 (8 B) GameObject vtable slot 16 */
int ProjectedScreen_Render3D(ProjectedScreen *self)
{
    return GameObject_Render3D(&self->base);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00446220 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446238 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00446248 */
static const void *ProjectedScreen_typeinfo_bases[] = {      /* 0x00446250 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ProjectedScreen_typeinfo[2] = { "ProjectedScreen", ProjectedScreen_typeinfo_bases };     /* 0x00446268 */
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
void *ProjectedScreen_vtable[] = {            /* 0x00460530 */
    (void *)ProjectedScreen_typeinfo, 0, (void *)ProjectedScreen_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ProjectedScreen_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
