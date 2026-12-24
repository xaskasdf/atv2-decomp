/* debug_console.h - the debug console (TU DebugConsole.cpp, our name,
 * 0x126fc0-0x1274cf), for the curated TUs: a GameObject holding up to 64
 * text lines a frame for the page shown, drawn through 64 ScreenTexts with
 * the "debug\debug" material; pages are numbers the users register (see
 * HiResMeter, Game's FPS and memory pages). The class's other methods
 * (ctor, page switching) are in the game layer.
 */
#ifndef CURATED_DEBUG_CONSOLE_H
#define CURATED_DEBUG_CONSOLE_H

#include "curated/text_overlay.h"       /* GameObject, ScreenText */

/* a line (0x5c B) */
typedef struct ConsoleLine {
    float       x;                  /* +0x00 */
    float       y;                  /* +0x04 */
    char        text[0x50];         /* +0x08 */
    s32         title;              /* +0x58 drawn in the title colour */
} ConsoleLine;

#define CONSOLE_LINES           64

/* the console (0x1958 B) */
typedef struct DebugConsole {
    GameObject  base;               /* +0x0000 its flags' GOFLAG_ACTIVE: shown */
    char        buf[0x200];         /* +0x0030 the line being formatted */
    s32         last;               /* +0x0230 the last line written this frame (-1) */
    ConsoleLine lines[CONSOLE_LINES]; /* +0x0234 */
    u8          pad1934[0xc];
    s32         pageCount;          /* +0x1940 pages registered */
    s32         page;               /* +0x1944 the page shown, -1 */
    s32         capacity;           /* +0x1948 lines */
    s32         field_194c;         /* +0x194c */
    ScreenText *texts;              /* +0x1950 64 */
    s32         ready;              /* +0x1954 */
} DebugConsole;

void  ScreenText_SetSize(ScreenText *self, float size);                         /* 0x00126fc0 */
void  DebugConsole_SetLine(DebugConsole *c, s32 line, const char *text, s32 title); /* 0x00126fd0 */
void  DebugConsole_Print(void *console, s32 channel, const char *fmt, ...);     /* 0x00127070 */
void  DebugConsole_Title(void *console, s32 channel, const char *fmt, ...);     /* 0x00127140 */
int   DebugConsole_Draw(void *console);                                         /* 0x00127220 */
void  ScreenText_SetJustify(ScreenText *self, s32 justify);                     /* 0x001274a0 */
void  ScreenText_SetColor(ScreenText *self, u32 color);                         /* 0x001274b0 */
void  ScreenText_SetPos(ScreenText *self, float x, float y);                    /* 0x001274c0 */

#endif /* CURATED_DEBUG_CONSOLE_H */
