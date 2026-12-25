/* PSXScreenObjects.cpp - curated reconstruction of TU "PSXScreenObjects.cpp"
 * (0x2b4710-0x2b706f, its name at 0x437770): the screen objects
 * (curated/text_overlay.h) - ScreenObject, a material's textured rectangle
 * (a PSXDynamicImageIcon; its texture animation frozen or restarted
 * through the material's callback); PSXScreenText (vtable 0x45d910), a
 * line of text in a font (a PSXDynamicTextIcon); PSXScreenObject, a
 * polygon of screen vertices (strips, triangles, lines, ribbons) sent in
 * batches of 72 vertices to a VU1 program (MSCAL 0xb0). PSXScreenText's
 * inline accessors close the TU.
 * QuadzillaUIWidgets.cpp ends before it; IKChain.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/text_overlay.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/icon.h"               /* PSXDynamicImageIcon_*, PSXDynamicTextIcon_*, IconQuad */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/screen_text_font.h"   /* ScreenTextFont */
#include "curated/psx_video_card.h"     /* PSXVideoCard (zmask) */
#include "curated/camera.h"             /* Camera (vpW, vpH) */
#include "curated/psx_render.h"         /* Mem_*, strcpy, g_materialTable, g_renderer */
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                       /* 0x00370160 */
extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                                       const float (*lod)[2], s32 animKey, int singlePass,
                                       s32 materialOverride);                   /* 0x001bd690 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368 */
extern s32   g_drawScreenObjects;               /* 0x00408680 the PSXScreenObjects drawn */

static const char kFile[] = "PSXScreenObjects.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_drawScreenObjects = 1;                        /* 0x00408680 */

#define PSXSCREENTEXT_VTABLE    (PSXScreenText_vtable)
#define RT_CALL(slot, T)        VIRTUAL_CALL(g_renderer, vtbl50, (slot), T)
#define ICON_CALL(i, slot, T)   VIRTUAL_CALL(((Icon *)(i)), vptr, (slot), T)
#define GEOM_LOAD(g, name, params) \
    VIRTUAL_CALL((g), vptr, 0xc, void (*)(PSXSurfaceGeometry *, const char *, void *))(g, name, params)
#define MATERIAL_OF(id)         ((PSXSurfaceMaterial *)g_materialTable->entries[id].object)
#define ICON_GEOM(o)            (((PSXImageIcon *)(o)->geom)->base.data)

/* the transformed points of the PSXScreenObject drawn (0x004a7db0) */
static V4    s_points[300];        /* 0x004a7db0 (V4's constructor: the static initializer 0x0044fdd0) */

/* depth: < 0 the distance itself, else from the far end of the depth
   range (inlined) */
static inline float ScreenDepth(float depth)
{
    if (depth < 0.0f)
        return -depth;
    return (float)g_videoCard->zmask - depth;
}

/* 0x002b4710 (132 B) the material's texture animation callback: 2 restarts
   it (and lets it run), 1 freezes it at the frame now */
int ScreenObject_AnimCallback(void *arg, struct ShaderAnim *anim)
{
    ScreenObject *self = (ScreenObject *)arg;
    int ret = 1;

    switch (self->animState) {
    case 0:
        return ret;
    case 1:
        anim->layerFrame[0]->lastTimeMs = GAMECFG_S32(0x234);
        ret = 0;
        break;
    case 2:
        anim->layerFrame[0]->frame = 0.0f;
        BIT_OF(anim->layerFrame[0]->flags, 0, 3) = 0;
        anim->layerFrame[0]->lastTimeMs = -1;
        self->animState = 0;
        break;
    }
    return ret;
}

/* 0x002b47a0 (76 B) the callback set on its material */
void ScreenObject_HookAnim(ScreenObject *self)
{
    PSXSurfaceMaterial *m = ((PSXSurfaceMaterial **)((u8 *)g_materialTable->entries + 4))[(ICON_GEOM(self)->materialId) * 4];

    if (m != NULL)
        SurfaceMaterial_SetAnimCallback(m, ScreenObject_AnimCallback, self);
}

/* 0x002b47f0 (188 B) white, opaque, at depth 1, the whole texture */
ScreenObject *ScreenObject_ctor(ScreenObject *self)
{
    self->geom = NULL;
    self->x = 0.0f;
    self->y = 0.0f;
    self->w = 0.0f;
    self->h = 0.0f;
    self->alpha = 0xff;
    self->field_14 = (s32)self->alpha << 24 | 0xffffff;
    self->depth = 1.0f;
    self->rect[0] = 0.0f;
    self->rect[1] = 1.0f;
    self->rect[2] = 0.0f;
    self->rect[3] = 1.0f;
    BIT_OF(self->flags40, 0, 0) = 0;
    self->field_2c = 1.0f;
    self->angle = 0.0f;
    self->pivotX = self->x;
    self->pivotY = self->y;
    BIT_OF(self->flags40, 0, 1) = 0;
    BIT_OF(self->flags40, 0, 2) = 0;
    self->animState = 0;
    self->animHooked = 0;
    return self;
}

/* 0x002b48b0 (112 B) its icon deleted */
ScreenObject *ScreenObject_dtor(ScreenObject *self, short flag)
{
    PSXImageIcon *icon;

    if (self != NULL) {
        icon = (PSXImageIcon *)self->geom;
        if (icon != NULL && icon != NULL)
            ICON_CALL(icon, ICON_SLOT_DTOR, void (*)(PSXImageIcon *, short))(icon, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b4920 (680 B) at (x, y), material's icon; its size the texture's
   (the frame buffers' 1024 x 512; without a texture the .psm's
   "ShaderPass_1" "TextureWidth"/"TextureHeight") */
ScreenObject *ScreenObject_Setup(ScreenObject *self, const char *material, float x, float y,
                                 s32 sprite)
{
    IconQuad quad;
    ParameterBlock pb;
    char name[0x108];
    char *p;
    char *dot;
    PSXTexMap *tex;
    void *mem;
    s32 id;
    s16 texId;
    float w;
    float h;

    self->x = x;
    self->y = y;
    BIT_OF(self->flags40, 0, 1) = sprite;
    IconQuad_ctor(&quad);
    mem = Mem_New(0x14, kFile, 152);
    if (mem != NULL)
        mem = (__typeof__(mem))(PSXSurfaceGeometry **)PSXDynamicImageIcon_ctor((PSXImageIcon *)mem);
    self->geom = (__typeof__(self->geom))mem;
    PSXDynamicImageIcon_Set((PSXImageIcon *)self->geom, material, &quad);
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    id = ICON_GEOM(self)->materialId;
    texId = MATERIAL_OF(id)->passes[0]->texId[0];
    w = 0.0f;
    h = 0.0f;
    if (texId == -1)
        BIT_OF(self->flags40, 0, 2) = 1;
    if (texId != -1 && texId != -2 && texId != -3 && texId != -4) {
        tex = (PSXTexMap *)g_textureTable->entries[texId].object;
        w = (float)tex->width;
        h = (float)tex->height;
        goto done;
    }
    if (texId == -3 || texId == -4) {
        w = 1024.0f;
        h = 512.0f;
    } else {
        ParameterBlock_ctor(&pb);
        strcpy(name, g_materialTable->entries[id].name);
        {
            char *s;

            p = name;
            s = p;
            for (; *p++ != '\0';)
                ;
            dot = p;
            do {
                dot--;
            } while (dot != s && *dot != '.');
            dot = (*dot == '.') ? dot : NULL;
        }
        if (!(dot == NULL))
        strcpy(dot, ".psm");
    else
        strcat(name, ".psm");
    if (ParameterBlock_Open(&pb, name, 0)) {
        ParameterBlock_SelectSection(&pb, "ShaderPass_1");
        ParameterBlock_GetFloat(&pb, "TextureWidth", 1.0f, &w);
        ParameterBlock_GetFloat(&pb, "TextureHeight", 1.0f, &h);
    }
    ParameterBlock_dtor(&pb, -1);
    }
done:
    self->h = h;
    self->w = w;
    return self;
}

/* the four UVs from (u0, u1) x (v0, v1), flagged (inlined) */
static inline void IconQuad_SetUVs(IconQuad *q, float u0, float u1, float v0, float v1)
{
    q->v[0].u = u0;
    q->v[0].v = v0;
    q->v[0].flags |= ICONV_UV;
    q->v[1].u = u0;
    q->v[1].v = v1;
    q->v[1].flags |= ICONV_UV;
    q->v[2].u = u1;
    q->v[2].v = v0;
    q->v[2].flags |= ICONV_UV;
    q->v[3].u = u1;
    q->v[3].v = v1;
    q->v[3].flags |= ICONV_UV;
}

/* every corner's colour, flagged (inlined) */
static inline void IconQuad_SetColor(IconQuad *q, u32 color)
{
    q->v[0].color = color;
    q->v[0].flags |= ICONV_COLOR;
    q->v[1].color = color;
    q->v[1].flags |= ICONV_COLOR;
    q->v[2].color = color;
    q->v[2].flags |= ICONV_COLOR;
    q->v[3].color = color;
    q->v[3].flags |= ICONV_COLOR;
}

/* every corner's depth, flagged (inlined) */
static inline void IconQuad_SetZ(IconQuad *q, float z)
{
    q->v[0].z = z;
    q->v[0].flags |= ICONV_POS;
    q->v[2].z = z;
    q->v[2].flags |= ICONV_POS;
    q->v[1].z = z;
    q->v[1].flags |= ICONV_POS;
    q->v[3].z = z;
    q->v[3].flags |= ICONV_POS;
}

/* 0x002b4bd0 (780 B) drawn: a texel rect made 0..1 (once), the material's
   callback hooked (once, when it animates), the quad laid out (from its
   centre for a sprite), coloured (the alpha halved when textured), its
   corners' UVs the rect's, at its depth */
void ScreenObject_Draw(ScreenObject *self)
{
    IconQuad quad;
    PSXTexMap *tex;
    u32 color;
    s32 a;
    float z;

    IconQuad_ctor(&quad);
    if ((self->flags40 & SOF_RECT_TEXELS) == SOF_RECT_TEXELS) {
        tex = ScreenObject_Texture(self);
        self->rect[0] = self->rect[0] / (float)tex->width;
        self->rect[1] = self->rect[1] / (float)tex->width;
        self->rect[2] = self->rect[2] / (float)tex->height;
        self->rect[3] = self->rect[3] / (float)tex->height;
        BIT_OF(self->flags40, 0, 0) = 0;
    }
    if (self->animHooked == 0) {
        if (((PSXSurfaceMaterial **)((u8 *)g_materialTable->entries + 4))[ICON_GEOM(self)->materialId * 4]->passes[0]->anim != NULL) {
            ScreenObject_HookAnim(self);
            self->animHooked = 1;
        } else {
            self->animHooked = 1;
        }
    }
    if (BIT_OF(self->flags40, 0, 1))
        IconQuad_Layout(&quad, self->x, self->y, self->w, self->h, self->pivotX, self->pivotY,
                        self->angle, self->field_2c, 1, 1);
    else
        IconQuad_Layout(&quad, self->x, self->y, self->w, self->h, self->pivotX, self->pivotY,
                        self->angle, self->field_2c, 0, 0);
    IconQuad_SetUVs(&quad, self->rect[0], self->rect[1], self->rect[2], self->rect[3]);
    a = self->alpha;
    if (!BIT_OF(self->flags40, 0, 2))
        a = (a + 1) >> 1;
    color = (u32)self->field_14;
    IconQuad_SetColor(&quad, (color & 0xff) | (((color >> 8) & 0xff) << 8 | ((u32)a << 24 | ((color >> 16) & 0xff) << 16)));
    IconQuad_SetZ(&quad, ScreenDepth(self->depth));
    PSXDynamicImageIcon_Update((PSXImageIcon *)self->geom, &quad);
    ICON_CALL(self->geom, ICON_SLOT_DRAW, void (*)(PSXImageIcon *))((PSXImageIcon *)self->geom);
}

/* 0x002b4ee0 (72 B) its material's first texture */
struct PSXTexMap *ScreenObject_Texture(ScreenObject *self)
{
    return (PSXTexMap *)g_textureTable->entries[
        ((PSXSurfaceMaterial **)((u8 *)g_materialTable->entries + 4))[(ICON_GEOM(self)->materialId) * 4]->passes[0]->texId[0]].object;
}

/* 0x002b4f30 (152 B) white, opaque, scale and depth 1, no text yet */
ScreenText *PSXScreenText_ctor(void *self)
{
    ScreenText *t = (ScreenText *)self;

    ScreenText_ctor(t);

    t->vptr = PSXSCREENTEXT_VTABLE;
    t->x = 0.0f;
    t->y = 0.0f;
    t->field_14 = 0;
    t->field_18 = 0;
    t->alpha = 0xff;
    t->color = (u32)((s32)t->alpha << 24) | 0xffffff;
    t->size = 1.0f;
    t->scale = 1.0f;
    t->rotation = 0.0f;
    t->drawX = t->x;
    t->drawY = t->y;
    t->justify = 0;
    t->icon = NULL;
    t->font = NULL;
    t->text = NULL;
    t->capacity = 0;
    return t;
}

/* 0x002b4fd0 (156 B) vtable slot 0: its icon deleted, its text freed */
ScreenText *PSXScreenText_dtor(ScreenText *self, short flag)
{
    PSXTextIcon *icon;

    if (self != NULL) {
        self->vptr = PSXSCREENTEXT_VTABLE;
        icon = self->icon;
        if (icon != NULL && icon != NULL)
            ICON_CALL(icon, ICON_SLOT_DTOR, void (*)(PSXTextIcon *, short))(icon, 1);
        if (self->text != NULL)
            Mem_FreeUntagged(self->text);
        ScreenText_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the text's icon data copied in (inlined twice) */
static inline void PSXScreenText_MakeIcon(ScreenText *self, TextIconData *data, s32 line)
{
    void *p;
    u32 n;
    const char *t;

    TextIconData_ctorSize(data, self->capacity);
    p = Mem_New(0x40, kFile, line);
    if (p != NULL)
        p = (__typeof__(p))PSXDynamicTextIcon_ctor((PSXTextIcon *)p);
    self->icon = (__typeof__(self->icon))p;
    t = self->text;
    n = strlen(t);
    if ((u32)data->capacity < n)
        data->len = data->capacity;
    else
        data->len = strlen(t);
    strncpy(data->text, t, data->len);
    data->text[data->len] = '\0';
    data->font = self->font;
}

/* 0x002b5070 (364 B) vtable slot 1: room for capacity characters of font
   (its material, or material), text the first */
void PSXScreenText_Init(ScreenText *self, struct ScreenTextFont *font, const char *material,
                        s32 capacity, const char *text)
{
    TextIconData data;

    self->font = font;
    self->capacity = capacity;
    self->text = (char *)Mem_Alloc(self->capacity + 1, kFile, 325);
    if (text != NULL)
        {
        strncpy(self->text, text, self->capacity);
        self->text[self->capacity] = '\0';
    }
    else
        {
        self->text[0] = '\0';
    }
    PSXScreenText_MakeIcon(self, &data, 336);
    if (material == NULL)
        PSXDynamicTextIcon_Set(self->icon, self->font->name, &data, capacity);
    else
        PSXDynamicTextIcon_Set(self->icon, material, &data, capacity);
    TextIconData_dtor(&data, -1);
}

/* 0x002b51e0 (308 B) vtable slot 2: text, its room its length */
void PSXScreenText_InitText(ScreenText *self, struct ScreenTextFont *font, const char *text,
                            const char *material)
{
    TextIconData data;

    self->font = font;
    self->capacity = strlen(text);
    self->text = (char *)Mem_Alloc(self->capacity + 1, kFile, 361);
    strncpy(self->text, text, self->capacity);
    self->text[self->capacity] = '\0';
    PSXScreenText_MakeIcon(self, &data, 366);
    PSXDynamicTextIcon_Set(self->icon, material, &data, self->capacity);
    TextIconData_dtor(&data, -1);
}

/* a text placed: its alignments, its position, its scale and rotation (inlined in each
   justify arm of PSXScreenText_Draw) */
static inline void TextIconData_Place(TextIconData *d, float x, float y, s32 hAlign, s32 vAlign, float rotation, float scale)
{
    d->hAlign = hAlign;
    d->vAlign = vAlign;
    d->x = x;
    d->y = y;
    d->scale = scale;
    d->rotation = rotation;
}

/* 0x002b5320 (464 B) vtable slot 3: drawn at its place, aligned by
   justify, coloured, scaled, turned, at its depth */
void PSXScreenText_Draw(ScreenText *self)
{
    TextIconData data;
    u32 c;

    TextIconData_ctor(&data, self->text, self->font);
    if (self->justify == 0) {
        TextIconData_Place(&data, self->x, self->y, ICON_ALIGN_START, ICON_ALIGN_START, self->rotation, self->scale);
    } else if (self->justify == 1) {
        TextIconData_Place(&data, self->x, self->y, ICON_ALIGN_CENTER, ICON_ALIGN_START, self->rotation, self->scale);
    } else if (self->justify == 2) {
        TextIconData_Place(&data, self->x, self->y, ICON_ALIGN_START, ICON_ALIGN_CENTER, self->rotation, self->scale);
    } else if (self->justify == 3) {
        TextIconData_Place(&data, self->x, self->y, ICON_ALIGN_CENTER, ICON_ALIGN_CENTER, self->rotation, self->scale);
    } else if (self->justify == 4) {
        TextIconData_Place(&data, self->x, self->y, ICON_ALIGN_END, ICON_ALIGN_START, self->rotation, self->scale);
    }
    c = self->color;
    data.color = (c & 0xff) | (((c >> 8) & 0xff) << 8 | ((u32)((s32)self->alpha << 24) | ((c >> 16) & 0xff) << 16));
    data.z = ScreenDepth(self->size);
    PSXDynamicTextIcon_SetText(self->icon, &data);
    ICON_CALL(self->icon, ICON_SLOT_DRAW, void (*)(PSXTextIcon *))(self->icon);
    TextIconData_dtor(&data, -1);
}

/* 0x002b54f0 (8 B) vtable slot 4 */
void PSXScreenText_Slot4(ScreenText *self)
{
}

/* 0x002b5500 (8 B) vtable slot 27 */
void PSXScreenText_Slot27(ScreenText *self)
{
}

/* 0x002b5510 (60 B) vtable slot 5: the text (up to its room) */
void PSXScreenText_SetText(ScreenText *self, const char *text)
{
    strncpy(self->text, text, self->capacity);
    self->text[self->capacity] = '\0';
}

/* 0x002b5550 (172 B) as much of text as fits width pixels (at its scale)
   made the text. The characters taken */
s32 PSXScreenText_Wrap(ScreenText *self, const char *text, s32 width)
{
    TextIconData data;
    s32 n;

    TextIconData_ctor(&data, text, self->font);
    n = TextIconData_Fit(&data, (float)width / self->scale);
    if (self->capacity < n)
        n = self->capacity;
    strncpy(self->text, text, n);
    self->text[n] = '\0';
    TextIconData_dtor(&data, -1);
    return n;
}

/* 0x002b5600 (8 B) vtable slot 6 */
const char *PSXScreenText_GetText(ScreenText *self)
{
    return self->text;
}

/* 0x002b5610 (116 B) the text's width in pixels (at its scale, rounded) */
s32 PSXScreenText_Width(ScreenText *self)
{
    TextIconData data;
    s32 w, r;

    TextIconData_ctor(&data, self->text, self->font);
    FTOI_STORE_S(w, (self->scale * TextIconData_Width(&data) + 0.5f));
    r = w;
    TextIconData_dtor(&data, -1);
    return r;
}

/* 0x002b5690 (212 B) vtable slot 26: the first n characters' width */
s32 PSXScreenText_PrefixWidth(ScreenText *self, s32 n)
{
    TextIconData data;
    char *buf;
    s32 w, r;

    n = (self->capacity < n) ? self->capacity : n;
    buf = (char *)Mem_AllocTemp(n + 1, kFile, 466);
    strncpy(buf, self->text, n);
    buf[n] = '\0';
    TextIconData_ctor(&data, buf, self->font);
    FTOI_STORE_S(w, self->scale * TextIconData_Width(&data) + 0.5f);
    Mem_Free(buf, kFile, 474);
    r = w;
    TextIconData_dtor(&data, -1);
    return r;
}

/* 0x002b5770 (116 B) the text's height in pixels (at its scale, rounded) */
s32 PSXScreenText_Height(ScreenText *self)
{
    TextIconData data;
    s32 h, r;

    TextIconData_ctor(&data, self->text, self->font);
    FTOI_STORE_S(h, (self->scale * TextIconData_Height(&data) + 0.5f));
    r = h;
    TextIconData_dtor(&data, -1);
    return r;
}

/* 0x002b57f0 (96 B) a strip of no vertices, scale and depth 1, ribbons 3
   wide */
PSXScreenObject *PSXScreenObject_ctor(PSXScreenObject *self)
{
    VU0_SET_DEFAULT(&self->pivot);
    self->kind = PSO_KIND_TRIANGLES;
    self->vertices = NULL;
    self->capacity = 0;
    self->count = 0;
    self->scale = 1.0f;
    self->angle = 0.0f;
    self->depth = 1.0f;
    self->pivot.y = 0.0f;
    self->pivot.x = 0.0f;
    self->dirty = 0;
    self->geoms = NULL;
    self->geomCount = 0;
    self->width = 3;
    self->batches = NULL;
    self->batchCount = 0;
    self->batchesUsed = 0;
    self->ownsVertices = 0;
    return self;
}

/* 0x002b5850 (348 B) after the frame drawn: its geometries deleted, its
   packets freed, its vertices (its own) deleted */
PSXScreenObject *PSXScreenObject_dtor(PSXScreenObject *self, short flag)
{
    PSXSurfaceGeometry *g;
    s32 i;
    s32 j;

    if (self != NULL) {
        RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        if (self->geoms != NULL) {
            for (i = 0; i < self->geomCount; i++) {
                g = self->geoms[i];
                if (g != NULL)
                    VIRTUAL_CALL(g, vptr, 0x8, void (*)(PSXSurfaceGeometry *, short))(g, 1);
            }
            Mem_FreeUntagged(self->geoms);
        }
        if (self->batches != NULL) {
            for (j = 0; j < self->batchCount; j++) {
                if (self->batches[j].packet != NULL)
                    Mem_Free(self->batches[j].packet, kFile, 914);
            }
            Mem_FreeUntagged(self->batches);
        }
        if (self->ownsVertices)
            __destroy_new_array(self->vertices, (void *)PSXScreenVertex_dtor);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b59b0 (68 B) */
PSXScreenVertex *PSXScreenVertex_dtor(PSXScreenVertex *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* 0x002b5a00 (952 B) count vertices (two a point for a ribbon; its own
   when vertices is NULL) of kind, in batches of up to 72 (the strips' and
   lines' batches overlapping), each batch's packet a geometry of
   material */
PSXScreenObject *PSXScreenObject_Init(PSXScreenObject *self, PSXScreenVertex *vertices,
                                      s32 count, s32 kind, const char *material)
{
    PSXSurfaceGeometry *g;
    void *p;
    s32 i;
    s32 take;
    s32 first;
    s32 off;
    s32 left;
    u32 size;

    self->kind = kind;
    if (self->kind == PSO_KIND_RIBBON)
        count <<= 1;
    self->capacity = count;
    self->count = self->capacity;
    self->vertices = vertices;
    if (self->vertices == NULL) {
        {
            __typeof__(self->capacity) n_ = self->capacity;

            p = Mem_Alloc(n_ * 0x30 + 0x10, kFile, 966);
            self->vertices = (PSXScreenVertex *)__construct_new_array(
                p, (void *)PSXScreenVertex_ctor, (void *)PSXScreenVertex_dtor, 0x30, n_);
        }
        self->ownsVertices = 1;
    }
    self->dirty = 1;
    self->geomCount = self->count;
    left = self->capacity;
    first = 0;
    if (!(left % PSO_BATCH_VERTICES == 0))
        self->batchCount = left / PSO_BATCH_VERTICES + 1;
    else
        self->batchCount = left / PSO_BATCH_VERTICES;
    if (self->kind == PSO_KIND_LINES || self->kind == PSO_KIND_RIBBON ||
        self->kind == PSO_KIND_STRIP2)
        self->batchCount++;
    self->batchesUsed = self->batchCount;
    self->geomCount = self->batchCount;
    self->batches = (PSXScreenBatch *)Mem_Alloc(self->batchCount * 0x14, kFile, 998);
    for (i = 0, off = 0; i < self->batchCount; off += 0x14, i++) {
        if (left / PSO_BATCH_VERTICES == 0)
            take = left;
        else
            take = PSO_BATCH_VERTICES;
        size = (take * 3 + 5) * 0x10 + 0x10;
        ((PSXScreenBatch *)((u8 *)self->batches + off))->packet = (DmaTag *)Mem_AllocAligned(0x40, size, kFile, 1008);
        memset(((PSXScreenBatch *)((u8 *)self->batches + off))->packet, 0, size);
        PSXScreenObject_BuildBatch(self, (PSXScreenBatch *)((u8 *)self->batches + off), take, first);
        if (self->kind == PSO_KIND_LINES) {
            left -= take - 1;
            first += take - 1;
        } else if (self->kind == PSO_KIND_STRIP2 || self->kind == PSO_KIND_RIBBON) {
            left -= take - 2;
            first += take - 2;
        } else {
            left -= take;
            first += take;
        }
    }
    self->geoms = (PSXSurfaceGeometry **)Mem_Alloc(self->geomCount << 2, kFile, 1026);
    for (i = 0; i < self->geomCount; i++) {
        p = Mem_New(0x2c, kFile, 1029);
        if (p != NULL)
            p = (__typeof__(p))PSXSurfaceGeometry_ctor((PSXSurfaceGeometry *)p);
        self->geoms[i] = (__typeof__(self->geoms[i]))p;
        g = self->geoms[i];
        GEOM_LOAD(g, material, g_defaultShaderParams);
        BIT_OF(self->geoms[i]->flags, 0, 0) = 0;
        self->geoms[i]->packet = self->batches[i].packet;
    }
    return self;
}

/* 0x002b5dc0 (56 B) at the origin, depth and w 1, in no packet */
PSXScreenVertex *PSXScreenVertex_ctor(PSXScreenVertex *self)
{
    self->pos.x = 0.0f;
    self->pos.y = 0.0f;
    self->pos.z = 1.0f;
    self->pos.w = 1.0f;
    self->posCopy = self->posCopy2 = NULL;
    self->rgba = self->rgba2 = NULL;
    self->st = self->st2 = NULL;
    self->copies = 0;
    return self;
}

/* 0x002b5e00 (488 B) drawn (when screen objects are): the batches'
   primitives set, the points transformed, the batches' geometries
   submitted */
void PSXScreenObject_Update(PSXScreenObject *self)
{
    s32 i;

    if (g_drawScreenObjects != 0) {
        if (self->kind == PSO_KIND_STRIP2 || self->kind == PSO_KIND_RIBBON) {
            PSXScreenObject_SetPrims(self);
            PSXScreenObject_Transform(self);
            for (i = 0; i < self->batchesUsed; i++)
                PSXSurfaceGeometry_Submit(self->geoms[i], NULL, NULL, 0, 0, -1);
        }
        if (self->kind == PSO_KIND_LINES) {
            PSXScreenObject_SetPrims(self);
            PSXScreenObject_Transform(self);
            for (i = 0; i < self->batchesUsed; i++)
                PSXSurfaceGeometry_Submit(self->geoms[i], NULL, NULL, 0, 0, -1);
        }
        if (self->kind == PSO_KIND_TRIANGLES) {
            PSXScreenObject_SetPrims(self);
            PSXScreenObject_Transform(self);
            for (i = 0; i < self->batchesUsed; i++)
                PSXSurfaceGeometry_Submit(self->geoms[i], NULL, NULL, 0, 0, -1);
        }
        if (self->kind == PSO_KIND_STRIP) {
            PSXScreenObject_SetPrims(self);
            PSXScreenObject_Transform(self);
            for (i = 0; i < self->batchesUsed; i++)
                PSXSurfaceGeometry_Submit(self->geoms[i], NULL, NULL, 0, 0, -1);
        }
    }
}

/* the GIF tag's PRIM for kind: gouraud triangles, gouraud strips, a line
   strip; 0 none (inlined) */
static inline s32 PSXScreenObject_Prim(s32 kind)
{
    switch (kind) {
    case PSO_KIND_TRIANGLES:
        return 0xb;
    case PSO_KIND_STRIP:
        return 0xc;
    case PSO_KIND_LINES:
        return 0x2;
    }
    return 0;
}

#define GIF_PRIM_MASK           ((u64)0x7ff << 47)

/* 0x002b5ff0 (1392 B) batch's packet for count vertices from first: the
   REF tag, FLUSH / BASE 0 / OFFSET 0x200 / an UNPACK of it all, a GIF tag
   (count vertices of ST, RGBAQ, XYZ2; the kind's PRIM), the screen, the
   vertices (RGBA, XYZ, STQ: each vertex told where its copy is), MSCAL
   0xb0 */
void PSXScreenObject_BuildBatch(PSXScreenObject *self, PSXScreenBatch *batch, s32 count,
                                s32 first)
{
    u32 *p = (u32 *)(batch->packet + 1);
    GifTag *gif;
    s32 i;

    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0x200);
    p[3] = VIF_UNPACK_V4_32(count * 3 + 2, 0);
    batch->vif = p;
    gif = (GifTag *)(p + 4);
    GIFTAG_CLEAR(gif);
    gif->EOP = 1;
    gif->PRE = 1;
    if (self->kind == PSO_KIND_TRIANGLES) {
        gif->PRIM = 0xb;
        gif->FLG = GIF_PACKED;
        gif->NREG = 3;
        gif->REGS0 = GIF_REG_ST;
        gif->REGS1 = GIF_REG_RGBAQ;
        gif->REGS2 = GIF_REG_XYZ2;
        gif->NLOOP = count;
    } else if (self->kind == PSO_KIND_STRIP) {
        gif->PRIM = 0xc;
        gif->FLG = GIF_PACKED;
        gif->NREG = 3;
        gif->REGS0 = GIF_REG_ST;
        gif->REGS1 = GIF_REG_RGBAQ;
        gif->REGS2 = GIF_REG_XYZ2;
        gif->NLOOP = count;
    } else if (self->kind == PSO_KIND_LINES) {
        gif->PRIM = 2;
        gif->FLG = GIF_PACKED;
        gif->NREG = 3;
        gif->REGS0 = GIF_REG_ST;
        gif->REGS1 = GIF_REG_RGBAQ;
        gif->REGS2 = GIF_REG_XYZ2;
        gif->NLOOP = count;
    } else if (self->kind == PSO_KIND_STRIP2 || self->kind == PSO_KIND_RIBBON) {
        gif->PRIM = 0xc;
        gif->FLG = GIF_PACKED;
        gif->NREG = 3;
        gif->REGS0 = GIF_REG_ST;
        gif->REGS1 = GIF_REG_RGBAQ;
        gif->REGS2 = GIF_REG_XYZ2;
        gif->NLOOP = count;
    } else if (self->kind == PSO_KIND_STRIP2 || self->kind == PSO_KIND_RIBBON) {
        gif->PRIM = 0xc;
    }
    batch->gif = (u64 *)(p + 4);
    p[11] = 0;
    p[10] = 0;
    p[9] = 0;
    p[8] = 0;
    batch->screen = (float *)(p + 8);
    p += 12;
    for (i = 0; i < count; i++) {
        p[0] = 0;
        p[1] = 0;
        p[2] = 0;
        p[3] = 0;
        (&self->vertices[first].rgba)[self->vertices[first].copies] = (s32 *)p;
        p[4] = 0;
        p[5] = 0;
        p[6] = 0;
        p[7] = 0;
        (&self->vertices[first].posCopy)[self->vertices[first].copies] = (Vec4 *)(p + 4);
        p[8] = 0;
        p[9] = 0;
        ((float *)p)[10] = 1.0f;
        p[11] = 0;
        (&self->vertices[first].st)[self->vertices[first].copies] = (float *)(p + 8);
        self->vertices[first].copies++;
        p += 12;
        first++;
    }
    p[0] = VIF_MSCAL(0xb0);
    p[1] = VIF_FLUSHE;
    p[2] = 0;
    p[3] = 0;
    DmaTag_Set(batch->packet, count * 3 + 5, DMA_ID_REF, batch->packet + 1);
}

/* the GIF tag's first doubleword as bitfields (sceGifTag) */
typedef struct PSOGifTag {
    u64 NLOOP : 15;
    u64 EOP   : 1;
    u64 pad16 : 30;
    u64 PRE   : 1;
    u64 PRIM  : 11;
    u64 FLG   : 2;
    u64 NREG  : 4;
} PSOGifTag;

/* 0x002b6560 (208 B) each batch's PRIM set again by the kind (the strips'
   and ribbons' left) */
void PSXScreenObject_SetPrims(PSXScreenObject *self)
{
    u64 *gif;
    s32 i;

    for (i = 0; i < self->batchesUsed; i++) {
        gif = self->batches[i].gif;
        if (self->kind == PSO_KIND_TRIANGLES)
            ((PSOGifTag *)gif)->PRIM = 0xb;
        else if (self->kind == PSO_KIND_STRIP)
            ((PSOGifTag *)gif)->PRIM = 0xc;
        else if (self->kind == PSO_KIND_LINES)
            ((PSOGifTag *)gif)->PRIM = 0x2;
    }
}

/* a point scaled (to whole pixels), turned about the pivot, at depth z
   (inlined; px, py, dx and dy are the caller's) */
#define PSXScreenObject_Point(self, i, z, turned, s, c) \
    do { \
    PSXScreenVertex *v_; \
 \
    s_points[(i)].x = (float)(s32)((self)->scale * (self)->vertices[(i)].pos.x); \
    s_points[(i)].y = (float)(s32)((self)->scale * (self)->vertices[(i)].pos.y); \
    (self)->vertices[(i)].pos.z = (z); \
    s_points[(i)].z = (z); \
    if ((turned)) { \
        px = (float)(s32)(self)->pivot.x; \
        py = (float)(s32)(self)->pivot.y; \
        dx = s_points[(i)].x - px; \
        dy = s_points[(i)].y - py; \
        s_points[(i)].x = px + (dx * (c) - dy * (s)); \
        s_points[(i)].y = py + (dx * (s) + dy * (c)); \
    } \
    v_ = &(self)->vertices[(i)]; \
    *v_->posCopy = s_points[(i)]; \
    if (v_->posCopy2 != NULL) \
        *v_->posCopy2 = s_points[(i)]; \
    } while (0)

/* a vertex's packet copies at p (inlined) */
static inline void PSXScreenVertex_Put(PSXScreenVertex *v, float x, float y, float z)
{
    v->posCopy->x = x;
    v->posCopy->y = y;
    v->posCopy->z = z;
    v->posCopy->w = 1.0f;
    if (v->posCopy2 != NULL) {
        v->posCopy2->x = x;
        v->posCopy2->y = y;
        v->posCopy2->z = z;
        v->posCopy2->w = 1.0f;
    }
}

/* a vertex's two position copies set to p (inlined) */
static inline void SO_PUT(PSXScreenVertex *v, const V4 &p)
{
    *(V4 *)v->posCopy = p;
    if (v->posCopy2 != NULL)
        *(V4 *)v->posCopy2 = p;
}

/* a vertex's colour packed, each channel doubled (alpha 4x) (inlined) */
static inline u32 SO_GetColor(const PSXScreenVertex *v)
{
    const u8 *c = (const u8 *)v->rgba;
    u32 a = (u8)(c[12] << 2);
    u32 b = (u8)(c[8] << 1);
    u32 g = (u8)(c[4] << 1);
    u32 r = (u8)(c[0] << 1);

    return b | (g << 8 | (a << 24 | r << 16));
}

/* a packed colour into a vertex's two copies, each channel halved (inlined) */
static inline void SO_SetColor(PSXScreenVertex *v, u32 col)
{
    s32 *d;
    u8 r = (u32)(u8)(col >> 16) >> 1;
    u8 g = (u32)(u8)(col >> 8) >> 1;
    u8 b = (u32)(u8)col >> 1;

    d = v->rgba;
    d[0] = r;
    d[1] = g;
    d[2] = b;
    d = v->rgba2;
    if (d != NULL) {
        d[0] = r;
        d[1] = g;
        d[2] = b;
    }
}

/* 0x002b6630 (2480 B) the batches' screen (its size, the kind); when
   dirty the points into the packets: scaled, turned, at the depth; a
   ribbon's pairs made of each point, spread width either side across its
   way (the depth too, as the original) */
void PSXScreenObject_Transform(PSXScreenObject *self)
{
    s32 turned;
    s32 i, j;
    PSXScreenVertex *b;
    PSXScreenVertex *a;
    float fw = (float)g_renderer->camera->vpW;
    float fh = (float)g_renderer->camera->vpH;
    float z;
    float c;
    float s;
    float k;
    float nx;
    s16 alpha;
    float px, py, dx, dy;

    {
        s32 n;

        for (n = 0; n < self->batchesUsed; n++) {
            self->batches[n].screen[0] = fw;
            self->batches[n].screen[1] = fh;
            self->batches[n].screen[2] = (float)self->kind;
            ((u32 *)self->batches[n].screen)[3] = 0;
        }
    }
    if (self->dirty == 0)
        return;
    z = ScreenDepth(self->depth);
    turned = 0;
    dx = 0.0f;                  /* the original compares the angle with the register of dx */
    if (dx != self->angle) {
        PolySinCos(self->angle, &s, &c);
        turned = 1;
    }
    if (self->kind == PSO_KIND_RIBBON) {
        i = 0;
        V4 p;
        V4 along;
        V4 across(0.0f, 0.0f, 1.0f, 1.0f);
        V4 offA;
        V4 offB;

        for (; i < self->count; i += 2) {
            PSXScreenObject_Point(self, i, z, turned, s, c);
            a = &self->vertices[i];
            b = &self->vertices[i + 1];
            b->pos = a->pos;
            *b->posCopy = b->pos;
            if (b->posCopy2 != NULL)
                *b->posCopy2 = b->pos;
            {
                __typeof__(b->rgba) d = b->rgba;

                alpha = (s16)((u16)a->rgba[3] << 2) >> 2;
                d[3] = alpha;
            }
            if (b->rgba2 != NULL)
                b->rgba2[3] = alpha;
            SO_SetColor(b, SO_GetColor(a));
            k = a->st[1];
            nx = a->st[0];
            b->st[0] = nx;
            if (b->st2 != NULL)
                b->st2[0] = nx;
            b->st[1] = k;
            if (b->st2 != NULL)
                b->st2[1] = k;
        }
        for (i = 0; i < self->count - 2; i += 2) {
            j = i + 2;
            along = V4_Normalized((const V4 &)s_points[j] - (const V4 &)s_points[i]);
            across.x = -along.y;
            across.y = along.x;
            offA = across * (float)(u32)self->width;
            offB = across * (float)(s32)-(u32)self->width;
            if (i == 0) {
                p = (const V4 &)s_points[i] + offA;
                SO_PUT(&self->vertices[i], p);
                p = (const V4 &)s_points[i] + offB;
                SO_PUT(&self->vertices[i + 1], p);
            }
            p = (const V4 &)s_points[j] + offA;
            SO_PUT(&self->vertices[j], p);
            p = (const V4 &)s_points[j] + offB;
            SO_PUT(&self->vertices[j + 1], p);
        }
    } else {
        for (i = 0; i < self->count; i++)
            PSXScreenObject_Point(self, i, z, turned, s, c);
    }
    self->dirty = 0;
}

/* 0x002b6fe0 (36 B) vtable slot 8 (the inline's copy): x, y, 0, 1 */
Vec4 *PSXScreenText_GetPosition(Vec4 *out, ScreenText *self)
{
    float y = self->y;
    float x = self->x;

    out->x = x;
    out->y = y;
    out->z = 0.0f;
    out->w = 1.0f;
    return out;
}

/* 0x002b7010 (8 B) vtable slot 12 (the inline's copy) */
u32 PSXScreenText_GetColor(ScreenText *self)
{
    return self->color;
}

/* a vector set from its four components (inlined) */
static inline Vec4 *Vec4_Set(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
    return v;
}

/* 0x002b7020 (48 B) vtable slot 18 (the inline's copy): where it was
   drawn: x, y, 0, 1 */
Vec4 *PSXScreenText_GetDrawPosition(Vec4 *out, ScreenText *self)
{
    return Vec4_Set(out, self->drawX, self->drawY, 0.0f, 1.0f);
}

/* 0x002b7050 (8 B) vtable slot 22 (the inline's copy) */
float PSXScreenText_GetDepth(ScreenText *self)
{
    return self->size;
}

/* 0x002b7060 (8 B) vtable slot 23 (the inline's copy) */
struct ScreenTextFont *PSXScreenText_GetFont(ScreenText *self)
{
    return self->font;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ScreenText_typeinfo[2] = { "ScreenText", 0 };          /* 0x004377e0 */
static const void *PSXScreenText_typeinfo_bases[] = {        /* 0x004377e8 */
    (void *)ScreenText_typeinfo, 0, 0, 0,
};
static const void *PSXScreenText_typeinfo[2] = { "PSXScreenText", PSXScreenText_typeinfo_bases };       /* 0x004377f8 */
s16 ScreenText_GetAlpha(struct ScreenText *);
Vec4 * ScreenText_GetPosition(struct Vec4 *, struct ScreenText *);
float ScreenText_GetRotation(struct ScreenText *);
float ScreenText_GetScale(struct ScreenText *);
void ScreenText_SetAlpha(struct ScreenText *, short);
void ScreenText_SetColor(struct ScreenText *, unsigned int);
void ScreenText_SetDrawPosition(struct ScreenText *, float, float);
void ScreenText_SetPos(struct ScreenText *, float, float);
void ScreenText_SetPosition(struct ScreenText *, float, float);
void ScreenText_SetRotation(struct ScreenText *, float);
void ScreenText_SetScale(struct ScreenText *, float);
void ScreenText_SetSize(struct ScreenText *, float);
void ScreenText_SetJustify(ScreenText *self, s32 justify);
void ScreenText_virtual_25(ScreenText *self);
void *PSXScreenText_vtable[] = {              /* 0x0045d910 */
    (void *)PSXScreenText_typeinfo, 0, (void *)PSXScreenText_dtor, (void *)PSXScreenText_Init,
    (void *)PSXScreenText_InitText, (void *)PSXScreenText_Draw, (void *)PSXScreenText_Slot4,
    (void *)PSXScreenText_SetText, (void *)PSXScreenText_GetText, (void *)ScreenText_SetPos,
    (void *)PSXScreenText_GetPosition, (void *)ScreenText_SetPosition, (void *)ScreenText_GetPosition,
    (void *)ScreenText_SetColor, (void *)PSXScreenText_GetColor, (void *)ScreenText_SetAlpha,
    (void *)ScreenText_GetAlpha, (void *)ScreenText_SetRotation, (void *)ScreenText_GetRotation,
    (void *)ScreenText_SetDrawPosition, (void *)PSXScreenText_GetDrawPosition, (void *)ScreenText_SetScale,
    (void *)ScreenText_GetScale, (void *)ScreenText_SetSize, (void *)PSXScreenText_GetDepth,
    (void *)PSXScreenText_GetFont, (void *)ScreenText_SetJustify, (void *)ScreenText_virtual_25,
    (void *)PSXScreenText_PrefixWidth, (void *)PSXScreenText_Slot27,
};
