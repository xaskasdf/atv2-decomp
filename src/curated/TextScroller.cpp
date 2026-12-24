/* TextScroller.cpp - curated reconstruction of TU "TextScroller.cpp"
 * (0x33ff80-0x3413df, asserts at 0x447350): TextScroller (vtable 0x460d10
 * : GameObject, 0xbc B), the credits roll: a text file of settings
 * ("Name = value") up to "--creditsstart--", then the lines: "@heading",
 * names, "%icon" (a screen object by its material), ";comment" and blank
 * lines. Every line becomes a screen text or object placed below the
 * bottom edge; Render3D moves them up by ScrollSpeed a second and draws
 * those inside TopY .. BottomY. PSXFileIO.cpp ends before it; the
 * occlusion flare's code follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/text_overlay.h"       /* ScreenText, ScreenObject */
#include "curated/vtables.h"
#include "curated/tokenizer.h"
#include "curated/screen_text_font.h"   /* ScreenTextFontManager */
#include "curated/quadzilla_game.h"     /* QuadzillaGame.fonts */
#include "curated/data_access.h"        /* File_* */
#include "curated/psx_render.h"         /* Mem_*, Stream_Read, string functions */

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern "C" double atof(const char *s);                                              /* 0x00369558 */
extern "C" char *strcpy(char *dst, const char *src);                                /* 0x0036fa00 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern int   File_GetPosSize(void *reader, s64 file, s64 *pos, s64 *size);      /* 0x0017fec0 */



/* a colour's four floats (copied member by member) */
typedef struct TSColor {
    float x, y, z, w;
} TSColor;

/* Scene.cpp */
extern TSColor Scene_ParseColor(char *s);             /* (the by-value view) */
extern void  Scene_ParseColor(float out[4], char *s);                               /* 0x001fb940: "r g b
                                                                                   a", 255 for the
                                                                                   missing */

static const char kFile[] = "TextScroller.cpp";

#define TEXTSCROLLER_VTABLE     (TextScroller_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)

#define JUSTIFY_LEFT            0
#define JUSTIFY_CENTER          1
#define JUSTIFY_RIGHT           4

/* TextScroller (0xbc B): the settings by their names in the file */
typedef struct TextScroller {
    GameObject  base;               /* +0x00 */
    float       topY;               /* +0x30 TopY (0) */
    float       bottomY;            /* +0x34 BottomY (448) */
    float       leftX;              /* +0x38 LeftX (0) */
    float       rightX;             /* +0x3c RightX (640) */
    TSColor     headingColor;       /* +0x40 HeadingColor (255 x 4) */
    TSColor     nameColor;          /* +0x50 NameColor */
    float       headingOffset;      /* +0x60 HeadingOffsetFromSide */
    float       nameOffsetX;        /* +0x64 NameOffsetFromHeadingX */
    float       nameOffsetY;        /* +0x68 NameOffsetFromHeadingY (10): below a heading */
    float       nameSpacing;        /* +0x6c NameOffsetY (10): below a name */
    s32         headingJustify;     /* +0x70 HeadingJustification: JUSTIFY_* */
    s32         nameJustify;        /* +0x74 NameJustification */
    char       *headingMaterial;    /* +0x78 HeadingFontMaterial */
    char       *headingFont;        /* +0x7c HeadingFontTexture */
    char       *nameMaterial;       /* +0x80 NameFontMaterial */
    char       *nameFont;           /* +0x84 NameFontTexture */
    float       headingAlpha;       /* +0x88 HeadingAlpha (255) */
    float       nameAlpha;          /* +0x8c NameAlpha (255) */
    float       blankLine;          /* +0x90 BlankLinePixels (20) */
    float       scrollSpeed;        /* +0x94 ScrollSpeed (20) pixels a second */
    float       duration;           /* +0x98 the seconds the roll takes */
    float       iconOffsetY;        /* +0x9c IconOffsetY (20): below an icon */
    s32         textCount;          /* +0xa0 */
    s32         iconCount;          /* +0xa4 */
    s32         commentCount;       /* +0xa8 */
    s32         blankCount;         /* +0xac */
    float       step;               /* +0xb0 this frame's move */
    ScreenText *texts;              /* +0xb4 new[] (0x4c each) */
    ScreenObject *icons;            /* +0xb8 new[] */
} TextScroller;

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0033ff80 (36 B) */
static float TextScroller_ParseFloat(const char *s)
{
    return (float)atof(s);
}

/* 0x0033ffb0 (8 B) */
static char *TextScroller_Copy(char *dst, const char *src)
{
    return strcpy(dst, src);
}

/* 0x0033ffc0 (88 B) "left", "right", else centred */
static s32 TextScroller_ParseJustify(const char *s)
{
    if (stricmp(s, "left") == 0)
        return JUSTIFY_LEFT;
    if (!(stricmp(s, "right") == 0))
        return JUSTIFY_CENTER;
    return JUSTIFY_RIGHT;
}

/* 0x00340020 (40 B) */
static TSColor TextScroller_ParseColor(const char *s)
{
    return Scene_ParseColor((char *)s);
}

/* 0x00340050 (216 B) */
TextScroller *TextScroller_ctor(TextScroller *self)
{
    GameObject_ctor(&self->base, 1);
    self->base.vptr = TEXTSCROLLER_VTABLE;
    self->topY = 0.0f;
    self->bottomY = 448.0f;
    self->leftX = 0.0f;
    self->rightX = 640.0f;
    self->headingColor.x = 255.0f;
    self->headingColor.y = 255.0f;
    self->headingColor.z = 255.0f;
    self->headingColor.w = 255.0f;
    self->nameColor.x = 255.0f;
    self->nameColor.y = 255.0f;
    self->nameColor.z = 255.0f;
    self->nameColor.w = 255.0f;
    self->headingOffset = 0.0f;
    self->nameOffsetX = 0.0f;
    self->nameOffsetY = 10.0f;
    self->nameSpacing = 10.0f;
    self->headingJustify = JUSTIFY_LEFT;
    self->nameJustify = JUSTIFY_LEFT;
    self->headingMaterial = NULL;
    self->headingFont = NULL;
    self->nameMaterial = NULL;
    self->nameFont = NULL;
    self->headingAlpha = 255.0f;
    self->nameAlpha = 255.0f;
    self->blankLine = 20.0f;
    self->scrollSpeed = 20.0f;
    self->duration = 0.0f;
    self->iconOffsetY = 20.0f;
    self->textCount = 0;
    self->iconCount = 0;
    self->commentCount = 0;
    self->blankCount = 0;
    self->step = 0.0f;
    self->texts = NULL;
    self->icons = NULL;
    return self;
}

/* 0x00340130 (236 B) GameObject vtable slot 0 */
TextScroller *TextScroller_dtor(TextScroller *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TEXTSCROLLER_VTABLE;
        if (self->headingMaterial != NULL)
            Mem_Free(self->headingMaterial, kFile, 93);
        if (self->headingFont != NULL)
            Mem_Free(self->headingFont, kFile, 94);
        if (self->nameMaterial != NULL)
            Mem_Free(self->nameMaterial, kFile, 95);
        if (self->nameFont != NULL)
            Mem_Free(self->nameFont, kFile, 96);
        if (self->texts != NULL)
            __destroy_new_array(self->texts, (void *)PSXScreenText_dtor);
        if (self->icons != NULL)
            __destroy_new_array(self->icons, (void *)ScreenObject_dtor);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

static void TextScroller_Parse(TextScroller *self, s64 file);

/* 0x00340220 (532 B) the file read whole to count its lines (those
   started: each '%', ';' and other; blank ones), then parsed. NULL when it
   is not there */
GameObject *TextScroller_Load(TextScroller *self, const char *path)
{
    s64 f, size, pos;
    s32 inLine, i;
    char *text, *p, prev;

    f = File_Open(g_fileReader, path, "rb");
    if (f == -1)
        return NULL;
    File_GetPosSize(g_fileReader, f, &pos, &size);
    text = (char *)Mem_AllocTemp((s32)(size + 1), kFile, 124);
    text[(s32)size] = '\0';
    Stream_Read(g_fileReader, f, text, (s32)size, 1);
    self->textCount = 0;
    inLine = 0;
    self->iconCount = 0;
    prev = '\0';
    self->commentCount = 0;
    i = 0;
    self->blankCount = 0;
    for (; (s64)i < size; i++) {
        p = text + i;
        if (*p == '%') {
            if (!inLine) {
                inLine = 1;
                self->textCount++;
                self->iconCount++;
            }
        } else if (*p == ';') {
            if (!inLine) {
                inLine = 1;
                self->textCount++;
                self->commentCount++;
            }
        } else if (*p == '\r') {
            if (!inLine && prev == '\n')
                self->blankCount++;
            inLine = 0;
        } else if (*p == '\n') {
            inLine = 0;
        } else if (!inLine) {
            inLine = 1;
            self->textCount++;
        }
        prev = *p;
    }
    TextScroller_Parse(self, f);
    File_Close(g_fileReader, f);
    if (text != NULL)
        Mem_Free(text, kFile, 180);
    return GameObject_Self(&self->base);
}

/* 0x00340440 (16 B) GameObject vtable slot 12 */
int TextScroller_Tick(TextScroller *self, float dt)
{
    self->step = dt * self->scrollSpeed;
    return GameObject_Tick(&self->base, dt);
}

/* 0x00340450 (556 B) GameObject vtable slot 16: each icon and text not
   yet gone above TopY moved up, and drawn once above BottomY */
int TextScroller_Render3D(TextScroller *self)
{
    ScreenObject *o;
    ScreenText *t;
    Vec4 p, tmp;
    s32 i;

    Vec4_Default(&p);
    for (i = 0; i < self->iconCount; i++) {
        o = &self->icons[i];
        VEC4_SET(&tmp, o->x, o->y, 0.0f, 1.0f);
        p = tmp;
        if (p.y + ((__typeof__(self->icons[0]) *)self->icons)[i].h < self->topY)
            continue;
        p.y = p.y - self->step;
        VEC2_SET(&self->icons[i], p.x, p.y);
        if (p.y <= self->bottomY)
            ScreenObject_Draw(&self->icons[i]);
    }
    for (i = 0; i < self->textCount; i++) {
        p = STEXT_CALL((&self->texts[i]), STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))((&self->texts[i]));
        t = &self->texts[i];
        if (p.y + ScreenTextFont_GetHeight(
                      STEXT_CALL(t, STEXT_SLOT_GET_FONT, ScreenTextFont *(*)(ScreenText *))(t)) <
            self->topY)
            continue;
        p.y = p.y - self->step;
        t = &self->texts[i];
        STEXT_CALL(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(t, p.x, p.y);
        if (p.y <= self->bottomY) {
            t = &self->texts[i];
            STEXT_CALL(t, STEXT_SLOT_DRAW, void (*)(ScreenText *))(t);
        }
    }
    return GameObject_Render3D(&self->base);
}

/* 0x00340680 (1208 B) a "Name = value" line (the value's quotes taken
   off): 1 when the name is a setting (the value is left as it was when
   there is none, as the original) */
static int TextScroller_ParseSetting(TextScroller *self, char *line)
{
    Tokenizer tok;
    char name[0x400];
    char value[0x400];
    char *key;
    char *s;
    s32 n;

    Tokenizer_Set(&tok, line);
    key = Tokenizer_Next(&tok, "=\n");
    n = strlen(key);
    n = (n > 0x3ff) ? 0x3ff : n;
    strncpy(name, key, n);
    name[n] = '\0';
    if ((key = Tokenizer_Next(&tok, "\n")) != NULL) {
        s = key;
        if (*key == '"')
            s = key + 1;
        n = strlen(s) - 1;
        if (n >= 0 && s[n] == '"')
            s[n] = '\0';
        strcpy(value, s);
    }
    if (stricmp(name, "TopY") == 0)
        self->topY = TextScroller_ParseFloat(value);
    else if (stricmp(name, "BottomY") == 0)
        self->bottomY = TextScroller_ParseFloat(value);
    else if (stricmp(name, "LeftX") == 0)
        self->leftX = TextScroller_ParseFloat(value);
    else if (stricmp(name, "RightX") == 0)
        self->rightX = TextScroller_ParseFloat(value);
    else if (stricmp(name, "HeadingColor") == 0) {
        self->headingColor = TextScroller_ParseColor(value);
    } else if (stricmp(name, "NameColor") == 0) {
        self->nameColor = TextScroller_ParseColor(value);
    } else if (stricmp(name, "HeadingOffsetFromSide") == 0)
        self->headingOffset = TextScroller_ParseFloat(value);
    else if (stricmp(name, "NameOffsetFromHeadingX") == 0)
        self->nameOffsetX = TextScroller_ParseFloat(value);
    else if (stricmp(name, "NameOffsetFromHeadingY") == 0)
        self->nameOffsetY = TextScroller_ParseFloat(value);
    else if (stricmp(name, "NameOffsetY") == 0)
        self->nameSpacing = TextScroller_ParseFloat(value);
    else if (stricmp(name, "HeadingJustification") == 0)
        self->headingJustify = TextScroller_ParseJustify(value);
    else if (stricmp(name, "NameJustification") == 0)
        self->nameJustify = TextScroller_ParseJustify(value);
    else if (stricmp(name, "HeadingFontMaterial") == 0) {
        self->headingMaterial = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 281);
        TextScroller_Copy(self->headingMaterial, value);
    } else if (stricmp(name, "HeadingFontTexture") == 0) {
        self->headingFont = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 285);
        TextScroller_Copy(self->headingFont, value);
    } else if (stricmp(name, "NameFontMaterial") == 0) {
        self->nameMaterial = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 289);
        TextScroller_Copy(self->nameMaterial, value);
    } else if (stricmp(name, "NameFontTexture") == 0) {
        self->nameFont = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 293);
        TextScroller_Copy(self->nameFont, value);
    } else if (stricmp(name, "HeadingAlpha") == 0)
        self->headingAlpha = TextScroller_ParseFloat(value);
    else if (stricmp(name, "NameAlpha") == 0)
        self->nameAlpha = TextScroller_ParseFloat(value);
    else if (stricmp(name, "BlankLinePixels") == 0)
        self->blankLine = TextScroller_ParseFloat(value);
    else if (stricmp(name, "ScrollSpeed") == 0)
        self->scrollSpeed = TextScroller_ParseFloat(value);
    else if (stricmp(name, "IconOffsetY") == 0)
        self->iconOffsetY = TextScroller_ParseFloat(value);
    else
        return 0;
    return 1;
}

/* 0x00340b40 (292 B) in without its blanks (CR, LF, tab, space) but
   those inside quotes or brackets, into out */
static void TextScroller_Clean(TextScroller *self, const char *in, char *out)
{
    s32 quoted = 0, depth = 0, n, o, i;
    int keep;
    char c;

    (void)self;
    n = strlen(in);
    *out = '\0';
    o = 0;
    if (n != 0) {
        for (i = 0; i < n; i++) {
            c = in[i];
            keep = 1;
            switch (c) {
            case '[':
                depth++;
                break;
            case '"':
                quoted = 1 - quoted;
                break;
            case ']':
                depth--;
                break;
            case ' ':
            case '\t':
            case '\n':
            case '\r':
                if (depth < 1 && quoted == 0)
                    keep = 0;
                break;
            }
            if (keep)
                out[o++] = c;
        }
    }
    out[o] = '\0';
}

static float TextScroller_AddIcon(TextScroller *self, const char *line, float y, s32 i);
static float TextScroller_AddText(TextScroller *self, char *line, float y, s32 i);

/* 0x00340c70 (712 B) the settings up to "--creditsstart--" (and their
   fonts loaded); then the icons and texts made and placed from 10 below
   BottomY down, the roll's duration from where it ends */
static void TextScroller_Parse(TextScroller *self, s64 file)
{
    char clean[0x400];
    char line[0x400];
    float y;
    s32 settings, icon, text;

    File_Seek(g_fileReader, file, 0, 0);
    settings = 0;
    File_Gets(g_fileReader, file, line, sizeof(line));
    TextScroller_Clean(self, line, clean);
    while (stricmp(clean, "--creditsstart--") != 0) {
        if (strlen(clean) != 0 && TextScroller_ParseSetting(self, clean))
            settings++;
        File_Gets(g_fileReader, file, line, sizeof(line));
        TextScroller_Clean(self, line, clean);
    }
    const char *fonts[2] = { NULL, NULL };
    fonts[0] = self->headingFont;
    fonts[1] = self->nameFont;
    ScreenTextFontManager_LoadFonts(GAME()->fonts, 2, fonts, 0);
    self->textCount -= self->commentCount + (settings + self->iconCount) + 1;
    self->icons = (ScreenObject *)__construct_new_array(
        Mem_Alloc(self->iconCount * 0x4c + 0x10, kFile, 390), (void *)ScreenObject_ctor,
        (void *)ScreenObject_dtor, 0x4c, self->iconCount);
    self->texts = (ScreenText *)__construct_new_array(
        Mem_Alloc(self->textCount * 0x4c + 0x10, kFile, 391), (void *)PSXScreenText_ctor,
        (void *)PSXScreenText_dtor, 0x4c, self->textCount);
    icon = 0;
    text = 0;
    y = 10.0f + self->bottomY;
    while (File_Gets(g_fileReader, file, line, sizeof(line)) != NULL) {
        if (line[0] == '%')
            y += TextScroller_AddIcon(self, line, y, icon++);
        else if (line[0] == ';')
            ;
        else if (line[0] == '\n' || line[0] == '\r')
            y += self->blankLine;
        else
            y += TextScroller_AddText(self, line, y, text++);
    }
    self->duration = (y - self->topY) / self->scrollSpeed;
}

/* 0x00340f40 (184 B) icon i ("%material") centred at y: the height used */
static float TextScroller_AddIcon(TextScroller *self, const char *line, float y, s32 i)
{
    char name[0x400];
    ScreenObject *o;
    float x, h;

    TextScroller_Clean(self, line + 1, name);
    ScreenObject_Setup(&self->icons[i], name, 0.0f, 0.0f, 0);
    o = &self->icons[i];
    x = o->w;
    h = o->h;
    x = (self->leftX + (self->rightX - self->leftX) * 0.5f) - x * 0.5f;
    o->x = x;
    o->y = y;
    return h + self->iconOffsetY;
}

/* the font named, or NULL (inlined twice) */
static inline ScreenTextFont *TextScroller_Font(const char *name)
{
    FontNode *n = ScreenTextFontManager_Find(GAME()->fonts, name);

    return (n != NULL) ? n->font : NULL;
}

/* 0x00341000 (988 B) text i at y from the line (its newline dropped): a
   heading ("@text") or a name, by their settings; the height used */
static float TextScroller_AddText(TextScroller *self, char *line, float y, s32 i)
{
    ScreenTextFont *font;
    float advance = 0.0f;

    line[strlen(line) - 1] = '\0';
    if (line[0] == '@') {
        font = TextScroller_Font(self->headingFont);
        STEXT_CALL(&self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                const char *))(&self->texts[i], font, self->headingMaterial,
                                                               strlen(line + 1) + 1, line + 1);
        STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->texts[i], (s32)self->headingColor.z | ((s32)self->headingColor.x << 16 |
                   (s32)self->headingColor.y << 8));
        STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->texts[i], (s32)self->headingAlpha);
        STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(&self->texts[i],
                                                                         self->headingJustify);
        if (self->headingJustify == JUSTIFY_LEFT)
            STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                &self->texts[i], self->leftX + self->headingOffset, y);
        else if (self->headingJustify == JUSTIFY_RIGHT)
            STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                &self->texts[i], self->rightX - self->headingOffset, y);
        else
            STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                &self->texts[i], self->leftX + (self->rightX - self->leftX) * 0.5f, y);
        advance += self->nameOffsetY;
    } else {
        font = TextScroller_Font(self->nameFont);
        STEXT_CALL(&self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                const char *))(&self->texts[i], font, self->nameMaterial,
                                                               strlen(line) + 1, line);
        STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            &self->texts[i], (s32)self->nameColor.z | ((s32)self->nameColor.x << 16 |
                   (s32)self->nameColor.y << 8));
        STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            &self->texts[i], (s32)self->nameAlpha);
        STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(&self->texts[i], self->nameJustify);
        if (self->nameJustify == JUSTIFY_LEFT)
            STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                &self->texts[i], self->leftX + self->headingOffset + self->nameOffsetX, y);
        else if (self->nameJustify == JUSTIFY_RIGHT)
            STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                &self->texts[i], (self->rightX - self->headingOffset) - self->nameOffsetX, y);
        else
            STEXT_CALL(&self->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
                &self->texts[i], self->leftX + (self->rightX - self->leftX) * 0.5f, y);
        advance += self->nameSpacing;
    }
    return advance +
           ScreenTextFont_GetHeight(
               STEXT_CALL(&self->texts[i], STEXT_SLOT_GET_FONT, ScreenTextFont *(*)(ScreenText *))(&self->texts[i]));
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00447568 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00447580 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00447590 */
static const void *TextScroller_typeinfo_bases[] = {         /* 0x004475a0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TextScroller_typeinfo[2] = { "TextScroller", TextScroller_typeinfo_bases };        /* 0x004475b8 */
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
void *TextScroller_vtable[] = {               /* 0x00460d10 */
    (void *)TextScroller_typeinfo, 0, (void *)TextScroller_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)TextScroller_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)TextScroller_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
