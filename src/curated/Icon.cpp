/* Icon.cpp - curated reconstruction of TU "Icon.cpp" (0x343d10-0x34495f,
 * asserts at 0x447800): the screen icons' common side (curated/icon.h):
 * the quads and their vertices, the Icon base, ImageIcon (one quad of a
 * material), TextIcon (a material of glyphs) and the TextIconData they
 * draw. PSXIcon.cpp ends before it; LineBreaker.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/icon.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368 */

static const char kFile[] = "Icon.cpp";

#define ICON_VTABLE             (Icon_vtable)
#define IMAGEICON_VTABLE        (ImageIcon_vtable)
#define TEXTICONDATA_VTABLE     (TextIconData_vtable)
#define TEXTICON_VTABLE         (TextIcon_vtable)
#define GEOM_SLOT_SET_MATERIAL  0x0c    /* (this, name, params) */

/* a glyph's advance (a + b) and height */
#define GLYPH(d, c)             ((d)->font->glyphs[(u8)(c)])
#define GLYPH_ADVANCE(g)        ((float)((s32)(g)->metrics[0] + (s32)(g)->metrics[2]))

/* 0x00343d10 (44 B) */
IconVertex *IconVertex_ctor(IconVertex *self)
{
    self->x = 0.0f;
    self->y = 0.0f;
    self->z = 10.0f;
    self->color = 0xffffffff;
    self->u = 0.0f;
    self->v = 0.0f;
    self->flags = 0;
    return self;
}

/* 0x00343d40 (32 B) */
Icon *Icon_ctor(Icon *self)
{
    self->vptr = ICON_VTABLE;
    self->data = NULL;
    self->visible = 1;
    return self;
}

/* 0x00343d60 (124 B) the material deleted with it */
Icon *Icon_dtor(Icon *self, short flag)
{
    if (self != NULL) {
        self->vptr = ICON_VTABLE;
        if (self->data != NULL && self->data != NULL)
            VIRTUAL_CALL(self->data, vptr, ((2) * 4), void (*)(PSXSurfaceGeometry *, short))(self->data, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00343de0 (160 B) at the origin, the texture's corners (the UVs
   flagged) */
IconQuad *IconQuad_ctor(IconQuad *self)
{
    IconVertex_ctor(&self->v[0]);
    IconVertex_ctor(&self->v[1]);
    IconVertex_ctor(&self->v[2]);
    IconVertex_ctor(&self->v[3]);
    self->vAlign = ICON_ALIGN_START;
    self->hAlign = ICON_ALIGN_START;
    self->v[0].u = 0.0f;
    self->v[0].v = 0.0f;
    self->v[0].flags |= ICONV_UV;
    self->v[1].u = 0.0f;
    self->v[1].v = 1.0f;
    self->v[1].flags |= ICONV_UV;
    self->v[2].u = 1.0f;
    self->v[2].v = 0.0f;
    self->v[2].flags |= ICONV_UV;
    self->v[3].u = 1.0f;
    self->v[3].v = 1.0f;
    self->v[3].flags |= ICONV_UV;
    return self;
}

/* 0x00343e80 (540 B) w x h (times scale) at x, y by the alignments,
   turned by angle about (cx, cy); the positions flagged. An unknown
   alignment leaves that corner unset (as the original) */
void IconQuad_Layout(IconQuad *self, float x, float y, float w, float h, float cx, float cy,
                     float angle, float scale, s32 hAlign, s32 vAlign)
{
    float x0;
    float x1;
    float y0;
    float y1;
    float c;
    float s;
    float sx0;
    float cx0;
    float cx1;
    float sx1;

    if (!(1.0f == scale)) {
        w = w * scale;
        h = h * scale;
    }
    self->hAlign = hAlign;
    self->vAlign = vAlign;
    if (hAlign == ICON_ALIGN_START)
        x0 = x;
    else if (hAlign == ICON_ALIGN_CENTER)
        x0 = x - w / 2.0f;
    else if (hAlign == ICON_ALIGN_END)
        x0 = x - w;
    x1 = x0 + w;
    if (vAlign == ICON_ALIGN_START)
        y0 = y;
    else if (vAlign == ICON_ALIGN_CENTER)
        y0 = y - h / 2.0f;
    else if (vAlign == ICON_ALIGN_END)
        y0 = y - h;
    y1 = y0 + h;
    if (0.0f != angle)
        {
        float sy0;
        float cy0;
        float sy1;
        float cy1;

        PolySinCos(angle, &s, &c);
        sx0 = s * (x0 - cx);
        cx0 = c * (x0 - cx);
        sx1 = s * (x1 - cx);
        sy0 = s * (y0 - cy);
        sy1 = s * (y1 - cy);
        cy0 = c * (y0 - cy);
        cx1 = c * (x1 - cx);
        cy1 = c * (y1 - cy);
        self->v[0].x = cx + (cx0 - sy0);
        self->v[0].y = cy + (sx0 + cy0);
        self->v[1].x = cx + (cx0 - sy1);
        self->v[1].y = cy + (sx0 + cy1);
        self->v[2].x = cx + (cx1 - sy0);
        self->v[2].y = cy + (sx1 + cy0);
        self->v[3].x = cx + (cx1 - sy1);
        self->v[3].y = cy + (sx1 + cy1);
    }
    else
        {
        self->v[0].x = x0;
        self->v[0].y = y0;
        self->v[1].x = x0;
        self->v[1].y = y1;
        self->v[2].x = x1;
        self->v[2].y = y0;
        self->v[3].x = x1;
        self->v[3].y = y1;
    }
    self->v[0].flags |= ICONV_POS;
    self->v[1].flags |= ICONV_POS;
    self->v[2].flags |= ICONV_POS;
    self->v[3].flags |= ICONV_POS;
}

/* 0x003440a0 (244 B) member by member */
void IconQuad_Copy(IconQuad *self, const IconQuad *src)
{
    s32 i;

    self->vAlign = src->vAlign;
    self->hAlign = src->hAlign;
    self->v[0].x = src->v[0].x;
    self->v[0].y = src->v[0].y;
    self->v[0].z = src->v[0].z;
    self->v[0].color = src->v[0].color;
    self->v[0].u = src->v[0].u;
    self->v[0].v = src->v[0].v;
    self->v[0].flags = src->v[0].flags;
    self->v[1].x = src->v[1].x;
    self->v[1].y = src->v[1].y;
    self->v[1].z = src->v[1].z;
    self->v[1].color = src->v[1].color;
    self->v[1].u = src->v[1].u;
    self->v[1].v = src->v[1].v;
    self->v[1].flags = src->v[1].flags;
    self->v[2].x = src->v[2].x;
    self->v[2].y = src->v[2].y;
    self->v[2].z = src->v[2].z;
    self->v[2].color = src->v[2].color;
    self->v[2].u = src->v[2].u;
    self->v[2].v = src->v[2].v;
    self->v[2].flags = src->v[2].flags;
    self->v[3].x = src->v[3].x;
    self->v[3].y = src->v[3].y;
    self->v[3].z = src->v[3].z;
    self->v[3].color = src->v[3].color;
    self->v[3].u = src->v[3].u;
    self->v[3].v = src->v[3].v;
    self->v[3].flags = src->v[3].flags;
}

/* 0x003441a0 (52 B) */
Icon *ImageIcon_ctor(Icon *self)
{
    Icon_ctor(self);
    self->vptr = IMAGEICON_VTABLE;
    return self;
}

/* 0x003441e0 (96 B) */
Icon *ImageIcon_dtor(Icon *self, short flag)
{
    if (self != NULL) {
        self->vptr = IMAGEICON_VTABLE;
        Icon_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the material named, as a new geometry (inlined twice) */
static inline void Icon_NewMaterial(Icon *self, const char *material, int line)
{
    PSXSurfaceGeometry *g = (PSXSurfaceGeometry *)Mem_New(0x2c, kFile, line);

    if (g != NULL)
        g = PSXSurfaceGeometry_ctor(g);
    self->data = g;
    VIRTUAL_CALL(self->data, vptr, GEOM_SLOT_SET_MATERIAL, int (*)(PSXSurfaceGeometry *, const char *, u32))(
        self->data, material, (u32)g_defaultShaderParams);
}

/* 0x00344240 (144 B) the material; all of quad's vertices flagged */
void ImageIcon_SetImage(Icon *self, const char *material, IconQuad *quad)
{
    Icon_NewMaterial(self, material, 185);
    quad->v[0].flags = ICONV_POS | ICONV_COLOR | ICONV_UV;
    quad->v[1].flags = ICONV_POS | ICONV_COLOR | ICONV_UV;
    quad->v[2].flags = ICONV_POS | ICONV_COLOR | ICONV_UV;
    quad->v[3].flags = ICONV_POS | ICONV_COLOR | ICONV_UV;
}

/* 0x003442d0 (208 B) a copy of text in font, at the origin */
TextIconData *TextIconData_ctor(TextIconData *self, const char *text, ScreenTextFont *font)
{
    self->vptr = TEXTICONDATA_VTABLE;
    self->vAlign = ICON_ALIGN_START;
    self->hAlign = ICON_ALIGN_START;
    self->len = strlen(text);
    self->capacity = self->len;
    self->text = (char *)Mem_Alloc(self->capacity + 1, kFile, 210);
    strncpy(self->text, text, self->len);
    self->text[self->len] = '\0';
    self->font = font;
    self->vAlign = ICON_ALIGN_START;
    self->hAlign = ICON_ALIGN_START;
    self->x = 0.0f;
    self->y = 0.0f;
    self->color = 0xffffffff;
    self->scale = 1.0f;
    self->rotation = 0.0f;
    self->z = 1.0f;
    return self;
}

/* 0x003443a0 (140 B) room for capacity chars, empty, no font (z not
   set, as the original) */
TextIconData *TextIconData_ctorSize(TextIconData *self, s32 capacity)
{
    self->vptr = TEXTICONDATA_VTABLE;
    self->vAlign = ICON_ALIGN_START;
    self->hAlign = ICON_ALIGN_START;
    self->capacity = capacity;
    self->len = 0;
    self->text = (char *)Mem_Alloc(self->capacity + 1, kFile, 240);
    self->text[0] = '\0';
    self->font = NULL;
    self->vAlign = ICON_ALIGN_START;
    self->hAlign = ICON_ALIGN_START;
    self->x = 0.0f;
    self->y = 0.0f;
    self->color = 0xffffffff;
    self->scale = 1.0f;
    self->rotation = 0.0f;
    return self;
}

/* 0x00344430 (108 B) */
TextIconData *TextIconData_dtor(TextIconData *self, short flag)
{
    if (self != NULL) {
        self->vptr = TEXTICONDATA_VTABLE;
        if (self->text != NULL)
            Mem_FreeUntagged(self->text);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003444a0 (544 B) the advances' sum (unrolled by eight in the
   binary) */
float TextIconData_Width(TextIconData *self)
{
    float w;
    s32 i, end;
    FontGlyph *glyph;
    const s32 len = self->len;

    if (len == 0)
        return 0.0f;
    w = 0.0f;
    i = 0;
    if (i < len) {
        end = len - 8;
        if (len > 8) {
            ScreenTextFont *font;
            const char *text;

            /* eight at a time, in text order; the last two through a pointer
               of their own (MWCC unrolls both loops) */
            do {
                text = self->text + i;
                font = self->font;
                for (s32 j = 0; j < 6; j++) {
                    glyph = font->glyphs[(u8)text[j]];
                    w += GLYPH_ADVANCE(glyph);
                }

                FontGlyph *next;
                for (s32 j = 6; j < 8; j++) {
                    next = font->glyphs[(u8)text[j]];
                    w += GLYPH_ADVANCE(next);
                }
                i += 8;
            } while (i < end);
        }
        while (i < (s32)len) {
            glyph = GLYPH(self, self->text[i]);
            w += GLYPH_ADVANCE(glyph);
            i++;
        }
    }
    return w;
}

/* 0x003446c0 (132 B) the chars whose advances fit in width */
s32 TextIconData_Fit(TextIconData *self, float width)
{
    float w;
    s32 i;

    if (self->len == 0)
        return 0;
    w = 0.0f;
    i = 0;
    while (i < self->len) {
        w = w + GLYPH_ADVANCE(GLYPH(self, self->text[i]));
        if (!(w <= width))
            break;
        i++;
    }
    return i;
}

/* 0x00344750 (72 B) the first glyph's height */
float TextIconData_Height(TextIconData *self)
{
    if (self->len == 0)
        return 0.0f;
    return (float)GLYPH(self, self->text[0])->metrics[3];
}

/* 0x003447a0 (168 B) src's text (its length kept when it does not fit,
   as the original) and settings */
void TextIconData_Assign(TextIconData *self, const TextIconData *src)
{
    if (!(src->len > self->capacity))
        self->len = src->len;
    strncpy(self->text, src->text, self->len);
    self->text[self->len] = '\0';
    self->font = src->font;
    self->vAlign = src->vAlign;
    self->hAlign = src->hAlign;
    self->x = src->x;
    self->y = src->y;
    self->color = src->color;
    self->scale = src->scale;
    self->rotation = src->rotation;
    self->z = src->z;
}

/* 0x00344850 (52 B) */
Icon *TextIcon_ctor(Icon *self)
{
    Icon_ctor(self);
    self->vptr = TEXTICON_VTABLE;
    return self;
}

/* 0x00344890 (96 B) */
Icon *TextIcon_dtor(Icon *self, short flag)
{
    if (self != NULL) {
        self->vptr = TEXTICON_VTABLE;
        Icon_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003448f0 (112 B) the font's material */
void TextIcon_SetMaterial(Icon *self, const char *material, void *data)
{
    (void)data;
    Icon_NewMaterial(self, material, 385);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *Icon_typeinfo[2] = { "Icon", 0 };                /* 0x00447828 */
static const void *TextIcon_typeinfo_bases[] = {             /* 0x00447830 */
    (void *)Icon_typeinfo, 0, 0, 0,
};
static const void *TextIcon_typeinfo[2] = { "TextIcon", TextIcon_typeinfo_bases };            /* 0x00447840 */
static const void *TextIconData_typeinfo[2] = { "TextIconData", 0 };        /* 0x00447858 */
static const void *ImageIcon_typeinfo_bases[] = {            /* 0x00447870 */
    (void *)Icon_typeinfo, 0, 0, 0,
};
static const void *ImageIcon_typeinfo[2] = { "ImageIcon", ImageIcon_typeinfo_bases };           /* 0x00447880 */
void *TextIcon_vtable[] = {                   /* 0x00460e30 */
    (void *)TextIcon_typeinfo, 0, (void *)TextIcon_dtor,
};
void *TextIconData_vtable[] = {               /* 0x00460e40 */
    (void *)TextIconData_typeinfo, 0, (void *)TextIconData_dtor,
};
void *ImageIcon_vtable[] = {                  /* 0x00460e50 */
    (void *)ImageIcon_typeinfo, 0, (void *)ImageIcon_dtor,
};
void *Icon_vtable[] = {                       /* 0x00460e60 */
    (void *)Icon_typeinfo, 0, (void *)Icon_dtor,
};
