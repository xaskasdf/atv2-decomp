/* VideoFXManager.cpp - curated reconstruction of TU "VideoFXManager.cpp"
 * (0x1d3a40-0x1d4bef, asserts at 0x426190): the screen effects of each
 * viewport (and of the whole screen) - VideoFXManager (vtable 0x4555e0 :
 * GameObject), ScreenTransition (0x455560 : GameObject) with its
 * ViewportFade (0x4554e0, a fade to black) and ColorOverlay (0x455460, a
 * coloured quad with one of four blends). InstanceMaster.cpp ends before
 * it; PSXSurfaceGeometryInstance.cpp follows at 0x1d4bf0.
 *
 * A transition draws a PSXScreenObjects.cpp screen object ("FSfade",
 * "VPfade", "FSColor", "VPColor") over its viewport; its progress runs
 * from 0 to 1 over its duration. With two viewports or more, the
 * manager's FSbegin/FSend tweaks switch the view to the whole screen and
 * back around the whole-screen effects.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"
#include "curated/psx_video_card.h"
#include "curated/text_overlay.h"      /* ScreenObject */

extern void  Camera_SetViewport(Camera *cam, const s32 *vp, s32 *saved);       /* 0x0011b5d0 */
extern void  PSXSurfaceMaterial_SetDefaultAnimPacketB(PSXSurfaceMaterial *self,
                                                      DmaTag *packet);          /* 0x001b9800 */
extern int   GameObject_RenderPre3D(GameObject *self);                          /* 0x001062e0 */

/* PSXRenderTarget.cpp's viewport tweak (only what is used) */
typedef struct PSXViewportChangeTweak {
    PSXRenderQueueTweak base;       /* +0x0 */
} PSXViewportChangeTweak;

typedef struct ViewportState {
    s32         rect[4];            /* +0x00 x, y, width, height */
    float       field_10;           /* +0x10 */
    float       field_14;           /* +0x14 */
} ViewportState;

extern PSXViewportChangeTweak *PSXViewportChangeTweak_ctor(PSXViewportChangeTweak *self); /* 0x00158760 */
extern void  PSXViewportChangeTweak_Build(PSXViewportChangeTweak *self, s32 *rect,
                                          ViewportState *save, s32 clearZ);     /* 0x00158800 */


/* ScreenTransition (vtable 0x455560 : GameObject, 0x44 B) */
typedef struct ScreenTransition {
    GameObject  base;               /* +0x00 */
    ScreenObject *overlay;          /* +0x30 */
    float       elapsed;            /* +0x34 */
    float       duration;           /* +0x38 1 */
    float       progress;           /* +0x3c 0 .. 1 */
    s32         viewport;           /* +0x40 -1: the whole screen */
} ScreenTransition;

/* ViewportFade (vtable 0x4554e0 : ScreenTransition, 0x58 B) */
typedef struct ViewportFade {
    ScreenTransition base;          /* +0x00 */
    s32         fadingOut;          /* +0x48 */
    s32         fadingIn;           /* +0x4c */
    s32         black;              /* +0x50 faded out */
} ViewportFade;

/* ColorOverlay (vtable 0x455460 : ScreenTransition, 0x60 B) */
typedef struct ColorOverlay {
    ScreenTransition base;          /* +0x00 */
    DmaTag     *blends[4];          /* +0x48 a packet setting ALPHA_1 per mode */
    s32         mode;               /* +0x58 1 */
} ColorOverlay;

/* VideoFXManager (vtable 0x4555e0 : GameObject, 0x90 B): per viewport and
   (at [4]) for the whole screen */
typedef struct VideoFXManager {
    GameObject  base;               /* +0x00 */
    s32         viewports;          /* +0x30 1 */
    PSXViewportChangeTweak *fsBegin; /* +0x34 */
    PSXViewportChangeTweak *fsEnd;  /* +0x38 */
    ViewportFade *fades[5];         /* +0x3c */
    s32         pendingFadeIn;      /* +0x50 the video card's fade in, at the next draw */
    void       *field_54[5];        /* +0x54 */
    void       *field_68[5];        /* +0x68 */
    ColorOverlay *overlays[5];      /* +0x7c */
} VideoFXManager;

static const char kFile[] = "VideoFXManager.cpp";

#define VFX_VTABLE              (VideoFXManager_vtable)
#define TRANSITION_VTABLE       (ScreenTransition_vtable)
#define FADE_VTABLE             (ViewportFade_vtable)
#define OVERLAY_VTABLE          (ColorOverlay_vtable)
#define TRANSITION_SLOT_SET_VIEWPORT 0x74  /* 27 (viewport) */
#define VC_SLOT_FADE_OUT_NOW    0x18    /* 4 (ms): slot 6 */
#define VC_SLOT_REQUEST_FADE_IN 0x1c    /* 5 (ms) */
#define CFG_VIEWPORT            0x00c   /* the viewport drawn */
#define CFG_VIEWPORTS           0x26c
#define CFG_VIEWPORT_INDEX      0x270
#define CAM_S32(cam, off)       (*(s32 *)((u8 *)(cam) + (off)))
#define VCARD_CALL(slot, T)     VIRTUAL_CALL(g_videoCard, base.vptr, (slot), T)

ScreenTransition *ScreenTransition_SetViewport(ScreenTransition *self, s32 viewport);
void  ScreenTransition_Restart(ScreenTransition *self);
ViewportFade *ViewportFade_ctor(ViewportFade *self, int active);
int   ViewportFade_FadeOut(ViewportFade *self, s32 ms);
int   ViewportFade_FadeIn(ViewportFade *self, s32 ms);
ColorOverlay *ColorOverlay_ctor(ColorOverlay *self, int active);

/* a tweak deleted (its virtual dtor; delete's own test) (inlined) */
static inline void Tweak_Delete(PSXViewportChangeTweak *t)
{
    if (t != NULL) {
        if (t != NULL)
            VIRTUAL_CALL(t, base.vptr, 8, void (*)(PSXViewportChangeTweak *, int))(t, 1);
    }
}

/* ============================================================== VideoFXManager */

/* 0x001d3a40 (152 B) */
VideoFXManager *VideoFXManager_ctor(VideoFXManager *self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = VFX_VTABLE;
    self->fsBegin = NULL;
    self->fsEnd = NULL;
    self->viewports = 1;
    for (i = 0; i < 4; i++) {
        self->fades[i] = NULL;
        self->field_54[i] = NULL;
        self->field_68[i] = NULL;
        self->overlays[i] = NULL;
    }
    self->fades[4] = NULL;
    self->pendingFadeIn = 0;
    self->field_54[4] = NULL;
    self->field_68[4] = NULL;
    self->overlays[4] = NULL;
    return self;
}

/* 0x001d3ae0 (172 B) vtable slot 0 */
VideoFXManager *VideoFXManager_dtor(VideoFXManager *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = VFX_VTABLE;
        Tweak_Delete(self->fsBegin);
        Tweak_Delete(self->fsEnd);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d3b90 (400 B) a colour overlay per viewport and one for the whole
   screen (with the tweaks when the screen is split), as children */
VideoFXManager *VideoFXManager_Init(VideoFXManager *self, s32 viewports)
{
    PSXViewportChangeTweak *t;
    ColorOverlay *o;
    s32 i;

    self->viewports = viewports;
    if (!(self->viewports <= 1)) {
        t = (PSXViewportChangeTweak *)Mem_New(0xc, kFile, 50);
        self->fsBegin = (t != NULL) ? PSXViewportChangeTweak_ctor(t) : t;
        VIRTUAL_CALL(&(self->fsBegin)->base, vptr, 0xc, void (*)(PSXRenderQueueTweak *, const char *))(
            &self->fsBegin->base, "FSbegin");
        t = (PSXViewportChangeTweak *)Mem_New(0xc, kFile, 52);
        self->fsEnd = (t != NULL) ? PSXViewportChangeTweak_ctor(t) : t;
        VIRTUAL_CALL(&(self->fsEnd)->base, vptr, 0xc, void (*)(PSXRenderQueueTweak *, const char *))(
            &self->fsEnd->base, "FSend");
    }
    for (i = 0; i < self->viewports; i++) {
        o = (ColorOverlay *)Mem_New(sizeof(ColorOverlay), kFile, 58);
        if (o != NULL)
            o = ColorOverlay_ctor(o, 1);
        self->overlays[i] = o;
        VIRTUAL_CALL(&(self->overlays[i])->base, base.vptr, TRANSITION_SLOT_SET_VIEWPORT, ScreenTransition *(*)(ScreenTransition *, s32))(&self->overlays[i]->base, i);
        GameObject_AddChild(&self->base, &self->overlays[i]->base.base, 10);
    }
    o = (ColorOverlay *)Mem_New(sizeof(ColorOverlay), kFile, 62);
    if (o != NULL)
        o = ColorOverlay_ctor(o, 1);
    self->overlays[4] = o;
    VIRTUAL_CALL(&(self->overlays[4])->base, base.vptr, TRANSITION_SLOT_SET_VIEWPORT, ScreenTransition *(*)(ScreenTransition *, s32))(&self->overlays[4]->base, -1);
    GameObject_AddChild(&self->base, &self->overlays[4]->base.base, 10);
    return (VideoFXManager *)GameObject_Self(&self->base);
}

/* 0x001d3d20 (248 B) a fade per viewport and one for the whole screen, as
   children */
void VideoFXManager_InitFades(VideoFXManager *self)
{
    ViewportFade *f;
    s32 i;

    for (i = 0; i < self->viewports; i++) {
        f = (ViewportFade *)Mem_New(sizeof(ViewportFade), kFile, 76);
        if (f != NULL)
            f = ViewportFade_ctor(f, 1);
        self->fades[i] = f;
        VIRTUAL_CALL(&(self->fades[i])->base, base.vptr, TRANSITION_SLOT_SET_VIEWPORT, ScreenTransition *(*)(ScreenTransition *, s32))(&self->fades[i]->base, i);
        GameObject_AddChild(&self->base, &self->fades[i]->base.base, 10);
    }
    f = (ViewportFade *)Mem_New(sizeof(ViewportFade), kFile, 80);
    if (f != NULL)
        f = ViewportFade_ctor(f, 1);
    self->fades[4] = f;
    VIRTUAL_CALL(&(self->fades[4])->base, base.vptr, TRANSITION_SLOT_SET_VIEWPORT, ScreenTransition *(*)(ScreenTransition *, s32))(&self->fades[4]->base, -1);
    GameObject_AddChild(&self->base, &self->fades[4]->base.base, 10);
}

/* 0x001d3e20 (140 B) the screen faded out over ms: by the whole-screen
   fade, or at once by the video card; 0 when already fading out */
int VideoFXManager_FadeOut(VideoFXManager *self, s32 ms, int smooth)
{
    ViewportFade *f = self->fades[4];

    if (f->fadingOut != 0)
        return 0;
    if (smooth) {
        ViewportFade_FadeOut(f, ms);
    } else {
        VCARD_CALL(VC_SLOT_FADE_OUT_NOW, void (*)(PSXVideoCard *, s32))(g_videoCard, ms);
        self->fades[4]->black = 1;
        self->fades[4]->fadingOut = 0;
        self->fades[4]->fadingIn = 0;
        self->fades[4]->base.progress = 0.0f;
    }
    return 1;
}

/* 0x001d3eb0 (124 B) the screen faded in over ms: by the whole-screen
   fade, or by the video card at the next draw; 0 when already fading in */
int VideoFXManager_FadeIn(VideoFXManager *self, s32 ms, int smooth)
{
    ViewportFade *f = self->fades[4];

    if (f->fadingIn != 0)
        return 0;
    if (smooth) {
        ViewportFade_FadeIn(f, ms);
    } else {
        self->pendingFadeIn = 1;
        self->fades[4]->black = 0;
        self->fades[4]->fadingOut = 0;
        self->fades[4]->fadingIn = 0;
        self->fades[4]->base.progress = 0.0f;
        self->fades[4]->base.duration = (float)ms;
    }
    return 1;
}

/* 0x001d3f30 (32 B) black: the video card's fade or the whole-screen
   fade's */
int VideoFXManager_IsFaded(VideoFXManager *self)
{
    return (g_videoCard->flags31c & 1) | self->fades[4]->black;
}

/* 0x001d3f50 (252 B) vtable slot 16: the video card's fade in started when
   due (at once while fading in from its own black), the whole screen
   switched to around the children when the screen is split */
int VideoFXManager_Render3D(VideoFXManager *self)
{
    ViewportState state, save;

    if (self->fades[4]->fadingIn != 0 && (g_videoCard->flags31c & 1))
        VCARD_CALL(VC_SLOT_REQUEST_FADE_IN, void (*)(PSXVideoCard *, s32))(g_videoCard, 0);
    if (self->pendingFadeIn != 0) {
        VCARD_CALL(VC_SLOT_REQUEST_FADE_IN, void (*)(PSXVideoCard *, s32))(
            g_videoCard, (s32)self->fades[4]->base.duration);
        self->pendingFadeIn = 0;
    }
    if (self->fsBegin != NULL && self->fsEnd != NULL) {
        state.rect[0] = 0;
        state.rect[1] = 0;
        state.rect[2] = 640;
        state.rect[3] = 448;
        PSXViewportChangeTweak_Build(self->fsBegin, state.rect, &save, 1);
        PSXRenderQueueTweak_Submit(&self->fsBegin->base);
        PSXViewportChangeTweak_Build(self->fsEnd, save.rect, &state, 0);
        PSXRenderQueueTweak_Submit(&self->fsEnd->base);
    }
    return GameObject_Render3D(&self->base);
}

/* ============================================================ ScreenTransition */

/* 0x001d4050 (76 B) */
ScreenTransition *ScreenTransition_ctor(ScreenTransition *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = TRANSITION_VTABLE;
    self->overlay = NULL;
    self->elapsed = 0.0f;
    self->duration = 1.0f;
    self->progress = 0.0f;
    self->viewport = 0;
    return self;
}

/* 0x001d40a0 (120 B) vtable slot 0 */
ScreenTransition *ScreenTransition_dtor(ScreenTransition *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TRANSITION_VTABLE;
        if (self->overlay != NULL)
            ScreenObject_dtor(self->overlay, 1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d4120 (8 B) vtable slot 27 (a tail call) */
ScreenTransition *ScreenTransition_SetViewport(ScreenTransition *self, s32 viewport)
{
    self->viewport = viewport;
    return (ScreenTransition *)GameObject_Self(&self->base);
}

/* 0x001d4130 (8 B) */
void ScreenTransition_Restart(ScreenTransition *self)
{
    self->elapsed = 0.0f;
}

/* 0x001d4140 (124 B) vtable slot 12: the progress advanced */
int ScreenTransition_Tick(ScreenTransition *self, float dt)
{
    float f;

    if (self->progress < 1.0f && self->duration != 0.0f) {
        self->elapsed = self->elapsed + dt;
        f = self->elapsed / self->duration;
        self->progress = FMIN(f, 1.0f);             /* (min.s) */
    }
    return GameObject_Tick(&self->base, dt);
}

/* =============================================================== ViewportFade */

/* 0x001d41c0 (60 B) */
ViewportFade *ViewportFade_ctor(ViewportFade *self, int active)
{
    ScreenTransition_ctor(&self->base, active);
    self->base.base.vptr = FADE_VTABLE;
    self->fadingOut = 0;
    self->fadingIn = 0;
    self->black = 0;
    return self;
}

/* 0x001d4200 (92 B) vtable slot 0 */
ViewportFade *ViewportFade_dtor(ViewportFade *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = FADE_VTABLE;
        ScreenTransition_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d4260 (228 B) vtable slot 27: the viewport's screen object (the
   whole screen's for -1), off until a fade starts */
ViewportFade *ViewportFade_SetViewport(ViewportFade *self, s32 viewport)
{
    ScreenObject *o;

    ScreenTransition_SetViewport(&self->base, viewport);
    o = (ScreenObject *)Mem_New(sizeof(ScreenObject), kFile, 513);
    self->base.overlay = (o != NULL) ? ScreenObject_ctor(o) : o;
    if (viewport == -1)
        ScreenObject_Setup(self->base.overlay, "FSfade", 0.0f, 0.0f, 0);
    else
        ScreenObject_Setup(self->base.overlay, "VPfade", 0.0f, 0.0f, 0);
    self->base.overlay->w = 640.0f;
    self->base.overlay->h = 448.0f;
    self->base.overlay->field_14 = 0;
    self->base.overlay->alpha = 0xff;
    GO_VCALL0(&self->base.base, GO_SLOT_DEACTIVATE);
    return self;
}

/* 0x001d4350 (172 B) a fade to black over ms (from where a fade in had
   got to); on at once */
int ViewportFade_FadeOut(ViewportFade *self, s32 ms)
{
    ScreenTransition_Restart(&self->base);
    self->base.duration = (float)ms / 1000.0f;
    if (self->fadingIn != 0)
        self->base.elapsed = self->base.duration * (1.0f - self->base.progress);
    if (ms == 0)
        self->base.progress = 1.0f;
    else
        self->base.progress = 0.0f;
    self->fadingOut = 1;
    self->fadingIn = 0;
    GO_VCALL0(&self->base.base, GO_SLOT_ACTIVATE);
    return 1;
}

/* 0x001d4400 (172 B) a fade from black (as FadeOut) */
int ViewportFade_FadeIn(ViewportFade *self, s32 ms)
{
    ScreenTransition_Restart(&self->base);
    self->base.duration = (float)ms / 1000.0f;
    if (self->fadingOut != 0)
        self->base.elapsed = self->base.duration * (1.0f - self->base.progress);
    if (ms == 0)
        self->base.progress = 1.0f;
    else
        self->base.progress = 0.0f;
    self->fadingIn = 1;
    self->fadingOut = 0;
    GO_VCALL0(&self->base.base, GO_SLOT_ACTIVATE);
    return 1;
}

/* 0x001d44b0 (728 B) vtable slot 16: the black drawn over the viewport
   while fading or black (the whole screen's after the last viewport, the
   view switched to it when split); a fade in done turns it off. Another
   viewport's call is RenderPre3D's (as the original). */
int ViewportFade_Render3D(ViewportFade *self)
{
    s32 vp = self->base.viewport;
    s32 saved[6], rect[6];
    s32 alpha;
    int draw;
    Camera *cam;
    ScreenObject *o;

    if (vp != GAMECFG_S32(CFG_VIEWPORT) && vp != -1)
        return GameObject_RenderPre3D(&self->base.base);
    if (vp == -1 && GAMECFG_S32(CFG_VIEWPORT_INDEX) < GAMECFG_S32(CFG_VIEWPORTS) - 1)
        return 1;
    draw = 0;
    if (self->fadingOut != 0) {
        FTOI_STORE_S(alpha, (255.0f * self->base.progress + 0.5f));
        if (alpha == 255) {
            self->black = 1;
            self->fadingOut = 0;
        }
        draw = 1;
    } else if (self->fadingIn != 0) {
        FTOI_STORE_S(alpha, (255.0f - 255.0f * self->base.progress + 0.5f));
        if (alpha == 0) {
            self->black = 0;
            self->fadingIn = 0;
            GO_VCALL0(&self->base.base, GO_SLOT_DEACTIVATE);
        }
        draw = 1;
    } else if (self->black != 0) {
        draw = 1;
        alpha = 255;
    }
    if (draw) {
        cam = g_renderer->camera;
        if (self->base.viewport == -1 && !(GAMECFG_S32(CFG_VIEWPORTS) <= 1)) {
            rect[0] = CAM_S32(cam, 0x1f0);
            rect[1] = CAM_S32(cam, 0x1f4);
            rect[2] = CAM_S32(cam, 0x1f8);
            rect[3] = CAM_S32(cam, 0x1fc);
            ((float *)rect)[4] = *(float *)((u8 *)cam + 0x200);
            ((float *)rect)[5] = *(float *)((u8 *)cam + 0x204);
            rect[0] = 0;
            rect[1] = 0;
            rect[2] = 640;
            rect[3] = 448;
            Camera_SetViewport(cam, rect, saved);
        }
        o = self->base.overlay;
        o->x = 0.0f;
        o->y = 0.0f;
        self->base.overlay->w = (float)(u32)CAM_S32(cam, 0x1f8);
        self->base.overlay->h = (float)(u32)CAM_S32(cam, 0x1fc);
        self->base.overlay->alpha = (s16)alpha;
        ScreenObject_Draw(self->base.overlay);
        if (self->base.viewport == -1 && !(GAMECFG_S32(CFG_VIEWPORTS) <= 1))
            Camera_SetViewport(cam, saved, NULL);
    }
    return GameObject_Render3D(&self->base.base);
}

/* =============================================================== ColorOverlay */

/* 0x001d4790 (76 B) */
ColorOverlay *ColorOverlay_ctor(ColorOverlay *self, int active)
{
    ScreenTransition_ctor(&self->base, active);
    self->base.base.vptr = OVERLAY_VTABLE;
    self->blends[0] = NULL;
    self->blends[1] = NULL;
    self->blends[2] = NULL;
    self->blends[3] = NULL;
    self->mode = 1;
    return self;
}

/* 0x001d47e0 (164 B) vtable slot 0 */
ColorOverlay *ColorOverlay_dtor(ColorOverlay *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = OVERLAY_VTABLE;
        for (i = 0; i < 4; i++) {
            if (self->blends[i] != NULL)
                Mem_Delete(self->blends[i]);
        }
        ScreenTransition_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d4890 (320 B) a VU1 packet setting the GS ALPHA_1 register: a REF
   to FLUSH, BASE/OFFSET 0, an UNPACK of an A+D GIF tag and the value to
   0x320, then MSCAL 0 */
DmaTag *ColorOverlay_BuildBlend(u64 alpha)
{
    u32 *p = (u32 *)Mem_AllocAligned(0x40, 0x50, kFile, 932);
    GifTag *tag;

    memset(p, 0, 0x50);
    ((DmaTag *)p)->qwc = 4;
    ((DmaTag *)p)->pad2 = 0;
    ((DmaTag *)p)->id = DMA_ID_REF;
    ((DmaTag *)p)->addr = p + 4;
    p[2] = 0;
    p[3] = 0;
    p[4] = 0x11000000;                                      /* FLUSH */
    p[5] = VIF_BASE(0);
    p[6] = VIF_OFFSET(0);
    p[7] = 0x6c028320;                                      /* UNPACK V4-32, 2 to 0x320 */
    tag = (GifTag *)(p + 8);
    *(VU0Qword *)(tag) = 0;
    tag->FLG = GIF_PACKED;
    tag->EOP = 1;
    tag->NREG = 1;
    tag->NLOOP = 1;
    tag->REGS0 = GIF_REG_AD;
    p[16] = 0x14000000;                                     /* MSCAL 0 */
    p[17] = 0;
    p[18] = 0;
    p[19] = 0;
    ((u64 *)p)[6] = alpha;
    ((u64 *)p)[7] = 0x42;                                   /* ALPHA_1 */
    return (DmaTag *)p;
}

/* 0x001d49d0 (324 B) vtable slot 27: the viewport's screen object (the
   whole screen's for -1) and the four blends (FIX 0x80: (Cs - Cd) As + Cd,
   (Cd - Cs) As + Cd, Cd As + Cs, Cs), off until used */
ColorOverlay *ColorOverlay_SetViewport(ColorOverlay *self, s32 viewport)
{
    ScreenObject *o;

    ScreenTransition_SetViewport(&self->base, viewport);
    o = (ScreenObject *)Mem_New(sizeof(ScreenObject), kFile, 967);
    self->base.overlay = (o != NULL) ? ScreenObject_ctor(o) : o;
    if (viewport == -1)
        ScreenObject_Setup(self->base.overlay, "FSColor", 0.0f, 0.0f, 0);
    else
        ScreenObject_Setup(self->base.overlay, "VPColor", 0.0f, 0.0f, 0);
    self->base.overlay->w = 640.0f;
    self->base.overlay->h = 448.0f;
    self->base.overlay->field_14 = 0;
    self->base.overlay->alpha = 0xff;
    self->blends[0] = ColorOverlay_BuildBlend(0x8000000044ULL);
    self->blends[1] = ColorOverlay_BuildBlend(0x8000000041ULL);
    self->blends[2] = ColorOverlay_BuildBlend(0x8000000009ULL);
    self->blends[3] = ColorOverlay_BuildBlend(0x800000002aULL);
    GO_VCALL0(&self->base.base, GO_SLOT_DEACTIVATE);
    return self;
}

/* 0x001d4b20 (196 B) vtable slot 16: the screen object drawn with the
   mode's blend as its material's pixel-animation packet */
int ColorOverlay_Render3D(ColorOverlay *self)
{
    PSXSurfaceMaterial *mat = (PSXSurfaceMaterial *)g_materialTable
                                  ->entries[(*self->base.overlay->geom)->materialId].object;

    switch (self->mode) {
    case 0:
        PSXSurfaceMaterial_SetDefaultAnimPacketB(mat, self->blends[0]);
        break;
    case 1:
        PSXSurfaceMaterial_SetDefaultAnimPacketB(mat, self->blends[1]);
        break;
    case 2:
        PSXSurfaceMaterial_SetDefaultAnimPacketB(mat, self->blends[2]);
        break;
    case 3:
        PSXSurfaceMaterial_SetDefaultAnimPacketB(mat, self->blends[3]);
        break;
    }
    ScreenObject_Draw(self->base.overlay);
    return GameObject_Render3D(&self->base.base);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004261f8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00426210 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00426220 */
static const void *ScreenTransition_typeinfo_bases[] = {     /* 0x00426250 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ScreenTransition_typeinfo[2] = { "ScreenTransition", ScreenTransition_typeinfo_bases };    /* 0x00426268 */
static const void *ColorOverlay_typeinfo_bases[] = {         /* 0x00426270 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ScreenTransition_typeinfo, 0, 0, 0,
};
static const void *ColorOverlay_typeinfo[2] = { "ColorOverlay", ColorOverlay_typeinfo_bases };        /* 0x00426290 */
static const void *ViewportFade_typeinfo_bases[] = {         /* 0x004262b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ScreenTransition_typeinfo, 0, 0, 0,
};
static const void *ViewportFade_typeinfo[2] = { "ViewportFade", ViewportFade_typeinfo_bases };        /* 0x004262d0 */
static const void *VideoFXManager_typeinfo_bases[] = {       /* 0x004262f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *VideoFXManager_typeinfo[2] = { "VideoFXManager", VideoFXManager_typeinfo_bases };      /* 0x00426308 */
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
void *ColorOverlay_vtable[] = {               /* 0x00455460 */
    (void *)ColorOverlay_typeinfo, 0, (void *)ColorOverlay_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ScreenTransition_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ColorOverlay_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ColorOverlay_SetViewport,
};
void *ViewportFade_vtable[] = {               /* 0x004554e0 */
    (void *)ViewportFade_typeinfo, 0, (void *)ViewportFade_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ScreenTransition_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ViewportFade_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ViewportFade_SetViewport,
};
void *ScreenTransition_vtable[] = {           /* 0x00455560 */
    (void *)ScreenTransition_typeinfo, 0, (void *)ScreenTransition_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ScreenTransition_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ScreenTransition_SetViewport,
};
void *VideoFXManager_vtable[] = {             /* 0x004555e0 */
    (void *)VideoFXManager_typeinfo, 0, (void *)VideoFXManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)VideoFXManager_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
