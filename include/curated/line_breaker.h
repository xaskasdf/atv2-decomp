/* line_breaker.h - the word wrap (TU LineBreaker.cpp, 0x344960-0x3454bf),
 * for the curated TUs: a text's words flowed into lines of a width in a
 * font (each line a new string added to a list); a word too long for a
 * line of its own is cut where it overflows.
 */
#ifndef CURATED_LINE_BREAKER_H
#define CURATED_LINE_BREAKER_H

#include "curated/screen_text_font.h"   /* ScreenTextFont, ContainerList */

/* the listener of a text's tokens (LegalTokenListener, vtable 0x460e90:
   pure) as the line former is (LegalLineFormer, vtable 0x460e70, 0x214 B) */
typedef struct LegalLineFormer {
    void      **vptr;               /* +0x000 slot 2 Word(text, len), 3 Space, 4 Return,
                                       5 End */
    ContainerList *lines;           /* +0x004 the lines made (char *) */
    s32         state;              /* +0x008 1: the last space overflowed the line */
    s32         width;              /* +0x00c the line's, in pixels */
    ScreenTextFont *font;           /* +0x010 */
    char        line[0x1f4];        /* +0x014 the line so far */
    s32         lineWidth;          /* +0x208 */
    s32         lineLen;            /* +0x20c */
    s32         wordEnd;            /* +0x210 the line's length up to its last word */
} LegalLineFormer;

/* the tokenizer (0x18 B) */
typedef struct LegalTokenizer {
    LegalLineFormer *listener;      /* +0x00 */
    s32         state;              /* +0x04 0 between words, 1 in a word, 2 after a CR */
    const char *text;               /* +0x08 */
    s32         pos;                /* +0x0c */
    s32         wordStart;          /* +0x10 -1 */
    s32         wordEnd;            /* +0x14 -1 */
} LegalTokenizer;

void  LineBreaker_Break(const char *text, ContainerList *lines, s32 width,
                        ScreenTextFont *font);                                  /* 0x00344960 */

#endif /* CURATED_LINE_BREAKER_H */
