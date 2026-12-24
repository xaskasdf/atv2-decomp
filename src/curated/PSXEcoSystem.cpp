/* PSXEcoSystem.cpp - curated reconstruction of TU "PSXEcoSystem.cpp"
 * (0x2fdf60-0x2ff35f, asserts at 0x43cc60): the vegetation's PS2 drawing
 * (see curated/eco_system.h). The EcoSystem (EcoSystem.cpp) makes the
 * packets and calls these from Init, PrepareGeom and Render3D: a model
 * drawn gets its own packet (its matrix, the model's scale, the fade as
 * the alpha test's reference and the ambient light) queued on its type's
 * shader; the sprites go in one DmaRenderItem a list, ten words each (the
 * position, the fade, the size codes and the type), drawn with a packet of
 * VU1 constants (the camera, the sprites lit from three sides, the types'
 * texture and size ranges) and, for the fading ones, a GS state with the
 * Z writes off. QuadzillaEventObjective.cpp ends before it; ResourcePack.cpp
 * follows at 0x2ff360.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/vu0.h"
#include "curated/vcall.h"
#include "curated/eco_system.h"
#include "curated/light.h"              /* g_lightManager */
#include "curated/psx_camera.h"         /* PSXCamera */

extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern u32   g_dat_00408360;                    /* the data the tables' entries take */
extern float sqrtf(float x);                                                    /* (rsqrt.s) */

static const char kFile[] = "PSXEcoSystem.cpp";

/* the vector header (static initializer 0x00450470) */
#include "curated/v4.h"
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9730 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9740 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9750 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a9760 (not used) */

#define GEOM_SLOT_SET_MATERIAL  0x0c    /* (this, name, params) */
#define UNCACHED(p)             ((void *)(((u32)(p) & 0x0fffffff) | 0x20000000))

/* the A+D values */
#define ECO_TEST_ALPHA          0x5800d /* alpha test GREATER (the reference at bit 4),
                                           depth test GEQUAL */
#define ECO_TEST_FADE           0x5801d /* the same, reference 1 */
#define ECO_ZBUF_ZMSK           (1ULL << 32)

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* xyz made unit (the origin for a zero vector) */
static inline void Vec4_Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float len2 = (v->x * v->x + v->y * v->y) + v->z * v->z;
    float inv;

    if (0.0f == len2) {
        *v = s_origin;
    } else {
        inv = RSQRTF(1.0f, len2);
        v->x = v->x * inv;
        v->y = v->y * inv;
        v->z = v->z * inv;
    }
#endif
}

/* xyz . xyz (VU0) */
static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return (a->x * b->x + a->y * b->y) + a->z * b->z;
#endif
}

/* 0x002fdf60 (472 B) a model's packet: the matrix, the scale and the
   ambient light are filled when drawn */
void *PSXEcoSystem_MakeModelPacket(void)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, sizeof(EcoModelPacket), kFile, 38);
    u32 *p;
    GifTag *gif;

    memset(tag, 0, sizeof(EcoModelPacket));
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(1, 0x29);
    p[7] = 0;                                   /* the flags' last word */
    p[11] = VIF_UNPACK_V4_32(4, 0);             /* the matrix */
    p[31] = VIF_UNPACK_V4_32(1, 0x2a);          /* the scale */
    p[32] = 0x38000100;
    p[33] = 0x3c010204;
    p[34] = 0x3a001002;
    p[39] = VIF_UNPACK_V4_32(2, 0x320);
    gif = (GifTag *)(p + 40);
    *(VU0Qword *)(gif) = 0;
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 1;
    gif->NLOOP = 1;
    gif->REGS0 = GIF_REG_AD;
    ((u64 *)p)[22] = ECO_TEST_ALPHA;
    ((u64 *)p)[23] = SCE_GS_TEST_1;
    p[48] = VIF_MSCAL(0);
    p[51] = VIF_UNPACK_V4_32(1, 0x1b);
    *(Vec4 *)(p + 52) = g_lightManager->ambient;
    p[56] = VIF_MSCAL(0x10);
    p[57] = VIF_FLUSHE;
    p[58] = VIF_BASE(0x99);
    p[59] = VIF_OFFSET(0x1b3);
    INIT_REF_TAG(tag, 0xf);
    return tag;
}

/* 0x002fe140 (912 B) the sprites' packet: the GIF tag of a sprite (a fan
   of six vertices), the position step, and for each of the first 16
   types its texture and size ranges (the camera's parts are
   BeginSprites') */
void *PSXEcoSystem_MakeSpritePacket(EcoSystem *eco)
{
    DmaTag *tag;
    u32 *p;
    GifTag *gif;
    s32 types = 0;
    s32 n;
    s32 size;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (eco->types[i] != NULL)
            types++;
    }
    n = types * 3;
    size = (n + 0x13) * 16 + 16;
    tag = (DmaTag *)Mem_AllocAligned(0x40, size, kFile, 135);
    memset(tag, 0, size);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(16, 0x2e);
    gif = (GifTag *)(p + 36);
    *(VU0Qword *)(gif) = 0;
    gif->EOP = 1;
    gif->PRE = 1;
    gif->PRIM = 0x7d;                   /* TRIFAN, IIP TME FGE ABE */
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZF2;
    gif->NLOOP = 6;
    ((float *)p)[40] = 1.0f;                    /* the colour (1, 1, 1, 0) */
    ((float *)p)[41] = 1.0f;
    ((float *)p)[42] = 1.0f;
    ((float *)p)[43] = 0.0f;
    ((float *)p)[47] = g_ecoSystem->posScale;   /* the facing's w: the position step */
    ((float *)p)[64] = 2e-5f;
    ((float *)p)[65] = -16.0f;
    ((float *)p)[66] = g_renderer->vuConstZ;    /* the fog's end */
    ((float *)p)[67] = g_renderer->vuConstW;
    p[68] = VIF_FLUSH;
    p[69] = VIF_BASE(0);
    p[70] = VIF_OFFSET(0);
    p[71] = VIF_UNPACK_V4_32(n, 0x300);
    p += 72;                                    /* the types' table */
    for (i = 0; i < 16; i++) {
        if (eco->types[i] == NULL)
            continue;
        ((float *)p)[0] = eco->types[i]->field_1b8;
        ((float *)p)[1] = eco->types[i]->field_1c8;
        ((float *)p)[2] = eco->types[i]->field_1bc;
        ((float *)p)[3] = eco->types[i]->baseOffset;
        ((float *)p)[4] = eco->types[i]->field_1c0;
        ((float *)p)[5] = eco->types[i]->field_1c4;
        p[6] = 0;
        p[7] = 0;
        ((float *)p)[8] = eco->types[i]->width0;
        ((float *)p)[9] = (eco->types[i]->widthHi - eco->types[i]->width0) / 128.0f;
        ((float *)p)[10] = eco->types[i]->height0;
        ((float *)p)[11] = (eco->types[i]->height0 - eco->types[i]->heightLo) / 128.0f;
        p += 12;
    }
    p[0] = VIF_MSCAL(0xb0);
    p[1] = VIF_FLUSHE;
    p[2] = VIF_BASE(0x99);
    p[3] = VIF_OFFSET(0x124);
    INIT_REF_TAG(tag, (size - sizeof(DmaTag)) / 16);
    return tag;
}

/* 0x002fe4d0 (416 B) the fading sprites' GS state: the Z buffer not
   written and the alpha test's reference 1 */
void *PSXEcoSystem_MakeFadePacket(void)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, 0x60, kFile, 246);
    u32 *p;
    GifTag *gif;

    memset(tag, 0, 0x60);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(2, 0x320);
    gif = (GifTag *)(p + 4);
    *(VU0Qword *)(gif) = 0;
    gif->FLG = GIF_PACKED;
    gif->EOP = 1;
    gif->NREG = 2;
    gif->NLOOP = 1;
    gif->REGS0 = GIF_REG_AD;
    gif->REGS1 = GIF_REG_AD;
    ((u64 *)p)[4] = (s64)PSXVideoCard_GetZbp(g_videoCard) | (s64)PSXVideoCard_GetZpsm(g_videoCard) << 24 | ECO_ZBUF_ZMSK;
    ((u64 *)p)[5] = SCE_GS_ZBUF_1;
    ((u64 *)p)[6] = ECO_TEST_FADE;
    ((u64 *)p)[7] = SCE_GS_TEST_1;      /* (the UNPACK takes the tag and ZBUF only) */
    p[16] = VIF_MSCAL(0);
    INIT_REF_TAG(tag, 5);
    return tag;
}

/* 0x002fe670 (156 B) a geometry of the material named (the sprites'),
   its packet a DmaRenderItem */
PSXSurfaceGeometry *PSXEcoSystem_MakeGeometry(EcoSystem *eco, const char *name)
{
    PSXSurfaceGeometry *g = (PSXSurfaceGeometry *)Mem_New(0x2c, kFile, 297);
    DmaRenderItem *item;

    (void)eco;
    if (g != NULL)
        g = PSXSurfaceGeometry_ctor(g);
    VIRTUAL_CALL(g, vptr, GEOM_SLOT_SET_MATERIAL, int (*)(PSXSurfaceGeometry *, const char *, u32))(
        g, name, g_dat_00408360);       /* (g not checked) */
    item = (DmaRenderItem *)Mem_New(0x30, kFile, 300);
    if (item != NULL)
        item = DmaRenderItem_ctor(item);
    g->packet = (DmaTag *)item;
    return g;
}

/* 0x002fe710 (792 B) an instance drawn as its type's model: the packet's
   flags, the matrix (turned to the facing it had when it became a model,
   its size codes' width and height), the model's scale, the fade (64 at
   alpha 16, less as the sprite fades in) and the ambient light; queued on
   the type's shader. 1 */
int PSXEcoSystem_DrawModel(EcoInstance *in, void *packet)
{
    u32 *p = (u32 *)UNCACHED(((EcoModelPacket *)packet)->flags);
    EcoType *t = g_ecoSystem->types[in->type];
    Vec4 m[4];
    float s;
    float h;
    float c;
    float sn;
    float fade;
    s32 ref;

    *p = 2;
    *p = *p | ((in->partial != 0) ? 5 : 0);
    *p = *p | (BIT_OF(t->model->base.flags172, 0, 6) << 6);
    p += 8;                                     /* the matrix */
    s = t->invWidth * EcoType_Width(t, in->width) * 3.051851e-05f;   /* (1 / 32767) */
    h = t->invHeight * EcoType_Height(t, in->height);
    c = (float)in->faceX * s;
    sn = (float)in->faceZ * s;
    m[0].y = 0.0f;
    m[0].w = 0.0f;
    m[1].x = 0.0f;
    m[1].y = h;
    m[1].z = 0.0f;
    m[1].w = 0.0f;
    m[2].y = 0.0f;
    m[2].w = 0.0f;
    m[0].z = sn;
    m[0].x = c;
    m[2].z = c;
    m[2].x = -sn;
    m[3].x = (float)in->pos[0] * g_ecoSystem->posScale;
    m[3].y = (float)in->pos[1] * g_ecoSystem->posScale;
    m[3].z = (float)in->pos[2] * g_ecoSystem->posScale;
    m[3].w = 1.0f;
    Mat44_CopyQ(p, m);
    ((EcoModelPacket *)packet)->scale.x = t->model->base.scale.x;
    ((EcoModelPacket *)packet)->scale.y = t->model->base.scale.y;
    ((EcoModelPacket *)packet)->scale.z = t->model->base.scale.z;
    ((EcoModelPacket *)packet)->scale.w = 1.0f / t->model->base.scale.x;
    fade = 64.0f - (float)((u8)in->alpha - 16) * 1.3333334f;
    if (!(fade <= 64.0f))
        fade = 64.0f;
    FTOI_STORE(ref, fade);
    ((EcoModelPacket *)packet)->test[0] = (u64)(s64)ref << 4 | ECO_TEST_ALPHA;
    ((EcoModelPacket *)packet)->ambient = g_lightManager->ambient;
    ((EcoModelPacket *)packet)->ambient.w = fade;
    PSXSurfaceShaderList_Queue(t->shader, t->parts, (DmaTag *)((EcoModelPacket *)packet), NULL, NULL, NULL);
    return 1;
}

/* a sprite side's light: the ambient, the sun's colour added by how much
   the side faces it (clamped to 127); alpha 64 */
static inline void PSXEcoSystem_LightSide(EcoSpriteLight *out, const Vec4 *normal, const Vec4 *sunDir,
                                   const Vec4 *ambient, const Vec4 *sun)
{
    float d = -Dot3(normal, sunDir);
    const Vec4 *amb = ambient;          /* the copy's source, taken before the test: its one use is in
                                           another block, so the address stays in a register (the
                                           sums below read the caller's vector straight from the frame) */
    float r, g, b;

    if (d < 0.0f) {
        *(Vec4 *)out = *amb;
    } else {
        r = ambient->x + d * sun->x;
        g = ambient->y + d * sun->y;
        b = ambient->z + d * sun->z;
        if (!(r <= 127.0f))
            r = 127.0f;
        out->r = r;
        if (!(g <= 127.0f))
            g = 127.0f;
        out->g = g;
        if (!(b <= 127.0f))
            b = 127.0f;
        out->b = b;
    }
    out->a = 0x40;
}

#include "curated/v4.h"

/* a -= b over x, y, z (inlined) */
static inline V4 &operator-=(V4 &a, const V4 &b)
{
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    return a;
}

/* v at length 1 (zero: the origin) in C, rsqrt.s through memory (inlined) */
static inline void Vec4_Normalize3C(Vec4 *v)
{
    float len2 = (v->x * v->x + v->y * v->y) + v->z * v->z;
    float inv;

    if (0.0f == len2) {
        *v = s_origin;
    } else {
        inv = RSQRTF(1.0f, len2);
        v->x = v->x * inv;
        v->y = v->y * inv;
        v->z = v->z * inv;
    }
}

/* 0x002fea30 (1824 B) the sprites' packet brought to the camera: its
   matrices, its level direction, the lights of a sprite's two sides
   (turned a tenth toward the camera) and middle from the sun's level
   direction, its position and the renderer's constants */
void PSXEcoSystem_BeginSprites(EcoSystem *eco)
{
    EcoSpritePacket *pk = (EcoSpritePacket *)eco->spritePacket;
    PSXCamera *cam = (PSXCamera *)g_renderer->camera;
    Vec4 *q = pk->worldToScreen;                /* the packet filled in order */
    float inv;

    Mat44_CopyQ(q, cam->field_2e0);
    q += 4;
    Mat44_CopyQ(q, cam->projScreen);
    q += 6;
    {
        float one = 1.0f;

        inv = RSQRTF(one, cam->base.dir.x * cam->base.dir.x + cam->base.dir.z * cam->base.dir.z);
    }
    q->x = cam->base.dir.z * inv;               /* facing */
    q->z = cam->base.dir.x * inv;
    q++;

    Vec4 side0;
    Vec4 side1;
    Vec4 back;
    Vec4 sunDir;
    Vec4 ambient;
    Vec4 sunColor;

    VU0_SET_DEFAULT(&side0);
    VU0_SET_DEFAULT(&side1);
    VU0_SET_DEFAULT(&back);
    side0.x = -cam->base.dir.z;
    side0.y = 0.0f;
    side0.z = cam->base.dir.x;
    side1.x = cam->base.dir.z;
    side1.y = 0.0f;
    side1.z = -cam->base.dir.x;
    back.x = -cam->base.dir.x;
    back.y = 0.0f;
    back.z = -cam->base.dir.z;
    *(V4 *)&side0 -= *(V4 *)&back * 0.1f;
    *(V4 *)&side1 -= *(V4 *)&back * 0.1f;
    Vec4_Default(&sunDir);
    sunDir.x = g_lightManager->sun->desc.direction[0];
    sunDir.y = 0.0f;
    sunDir.z = g_lightManager->sun->desc.direction[2];
    Vec4_Normalize3C(&sunDir);
    Vec4_Normalize3C(&side0);
    Vec4_Normalize3C(&side1);
    Vec4_Normalize3C(&back);

    VEC4_COPY_SQD(&ambient, &g_lightManager->ambient);
    sunColor.x = g_lightManager->sun->desc.diffuse[0];
    sunColor.y = g_lightManager->sun->desc.diffuse[1];
    sunColor.z = g_lightManager->sun->desc.diffuse[2];
    PSXEcoSystem_LightSide((EcoSpriteLight *)q, &side0, &sunDir, &ambient, &sunColor);
    q++;
    PSXEcoSystem_LightSide((EcoSpriteLight *)q, &back, &sunDir, &ambient, &sunColor);
    q++;
    PSXEcoSystem_LightSide((EcoSpriteLight *)q, &side1, &sunDir, &ambient, &sunColor);
    q++;

    q->x = g_renderer->camera->pos.x;           /* eye */
    q->y = g_renderer->camera->pos.y;
    q->z = g_renderer->camera->pos.z;
    q++;
    ((float *)q)[2] = g_renderer->vuConstZ;     /* fogEnd */
    ((float *)q)[3] = g_renderer->vuConstW;
}

/* 0x002ff150 (520 B) the sprites listed into geom's DmaRenderItem: per
   sprite an UNPACK of two quadwords (the position, the fade (0 to 64),
   the width, height and width codes, the type's quadword index) and an
   MSCNT; queued on the sprites' shader with the sprites' packet and the
   fading ones' GS state (NULL: none) */
void PSXEcoSystem_DrawSprites(EcoSystem *eco, EcoInstance **list, s32 n, PSXSurfaceGeometry *geom,
                              void *spritePacket, void *fadePacket)
{
    DmaRenderItem *item = (DmaRenderItem *)geom->packet;
    u32 *p;
    s32 i;
    EcoInstance *in;
    s32 fade;

    DmaRenderItem_Init(item, 1, n * 12 + 4);
    DmaRenderItem_AddWord(item, VIF_FLUSHE);
    p = item->data + item->used;
    for (i = 0; i < n; i++) {
        in = list[i];
        p[0] = VIF_UNPACK_V4_32(2, 0);
        p[1] = in->pos[0];
        p[2] = in->pos[1];
        p[3] = in->pos[2];
        FTOI_STORE_S(fade, ((float)(u8)in->alpha * 1.3333334f));
        p[4] = (fade < 0x40) ? fade : 0x40;
        p[5] = (s32)in->width;
        p[6] = (s32)in->height;
        p[7] = (s32)in->width;
        p[8] = in->type * 3;
        p[9] = 0x17000000;              /* MSCNT */
        p += 10;
    }
    *p = VIF_FLUSH;
    item->used += n * 10 + 1;
    DmaRenderItem_Close(item);
    PSXSurfaceShaderList_Queue((PSXSurfaceShaderInstance *)eco->spriteShader, geom,
                               (DmaTag *)spritePacket,
                               (fadePacket != NULL) ? (DmaTag *)fadePacket : NULL, NULL, NULL);
    geom->statA = n * 6;
    geom->statB = n;
}
