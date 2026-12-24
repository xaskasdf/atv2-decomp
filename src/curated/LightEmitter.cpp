/* LightEmitter.cpp - curated reconstruction of TU "LightEmitter.cpp"
 * (0x137c80-0x13b61f, asserts at 0x41ea00): LightEmitter (typeinfo
 * 0x41eae0), a light placed in the search tree by its reach, and
 * LightManager (typeinfo 0x41ea98), the singleton g_lightManager that
 * holds them with an ambient colour and a sun colour per search node,
 * gathers the three lights that reach a point most (LightManager_Gather,
 * VU1 light matrices: the directions as columns, the colours scaled by
 * the attenuation, the ambient last) and shades vertex normals with the
 * sun (the particles'). See curated/light.h. Light.cpp's ContainerList
 * copies end before it; Lzw.cpp follows at 0x13b620.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/vu0.h"
#include "curated/light.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_*, g_renderer, Camera */
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* Stand-in: the original TU had, before the functions below, one the linker
   dropped as unused, and which is not known. All that is left of it is that it
   made a runtime call with two integer arguments (a double or 64-bit
   operation): the compiler never clears its mask of runtime-call argument
   registers, so every later runtime call of the TU lists $a0 and $a1 and no
   temporary is put there. Unused: its own section, which the linker drops
   again. */
static double Stripped_RuntimeCall(double a, double b)
{
    return a * b;
}

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

/* LightFlare (LightFlare.cpp, 0xa0 B): what is set here */
struct LightFlare {
    u8          pad00[0x40];
    Vec4        pos;                /* +0x40 */
    u8          pad50[0x50];
};

extern void  LightFlare_SetColor(struct LightFlare *self, const u32 *argb);     /* 0x001c68c0 */
extern QuadTree *QuadTree_ctor(QuadTree *self, float minX, float minY, float minZ, float maxX,
                               float maxY, float maxZ, float minCell);          /* 0x00161850 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern float PolyCos(float x);                                                  /* 0x001ab0e0 */
extern float PolyTan(float x);                                                  /* 0x001ab2a0 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */

#define LIGHTEMITTER_VTABLE     (LightEmitter_vtable)
#define LIGHTMANAGER_VTABLE     (LightManager_vtable)
#define GO_SLOT_DTOR            0x08    /* 0 (short flag) */
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define CAM_POS(c)              ((Vec4 *)((u8 *)(c) + 0x180))   /* the Camera's */
#define LIGHT_FLT_MAX           3.4028235e38f
#define DEG_TO_RAD              0.01745329f
#define LIGHT_GREY              50.0f   /* Init's ambient */
#define LIGHT_AMBIENT_W         64.0f
#define LIGHT_FULL              128.0f  /* the colour that lights fully */
#define LIGHT_GATHER_ALL        5       /* fewer lights: all of them taken */
#define LIGHT_ANIM_STEPS        33.0f
#define VCOMP(v, i)             ((&(v).x)[i])

LightManager *g_lightManager;                   /* 0x0047d700 */

/* the vector header's origin and axes (static initializer 0x44caa0) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x0047d6c0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x0047d6d0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x0047d6e0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x0047d6f0 */
/* the attenuation that falls fastest (Gather's limit; same initializer) */
static V4 s_fullAttenuation(1.0f, 1.0f, 1.0f, 1.0f);          /* 0x0041ea20 */
/* the type id of "LightEmitter" (looked up by the first ctor) */
static u8 s_typeId = 0xff;                      /* gp-0x7fe8 */

float LightManager_SpotFactor(LightManager *self, const Vec4 *toLight, LightEmitter *light,
                              float att);
void  LightManager_BlendNodes(LightManager *self, SearchPlacement *placement, const Vec4 *pos,
                              Vec4 *ambient, Vec4 *sun, float radius);
void  LightManager_ClampNegative(LightManager *self, Vec4 *colors, Vec4 *sun);
void  LightManager_GatherAll(LightManager *self, s32 node, const Vec4 *pos, Vec4 *dirs,
                             Vec4 *colors, Vec4 *colors2);
s32   LightCache_Find(LightCache *self, SearchPlacement *key);
s32   LightCache_Oldest(LightCache *self);
int   LightCache_Lookup(LightCache *self, SearchPlacement *key, Vec4 *dirs, Vec4 *colors,
                        Vec4 *colors2);
int   LightCache_Store(LightCache *self, SearchPlacement *key, const Vec4 *dirs,
                       const Vec4 *colors, const Vec4 *colors2);

/* the VU0 vector helpers (inlined) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

/* xyz scaled to unit length, w kept (vrsqrt) */
static inline void Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float k = 1.0f / SQRTF(Dot3(v, v));

    v->x = v->x * k;
    v->y = v->y * k;
    v->z = v->z * k;
#endif
}

static inline void Normalize3To(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = 1.0f / SQRTF(Dot3(v, v));

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a x b, w 0 (vopmula/vopmsub) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
    out->w = 0.0f;
#endif
}

/* ============================== LightEmitter */

/* 0x00137c80 (16 B) (an inline emitted here) */
void LightGlow_SetColor(LightGlow *self, u32 rgb)
{
    self->rgb = rgb & 0xffffff;
}

/* 0x00137c90 (12 B) (an inline emitted here) */
void LightGlow_SetPosition(LightGlow *self, const Vec4 *p)
{
    self->pos = *p;
}

/* 0x00137ca0 (588 B) (built without optimization) a grey light shining
   along +x, reaching everywhere */
LightEmitter *LightEmitter_ctor(LightEmitter *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->search.field_0 = 0;
    self->search.field_2 = 0xff;
    BIT_OF(self->search.flags, 0, 0) = 0;
    BIT_OF(self->search.flags, 0, 1) = 0;
    BIT_OF(self->search.flags, 0, 2) = 0;
    self->base.vptr = LIGHTEMITTER_VTABLE;
    VU0_SET_DEFAULT(&self->position);   /* (vf0) */
    VU0_SET_DEFAULT(&self->direction);
    self->type = LIGHT_TYPE_0;
    self->glow = NULL;
    self->flare = NULL;
    self->anim = NULL;
    self->desc.type = LIGHTDESC_DIRECTED;
    self->desc.diffuse[0] = 128.0f;
    self->desc.diffuse[1] = 128.0f;
    self->desc.diffuse[2] = 128.0f;
    self->desc.diffuse[3] = 0.0f;
    self->desc.specular[0] = 128.0f;
    self->desc.specular[1] = 128.0f;
    self->desc.specular[2] = 128.0f;
    self->desc.specular[3] = 0.0f;
    self->desc.ambient[0] = 128.0f;
    self->desc.ambient[1] = 128.0f;
    self->desc.ambient[2] = 128.0f;
    self->desc.ambient[3] = 0.0f;
    self->desc.position[0] = 0.0f;
    self->desc.position[1] = 0.0f;
    self->desc.position[2] = 0.0f;
    self->desc.direction[0] = 1.0f;
    self->desc.direction[1] = 0.0f;
    self->desc.direction[2] = 0.0f;
    self->desc.range = SQRTF(LIGHT_FLT_MAX);
    self->desc.falloff = 1.0f;
    self->desc.attenuation[0] = 1.0f;
    self->desc.attenuation[1] = 0.0f;
    self->desc.attenuation[2] = 0.0f;
    self->desc.phi = 1.5707964f;                /* pi / 2 */
    { LightEmitter * s_ = self; s_->desc.theta = s_->desc.phi / 2.0f; }
    self->luminance = -1.0f;
    self->id = -1;
    self->position = s_origin;
    self->placement = NULL;
    self->space = NULL;
    if (s_typeId == 0xff)
        s_typeId = TypeRegistry_GetId(g_typeRegistry, "LightEmitter");
    self->search.field_2 = s_typeId;
    return self;
}

/* 0x00137ef0 (164 B) vtable slot 0: out of the manager and the search tree */
LightEmitter *LightEmitter_dtor(LightEmitter *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = LIGHTEMITTER_VTABLE;
        if (g_lightManager != NULL)
            LightManager_Remove(g_lightManager, self);
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        if (self->anim != NULL)
            Mem_Delete(self->anim);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00137fa0 (176 B) the colour as 0xAARRGGBB (the ambient one for an
   ambient light) */
u32 LightEmitter_GetColor32(LightEmitter *self)
{
    if (self->type == LIGHT_TYPE_AMBIENT)
        return (s32)self->desc.ambient[3] << 24 | (s32)self->desc.ambient[0] << 16 |
               (s32)self->desc.ambient[1] << 8 | (s32)self->desc.ambient[2];
    return (s32)self->desc.diffuse[3] << 24 | (s32)self->desc.diffuse[0] << 16 |
           (s32)self->desc.diffuse[1] << 8 | (s32)self->desc.diffuse[2];
}

/* 0x00138050 (48 B) the flare drawn at the light, once */
void LightEmitter_SetFlare(LightEmitter *self, struct LightFlare *flare)
{
    if (self->flare == NULL) {
        self->flare = flare;
        GameObject_AddChild(&self->base, (GameObject *)self->flare, 0);
    }
}

/* 0x00138080 (148 B) blinking: mask's 33 steps a period, blend of the
   current colour kept a tick */
void LightEmitter_SetAnim(LightEmitter *self, u32 mask, float period, float blend)
{
    if (self->anim == NULL)
        self->anim = (LightAnim *)Mem_New(sizeof(LightAnim), __FILE__, 0x71);
    self->anim->mask = mask;
    self->anim->period = period;
    self->anim->blend = blend;
    self->anim->time = 0.0f;
    self->anim->color = LightEmitter_GetColor32(self);
}

typedef struct LightRGBA { float v[4]; } LightRGBA;

/* 0x00138120 (588 B) the colour (128 full): an ambient light's ambient
   one, another's diffuse and specular; passed on to the glow and the
   flare */
void LightEmitter_SetColor(LightEmitter *self, const float *rgba)
{
    LightRGBA c;
    u32 argb;

    c = *(const LightRGBA *)rgba;
    if (self->type == LIGHT_TYPE_AMBIENT) {
        self->desc.ambient[0] = c.v[0];
        self->desc.ambient[1] = c.v[1];
        self->desc.ambient[2] = c.v[2];
        self->desc.ambient[3] = c.v[3];
        self->desc.diffuse[0] = 0.0f;
        self->desc.diffuse[1] = 0.0f;
        self->desc.diffuse[2] = 0.0f;
        self->desc.diffuse[3] = 0.0f;
        self->desc.specular[0] = 0.0f;
        self->desc.specular[1] = 0.0f;
        self->desc.specular[2] = 0.0f;
        self->desc.specular[3] = 0.0f;
    } else {
        self->desc.diffuse[0] = c.v[0];
        self->desc.diffuse[1] = c.v[1];
        self->desc.diffuse[2] = c.v[2];
        self->desc.diffuse[3] = c.v[3];
        self->desc.specular[0] = c.v[0];
        self->desc.specular[1] = c.v[1];
        self->desc.specular[2] = c.v[2];
        self->desc.specular[3] = c.v[3];
        self->desc.ambient[0] = 0.0f;
        self->desc.ambient[1] = 0.0f;
        self->desc.ambient[2] = 0.0f;
        self->desc.ambient[3] = 0.0f;
    }
    if (self->glow != NULL)
        LightGlow_SetColor(self->glow, (s64)(255.0f * c.v[0]) << 16 | 0xff000000 | (s64)(255.0f * c.v[1]) << 8 | (s64)(255.0f * c.v[2]));
    if (self->flare != NULL) {
        argb = (s64)(255.0f * (c.v[3] * (1.0f / 255.0f))) << 24 | (s64)(255.0f * ((float)c.v[0] * (1.0f / 255.0f))) << 16 | (s64)(255.0f * ((float)c.v[1] * (1.0f / 255.0f))) << 8 | (s64)(255.0f * ((float)c.v[2] * (1.0f / 255.0f)));
        LightFlare_SetColor(self->flare, &argb);
    }
    if (g_lightManager != NULL)
        LightManager_Dirty(g_lightManager);
    self->luminance = LightEmitter_Luminance(self);
}

/* 0x00138370 (68 B) of the diffuse colour */
float LightEmitter_Luminance(LightEmitter *self)
{
    return 0.114f * self->desc.diffuse[2] + 0.587f * self->desc.diffuse[1] +
           0.299f * self->desc.diffuse[0];
}

/* 0x001383c0 (168 B) 0 or beyond sqrt(FLT_MAX): everywhere */
void LightEmitter_SetRange(LightEmitter *self, float range)
{
    if (range == 0.0f || !(range <= SQRTF(LIGHT_FLT_MAX)))
        range = SQRTF(LIGHT_FLT_MAX);
    if (range == self->desc.range)
        return;
    self->desc.range = range;
    if (g_lightManager != NULL)
        LightManager_Dirty(g_lightManager);
}

/* 0x00138470 (256 B) moved: its placement, glow and flare too */
void LightEmitter_SetPosition(LightEmitter *self, const Vec4 *p)
{
    u8 changed = p->x != self->position.x || p->y != self->position.y || p->z != self->position.z;

    if (changed != 0) {
        self->position = *p;
        LightEmitter_UpdatePlacement(self);
        self->desc.position[0] = self->position.x;
        self->desc.position[1] = self->position.y;
        self->desc.position[2] = self->position.z;
        if (self->glow != NULL)
            LightGlow_SetPosition(self->glow, &self->position);
        if (self->flare != NULL)
            self->flare->pos = *p;
        if (g_lightManager != NULL)
            LightManager_Dirty(g_lightManager);
    }
}

/* 0x00138570 (216 B) turned (normalized, w kept) */
void LightEmitter_SetDirection(LightEmitter *self, const Vec4 *d)
{
    u8 changed = d->x != self->direction.x || d->y != self->direction.y || d->z != self->direction.z;

    if (changed) {
        Normalize3To(&self->direction, d);
        self->desc.direction[0] = self->direction.x;
        self->desc.direction[1] = self->direction.y;
        self->desc.direction[2] = self->direction.z;
        if (g_lightManager != NULL)
            LightManager_Dirty(g_lightManager);
    }
}

/* 0x00138650 (36 B) a spot light's cones, degrees */
void LightEmitter_SetCone(LightEmitter *self, float innerDeg, float outerDeg)
{
    self->desc.theta = innerDeg * DEG_TO_RAD;
    self->desc.phi = outerDeg * DEG_TO_RAD;
}

/* 0x00138680 (552 B) a light of type with half the colour rgba; its
   range from the attenuation (where it falls to a half) or given. The
   seventh to ninth arguments are not read. The empty test of the last
   two types stands for a compiled-out check, not known which: its empty
   block is what keeps the return's move out of the first branch's slot. */
LightEmitter *LightEmitter_Setup(LightEmitter *self, s32 type, const float *rgba, const Vec4 *pos,
                                 const Vec4 *dir, const float *attenuation, s32 unused6,
                                 s32 unused7, void *unused8, s32 id, float range)
{
    LightRGBA c;
    float s;

    { LightRGBA *c_ = &c; *c_ = *(const LightRGBA *)rgba; }
    GameObject_Self(&self->base);               /* (result not used) */
    self->type = type;
    self->id = id;
    c.v[0] = c.v[0] / 2.0f;
    c.v[1] = c.v[1] / 2.0f;
    c.v[2] = c.v[2] / 2.0f;
    c.v[3] = c.v[3] / 2.0f;
    LightEmitter_SetColor(self, c.v);
    if (pos != NULL)
        LightEmitter_SetPosition(self, pos);
    if (dir != NULL)
        LightEmitter_SetDirection(self, dir);
    if (attenuation != NULL) {
        self->desc.attenuation[0] = attenuation[0];
        self->desc.attenuation[1] = attenuation[1];
        self->desc.attenuation[2] = attenuation[2];
        if (self->desc.attenuation[2] != 0.0f) {
            /* c + l d + q d^2 = 2 */
            s = SQRTF(self->desc.attenuation[1] * self->desc.attenuation[1] -
                      4.0f * self->desc.attenuation[2] * (self->desc.attenuation[0] - 2.0f));
            LightEmitter_SetRange(self, (-self->desc.attenuation[1] + s) /
                                        (2.0f * self->desc.attenuation[2]));
        } else {
            /* c + l d = 2 */
            LightEmitter_SetRange(self, (2.0f - self->desc.attenuation[0]) /
                                        self->desc.attenuation[1]);
        }
    } else {
        LightEmitter_SetRange(self, range);
        self->desc.attenuation[0] = 1.0f;
        self->desc.attenuation[1] = 0.0f;
        self->desc.attenuation[2] = 0.0f;
    }
    {
        s32 pt = LIGHTDESC_POINT;

        switch (type) {
        case LIGHT_TYPE_DIRECTIONAL:
            self->desc.type = LIGHTDESC_DIRECTED;
            break;
        case LIGHT_TYPE_POINT:
            self->desc.type = pt;
            break;
        case LIGHT_TYPE_AMBIENT:
        case LIGHT_TYPE_0:
            if (self == NULL)
                break;
            break;
        }
    }
    return self;
}

/* 0x001388b0 (304 B) into space's search tree by its reach: a box of
   the range around the position, or half that pushed half the range
   along the direction */
void LightEmitter_Place(LightEmitter *self, void *space, s32 mode)
{
    Vec4 half, center;
    float h;
    void *mem;

    VU0_SET_DEFAULT(&half);   /* (vf0) */
    center = self->position;
    h = 0.5f * self->desc.range;
    if (self->desc.type == LIGHTDESC_DIRECTED) {
        center.x = center.x + self->desc.direction[0] * h;
        center.y = center.y + self->desc.direction[1] * h;
        center.z = center.z + self->desc.direction[2] * h;
        {
            Vec4 t_;
            VEC4_SET(&t_, h, h, h, 1.0f);
            half = t_;
        }
    } else {
        {
            Vec4 t_;
            VEC4_SET(&t_, self->desc.range, self->desc.range, self->desc.range, 1.0f);
            half = t_;
        }
    }
    mem = Mem_New(sizeof(SearchPlacement), __FILE__, 0x16d);
    if (mem != NULL)
        mem = (__typeof__(mem))SearchPlacement_ctor((SearchPlacement *)mem);
    self->placement = (__typeof__(self->placement))mem;
    self->space = space;
    Search_Insert(self->placement, UPCAST(SearchableObject, 0x30, self), space, mode, &center,
                  &half, self->desc.range);
}

/* 0x001389e0 (68 B) */
void LightEmitter_UpdatePlacement(LightEmitter *self)
{
    if (self->placement != NULL) {
        Search_Update(self->placement, (SearchableObject *)Base_Of(self, OFFSET_OF(LightEmitter, search)), &self->position,
                      &s_origin, self->desc.range);
    }
}

/* 0x00138a30 (80 B) out of the search tree */
void LightEmitter_Unplace(LightEmitter *self)
{
    if (self->placement != NULL) {
        Search_Remove(self->placement, (SearchableObject *)Base_Of(self, OFFSET_OF(LightEmitter, search)));
        SearchPlacement_dtor(self->placement, 1);
        self->placement = NULL;
    }
}

/* a and b at the same point: the chain evaluated as a bool (an inline operator==) */
static inline bool Vec3_Eq(const Vec4 &a, const Vec4 &b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

/* v.xyz scaled by s (inlined) */
static inline void Scale3(Vec4 *v, float s)
{
    float x = v->x * s, y = v->y * s, z = v->z * s;

    v->x = x;
    v->y = y;
    v->z = z;
}

/* the cone drawing, compiled out of the shipped build (inlined) */
static inline void LightEmitter_DrawDebug(LightEmitter *self)
{
    (void)self;
}

/* a line of the cone, compiled out of the shipped build (inlined) */
static inline void LightEmitter_DrawLine(const Vec4 *from, const Vec4 &to)
{
    (void)from;
    (void)&to;
}

/* a point of the cone, compiled out of the shipped build (inlined) */
static inline void LightEmitter_DrawPoint(const Vec4 &p)
{
    (void)&p;
}

/* 0x00138a80 (1972 B) vtable slot 12: the blink stepped, the colour
   blended toward its step's (the original one or black); with the cone
   display on (never: the flag stays 0) a spot light's cone worked out (its
   drawing compiled out) */
int LightEmitter_Tick(LightEmitter *self, float dt)
{
    LightAnim *anim = self->anim;
    float rgba[4], dist, r;
    Vec4 d, tip, side, a, toCam;
    u32 cur, target;
    s32 step;

    if (anim != NULL && anim->mask != (u32)-1) {
        anim->time = anim->time + dt;
        while (!(self->anim->time <= self->anim->period))
            self->anim->time -= self->anim->period;
        step = (s32)(LIGHT_ANIM_STEPS * self->anim->time / self->anim->period);
        cur = LightEmitter_GetColor32(self);
        target = ((self->anim->mask >> step) & 1) ? self->anim->color : 0;
        rgba[0] = self->anim->blend * (float)((cur >> 16) & 0xff) +
                  (1.0f - self->anim->blend) * (float)((target >> 16) & 0xff);
        rgba[1] = self->anim->blend * (float)((cur >> 8) & 0xff) +
                  (1.0f - self->anim->blend) * (float)((target >> 8) & 0xff);
        rgba[2] = self->anim->blend * (float)(cur & 0xff) +
                  (1.0f - self->anim->blend) * (float)(target & 0xff);
        rgba[3] = self->anim->blend * (float)((cur >> 24) & 0xff) +
                  (1.0f - self->anim->blend) * (float)((target >> 24) & 0xff);
        LightEmitter_SetColor(self, rgba);
    }
    static s32 s_showCones = 0;                         /* 0x0047d708, guarded */
    if (s_showCones != 0) {
        VEC4_SET(&toCam, CAM_POS(g_renderer->camera)->x - self->position.x, CAM_POS(g_renderer->camera)->y - self->position.y, CAM_POS(g_renderer->camera)->z - self->position.z, 1.0f);
        dist = SQRTF(Dot3(&toCam, &toCam));
        static float s_showDistance = 100.0f;           /* 0x0047d710, guarded */

        if (dist < s_showDistance)
            LightEmitter_DrawDebug(self);
        if (self->type == LIGHT_TYPE_POINT) {
        } else {
            if (self->type == LIGHT_TYPE_SPOT) {
                r = self->desc.range * PolyTan(0.5f * self->desc.phi);
                VEC4_SET(&d, self->desc.direction[0], self->desc.direction[1], self->desc.direction[2], 1.0f);
                Normalize3(&d);
                Scale3(&d, self->desc.range);
                tip = Vec4Sum(self->position, d);
                /* the rim's ends across x */
                VU0_SET_DEFAULT(&side);
                Cross3(&side, &d, &s_axisX);
                bool same0 = Vec3_Eq(side, s_origin);

                if (same0)
                    Cross3(&side, &d, &s_axisY);
                Normalize3(&side);
                side.x = side.x * r;
                side.y = side.y * r;
                side.z = side.z * r;
                LightEmitter_DrawPoint(Vec4Sum(tip, side));
                a = Vec4Diff(tip, side);
                /* and across z */
                Cross3(&side, &d, &s_axisZ);
                bool same1 = Vec3_Eq(side, s_origin);

                if (same1)
                    Cross3(&side, &d, &s_axisY);
                Normalize3(&side);
                side.x = side.x * r;
                side.y = side.y * r;
                side.z = side.z * r;
                LightEmitter_DrawPoint(Vec4Sum(tip, side));
                a = Vec4Diff(tip, side);
            }
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* ============================== LightManager */

/* 0x00139240 (176 B) the singleton */
LightManager *LightManager_ctor(LightManager *self)
{
    GameObject_ctor(&self->base, 1);
    self->base.vptr = LIGHTMANAGER_VTABLE;
    VU0_SET_DEFAULT(&self->sunColor);   /* (vf0) */
    g_lightManager = self;
    self->sunColor = s_origin;
    self->sun = NULL;
    self->sunLit = NULL;
    self->ambients = NULL;
    self->baseAmbients = NULL;
    self->sunColors = NULL;
    self->serial = 0;
    self->lists = NULL;
    self->nodes = NULL;
    self->nodeCount = 0;
    self->lightCount = 0;
    self->lightCapacity = 0;
    self->lights = NULL;
    self->hasLocal = 0;
    self->cache = NULL;
    self->field_ac = -1;
    self->trees = NULL;
    /* (again) */
    self->lists = NULL;
    self->nodes = NULL;
    self->ambients = NULL;
    self->baseAmbients = NULL;
    self->sunColors = NULL;
    self->sunLit = NULL;
    return self;
}

/* 0x001392f0 (304 B) vtable slot 0 */
LightManager *LightManager_dtor(LightManager *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = LIGHTMANAGER_VTABLE;
        if (self->lights != NULL) {
            Mem_Free(self->lights, __FILE__, 0x208);
            self->lights = NULL;
        }
        if (self->ambients != NULL) {
            if (self->ambients != NULL)
                Mem_FreeUntagged((u8 *)self->ambients - 0x10);     /* (delete[]) */
            self->ambients = NULL;
        }
        if (self->baseAmbients != NULL) {
            if (self->baseAmbients != NULL)
                Mem_FreeUntagged((u8 *)self->baseAmbients - 0x10);
            self->baseAmbients = NULL;
        }
        if (self->sunColors != NULL) {
            if (self->sunColors != NULL)
                Mem_FreeUntagged((u8 *)self->sunColors - 0x10);
            self->sunColors = NULL;
        }
        if (self->cache != NULL) {
            if (self->cache != NULL)
                VIRTUAL_CALL(&(self->cache)->base, vptr, GO_SLOT_DTOR, void (*)(GameObject *, short))(
                    &self->cache->base, 1);
            self->cache = NULL;
        }
        if (self->sunLit != NULL) {
            Mem_FreeUntagged(self->sunLit);
            self->sunLit = NULL;
        }
        LightManager_Clear(self);
        g_lightManager = NULL;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00139420 (432 B) the search nodes and their methods released, the
   per-node arrays freed */
void LightManager_Clear(LightManager *self)
{
    s32 i;

    if (self->nodes != NULL) {
        for (i = 0; i < self->nodeCount; i++)
            VIRTUAL_CALL(&(self->nodes[i])->base, vptr, GO_SLOT_RELEASE, s32 (*)(GameObject *))(
                &self->nodes[i]->base);
        Mem_FreeUntagged(self->nodes);
        self->nodes = NULL;
    }
    if (self->lists != NULL) {
        for (i = 0; i < self->nodeCount; i++)
            VIRTUAL_CALL(self->lists[i], base.vptr, GO_SLOT_RELEASE, s32 (*)(SearchList *))(
                self->lists[i]);
        Mem_FreeUntagged(self->lists);
        self->lists = NULL;
    }
    if (self->trees != NULL) {
        for (i = 0; i < self->nodeCount; i++)
            VIRTUAL_CALL(self->trees[i], vptr, GO_SLOT_RELEASE, s32 (*)(QuadTree *))(self->trees[i]);
        Mem_FreeUntagged(self->trees);
        self->trees = NULL;
    }
    self->nodeCount = 0;
    if (self->ambients != NULL) {
        if (self->ambients != NULL)
            Mem_FreeUntagged((u8 *)self->ambients - 0x10);     /* (delete[]) */
        self->ambients = NULL;
    }
    if (self->baseAmbients != NULL) {
        if (self->baseAmbients != NULL)
            Mem_FreeUntagged((u8 *)self->baseAmbients - 0x10);
        self->baseAmbients = NULL;
    }
    if (self->sunColors != NULL) {
        if (self->sunColors != NULL)
            Mem_FreeUntagged((u8 *)self->sunColors - 0x10);
        self->sunColors = NULL;
    }
    if (self->sunLit != NULL) {
        Mem_FreeUntagged(self->sunLit);
        self->sunLit = NULL;
    }
}

/* 0x001395d0 (8 B) vtable slot 10 */
LightManager *LightManager_Self(LightManager *self)
{
    return self;
}

/* 0x001395e0 (8 B) vtable slot 23 */
int LightManager_KeyDown(LightManager *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x001395f0 (8 B) vtable slot 12 */
int LightManager_Tick(LightManager *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* the vector's quadword read through its address in a register (lq; the copies stay C) */
#ifdef __MWERKS__
#define LM_LOADQ(q, src) __asm__("lq %0, 0(%1)" : "=r"(q) : "r"(src))
#else
#define LM_LOADQ(q, src) ((q) = *(const LM_Q *)(src))
#endif
typedef unsigned int LM_Q __attribute__((mode(TI)));

/* (inlined) */
static inline LM_Q LM_Load(const Vec4 *v)
{
    LM_Q q;

    LM_LOADQ(q, v);
    return q;
}

/* *d = *s through d's own pointer, d back: chained, the second copy reuses the quadword just stored
   (paddub) instead of loading it again (inlined) */
static inline Vec4 *LM_Set(Vec4 *d, const Vec4 *s)
{
    VEC4_COPY_CTOR(d, s);
    return d;
}

/* 0x00139600 (872 B) count search nodes, each with a quadtree over the
   bounds or a plain list for its lights, and a grey ambient */
void LightManager_Init(LightManager *self, s32 count, int useTrees, float minX, float minY,
                       float minZ, float maxX, float maxY, float maxZ, float minCell)
{
    Vec4 grey;
    void *mem;
    s32 i;
    u32 tableSize;

    grey.x = grey.y = grey.z = LIGHT_GREY;
    grey.w = LIGHT_AMBIENT_W;
    *(LM_Q *)&self->ambient = *(LM_Q *)&self->baseAmbient = LM_Load(&grey);
    LightManager_Clear(self);
    self->nodeCount = count;
    tableSize = count * 4;
    self->nodes = (SearchNode **)Mem_Alloc(tableSize, __FILE__, 0x30d);
    self->ambients = (Vec4 *)__construct_new_array(
        Mem_Alloc(count * sizeof(Vec4) + 0x10, __FILE__, 0x30e), NULL, NULL, sizeof(Vec4), count);
    self->baseAmbients = (Vec4 *)__construct_new_array(
        Mem_Alloc(count * sizeof(Vec4) + 0x10, __FILE__, 0x30f), NULL, NULL, sizeof(Vec4), count);
    self->sunColors = (Vec4 *)__construct_new_array(
        Mem_Alloc(count * sizeof(Vec4) + 0x10, __FILE__, 0x310), NULL, NULL, sizeof(Vec4), count);
    self->sunLit = (s32 *)Mem_Alloc(tableSize, __FILE__, 0x311);
    if (useTrees)
        self->trees = (QuadTree **)Mem_Alloc(tableSize, __FILE__, 0x314);
    else
        self->lists = (SearchList **)Mem_Alloc(tableSize, __FILE__, 0x317);
    for (i = 0; i < count; i++) {
        mem = Mem_New(sizeof(SearchNode), __FILE__, 0x31c);
        if (mem != NULL)
            mem = (__typeof__(mem))SearchNode_ctor((SearchNode *)mem, 1);
        self->nodes[i] = (__typeof__(self->nodes[i]))mem;
        if (useTrees) {
            mem = Mem_New(sizeof(QuadTree), __FILE__, 0x31f);
            if (mem != NULL)
                mem = (__typeof__(mem))QuadTree_ctor((QuadTree *)mem, minX, minY, minZ, maxX, maxY, maxZ, minCell);
            self->trees[i] = (__typeof__(self->trees[i]))mem;
            SearchNode_SetMethod1(self->nodes[i], (SearchMethod *)self->trees[i]);
            SearchNode_SetMethod2(self->nodes[i], (SearchMethod *)self->trees[i]);
        } else {
            mem = Mem_New(sizeof(SearchList), __FILE__, 0x32a);
            if (mem != NULL)
                mem = (__typeof__(mem))SearchList_ctor((SearchList *)mem, 0x400);
            self->lists[i] = (__typeof__(self->lists[i]))mem;
            SearchNode_SetMethod1(self->nodes[i], &self->lists[i]->base);
            SearchNode_SetMethod2(self->nodes[i], &self->lists[i]->base);
        }
        self->nodes[i]->id = i;
        LM_Set(&self->ambients[i], LM_Set(&self->baseAmbients[i], (const Vec4 *)(u32)&grey));
    }
}

/* 0x00139970 (124 B) nodes a and b see each other through portal */
void LightManager_Connect(LightManager *self, s32 a, s32 b, Portal *portal)
{
    SearchNode_AddPortal(self->nodes[a], self->nodes[b], portal);
    SearchNode_AddPortal(self->nodes[b], self->nodes[a], portal);
}

/* 0x001399f0 (744 B) light held in node: an ambient light's colour taken
   for the node (for all of them from node 0), a point or spot light
   placed in its tree, the directional one taken as the sun (for all the
   nodes from node 0) */
void LightManager_Add(LightManager *self, LightEmitter *light, s32 node)
{
    s32 i;
    s32 j;

    if (self->ambients != NULL && light->type == LIGHT_TYPE_AMBIENT) {
        self->ambient.x = self->baseAmbient.x = self->ambients[node].x =
            self->baseAmbients[node].x = light->desc.ambient[0];
        self->ambient.y = self->baseAmbient.y = self->ambients[node].y =
            self->baseAmbients[node].y = light->desc.ambient[1];
        self->ambient.z = self->baseAmbient.z = self->ambients[node].z =
            self->baseAmbients[node].z = light->desc.ambient[2];
        self->ambient.w = self->baseAmbient.w = self->ambients[node].w =
            self->baseAmbients[node].w = LIGHT_AMBIENT_W;
        if (node == 0) {
            for (j = 0; j < self->nodeCount; j++) {
                VAssign_(&self->ambients[j], &self->ambient);
                VAssign_(&self->baseAmbients[j], &self->ambient);
            }
        }
    }
    if (self->nodes != NULL &&
        (light->type == LIGHT_TYPE_POINT || light->type == LIGHT_TYPE_SPOT))
        LightEmitter_Place(light, self->nodes[node], 1);
    if (light->type == LIGHT_TYPE_DIRECTIONAL || light->type == LIGHT_TYPE_POINT) {
        self->sunColor.x = light->desc.diffuse[0];
        self->sunColor.y = light->desc.diffuse[1];
        self->sunColor.z = light->desc.diffuse[2];
        self->sunColor.w = 0.0f;
    }
    if (light->type == LIGHT_TYPE_DIRECTIONAL) {
        self->sun = light;
        if (self->sunColors != NULL && node == 0) {
            for (i = 0; i < self->nodeCount; i++) {
                self->sunColors[i].x = light->desc.diffuse[0];
                self->sunColors[i].y = light->desc.diffuse[1];
                self->sunColors[i].z = light->desc.diffuse[2];
                self->sunColors[i].w = 0.0f;
                if (self->sunLit != NULL)
                    self->sunLit[i] = 1;
            }
        }
    }
    switch (light->type) {
    case LIGHT_TYPE_POINT:
    case LIGHT_TYPE_SPOT:
        self->hasLocal = 1;
        break;
    case LIGHT_TYPE_DIRECTIONAL:
    case LIGHT_TYPE_AMBIENT:
        break;
    }
    if (self->lightCapacity < self->lightCount + 1) {
        self->lightCapacity = self->lightCount + 10;
        self->lights = (LightEmitter **)Mem_Realloc(self->lights, self->lightCapacity << 2,
                                                    __FILE__, 0x37e);
    }
    self->lights[self->lightCount] = light;
    self->lightCount++;
}

/* 0x00139ce0 (236 B) light dropped (a point light out of its tree; a spot
   light stays placed, and hasLocal follows the directional lights, as the
   original) */
void LightManager_Remove(LightManager *self, LightEmitter *light)
{
    s32 i, found;

    found = 0;
    for (i = 0; i < self->lightCount; i++) {
        if (self->lights[i] == light)
            found = 1;
        else if (found)
            self->lights[i - 1] = self->lights[i];
    }
    if (found)
        self->lightCount--;
    if (light->type == LIGHT_TYPE_POINT)
        LightEmitter_Unplace(light);
    self->hasLocal = 0;
    for (i = 0; i < self->lightCount; i++) {
        if (self->lights[i]->type == LIGHT_TYPE_DIRECTIONAL) {
            self->hasLocal = 1;
            return;
        }
    }
}

/* 0x00139dd0 (16 B) a light changed */
void LightManager_Dirty(LightManager *self)
{
    self->serial++;
}

/* the matrix copied and inverted through inlines: their parameters hold the addresses */
static inline void ShadeCopy(Vec4 *dst, const Vec4 *src)
{
    VU0_MATCOPY(dst, src);
}

static inline void ShadeInvert(Vec4 *dst, const Vec4 *src)
{
    VU0_INVERT_RIGID(dst, src);
}

/* 0x00139de0 (936 B) count normals (normalStride apart) of a model at m
   (rotation and translation) lit by the sun and the ambient: into out's
   0x20-B records, +0x10 the 0xFFRRGGBB colour (+0x14 cleared). The sun's
   direction is toward its position seen from the model's origin. */
void LightManager_ShadeNormals(LightManager *self, const Vec4 *m, s32 count, const Vec4 *normals,
                               void *out, s32 normalStride)
{
    Vec4 toSun, inv[4];
    LightEmitter *l;
    float r, g, b, d, cr, cg, cb, rr, gg;
    s32 i;
    u8 *o = (u8 *)out;

    r = 0.0f;
    g = 0.0f;
    b = 0.0f;
    VU0_SET_DEFAULT(&toSun);   /* (vf0) */
    /* m's inverse: the rotation transposed, the translation turned back */
    ShadeCopy(inv, m);
    ShadeInvert(inv, inv);
    for (i = 0; i < self->lightCount; i++) {
        l = self->lights[i];
        if (l->type != LIGHT_TYPE_DIRECTIONAL)
            continue;
        r = l->desc.diffuse[0];
        g = l->desc.diffuse[1];
        b = l->desc.diffuse[2];
        VU0_TRANSFORM(&toSun, &l->position, inv);
        Normalize3(&toSun);
    }
    for (i = 0; i < count; i++) {
        d = -VU0_DOT3(normals, &toSun);
        if (!(d <= 0.0f)) {
            rr = (self->ambient.x + d * r) / LIGHT_FULL;
            gg = (self->ambient.y + d * g) / LIGHT_FULL;
            cb = FMIN((self->ambient.z + d * b) / LIGHT_FULL, 1.0f);
            cr = FMIN(rr, 1.0f);
            cg = FMIN(gg, 1.0f);
            *(u32 *)(o + 0x10) = (s64)(255.0f * cr) << 16 | 0xff000000 | (s64)(255.0f * cg) << 8 | (s64)(255.0f * cb);
        } else {
            *(u32 *)(o + 0x10) = (s64)(255.0f * (self->ambient.x / LIGHT_FULL)) << 16 | 0xff000000 |
                                 (s64)(255.0f * (self->ambient.y / LIGHT_FULL)) << 8 |
                                 (s64)(255.0f * (self->ambient.z / LIGHT_FULL));
        }
        *(u32 *)(o + 0x14) = 0;
        normals = (const Vec4 *)((const u8 *)normals + normalStride);
        o += 0x20;
    }
}

/* 0x0013a190 (84 B) the first light of type */
LightEmitter *LightManager_FindByType(LightManager *self, s32 type)
{
    s32 i;

    for (i = 0; i < self->lightCount; i++) {
        if (type == self->lights[i]->type)
            return self->lights[i];
    }
    return NULL;
}

/* a vector cleared as one quadword (sq zero) and summed by member */
union LightSumQ {
    Vec4        v;
    VU0Qword    q;
};

/* 0x0013a1f0 (560 B) the ambient (and sun) colour at pos: placement's
   node's blended with those of the nodes whose portals within radius
   overlap, by how far in */
void LightManager_BlendNodes(LightManager *self, SearchPlacement *placement, const Vec4 *pos,
                             Vec4 *ambient, Vec4 *sun, float radius)
{
    SearchNode *node = placement->node;
    SearchPortal *sp;
    LightSumQ ambSum, sunSum;
    float total, w, dist, k;
    s32 id;

    ambSum.q = 0;
    sunSum.q = 0;
    sp = node->portals;
    id = node->id;
    *ambient = self->ambients[id];
    if (sun != NULL)
        *sun = self->sunColors[id];
    total = 0.0f;
    for (; sp != NULL; sp = sp->next) {
        if (!Portal_Overlap(sp->portal, pos, radius, &dist))
            continue;
        w = (radius - dist) / radius;
        id = sp->target->id;
        total = total + w;
        ambSum.v.x += w * self->ambients[id].x;
        ambSum.v.y += w * self->ambients[id].y;
        ambSum.v.z += w * self->ambients[id].z;
        if (sun != NULL && self->sunLit[id] != 0) {
            sunSum.v.x += w * self->sunColors[id].x;
            sunSum.v.y += w * self->sunColors[id].y;
            sunSum.v.z += w * self->sunColors[id].z;
        }
    }
    k = 1.0f / (1.0f + total);
    ambient->x = k * (ambient->x + ambSum.v.x);
    ambient->y = k * (ambient->y + ambSum.v.y);
    ambient->z = k * (ambient->z + ambSum.v.z);
    ambient->w = LIGHT_AMBIENT_W;
    if (sun != NULL) {
        sun->x = k * (sun->x + sunSum.v.x);
        sun->y = k * (sun->y + sunSum.v.y);
        sun->z = k * (sun->z + sunSum.v.z);
        sun->w = 0.0f;
    }
}

/* 0x0013a420 (136 B) node's sun colour and whether the sun reaches it */
void LightManager_SetNodeSun(LightManager *self, s32 node, const float *rgb, const s32 *lit)
{
    if (!(node < 0 || !(node < self->nodeCount))) {
        if (self->sunColors != NULL && rgb != NULL) {
        self->sunColors[node].x = rgb[0];
        self->sunColors[node].y = rgb[1];
        self->sunColors[node].z = rgb[2];
    }
    if (self->sunLit != NULL && lit != NULL)
        self->sunLit[node] = *lit;
    }
}

static inline void Vec4_Assign(Vec4 *dst, const Vec4 *src)
{
    Vec4 *d = dst;
    const Vec4 *s = src;

    *d = *s;
}

/* 0x0013a4b0 (72 B) one ambient colour everywhere */
void LightManager_SetAmbient(LightManager *self, const Vec4 *c)
{
    s32 i;

    self->ambient = *c;
    for (i = 0; i < self->nodeCount; i++)
        Vec4_Assign(&self->ambients[i], c);
}

/* 0x0013a500 (80 B) back to the ambient lights' colours */
#pragma peephole off
void LightManager_RestoreAmbient(LightManager *self)
{
    s32 i;

    self->ambient = self->baseAmbient;
    for (i = 0; i < self->nodeCount; i++)
        Vec4_Assign(&self->ambients[i], &self->baseAmbients[i]);
}
#pragma peephole reset

/* 0x0013a550 (172 B) the sun alone as VU1 light matrices (its direction
   in dirs' first column, its colour first; the ambient last); flag not
   read */
void LightManager_GetVuLights(LightManager *self, Vec4 *dirs, Vec4 *colors, int flag)
{
    *(VU0Qword *)&colors[0] = 0;
    *(VU0Qword *)&colors[1] = 0;
    *(VU0Qword *)&colors[2] = 0;
    *(s32 *)&colors[2].w = 0x40;                /* (the integer 64, as the original) */
    *(s32 *)&colors[1].w = 0x40;
    *(s32 *)&colors[0].w = 0x40;
    *(VU0Qword *)&dirs[0] = 0;
    *(VU0Qword *)&dirs[1] = 0;
    *(VU0Qword *)&dirs[2] = 0;
    dirs[3].w = 1.0f;
    dirs[3].z = 1.0f;
    dirs[3].y = 1.0f;
    dirs[3].x = 1.0f;
    if (self->sun != NULL) {
        dirs[0].x = -self->sun->desc.direction[0];
        dirs[1].x = -self->sun->desc.direction[1];
        dirs[2].x = -self->sun->desc.direction[2];
        colors[0].x = self->sun->desc.diffuse[0];
        colors[0].y = self->sun->desc.diffuse[1];
        colors[0].z = self->sun->desc.diffuse[2];
        colors[0].w = 1.0f;
    }
    colors[3] = self->ambient;
}

/* 0x0013a600 (340 B) the lights' negative channels (darkening lights)
   cleared and taken off the sun's (three quarters) and the ambient
   (half), neither below 0 */
void LightManager_ClampNegative(LightManager *self, Vec4 *colors, Vec4 *sun)
{
    float neg[4];
    float *c, v;
    s32 i, j;

    *(VU0Qword *)neg = 0;
    static float s_ambientShare = 0.5f;                 /* 0x0047d718, guarded */
    static float s_sunShare = 0.75f;                    /* 0x0047d720, guarded */
    for (i = 0; i < 3; i++) {
        c = &colors[i].x;
        for (j = 0; j < 3; j++) {
            if (c[j] < 0.0f) {
                neg[j] = neg[j] + c[j];
                c[j] = 0.0f;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (sun != NULL) {
            v = VCOMP(*sun, i) + s_sunShare * neg[i];
            v = FMAX(0.0f, v);
            VCOMP(*sun, i) = v;
        }
        v = VCOMP(colors[3], i) + s_ambientShare * neg[i];
        v = FMAX(0.0f, v);
        VCOMP(colors[3], i) = v;
    }
}

/* 0x0013a760 (924 B) every light held (few of them) as VU1 light
   matrices, in order: the sun unattenuated where it reaches node, the
   others (and the sun elsewhere, from its position) scaled by their
   attenuation at pos; node's ambient last */
void LightManager_GatherAll(LightManager *self, s32 node, const Vec4 *pos, Vec4 *dirs,
                            Vec4 *colors, Vec4 *colors2)
{
    Vec4 p, terms, d;
    float att, k;
    s32 i, n, sunHere;

    VEC4_COPY_CTOR(&p, pos);
    VEC4_SET(&terms, 1.0f, 1.0f, 1.0f, 1.0f);
    VU0_SET_DEFAULT(&d);   /* (vf0) */
    n = 0;
    *(VU0Qword *)&dirs[0] = 0;
    *(VU0Qword *)&dirs[1] = 0;
    *(VU0Qword *)&dirs[2] = 0;
    *(VU0Qword *)&dirs[3] = 0;
    *(VU0Qword *)&colors[0] = 0;
    *(VU0Qword *)&colors[1] = 0;
    *(VU0Qword *)&colors[2] = 0;
    *(VU0Qword *)&colors[3] = 0;
    if (colors2 != NULL) {
        *(VU0Qword *)&colors2[0] = 0;
        *(VU0Qword *)&colors2[1] = 0;
        *(VU0Qword *)&colors2[2] = 0;
        *(VU0Qword *)&colors2[3] = 0;
    }
    sunHere = self->sunLit != NULL && self->sunLit[node] != 0;
    for (i = 0; i < self->lightCount; i++) {
        LightDesc *desc;

        if (self->lights[i]->type == LIGHT_TYPE_AMBIENT)
            continue;
        desc = &self->lights[i]->desc;
        if (self->lights[i]->type == LIGHT_TYPE_DIRECTIONAL && sunHere) {
            VCOMP(dirs[0], n) = -desc->direction[0];
            VCOMP(dirs[1], n) = -desc->direction[1];
            VCOMP(dirs[2], n) = -desc->direction[2];
            colors[n].x = desc->diffuse[0];
            colors[n].y = desc->diffuse[1];
            colors[n].z = desc->diffuse[2];
            colors[n].w = 1.0f;
            if (colors2 != NULL) {
                k = desc->specular[0];        /* (through k: a variable's node is numbered below the 1.0's
                                                 temporary, which then takes f0 first) */
                colors2[n].x = k;
                k = desc->specular[1];
                colors2[n].y = k;
                k = desc->specular[2];
                colors2[n].z = k;
                colors2[n].w = 1.0f;
            }
        } else {
            {
                Vec4 t_;
                VEC4_SET(&t_, self->lights[i]->position.x - p.x, self->lights[i]->position.y - p.y, self->lights[i]->position.z - p.z, 1.0f);
                d = t_;
            }
            terms.z = VU0_DOT3(&d, &d);
            terms.y = SQRTF(terms.z);
            Vec4 a;

            a.x = desc->attenuation[0];
            a.y = desc->attenuation[1];
            a.z = desc->attenuation[2];
            a.w = 1.0f;
            att = VU0_DOT3(&a, &terms);
            if (self->lights[i]->type == LIGHT_TYPE_SPOT)
                att = LightManager_SpotFactor(self, &d, self->lights[i], att);
            k = 1.0f / att;
            Normalize3(&d);
            VCOMP(dirs[0], n) = d.x;
            VCOMP(dirs[1], n) = d.y;
            VCOMP(dirs[2], n) = d.z;
            colors[n].x = desc->diffuse[0] * k;
            colors[n].y = desc->diffuse[1] * k;
            colors[n].z = desc->diffuse[2] * k;
            colors[n].w = k;
            if (colors2 != NULL) {
                colors2[n].x = desc->specular[0] * k;
                colors2[n].y = desc->specular[1] * k;
                colors2[n].z = desc->specular[2] * k;
                colors2[n].w = k;
            }
        }
        n++;
    }
    colors[3] = self->ambients[node];
}

/* 0x0013ab00 (360 B) a spot light's attenuation att at toLight (from the
   lit point): unchanged within the inner cone, five times outside the
   outer, blended between */
float LightManager_SpotFactor(LightManager *self, const Vec4 *toLight, LightEmitter *light,
                              float att)
{
    Vec4 v, back;
    float c, cosOuter, cosInner, t, f;

    VEC4_COPY_SQ(&v, toLight);
    static float s_outside = 5.0f;                      /* 0x0047d728, guarded */
    VEC4_SET(&back, -light->desc.direction[0], -light->desc.direction[1], -light->desc.direction[2], 1.0f);
    Normalize3(&v);
    c = VU0_DOT3(&back, &v);
    cosOuter = PolyCos(0.5f * light->desc.phi);
    if (c < cosOuter) {
        f = s_outside;
    } else {
        cosInner = PolyCos(0.5f * light->desc.theta);
        if (!(c <= cosInner)) {
            f = 1.0f;
        } else {
            t = (cosInner - c) / (cosInner - cosOuter);
            f = (1.0f - t) + s_outside * t;
        }
    }
    return f * att;
}

/* x, y, z, w stored member by member (a by-value temporary) */
struct Vec4MakeM : Vec4 {
    Vec4MakeM(const float *a) { x = a[0]; y = a[1]; z = a[2]; w = 1.0f; }
};

/* 0x0013ac70 (1816 B) the lights reaching pos as VU1 light matrices:
   dirs' columns the directions toward the three lights within radius
   whose attenuation there is least (the sun in the worst one's place
   where it reaches the node), colors theirs scaled by it (colors2 the
   specular ones, green and blue swapped as the original), the ambient
   (blended over the nodes' portals) last; with fewer than five lights
   held all of them. Kept in the cache when there is one. */
void LightManager_Gather(LightManager *self, SearchPlacement *placement, const Vec4 *pos,
                         Vec4 *dirs, Vec4 *colors, Vec4 *colors2, float radius)
{
    Vec4 p, toLight, terms, half;
    NodeSearch search;
    Vec4 outMin, outMax;
    SearchPlacement from;
    Vec4 d[3];
    SearchableObject *obj;
    LightEmitter *l;
    Vec4 *sun;
    float att, k;
    s32 node, worst, sunHere, i;

    VEC4_COPY_CTOR(&p, pos);
    if (self->cache != NULL &&
        LightCache_Lookup(self->cache, placement, dirs, colors, colors2) != 0)
        return;
    if (placement != NULL)
        node = placement->node->id;
    else
        node = 0;
    if (self->lightCount < LIGHT_GATHER_ALL) {
        LightManager_GatherAll(self, node, &p, dirs, colors, colors2);
        return;
    }
    static s32 s_unused = -1;                           /* 0x0047d730, guarded (not read) */

    (void)s_unused;
    worst = 0;
    VU0_SET_DEFAULT(&toLight);   /* (vf0) */
    VEC4_SET(&terms, 1.0f, radius, radius * radius, 1.0f);
    LightEmitter *best[3] = { NULL, NULL, NULL };
    VEC4_SET(&half, radius, radius, radius, 1.0f);
    float radii[3] = { radius, radius, radius };        /* (not read) */
    (void)radii;
    NodeSearch_Init(&search);
    VU0_SET_DEFAULT(&outMin);
    VU0_SET_DEFAULT(&outMax);
    SearchPlacement_ctor(&from);
    sunHere = self->sunLit != NULL && self->sunLit[node] != 0;
    from.node = self->nodes[node];
    NodeSearch_Begin(&search, &from, 3, &p, &half, &outMin, &outMax, 0);
    /* the attenuation of the weakest light at the radius */
    float a0 = VU0_DOT3(&s_fullAttenuation, &terms);
    float atts[3] = { a0, a0, a0 };
    while ((obj = (SearchableObject *)NodeSearch_Next(&search)) != NULL) {
        if (obj->field_2 != s_typeId)
            continue;
        LightEmitter *l2 = (LightEmitter *)DOWNCASTV(0x30, obj);
        toLight = Vec4Diff(l2->position, p);
        terms.z = VU0_DOT3(&toLight, &toLight);
        terms.y = SQRTF(terms.z);
        if (!(terms.y < l2->desc.range))
            continue;
        const Vec4 &v = Vec4MakeM(l2->desc.attenuation);

        att = VU0_DOT3(&v, &terms);
        if (l2->type == LIGHT_TYPE_SPOT)
            att = LightManager_SpotFactor(self, &toLight, l2, att);
        if (!(att < atts[worst]))
            continue;
        best[worst] = l2;
        atts[worst] = att;
        if (!(atts[0] <= atts[1]))
            worst = (atts[0] > atts[2]) ? 0 : 2;
        else
            worst = (atts[1] > atts[2]) ? 1 : 2;
    }
    NodeSearch_End(&search);
    sun = NULL;
    if (self->sun != NULL && sunHere) {
        sun = &colors[worst];
        best[worst] = self->sun;
        atts[worst] = 1.0f;
    }
    VU0_SET_DEFAULT(&d[0]);   /* (vf0) */
    VU0_SET_DEFAULT(&d[1]);   /* (vf0) */
    VU0_SET_DEFAULT(&d[2]);   /* (vf0) */
    for (i = 0; i < 3; i++) {
        if (best[i] != NULL) {
            k = 1.0f / atts[i];
            if (best[i]->type == LIGHT_TYPE_DIRECTIONAL) {
                d[i].x = -best[i]->desc.direction[0];
                d[i].y = -best[i]->desc.direction[1];
                d[i].z = -best[i]->desc.direction[2];
            } else {
                d[i] = Vec4Diff(best[i]->position, p);
            }
            Normalize3(&d[i]);
            VCOMP(dirs[0], i) = d[i].x;
            VCOMP(dirs[1], i) = d[i].y;
            VCOMP(dirs[2], i) = d[i].z;
            VCOMP(dirs[3], i) = 1.0f;
            colors[i].x = k * best[i]->desc.diffuse[0];
            colors[i].y = k * best[i]->desc.diffuse[1];
            colors[i].z = k * best[i]->desc.diffuse[2];
            colors[i].w = k;
            if (colors2 != NULL) {
                colors2[i].x = k * best[i]->desc.specular[0];
                colors2[i].y = k * best[i]->desc.specular[2];
                colors2[i].z = k * best[i]->desc.specular[1];
                colors2[i].w = k;
            }
        } else {
            VCOMP(dirs[0], i) = 0.0f;
            VCOMP(dirs[1], i) = 0.0f;
            VCOMP(dirs[2], i) = 0.0f;
            VCOMP(dirs[3], i) = 0.0f;
            VEC4_SET(&colors[i], 0.0f, 0.0f, 0.0f, 0.0f);
            if (colors2 != NULL) {
                VEC4_SET(&colors2[i], 0.0f, 0.0f, 0.0f, 0.0f);
            }
        }
    }
    if (!(self->nodeCount <= 1)) {
        static float s_blendRadius = 500.0f;            /* 0x0047d768, guarded */

        LightManager_BlendNodes(self, placement, &p, &colors[3], sun, s_blendRadius);
    } else {
        colors[3] = self->ambients[node];
    }
    dirs[0].w = 0.0f;
    dirs[1].w = 0.0f;
    dirs[2].w = 0.0f;
    dirs[3].w = 1.0f;
    LightManager_ClampNegative(self, colors, sun);
    if (self->cache != NULL)
        LightCache_Store(self->cache, placement, dirs, colors, colors2);
    SearchPlacement_dtor(&from, -1);
}

/* ============================== LightCache */

/* the cache as the original's vector class sees it: a vector is one 128-bit member there
   and MWCC copies it natively (lq / sq), so an entry's vector stays a plain member access
   (index + base, `addu $a2, $a1, $a2`); through Vec4's operator= the entry's address is
   handed on and comes out base + index */
struct LightVecQ { VU0Qword q; };
struct LightCacheEntryQ {
    SearchPlacement *key;           /* +0x00 */
    u32         stamp;              /* +0x04 */
    u8          pad08[8];
    LightVecQ   dirs[4];            /* +0x10 */
    LightVecQ   colors[4];          /* +0x50 */
    LightVecQ   colors2[4];         /* +0x90 */
};
struct LightCacheQ {
    GameObject  base;               /* +0x00 */
    LightCacheEntryQ *entries;      /* +0x30 */
};
#define LCQ(self)               ((LightCacheQ *)(self))

/* a struct assigned through a pointer of its own from a REFERENCE: the source stays a
   plain member access (inlined) */
template <class T> static inline void VSetR_(T *dst, const T &src)
{
    T *d = dst;

    *d = src;
}

/* 0x0013b390 (232 B) a light set kept for key in the oldest entry
   (colors2 required) */
int LightCache_Store(LightCache *self, SearchPlacement *key, const Vec4 *dirs,
                     const Vec4 *colors, const Vec4 *colors2)
{
    s32 i, n;

    n = LightCache_Oldest(self);
    for (i = 0; i < 4; i++) {
        VSetR_(&((LightCacheEntryQ *)((u8 *)0 + n * sizeof(LightCacheEntryQ) + (u32)LCQ(self)->entries))->dirs[i], *(const LightVecQ *)&dirs[i]);
        VSetR_(&((LightCacheEntryQ *)((u8 *)0 + n * sizeof(LightCacheEntryQ) + (u32)LCQ(self)->entries))->colors[i], *(const LightVecQ *)&colors[i]);
        VSetR_(&((LightCacheEntryQ *)((u8 *)0 + n * sizeof(LightCacheEntryQ) + (u32)LCQ(self)->entries))->colors2[i], *(const LightVecQ *)&colors2[i]);
    }
    self->entries[n].stamp = self->stamp;
    self->entries[n].key = key;
    return 1;
}

/* 0x0013b480 (220 B) key's light set (stamped as used); 0 without one */
int LightCache_Lookup(LightCache *self, SearchPlacement *key, Vec4 *dirs, Vec4 *colors,
                      Vec4 *colors2)
{
    s32 i, n;

    n = LightCache_Find(self, key);
    if (n < 0)
        return 0;
    for (i = 0; i < 4; i++) {
        LightVecQ *d3, *d2, *d1;

        d1 = (LightVecQ *)&dirs[i];
        d2 = (LightVecQ *)&colors[i];
        d3 = (LightVecQ *)&colors2[i];
        VSetR_(d1, LCQ(self)->entries[n].dirs[i]);
        VSetR_(d2, LCQ(self)->entries[n].colors[i]);
        VSetR_(d3, LCQ(self)->entries[n].colors2[i]);
    }
    self->entries[n].stamp = self->stamp;
    return 1;
}

/* 0x0013b560 (80 B) key's entry, -1 */
s32 LightCache_Find(LightCache *self, SearchPlacement *key)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->entries[i].key == key)
            return i;
    }
    return -1;
}

/* 0x0013b5b0 (112 B) a free entry, else the one used longest ago */
s32 LightCache_Oldest(LightCache *self)
{
    s32 i, n;
    u32 oldest, s;

    n = 0;
    oldest = self->entries[0].stamp;
    if (oldest == 0)
        return 0;
    for (i = 1; i < self->count; i++) {
        s = self->entries[i].stamp;
        if (s == 0)
            return i;
        if (s < oldest) {
            oldest = s;
            n = i;
        }
    }
    return n;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041ea40 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041ea58 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041ea68 */
static const void *LightManager_typeinfo_bases[] = {         /* 0x0041ea80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *LightManager_typeinfo[2] = { "LightManager", LightManager_typeinfo_bases };        /* 0x0041ea98 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041eab8 */
static const void *LightEmitter_typeinfo_bases[] = {         /* 0x0041eac0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *LightEmitter_typeinfo[2] = { "LightEmitter", LightEmitter_typeinfo_bases };        /* 0x0041eae0 */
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
void *LightManager_vtable[] = {               /* 0x00452400 */
    (void *)LightManager_typeinfo, 0, (void *)LightManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)LightManager_Self,
    (void *)GameObject_TickInactive, (void *)LightManager_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)LightManager_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *LightEmitter_vtable[] = {               /* 0x00452480 */
    (void *)LightEmitter_typeinfo, 0, (void *)LightEmitter_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)LightEmitter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
