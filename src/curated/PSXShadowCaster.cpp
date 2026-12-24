/* PSXShadowCaster.cpp - curated reconstruction of the assert-less code
 * between QuadzillaAudio.cpp and PSXSprite.cpp (0x2ce370-0x2ce7cf; the
 * name is ours, after its classes - the string "bad ASCII code" and the
 * typeinfo names "PSXShadowCaster" and "ShadowCaster" sit between the two
 * TUs' strings): the ASCII to Shift-JIS conversion the memory card titles
 * use, and the shadow casters (curated/projected_shadow.h) - ShadowCaster
 * and the PSXShadowCaster a ProjectedShadow makes, which draws its model's
 * parts (those the shadow does not exclude) with the shadow's material.
 *
 * Checked against the disassembly.
 */
#include "curated/projected_shadow.h"
#include "curated/vtables.h"
#include "curated/renderable_object.h"  /* RenderableObject, LodLevel, PSXRenderableObject */
#include "curated/psx_render.h"         /* PSXSurfaceGeometry, Mem_Delete, strlen */

extern int   printf(const char *fmt, ...);                                       /* 0x0036dd28 */
extern int   PSXRenderableObject_UpdatePackets(PSXRenderableObject *self);      /* 0x001b1f10 */
extern void  PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                                       const float (*lod)[2], s32 animKey, int singlePass,
                                       s32 materialOverride);                   /* 0x001bd690 */

#define SHADOWCASTER_VTABLE     (ShadowCaster_vtable)
#define PSXSHADOWCASTER_VTABLE  (PSXShadowCaster_vtable)

/* a Shift-JIS code and the ASCII character it stands for */
typedef struct SjisPair {
    u16         sjis;               /* +0x0 */
    u16         ascii;              /* +0x2 */
} SjisPair;

/* the punctuation, in ASCII order (0x20-0x2f, 0x3a-0x40, 0x5b-0x60,
   0x7b-0x7e) */
static const SjisPair s_sjisSymbols[33] = {     /* 0x004086a0 */
    { 0x8140, ' ' }, { 0x8149, '!' }, { 0x8168, '"' }, { 0x8194, '#' }, { 0x8190, '$' },
    { 0x8193, '%' }, { 0x8195, '&' }, { 0x8166, '\'' }, { 0x8169, '(' }, { 0x816a, ')' },
    { 0x8196, '*' }, { 0x817b, '+' }, { 0x8143, ',' }, { 0x817c, '-' }, { 0x8144, '.' },
    { 0x815e, '/' }, { 0x8146, ':' }, { 0x8147, ';' }, { 0x8171, '<' }, { 0x8181, '=' },
    { 0x8172, '>' }, { 0x8148, '?' }, { 0x8197, '@' }, { 0x816d, '[' }, { 0x818f, '\\' },
    { 0x816e, ']' }, { 0x814f, '^' }, { 0x8151, '_' }, { 0x8165, '`' }, { 0x816f, '{' },
    { 0x8162, '|' }, { 0x8170, '}' }, { 0x8150, '~' },
};

/* the runs: digits, capitals, small letters (each run's first) */
static const SjisPair s_sjisRuns[3] = {         /* 0x00408728 */
    { 0x824f, '0' }, { 0x8260, 'A' }, { 0x8281, 'a' },
};

/* 0x002ce370 (344 B) c's full-width Shift-JIS code; 0 (and a complaint)
   for one outside the printable ASCII */
u16 AsciiToSjisChar(u8 c)
{
    u8 run;
    u8 skip = 0;
    u16 r;

    if (0x20 <= c && c <= 0x2f) {
        skip = 1;
    } else if (0x30 <= c && c <= 0x39) {
        run = 0;
    } else if (0x3a <= c && c <= 0x40) {
        skip = 0xb;
    } else if (0x41 <= c && c <= 0x5a) {
        run = 1;
    } else if (0x5b <= c && c <= 0x60) {
        skip = 0x25;
    } else if (0x61 <= c && c <= 0x7a) {
        run = 2;
    } else if (0x7b <= c && c <= 0x7e) {
        skip = 0x3f;
    } else {
        printf("bad ASCII code 0x%x\n", c);
        return 0;
    }
    if (skip)
        r = s_sjisSymbols[(c - 0x20) - (skip - 1)].sjis;
    else
        r = (c + s_sjisRuns[run].sjis - s_sjisRuns[run].ascii) & 0xffff;
    return r;
}

/* 0x002ce4d0 (164 B) src in full-width Shift-JIS (high byte first) into
   dst, a 0 to end */
void AsciiToSjis(const char *src, char *dst)
{
    u16 code;
    s32 i;
    s32 n = (s32)strlen(src);

    for (i = 0; i < n; i++) {
        code = AsciiToSjisChar((u8)src[i]);
        ((u16 *)dst)[i] = (u16)(((code >> 8) & 0xff) | ((code & 0xff) << 8));
    }
    ((u16 *)dst)[i] = 0;
}

/* 0x002ce580 (40 B) model's caster at its first level */
ShadowCaster *PSXShadowCaster_ctor(ShadowCaster *self, RenderableObject *model)
{
    self->vptr = SHADOWCASTER_VTABLE;
    self->model = model;
    self->lod = 0;
    self->vptr = PSXSHADOWCASTER_VTABLE;
    return self;
}

/* 0x002ce5b0 (76 B) vtable slot 0 */
ShadowCaster *ShadowCaster_dtor(ShadowCaster *self, short flag)
{
    if (self != NULL) {
        self->vptr = SHADOWCASTER_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ce600 (96 B) vtable slot 0 */
ShadowCaster *PSXShadowCaster_dtor(ShadowCaster *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXSHADOWCASTER_VTABLE;
        if (self != NULL)
            self->vptr = SHADOWCASTER_VTABLE;                   /* ~ShadowCaster, inlined */
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

#define SC_GEOM(level, k)       ((PSXSurfaceGeometry *)((u8 *)(level)->parts + (k) * 0x2c))

/* 0x002ce660 (352 B) vtable slot 1: the model's parts at the caster's
   level (its packets brought up to date first) drawn with the shadow's
   material, those whose material the shadow excludes left out; a skinned
   model's each with its bone set's packet */
void PSXShadowCaster_Draw(ShadowCaster *self, ProjectedShadow *shadow)
{
    RenderableObjectData *data = self->model->data;
    LodLevel *level = &data->levels[self->lod];
    s32 material = shadow->materialId;
    s32 skinned;
    s32 k;

    if (!(self->model->node.flags151 & 1))
        PSXRenderableObject_UpdatePackets((PSXRenderableObject *)self->model);
    skinned = (data->skin != NULL) ? data->skin->count : 0;
    for (k = 0; k < level->partCount; k++) {
        if (!ProjectedShadow_Accepts(shadow, (void *)self->model->materialIds[SC_GEOM(level, k)->materialId]))
            continue;
        if (skinned != 0)
            PSXSurfaceGeometry_Submit(SC_GEOM(level, k),
                                      ((DmaTag **)((PSXRenderableObject *)self->model)->packets)[SC_GEOM(level, k)->field_e],
                                      (const float (*)[2])self->model->lodTables, (s32)self, 0, material);
        else
            PSXSurfaceGeometry_Submit(SC_GEOM(level, k), (DmaTag *)((PSXRenderableObject *)self->model)->packets,
                                      (const float (*)[2])self->model->lodTables, (s32)self, 0, material);
    }
}

/* 0x002ce7c0 (8 B) vtable slot 1: nothing to draw */
void ShadowCaster_Draw(ShadowCaster *self, ProjectedShadow *shadow)
{
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ShadowCaster_typeinfo[2] = { "ShadowCaster", 0 };        /* 0x004393e0 */
static const void *PSXShadowCaster_typeinfo_bases[] = {      /* 0x004393e8 */
    (void *)ShadowCaster_typeinfo, 0, 0, 0,
};
static const void *PSXShadowCaster_typeinfo[2] = { "PSXShadowCaster", PSXShadowCaster_typeinfo_bases };     /* 0x004393f8 */
void *PSXShadowCaster_vtable[] = {            /* 0x0045e490 */
    (void *)PSXShadowCaster_typeinfo, 0, (void *)PSXShadowCaster_dtor, (void *)PSXShadowCaster_Draw,
    (void *)ShadowCaster_Set,
};
void *ShadowCaster_vtable[] = {               /* 0x0045e4b0 */
    (void *)ShadowCaster_typeinfo, 0, (void *)ShadowCaster_dtor, (void *)ShadowCaster_Draw,
    (void *)ShadowCaster_Set,
};
