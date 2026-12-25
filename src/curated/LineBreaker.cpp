/* LineBreaker.cpp - curated reconstruction of TU "LineBreaker.cpp"
 * (0x344960-0x3454bf, asserts at 0x447890): the word wrap
 * (curated/line_breaker.h): a tokenizer splits the text into words,
 * spaces (a tab four), CRs and LFs for a LegalLineFormer, which fills
 * lines of a width in a font and adds each to a list. Icon.cpp ends
 * before it.
 *
 * Checked against the disassembly.
 */
#include "curated/line_breaker.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern int   ContainerList_String_Add(ContainerList *self, char *s);            /* 0x00218560 (the
                                                                                   template emitted
                                                                                   in another TU) */

static const char kFile[] = "LineBreaker.cpp";

#define LISTENER_VTABLE         ((void **)LegalTokenListener_vtable)
#define LINEFORMER_VTABLE       (LegalLineFormer_vtable)

/* the listener's slots */
#define LST_WORD(l, s, n)       VIRTUAL_CALL((l), vptr, ((2) * 4), void (*)(LegalLineFormer *, const char *, s32))(l, s, n)
#define LST_SPACE(l)            VIRTUAL_CALL((l), vptr, ((3) * 4), void (*)(LegalLineFormer *))(l)
#define LST_RETURN(l)           VIRTUAL_CALL((l), vptr, ((4) * 4), void (*)(LegalLineFormer *))(l)
#define LST_END(l)              VIRTUAL_CALL((l), vptr, ((5) * 4), void (*)(LegalLineFormer *))(l)

LegalLineFormer *LegalLineFormer_ctor(LegalLineFormer *self, ContainerList *lines, s32 width,
                                      ScreenTextFont *font);
LegalTokenizer *LegalTokenizer_ctor(LegalTokenizer *self, const char *text,
                                    LegalLineFormer *listener);
void  LegalTokenizer_Run(LegalTokenizer *self);

/* 0x00344960 (212 B) text's lines into lines */
void LineBreaker_Break(const char *text, ContainerList *lines, s32 width, ScreenTextFont *font)
{
    LegalLineFormer *former;
    LegalTokenizer *tok;

    former = (LegalLineFormer *)Mem_New(0x214, kFile, 5);
    if (former != NULL)
        former = LegalLineFormer_ctor(former, lines, width, font);
    tok = (LegalTokenizer *)Mem_New(0x18, kFile, 6);
    if (tok != NULL)
        tok = LegalTokenizer_ctor(tok, text, former);
    LegalTokenizer_Run(tok);
    Mem_Delete(tok);
    Mem_Delete(former);
}

/* 0x00344a40 (60 B) */
LegalLineFormer *LegalLineFormer_ctor(LegalLineFormer *self, ContainerList *lines, s32 width,
                                      ScreenTextFont *font)
{
    self->vptr = LISTENER_VTABLE;
    self->vptr = LINEFORMER_VTABLE;
    self->lines = lines;
    self->width = width;
    self->font = font;
    self->state = 0;
    self->lineWidth = 0;
    self->lineLen = 0;
    self->wordEnd = 0;
    return self;
}

static void LegalLineFormer_Flow(LegalLineFormer *self, const char *text, s32 len);
static int  LegalLineFormer_Fits(LegalLineFormer *self, const char *text, s32 len, s32 *n,
                                 s32 *w);
static void LegalLineFormer_Append(LegalLineFormer *self, const char *text, s32 len);
static void LegalLineFormer_Flush(LegalLineFormer *self);
s32  LegalLineFormer_CharWidth(LegalLineFormer *self, char c);
static void LegalLineFormer_Emit(LegalLineFormer *self, const char *text, s32 len);

/* 0x00344a80 (216 B) listener slot 2: a word onto the line, or the line
   ended and the word flowed onto the next ones */
void LegalLineFormer_Word(LegalLineFormer *self, const char *text, s32 len)
{
    s32 n, w;

    switch (self->state) {
    case 0:
        if (self->lineWidth == 0) {
            LegalLineFormer_Flow(self, text, len);
        } else if (LegalLineFormer_Fits(self, text, len, &n, &w)) {
            LegalLineFormer_Append(self, text, len);
            self->lineWidth += w;
            self->wordEnd = self->lineLen;
        } else {
            LegalLineFormer_Flush(self);
            LegalLineFormer_Flow(self, text, len);
        }
        break;
    case 1:
        LegalLineFormer_Flow(self, text, len);
        self->state = 0;
        break;
    }
}

/* 0x00344b60 (152 B) listener slot 3: a space onto the line, or the line
   ended there */
void LegalLineFormer_Space(LegalLineFormer *self)
{
    s32 w;

    switch (self->state) {
    case 0:
        w = LegalLineFormer_CharWidth(self, ' ');
        if (self->lineWidth + w <= self->width) {
            self->line[self->lineLen++] = ' ';
            self->lineWidth += w;
        } else {
            LegalLineFormer_Flush(self);
            self->state = 1;
        }
        break;
    case 1:
        break;
    }
}

/* 0x00344c00 (76 B) listener slot 4: the line ended (once after an
   overflowing space) */
void LegalLineFormer_Return(LegalLineFormer *self)
{
    switch (self->state) {
    case 0:
        LegalLineFormer_Flush(self);
        break;
    case 1:
        self->state = 0;
        break;
    }
}

/* 0x00344c50 (60 B) listener slot 5: the last line */
void LegalLineFormer_End(LegalLineFormer *self)
{
    switch (self->state) {
    case 0:
        LegalLineFormer_Flush(self);
        break;
    case 1:
        break;
    }
}

/* 0x00344c90 (48 B) c's advance */
s32 LegalLineFormer_CharWidth(LegalLineFormer *self, char c)
{
    FontGlyph *g = self->font->glyphs[(u8)c];

    return (s32)g->metrics[0] + (s32)g->metrics[2];
}

/* 0x00344cc0 (64 B) the line up to its last word added; a new line */
static void LegalLineFormer_Flush(LegalLineFormer *self)
{
    LegalLineFormer_Emit(self, self->line, self->wordEnd);
    self->lineLen = 0;
    self->lineWidth = 0;
    self->wordEnd = 0;
}

/* 0x00344d00 (176 B) text's chars that fit added as lines until the rest
   fits; that onto the line */
static void LegalLineFormer_Flow(LegalLineFormer *self, const char *text, s32 len)
{
    s32 n, w;

    while (!LegalLineFormer_Fits(self, text, len, &n, &w)) {
        LegalLineFormer_Emit(self, text, n);
        text += n;
        len -= n;
    }
    LegalLineFormer_Append(self, text, len);
    self->lineWidth += w;
    self->wordEnd = self->lineLen;
}

/* 0x00344db0 (220 B) 1 when text fits the rest of the line; the chars
   that fit (*n) and their width (*w) */
static int LegalLineFormer_Fits(LegalLineFormer *self, const char *text, s32 len, s32 *n,
                                s32 *w)
{
    s32 room, cw, i;

    room = self->width - self->lineWidth;
    *n = 0;
    *w = 0;
    for (i = 0; i < len; i++) {
        cw = LegalLineFormer_CharWidth(self, text[i]);
        if (room < cw)
            return 0;
        room -= cw;
        (*n)++;
        *w += cw;
    }
    return 1;
}

/* 0x00344e90 (300 B) text onto the line (unrolled by eight in the
   binary) */
static void LegalLineFormer_Append(LegalLineFormer *self, const char *text, s32 len)
{
    s32 i;

    for (i = 0; i < len; i++)
        self->line[self->lineLen++] = text[i];
}

/* 0x00344fc0 (124 B) a copy of len chars of text added to the lines */
static void LegalLineFormer_Emit(LegalLineFormer *self, const char *text, s32 len)
{
    char *s = (char *)Mem_Alloc(len + 1, kFile, 146);

    strncpy(s, text, len);
    s[len] = '\0';
    ContainerList_String_Add(self->lines, s);
}

/* 0x00345040 (48 B) */
LegalTokenizer *LegalTokenizer_ctor(LegalTokenizer *self, const char *text,
                                    LegalLineFormer *listener)
{
    self->listener = listener;
    self->state = 0;
    self->text = text;
    self->pos = 0;
    self->wordStart = -1;
    self->wordEnd = -1;
    return self;
}

/* the word so far given (inlined) */
static inline void LegalTokenizer_Word(LegalTokenizer *self)
{
    LST_WORD(self->listener, self->text + self->wordStart, self->wordEnd - self->wordStart + 1);
    self->wordStart = -1;
    self->wordEnd = -1;
}

/* 0x00345070 (1104 B) the text's tokens to the listener: words, spaces (a
   tab four), CRs as returns (an LF after a CR dropped, one without a
   return), the end */
void LegalTokenizer_Run(LegalTokenizer *self)
{
    char c;
    s32 i;

    c = self->text[self->pos];
    while (c != '\0') {
        switch (self->state) {
        case 0:
            switch (c) {
            case '\n':
                LST_RETURN(self->listener);
                break;
            case '\r':
                LST_RETURN(self->listener);
                self->state = 2;
                break;
            case '\t':
                for (i = 0; i < 4; i++)
                    LST_SPACE(self->listener);
                break;
            case ' ':
                LST_SPACE(self->listener);
                break;
            default:
                self->wordStart = self->pos;
                self->wordEnd = self->pos;
                self->state = 1;
                break;
            }
            break;
        case 1:
            switch (c) {
            case '\n':
                LegalTokenizer_Word(self);
                LST_RETURN(self->listener);
                self->state = 0;
                break;
            case '\r':
                LegalTokenizer_Word(self);
                LST_RETURN(self->listener);
                self->state = 2;
                break;
            case '\t':
                LegalTokenizer_Word(self);
                for (i = 0; i < 4; i++)
                    LST_SPACE(self->listener);
                self->state = 0;
                break;
            case ' ':
                LegalTokenizer_Word(self);
                LST_SPACE(self->listener);
                self->state = 0;
                break;
            default:
                self->wordEnd = self->pos;
                break;
            }
            break;
        case 2:
            switch (c) {
            case '\n':
                self->state = 0;
                break;
            case '\r':
                LST_RETURN(self->listener);
                break;
            case '\t':
                for (i = 0; i < 4; i++)
                    LST_SPACE(self->listener);
                self->state = 0;
                break;
            case ' ':
                LST_SPACE(self->listener);
                self->state = 0;
                break;
            default:
                self->wordStart = self->pos;
                self->wordEnd = self->pos;
                self->state = 1;
                break;
            }
            break;
        }
        self->pos++;
        c = self->text[self->pos];
    }
    switch (self->state) {
    case 0:
        break;
    case 1:
        LegalTokenizer_Word(self);
        break;
    case 2:
        break;
    }
    LST_END(self->listener);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *LegalTokenListener_typeinfo[2] = { "LegalTokenListener", 0 };  /* 0x004478c8 */
void *LegalTokenListener_vtable[6] = {        /* 0x00460e90 pure */
    (void *)LegalTokenListener_typeinfo, 0, 0, 0, 0, 0 };
static const void *LegalLineFormer_typeinfo_bases[] = {      /* 0x004478d0 */
    (void *)LegalTokenListener_typeinfo, 0, 0, 0,
};
static const void *LegalLineFormer_typeinfo[2] = { "LegalLineFormer", LegalLineFormer_typeinfo_bases };     /* 0x004478e0 */
void *LegalLineFormer_vtable[] = {            /* 0x00460e70 */
    (void *)LegalLineFormer_typeinfo, 0, (void *)LegalLineFormer_Word, (void *)LegalLineFormer_Space,
    (void *)LegalLineFormer_Return, (void *)LegalLineFormer_End,
};
