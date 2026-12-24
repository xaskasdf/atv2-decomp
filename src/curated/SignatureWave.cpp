/* SignatureWave.cpp - curated reconstruction of the SignatureWave TU
 * (0x30a9c0-0x30b03f, no asserts): SignatureWave (vtable 0x45fa10 :
 * GameObject, 0x100 B; see curated/water.h), the base of
 * PSXSignatureWave. The class at 0x30b040 (vtable 0x45fa90) follows.
 *
 * A wave pattern: frames of heights (textures) tiled over an area of the
 * water and drifting; Tick steps the frames and the drift. Mode 3 waves
 * are off unless g_signatureWavesAll.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/water.h"
#include "curated/vtables.h"
#include "curated/v4.h"

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_signatureWavesAll = 1;                        /* 0x00408b58 */
float g_waveAmplitudeMax;                           /* 0x004b7d30 */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7cf0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7d00 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b7d10 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b7d20 (not used) */

extern float fmodf(float x, float y);                                           /* 0x003694d8 */

void SignatureWave_Init(SignatureWave *self, const Vec4 *pos, const Vec4 *v, u32 frames,
                        s32 unbounded, float sizeX, s32 mode, float sizeZ, s32 physicsType,
                        float speedX, s32 additive, float speedZ, float rotation, float tileX,
                        float tileZ, float amplitude, float rate, s32 lodK, float lodBias);

#define TEX_RELEASE(t)          PSXTEXMAP_CALL(t, 0x10, void (*)(PSXTexMap *))(t)

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0030a9c0 (508 B) a mode 0 wave raises g_waveAmplitudeMax to its
   amplitude; an off wave (mode 3) is not set up */
SignatureWave *SignatureWave_ctor(SignatureWave *volatile self, const Vec4 *pos, const Vec4 *v,
                                  u32 frames, s32 unbounded, s32 mode, s32 physicsType,
                                  s32 additive, float sizeX, float sizeZ, float speedX,
                                  float speedZ, float rotation, float tileX, float tileZ,
                                  float amplitude, float rate, s32 lodK, float lodBias)
{
    GameObject_ctor(&self->base, 1);
    self->base.vptr = SignatureWave_vtable;
    Vec4_Default(&self->pos);
    Vec4_Default(&self->halfSize);
    Vec4_Default(&self->uvScale);
    if (mode == 0 && !(amplitude <= g_waveAmplitudeMax))
        g_waveAmplitudeMax = amplitude;
    self->blend = 0.0f;
    self->frame1 = 0;
    self->frame0 = 0;
    self->time = 0.0f;
    self->textures = NULL;
    self->mode = mode;
    if (!g_signatureWavesAll && mode == 3)
        return self;
    self->res = 1;
    self->colStride = 1;
    self->rowStride = 0;
    SignatureWave_Init(self, pos, v, frames, unbounded, sizeX, mode, sizeZ, physicsType, speedX,
                       additive, speedZ, rotation, tileX, tileZ, amplitude, rate, lodK, lodBias);
    return self;
}

/* 0x0030abc0 (212 B) vtable slot 0: the frames released */
SignatureWave *SignatureWave_dtor(SignatureWave *self, short flag)
{
    u32 i;

    if (self != NULL) {
        self->base.vptr = SignatureWave_vtable;
        if (self->textures != NULL) {
            for (i = 0; i < self->frames; i++) {
                if (self->textures[i] != NULL)
                    TEX_RELEASE(self->textures[i]);
            }
            Mem_FreeUntagged(self->textures);
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0030aca0 (12 B) (Water.cpp: 1 over the waves of its mode, and of
   another count) */
void SignatureWave_SetWeights(SignatureWave *self, float weight, float weight2)
{
    self->weight = weight;
    self->weight2 = weight2;
}

/* 0x0030acb0 (340 B) the wave's parameters (rotation is not used) */
void SignatureWave_Init(SignatureWave *self, const Vec4 *pos, const Vec4 *v, u32 frames,
                        s32 unbounded, float sizeX, s32 mode, float sizeZ, s32 physicsType,
                        float speedX, s32 additive, float speedZ, float rotation, float tileX,
                        float tileZ, float amplitude, float rate, s32 lodK, float lodBias)
{
    (void)rotation;
    self->pos = *pos;
    self->halfSize = *v;
    self->frames = frames;
    self->sizeX = sizeX;
    self->sizeZ = sizeZ;
    self->scaleX = 1.0f / sizeX;
    self->scaleZ = 1.0f / sizeZ;
    self->scrollX = 0.0f;
    self->scrollZ = 0.0f;
    self->originX = 0.0f;
    self->originZ = 0.0f;
    self->speedX = speedX * sizeX / (float)self->res;
    self->speedZ = speedZ * sizeZ / (float)self->res;
    self->tileX = tileX;
    self->tileZ = tileZ;
    self->unbounded = unbounded;
    self->mode = mode;
    self->uvScale.x = 256.0f / self->sizeX;
    self->uvScale.y = -256.0f / self->sizeZ;
    self->uvScale.w = 1.0f;
    self->uvScale.z = 1.0f;
    self->bounded = self->unbounded ? 0 : 1;
    self->physicsType = physicsType;
    self->frame0 = 0;
    self->frame1 = 0;
    self->rate = rate;
    self->additive = additive;
    self->lodK = lodK;
    self->lodBias = lodBias;
    self->amplitude = amplitude;
}

/* the LOD range of a frame kept at 10 (inlined twice) */
static inline void SignatureWave_FixLod(PSXTexMap *t)
{
    if (!(10.0f <= t->lodMin))
        t->lodMin = 10.0f;
    if (10.0f < t->lodMax || !(t->lodMax <= t->lodMin))
        t->lodMax = 10.0f;
}

/* 0x0030ae10 (240 B) vtable slot 14 (PrepareGeom): the two frames shown
   drawn at LOD 10. 1 */
int SignatureWave_PrepareGeom(SignatureWave *self)
{
    if (self->textures != NULL) {
        SignatureWave_FixLod(self->textures[self->frame0]);    /* inlined */
        SignatureWave_FixLod(self->textures[self->frame1]);    /* inlined */
    }
    return 1;
}

/* 0x0030af00 (312 B) dt on: the frames (at rate a second, blended) and
   the drift (wrapped within the size). 1 */
int SignatureWave_Tick(SignatureWave *self, float dt)
{
    float f;
    s32   n;

    if (!g_signatureWavesAll && self->mode == 3)
        return 1;
    self->time += dt;
    if (self->rate != 0.0f)
        {
        f = self->time * self->rate;
        n = (s32)f;
        self->blend = 1.0f - (f - (float)n);
        self->frame0 = (u32)n % self->frames;
        self->frame1 = self->frame0 + 1;
        if (!(self->frame1 < self->frames))
            self->frame1 = 0;
    }
    else
        {
        self->frame0 = 0;
        self->frame1 = 0;
        self->blend = 1.0f;
    }
    self->scrollX += self->speedX * dt;
    self->scrollX = fmodf(self->scrollX, self->sizeX);
    self->scrollZ += self->speedZ * dt;
    self->scrollZ = fmodf(self->scrollZ, self->sizeZ);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043d3d0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043d3e8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043d3f8 */
static const void *SignatureWave_typeinfo_bases[] = {        /* 0x0043d400 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SignatureWave_typeinfo[2] = { "SignatureWave", SignatureWave_typeinfo_bases };       /* 0x0043d418 */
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
void *SignatureWave_vtable[] = {              /* 0x0045fa10 */
    (void *)SignatureWave_typeinfo, 0, (void *)SignatureWave_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)SignatureWave_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
