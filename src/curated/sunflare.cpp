/* sunflare.cpp - curated reconstruction of TU "sunflare.cpp"
 * (0x20d9d0-0x20e7af, asserts at 0x42b4b0): SunFlare (vtable 0x457350 :
 * GameObject; see curated/scene.h), the sun's glare: a screen sprite
 * placed where the sun projects, shown while the sun is not hidden and
 * brighter the nearer the screen's centre; and RetrieveTweak, the render
 * queue tweak that loads the tables' pending entries. The animation
 * manager's TU ends before it; QuadzillaEvent.cpp follows.
 *
 * Checked against the disassembly.
 */
#define CURATED_FTOI_STORE_N                   /* FTOI_STORE_N (curated/game_object.h) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/scene.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/camera.h"
#include "curated/psx_video_card.h"     /* g_videoCard */
#include "curated/psx_render.h"
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* VU0 rsqrt */
extern int   Culler_Project(void *self, void *camera, const Vec4 *m, const Vec4 *p, Vec4 *out,
                            u32 *clip);                                         /* 0x0016eea0 */
extern void *g_culler;                          /* 0x00404dd8 */
extern void  Mat_TransformPoints(Vec4 *out, const Vec4 *in, const Vec4 *m, s32 count,
                                 s32 outStride, s32 inStride);                  /* 0x0013bfa0 */

static const char kFile[] = "sunflare.cpp";

#define RETRIEVE_TWEAK_VTABLE   (RetrieveTweak_vtable)
#define SPRITE_TWEAK_VTABLE     (SpriteTweak_vtable)
#define SUNFLARE_VTABLE         (SunFlare_vtable)

/* the vector header (static initializer 0x44f2d4, not yet curated; not
   used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a74e0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a74f0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7500 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7510 */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static s32 s_flaresOff;                         /* 0x004a7520: no sun flare draws */

/* 0x0020d9d0 (56 B) */
RetrieveTweak *RetrieveTweak_ctor(RetrieveTweak *self)
{
    PSXRenderQueueTweak_ctor(&self->base);
    self->base.vptr = RETRIEVE_TWEAK_VTABLE;
    self->field_c = 0;
    return self;
}

/* 0x0020da10 (264 B) */
SunFlare *SunFlare_ctor(SunFlare *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SUNFLARE_VTABLE;
    Vec4_Default(&self->dir);
    RetrieveTweak_ctor(&self->retrieve);
    self->zones = 1;
    self->fx = NULL;
    self->intensity = 0.0f;
    self->minColors = NULL;
    self->maxColors = NULL;
    self->buffer = NULL;
    self->sprite = NULL;
    self->field_7c = 0;
    self->field_80 = -1;
    self->field_88 = -1;
    self->field_84 = -1;
    self->field_8c = -1;
    BIT_OF(self->flags, 0, 0) = 0;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 0;
    return self;
}

/* 0x0020db20 (96 B) */
RetrieveTweak *RetrieveTweak_dtor(RetrieveTweak *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = RETRIEVE_TWEAK_VTABLE;
        PSXRenderQueueTweak_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020db80 (228 B) vtable slot 0 */
SunFlare *SunFlare_dtor(SunFlare *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SUNFLARE_VTABLE;
        if (self->minColors != NULL)
            Mem_FreeUntagged(self->minColors);
        if (self->maxColors != NULL)
            Mem_FreeUntagged(self->maxColors);
        if (self->buffer != NULL)
            Mem_Free(self->buffer, kFile, 0x292);
        if (self->sprite != NULL && self->sprite != NULL)
            VIRTUAL_CALL(self->sprite, base.vptr, 0x08, void (*)(SpriteTweak *, short))(self->sprite, 1);
        if (&self->retrieve != NULL) {
            self->retrieve.base.vptr = RETRIEVE_TWEAK_VTABLE;
            PSXRenderQueueTweak_dtor(&self->retrieve.base, 0);
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020dc70 (96 B) SpriteTweak's dtor (a weak copy) */
SpriteTweak *SpriteTweak_dtor(SpriteTweak *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SPRITE_TWEAK_VTABLE;
        PSXRenderQueueTweak_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0020dcd0 (820 B) the flare: zones, its direction (normalized), its
   sprite of texture (width x height, colour, scale 4 whatever maxScale
   says, as the original; material not used) and its depth */
SunFlare *SunFlare_Init(SunFlare *self, const char *texture, const char *material, const Vec4 *dir,
                        float minScale, float maxScale, s32 width, s32 height, s32 zones,
                        const float color[4], s32 flag)
{
    float c[4];
    float *p;
    float c3, c2, c1, c0;
    SpriteTweak *s;
    u32 cr, cg, cb;

    c0 = color[0];
    c1 = color[1];
    c2 = color[2];
    c3 = color[3];
    p = c;
    p[0] = c0;
    p[1] = c1;
    p[2] = c2;
    p[3] = c3;
    self->zones = zones;
    {
        Vec4 t;

        {
            Vec4 t_;

            VU0_SET_DEFAULT(&t_);
            VU0_NORMALIZE(&t_, dir);
            t = t_;
        }
        self->dir = t;
    }
    self->minScale = minScale;
    self->scale = maxScale;
    self->scale = 4.0f;
    self->alpha = 0x80;
    BIT_OF(self->flags, 0, 2) = flag;
    s = (SpriteTweak *)Mem_New(0x50, kFile, 0x2b5);
    if (s != NULL)
        s = SpriteTweak_ctor(s);
    self->sprite = s;
    VIRTUAL_CALL(self->sprite, base.vptr, 0x0c, void (*)(SpriteTweak *, const char *))(self->sprite, texture);
    SpriteTweak_SetScale(self->sprite, self->scale);
    SpriteTweak_SetAlpha(self->sprite, 0);
    SpriteTweak_SetDepth(self->sprite, g_videoCard->zmask - 10);
    cr = (u32)c[0] & 0xff;
    cg = (u32)c[1] & 0xff;
    cb = (u32)c[2] & 0xff;
    SpriteTweak_SetColor(self->sprite, 0, cr, cg, cb, 0xff);
    SpriteTweak_SetColor(self->sprite, 1, cr, cg, cb, 0xff);
    SpriteTweak_SetColor(self->sprite, 2, cr, cg, cb, 0xff);
    SpriteTweak_SetColor(self->sprite, 3, cr, cg, cb, 0xff);
    SpriteTweak_SetSize(self->sprite, width, height);
    SpriteTweak_SetPosition(self->sprite, 0, 0);
    SpriteTweak_Build(self->sprite, 0);
    self->minColors = (Vec4 *)Mem_Alloc(self->zones << 4, kFile, 0x2d3);
    self->maxColors = (Vec4 *)Mem_Alloc(self->zones << 4, kFile, 0x2d4);
    self->buffer = (u8 *)Mem_AllocAligned(0x40, 0x400, kFile, 0x2d6);
    SunFlare_UpdateDepth(self);
    return self;
}

/* rows a x b (VU0, inlined twice) */
static inline void Mat_Mul(Vec4 out[4], const Vec4 a[4], const Vec4 b[4])
{
#ifdef __MWERKS__
    VU0_MATMUL(out, a, b);
#else
    s32 i;

    for (i = 0; i < 4; i++) {
        out[i].x = b[0].x * a[i].x + b[1].x * a[i].y + b[2].x * a[i].z + b[3].x * a[i].w;
        out[i].y = b[0].y * a[i].x + b[1].y * a[i].y + b[2].y * a[i].z + b[3].y * a[i].w;
        out[i].z = b[0].z * a[i].x + b[1].z * a[i].y + b[2].z * a[i].z + b[3].z * a[i].w;
        out[i].w = b[0].w * a[i].x + b[1].w * a[i].y + b[2].w * a[i].z + b[3].w * a[i].w;
    }
#endif
}

/* 0x0020e010 (640 B) the sprite's depth: the sun's point (far along the
   camera's view, 25600 x 1/sqrt 2) through the camera's view, its
   perspective (depth pinned to +-1.00001) and screen; 0 without a
   camera */
void SunFlare_UpdateDepth(SunFlare *self)
{
    Vec4 out, proj[4], m[4], mat[4], p;
    float f;

    if (!(g_renderer == NULL || g_renderer->camera == NULL)) {
        Vec4_Default(&out);
        VU0_MATASSIGN(proj, g_renderer->camera->proj);
        f = 1.0000100135803223f;
        proj[2].z = f;
        proj[3].z = -f;
        Mat_Mul(m, g_renderer->camera->view, proj);
        Mat_Mul(mat, m, g_renderer->camera->screen);
        *(V4 *)&p = *(const V4 *)&g_renderer->camera->pos + *(const V4 *)&g_renderer->camera->dir * 25600.0f * 0.70710677f;
        Mat_TransformPoints(&out, &p, mat, 1, 0x10, 0x10);
        self->depth = (s32)(out.z / out.w);
        self->sprite->sampleDepth = self->depth;
    } else {
        self->depth = 0;
    }
}

struct FlareColorA { float v[4]; };
struct FlareColorS { float r, g, b, a; };

/* 0x0020e290 (192 B) zone's saturation colours */
void SunFlare_SetSaturation(SunFlare *self, const float minColor[4], const float maxColor[4],
                            s32 zone)
{
    FlareColorA lo, hi;

    { FlareColorA *l_ = &lo; *l_ = *(const FlareColorA *)minColor; }
    { FlareColorA *h_ = &hi; *h_ = *(const FlareColorA *)maxColor; }
    BIT_OF(self->flags, 0, 1) = 1;
    *(FlareColorS *)&self->minColors[zone] = *(FlareColorS *)&lo;
    *(FlareColorS *)&self->maxColors[zone] = *(FlareColorS *)&hi;
}

/* 0x0020e350 (8 B) */
void SunFlare_SetFX(SunFlare *self, struct VideoFXManager *fx)
{
    self->fx = fx;
}

/* 0x0020e360 (64 B) the distance from the screen's centre (320, 224) */
float SunFlare_ScreenDistance(SunFlare *self, float x, float y)
{
    float dx = x - 320.0f;
    float dy = y - 224.0f;

    return SQRTF(dx * dx + dy * dy);
}

/* 0x0020e3a0 (612 B) vtable slot 14: where the sun projects (the clip
   test's verdict its visibility), its intensity by the distance from the
   screen's centre (none behind); the sprite's LOD clamped while
   visible */
int SunFlare_PrepareGeom(SunFlare *self)
{
    static s8 s_init;                                       /* (gp) */
    static s32 s_occlude;                                   /* 0x004a7528 (1) */
    Camera *cam;
    Vec4 out, p;
    u32 clip;

    if (s_flaresOff != 0)
        return 0;
    self->screenX = 320.0f;
    self->screenY = 100.0f;
    if (s_init == 0) {
        s_occlude = 1;
        s_init = 1;
    }
    if (s_occlude != 0) {
        Vec4_Default(&out);
        {
            Vec4 t_;
            VEC4_SET(&t_, g_renderer->camera->pos.x - self->dir.x, g_renderer->camera->pos.y - self->dir.y, g_renderer->camera->pos.z - self->dir.z, 1.0f);
            p = t_;
        }
        cam = g_renderer->camera;
        BIT_OF(self->flags, 0, 0) = Culler_Project(g_culler, cam, (const Vec4 *)CAM_MAT(cam, 0x2e0), &p, &out, &clip);
        Culler_Project(g_culler, cam, (const Vec4 *)CAM_MAT(cam, 0x100), &p, &out, NULL);
        self->screenX = out.x;
        self->screenY = (float)g_renderer->camera->vpH - out.y;
        {
            Vec4 back;

            VEC4_SET(&back, -self->dir.x, -self->dir.y, -self->dir.z, 1.0f);
            if (VU0_DOT3(&g_renderer->camera->dir, &back) > 0.0f)
                self->intensity = 1.0f - SunFlare_ScreenDistance(self, self->screenX, self->screenY) / 400.0f;
            else
                self->intensity = 0.0f;
        }
    } else {
        BIT_OF(self->flags, 0, 0) = 1;
    }
    if (self->flags & SUNF_VISIBLE)
        PSXRenderQueueTweak_ClampLod(&self->sprite->base);
    return GameObject_PrepareGeom(&self->base);
}

/* 0x0020e610 (344 B) vtable slot 16: the sprite centred on the sun at
   its scale, opaque only while visible, queued (unless told not to) */
int SunFlare_Render3D(SunFlare *self)
{
    float sx, sy;
    s32 w, h;
    s32 x, y;
    float fh, fw;

    if (s_flaresOff != 0)
        return 0;
    if (BIT_OF(self->flags, 0, 0)) {
        sx = SpriteTweak_ScaleX(self->sprite);
        w = SpriteTweak_Width(self->sprite);
        FTOI_STORE_N(x, (self->screenX - sx * (fw = (float)w) * 0.5f) + 0.5f);
        sy = SpriteTweak_ScaleY(self->sprite);
        h = SpriteTweak_Height(self->sprite);
        FTOI_STORE_N(y, (self->screenY - sy * (fh = (float)h) * 0.5f) + 0.5f);
        SpriteTweak_SetPosition(self->sprite, x, y);
        SpriteTweak_SetScale(self->sprite, self->scale);
        SpriteTweak_SetAlpha(self->sprite, (u8)(self->alpha * BIT_OF(self->flags, 0, 0)));
        SpriteTweak_Build(self->sprite, 0);
        if (!BIT_OF(self->flags, 0, 2))
            PSXRenderQueueTweak_Submit(&self->sprite->base);
    }
    return GameObject_Render3D(&self->base);
}

/* 0x0020e770 (8 B) vtable slot 4 */
void SunFlare_Deactivate(SunFlare *self)
{
    GameObject_Deactivate(&self->base);
}

/* 0x0020e780 (48 B) RetrieveTweak's slot: the material and texture
   tables' pending entries loaded. 1 */
int RetrieveTweak_Run(RetrieveTweak *self)
{
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042b4e0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042b4f8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042b508 */
static const void *SunFlare_typeinfo_bases[] = {             /* 0x0042b510 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SunFlare_typeinfo[2] = { "SunFlare", SunFlare_typeinfo_bases };            /* 0x0042b528 */
static const void *PSXRenderQueueTweak_typeinfo[2] = { "PSXRenderQueueTweak", 0 }; /* 0x0042b558 */
static const void *RetrieveTweak_typeinfo_bases[] = {        /* 0x0042b560 */
    (void *)PSXRenderQueueTweak_typeinfo, 0, 0, 0,
};
static const void *RetrieveTweak_typeinfo[2] = { "RetrieveTweak", RetrieveTweak_typeinfo_bases };       /* 0x0042b570 */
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
void *SunFlare_vtable[] = {                   /* 0x00457350 */
    (void *)SunFlare_typeinfo, 0, (void *)SunFlare_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)SunFlare_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)SunFlare_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)SunFlare_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *RetrieveTweak_vtable[] = {              /* 0x004573d0 */
    (void *)RetrieveTweak_typeinfo, 0, (void *)RetrieveTweak_dtor, (void *)PSXRenderQueueTweak_Init,
};
