/* QuadzillaUIWidgets.cpp - curated reconstruction of TU
 * "QuadzillaUIWidgets.cpp" (0x2aca00-0x2b470f, its name at 0x436c30): the
 * game's own front-end widgets (curated/quadzilla_ui_widgets.h) on the
 * engine's (curated/ui.h) - QuadzillaWidgetText (lines in a ScreenText
 * font), QuadzillaWidgetHighlightIcon (an image lit by its keys),
 * QuadzillaUIWidgetAnimatedIcon (its maps played on focus),
 * QuadzillaUIWidgetSliderIcon (moved in steps by two keys),
 * QuadzillaUIWidgetScrollText (a text scrolled a line at a time), the riders
 * (QuadzillaUIWidgetSoultreeCharacter dressed in the profile's gear,
 * QuadzillaUIWidgetAmbientCharacter idling between animations) and the
 * jukebox's and game list's movement controls; ContainerQueue.h's copies
 * close the TU. QuadzillaUIPages.cpp ends before it; PSXScreenObjects.cpp
 * follows.
 *
 * Checked against the disassembly.
 */
#include "curated/physics_object.h"     /* Quat */
#include "curated/vu0.h"
#include "curated/quadzilla_ui_widgets.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_objects.h" /* QuadzillaUIJukeboxControl */
#include "curated/quadzilla_game.h"     /* QuadzillaGame (the fonts, the control) */
#include "curated/screen_text_font.h"   /* ScreenTextFontManager_Find */
#include "curated/psx_video_card.h"     /* PSXVideoCard (zmask) */
#include "curated/psx_control.h"        /* ControlInterface */
#include "curated/psx_render.h"         /* Mem_*, strlen, memset, g_materialTable, g_renderer */
#include "curated/quadzilla_settings.h" /* QuadzillaSettings (network) */
#include "curated/character.h"          /* Character, CharacterMotion, Motion, KeyFrameController */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/vec4_make.h"
#include "curated/v4.h"
#include "curated/quat_matrix.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern char *strtok(char *s, const char *delim);                                /* 0x00371398 */
extern int   ControlBinding_IsMapped(s32 action, s32 kind, const struct ControlBinding *b,
                                     u32 modifiers);                            /* 0x00121cb0 */
extern TextOverlay *TextOverlay_Init(TextOverlay *self, const char *font, const char *text,
                                     Camera *camera, s32 arg);                  /* 0x001890a0 */
extern void  TextOverlay_SetText(TextOverlay *self, const char *text);          /* 0x00189bf0 */
extern const char *TextOverlay_GetText(TextOverlay *self);                      /* 0x00189c30 */
extern Vec4 TextOverlay_GetPosition(TextOverlay *self);                         /* 0x00189c50 */
extern void  TextOverlay_SetColorUnlocked(TextOverlay *self, u32 color);        /* 0x00189cc0 */
extern void  TextOverlay_Show(TextOverlay *self, s32 alpha, s32 lock, s32 fadeAlpha, float blink,
                              float duration, float scale, float rotation, float fadeDelay,
                              float fadeScale, float fadeRotation, float alphaTime,
                              float scaleTime, float rotationTime);             /* 0x00189cf0 */
extern void  TextOverlay_SetJustify(TextOverlay *self, s32 justify);            /* 0x00189de0 */
extern void  TextOverlay_MoveTo(TextOverlay *self, s32 x, s32 y, float time);   /* 0x00189e00 */
extern void  TextOverlay_FadeTo(TextOverlay *self, s32 alpha, float time);      /* 0x00189e70 */
extern void  TextOverlay_SetTextSize(TextOverlay *self, float size);            /* 0x00189f30 */
/* the riders' (Motnctrl.cpp, Soultree.cpp, the runtime's) */
extern void  Character_SavePose(Character *self);                               /* 0x0013e9d0 */
extern void  Character_SaveBlendSource(Character *self);                        /* 0x0013ea60 */
extern CharacterMotion *Character_FindEntry(Character *self, Motion *m);        /* 0x0013eb50 */
extern void  Character_BlendToTime(Character *self, CharacterMotion *e, int keepPhase,
                                   float blend);                                /* 0x0013ec20 */
extern void  SoultreeObject_SetOrientation(SoultreeNode *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, Vec4Arg p);  /* 0x001657c0 */
extern void  SoultreeObject_GetPositionIn(SoultreeNode *self, SoultreeNode *space, Vec4 *p); /* 0x00165af0 */
extern void  SoultreeObject_SetLocalMatrix(SoultreeNode *self, const Vec4 *m);  /* 0x00165c40 */
extern void  SoultreeObject_GetMatrixIn(SoultreeNode *self, SoultreeNode *space, Vec4 *m); /* 0x00165cd0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern SoultreeNode *SoultreeObject_FindByName(SoultreeNode *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_RemoveFromSpace(SoultreeNode *self);                 /* 0x00168180 */
extern Vec4 *Vec4_ctor(Vec4 *self);                                             /* 0x0011a3d0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */
extern char  g_uiAnimDir[];                     /* 0x00406f10 "ui\frontend\anim\" */
/* the game list's pages (the Medius connection's, not yet curated) */
extern void  MediusNetworkConnection_NextPage(GameObject *self);                /* 0x00316830 the
                                                                                   next 50 games
                                                                                   asked */
extern void  MediusNetworkConnection_PrevPage(GameObject *self);                /* 0x00316880 */

static const char kFile[] = "QuadzillaUIWidgets.cpp";

#define WIDGET_TEXT_VTABLE      (QuadzillaWidgetText_vtable)
#define HIGHLIGHT_ICON_VTABLE   (QuadzillaWidgetHighlightIcon_vtable)
#define ANIMATED_ICON_VTABLE    (QuadzillaUIWidgetAnimatedIcon_vtable)
#define SLIDER_ICON_VTABLE      (QuadzillaUIWidgetSliderIcon_vtable)
#define SCROLL_TEXT_VTABLE      (QuadzillaUIWidgetScrollText_vtable)
#define SOULTREE_CHAR_VTABLE    (QuadzillaUIWidgetSoultreeCharacter_vtable)
#define AMBIENT_CHAR_VTABLE     (QuadzillaUIWidgetAmbientCharacter_vtable)
#define JUKEBOX_MC_VTABLE       (QuadzillaUIWidgetJukeboxMovementControl_vtable)
#define GAMELIST_MC_VTABLE      (QuadzillaUIWidgetGameListMovementControl_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define STEXT_CALL(t, slot, T)  VIRTUAL_CALL((t), vptr, (slot), T)
/* the control's (its vptr at +0xd20) slot 0x18: an action held */
#define CONTROL_HELD(action)    VIRTUAL_CALL(( \
                                    &GAME()->base.base.control->base), vptr, 0x18, int (*)(ControlInterface *, u32, s32, u32, s32))( \
                                    &GAME()->base.base.control->base, action, 2, 0x80000000, 0)
#define RENDERER_SYNC() \
    (VIRTUAL_CALL_AT(0x50, 0x24, void (*)(void *, int))(g_renderer, 0))
#define RUNNING(c)              (((c)->flags & GOFLAG_ACTIVE) && \
                                 !((c)->bits.paused || (c)->bits.dead))
#define ENABLED(c)              (((c)->flags & GOFLAG_ACTIVE) && !((c)->bits.dead))
#define MATERIAL(id)            ((PSXSurfaceMaterial *)g_materialTable->entries[id].object)
#define MOD_ANY                 (0x80000000)
/* the riders' own slots (byte offsets) */
#define QCHAR_SLOT_INSERT       0xb4    /* 43 (kind, const char *mcf, space, ParameterBlock *) */
#define QCHAR_SLOT_LOAD         0xb8    /* 44: the characters (1) */
#define QCHAR_SLOT_OUTRO        0xbc    /* 45 (s32 pose) */
#define QCHAR_SLOT_NEXT_ANIM    0xc0    /* 46 */
/* a position controller's (vptr at +0x10) */
#define KF_CALL(k, slot)        VIRTUAL_CALL((k), vptr, (slot), void (*)(KeyFrameController *, s32, Vec4 *, float *, Vec4 *, \
                                           Vec4 *))
/* a jukebox row's (QuadzillaUIJukeboxControl) */
#define JUKEBOX_ROW(c)          ((QuadzillaUIJukeboxControl *)(c))
#define JUKEBOX_ROW_OUT(c)      (JUKEBOX_ROW(c)->off)   /* not in the playlist */
#define NET_MODE()              (*(s32 *)((u8 *)GAME()->network + 0x60))

/* the TU's static vectors (0x004a7d70 .. 0x004a7da0, set by the static
   initializer 0x0044fd50: the origin, then the x, y and z axes) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7d70 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7d80 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7d90 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7da0 */

/* (0, 0, 0, 1) (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* a colour vector's opaque ARGB (inlined) */
static inline u32 Rgb(const Vec4 *c)
{
    return (u32)(s32)c->z | ((u32)(s32)c->x << 16 | 0xff000000u | (u32)(s32)c->y << 8);
}

/* a material's animated maps: the finished mark cleared, rewound (and with
   restart timed from now) (inlined) */
/* Material_RewindMaps after the caller's own NULL test of the material */
static inline void Material_RewindMapsNZ(s32 materialId, int restart)
{
    s32 i;
    PSXSurfaceMaterial *m = MATERIAL(materialId);
    s32 k;
    __typeof__(m->passes[0]) pass;

    for (i = 0; i < m->passCount; i++) {
        pass = m->passes[i];
        if (pass->anim == NULL)
            continue;
        for (k = 0; k < 2; k++) {
            if (pass->anim->layerFrame[k] == NULL)
                continue;
            BIT_OF(pass->anim->layerFrame[k]->flags, 0, 3) = 0;
            pass->anim->layerFrame[k]->frame = 0.0f;
            if (restart)
                pass->anim->layerFrame[k]->lastTimeMs = (s32)GAME()->base.base.now;
        }
    }
}

static inline void Material_RewindMaps(s32 materialId, int restart)
{
    PSXSurfaceMaterial *m = MATERIAL(materialId);
    ShaderAnim *anim;
    AnimatedMap *map;
    s32 i;
    s32 k;

    if (m == NULL)
        return;
    for (i = 0; i < m->passCount; i++) {
        anim = m->passes[i]->anim;
        if (anim == NULL)
            continue;
        for (k = 0; k < 2; k++) {
            map = anim->layerFrame[k];
            if (map == NULL)
                continue;
            BIT_OF(map->flags, 0, 3) = 0;
            map->frame = 0.0f;
            if (restart)
                map->lastTimeMs = (s32)GAME()->base.base.now;
        }
    }
}

/* a material's animated maps played on (backward or forward) (inlined) */
static inline void Material_PlayMaps(s32 materialId, int backward)
{
    s32 i;
    PSXSurfaceMaterial *m = MATERIAL(materialId);
    __typeof__(m->passes[0]) pass;
    s32 k;

    if (m == NULL)
        return;
    for (i = 0; i < m->passCount; i++) {
        pass = m->passes[i];
        if (pass->anim == NULL)
            continue;
        for (k = 0; k < 2; k++) {
            if (pass->anim->layerFrame[k] == NULL)
                continue;
            BIT_OF(pass->anim->layerFrame[k]->flags, 0, 3) = 0;
            BIT_OF(pass->anim->layerFrame[k]->flags, 0, 2) = backward;
        }
    }
}

/* a "MAPKEY_<n>" name's action (0x23 .. 0x32; -1 none) (the widgets' copies) */

/* ---- QuadzillaWidgetText ---- */

/* a new ScreenText line set up like the widget's (inlined) */
static inline ScreenText *WidgetText_NewLine(QuadzillaWidgetText *self, s32 line)
{
    void *p = Mem_New(0x4c, kFile, line);

    return (p != NULL) ? PSXScreenText_ctor(p) : (__typeof__(PSXScreenText_ctor(p)))(p);
}

/* the line's look (inlined) */
#define WidgetText_Style(self, t, x, y) \
    do { \
    STEXT_CALL((t), STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))((t), (self)->justify); \
    STEXT_CALL((t), STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))((t), (self)->color); \
    STEXT_CALL((t), STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))((t), (float)(x), (float)(y)); \
    if ((self)->alphaEnabled) \
        STEXT_CALL((t), STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))((t), (s16)(self)->alpha); \
    if ((self)->depthEnabled) \
        STEXT_CALL((t), STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))((t), (self)->depth); \
    } while (0)

/* 0x002aca00 (112 B) */
QuadzillaWidgetText *QuadzillaWidgetText_ctor(QuadzillaWidgetText *self, GameObject *owner,
                                              int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = WIDGET_TEXT_VTABLE;
    self->texts = NULL;
    self->font = NULL;
    self->textId = 0;
    self->count = 0;
    self->scale = 1.0f;
    self->color = 0;
    self->x = 0;
    self->y = 0;
    self->hasHighlight = 0;
    self->highlightColor = 0;
    self->height = 0;
    self->maxChars = 0;
    self->field_11c = 0;
    self->shown = 0;
    return self;
}

/* 0x002aca70 (224 B) the lines deleted */
QuadzillaWidgetText *QuadzillaWidgetText_dtor(QuadzillaWidgetText *self, short flag)
{
    ScreenText *t;
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = WIDGET_TEXT_VTABLE;
        if (self->texts != NULL) {
            for (i = 0; i < self->count; i++) {
                t = self->texts[i];
                if (t != NULL)
                    STEXT_CALL(t, STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(t, 1);
            }
            Mem_Free(self->texts, kFile, 615);
        }
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002acb50 (1060 B) vtable slot 28: the block's "Text" in "FontName"
   at "XPosition", "YPosition", "Color" (opaque; "HighlightColor" when
   focused), "Scale", "JustificationID", optional "Alpha" and "Depth"; one
   line of 40 characters */
QuadzillaWidgetText *QuadzillaWidgetText_Init(QuadzillaWidgetText *self, s32 kind,
                                              ParameterBlock *pb)
{
    Vec4 color;
    Vec4 highlight;
    char text[0x1e0];
    float defColor[4];
    float defHighlight[4];
    FontNode *node;

    UIWidget_Init(&self->base, kind, pb);
    Vec4_Default(&color);
    Vec4_Default(&highlight);
    ParameterBlock_GetText(pb, "Text", text, 0x1e0);
    ParameterBlock_GetText(pb, "FontName", self->fontName, 0x80);
    ParameterBlock_GetInt(pb, "XPosition", 0, &self->x);
    ParameterBlock_GetInt(pb, "YPosition", 0, &self->y);
    ParameterBlock_GetInt(pb, "MaxCharacters", 0, &self->maxChars);
    ParameterBlock_GetInt(pb, "JustificationID", 0, &self->justify);
    ParameterBlock_GetInt(pb, "TextID", -1, &self->textId);
    ParameterBlock_GetInt(pb, "Height", 0, &self->height);
    ParameterBlock_GetFloat(pb, "Scale", 1.0f, &self->scale);
    ParameterBlock_GetVector(pb, "Color", Vec4Set_(defColor, 40.0f, 40.0f, 40.0f, 1.0f), &color.x);
    ParameterBlock_GetInt(pb, "AlphaEnabled", 0, &self->alphaEnabled);
    ParameterBlock_GetInt(pb, "Alpha", 0xff, &self->alpha);
    ParameterBlock_GetInt(pb, "DepthEnabled", 0, &self->depthEnabled);
    ParameterBlock_GetFloat(pb, "Depth", 0.0f, &self->depth);
    if (ParameterBlock_GetVector(pb, "HighlightColor", Vec4Set_(defHighlight, 255.0f, 255.0f, 255.0f, 1.0f), &highlight.x)) {
        self->hasHighlight = 1;
        self->highlightColor = Rgb(&highlight);
    }
    node = ScreenTextFontManager_Find(GAME()->fonts, self->fontName);
    self->font = (node != NULL) ? node->font : NULL;
    self->color = Rgb(&color);
    self->count = 1;
    self->texts = (ScreenText **)Mem_AllocTemp(self->count << 2, kFile, 663);
    self->texts[0] = WidgetText_NewLine(self, 664);
    /* the same either way (as the original) */
    if (self->maxChars != 0)
        STEXT_CALL(self->texts[0], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                const char *))(self->texts[0], self->font, NULL, 0x28, NULL);
    else
        STEXT_CALL(self->texts[0], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                const char *))(self->texts[0], self->font, NULL, 0x28, NULL);
    STEXT_CALL(self->texts[0], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[0], self->scale);
    STEXT_CALL(self->texts[0], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[0], self->justify);
    STEXT_CALL(self->texts[0], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(self->texts[0], text);
    STEXT_CALL(self->texts[0], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->texts[0], self->color);
    {
        float fx = (float)self->x;
        float fy = (float)self->y;

        STEXT_CALL(self->texts[0], STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(self->texts[0], fx, fy);
    }
    if (self->alphaEnabled)
        STEXT_CALL(self->texts[0], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(self->texts[0], (s16)self->alpha);
    if (self->depthEnabled)
        STEXT_CALL(self->texts[0], STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))(self->texts[0], self->depth);
    self->shown = 1;
    return self;
}

/* 0x002acf80 (56 B) vtable slot 16: the lines drawn while shown */
int QuadzillaWidgetText_Render3D(QuadzillaWidgetText *self)
{
    if (self->shown)
        QuadzillaWidgetText_Draw(self);
    return GameObject_Render3D(&self->base.base);
}

/* 0x002acfc0 (548 B) vtable slot 42: the lines made again - one from a
   text buffer never filled (as the original), or, with a "Height", split
   at '@' */
int QuadzillaWidgetText_Shutdown(QuadzillaWidgetText *self)
{
    char text[0x1f0];                           /* not set (as the original) */
    s32 i;

    if (self->texts != NULL) {
        for (i = 0; i < self->count; i++) {
            if (self->texts[i] != NULL)
                STEXT_CALL(self->texts[i], STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(self->texts[i], 1);
        }
        Mem_Free(self->texts, kFile, 720);
        self->texts = NULL;
    }
    if (self->height != 0) {
        QuadzillaWidgetText_SetLines(self, text);
    } else {
        self->count = 1;
        self->texts = (ScreenText **)Mem_AllocTemp(self->count << 2, kFile, 732);
        self->texts[0] = WidgetText_NewLine(self, 733);
        if (self->maxChars != 0)
            STEXT_CALL(self->texts[0], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                    const char *))(
                self->texts[0], self->font, self->fontName, self->maxChars, text);
        else
            STEXT_CALL(self->texts[0], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                    const char *))(
                self->texts[0], self->font, self->fontName, strlen(text), text);
        STEXT_CALL(self->texts[0], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[0], self->scale);
        WidgetText_Style(self, self->texts[0], self->x, self->y);
        self->shown = 1;
    }
    return 1;
}

/* 0x002ad1f0 (540 B) text's '@'-separated parts each a line, "Height"
   apart */
void QuadzillaWidgetText_SetLines(QuadzillaWidgetText *self, char *text)
{
    char delim[] = "@";
    char *part;
    s32 i;

    self->texts = NULL;
    self->count = 0;
    i = -1;
    part = strtok(text, delim);
    while (part != NULL) {
        i++;
        self->count++;
        self->texts = (ScreenText **)Mem_Realloc(self->texts, self->count << 2, kFile, 781);
        {
            void *p = Mem_New(0x4c, kFile, 782);

            if (p != NULL)
                p = PSXScreenText_ctor(p);
            self->texts[i] = (ScreenText *)p;
        }
        if (self->maxChars != 0)
            STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                    const char *))(
                self->texts[i], self->font, self->fontName, self->maxChars, part);
        else
            STEXT_CALL(self->texts[i], STEXT_SLOT_INIT, void (*)(ScreenText *, void *, const char *, s32,
                                                    const char *))(
                self->texts[i], self->font, self->fontName, strlen(part), part);
        WidgetText_Style(self, self->texts[i], self->x, self->y + self->height * i);
        self->shown = 1;
        part = strtok(NULL, delim);
    }
}

/* 0x002ad410 (68 B) vtable slot 30: shown, in the highlight */
void QuadzillaWidgetText_Focus(QuadzillaWidgetText *self)
{
    UIWidget_Focus(&self->base);
    self->shown = 1;
    if (self->hasHighlight)
        QuadzillaWidgetText_SetColor(self, self->highlightColor);
}

/* 0x002ad460 (72 B) vtable slot 31: back in its colour (hidden without a
   highlight) */
void QuadzillaWidgetText_Unfocus(QuadzillaWidgetText *self)
{
    UIWidget_Unfocus(&self->base);
    if (self->hasHighlight != 0)
        QuadzillaWidgetText_SetColor(self, self->color);
    else
        self->shown = 0;
}

/* 0x002ad4b0 (48 B) vtable slot 34 */
void QuadzillaWidgetText_Press(QuadzillaWidgetText *self)
{
    UIWidget_Press(&self->base);
    QuadzillaWidgetText_SetColor(self, self->color);
}

/* 0x002ad4e0 (116 B) each line drawn. 1 */
int QuadzillaWidgetText_Draw(QuadzillaWidgetText *self)
{
    ScreenText *t;
    s32 i;

    for (i = 0; i < self->count; i++) {
        t = self->texts[i];
        STEXT_CALL(t, STEXT_SLOT_DRAW, void (*)(ScreenText *))(t);
    }
    return 1;
}

/* 0x002ad560 (124 B) */
void QuadzillaWidgetText_SetColor(QuadzillaWidgetText *self, u32 color)
{
    ScreenText *t;
    s32 i;

    for (i = 0; i < self->count; i++) {
        t = self->texts[i];
        STEXT_CALL(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, color);
    }
}

/* ---- QuadzillaWidgetHighlightIcon ---- */

/* 0x002ad5e0 (96 B) */
QuadzillaWidgetHighlightIcon *QuadzillaWidgetHighlightIcon_ctor(QuadzillaWidgetHighlightIcon *self,
                                                                GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = HIGHLIGHT_ICON_VTABLE;
    self->lit = NULL;
    self->unlit = NULL;
    self->field_78 = 0;
    self->flashing = 0;
    self->highlightTime = 0.0f;
    self->flashTime = 0.0f;
    self->litMaterial = -1;
    self->unlitMaterial = -1;
    self->lightable = 1;
    return self;
}

/* 0x002ad640 (128 B) the two images deleted */
QuadzillaWidgetHighlightIcon *QuadzillaWidgetHighlightIcon_dtor(QuadzillaWidgetHighlightIcon *self,
                                                                short flag)
{
    if (self != NULL) {
        self->base.base.vptr = HIGHLIGHT_ICON_VTABLE;
        ScreenObject_dtor(self->lit, 1);
        ScreenObject_dtor(self->unlit, 1);
        self->field_78 = 0;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* an image of the block's material (its extension cut), placed by the
   rectangles (inlined twice) */
static inline ScreenObject *HighlightIcon_Image(ParameterBlock *pb, const char *material,
                                         const char *texture, const char *partialKey,
                                         const char *mapKey, const char *xKey, const char *yKey,
                                         s32 alpha, float depth, const Vec4 *color, float angle,
                                         float pivotX, float pivotY, s32 *partial, int *hasPartial,
                                         s32 line)
{
    char name[0x110];
    s32 def[4];
    s32 map[4];
    ScreenObject *o;
    char *dot;
    void *p;

    if (!ParameterBlock_GetString(pb, material, "", name, 0x104))
        ParameterBlock_GetString(pb, texture, "", name, 0x104);
    for (dot = name; *dot != '\0'; dot++)
        ;
    do {
        dot--;
    } while (dot != name && *dot != '.');
    dot = (*dot == '.') ? dot : NULL;
    if (dot != NULL)
        memset(dot, 0, strlen(dot));
    p = Mem_New(0x4c, kFile, line);
    if (p != NULL)
        p = ScreenObject_ctor((ScreenObject *)p);
    o = ScreenObject_Setup((ScreenObject *)p, name, 0.0f,
                           0.0f, 0);
    def[0] = 0;
    def[1] = 0;
    def[2] = (s32)o->w;
    def[3] = (s32)o->h;
    *hasPartial = ParameterBlock_GetColor(pb, partialKey, def, partial);
    if (!ParameterBlock_GetColor(pb, mapKey, def, map)) {
        ParameterBlock_GetInt(pb, xKey, 0, &map[0]);
        ParameterBlock_GetInt(pb, yKey, 0, &map[1]);
        map[2] = map[0] + (partial[2] - partial[0]);
        map[3] = map[1] + (partial[3] - partial[1]);
    }
    o->x = (float)map[0];
    o->y = (float)map[1];
    o->w = (float)(map[2] - map[0]);
    o->h = (float)(map[3] - map[1]);
    o->alpha = (s16)alpha;
    o->depth = depth;
    o->field_14 = (s32)Rgb(color);
    if (0.0f < angle) {
        o->angle = angle;
        o->pivotX = pivotX;
        o->pivotY = pivotY;
    }
    return o;
}

/* HighlightIcon_Image into the caller's buffers (inlined) */
static inline ScreenObject *HighlightIcon_Image_In(char *name, s32 *def, s32 *map, ParameterBlock *pb, const char *material,
                                         const char *texture, const char *partialKey,
                                         const char *mapKey, const char *xKey, const char *yKey,
                                         s32 alpha, float depth, const Vec4 *color, float angle,
                                         float pivotX, float pivotY, s32 *partial, int *hasPartial,
                                         s32 line)
{
    ScreenObject *o;
    char *dot;
    void *p;

    if (!ParameterBlock_GetString(pb, material, "", name, 0x104))
        ParameterBlock_GetString(pb, texture, "", name, 0x104);
    for (dot = name; *dot != '\0'; dot++)
        ;
    do {
        dot--;
    } while (dot != name && *dot != '.');
    dot = (*dot == '.') ? dot : NULL;
    if (dot != NULL)
        memset(dot, 0, strlen(dot));
    p = Mem_New(0x4c, kFile, line);
    if (p != NULL)
        p = ScreenObject_ctor((ScreenObject *)p);
    o = ScreenObject_Setup((ScreenObject *)p, name, 0.0f,
                           0.0f, 0);
    def[0] = 0;
    def[1] = 0;
    def[2] = (s32)o->w;
    def[3] = (s32)o->h;
    *hasPartial = ParameterBlock_GetColor(pb, partialKey, def, partial);
    if (!ParameterBlock_GetColor(pb, mapKey, def, map)) {
        ParameterBlock_GetInt(pb, xKey, 0, &map[0]);
        ParameterBlock_GetInt(pb, yKey, 0, &map[1]);
        map[2] = map[0] + (partial[2] - partial[0]);
        map[3] = map[1] + (partial[3] - partial[1]);
    }
    o->x = (float)map[0];
    o->y = (float)map[1];
    o->w = (float)(map[2] - map[0]);
    o->h = (float)(map[3] - map[1]);
    o->alpha = (s16)alpha;
    o->depth = depth;
    o->field_14 = (s32)Rgb(color);
    if (0.0f < angle) {
        o->angle = angle;
        o->pivotX = pivotX;
        o->pivotY = pivotY;
    }
    return o;
}

static inline void ScreenObject_SetXY(ScreenObject *o, float x, float y)
{
    o->x = x;
    o->y = y;
}

static inline void ScreenObject_SetPivot(ScreenObject *o, float x, float y)
{
    o->pivotX = x;
    o->pivotY = y;
}

static inline void ScreenObject_SetRect(ScreenObject *o, float u0, float u1, float v0, float v1)
{
    o->rect[0] = u0;
    o->rect[1] = u1;
    o->rect[2] = v0;
    o->rect[3] = v1;
    BIT_OF(o->flags40, 0, 0) = 1;
}

static inline void ScreenObject_SetW(ScreenObject *o, float w)
{
    o->w = w;
}

static inline void ScreenObject_SetH(ScreenObject *o, float h)
{
    o->h = h;
}

static inline void ScreenObject_SetAlpha(ScreenObject *o, s16 a)
{
    o->alpha = a;
}

static inline void ScreenObject_SetDepth(ScreenObject *o, float d)
{
    o->depth = d;
}

static inline void ScreenObject_SetColor(ScreenObject *o, s32 c)
{
    o->field_14 = c;
}

/* the image drawn of part of its texture (inlined) */
static inline void HighlightIcon_Part(ScreenObject *o, const s32 *partial)
{
    ScreenObject_SetRect(o, (float)partial[0], (float)partial[2], (float)partial[1], (float)partial[3]);
}

/* HighlightIcon_Image into the caller's buffers, written over the caller's
   locals (name, def, map, partial, pb, alpha, depth, color, angle, pivots):
   the object is stored first and re-read through *out at every field */
#define HIGHLIGHT_IMAGE(out, mat, material, texture, partialKey, mapKey, xKey, yKey, hasPartial, line) \
    { \
        char *dot_; \
        void *p_; \
 \
        if (!ParameterBlock_GetString(pb, material, "*INVALID*", name, 0x104)) \
            ParameterBlock_GetString(pb, texture, "*INVALID*", name, 0x104); \
        { \
            char *s_; \
 \
            dot_ = name; \
            s_ = dot_; \
            while (*dot_++ != '\0') \
                ; \
            do { \
                dot_--; \
            } while (dot_ != s_ && *dot_ != '.'); \
        } \
        dot_ = (*dot_ == '.') ? dot_ : NULL; \
        if (dot_ != NULL) \
            memset(dot_, 0, strlen(dot_)); \
        p_ = Mem_New(0x4c, kFile, line); \
        if (p_ != NULL) \
            p_ = ScreenObject_ctor((ScreenObject *)p_); \
        (out) = ScreenObject_Setup((ScreenObject *)p_, name, 0.0f, 0.0f, 0); \
        (mat) = (*(out)->geom)->materialId; \
        def[0] = 0; \
        def[2] = (s32)(out)->w; \
        def[1] = 0; \
        def[3] = (s32)(out)->h; \
        if (ParameterBlock_GetColor(pb, partialKey, def, partial)) \
            (hasPartial) = 1; \
        if (!ParameterBlock_GetColor(pb, mapKey, def, map)) { \
            ParameterBlock_GetInt(pb, xKey, 0, &map[0]); \
            ParameterBlock_GetInt(pb, yKey, 0, &map[1]); \
            map[2] = map[0] + (partial[2] - partial[0]); \
            map[3] = map[1] + (partial[3] - partial[1]); \
        } \
        ScreenObject_SetXY((out), (float)map[0], (float)map[1]); \
        ScreenObject_SetW((out), (float)(map[2] - map[0])); \
        ScreenObject_SetH((out), (float)(map[3] - map[1])); \
        ScreenObject_SetAlpha((out), (s16)alpha); \
        ScreenObject_SetDepth((out), depth); \
        ScreenObject_SetColor((out), (s32)Rgb(&color)); \
        if (angle > 0.0f) { \
            (out)->angle = angle; \
            ScreenObject_SetPivot((out), pivotX, pivotY); \
        } \
    }

/* 0x002ad6c0 (2904 B) vtable slot 28: the "MAPKEY_<n>" keys that light it
   ("HighlightTime"), the lit image ("MaterialSelect", "PartialRectSelect",
   "MapRectSelect" or "XLocationSelect"/"YLocationSelect") and the unlit
   ("...Deselect"), with "Alpha", "Depth" (< 0: the far end), "Color",
   "Angle" about "PivotX"/"PivotY"; focused (as the original) */
QuadzillaWidgetHighlightIcon *QuadzillaWidgetHighlightIcon_Init(QuadzillaWidgetHighlightIcon *self,
                                                                s32 kind, ParameterBlock *pb)
{
    char name[0x110];
    s32 def[4];
    s32 map[4];
    s32 partial[4];
    Vec4 color;
    float defColor[4];
    s32 on;
    float angle;
    float pivotX;
    float pivotY;
    float depth;
    s32 alpha;
    s32 n;
    int hasPartial;
    s32 i;

    UIWidget_Init(&self->base, kind, pb);
    self->flashing = 0;
    ParameterBlock_GetFloat(pb, "HighlightTime", 1.0f, &self->highlightTime);
    self->flashTime = 0.0f;
    alpha = 0x40;
    n = 0;
    angle = 0.0f;
    pivotX = 0.0f;
    hasPartial = 0;
    pivotY = 0.0f;
    depth = 0.0f;
    Vec4_Default(&color);
    def[0] = 0;
    def[2] = 0;
    def[1] = 0;
    def[3] = 0;
    ParameterBlock_GetInt(pb, "MAPKEY_LEFT", 0, &on);
    if (on)
        self->keys[n++] = 0x23;
    ParameterBlock_GetInt(pb, "MAPKEY_RIGHT", 0, &on);
    if (on)
        self->keys[n++] = 0x24;
    ParameterBlock_GetInt(pb, "MAPKEY_UP", 0, &on);
    if (on)
        self->keys[n++] = 0x25;
    ParameterBlock_GetInt(pb, "MAPKEY_DOWN", 0, &on);
    if (on)
        self->keys[n++] = 0x26;
    ParameterBlock_GetInt(pb, "MAPKEY_SQUARE", 0, &on);
    if (on)
        self->keys[n++] = 0x27;
    ParameterBlock_GetInt(pb, "MAPKEY_CIRCLE", 0, &on);
    if (on)
        self->keys[n++] = 0x28;
    ParameterBlock_GetInt(pb, "MAPKEY_TRIANGLE", 0, &on);
    if (on)
        self->keys[n++] = 0x29;
    ParameterBlock_GetInt(pb, "MAPKEY_X", 0, &on);
    if (on)
        self->keys[n++] = 0x2a;
    ParameterBlock_GetInt(pb, "MAPKEY_L1", 0, &on);
    if (on)
        self->keys[n++] = 0x2b;
    ParameterBlock_GetInt(pb, "MAPKEY_L2", 0, &on);
    if (on)
        self->keys[n++] = 0x2c;
    ParameterBlock_GetInt(pb, "MAPKEY_L3", 0, &on);
    if (on)
        self->keys[n++] = 0x2d;
    ParameterBlock_GetInt(pb, "MAPKEY_R1", 0, &on);
    if (on)
        self->keys[n++] = 0x2e;
    ParameterBlock_GetInt(pb, "MAPKEY_R2", 0, &on);
    if (on)
        self->keys[n++] = 0x2f;
    ParameterBlock_GetInt(pb, "MAPKEY_R3", 0, &on);
    if (on)
        self->keys[n++] = 0x30;
    ParameterBlock_GetInt(pb, "MAPKEY_SELECT", 0, &on);
    if (on)
        self->keys[n++] = 0x31;
    ParameterBlock_GetInt(pb, "MAPKEY_START", 0, &on);
    if (on)
        self->keys[n++] = 0x32;
    for (; n < 16; n++)
        self->keys[n] = -1;
    if (ParameterBlock_GetFloat(pb, "Angle", 0.0f, &angle)) {
        ParameterBlock_GetFloat(pb, "PivotX", 0.0f, &pivotX);
        ParameterBlock_GetFloat(pb, "PivotY", 0.0f, &pivotY);
    }
    ParameterBlock_GetInt(pb, "Alpha", 0xff, &alpha);
    ParameterBlock_GetFloat(pb, "Depth", 1.0f, &depth);
    ParameterBlock_GetVector(pb, "Color", Vec4Set_(defColor, 255.0f, 255.0f, 255.0f, 1.0f), &color.x);
    if (depth < 0.0f)
        depth = (float)(g_videoCard->zmask - 300);

    HIGHLIGHT_IMAGE(self->lit, self->litMaterial, "MaterialSelect", "TextureSelect",
                    "PartialRectSelect", "MapRectSelect", "XLocationSelect", "YLocationSelect",
                    hasPartial, 1179);
    if (hasPartial)
        HighlightIcon_Part(self->lit, partial);
    HIGHLIGHT_IMAGE(self->unlit, self->unlitMaterial, "MaterialDeselect", "TextureDeselect",
                    "PartialRectDeselect", "MapRectDeselect", "XLocationDeselect",
                    "YLocationDeselect", hasPartial, 1224);
    if (hasPartial)
        HighlightIcon_Part(self->unlit, partial);
    self->base.focused = 1;
    return self;
}

/* 0x002ae220 (88 B) vtable slot 16: lit while flashing (and lightable),
   else unlit */
int QuadzillaWidgetHighlightIcon_Render3D(QuadzillaWidgetHighlightIcon *self)
{
    if (!(self->flashing == 0 || self->lightable == 0))
        ScreenObject_Draw(self->lit);
    else
        ScreenObject_Draw(self->unlit);
    return GameObject_Render3D(&self->base.base);
}

/* 0x002ae280 (8 B) vtable slot 30 (the inline's copy) */
void QuadzillaWidgetHighlightIcon_Focus(QuadzillaWidgetHighlightIcon *self)
{
    UIWidget_Focus(&self->base);
}

/* a material's animated maps rewound (the material given) (inlined) */
static inline void SurfaceMaterial_RewindMaps(PSXSurfaceMaterial *m, int restart)
{
    __typeof__(m->passes[0]) pass;
    s32 i;
    s32 k;

    for (i = 0; i < m->passCount; i++) {
        pass = m->passes[i];
        if (pass->anim == NULL)
            continue;
        for (k = 0; k < 2; k++) {
            if (pass->anim->layerFrame[k] == NULL)
                continue;
            BIT_OF(pass->anim->layerFrame[k]->flags, 0, 3) = 0;
            pass->anim->layerFrame[k]->frame = 0.0f;
            if (restart)
                pass->anim->layerFrame[k]->lastTimeMs = (s32)GAME()->base.base.now;
        }
    }
}

/* 0x002ae290 (224 B) vtable slot 31: the unlit image's maps rewound */
void QuadzillaWidgetHighlightIcon_Unfocus(QuadzillaWidgetHighlightIcon *self)
{
    PSXSurfaceMaterial *m;

    UIWidget_Unfocus(&self->base);
    m = MATERIAL(self->unlitMaterial);
    if (m != NULL && self->lightable)
        SurfaceMaterial_RewindMaps(m, 0);
}

/* 0x002ae370 (52 B) vtable slot 36: unlit, lightable */
void QuadzillaWidgetHighlightIcon_Ready(QuadzillaWidgetHighlightIcon *self)
{
    UIWidget_Ready(&self->base);
    self->flashing = 0;
    self->lightable = 1;
    self->flashTime = 0.0f;
}

/* 0x002ae3b0 (72 B) vtable slot 12: the flash timed out; the children's
   ticks */
int QuadzillaWidgetHighlightIcon_Tick(QuadzillaWidgetHighlightIcon *self, float dt)
{
    if (self->flashing) {
        if (self->flashTime < self->highlightTime) {
            self->flashTime += dt;
        } else {
            self->flashing = !self->flashing;
            self->flashTime = 0.0f;
        }
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002ae400 (312 B) vtable slot 35: one of its keys lights it (the lit
   image's maps restarted); not lightable, it goes out */
void QuadzillaWidgetHighlightIcon_OnKey(QuadzillaWidgetHighlightIcon *self,
                                        struct ControlEvent *ev, s32 a2, s32 pad, s32 key)
{
    s32 i = 0;
    int found = 0;
    PSXSurfaceMaterial *m;

    if (self->lightable != 0) {
        for (; !found && i < 16; i++) {
            if (self->keys[i] != key)
                continue;
            self->flashing = 1;
            self->flashTime = 0.0f;
            found = 1;
            m = MATERIAL(self->litMaterial);
            if (m != NULL)
                SurfaceMaterial_RewindMaps(m, 1);
        }
    } else {
        self->flashing = 0;
        self->flashTime = 0.0f;
    }
}

/* 0x002ae540 (12 B) */
void QuadzillaWidgetHighlightIcon_Light(GameObject *self)
{
    ((QuadzillaWidgetHighlightIcon *)self)->lightable = 1;
}

/* 0x002ae550 (8 B) */
void QuadzillaWidgetHighlightIcon_Unlight(GameObject *self)
{
    ((QuadzillaWidgetHighlightIcon *)self)->lightable = 0;
}

/* ---- QuadzillaUIWidgetAnimatedIcon ---- */

/* 0x002ae560 (52 B) */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_ctor(QuadzillaUIWidgetAnimatedIcon *self,
                                                                  GameObject *owner, int active)
{
    UIWidgetIcon_ctor(&self->base, owner, active);
    self->base.base.base.vptr = ANIMATED_ICON_VTABLE;
    return self;
}

/* 0x002ae5a0 (96 B) */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_dtor(QuadzillaUIWidgetAnimatedIcon *self,
                                                                  short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = ANIMATED_ICON_VTABLE;
        UIWidgetIcon_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ae600 (40 B) vtable slot 28: the icon's */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_Init(QuadzillaUIWidgetAnimatedIcon *self,
                                                                  s32 kind, ParameterBlock *pb)
{
    UIWidgetIcon_Init(&self->base, kind, pb);
    return self;
}

/* 0x002ae630 (40 B) vtable slot 27 */
QuadzillaUIWidgetAnimatedIcon *QuadzillaUIWidgetAnimatedIcon_InitDefault(
    QuadzillaUIWidgetAnimatedIcon *self, s32 kind)
{
    UIWidgetIcon_InitDefault(&self->base, kind);
    return self;
}

/* 0x002ae660 (8 B) vtable slot 16 (the inline's copy) */
int QuadzillaUIWidgetAnimatedIcon_Render3D(QuadzillaUIWidgetAnimatedIcon *self)
{
    return UIWidgetIcon_Render3D(&self->base);
}

/* 0x002ae670 (224 B) vtable slot 30: its maps played forward */
void QuadzillaUIWidgetAnimatedIcon_Focus(QuadzillaUIWidgetAnimatedIcon *self)
{
    UIWidgetIcon_Focus(&self->base);
    Material_PlayMaps(self->base.materialId, 0);
}

/* 0x002ae750 (224 B) vtable slot 31: played backward */
void QuadzillaUIWidgetAnimatedIcon_Unfocus(QuadzillaUIWidgetAnimatedIcon *self)
{
    UIWidgetIcon_Unfocus(&self->base);
    Material_PlayMaps(self->base.materialId, 1);
}

/* 0x002ae830 (8 B) vtable slot 12 (the inline's copy) */
int QuadzillaUIWidgetAnimatedIcon_Tick(QuadzillaUIWidgetAnimatedIcon *self, float dt)
{
    return UIWidgetIcon_Tick(&self->base, dt);
}

/* ---- QuadzillaUIWidgetSliderIcon ---- */

/* the place drawn: value of the way (the negative travel's, either way, as
   the original) (inlined) */
static inline void Slider_Place(QuadzillaUIWidgetSliderIcon *self)
{
    self->curX = (s32)((float)self->x0 + self->value * self->negTravelX);
    self->curY = (s32)((float)self->y0 + self->value * self->negTravelY);
}

/* 0x002ae840 (176 B) */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_ctor(QuadzillaUIWidgetSliderIcon *self,
                                                              GameObject *owner, int active)
{
    UIWidgetIcon_ctor(&self->base, owner, active);
    self->base.base.base.vptr = SLIDER_ICON_VTABLE;
    self->x0 = 0;
    self->y0 = 0;
    self->maxX = 0;
    self->maxY = 0;
    self->minX = 0;
    self->minY = 0;
    self->curX = 0;
    self->curY = 0;
    self->posTravelX = 0.0f;
    self->posTravelY = 0.0f;
    self->posTravelTime = 0.0f;
    self->negTravelX = 0.0f;
    self->negTravelY = 0.0f;
    self->negTravelTime = 0.0f;
    self->field_b4 = 0;
    self->value = 0.0f;
    self->posKey = -1;
    self->negKey = -1;
    self->field_c0[0] = 0;
    self->field_c0[1] = 0;
    self->field_c0[2] = 0;
    self->field_c0[3] = 0;
    self->field_d0 = 0;
    self->active = 1;
    self->posSteps = 0;
    self->negSteps = 0;
    self->posStep = 0;
    self->negStep = 0;
    self->field_e8 = 1;
    return self;
}

/* 0x002ae8f0 (96 B) */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_dtor(QuadzillaUIWidgetSliderIcon *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = SLIDER_ICON_VTABLE;
        UIWidgetIcon_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002ae950 (612 B) vtable slot 28: the icon's, at rest where it is; the
   travels ("PosTravelDistX" .. "NegTravelTime"; the distances default to
   the place, as the original), "PosMapkey"/"NegMapkey" (one key for both:
   inactive), "NumPosIncrements"/"NumNegIncrements" */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_Init(QuadzillaUIWidgetSliderIcon *self,
                                                              s32 kind, ParameterBlock *pb)
{
    char name[0x40];

    UIWidgetIcon_Init(&self->base, kind, pb);
    self->x0 = (s32)self->base.object->x;
    self->y0 = (s32)(&((const Vec4 &)Vec4Make(self->base.object->x, self->base.object->y, 0.0f, 1.0f)).x)[1];
    ParameterBlock_GetFloat(pb, "PosTravelDistX", (float)self->x0, &self->posTravelX);
    ParameterBlock_GetFloat(pb, "PosTravelDistY", (float)self->y0, &self->posTravelY);
    ParameterBlock_GetFloat(pb, "NegTravelDistX", (float)self->x0, &self->negTravelX);
    ParameterBlock_GetFloat(pb, "NegTravelDistY", (float)self->y0, &self->negTravelY);
    ParameterBlock_GetFloat(pb, "PosTravelTime", 0.0f, &self->posTravelTime);
    ParameterBlock_GetFloat(pb, "NegTravelTime", 0.0f, &self->negTravelTime);
    ParameterBlock_GetText(pb, "PosMapkey", name, 0x40);
    self->posKey = QuadzillaUIWidgetSliderIcon_MapKey(self, name);
    ParameterBlock_GetText(pb, "NegMapkey", name, 0x40);
    self->negKey = QuadzillaUIWidgetSliderIcon_MapKey(self, name);
    if (self->posKey == self->negKey)
        self->active = 0;
    ParameterBlock_GetInt(pb, "NumPosIncrements", self->posSteps, &self->posSteps);
    ParameterBlock_GetInt(pb, "NumNegIncrements", self->negSteps, &self->negSteps);
    self->value = 0.0f;
    self->field_b4 = 0;
    self->curX = self->x0;
    self->curY = self->y0;
    self->field_c0[0] = 0;
    self->field_c0[1] = 0;
    self->field_c0[2] = 0;
    self->field_c0[3] = 0;
    self->field_d0 = 0;
    self->maxX = (s32)((float)self->x0 + self->posTravelX);
    self->maxY = (s32)((float)self->y0 + self->posTravelY);
    self->minX = (s32)((float)self->x0 - self->negTravelX);
    self->minY = (s32)((float)self->y0 - self->negTravelY);
    return self;
}

/* 0x002aebc0 (40 B) vtable slot 27 */
QuadzillaUIWidgetSliderIcon *QuadzillaUIWidgetSliderIcon_InitDefault(
    QuadzillaUIWidgetSliderIcon *self, s32 kind)
{
    UIWidgetIcon_InitDefault(&self->base, kind);
    return self;
}

/* 0x002aebf0 (32 B) vtable slot 15: the icon at its place; the children's */
int QuadzillaUIWidgetSliderIcon_RenderPre3D(QuadzillaUIWidgetSliderIcon *self)
{
    ScreenObject *o = self->base.object;
    float x = (float)self->curX;
    float y = (float)self->curY;

    o->x = x;
    o->y = y;
    return GameObject_RenderPre3D(&self->base.base.base);
}

/* 0x002aec10 (8 B) vtable slot 12 (the inline's copy) */
int QuadzillaUIWidgetSliderIcon_Tick(QuadzillaUIWidgetSliderIcon *self, float dt)
{
    return UIWidgetIcon_Tick(&self->base, dt);
}

/* 0x002aec20 (8 B) vtable slot 23 (the inline's copy) */
int QuadzillaUIWidgetSliderIcon_KeyDown(QuadzillaUIWidgetSliderIcon *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base.base.base, a, b);
}

/* 0x002aec30 (8 B) a slider's keys on or off */
void QuadzillaUIWidget_SetState(GameObject *self, s32 state)
{
    ((QuadzillaUIWidgetSliderIcon *)self)->active = state;
}

/* 0x002aec40 (212 B) the rest place moved to x, y (the icon kept at its
   value) */
void QuadzillaUIWidgetSlider_MoveTo(GameObject *obj, float x, float y)
{
    QuadzillaUIWidgetSliderIcon *self = (QuadzillaUIWidgetSliderIcon *)obj;
    float v;

    self->x0 = (s32)x;
    self->y0 = (s32)y;
    v = self->value;
    if (v > 0.0f) {
        self->curX = (s32)((float)self->x0 + v * self->posTravelX);
        self->curY = (s32)((float)self->y0 + self->value * self->posTravelY);
    } else {
        self->curX = (s32)((float)self->x0 + v * self->negTravelX);
        self->curY = (s32)((float)self->y0 + self->value * self->negTravelY);
    }
}

/* 0x002aed20 (636 B) vtable slot 35: the positive key a step up (or back
   from the negative side), the negative key a step down; then the base's */
void QuadzillaUIWidgetSliderIcon_OnKey(QuadzillaUIWidgetSliderIcon *self, struct ControlEvent *ev,
                                       s32 a2, s32 pad, s32 key)
{
    s32 pos = 0;
    s32 neg = 0;

    if (ControlBinding_IsMapped(self->posKey, 2, (const struct ControlBinding *)ev, MOD_ANY))
        pos = 1;
    if (ControlBinding_IsMapped(self->negKey, 2, (const struct ControlBinding *)ev, MOD_ANY))
        neg = 1;
    if (self->active && (self->posSteps != 0 || self->negSteps != 0)) {
        if (pos) {
            if (self->value >= 0.0f) {
                if (self->posSteps != 0) {
                    self->posStep++;
                    self->posStep = (self->posStep > self->posSteps) ? self->posSteps : self->posStep;
                    self->value = (float)self->posStep / (float)self->posSteps;
                }
            } else if (self->negSteps != 0) {
                self->negStep--;
                self->value = -((float)self->negStep / (float)self->negSteps);
            }
        }
        if (neg) {
            if (self->value <= 0.0f) {
                if (self->negSteps != 0) {
                    self->negStep++;
                    self->negStep = (self->negStep > self->negSteps) ? self->negSteps : self->negStep;
                    self->value = -((float)self->negStep / (float)self->negSteps);
                }
            } else if (self->posSteps != 0) {
                self->posStep--;
                self->value = (float)self->posStep / (float)self->posSteps;
            }
        }
        Slider_Place(self);
    }
    UIWidget_OnKey(&self->base.base, ev, a2, pad, key);
}

/* 0x002aefa0 (192 B) v steps (> 0 the positive way, < 0 the negative) */
void QuadzillaUIWidgetSlider_SetValue(GameObject *obj, s32 v)
{
    QuadzillaUIWidgetSliderIcon *self = (QuadzillaUIWidgetSliderIcon *)obj;

    if (v == 0) {
        self->posStep = 0;
        self->negStep = 0;
        self->value = 0.0f;
    } else if (!(v < 1)) {
        self->posStep = v;
        self->negStep = 0;
        self->value = (float)self->posStep / (float)self->posSteps;
    } else {
        self->posStep = 0;
        self->negStep = -v;
        self->value = -((float)self->negStep / (float)self->negSteps);
    }
    Slider_Place(self);
}

/* 0x002af060 (484 B) */
s32 QuadzillaUIWidgetSliderIcon_MapKey(QuadzillaUIWidgetSliderIcon *self, const char *name)
{
    if (strcmp(name, "MAPKEY_LEFT") == 0)
        return 0x23;
    if (strcmp(name, "MAPKEY_RIGHT") == 0)
        return 0x24;
    if (strcmp(name, "MAPKEY_UP") == 0)
        return 0x25;
    if (strcmp(name, "MAPKEY_DOWN") == 0)
        return 0x26;
    if (strcmp(name, "MAPKEY_SQUARE") == 0)
        return 0x27;
    if (strcmp(name, "MAPKEY_CIRCLE") == 0)
        return 0x28;
    if (strcmp(name, "MAPKEY_TRIANGLE") == 0)
        return 0x29;
    if (strcmp(name, "MAPKEY_X") == 0)
        return 0x2a;
    if (strcmp(name, "MAPKEY_L1") == 0)
        return 0x2b;
    if (strcmp(name, "MAPKEY_L2") == 0)
        return 0x2c;
    if (strcmp(name, "MAPKEY_L3") == 0)
        return 0x2d;
    if (strcmp(name, "MAPKEY_R1") == 0)
        return 0x2e;
    if (strcmp(name, "MAPKEY_R2") == 0)
        return 0x2f;
    if (strcmp(name, "MAPKEY_R3") == 0)
        return 0x30;
    if (strcmp(name, "MAPKEY_SELECT") == 0)
        return 0x31;
    return strcmp(name, "MAPKEY_START") ? -1 : 0x32;
}

/* ---- QuadzillaUIWidgetScrollText ---- */

/* a line of n characters at y (inlined thrice) */
static inline TextOverlay *ScrollText_NewLine(QuadzillaUIWidgetScrollText *self, const char *text, s32 n,
                                       s32 y, s32 line)
{
    TextOverlay *t;
    void *p;

    t = (__typeof__(t))Mem_New(400, kFile, line);
    if (t != NULL)
        t = (__typeof__(t))TextOverlay_ctor((TextOverlay *)t, 1);
    TextOverlay_Init(t, self->fontName, self->materialName, NULL, n);
    GameObject_AddChild(&self->base.base, &t->base, (u32)-1);
    TextOverlay_SetText(t, text);
    TextOverlay_FadeTo(t, self->alpha, 0.0f);
    TextOverlay_SetTextSize(t, self->depth);
    TextOverlay_SetJustify(t, self->justify);
    TextOverlay_SetColorUnlocked(t, self->color);
    return t;
}

/* a line shown (inlined) */
static inline void ScrollText_Show(TextOverlay *t)
{
    TextOverlay_Show(t, 0xff, 0, 0xff, 0.0f, -1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                     0.0f);
}

/* a line deleted (inlined) */
static inline void ScrollText_Drop(TextOverlay *t)
{
    GameObject_Unlink(&t->base);
    GO_CALL(t, GO_SLOT_RELEASE, int (*)(GameObject *))(&t->base);
}

/* every line moved by dy (inlined twice) */
static inline void ScrollText_Shift(QuadzillaUIWidgetScrollText *self, int down)
{
    TextOverlay *t;
    Vec4 pos;
    s32 i;

    for (i = 0; i < self->lines.count; i++) {
        t = (TextOverlay *)ContainerQueue_Ptr_PopTail(&self->lines);
        pos = TextOverlay_GetPosition(t);
        if (down)
            TextOverlay_MoveTo(t, (s32)pos.x, (s32)pos.y - self->height, 0.0f);
        else
            TextOverlay_MoveTo(t, (s32)pos.x, (s32)pos.y + self->height, 0.0f);
        ContainerQueue_Ptr_PushHead(&self->lines, t);
    }
}

/* the next space at or after p (NULL: none) (inlined) */
static inline char *ScrollText_NextSpace(char *p)
{
    while (*p && *p != ' ')
        p++;
    return (*p == ' ') ? p : 0;
}

/* 0x002af250 (280 B) */
QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_ctor(QuadzillaUIWidgetScrollText *volatile self,
                                                              GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = SCROLL_TEXT_VTABLE;
    ContainerQueue_Ptr_ctor(&self->lines);
    self->upKey = -1;
    self->downKey = -1;
    self->upHeld = 0;
    self->downHeld = 0;
    self->field_1c8 = 0;
    self->field_1cc = 0;
    self->active = 1;
    self->field_74 = 0;
    self->scrollDown = 0;
    self->scrollUp = 0;
    self->reflow = 0;
    self->rows = 0;
    self->leading = 0.0f;
    self->color = 0;
    self->highlightColor = 0;
    self->disabledColor = 0;
    self->height = 0;
    self->lineLength = 0;
    self->alpha = 0xff;
    self->depth = 1.0f;
    self->text = NULL;
    self->textEnd = NULL;
    self->top = NULL;
    self->bottom = NULL;
    self->field_1b4 = 0;
    return self;
}

/* 0x002af370 (144 B) the wrapped text freed, the lines dropped */
QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_dtor(QuadzillaUIWidgetScrollText *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SCROLL_TEXT_VTABLE;
        if (self->text != NULL)
            Mem_Free(self->text, kFile, 2126);
        if (&self->lines != NULL)
            ContainerQueue_Ptr_Clear(&self->lines);
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

static inline QuadzillaUIWidgetScrollText * QuadzillaUIWidgetScrollText_Init_In(QuadzillaUIWidgetScrollText *self, s32 kind, ParameterBlock *pb)
{
    float defDisabled[4];
    float defHighlight[4];
    float defColor[4];
    char justify[0x14];
    Vec4 disabled;
    Vec4 highlight;
    Vec4 color;
    char name[0x40];

    UIWidget_Init(&self->base, kind, pb);
    ParameterBlock_GetText(pb, "PosMapkey", name, 0x40);
    self->upKey = QuadzillaUIWidgetScrollText_MapKey(self, name);
    ParameterBlock_GetText(pb, "NegMapkey", name, 0x40);
    self->downKey = QuadzillaUIWidgetScrollText_MapKey(self, name);
    ParameterBlock_GetInt(pb, "NumberOfRows", 1, &self->rows);
    if (self->upKey == self->downKey)
        self->active = 0;
    self->upHeld = 0;
    self->downHeld = 0;
    self->field_1c8 = 0;
    self->field_1cc = 0;
    Vec4_Default(&color);
    Vec4_Default(&highlight);
    Vec4_Default(&disabled);
    ParameterBlock_GetText(pb, "FontName", self->fontName, 0x80);
    ParameterBlock_GetString(pb, "MaterialName", self->fontName, self->materialName, 0x80);
    ParameterBlock_GetInt(pb, "XPosition", 0, &self->x);
    ParameterBlock_GetInt(pb, "YPosition", 0, &self->y);
    ParameterBlock_GetInt(pb, "MaxLineLength", 0, &self->lineLength);
    ParameterBlock_GetString(pb, "Justification", "Left", justify, 0x14);
    if (strcmp(justify, "Right") == 0)
        self->justify = UIOT_RIGHT;
    else if (strcmp(justify, "CenterBoth") == 0)
        self->justify = UIOT_CENTER_BOTH;
    else if (strcmp(justify, "CenterVertical") == 0)
        self->justify = UIOT_CENTER_VERTICAL;
    else if (strcmp(justify, "CenterHorizontal") == 0)
        self->justify = UIOT_CENTER_HORIZONTAL;
    else
        self->justify = UIOT_LEFT;
    ParameterBlock_GetFloat(pb, "LeadingFactor", 1.0f, &self->leading);
    ParameterBlock_GetInt(pb, "Alpha", 0xff, &self->alpha);
    ParameterBlock_GetFloat(pb, "Depth", 1.0f, &self->depth);
    ParameterBlock_GetVector(pb, "Color", Vec4Set_(defColor, 40.0f, 40.0f, 40.0f, 1.0f), &color.x);
    self->color = Rgb(&color);
    ParameterBlock_GetVector(pb, "HighlightColor", Vec4Set_(defHighlight, 255.0f, 255.0f, 255.0f, 1.0f), &highlight.x);
    self->highlightColor = Rgb(&highlight);
    ParameterBlock_GetVector(pb, "DisabledColor", Vec4Set_(defDisabled, 128.0f, 128.0f, 128.0f, 1.0f), &disabled.x);
    self->disabledColor = Rgb(&disabled);
    ParameterBlock_GetInt(pb, "Height", 0, &self->height);
    return self;
}

/* 0x002af400 (960 B) vtable slot 28: "PosMapkey" (up) and "NegMapkey"
   (down; the same key: inactive), "NumberOfRows", the font and its
   material, "XPosition", "YPosition", "MaxLineLength", "Justification",
   "LeadingFactor", "Alpha", "Depth", "Color", "HighlightColor",
   "DisabledColor", "Height" */
QuadzillaUIWidgetScrollText * QuadzillaUIWidgetScrollText_Init(QuadzillaUIWidgetScrollText *self, s32 kind, ParameterBlock *pb)
{
    return QuadzillaUIWidgetScrollText_Init_In(self, kind, pb);
}

/* 0x002af7c0 (12 B) vtable slot 27 */
QuadzillaUIWidgetScrollText *QuadzillaUIWidgetScrollText_InitDefault(
    QuadzillaUIWidgetScrollText *self, s32 kind)
{
    self->base.kind = kind;
    return self;
}

/* 0x002af7d0 (108 B) vtable slot 15: a new text wrapped and shown, or a
   scroll asked done; then the children's */
int QuadzillaUIWidgetScrollText_RenderPre3D(QuadzillaUIWidgetScrollText *self)
{
    if (self->reflow) {
        self->reflow = 0;
        QuadzillaUIWidgetScrollText_Reflow(self);
    }
    if (self->scrollDown) {
        self->scrollDown = 0;
        QuadzillaUIWidgetScrollText_ScrollDown(self);
    } else if (self->scrollUp) {
        self->scrollUp = 0;
        QuadzillaUIWidgetScrollText_ScrollUp(self);
    }
    return GameObject_RenderPre3D(&self->base.base);
}

/* 0x002af840 (224 B) vtable slot 12: a held key asks a scroll (up first) */
int QuadzillaUIWidgetScrollText_Tick(QuadzillaUIWidgetScrollText *self, float dt)
{
    if (CONTROL_HELD(self->upKey))
        self->upHeld = 1;
    else
        self->upHeld = 0;
    if (CONTROL_HELD(self->downKey))
        self->downHeld = 1;
    else
        self->downHeld = 0;
    if (self->upHeld)
        self->scrollUp = 1;
    else if (self->downHeld)
        self->scrollDown = 1;
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002af920 (112 B) vtable slot 23: its keys looked up (not used, as the
   original); the base's */
int QuadzillaUIWidgetScrollText_KeyDown(QuadzillaUIWidgetScrollText *self, struct ControlEvent *ev,
                                        s32 a2)
{
    ControlBinding_IsMapped(self->upKey, 2, (const struct ControlBinding *)ev, MOD_ANY);
    ControlBinding_IsMapped(self->downKey, 2, (const struct ControlBinding *)ev, MOD_ANY);
    return GameObject_KeyDown(&self->base.base, (s32)ev, a2);
}

/* 0x002af990 (484 B) */
s32 QuadzillaUIWidgetScrollText_MapKey(QuadzillaUIWidgetScrollText *self, const char *name)
{
    if (strcmp(name, "MAPKEY_LEFT") == 0)
        return 0x23;
    if (strcmp(name, "MAPKEY_RIGHT") == 0)
        return 0x24;
    if (strcmp(name, "MAPKEY_UP") == 0)
        return 0x25;
    if (strcmp(name, "MAPKEY_DOWN") == 0)
        return 0x26;
    if (strcmp(name, "MAPKEY_SQUARE") == 0)
        return 0x27;
    if (strcmp(name, "MAPKEY_CIRCLE") == 0)
        return 0x28;
    if (strcmp(name, "MAPKEY_TRIANGLE") == 0)
        return 0x29;
    if (strcmp(name, "MAPKEY_X") == 0)
        return 0x2a;
    if (strcmp(name, "MAPKEY_L1") == 0)
        return 0x2b;
    if (strcmp(name, "MAPKEY_L2") == 0)
        return 0x2c;
    if (strcmp(name, "MAPKEY_L3") == 0)
        return 0x2d;
    if (strcmp(name, "MAPKEY_R1") == 0)
        return 0x2e;
    if (strcmp(name, "MAPKEY_R2") == 0)
        return 0x2f;
    if (strcmp(name, "MAPKEY_R3") == 0)
        return 0x30;
    if (strcmp(name, "MAPKEY_SELECT") == 0)
        return 0x31;
    return strcmp(name, "MAPKEY_START") ? -1 : 0x32;
}

/* 0x002afb80 (100 B) the last c at or before from, not at stop (NULL:
   none) */
char *QuadzillaUIWidgetScrollText_FindBack(QuadzillaUIWidgetScrollText *self, char *from,
                                           char *stop, char c)
{
    char *p;

    for (p = from; p != stop && *p != c; p--)
        ;
    if (p == stop)
        return NULL;
    if (*p == c)
        return p;
    return NULL;
}

/* 0x002afbf0 (716 B) a line back: the lines down a row, the bottom one
   dropped, the words before the top made a line (as many as fit) */
void QuadzillaUIWidgetScrollText_ScrollUp(QuadzillaUIWidgetScrollText *self)
{
    s32 i;
    char *top;
    TextOverlay *lt;
    Vec4 pos;
    char *p;
    char *start;
    TextOverlay *t;

    top = start = self->top;
    if (!(top == self->text || self->text == NULL)) {
        for (i = 0; i < self->lines.count; i++) {
            lt = (TextOverlay *)ContainerQueue_Ptr_PopTail(&self->lines);
            pos = TextOverlay_GetPosition(lt);
            TextOverlay_MoveTo(lt, (s32)pos.x, (s32)pos.y + self->height, 0.0f);
            ContainerQueue_Ptr_PushHead(&self->lines, lt);
        }
        t = (TextOverlay *)ContainerQueue_Ptr_PopTail(&self->lines);
        self->bottom -= strlen(TextOverlay_GetText(t));
        ScrollText_Drop(t);
        p = QuadzillaUIWidgetScrollText_FindBack(self, top, self->text, ' ');
        if (p != self->text) {
            while (p != NULL && (s32)((top - 2) - p) <= self->lineLength) {
                start = p - 1;
                p = QuadzillaUIWidgetScrollText_FindBack(self, start, self->text, ' ');
            }
            start = (p != NULL || (s32)((top - 2) - self->text) > self->lineLength) ? start + 2 : self->text;
            t = ScrollText_NewLine(self, start, (s32)(top - start), self->y, 2365);
            TextOverlay_MoveTo(t, self->x, self->y, 0.0f);
            TextOverlay_MoveTo(t, self->x, self->y, 0.0f);
            ScrollText_Show(t);
            ContainerQueue_Ptr_PushHead(&self->lines, t);
        }
        if (!(start < self->text))
            self->top = start;
        else
            self->top = self->text;
    }
}

/* 0x002afec0 (756 B) a line on: the lines up a row, the top one dropped,
   the words after the bottom made a line */
void QuadzillaUIWidgetScrollText_ScrollDown(QuadzillaUIWidgetScrollText *self)
{
    s32 i;
    TextOverlay *t;
    char *bottom;
    TextOverlay *lt;
    Vec4 pos;
    char *end;
    char *q;

    bottom = end = self->bottom;
    if (!(bottom == self->textEnd || self->text == NULL)) {
        for (i = 0; i < self->lines.count; i++) {
            lt = (TextOverlay *)ContainerQueue_Ptr_PopTail(&self->lines);
            pos = TextOverlay_GetPosition(lt);
            TextOverlay_MoveTo(lt, (s32)pos.x, (s32)pos.y - self->height, 0.0f);
            ContainerQueue_Ptr_PushHead(&self->lines, lt);
        }
        t = (TextOverlay *)ContainerQueue_Ptr_Pop(&self->lines);
        self->top += strlen(TextOverlay_GetText(t));
        ScrollText_Drop(t);
        q = ScrollText_NextSpace(bottom);
        if (q != self->textEnd) {
            while (q != NULL && (s32)(q - bottom) <= self->lineLength) {
                end = q + 1;
                q = ScrollText_NextSpace(end);
            }
            if (q == NULL)
                end = self->textEnd;
            t = ScrollText_NewLine(self, bottom, (s32)(end - bottom), 0, 2424);
            TextOverlay_MoveTo(t, self->x, self->y + self->height * self->lines.count, 0.0f);
            ScrollText_Show(t);
            ContainerQueue_Ptr_Push(&self->lines, t);
        }
        self->bottom = end;
    }
}

/* 0x002b01c0 (984 B) the text wrapped (a space put in every MaxLineLength
   characters of a longer word; the copy kept as the text), the old lines
   dropped, the first NumberOfRows lines made */
void QuadzillaUIWidgetScrollText_Reflow(QuadzillaUIWidgetScrollText *self)
{
    s32 run = 0;
    s32 extra = 0;

    if (self->text != NULL) {
        s32 i;
        s32 len;
        char *q;
        char *start;
        char *text;

        text = self->text;
        len = strlen(text);
        for (i = 0; i < len; i++) {
            if (!(self->text[i] == ' '))
            run++;
        else
            run = 0;
        if (run == self->lineLength) {
            extra++;
            run = 0;
        }
        }
        text = (char *)Mem_AllocTemp(len + extra + 1, kFile, 2461);
        extra = run = 0;
        for (i = 0; i < len; i++) {
            text[i + extra] = self->text[i];
            if (!(self->text[i] == ' '))
            run++;
        else
            run = 0;
        if (run == self->lineLength) {
            extra++;
            run = 0;
            text[i + extra] = ' ';
        }
        }
        text[len + extra] = '\0';
        self->text = text;
        start = text = self->top = self->text;
        self->textEnd = self->text + strlen(self->text);
        q = ScrollText_NextSpace(start);
        while (self->lines.count != 0)
            ScrollText_Drop((TextOverlay *)ContainerQueue_Ptr_PopTail(&self->lines));
        for (i = 0; q != self->textEnd && i < self->rows; i++) {
            TextOverlay *t;

            while (q != NULL && (s32)(q - start) <= self->lineLength) {
                text = q + 1;
                q = ScrollText_NextSpace(text);
            }
            if (q == NULL) {
                q = self->textEnd;
                text = self->textEnd;
            }
            t = ScrollText_NewLine(self, start, (s32)(text - start), 0, 2509);
            TextOverlay_MoveTo(t, self->x, self->y + self->height * i, 0.0f);
            ScrollText_Show(t);
            ContainerQueue_Ptr_Push(&self->lines, t);
            start = text;
        }
        self->bottom = start;
    }
}

/* ---- QuadzillaUIWidgetSoultreeCharacter ---- */

/* a dependant's or the rider's motion played: blended in over half a
   second, the blend's source saved, no previous (inlined) */
#define Rider_Blend(c, e) \
    do { \
    Character_BlendToTime((c), (e), 0, 0.5f); \
    Character_SaveBlendSource((c)); \
    (c)->previous = NULL; \
    } while (0)

/* the dependants' motions of the same suffix (after the first '_' of
   name) blended in (inlined thrice) */
static inline void Rider_BlendDependants(QuadzillaUIWidgetSoultreeCharacter *self, const char *name)
{
    char dep[0x110];
    char suffix[0x110];
    s32 i;

    strcpy(suffix, Str_FindChar((char *)name, '_'));
    for (i = 0; i < self->dependantCount; i++) {
        snprintf(dep, 0x104, "%s%s", self->dependantName[i], suffix);
        Rider_Blend(self->dependants[i], Character_FindEntry(self->dependants[i], MotionLibrary_Find(g_motionLibrary, dep, 1)));
    }
}

/* a dependant's place: its parent's bone moved by its offset (in the
   bone's frame) (inlined twice) */
static inline SoultreeNode *Rider_Attach(QuadzillaUIWidgetSoultreeCharacter *self, s32 i, Vec4 *pos)
{
    SoultreeNode *bone;
    Vec4 w;
    Vec4 off;

    bone = SoultreeObject_FindByName(QuadzillaUIWidgetSoultreeCharacter_ParentOf(self, i)->model,
                                     self->attachTo[i]);
    Vec4_Default(&w);
    off = self->offsets[i];
    SoultreeObject_DirToWorld(&w, bone, &off);
    *pos = off;
    SoultreeObject_GetPositionIn(bone, NULL, pos);
    pos->x += w.x;
    pos->y += w.y;
    pos->z += w.z;
    return bone;
}

/* the frame of fwd and up (made square, up kept) at pos (inlined) */
static inline void Basis_Matrix(Vec4 m[4], const Vec4 *fwd, const Vec4 *up, const Vec4 *pos)
{
    Vec4 s;
    Vec4 f;
    Vec4 u;
    float k;

    s.x = up->y * fwd->z - up->z * fwd->y;
    s.y = up->z * fwd->x - up->x * fwd->z;
    s.z = up->x * fwd->y - up->y * fwd->x;
    f.x = s.y * up->z - s.z * up->y;
    f.y = s.z * up->x - s.x * up->z;
    f.z = s.x * up->y - s.y * up->x;
    k = 1.0f / SQRTF(up->x * up->x + up->y * up->y + up->z * up->z);
    u.x = up->x * k;
    u.y = up->y * k;
    u.z = up->z * k;
    k = RSQRTF(1.0f, f.x * f.x + f.y * f.y + f.z * f.z);
    f.x *= k;
    f.y *= k;
    f.z *= k;
    m[0].x = u.y * f.z - u.z * f.y;
    m[0].y = u.z * f.x - u.x * f.z;
    m[0].z = u.x * f.y - u.y * f.x;
    m[0].w = 0.0f;
    m[1] = u;
    m[1].w = 0.0f;
    m[2] = f;
    m[2].w = 0.0f;
    m[3] = *pos;
    m[3].w = 1.0f;
}

/* a pose's name copied, cut to its buffer */
#define POSE_SET_NAME(i, name)                                  \
    do {                                                        \
        n = 0x40;                                               \
        len = strlen(name);                                     \
        n = (n - 1 < len) ? n - 1 : len;                        \
        { s32 off_ = (i) * 0x40; \
        strncpy((char *)self + off_ + OFFSET_OF(QuadzillaUIWidgetSoultreeCharacter, poses), name, n); } \
        self->poses[i][n] = '\0';                               \
    } while (0)

/* 0x002b05a0 (1112 B) the pose "body" (1), five idles; the dependants
   not read yet */
QuadzillaUIWidgetSoultreeCharacter *QuadzillaUIWidgetSoultreeCharacter_ctor(
    QuadzillaUIWidgetSoultreeCharacter *volatile self, GameObject *owner, int active)
{
    s32 i;
    s32 n;
    s32 len;

    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = SOULTREE_CHAR_VTABLE;
    VU0_SET_DEFAULT(&self->position);
    VU0_SET_DEFAULT(&self->look);
    VU0_SET_DEFAULT(&self->up);
    self->character = NULL;
    self->current = NULL;
    VEC4_SET(&self->position, 1.0f, 1.0f, 1.0f, 1.0f);
    VEC4_SET(&self->look, 0.0f, 0.0f, 0.0f, 1.0f);
    VEC4_SET(&self->up, 0.0f, 0.0f, 0.0f, 1.0f);
    self->loaded = 0;
    self->breathing = 0;
    self->field_2a8 = 0;
    self->breathes = 0;
    self->looped = 0;
    self->loopPoint = 0.95f;
    self->breathesBeforeIdle = 2;
    self->field_2c8 = 0.06f;
    for (i = 0; i < 7; i++) {
        switch (i) {
        case 1:
            POSE_SET_NAME(i, "body");
            break;
        case 2:
            POSE_SET_NAME(i, "helmet");
            break;
        case 3:
            POSE_SET_NAME(i, "gloves");
            break;
        case 4:
            POSE_SET_NAME(i, "boots");
            break;
        case 6:
            POSE_SET_NAME(i, "name");
            break;
        case 0:
        case 5:
        default:
            POSE_SET_NAME(i, "None");
            break;
        }
    }
    self->pose = 1;
    { QuadzillaUIWidgetSoultreeCharacter * s_ = self; s_->poseName = s_->poses[s_->pose]; }
    self->idleCount = 5;
    self->introCount = 0;
    self->introsPlayed = 0;
    self->dependants = NULL;
    self->attachTo = NULL;
    self->dependantMcf = NULL;
    self->dependantName = NULL;
    self->offsets = NULL;
    self->parentId = NULL;
    self->hasTranslation = NULL;
    self->dependantCount = -1;
    return self;
}

/* 0x002b0a00 (104 B) */
QuadzillaUIWidgetSoultreeCharacter *QuadzillaUIWidgetSoultreeCharacter_dtor(
    QuadzillaUIWidgetSoultreeCharacter *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SOULTREE_CHAR_VTABLE;
        QuadzillaUIWidgetSoultreeCharacter_FreeAnims(&self->base.base);
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b0a70 (340 B) the dependants' names and tables freed */
void QuadzillaUIWidgetSoultreeCharacter_FreeAnims(QuadzillaUIWidgetSoultreeCharacter *self)
{
    s32 i;

    if (self->dependantCount <= 0)
        return;
    for (i = 0; i < self->dependantCount; i++) {
        if (self->attachTo[i] != NULL)
            Mem_Free(self->attachTo[i], kFile, 2622);
        if (self->dependantMcf[i] != NULL)
            Mem_Free(self->dependantMcf[i], kFile, 2623);
        if (self->dependantName[i] != NULL)
            Mem_Free(self->dependantName[i], kFile, 2624);
    }
    if (self->dependants != NULL)
        Mem_FreeUntagged(self->dependants);
    if (self->attachTo != NULL)
        Mem_FreeUntagged(self->attachTo);
    if (self->dependantMcf != NULL)
        Mem_FreeUntagged(self->dependantMcf);
    if (self->dependantName != NULL)
        Mem_FreeUntagged(self->dependantName);
    if (self->offsets != NULL && self->offsets != NULL)    /* delete[] */
        Mem_FreeUntagged((u8 *)self->offsets - 0x10);
    if (self->parentId != NULL)
        Mem_FreeUntagged(self->parentId);
    if (self->hasTranslation != NULL)
        Mem_FreeUntagged(self->hasTranslation);
}

/* 0x002b0bd0 (44 B) vtable slot 2: the characters unloaded first */
s32 QuadzillaUIWidgetSoultreeCharacter_Release(QuadzillaUIWidgetSoultreeCharacter *self)
{
    QuadzillaUIWidgetSoultreeCharacter_Unload((QuadzillaUIWidgetSoultreeCharacter *)(&self->base.base));
    return GameObject_Release(&self->base.base);
}

/* the animation path copied whole (a struct of quadwords and a float tail:
   two lq/sq a turn, then lwc1/swc1) */
typedef unsigned int AnimQ_ __attribute__((mode(TI)));
typedef struct AnimPath { AnimQ_ q[16]; float tail; } AnimPath;
static inline void AnimPath_Copy(void *d, const void *s)
{
    const AnimQ_ *sq = (const AnimQ_ *)s;
    AnimQ_ *dq = (AnimQ_ *)d;
    s32 n = 8;

    do {
        AnimQ_ a = sq[0];
        AnimQ_ b = sq[1];
        
        sq += 2;
        dq[0] = a;
        dq[1] = b;
        dq += 2;
    } while (--n > 0);
    *(float *)dq = *(const float *)sq;
}

/* 0x002b0c00 (1552 B) vtable slot 43: the widget's, from the UI's anim
   folder: mcf put in space at "Position", facing "LookVector" with
   "UpVector"; the dependants ("NumDependantCharacters": each one's
   "ParentCharacterID<n>", "ParentHasTranslation<n>", "ObjectToAttachTo<n>",
   "DependantMCF<n>", "DependantNameBase<n>", "OffsetFromObject<n>");
   loaded now unless "DynamicLoad" */
GameObject *QuadzillaUIWidgetSoultreeCharacter_Insert(QuadzillaUIWidgetSoultreeCharacter *self,
                                                      s32 kind, const char *mcf, void *space,
                                                      ParameterBlock *pb)
{
    char saved[0x110];
    char value[0x110];
    char key[0x110];
    float defPos[4];
    float defLook[4];
    float defUp[4];
    char *dot;
    char *start;
    void *p;
    s32 i;

    strcpy(saved, g_animPath);
    AnimPath_Copy(g_animPath, g_uiAnimDir);
    snprintf(self->mcf, 0x104, "%s%s", g_animPath, mcf);
    UIWidget_Init(&self->base, kind, pb);
    self->space = space;
    strcpy(self->baseName, mcf);
    dot = self->baseName;
    start = dot;
    while (*dot++ != '\0')
        ;
    do {
        dot--;
    } while (dot != start && *dot != '.');
    dot = (*dot == '.') ? dot : NULL;
    if (dot != NULL)
        memset(dot, 0, strlen(dot));
    strcpy(self->lastIdle, "NONE");
    snprintf(self->motionName, 0x40, "%s_%s_breathe", self->baseName, self->poseName);
    snprintf(self->selName, 0x40, "%s_sel", self->baseName);
    defPos[0] = 1.0f; defPos[1] = 1.0f; defPos[2] = 1.0f; defPos[3] = 1.0f;
    ParameterBlock_GetVector(pb, "Position", defPos, &self->position.x);
    defLook[0] = 0.0f; defLook[1] = 0.0f; defLook[2] = 1.0f; defLook[3] = 1.0f;
    ParameterBlock_GetVector(pb, "LookVector", defLook, &self->look.x);
    defUp[0] = 0.0f; defUp[1] = 0.0f; defUp[2] = 1.0f; defUp[3] = 1.0f;
    ParameterBlock_GetVector(pb, "UpVector", defUp, &self->up.x);
    ParameterBlock_GetInt(pb, "DynamicLoad", 0, &self->dynamicLoad);
    ParameterBlock_GetInt(pb, "NumDependantCharacters", 0, &self->dependantCount);
    if (self->dependantCount > 0) {
        self->dependants = (Character **)Mem_Alloc(self->dependantCount << 2, kFile, 2680);
        self->attachTo = (char **)Mem_Alloc(self->dependantCount << 2, kFile, 2681);
        self->dependantMcf = (char **)Mem_Alloc(self->dependantCount << 2, kFile, 2682);
        self->dependantName = (char **)Mem_Alloc(self->dependantCount << 2, kFile, 2683);
        {
            __typeof__(self->dependantCount) n_ = self->dependantCount;

            p = Mem_Alloc(n_ * 0x10 + 0x10, kFile, 2684);
            self->offsets = (Vec4 *)__construct_new_array(p, (void *)Vec4_ctor, NULL, 0x10,
                                                          n_);
        }
        self->parentId = (s32 *)Mem_Alloc(self->dependantCount << 2, kFile, 2685);
        self->hasTranslation = (s32 *)Mem_Alloc(self->dependantCount << 2, kFile, 2686);
    }
    for (i = 0; i < self->dependantCount; i++) {
        self->dependants[i] = NULL;
        self->attachTo[i] = NULL;
        self->dependantMcf[i] = NULL;
        self->dependantName[i] = NULL;
        snprintf(key, 0x104, "ParentCharacterID%d", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &self->parentId[i]);
        snprintf(key, 0x104, "ParentHasTranslation%d", i + 1);
        ParameterBlock_GetInt(pb, key, 0, &self->hasTranslation[i]);
        snprintf(key, 0x104, "ObjectToAttachTo%d", i + 1);
        ParameterBlock_GetString(pb, key, "NONE", value, -1);
        self->attachTo[i] = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 2708);
        strcpy(self->attachTo[i], value);
        snprintf(key, 0x104, "DependantMCF%d", i + 1);
        ParameterBlock_GetString(pb, key, "NONE", value, -1);
        self->dependantMcf[i] = (char *)Mem_AllocTemp(strlen(value) + strlen(g_animPath) + 1, kFile,
                                                      2714);
        snprintf(self->dependantMcf[i], strlen(value) + strlen(g_animPath) + 1, "%s%s", g_animPath,
                 value);
        snprintf(key, 0x104, "DependantNameBase%d", i + 1);
        ParameterBlock_GetString(pb, key, "NONE", value, -1);
        self->dependantName[i] = (char *)Mem_AllocTemp(strlen(value) + 1, kFile, 2720);
        strcpy(self->dependantName[i], value);
        snprintf(key, 0x104, "OffsetFromObject%d", i + 1);
        ParameterBlock_GetVector(pb, key, &s_origin.x, &self->offsets[i].x);
    }
    if (self->dynamicLoad == 0)
        self->loaded = GO_CALL(self, QCHAR_SLOT_LOAD,
                               int (*)(QuadzillaUIWidgetSoultreeCharacter *))(self);
    self->base.kind = kind;
    strcpy(g_animPath, saved);
    return &self->base.base;
}

/* 0x002b1210 (56 B) dependant i's parent: the rider or another
   dependant */
Character *QuadzillaUIWidgetSoultreeCharacter_ParentOf(QuadzillaUIWidgetSoultreeCharacter *self,
                                                       s32 i)
{
    if (self->parentId[i] == 0)
        return self->character;
    return self->dependants[i - 1];
}

/* a character loaded (a child; drawn without the fog flag) (inlined) */
static inline Character *Rider_NewCharacter(QuadzillaUIWidgetSoultreeCharacter *self, const char *mcf,
                                     s32 line)
{
    Character *c;
    void *p;

    c = (__typeof__(c))Mem_New(0x270, kFile, line);
    if (c != NULL)
        c = (__typeof__(c))Character_ctor((Character *)c, 1, 1);
    Character_Load(c, mcf, NULL, 1, 1, 0);
    BIT_OF(c->model->flags150, 0, 3) = 1;
    GameObject_AddChild(&self->base.base, (c != NULL) ? c->vbase : (__typeof__(c->vbase))(c), (u32)-1);
    return c;
}

/* a character made, loaded from its file, drawn in the foreground and
   added to the widget: the slot is assigned first and read at each use */
#define RIDER_NEW_CHARACTER(self, dst, mcf, line) \
    do { \
        Character *c_ = (Character *)Mem_New(0x270, kFile, (line)); \
        if (c_ != NULL) \
            c_ = (__typeof__(c_))Character_ctor(c_, 1, 1); \
        (dst) = c_; \
        Character_Load((dst), (mcf), NULL, 1, 1, 0); \
        BIT_OF((dst)->model->flags150, 0, 3) = 1; \
        { \
            __typeof__((dst)->vbase) g_ = (__typeof__((dst)->vbase))(dst); \
            if (g_ != NULL) \
                g_ = ((__typeof__(dst))g_)->vbase; \
            GameObject_AddChild(&(self)->base.base, g_, (u32)-1); \
        } \
    } while (0)

/* a direction of a node's space in the world's, by value (inlined) */
static inline Vec4 Node_DirToWorld(SoultreeNode *node, const Vec4 *dir)
{
    Vec4 r;

    SoultreeObject_DirToWorld(&r, node, dir);
    return r;
}

/* 0x002b1250 (1612 B) vtable slot 44: the rider (from the UI's anim
   folder) at its place, its first motion; each dependant on its parent's
   bone (motions made relative to the rider's with a translation), its
   motion of the same suffix; all in the space. With "DynamicLoad" the
   owner told. 1 */
int QuadzillaUIWidgetSoultreeCharacter_Load(QuadzillaUIWidgetSoultreeCharacter *self)
{
    char saved[0x110];
    Vec4 a;
    Vec4 b;
    Vec4 w;
    Vec4 pos;
    Vec4 fwd;
    Vec4 up;
    char name[0x110];
    Vec4 t;
    KeyFrameController *rk;
    KeyFrameController *dk;
    Motion *rm;
    Motion *dm;
    const char *suffix;
    SoultreeNode *bone;
    s32 i;
    s32 k;
    s32 j;
    int ok;

    strcpy(saved, g_animPath);
    strcpy(g_animPath, g_uiAnimDir);
    ok = 1;
    {
        Character *c_ = (Character *)Mem_New(0x270, kFile, 2776);
        if (c_ != NULL)
            c_ = (Character *)Character_ctor(c_, 1, 1);
        self->character = c_;
    }
    Character_Load(self->character, self->mcf, NULL, 1, 1, 0);
    BIT_OF(self->character->model->flags150, 0, 3) = 1;
    if (1) {    /* the virtual-base upcast, compiler-made: a block of its own */
        __typeof__(self->character->vbase) g_ = (__typeof__(self->character->vbase))(self->character);
        if (g_ != NULL)
            g_ = self->character->vbase;
        GameObject_AddChild(&self->base.base, g_, (u32)-1);
    }
    SoultreeObject_SetPositionVal(self->character->model, VEC4_ARG(&self->position));
    SoultreeObject_SetOrientation(self->character->model, &self->look, &self->up, 1, 0, 0);
    strcpy(self->motionName, self->character->motions[0].motion->name);
    self->current = Character_FindEntry(self->character, MotionLibrary_Find(g_motionLibrary, self->motionName,
                                                              1));
    Character_SetMotion(self->character, self->current);
    Character_Update(self->character, 0.001f, 0, NULL);
    SoultreeObject_InsertInSpace(self->character->model, self->space, 2);
    Character_SavePose(self->character);
    for (i = 0; i < self->dependantCount; i++) {
        RIDER_NEW_CHARACTER(self, self->dependants[i], self->dependantMcf[i], 2798);
        if (self->hasTranslation[i] != 0) {
            for (k = 0; k < self->dependants[i]->motionCount; k++) {
                rm = self->character->motions[k].motion;
                if (rm->posType == 0)
                    rk = rm->linearPos;
                else
                    rk = rm->bezierPos;
                dm = self->dependants[i]->motions[k].motion;
                dk = (dm->posType == 0) ? dm->linearPos : dm->bezierPos;
                for (j = 0; j < dk->keyCount; j++) {
                    Vec4_Default(&a);
                    KF_CALL(rk, POS_SLOT_GET_KEY)(rk, j, &a, 0, 0, 0);
                    Vec4_Default(&b);
                    KF_CALL(dk, POS_SLOT_GET_KEY)(dk, j, &b, 0, 0, 0);
                    b.x -= a.x;
                    b.y -= a.y;
                    b.z -= a.z;
                    KF_CALL(dk, POS_SLOT_SET_KEY)(dk, j, &b, 0, 0, 0);
                }
            }
        }
        bone = SoultreeObject_FindByName(
            QuadzillaUIWidgetSoultreeCharacter_ParentOf(self, i)->model, self->attachTo[i]);
        Vec4_Default(&w);
        pos = self->offsets[i];
        SoultreeObject_DirToWorld(&t, bone, &pos);
        w = t;
        SoultreeObject_GetPositionIn(bone, NULL, &pos);
        pos.x += w.x;
        pos.y += w.y;
        pos.z += w.z;
        Vec4_Default(&fwd);
        Vec4_Default(&up);
        SoultreeObject_GetAxesIn(bone, NULL, &fwd, &up);        /* not used (as the original) */
        SoultreeObject_SetPositionVal(self->dependants[i]->model, VEC4_ARG(&pos));
        SoultreeObject_SetOrientation(self->dependants[i]->model, &self->look, &self->up, 1, 0, 0);
        strcpy(name, self->dependantName[i]);
        {
            char k;

            for (suffix = self->motionName; (k = *suffix) != '\0' && k != '_'; suffix++)
                ;
        }
        strcat(name, (*suffix == '_') ? suffix : NULL);
        Character_SetMotion(self->dependants[i],
                            Character_FindEntry(self->dependants[i], MotionLibrary_Find(g_motionLibrary, name, 1)));
        Character_Update(self->dependants[i], 0.001f, 0, NULL);
        SoultreeObject_InsertInSpace(self->dependants[i]->model, self->space, 2);
        Character_SavePose(self->dependants[i]);
    }
    if (self->dynamicLoad != 0)
        GO_CALL(self->base.owner, UIM_SLOT_LOAD_MATERIALS, void (*)(GameObject *))(
            self->base.owner);
    strcpy(g_animPath, saved);
    return ok;
}

/* a character taken out of the space and released (inlined twice) */
#define Rider_Drop(c) \
    do { \
    GO_CALL((c)->vbase, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))((c)->vbase); \
    SoultreeObject_RemoveFromSpace((c)->model); \
    GameObject_Unlink((c)->vbase); \
    GO_CALL((c)->vbase, GO_SLOT_RELEASE, int (*)(GameObject *))((c)->vbase); \
    } while (0)

/* 0x002b18a0 (340 B) the renderer waited for; the rider and the
   dependants dropped. 1 */
int QuadzillaUIWidgetSoultreeCharacter_Unload(QuadzillaUIWidgetSoultreeCharacter *self)
{
    s32 i;

    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    if (self->character != NULL) {
        Rider_Drop(self->character);
        self->character = NULL;
        self->current = NULL;
    }
    for (i = 0; i < self->dependantCount; i++) {
        Rider_Drop(self->dependants[i]);
        self->dependants[i] = NULL;
    }
    return 1;
}

/* 0x002b1a00 (8 B) vtable slot 36 (the inline's copy) */
void QuadzillaUIWidgetSoultreeCharacter_Ready(QuadzillaUIWidgetSoultreeCharacter *self)
{
    UIWidget_Ready(&self->base);
}

/* 0x002b1a10 (96 B) vtable slot 30: loaded first (DynamicLoad) */
void QuadzillaUIWidgetSoultreeCharacter_Focus(QuadzillaUIWidgetSoultreeCharacter *self)
{
    if (self->loaded == 0 && self->dynamicLoad != 0)
        self->loaded = GO_CALL(self, QCHAR_SLOT_LOAD,
                               int (*)(QuadzillaUIWidgetSoultreeCharacter *))(self);
    UIWidget_Focus(&self->base);
    self->field_2a8 = 0;
}

/* 0x002b1a70 (84 B) vtable slot 31: unloaded (DynamicLoad) */
void QuadzillaUIWidgetSoultreeCharacter_Unfocus(QuadzillaUIWidgetSoultreeCharacter *self)
{
    if (self->loaded != 0 && self->dynamicLoad != 0)
        self->loaded = !(QuadzillaUIWidgetSoultreeCharacter_Unload((QuadzillaUIWidgetSoultreeCharacter *)(&self->base.base)) != 0);
    UIWidget_Unfocus(&self->base);
}

/* 0x002b1ad0 (68 B) vtable slot 34: loaded first */
void QuadzillaUIWidgetSoultreeCharacter_Press(QuadzillaUIWidgetSoultreeCharacter *self)
{
    if (self->loaded == 0)
        self->loaded = GO_CALL(self, QCHAR_SLOT_LOAD,
                               int (*)(QuadzillaUIWidgetSoultreeCharacter *))(self);
    UIWidget_Press(&self->base);
}

/* 0x002b1b20 (108 B) vtable slot 12: loaded, the next animation at a
   motion's end; the characters moved */
int QuadzillaUIWidgetSoultreeCharacter_Tick(QuadzillaUIWidgetSoultreeCharacter *self, float dt)
{
    if (self->loaded != 0) {
        if (QuadzillaUIWidgetSoultreeCharacter_LoopDone(self))
            GO_CALL(self, QCHAR_SLOT_NEXT_ANIM, void (*)(QuadzillaUIWidgetSoultreeCharacter *))(
                self);
        QuadzillaUIWidgetSoultreeCharacter_Animate(self, dt);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002b1b90 (452 B) the rider and the dependants stepped; each dependant
   kept on its bone (turned with it unless its motions translate) */
void QuadzillaUIWidgetSoultreeCharacter_Animate(QuadzillaUIWidgetSoultreeCharacter *self, float dt)
{
    s32 i;

    Character_Update(self->character, dt, 0, NULL);
    SoultreeObject_UpdateSearch(self->character->model);
    for (i = 0; i < self->dependantCount; i++) {
        Vec4 w;
        Vec4 pos;
        Vec4 fwd;
        Vec4 up;
        Vec4 t;
        SoultreeNode *bone;

        Character_Update(self->dependants[i], dt, 0, NULL);
        SoultreeObject_UpdateSearch(self->dependants[i]->model);
        bone = SoultreeObject_FindByName(
            QuadzillaUIWidgetSoultreeCharacter_ParentOf(self, i)->model, self->attachTo[i]);
        Vec4_Default(&w);
        pos = self->offsets[i];
        SoultreeObject_DirToWorld(&t, bone, &pos);
        w = t;
        SoultreeObject_GetPositionIn(bone, NULL, &pos);
        pos.x += w.x;
        pos.y += w.y;
        pos.z += w.z;
        SoultreeObject_SetPositionVal(self->dependants[i]->model, VEC4_ARG(&pos));
        if (self->hasTranslation[i] == 0) {
            Vec4_Default(&fwd);
            Vec4_Default(&up);
            SoultreeObject_GetAxesIn(bone, NULL, &fwd, &up);
            SoultreeObject_SetOrientation(self->dependants[i]->model, &fwd, &up, 1, 0, 0);
        }
    }
}

/* 0x002b1d60 (8 B) vtable slot 16 (the inline's copy) */
int QuadzillaUIWidgetSoultreeCharacter_Render3D(QuadzillaUIWidgetSoultreeCharacter *self)
{
    return GameObject_Render3D(&self->base.base);
}

/* 0x002b1d70 (152 B) the motion past loopPoint this time round (once) */
int QuadzillaUIWidgetSoultreeCharacter_LoopDone(QuadzillaUIWidgetSoultreeCharacter *self)
{
    float at;

    if (self->looped != 0) {
        at = self->character->time / self->current->motion->duration;
        if (at <= self->loopPoint)
            self->looped = 0;
    }
    if (self->looped == 0) {
        at = self->character->time / self->current->motion->duration;
        if (!(at <= self->loopPoint)) {
            self->looped = 1;
            return 1;
        }
    }
    return 0;
}

/* 0x002b1e10 (248 B) the pose (6 "name": two intros; 1 "body": eight
   idles; else two idles): an outro from the breathing, else the next
   animation */
void QuadzillaUIWidgetSoultreeCharacter_SetPose(QuadzillaUIWidgetSoultreeCharacter *self, s32 pose, s32 force)
{
    s32 prev = self->pose;

    if (force == 0 && pose == prev)
        return;
    self->pose = pose;
    self->poseName = self->poses[self->pose];
    switch (self->pose) {
    case 1:
        self->idleCount = 8;
        self->introCount = 0;
        break;
    case 6:
        self->idleCount = 0;
        self->introCount = 2;
        break;
    default:
        self->idleCount = 2;
        self->introCount = 0;
        break;
    }
    self->breathes = 0;
    self->introsPlayed = 0;
    self->breathing = 0;
    if (!(self->current == NULL || strstr(self->current->motion->name, "breathe") == NULL))
        GO_CALL(self, QCHAR_SLOT_OUTRO, void (*)(QuadzillaUIWidgetSoultreeCharacter *, s32))(self,
                                                                                          prev);
    else
        GO_CALL(self, QCHAR_SLOT_NEXT_ANIM, void (*)(QuadzillaUIWidgetSoultreeCharacter *))(self);
}

/* rand() as a float in [0, 1] (inlined) */
static inline float UI_Rand01(void)
{
    return (float)rand() * 4.656613e-10f;
}

/* 0x002b1f10 (876 B) vtable slot 46: the pose's intros first, then after
   a few breathes one of its idles at random (not the last again), else
   back to breathing; the dependants alike */
void QuadzillaUIWidgetSoultreeCharacter_NextAnim(QuadzillaUIWidgetSoultreeCharacter *self)
{
    char name[0x110];
    s32 wasBreathing = self->breathing;
    int picked = 0;
    s32 idle;

    self->breathing = 1;
    if (self->field_2a8 != 0)
        return;
    if (self->introCount > 0 && self->introsPlayed < self->introCount) {
        self->introsPlayed++;
        snprintf(name, 0x104, "%s_%s_intro%02d", self->baseName, self->poseName,
                 self->introsPlayed);
        self->breathes = 0;
        picked = 1;
        self->breathing = 0;
    } else if (self->idleCount > 0 && self->breathes > self->breathesBeforeIdle) {
        idle = (s32)((float)rand() * 4.656613e-10f * 2.0f);
        if (idle < 2 && idle > 0) {
            idle = (s32)((float)(self->idleCount - 1) * (UI_Rand01()) + 1.0f);
            if (idle <= self->idleCount) {
                snprintf(name, 0x104, "%s_%s_idle%02d", self->baseName, self->poseName, idle);
                if (strcmp(name, self->lastIdle) != 0) {
                    strcpy(self->lastIdle, name);
                    self->breathing = 0;
                    picked = 1;
                    self->breathes = 0;
                }
            }
        }
    }
    if (self->breathing & (u8)((wasBreathing != 0) ^ 1)) {
        snprintf(name, 0x104, "%s_%s_breathe", self->baseName, self->poseName);
        picked = 1;
        self->breathing = 1;
    }
    if (picked) {
        self->current = Character_FindEntry(self->character,
                                            MotionLibrary_Find(g_motionLibrary, name, 1));
        if (self->current != NULL) {
            Rider_Blend(self->character, self->current);
            Rider_BlendDependants(self, name);
        }
    }
    if (self->breathing != 0 && self->idleCount > 0)
        self->breathes++;
}

/* 0x002b2280 (456 B) vtable slot 45: pose's outro played (none: the next
   animation) */
void QuadzillaUIWidgetSoultreeCharacter_PlayOutro(QuadzillaUIWidgetSoultreeCharacter *self,
                                                  s32 pose)
{
    char name[0x110];

    snprintf(name, 0x104, "%s_%s_outro", self->baseName, self->poses[pose]);
    self->current = Character_FindEntry(self->character,
                                        MotionLibrary_Find(g_motionLibrary, name, 0));
    if (self->current != NULL) {
        Rider_Blend(self->character, self->current);
        Rider_BlendDependants(self, name);
    } else {
        GO_CALL(self, QCHAR_SLOT_NEXT_ANIM, void (*)(QuadzillaUIWidgetSoultreeCharacter *))(self);
    }
}

/* a basis from a look direction, an up vector and a position (VU0;
   inlined) */
static inline void BuildBasis(Vec4 *out, const Vec4 *fwd, const Vec4 *up, const Vec4 *pos)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *fwd;
    y = *up;
    VU0_BASIS_C(out, &x, &y, &z, pos, 1, 0);
}

/* 0x002b2450 (828 B) the rider turned to fwd and up at its place; the
   dependants that follow their bone's frame put there (the rest kept
   facing the same way, at their bone). The two vectors come by value (the
   function copies them in) */
void QuadzillaUIWidgetSoultreeCharacter_SetBasis(QuadzillaUIWidgetSoultreeCharacter *self,
                                                 UIVecArg fwd, UIVecArg up)
{
    Vec4 m[4];
    s32 i;
    SoultreeNode *bone;

    BuildBasis(m, &fwd.v, &up.v, &self->position);
    SoultreeObject_SetLocalMatrix(self->character->model, m);
    for (i = 0; i < self->dependantCount; i++) {
        bone = SoultreeObject_FindByName(
            QuadzillaUIWidgetSoultreeCharacter_ParentOf(self, i)->model, self->attachTo[i]);
        if (self->hasTranslation[i] != 0) {
            Vec4 w;
            Vec4 pos;
            Vec4 t;

            Vec4_Default(&w);
            pos = self->offsets[i];
            SoultreeObject_DirToWorld(&t, bone, &pos);
            w = t;
            SoultreeObject_GetPositionIn(bone, NULL, &pos);
            pos.x += w.x;
            pos.y += w.y;
            pos.z += w.z;
            BuildBasis(m, &fwd.v, &up.v, &pos);
        } else {
            SoultreeObject_GetMatrixIn(bone, NULL, m);
        }
        SoultreeObject_SetLocalMatrix(self->dependants[i]->model, m);
    }
}

struct QuatK : Quat {
    QuatK(float a, float b, float c, float d) { w = a; x = b; y = c; z = d; }
};
/* a rotation matrix's quaternion: the largest of the four trial values
   gives the others (inlined) */
static inline Quat Quat_FromMatrix(const Vec4 *m)
{
    float w = 0.25f * (m[2].z + ((1.0f + m[0].x) + m[1].y));
    float x = 0.25f * (((1.0f + m[0].x) - m[1].y) - m[2].z);
    float y = 0.25f * (((1.0f - m[0].x) + m[1].y) - m[2].z);
    float z = 0.25f * (m[2].z + ((1.0f - m[0].x) - m[1].y));
    Quat r;
    QuatK t(w, x, y, z);
    float k;

    if (t.w > t.x && t.w > t.y && t.w > t.z) {
        r.w = SQRTF(w);
        k = 0.25f / r.w;
        r.x = k * (m[1].z - m[2].y);
        r.y = k * (m[2].x - m[0].z);
        r.z = k * (m[0].y - m[1].x);
    } else if (t.x > t.y && t.x > t.z) {
        r.x = SQRTF(x);
        k = 0.25f / r.x;
        r.w = k * (m[1].z - m[2].y);
        r.y = k * (m[0].y + m[1].x);
        r.z = k * (m[0].z + m[2].x);
    } else if (t.y > t.z) {
        r.y = SQRTF(y);
        k = 0.25f / r.y;
        r.w = k * (m[2].x - m[0].z);
        r.x = k * (m[0].y + m[1].x);
        r.z = k * (m[1].z + m[2].y);
    } else {
        r.z = SQRTF(z);
        k = 0.25f / r.z;
        r.w = k * (m[0].y - m[1].x);
        r.x = k * (m[0].z + m[2].x);
        r.y = k * (m[1].z + m[2].y);
    }
    return r;
}

/* 0x002b2790 (976 B) the rider's turn as a quaternion (w, x, y, z) */
void QuadzillaUIWidgetSoultreeCharacter_GetRotation(GameObject *obj, Vec4 *q)
{
    Vec4 fwd;
    Vec4 up;
    Vec4 m[4];

    Vec4_Default(&fwd);
    Vec4_Default(&up);
    QuadzillaUIWidgetSoultreeCharacter_GetAxes(((QuadzillaUIWidgetSoultreeCharacter *)obj), &fwd, &up);
    BuildBasis(m, &fwd, &up, &((QuadzillaUIWidgetSoultreeCharacter *)obj)->position);
    *(Quat *)q = Quat_FromMatrix(m);
}

/* 0x002b2b70 (24 B) the rider's forward and up */
void QuadzillaUIWidgetSoultreeCharacter_GetAxes(QuadzillaUIWidgetSoultreeCharacter *self,
                                                Vec4 *fwd, Vec4 *up)
{
    SoultreeObject_GetAxesIn(self->character->model, NULL, fwd, up);
}

/* 0x002b2b90 (416 B) the rider turned by the quaternion q (w, x, y, z) */
void QuadzillaUIWidgetSoultreeCharacter_SetRotation(GameObject *obj, const Vec4 *q)
{
    Quat qq;
    QuatMatrix r;
    Quat *p;
    float zq;
    float y;
    float x;
    float w;

    w = q->x;
    x = q->y;
    y = q->z;
    zq = q->w;
    p = &qq;
    p->w = w;
    p->x = x;
    p->y = y;
    p->z = zq;
    r = Quat_ToMatrix(&qq);
    QuadzillaUIWidgetSoultreeCharacter_SetBasis(((QuadzillaUIWidgetSoultreeCharacter *)obj), UI_VEC_ARG(V4_Row(&r.r[2])),
                                                UI_VEC_ARG(V4_Row(&r.r[1])));
}

/* ---- QuadzillaUIWidgetAmbientCharacter ---- */

/* 0x002b2d30 (172 B) waits of 2 s, then 5 .. 10 s */
QuadzillaUIWidgetAmbientCharacter *QuadzillaUIWidgetAmbientCharacter_ctor(
    QuadzillaUIWidgetAmbientCharacter *volatile self, GameObject *owner, int active)
{
    QuadzillaUIWidgetSoultreeCharacter_ctor(&self->base, owner, active);
    self->base.base.base.vptr = AMBIENT_CHAR_VTABLE;
    self->played = NULL;
    self->waitLeft = -1.0f;
    self->randomMax = 10.0f;
    self->randomMin = 5.0f;
    self->initialWait = 2.0f;
    self->lastPicked = -1;
    self->currentIndex = 0;
    strcpy(self->positionFile, "");
    self->positions = NULL;
    self->looks = NULL;
    self->ups = NULL;
    return self;
}

/* 0x002b2de0 (204 B) */
QuadzillaUIWidgetAmbientCharacter *QuadzillaUIWidgetAmbientCharacter_dtor(
    QuadzillaUIWidgetAmbientCharacter *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = AMBIENT_CHAR_VTABLE;
        if (self->played != NULL)
            Mem_FreeUntagged(self->played);
        if (self->positions != NULL && self->positions != NULL)    /* delete[] */
            Mem_FreeUntagged((u8 *)self->positions - 0x10);
        if (self->looks != NULL && self->looks != NULL)
            Mem_FreeUntagged((u8 *)self->looks - 0x10);
        if (self->ups != NULL && self->ups != NULL)
            Mem_FreeUntagged((u8 *)self->ups - 0x10);
        QuadzillaUIWidgetSoultreeCharacter_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b2eb0 (252 B) vtable slot 43: "InitialWaitTime",
   "RandomWaitMinTime", "RandomWaitMaxTime", "PositionFile"; the rider's;
   the played marks (one a motion: a rider loaded now, as the original) */
GameObject *QuadzillaUIWidgetAmbientCharacter_Insert(QuadzillaUIWidgetAmbientCharacter *self,
                                                     s32 kind, const char *mcf, void *space,
                                                     ParameterBlock *pb)
{
    ParameterBlock_GetFloat(pb, "InitialWaitTime", self->initialWait, &self->initialWait);
    ParameterBlock_GetFloat(pb, "RandomWaitMinTime", self->randomMin, &self->randomMin);
    ParameterBlock_GetFloat(pb, "RandomWaitMaxTime", self->randomMax, &self->randomMax);
    ParameterBlock_GetString(pb, "PositionFile", "NONE", self->positionFile, -1);
    QuadzillaUIWidgetSoultreeCharacter_Insert(&self->base, kind, mcf, space, pb);
    self->waitLeft = self->initialWait;
    self->played = (s32 *)Mem_Alloc(self->base.character->motionCount << 2, kFile, 3399);
    return &self->base.base.base;
}

extern int rand(void);

/* rand() scaled to [0, 1) (inlined: the call runs before the expression
   around it is loaded) */
static inline float Rand01(void)
{
    return (float)rand() * 4.656613e-10f;
}

/* 0x002b2fb0 (252 B) vtable slot 12: the wait run out, the next motion;
   one ended, a new wait (randomMin .. randomMax) */
int QuadzillaUIWidgetAmbientCharacter_Tick(QuadzillaUIWidgetAmbientCharacter *self, float dt)
{
    int fire = 0;

    if (self->waitLeft >= 0.0f) {
        self->waitLeft -= dt;
        if (self->waitLeft < 0.0f)
            fire = 1;
    }
    if (self->base.loaded != 0) {
        if (fire)
            GO_CALL(self, QCHAR_SLOT_NEXT_ANIM, void (*)(QuadzillaUIWidgetAmbientCharacter *))(
                self);
        QuadzillaUIWidgetSoultreeCharacter_Animate(&self->base, dt);
        if (self->base.character->field_10 != 0 && self->waitLeft < 0.0f)
            self->waitLeft = self->randomMin + (self->randomMax - self->randomMin) *
                                               (Rand01());
    }
    return GameObject_Tick(&self->base.base.base, dt);
}

/* a new Vec4[n] (inlined thrice) */
static inline Vec4 *Vec4_NewArray(s32 n, s32 line)
{
    return (Vec4 *)__construct_new_array(Mem_Alloc(n * 0x10 + 0x10, kFile, line), (void *)Vec4_ctor,
                                         NULL, 0x10, n);
}

/* 0x002b30b0 (896 B) vtable slot 44: the rider's; each motion's place
   ("PositionFile"'s "Motion <n>": "Position", "Look", "Up"; without one,
   the widget's), the motions not looping and stopped */
int QuadzillaUIWidgetAmbientCharacter_Load(QuadzillaUIWidgetAmbientCharacter *self)
{
    Character *c;
    Character *d;
    char section[0x40];
    void *p;
    int r;
    s32 i;
    s32 k;
    ParameterBlock *pb;

    r = QuadzillaUIWidgetSoultreeCharacter_Load(&self->base);
    if (r != 0) {
        self->waitLeft = self->initialWait;
        self->positions = Vec4_NewArray(self->base.character->motionCount, 3489);
        self->looks = Vec4_NewArray(self->base.character->motionCount, 3490);
        self->ups = Vec4_NewArray(self->base.character->motionCount, 3491);
        if (stricmp(self->positionFile, "NONE") != 0)
            {
            pb = (__typeof__(pb))Mem_New(0x440, kFile, 3496);
            if (pb != NULL)
                pb = (__typeof__(pb))ParameterBlock_ctor((ParameterBlock *)pb);
            ParameterBlock_Open(pb, self->positionFile, 0);
            for (i = 0; i < self->base.character->motionCount; i++) {
                snprintf(section, 0x40, "Motion %d", i + 1);
                if (ParameterBlock_SelectSection(pb, section)) {
                    ParameterBlock_GetVector(pb, "Position", &s_origin.x, &self->positions[i].x);
                    ParameterBlock_GetVector(pb, "Look", &s_axisZ.x, &self->looks[i].x);
                    ParameterBlock_GetVector(pb, "Up", &s_axisY.x, &self->ups[i].x);
                }
            }
            ParameterBlock_dtor(pb, 1);
        }
        else
            {
            for (i = 0; i < self->base.character->motionCount; i++) {
                self->positions[i] = self->base.position;
                self->looks[i] = self->base.look;
                self->ups[i] = self->base.up;
            }
        }
        for (i = 0; i < self->base.character->motionCount; i++) {
            c = self->base.character;
            c->motions[i].motion->looping = 0;
            Character_SetMotion(self->base.character, NULL);
            self->base.character->field_10 = 1;
            for (k = 0; k < self->base.dependantCount; k++) {
                d = self->base.dependants[k];
                d->motions[i].motion->looping = 0;
                Character_SetMotion(self->base.dependants[k], NULL);
                self->base.dependants[k]->field_10 = 1;
            }
        }
    }
    return r;
}

/* 0x002b3430 (736 B) vtable slot 46: a motion at random not played yet
   (all played: any; with over two, not the last one again while under 80%
   are left); played from its place */
void QuadzillaUIWidgetAmbientCharacter_NextAnim(QuadzillaUIWidgetAmbientCharacter *self)
{
    s32 count = self->base.character->motionCount;
    s32 left = 0;
    s32 tries;
    s32 pick;
    u8 avoid;
    s32 i;

    for (i = 0; i < self->base.character->motionCount; i++) {
        if (self->played[i] == 0)
            left++;
    }
    if (left == 0) {
        for (i = 0; i < self->base.character->motionCount; i++)
            self->played[i] = 0;
    }
    tries = 0;
    avoid = self->lastPicked != -1 && self->base.character->motionCount > 2 && (float)left / (float)self->base.character->motionCount < 0.8f;
    do {
        pick = Random_Range(0, self->base.character->motionCount - 1);     /* the clock's seed set once */
        if (!(tries < 10)) {
            for (i = 0; i < self->base.character->motionCount; i++) {
                if (self->played[i] == 0)
                    pick = i;
            }
        } else {
            if (avoid && pick == self->lastPicked)
                pick = -1;
            else if (self->played[pick] != 0)
                pick = -1;
        }
        tries++;
    } while (pick == -1);
    if (left == 1)
        self->lastPicked = pick;
    self->played[pick] = 1;
    QuadzillaUIWidgetAmbientCharacter_Play(self, pick);
}

/* 0x002b3710 (216 B) motion i (and the dependants' i) from its place */
void QuadzillaUIWidgetAmbientCharacter_Play(QuadzillaUIWidgetAmbientCharacter *self, s32 i)
{
    Character *d;
    s32 k;

    self->base.current = &self->base.character->motions[i];
    if (self->base.current != NULL) {
        Character_SetMotion(self->base.character, self->base.current);
        for (k = 0; k < self->base.dependantCount; k++) {
            d = self->base.dependants[k];
            Character_SetMotion(d, &d->motions[i]);
        }
        self->base.position = self->positions[i];
        QuadzillaUIWidgetSoultreeCharacter_SetBasis(&self->base, *(const UIVecArg *)&self->looks[i], *(const UIVecArg *)&self->ups[i]);
    }
    self->currentIndex = i;
}

/* 0x002b37f0 (308 B) back to the first motion at its place, the wait and
   the played marks reset */
void QuadzillaUIWidgetAmbientCharacter_Refresh(QuadzillaUIWidgetAmbientCharacter *self)
{
    Character *d;
    s32 i;

    Character_SetMotion(self->base.character, self->base.character->motions);
    Character_Update(self->base.character, 0.001f, 0, NULL);
    self->base.character->field_10 = 1;
    for (i = 0; i < self->base.dependantCount; i++) {
        d = self->base.dependants[i];
        Character_SetMotion(d, d->motions);
        Character_Update(self->base.dependants[i], 0.001f, 0, NULL);
        self->base.dependants[i]->field_10 = 1;
    }
    self->waitLeft = self->initialWait;
    self->base.position = self->positions[0];
    QuadzillaUIWidgetSoultreeCharacter_SetBasis(&self->base, *(const UIVecArg *)self->looks, *(const UIVecArg *)self->ups);
    for (i = 0; i < self->base.character->motionCount; i++)
        self->played[i] = 0;
}

/* ---- the movement controls ---- */

/* the pad's group on the owner's page (inlined) */
static inline UIGroup *MC_Group(UIWidgetMovementControl *self, s32 pad)
{
    return ((UIPage *)((UIManager *)self->base.owner)->page)->pads[pad]->current;
}

/* a jukebox row's marks: widget 2 lit when in the playlist, else 5
   (inlined) */
static inline void Jukebox_Marks(UIControl *c)
{
    GameObject *w;

    if (JUKEBOX_ROW_OUT(c)) {
        w = UIControl_Widget(c, 2);
        GO_CALL(w, UIWIDGET_SLOT_UNFOCUS, void (*)(GameObject *))(w);
        w = UIControl_Widget(c, 5);
        GO_CALL(w, UIWIDGET_SLOT_FOCUS, void (*)(GameObject *))(w);
    } else {
        w = UIControl_Widget(c, 2);
        GO_CALL(w, UIWIDGET_SLOT_FOCUS, void (*)(GameObject *))(w);
        w = UIControl_Widget(c, 5);
        GO_CALL(w, UIWIDGET_SLOT_UNFOCUS, void (*)(GameObject *))(w);
    }
}

/* 0x002b3930 (60 B) */
QuadzillaUIWidgetJukeboxMovementControl *QuadzillaUIWidgetJukeboxMovementControl_ctor(
    QuadzillaUIWidgetJukeboxMovementControl *self, GameObject *owner, int active)
{
    UIWidgetMovementControl_ctor(&self->base, owner, active);
    self->base.base.base.vptr = JUKEBOX_MC_VTABLE;
    self->cursor = 1;
    return self;
}

/* 0x002b3970 (96 B) */
QuadzillaUIWidgetJukeboxMovementControl *QuadzillaUIWidgetJukeboxMovementControl_dtor(
    QuadzillaUIWidgetJukeboxMovementControl *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = JUKEBOX_MC_VTABLE;
        UIWidgetMovementControl_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b39d0 (192 B) vtable slot 28: "NumberOfLines", "XPos", "YPos",
   "ListItemsHeight", "Alpha"; the control's */
UIWidgetMovementControl *QuadzillaUIWidgetJukeboxMovementControl_Init(
    QuadzillaUIWidgetJukeboxMovementControl *self, s32 kind, ParameterBlock *pb)
{
    ParameterBlock_GetInt(pb, "NumberOfLines", 0, &self->rows);
    ParameterBlock_GetInt(pb, "XPos", 0, &self->x);
    ParameterBlock_GetInt(pb, "YPos", 0, &self->y);
    ParameterBlock_GetInt(pb, "ListItemsHeight", 0, &self->rowHeight);
    ParameterBlock_GetInt(pb, "Alpha", 0xff, &self->alpha);
    return UIWidgetMovementControl_Init(&self->base, kind, pb);
}

/* 0x002b3a90 (160 B) */
void QuadzillaUIWidgetJukeboxMovementControl_MarkRow(QuadzillaUIWidgetJukeboxMovementControl *self,
                                                     UIControl *control)
{
    Jukebox_Marks(control);
}

/* 0x002b3b30 (428 B) vtable slot 43: button i - up and down the list (the
   window scrolled at its edges), or a row; the manager told */
void QuadzillaUIWidgetJukeboxMovementControl_OnButton(QuadzillaUIWidgetJukeboxMovementControl *self,
                                                      s32 i, s32 pad)
{
    UIGroup *group = (UIGroup *)MC_Group(&self->base, pad);
    UIControl *c;
    UIControl *n;
    s32 action;

    if (group == NULL)
        return;
    action = self->base.actions[i];
    switch (action) {
    case UIMC_NEXT:
        if (group->selIndex != group->controlCount) {
            UIGroup_Next(group, NULL);
            c = UIGroup_Selected(group);
            n = UIControl_PrevEnabled(c);
            QuadzillaUIWidgetJukeboxMovementControl_MarkRow(self, c);
            QuadzillaUIWidgetJukeboxMovementControl_MarkRow(self, n);
            if (self->cursor == self->rows)
                QuadzillaUIWidgetJukeboxMovementControl_ScrollDown(self, pad);
            else
                self->cursor++;
        }
        break;
    case UIMC_PREV:
        if (group->selIndex != 1) {
            UIGroup_Prev(group, NULL);
            c = UIGroup_Selected(group);
            n = UIControl_NextEnabled(c);
            QuadzillaUIWidgetJukeboxMovementControl_MarkRow(self, c);
            QuadzillaUIWidgetJukeboxMovementControl_MarkRow(self, n);
            if (self->cursor == 1)
                QuadzillaUIWidgetJukeboxMovementControl_ScrollUp(self, pad);
            else
                self->cursor--;
        }
        break;
    default:
        if (action > 0)
            UIGroup_SelectIndex(group, action);
        break;
    }
    if (action != 0)
        GO_CALL(self->base.base.owner, UIM_SLOT_ON_STATE,
                void (*)(GameObject *, s32, s32, s32, s32))(self->base.base.owner, action, 1, 0, 0);
}

/* 0x002b3ce0 (352 B) the window a row down (the top row's widgets off) */
void QuadzillaUIWidgetJukeboxMovementControl_ScrollDown(
    QuadzillaUIWidgetJukeboxMovementControl *self, s32 pad)
{
    UIGroup *group = MC_Group(&self->base, pad);
    s32 i;
    s32 row;
    UIControl *c;

    if (group->selIndex - self->rows > 0) {
        UIControl_DeactivateWidgets(UIGroup_Find(group, group->selIndex - self->rows));
        row = 0;
        for (i = group->selIndex - self->rows + 1; i <= group->selIndex; i++) {
            QuadzillaUIJukeboxControl_SetPosition(JUKEBOX_ROW(UIGroup_Find(group, i)), self->x,
                                                  self->y + self->rowHeight * row);
            row++;
        }
    }
    c = UIGroup_Selected(group);
    UIControl_Focus(c);
    Jukebox_Marks(c);
}

/* 0x002b3e40 (360 B) the window a row up (the bottom row's widgets off) */
void QuadzillaUIWidgetJukeboxMovementControl_ScrollUp(QuadzillaUIWidgetJukeboxMovementControl *self,
                                                      s32 pad)
{
    UIGroup *group = MC_Group(&self->base, pad);
    s32 i;
    s32 row;
    UIControl *c;

    if (group->selIndex + self->rows <= group->controlCount) {
        UIControl_DeactivateWidgets(UIGroup_Find(group, group->selIndex + self->rows));
        row = 0;
        for (i = group->selIndex; i <= group->selIndex + self->rows; i++) {
            QuadzillaUIJukeboxControl_SetPosition(JUKEBOX_ROW(UIGroup_Find(group, i)), self->x,
                                                  self->y + self->rowHeight * row);
            row++;
        }
    }
    c = UIGroup_Selected(group);
    UIControl_Focus(c);
    Jukebox_Marks(c);
}

/* 0x002b3fb0 (56 B) */
QuadzillaUIWidgetGameListMovementControl *QuadzillaUIWidgetGameListMovementControl_ctor(
    QuadzillaUIWidgetGameListMovementControl *self, GameObject *owner, int active)
{
    QuadzillaUIWidgetJukeboxMovementControl_ctor(&self->base, owner, active);
    self->base.base.base.base.vptr = GAMELIST_MC_VTABLE;
    self->locked = 0;
    return self;
}

/* 0x002b3ff0 (96 B) */
QuadzillaUIWidgetGameListMovementControl *QuadzillaUIWidgetGameListMovementControl_dtor(
    QuadzillaUIWidgetGameListMovementControl *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.base.vptr = GAMELIST_MC_VTABLE;
        QuadzillaUIWidgetJukeboxMovementControl_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b4050 (8 B) no marks */
void QuadzillaUIWidgetGameListMovementControl_MarkRow(
    QuadzillaUIWidgetGameListMovementControl *self, UIControl *control)
{
}

/* 0x002b4060 (568 B) vtable slot 43: as the jukebox's; online (a lobby)
   the list's ends ask the server for the previous or the next 50 */
void QuadzillaUIWidgetGameListMovementControl_OnButton(
    QuadzillaUIWidgetGameListMovementControl *self, s32 i, s32 pad)
{
    UIGroup *group = (UIGroup *)MC_Group(&self->base.base, pad);
    UIControl *c;
    UIControl *n;
    s32 action;

    if (group == NULL)
        return;
    action = self->base.base.actions[i];
    switch (action) {
    case UIMC_NEXT:
        if (group->selIndex < group->controlCount) {
            UIGroup_Next(group, NULL);
            c = UIGroup_Selected(group);
            n = UIControl_PrevEnabled(c);
            QuadzillaUIWidgetGameListMovementControl_MarkRow(self, c);
            QuadzillaUIWidgetGameListMovementControl_MarkRow(self, n);
            if (self->base.cursor == self->base.rows)
                QuadzillaUIWidgetGameListMovementControl_ScrollDown(self, pad);
            else
                self->base.cursor++;
        } else if (GAME()->settings->network && NET_MODE() == 1 && group->selIndex == 0x32) {
            MediusNetworkConnection_NextPage(g_mediusConnection);
        }
        break;
    case UIMC_PREV:
        if (group->selIndex > 1) {
            UIGroup_Prev(group, NULL);
            c = UIGroup_Selected(group);
            n = UIControl_NextEnabled(c);
            QuadzillaUIWidgetGameListMovementControl_MarkRow(self, c);
            QuadzillaUIWidgetGameListMovementControl_MarkRow(self, n);
            if (self->base.cursor == 1)
                QuadzillaUIWidgetGameListMovementControl_ScrollUp(self, pad);
            else
                self->base.cursor--;
        } else if (GAME()->settings->network && NET_MODE() == 1 && group->selIndex == 1) {
            MediusNetworkConnection_PrevPage(g_mediusConnection);
        }
        break;
    default:
        if (action > 0)
            UIGroup_SelectIndex(group, action);
        break;
    }
    if (action != 0)
        GO_CALL(self->base.base.base.owner, UIM_SLOT_ON_STATE,
                void (*)(GameObject *, s32, s32, s32, s32))(self->base.base.base.owner, action, 1,
                                                            0, 0);
}

/* 0x002b42a0 (228 B) the window a row down (an empty list: nothing) */
void QuadzillaUIWidgetGameListMovementControl_ScrollDown(
    QuadzillaUIWidgetGameListMovementControl *self, s32 pad)
{
    UIGroup *group = MC_Group(&self->base.base, pad);
    s32 i;
    s32 row;

    if (group->controlCount == 0)
        return;
    if (group->selIndex - self->base.rows > 0) {
        UIControl_DeactivateWidgets(UIGroup_Find(group, group->selIndex - self->base.rows));
        row = 0;
        for (i = group->selIndex - self->base.rows + 1; i <= group->selIndex; i++) {
            QuadzillaUIJukeboxControl_SetPosition(JUKEBOX_ROW(UIGroup_Find(group, i)), self->base.x,
                                                  self->base.y + self->base.rowHeight * row);
            row++;
        }
    }
    UIControl_Focus(UIGroup_Selected(group));
}

/* 0x002b4390 (236 B) the window a row up */
void QuadzillaUIWidgetGameListMovementControl_ScrollUp(
    QuadzillaUIWidgetGameListMovementControl *self, s32 pad)
{
    UIGroup *group = MC_Group(&self->base.base, pad);
    s32 i;
    s32 row;

    if (group->controlCount == 0)
        return;
    if (group->selIndex + self->base.rows <= group->controlCount) {
        UIControl_DeactivateWidgets(UIGroup_Find(group, group->selIndex + self->base.rows));
        row = 0;
        for (i = group->selIndex; i <= group->selIndex + self->base.rows; i++) {
            QuadzillaUIJukeboxControl_SetPosition(JUKEBOX_ROW(UIGroup_Find(group, i)), self->base.x,
                                                  self->base.y + self->base.rowHeight * row);
            row++;
        }
    }
    UIControl_Focus(UIGroup_Selected(group));
}

/* 0x002b4480 (40 B) vtable slot 35: the control's unless locked */
void QuadzillaUIWidgetGameListMovementControl_OnKey(QuadzillaUIWidgetGameListMovementControl *self,
                                                    struct ControlEvent *ev, s32 a2, s32 pad,
                                                    s32 key)
{
    if (self->locked == 0)
        UIWidgetMovementControl_OnKey(&self->base.base, ev, a2, pad, key);
}

/* ---- ContainerQueue.h (the TU's copies, for pointers) ---- */

/* 0x002b44b0 (20 B) */
ContainerQueue *ContainerQueue_Ptr_ctor(ContainerQueue *self)
{
    self->head = NULL;
    self->tail = NULL;
    self->count = 0;
    return self;
}

/* 0x002b44d0 (64 B) */
void ContainerQueue_Ptr_Clear(ContainerQueue *self)
{
    while (self->count != 0)
        ContainerQueue_Ptr_Pop(self);
}

/* 0x002b4510 (104 B) the tail's item taken off */
void *ContainerQueue_Ptr_PopTail(ContainerQueue *self)
{
    QueueNode *n = self->tail;
    void *item = (void *)n->value;

    if (n->prev != NULL)
        self->tail = n->prev;
    self->tail->next = NULL;
    if (n != NULL && n != NULL)
        Mem_Delete(n);
    self->count--;
    return item;
}

/* 0x002b4580 (104 B) the head's item taken off */
void *ContainerQueue_Ptr_Pop(ContainerQueue *self)
{
    QueueNode *n = self->head;
    void *item = (void *)n->value;

    if (n->next != NULL)
        self->head = n->next;
    self->head->prev = NULL;
    if (n != NULL && n != NULL)
        Mem_Delete(n);
    self->count--;
    return item;
}

/* 0x002b45f0 (140 B) item put at the head */
void ContainerQueue_Ptr_PushHead(ContainerQueue *self, void *item)
{
    QueueNode *n = (QueueNode *)Mem_New(0xc, "ContainerQueue.h", 73);

    if (n != NULL) {
        n->value = (s32)item;
        n->prev = NULL;
        n->next = NULL;
    }
    if (self->count == 0) {
        self->head = n;
        self->tail = n;
    } else {
        self->head->prev = n;
        n->next = self->head;
        self->head = n;
    }
    self->count++;
}

/* 0x002b4680 (140 B) item put at the tail */
void ContainerQueue_Ptr_Push(ContainerQueue *self, void *item)
{
    QueueNode *n = (QueueNode *)Mem_New(0xc, "ContainerQueue.h", 57);

    if (n != NULL) {
        n->value = (s32)item;
        n->prev = NULL;
        n->next = NULL;
    }
    if (self->count == 0) {
        self->head = n;
        self->tail = n;
    } else {
        self->tail->next = n;
        n->prev = self->tail;
        self->tail = n;
    }
    self->count++;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00437370 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00437388 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00437398 */
static const void *UIWidget_typeinfo_bases[] = {             /* 0x004373b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIWidget_typeinfo[2] = { "UIWidget", UIWidget_typeinfo_bases };            /* 0x004373c8 */
static const void *UIWidgetMovementControl_typeinfo_bases[] = { /* 0x004373f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetMovementControl_typeinfo[2] = { "UIWidgetMovementControl", UIWidgetMovementControl_typeinfo_bases }; /* 0x00437410 */
static const void *QuadzillaUIWidgetJukeboxMovementControl_typeinfo_bases[] = { /* 0x00437450 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, (void *)UIWidgetMovementControl_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetJukeboxMovementControl_typeinfo[2] = { "QuadzillaUIWidgetJukeboxMovementControl", QuadzillaUIWidgetJukeboxMovementControl_typeinfo_bases }; /* 0x00437478 */
static const void *QuadzillaUIWidgetGameListMovementControl_typeinfo_bases[] = { /* 0x00437480 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, (void *)UIWidgetMovementControl_typeinfo, 0, (void *)QuadzillaUIWidgetJukeboxMovementControl_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetGameListMovementControl_typeinfo[2] = { "QuadzillaUIWidgetGameListMovementControl", QuadzillaUIWidgetGameListMovementControl_typeinfo_bases }; /* 0x004374b0 */
static const void *QuadzillaUIWidgetSoultreeCharacter_typeinfo_bases[] = { /* 0x00437520 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetSoultreeCharacter_typeinfo[2] = { "QuadzillaUIWidgetSoultreeCharacter", QuadzillaUIWidgetSoultreeCharacter_typeinfo_bases }; /* 0x00437540 */
static const void *QuadzillaUIWidgetAmbientCharacter_typeinfo_bases[] = { /* 0x00437550 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, (void *)QuadzillaUIWidgetSoultreeCharacter_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetAmbientCharacter_typeinfo[2] = { "QuadzillaUIWidgetAmbientCharacter", QuadzillaUIWidgetAmbientCharacter_typeinfo_bases }; /* 0x00437578 */
static const void *QuadzillaUIWidgetScrollText_typeinfo_bases[] = { /* 0x004375a0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetScrollText_typeinfo[2] = { "QuadzillaUIWidgetScrollText", QuadzillaUIWidgetScrollText_typeinfo_bases }; /* 0x004375c0 */
static const void *UIWidgetIcon_typeinfo_bases[] = {         /* 0x004375e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetIcon_typeinfo[2] = { "UIWidgetIcon", UIWidgetIcon_typeinfo_bases };        /* 0x00437600 */
static const void *QuadzillaUIWidgetSliderIcon_typeinfo_bases[] = { /* 0x00437630 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, (void *)UIWidgetIcon_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetSliderIcon_typeinfo[2] = { "QuadzillaUIWidgetSliderIcon", QuadzillaUIWidgetSliderIcon_typeinfo_bases }; /* 0x00437658 */
static const void *QuadzillaWidgetHighlightIcon_typeinfo_bases[] = { /* 0x00437680 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *QuadzillaWidgetHighlightIcon_typeinfo[2] = { "QuadzillaWidgetHighlightIcon", QuadzillaWidgetHighlightIcon_typeinfo_bases }; /* 0x004376a0 */
static const void *QuadzillaUIWidgetAnimatedIcon_typeinfo_bases[] = { /* 0x004376d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, (void *)UIWidgetIcon_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIWidgetAnimatedIcon_typeinfo[2] = { "QuadzillaUIWidgetAnimatedIcon", QuadzillaUIWidgetAnimatedIcon_typeinfo_bases }; /* 0x004376f8 */
static const void *QuadzillaWidgetText_typeinfo_bases[] = {  /* 0x00437720 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *QuadzillaWidgetText_typeinfo[2] = { "QuadzillaWidgetText", QuadzillaWidgetText_typeinfo_bases }; /* 0x00437740 */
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
void *QuadzillaUIWidgetGameListMovementControl_vtable[] = { /* 0x0045d230 */
    (void *)QuadzillaUIWidgetGameListMovementControl_typeinfo, 0,
    (void *)QuadzillaUIWidgetGameListMovementControl_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)QuadzillaUIWidgetJukeboxMovementControl_Init, (void *)UIWidget_SetOwner,
    (void *)UIWidgetMovementControl_Focus, (void *)UIWidgetMovementControl_Unfocus, (void *)UIWidget_Enable,
    (void *)UIWidget_Disable, (void *)UIWidget_Press, (void *)QuadzillaUIWidgetGameListMovementControl_OnKey,
    (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition,
    (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha, (void *)UIWidget_Shutdown,
    (void *)QuadzillaUIWidgetGameListMovementControl_OnButton,
};
void *QuadzillaUIWidgetJukeboxMovementControl_vtable[] = { /* 0x0045d2f0 */
    (void *)QuadzillaUIWidgetJukeboxMovementControl_typeinfo, 0,
    (void *)QuadzillaUIWidgetJukeboxMovementControl_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)QuadzillaUIWidgetJukeboxMovementControl_Init, (void *)UIWidget_SetOwner,
    (void *)UIWidgetMovementControl_Focus, (void *)UIWidgetMovementControl_Unfocus, (void *)UIWidget_Enable,
    (void *)UIWidget_Disable, (void *)UIWidget_Press, (void *)UIWidgetMovementControl_OnKey,
    (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition,
    (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha, (void *)UIWidget_Shutdown,
    (void *)QuadzillaUIWidgetJukeboxMovementControl_OnButton,
};
void *QuadzillaUIWidgetAmbientCharacter_vtable[] = { /* 0x0045d3b0 */
    (void *)QuadzillaUIWidgetAmbientCharacter_typeinfo, 0, (void *)QuadzillaUIWidgetAmbientCharacter_dtor,
    (void *)BaseObject_AddRef, (void *)QuadzillaUIWidgetSoultreeCharacter_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)QuadzillaUIWidgetAmbientCharacter_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)QuadzillaUIWidgetSoultreeCharacter_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault, (void *)UIWidget_Init,
    (void *)UIWidget_SetOwner, (void *)QuadzillaUIWidgetSoultreeCharacter_Focus,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Press, (void *)UIWidget_OnKey,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38,
    (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown, (void *)QuadzillaUIWidgetAmbientCharacter_Insert,
    (void *)QuadzillaUIWidgetAmbientCharacter_Load, (void *)QuadzillaUIWidgetSoultreeCharacter_PlayOutro,
    (void *)QuadzillaUIWidgetAmbientCharacter_NextAnim,
};
void *QuadzillaUIWidgetSoultreeCharacter_vtable[] = { /* 0x0045d480 */
    (void *)QuadzillaUIWidgetSoultreeCharacter_typeinfo, 0, (void *)QuadzillaUIWidgetSoultreeCharacter_dtor,
    (void *)BaseObject_AddRef, (void *)QuadzillaUIWidgetSoultreeCharacter_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)UIWidget_InitDefault, (void *)UIWidget_Init, (void *)UIWidget_SetOwner,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Focus, (void *)QuadzillaUIWidgetSoultreeCharacter_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)QuadzillaUIWidgetSoultreeCharacter_Press,
    (void *)UIWidget_OnKey, (void *)QuadzillaUIWidgetSoultreeCharacter_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown, (void *)QuadzillaUIWidgetSoultreeCharacter_Insert,
    (void *)QuadzillaUIWidgetSoultreeCharacter_Load, (void *)QuadzillaUIWidgetSoultreeCharacter_PlayOutro,
    (void *)QuadzillaUIWidgetSoultreeCharacter_NextAnim,
};
void *QuadzillaUIWidgetScrollText_vtable[] = { /* 0x0045d550 */
    (void *)QuadzillaUIWidgetScrollText_typeinfo, 0, (void *)QuadzillaUIWidgetScrollText_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaUIWidgetScrollText_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)QuadzillaUIWidgetScrollText_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaUIWidgetScrollText_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaUIWidgetScrollText_InitDefault,
    (void *)QuadzillaUIWidgetScrollText_Init, (void *)UIWidget_SetOwner, (void *)UIWidget_Focus,
    (void *)UIWidget_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidget_Press,
    (void *)UIWidget_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38,
    (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *QuadzillaUIWidgetSliderIcon_vtable[] = { /* 0x0045d610 */
    (void *)QuadzillaUIWidgetSliderIcon_typeinfo, 0, (void *)QuadzillaUIWidgetSliderIcon_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaUIWidgetSliderIcon_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)QuadzillaUIWidgetSliderIcon_RenderPre3D, (void *)UIWidgetIcon_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaUIWidgetSliderIcon_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaUIWidgetSliderIcon_InitDefault,
    (void *)QuadzillaUIWidgetSliderIcon_Init, (void *)UIWidget_SetOwner, (void *)UIWidgetIcon_Focus,
    (void *)UIWidgetIcon_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidget_Press,
    (void *)QuadzillaUIWidgetSliderIcon_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidgetIcon_GetPosition, (void *)UIWidgetIcon_MoveTo,
    (void *)UIWidgetIcon_SetAlpha, (void *)UIWidget_Shutdown,
};
void *QuadzillaUIWidgetAnimatedIcon_vtable[] = { /* 0x0045d6d0 */
    (void *)QuadzillaUIWidgetAnimatedIcon_typeinfo, 0, (void *)QuadzillaUIWidgetAnimatedIcon_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaUIWidgetAnimatedIcon_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaUIWidgetAnimatedIcon_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)QuadzillaUIWidgetAnimatedIcon_InitDefault, (void *)QuadzillaUIWidgetAnimatedIcon_Init,
    (void *)UIWidget_SetOwner, (void *)QuadzillaUIWidgetAnimatedIcon_Focus,
    (void *)QuadzillaUIWidgetAnimatedIcon_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable,
    (void *)UIWidget_Press, (void *)UIWidget_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidgetIcon_GetPosition, (void *)UIWidgetIcon_MoveTo,
    (void *)UIWidgetIcon_SetAlpha, (void *)UIWidget_Shutdown,
};
void *QuadzillaWidgetHighlightIcon_vtable[] = { /* 0x0045d790 */
    (void *)QuadzillaWidgetHighlightIcon_typeinfo, 0, (void *)QuadzillaWidgetHighlightIcon_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaWidgetHighlightIcon_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)QuadzillaWidgetHighlightIcon_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)QuadzillaWidgetHighlightIcon_Init, (void *)UIWidget_SetOwner,
    (void *)QuadzillaWidgetHighlightIcon_Focus, (void *)QuadzillaWidgetHighlightIcon_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidget_Press,
    (void *)QuadzillaWidgetHighlightIcon_OnKey, (void *)QuadzillaWidgetHighlightIcon_Ready,
    (void *)UIWidget_Slot37, (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo,
    (void *)UIWidget_SetAlpha, (void *)UIWidget_Shutdown,
};
void *QuadzillaWidgetText_vtable[] = {        /* 0x0045d850 */
    (void *)QuadzillaWidgetText_typeinfo, 0, (void *)QuadzillaWidgetText_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaWidgetText_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault, (void *)QuadzillaWidgetText_Init,
    (void *)UIWidget_SetOwner, (void *)QuadzillaWidgetText_Focus, (void *)QuadzillaWidgetText_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)QuadzillaWidgetText_Press,
    (void *)UIWidget_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38,
    (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)QuadzillaWidgetText_Shutdown,
};
