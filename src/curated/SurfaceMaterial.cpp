/* SurfaceMaterial.cpp - curated reconstruction of the engine's surface
 * material layer (TU "SurfaceMaterial.cpp", the platform-independent base
 * of PSXSurfaceMaterial.cpp).
 *
 * Part A (0x1bdae0-0x1bf0ef):
 *   - AnimatedMap: update, copy and dtor (its ctor is in
 *     animatedMapInitialFrame.cpp)
 *   - UVAnimator and VertexAnimationData (vtable 0x454ac0)
 *   - ShaderAnim, the per-descriptor animation state
 *   - ShaderDescriptor (vtable 0x454a90): ctor/dtor, current frame, and the
 *     per-key animation variants
 * Part B (0x1bf0f0-0x1c038f):
 *   - RenderPrologue (vtable 0x454a80) and RenderEpilogue (0x454a70)
 *   - SurfaceMaterial (vtable 0x454a50): the .psm loader, shader instances
 *     per pass, animation variants and callbacks
 *   - the ShaderDescriptor animation loaders and ShaderPassGroup key
 *   - two empty inline virtuals emitted here (SurfaceShaderInstance slot 1,
 *     VertexAnimationData slot 1)
 *
 * Each base class here has exactly one subclass in this build
 * (PSXShaderDescriptor, PSXVertexAnimationData, ...). Its functions
 * therefore take the PSX struct, whose first bytes are the base part.
 * Readable sources: SurfaceMaterial.c, VertexAnimationData.c.gen,
 * RenderEpilogue.c.gen, SurfaceShaderInstance.c.gen (0x1c0240) and
 * PSXSurfaceGeometry.c.gen (0x1bdae0).
 *
 * Every function was checked against the disassembly. That check recovered
 * the fmodf/cos/sin arguments Ghidra dropped, the R5900 mula/madd/msub and
 * max.s operands, and the layer index ShaderAnim_Update passes to
 * AnimatedMap_Update (needed by owner->GetTexId(layer)). It also recovered
 * the name argument of SurfaceMaterial_Load, the passCount ($t1) passed to
 * PSXShaderDescriptor_Load, and the &shared out-argument of AddInstance. The
 * callee never writes that argument, so the descriptor-replacement branches
 * in AcquireShaderInstances never run in this build.
 */
#define CURATED_FTOI_STORE_N                   /* FTOI_STORE_N (curated/game_object.h) */
#include "curated/game_object.h"
#include "curated/psx_render.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

typedef struct ParameterBlock ParameterBlock;

extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 (0x440 B) */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* Parameterblocks_internal_00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* Parameterblocks_internal_00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                     /* FUN_00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                                     float *out);                              /* FUN_00142200 */
extern float PolyCos(float x);                  /* FUN_001ab0e0 (cos by structure: angle 0 gives the plain scale matrix) */
extern float PolySin(float x);                  /* FUN_001ab180 */
extern float fmodf(float x, float y);           /* 0x003694d8: j 0x365b38 */
extern float fabsf(float x);                    /* abs.s */

extern void *BaseObject_ctor(void *self);                                        /* FUN_001073f0 */
extern void *BaseObject_dtor(void *self, short flag);                            /* FUN_00107410 */

/* PSX subclasses (PSXPixelAnimationData.cpp, PSXRenderEpilogue.cpp) */
extern PSXVertexAnimationData *PSXVertexAnimationData_ctor(PSXVertexAnimationData *self,
                                                           ParameterBlock *pb,
                                                           PSXShaderDescriptor *desc);         /* 0x001b4300 */
extern PSXVertexAnimationData *PSXVertexAnimationData_copy(PSXVertexAnimationData *self,
                                                           const PSXVertexAnimationData *src); /* 0x001b4430 */
extern PSXPixelAnimationData *PSXPixelAnimationData_ctor(PSXPixelAnimationData *self,
                                                         ParameterBlock *pb,
                                                         PSXShaderDescriptor *desc);           /* 0x001b46b0 */
extern PSXPixelAnimationData *PSXPixelAnimationData_copy(PSXPixelAnimationData *self,
                                                         const PSXPixelAnimationData *src);    /* 0x001b4760 */
extern PSXShaderDescriptor *PSXShaderDescriptor_ctor(PSXShaderDescriptor *self);               /* 0x001b49a0 */
extern int   PSXShaderDescriptor_Load(PSXShaderDescriptor *self, const char *texturePath,
                                      ParameterBlock *pb, s32 materialId, s32 pass,
                                      s32 passCount);                                         /* 0x001b4b20 */
extern PSXRenderPrologue *PSXRenderPrologue_ctor(PSXRenderPrologue *self);                     /* 0x001b7fc0 */
extern PSXRenderEpilogue *PSXRenderEpilogue_ctor(PSXRenderEpilogue *self);                     /* 0x001b86d0 */
extern s32   PSXSurfaceShaderList_AddInstance(PSXSurfaceShaderList *self, PSXShaderDescriptor *desc,
                                              PSXShaderDescriptor **shared);                  /* 0x001bac20 */

/* other base classes (animatedMapInitialFrame.cpp, SurfaceShader.cpp) */
extern AnimatedMap *AnimatedMap_ctor(AnimatedMap *self, ParameterBlock *pb,
                                     PSXShaderDescriptor *owner, s32 index);                  /* 0x001bd8e0 */
extern void  SurfaceShaderList_SetPrologue(PSXSurfaceShaderList *self, PSXRenderPrologue *prologue,
                                           s32 index);                                        /* 0x001c0820 */
extern void  SurfaceShaderList_SetEpilogue(PSXSurfaceShaderList *self, PSXRenderEpilogue *epilogue,
                                           s32 index);                                        /* 0x001c0840 */

static const char kFile[] = "SurfaceMaterial.cpp";

/* ============================================================ AnimatedMap */

/* 0x001bdae0 (44 B) copy constructor */
AnimatedMap *AnimatedMap_copy(AnimatedMap *self, const AnimatedMap *src)
{
    memcpy(self, src, sizeof(AnimatedMap));
    return self;
}

/* 0x001bdb10 (68 B) deleting destructor (no vptr) */
AnimatedMap *AnimatedMap_dtor(AnimatedMap *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* 0x001bdb60 (672 B) advances the frame by the elapsed time. The frame
   count is that of the texture the owner shows on this layer. Without
   looping the map stops at the end it reached (ANIMMAP_FINISHED). */
void AnimatedMap_Update(AnimatedMap *self, s32 layer)
{
    PSXShaderDescriptor *o = self->owner;
    s32   id = VIRTUAL_CALL(o, vptr, 0x24, s32 (*)(PSXShaderDescriptor *, s32))(o, layer); /* GetTexId */
    s32   frames = ((TextureMap *)g_textureTable->entries[id].object)->frameCount;
    float dt = 0.0f, wrapped;

    if (self->lastTimeMs != -1)
        dt = (float)(u32)(GAMECFG_S32(CFG_TIME_MS) - self->lastTimeMs) * 0.001f;
    self->lastTimeMs = GAMECFG_S32(CFG_TIME_MS);
    if (frames <= 0)
        return;

    dt *= self->framesPerSecond;
    if (BIT_OF(self->flags, 0, 2))
        self->frame = self->frame - dt;
    else
        self->frame = self->frame + dt;

    if (self->frame >= (float)frames) {
        wrapped = fmodf(self->frame, (float)frames);
        if (BIT_OF(self->flags, 0, 0)) {
            self->frame = FMAX(0.0f, (float)(frames - 1) - wrapped);
            BIT_OF(self->flags, 0, 2) = 1;
        } else {
            if (self->loopOnEndToFrame != -1)
                self->frame = (float)self->loopOnEndToFrame +
                              fmodf(wrapped, (float)(frames - self->loopOnEndToFrame));
            else
                self->frame = wrapped;
        }
        if (!BIT_OF(self->flags, 0, 1))
            BIT_OF(self->flags, 0, 3) = 1;
    } else if (self->frame < 0.0f) {
        if (BIT_OF(self->flags, 0, 0)) {
            self->frame = FABSF(fmodf(self->frame, (float)frames));
            BIT_OF(self->flags, 0, 2) = 0;
        } else {
            if (BIT_OF(self->flags, 0, 2))
                BIT_OF(self->flags, 0, 3) = 1;
        }
    }

    if (BIT_OF(self->flags, 0, 3))
        if (BIT_OF(self->flags, 0, 2))
            self->frame = 0.0f;
        else
            self->frame = (float)(frames - 1);
}

/* ==================================================== VertexAnimationData */

UVAnimator *UVAnimator_ctor(UVAnimator *self, ParameterBlock *pb, s32 index);
UVAnimator *UVAnimator_copy(UVAnimator *self, const UVAnimator *src);

/* 0x001bde00 (268 B) VertexAnimationData::VertexAnimationData: up to two UV
   animators, enabled by uvs_animate (map 0 only) and uvs_animate_<n> */
PSXVertexAnimationData *VertexAnimationData_ctor(PSXVertexAnimationData *self, ParameterBlock *pb,
                                                 PSXShaderDescriptor *desc)
{
    char        key[0x8c];
    s32         k, animate;
    UVAnimator *a;

    self->vptr = VertexAnimationData_vtable;
    self->active = 0;
    self->desc = desc;
    for (k = 0; k < 2; k++) {
        animate = 0;
        self->uvAnim[k] = NULL;
        if (k == 0)
            ParameterBlock_GetInt(pb, "uvs_animate", animate, &animate);
        snprintf(key, 0x80, "uvs_animate_%d", k + 1);
        ParameterBlock_GetInt(pb, key, animate, &animate);
        if (animate != 0) {
            a = (UVAnimator *)Mem_New(sizeof(UVAnimator), kFile, 202);
            if (a != NULL)
                a = (__typeof__(a))UVAnimator_ctor(a, pb, k);
            self->uvAnim[k] = (__typeof__(self->uvAnim[k]))a;
        }
    }
    return self;
}

/* 0x001bdf10 (208 B) copy constructor */
PSXVertexAnimationData *VertexAnimationData_copy(PSXVertexAnimationData *self,
                                                 const PSXVertexAnimationData *src)
{
    s32         k;
    UVAnimator *a;

    self->vptr = VertexAnimationData_vtable;
    self->active = src->active;
    self->desc = src->desc;
    for (k = 0; k < 2; k++) {
        self->uvAnim[k] = NULL;
        if (src->uvAnim[k] != NULL) {
            a = (UVAnimator *)Mem_New(sizeof(UVAnimator), kFile, 219);
            self->uvAnim[k] = (a != NULL) ? UVAnimator_copy(a, src->uvAnim[k]) : (__typeof__(UVAnimator_copy(a, src->uvAnim[k])))(a);
        }
    }
    return self;
}

/* 0x001bdfe0 (152 B) VertexAnimationData::~VertexAnimationData (vtable slot 0) */
PSXVertexAnimationData *VertexAnimationData_dtor(PSXVertexAnimationData *self, short flag)
{
    s32 k;

    if (self != NULL) {
        self->vptr = VertexAnimationData_vtable;
        for (k = 0; k < 2; k++) {
            if (self->uvAnim[k] != NULL)
                Mem_Delete(self->uvAnim[k]);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001be080 (1104 B) UVAnimator::UVAnimator. Animator 0 also reads the
   unsuffixed keys, then every animator reads "<key>_<index + 1>". frame and
   the uv_frames default are left as the allocation held them, as in the
   original. */
UVAnimator *UVAnimator_ctor(UVAnimator *self, ParameterBlock *pb, s32 index)
{
    char key[0x88];
    s32  looping, pingpong;

    self->uCenter = 0.0f;
    self->vCenter = 0.0f;
    self->angle = 0.0f;
    self->angularRate = 0.0f;
    self->uScale = 1.0f;
    self->vScale = 1.0f;
    self->uShear = 0.0f;
    self->vShear = 0.0f;
    self->uVelocity = 0.0f;
    self->vVelocity = 0.0f;
    looping = 0;
    pingpong = 0;

    if (index == 0) {
        ParameterBlock_GetFloat(pb, "angle", self->angle, &self->angle);
        ParameterBlock_GetFloat(pb, "u_center", self->uCenter, &self->uCenter);
        ParameterBlock_GetFloat(pb, "v_center", self->vCenter, &self->vCenter);
        ParameterBlock_GetFloat(pb, "uv_angular_rate", self->angularRate, &self->angularRate);
        ParameterBlock_GetFloat(pb, "u_scale", self->uScale, &self->uScale);
        ParameterBlock_GetFloat(pb, "v_scale", self->vScale, &self->vScale);
        ParameterBlock_GetFloat(pb, "u_shear", self->uShear, &self->uShear);
        ParameterBlock_GetFloat(pb, "v_shear", self->vShear, &self->vShear);
        ParameterBlock_GetFloat(pb, "u_velocity", self->uVelocity, &self->uVelocity);
        ParameterBlock_GetFloat(pb, "v_velocity", self->vVelocity, &self->vVelocity);
        ParameterBlock_GetInt(pb, "uv_frames", self->frames, &self->frames);
        ParameterBlock_GetInt(pb, "uv_Looping", looping, &looping);
        ParameterBlock_GetInt(pb, "uv_ReverseLoopOnEnd", pingpong, &pingpong);
    }
#define GETF(fmt, field) \
    snprintf(key, 0x80, fmt, index + 1); ParameterBlock_GetFloat(pb, key, self->field, &self->field)
    GETF("angle_%d", angle);
    GETF("u_center_%d", uCenter);
    GETF("v_center_%d", vCenter);
    GETF("uv_angular_rate_%d", angularRate);
    GETF("u_scale_%d", uScale);
    GETF("v_scale_%d", vScale);
    GETF("u_shear_%d", uShear);
    GETF("v_shear_%d", vShear);
    GETF("u_velocity_%d", uVelocity);
    GETF("v_velocity_%d", vVelocity);
#undef GETF
    snprintf(key, 0x80, "uv_frames_%d", index + 1);
    ParameterBlock_GetInt(pb, key, self->frames, &self->frames);
    snprintf(key, 0x80, "uv_Looping_%d", index + 1);
    ParameterBlock_GetInt(pb, key, looping, &looping);
    snprintf(key, 0x80, "uv_ReverseLoopOnEnd_%d", index + 1);
    ParameterBlock_GetInt(pb, key, pingpong, &pingpong);

    self->u = self->uCenter;
    self->v = self->vCenter;
    BIT_OF(self->flags, 0, 1) = looping;
    BIT_OF(self->flags, 0, 0) = pingpong;
    BIT_OF(self->flags, 0, 2) = 0;
    return self;
}

/* 0x001be4d0 (44 B) copy constructor */
UVAnimator *UVAnimator_copy(UVAnimator *self, const UVAnimator *src)
{
    memcpy(self, src, sizeof(UVAnimator));
    return self;
}

/* 0x001be500 (196 B) steps the frame index: wraps when looping, or bounces
   when looping with ping-pong */
s32 UVAnimator_AdvanceFrame(UVAnimator *self)
{
    if (BIT_OF(self->flags, 0, 2))
        self->frame--;
    else
        self->frame++;
    if (BIT_OF(self->flags, 0, 1)) {
        if (BIT_OF(self->flags, 0, 0)) {
            if (self->frame <= 0) {
                BIT_OF(self->flags, 0, 2) = 0;
            } else if (self->frame >= self->frames) {
                BIT_OF(self->flags, 0, 2) = 1;
                self->frame = self->frames - 2;
            }
        } else if (self->frame >= self->frames)
            self->frame = 0;
    }
    return self->frame;
}

/* 0x001be5d0 (520 B) one frame of the UV transform. It advances the
   rotation and the scroll, then writes the 2x3 matrix rows (scale/shear
   rotated about the centre, minus the scroll) for VU1 and steps the frame. */
void UVAnimator_Basis(UVAnimator *self, float *row0, float *row1, float *row2)
{
    float step, a, c, s;

    if (BIT_OF(self->flags, 0, 2))
        step = -GAMECFG_F32(CFG_FRAME_STEP);
    else
        step = GAMECFG_F32(CFG_FRAME_STEP);
    a = self->angle + self->angularRate * step;
    if (a > 3.1415927f)
        a = a - 6.2831855f;
    else if (a < -3.1415927f)
        a = a + 6.2831855f;
    self->angle = a;
    c = PolyCos(self->angle);
    s = PolySin(self->angle);
    self->u = fmodf(self->u + step * self->uVelocity, 1.0f);
    self->v = fmodf(self->v + step * self->vVelocity, 1.0f);

    row0[0] = self->uScale * c - self->vShear * s;
    row0[1] = self->uShear * c - self->vScale * s;
    row0[2] = 0.0f;
    row1[0] = self->vShear * c + self->uScale * s;
    row1[1] = self->vScale * c + self->uShear * s;
    row1[2] = 0.0f;
    row2[0] = (self->uCenter * (c - self->uScale) - self->vCenter * s) - self->u;
    row2[1] = (self->vCenter * (c - self->vScale) + self->uCenter * s) - self->v;
    row2[2] = 0.0f;
    UVAnimator_AdvanceFrame(self);
}

/* ============================================================= ShaderAnim */

/* 0x001be7e0 (224 B) ShaderAnim::ShaderAnim: active when a texture map,
   the vertex animation or the pixel animation animates */
ShaderAnim *ShaderAnim_ctor(ShaderAnim *self, AnimatedMap *const *maps,
                            PSXVertexAnimationData *vertexAnim,
                            PSXPixelAnimationData *pixelAnim, ParameterBlock *pb)
{
    s32 k, animated = 0;

    for (k = 0; k < 2; k++) {
        self->layerFrame[k] = maps[k];
        if (self->layerFrame[k] != NULL && self->layerFrame[k]->animated != 0)
            animated = 1;
    }
    self->vertexAnim = vertexAnim;
    self->pixelAnim = pixelAnim;
    if (animated || (self->vertexAnim != NULL && self->vertexAnim->active != 0) ||
        (self->pixelAnim != NULL && self->pixelAnim->active != 0))
        self->active = 1;
    else
        self->active = 0;
    self->lastTimeMs = -1;
    self->callback = NULL;
    self->callbackArg = NULL;
    ParameterBlock_GetInt(pb, "animatesWhilePaused", 0, &self->animatesWhilePaused);
    return self;
}

/* 0x001be8c0 (428 B) copy constructor (an animation variant): only the parts
   that animate are duplicated; static maps stay NULL */
ShaderAnim *ShaderAnim_copy(ShaderAnim *self, const ShaderAnim *src)
{
    s32 animated = 0, k;
    void        *p;

    self->vertexAnim = NULL;
    self->pixelAnim = NULL;
    for (k = 0; k < 2; k++) {
        self->layerFrame[k] = NULL;
        if (src->layerFrame[k] != NULL && src->layerFrame[k]->animated != 0) {
            p = Mem_New(sizeof(AnimatedMap), kFile, 458);
            if (p != NULL)
                p = AnimatedMap_copy((AnimatedMap *)p, src->layerFrame[k]);
            self->layerFrame[k] = (AnimatedMap *)p;
            if (self->layerFrame[k]->animated != 0)
                animated = 1;
        }
    }
    if (src->vertexAnim != NULL && src->vertexAnim->active != 0) {
        p = Mem_New(0x38, kFile, 465);
        if (p != NULL)
            p = PSXVertexAnimationData_copy((PSXVertexAnimationData *)p, src->vertexAnim);
        self->vertexAnim = (PSXVertexAnimationData *)p;
    }
    if (src->pixelAnim != NULL && src->pixelAnim->active != 0) {
        p = Mem_New(0x10, kFile, 468);
        if (p != NULL)
            p = PSXPixelAnimationData_copy((PSXPixelAnimationData *)p, src->pixelAnim);
        self->pixelAnim = (PSXPixelAnimationData *)p;
    }
    if (animated || self->vertexAnim != NULL || self->pixelAnim != NULL)
        self->active = 1;
    else
        self->active = 0;
    self->animatesWhilePaused = src->animatesWhilePaused;
    self->lastTimeMs = -1;
    self->callback = NULL;
    self->callbackArg = NULL;
    return self;
}

/* 0x001bea70 (216 B) deleting destructor (no vptr); the animations are
   deleted through their own vtables */
ShaderAnim *ShaderAnim_dtor(ShaderAnim *self, short flag)
{
    s32 k;

    if (self != NULL) {
        for (k = 0; k < 2; k++) {
            if (self->layerFrame[k] != NULL)
                AnimatedMap_dtor(self->layerFrame[k], 1);
        }
        if (self->vertexAnim != NULL)
            if (self->vertexAnim != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->vertexAnim, vptr, 8, void (*)(PSXVertexAnimationData *, short))(self->vertexAnim, 1);
        if (self->pixelAnim != NULL)
            if (self->pixelAnim != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->pixelAnim, vptr, 8, void (*)(PSXPixelAnimationData *, short))(self->pixelAnim, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001beb50 (12 B) */
void ShaderAnim_SetCallback(ShaderAnim *self, ShaderAnimCallback fn, void *arg)
{
    self->callback = fn;
    self->callbackArg = arg;
}

/* 0x001beb60 (268 B) once per frame time: the maps, then the vertex
   animation (vtable slot 2) and the pixel animation (slot 2). It is skipped
   while the game is paused unless animatesWhilePaused, and the callback can
   veto it. */
int ShaderAnim_Update(ShaderAnim *self)
{
    s32 k, run;

    if (GAMECFG_S32(CFG_TIME_MS) == self->lastTimeMs ||
        (GAMECFG_S32(CFG_PAUSED) != 0 && self->animatesWhilePaused == 0))
        return 1;
    run = 1;
    if (self->callback != NULL)
        run = self->callback(self->callbackArg, self);
    if (run != 0) {
        for (k = 0; k < 2; k++) {
            if (self->layerFrame[k] != NULL)
                AnimatedMap_Update(self->layerFrame[k], k);
        }
        if (self->vertexAnim != NULL)
            VIRTUAL_CALL(self->vertexAnim, vptr, 0x10, void (*)(PSXVertexAnimationData *))(self->vertexAnim);
        if (self->pixelAnim != NULL)
            VIRTUAL_CALL(self->pixelAnim, vptr, 0x10, void (*)(PSXPixelAnimationData *))(self->pixelAnim);
    }
    self->lastTimeMs = GAMECFG_S32(CFG_TIME_MS);
    return 1;
}

/* 0x001bec70 (8 B) VertexAnimationData vtable slot 2 (Update): nothing in
   the base */
void VertexAnimationData_Update(PSXVertexAnimationData *self)
{
}

/* ======================================================= ShaderDescriptor */

/* 0x001bec80 (92 B) ShaderDescriptor::ShaderDescriptor */
PSXShaderDescriptor *ShaderDescriptor_ctor(PSXShaderDescriptor *self)
{
    BaseObject_ctor(self);
    self->vptr = ShaderDescriptor_vtable;
    self->renderMode = 0;
    self->anim = NULL;
    self->animVariants = NULL;
    self->shaderKey = 0;
    self->layerCount = 0;
    self->texId[0] = -1;
    self->texCoordIndex[0] = 0;
    self->texId[1] = -1;
    self->texCoordIndex[1] = 0;
    return self;
}

/* 0x001bece0 (220 B) ShaderDescriptor::~ShaderDescriptor (vtable slot 0) */
PSXShaderDescriptor *ShaderDescriptor_dtor(PSXShaderDescriptor *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = ShaderDescriptor_vtable;
        if (self->animVariants != NULL) {
            for (i = 0; i < self->animVariants->count; i++) {
                if (self->animVariants->rows[i].anim != NULL)
                    ShaderAnim_dtor(self->animVariants->rows[i].anim, 1);
            }
            Mem_Free(self->animVariants, kFile, 565);
        }
        if (self->anim != NULL)
            ShaderAnim_dtor(self->anim, 1);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001bedc0 (212 B) current frame of a layer's animated map. With variants
   it takes the first variant that has one (the key is not consulted). */
s32 ShaderDescriptor_GetFrame(PSXShaderDescriptor *self, s32 layer)
{
    AnimVariants *v = self->animVariants;
    s32 i;
    s32 f;
    s32 g;

    if (v != NULL) {
        for (i = 0; i < v->count; i++) {
            if (v->rows[i].anim != NULL && v->rows[i].anim->layerFrame[layer] != NULL) {
                FTOI_STORE_N(f, v->rows[i].anim->layerFrame[layer]->frame);
                return f;
            }
        }
    } else if (self->anim != NULL && self->anim->layerFrame[layer] != NULL) {
        FTOI_STORE_N(g, self->anim->layerFrame[layer]->frame);
        return g;
    }
    return 0;
}

/* 0x001beea0 (80 B) lower bound of key in the sorted variant table (rows
   without an animation are skipped) */
s32 ShaderDescriptor_FindVariant(PSXShaderDescriptor *self, u32 key)
{
    s32 i;

    for (i = 0; i < self->animVariants->count; i++) {
        if (!(self->animVariants->rows[i].key < key) && self->animVariants->rows[i].anim != NULL)
            break;
    }
    return i;
}

/* 0x001beef0 (352 B) gives key its own copy of the animation (sorted
   insert), so each drawing object animates independently. Only animated
   descriptors get variants. */
void ShaderDescriptor_AddVariant(PSXShaderDescriptor *self, u32 key)
{
    s32         i, n;
    ShaderAnim *a;

    if (self->anim->active != 0) {
        if (self->animVariants == NULL) {
            self->animVariants = (AnimVariants *)Mem_AllocTemp(sizeof(AnimVariants), kFile, 622);
            i = 0;
            self->animVariants->count = 0;
        } else {
            i = ShaderDescriptor_FindVariant(self, key);
            if (i < self->animVariants->count && self->animVariants->rows[i].key == key)
                return;
            self->animVariants = (AnimVariants *)Mem_Realloc(self->animVariants,
                                                             sizeof(AnimVariants) +
                                                             self->animVariants->count * sizeof(AnimVariant),
                                                             kFile, 641);
            for (n = self->animVariants->count; i < n; n--)
                self->animVariants->rows[n] = self->animVariants->rows[n - 1];
        }
        self->animVariants->rows[i].key = key;
        a = (ShaderAnim *)Mem_New(sizeof(ShaderAnim), kFile, 655);
        self->animVariants->rows[i].anim = (a != NULL) ? ShaderAnim_copy(a, self->anim) : (__typeof__(ShaderAnim_copy(a, self->anim)))(a);
        self->animVariants->count++;
    }
}

/* 0x001bf050 (160 B) the animation to use for key: the shared one, unless
   the descriptor animates and keeps per-key variants (then NULL when key has
   none) */
ShaderAnim *ShaderDescriptor_FindAnim(PSXShaderDescriptor *self, u32 key)
{
    s32 i;

    if (key == 0 || self->anim == NULL || self->anim->active == 0)
        return self->anim;
    if (self->animVariants == NULL)
        return self->anim;
    i = ShaderDescriptor_FindVariant(self, key);
    if (i < self->animVariants->count && self->animVariants->rows[i].key == key)
        return self->animVariants->rows[i].anim;
    return NULL;
}

/* ========================================================= RenderPrologue */

/* 0x001bf0f0 (28 B) RenderPrologue::RenderPrologue */
PSXRenderPrologue *RenderPrologue_ctor(PSXRenderPrologue *self)
{
    self->vptr = RenderPrologue_vtable;
    self->width = 0;
    self->height = 0;
    return self;
}

/* 0x001bf110 (76 B) RenderPrologue::~RenderPrologue (vtable slot 0) */
PSXRenderPrologue *RenderPrologue_dtor(PSXRenderPrologue *self, short flag)
{
    if (self != NULL) {
        self->vptr = RenderPrologue_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001bf160 (8 B) RenderPrologue::Load (vtable slot 1): the base reads nothing */
int RenderPrologue_Load(PSXRenderPrologue *self, ParameterBlock *pb)
{
    return 1;
}

/* ========================================================= RenderEpilogue */

/* 0x001bf170 (20 B) RenderEpilogue::RenderEpilogue */
PSXRenderEpilogue *RenderEpilogue_ctor(PSXRenderEpilogue *self)
{
    self->vptr = RenderEpilogue_vtable;
    return self;
}

/* 0x001bf190 (76 B) RenderEpilogue::~RenderEpilogue (vtable slot 0) */
PSXRenderEpilogue *RenderEpilogue_dtor(PSXRenderEpilogue *self, short flag)
{
    if (self != NULL) {
        self->vptr = RenderEpilogue_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001bf1e0 (8 B) RenderEpilogue::Load (vtable slot 1): the base reads nothing */
int RenderEpilogue_Load(PSXRenderEpilogue *self, ParameterBlock *pb)
{
    return 1;
}

/* ======================================================== SurfaceMaterial */

/* 0x001bf1f0 (276 B) SurfaceMaterial::SurfaceMaterial (the pass loop is
   unrolled 8 times in the binary). The shader
   indices are unsigned in the original: two types, or MWCC shares the two
   -1 in another register */
PSXSurfaceMaterial *SurfaceMaterial_ctor(PSXSurfaceMaterial *self)
{
    s32 i;

    BaseObject_ctor(self);
    self->vptr = SurfaceMaterial_vtable;
    self->materialId = -1;
    self->passCount = 0;
    self->prologue = NULL;
    for (i = 0; i < 32; i++) {
        self->passes[i] = NULL;
        *(u32 *)&self->shaderIndex[i] = -1;
        self->animShaderIndex[i] = NULL;
    }
    self->animFrameCount = 0;
    self->epilogue = NULL;
    BIT_OF(self->flags, 0, 0) = 1;
    BIT_OF(self->flags, 0, 1) = 0;
    BIT_OF(self->flags, 0, 2) = 0;
    return self;
}

/* 0x001bf310 (280 B) SurfaceMaterial::~SurfaceMaterial (vtable slot 0): the
   descriptors are reference counted, the prologue and epilogue owned */
PSXSurfaceMaterial *SurfaceMaterial_dtor(PSXSurfaceMaterial *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = SurfaceMaterial_vtable;
        for (i = 0; i < 32; i++) {
            if (self->passes[i] != NULL)
                BASEOBJECT_RELEASE(self->passes[i]);
            if (self->animShaderIndex[i] != NULL)
                Mem_Free(self->animShaderIndex[i], kFile, 746);
        }
        if (self->prologue != NULL)
            if (self->prologue != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->prologue, vptr, 8, void (*)(PSXRenderPrologue *, short))(self->prologue, 1);
        if (self->epilogue != NULL)
            if (self->epilogue != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->epilogue, vptr, 8, void (*)(PSXRenderEpilogue *, short))(self->epilogue, 1);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001bf430 (1144 B) loads <name>.psm and registers the material in
   g_materialTable. Without the file, the material is one pass showing the
   texture <name>. Otherwise: [Prologue], [General] (TotalShaderPasses and
   flags), a ShaderPass_<n> section per pass (read by the descriptor), and
   [Epilogue]. */
int SurfaceMaterial_Load(PSXSurfaceMaterial *self, const char *name)
{
    char            path[0x110], dir[0x8c];
    char           *p;
    s32             value, pass;
    void           *mem;
    ParameterBlock *pb;

    strcpy(path, name);
    for (p = path; *p != '\0'; p++)
        *p = tolower(*p);
    self->materialId = NamedTable_FindIndex(g_materialTable, path, 1);
    p = strrchr(path, '.');                 /* inlined backwards scan */
    if (p != NULL)
        strcpy(p, ".psm");
    else
        strcat(path, ".psm");
    strcpy(self->name, path);

    pb = (ParameterBlock *)Mem_New(0x440, kFile, 794);
    if (pb != NULL)
        pb = ParameterBlock_ctor(pb);
    if (!ParameterBlock_Open(pb, path, 0)) {
        p = strrchr(path, '.');
        if (p != NULL)
            memset(p, 0, strlen(p));
        self->passCount = 1;
        mem = Mem_New(sizeof(PSXShaderDescriptor), kFile, 803);
        if (mem != NULL)
            mem = (__typeof__(mem))PSXShaderDescriptor_ctor((PSXShaderDescriptor *)mem);
        self->passes[0] = (__typeof__(self->passes[0]))mem;
        VIRTUAL_CALL(self->passes[0], vptr, 0x18, int (*)(PSXShaderDescriptor *, const char *))(
            self->passes[0], path);         /* slot 4: InitFromTexture */
    } else {
        if (ParameterBlock_SelectSection(pb, "Prologue")) {
            mem = Mem_New(sizeof(PSXRenderPrologue), kFile, 811);
            if (mem != NULL)
                mem = (__typeof__(mem))PSXRenderPrologue_ctor((PSXRenderPrologue *)mem);
            self->prologue = (__typeof__(self->prologue))mem;
            VIRTUAL_CALL(self->prologue, vptr, 0xc, int (*)(PSXRenderPrologue *, ParameterBlock *))(
                self->prologue, pb);        /* slot 1: Load */
        }
        ParameterBlock_SelectSection(pb, "General");
        ParameterBlock_GetInt(pb, "TotalShaderPasses", 0, &self->passCount);
        ParameterBlock_GetInt(pb, "EnableMultiPassCull", 1, &value);
        BIT_OF(self->flags, 0, 0) = value;
        ParameterBlock_GetInt(pb, "TexgenConcatLocalMatrix", 0, &value);
        BIT_OF(self->flags, 0, 1) = value;

        /* the passes resolve their texture names against the .psm's directory */
        strcpy(dir, path);
        p = strrchr(dir, '\\');
        if (p != NULL)
            p[1] = '\0';
        else
            dir[0] = '\0';
        for (pass = 0; pass < self->passCount; pass++) {
            mem = Mem_New(sizeof(PSXShaderDescriptor), kFile, 850);
            if (mem != NULL)
                mem = (__typeof__(mem))PSXShaderDescriptor_ctor((PSXShaderDescriptor *)mem);
            self->passes[pass] = (__typeof__(self->passes[pass]))mem;
            PSXShaderDescriptor_Load((PSXShaderDescriptor *)mem, dir, pb, self->materialId, pass,
                                     self->passCount);
        }
        if (ParameterBlock_SelectSection(pb, "Epilogue")) {
            mem = Mem_New(sizeof(PSXRenderEpilogue), kFile, 859);
            if (mem != NULL)
                mem = (__typeof__(mem))PSXRenderEpilogue_ctor((PSXRenderEpilogue *)mem);
            self->epilogue = (__typeof__(self->epilogue))mem;
            VIRTUAL_CALL(self->epilogue, vptr, 0xc, int (*)(PSXRenderEpilogue *, ParameterBlock *))(
                self->epilogue, pb);        /* slot 1: Load */
        }
    }
    g_materialTable->entries[self->materialId].object = self;
    if (pb != NULL)
        ParameterBlock_dtor(pb, 1);
    return 1;
}

/* ============================================ ShaderDescriptor animations */

AnimatedMap *ShaderDescriptor_LoadTextureAnim(PSXShaderDescriptor *self, ParameterBlock *pb,
                                              s32 layer);
PSXVertexAnimationData *ShaderDescriptor_LoadVertexAnim(PSXShaderDescriptor *self,
                                                        ParameterBlock *pb);
PSXPixelAnimationData *ShaderDescriptor_LoadPixelAnim(PSXShaderDescriptor *self,
                                                      ParameterBlock *pb);

/* 0x001bf8b0 (300 B) the descriptor's ShaderAnim, made when a texture map,
   the vertex animation or the pixel animation is present */
void ShaderDescriptor_LoadAnim(PSXShaderDescriptor *self, ParameterBlock *pb)
{
    AnimatedMap            *maps[2];
    PSXVertexAnimationData *vertexAnim;
    PSXPixelAnimationData  *pixelAnim;
    s32                     k, any = 0;
    void                   *mem;

    for (k = 0; k < self->layerCount; k++) {
        maps[k] = ShaderDescriptor_LoadTextureAnim(self, pb, k);
        if (maps[k] != NULL)
            any = 1;
    }
    for (; k < 2; k++)
        maps[k] = NULL;
    vertexAnim = ShaderDescriptor_LoadVertexAnim(self, pb);
    pixelAnim = ShaderDescriptor_LoadPixelAnim(self, pb);
    if (any || vertexAnim != NULL || pixelAnim != NULL) {
        mem = Mem_New(sizeof(ShaderAnim), kFile, 907);
        if (mem != NULL)
            mem = (__typeof__(mem))ShaderAnim_ctor((ShaderAnim *)mem, maps, vertexAnim, pixelAnim, pb);
        self->anim = (__typeof__(self->anim))mem;
    }
}

/* 0x001bf9e0 (324 B) TextureAnimation_<layer + 1> (layer 0 falls back to
   TextureAnimation): "none", "unique" (this descriptor animates on its own)
   or the name of a shared animation, registered in g_sharedAnimTable */
AnimatedMap *ShaderDescriptor_LoadTextureAnim(PSXShaderDescriptor *self, ParameterBlock *pb,
                                              s32 layer)
{
    char name[0x80], key[0x80];
    AnimatedMap *map = NULL;
    void        *mem;

    snprintf(key, 0x80, "TextureAnimation_%d", layer + 1);
    ParameterBlock_GetString(pb, key, "none", name, -1);
    if (layer == 0 && stricmp(name, "none") == 0)
        ParameterBlock_GetString(pb, "TextureAnimation", "none", name, -1);
    if (stricmp(name, "none") != 0) {
        map = (AnimatedMap *)Mem_New(sizeof(AnimatedMap), kFile, 942);
        if (map != NULL)
            map = AnimatedMap_ctor(map, pb, self, layer);
        if (stricmp(name, "unique") == 0)
            map->animated = 1;
        else
            NAMEDTABLE_LOAD(g_sharedAnimTable, name, self);
    }
    return map;
}

/* 0x001bfb30 (224 B) VertexAnimation: "none", "unique" or a shared name */
PSXVertexAnimationData *ShaderDescriptor_LoadVertexAnim(PSXShaderDescriptor *self,
                                                        ParameterBlock *pb)
{
    char                    name[0x80];
    PSXVertexAnimationData *anim = NULL;
    void                   *mem;

    ParameterBlock_GetString(pb, "VertexAnimation", "none", name, -1);
    if (stricmp(name, "none") != 0) {
        anim = (PSXVertexAnimationData *)Mem_New(sizeof(PSXVertexAnimationData), kFile, 984);
        if (anim != NULL)
            anim = PSXVertexAnimationData_ctor(anim, pb, self);
        if (stricmp(name, "unique") == 0)
            anim->active = 1;
        else
            NAMEDTABLE_LOAD(g_sharedAnimTable, name, self);
    }
    return anim;
}

/* 0x001bfc10 (224 B) PixelAnimation: "none", "unique" or a shared name */
PSXPixelAnimationData *ShaderDescriptor_LoadPixelAnim(PSXShaderDescriptor *self,
                                                      ParameterBlock *pb)
{
    char                   name[0x80];
    PSXPixelAnimationData *anim = NULL;
    void                  *mem;

    ParameterBlock_GetString(pb, "PixelAnimation", "none", name, -1);
    if (stricmp(name, "none") != 0) {
        anim = (PSXPixelAnimationData *)Mem_New(sizeof(PSXPixelAnimationData), kFile, 1026);
        if (anim != NULL)
            anim = PSXPixelAnimationData_ctor(anim, pb, self);
        if (stricmp(name, "unique") == 0)
            anim->active = 1;
        else
            NAMEDTABLE_LOAD(g_sharedAnimTable, name, self);
    }
    return anim;
}

/* ============================================ SurfaceMaterial animations */

/* 0x001bfcf0 (124 B) gives key (a drawing object) its own copy of every
   pass animation */
void SurfaceMaterial_AddAnimVariant(PSXSurfaceMaterial *self, u32 key)
{
    s32 i;

    for (i = 0; i < self->passCount; i++) {
        if (self->passes[i]->anim != NULL)
            ShaderDescriptor_AddVariant(self->passes[i], key);
    }
}

/* 0x001bfd70 (136 B) sets the update callback of the shared pass animations */
void SurfaceMaterial_SetAnimCallback(PSXSurfaceMaterial *self, ShaderAnimCallback fn, void *arg)
{
    s32 i;

    for (i = 0; i < self->passCount; i++) {
        if (self->passes[i]->anim != NULL)
            ShaderAnim_SetCallback(self->passes[i]->anim, fn, arg);
    }
}

/* 0x001bfe00 (164 B) sets the update callback of key's animation variants */
void SurfaceMaterial_SetVariantCallback(PSXSurfaceMaterial *self, ShaderAnimCallback fn,
                                        void *arg, u32 key)
{
    s32         i;
    ShaderAnim *anim;

    for (i = 0; i < self->passCount; i++) {
        if (self->passes[i]->animVariants != NULL) {
            anim = ShaderDescriptor_FindAnim(self->passes[i], key);
            if (anim != NULL)
                ShaderAnim_SetCallback(anim, fn, arg);
        }
    }
}

/* ======================================== SurfaceMaterial shader instances */

/* 0x001bfeb0 (132 B) forgets the passes' shader instances */
void SurfaceMaterial_ReleaseShaderInstances(PSXSurfaceMaterial *self)
{
    s32 i;

    for (i = 0; i < self->passCount; i++) {
        self->shaderIndex[i] = 0;
        if (self->animShaderIndex[i] != NULL)
            Mem_Free(self->animShaderIndex[i], kFile, 1120);
        self->animShaderIndex[i] = NULL;
    }
}

/* 0x001bff40 (656 B) gets a SurfaceShaderList instance for each pass. A pass
   whose layer-0 texture animates as separate images gets one instance per
   frame instead, each initialised with its frame. Each pass's instance is
   given the index of the next pass's instance, and the first and last
   instances get the prologue and epilogue. */
void SurfaceMaterial_AcquireShaderInstances(PSXSurfaceMaterial *self)
{
    s32                       pass, frame, index;
    PSXShaderDescriptor      *shared;
    ShaderAnim               *anim;
    TextureMap               *texture;
    PSXSurfaceShaderInstance *inst;

    for (pass = 0; pass < self->passCount; pass++) {
        shared = NULL;
        anim = self->passes[pass]->anim;
        if (anim != NULL && anim->layerFrame[0] != NULL && anim->active != 0) {
            BIT_OF(self->flags, 0, 2) = 1;
            texture = (TextureMap *)g_textureTable->entries[self->passes[pass]->texId[0]].object;
            if (texture->flags & TEXMAP_FRAME_IMAGES) {
                self->animFrameCount = texture->frameCount;
                self->animShaderIndex[pass] =
                    (s32 *)Mem_AllocTemp(self->animFrameCount * 4, kFile, 1148);
                for (frame = 0; frame < self->animFrameCount; frame++) {
                    index = PSXSurfaceShaderList_AddInstance(g_surfaceShaderList,
                                                             self->passes[pass], &shared);
                    self->animShaderIndex[pass][frame] = index;
                    inst = g_surfaceShaderList->instances[index];
                    INSTANCE_INIT(inst, self->passes[pass]);
                    inst->frameOverride = frame;
                    if (shared != NULL) {
                        BASEOBJECT_RELEASE(self->passes[pass]);
                        self->passes[pass] = shared;
                        BASEOBJECT_ADDREF(self->passes[pass]);
                    }
                }
            }
        } else {
            self->shaderIndex[pass] = PSXSurfaceShaderList_AddInstance(g_surfaceShaderList,
                                                                       self->passes[pass], &shared);
            if (shared != NULL) {
                BASEOBJECT_RELEASE(self->passes[pass]);
                self->passes[pass] = shared;
                BASEOBJECT_ADDREF(self->passes[pass]);
            }
        }
        if (pass > 0)
            g_surfaceShaderList->instances[self->shaderIndex[pass - 1]]->redirectLimit =
                self->shaderIndex[pass];
    }
    if (self->prologue != NULL)
        SurfaceShaderList_SetPrologue(g_surfaceShaderList, self->prologue, self->shaderIndex[0]);
    if (self->epilogue != NULL)
        SurfaceShaderList_SetEpilogue(g_surfaceShaderList, self->epilogue,
                                      self->shaderIndex[self->passCount - 1]);
}

/* 0x001c01d0 (8 B) SurfaceShaderInstance vtable slot 1 (Init): nothing in
   the base. An inline virtual, emitted in this TU. */
void SurfaceShaderInstance_Init(PSXSurfaceShaderInstance *self, PSXShaderDescriptor *desc)
{
}

/* 0x001c01e0 (96 B) the instance a pass draws with: per texture frame when
   the material has animated instances and the caller has the animation */
s32 SurfaceMaterial_GetShaderIndex(PSXSurfaceMaterial *self, s32 pass, ShaderAnim *anim)
{
    if (BIT_OF(self->flags, 0, 2) && anim != NULL)
        return self->animShaderIndex[pass][(s32)anim->layerFrame[0]->frame];
    return self->shaderIndex[pass];
}

/* 0x001c0240 (136 B) ShaderPassGroup: -1 none, -2 unique (never shares an
   instance), else the group's id in g_passGroupTable */
s16 ShaderDescriptor_ReadKey(PSXShaderDescriptor *self, ParameterBlock *pb)
{
    char name[0x80];

    ParameterBlock_GetString(pb, "ShaderPassGroup", "none", name, -1);
    if (stricmp(name, "none") == 0)
        return -1;
    if (stricmp(name, "unique") == 0)
        return -2;
    return NAMEDTABLE_LOAD(g_passGroupTable, name, NULL);
}

/* 0x001c02d0 (112 B) ClampLod (descriptor vtable slot 6) on every pass */
void SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self)
{
    s32 i;

    for (i = 0; i < self->passCount; i++)
        VIRTUAL_CALL(self->passes[i], vptr, 0x20, void (*)(PSXShaderDescriptor *))(self->passes[i]);
}

/* 0x001c0340 (56 B) texture id of a pass layer (descriptor vtable slot 7,
   GetTexId); -1 for a missing pass */
s32 SurfaceMaterial_GetTexId(PSXSurfaceMaterial *self, s32 pass, s32 layer)
{
    PSXShaderDescriptor *d = self->passes[pass];

    if (d != NULL)
        return VIRTUAL_CALL(d, vptr, 0x24, s32 (*)(PSXShaderDescriptor *, s32))(d, layer);
    return -1;
}

/* 0x001c0380 (8 B) VertexAnimationData vtable slot 1 (AllocPacket): nothing
   in the base */
void VertexAnimationData_AllocPacket(PSXVertexAnimationData *self)
{
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425360 */
static const void *SurfaceMaterial_typeinfo_bases[] = {      /* 0x00425368 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *SurfaceMaterial_typeinfo[2] = { "SurfaceMaterial", SurfaceMaterial_typeinfo_bases };     /* 0x00425378 */
static const void *RenderEpilogue_typeinfo[2] = { "RenderEpilogue", 0 };      /* 0x00425390 */
static const void *RenderPrologue_typeinfo[2] = { "RenderPrologue", 0 };      /* 0x004253a8 */
static const void *ShaderDescriptor_typeinfo_bases[] = {     /* 0x004253c8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *ShaderDescriptor_typeinfo[2] = { "ShaderDescriptor", ShaderDescriptor_typeinfo_bases };    /* 0x004253d8 */
static const void *VertexAnimationData_typeinfo[2] = { "VertexAnimationData", 0 }; /* 0x004253f8 */
s64 BaseObject_RefCount(struct BaseObject *);
void *SurfaceMaterial_vtable[] = {            /* 0x00454a50 */
    (void *)SurfaceMaterial_typeinfo, 0, (void *)SurfaceMaterial_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
void *RenderEpilogue_vtable[] = {             /* 0x00454a70 */
    (void *)RenderEpilogue_typeinfo, 0, (void *)RenderEpilogue_dtor, (void *)RenderEpilogue_Load,
};
void *RenderPrologue_vtable[] = {             /* 0x00454a80 */
    (void *)RenderPrologue_typeinfo, 0, (void *)RenderPrologue_dtor, (void *)RenderPrologue_Load,
};
void *ShaderDescriptor_vtable[] = {           /* 0x00454a90 */
    (void *)ShaderDescriptor_typeinfo, 0, (void *)ShaderDescriptor_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
void *VertexAnimationData_vtable[] = {        /* 0x00454ac0 */
    (void *)VertexAnimationData_typeinfo, 0, (void *)VertexAnimationData_dtor,
    (void *)VertexAnimationData_AllocPacket, (void *)VertexAnimationData_Update,
};
