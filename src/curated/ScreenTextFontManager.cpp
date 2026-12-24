/* ScreenTextFontManager.cpp - curated reconstruction of TU
 * "ScreenTextFontManager.cpp" (0x1cc840-0x1cdedf, asserts at 0x425c90):
 * ScreenTextFont (vtable 0x455208) and the manager keeping the loaded
 * fonts by name (see curated/screen_text_font.h). NetRpc ends before it;
 * Clut.cpp follows at 0x1cdee0.
 *
 * A font's .cel file ("Fonts\<name>.cel") lists its glyphs: the count,
 * then each glyph's character and rectangle in the texture (u0, v0, u1,
 * v1), then optionally a count of glyphs with their sizes in pixels. The
 * texture is "Fonts\<name>", loaded through g_textureTable with the
 * texture path switched to the fonts'. Text is drawn into a texture in
 * software: blended texel by texel into an 8888 or 888 one, or into an
 * 8-bit one by finding (or adding) the nearest colour of its CLUT.
 *
 * Checked against the disassembly.
 */
#include "curated/screen_text_font.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/data_access.h"        /* File_* */

struct Rgba8 { u8 r, g, b, a; };                /* a pixel's four bytes */
extern Rgba8 PSXTexMap_GetPixel(PSXTexMap *self, s32 x, s32 y, s32 level); /* 0x0015d2a0 */
extern void  PSXTexMap_BlendPixel(PSXTexMap *self, Rgba8 rgba, s32 x, s32 y, s32 level); /* 0x0015d4a0 */
extern TexLevel *PSXTexMap_GetLevelAt(PSXTexMap *image, s32 level);             /* 0x00159eb0 */
extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern char  g_fontPath[];                      /* 0x00405f20 "Fonts\" */

static const char kFile[] = "ScreenTextFontManager.cpp";

/* the font manager (the static initializer 0x0044e6d0 builds it and registers its destructor) */
ScreenTextFontManager g_fontManager;               /* 0x004a23a0 */

#define STF_VTABLE              (ScreenTextFont_vtable)

static inline s32 IAbs(s32 v)
{
    return v < 0 ? -v : v;
}

void  ScreenTextFont_Clear(ScreenTextFont *self);
int   ScreenTextFont_LoadCel(ScreenTextFont *self, const char *celPath, const char *texName,
                             int clear);

/* ============================================================ ScreenTextFont */

/* 0x001cc840 (176 B) */
ScreenTextFont *ScreenTextFont_ctor(ScreenTextFont *self, const char *name)
{
    s32 i;

    self->vptr = STF_VTABLE;
    self->name = NULL;
    for (i = 0; i < 256; i++)
        self->glyphs[i] = NULL;
    self->texture = -1;
    self->name = (char *)Mem_Alloc(strlen(name) + 1, kFile, 89);
    strcpy(self->name, name);
    return self;
}

/* 0x001cc8f0 (48 B) a font deleted (its virtual dtor) */
void ScreenTextFont_Delete(ScreenTextFont *font)
{
    if (font != NULL) {
        if (font != NULL)                                   /* (delete's own test) */
            VIRTUAL_CALL(font, vptr, 8, void (*)(ScreenTextFont *, int))(font, 1);
    }
}

/* 0x001cc920 (156 B) the glyphs freed and the texture released */
void ScreenTextFont_Clear(ScreenTextFont *self)
{
    s32 i;

    for (i = 0; i < 256; i++) {
        if (self->glyphs[i] != NULL) {
            if (self->glyphs[i] != NULL)                    /* (delete's own test) */
                Mem_Delete(self->glyphs[i]);
            self->glyphs[i] = NULL;
        }
    }
    if (self->texture != -1) {
        TextureTable_Release(g_textureTable, self->texture);
        self->texture = -1;
    }
}

/* 0x001cc9c0 (152 B) vtable slot 0: the frame finished first */
ScreenTextFont *ScreenTextFont_dtor(ScreenTextFont *self, short flag)
{
    if (self != NULL) {
        self->vptr = STF_VTABLE;
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        ScreenTextFont_Clear(self);
        Mem_FreeUntagged(self->name);
        self->name = NULL;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001cca60 (180 B) the first glyph's height in pixels; -1 with none */
float ScreenTextFont_GetHeight(ScreenTextFont *self)
{
    PSXTexMap *tex;
    FontGlyph *g;
    s32 i;

    for (i = 0; i < 256 && self->glyphs[i] == NULL; i++)
        ;
    tex = ScreenTextFont_GetTexture(self);
    if (i < 256) {
        g = self->glyphs[i];
        if (g->hasMetrics)
            return (float)g->metrics[3];
        return (float)tex->height * (g->v1 - g->v0);
    }
    return -1.0f;
}

/* 0x001ccb20 (44 B) LoadCel keeping the glyphs already there */
ScreenTextFont *ScreenTextFont_Load(ScreenTextFont *self, const char *celPath,
                                    const char *texName)
{
    ScreenTextFont_LoadCel(self, celPath, texName, 0);
    return self;
}

static inline void FontGlyph_Init(FontGlyph *g, s32 code, float u0, float v0, float u1, float v1)
{
    g->metrics[0] = 0;
    g->metrics[1] = 0;
    g->metrics[2] = 0;
    g->metrics[3] = 0;
    g->hasMetrics = 0;
    g->code = code;
    g->u0 = u0;
    g->u1 = u1;
    g->v0 = v0;
    g->v1 = v1;
}

static inline void FontGlyph_SetMetrics(FontGlyph *g, s16 m0, s16 m1, s16 m2, s16 m3)
{
    g->metrics[0] = m0;
    g->metrics[1] = m1;
    g->metrics[2] = m2;
    g->metrics[3] = m3;
    g->hasMetrics = 1;
}

/* 0x001ccb50 (992 B) the glyphs of a .cel file and the texture texName in
   the fonts' directory (its path kept in texPath, overflowing it past 80
   characters, as the original); 0 when the file does not open */
int ScreenTextFont_LoadCel(ScreenTextFont *self, const char *celPath, const char *texName,
                           int clear)
{
    char saved[260];
    char texPath[260];
    u32 count;
    s32 code;
    float u0, v0, u1, v1;
    s32 metCount;
    s32 metCode;
    s16 m0, m1, m2, m3;
    FontGlyph *g;
    s64 file;
    u32 i;
    s32 j;

    count = 0;
    if (clear)
        ScreenTextFont_Clear(self);
    file = File_Open(g_fileReader, celPath, "rb");
    if (file == -1)
        return 0;
    Stream_Read(g_fileReader, file, &count, 4, 1);
    code = 0;
    u0 = 0.0f;
    v0 = 0.0f;
    u1 = 0.0f;
    v1 = 0.0f;
    for (i = 0; i < count; i++) {
        Stream_Read(g_fileReader, file, &code, 4, 1);
        if (!Stream_Read(g_fileReader, file, &u0, 4, 1))
            break;
        if (!Stream_Read(g_fileReader, file, &v0, 4, 1))
            break;
        if (!Stream_Read(g_fileReader, file, &u1, 4, 1))
            break;
        if (!Stream_Read(g_fileReader, file, &v1, 4, 1))
            break;
        g = (FontGlyph *)Mem_New(sizeof(FontGlyph), kFile, 229);
        if (g != NULL)
            FontGlyph_Init(g, code, u0, v0, u1, v1);
        self->glyphs[code] = g;
    }

    metCount = 0;
    metCode = 0;
    m0 = 0;
    m1 = 0;
    m2 = 0;
    m3 = 0;
    if (!File_Eof(g_fileReader, file)) {
        Stream_Read(g_fileReader, file, &metCount, 4, 1);
        if (metCount > 0) {
            for (j = 0; j < metCount; j++) {
                if (!Stream_Read(g_fileReader, file, &metCode, 4, 1))
                    break;
                if (!Stream_Read(g_fileReader, file, &m0, 2, 1))
                    break;
                if (!Stream_Read(g_fileReader, file, &m1, 2, 1))
                    break;
                if (!Stream_Read(g_fileReader, file, &m2, 2, 1))
                    break;
                if (!Stream_Read(g_fileReader, file, &m3, 2, 1))
                    break;
                g = self->glyphs[(u8)metCode];
                if (g != NULL)
                    FontGlyph_SetMetrics(g, m0, m1, m2, m3);
            }
        }
    }

    strcpy(saved, g_texturePath);
    strcpy(g_texturePath, g_fontPath);
    snprintf(texPath, 0x104, "%s%s", g_texturePath, texName);
    strcpy(self->texPath, texPath);
    self->texture = NAMEDTABLE_LOAD(g_textureTable, texPath, NULL);
    NAMEDTABLE_ACQUIRE(g_textureTable, self->texture, 0);
    TextureTable_LoadPending(g_textureTable);
    strcpy(g_texturePath, saved);
    File_Close(g_fileReader, file);
    return 1;
}

/* 0x001ccf30 (56 B) the font's texture, NULL with none */
PSXTexMap *ScreenTextFont_GetTexture(ScreenTextFont *self)
{
    if (self->texture == -1)
        return NULL;
    return (PSXTexMap *)g_textureTable->entries[self->texture].object;
}

/* 0x001ccf70 (132 B) c's advance in pixels, -1 without a glyph (a
   character past 0x7f indexes before the glyphs, as the original) */
s32 ScreenTextFont_CharWidth(ScreenTextFont *self, s32 c)
{
    FontGlyph *g = self->glyphs[c];
    PSXTexMap *tex;

    if (g != NULL) {
        if (g->hasMetrics)
            return g->metrics[0] + g->metrics[2];
        tex = ScreenTextFont_GetTexture(self);
        return (s32)((float)tex->width * (self->glyphs[c]->u1 - self->glyphs[c]->u0));
    }
    return -1;
}

/* 0x001cd000 (140 B) the advances summed (-1 for each missing glyph) */
s32 ScreenTextFont_TextWidth(ScreenTextFont *self, const char *text)
{
    s32 width = 0;
    s32 n = strlen(text);
    s32 i;

    for (i = 0; i < n; i++)
        width += ScreenTextFont_CharWidth(self, text[i]);
    return width;
}

/* a glyph's texels in the font's texture and its advance (inlined) */
static inline void Glyph_Rect(const FontGlyph *g, s32 texW, s32 texH, s32 *sx, s32 *sy, s32 *w,
                       s32 *h, s32 *advance)
{
    const s16 *m = g->metrics;

    if (g->hasMetrics) {
        *sx = (s32)(g->u0 * (float)(texW - 1));
        *sy = (s32)(g->v0 * (float)(texH - 1));
        *w = m[1];
        *h = m[3];
        *advance = m[0] + m[2];
    } else {
        *sx = (s32)(g->u0 * (float)texW);
        *sy = (s32)(g->v0 * (float)texH);
        *w = (s32)((float)texW * (g->u1 - g->u0));
        *advance = *w;
        *h = (s32)((float)texH * (g->v1 - g->v0));
    }
}

/* the same with the advance m[2] (the 8-bit path; inlined) */
static inline void Glyph_Rect8(const FontGlyph *g, s32 texW, s32 texH, s32 *sx, s32 *sy, s32 *w,
                       s32 *h, s32 *advance)
{
    const s16 *m = g->metrics;

    if (g->hasMetrics) {
        *sx = (s32)(g->u0 * (float)(texW - 1));
        *sy = (s32)(g->v0 * (float)(texH - 1));
        *w = m[1];
        *advance = m[2];
        *h = m[3];
    } else {
        *sx = (s32)(g->u0 * (float)texW);
        *sy = (s32)(g->v0 * (float)texH);
        *w = (s32)((float)texW * (g->u1 - g->u0));
        *advance = *w;
        *h = (s32)((float)texH * (g->v1 - g->v0));
    }
}

/* 0x001cd090 (2376 B) text drawn into dst from x, y (the glyphs' top
   left): 8888 or 888 texels blended with the glyph's; 8-bit texels the
   CLUT entry nearest the blend (within 4 per channel, else a free entry,
   marked 1, 2, 3, 4, taking it with dst's alpha, else the nearest found
   by a per-channel test) */
void ScreenTextFont_DrawString(ScreenTextFont *self, PSXTexMap *dst, const char *text0, s32 x0,
                               s32 y)
{
    if (dst->format == TEXFMT_8888 || dst->format == TEXFMT_888) {
        {
            const char *text = text0;
            s32 x = x0;
            FontGlyph *g;
            Rgba8 c;
            s32 sx, sy, w, h, advance;
            PSXTexMap *tex;
            s32 texW, texH;
            s32 row, col, dx, dy;

            tex = (PSXTexMap *)ScreenTextFont_GetTexture(self);
            texW = tex->width;
            texH = tex->height;
            for (; *text != '\0'; text++) {
                g = self->glyphs[(u8)*text];
                if (g == NULL)
                    continue;
                Glyph_Rect(g, texW, texH, &sx, &sy, &w, &h, &advance);
                for (row = sy, dy = y; row < sy + h; row++, dy++) {
                    for (col = sx, dx = x; col < sx + w; col++, dx++) {
                        c = PSXTexMap_GetPixel(tex, col, row, 0);
                        PSXTexMap_BlendPixel(dst, c, dx, dy, 0);
                    }
                }
                x += advance;
            }
        }
    } else {
        if (dst->format != TEXFMT_8BIT)
            return;

        {
            const char *text = text0;
            s32 x = x0;
            FontGlyph *g;
            Clut *clut;
            Rgba8 d, s;
            u32 dR, dG, dB, sR, sG, sB, sA;
            float t, inv;
            s32 sx, sy, w, h, advance;
            PSXTexMap *tex;
            s32 texW, texH;
            s32 row, col, dx, dy, i, best, found, er, eg, eb;
            u8 *texel, *e, *be;
            Rgba8 c;
            TexLevel *lv;

            tex = (PSXTexMap *)ScreenTextFont_GetTexture(self);
            texW = tex->width;
            texH = tex->height;
            for (; *text != '\0'; text++) {
                g = self->glyphs[(u8)*text];
                if (g == NULL)
                    continue;
                Glyph_Rect8(g, texW, texH, &sx, &sy, &w, &h, &advance);
                lv = (TexLevel *)PSXTexMap_GetLevelAt(dst, 0);
                for (row = sy, dy = y; row < sy + h; row++, dy++) {
                    for (col = sx, dx = x; col < sx + w; col++, dx++) {
                        texel = (u8 *)lv->data + dy * lv->width + dx;
                        d = PSXTexMap_GetPixel(dst, dx, dy, 0);
                        dR = d.r;
                        dG = d.g;
                        dB = d.b;
                        c.a = d.a;
                        s = PSXTexMap_GetPixel(tex, col, row, 0);
                        sR = s.r;
                        sG = s.g;
                        sB = s.b;
                        sA = s.a;
                        if (sA == 0)
                            continue;
                        t = (float)sA / 255.0f;
                        inv = 1.0f - t;
                        c.r = (u8)((float)dR * inv + (float)sR * t);
                        c.g = (u8)((float)dG * inv + (float)sG * t);
                        c.b = (u8)((float)dB * inv + (float)sB * t);

                        best = -1;
                        found = -1;
                        for (i = 0; i < dst->clut8->count; i++) {
                            e = (u8 *)&dst->clut8->colors[i];
                            if (e[0] == 1 && e[1] == 2 && e[2] == 3 && e[3] == 4) {
                                found = i;
                                break;
                            }
                            er = e[0] - c.r;
                            if (er < 0)
                                er = -er;
                            eg = IAbs(e[1] - c.g);
                            eb = IAbs(e[2] - c.b);
                            if (er < 5 && eg < 5 && eb < 5) {
                                *texel = g_clutIndex8[i];
                                break;
                            }
                            be = best != -1 ? (u8 *)&dst->clut8->colors[best] : NULL;
                            if (be == NULL || (!(er > IAbs(be[0] - c.r)) && !(eg > IAbs(be[1] - c.g)) &&
                                               !(eb > IAbs(be[2] - c.b))))
                                best = i;
                        }
                        if (found != -1) {
                            e = (u8 *)&dst->clut8->colors[found];
                            e[0] = c.r;
                            e[1] = c.g;
                            e[2] = c.b;
                            e[3] = c.a;
                            *texel = g_clutIndex8[found];
                        }
                        if (i == dst->clut8->count)
                            *texel = g_clutIndex8[best];
                    }
                }
                x += advance;
            }
        }
    }
}

/* ===================================================== ScreenTextFontManager */

void  ScreenTextFontManager_Clear(ScreenTextFontManager *self);

/* 0x001cd9e0 (16 B) */
ScreenTextFontManager *ScreenTextFontManager_ctor(ScreenTextFontManager *self)
{
    self->head = NULL;
    self->count = 0;
    return self;
}

/* 0x001cd9f0 (84 B) */
ScreenTextFontManager *ScreenTextFontManager_dtor(ScreenTextFontManager *self, short flag)
{
    if (self != NULL) {
        ScreenTextFontManager_Clear(self);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001cda50 (196 B) font appended */
void ScreenTextFontManager_Add(ScreenTextFontManager *self, ScreenTextFont *font)
{
    FontNode *last = NULL;
    FontNode *n, *node;

    for (n = self->head; n != NULL; n = n->next)
        last = n;
    if (last == NULL) {
        node = (FontNode *)Mem_New(sizeof(FontNode), kFile, 607);
        if (node != NULL) {
            node->font = font;
            node->next = NULL;
        }
        self->head = node;
    } else {
        node = (FontNode *)Mem_New(sizeof(FontNode), kFile, 611);
        if (node != NULL) {
            node->font = font;
            node->next = NULL;
        }
        last->next = node;
    }
    self->count++;
}

/* 0x001cdb20 (172 B) font taken out and deleted */
void ScreenTextFontManager_Remove(ScreenTextFontManager *self, ScreenTextFont *font)
{
    FontNode *prev = NULL;
    FontNode *n;
    bool found = 0;

    n = self->head;
    goto test;
loop:
    if (font == n->font) {
        found = 1;
        goto done;
    }
    prev = n;
    n = n->next;
test:
    if (n != NULL)
        goto loop;
done:
    if (!found)
        return;
    if (prev == NULL) {
        self->head = n->next;
        Mem_Delete(n);
    } else {
        prev->next = n->next;
        Mem_Delete(n);
    }
    ScreenTextFont_Delete(font);
    self->count--;
}

/* 0x001cdbd0 (96 B) every font deleted */
void ScreenTextFontManager_Clear(ScreenTextFontManager *self)
{
    FontNode *n;

    while ((n = self->head) != NULL) {
        self->head = n->next;
        ScreenTextFont_Delete(n->font);
        Mem_Delete(n);
        self->count--;
    }
}

/* 0x001cdc30 (96 B) the node of the font of that name, NULL with none */
FontNode *ScreenTextFontManager_Find(ScreenTextFontManager *self, const char *name)
{
    FontNode *n;

    n = self->head;
    goto test;
loop:
    if (strcmp(name, n->font->name) == 0)
        goto done;
    n = n->next;
test:
    if (n != NULL)
        goto loop;
done:
    return n;
}

/* 0x001cdc90 (8 B) the manager itself (the game config passes its new one
   through it) */
ScreenTextFontManager *ScreenTextFontManager_Get(ScreenTextFontManager *self)
{
    return self;
}

/* 0x001cdca0 (96 B) a second deleting dtor (the game config's): the
   fonts deleted, then the dtor proper (with -1) */
ScreenTextFontManager *ScreenTextFontManager_Delete(ScreenTextFontManager *self, short flag)
{
    if (self != NULL) {
        ScreenTextFontManager_Clear(self);
        ScreenTextFontManager_dtor(self, -1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001cdd00 (248 B) the font of that name made and loaded when missing,
   else reloaded on request */
void ScreenTextFontManager_LoadFont(ScreenTextFontManager *self, const char *name, int reload)
{
    char celPath[260];
    char texName[260];
    FontNode *node;
    ScreenTextFont *font;

    snprintf(celPath, 0x104, "%s%s.cel", g_fontPath, name);
    snprintf(texName, 0x104, "%s", name);
    node = ScreenTextFontManager_Find(self, name);
    font = (node != NULL) ? node->font : NULL;
    if (font == NULL) {
        font = (ScreenTextFont *)Mem_New(sizeof(ScreenTextFont), kFile, 770);
        if (font != NULL)
            font = ScreenTextFont_ctor(font, name);
        ScreenTextFont_Load(font, celPath, texName);
        ScreenTextFontManager_Add(self, font);
    } else if (reload) {
        ScreenTextFont_LoadCel(font, celPath, texName, 1);
    }
}

/* 0x001cde00 (140 B) */
void ScreenTextFontManager_LoadFonts(ScreenTextFontManager *self, s32 count, const char **names,
                                     int reload)
{
    s32 i;

    for (i = 0; i < count; i++)
        ScreenTextFontManager_LoadFont(self, names[i], reload);
}

void ScreenTextFontManager_UnloadFontNow(ScreenTextFontManager *self, const char *name);

/* 0x001cde90 (8 B) a jump to the unloading below (the callers' entry) */
void ScreenTextFontManager_UnloadFont(ScreenTextFontManager *self, const char *name)
{
    ScreenTextFontManager_UnloadFontNow(self, name);
}

/* 0x001cdea0 (56 B) the font of that name deleted */
void ScreenTextFontManager_UnloadFontNow(ScreenTextFontManager *self, const char *name)
{
    FontNode *node = ScreenTextFontManager_Find(self, name);

    if (node != NULL)
        ScreenTextFontManager_Remove(self, node->font);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ScreenTextFont_typeinfo[2] = { "ScreenTextFont", 0 };      /* 0x00425ce8 */
void *ScreenTextFont_vtable[] = {             /* 0x00455208 */
    (void *)ScreenTextFont_typeinfo, 0, (void *)ScreenTextFont_dtor,
};
