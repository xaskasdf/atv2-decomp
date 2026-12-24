/* ScreenRain.cpp - curated reconstruction of TU "ScreenRain.cpp"
 * (0x218880-0x21adcf, asserts at 0x42bd80): ScreenRain (see
 * curated/screen_rain.h), the rain on the lens. The drops on the lens
 * read the screen under them back before the flip, bend it with one of
 * four masks ("particle\drip", "drop", "ring", "splat"; a round one
 * made when missing) and draw it as a sprite, shrinking and fading as
 * they run; the droplets are three-point screen objects streaking with
 * the wind and the camera's motion. QuadzillaEvent.cpp is before it;
 * QuadzillaSettings.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/vcall.h"
#include "curated/screen_rain.h"
#include "curated/quadzilla_game.h"     /* GAME() */
#include "curated/psx_render.h"         /* Mem_*, g_renderer, g_videoCard, TextureMap */
#include "curated/texture_cache.h"      /* g_textureCache */
#include "curated/v4.h"                 /* V4: the vector class */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7590 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a75a0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a75b0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a75c0 (not used) */

/* PSXSprite.cpp's (not yet curated) */

extern VideoPreFlipObject *VideoPreFlipObject_ctor(VideoPreFlipObject *self);   /* 0x0016d840 */
extern VideoPreFlipObject *VideoPreFlipObject_dtor(VideoPreFlipObject *self, short flag); /* 0x0016d880 */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern TexLevel *PSXTexMap_GetImage(struct PSXTexMap *tex);                     /* 0x00159e70 */
extern void  TextureTransfer_ReadVramSync(TextureTransfer *self, void *dst, s32 sbp, s32 bufWidth,
                                          s32 width, s32 height, s32 x, s32 y, u32 psm,
                                          s32 bytes);                           /* 0x00186ca0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern float sqrtf(float x);                                                    /* sqrt.s, rsqrt.s */
extern int   rand(void);                                                        /* 0x0036e7a0 */
extern char  g_particleDir[];                   /* 0x00406140 "particle\" */
extern float g_lensDropScale;                   /* 0x00408490 4: a new drop's */
extern float g_lensDropMinScale;                /* 0x00408498 1.5: it ends below */

static const char kFile[] = "ScreenRain.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
float g_lensDropScale = 4.0f;                       /* 0x00408490 */
float g_lensDropMinScale = 1.5f;                    /* 0x00408498 */
s32 g_screenRainOff;                                /* 0x004a75d0 */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define RAND01()                ((float)rand() * 4.656613e-10f)

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a screen object's vertex i (kind 5: every other) */
static inline PSXScreenVertex *PSXScreenObject_Vertex(PSXScreenObject *o, s32 i)
{
    if (o->kind == 5)
        return &o->vertices[i * 2];
    return &o->vertices[i];
}

/* the vertex at x, y (its copies too) */
static inline void PSXScreenVertex_SetXY(PSXScreenVertex *v, float x, float y)
{
    v->pos.x = x;
    v->pos.y = y;
    *v->posCopy = v->pos;
    if (v->posCopy2 != NULL)
        *v->posCopy2 = v->pos;
}

static inline void PSXScreenVertex_SetRGB(PSXScreenVertex *v, u8 r, u8 g, u8 b)
{
    __typeof__(v->rgba) c = v->rgba;

    c[0] = r;
    c[1] = g;
    c[2] = b;
    c = v->rgba2;
    if (c != NULL) {
        c[0] = r;
        c[1] = g;
        c[2] = b;
    }
}

static inline void PSXScreenVertex_SetAlpha(PSXScreenVertex *v, s16 a)
{
    v->rgba[3] = a;
    if (v->rgba2 != NULL)
        v->rgba2[3] = a;
}

/* ---- the droplets ---- */

/* 0x00218880 (80 B) */
Droplet *Droplet_ctor(Droplet *self)
{
    Vec4 c;

    Vec4_Default(&self->color);
    self->obj = NULL;
    c.x = 204.0f;
    c.y = 204.0f;
    c.z = 204.0f;
    c.w = 1.0f;
    self->color = c;
    self->offsetStart = 0;
    self->offsetEnd = 0;
    return self;
}

/* 0x002188d0 (100 B) */
Droplet *Droplet_dtor(Droplet *self, short flag)
{
    if (self != NULL) {
        if (self->obj != NULL) {
            PSXScreenObject_dtor(self->obj, 1);
            self->obj = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00218940 (396 B) the droplet's screen object ("Droplet", three points
   at the corner) and colour, then a first drop */
void Droplet_Init(Droplet *self, const Vec4 *color, s32 offsetStart, s32 offsetEnd)
{
    void *p;

    p = Mem_New(0x50, kFile, 32);
    if (p != NULL)
        p = (__typeof__(p))PSXScreenObject_ctor((PSXScreenObject *)p);
    self->obj = (__typeof__(self->obj))p;
    PSXScreenObject_Init(self->obj, NULL, 3, 2, "Droplet");
    PSXScreenVertex_SetXY(PSXScreenObject_Vertex(self->obj, 0), 0.0f, 0.0f);
    PSXScreenVertex_SetXY(PSXScreenObject_Vertex(self->obj, 1), 0.0f, 0.0f);
    PSXScreenVertex_SetXY(PSXScreenObject_Vertex(self->obj, 2), 0.0f, 0.0f);
    self->color = *color;
    self->offsetStart = offsetStart;
    self->offsetEnd = offsetEnd;
    Droplet_Reset(self);
}

/* the colour (offset d) packed as 0xRRGGBB, its parts halved (128 is 1) */
#define Droplet_SetColor(self, v_, d) \
    do { \
    u32 c = ((s32)(self)->color.z + (d)) | ((((s32)(self)->color.x + (d)) << 16) | (((s32)(self)->color.y + (d)) << 8)); \
    PSXScreenVertex *v = (v_); \
    PSXScreenVertex_SetRGB(v, ((c >> 16) & 0xff) >> 1, ((c >> 8) & 0xff) >> 1, (c & 0xff) >> 1); \
    } while (0)

/* a vertex alpha from a 10-bit one (inlined) */
static inline void Droplet_VertexAlpha(PSXScreenVertex *v, s16 a)
{
    PSXScreenVertex_SetAlpha(v, a >> 2);
}

/* 0x00218ad0 (1268 B) a new drop: its shade (offset at random, the tail
   lighter), a random depth, fall speed, tail and drift */
void Droplet_Reset(Droplet *self)
{
    float r1 = RAND01();
    float r2 = RAND01();
    static s16 s_headAlpha = 0x100;             /* guarded */
    static s16 s_tailAlpha = 400;               /* guarded */
    PSXScreenObject *o;
    float c;
    s32 d;

    o = self->obj;
    c = 0.5f - r1;
    d = (s32)((float)self->offsetStart * c);
    Droplet_SetColor(self, PSXScreenObject_Vertex(o, 0), d);
    Droplet_VertexAlpha(PSXScreenObject_Vertex(self->obj, 0), s_headAlpha);
    d += self->offsetEnd;
    Droplet_SetColor(self, PSXScreenObject_Vertex(self->obj, 1), d);
    Droplet_VertexAlpha(PSXScreenObject_Vertex(self->obj, 1), s_tailAlpha);
    Droplet_SetColor(self, PSXScreenObject_Vertex(self->obj, 2), d);
    Droplet_VertexAlpha(PSXScreenObject_Vertex(self->obj, 2), s_tailAlpha);
    o = self->obj;
    o->depth = r1 * 1000.0f;
    o->dirty = 1;
    static float s_fallMin = 10.0f;             /* 0x004a75d8, guarded */
    static float s_fallRange = 30.0f;           /* 0x004a75e0, guarded */
    static float s_trailMin = 10.0f;            /* 0x004a75e8, guarded */
    static float s_trailRange = 50.0f;          /* 0x004a75f0, guarded */
    static float s_drift = 3.0f;                /* 0x004a75f8, guarded */
    self->fall = s_fallMin + s_fallRange * r2;
    self->trail = s_trailMin + s_trailRange * r2;
    self->driftX = s_drift * c;
    self->driftY = s_drift * (0.5f - r2);
}

/* ---- the drops on the lens ---- */

/* 0x00218fd0 (48 B) */
LensDrop *LensDrop_ctor(LensDrop *self)
{
    SpriteImage_ctor(&self->sprite);
    self->pixels = NULL;
    return self;
}

/* 0x00219000 (112 B) */
LensDrop *LensDrop_dtor(LensDrop *self, short flag)
{
    if (self != NULL) {
        if (self->pixels != NULL)
            Mem_Free(self->pixels, kFile, 94);
        SpriteImage_dtor(&self->sprite, -1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00219070 (128 B) size x size pixels, the sprite on them at the start
   scale, in front of everything */
void LensDrop_Init(LensDrop *self, s32 size)
{
    self->size = size;
    self->pixels = (u8 *)Mem_AllocAligned(0x40, self->size * self->size * 4, kFile, 101);
    SpriteImage_Init(&self->sprite, self->pixels, self->size, self->size);
    self->sprite.scaleY = self->sprite.scaleX = g_lensDropScale;
    self->sprite.depth = g_videoCard->zmask - 10;
}

/* 0x002190f0 (12 B) */
void LensDrop_SetPos(LensDrop *self, s32 x, s32 y)
{
    self->x = x;
    self->y = y;
}

#define AddSat(a, b) ((((a) + (b)) > 0xff) ? 0xff : (u8)((a) + (b)))

static inline u8 SubSat(u8 a, u8 b)
{
    return (a < b) ? 0 : (u8)(a - b);
}

/* the colour bytes of four pixels (alpha cleared) */
static const u32 s_rgbMask[4] __attribute__((aligned(16))) = {   /* 0x004084a0 */
    0x00ffffff, 0x00ffffff, 0x00ffffff, 0x00ffffff
};

/* 0x00219100 (400 B) the pixels read back bent by the masks, four at a
   time through the uncached segment (pand, paddub, psubub in the
   original): each colour lightened then darkened (saturating), its alpha
   the mask's. The third of each four keeps its green (its dark byte is
   not set, as the original) */
#pragma global_optimizer off
void LensDrop_Bend(LensDrop *self, const u8 *alpha, const u8 *light, const u8 *dark)
{
    VU0Qword mask;
    u8 add[16] __attribute__((aligned(16)));
    u8 sub[16] __attribute__((aligned(16)));
    u8 *base;
    s32 i;
    u8 *p;
    VU0Qword *m = &mask;
    u8 *a;
    u8 *s;
    s32 k;

    i = 0;
    a = add;
    s = sub;
    base = (u8 *)((u32)self->pixels | 0x30000000);
    *m = *(const VU0Qword *)(u32)s_rgbMask;
    *(VU0Qword *)sub = 0;
    *(VU0Qword *)add = 0;
    for (; i < self->size * self->size; i += 4) {
        add[0] = add[1] = add[2] = light[i];
        s32 off = i * 4;
        p = base + off;
        add[3] = alpha[i];
        sub[0] = sub[1] = sub[2] = dark[i];
        k = i + 1;
        add[4] = add[5] = add[6] = light[k];
        add[7] = alpha[k];
        sub[4] = sub[5] = sub[6] = dark[k];
        k++;
        add[8] = add[9] = add[10] = light[k];
        add[11] = alpha[k];
        sub[8] = sub[10] = dark[k];           /* (its green not darkened) */
        k++;
        add[12] = add[13] = add[14] = light[k];
        add[15] = alpha[k];
        sub[12] = sub[13] = sub[14] = dark[k];
        asm {
            lq $t0, 0(p)
            lq $t1, 0(m)
            pand $t0, $t0, $t1
            lq $t2, 0(a)
            lq $t1, 0(s)
            paddub $t0, $t0, $t2
            psubub $t0, $t0, $t1
            sq $t0, 0(p)
        }
    }
}
#pragma global_optimizer reset

/* 0x00219290 (112 B) the sprite centred on the drop at its scale */
void LensDrop_Place(LensDrop *self)
{
    s32 x = (s32)((float)self->x - (float)self->sprite.scaleX * (float)(self->sprite.width >> 1));
    s32 y = (s32)((float)self->y - (float)self->sprite.scaleY * (float)(self->sprite.height >> 1));

    self->sprite.x = x;
    self->sprite.y = y;
    SpriteImage_Update(&self->sprite);
}

/* ---- ScreenRain ---- */

/* 0x00219300 (300 B) */
ScreenRain *ScreenRain_ctor(ScreenRain *volatile self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    VideoPreFlipObject_ctor(&self->preFlip);
    self->base.vptr = SCREENRAIN_VTABLE;
    self->preFlip.vptr = SCREENRAIN_VTABLE2;
    Vec4_Default(&self->lastCameraPos);
    Vec4_Default(&self->wind);
    self->dropTarget = 0;
    self->dropCount = 0;
    self->dropMax = 0;
    self->field_90 = 0;
    self->lensTarget = 0;
    self->lensCount = 0;
    self->lensMax = 0;
    self->field_80 = 0;
    self->lens = NULL;
    self->drops = NULL;
    self->masksAlpha = NULL;
    self->masksLight = NULL;
    self->masksDark = NULL;
    {
        Vec4 t;

        t.x = 0.707f;
        t.y = -0.707f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->wind = t;
    }
    for (i = 0; i < 4; i++)
        self->maskTextures[i] = NULL;
    return self;
}

/* a mask list and its masks freed (over the destructor's counter) */
#define SCREENRAIN_FREE_MASKS(m) \
    if ((m) != NULL) { \
        for (i = 0; i < self->maskCount; i++) { \
            if ((m)[i] != NULL) \
                Mem_FreeUntagged((m)[i]); \
        } \
        Mem_FreeUntagged(m); \
        (m) = NULL; \
    }

/* 0x00219430 (544 B) vtable slot 0 */
ScreenRain *ScreenRain_dtor(ScreenRain *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = SCREENRAIN_VTABLE;
        self->preFlip.vptr = SCREENRAIN_VTABLE2;
        self->dropTarget = 0;
        self->dropCount = 0;
        self->dropMax = 0;
        self->field_90 = 0;
        self->lensTarget = 0;
        self->lensCount = 0;
        self->lensMax = 0;
        self->field_80 = 0;
        if (self->lens != NULL) {
            __destroy_new_array(self->lens, (void *)LensDrop_dtor);
            self->lens = NULL;
        }
        if (self->drops != NULL) {
            __destroy_new_array(self->drops, (void *)Droplet_dtor);
            self->drops = NULL;
        }
        SCREENRAIN_FREE_MASKS(self->masksAlpha)
        SCREENRAIN_FREE_MASKS(self->masksLight)
        SCREENRAIN_FREE_MASKS(self->masksDark)
        for (i = 0; i < 4; i++) {
            if (self->maskTextures[i] != NULL)
                VIRTUAL_CALL(((GameObject *)self->maskTextures[i]), vptr, GO_SLOT_RELEASE, void (*)(struct PSXTexMap *))(self->maskTextures[i]);
        }
        VideoPreFlipObject_dtor(&self->preFlip, 0);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00219650 (712 B) lensDrops drops on the lens (16 pixels across) and
   worldDrops droplets of color (its offsets), all shown; the four masks */
ScreenRain *ScreenRain_Init(ScreenRain *self, s32 lensDrops, s32 worldDrops,
                            const Vec4 *color, s32 offsetStart, s32 offsetEnd)
{
    char path[0x110];
    void *p;
    s32 i;

    self->field_90 = 0;
    self->dropMax = worldDrops;
    self->dropCount = 0;
    self->dropTarget = worldDrops;
    self->field_80 = 0;
    self->lensMax = lensDrops;
    self->lensCount = 0;
    self->lensTarget = lensDrops;
    GameObject_Self(&self->base);
    {
        s32 n = self->lensMax;

        p = Mem_Alloc(n * 0x88 + 0x10, kFile, 297);
        self->lens = (LensDrop *)__construct_new_array(p, (void *)LensDrop_ctor, (void *)LensDrop_dtor,
                                                       0x88, n);
    }
    for (i = 0; i < self->lensMax; i++)
        LensDrop_Init(&self->lens[i], 16);
    {
        s32 n = self->dropMax;

        p = Mem_Alloc(n * 0x40 + 0x10, kFile, 305);
        self->drops = (Droplet *)__construct_new_array(p, (void *)Droplet_ctor, (void *)Droplet_dtor,
                                                       0x40, n);
    }
    for (i = 0; i < self->dropMax; i++)
        Droplet_Init(&self->drops[i], color, offsetStart, offsetEnd);
    self->maskCount = 4;
    self->masksAlpha = (u8 **)Mem_Alloc(self->maskCount << 2, kFile, 314);
    self->masksLight = (u8 **)Mem_Alloc(self->maskCount << 2, kFile, 315);
    self->masksDark = (u8 **)Mem_Alloc(self->maskCount << 2, kFile, 316);
    for (i = 0; i < self->maskCount; i++) {
        self->masksAlpha[i] = NULL;
        self->masksLight[i] = NULL;
        self->masksDark[i] = NULL;
    }
    snprintf(path, 0x104, "%sdrip", g_particleDir);
    ScreenRain_LoadMask(self, 0, path);
    snprintf(path, 0x104, "%sdrop", g_particleDir);
    ScreenRain_LoadMask(self, 1, path);
    snprintf(path, 0x104, "%sring", g_particleDir);
    ScreenRain_LoadMask(self, 2, path);
    snprintf(path, 0x104, "%ssplat", g_particleDir);
    ScreenRain_LoadMask(self, 3, path);
    self->field_64 = 0;
    return self;
}

/* the mask's three tables (16 x 16), made once */
#define ScreenRain_AllocMask(self, i, line) \
    { \
    if ((self)->masksAlpha[(i)] == NULL) \
        (self)->masksAlpha[(i)] = (u8 *)Mem_Alloc(0x100, kFile, (line)); \
    if ((self)->masksLight[(i)] == NULL) \
        (self)->masksLight[(i)] = (u8 *)Mem_Alloc(0x100, kFile, (line) + 5); \
    if ((self)->masksDark[(i)] == NULL) \
        (self)->masksDark[(i)] = (u8 *)Mem_Alloc(0x100, kFile, (line) + 10); \
    } 

/* 0x00219920 (556 B) mask i from path's texture (its LOD range at least
   10): its alpha less 5, its green above 128 the light (/ 8), below it
   the dark; a round one made without the texture. 1 */
int ScreenRain_LoadMask(ScreenRain *self, s32 i, const char *path)
{
    TextureMap *tex;
    u8 *px;
    s32 k;
    s32 v;

    ScreenRain_AllocMask(self, i, 344);
    self->maskTextures[i] = (struct PSXTexMap *)PSXTexMap_Load(path, 0x22b8, 0);
    tex = (TextureMap *)self->maskTextures[i];
    if (tex == NULL)
        return ScreenRain_MakeMask(self, i);
    if (10.0f > tex->lodMin)
        tex->lodMin = 10.0f;
    if (10.0f < tex->lodMax || tex->lodMax > tex->lodMin)
        tex->lodMax = 10.0f;
    px = (u8 *)PSXTexMap_GetImage(self->maskTextures[i])->data;
    for (k = 0; k < 0x100; k++) {
        v = px[k * 4 + 3] - 5;
        v = (0 > v) ? 0 : v;
        self->masksAlpha[i][k] = (u8)v;
        v = (s32)(px[k * 4 + 1] - 0x80) >> 3;
        v = (0 > v) ? 0 : v;
        self->masksLight[i][k] = (u8)v;
        v = (s32)(0x80 - (u32)px[k * 4 + 1]) >> 3;
        v = (0 > v) ? 0 : v;
        self->masksDark[i][k] = (u8)v;
    }
    return 1;
}

/* 0x00219b50 (580 B) mask i made round: lighter within 5 of the centre,
   darker outside, its alpha falling off to 8. 1 */
int ScreenRain_MakeMask(ScreenRain *self, s32 i)
{
    s32 dk;
    s32 c;
    float inv;
    float d;
    s32 a;
    s32 k;
    s32 x;
    s32 y;
    float fy;

    ScreenRain_AllocMask(self, i, 385);
    c = 8;
    dk = -10;
    inv = 1.0f / c;
    for (y = 0; y < 0x10; y++) {
        for (x = 0; x < 0x10; x++) {
            k = x + y * 0x10;
            d = SQRTF((float)(x - c) * (float)(x - c) + (fy = (float)(y - c)) * (float)(y - c));
            if (!(d >= 5.0f)) {
                self->masksLight[i][k] = c;
                self->masksDark[i][k] = 0;
            } else {
                self->masksDark[i][k] = dk;
                self->masksLight[i][k] = 0;
            }
            a = (s32)((1.0f - d * inv) * 256.0f);
            a = (a <= 0xfe) ? a : 0xff;
            a = (a >= 1) ? a : 0;
            self->masksAlpha[i][k] = (u8)a;
        }
    }
    return 1;
}

/* a sprite drawn at scale k both ways */
static inline void SpriteImage_SetScale(SpriteImage *s, float k)
{
    s->scaleX = k;
    s->scaleY = k;
}

/* a sprite's alpha, its corners' too */
static inline void SpriteImage_SetAlpha(SpriteImage *s, u8 a)
{
    s->alpha = a;
    s->rgba[0] = (a << 24) | (s->rgba[0] & 0xffffff);
    s->rgba[1] = (a << 24) | (s->rgba[1] & 0xffffff);
    s->rgba[2] = (a << 24) | (s->rgba[2] & 0xffffff);
    s->rgba[3] = (a << 24) | (s->rgba[3] & 0xffffff);
}

/* half over the distance dx, dy (half when none) */
static inline float LensDrop_Spread(float dx, float dy)
{
    float one = 1.0f;

    return RSQRTF(one, dx * dx + dy * dy);
}

/* 0 .. 1 (an inline: its result a temporary of its own) */
static inline float Rand01(void)
{
    return (float)rand() * 4.656613e-10f;
}

/* a sprite's size and alpha, read through it */
static inline s32 Sprite_W(const SpriteImage *s)
{
    return s->width;
}
static inline s32 Sprite_H(const SpriteImage *s)
{
    return s->height;
}
static inline u32 Sprite_A(const SpriteImage *s)
{
    return s->alpha;
}

/* 0x00219da0 (1664 B) vtable slot 12 (paused: the children drawn, as the
   original). The drops on the lens appear one a tick up to the count;
   each runs down 4 pixels and out from the centre with the camera's
   motion, shrinking (1 a second, to 1.5) and fading (2 a second); one off
   the screen, too small or gone leaves (past the count) or comes back -
   at random, or after its neighbour - at the start scale and opaque */
int ScreenRain_Tick(ScreenRain *self, float dt)
{
    s32 w, h, cx, cy;
    u8 alpha;
    s32 i;
    float fw, fh, dx, dy, s, x, y, half, scale, a;
    float sx;

    if (g_screenRainOff != 0)
        return 0;
    if (GAME()->base.base.paused != 0)
        return GameObject_Render3D(&self->base);
    static s32 s_unused = -1;                   /* 0x004a7600, guarded */
    w = 640;
    h = 448;
    cx = w >> 1;
    cy = h >> 1;
    fw = w;
    fh = h;
    static s32 s_fall = 4;                      /* 0x004a7608, guarded */
    static float s_unused2 = 5.0f;              /* 0x004a7610, guarded */
    static float s_shrink = 1.0f;               /* 0x004a7618, guarded */
    static float s_fade = 2.0f;                 /* 0x004a7620, guarded */

    (void)s_unused;
    (void)s_unused2;
    if (self->field_64 != 0 && self->lensCount == self->lensTarget)
        self->lensTarget = 0;
    if (self->lensCount < self->lensTarget)
        self->lensCount++;
    half = self->cameraMove * 0.5f;
    for (i = 0; i < self->lensCount; i++) {
        dx = (float)(self->lens[i].x - cx);
        dy = (float)(self->lens[i].y - cy);
        if (dx == 0.0f && dy == 0.0f)
            s = half;
        else
            s = half * LensDrop_Spread(dx, dy);
        x = (float)self->lens[i].x + dx * (s * Rand01());
        y = (float)s_fall + ((float)self->lens[i].y + dy * (s * Rand01()));
        scale = FMAX(g_lensDropMinScale, (sx = self->lens[i].sprite.scaleX) - dt * s_shrink);
        a = FMAX(0.0f, (float)Sprite_A(&self->lens[i].sprite) - dt * s_fade);
        alpha = (u32)a;
        if (x <= 0.0f || x + (float)Sprite_W(&self->lens[i].sprite) > fw || y <= 0.0f ||
            y + (float)Sprite_H(&self->lens[i].sprite) > fh || scale < g_lensDropMinScale || alpha == 0) {
            if (self->lensCount <= self->lensTarget) {
                if (!(RAND01() <= 0.5f || self->lensCount - 1 <= i)) {
                    x = (float)self->lens[i + 1].x + s * dx;
                    y = (float)self->lens[i + 1].y + s * dy;
                    scale = g_lensDropScale * RAND01();
                    alpha = 0xff;
                } else {
                    x = fw * RAND01();
                    y = fh * RAND01();
                    scale = g_lensDropScale * RAND01();
                    alpha = 0xff;
                }
            } else {
                if (i == self->lensCount - 1)
                    self->lensCount = self->lensCount - 1;
            }
        }
        LensDrop_SetPos(&self->lens[i], (s32)x, (s32)y);
        SpriteImage_SetScale(&self->lens[i].sprite, scale);
        SpriteImage_SetAlpha(&self->lens[i].sprite, alpha);
    }
    return GameObject_Tick(&self->base, dt);
}

/* the wind less the camera's motion (a fifth), turned into the view and
   made unit (VU0 in the original) */
static inline void ScreenRain_Wind(ScreenRain *self, const Camera *cam, const Vec4 *move,
                                   Vec4 *out)
{
    static float s_follow = 0.2f;               /* 0x004a7628, guarded */
    const Vec4 *m = (const Vec4 *)&cam->viewProj;
    Vec4 v;
    float k;

    v.x = self->wind.x - s_follow * move->x;
    v.y = self->wind.y - s_follow * move->y;
    v.z = self->wind.z - s_follow * move->z;
    out->x = m[0].x * v.x + m[1].x * v.y + m[2].x * v.z;
    out->y = m[0].y * v.x + m[1].y * v.y + m[2].y * v.z;
    out->z = m[0].z * v.x + m[1].z * v.y + m[2].z * v.z;
    k = RSQRTF(1.0f, out->x * out->x + out->y * out->y + out->z * out->z);
    out->x *= k;
    out->y *= k;
    out->z *= k;
}

/* a vertex's position as a vector (by value) */
static inline V4 PSXScreenVertex_Pos(const PSXScreenVertex *v)
{
    return *(const V4 *)&v->pos;
}

/* a screen object at depth z, marked for its update */
static inline void PSXScreenObject_SetDepth(PSXScreenObject *o, float z)
{
    o->depth = z;
    o->dirty = 1;
}

/* 0x0021a420 (2024 B) vtable slot 16 (paused: the children). The
   camera's motion since the last frame; the droplets all shown, each
   running with the wind (faster the faster the camera moves) and
   spreading from the centre; one off the screen or out of depth comes
   back at random; its tail 1.5 either side behind it; the children */
int ScreenRain_Render3D(ScreenRain *self)
{
    s32 w, h, cx, cy, i;
    float fw, fh, zoom;

    if (g_screenRainOff != 0)
        return 0;
    if (GAME()->base.base.paused != 0)
        return GameObject_Render3D(&self->base);
    w = 640;
    h = 448;
    cx = w >> 1;
    cy = h >> 1;
    fw = w;
    fh = h;
    V4 dir;
    Mat44 m = *(Mat44 *)g_renderer->camera->viewProj;
    V4 move = (V4 &)g_renderer->camera->pos - (V4 &)self->lastCameraPos;

    self->cameraMove = SQRTF(move.x * move.x + move.y * move.y + move.z * move.z);
    static float s_follow = 0.2f;               /* 0x004a7628, guarded */
    /* the wind less the camera's motion (a fifth), turned into the view */
    V4 rel = (V4 &)self->wind - move * s_follow;

    ((Vec4 *)m.row)[3].x = 0.0f;
    ((Vec4 *)m.row)[3].y = 0.0f;
    ((Vec4 *)m.row)[3].z = 0.0f;
    VU0_Transform(&dir, &rel, &m);
    dir = V4_Normalized(dir);
    static float s_speedUp = 0.1f;              /* 0x004a7630, guarded */
    dir.y = -dir.y;
    dir = dir * (1.0f + self->cameraMove * s_speedUp);
    self->dropCount = self->dropTarget;
    V4 pos, tail;

    zoom = 1.0f + self->cameraMove * 0.01f;
    for (i = 0; i < self->dropCount; i++) {
        float depth0 = self->drops[i].obj->depth;

        pos = PSXScreenVertex_Pos(PSXScreenObject_Vertex(self->drops[i].obj, 0));
        pos.x = cx + zoom * (pos.x - cx);
        pos.y = cy + zoom * (pos.y - cy);
        pos = pos + dir * self->drops[i].fall;
        pos.x += self->drops[i].driftX;
        pos.y += self->drops[i].driftY;
        float depth = depth0 + dir.z * self->drops[i].fall;
        if (self->dropCount <= self->dropTarget) {
            if (pos.x <= 0.0f || pos.x >= fw || pos.y <= 0.0f || pos.y >= fh || depth <= 1.0f ||
                depth > 1000.0f) {
                pos.x = fw * RAND01();
                pos.y = fh * RAND01();
                Droplet_Reset(&self->drops[i]);
            } else {
                PSXScreenObject_SetDepth(self->drops[i].obj, depth);
            }
        } else {
            self->dropCount--;
        }
        tail = pos + dir * self->drops[i].trail;
        tail.x += self->drops[i].driftX;
        tail.y += self->drops[i].driftY;
        tail.x = cx + zoom * (tail.x - cx);
        tail.y = cy + zoom * (tail.y - cy);
        static float s_tailHalf = 1.5f;         /* 0x004a7638, guarded */
        PSXScreenVertex_SetXY(PSXScreenObject_Vertex(self->drops[i].obj, 0), pos.x, pos.y);
        PSXScreenVertex_SetXY(PSXScreenObject_Vertex(self->drops[i].obj, 1), tail.x - s_tailHalf,
                              tail.y + s_tailHalf);
        PSXScreenVertex_SetXY(PSXScreenObject_Vertex(self->drops[i].obj, 2), tail.x + s_tailHalf,
                              tail.y + s_tailHalf);
        PSXScreenObject_Update(self->drops[i].obj);
    }
    self->lastCameraPos = g_renderer->camera->pos;
    return GameObject_Render3D(&self->base);
}

/* 0x0021ac10 (404 B) the video card's pre-flip (paused: the children
   drawn, as the original): each drop on the lens reads the frame under it
   back (640 wide, 32-bit) and bends it with a mask */
int ScreenRain_PreFlip(ScreenRain *self)
{
    s32 i;
    s32 fbp;

    if (g_screenRainOff != 0)
        return 0;
    if (GAME()->base.base.paused != 0)
        return GameObject_Render3D(&self->base);
    static s32 s_unused = -1;                   /* 0x004a7640, guarded */

    (void)s_unused;
    fbp = PSXVideoCard_GetDrawFbp(g_videoCard) << 5;
    for (i = 0; i < self->lensCount; i++) {
        LensDrop *l;

        l = &self->lens[i];
        TextureTransfer_ReadVramSync(g_textureCache->readXfer,
                                     (void *)((u32)l->pixels | 0x30000000), fbp, 640,
                                     l->sprite.width, l->sprite.height,
                                     l->x - (l->sprite.width >> 1), l->y - (l->sprite.height >> 1),
                                     0, 4);
    }
    for (i = 0; i < self->lensCount; i++) {
        s32 m;

        m = i % self->maskCount;
        LensDrop_Bend(&self->lens[i], self->masksAlpha[m], self->masksLight[m],
                      self->masksDark[m]);
        LensDrop_Place(&self->lens[i]);
    }
    return 1;
}

/* 0x0021adb0 (8 B) VideoPreFlipObject slot 1: this - 0x30 */
int ScreenRain_PreFlipThunk(VideoPreFlipObject *preFlip)
{
    return ScreenRain_PreFlip((ScreenRain *)((u8 *)preFlip - 0x30));
}

/* 0x0021adc0 (8 B) VideoPreFlipObject slot 0 */
ScreenRain *ScreenRain_DtorThunk(VideoPreFlipObject *preFlip, short flag)
{
    return ScreenRain_dtor((ScreenRain *)((u8 *)preFlip - 0x30), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *VideoPreFlipObject_typeinfo[2] = { "VideoPreFlipObject", 0 };  /* 0x0042bde8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042be00 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042be18 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042be28 */
static const void *ScreenRain_typeinfo_bases[] = {           /* 0x0042be30 */
    (void *)VideoPreFlipObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ScreenRain_typeinfo[2] = { "ScreenRain", ScreenRain_typeinfo_bases };          /* 0x0042be50 */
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
void *ScreenRain_vtable[] = {                 /* 0x004577a0 */
    (void *)ScreenRain_typeinfo, 0, (void *)ScreenRain_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ScreenRain_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ScreenRain_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *ScreenRain_vtable_30[] = {              /* 0x00457814 */
    (void *)ScreenRain_typeinfo, (void *)-48, (void *)ScreenRain_DtorThunk, (void *)ScreenRain_PreFlipThunk,
    (void *)ScreenRain_PreFlip,
};
