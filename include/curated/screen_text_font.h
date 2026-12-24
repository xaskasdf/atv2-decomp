/* screen_text_font.h - ScreenTextFont and its manager (TU
 * ScreenTextFontManager.cpp, 0x1cc840-0x1cdedf), for the curated TUs: a
 * font is a texture of glyphs ("Fonts\<name>") and a .cel file giving
 * each glyph's place in it; the manager (g_gameConfig +0x2a4) keeps the
 * loaded fonts by name.
 */
#ifndef CURATED_SCREEN_TEXT_FONT_H
#define CURATED_SCREEN_TEXT_FONT_H

#include "curated/psx_render.h"         /* PSXTexMap, Mem_* */

/* a glyph (0x20 B): its rectangle in the font's texture, 0..1, and
   optionally its size in pixels */
typedef struct FontGlyph {
    s32         code;               /* +0x00 the character */
    float       u0;                 /* +0x04 */
    float       u1;                 /* +0x08 */
    float       v0;                 /* +0x0c */
    float       v1;                 /* +0x10 */
    s16         metrics[4];         /* +0x14 a, the width drawn, b, the height (the advance
                                       is a + b) */
    s32         hasMetrics;         /* +0x1c */
} FontGlyph;

/* ScreenTextFont (vtable 0x455208, 0x45c B; no BaseObject) */
typedef struct ScreenTextFont {
    void      **vptr;               /* +0x000 */
    char       *name;               /* +0x004 */
    char        texPath[0x50];      /* +0x008 */
    FontGlyph  *glyphs[256];        /* +0x058 by character */
    s32         texture;            /* +0x458 the g_textureTable id, -1 none */
} ScreenTextFont;

/* the manager: a list of the fonts (8 B) */
typedef struct FontNode {
    ScreenTextFont *font;           /* +0x0 */
    struct FontNode *next;          /* +0x4 */
} FontNode;

#ifdef __cplusplus
struct ScreenTextFontManager;
struct ScreenTextFontManager *ScreenTextFontManager_ctor(struct ScreenTextFontManager *self);
#endif
typedef struct ScreenTextFontManager {
    FontNode   *head;               /* +0x0 */
    s32         count;              /* +0x4 */
#ifdef __cplusplus
    /* the original's class: an inline constructor around ScreenTextFontManager_ctor (the static
       initializer 0x0044e6d0 reloads the object's address after it) and the destructor it registers,
       0x001cdca0 = ScreenTextFontManager_Delete (config/symbol_aliases.csv) */
    ScreenTextFontManager() { ScreenTextFontManager_ctor(this); }
    ~ScreenTextFontManager();
#endif
} ScreenTextFontManager;

ScreenTextFont *ScreenTextFont_ctor(ScreenTextFont *self, const char *name);   /* 0x001cc840 */
ScreenTextFont *ScreenTextFont_dtor(ScreenTextFont *self, short flag);         /* 0x001cc9c0 */
float   ScreenTextFont_GetHeight(ScreenTextFont *self);                         /* 0x001cca60 */
PSXTexMap *ScreenTextFont_GetTexture(ScreenTextFont *self);                     /* 0x001ccf30 */
s32     ScreenTextFont_CharWidth(ScreenTextFont *self, s32 c);                 /* 0x001ccf70 */
s32     ScreenTextFont_TextWidth(ScreenTextFont *self, const char *text);       /* 0x001cd000 */
void    ScreenTextFont_DrawString(ScreenTextFont *self, PSXTexMap *dst, const char *text,
                                  s32 x, s32 y);                                /* 0x001cd090 */

ScreenTextFontManager *ScreenTextFontManager_ctor(ScreenTextFontManager *self); /* 0x001cd9e0 */
void    ScreenTextFontManager_Clear(ScreenTextFontManager *self);               /* 0x001cdbd0 */
FontNode *ScreenTextFontManager_Find(ScreenTextFontManager *self, const char *name); /* 0x001cdc30 */
void    ScreenTextFontManager_LoadFonts(ScreenTextFontManager *self, s32 count, const char **names,
                                        int reload);                            /* 0x001cde00 */
void    ScreenTextFontManager_UnloadFont(ScreenTextFontManager *self, const char *name); /* 0x001cde90 */

#endif /* CURATED_SCREEN_TEXT_FONT_H */
