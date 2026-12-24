/* ProjectedShadow.cpp - curated reconstruction of TU "ProjectedShadow.cpp"
 * (0x1fa140-0x1fb82f, asserts at 0x429040): ProjectedShadow (vtable
 * 0x4566e0 : GameObject; curated/projected_shadow.h), a shadow texture
 * drawn from a light's camera (ShadowCamera, vtable 0x456760 :
 * PSXCamera) fitted each frame around its casters, cast on its receivers
 * (TerrainShadow and the objects' shadows); the casters' Set too.
 * QuadzillaRacers.cpp ends before it; Scene.cpp follows (its callbacks at
 * 0x1fb830).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/projected_shadow.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/terrain_shadow.h"     /* ShadowReceiver, SR_SLOT_* */
#include "curated/renderable_object.h"  /* RenderableObject */
#include "curated/psx_render.h"         /* g_renderer, g_materialTable, Mem_*, str* */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern void  SoultreeObject_GetTreeBounds(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x00167a00 */
extern void  RenderTarget_SetCamera(RenderTarget *self, Camera *camera);       /* 0x00164190 */
extern void  Math_ViewMatrix(Vec4 *out, const Vec4 *pos, const Vec4 *dir, const Vec4 *up,
                             float roll);                                       /* 0x0013be20 */
extern float FastAtan2(float y, float x);                                       /* 0x001ab880 */
extern DmaTag *PSXSurfaceShader_BuildFrameConstants(DmaTag *pkt, Camera *cam);  /* 0x001baf80 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern u32   g_dat_00408360;                    /* the data the tables' entries take */
extern float fabsf(float x);                                                    /* abs.s */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */

static const char kFile[] = "ProjectedShadow.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_projectedShadows = 1;                         /* 0x00408468 */
float g_shadowLightDistance = 800.0f;               /* 0x00408470 */

#define PROJECTEDSHADOW_VTABLE  (ProjectedShadow_vtable)
#define SHADOWCAMERA_VTABLE     (ShadowCamera_vtable)
#define PSXCAMERA_VTABLE        (PSXCamera_vtable)
#define FLT_BIG                 3.4028235e38f
#define HALF_TO_FOV             114.59156f      /* 360 / pi: a half angle to the whole, in
                                                   degrees */

/* the vector header (static initializer 0x0044f090) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7390 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a73a0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a73b0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a73c0 (not used) */
static V4 s_unusedVec;                               /* 0x004a73d0 (constructed there, not
                                                           used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = RSQRTF(1.0f, v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS2(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* v.x m[0] + v.y m[1] + v.z m[2], w 1 (a direction; VU0) */
static inline void Mat_RotateVec(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_ROTATE(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z;
    r.y = m[0].y * a.x + m[1].y * a.y + m[2].y * a.z;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* a direction rotated by m: v taken by value, the result built in a
   local and copied out (inlined) */
static inline void Mat_RotateV(Vec4 *out, Vec4 v, const Vec4 *m)
{
    Vec4 r;

    Vec4_Default(&r);
    Mat_RotateVec(&r, &v, m);
    *out = r;
}

/* the same plus m[3] (a point), w 1 */
static inline void Mat_TransformPoint(Vec4 *out, const Vec4 *v, const Vec4 *m)
{
#ifdef __MWERKS__
    VU0_TRANSFORM(out, v, m);
#else
    Vec4 a = *v;
    Vec4 r;

    r.x = m[0].x * a.x + m[1].x * a.y + m[2].x * a.z + m[3].x;
    r.y = m[0].y * a.x + m[1].y * a.y + m[2].y * a.z + m[3].y;
    r.z = m[0].z * a.x + m[1].z * a.y + m[2].z * a.z + m[3].z;
    r.w = 1.0f;
    *out = r;
#endif
}

/* the identity (VU0: vf0 and its rotations) */
static inline void Mat_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[3].x = 0.0f; m[3].y = 0.0f; m[3].z = 0.0f; m[3].w = 1.0f;
#endif
}

/* rows a times b: out[i] = a[i].x b[0] + a[i].y b[1] + a[i].z b[2] +
   a[i].w b[3], all four components (VU0) */
static inline void Mat_Mul(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL(out, a, b);
#else
    Vec4 r[4];
    s32 i;

    for (i = 0; i < 4; i++) {
        r[i].x = a[i].x * b[0].x + a[i].y * b[1].x + a[i].z * b[2].x + a[i].w * b[3].x;
        r[i].y = a[i].x * b[0].y + a[i].y * b[1].y + a[i].z * b[2].y + a[i].w * b[3].y;
        r[i].z = a[i].x * b[0].z + a[i].y * b[1].z + a[i].z * b[2].z + a[i].w * b[3].z;
        r[i].w = a[i].x * b[0].w + a[i].y * b[1].w + a[i].z * b[2].w + a[i].w * b[3].w;
    }
    for (i = 0; i < 4; i++)
        out[i] = r[i];
#endif
}

/* 0x001fa140 (52 B) */
ShadowCamera *ShadowCamera_ctor(ShadowCamera *self, int active)
{
    PSXCamera_ctor(&self->base, active);
    self->base.base.base.vptr = SHADOWCAMERA_VTABLE;
    return self;
}

/* 0x001fa180 (316 B) */
ProjectedShadow *ProjectedShadow_ctor(ProjectedShadow *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = PROJECTEDSHADOW_VTABLE;
    Vec4_Default(&self->half);
    Vec4_Default(&self->pos);
    Vec4_Default(&self->boxMin);
    Vec4_Default(&self->boxMax);
    self->casters = NULL;
    self->casterCount = 0;
    self->casterCap = 0;
    self->camera = NULL;
    memset(self->rect, 0, sizeof(self->rect));
    self->texShift = 0;
    self->lightType = PS_LIGHT_POINT;
    self->field_120 = 1;
    self->receiverCount = 0;
    self->receivers = NULL;
    self->receiverCap = 0;
    self->pos = s_origin;
    self->half = s_origin;
    self->size = 1.0f;
    self->invSize = 1.0f;
    self->receiverFlags = 0;
    self->field_150 = 0;
    self->materialId = -1;
    self->excluded = NULL;
    self->excludedCount = 0;
    self->constants = NULL;
    self->scale = 1.0f;
    return self;
}

/* 0x001fa2c0 (344 B) GameObject vtable slot 0: the camera released, the
   constants, every caster made, the lists and the material */
ProjectedShadow *ProjectedShadow_dtor(ProjectedShadow *self, short flag)
{
    ShadowCaster *c;
    s32 i;

    if (self != NULL) {
        self->base.vptr = PROJECTEDSHADOW_VTABLE;
        if (self->camera != NULL)
            VIRTUAL_CALL(&(self->camera)->base.base.base, vptr, 0x10, s32 (*)(GameObject *))(
                &self->camera->base.base.base);                         /* Release */
        if (self->constants != NULL)
            Mem_Free(self->constants, kFile, 122);
        for (i = 0; i < self->casterCap; i++) {
            c = self->casters[i];
            if (c != NULL && c != NULL)
                VIRTUAL_CALL(c, vptr, ((2) * 4), void (*)(ShadowCaster *, short))(c, 1);
        }
        if (self->casters != NULL)
            Mem_Free(self->casters, kFile, 130);
        if (self->receivers != NULL)
            Mem_Free(self->receivers, kFile, 131);
        if (self->excluded != NULL)
            Mem_Free(self->excluded, kFile, 132);
        NamedTable_Release(g_materialTable, self->materialId);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001fa420 (8 B) the radius' scale */
void ProjectedShadow_SetScale(ProjectedShadow *self, float scale)
{
    self->scale = scale;
}

/* 0x001fa430 (220 B) its texture: the material (under the texture path)
   acquired */
ProjectedShadow *ProjectedShadow_Load(ProjectedShadow *self, const char *material)
{
    char path[0x104];

    GameObject_Self(&self->base);
    if (g_texturePath[0] != '\0') {
        strcpy(path, g_texturePath);
        if (g_texturePath[strlen(g_texturePath) - 1] != '\\')
            strcat(path, "\\");
        strcat(path, material);
    } else {
        strcpy(path, material);
    }
    self->materialId = NamedTable_FindIndex(g_materialTable, path, 1);
    VIRTUAL_CALL(g_materialTable, vtbl, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(
        g_materialTable, self->materialId, g_dat_00408360);
    return self;
}

/* 0x001fa510 (376 B) another caster drawn at lod (at most the model's
   last): the next slot's caster reused, made when there is none */
void ProjectedShadow_AddCaster(ProjectedShadow *self, RenderableObject *model, s32 lod)
{
    ShadowCaster *c;
    s32 last;

    if (self->casters == NULL) {
        self->casters = (ShadowCaster **)Mem_AllocTemp(4, kFile, 242);
        self->casterCap = 1;
        self->casters[self->casterCount] = NULL;
    } else if (self->casterCap < self->casterCount + 1) {
        self->casters = (ShadowCaster **)Mem_Realloc(self->casters, (self->casterCount + 1) * 4,
                                                     kFile, 250);
        self->casterCap = self->casterCount + 1;
        self->casters[self->casterCount] = NULL;
    }
    c = self->casters[self->casterCount];
    if (c != NULL)
        {
        VIRTUAL_CALL(c, vptr, SC_SLOT_SET, void (*)(ShadowCaster *, RenderableObject *))(c, model);
    }
    else
        {
        c = (ShadowCaster *)Mem_New(0xc, kFile, 265);
        if (c != NULL)
            c = PSXShadowCaster_ctor(c, model);
        self->casters[self->casterCount] = c;
    }
    c = self->casters[self->casterCount];
    last = c->model->data->levelCount - 1;
    lod = (!(last > lod)) ? last : lod;
    c->lod = lod;
    self->casterCount++;
}

/* 0x001fa690 (12 B) ShadowCaster vtable slot 2: drawn at its first
   level */
void ShadowCaster_Set(ShadowCaster *self, RenderableObject *model)
{
    self->model = model;
    self->lod = 0;
}

/* 0x001fa6a0 (196 B) model's caster taken out, the ones after it moved
   down (their contents; the count dropped again at each step, as the
   original) */
void ProjectedShadow_RemoveCaster(ProjectedShadow *self, RenderableObject *model)
{
    s32 i;

    if (self->casterCount == 0 || self->casters == NULL)
        return;
    for (i = self->casterCount - 1; i >= 0; i--) {
        if (self->casters[i]->model == model) {
            for (; i < --self->casterCount; i++) {
                self->casters[i]->model = self->casters[i + 1]->model;
                self->casters[i]->lod = self->casters[i + 1]->lod;
            }
            break;
        }
    }
}

/* 0x001fa770 (8 B) no casters (the ones made kept for reuse) */
void ProjectedShadow_ClearCasters(ProjectedShadow *self)
{
    self->casterCount = 0;
}

/* 0x001fa780 (188 B) another receiver */
void ProjectedShadow_AddReceiver(ProjectedShadow *self, ShadowReceiver *r)
{
    if (self->receivers == NULL) {
        self->receivers = (ShadowReceiver **)Mem_AllocTemp((self->receiverCount + 1) * 4, kFile,
                                                           316);
        self->receiverCap = self->receiverCount + 1;
    } else if (self->receiverCap < self->receiverCount + 1) {
        self->receivers = (ShadowReceiver **)Mem_Realloc(self->receivers,
                                                         (self->receiverCount + 1) * 4, kFile,
                                                         320);
        self->receiverCap = self->receiverCount + 1;
    }
    self->receivers[self->receiverCount] = r;
    self->receiverCount++;
}

/* 0x001fa840 (588 B) the light: dir made unit; a point light at pos (the
   view camera's, 30 below, while the debug switch is set), a directional
   one far back along dir (pos set to it); the camera, once made, placed
   there looking along dir (its up square to dir, near the world's). 0:
   another type */
int ProjectedShadow_SetLight(ProjectedShadow *self, Vec4 *pos, Vec4 *dir, s32 type)
{
    static s32 s_followView;        /* 0x004a73e0 (function-local, set once to 0) */
    static s8  s_followViewSet;     /* gp-0x7b18 */

    *(V4 *)dir = V4_Normalized(*(V4 *)dir);
    V4 up = *(V4 *)&s_axisY;
    V4 side = V4_Cross2(up, *(V4 *)dir);
    side.SetNormalized(side);
    up = V4_Cross2(*(V4 *)dir, side);
    if (type == PS_LIGHT_POINT) {
        if (!s_followViewSet) {
            s_followViewSet = 1;
            s_followView = 0;
        }
        if (s_followView != 0) {
            pos->x = g_renderer->camera->pos.x;
            pos->y = g_renderer->camera->pos.y;
            pos->z = g_renderer->camera->pos.z - 30.0f;
        }
        if (self->camera != NULL)
            Camera_SetView(&self->camera->base.base, pos, dir, &up, NULL, NULL);
    } else if (type == PS_LIGHT_DIRECTIONAL) {
        V4 o = V4(0.0f, 0.0f, 0.0f, 1.0f);

        *(V4 *)pos = o - *(V4 *)dir * g_shadowLightDistance;
        if (self->camera != NULL)
            Camera_SetView(&self->camera->base.base, pos, dir, &up, NULL, NULL);
    } else {
        return 0;
    }
    self->lightType = type;
    return 1;
}

/* 0x001faa90 (652 B) GameObject vtable slot 14, when the shadows are on
   and there is something to cast: the first time, the light's camera for
   the material's target (the renderer's screen size, camera and viewport
   borrowed meanwhile; 0 when it cannot be made, the screen left at the
   target's, as the original) and the texture's rectangle; the camera
   fitted; the receivers that take it this frame collected (their flags
   or'ed). 1 */
int ProjectedShadow_PrepareGeom(ProjectedShadow *self)
{
    PSXSurfaceMaterial *mat;
    ShadowCamera *cam;
    ShadowReceiver *r;
    Camera *prev;
    s32 w, h, v, i;

    if (g_projectedShadows == 0 || self->field_150 != 0 || self->casterCount == 0)
        return 1;
    {
        static s32 s_unused = -1;       /* 0x004a73e8 (guarded) */

        (void)s_unused;
    }
    if (self->camera == NULL) {
        mat = (PSXSurfaceMaterial *)g_materialTable->entries[self->materialId].object;
        w = g_renderer->screenWidth;
        h = g_renderer->screenHeight;
        g_renderer->screenWidth = self->texSize = mat->prologue->width;
        g_renderer->screenHeight = self->texHeight = mat->prologue->height;
        prev = g_renderer->camera;
        cam = (ShadowCamera *)Mem_New(0x350, kFile, 412);
        if (cam != NULL)
            cam = ShadowCamera_ctor(cam, 1);
        self->camera = cam;
        if (cam == NULL ||
            PSXCamera_Init(&self->camera->base, self->texSize, self->texHeight, 1.0f) == NULL)
            return 0;
        g_renderer->screenWidth = w;
        g_renderer->screenHeight = h;
        RenderTarget_SetCamera((RenderTarget *)g_renderer, prev);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SET_VIEWPORT, void (*)(Renderer *, s32 *))(g_renderer,
                                                                                    (s32 *)&prev->vpX);
        Camera_SetFov(&self->camera->base.base, 0.3f);
        v = self->texSize;
        for (v >>= 1; v != 0; v >>= 1)
            self->texShift++;
        self->rect[0] = 0;
        self->rect[2] = self->texSize - 1;
        self->rect[1] = 0;
        self->rect[3] = self->texHeight - 1;
    }
    ProjectedShadow_Fit(self);
    self->receiverFlags = 0;
    for (i = 0; i < self->receiverCount; i++) {
        r = self->receivers[i];
        if (VIRTUAL_CALL(r, base.vptr, SR_SLOT_UPDATE, s32 (*)(ShadowReceiver *))(r) != 0) {
            r = self->receivers[i];
            VIRTUAL_CALL(r, base.vptr, SR_SLOT_28, s32 (*)(ShadowReceiver *))(r);
            r = self->receivers[i];
            self->receiverFlags |=
                VIRTUAL_CALL(r, base.vptr, SR_SLOT_COLLECT, u32 (*)(ShadowReceiver *))(r);
        }
    }
    return 1;
}

/* a camera's view matrix, as a temporary (inlined) */
struct PS_ViewMatrix {
    Vec4 m[4];

    PS_ViewMatrix(Camera *c)
    {
        Math_ViewMatrix(m, &c->pos, &c->dir, &c->up, c->roll);
    }
};

/* 0x001fad20 (2320 B) the box around the casters (each model's tree box
   turned into the world: its half size from the turned axes), its center
   and half size, the radius by the scale; the camera fitted to it (a
   directional light's: an orthographic box of that radius seen from the
   light's distance, its view rebuilt after it is moved through the box; a
   point light's: the frustum's angle from the radius at the distance,
   aimed at the center); the world to the texture: the camera's view
   scaled to the texture's 0..1. 1 */
#define CAM_ (&self->camera->base.base)
int ProjectedShadow_Fit(ProjectedShadow *self)
{
    Vec4 half, center, lo, hi, mn, mx, ax, ay, az, d, tex[4];
    float radius, dist, len2, k;
    s32 i;

    if (self->casters != NULL) {
        Vec4_Default(&half);
        Vec4_Default(&center);
        Vec4_Default(&lo);
        Vec4_Default(&hi);
        Vec4_Default(&mn);
        Vec4_Default(&mx);
        Vec4_Default(&ax);
        Vec4_Default(&ay);
        Vec4_Default(&az);
        mn.z = FLT_BIG;
        mn.y = FLT_BIG;
        mn.x = FLT_BIG;
        mx.z = -FLT_BIG;
        mx.y = -FLT_BIG;
        mx.x = -FLT_BIG;
        for (i = 0; i < self->casterCount; i++) {
            RenderableObject *model;

            model = self->casters[i]->model;
            SoultreeObject_GetTreeBounds(&model->node, &center, &half);
            ax = Vec4Make(half.x, 0.0f, 0.0f, 1.0f);
            ay = Vec4Make(0.0f, half.y, 0.0f, 1.0f);
            az = Vec4Make(0.0f, 0.0f, half.z, 1.0f);
            Mat_RotateV(&ax, ax, model->node.world);
            Mat_RotateV(&ay, ay, model->node.world);
            Mat_RotateV(&az, az, model->node.world);
            half.x = FABSF(az.x) + (FABSF(ax.x) + FABSF(ay.x));
            half.y = FABSF(az.y) + (FABSF(ax.y) + FABSF(ay.y));
            half.z = FABSF(az.z) + (FABSF(ax.z) + FABSF(ay.z));
            Mat_TransformPoint(&center, &center, model->node.world);
            lo = Vec4Diff(center, half);
            hi = Vec4Sum(center, half);
            if (lo.x < mn.x)
                mn.x = lo.x;
            if (lo.y < mn.y)
                mn.y = lo.y;
            if (lo.z < mn.z)
                mn.z = lo.z;
            if (!(hi.x <= mx.x))
                mx.x = hi.x;
            if (!(hi.y <= mx.y))
                mx.y = hi.y;
            if (!(hi.z <= mx.z))
                mx.z = hi.z;
        }
        self->boxMin = mn;
        self->boxMax = mx;
        self->pos = Vec4Scaled(Vec4Sum(mn, mx), 0.5f);
        self->half = Vec4Scaled(Vec4Diff(mx, mn), 0.5f);
        radius = SQRTF(self->half.x * self->half.x + self->half.y * self->half.y +
                       self->half.z * self->half.z);
        self->size = self->scale * radius;
        self->invSize = 1.0f / self->size;
        if (self->lightType == PS_LIGHT_DIRECTIONAL) {
            float fov;

            CAM_->pos = Vec4Diff(self->pos, Vec4Scaled(CAM_->dir, g_shadowLightDistance));
            dist = g_shadowLightDistance;
            fov = FastAtan2(self->size, dist) * HALF_TO_FOV;
            Camera_SetView(CAM_, NULL, NULL, NULL, NULL, &fov);
            VIRTUAL_CALL(CAM_, base.vptr, CAM_SLOT_UPDATE, void (*)(Camera *))(CAM_);
            CAM_->pos = Vec4Sum(self->pos, Vec4Scaled(CAM_->dir, g_shadowLightDistance));
            {
                const PS_ViewMatrix &view = PS_ViewMatrix(CAM_);

                VU0_MATCOPY(CAM_->view, view.m);
            }
            Mat_Identity(CAM_->proj);
            CAM_->proj[0].x = self->invSize;
            CAM_->proj[1].y = self->invSize;
        } else if (self->lightType == PS_LIGHT_POINT) {
            float fov;

            dist = 0.0f;
            d = Vec4Diff(self->pos, CAM_->pos);
            len2 = d.x * d.x + d.y * d.y + d.z * d.z;
            dist = 0.0f == len2 ? 0.0f : 1.0f / (RSQRTF(1.0f, len2));
            fov = FastAtan2(self->size, dist) * HALF_TO_FOV;
            Camera_SetView(CAM_, NULL, NULL, NULL, NULL, &fov);
            VIRTUAL_CALL(CAM_, base.vptr, CAM_SLOT_LOOK_AT, int (*)(Camera *, const Vec4 *))(CAM_, &self->pos);
            VIRTUAL_CALL(CAM_, base.vptr, CAM_SLOT_UPDATE, void (*)(Camera *))(CAM_);
        }
        Mat_Identity(tex);
        k = 0.5f * self->invSize;
        tex[0].x = k;
        tex[1].y = -k;
        tex[2].z = k;
        tex[3].x = 0.5f;
        tex[3].y = 0.5f;
        tex[3].z = 0.0f;
        Mat_Mul(self->matrix, self->camera->base.base.view, tex);
    }
    return 1;
}
#undef CAM_

/* 0x001fb630 (216 B) GameObject vtable slot 16, when the shadows are on
   and there is something to cast: the camera's frame constants (made
   once) given the material's target, the casters drawn into it. 1 */
int ProjectedShadow_Render3D(ProjectedShadow *self)
{
    PSXSurfaceMaterial *mat;
    ShadowCaster *c;
    s32 i;

    if (g_projectedShadows == 0 || self->field_150 != 0 || self->casterCount == 0)
        return 1;
    self->constants = PSXSurfaceShader_BuildFrameConstants(self->constants,
                                                           &self->camera->base.base);
    mat = (PSXSurfaceMaterial *)g_materialTable->entries[self->materialId].object;
    mat->prologue->setupPacket = self->constants;
    for (i = 0; i < self->casterCount; i++) {
        c = self->casters[i];
        VIRTUAL_CALL(c, vptr, SC_SLOT_DRAW, void (*)(ShadowCaster *, ProjectedShadow *))(c, self);
    }
    return 1;
}

/* 0x001fb710 (88 B) object is not on the excluded list (the casters ask
   it) */
int ProjectedShadow_Accepts(ProjectedShadow *self, void *object)
{
    s32 i;

    if (self->excluded == NULL)
        return 1;
    for (i = 0; i < self->excludedCount; i++) {
        if (object == self->excluded[i])
            return 0;
    }
    return 1;
}

/* 0x001fb770 (32 B) GameObject vtable slot 23: passed on, 0 */
int ProjectedShadow_KeyDown(ProjectedShadow *self, s32 a, s32 b)
{
    GameObject_KeyDown(&self->base, a, b);
    return 0;
}

/* 0x001fb790 (112 B) GameObject vtable slot 0 */
ShadowCamera *ShadowCamera_dtor(ShadowCamera *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = SHADOWCAMERA_VTABLE;
        if (self != NULL) {                                 /* ~PSXCamera (inlined) */
            self->base.base.base.vptr = PSXCAMERA_VTABLE;
            Camera_dtor(&self->base.base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001fb800 (8 B) GameObject vtable slot 12: it does not tick */
int ShadowCamera_Tick(ShadowCamera *self, float dt)
{
    (void)self;
    (void)dt;
    (void)s_axisX;
    (void)s_axisZ;
    (void)s_unusedVec;
    return 1;
}

/* 0x001fb810 (8 B) GameObject vtable slot 21 */
int ShadowCamera_HandleEvent(ShadowCamera *self, s32 a, s32 b)
{
    (void)self;
    (void)a;
    (void)b;
    return 0;
}

/* 0x001fb820 (8 B) GameObject vtable slot 22 */
int ShadowCamera_KeyUp(ShadowCamera *self, s32 a, s32 b)
{
    (void)self;
    (void)a;
    (void)b;
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00429080 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00429098 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004290a8 */
static const void *ProjectedShadow_typeinfo_bases[] = {      /* 0x004290b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ProjectedShadow_typeinfo[2] = { "ProjectedShadow", ProjectedShadow_typeinfo_bases };     /* 0x004290c8 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x004290f8 */
static const void *Camera_typeinfo_bases[] = {               /* 0x00429110 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Camera_typeinfo[2] = { "Camera", Camera_typeinfo_bases };              /* 0x00429130 */
static const void *PSXCamera_typeinfo_bases[] = {            /* 0x00429150 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)Camera_typeinfo, 0, 0, 0,
};
static const void *PSXCamera_typeinfo[2] = { "PSXCamera", PSXCamera_typeinfo_bases };           /* 0x00429178 */
static const void *ShadowCamera_typeinfo_bases[] = {         /* 0x00429180 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)Camera_typeinfo, 0, (void *)PSXCamera_typeinfo, 0, 0, 0,
};
static const void *ShadowCamera_typeinfo[2] = { "ShadowCamera", ShadowCamera_typeinfo_bases };        /* 0x004291b0 */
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
void PSXCamera_Screenshot(struct PSXCamera *);
void PSXCamera_SetDepth(struct PSXCamera *, float, float);
void PSXCamera_Update(struct PSXCamera *);
void *ProjectedShadow_vtable[] = {            /* 0x004566e0 */
    (void *)ProjectedShadow_typeinfo, 0, (void *)ProjectedShadow_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)ProjectedShadow_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ProjectedShadow_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)ProjectedShadow_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *ShadowCamera_vtable[] = {               /* 0x00456760 */
    (void *)ShadowCamera_typeinfo, 0, (void *)ShadowCamera_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)Camera_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)Camera_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ShadowCamera_Tick, (void *)GameObject_Slot13,
    (void *)Camera_PrepareGeom, (void *)Camera_RenderPre3D, (void *)Camera_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)Camera_Restore, (void *)ShadowCamera_HandleEvent, (void *)ShadowCamera_KeyUp,
    (void *)Camera_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXCamera_Screenshot, (void *)PSXCamera_Update,
    (void *)PSXCamera_SetDepth, (void *)Camera_LookAt,
};
