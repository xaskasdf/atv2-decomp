/* Camera.cpp - curated reconstruction of TU "Camera.cpp" (0x11a3e0-0x11b64f,
 * asserts at 0x41dc78): Camera (see curated/camera.h) - its placement in
 * the search nodes, the screen and viewport, the view (set, read, look
 * at), the matrices (Update, SetDepth), the per-frame bookkeeping (Tick:
 * the motion since the last frame; the countdowns of the frames still to
 * redraw) and the GameObject slots it overrides (activation makes it the
 * renderer's camera; PrepareGeom and Render3D run its search node).
 * BoundingBoxTree.cpp ends before it (with three inline ctors, the last
 * the Vec4 one, 0x11a3d0); CarProcedural.cpp follows at 0x11b650.
 *
 * It replaces the legacy Camera.cpp (whose entries were this TU's and
 * CarProcedural's ctor). Checked against the disassembly (and the
 * readable dump's control flow); the VU0 vector code is written as plain
 * float math.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/camera.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/search_node.h"        /* SearchPlacement_*, Search_*, SearchNode_* */
#include "curated/psx_render.h"         /* Renderer, g_renderer, g_gameConfig, Mem_* */
#include "curated/psx_file_io.h"       /* fclose */
#include "curated/v4.h"

extern void  RenderTarget_SetCamera(RenderTarget *self, Camera *camera);       /* 0x00164190 */
extern void  Math_Perspective(Vec4 *m, float zNear, float zFar, float fov, float aspect); /* 0x0013bdb0 */
extern void  Math_ViewMatrix(Vec4 *out, const Vec4 *pos, const Vec4 *dir, const Vec4 *up,
                             float roll);                                       /* 0x0013be20 */
extern float PolyTan(float x);                                                  /* 0x001ab2a0 */
extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern int   GameObject_PrepareGeom(GameObject *self);                          /* 0x00106240 */
extern int   GameObject_RenderPre3D(GameObject *self);                          /* 0x001062e0 */
extern int   GameObject_Restore(GameObject *self);                              /* 0x001066e0 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */

static const char kFile[] = "Camera.cpp";

#define CAMERA_VTABLE           (Camera_vtable)
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define CAM_VCALL0(c, slot)     VIRTUAL_CALL((c), base.vptr, (slot), void (*)(Camera *))(c)
#define RT_CALL(slot, T)        VIRTUAL_CALL(g_renderer, vtbl50, (slot), T)
#define RT_SLOT_CLEAR           0x30    /* 10 (this, rect, flag) */
#define GAME_VPTR()             (*(void ***)((u8 *)g_gameConfig + 0x284))
#define GAME_SLOT_SET_CAMERAS   0x48    /* (game, the four viewports' cameras) */
#define GAME_SLOT_GET_CAMERAS   0x4c    /* (game, Camera *out[4]) */
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */

/* the vector header's origin (static initializer 0x0044c370; its axes,
   0x004627b0-0x004627d0, are set there too and not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004627a0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004627b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004627c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004627d0 (not used) */

s32   g_useSearchNodes = 1;                     /* 0x00404778 the cameras update and draw
                                                   their search nodes */

/* ============================================================ helpers */

/* (0, 0, 0, 1) (vf0) */
static inline void Vec4_SetW1(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the rows of the identity (VU0) */
static inline void Mat_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    Vec4_SetW1(&m[3]);
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
#endif
}

/* out = a x b, 4 x 4 (rows) */
static inline void Mat_Mul4(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_MATMUL(out, a, b);
#else
    Vec4 r[4];
    s32  i;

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

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
}

/* xyz / |xyz| (vrsqrt); w kept */
static inline void Vec3_NormalizeW(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float q = 1.0f / SQRTF(Dot3(v, v));

    out->x = v->x * q;
    out->y = v->y * q;
    out->z = v->z * q;
    out->w = v->w;
#endif
}

/* a x b, w 0 (VU0 outer product) */
static inline void Vec3_CrossW0(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    out->x = x;
    out->y = y;
    out->z = z;
    out->w = 0.0f;
}

/* the frames still to redraw: every frame buffer (as set throughout) */
static inline s32 Camera_RedrawFrames(void)
{
    return g_renderer->bufferCount + 1;
}

/* ============================================================ the camera */

/* 0x0011a3e0 (660 B) (built without optimization) */
Camera *Camera_ctor(Camera *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->search.field_0 = 0;                   /* (the SearchableObject ctor) */
    self->search.field_2 = 0xff;
    BIT_OF(self->search.flags, 0, 0) = 0;
    BIT_OF(self->search.flags, 0, 1) = 0;
    BIT_OF(self->search.flags, 0, 2) = 0;
    self->base.vptr = CAMERA_VTABLE;
    Vec4_SetW1(&self->pos);
    Vec4_SetW1(&self->dir);
    Vec4_SetW1(&self->up);
    Vec4_SetW1(&self->prevPos);
    Vec4_SetW1(&self->prevDir);
    Vec4_SetW1(&self->velocity);
    self->field_22c = 109.0f;
    self->field_230 = 10.0f;
    self->fov = 77.0f;
    self->file = NULL;
    self->field_238 = 0;
    self->field_23c = 0;
    self->nearZ = 1.0f;
    self->farZ = 100000.0f;
    self->viewportDirty = 0;
    self->changed = 0;
    memset(&self->vpX, 0, 0x18);
    Mat_Identity(self->field_40);
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 1.0f;
        t.w = 1.0f;
        self->dir = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 1.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->up = t;
    }
    {
        Vec4 t;                                     /* Vec4(0, 0, 0, 1): a temporary, not vf0 */

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->pos = t;
    }
    self->roll = 0.0f;
    self->field_224 = 1;
    self->field_228 = 1;
    self->field_240 = 0;
    self->field_24c = 0;
    self->field_244 = 0;
    self->field_248 = 0;
    self->moved = 0.0f;
    self->turned = 0.0f;
    { Camera * s_ = self; s_->prevDir = s_->dir; }
    { Camera * s_ = self; s_->prevPos = s_->pos; }
    self->velocity = s_origin;
    Mat_Identity(self->screen);
    self->placement = NULL;
    self->node = NULL;
    return self;
}

/* 0x0011a680 (176 B) the screen (width x height, aspectScale), the
   matrices; an active camera becomes the renderer's. NULL (released)
   when the screen is refused */
Camera *Camera_Init(Camera *self, s32 width, s32 height, float aspectScale)
{
    GameObject_Self(&self->base);
    if (!Camera_SetScreen(self, aspectScale, width, height)) {
        VIRTUAL_CALL(&(self)->base, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->base);
        return NULL;
    }
    CAM_VCALL0(self, CAM_SLOT_UPDATE);
    if (self->base.flags & GOFLAG_ACTIVE)
        RenderTarget_SetCamera((RenderTarget *)g_renderer, self);
    return self;
}

/* 0x0011a730 (144 B) a new placement at its position (a point) in space,
   by the method mode */
void Camera_Place(Camera *cam, void *space, s32 mode)
{
    void *mem = Mem_New(0x30, kFile, 0x62);

    cam->placement = (mem != NULL) ? SearchPlacement_ctor((SearchPlacement *)mem)
                                   : (SearchPlacement *)mem;
    cam->node = (struct SearchNode *)space;
    Search_Insert(cam->placement, (SearchableObject *)Base_Of(cam, OFFSET_OF(Camera, search)), space, mode, &cam->pos,
                  &s_origin, 0.0f);
}

/* 0x0011a7c0 (80 B) its search placement dropped */
void Camera_Unplace(Camera *cam)
{
    if (cam->placement != NULL) {
        Search_Remove(cam->placement, (SearchableObject *)Base_Of(cam, OFFSET_OF(Camera, search)));
        SearchPlacement_dtor(cam->placement, 1);
        cam->placement = NULL;
    }
}

/* 0x0011a810 (56 B) the screen; the viewport all of it; 1 */
int Camera_SetScreen(Camera *self, float aspectScale, s32 width, s32 height)
{
    self->width = width;
    self->height = height;
    self->aspectScale = aspectScale;
    Camera_SetViewportRect(self, 0, 0, self->width, self->height);
    return 1;
}

/* 0x0011a850 (124 B) the viewport (depths 0 .. 1), its aspect, the
   matrices; 1 */
int Camera_SetViewportRect(Camera *self, s32 x, s32 y, s32 w, s32 h)
{
    self->vpX = x;
    self->vpY = y;
    self->vpW = w;
    self->vpH = h;
    self->vpMinZ = 0.0f;
    self->vpMaxZ = 1.0f;
    self->aspect = ((float)h / (float)w) /
                   (self->aspectScale * ((float)self->height / (float)self->width));
    CAM_VCALL0(self, CAM_SLOT_UPDATE);
    return 1;
}

/* 0x0011a8d0 (76 B) the renderer's viewport set to this one's (redrawn
   and cleared on every buffer) */
int Camera_ApplyViewport(Camera *self)
{
    s32 n = Camera_RedrawFrames();

    self->changed = n;
    self->viewportDirty = n;
    return RT_CALL(RT_SLOT_SET_VIEWPORT, int (*)(Renderer *, s32 *))(g_renderer, (s32 *)&self->vpX) != 0;
}

/* 0x0011a920 (132 B) GameObject slot 15: the viewport cleared while still
   dirty, the default clip */
int Camera_RenderPre3D(Camera *self)
{
    s32 rect[4];

    if (self->viewportDirty != 0) {
        rect[0] = self->vpX;
        rect[1] = self->vpY;
        rect[2] = self->vpX + self->vpW;
        rect[3] = self->vpY + self->vpH;
        RT_CALL(RT_SLOT_CLEAR, void (*)(Renderer *, s32 *, s32))(g_renderer, rect, 0);
    }
    Camera_ResetClip(self);
    return GameObject_RenderPre3D(&self->base);
}

/* 0x0011a9b0 (412 B) GameObject slot 12: the motion since the last frame
   (velocity, moved, turned); unless paused the countdowns, the matrices
   and the placement (and the node it is in) */
int Camera_Tick(Camera *self, float dt)
{
    Vec4 d;

    VEC4_SET(&d, self->pos.x - self->prevPos.x, self->pos.y - self->prevPos.y, self->pos.z - self->prevPos.z, 1.0f);
    self->velocity = d;
    self->moved = SQRTF((self->velocity.x * self->velocity.x + self->velocity.y * self->velocity.y) + self->velocity.z * self->velocity.z);
    self->prevPos = self->pos;
    self->turned = FastAcos(VU0_DOT3(&self->dir, &self->prevDir));
    if (self->turned < 0.0f)
        self->turned = -self->turned;
    self->prevDir = self->dir;
    if (self->base.bits.paused)
        return 1;
    if (self->changed != 0)
        self->changed--;
    if (self->viewportDirty != 0)
        self->viewportDirty--;
    CAM_VCALL0(self, CAM_SLOT_UPDATE);
    if (self->placement != NULL) {
        Search_Update(self->placement, (SearchableObject *)UPCAST_M((Camera *)(self), search), &self->pos,
                      &s_origin, 0.0f);
        self->node = self->placement->node;
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x0011ab50 (120 B) the clip back to 1 .. 100000 when changed; 1 */
int Camera_ResetClip(Camera *cam)
{
    if (!(100000.0f == cam->farZ) || !(cam->nearZ == 1.0f))
        Camera_SetClip(cam, 1.0f, 100000.0f);
    return 1;
}

/* 0x0011abd0 (72 B) GameObject slot 14: its search node's update first */
int Camera_PrepareGeom(Camera *self)
{
    if (g_useSearchNodes && self->node != NULL)
        SearchNode_Update(self->node, self->node);
    return GameObject_PrepareGeom(&self->base);
}

/* 0x0011ac20 (168 B) GameObject slot 16: its search node drawn first
   (with g_terrainSync the frame synced around it) */
int Camera_Render3D(Camera *self)
{
    if (!g_useSearchNodes)
        return 1;
    if (g_terrainSync != 0) {
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    static s32 s_unused = -1;                   /* 0x004627e0, guarded */

    (void)s_unused;
    if (self->node != NULL)
        SearchNode_Render(self->node, self->node);
    return GameObject_Render3D(&self->base);
}

/* 0x0011acd0 (32 B) from's viewport */
int Camera_CopyViewport(Camera *self, const Camera *from)
{
    return Camera_SetViewportRect(self, from->vpX, from->vpY, from->vpW, from->vpH);
}

/* 0x0011acf0 (48 B) the field of view (0 keeps it) */
void Camera_SetFov(Camera *self, float fov)
{
    if (!(fov == 0.0f))
        self->fov = fov;
    self->changed = Camera_RedrawFrames();
}

/* 0x0011ad20 (108 B) near and far, within 1 .. 100000 (slot SET_DEPTH) */
void Camera_SetClip(Camera *cam, float nearZ, float farZ)
{
    cam->nearZ = FMAX(1.0f, nearZ);
    cam->farZ = FMIN(100000.0f, farZ);
    {
        float n = cam->nearZ;
        float f = cam->farZ;

        VIRTUAL_CALL(cam, base.vptr, CAM_SLOT_SET_DEPTH, void (*)(Camera *, float, float))(cam, n, f);
    }
}

/* 0x0011ad90 (160 B) the view: each part given (dir and up normalized) */
void Camera_SetView(Camera *cam, const Vec4 *pos, const Vec4 *dir, const Vec4 *up,
                    const float *roll, const float *fov)
{
    if (pos != NULL)
        cam->pos = *pos;
    if (dir != NULL)
        Vec3_NormalizeW(&cam->dir, dir);
    if (up != NULL)
        Vec3_NormalizeW(&cam->up, up);
    if (roll != NULL)
        cam->roll = *roll;
    if (fov != NULL)
        Camera_SetFov(cam, *fov);
}

/* 0x0011ae30 (88 B) the same, read (each pointer may be NULL) */
void Camera_GetView(Camera *cam, Vec4 *pos, Vec4 *dir, Vec4 *up, float *roll, float *fov)
{
    if (pos != NULL)
        *pos = cam->pos;
    if (dir != NULL)
        *dir = cam->dir;
    if (up != NULL)
        *up = cam->up;
    if (roll != NULL)
        *roll = cam->roll;
    if (fov != NULL)
        *fov = cam->fov;
}

/* 0x0011ae90 (476 B) slot LOOK_AT: dir toward target, up from the world's
   (x when looking straight up or down); 0 at its own position */
int Camera_LookAt(Camera *self, const Vec4 *target)
{
    Vec4 t;
    VEC4_COPY_SQ(&t, target);
    Vec4 side, d;

    bool same = t.x == self->pos.x && t.y == self->pos.y && t.z == self->pos.z;

    if (same)
        return 0;
    Vec4_SetW1(&side);
    self->up.x = 0.0f;
    self->up.y = 1.0f;
    self->up.z = 0.0f;
    VEC4_SET(&d, t.x - self->pos.x, t.y - self->pos.y, t.z - self->pos.z, 1.0f);
    Vec3_NormalizeW(&self->dir, &d);
    if (t.x != self->pos.x || t.z != self->pos.z) {
        VU0_Cross(&side, &self->up, &self->dir);
        Vec3_NormalizeW(&side, &side);
    } else {
        Vec4 k;

        k.x = 1.0f;
        k.w = 1.0f;
        k.y = 0.0f;
        k.z = 0.0f;
        side = k;
    }
    VU0_Cross(&self->up, &self->dir, &side);
    self->changed = Camera_RedrawFrames();
    return 1;
}

/* a matrix copied (inlined: the arguments' registers are taken at the call) */
static inline void Mat_Copy(Vec4 *out, const Vec4 *m)
{
    VU0_MATCOPY(out, m);
}

/* 0x0011b070 (432 B) slot UPDATE: the view, the perspective, their
   product and the focal length in pixels */
void Camera_Update(Camera *self)
{
    Vec4 m[4];
    Vec4 p[4];
    s32 i;

    Math_ViewMatrix(m, &self->pos, &self->dir, &self->up, self->roll);
    Mat_Copy(self->view, m);
    Math_Perspective(p, self->nearZ, self->farZ, 0.01745329f * self->fov, 1.0f / self->aspect);
    Mat_Copy(self->proj, p);
    VU0_MATMUL_S(self->viewProj, self->view, self->proj);
    self->focal = (0.5f * (float)self->vpW) / PolyTan(0.01745329f * (0.5f * self->fov));
}

/* 0x0011b220 (172 B) slot SET_DEPTH: near and far into the perspective
   (its z column), the product again */
void Camera_SetDepth(Camera *self, float nearZ, float farZ)
{
    float k = 1.0f / (1.0f - nearZ / farZ);

    self->nearZ = nearZ;
    self->farZ = farZ;
    self->proj[2].z = k;
    self->proj[3].z = -k * nearZ;
    Mat_Mul4(self->viewProj, self->view, self->proj);
}

/* 0x0011b2d0 (284 B) vtable slot 0: out of the game's four viewports and
   (if it is) the renderer */
Camera *Camera_dtor(Camera *self, short flag)
{
    Camera *cams[4];
    s32 i;

    if (self != NULL) {
        self->base.vptr = CAMERA_VTABLE;
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        if (self->file != NULL)
            fclose(self->file);
        VIRTUAL_CALL_AT(0x284, GAME_SLOT_GET_CAMERAS, void (*)(void *, Camera **))(g_gameConfig, cams);
        for (i = 0; i < 4; i++) {
            if (cams[i] == self)
                cams[i] = NULL;
        }
        VIRTUAL_CALL_AT(0x284, GAME_SLOT_SET_CAMERAS, void (*)(void *, Camera *, Camera *, Camera *, Camera *))(g_gameConfig, cams[0], cams[1], cams[2],
                                                      cams[3]);
        if (g_renderer != NULL && g_renderer->camera == self)
            RenderTarget_SetCamera((RenderTarget *)g_renderer, NULL);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0011b3f0 (72 B) GameObject slot 6: the renderer's camera */
void Camera_Activate(Camera *self)
{
    GameObject_Activate(&self->base);
    RenderTarget_SetCamera((RenderTarget *)g_renderer, self);
    self->changed = Camera_RedrawFrames();
}

/* 0x0011b440 (8 B) GameObject slot 4 */
void Camera_Deactivate(Camera *self)
{
    GameObject_Deactivate(&self->base);
}

/* 0x0011b450 (60 B) GameObject slot 20 */
int Camera_Restore(Camera *self)
{
    GameObject_Restore(&self->base);
    self->changed = Camera_RedrawFrames();
    return 1;
}

/* 0x0011b490 (32 B) GameObject slot 23: the children's, but never taken */
int Camera_KeyDown(Camera *self, s32 a, s32 b)
{
    GameObject_KeyDown(&self->base, a, b);
    return 0;
}

/* 0x0011b4b0 (72 B) the viewport, no larger than the screen; 1 */
int Camera_SetViewportClamped(Camera *self, s32 x, s32 y, s32 w, s32 h)
{
    if (self->width < w)
        w = self->width;
    if (self->height < h)
        h = self->height;
    Camera_SetViewportRect(self, x, y, w, h);
    return 1;
}

/* 0x0011b500 (52 B) left, top, right, bottom */
void Camera_GetViewportRect(Camera *self, s32 *out)
{
    out[0] = self->vpX;
    out[2] = self->vpX + self->vpW;
    out[1] = self->vpY;
    out[3] = self->vpY + self->vpH;
}

/* 0x0011b540 (140 B) 0, 0, width, height (through floats) */
void Camera_GetViewportSize(Camera *self, s32 *out)
{
    out[0] = 0;
    FTOI_STORE_S(out[2], (float)self->vpW);
    out[1] = 0;
    FTOI_STORE_S(out[3], (float)self->vpH);
}

/* 0x0011b5d0 (108 B) the viewport (x, y, w, h and the two depths as
   words) from vp, the old one saved first */
void Camera_SetViewport(Camera *cam, const s32 *vp, s32 *saved)
{
    if (saved != NULL) {
        saved[0] = cam->vpX;
        saved[1] = cam->vpY;
        saved[2] = cam->vpW;
        saved[3] = cam->vpH;
        ((float *)saved)[4] = cam->vpMinZ;
        ((float *)saved)[5] = cam->vpMaxZ;
    }
    cam->vpX = vp[0];
    cam->vpY = vp[1];
    cam->vpW = vp[2];
    cam->vpH = vp[3];
    cam->vpMinZ = ((const float *)vp)[4];
    cam->vpMaxZ = ((const float *)vp)[5];
}

/* 0x0011b640 (8 B) slot SCREENSHOT (PSXCamera saves the frame) */
void Camera_Screenshot(Camera *self)
{
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041dca8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041dcc0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041dcd8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041dce8 */
static const void *Camera_typeinfo_bases[] = {               /* 0x0041dcf0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Camera_typeinfo[2] = { "Camera", Camera_typeinfo_bases };              /* 0x0041dd10 */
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
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *Camera_vtable[] = {                     /* 0x00451ca0 */
    (void *)Camera_typeinfo, 0, (void *)Camera_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)Camera_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)Camera_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)Camera_Tick, (void *)GameObject_Slot13, (void *)Camera_PrepareGeom, (void *)Camera_RenderPre3D,
    (void *)Camera_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)Camera_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)Camera_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)Camera_Screenshot,
    (void *)Camera_Update, (void *)Camera_SetDepth, (void *)Camera_LookAt,
};
