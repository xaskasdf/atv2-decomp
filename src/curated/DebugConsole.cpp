/* DebugConsole.cpp - curated reconstruction of the assert-less TU of the
 * debug console's text (0x126fc0-0x1274cf; our name - it sorts between
 * Cubedraw.cpp and DmaRenderItem.cpp): the lines of the page shown, set
 * by Print and Title (formatted with vsnprintf) and drawn once a frame
 * through the console's ScreenTexts (full screen while the game is split),
 * plus four inline ScreenText setters emitted here first (PSXScreenText's
 * vtable 0x45d910 points at them). The console's other methods are in
 * the game layer.
 *
 * Checked against the disassembly.
 */
#include <stdarg.h>
#include "curated/debug_console.h"
#include "curated/game.h"               /* Game (g_gameConfig) */
#include "curated/psx_render.h"         /* g_renderer, g_materialTable, NamedTable_FindIndex */
#include "curated/icon.h"             /* PSXTextIcon_SetMaterialId */

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                       /* 0x00370160 */
extern "C" s32   vsnprintf(char *buf, u32 n, const char *fmt, va_list ap);          /* 0x00103a80 */

#define RT_SLOT_WAIT_DMA_       0x28

static s32  s_drawTag;                          /* 0x00463b40 set each draw, never read */

#define CONSOLE(c)              ((DebugConsole *)(c))

/* 0x00126fc0 (8 B) PSXScreenText vtable slot 21 */
void ScreenText_SetSize(ScreenText *self, float size)
{
    self->size = size;
}

/* 0x00126fd0 (156 B) line's text (at most 0x4f characters) and colour,
   when it changed */
void DebugConsole_SetLine(DebugConsole *c, s32 line, const char *text, s32 title)
{
    if (line >= c->capacity)
        return;
    if (strcmp(c->lines[line].text, text) != 0) {
        strncpy(c->lines[line].text, text, 0x4f);
        c->lines[line].text[0x4f] = '\0';
        c->lines[line].title = title;
    }
}

/* 0x00127070 (196 B) a line on page channel (only while shown and that
   page is up) */
void DebugConsole_Print(void *console, s32 channel, const char *fmt, ...)
{
    DebugConsole *c = CONSOLE(console);
    va_list ap;

    if (!(c->base.flags & GOFLAG_ACTIVE) || channel != c->page)
        return;
    if (c->last + 1 < c->capacity) {
        va_start(ap, fmt);
        vsnprintf(c->buf, 0x200, fmt, ap);
        va_end(ap);
        DebugConsole_SetLine(CONSOLE(console), ++c->last, c->buf, 0);
    }
}

/* 0x00127140 (220 B) the same in the title colour */
void DebugConsole_Title(void *console, s32 channel, const char *fmt, ...)
{
    DebugConsole *c = CONSOLE(console);
    va_list ap;

    if (!(c->base.flags & GOFLAG_ACTIVE) || channel != c->page)
        return;
    if (!(c->base.flags & GOFLAG_ACTIVE) || !(c->last + 1 < c->capacity))
        return;
    va_start(ap, fmt);
    vsnprintf(c->buf, 0x200, fmt, ap);
    va_end(ap);
    DebugConsole_SetLine(CONSOLE(console), ++c->last, c->buf, 1);
}

/* 0x00127220 (640 B) the frame's lines drawn (title lines in 0xffff0000)
   with the "debug\debug" material, then forgotten; the viewport made full
   screen meanwhile when there is a second view. 1 */
int DebugConsole_Draw(void *console)
{
    DebugConsole *c = CONSOLE(console);
    s32 rect[4];
    s32 material;
    s32 i;

    if (c->last == -1 || c->ready == 0 || c->page == -1)
        return 1;
    static s32 s_unused = -1;           /* 0x00463b48, guarded */
    s_drawTag = s_unused;
    if (((Game *)g_gameConfig)->cameras[1] != NULL) {
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA_, void (*)(Renderer *))(g_renderer);
        Camera_GetViewportRect(g_renderer->camera, rect);
        Camera_SetViewportClamped(g_renderer->camera, 0, 0, 640, 448);
    }
    material = NamedTable_FindIndex(g_materialTable, "debug\\debug", 1);
    for (i = 0; i < CONSOLE_LINES; i++)
        PSXTextIcon_SetMaterialId(c->texts[i].icon, material);
    for (i = 0; i <= c->last; i++) {
        STEXT_CALL(&c->texts[i], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(&c->texts[i], c->lines[i].text);
        STEXT_CALL(&c->texts[i], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(&c->texts[i], c->lines[i].x, c->lines[i].y);
        if (c->lines[i].title == 1)
            STEXT_CALL(&c->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(&c->texts[i], 0xffff0000);
        else
            STEXT_CALL(&c->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(&c->texts[i], 0xffffffff);
        STEXT_CALL(&c->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(&c->texts[i], 0);
        STEXT_CALL(&c->texts[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(&c->texts[i]);
    }
    c->last = -1;
    if (((Game *)g_gameConfig)->cameras[1] != NULL) {
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA_, void (*)(Renderer *))(g_renderer);
        Camera_SetViewportClamped(g_renderer->camera, rect[0], rect[1], rect[2] - rect[0],
                                  rect[3] - rect[1]);
    }
    return 1;
}

/* 0x001274a0 (8 B) PSXScreenText vtable slot 24 */
void ScreenText_SetJustify(ScreenText *self, s32 justify)
{
    self->justify = justify;
}

/* 0x001274b0 (8 B) slot 11 */
void ScreenText_SetColor(ScreenText *self, u32 color)
{
    self->color = color;
}

/* 0x001274c0 (12 B) slot 7 */
void ScreenText_SetPos(ScreenText *self, float x, float y)
{
    self->x = x;
    self->y = y;
}
