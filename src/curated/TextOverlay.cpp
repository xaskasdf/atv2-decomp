/* TextOverlay.cpp - curated reconstruction of TU "TextOverlay.cpp"
 * (0x188ea0-0x189f9f, asserts at 0x420b00): TextOverlay (vtable 0x453540
 * : GameObject, 0x190 B; see curated/text_overlay.h). PSXWater.cpp ends
 * before it; MediaControl (vtable 0x4535c0, no asserts) follows at
 * 0x189fa0.
 *
 * Show starts a blink/timeout, an optional fade (delay, then alpha, scale
 * and rotation eased over their times); MoveTo, FadeTo and the counter
 * ("%s%d%s", counting up to a target) run in Tick, which also records the
 * values Render3D gives the text. Locked overlays ignore the setters until
 * their fade has started.
 *
 * Nine inline PSXScreenText methods (vtable 0x45d910) are emitted in this
 * TU between its functions.
 *
 * Checked against the disassembly.
 */
#include "curated/text_overlay.h"
#include "curated/vtables.h"
#include "curated/screen_text_font.h"   /* ScreenTextFontManager_* */

extern void  Camera_GetViewportSize(Camera *cam, s32 *rect);                    /* 0x0011b540: 0, 0,
                                                                                   +0x1f8, +0x1fc */

static const char kFile[] = "TextOverlay.cpp";

#define FONT_LIST               (*(ScreenTextFontManager **)((u8 *)g_gameConfig + 0x2a4))

void TextOverlay_Hide(TextOverlay *self);
void TextOverlay_SetColor(TextOverlay *self, u32 color);
void TextOverlay_SetAlpha(TextOverlay *self, s32 alpha);
void TextOverlay_SetScale(TextOverlay *self, float scale);
void TextOverlay_SetRotation(TextOverlay *self, float rotation);

/* 0x00188ea0 (356 B) */
TextOverlay *TextOverlay_ctor(TextOverlay *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = TextOverlay_vtable;
    self->text = NULL;
    self->font = NULL;
    self->justify = 3;
    self->active = 0;
    self->blinkPeriod = 0.0f;
    self->blinkTimer = 0.0f;
    self->visible = 1;
    self->duration = -1.0f;
    self->forever = 0;
    self->camera = NULL;
    self->moveElapsed = 0.0f;
    self->alphaElapsed = 0.0f;
    self->scaleElapsed = 0.0f;
    self->rotationElapsed = 0.0f;
    self->moveTime = 0.0f;
    self->alphaNow = 0;
    self->alphaTime = 0.0f;
    self->scaleTime = 0.0f;
    self->rotationTime = 0.0f;
    self->screenScaleX = 1.0f;
    self->screenScaleY = 1.0f;
    self->locked = 0;
    self->fadeDelay = -1.0f;
    self->count = 0;
    self->countTarget = 0;
    self->countRate = 0.0f;
    self->counting = 0;
    strcpy(self->prefix, "");
    strcpy(self->suffix, "");
    self->colorSet = 0;
    self->alphaSet = 0;
    self->scaleSet = 0;
    self->rotationSet = 0;
    return self;
}

/* 0x00189010 (136 B) vtable slot 0 */
TextOverlay *TextOverlay_dtor(TextOverlay *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TextOverlay_vtable;
        if (self->text != NULL)
            if (self->text != NULL)                 /* delete: its own test */
                STEXT_CALL(self->text, STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(self->text, 1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001890a0 (664 B) the text in the font named font, at 502, 315 of a
   640 x 448 screen (the camera's, scaled), opaque, unscaled, unturned */
TextOverlay *TextOverlay_Init(TextOverlay *self, const char *font, const char *text,
                              Camera *camera, s32 arg)
{
    s32         rect[4];
    FontNode   *entry;
    void       *mem;
    ScreenText *t;
    s16         a;
    float       f;

    self->camera = camera;
    if (self->camera != NULL) {
        Camera_GetViewportSize(self->camera, rect);
        self->screenScaleX = 640.0f / (float)(rect[2] - rect[0]);
        self->screenScaleY = 448.0f / (float)(rect[3] - rect[1]);
    } else {
        self->screenScaleX = 1.0f;
        self->screenScaleY = 1.0f;
    }
    self->rect[0] = (s32)(502.0f / self->screenScaleX);
    self->rect[2] = self->rect[0] + 0x80;
    self->rect[1] = (s32)(315.0f / self->screenScaleY);
    self->rect[3] = self->rect[1] + 0x10;
    {
        const char *names[1] = { font };

        ScreenTextFontManager_LoadFonts(FONT_LIST, 1, names, 0);
    }
    entry = ScreenTextFontManager_Find(FONT_LIST, font);
    self->font = (entry != NULL) ? entry->font : NULL;
    mem = Mem_New(0x4c, kFile, 97);
    if (mem != NULL)
        mem = (__typeof__(mem))PSXScreenText_ctor(mem);
    self->text = (__typeof__(self->text))mem;
    t = self->text;
    STEXT_CALL(t, STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                            const char *))(t, self->font, text, arg, "");
    STEXT_CALL(self->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->text,
                                                                            0xffffffff);
    STEXT_CALL(self->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(self->text, 0xff);
    a = STEXT_CALL(self->text, STEXT_SLOT_GET_ALPHA, s16 (*)(ScreenText *))(self->text);
    self->alpha = a;
    self->alphaFrom = a;
    self->fadeAlpha = a;
    STEXT_CALL(self->text, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->text, 1.0f);
    f = STEXT_CALL(self->text, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(self->text);
    self->scale = f;
    self->scaleFrom = f;
    self->fadeScale = f;
    STEXT_CALL(self->text, STEXT_SLOT_SET_ROTATION, void (*)(ScreenText *, float))(self->text,
                                                                                 0.0f);
    f = STEXT_CALL(self->text, STEXT_SLOT_GET_ROTATION, float (*)(ScreenText *))(self->text);
    self->rotation = f;
    self->rotationFrom = f;
    self->fadeRotation = f;
    GameObject_Self(&self->base);
    return self;
}

/* 0x00189340 (8 B) PSXScreenText vtable slot 16 (inline, emitted here) */
float ScreenText_GetRotation(ScreenText *self)
{
    return self->rotation;
}

/* 0x00189350 (8 B) slot 15 (inline) */
void ScreenText_SetRotation(ScreenText *self, float rotation)
{
    self->rotation = rotation;
}

/* 0x00189360 (8 B) slot 20 (inline) */
float ScreenText_GetScale(ScreenText *self)
{
    return self->scale;
}

/* 0x00189370 (8 B) slot 19 (inline) */
void ScreenText_SetScale(ScreenText *self, float scale)
{
    self->scale = scale;
}

/* 0x00189380 (8 B) slot 14 (inline) */
s16 ScreenText_GetAlpha(ScreenText *self)
{
    return self->alpha;
}

/* 0x00189390 (8 B) slot 13 (inline) */
void ScreenText_SetAlpha(ScreenText *self, s16 alpha)
{
    self->alpha = alpha;
}

/* 0x001893a0 (8 B) slot 25 (inline): nothing */
void ScreenText_virtual_25(ScreenText *self)
{
}

/* 0x001893b0 (1612 B) vtable slot 12 */
int TextOverlay_Tick(TextOverlay *self, float dt)
{
    s32   view[4];
    char  buf[0x100];
    float sx, sy, t;
    s32   alpha, n;

    self->colorSet = 0;
    self->alphaSet = 0;
    self->scaleSet = 0;
    self->rotationSet = 0;
    if (self->camera != NULL) {
        Camera_GetViewportSize(self->camera, view);
    } else {
        view[0] = 0;
        view[2] = 640;
        view[1] = 0;
        view[3] = 448;
    }
    sx = 640.0f / (float)(view[2] - view[0]);
    sy = 448.0f / (float)(view[3] - view[1]);
    if (sx != self->screenScaleX)
        self->screenScaleX = sx;
    if (sy != self->screenScaleY)
        self->screenScaleY = sy;

    /* shown for a while, blinking */
    if (self->active) {
        if (!(self->duration < 0.0f)) {
            self->duration -= dt;
            self->blinkTimer -= dt;
            if (self->blinkTimer <= 0.0f && !(self->blinkPeriod <= 0.0f)) {
                self->visible = !self->visible;
                self->blinkTimer = self->blinkPeriod;
            }
        } else if (!self->forever) {
            TextOverlay_Hide(self);
        } else {
            self->blinkTimer -= dt;
            if (self->blinkTimer <= 0.0f && !(self->blinkPeriod <= 0.0f)) {
                self->visible = !self->visible;
                self->blinkTimer = self->blinkPeriod;
            }
        }
    } else {
        self->locked = 0;
    }

    /* the move */
    if (self->target[0] != self->rect[0] || self->target[1] != self->rect[1]) {
        self->target[0] = (s32)((float)self->target[0] / self->screenScaleX);
        self->target[1] = (s32)((float)self->target[1] / self->screenScaleY);
        if (self->moveTime == 0.0f || !(self->moveElapsed < self->moveTime)) {
            memcpy(self->rect, self->target, sizeof(self->rect));
        } else {
            FTOI_STORE_S(self->rect[0], 0.5f + (float)(self->target[0] - self->from[0]) * (self->moveElapsed / self->moveTime));
            FTOI_STORE_S(self->rect[1], 0.5f + (float)(self->target[1] - self->from[1]) * (self->moveElapsed / self->moveTime));
            self->rect[0] += self->from[0];
            self->rect[1] += self->from[1];
            self->moveElapsed += dt;
        }
    }

    /* alpha, scale and rotation eased */
    alpha = self->alpha;
    if (alpha != STEXT_CALL(self->text, STEXT_SLOT_GET_ALPHA, s16 (*)(ScreenText *))(self->text)) {
        if (!(self->alphaElapsed < self->alphaTime))
        {
            TextOverlay_SetAlpha(self, alpha);
        }
    else
        {
            self->alphaNow = self->alphaFrom +
                             (s32)((float)(alpha - self->alphaFrom) *
                                   (self->alphaElapsed / self->alphaTime));
            TextOverlay_SetAlpha(self, self->alphaNow);
            self->alphaElapsed += dt;
        }
    }
    if (self->scale != STEXT_CALL(self->text, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(
                           self->text)) {
        if (!(self->scaleElapsed < self->scaleTime))
        {
            TextOverlay_SetScale(self, self->scale);
        }
    else
        {
            TextOverlay_SetScale(self, self->scaleFrom + (self->scale - self->scaleFrom) *
                                                         (self->scaleElapsed / self->scaleTime));
            self->scaleElapsed += dt;
        }
    }
    if (self->rotation != STEXT_CALL(self->text, STEXT_SLOT_GET_ROTATION,
                                     float (*)(ScreenText *))(self->text)) {
        if (!(self->rotationElapsed < self->rotationTime))
        {
            TextOverlay_SetRotation(self, self->rotation);
        }
    else
        {
            TextOverlay_SetRotation(self, self->rotationFrom +
                                              (self->rotation - self->rotationFrom) *
                                              (self->rotationElapsed / self->rotationTime));
            self->rotationElapsed += dt;
        }
    }

    /* the counter */
    if (self->counting && self->count < self->countTarget) {
        FTOI_STORE_S(n, 0.5f + self->countRate * dt);
        self->count += n;
        if (self->count > self->countTarget) {
            self->count = self->countTarget;
            self->counting = 0;
        }
        snprintf(buf, sizeof(buf), "%s%d%s", self->prefix, self->count, self->suffix);
        STEXT_CALL(self->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
            self->text, buf);
    }

    /* the fade, after its delay */
    if (!(self->fadeDelay < 0.0f)) {
        self->fadeDelay -= dt;
    } else if (self->fadeDelay != -1.0f) {
        self->fadeDelay = -1.0f;
        self->alpha = self->fadeAlpha;
        if (self->alpha > 0xff)
            self->alpha = 0xff;
        else if (self->alpha < 0)
            self->alpha = 0;
        self->alphaFrom = STEXT_CALL(self->text, STEXT_SLOT_GET_ALPHA, s16 (*)(ScreenText *))(
            self->text);
        self->alphaElapsed = 0.0f;
        self->scale = self->fadeScale;
        if (self->scale < 0.0f)
            self->scale = 0.0f;
        self->scaleFrom = STEXT_CALL(self->text, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(
            self->text);
        self->scaleElapsed = 0.0f;
        self->rotation = self->fadeRotation;
        self->rotationFrom = STEXT_CALL(self->text, STEXT_SLOT_GET_ROTATION,
                                        float (*)(ScreenText *))(self->text);
        self->rotationElapsed = 0.0f;
    }
    return 1;
}

/* the text drawn with what Tick decided (inlined twice) */
static inline void TextOverlay_Draw(TextOverlay *self)
{
    STEXT_CALL(self->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->text,
                                                                            self->color);
    STEXT_CALL(self->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
        self->text, (s32)self->alphaValue);
    STEXT_CALL(self->text, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->text,
                                                                              self->scaleValue);
    STEXT_CALL(self->text, STEXT_SLOT_SET_ROTATION, void (*)(ScreenText *, float))(
        self->text, self->rotationValue);
    STEXT_CALL(self->text, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
        self->text, (float)self->rect[0], (float)self->rect[1]);
    STEXT_CALL(self->text, STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->text,
                                                                              self->justify);
    STEXT_CALL(self->text, STEXT_SLOT_DRAW, void (*)(ScreenText *))(self->text);
}

/* 0x00189a00 (488 B) vtable slot 16: drawn when shown and in the blink's
   on state, from its camera only when it has one */
int TextOverlay_Render3D(TextOverlay *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497690, guarded */

    (void)s_unused;
    if (self->camera != NULL) {
        if (self->camera == g_renderer->camera && self->active && self->visible) {
            TextOverlay_Draw(self);                             /* inlined */
        }
    } else {
        if (self->active && self->visible)
            TextOverlay_Draw(self);                         /* inlined */
    }
    GameObject_Render3D(&self->base);
    return 1;
}

/* 0x00189bf0 (52 B) */
void TextOverlay_SetText(TextOverlay *self, const char *text)
{
    if (!self->locked)
        STEXT_CALL(self->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
            self->text, text);
}

/* 0x00189c30 (20 B) */
const char *TextOverlay_GetText(TextOverlay *self)
{
    return STEXT_CALL(self->text, STEXT_SLOT_GET_TEXT, const char *(*)(ScreenText *))(self->text);
}

/* 0x00189c50 (52 B) the text's position */
Vec4 TextOverlay_GetPosition(TextOverlay *self)
{
    return STEXT_CALL(self->text, STEXT_SLOT_GET_POS, Vec4 (*)(ScreenText *))(self->text);
}

/* the vector constructor with arguments (evaluated last to first) */
static inline void Vec4_Ctor(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

/* 0x00189c90 (36 B) PSXScreenText vtable slot 10 (inline, emitted here):
   x, y, 0, 1 */
Vec4 *ScreenText_GetPosition(Vec4 *out, ScreenText *self)
{
    Vec4_Ctor(out, self->x, self->y, 0.0f, 1.0f);
    return out;
}

/* 0x00189cc0 (40 B) */
void TextOverlay_SetColorUnlocked(TextOverlay *self, u32 color)
{
    if (!self->locked)
        TextOverlay_SetColor(self, color);
}

/* 0x00189cf0 (196 B) shown with alpha, scale and rotation, blinking every
   blink seconds (0: steady), for duration seconds (< 0: until hidden);
   with fadeDelay > -1, after it the alpha, scale and rotation go to the
   fade's values over their times, and the overlay is locked till then */
void TextOverlay_Show(TextOverlay *self, s32 alpha, s32 lock, s32 fadeAlpha, float blink,
                      float duration, float scale, float rotation, float fadeDelay,
                      float fadeScale, float fadeRotation, float alphaTime, float scaleTime,
                      float rotationTime)
{
    if (!(self->locked)) {
        self->locked = lock;
        self->active = 1;
        self->blinkTimer = blink;
        self->blinkPeriod = blink;
        self->visible = 1;
        if (!(duration < 0.0f))
        {
            self->duration = duration;
            self->forever = 0;
        }
    else
        {
            self->forever = 1;
        }
        self->alpha = alpha;
        self->alphaValue = (float)self->alpha;
        self->alphaSet = 1;
        self->scale = scale;
        self->scaleValue = scale;
        self->scaleSet = 1;
        self->rotation = rotation;
        self->rotationValue = rotation;
        self->rotationSet = 1;
        self->fadeDelay = fadeDelay;
        if (!(fadeDelay <= -1.0f)) {
            self->fadeAlpha = fadeAlpha;
            self->alphaTime = alphaTime;
            self->fadeScale = fadeScale;
            self->scaleTime = scaleTime;
            self->fadeRotation = fadeRotation;
            self->rotationTime = rotationTime;
            self->locked = 1;
        } else {
            self->fadeAlpha = alpha;
            self->fadeScale = scale;
            self->fadeRotation = rotation;
        }
    }
}

/* 0x00189dc0 (24 B) */
void TextOverlay_Hide(TextOverlay *self)
{
    self->active = 0;
    self->forever = 0;
    self->duration = -1.0f;
    self->locked = 0;
}

/* 0x00189de0 (24 B) */
void TextOverlay_SetJustify(TextOverlay *self, s32 justify)
{
    if (!self->locked)
        self->justify = justify;
}

/* 0x00189e00 (100 B) a move to x, y over time seconds (0: at once) */
void TextOverlay_MoveTo(TextOverlay *self, s32 x, s32 y, float time)
{
    if (!(self->locked)) {
        self->moveTime = time;
        self->moveElapsed = 0.0f;
        self->target[0] = x;
        self->target[1] = y;
        self->from[0] = self->rect[0];
        self->from[1] = self->rect[1];
        if (self->moveTime == 0.0f)
            memcpy(self->rect, self->target, sizeof(self->rect));
    }
}

/* 0x00189e70 (164 B) a fade to alpha (0..255) over time seconds */
void TextOverlay_FadeTo(TextOverlay *self, s32 alpha, float time)
{
    if (!(self->locked)) {
        self->alphaTime = time;
        self->alphaElapsed = 0.0f;
        self->alpha = alpha;
        if (self->alpha > 255)
            self->alpha = 0xff;
        else if (self->alpha < 0)
            self->alpha = 0;
        self->alphaFrom = STEXT_CALL(self->text, STEXT_SLOT_GET_ALPHA, s16 (*)(ScreenText *))(
            self->text);
        if (time == 0.0f)
            TextOverlay_SetAlpha(self, self->alpha);
    }
}

/* 0x00189f20 (12 B) PSXScreenText vtable slot 17 (inline, emitted here) */
void ScreenText_SetDrawPosition(ScreenText *self, float x, float y)
{
    self->drawX = x;
    self->drawY = y;
}

/* 0x00189f30 (20 B) */
void TextOverlay_SetTextSize(TextOverlay *self, float size)
{
    STEXT_CALL(self->text, STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))(self->text, size);
}

/* 0x00189f50 (16 B) */
void TextOverlay_SetColor(TextOverlay *self, u32 color)
{
    self->colorSet = 1;
    self->color = color;
}

/* 0x00189f60 (24 B) */
void TextOverlay_SetAlpha(TextOverlay *self, s32 alpha)
{
    self->alphaSet = 1;
    self->alphaValue = (float)alpha;
}

/* 0x00189f80 (16 B) */
void TextOverlay_SetScale(TextOverlay *self, float scale)
{
    self->scaleSet = 1;
    self->scaleValue = scale;
}

/* 0x00189f90 (16 B) */
void TextOverlay_SetRotation(TextOverlay *self, float rotation)
{
    self->rotationSet = 1;
    self->rotationValue = rotation;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420b38 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420b50 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420b60 */
static const void *TextOverlay_typeinfo_bases[] = {          /* 0x00420b70 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TextOverlay_typeinfo[2] = { "TextOverlay", TextOverlay_typeinfo_bases };         /* 0x00420b88 */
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
void *TextOverlay_vtable[] = {                /* 0x00453540 */
    (void *)TextOverlay_typeinfo, 0, (void *)TextOverlay_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)TextOverlay_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)TextOverlay_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
