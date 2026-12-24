/* QuadzillaOverlays.cpp - curated reconstruction of TU
 * "QuadzillaOverlays.cpp" (0x2e02e0-0x2ebc3f, its name at 0x43adf0): the
 * race's overlays (curated/quadzilla_overlays.h) - QuadzillaOverlay, the
 * pictures and value texts of an "OverlayObject-<n>" section drawn at a
 * place, and its kinds: the display overlays that fade, the speedometer
 * with the preload meter, the info text (each player's queue of
 * messages), ...
 * QuadzillaUIText.cpp ends before it; QuadzillaOverlayManager.cpp
 * follows at 0x2ebc40.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/quadzilla_overlays.h"
#include "curated/v4.h"                 /* V4: the vector class */
#include "curated/vec4_make.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_overlay_manager.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/ingame_menus.h"       /* MenuItem, MENUITEM_SLOT_REFRESH */
#include "curated/text_overlay.h"       /* ScreenText, ScreenObject, STEXT_SLOT_* */
#include "curated/screen_text_font.h"   /* ScreenTextFont, ScreenTextFontManager_* */
#include "curated/parameter_block.h"    /* ParameterBlock_* */
#include "curated/search_node.h"        /* Vec2 */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_audio.h"          /* PSXSound, SOUND_SLOT_* */
#include "curated/race_status.h"        /* RaceRecord, RaceStatus_Find, RECF_* */
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers */
#include "curated/quadzilla_rider.h"    /* QuadzillaRider (its trick) */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_materialTable */
#include "curated/v4.h"

extern "C" int   stricmp(const char *a, const char *b);                             /* FUN_0036f6b0 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern char *strpbrk(const char *s, const char *set);                           /* FUN_00370320 */
extern char *strlwr(char *s);                                                   /* 0x0036fcd0 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                      /* 0x0036fd20 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */
extern float PolyCos(float x);                                                  /* 0x001ab0e0 */
extern float PolySin(float x);                                                  /* 0x001ab180 */
extern void  PolySinCos(float x, float *s, float *c);                           /* 0x001ab3c0 */
extern float FastAcos(float x);                                                 /* 0x001ab6b0 */
extern float FastSin(float x);                                                  /* 0x001aafe0 */
extern float FastCos(float x);                                                  /* 0x001ab060 */
extern float fabsf(float x);                                                    /* abs.s */
extern void  SoultreeObject_Invalidate(SoultreeObject *self);                  /* 0x00164b30 */
extern int   PSXRenderableObject_Render3D(void *self);                          /* 0x001b2390 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_GetTreeBounds(SoultreeNode *self, Vec4 *center, Vec4 *half); /* 0x00167a00 */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, const Vec4 *p);  /* 0x001657c0 */
extern void  SoultreeObject_SetOrientation(SoultreeNode *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern int   RetrieveTweak_Run(struct RetrieveTweak *self);                    /* 0x0020e780 */
/* a list of pointers (QuadzillaVehicle.cpp's template, emitted there) */
extern int   PtrList_Remove(struct PtrList *list, void *item);                  /* 0x001eb930 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern s32   g_resPackMounted;                  /* 0x004a97c8 a .res pack streams */
extern PSXSound *PSXSound_ctor(PSXSound *self, PSXSoundInterface *audio, PSXSoundGroup *group,
                               int active);                                     /* 0x0014dfd0 */
/* the profile's (QuadzillaUIProfile.cpp; not yet curated) */

static const char kFile[] = "QuadzillaOverlays.cpp";
static const char kListFile[] = "ContainerList.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define STEXT_DO(t, slot, T)    VIRTUAL_CALL(((ScreenText *)(t)), vptr, (slot), T)
#define ITEM_REFRESH(m)         VIRTUAL_CALL((m), vptr, MENUITEM_SLOT_REFRESH, void (*)(MenuItem *, s32 *))( \
                                    m, NULL)
#define RENDERER_SYNC() \
    (VIRTUAL_CALL_AT(0x50, 0x24, void (*)(void *, int))(g_renderer, 0))
/* a texture's colour from a "r g b" triple */
#define RGB(c)                  ((s32)(c)[2] | (s32)(c)[0] << 16 | 0xff000000u | (s32)(c)[1] << 8)

/* the manager's (an overlay keeps it as a GameObject) */
#define OVM(m)                  ((QuadzillaOverlayManager *)(m))
#define OVM_TEXTS(m)            (OVM(m)->texts)                 /* the fonts' texts by name */
#define OVM_COUNTER(m, p)       (((struct PSXSound **)((u8 *)OVM(m) + 0x150))[p])           /* a player's "counterl.vag" */
#define OVM_STOP_SOUND(m)       (OVM(m)->stopSound)             /* "stop.vag" */
#define OVM_BEEP(m)             (OVM(m)->beep)                  /* "beep01.vag" */
#define OVM_GO(m)               (OVM(m)->go)                    /* "go.vag" */
#define OVM_SHOWN(m)            ((struct PtrList *)&OVM(m)->hidden) /* (a network game's) */
/* the overlays of a group (from 0), and their count */
#define OVM_GROUP(m, k)         (OVM(m)->groups[k])
#define OVM_GROUP_SIZE(m, k)    (OVM(m)->set->sizes[k])
#define OVM_COMBO(m, p)         (((struct MenuItem **)((u8 *)OVM(m) + 0x184))[p])         /* a player's combo text */
/* a sound's slots */
#define SOUND_CALL(s, slot, T)  VIRTUAL_CALL(((GameObject *)(s)), vptr, (slot), T)
#define SOUND_SLOT_LOAD         0x18    /* 4 (name, flags, 1, 0, 0) */
#define SOUND_SLOT_SET_LEVEL    0x2c    /* 9 (s32 percent) */
#define SOUND_LOAD(s, n, f)     SOUND_CALL(s, SOUND_SLOT_LOAD, int (*)(PSXSound *, const char *, s32, \
                                    s32, s32, s32))(s, n, f, 1, 0, 0)
#define SOUND_DELETE(s)         SOUND_CALL(s, GO_SLOT_DTOR, void (*)(PSXSound *, short))(s, 1)
#define SOUND_SET_VOLUME(s, v)  SOUND_CALL(s, SOUND_SLOT_SET_LEVEL, void (*)(PSXSound *, s32))(s, v)
#define SOUND_PLAY(s)           SOUND_CALL(s, SOUND_SLOT_PLAY, void (*)(PSXSound *, s32))(s, 0)
#define SOUND_STOP(s)           SOUND_CALL(s, SOUND_SLOT_STOP, void (*)(PSXSound *, s32))(s, 0)
/* an objective event's (QuadzillaObjectives.cpp, not yet curated): +0x1cc's +0x30 */
#define EVENT_OBJECTIVE_DONE(e) (*(s32 *)((u8 *)*(void **)((u8 *)(e) + 0x1cc) + 0x30))
/* a geometry's material swapped (vtable slot 3, PSXSurfaceGeometry_ReplaceMaterial) */
#define GEOM_REPLACE_MATERIAL(g, id) \
    VIRTUAL_CALL((g), vptr, 0x14, s32 (*)(PSXSurfaceGeometry *, s32, s32))(g, (g)->materialId, id)
#define STEXT_SLOT_25           0x6c    /* (empty in the engine's) */
#define NT_ADD(t, name, o)      VIRTUAL_CALL((t), vtbl, 0x24, void (*)(NamedTable *, const char *, void *))( \
                                    t, name, o)

/* the vector header (static initializer 0x00450170) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9510 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a9520 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a9530 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a9540 */

/* the VU0 vector helpers (inlined) */
/* a Vec4 member's default, (0, 0, 0, 1) from vf0 */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline float Dot3(const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    float r_;

    VU0_DOT3_TO(r_, a, b);
    return r_;
#else
    return a->x * b->x + a->y * b->y + a->z * b->z;
#endif
}

/* xyz scaled to unit length (vrsqrt) */
static inline void Normalize3(Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(v, v);
#else
    float k = 1.0f / SQRTF(Dot3(v, v));

    v->x = v->x * k;
    v->y = v->y * k;
    v->z = v->z * k;
#endif
}

/* a x b, w 0 (vopmula/vopmsub) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
    out->w = 0.0f;
#endif
}

/* the texture drawn at LOD 10 (inlined) */
static inline void Overlay_ClampLod(PSXTexMap *tex)
{
    if (10.0f > tex->lodMin)
        tex->lodMin = 10.0f;
    if (10.0f < tex->lodMax || tex->lodMax > tex->lodMin)
        tex->lodMax = 10.0f;
}

/* 0x002e02e0 (40 B) */
OverlayParts *OverlayParts_ctor(OverlayParts *self)
{
    self->pictures = NULL;
    self->texts = NULL;
    self->pictureCount = 0;
    self->textCount = 0;
    self->pictureShown = NULL;
    self->textShown = NULL;
    self->live = NULL;
    self->liveCount = 0;
    return self;
}

/* 0x002e0310 (368 B) the pictures and texts deleted, the lists freed */
OverlayParts *OverlayParts_dtor(OverlayParts *self, short flag)
{
    s32 i;

    if (self != NULL) {
        for (i = 0; i < self->pictureCount; i++) {
            if (self->pictures[i] != NULL)
                OverlayPicture_dtor(self->pictures[i], 1);
        }
        for (i = 0; i < self->textCount; i++) {
            if (self->texts[i] != NULL)
                MenuValueText_dtor(self->texts[i], 1);
        }
        if (self->pictureCount != 0) {
            if (self->pictures != NULL)
                Mem_Free(self->pictures, kFile, 1443);
            if (self->pictureShown != NULL)
                Mem_Free(self->pictureShown, kFile, 1444);
        }
        if (self->textCount != 0) {
            if (self->texts != NULL)
                Mem_Free(self->texts, kFile, 1448);
            if (self->textShown != NULL)
                Mem_Free(self->textShown, kFile, 1449);
            if (self->live != NULL)
                Mem_Free(self->live, kFile, 1450);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e0480 (120 B) drawn; no parts yet */
QuadzillaOverlay *QuadzillaOverlay_ctor(QuadzillaOverlay *self, GameObject *manager, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = QuadzillaOverlay_vtable;
    self->x = 0;
    self->y = 0;
    self->player = -1;
    self->manager = manager;
    self->kind = -1;
    self->index = -1;
    BIT_OF(self->flags, 0, 0) = 1;
    return self;
}

/* 0x002e0500 (124 B) */
QuadzillaOverlay *QuadzillaOverlay_dtor(QuadzillaOverlay *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = QuadzillaOverlay_vtable;
        if (self->parts != NULL)
            OverlayParts_dtor(self->parts, 1);
        self->parts = NULL;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e0580 (312 B) empty parts lists for pictures and texts (filled by
   the caller) */
QuadzillaOverlay *QuadzillaOverlay_Create(QuadzillaOverlay *self, s32 pictures, s32 texts,
                                          s32 player)
{
    void *p;

    self->player = player;
    p = Mem_New(0x20, kFile, 1479);
    if (p != NULL)
        p = (__typeof__(p))OverlayParts_ctor((OverlayParts *)p);
    self->parts = (__typeof__(self->parts))p;
    self->parts->pictureCount = pictures;
    self->parts->textCount = texts;
    if (self->parts->pictureCount != 0) {
        self->parts->pictures = (OverlayPicture **)Mem_Calloc(self->parts->pictureCount, 4, kFile,
                                                              1485);
        self->parts->pictureShown = (s32 *)Mem_Calloc(self->parts->pictureCount, 4, kFile, 1486);
    }
    if (self->parts->textCount != 0) {
        self->parts->texts = (MenuItem **)Mem_Calloc(self->parts->textCount, 4, kFile, 1490);
        self->parts->textShown = (s32 *)Mem_Calloc(self->parts->textCount, 4, kFile, 1491);
        self->parts->live = (MenuItem **)Mem_Calloc(self->parts->textCount, 4, kFile, 1492);
    }
    return self;
}

/* 0x002e06c0 (164 B) section's "OverlayObject" (n) read from
   "OverlayObject-<n>"; NULL without the section */
QuadzillaOverlay *QuadzillaOverlay_Load(QuadzillaOverlay *self, ParameterBlock *pb,
                                        const char *section, s32 player)
{
    char name[0x10c];
    s32 n;

    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    ParameterBlock_GetInt(pb, "OverlayObject", 0, &n);
    snprintf(name, 0x104, "OverlayObject-%d", n);
    self->index = n - 1;
    self->player = player;
    QuadzillaOverlay_Read(self, pb, name);
    return self;
}

/* the texture rectangle (u0, u1, v0, v1), in texels (inlined) */
static inline void ScreenObject_SetRect(ScreenObject *o, float u0, float u1, float v0, float v1)
{
    o->rect[0] = u0;
    o->rect[1] = u1;
    o->rect[2] = v0;
    o->rect[3] = v1;
    BIT_OF(o->flags40, 0, 0) = 1;
}

/* 0x002e0770 (3264 B) the section's pictures ("NumIcons": "Icon<n>"'s
   texture, UVs, offset, pivot, depth, colour, alpha, angle, scale, height,
   width) and texts ("NumText": "Text<n>"'s font (its text made once in
   the manager's table), length, offset, justification, scale, colour,
   alpha, angle, pivot, depth), all shown */
void QuadzillaOverlay_Read(QuadzillaOverlay *self, ParameterBlock *pb, const char *section)
{
    float f[4];
    char key[0x110];
    char name[0x10c];
    char just[4];
    s32 v;
    float g;
    void *p;
    s32 i;

    p = Mem_New(0x20, kFile, 1533);
    if (p != NULL)
        p = (__typeof__(p))OverlayParts_ctor((OverlayParts *)p);
    self->parts = (__typeof__(self->parts))p;
    ParameterBlock_SelectSection(pb, section);
    ParameterBlock_GetInt(pb, "NumIcons", 0, &self->parts->pictureCount);
    ParameterBlock_GetInt(pb, "NumText", 0, &self->parts->textCount);
    if (self->parts->pictureCount != 0) {
        self->parts->pictures = (OverlayPicture **)Mem_Calloc(self->parts->pictureCount, 4, kFile,
                                                              1542);
        self->parts->pictureShown = (s32 *)Mem_Calloc(self->parts->pictureCount, 4, kFile, 1543);
    }
    for (i = 0; i < self->parts->pictureCount; i++) {
        ScreenObject *obj;

        snprintf(key, 0x104, "Icon%dTexture", i + 1);
        ParameterBlock_GetString(pb, key, "", name, 0x104);
        p = Mem_New(0x1c, kFile, 1551);
        if (p != NULL)
            p = (__typeof__(p))OverlayPicture_ctor((OverlayPicture *)p);
        self->parts->pictures[i] = (__typeof__(self->parts->pictures[i]))p;
        obj = (__typeof__(obj))Mem_New(0x4c, kFile, 1552);
        if (obj != NULL)
            obj = (__typeof__(obj))ScreenObject_ctor((ScreenObject *)obj);
        self->parts->pictures[i]->object = ScreenObject_Setup(obj, name, 0.0f, 0.0f, 0);
        QuadzillaOverlayManager_UseTexture(self->manager, name);
        snprintf(key, 0x104, "Icon%dUVs", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 4)) {
            self->parts->pictures[i]->object->w = f[1] - f[0];
            self->parts->pictures[i]->object->h = f[3] - f[2];
            ScreenObject_SetRect(self->parts->pictures[i]->object, f[0], f[1], f[2], f[3]);
        }
        snprintf(key, 0x104, "Icon%dOffset", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 2)) {
            self->parts->pictures[i]->offsetX = f[0];
            self->parts->pictures[i]->offsetY = f[1];
        }
        snprintf(key, 0x104, "Icon%dPivot", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 2)) {
            self->parts->pictures[i]->pivotX = f[0];
            self->parts->pictures[i]->pivotY = f[1];
        }
        snprintf(key, 0x104, "Icon%dDepth", i + 1);
        ParameterBlock_GetFloat(pb, key, 1.0f, &g);
        self->parts->pictures[i]->object->depth = g;
        snprintf(key, 0x104, "Icon%dColor", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 3))
            self->parts->pictures[i]->object->field_14 = (s32)f[2] | (((s32)f[0] << 16 | 0xff000000u) | (s32)f[1] << 8);
        snprintf(key, 0x104, "Icon%dAlpha", i + 1);
        ParameterBlock_GetInt(pb, key, 0xff, &v);
        self->parts->pictures[i]->object->alpha = (s16)v;
        self->parts->pictures[i]->alpha = v;
        snprintf(key, 0x104, "Icon%dAngle", i + 1);
        ParameterBlock_GetFloat(pb, key, 0.0f, &g);
        self->parts->pictures[i]->object->angle = g;
        snprintf(key, 0x104, "Icon%dScale", i + 1);
        ParameterBlock_GetFloat(pb, key, 1.0f, &g);
        self->parts->pictures[i]->object->field_2c = g;
        snprintf(key, 0x104, "Icon%dHeight", i + 1);
        ParameterBlock_GetInt(pb, key, -1, &v);
        if (v >= 0)
            self->parts->pictures[i]->object->h = (float)v;
        snprintf(key, 0x104, "Icon%dWidth", i + 1);
        ParameterBlock_GetInt(pb, key, -1, &v);
        if (v >= 0)
            self->parts->pictures[i]->object->w = (float)v;
    }

    if (self->parts->textCount != 0) {
        self->parts->texts = (MenuItem **)Mem_Calloc(self->parts->textCount, 4, kFile, 1618);
        self->parts->textShown = (s32 *)Mem_Calloc(self->parts->textCount, 4, kFile, 1619);
        self->parts->live = (MenuItem **)Mem_Calloc(self->parts->textCount, 4, kFile, 1620);
    }
    for (i = 0; i < self->parts->textCount; i++) {
        s32 length;
        struct ScreenTextFont *font;
        FontNode *node;
        ScreenText *t;

        snprintf(key, 0x104, "Text%dFont", i + 1);
        ParameterBlock_GetString(pb, key, "", name, 0x104);
        const char *names[1] = { name };

        if (NamedTable_Find(OVM_TEXTS(self->manager), name, 0) == -1) {
            /* the font's text made once */
            ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, names, 0);
            node = ScreenTextFontManager_Find(GAME()->fonts, name);
            if (node != NULL)
                font = node->font;
            else
                font = NULL;
            t = (__typeof__(t))Mem_New(0x4c, kFile, 1633);
            if (t != NULL)
                t = (__typeof__(t))PSXScreenText_ctor(t);
            STEXT_DO(t, STEXT_SLOT_INIT,
                     void (*)(ScreenText *, struct ScreenTextFont *, const char *, s32, const char *))(
                t, font, name, 0x28, NULL);
            NT_ADD(OVM_TEXTS(self->manager), name, t);
        }
        snprintf(key, 0x104, "Text%dTextLength", i + 1);
        ParameterBlock_GetInt(pb, key, 0x28, &length);
        ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, names, 0);
        node = ScreenTextFontManager_Find(GAME()->fonts, name);
        font = (node != NULL) ? node->font : NULL;
        p = Mem_New(0x30, kFile, 1643);
        if (p != NULL)
            p = (__typeof__(p))MenuValueText_ctor((MenuItem *)p, &self->base);
        self->parts->texts[i] = (__typeof__(self->parts->texts[i]))p;
        p = Mem_New(0x4c, kFile, 1644);
        if (p != NULL)
            p = (__typeof__(p))PSXScreenText_ctor(p);
        self->parts->texts[i]->text = (__typeof__(self->parts->texts[i]->text))p;
        STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_INIT,
                 void (*)(ScreenText *, struct ScreenTextFont *, const char *, s32, const char *))(
            self->parts->texts[i]->text, font, name, length, NULL);
        snprintf(key, 0x104, "Text%dOffset", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 2)) {
            self->parts->texts[i]->offsetX = f[0];
            self->parts->texts[i]->offsetY = f[1];
        }
        snprintf(key, 0x104, "Text%dJustification", i + 1);
        ParameterBlock_GetText(pb, key, just, 2);
        STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(
            self->parts->texts[i]->text, QuadzillaUI_Justification(just[0]));
        snprintf(key, 0x104, "Text%dScale", i + 1);
        ParameterBlock_GetFloat(pb, key, 1.0f, &g);
        STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->parts->texts[i]->text, g);
        snprintf(key, 0x104, "Text%dColor", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 3))
            STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                self->parts->texts[i]->text, (s32)f[2] | (((s32)f[0] << 16 | 0xff000000u) | (s32)f[1] << 8));
        else
            STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->parts->texts[i]->text,
                                                                                   0xffbebebe);
        snprintf(key, 0x104, "Text%dAlpha", i + 1);
        ParameterBlock_GetInt(pb, key, 0xff, &v);
        STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(self->parts->texts[i]->text, (s16)v);
        self->parts->texts[i]->field_24 = v;
        snprintf(key, 0x104, "Text%dAngle", i + 1);
        ParameterBlock_GetFloat(pb, key, 0.0f, &g);
        STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_ROTATION, void (*)(ScreenText *, float))(self->parts->texts[i]->text, g);
        snprintf(key, 0x104, "Text%dPivot", i + 1);
        if (ParameterBlock_GetFloats(pb, key, f, 2)) {
            self->parts->texts[i]->pivotX = f[0];
            self->parts->texts[i]->pivotY = f[1];
        }
        snprintf(key, 0x104, "Text%dDepth", i + 1);
        ParameterBlock_GetFloat(pb, key, 1.0f, &g);
        STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))(self->parts->texts[i]->text, g);
    }
    for (i = 0; i < self->parts->pictureCount; i++)
        self->parts->pictureShown[i] = 1;
    for (i = 0; i < self->parts->textCount; i++)
        self->parts->textShown[i] = 1;
}

/* 0x002e1430 (236 B) vtable slot 14: the shown pictures' textures at LOD
   10; the children's */
int QuadzillaOverlay_PrepareGeom(QuadzillaOverlay *self)
{
    s32 i;

    for (i = 0; i < self->parts->pictureCount; i++) {
        if (self->parts->pictureShown[i] != 0)
            Overlay_ClampLod(ScreenObject_Texture(self->parts->pictures[i]->object));
    }
    return GameObject_PrepareGeom(&self->base);
}

/* 0x002e1520 (124 B) vtable slot 15: the live texts refreshed; the
   children's */
int QuadzillaOverlay_RenderPre3D(QuadzillaOverlay *self)
{
    s32 i;

    for (i = 0; i < self->parts->liveCount; i++)
        ITEM_REFRESH(self->parts->live[i]);
    return GameObject_RenderPre3D(&self->base);
}

/* 0x002e15a0 (260 B) vtable slot 16: drawn, the shown pictures and texts;
   the children's */
int QuadzillaOverlay_Render3D(QuadzillaOverlay *self)
{
    s32 i;

    if (!(self->flags & OVF_DRAWN))
        return GameObject_Render3D(&self->base);
    for (i = 0; i < self->parts->pictureCount; i++) {
        if (self->parts->pictureShown[i] != 0)
            ScreenObject_Draw(self->parts->pictures[i]->object);
    }
    for (i = 0; i < self->parts->textCount; i++) {
        if (self->parts->textShown[i] != 0)
            STEXT_DO(self->parts->texts[i]->text, STEXT_SLOT_DRAW, void (*)(ScreenText *))(
                self->parts->texts[i]->text);
    }
    return GameObject_Render3D(&self->base);
}

/* 0x002e16b0 (188 B) vtable slot 27: the parts placed at (x, y) */
void QuadzillaOverlay_Place(QuadzillaOverlay *self, s32 x, s32 y)
{
    s32 i;

    self->x = x;
    self->y = y;
    for (i = 0; i < self->parts->pictureCount; i++)
        OverlayPicture_Place(self->parts->pictures[i], self->x, self->y);
    for (i = 0; i < self->parts->textCount; i++)
        MenuValueText_Place(self->parts->texts[i], self->x, self->y);
}

/* 0x002e1770 (132 B) the value texts refreshed now */
void QuadzillaOverlay_Refresh(QuadzillaOverlay *self)
{
    MenuItem *item;
    s32 i;

    for (i = 0; i < self->parts->textCount; i++) {
        item = self->parts->texts[i];
        if (item->valueFn != NULL)
            ITEM_REFRESH(item);
    }
}

/* ---- QuadzillaDisplayOverlay ---- */

/* 0x002e1800 (76 B) no fade */
QuadzillaDisplayOverlay *QuadzillaDisplayOverlay_ctor(QuadzillaDisplayOverlay *self,
                                                      GameObject *manager, int active)
{
    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaDisplayOverlay_vtable;
    self->fadeLeft = -1.0f;
    self->restore = 0;
    self->fadeOut = 1;
    self->fadeTime = -1.0f;
    return self;
}

/* 0x002e1850 (96 B) */
QuadzillaDisplayOverlay *QuadzillaDisplayOverlay_dtor(QuadzillaDisplayOverlay *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QuadzillaDisplayOverlay_vtable;
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a text shows its own value unless that is the "none" mark (inlined) */
static inline void MenuItem_BindValue(MenuItem *item)
{
    s32 *value = &item->value;

    if (item->value != -1)
        item->valuePtr = value;
}

/* 0x002e18b0 (672 B) the overlay read; each text's "Text<n>Value" (a
   MenuValueText kind, its "Text<n>ValueData") or its "Text<n>Text". The
   split screen's sixth overlay swaps its second/third and fifth/sixth
   texts and hides the second and fifth */
QuadzillaDisplayOverlay *QuadzillaDisplayOverlay_Load(QuadzillaDisplayOverlay *self,
                                                      ParameterBlock *pb, const char *section,
                                                      s32 player)
{
    char key[0x110];
    char text[0x110];
    MenuItem *item;
    MenuItem **texts;
    Vec2 v;
    s32 kind;
    s32 i;

    Vec2_ctor(&v);
    if (self->base.kind == -1)
        self->base.kind = OVK_DISPLAY;
    QuadzillaOverlay_Load(&self->base, pb, section, player);
    ParameterBlock_SelectSection(pb, section);
    for (i = 0; i < self->base.parts->textCount; i++) {
        snprintf(key, 0x104, "Text%dValue", i + 1);
        ParameterBlock_GetInt(pb, key, -1, &kind);
        if (!(kind < 0)) {
            MenuValueText_SetValue(self->base.parts->texts[i], kind);
            snprintf(key, 0x104, "Text%dValueData", i + 1);
            ParameterBlock_GetInt(pb, key, -1, &self->base.parts->texts[i]->value);
            MenuItem_BindValue(self->base.parts->texts[i]);
        } else {
            snprintf(key, 0x104, "Text%dText", i + 1);
            ParameterBlock_GetString(pb, key, "", text, -1);
            item = self->base.parts->texts[i];
            STEXT_DO(item->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
                item->text, text);
        }
    }
    if (self->base.index == 6 && SETTINGS()->mode == 2) {
        v = (*(Vec2 *)&(self->base.parts->texts)[2]->offsetX);
        (*(Vec2 *)&(self->base.parts->texts)[2]->offsetX) = (*(Vec2 *)&(self->base.parts->texts)[1]->offsetX);
        (*(Vec2 *)&(self->base.parts->texts)[1]->offsetX) = v;
        v = (*(Vec2 *)&(self->base.parts->texts)[5]->offsetX);
        (*(Vec2 *)&(self->base.parts->texts)[5]->offsetX) = (*(Vec2 *)&(self->base.parts->texts)[4]->offsetX);
        (*(Vec2 *)&(self->base.parts->texts)[4]->offsetX) = v;
        self->base.parts->textShown[1] = 0;
        self->base.parts->textShown[4] = 0;
    }
    return self;
}

/* 0x002e1b50 (244 B) a fade over time: each part's alpha step (its alpha
   / time; down when out) */
void QuadzillaDisplayOverlay_Fade(QuadzillaDisplayOverlay *self, float time, s32 out)
{
    OverlayPicture *pic;
    MenuItem *item;
    s32 i;

    self->fadeOut = out;
    self->fadeLeft = time;
    self->fadeTime = time;
    for (i = 0; i < self->base.parts->pictureCount; i++) {
        pic = self->base.parts->pictures[i];
        pic->field_18 = (s32)(((float)pic->alpha / time) * (float)(!(self->fadeOut != 0) ? 1 : -1));
    }
    for (i = 0; i < self->base.parts->textCount; i++) {
        item = self->base.parts->texts[i];
        item->field_28 = (s32)(((float)item->field_24 / time) * (float)(!(self->fadeOut != 0) ? 1 : -1));
    }
}

/* 0x002e1c50 (24 B) no fade; the full alphas back at the next draw */
void QuadzillaDisplayOverlay_Restore(QuadzillaDisplayOverlay *self)
{
    self->fadeLeft = -1.0f;
    self->fadeTime = -1.0f;
    self->restore = 1;
}

/* 0x002e1c70 (60 B) vtable slot 12: the fade counted down; the children's */
int QuadzillaDisplayOverlay_Tick(QuadzillaDisplayOverlay *self, float dt)
{
    if (self->fadeLeft > 0.0f) {
        self->fadeLeft = self->fadeLeft - dt;
        if (self->fadeLeft <= 0.0f)
            self->fadeLeft = 0.0f;
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002e1cb0 (676 B) vtable slot 15: the parts' alphas at the fade's
   point (fading in from 0; out, the texts only - the pictures keep theirs,
   as the original) or restored; the overlay's */
int QuadzillaDisplayOverlay_RenderPre3D(QuadzillaDisplayOverlay *self)
{
    OverlayPicture *pic;
    MenuItem *item;
    float t;
    float step;
    s32 i;

    if (self->restore != 0) {
        for (i = 0; i < self->base.parts->pictureCount; i++) {
            pic = self->base.parts->pictures[i];
            pic->object->alpha = (s16)pic->alpha;
        }
        {
            s32 j;

            for (j = 0; j < self->base.parts->textCount; j++) {
                item = self->base.parts->texts[j];
                STEXT_DO(item->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
                    item->text, (s16)item->field_24);
            }
        }
        self->restore = 0;
    } else {
        if (self->fadeLeft >= 0.0f) {
            t = self->fadeTime - self->fadeLeft;
            if (self->fadeOut != 0) {
                for (i = 0; i < self->base.parts->pictureCount; i++) {
                    pic = self->base.parts->pictures[i];
                    pic->object->alpha = (s16)pic->alpha;
                }
                for (i = 0; i < self->base.parts->textCount; i++) {
                    item = self->base.parts->texts[i];
                    step = t * (float)item->field_28;
                    STEXT_DO(item->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
                        item->text, (s16)(s32)((float)item->field_24 + step));
                }
            } else {
                for (i = 0; i < self->base.parts->pictureCount; i++) {
                    pic = self->base.parts->pictures[i];
                    pic->object->alpha = (s16)(s32)(t * (float)pic->field_18);
                }
                for (i = 0; i < self->base.parts->textCount; i++) {
                    item = self->base.parts->texts[i];
                    STEXT_DO(item->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
                        item->text, (s16)(s32)(t * (float)item->field_28));
                }
            }
            if (self->fadeLeft == 0.0f) {
                self->fadeLeft = -1.0f;
                self->fadeTime = -1.0f;
            }
        }
    }
    return QuadzillaOverlay_RenderPre3D(&self->base);
}

/* ---- QuadzillaSpeedometerOverlay ---- */

/* 0x002e1f60 (108 B) */
QuadzillaSpeedometerOverlay *QuadzillaSpeedometerOverlay_ctor(QuadzillaSpeedometerOverlay *self,
                                                              GameObject *manager, int active)
{
    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaSpeedometerOverlay_vtable;
    VU0_SET_DEFAULT(&self->barPos);
    self->preloadBack = -1;
    self->preloadBar = -1;
    self->showTime = 0.0f;
    self->preload = 0.0f;
    self->barHeight = 0.0f;
    self->barPos = s_origin;
    self->wasPreloading = 0;
    self->backAlpha = 0xff;
    return self;
}

/* 0x002e1fd0 (96 B) */
QuadzillaSpeedometerOverlay *QuadzillaSpeedometerOverlay_dtor(QuadzillaSpeedometerOverlay *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QuadzillaSpeedometerOverlay_vtable;
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e2030 (548 B) the overlay read; the preload meter's pictures found
   by their materials (hidden until a preload); the first text the
   player's speed (live), the second "Mph" or "Kph" */
QuadzillaSpeedometerOverlay *QuadzillaSpeedometerOverlay_Load(QuadzillaSpeedometerOverlay *self,
                                                              ParameterBlock *pb,
                                                              const char *section, s32 player)
{
    char name[0x108];
    char unit[8];
    OverlayParts *parts;
    MenuItem *item;
    s32 i;

    if (self->base.kind == -1)
        self->base.kind = OVK_SPEEDOMETER;
    QuadzillaOverlay_Load(&self->base, pb, section, player);
    for (i = 0; parts = self->base.parts, i < parts->pictureCount; i++) {
        strcpy(name, g_materialTable->entries[(*parts->pictures[i]->object->geom)->materialId].name);
        if (stricmp(name, "textures\\preloadblue") == 0) {
            self->preloadBack = i;
        } else if (stricmp(name, "textures\\preloadorange") == 0) {
            self->preloadBar = i;
            self->barHeight = self->base.parts->pictures[i]->object->h;
        }
    }
    parts->pictureShown[self->preloadBack] = 0;
    self->base.parts->pictureShown[self->preloadBar] = 0;
    if (self->base.parts->textCount != 0) {
        self->base.parts->texts[0]->valueFn = QuadzillaUI_Speed;
        self->base.parts->texts[0]->valuePtr = &self->base.player;
        parts = self->base.parts;
        item = parts->texts[0];
        parts->live[parts->liveCount++] = item;
        strcpy(unit, SETTINGS()->speedScale == 0.68182f ? "Mph" : "Kph");
        item = self->base.parts->texts[1];
        STEXT_DO(item->text, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(item->text,
                                                                                       unit);
    }
    self->backAlpha = self->base.parts->pictures[self->preloadBack]->object->alpha;
    return self;
}

/* 0x002e2260 (44 B) vtable slot 15: the meter updated; the overlay's */
int QuadzillaSpeedometerOverlay_RenderPre3D(QuadzillaSpeedometerOverlay *self)
{
    QuadzillaSpeedometerOverlay_Update(self);
    return QuadzillaOverlay_RenderPre3D(&self->base);
}

/* x, y and z equal (inlined) */
static inline bool Vec4_Equal3(const Vec4 *a, const Vec4 *b)
{
    return a->x == b->x && a->y == b->y && a->z == b->z;
}

/* a screen object's position (inlined) */
static inline void ScreenObject_SetXY(ScreenObject *o, float x, float y)
{
    o->x = x;
    o->y = y;
}

/* the bar shrinking with the last second of its show time (inlined) */
static inline void Speedometer_Shrink(QuadzillaSpeedometerOverlay *self, float t)
{
    float h;

    if (t <= 1.0f) {
        h = t * (self->barHeight * self->preload);
        self->base.parts->pictures[self->preloadBar]->object->h = h;
        ScreenObject_SetXY(self->base.parts->pictures[self->preloadBar]->object, self->barPos.x,
                           (self->barPos.y + self->barHeight) - h);
        self->base.parts->pictures[self->preloadBack]->object->alpha = (s16)(s32)((float)self->backAlpha * t);
    }
}

/* 0x002e2290 (796 B) the preload meter: shown while the player's quad
   preloads, the bar at the preload; 2 s after, fading over the last
   second */
void QuadzillaSpeedometerOverlay_Update(QuadzillaSpeedometerOverlay *self)
{
    QuadzillaVehicle *quad;
    ScreenObject *bar;
    float h;

    quad = RACERS_VEHICLES(((QuadzillaEvent *)GAME()->event)->racers)[self->base.player];
    if (Vec4_Equal3(&self->barPos, &s_origin) != false) {
        bar = self->base.parts->pictures[self->preloadBar]->object;
        {
            Vec4 t;

            t.x = bar->x;
            t.y = bar->y;
            t.z = 0.0f;
            t.w = 1.0f;
            self->barPos = t;
        }
    }
    if (quad->base.base.airControl->field_50 != 0) {
        if (self->wasPreloading == 0) {
            self->base.parts->pictureShown[self->preloadBack] = 1;
            self->base.parts->pictureShown[self->preloadBar] = 1;
            self->preload = 0.0f;
        }
        self->showTime = 2.0f;
        self->base.parts->pictures[self->preloadBack]->object->alpha = (s16)self->backAlpha;
        if (quad->base.base.airControl->preload) {
            self->preload = quad->base.base.airControl->preload;
            self->showTime = 2.0f;
        }
        h = self->barHeight * self->preload;
        ScreenObject_SetXY(self->base.parts->pictures[self->preloadBar]->object, self->barPos.x,
                           (self->barPos.y + self->barHeight) - h);
        self->base.parts->pictures[self->preloadBar]->object->h = h;
    }
    if (self->showTime >= 0.0f && self->preload > 0.0f) {
        Speedometer_Shrink(self, self->showTime);
    } else {
        if (quad->base.base.airControl->field_50 == 0) {
            self->base.parts->pictureShown[self->preloadBack] = 0;
            self->base.parts->pictureShown[self->preloadBar] = 0;
            self->showTime = 0.0f;
        }
    }
    self->wasPreloading = quad->base.base.airControl->field_50;
}

/* 0x002e25b0 (40 B) vtable slot 12: the meter's time counted down; the
   ticking children's (GameObject_Tick inlined) */
int QuadzillaSpeedometerOverlay_Tick(QuadzillaSpeedometerOverlay *self, float dt)
{
    if (self->showTime >= 0.0f)
        self->showTime = self->showTime - dt;
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002e25e0 (56 B) the preload meter hidden */
void QuadzillaSpeedometerOverlay_HidePreload(QuadzillaSpeedometerOverlay *self)
{
    self->base.parts->pictureShown[self->preloadBack] = 0;
    self->base.parts->pictureShown[self->preloadBar] = 0;
    self->showTime = 0.0f;
}

/* ---- QuadzillaInfoText ---- */

/* 0x002e2620 (144 B) */
QuadzillaInfoText *QuadzillaInfoText_ctor(QuadzillaInfoText *self, GameObject *manager, int active)
{
    s32 i;

    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaInfoText_vtable;
    self->count = 0;
    self->scale = 1.0f;
    for (i = 0; i < 4; i++) {
        self->texts[i] = NULL;
        self->field_68[i] = 0;
        self->lines[i] = NULL;
        self->current[i] = NULL;
        self->pending[i] = 0;
    }
    return self;
}

/* 0x002e26b0 (292 B) the players' texts and lines deleted */
QuadzillaInfoText *QuadzillaInfoText_dtor(QuadzillaInfoText *self, short flag)
{
    InfoTextLine *l;
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = QuadzillaInfoText_vtable;
        for (i = 0; i < 4; i++) {
            if (self->texts[i] != NULL && self->texts[i] != NULL)
                STEXT_DO(self->texts[i], STEXT_SLOT_DTOR, void (*)(ScreenText *, short))(self->texts[i],
                                                                                        1);
            self->current[i] = self->lines[i];
            while (self->current[i] != NULL) {
                l = self->current[i];
                self->current[i] = l->next;
                Mem_Delete(l);
                if (self->current[i] != NULL && self->current[i]->next == self->lines[i])
                    self->current[i]->next = NULL;
            }
        }
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e27e0 (848 B) the overlay read (for all players); count players'
   texts made like its first text, each with a ring of three free lines.
   NULL when a line can't be made */
QuadzillaInfoText *QuadzillaInfoText_Load(QuadzillaInfoText *self, ParameterBlock *pb,
                                          const char *section, s32 count)
{
#define MODEL_ (self->base.parts->texts[0]->text)
    MenuItem *first;
    void *p;
    s32 i;
    struct ScreenTextFont *font;
    s32 k;

    if (self->base.kind == -1)
        self->base.kind = OVK_INFO_TEXT;
    QuadzillaOverlay_Load(&self->base, pb, section, -1);
    self->count = count;
    font = ((VCall0<OFFSET_OF(ScreenText, vptr), (STEXT_SLOT_GET_FONT - 8) / 4, struct ScreenTextFont *> *)(MODEL_))->call();   /* (not through the inline wrapper: font stays a local of its own) */
    self->scale = STEXT_DO(MODEL_, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(MODEL_);
    for (i = 0; i < self->count; i++) {
        p = Mem_New(0x4c, kFile, 2149);
        if (p != NULL)
            p = (__typeof__(p))PSXScreenText_ctor(p);
        self->texts[i] = (__typeof__(self->texts[i]))p;
        STEXT_DO(self->texts[i], STEXT_SLOT_INIT,
                 void (*)(ScreenText *, struct ScreenTextFont *, const char *, s32, const char *))(
            self->texts[i], font, font->name, 0x40, NULL);
            STEXT_DO(self->texts[i], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
            self->texts[i], STEXT_DO(MODEL_, STEXT_SLOT_GET_TEXT, const char *(*)(ScreenText *))(MODEL_));
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
            self->texts[i], STEXT_DO(MODEL_, STEXT_SLOT_GET_COLOR, u32 (*)(ScreenText *))(MODEL_));
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_JUSTIFY, void (*)(ScreenText *, s32))(self->texts[i], MODEL_->justify);
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            self->texts[i], STEXT_DO(MODEL_, STEXT_SLOT_GET_ALPHA, s32 (*)(ScreenText *))(MODEL_));
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_ROTATION, void (*)(ScreenText *, float))(
            self->texts[i], STEXT_DO(MODEL_, STEXT_SLOT_GET_ROTATION, float (*)(ScreenText *))(MODEL_));
        first = self->base.parts->texts[0];
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_PIVOT, void (*)(ScreenText *, float, float))(
            self->texts[i], (float)self->base.x + first->pivotX, (float)self->base.y + first->pivotY);
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_SIZE, void (*)(ScreenText *, float))(
            self->texts[i], STEXT_DO(MODEL_, STEXT_SLOT_GET_SIZE, float (*)(ScreenText *))(MODEL_));
        STEXT_DO(self->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(self->texts[i], self->scale);
        for (k = 0; k < 3; k++) {
            if (k == 0) {
                if ((self->lines[i] = (InfoTextLine *)Mem_New(0x4c, kFile, 2165)) == NULL)
                    return NULL;
                self->current[i] = self->lines[i];
            } else {
                if ((self->current[i]->next = (InfoTextLine *)Mem_New(0x4c, kFile, 2170)) == NULL)
                    return NULL;
                self->current[i] = self->current[i]->next;
            }
            self->current[i]->text[0] = 0;
            self->current[i]->time = 0.0f;
            self->current[i]->elapsed = 0.0f;
        }
        self->current[i]->next = self->lines[i];
    }
    return self;
}
#undef MODEL_

/* 0x002e2b30 (72 B) a player's text at (x, y) */
void QuadzillaInfoText_SetPos(QuadzillaInfoText *self, s32 player, s32 x, s32 y)
{
    ScreenText *t = self->texts[player];

    if (t != NULL)
        STEXT_DO(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(t, (float)x,
                                                                              (float)y);
}

/* 0x002e2b80 (8 B) vtable slot 14 (the inline's copy) */
int QuadzillaInfoText_PrepareGeom(QuadzillaInfoText *self)
{
    return GameObject_PrepareGeom(&self->base.base);
}

/* 0x002e2b90 (160 B) vtable slot 16: drawn, the players' texts with lines
   queued; the children's */
int QuadzillaInfoText_Render3D(QuadzillaInfoText *self)
{
    s32 i;

    if (!(self->base.flags & OVF_DRAWN))
        return GameObject_Render3D(&self->base.base);
    for (i = 0; i < self->count; i++) {
        if (self->pending[i] != 0)
            STEXT_DO(self->texts[i], STEXT_SLOT_DRAW, void (*)(ScreenText *))(self->texts[i]);
    }
    return GameObject_Render3D(&self->base.base);
}

static inline int InfoTextLine_Done(const InfoTextLine *l)
{
    return (l->elapsed < l->time) ? 0 : 1;
}

/* 0x002e2c30 (184 B) vtable slot 12: a line shown its time gives way to
   the next; the children's */
int QuadzillaInfoText_Tick(QuadzillaInfoText *self, float dt)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->pending[i] != 0) {
            self->current[i]->elapsed = self->current[i]->elapsed + dt;
            if (self->current[i]->elapsed >= self->current[i]->time)
                QuadzillaInfoText_Next(self, i);
        }
    }
    return GameObject_Tick(&self->base.base, dt);
}

#define QIT_OBJ ((QuadzillaInfoText *)obj)
/* 0x002e2cf0 (656 B) text for time s to player (< 0 or out of range: to
   each but except), cleared first if asked: queued in a free line (the
   oldest dropped past three, the shown one cut to a second when others
   wait); scale (<= 0: the default) when it's shown at once */
void QuadzillaInfoText_Show(GameObject *obj, float time, const char *text, s32 player, s32 clear, float scale, s32 except)
{
    s32 last, i;

    last = player;
    if (player < 0 || player >= QIT_OBJ->count) {
        player = 0;
        last = QIT_OBJ->count - 1;
    }
    for (i = player; i <= last; i++) {
        InfoTextLine *cur;
        InfoTextLine *l;
        s32 n;

        if (except == i)
            continue;
        if (clear)
            QuadzillaInfoText_Hide(&QIT_OBJ->base.base, i);
        cur = QIT_OBJ->current[i];
        if (cur == NULL)
            return;
        l = cur->next;
        if (l == NULL)
            return;
        if (time <= 0.0f)
            return;
        while (l->time > 0.0f) {
            if (l == cur)
                break;
            l = l->next;
        }
        n = strlen(text);
        n = (0x3f < n) ? 0x3f : n;
        strncpy(l->text, text, n);
        l->text[n] = 0;
        l->time = time;
        l->elapsed = 0.0f;
        if (QIT_OBJ->current[i]->time == 0.0f)
            QuadzillaInfoText_Next(QIT_OBJ, i);
        QIT_OBJ->pending[i]++;
        if (l == QIT_OBJ->current[i]) {
            STEXT_DO(QIT_OBJ->texts[i], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
                QIT_OBJ->texts[i], QIT_OBJ->current[i]->text);
            if (scale > 0.0f)
                STEXT_DO(QIT_OBJ->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(
                    QIT_OBJ->texts[i], scale);
            else
                STEXT_DO(QIT_OBJ->texts[i], STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(
                    QIT_OBJ->texts[i], QIT_OBJ->scale);
        }
        if (3 < QIT_OBJ->pending[i]) {
            QIT_OBJ->current[i] = QIT_OBJ->current[i]->next;
            QIT_OBJ->pending[i] = 3;
        }
        if (1 < QIT_OBJ->pending[i] && QIT_OBJ->current[i]->time > 1.0f)
            QIT_OBJ->current[i]->time = 1.0f;
    }
}

/* 0x002e2f80 (252 B) a player's shown line freed; the next queued shown
   (cut to a second when others wait) */
void QuadzillaInfoText_Next(QuadzillaInfoText *self, s32 player)
{
    InfoTextLine *l = self->current[player];

    if (l->time > 0.0f)
        self->pending[player]--;
    self->current[player]->text[0] = 0;
    self->current[player]->time = 0.0f;
    self->current[player]->elapsed = 0.0f;
    self->current[player] = self->current[player]->next;
    if (self->pending[player] != 0) {
        while (self->current[player]->time == 0.0f)
            self->current[player] = self->current[player]->next;
        STEXT_DO(self->texts[player], STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(
            self->texts[player], self->current[player]->text);
    }
    if (1 < self->pending[player] && self->current[player]->time > 1.0f)
        self->current[player]->time = 1.0f;
}

/* 0x002e3080 (76 B) a player's three lines freed */
void QuadzillaInfoText_Hide(GameObject *obj, s32 player)
{
    QuadzillaInfoText *self = (QuadzillaInfoText *)obj;
    InfoTextLine *l = self->lines[player];

    if (l == NULL)
        return;
    l->text[0] = 0;
    l->time = 0.0f;
    l->elapsed = 0.0f;
    l = l->next;
    l->text[0] = 0;
    l->time = 0.0f;
    l->elapsed = 0.0f;
    l = l->next;
    l->text[0] = 0;
    l->time = 0.0f;
    l->elapsed = 0.0f;
    self->pending[player] = 0;
}

/* ---- QuadzillaStuntText ---- */

/* 0x002e30d0 (336 B) idle, its scale 1, the colour change red */
QuadzillaStuntText *QuadzillaStuntText_ctor(QuadzillaStuntText *self, GameObject *manager,
                                            int active)
{
    QuadzillaDisplayOverlay_ctor(&self->base, manager, active);
    self->base.base.base.vptr = QuadzillaStuntText_vtable;
    self->color[2] = 0.0f;
    self->color[1] = 0.0f;
    self->color[0] = 0.0f;
    self->colorRate[2] = 0.0f;
    self->colorRate[1] = 0.0f;
    self->colorRate[0] = 0.0f;
    self->curColor[2] = 0.0f;
    self->curColor[1] = 0.0f;
    self->curColor[0] = 0.0f;
    self->colorChange[2] = 0.0f;
    self->colorChange[1] = 0.0f;
    self->colorChange[0] = 0.0f;
    self->showTime = 0.0f;
    self->baseScale = 0.0f;
    self->scaleRate = 1.0f;
    self->scale = 1.0f;
    self->state = STUNT_IDLE;
    self->shrink = 0;
    self->stateTime = 0.0f;
    self->scaleDirty = 0;
    self->scaleUpTime = 0.0f;
    self->scaleStayTime = 0.0f;
    self->scaleDownTime = 0.0f;
    self->scaleSize = 0.0f;
    self->color[0] = s_origin.x;
    self->color[1] = s_origin.y;
    self->color[2] = s_origin.z;
    self->colorRate[0] = s_origin.x;
    self->colorRate[1] = s_origin.y;
    self->colorRate[2] = s_origin.z;
    self->curColor[0] = s_origin.x;
    self->curColor[1] = s_origin.y;
    self->curColor[2] = s_origin.z;
    self->colorTime = 0.0f;
    self->colorDirty = 0;
    self->colorChangeTime = 0.0f;
    self->colorChange[0] = 255.0f;
    self->colorChange[1] = 0.0f;
    self->colorChange[2] = 0.0f;
    self->alpha = 0;
    self->alphaRate = 0.0f;
    self->curAlpha = 0.0f;
    self->alphaTime = 0.0f;
    self->alphaDirty = 0;
    self->alphaOutTime = 0.0f;
    self->shakeTime = 0.0f;
    self->quad = NULL;
    self->sounding = 0;
    self->tagOnly = 0;
    self->carrier = NULL;
    return self;
}

/* 0x002e3220 (96 B) */
QuadzillaStuntText *QuadzillaStuntText_dtor(QuadzillaStuntText *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = QuadzillaStuntText_vtable;
        QuadzillaDisplayOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the manager's sound made from name once (volume 100; deleted when it
   can't be read). A macro on the slot's expression: the original re-reads
   the manager and the slot at every use (an inline taking the slot's
   address keeps it in a register) */
#define OVERLAY_MAKE_SOUND(slot, name, flags, line)     if ((slot) == NULL) {         void *p_ = Mem_New(0x1d0, kFile, line);         if (p_ != NULL)             p_ = (void *)PSXSound_ctor((PSXSound *)p_, GAME()->base.base.sound->audio, GAME()->sfxGroup, 1);         (slot) = (PSXSound *)p_;         if (!SOUND_LOAD(slot, name, flags)) {             if ((slot) != NULL) {                 if ((slot) != NULL)                     SOUND_DELETE(slot);                 (slot) = NULL;             }         } else {             SOUND_SET_VOLUME(slot, 100);         }     }

/* 0x002e3280 (960 B) the display overlay read; the "OverlayObject-<n>"
   section's scale pulse (up, stay, down times, size), the fall's colour
   change and fade; the player's counter sound ("counterl.vag") and the
   shared "stop.vag" made once; its quad; in tag only the carrier's
   tricks show */
QuadzillaStuntText *QuadzillaStuntText_Load(QuadzillaStuntText *self, ParameterBlock *pb,
                                            const char *section, s32 player)
{
    char name[0x110];
    float c[3];
    s32 n;

    if (self->base.base.kind == -1)
        self->base.base.kind = OVK_STUNT_TEXT;
    QuadzillaDisplayOverlay_Load(&self->base, pb, section, player);
    ParameterBlock_GetInt(pb, "OverlayObject", 0, &n);
    snprintf(name, 0x104, "OverlayObject-%d", n);
    if (ParameterBlock_SelectSection(pb, name)) {
        ParameterBlock_GetFloat(pb, "ScaleUpTime", 0.1f, &self->scaleUpTime);
        ParameterBlock_GetFloat(pb, "ScaleStayTime", 0.3f, &self->scaleStayTime);
        ParameterBlock_GetFloat(pb, "ScaleDownTime", 0.1f, &self->scaleDownTime);
        ParameterBlock_GetFloat(pb, "ScaleSize", 1.6f, &self->scaleSize);
        ParameterBlock_GetFloat(pb, "ColorChangeTime", 1.0f, &self->colorChangeTime);
        if (ParameterBlock_GetFloats(pb, "ColorChange", c, 3)) {
            self->colorChange[0] = c[0];
            self->colorChange[1] = c[1];
            self->colorChange[2] = c[2];
        }
        ParameterBlock_GetFloat(pb, "AlphaOutChangeTime", 2.0f, &self->alphaOutTime);
    }
    OVERLAY_MAKE_SOUND(OVM_COUNTER(self->base.base.manager, self->base.base.player),
                        "counterl.vag", 0x81, 2449);
    OVERLAY_MAKE_SOUND(OVM_STOP_SOUND(self->base.base.manager), "stop.vag", 1, 2461);
    self->quad = RACERS_VEHICLES(g_overlayEvent->racers)[self->base.base.player];
    if (SETTINGS()->eventType == EVENT_TAG) {
        self->tagOnly = 1;
        self->carrier = &((TagEvent *)g_overlayEvent)->carrier;
    }
    return self;
}

/* the pulse's states stepped (inlined into the stunt text's and the
   position tree's Ticks) */
#define PULSE_STEP(s, dt) \
    do { \
        switch ((s)->state) { \
        case STUNT_IDLE: \
            break; \
        case STUNT_GROWING: \
            (s)->stateTime -= (dt); \
            if ((s)->stateTime <= 0.0f) { \
                (s)->state = STUNT_HOLDING; \
                (s)->stateTime = (s)->scaleStayTime; \
            } else { \
                (s)->scale += (s)->scaleRate * (dt); \
                (s)->scaleDirty = 1; \
            } \
            break; \
        case STUNT_HOLDING: \
            (s)->stateTime -= (dt); \
            if ((s)->stateTime <= 0.0f) { \
                if ((s)->shrink == 0) { \
                    (s)->stateTime = 0.0f; \
                    (s)->state = STUNT_IDLE; \
                    (s)->scale = (s)->baseScale; \
                    (s)->scaleDirty = 1; \
                } else { \
                    (s)->stateTime = (s)->scaleDownTime; \
                    (s)->scaleRate = ((s)->scale - (s)->baseScale) / (s)->stateTime; \
                    (s)->state = STUNT_SHRINKING; \
                } \
            } \
            break; \
        case STUNT_SHRINKING: \
            (s)->stateTime -= (dt); \
            if ((s)->stateTime <= 0.0f) { \
                (s)->stateTime = 0.0f; \
                (s)->state = STUNT_IDLE; \
                (s)->scale = (s)->baseScale; \
                (s)->scaleDirty = 1; \
            } else { \
                (s)->scale -= (s)->scaleRate * (dt); \
                (s)->scaleDirty = 1; \
            } \
            break; \
        } \
    } while (0)

/* 0x002e3640 (1328 B) vtable slot 12: off once shown its time and idle
   (the quad not wheelieing); the counter sound while a trick's points
   grow (or a wheelie; in tag only the carrier's); the scale pulse, the
   colour and alpha changes, the shake (each text jittered +-3) stepped;
   the display overlay's */
int QuadzillaStuntText_Tick(QuadzillaStuntText *self, float dt)
{
    QuadzillaVehicle *quad;
    ScreenText *t;
    Vec4 pos;
    s32 active;
    float r, g, b;
    s32 i;

    self->showTime = self->showTime - dt;
    quad = self->quad;
    if (!(quad->base.base.driver[1] & RECF_TRICK_HELD)) {
        active = 1;
        if (quad->wheelieThisFrame == 0)
            active = 0;
    } else {
        active = 1;
    }
    if (self->tagOnly != 0 && *self->carrier != quad)
        active = 0;
    if (self->showTime <= 0.0f && self->state == STUNT_IDLE && quad->wheelieScored == 0) {
        GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(QuadzillaStuntText *))(self);
        return 1;
    }
    if (self->sounding != 0) {
        if (!active) {
            SOUND_STOP(OVM_COUNTER(self->base.base.manager, self->base.base.player));
        }
    } else {
        if (active)
            SOUND_PLAY(OVM_COUNTER(self->base.base.manager, self->base.base.player));
    }
    PULSE_STEP(self, dt);
    if (self->colorTime > 0.0f) {
        self->colorTime = self->colorTime - dt;
        if (self->colorTime <= 0.0f) {
            self->colorTime = 0.0f;
        } else {
            b = dt * self->colorRate[2];
            g = dt * self->colorRate[1];
            r = dt * self->colorRate[0];
            self->curColor[0] += r;
            self->curColor[1] += g;
            self->curColor[2] += b;
            self->colorDirty = 1;
        }
    }
    if (self->alphaTime > 0.0f) {
        self->alphaTime = self->alphaTime - dt;
        if (self->alphaTime <= 0.0f) {
            self->alphaTime = 0.0f;
        } else {
            self->curAlpha += self->alphaRate * dt;
            self->alphaDirty = 1;
        }
    }
    if (self->shakeTime > 0.0f) {
        self->shakeTime = self->shakeTime - dt;
        if (self->shakeTime <= 0.0f) {
            self->shakeTime = 0.0f;
            for (i = 0; i < self->base.base.parts->textCount; i++)
                MenuValueText_Place(self->base.base.parts->texts[i], self->base.base.x,
                                    self->base.base.y);
        } else {
            for (i = 0; i < self->base.base.parts->textCount; i++) {
                t = self->base.base.parts->texts[i]->text;
                pos = STEXT_DO(t, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(t);
                pos.x += (float)(FTOI_N((float)rand() * 4.656613e-10f * 6.0f) - 3);
                pos.y += (float)(FTOI_N((float)rand() * 4.656613e-10f * 6.0f) - 3);
                t = self->base.base.parts->texts[i]->text;
                STEXT_DO(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(t, pos.x, pos.y);
            }
        }
    }
    self->sounding = active;
    return QuadzillaDisplayOverlay_Tick(&self->base, dt);
}

/* 0x002e3b70 (252 B) a trick's name shown 2 s (idle only); the values
   refreshed; off (and the quad's race not done): reset and on */
void QuadzillaStuntText_ShowTrick(QuadzillaStuntText *self, const char *text)
{
    MenuItem *item;
    ScreenText *t;
    s32 i;

    if (self->state != STUNT_IDLE)
        return;
    self->showTime = 2.0f;
    t = self->base.base.parts->texts[0]->text;
    STEXT_DO(t, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(t, text);
    for (i = 0; i < self->base.base.parts->textCount; i++) {
        item = self->base.base.parts->texts[i];
        if (item->valueFn != NULL)
            ITEM_REFRESH(item);
    }
    if (!(self->base.base.base.flags & GOFLAG_ACTIVE) &&
        !(self->quad->base.base.driver[1] & RECF_DONE)) {
        QuadzillaStuntText_ClearTrick(self);
        GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(QuadzillaStuntText *))(self);
    }
}

/* 0x002e3c70 (256 B) the trick over: landed, "COMBO x <n>" (past one),
   the scale pulse, the counter stopped, "stop.vag", the points refreshed;
   fallen, the colour change, the fade and the shake */
void QuadzillaStuntText_EndTrick(void *obj, s32 scored, s32 count)
{
    QuadzillaStuntText *self = (QuadzillaStuntText *)obj;
    MenuItem *item;
    ScreenText *t;
    char text[0x30];

    if (scored != 0) {
        if (1 < count) {
            snprintf(text, 0x28, "COMBO x %d", count);
            t = self->base.base.parts->texts[0]->text;
            STEXT_DO(t, STEXT_SLOT_SET_TEXT, void (*)(ScreenText *, const char *))(t, text);
        }
        QuadzillaStuntText_ScaleTo(self, self->scaleSize, self->scaleUpTime, 1);
        SOUND_STOP(OVM_COUNTER(self->base.base.manager, self->base.base.player));
        SOUND_PLAY(OVM_STOP_SOUND(self->base.base.manager));
        item = self->base.base.parts->texts[1];
        ITEM_REFRESH(item);
    } else {
        QuadzillaStuntText_ColorTo(self, self->colorChangeTime, self->colorChange);
        QuadzillaStuntText_AlphaTo(self, self->alphaOutTime, 0);
        QuadzillaStuntText_Shake(self, self->alphaOutTime);
    }
}

/* 0x002e3d70 (136 B) the scale pulse: from the points text's scale to
   size over time, held, then (shrink) back */
void QuadzillaStuntText_ScaleTo(QuadzillaStuntText *self, float size, float time, s32 shrink)
{
    ScreenText *t = self->base.base.parts->texts[1]->text;

    self->baseScale = STEXT_DO(t, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(t);
    self->stateTime = time;
    self->scaleRate = (size - self->baseScale) / time;
    self->shrink = shrink;
    self->scale = self->baseScale;
    self->state = STUNT_GROWING;
}

typedef struct { float r, g, b; } RGBf;

/* 0x002e3e00 (352 B) the texts' colour from the points text's to rgb over
   time */
void QuadzillaStuntText_ColorTo(QuadzillaStuntText *self, float time, const float *rgb)
{
    ScreenText *t = self->base.base.parts->texts[1]->text;
    RGBf to = *(const RGBf *)rgb;
    u32 c;

    c = STEXT_DO(t, STEXT_SLOT_GET_COLOR, u32 (*)(ScreenText *))(t);
    self->color[0] = (float)(c >> 16 & 0xff);
    self->color[1] = (float)(c >> 8 & 0xff);
    self->color[2] = (float)(c & 0xff);
    self->colorRate[0] = (to.r - self->color[0]) / time;
    self->colorRate[1] = (to.g - self->color[1]) / time;
    self->colorRate[2] = (to.b - self->color[2]) / time;
    self->curColor[0] = self->color[0];
    self->curColor[1] = self->color[1];
    self->curColor[2] = self->color[2];
    self->colorTime = time;
}

/* 0x002e3f60 (140 B) the texts' alpha from the points text's to alpha
   over time */
void QuadzillaStuntText_AlphaTo(QuadzillaStuntText *self, float time, s32 alpha)
{
    ScreenText *t = self->base.base.parts->texts[1]->text;

    self->alpha = STEXT_DO(t, STEXT_SLOT_GET_ALPHA, s16 (*)(ScreenText *))(t);
    self->alphaRate = (float)(alpha - self->alpha) / time;
    self->curAlpha = (float)self->alpha;
    self->alphaTime = time;
}

/* 0x002e3ff0 (8 B) shaken for time */
void QuadzillaStuntText_Shake(QuadzillaStuntText *self, float time)
{
    self->shakeTime = time;
}

/* 0x002e4000 (712 B) everything back: the scale (taken the first time),
   the colour and alpha (likewise), the place; the combo text's scale too;
   the counter stopped */
void QuadzillaStuntText_ClearTrick(QuadzillaStuntText *self)
{
    MenuItem *combo;
    ScreenText *t;
    u32 c;
    s32 i;

    if (self->baseScale == 0.0f)
        self->baseScale = STEXT_DO((self->base.base.parts->texts[1]->text), STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))((self->base.base.parts->texts[1]->text));
    if ((self->color[0] == s_origin.x && self->color[1] == s_origin.y && self->color[2] == s_origin.z) != false) {
        c = STEXT_DO((self->base.base.parts->texts[1]->text), STEXT_SLOT_GET_COLOR, u32 (*)(ScreenText *))((self->base.base.parts->texts[1]->text));
        self->color[0] = (float)(c >> 16 & 0xff);
        self->color[1] = (float)(c >> 8 & 0xff);
        self->color[2] = (float)(c & 0xff);
    }
    if (self->alpha == 0)
        self->alpha = STEXT_DO((self->base.base.parts->texts[1]->text), STEXT_SLOT_GET_ALPHA, s16 (*)(ScreenText *))((self->base.base.parts->texts[1]->text));
    self->stateTime = 0.0f;
    self->state = STUNT_IDLE;
    self->scale = self->baseScale;
    self->scaleDirty = 1;
    self->colorTime = 0.0f;
    self->curColor[0] = self->color[0];
    self->curColor[1] = self->color[1];
    self->curColor[2] = self->color[2];
    self->colorDirty = 1;
    self->alphaTime = 0.0f;
    self->curAlpha = (float)self->alpha;
    self->alphaDirty = 1;
    self->shakeTime = 0.0f;
    self->sounding = 0;
    for (i = 0; i < self->base.base.parts->textCount; i++)
        MenuValueText_Place(self->base.base.parts->texts[i], self->base.base.x, self->base.base.y);
    combo = OVM_COMBO(self->base.base.manager, self->base.base.player);
    if (combo != NULL)
        STEXT_DO(combo->text, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(combo->text,
                                                                                  self->scale);
    SOUND_STOP(OVM_COUNTER(self->base.base.manager, self->base.base.player));
}

/* 0x002e42d0 (448 B) vtable slot 15: the scale (the combo text's too), the
   colour and alpha put on the two texts when changed; the display
   overlay's */
int QuadzillaStuntText_RenderPre3D(QuadzillaStuntText *self)
{
    MenuItem *combo;
    ScreenText *t;
    u32 c;
    s32 b, r, g;

    if (self->scaleDirty != 0) {
        t = self->base.base.parts->texts[1]->text;
        STEXT_DO(t, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(t, self->scale);
        combo = OVM_COMBO(self->base.base.manager, self->base.base.player);
        if (combo != NULL)
            STEXT_DO(combo->text, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(combo->text,
                                                                                      self->scale);
        self->scaleDirty = 0;
    }
    if (self->colorDirty != 0) {
        b = FTOI(self->curColor[2]);
        r = FTOI(self->curColor[0]);
        g = FTOI(self->curColor[1]);
        t = self->base.base.parts->texts[0]->text;
        c = b | (r << 16 | 0xff000000u | g << 8);
        STEXT_DO(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, c);
        b = FTOI(self->curColor[2]);
        r = FTOI(self->curColor[0]);
        g = FTOI(self->curColor[1]);
        t = self->base.base.parts->texts[1]->text;
        c = b | (r << 16 | 0xff000000u | g << 8);
        STEXT_DO(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, c);
        self->colorDirty = 0;
    }
    if (self->alphaDirty != 0) {
        STEXT_DO(self->base.base.parts->texts[0]->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            self->base.base.parts->texts[0]->text, (s16)FTOI(self->curAlpha));
        STEXT_DO(self->base.base.parts->texts[1]->text, STEXT_SLOT_SET_ALPHA, void (*)(ScreenText *, s32))(
            self->base.base.parts->texts[1]->text, (s16)FTOI(self->curAlpha));
        self->alphaDirty = 0;
    }
    return QuadzillaDisplayOverlay_RenderPre3D(&self->base);
}

/* 0x002e4490 (44 B) vtable slot 4: reset, then off */
void QuadzillaStuntText_Deactivate(QuadzillaStuntText *self)
{
    QuadzillaStuntText_ClearTrick(self);
    GameObject_Deactivate(&self->base.base.base);
}

/* ---- QuadzillaPositionTree ---- */

/* 0x002e44c0 (476 B) no names yet; names move in 0.3 s; the player's
   colour yellow */
QuadzillaPositionTree *QuadzillaPositionTree_ctor(QuadzillaPositionTree *volatile self,
                                                  GameObject *manager, int active)
{
    s32 i;

    QuadzillaDisplayOverlay_ctor(&self->base, manager, active);
    self->base.base.base.vptr = QuadzillaPositionTree_vtable;
    {
        QuadzillaPositionTree *s_;
        __typeof__(&self->namePos[0]) p = self->namePos;

        do {
            Vec2_ctor(p);
            s_ = self;
            p++;
        } while (p < s_->namePos + 5);
        p = s_->curPos;
        do {
            Vec2_ctor(p);
            p++;
        } while (p < self->curPos + 5);
    }
    for (i = 0; i < 5; i++) {
        self->namePos[i].y = 0.0f;
        self->namePos[i].x = 0.0f;
        self->curPos[i].y = 0.0f;
        self->curPos[i].x = 0.0f;
        self->target[i] = 0;
        self->moving[i] = 0;
        self->nameText[i] = 0;
        self->placeText[i] = 0;
    }
    self->count = 0;
    self->moveTime = 0.3f;
    self->playerColor = 0xffff00;
    self->placeColor = 0xffffffff;
    self->playerRacer = 0;
    self->playerPlace = NULL;
    self->playerText = 0;
    self->colorPending = 0;
    self->refresh = 0;
    self->color = 0xffffffff;
    self->colorText = 0;
    self->baseScale = 0.0f;
    self->scaleRate = 1.0f;
    self->scale = 1.0f;
    self->state = STUNT_IDLE;
    self->shrink = 0;
    self->stateTime = 0.0f;
    self->scaleDirty = 0;
    self->field_15c = 0;
    self->scaleUpTime = 0.0f;
    self->scaleStayTime = 0.0f;
    self->scaleDownTime = 0.0f;
    self->scaleSize = 0.0f;
    return self;
}

/* 0x002e46a0 (96 B) */
QuadzillaPositionTree *QuadzillaPositionTree_dtor(QuadzillaPositionTree *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = QuadzillaPositionTree_vtable;
        QuadzillaDisplayOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the record of the count-th racer (re-read at each use) */
#define PT_REC(self) ((RaceRecord *)RACERS_VEHICLES(g_overlayEvent->racers)[(self)->count]->base.base.driver)

/* 0x002e4700 (1464 B) vtable slot 27: placed; the racer-name texts'
   places taken (the local player's coloured, its place number too, its
   scale kept), the racers past the count hidden. A championship's (not an
   objective) picture is a bar under the place the player needs, the
   names below it moved down past it */
void QuadzillaPositionTree_Place(QuadzillaPositionTree *self, s32 x, s32 y)
{
    s32 n;
    MenuItem *item;
    ScreenText *t;
    Vec4 pos;
    s32 widest;
    s32 w;
    s32 need;
    s32 shift;
    s32 ax;
    s32 bx;
    s32 i;

    VU0_SET_DEFAULT(&pos);
    n = (SETTINGS()->network) ? 4 : QuadzillaSettings_RacerCount(SETTINGS());
    widest = 0;
    QuadzillaOverlay_Place(&self->base.base, x, y);
    for (i = 0; i < self->base.base.parts->textCount; i++) {
        item = self->base.base.parts->texts[i];
        if (item->valueFn != QuadzillaUI_RacerName)
            continue;
        pos = STEXT_DO(item->text, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(item->text);
        self->namePos[self->count].x = pos.x;
        self->namePos[self->count].y = pos.y;
        self->curPos[self->count].x = pos.x;
        self->curPos[self->count].y = pos.y;
        self->nameText[self->count] = i;
        if (self->count < n) {
            if (PT_REC(self)->flags & RECF_PLAYER) {
                self->playerRacer = self->count;
                self->playerText = i;
                self->playerPlace = &PT_REC(self)->position;
                STEXT_DO(self->base.base.parts->texts[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(self->base.base.parts->texts[i]->text, self->playerColor);
                STEXT_DO((self->base.base.parts->texts[self->placeText[PT_REC(self)->position - 1]]->text), STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))((self->base.base.parts->texts[self->placeText[PT_REC(self)->position - 1]]->text), self->playerColor);
                self->baseScale = STEXT_DO(self->base.base.parts->texts[i]->text, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(self->base.base.parts->texts[i]->text);
            }
        }
        self->count++;
    }
    self->count = n;
    for (i = self->count; i < 5; i++) {
        self->base.base.parts->textShown[self->nameText[i]] = 0;
        self->base.base.parts->textShown[self->placeText[i]] = 0;
    }
    if (self->base.base.parts->pictureCount == 0)
        return;
    if (!(!SETTINGS()->keepResults || SETTINGS()->eventType == EVENT_OBJECTIVE)) {
        for (i = 0; i < self->count; i++) {
            w = PSXScreenText_Width(self->base.base.parts->texts[self->nameText[i]]->text);
            if (widest < w)
                widest = w;
        }
        t = self->base.base.parts->texts[self->nameText[0]]->text;
        pos = STEXT_DO(t, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(t);
        ax = (s32)pos.x;
        t = self->base.base.parts->texts[self->placeText[0]]->text;
        pos = STEXT_DO(t, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(t);
        bx = (s32)pos.x;
        w = PSXScreenText_Width(self->base.base.parts->texts[self->placeText[0]]->text);
        w = (ax - bx) + widest + w / 2 + 5;
        self->base.base.parts->pictures[0]->object->w = (float)w;
        need = Profile_ChampPlaceNeeded(SETTINGS()->profiles[0], SETTINGS()->category,
                                        SETTINGS()->champClass);
        QuadzillaPositionTree_MarkPlace(self, need);
        {
            float h_ = self->base.base.parts->pictures[0]->object->h;

            shift = (s32)(h_ * 2.0f);
        }
        for (bx = need; bx < self->count; bx++) {
            {
                MenuItem *nameItem = self->base.base.parts->texts[self->nameText[bx]];

                nameItem->offsetY = nameItem->offsetY + (float)shift;
            }
            MenuValueText_Place(self->base.base.parts->texts[self->nameText[bx]], x, y);
            {
                MenuItem *place = self->base.base.parts->texts[self->placeText[bx]];
                place->offsetY = place->offsetY + (float)shift;
                MenuValueText_Place(self->base.base.parts->texts[self->placeText[bx]], x, y);
                self->namePos[bx].y = self->namePos[bx].y + (float)shift;
                self->curPos[bx].y = self->curPos[bx].y + (float)shift;
            }
        }
    } else {
        self->base.base.parts->pictureShown[0] = 0;
    }
}

/* 0x002e4cc0 (556 B) the display overlay read; the place numbers' texts
   (those with a digit; their colour kept), the pulse times and size and
   "PlayerColor" from the section; the values refreshed */
QuadzillaPositionTree *QuadzillaPositionTree_Load(QuadzillaPositionTree *self, ParameterBlock *pb,
                                                  const char *section, s32 player)
{
    char name[0x110];
    float c[3];
    ScreenText *t;
    s32 n;
    s32 k = 0;
    s32 i;

    if (self->base.base.kind == -1)
        self->base.base.kind = OVK_POSITION_TREE;
    QuadzillaDisplayOverlay_Load(&self->base, pb, section, player);
    for (i = 0; i < self->base.base.parts->textCount; i++) {
        t = self->base.base.parts->texts[i]->text;
        if (strpbrk(STEXT_DO(t, STEXT_SLOT_GET_TEXT, const char *(*)(ScreenText *))(t), "12345") !=
            NULL) {
            self->placeText[k++] = i;
            if (self->placeColor == 0xffffffff) {
                t = self->base.base.parts->texts[i]->text;
                self->placeColor = STEXT_DO(t, STEXT_SLOT_GET_COLOR, u32 (*)(ScreenText *))(t);
            }
        }
    }
    ParameterBlock_GetInt(pb, "OverlayObject", 0, &n);
    snprintf(name, 0x104, "OverlayObject-%d", n);
    if (ParameterBlock_SelectSection(pb, name)) {
        ParameterBlock_GetFloat(pb, "ScaleUpTime", 0.1f, &self->scaleUpTime);
        ParameterBlock_GetFloat(pb, "ScaleStayTime", 0.3f, &self->scaleStayTime);
        ParameterBlock_GetFloat(pb, "ScaleDownTime", 0.1f, &self->scaleDownTime);
        ParameterBlock_GetFloat(pb, "ScaleSize", 1.6f, &self->scaleSize);
        if (ParameterBlock_GetFloats(pb, "PlayerColor", c, 3))
            self->playerColor = FTOI_N(c[2]) | (FTOI_N(c[0]) << 16 | FTOI_N(c[1]) << 8);
    }
    QuadzillaOverlay_Refresh(&self->base.base);
    return self;
}

/* 0x002e4ef0 (288 B) the names put back and hidden, then the places the
   race status has shown at their racers' places */
void QuadzillaPositionTree_Reset(GameObject *obj)
{
    QuadzillaPositionTree *self = (QuadzillaPositionTree *)obj;
    RaceRecord *rec;
    s32 i;

    for (i = 0; i < 5; i++) {
        QuadzillaPositionTree_SetRacer(obj, i, 5, 0);
        self->base.base.parts->textShown[self->nameText[i]] = 0;
        self->base.base.parts->textShown[self->placeText[i]] = 0;
    }
    for (i = 0; i < 5; i++) {
        rec = RaceStatus_Find(g_overlayEvent->iface.status, 1, i + 1);
        if (rec != NULL) {
            self->base.base.parts->textShown[self->nameText[rec->index]] = 1;
            self->base.base.parts->textShown[self->placeText[i]] = 1;
            QuadzillaPositionTree_SetRacer(obj, rec->index, rec->position, 0);
        }
    }
}

/* 0x002e5010 (320 B) the bar under place: at its number, half a line
   down */
void QuadzillaPositionTree_MarkPlace(QuadzillaPositionTree *self, s32 place)
{
    ScreenText *t;
    ScreenObject *bar;
    Vec4 a;
    Vec4 b;
    s32 half;

    Vec4_Default(&a);
    Vec4_Default(&b);
    t = self->base.base.parts->texts[self->placeText[0]]->text;
    a = STEXT_DO(t, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(t);
    t = self->base.base.parts->texts[self->placeText[1]]->text;
    b = STEXT_DO(t, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(t);
    half = FTOI(b.y - a.y) / 2;
    t = self->base.base.parts->texts[self->placeText[place - 1]]->text;
    a = STEXT_DO(t, STEXT_SLOT_GET_DRAW_POS, Vec4 (*)(ScreenText *))(t);
    bar = self->base.base.parts->pictures[0]->object;
    VEC2_SET(bar, a.x, a.y + (float)half);
}

/* 0x002e5150 (744 B) vtable slot 12: the player's pulse stepped; the
   moving names eased to their places (the player's arriving: its new
   place number coloured, a pulse); the display overlay's */
int QuadzillaPositionTree_Tick(QuadzillaPositionTree *self, float dt)
{
    ScreenText *t;
    s32 i;

    PULSE_STEP(self, dt);
    for (i = 0; i < self->count; i++) {
        if (self->moving[i] == 0)
            continue;
        self->curPos[i].y = self->curPos[i].y +
                            (dt * (self->namePos[self->target[i]].y - self->curPos[i].y)) /
                                self->moveLeft[i];
        self->moveLeft[i] = self->moveLeft[i] - dt;
        if (self->moveLeft[i] <= 0.0f) {
            self->moveLeft[i] = 0.0f;
            self->curPos[i].y = self->namePos[self->target[i]].y;
            self->moving[i] = 0;
            if (i == self->playerRacer && *self->playerPlace != 0) {
                self->colorPending = 1;
                self->color = self->playerColor;
                self->colorText = self->placeText[*self->playerPlace - 1];
                QuadzillaPositionTree_Pulse(self, self->scaleSize, self->scaleUpTime, 1);
            }
        }
        t = self->base.base.parts->texts[self->nameText[i]]->text;
        STEXT_DO(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(t, self->curPos[i].x,
                                                                              self->curPos[i].y);
    }
    return QuadzillaDisplayOverlay_Tick(&self->base, dt);
}

/* 0x002e5440 (228 B) racer's name to place: at once, or (animate) eased
   there in moveTime (the player's: the colours refreshed) */
void QuadzillaPositionTree_SetRacer(GameObject *obj, s32 racer, s32 place, s32 animate)
{
    QuadzillaPositionTree *self = (QuadzillaPositionTree *)obj;
    ScreenText *t;

    self->target[racer] = place - 1;
    if (animate == 0) {
        self->moveLeft[racer] = 0.0f;
        self->curPos[racer].y = self->namePos[self->target[racer]].y;
        self->moving[racer] = 0;
        t = self->base.base.parts->texts[self->nameText[racer]]->text;
        STEXT_DO(t, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            t, self->curPos[racer].x, self->curPos[racer].y);
    } else if (self->moving[racer] == 0 &&
               self->namePos[self->target[racer]].y != self->curPos[racer].y) {
        self->moving[racer] = 1;
        self->moveLeft[racer] = self->moveTime;
        if (racer == self->playerRacer)
            self->refresh = 1;
    }
}

/* 0x002e5530 (48 B) the player's pulse: to size over time (then back if
   shrink; Tick passes a leftover register as shrink - 0 here) */
void QuadzillaPositionTree_Pulse(QuadzillaPositionTree *self, float size, float time, s32 shrink)
{
    self->field_15c = 1;
    self->stateTime = time;
    self->scaleRate = (size - self->baseScale) / time;
    self->shrink = shrink;
    self->scale = self->baseScale;
    self->state = STUNT_GROWING;
}

/* 0x002e5560 (136 B) the pulse stopped (the player's scale taken the
   first time), the colours refreshed */
void QuadzillaPositionTree_ClearPulse(QuadzillaPositionTree *self)
{
    ScreenText *t;

    if (self->baseScale == 0.0f) {
        t = self->base.base.parts->texts[self->playerText]->text;
        self->baseScale = STEXT_DO(t, STEXT_SLOT_GET_SCALE, float (*)(ScreenText *))(t);
    }
    self->stateTime = 0.0f;
    self->state = STUNT_IDLE;
    self->scale = self->baseScale;
    self->scaleDirty = 1;
    self->refresh = 1;
    self->colorPending = 0;
}

/* 0x002e55f0 (492 B) vtable slot 15: the place numbers' colour and scale
   put back, the player's new place coloured, the player's place number
   scaled (back to normal when not coloured); the display overlay's */
int QuadzillaPositionTree_RenderPre3D(QuadzillaPositionTree *self)
{
    ScreenText *t;
    s32 i;
    u32 c;

    if (self->refresh != 0) {
        for (i = 0; i < self->count; i++) {
            t = self->base.base.parts->texts[self->placeText[i]]->text;
            STEXT_DO(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, self->placeColor);
            t = self->base.base.parts->texts[self->placeText[i]]->text;
            STEXT_DO(t, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(t, self->baseScale);
        }
        self->refresh = 0;
    }
    if (self->colorPending != 0) {
        t = self->base.base.parts->texts[self->colorText]->text;
        STEXT_DO(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, self->color);
        self->colorPending = 0;
    }
    if (self->scaleDirty != 0 && *self->playerPlace != 0) {
        c = self->placeColor;
        t = self->base.base.parts->texts[self->placeText[*self->playerPlace - 1]]->text;
        if (c == STEXT_DO(t, STEXT_SLOT_GET_COLOR, u32 (*)(ScreenText *))(t)) {
            t = self->base.base.parts->texts[self->placeText[*self->playerPlace - 1]]->text;
            STEXT_DO(t, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(t, self->baseScale);
            self->scaleDirty = 0;
        } else {
            t = self->base.base.parts->texts[self->placeText[*self->playerPlace - 1]]->text;
            STEXT_DO(t, STEXT_SLOT_SET_SCALE, void (*)(ScreenText *, float))(t, self->scale);
            self->scaleDirty = 0;
        }
    }
    return QuadzillaDisplayOverlay_RenderPre3D(&self->base);
}

/* ---- HeadingArrow ---- */

/* 0x002e57e0 (80 B) */
HeadingArrow *HeadingArrow_ctor(HeadingArrow *self, int active)
{
    PSXRenderableObject_ctor((SoultreeNode *)self, active);
    RO_VPTR2(self) = (void **)HeadingArrow_vtable;
    RO_VPTR1(self) = HeadingArrow_vtable_8;
    Vec4_Default(&self->dir);
    self->camera = NULL;
    self->player = 0;
    return self;
}

/* 0x002e5830 (108 B) vtable +0x7c */
HeadingArrow *HeadingArrow_dtor(HeadingArrow *self, short flag)
{
    if (self != NULL) {
        RO_VPTR2(self) = (void **)HeadingArrow_vtable;
        RO_VPTR1(self) = HeadingArrow_vtable_8;
        PSXRenderableObject_dtor((PSXRenderableObject *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e58a0 (484 B) the arrow for camera (the player's): the model
   loaded and scaled, placed in the scene's space, 3 ahead of the camera
   and 1.5 up (lower and smaller in split screen); flags HAF_*, pitch the
   tilt (radians) HAF_PITCH gives it. Returns its GameObject */
GameObject *HeadingArrow_Init(HeadingArrow *self, const char *model, Camera *camera, u32 flags,
                              s32 player, float scale, float pitch)
{
    Vec4 center;
    Vec4 half;
    float smallest;
    s32 layout;

    self->camera = camera;
    self->player = player;
    PSXRenderableObject_Load(self, model, 0, 0);
    self->scale = scale;
    self->dir = s_axisZ;
    memset(self->base.base.node.world, 0, sizeof(self->base.base.node.world));
    self->base.base.node.world[0].x = self->scale;
    self->base.base.node.world[1].y = self->scale;
    self->base.base.node.world[2].z = self->scale;
    SoultreeObject_InsertInSpace((SoultreeNode *)self,
                                 *((QuadzillaScene *)GAME()->track)->base.visSpaces, 2);
    Vec4_Default(&center);
    Vec4_Default(&half);
    SoultreeObject_GetTreeBounds((SoultreeNode *)self, &center, &half);
    smallest = FMIN(half.x, half.y);     /* (not used) */
    smallest = FMIN(smallest, half.z);
    (void)smallest;
    self->offset[2] = 3.0f;
    self->offset[0] = 0.0f;
    self->offset[1] = 1.5f;
    layout = ((QuadzillaEvent *)GAME()->event)->layout;
    switch (layout) {
    case 1:
        self->offset[1] = 0.68f;
        self->scale = 0.28f;
        break;
    case 2:
        self->offset[1] = 1.6f;
        self->scale = 0.28f;
        break;
    case 3:
    case 4:
        self->offset[1] = 1.2f;
        self->scale = 0.28f;
        break;
    }
    self->flags = flags;
    if ((self->flags & HAF_PITCH))
        {
        self->pitchCos = PolyCos(pitch);
        self->pitchSin = PolySin(pitch);
    }
    else
        {
        self->pitchCos = 1.0f;
        self->pitchSin = 0.0f;
    }
    {
        GameObject *g_ = (GameObject *)self;

        if (self != NULL)
            g_ = &self->base.base.node.go;
        return g_;
    }
}

/* 0x002e5a90 (680 B) vtable +0xc8 (the GameObject part's Tick, through
   0x002ebb00): unless hidden, the arrow's world matrix - placed at offset
   in the camera's frame, its z axis dir flattened (HAF_FOLLOW_DIR: dir
   itself; HAF_PITCH: tilted by the pitch), scaled - and its search place
   updated */
int HeadingArrow_Tick(HeadingArrow *self, float dt)
{
    SoultreeNode *node = &self->base.base.node;
    Vec4 d;
    float k;
    float zero;

    (void)dt;
    VU0_SET_DEFAULT(&d);
    if (BIT_OF(node->search.flags, 0, 2))
        return 1;
    node->world[3].x = self->camera->pos.x + self->camera->view[0].x * self->offset[0] + self->camera->view[0].y * self->offset[1] +
             self->camera->view[0].z * self->offset[2];
    node->world[3].y = self->camera->pos.y + self->camera->view[1].x * self->offset[0] + self->camera->view[1].y * self->offset[1] +
             self->camera->view[1].z * self->offset[2];
    node->world[3].z = self->camera->pos.z + self->camera->view[2].x * self->offset[0] + self->camera->view[2].y * self->offset[1] +
             self->camera->view[2].z * self->offset[2];
    d.x = self->dir.x;
    d.z = self->dir.z;
    d.y = 0.0f;
    zero = 0.0f;
    k = self->scale * (RSQRTF(1.0f, d.x * d.x + d.z * d.z));
    d.x = d.x * k;
    d.z = d.z * k;
    if (*(u32 *)&self->flags & 1) {
        node->world[0].x = d.z;
        node->world[0].y = zero;
        node->world[0].z = -d.x;
        node->world[1].x = -d.x * self->dir.y;
        node->world[1].y = 1.0f / k;
        node->world[1].z = -d.z * self->dir.y;
        node->world[2].x = self->dir.x * self->scale;
        node->world[2].y = self->dir.y * self->scale;
        node->world[2].z = self->dir.z * self->scale;
    } else if (*(u32 *)&self->flags & 2) {
        node->world[0].x = d.z;
        node->world[0].y = zero;
        node->world[0].z = -d.x;
        node->world[1].x = -d.x * self->pitchSin;
        node->world[1].y = self->pitchCos * self->scale;
        node->world[1].z = -d.z * self->pitchSin;
        node->world[2].x = d.x * self->pitchCos;
        node->world[2].y = self->pitchSin * self->scale;
        node->world[2].z = d.z * self->pitchCos;
    } else {
        node->world[0].x = d.z;
        node->world[0].y = zero;
        node->world[0].z = -d.x;
        node->world[1].x = zero;
        node->world[1].y = self->scale;
        node->world[1].z = zero;
        node->world[2].x = d.x;
        node->world[2].y = zero;
        node->world[2].z = d.z;
    }
    SoultreeObject_UpdateSearch(node);
    return 1;
}

/* 0x002e5d40 (60 B) vtable +0xc4: drawn in its player's view only */
int HeadingArrow_Render3D(HeadingArrow *self)
{
    if (!(self->player != GAME()->base.base.curCamera))
        return PSXRenderableObject_Render3D(self);
    return 1;
}

/* ---- RunwayLights ---- */

/* 0x002e5d80 (144 B) */
RunwayLights *RunwayLights_ctor(RunwayLights *self, int active)
{
    PSXRenderableObject_ctor((SoultreeNode *)self, active);
    RO_VPTR2(self) = (void **)RunwayLights_vtable;
    RO_VPTR1(self) = RunwayLights_vtable_8;
    Vec4_Default(&self->start);
    Vec4_Default(&self->pos);
    Vec4_Default(&self->dir);
    self->terrain = NULL;
    self->time = 0.9f;
    self->start = s_origin;
    self->pos = s_origin;
    self->dir = s_axisZ;
    self->player = 0;
    return self;
}

/* 0x002e5e10 (68 B) the lights for player on terrain (the model lit).
   Returns their GameObject */
GameObject *RunwayLights_Init(RunwayLights *self, const char *model, struct Terrain *terrain,
                              s32 player)
{
    self->terrain = terrain;
    self->player = player;
    PSXRenderableObject_Load(self, model, 0, 1);
    {
        GameObject *g = (GameObject *)self;         /* the upcast: NULL stays NULL */

        if (self != NULL)
            g = &self->base.base.node.go;
        return g;
    }
}

/* 0x002e5e60 (296 B) vtable +0xc8 (the GameObject part's Tick, through
   0x002ebb30): back at the start each 0.9 s, else on 16 a second along
   dir, on the ground (1.5 above it) and turned to it */
int RunwayLights_Tick(RunwayLights *self, float dt)
{
    Vec4 normal;
    Vec4 step;
    float k;

    self->time += dt;
    if (self->time >= 0.9f) {
        self->pos = self->start;
        self->time = 0.0f;
    }
    Vec4_Default(&normal);
    k = dt * 16.0f;
    VEC4_SET(&step, k * self->dir.x, k * self->dir.y, k * self->dir.z, 1.0f);
    self->pos.x += step.x;
    self->pos.y += step.y;
    self->pos.z += step.z;
    Terrain_GetGround(self->terrain, &self->pos, &normal, 0, NULL);
    self->pos.y += 1.5f;
    SoultreeObject_SetPositionVal((SoultreeNode *)self, &self->pos);
    SoultreeObject_SetOrientation((SoultreeNode *)self, &self->dir, &normal, 1, 0, 0);
    return GameObject_Tick(&self->base.base.node.go, dt);
}

/* 0x002e5f90 (60 B) vtable +0xc4: drawn in its player's view only */
int RunwayLights_Render3D(RunwayLights *self)
{
    if (!(self->player != GAME()->base.base.curCamera))
        return PSXRenderableObject_Render3D(self);
    return 1;
}

/* 0x002e5fd0 (20 B) the start and its heading */
void RunwayLights_Place(RunwayLights *self, const Vec4 *pos, const Vec4 *dir)
{
    self->start = *pos;
    self->dir = *dir;
}

/* ---- QuadzillaRadar ---- */

/* the racers' colors: red, blue, green, yellow (white a computer's) */
static inline u32 Overlay_RacerColor(s32 i)
{
    return (i == 0) ? 0xff0000 : (i == 1) ? 0xff : (i == 2) ? 0xff00 : 0xffff00;
}

/* 0x002e5ff0 (132 B) */
QuadzillaRadar *QuadzillaRadar_ctor(QuadzillaRadar *volatile self, GameObject *manager, int active)
{
    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaRadar_vtable;
    ContainerList_Vehicle_ctor(&self->racers);
    self->map = NULL;
    self->icons[0] = NULL;
    self->icons[1] = NULL;
    self->icons[2] = NULL;
    self->icons[3] = NULL;
    self->icons[4] = NULL;
    ContainerList_Vehicle_Init(&self->racers, 5, 0x10);
    return self;
}

/* 0x002e6080 (216 B) */
QuadzillaRadar *QuadzillaRadar_dtor(QuadzillaRadar *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = QuadzillaRadar_vtable;
        if (self->map != NULL)
            ScreenObject_dtor(self->map, 1);
        for (i = 0; i < self->racers.count; i++) {
            if (self->icons[i] != NULL)
                ScreenObject_dtor(self->icons[i], 1);
        }
        if (&self->racers != NULL)                   /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->racers.items);
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e6160 (560 B) the section's parts (kind 5), the map (texture, a
   path of its own), bounds (the world's at the map's corners) and the
   racers' icons: each player's (a network game: those playing; the
   players' colors, white the computer's), the ghost (grey) when one
   plays alone */
QuadzillaRadar *QuadzillaRadar_Load(QuadzillaRadar *self, ParameterBlock *pb, const char *section,
                                    const char *texture, RadarRect bounds, s32 humans,
                                    QuadzillaRacers *racers)
{
    char path[0x110];
    void *p;
    u32 color;
    u8 network;
    s32 i;

    if (self->base.kind == -1)
        self->base.kind = 5;
    QuadzillaOverlay_Load(&self->base, pb, section, -1);
    p = Mem_New(0x4c, kFile, 3378);
    if (p != NULL)
        p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
    self->map = (__typeof__(self->map))p;
    strcpy(path, g_texturePath);
    g_texturePath[0] = '\0';
    ScreenObject_Setup(self->map, texture, 0.0f, 0.0f, 0);
    QuadzillaOverlayManager_UseTexture(self->base.manager, texture);
    strcpy(g_texturePath, path);
    self->bounds[0] = bounds.v.x;
    self->bounds[1] = bounds.v.y;
    self->bounds[2] = bounds.v.z;
    self->bounds[3] = bounds.v.w;
    self->scale = (self->bounds[2] - self->bounds[0]) / self->map->w;
    for (i = 0; i < racers->count; i++) {
        network = SETTINGS()->network;
        if (network && !SETTINGS()->padUsed[i])
            continue;
        if (network || humans > i)
            color = Overlay_RacerColor(i);
        else
            color = 0xffffff;
        QuadzillaRadar_AddRacer(self, racers->vehicles[i], color);
    }
    if (SETTINGS()->players == 1 && racers->ghosts != NULL && racers->ghosts[0] != NULL)
        QuadzillaRadar_AddRacer(self, racers->ghosts[0], 0xff808080);
    return self;
}

/* 0x002e6390 (180 B) quad listed, its icon colored color */
void QuadzillaRadar_AddRacer(QuadzillaRadar *self, QuadzillaVehicle *quad, u32 color)
{
    char name[0x40];
    void *p;
    s32 n;

    ContainerList_Vehicle_Add(&self->racers, quad);
    n = self->racers.count - 1;
    p = Mem_New(0x4c, kFile, 3443);
    if (p != NULL)
        p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
    self->icons[n] = (ScreenObject *)p;
    strcpy(name, "RadarIcon_Racer");
    QuadzillaOverlayManager_UseTexture(self->base.manager, name);
    ScreenObject_Setup(self->icons[n], name, 0.0f, 0.0f, 1);
    self->icons[n]->field_14 = color;
}

/* 0x002e6450 (92 B) vtable slot 27: the map's top left at (x, y) */
void QuadzillaRadar_Place(QuadzillaRadar *self, s32 x, s32 y)
{
    self->left = (float)x;
    self->top = (float)y;
    self->right = self->left + self->map->w;
    self->bottom = self->top + self->map->h;
    VEC2_SET(self->map, self->left, self->top);
}

/* a value clamped through the asm min/max, the limits taken by const reference: a limit
   that the caller has just read is read again (the reference is not merged with the
   member read) */
static inline float FClampR_(float v, const float &lo, const float &hi)
{
    return FMIN(FMAX(v, lo), hi);
}

/* 0x002e64b0 (276 B) vtable slot 15: the icons at the racers' places on
   the map (kept on it) */
int QuadzillaRadar_RenderPre3D(QuadzillaRadar *self)
{
    s32 i;

    for (i = 0; i < self->racers.count; i++) {
        ScreenObject *icon;
        float x;
        float y;

        x = self->left + (ContainerList_Vehicle_Get(&self->racers, i)->pos.x - self->bounds[0]) /
                             self->scale;
        x = FClampR_(x, self->left, self->right);
        y = self->top + (self->bounds[1] - ContainerList_Vehicle_Get(&self->racers, i)->pos.z) /
                            self->scale;
        y = FClampR_(y, self->top, self->bottom);
        icon = self->icons[i];
        icon->x = x;
        icon->y = y;
    }
    return 1;
}

/* 0x002e65d0 (168 B) vtable slot 16: when drawn, the map and the active
   racers' icons (the last first) */
int QuadzillaRadar_Render3D(QuadzillaRadar *self)
{
    s32 i;

    if (!(self->base.flags & OVF_DRAWN))
        return GameObject_Render3D(&self->base.base);
    ScreenObject_Draw(self->map);
    for (i = self->racers.count - 1; i >= 0; i--) {
        if (ContainerList_Vehicle_Get(&self->racers, i)->base.base.base.flags & GOFLAG_ACTIVE)
            ScreenObject_Draw(self->icons[i]);
    }
    return GameObject_Render3D(&self->base.base);
}

/* ---- QuadzillaCompass ---- */

/* 0x002e6680 (268 B) */
QuadzillaCompass *QuadzillaCompass_ctor(QuadzillaCompass *volatile self, GameObject *manager, int active)
{
    s32 i;

    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaCompass_vtable;
    ContainerList_Vehicle_ctor(&self->racers);
    ContainerList_Point_ctor(&self->targets);
    Vec4_Default(&self->center);
    self->dial = NULL;
    self->needle = NULL;
    self->quad = NULL;
    for (i = 0; i < 5; i++)
        self->icons[i] = NULL;
    self->markers = NULL;
    self->markerCount = 0;
    ContainerList_Point_Init(&self->targets, 0x32, 0x10);
    ContainerList_Vehicle_Init(&self->racers, 5, 0x10);
    self->waypoints = NULL;
    self->range = 333.0f;
    self->radius = 33.0f;
    { QuadzillaCompass * s_ = self; s_->unitsPerPixel = s_->range / s_->radius; }
    return self;
}

/* 0x002e6790 (336 B) */
QuadzillaCompass *QuadzillaCompass_dtor(QuadzillaCompass *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = QuadzillaCompass_vtable;
        if (self->dial != NULL)
            ScreenObject_dtor(self->dial, 1);
        if (self->needle != NULL)
            ScreenObject_dtor(self->needle, 1);
        i = 0;
        do {
            if (self->icons[i] != NULL)
                ScreenObject_dtor(self->icons[i], 1);
            i++;
        } while (i < 5);
        for (i = 0; i < self->markerCount; i++) {
            if (self->markers[i] != NULL)
                ScreenObject_dtor(self->markers[i], 1);
        }
        if (self->markers != NULL)
            Mem_Free(self->markers, kFile, 3559);
        if (&self->targets != NULL)                  /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->targets.items);
        if (&self->racers != NULL)
            Mem_FreeUntagged(self->racers.items);
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e68e0 (984 B) the section's parts (kind 9), the dial and the
   needle (player's color), the other racers' icons (a network game: those
   playing; the players' colors, white the computer's; with ghosts, the
   player's ghost alone, grey; a .res pack: the player's own too),
   markerCount markers (texture marker), range the distance at the rim;
   smaller in split screen */
QuadzillaCompass *QuadzillaCompass_Load(QuadzillaCompass *self, float range, ParameterBlock *pb,
                                        const char *section, s32 player, s32 humans,
                                        QuadzillaRacers *racers, s32 markerCount,
                                        const char *marker)
{
    char name[0x40];
    QuadzillaVehicle *v;
    void *p;
    u32 color;
    u8 network;
    s32 players;
    s32 i;

    if (self->base.kind == -1)
        self->base.kind = 9;
    QuadzillaOverlay_Load(&self->base, pb, section, -1);
    p = Mem_New(0x4c, kFile, 3579);
    if (p != NULL)
        p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
    self->dial = (__typeof__(self->dial))p;
    p = Mem_New(0x4c, kFile, 3580);
    if (p != NULL)
        p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
    self->needle = (__typeof__(self->needle))p;
    strcpy(name, "CompassBkg");
    ScreenObject_Setup(self->dial, name, 0.0f, 0.0f, 1);
    QuadzillaOverlayManager_UseTexture(self->base.manager, name);
    strcpy(name, "CompassArrow");
    ScreenObject_Setup(self->needle, name, 0.0f, 0.0f, 1);
    QuadzillaOverlayManager_UseTexture(self->base.manager, name);
    self->needle->field_14 = Overlay_RacerColor(player);
    self->quad = racers->vehicles[player];
    for (i = 0; i < racers->count; i++) {
        network = SETTINGS()->network;
        if (network && !SETTINGS()->padUsed[i])
            continue;
        if (racers->ghosts != NULL) {
            if (racers->vehicles[i] == self->quad && racers->ghosts[i] != NULL) {
                QuadzillaCompass_AddRacer(self, racers->ghosts[i], 0xff808080);
                break;
            }
        } else {
            v = racers->vehicles[i];
            if (v != self->quad || g_resPackMounted != 0) {
                if (!(!network && humans <= i))
                    color = Overlay_RacerColor(i);
                else
                    color = 0xffffff;
                QuadzillaCompass_AddRacer(self, v, color);
            }
        }
    }
    if (markerCount > 0) {
        self->markerCount = markerCount;
        self->markers = (ScreenObject **)Mem_Calloc(self->markerCount, 4, kFile, 3645);
        for (i = 0; i < self->markerCount; i++) {
            p = Mem_New(0x4c, kFile, 3649);
            if (p != NULL)
                p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
            self->markers[i] = (__typeof__(self->markers[i]))p;
            QuadzillaOverlayManager_UseTexture(self->base.manager, marker);
            ScreenObject_Setup(self->markers[i], marker, 0.0f, 0.0f, 1);
        }
    }
    self->range = range;
    players = SETTINGS()->players;
    if (1 < players)
        QuadzillaCompass_SetScale(self, (players == 2) ? 0.75f : 0.67f);
    return self;
}

/* 0x002e6cc0 (180 B) quad listed, its icon colored color */
void QuadzillaCompass_AddRacer(QuadzillaCompass *self, QuadzillaVehicle *quad, u32 color)
{
    char name[0x40];
    void *p;
    s32 n;

    ContainerList_Vehicle_Add(&self->racers, quad);
    n = self->racers.count - 1;
    p = Mem_New(0x4c, kFile, 3680);
    if (p != NULL)
        p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
    self->icons[n] = (ScreenObject *)p;
    strcpy(name, "RadarIcon_Racer");
    QuadzillaOverlayManager_UseTexture(self->base.manager, name);
    ScreenObject_Setup(self->icons[n], name, 0.0f, 0.0f, 1);
    self->icons[n]->field_14 = color;
}

/* 0x002e6d80 (68 B) vtable slot 27: centred on (x, y) */
void QuadzillaCompass_Place(QuadzillaCompass *self, s32 x, s32 y)
{
    float fx = (float)x;
    float fy = (float)y;

    VEC2_SET(&self->center, fx, fy);
    VEC2_SET(self->dial, fx, fy);
    __typeof__(self->dial) h0 = self->dial;
    h0->pivotX = fx;
    h0->pivotY = fy;
    VEC2_SET(self->needle, fx, fy);
}

/* 0x002e6dd0 (176 B) everything scaled by scale (the rim's radius 33 x
   scale) */
void QuadzillaCompass_SetScale(QuadzillaCompass *self, float scale)
{
    s32 i;

    self->dial->field_2c = scale;
    self->needle->field_2c = scale;
    self->radius = (scale * 66.0f) / 2.0f;
    self->unitsPerPixel = self->range / self->radius;
    i = 0;
    do {
        if (self->icons[i] != NULL)
            self->icons[i]->field_2c = scale;
        i++;
    } while (i < 5);
    for (i = 0; i < self->markerCount; i++) {
        if (self->markers[i] != NULL)
            self->markers[i]->field_2c = scale;
    }
}

/* |v| (sqrt.s) (inlined) */
static inline float Compass_Len(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* the angle (radians) from a to b about the y axis, both flat and unit
   (inlined) */
static inline float Compass_Bearing(const Vec4 *a, const Vec4 *b, Vec4 *c)
{
    float angle = FastAcos(Dot3(a, b));

    Cross3(c, a, b);                            /* the caller's (one for every use) */
    if (c->y < 0.0f)
        angle = -angle;
    return angle;
}

/* where something at d (from the player) shows: dist pixels out (the
   bearing from heading) (inlined) */
static inline void Compass_Spot(QuadzillaCompass *self, const Vec4 *heading, Vec4 *d, float dist,
                                float *x, float *y, Vec4 *cross, float *s, float *c)
{
    d->y = 0.0f;
    Normalize3(d);
    PolySinCos(Compass_Bearing(heading, d, cross), s, c);
    *x = self->center.x + dist * *s;
    *y = self->center.y - dist * *c;
}

/* min(a, b) stored straight into dst (the FMIN asm on a named local) */
#define FMIN_TO(dst, a, b) \
    __asm__ __volatile__("min.s $f8, %0, %1\n" "nop\n" "swc1 $f8, 0(%2)\n" : : "f"(a), "f"(b), "r"(&(dst)) : "memory")

/* 0x002e6e80 (1780 B) vtable slot 16: when drawn, the dial turned to the
   player's heading, the needle, the active racers' icons and the targets'
   markers by their bearing (at most the rim away), and, in an enduro, the
   next gate's marker (within the rim) turned the gate's way */
int QuadzillaCompass_Render3D(QuadzillaCompass *self)
{
    QuadzillaVehicle *me;
    QuadzillaVehicle *them;
    GateClass *gate;
    ScreenObject *m;
    Vec4 heading;
    Vec4 cross;
    Vec4 d;
    const Vec4 *t;
    float c;
    float s;
    float facing;
    float dist;
    float turn;
    float x;
    float y;
    s32 i;

    if (!(self->base.flags & OVF_DRAWN))
        return 1;
    Vec4_Default(&heading);
    Vec4_Default(&cross);
    heading = self->quad->dir;
    heading.y = 0.0f;
    Normalize3(&heading);
    facing = FastAcos(Dot3(&heading, &s_axisZ));
    Cross3(&cross, &heading, &s_axisZ);
    if (cross.y < 0.0f)
        facing = -facing;
    self->dial->angle = facing;
    Vec4_Default(&d);
    ScreenObject_Draw(self->dial);
    ScreenObject_Draw(self->needle);
    for (i = 0; i < self->racers.count; i++) {
        if (!(ContainerList_Vehicle_Get(&self->racers, i)->base.base.base.flags & GOFLAG_ACTIVE))
            continue;
        d = Vec4Diff(ContainerList_Vehicle_Get(&self->racers, i)->pos, self->quad->pos);
        {
            float m;

            FMIN_TO(m, Compass_Len(&d) / self->unitsPerPixel, self->radius);
            Compass_Spot(self, &heading, &d, m, &x, &y, &cross, &s, &c);
        }
        VEC2_SET(self->icons[i], x, y);
        ScreenObject_Draw(self->icons[i]);
    }
    for (i = 0; i < self->targets.count; i++) {
        d = Vec4Diff(*ContainerList_Point_Get(&self->targets, i), self->quad->pos);
        {
            float m;

            FMIN_TO(m, Compass_Len(&d) / self->unitsPerPixel, self->radius);
            Compass_Spot(self, &heading, &d, m, &x, &y, &cross, &s, &c);
        }
        VEC2_SET(self->markers[i], x, y);
        ScreenObject_Draw(self->markers[i]);
    }
    if (self->waypoints != NULL && *self->waypoints != NULL) {
        me = self->quad;
        gate = ((RaceRecord *)me->base.base.driver)->nextGate;
        d = Vec4Diff(gate->pos, me->pos);
        dist = Compass_Len(&d) / self->unitsPerPixel;
        if (dist < self->radius) {
            Compass_Spot(self, &heading, &d, dist, &x, &y, &cross, &s, &c);
            turn = facing - Compass_Bearing(&gate->dir, &s_axisZ, &cross);
            m = self->markers[0];
            VEC2_SET(m, x, y);
            m = self->markers[0];
            m->pivotX = x;
            m->pivotY = y;
            self->markers[0]->angle = turn;
            ScreenObject_Draw(self->markers[0]);
        }
    }
    return 1;
}

/* 0x002e7580 (8 B) pos shown (the tag ball's) */
int QuadzillaCompass_AddTarget(GameObject *self, const Vec4 *pos)
{
    return ContainerList_Point_Add(&((QuadzillaCompass *)self)->targets, pos);
}

/* 0x002e7590 (120 B) the targets the treasures' (ContainerList<TreasureTarget
   *>) triggers */
void QuadzillaCompass_SetTargets(QuadzillaCompass *c, ContainerList *targets)
{
    TreasureTarget *t;
    s32 i;

    ContainerList_Point_Clear(&c->targets);
    for (i = 0; i < targets->count; i++) {
        t = ContainerList_Target_Get(targets, i);
        ContainerList_Point_Add(&c->targets, &t->trigger->object->position);
    }
}

/* 0x002e7610 (196 B) the targets the scene's triggers named "...hill..." */
void QuadzillaCompass_AddHills(QuadzillaCompass *c, KingOfTheHillEvent *event)
{
    ToyList *triggers;
    s32 i;

    ContainerList_Point_Clear(&c->targets);
    for (i = 0; triggers = event->base.scene->base.triggers, i < triggers->count; i++) {
        if (strstr(strlwr(((BasicTrigger *)triggers->items[i])->name), "hill") != NULL)
            ContainerList_Point_Add(&c->targets,
                                    &((BasicTrigger *)event->base.scene->base.triggers->items[i])
                                         ->object->position);
    }
}

/* 0x002e76e0 (184 B) the hills' markers in their holders' colors (white
   none) */
void QuadzillaCompass_ColorHills(GameObject *self, KingOfTheHillEvent *event)
{
    QuadzillaCompass *c = (QuadzillaCompass *)self;
    u32 color;
    s32 owner;
    s32 i;

    for (i = 0; i < event->hillCount; i++) {
        owner = event->hills[i].owner;
        switch (owner) {
        case 0:
            color = 0xff0000;
            break;
        case 1:
            color = 0xff;
            break;
        case 2:
            color = 0xff00;
            break;
        case 3:
            color = 0xffff00;
            break;
        default:
            color = 0xffffff;
            break;
        }
        c->markers[i]->field_14 = color;
    }
}

/* 0x002e77a0 (72 B) the enduro's course: its next gate shown */
void QuadzillaCompass_SetWaypoints(GameObject *self, EnduroRaceEvent *event)
{
    QuadzillaCompass *c = (QuadzillaCompass *)self;
    Waypoint *w;

    c->waypoints = &event->waypoints;
    w = *c->waypoints;
    if (w != NULL)
        for (; w != NULL; w = w->next)
            ;
}

/* 0x002e77f0 (212 B) unless the objective is done, the targets the
   active triggers named "cherry..." */
void QuadzillaCompass_AddCherries(QuadzillaCompass *c, QuadzillaEvent *event)
{
    BasicTrigger *trigger;
    ToyList *triggers;
    s32 i;

    ContainerList_Point_Clear(&c->targets);
    if (EVENT_OBJECTIVE_DONE(event) != 0)
        return;
    for (i = 0; triggers = event->scene->base.triggers, i < triggers->count; i++) {
        if (strncasecmp(((BasicTrigger *)triggers->items[i])->name, "cherry", 6) != 0)
            continue;
        trigger = (BasicTrigger *)event->scene->base.triggers->items[i];
        if (trigger->object->base.flags & GOFLAG_ACTIVE)
            ContainerList_Point_Add(&c->targets, &trigger->object->position);
    }
}

/* 0x002e78d0 (12 B) trigger's position no longer shown */
void QuadzillaCompass_RemoveTarget(GameObject *self, TriggerObject *trigger)
{
    ContainerList_Point_Remove(&((QuadzillaCompass *)self)->targets, &trigger->position);
}

/* ---- QuadzillaCountdownOverlay ---- */

/* 0x002e78e0 (84 B) */
QuadzillaCountdownOverlay *QuadzillaCountdownOverlay_ctor(QuadzillaCountdownOverlay *self,
                                                          GameObject *manager, int active)
{
    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaCountdownOverlay_vtable;
    self->light = 0;
    self->dirty = 0;
    self->goTime = 0.0f;
    self->redOn = -1;
    self->redOff = -1;
    self->greenOn = -1;
    self->greenOff = -1;
    return self;
}

/* 0x002e7940 (96 B) */
QuadzillaCountdownOverlay *QuadzillaCountdownOverlay_dtor(QuadzillaCountdownOverlay *self,
                                                          short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QuadzillaCountdownOverlay_vtable;
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e79a0 (860 B) the section's parts (kind 2); the lamps' materials
   found among the pictures' ("textures\321ron", "...roff", "...gon",
   "...goff"); the manager's "beep01.vag" and "go.vag" made once */
QuadzillaCountdownOverlay *QuadzillaCountdownOverlay_Load(QuadzillaCountdownOverlay *self,
                                                          ParameterBlock *pb,
                                                          const char *section)
{
    char name[0x110];
    OverlayParts *parts;
    s32 i;

    if (self->base.kind == -1)
        self->base.kind = 2;
    QuadzillaOverlay_Load(&self->base, pb, section, -1);
    for (i = 0; parts = self->base.parts, i < parts->pictureCount; i++) {
        strcpy(name, g_materialTable->entries[(*parts->pictures[i]->object->geom)->materialId].name);
        if (stricmp(name, "textures\\321gon") == 0)
            self->greenOn = (*self->base.parts->pictures[i]->object->geom)->materialId;
        else if (stricmp(name, "textures\\321goff") == 0)
            self->greenOff = (*self->base.parts->pictures[i]->object->geom)->materialId;
        else if (stricmp(name, "textures\\321ron") == 0)
            self->redOn = (*self->base.parts->pictures[i]->object->geom)->materialId;
        else if (stricmp(name, "textures\\321roff") == 0)
            self->redOff = (*self->base.parts->pictures[i]->object->geom)->materialId;
    }
    OVERLAY_MAKE_SOUND(OVM_BEEP(self->base.manager), "beep01.vag", 1, 4052);
    OVERLAY_MAKE_SOUND(OVM_GO(self->base.manager), "go.vag", 1, 4064);
    self->dirty = 1;
    return self;
}

/* a lamp (picture i) given material (inlined) */
static inline void Countdown_SetLamp(QuadzillaCountdownOverlay *self, s32 i, s32 material)
{
    PSXSurfaceGeometry *g = *self->base.parts->pictures[i]->object->geom;

    if (g != NULL)
        GEOM_REPLACE_MATERIAL(g, material);
}

/* the lamps: reds lit from the first, the green last */
#define Countdown_SetLamps(self, red1, red2, red3, green) \
    do { \
    Countdown_SetLamp((self), 0, (red1)); \
    Countdown_SetLamp((self), 1, (red2)); \
    Countdown_SetLamp((self), 2, (red3)); \
    Countdown_SetLamp((self), 3, (green)); \
    } while (0)

/* 0x002e7d00 (1216 B) vtable slot 15: the lamps set for the light (a beep
   with each red, "go.vag" and 1 s more with the green); the overlay's */
int QuadzillaCountdownOverlay_RenderPre3D(QuadzillaCountdownOverlay *self)
{
    if (self->dirty != 0) {
        switch (self->light) {
        case 0:
            Countdown_SetLamps(self, self->redOff, self->redOff, self->redOff, self->greenOff);
            break;
        case 1:
            Countdown_SetLamps(self, self->redOn, self->redOff, self->redOff, self->greenOff);
            SOUND_PLAY(OVM_BEEP(self->base.manager));
            break;
        case 2:
            Countdown_SetLamps(self, self->redOn, self->redOn, self->redOff, self->greenOff);
            SOUND_PLAY(OVM_BEEP(self->base.manager));
            break;
        case 3:
            Countdown_SetLamps(self, self->redOn, self->redOn, self->redOn, self->greenOff);
            SOUND_PLAY(OVM_BEEP(self->base.manager));
            break;
        case 4:
            Countdown_SetLamps(self, self->redOn, self->redOn, self->redOn, self->greenOn);
            self->goTime = 1.0f;
            SOUND_PLAY(OVM_GO(self->base.manager));
            break;
        }
        self->dirty = 0;
        RetrieveTweak_Run(NULL);
    }
    return QuadzillaOverlay_RenderPre3D(&self->base);
}

/* 0x002e81c0 (16 B) vtable slot 4: the lamps out at the next show */
void QuadzillaCountdownOverlay_Deactivate(QuadzillaCountdownOverlay *self)
{
    self->light = 0;
    self->dirty = 1;
    GameObject_Deactivate(&self->base.base);
}

/* 0x002e81d0 (32 B) light (0 .. 4) shown */
void QuadzillaCountdownOverlay_SetLight(GameObject *self, s32 light)
{
    QuadzillaCountdownOverlay *c = (QuadzillaCountdownOverlay *)self;

    if (c->light != light) {
        c->light = light;
        c->dirty = 1;
    }
}

/* 0x002e81f0 (112 B) vtable slot 12: hidden 1 s after the green */
int QuadzillaCountdownOverlay_Tick(QuadzillaCountdownOverlay *self, float dt)
{
    if (self->goTime > 0.0f) {
        self->goTime -= dt;
        if (self->goTime <= 0.0f)
            GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&self->base.base);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* ---- QuadzillaLapTimeHistoryOverlay ---- */

/* 0x002e8260 (188 B) */
QuadzillaLapTimeHistoryOverlay *QuadzillaLapTimeHistoryOverlay_ctor(
    QuadzillaLapTimeHistoryOverlay *self, GameObject *manager, int active)
{
    s32 i;

    QuadzillaDisplayOverlay_ctor(&self->base, manager, active);
    self->base.base.base.vptr = QuadzillaLapTimeHistoryOverlay_vtable;
    for (i = 0; i < 6; i++) {
        self->laps[i].lap = 0;
        self->laps[i].player = 0;
        self->labels[i] = NULL;
        self->times[i] = NULL;
    }
    self->count = 0;
    self->hideGroup = -1;
    self->bestColor = 0xffff00;
    self->color = 0;
    self->recolor = 0;
    self->othersBack = 1;
    return self;
}

/* 0x002e8320 (96 B) */
QuadzillaLapTimeHistoryOverlay *QuadzillaLapTimeHistoryOverlay_dtor(
    QuadzillaLapTimeHistoryOverlay *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = QuadzillaLapTimeHistoryOverlay_vtable;
        QuadzillaDisplayOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e8380 (564 B) the display overlay read (kind 6); the split texts
   (QuadzillaUI_SplitTime) given player's laps, their colour taken, the
   texts without a value the labels; "OverlayToHide", and the
   "OverlayObject-<n>" section's "BestLapColor" */
QuadzillaLapTimeHistoryOverlay *QuadzillaLapTimeHistoryOverlay_Load(
    QuadzillaLapTimeHistoryOverlay *self, ParameterBlock *pb, const char *section, s32 player)
{
    char name[0x110];
    MenuItem *item;
    float rgb[3];
    s32 object;
    s32 labels = 0;
    s32 i;

    if (self->base.base.kind == -1)
        self->base.base.kind = 6;
    QuadzillaDisplayOverlay_Load(&self->base, pb, section, player);
    for (i = 0; i < self->base.base.parts->textCount; i++) {
        item = self->base.base.parts->texts[i];
        if (item->valueFn == QuadzillaUI_SplitTime) {
            self->times[self->count] = item;
            if (self->color == 0)
                self->color = STEXT_DO(self->base.base.parts->texts[i]->text, STEXT_SLOT_GET_COLOR,
                                       u32 (*)(ScreenText *))(self->base.base.parts->texts[i]->text);
            self->laps[self->count].player = player;
            self->base.base.parts->texts[i]->valuePtr = &self->laps[self->count].player;
            self->count++;
        } else if (item->valueFn == NULL) {
            self->labels[labels++] = item;
        }
    }
    ParameterBlock_SelectSection(pb, section);
    ParameterBlock_GetInt(pb, "OverlayToHide", 0, &self->hideGroup);
    self->hideGroup--;
    ParameterBlock_GetInt(pb, "OverlayObject", 0, &object);
    snprintf(name, 0x104, "OverlayObject-%d", object);
    if (ParameterBlock_SelectSection(pb, name) &&
        ParameterBlock_GetFloats(pb, "BestLapColor", rgb, 3))
        self->bestColor = FTOI_N(rgb[2]) | (FTOI_N(rgb[0]) << 16 | FTOI_N(rgb[1]) << 8);
    return self;
}

/* 0x002e85c0 (768 B) shown at the line (5 s): the last laps' numbers
   (split screen: the runs) and times, the rest blank; every part shown;
   the "OverlayToHide" group faded out */
void QuadzillaLapTimeHistoryOverlay_Show(QuadzillaLapTimeHistoryOverlay *self)
{
    char text[0x110];
    RaceRecord *rec;
    GameObject *o;
    s32 laps;
    s32 i;
    s32 lap;

    rec = (RaceRecord *)RACERS_VEHICLES(g_overlayEvent->racers)[self->base.base.player]
              ->base.base.driver;
    if (SETTINGS()->mode == 2)
        laps = rec->runs;
    else
        laps = rec->lap;
    self->recolor = 1;
    if (self->count < laps) {
        for (i = 0; i < self->count; i++) {
            lap = i + (laps - self->count) + 1;
            snprintf(text, 0x104, "Lap %d", lap);
            STEXT_DO(self->labels[i]->text, STEXT_SLOT_SET_TEXT,
                     void (*)(ScreenText *, const char *))(self->labels[i]->text, text);
            self->laps[i].lap = lap;
            ITEM_REFRESH(self->times[i]);
        }
    } else {
        for (i = 0; i < self->count; i++) {
            if (i < laps) {
                snprintf(text, 0x104, "Lap %d", i + 1);
                STEXT_DO(self->labels[i]->text, STEXT_SLOT_SET_TEXT,
                         void (*)(ScreenText *, const char *))(self->labels[i]->text, text);
                self->laps[i].lap = i + 1;
                ITEM_REFRESH(self->times[i]);
            } else {
                STEXT_DO(self->labels[i]->text, STEXT_SLOT_SET_TEXT,
                         void (*)(ScreenText *, const char *))(self->labels[i]->text, "");
                STEXT_DO(self->times[i]->text, STEXT_SLOT_SET_TEXT,
                         void (*)(ScreenText *, const char *))(self->times[i]->text, "");
            }
        }
    }
    for (i = 0; i < self->base.base.parts->textCount; i++)
        self->base.base.parts->textShown[i] = 1;
    for (i = 0; i < self->base.base.parts->pictureCount; i++)
        self->base.base.parts->pictureShown[i] = 1;
    self->showTime = 5.0f;
    if (self->hideGroup >= 0) {
        for (i = 0; i < OVM_GROUP_SIZE(self->base.base.manager, self->hideGroup); i++) {
            o = OVM_GROUP(self->base.base.manager, self->hideGroup)[i];
            if (o != NULL)
                QuadzillaDisplayOverlay_Fade((QuadzillaDisplayOverlay *)o, 0.5f, 1);
        }
    }
}

/* 0x002e88c0 (328 B) the texts moved off to the right and hidden; the
   "OverlayToHide" group put back */
void QuadzillaLapTimeHistoryOverlay_Hide(QuadzillaLapTimeHistoryOverlay *self)
{
    MenuItem *item;
    GameObject *o;
    s32 i;

    for (i = 0; i < self->base.base.parts->textCount; i++) {
        item = self->base.base.parts->texts[i];
        STEXT_DO(item->text, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))(
            item->text, 200.0f + ((float)self->base.base.x + item->offsetX),
            (float)self->base.base.y + item->offsetY);
        STEXT_DO(self->base.base.parts->texts[i]->text, STEXT_SLOT_25, void (*)(ScreenText *))(
            self->base.base.parts->texts[i]->text);
        self->base.base.parts->textShown[i] = 0;
    }
    self->showTime = 0.0f;
    self->othersBack = 1;
    if (self->hideGroup >= 0) {
        for (i = 0; i < OVM_GROUP_SIZE(self->base.base.manager, self->hideGroup); i++) {
            o = OVM_GROUP(self->base.base.manager, self->hideGroup)[i];
            if (o != NULL)
                QuadzillaDisplayOverlay_Restore((QuadzillaDisplayOverlay *)o);
        }
    }
}

/* the parts placed dx to the right of their place (inlined) */
#define LapTimes_PlaceAt(self, dx) \
    do { \
    MenuItem *item; \
 \
    for (i = 0; i < (self)->base.base.parts->textCount; i++) { \
        item = (self)->base.base.parts->texts[i]; \
        STEXT_DO(item->text, STEXT_SLOT_SET_POS, void (*)(ScreenText *, float, float))( \
            item->text, (float)(dx) + ((float)(self)->base.base.x + item->offsetX), \
            (float)(self)->base.base.y + item->offsetY); \
        STEXT_DO((self)->base.base.parts->texts[i]->text, STEXT_SLOT_25, void (*)(ScreenText *))( \
            (self)->base.base.parts->texts[i]->text); \
    } \
    for (i = 0; i < (self)->base.base.parts->pictureCount; i++) \
        OverlayPicture_Place((self)->base.base.parts->pictures[i], (self)->base.base.x + (dx), \
                             (self)->base.base.y); \
    } while (0)

/* 0x002e8a10 (1064 B) vtable slot 12: while shown, slid in from 200 to
   the right over the first second, held, slid out over the last (the
   hidden group fading back in its last half second), then hidden; the
   display overlay's */
int QuadzillaLapTimeHistoryOverlay_Tick(QuadzillaLapTimeHistoryOverlay *self, float dt)
{
    GameObject *o;
    float t;
    s32 i;
    s32 off;

    if (self->showTime > 0.0f) {
        t = self->showTime - dt;
        self->showTime = t;
        if (t >= 4.0f) {
            s32 dx = (s32)((t - 4.0f) * 200.0f);

            LapTimes_PlaceAt(self, dx);
        } else if (t >= 1.0f) {
            LapTimes_PlaceAt(self, 0);
            self->othersBack = 0;
        } else {
            s32 dx;

            dx = (s32)((1.0f - t) * 200.0f);
            if (self->hideGroup >= 0 && self->othersBack == 0 && t < 0.5f) {
                for (i = 0, off = 0; i < OVM_GROUP_SIZE(self->base.base.manager, self->hideGroup); off += 4, i++) {
                    o = *(GameObject **)((u8 *)OVM_GROUP(self->base.base.manager, self->hideGroup) + off);
                    if (o != NULL)
                        QuadzillaDisplayOverlay_Fade((QuadzillaDisplayOverlay *)o,
                                                     self->showTime, 0);
                }
                self->othersBack = 1;
            }
            LapTimes_PlaceAt(self, dx);
        }
        if (self->showTime <= 0.0f)
            QuadzillaLapTimeHistoryOverlay_Hide(self);
    }
    return QuadzillaDisplayOverlay_Tick(&self->base, dt);
}

/* 0x002e8e40 (312 B) vtable slot 15: after a Show, the best lap's label
   and time in its colour, the rest in the texts'; the display
   overlay's */
int QuadzillaLapTimeHistoryOverlay_RenderPre3D(QuadzillaLapTimeHistoryOverlay *self)
{
    s32 i;
    RaceRecord *rec;

    rec = (RaceRecord *)RACERS_VEHICLES(g_overlayEvent->racers)[self->base.base.player]
              ->base.base.driver;
    if (self->recolor != 0) {
        for (i = 0; i < self->count; i++) {
            if (self->laps[i].lap == rec->bestLapNo + 1) {
                STEXT_DO(self->labels[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                    self->labels[i]->text, self->bestColor);
                STEXT_DO(self->times[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                    self->times[i]->text, self->bestColor);
            } else {
                STEXT_DO(self->labels[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                    self->labels[i]->text, self->color);
                STEXT_DO(self->times[i]->text, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(
                    self->times[i]->text, self->color);
            }
        }
        self->recolor = 0;
    }
    return QuadzillaDisplayOverlay_RenderPre3D(&self->base);
}

/* ---- QuadzillaSignageOverlay ---- */

/* 0x002e8f80 (148 B) */
QuadzillaSignageOverlay *QuadzillaSignageOverlay_ctor(QuadzillaSignageOverlay *volatile self,
                                                      GameObject *manager, int active)
{
    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaSignageOverlay_vtable;
    ContainerList_Parts_ctor(&self->signs);
    ContainerList_Int_ctor(&self->waiting);
    ContainerList_Parts_Init(&self->signs, 1, 0x10);
    ContainerList_Int_Init(&self->waiting, 1, 0x10);
    self->current = -1;
    self->priorities = NULL;
    self->time = -1.0f;
    return self;
}

/* 0x002e9020 (228 B) the signs' parts deleted (the overlay's parts one
   of them) */
QuadzillaSignageOverlay *QuadzillaSignageOverlay_dtor(QuadzillaSignageOverlay *self, short flag)
{
    OverlayParts *parts;

    if (self != NULL) {
        self->base.base.vptr = QuadzillaSignageOverlay_vtable;
        if (self->priorities != NULL)
            Mem_Delete(self->priorities);
        while (self->signs.count != 0) {
            parts = ContainerList_Parts_Get(&self->signs, 0);
            ContainerList_Parts_RemoveAt(&self->signs, 0);
            OverlayParts_dtor(parts, 1);
        }
        self->base.parts = NULL;
        if (&self->waiting != NULL)                  /* ~ContainerList, inlined */
            Mem_FreeUntagged(self->waiting.items);
        if (&self->signs != NULL)
            Mem_FreeUntagged(self->signs.items);
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the picture's colour (inlined) */
static inline void Sign_SetColor(__typeof__(((OverlayPicture *)0)->object) o, u32 c)
{
    o->field_14 = c;
}

/* 0x002e9110 (900 B) player's signs (kind 7): the section's
   "OverlayObject-<n>" section names them ("SignageName") and counts them
   ("NumSigns"); each "<name>Sign-<n>" section read as parts, with its
   "Priority" and its texts (a fixed "Text<n>Text", or a value kind
   "Text<n>Value" with its "Text<n>ValueData"); the first sign's
   background in the player's colour. NULL without the section */
QuadzillaSignageOverlay *QuadzillaSignageOverlay_Load(QuadzillaSignageOverlay *self,
                                                      ParameterBlock *pb, const char *section,
                                                      s32 player)
{
    char key[0x110];
    char text[0x110];
    char object[0x110];
    char sign[0x110];
    char name[0x104];
    MenuItem *item;
    s32 kind;
    s32 index;
    s32 count;
    s32 i;
    s32 j;

    if (self->base.kind == -1)
        self->base.kind = 7;
    self->base.player = player;
    if (!ParameterBlock_SelectSection(pb, section))
        return NULL;
    ParameterBlock_GetInt(pb, "OverlayObject", 0, &index);
    snprintf(object, 0x104, "OverlayObject-%d", index);
    self->base.index = index - 1;
    ParameterBlock_SelectSection(pb, object);
    ParameterBlock_GetString(pb, "SignageName", "", name, 0x104);
    ParameterBlock_GetInt(pb, "NumSigns", 0, &count);
    if (count != 0)
        self->priorities = (s32 *)Mem_Calloc(count, 4, kFile, 4448);
    for (i = 0; i < count; i++) {
        snprintf(sign, 0x104, "%sSign-%d", name, i + 1);
        QuadzillaOverlay_Read(&self->base, pb, sign);
        ParameterBlock_GetInt(pb, "Priority", 0, &self->priorities[i]);
        for (j = 0; j < self->base.parts->textCount; j++) {
            snprintf(key, 0x104, "Text%dValue", j + 1);
            ParameterBlock_GetInt(pb, key, -1, &kind);
            if (!(kind < 0))
        {
                MenuValueText_SetValue(self->base.parts->texts[j], kind);
                snprintf(key, 0x104, "Text%dValueData", j + 1);
                ParameterBlock_GetInt(pb, key, -1, &self->base.parts->texts[j]->value);
                if (self->base.parts->texts[j]->value != -1)
                    self->base.parts->texts[j]->valuePtr = &self->base.parts->texts[j]->value;
            }
    else
        {
                snprintf(key, 0x104, "Text%dText", j + 1);
                ParameterBlock_GetString(pb, key, "", text, -1);
                STEXT_DO(self->base.parts->texts[j]->text, STEXT_SLOT_SET_TEXT,
                         void (*)(ScreenText *, const char *))(self->base.parts->texts[j]->text,
                                                              text);
            }
        }
        ContainerList_Parts_Add(&self->signs, self->base.parts);
    }
    self->current = count;
    switch (self->base.player) {
    case 0:
        Sign_SetColor(ContainerList_Parts_Get(&self->signs, 3)->pictures[0]->object, 0x8c0000);
        break;
    case 1:
        Sign_SetColor(ContainerList_Parts_Get(&self->signs, 3)->pictures[0]->object, 0xb4);
        break;
    case 2:
        Sign_SetColor(ContainerList_Parts_Get(&self->signs, 3)->pictures[0]->object, 0xa000);
        break;
    case 3:
        Sign_SetColor(ContainerList_Parts_Get(&self->signs, 3)->pictures[0]->object, 0x8c8c00);
        break;
    }
    return self;
}

/* 0x002e94a0 (112 B) vtable slot 12: a timed sign taken down when its
   time is up */
int QuadzillaSignageOverlay_Tick(QuadzillaSignageOverlay *self, float dt)
{
    if (self->time >= 0.0f) {
        self->time -= dt;
        if (self->time <= 0.0f) {
            self->time = -1.0f;
            QuadzillaSignageOverlay_HideMessage(self, self->current);
        }
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002e9510 (308 B) sign shown for seconds (-1: held) unless one of a
   higher priority is up (a held one then waits for it); a held sign
   pushed aside waits */
void QuadzillaSignageOverlay_ShowMessage(QuadzillaSignageOverlay *self, s32 sign, float seconds)
{

    if (sign < 0 || sign >= self->signs.count)
        return;
    if (!(self->base.base.flags & GOFLAG_ACTIVE) ||
        self->priorities[sign] >= self->priorities[self->current]) {
        self->base.parts = ContainerList_Parts_Get(&self->signs, sign);
        if ((self->base.base.flags & GOFLAG_ACTIVE) && sign != self->current &&
            self->time == -1.0f)
            ContainerList_Int_AddUnique(&self->waiting, self->current);
        self->current = sign;
        self->time = seconds;
        GO_CALL(self, GO_SLOT_ACTIVATE, void (*)(GameObject *))(&self->base.base);
    } else if (sign != self->current && seconds == -1.0f) {
        ContainerList_Int_AddUnique(&self->waiting, sign);
    }
}

/* 0x002e9650 (88 B) the shown sign's text line set. 0 when it has no
   such line */
int QuadzillaSignageOverlay_SetMessageText(void *selfp, s32 line, const char *text)
{
    QuadzillaSignageOverlay *self = (QuadzillaSignageOverlay *)selfp;

    if (!(line < self->base.parts->textCount))
        return 0;
    STEXT_DO(self->base.parts->texts[line]->text, STEXT_SLOT_SET_TEXT,
             void (*)(ScreenText *, const char *))(self->base.parts->texts[line]->text, text);
    return 1;
}

/* 0x002e96b0 (304 B) sign taken down: the waiting sign of the highest
   priority shown instead, or the overlay hidden (in a network game, out
   of the manager's list); a waiting sign no longer waits */
void QuadzillaSignageOverlay_HideMessage(void *selfp, s32 sign)
{
    s32 best;
    s32 next;
    s32 w;
    s32 i;
    QuadzillaSignageOverlay *self = (QuadzillaSignageOverlay *)selfp;

    if (sign < 0 || sign >= self->signs.count)
        return;
    if (!(sign != self->current)) {
        if (self->waiting.count != 0) {
            best = 0;
            for (i = 0; i < self->waiting.count; i++) {
                w = ContainerList_Int_Get(&self->waiting, i);
                if (!(self->priorities[w] < best)) {
                    best = self->priorities[w];
                    next = w;
                }
            }
            self->base.parts = ContainerList_Parts_Get(&self->signs, next);
            self->current = next;
            ContainerList_Int_Remove(&self->waiting, next);
        } else {
            GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&self->base.base);
            if (SETTINGS()->network)
                PtrList_Remove(OVM_SHOWN(self->base.manager), self);
        }
    } else {
        ContainerList_Int_Remove(&self->waiting, sign);
    }
}

/* 0x002e97f0 (56 B) every sign taken down */
void QuadzillaSignageOverlay_HideMessages(void *selfp)
{
    QuadzillaSignageOverlay *self = (QuadzillaSignageOverlay *)selfp;

    ContainerList_Int_Clear(&self->waiting);
    GO_CALL(self, GO_SLOT_DEACTIVATE, void (*)(GameObject *))(&self->base.base);
}

/* 0x002e9830 (240 B) vtable slot 27: every sign's parts placed at (x, y) */
void QuadzillaSignageOverlay_Place(QuadzillaSignageOverlay *self, s32 x, s32 y)
{
    s32 j;
    s32 i;
    OverlayParts *parts;

    self->base.x = x;
    self->base.y = y;
    for (i = 0; i < self->signs.count; i++) {
        parts = ContainerList_Parts_Get(&self->signs, i);
        for (j = 0; j < parts->pictureCount; j++)
            OverlayPicture_Place(parts->pictures[j], self->base.x, self->base.y);
        for (j = 0; j < parts->textCount; j++)
            MenuValueText_Place(parts->texts[j], self->base.x, self->base.y);
    }
}

/* ---- QuadzillaControllerOverlay ---- */

/* 0x002e9920 (100 B) */
QuadzillaControllerOverlay *QuadzillaControllerOverlay_ctor(QuadzillaControllerOverlay *self,
                                                            GameObject *manager, int active)
{
    QuadzillaOverlay_ctor(&self->base, manager, active);
    self->base.base.vptr = QuadzillaControllerOverlay_vtable;
    self->circle = -1;
    self->square = -1;
    self->triangle = -1;
    self->cross = -1;
    self->l1 = -1;
    self->l2 = -1;
    self->r1 = -1;
    self->r2 = -1;
    self->stickPreload = -1;
    self->stickPitch = -1;
    self->stickLeft = -1;
    return self;
}

/* 0x002e9990 (96 B) */
QuadzillaControllerOverlay *QuadzillaControllerOverlay_dtor(QuadzillaControllerOverlay *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QuadzillaControllerOverlay_vtable;
        QuadzillaOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002e99f0 (668 B) the section's parts (kind 8); the buttons' and the
   stick's pictures found by their materials, the stick's hidden and
   animated */
QuadzillaControllerOverlay *QuadzillaControllerOverlay_Load(QuadzillaControllerOverlay *self,
                                                            ParameterBlock *pb,
                                                            const char *section, s32 player)
{
    char name[0x110];
    OverlayParts *parts;
    s32 i;

    if (self->base.kind == -1)
        self->base.kind = 8;
    QuadzillaOverlay_Load(&self->base, pb, section, player);
    for (i = 0; parts = self->base.parts, i < parts->pictureCount; i++) {
        strcpy(name, g_materialTable->entries[(*parts->pictures[i]->object->geom)->materialId].name);
        if (stricmp(name, "textures\\tr_circle") == 0) {
            self->circle = i;
        } else if (stricmp(name, "textures\\tr_square") == 0) {
            self->square = i;
        } else if (stricmp(name, "textures\\tr_triangle") == 0) {
            self->triangle = i;
        } else if (stricmp(name, "textures\\tr_x") == 0) {
            self->cross = i;
        } else if (stricmp(name, "textures\\tr_l1") == 0) {
            self->l1 = i;
        } else if (stricmp(name, "textures\\tr_l2") == 0) {
            self->l2 = i;
        } else if (stricmp(name, "textures\\tr_r1") == 0) {
            self->r1 = i;
        } else if (stricmp(name, "textures\\tr_r2") == 0) {
            self->r2 = i;
        } else if (stricmp(name, "textures\\tr_leftanalogstick_preload_full") == 0) {
            self->stickPreload = i;
            self->base.parts->pictureShown[i] = 0;
            ScreenObject_HookAnim(self->base.parts->pictures[i]->object);
        } else if (stricmp(name, "textures\\tr_leftanalogstick_left") == 0) {
            self->stickLeft = i;
            self->base.parts->pictureShown[i] = 0;
            ScreenObject_HookAnim(self->base.parts->pictures[i]->object);
        } else if (stricmp(name, "textures\\tr_leftanalogstick_pitch") == 0) {
            self->stickPitch = i;
            self->base.parts->pictureShown[i] = 0;
            ScreenObject_HookAnim(self->base.parts->pictures[i]->object);
        }
    }
    return self;
}

#define PAD_SHOWN(c, idx)       ((c)->base.parts->pictureShown[idx])

/* 0x002e9c90 (964 B) vtable slot 12: the buttons lit by the player's quad
   and rider - the cross with the gas on going forward, the square braking
   in neutral (both reversing), the circle, the triangle and L1 by the
   trick held; the shoulder buttons off */
int QuadzillaControllerOverlay_Tick(QuadzillaControllerOverlay *self, float dt)
{
    QuadzillaVehicle *quad;
    s32 trick;

    quad = RACERS_VEHICLES(((QuadzillaEvent *)GAME()->event)->racers)[self->base.player];
    if (!(FABSF((quad->base.base.engine)->field_4c - 1.0f) >= 0.001f || (quad->base.base.engine)->throttle <= 0.001f))
        {
        PAD_SHOWN(self, self->square) = 0;
        PAD_SHOWN(self, self->cross) = 1;
    }
    else
        {
        if (FABSF(quad->base.base.engine->field_4c) < 0.001f) {
            PAD_SHOWN(self, self->square) = 1;
            PAD_SHOWN(self, self->cross) = 0;
        } else if (FABSF(quad->base.base.engine->field_4c + 1.0f) < 0.001f) {
            PAD_SHOWN(self, self->square) = 1;
            PAD_SHOWN(self, self->cross) = 1;
        } else {
            PAD_SHOWN(self, self->square) = 0;
            PAD_SHOWN(self, self->cross) = 0;
        }
    }
    switch (((QuadzillaRider *)quad->rider)->trick) {
    case 0: case 1: case 2: case 3: case 8: case 9: case 10: case 0xb:
    case 0xc: case 0xd: case 0xe: case 0xf: case 0x14: case 0x15: case 0x16: case 0x17:
        PAD_SHOWN(self, self->circle) = 1;
        break;
    default:
        PAD_SHOWN(self, self->circle) = 0;
        break;
    }
    switch (((QuadzillaRider *)quad->rider)->trick) {
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 0xb:
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17:
        PAD_SHOWN(self, self->triangle) = 1;
        break;
    default:
        PAD_SHOWN(self, self->triangle) = 0;
        break;
    }
    trick = ((QuadzillaRider *)quad->rider)->trick;
    if (!(trick < 0xc || 0x17 < trick))
        PAD_SHOWN(self, self->l1) = 1;
    else
        PAD_SHOWN(self, self->l1) = 0;
    PAD_SHOWN(self, self->l2) = 0;
    PAD_SHOWN(self, self->r1) = 0;
    PAD_SHOWN(self, self->r2) = 0;
    return GameObject_Tick(&self->base.base, dt);
}

/* a stick's picture index (inlined) */
static inline s32 Pad_Stick(QuadzillaControllerOverlay *self, s32 stick)
{
    if (stick == PAD_STICK_PITCH)
        return self->stickPitch;
    if (stick == PAD_STICK_PRELOAD)
        return self->stickPreload;
    return self->stickLeft;
}

/* 0x002ea060 (220 B) a stick's picture shown or not, its animation
   restarted */
void QuadzillaControllerOverlay_ShowStick(GameObject *selfp, s32 stick, s32 on)
{
    switch (stick) {
    case PAD_STICK_LEFT:
        PAD_SHOWN(((QuadzillaControllerOverlay *)selfp), ((QuadzillaControllerOverlay *)selfp)->stickLeft) = on;
        ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickLeft]->object->animState = 2;
        break;
    case PAD_STICK_PRELOAD:
        PAD_SHOWN(((QuadzillaControllerOverlay *)selfp), ((QuadzillaControllerOverlay *)selfp)->stickPreload) = on;
        ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickPreload]->object->animState = 2;
        break;
    case PAD_STICK_PITCH:
        PAD_SHOWN(((QuadzillaControllerOverlay *)selfp), ((QuadzillaControllerOverlay *)selfp)->stickPitch) = on;
        ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickPitch]->object->animState = 2;
        break;
    }
}

/* 0x002ea140 (284 B) a stick's animation frozen or let run */
void QuadzillaControllerOverlay_FreezeStick(GameObject *selfp, s32 stick, s32 frozen)
{
    switch (stick) {
    case PAD_STICK_LEFT:
        if (frozen)
            ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickLeft]->object->animState = 1;
        else
            ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickLeft]->object->animState = 0;
        break;
    case PAD_STICK_PRELOAD:
        if (frozen)
            ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickPreload]->object->animState = 1;
        else
            ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickPreload]->object->animState = 0;
        break;
    case PAD_STICK_PITCH:
        if (frozen)
            ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickPitch]->object->animState = 1;
        else
            ((QuadzillaControllerOverlay *)selfp)->base.parts->pictures[((QuadzillaControllerOverlay *)selfp)->stickPitch]->object->animState = 0;
        break;
    }
}

/* 0x002ea260 (368 B) every button and stick hidden, the sticks'
   animations restarted */
void QuadzillaControllerOverlay_Reset(GameObject *selfp)
{
    QuadzillaControllerOverlay *self = (QuadzillaControllerOverlay *)selfp;

    PAD_SHOWN(self, self->circle) = 0;
    PAD_SHOWN(self, self->square) = 0;
    PAD_SHOWN(self, self->triangle) = 0;
    PAD_SHOWN(self, self->cross) = 0;
    PAD_SHOWN(self, self->l1) = 0;
    PAD_SHOWN(self, self->l2) = 0;
    PAD_SHOWN(self, self->r1) = 0;
    PAD_SHOWN(self, self->r2) = 0;
    PAD_SHOWN(self, self->stickPreload) = 0;
    PAD_SHOWN(self, self->stickPitch) = 0;
    PAD_SHOWN(self, self->stickLeft) = 0;
    self->base.parts->pictures[self->stickLeft]->object->animState = 2;
    self->base.parts->pictures[self->stickPreload]->object->animState = 2;
    self->base.parts->pictures[self->stickPitch]->object->animState = 2;
}

/* ---- MarkerLights ---- */

/* 0x002ea3d0 (192 B) */
MarkerLights *MarkerLights_ctor(MarkerLights *self, int active)
{
    PSXRenderableObject_ctor((SoultreeNode *)self, active);
    RO_VPTR2(self) = (void **)MarkerLights_vtable;
    RO_VPTR1(self) = MarkerLights_vtable_8;
    Vec4_Default(&self->start);
    Vec4_Default(&self->pos);
    Vec4_Default(&self->dir);
    Vec4_Default(&self->up);
    Vec4_Default(&self->side);
    self->terrain = NULL;
    self->time = 0.9f;
    self->start = s_origin;
    self->pos = s_origin;
    self->up = s_origin;
    self->side = s_origin;
    self->dir = s_axisZ;
    self->player = 0;
    self->scale = 1.0f;
    return self;
}

/* 0x002ea490 (100 B) the arrow for player, scaled by scale (not below
   0). Returns its GameObject */
GameObject *MarkerLights_Init(MarkerLights *self, const char *model, struct Terrain *terrain,
                              s32 player, float scale)
{
    self->terrain = terrain;
    self->player = player;
    self->scale = scale;
    self->scale = FMAX(0.0f, scale);
    PSXRenderableObject_Load(self, model, 0, 0);
    {
        GameObject *g = (GameObject *)self;         /* the upcast: NULL stays NULL */

        if (self != NULL)
            g = &self->base.base.node.go;
        return g;
    }
}

/* a += b over x, y, z (inlined) */
static inline V4 &operator+=(V4 &a, const V4 &b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}

/* 0x002ea500 (828 B) vtable +0xc8 (the GameObject part's Tick, through
   0x002ebb60): on along dir at 16 a second for 0.45 s, back for 0.45 s,
   then from the start again; rolled about dir half a turn a cycle;
   scaled */
int MarkerLights_Tick(MarkerLights *self, float dt)
{
    Vec4 up;
    float a;

    self->time += dt;
    if (self->time >= 0.45f) {
        if (self->time >= 0.9f) {
            self->pos = self->start;
            self->time = 0.0f;
        } else {
            *(V4 *)&self->pos += -*(const V4 *)&self->dir * (16.0f * dt);
        }
    } else {
        *(V4 *)&self->pos += *(const V4 *)&self->dir * (16.0f * dt);
    }
    a = 3.1415927f * (self->time / 0.9f);
    Vec4_Default(&up);
    *(V4 *)&up = *(const V4 *)&self->up * FastCos(a) + *(const V4 *)&self->side * FastSin(a);
    SoultreeObject_SetPositionVal((SoultreeNode *)self, &self->pos);
    SoultreeObject_SetOrientation((SoultreeNode *)self, &self->dir, &up, 1, 0, 0);
    if (self->scale != 1.0f) {
        self->base.base.node.local[0].x *= self->scale;
        self->base.base.node.local[0].y *= self->scale;
        self->base.base.node.local[0].z *= self->scale;
        self->base.base.node.local[1].x *= self->scale;
        self->base.base.node.local[1].y *= self->scale;
        self->base.base.node.local[1].z *= self->scale;
        self->base.base.node.local[2].x *= self->scale;
        self->base.base.node.local[2].y *= self->scale;
        self->base.base.node.local[2].z *= self->scale;
        SoultreeObject_Invalidate((SoultreeNode *)self);
    }
    return GameObject_Tick(&self->base.base.node.go, dt);
}

/* 0x002ea840 (60 B) vtable +0xc4: drawn in its player's view only */
int MarkerLights_Render3D(MarkerLights *self)
{
    if (!(self->player != GAME()->base.base.curCamera))
        return PSXRenderableObject_Render3D(self);
    return 1;
}

/* 0x002ea880 (384 B) the arrow at pos pointing along dir (made unit); its
   side and up square to it */
void MarkerLights_SetTarget(void *selfp, const Vec4 *pos, const Vec4 *dir)
{
    MarkerLights *self = (MarkerLights *)selfp;

    self->start = *pos;
    *(V4 *)&self->dir = V4_Normalized(*(const V4 *)dir);
    V4 ref;
    if (FABSF(self->dir.y) > 0.99f)
        *(Vec4 *)&ref = s_axisX;
    else
        *(Vec4 *)&ref = s_axisY;
    *(V4 *)&self->side = V4_Normalized(V4_Cross2(*(V4 *)&self->dir, ref));
    *(V4 *)&self->up = V4_Normalized(V4_Cross2(*(V4 *)&self->side, *(V4 *)&self->dir));
}

/* ---- QuadzillaHillScoreHud ---- */

/* 0x002eaa00 (84 B) */
QuadzillaHillScoreHud *QuadzillaHillScoreHud_ctor(QuadzillaHillScoreHud *self,
                                                  GameObject *manager, int active)
{
    s32 i;

    QuadzillaDisplayOverlay_ctor(&self->base, manager, active);
    self->base.base.base.vptr = QuadzillaHillScoreHud_vtable;
    self->hills = NULL;
    for (i = 0; i < 5; i++)
        self->textColor = 0xffffff;                         /* (the index not used) */
    return self;
}

/* 0x002eaa60 (96 B) */
QuadzillaHillScoreHud *QuadzillaHillScoreHud_dtor(QuadzillaHillScoreHud *self, short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = QuadzillaHillScoreHud_vtable;
        QuadzillaDisplayOverlay_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002eaac0 (352 B) player's (kind 0xc): the "OverlayObject-<n>"
   section's "Font" and "Player<n>Color"s (the parts made by Init) */
QuadzillaHillScoreHud *QuadzillaHillScoreHud_Load(QuadzillaHillScoreHud *self, ParameterBlock *pb,
                                                  const char *section, s32 player)
{
    char object[0x110];
    char key[0x110];
    float rgb[3];
    s32 index;
    s32 i;

    if (self->base.base.kind == -1)
        self->base.base.kind = 0xc;
    self->base.base.player = player;
    ParameterBlock_SelectSection(pb, section);
    ParameterBlock_GetInt(pb, "OverlayObject", 0, &index);
    snprintf(object, 0x104, "OverlayObject-%d", index);
    ParameterBlock_SelectSection(pb, object);
    self->base.base.index = index - 1;
    ParameterBlock_GetText(pb, "Font", self->font, 0x104);
    i = 0;
    do {
        snprintf(key, 0x104, "Player%dColor", i + 1);
        if (ParameterBlock_GetFloats(pb, key, rgb, 3))
            self->colors[i] = (s32)rgb[0] << 16 | (s32)rgb[1] << 8 | (s32)rgb[2];
        i++;
    } while (i < 4);
    self->base.base.player = player;
    return self;
}

/* 0x002eac20 (924 B) count hills' markers: a pill picture each (its
   texture's middle, half-transparent white) and a value text of the
   hill's points (the font loaded, centred) */
void QuadzillaHillScoreHud_Init(GameObject *selfp, s32 count, KingHill *hills)
{
    QuadzillaHillScoreHud *self = (QuadzillaHillScoreHud *)selfp;
    const char *fontNames[1] = { self->font };
    ScreenTextFont *font;
    FontNode *node;
    ScreenObject *o;
    MenuItem *item;
    void *p;
    s32 i;

    QuadzillaOverlay_Create(&self->base.base, count, count, self->base.base.player);
    ScreenTextFontManager_LoadFonts(GAME()->fonts, 1, fontNames, 0);
    node = ScreenTextFontManager_Find(GAME()->fonts, self->font);
    font = (node != NULL) ? node->font : NULL;
    for (i = 0; i < self->base.base.parts->pictureCount; i++) {
        p = Mem_New(0x1c, kFile, 5031);
        if (p != NULL)
            p = (__typeof__(p))OverlayPicture_ctor((OverlayPicture *)p);
        self->base.base.parts->pictures[i] = (__typeof__(self->base.base.parts->pictures[i]))p;
        p = Mem_New(0x4c, kFile, 5032);
        if (p != NULL)
            p = (__typeof__(p))ScreenObject_ctor((ScreenObject *)p);
        self->base.base.parts->pictures[i]->object = ScreenObject_Setup((ScreenObject *)p, "koh_pillbkg", 0.0f, 0.0f, 0);
        o = self->base.base.parts->pictures[i]->object;
        o->rect[0] = 30.0f;
        o->rect[1] = 31.0f;
        o->rect[2] = 10.0f;
        o->rect[3] = 11.0f;
        BIT_OF(o->flags40, 0, 0) = 1;
        self->base.base.parts->pictures[i]->object->field_14 = 0xffffff;
        self->base.base.parts->pictures[i]->object->alpha = 0x80;
        o = self->base.base.parts->pictures[i]->object;
        BIT_OF(o->flags40, 0, 1) = 1;
    }
    for (i = 0; i < self->base.base.parts->textCount; i++) {
        p = Mem_New(0x30, kFile, 5040);
        if (p != NULL)
            p = (__typeof__(p))MenuValueText_ctor((MenuItem *)p, &self->base.base.base);
        self->base.base.parts->texts[i] = (__typeof__(self->base.base.parts->texts[i]))p;
        p = Mem_New(0x4c, kFile, 5041);
        if (p != NULL)
            p = (__typeof__(p))PSXScreenText_ctor(p);
        self->base.base.parts->texts[i]->text = (__typeof__(self->base.base.parts->texts[i]->text))p;
        item = self->base.base.parts->texts[i];
        STEXT_DO(item->text, STEXT_SLOT_INIT, void (*)(ScreenText *, ScreenTextFont *, const char *,
                                                      s32, const char *))(
            item->text, font, self->font, 10, NULL);
        STEXT_DO(self->base.base.parts->texts[i]->text, STEXT_SLOT_SET_JUSTIFY,
                 void (*)(ScreenText *, s32))(self->base.base.parts->texts[i]->text, 3);
        self->base.base.parts->texts[i]->offsetX = 0.0f;
        self->base.base.parts->texts[i]->offsetY = 0.0f;
        self->base.base.parts->texts[i]->valueFn = QuadzillaUI_Float;
        self->base.base.parts->texts[i]->valuePtr = (s32 *)&hills[i].points;
        ITEM_REFRESH(self->base.base.parts->texts[i]);
    }
    self->hills = hills;
}

/* 0x002eafc0 (232 B) hill's marker at (x, y): the text, the pill just
   right of where the text is drawn */
void QuadzillaHillScoreHud_SetPos(GameObject *selfp, s32 hill, s32 x, s32 y)
{
    ScreenText *t;
    Vec4 pos;

    Vec4_Default(&pos);
    MenuValueText_Place(((QuadzillaHillScoreHud *)selfp)->base.base.parts->texts[hill], x, y);
    {
        ScreenText *u = ((QuadzillaHillScoreHud *)selfp)->base.base.parts->texts[hill]->text;

        STEXT_DO(u, STEXT_SLOT_25, void (*)(ScreenText *))(u);
    }
    t = ((QuadzillaHillScoreHud *)selfp)->base.base.parts->texts[hill]->text;
    pos = STEXT_DO(t, STEXT_SLOT_GET_POS, Vec4 (*)(ScreenText *))(t);
    OverlayPicture_Place(((QuadzillaHillScoreHud *)selfp)->base.base.parts->pictures[hill], (s32)(pos.x + 1.0f), (s32)pos.y);
}

/* 0x002eb0b0 (40 B) hill's marker shown or not */
void QuadzillaHillScoreHud_Show(GameObject *selfp, s32 hill, s32 on)
{
    QuadzillaHillScoreHud *self = (QuadzillaHillScoreHud *)selfp;

    self->base.base.parts->pictureShown[hill] = on;
    self->base.base.parts->textShown[hill] = on;
}

/* 0x002eb0e0 (320 B) hill's pill fitted round its text, in its holder's
   colour (owner -1: none, black) */
void QuadzillaHillScoreHud_SetOwner(QuadzillaHillScoreHud *self, s32 hill, s32 owner)
{
    ScreenText *t;
    s32 n;

    n = PSXScreenText_Width(self->base.base.parts->texts[hill]->text);
    self->base.base.parts->pictures[hill]->object->w = (float)n;
    n = PSXScreenText_Height(self->base.base.parts->texts[hill]->text);
    self->base.base.parts->pictures[hill]->object->h = (float)(n - 9);
    if (owner == -1) {
        t = self->base.base.parts->texts[hill]->text;
        STEXT_DO(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, self->textColor);
        self->base.base.parts->pictures[hill]->object->field_14 = 0;
    } else {
        t = self->base.base.parts->texts[hill]->text;
        STEXT_DO(t, STEXT_SLOT_SET_COLOR, void (*)(ScreenText *, u32))(t, self->textColor);
        self->base.base.parts->pictures[hill]->object->field_14 = self->colors[owner];
    }
}

/* ---- the TU's tail ---- */

/* 0x002eb220 (108 B) RunwayLights::~RunwayLights (an inline emitted here;
   vtable +0x7c) */
RunwayLights *RunwayLights_dtor(RunwayLights *self, short flag)
{
    if (self != NULL) {
        RO_VPTR2(self) = (void **)RunwayLights_vtable;
        RO_VPTR1(self) = RunwayLights_vtable_8;
        PSXRenderableObject_dtor((PSXRenderableObject *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ==================================== ContainerList<MenuItem *> copy (the
   overlay manager's place texts) */

int   ContainerList_PlaceText_Grow(ContainerList *self, s32 capacity);          /* 0x002eb870 */

/* 0x002eb290 (196 B) appends unless already present */
int ContainerList_PlaceText_AddUnique(ContainerList *self, MenuItem *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity ||
        ContainerList_PlaceText_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* ==================================== ContainerList<OverlayParts *> copy */

int   ContainerList_Parts_Grow(ContainerList *self, s32 capacity);              /* 0x002eb910 */

/* 0x002eb360 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Parts_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002eb390 (124 B) allocates capacity slots */
int ContainerList_Parts_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002eb410 (124 B) appends, growing by growBy */
int ContainerList_Parts_Add(ContainerList *self, OverlayParts *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_Parts_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x002eb490 (92 B) item i removed; the last takes its slot */
int ContainerList_Parts_RemoveAt(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    self->items[i] = self->items[self->count - 1];
        self->count--;
        return 1;
}

/* 0x002eb4f0 (20 B) */
OverlayParts *ContainerList_Parts_Get(ContainerList *self, s32 i)
{
    return (OverlayParts *)self->items[i];
}

/* ==================================== ContainerList<Vec4 *> copy */

int   ContainerList_Point_Grow(ContainerList *self, s32 capacity);              /* 0x002eb9b0 */

/* 0x002eb510 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Point_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002eb540 (124 B) allocates capacity slots */
int ContainerList_Point_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002eb5c0 (124 B) appends, growing by growBy */
int ContainerList_Point_Add(ContainerList *self, const Vec4 *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_Point_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = (void *)item;
        self->count++;
        return 1;
}

/* 0x002eb640 (124 B) removes item; the last item takes its slot */
int ContainerList_Point_Remove(ContainerList *self, const Vec4 *item)
{
    s32 i;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item) {
            self->items[i] = self->items[self->count - 1];
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* 0x002eb6c0 (20 B) */
const Vec4 *ContainerList_Point_Get(ContainerList *self, s32 i)
{
    return (const Vec4 *)self->items[i];
}

/* 0x002eb6e0 (56 B) empties (the items are not freed) */
void ContainerList_Point_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* ==================================== ContainerList<QuadzillaVehicle *> copy */

int   ContainerList_Vehicle_Grow(ContainerList *self, s32 capacity);            /* 0x002eba50 */

/* 0x002eb720 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_Vehicle_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002eb750 (124 B) allocates capacity slots */
int ContainerList_Vehicle_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002eb7d0 (124 B) appends, growing by growBy */
int ContainerList_Vehicle_Add(ContainerList *self, QuadzillaVehicle *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_Vehicle_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x002eb850 (20 B) */
QuadzillaVehicle *ContainerList_Vehicle_Get(ContainerList *self, s32 i)
{
    return (QuadzillaVehicle *)self->items[i];
}

/* 0x002eb870 (152 B) ContainerList<MenuItem *>'s */
int ContainerList_PlaceText_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* 0x002eb910 (152 B) ContainerList<OverlayParts *>'s */
int ContainerList_Parts_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* 0x002eb9b0 (152 B) ContainerList<Vec4 *>'s */
int ContainerList_Point_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* 0x002eba50 (152 B) ContainerList<QuadzillaVehicle *>'s */
int ContainerList_Vehicle_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* ==================================== the 3D guides' GameObject part:
   this - 8 thunks */

/* 0x002ebaf0 (8 B) HeadingArrow's Render3D (slot 16) */
int HeadingArrow_GO_Render3D(GameObject *go)
{
    return HeadingArrow_Render3D((HeadingArrow *)((u8 *)go - 8));
}

/* 0x002ebb00 (8 B) HeadingArrow's Tick (slot 12) */
int HeadingArrow_GO_Tick(GameObject *go, float dt)
{
    return HeadingArrow_Tick((HeadingArrow *)((u8 *)go - 8), dt);
}

/* 0x002ebb10 (8 B) HeadingArrow's destructor (slot 0) */
HeadingArrow *HeadingArrow_GO_dtor(GameObject *go, short flag)
{
    return HeadingArrow_dtor((HeadingArrow *)((u8 *)go - 8), flag);
}

/* 0x002ebb20 (8 B) RunwayLights' Render3D (slot 16) */
int RunwayLights_GO_Render3D(GameObject *go)
{
    return RunwayLights_Render3D((RunwayLights *)((u8 *)go - 8));
}

/* 0x002ebb30 (8 B) RunwayLights' Tick (slot 12) */
int RunwayLights_GO_Tick(GameObject *go, float dt)
{
    return RunwayLights_Tick((RunwayLights *)((u8 *)go - 8), dt);
}

/* 0x002ebb40 (8 B) RunwayLights' destructor (slot 0) */
RunwayLights *RunwayLights_GO_dtor(GameObject *go, short flag)
{
    return RunwayLights_dtor((RunwayLights *)((u8 *)go - 8), flag);
}

/* 0x002ebb50 (8 B) MarkerLights' Render3D (slot 16) */
int MarkerLights_GO_Render3D(GameObject *go)
{
    return MarkerLights_Render3D((MarkerLights *)((u8 *)go - 8));
}

/* 0x002ebb60 (8 B) MarkerLights' Tick (slot 12) */
int MarkerLights_GO_Tick(GameObject *go, float dt)
{
    return MarkerLights_Tick((MarkerLights *)((u8 *)go - 8), dt);
}

/* 0x002ebb70 (8 B) MarkerLights' destructor (slot 0; the destructor is
   QuadzillaEventTraining.cpp's copy) */
void *MarkerLights_GO_dtor(GameObject *go, short flag)
{
    return MarkerLights_dtor((u8 *)go - 8, flag);
}

/* ---- the UI's text layout ---- */

/* 0x002ebb80 (188 B) a "Justification" letter's ScreenText justify:
   "b"oth 3, "v"ertical 2, "h"orizontal 1, "r"ight 4, else ("l"eft) 0 */
s32 QuadzillaUI_Justification(char c)
{
    switch (c) {
    case 'L':
    case 'l':
        return 0;
    case 'R':
    case 'r':
        return 4;
    case 'H':
    case 'h':
        return 1;
    case 'V':
    case 'v':
        return 2;
    case 'B':
    case 'b':
        return 3;
    }
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043b408 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043b420 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043b430 */
static const void *QuadzillaOverlay_typeinfo_bases[] = {     /* 0x0043b460 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaOverlay_typeinfo[2] = { "QuadzillaOverlay", QuadzillaOverlay_typeinfo_bases };    /* 0x0043b478 */
static const void *QuadzillaDisplayOverlay_typeinfo_bases[] = { /* 0x0043b4a0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaDisplayOverlay_typeinfo[2] = { "QuadzillaDisplayOverlay", QuadzillaDisplayOverlay_typeinfo_bases }; /* 0x0043b4c0 */
static const void *QuadzillaHillScoreHud_typeinfo_bases[] = { /* 0x0043b4d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, (void *)QuadzillaDisplayOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaHillScoreHud_typeinfo[2] = { "QuadzillaHillScoreHud", QuadzillaHillScoreHud_typeinfo_bases }; /* 0x0043b4f8 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0043b528 */
static const void *SoultreeObject_typeinfo_bases[] = {       /* 0x0043b540 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeObject_typeinfo[2] = { "SoultreeObject", SoultreeObject_typeinfo_bases };      /* 0x0043b560 */
static const void *RenderableObject_typeinfo_bases[] = {     /* 0x0043b590 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, 0, 0,
};
static const void *RenderableObject_typeinfo[2] = { "RenderableObject", RenderableObject_typeinfo_bases };    /* 0x0043b5b8 */
static const void *PSXRenderableObject_typeinfo_bases[] = {  /* 0x0043b5e0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, 0, 0,
};
static const void *PSXRenderableObject_typeinfo[2] = { "PSXRenderableObject", PSXRenderableObject_typeinfo_bases }; /* 0x0043b610 */
static const void *MarkerLights_typeinfo_bases[] = {         /* 0x0043b620 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, (void *)PSXRenderableObject_typeinfo, 0, 0, 0,
};
static const void *MarkerLights_typeinfo[2] = { "MarkerLights", MarkerLights_typeinfo_bases };        /* 0x0043b658 */
static const void *QuadzillaControllerOverlay_typeinfo_bases[] = { /* 0x0043b680 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaControllerOverlay_typeinfo[2] = { "QuadzillaControllerOverlay", QuadzillaControllerOverlay_typeinfo_bases }; /* 0x0043b6a0 */
static const void *QuadzillaSignageOverlay_typeinfo_bases[] = { /* 0x0043b6d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaSignageOverlay_typeinfo[2] = { "QuadzillaSignageOverlay", QuadzillaSignageOverlay_typeinfo_bases }; /* 0x0043b6f0 */
static const void *QuadzillaLapTimeHistoryOverlay_typeinfo_bases[] = { /* 0x0043b720 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, (void *)QuadzillaDisplayOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaLapTimeHistoryOverlay_typeinfo[2] = { "QuadzillaLapTimeHistoryOverlay", QuadzillaLapTimeHistoryOverlay_typeinfo_bases }; /* 0x0043b748 */
static const void *QuadzillaCountdownOverlay_typeinfo_bases[] = { /* 0x0043b770 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCountdownOverlay_typeinfo[2] = { "QuadzillaCountdownOverlay", QuadzillaCountdownOverlay_typeinfo_bases }; /* 0x0043b790 */
static const void *QuadzillaCompass_typeinfo_bases[] = {     /* 0x0043b7c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaCompass_typeinfo[2] = { "QuadzillaCompass", QuadzillaCompass_typeinfo_bases };    /* 0x0043b7e0 */
static const void *QuadzillaRadar_typeinfo_bases[] = {       /* 0x0043b800 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRadar_typeinfo[2] = { "QuadzillaRadar", QuadzillaRadar_typeinfo_bases };      /* 0x0043b820 */
static const void *RunwayLights_typeinfo_bases[] = {         /* 0x0043b840 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, (void *)PSXRenderableObject_typeinfo, 0, 0, 0,
};
static const void *RunwayLights_typeinfo[2] = { "RunwayLights", RunwayLights_typeinfo_bases };        /* 0x0043b878 */
static const void *HeadingArrow_typeinfo_bases[] = {         /* 0x0043b890 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, (void *)PSXRenderableObject_typeinfo, 0, 0, 0,
};
static const void *HeadingArrow_typeinfo[2] = { "HeadingArrow", HeadingArrow_typeinfo_bases };        /* 0x0043b8c8 */
static const void *QuadzillaPositionTree_typeinfo_bases[] = { /* 0x0043b8f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, (void *)QuadzillaDisplayOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaPositionTree_typeinfo[2] = { "QuadzillaPositionTree", QuadzillaPositionTree_typeinfo_bases }; /* 0x0043b918 */
static const void *QuadzillaStuntText_typeinfo_bases[] = {   /* 0x0043b940 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, (void *)QuadzillaDisplayOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaStuntText_typeinfo[2] = { "QuadzillaStuntText", QuadzillaStuntText_typeinfo_bases };  /* 0x0043b968 */
static const void *QuadzillaInfoText_typeinfo_bases[] = {    /* 0x0043b990 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaInfoText_typeinfo[2] = { "QuadzillaInfoText", QuadzillaInfoText_typeinfo_bases };   /* 0x0043b9b0 */
static const void *QuadzillaSpeedometerOverlay_typeinfo_bases[] = { /* 0x0043b9e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaOverlay_typeinfo, 0, 0, 0,
};
static const void *QuadzillaSpeedometerOverlay_typeinfo[2] = { "QuadzillaSpeedometerOverlay", QuadzillaSpeedometerOverlay_typeinfo_bases }; /* 0x0043ba00 */
static const void *QuadzillaOverlayTextItem_typeinfo[2] = { "QuadzillaOverlayTextItem", 0 }; /* 0x0043ba30 */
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
void PSXRenderableObject_CopyTransform(struct PSXRenderableObject *, struct PSXRenderableObject *);
int PSXRenderableObject_GO_PrepareGeom(struct GameObject *);
int PSXRenderableObject_IsVisible(struct PSXRenderableObject *);
void * PSXRenderableObject_LoadStream(void *, long long, char const *, int, int);
void PSXRenderableObject_ReadTransform(struct PSXRenderableObject *, long long);
int PSXRenderableObject_virtual_44(void *);
int PSXRenderableObject_virtual_46(void *);
void RenderableObject_ComputeBounds(struct RenderableObject *);
int RenderableObject_UpdateVisibility(struct RenderableObject *);
void SoultreeObject_Activate(struct SoultreeNode *);
void SoultreeObject_ActivateThunk(struct GameObject *);
void SoultreeObject_Clone(struct SoultreeNode *, struct SoultreeNode *);
void SoultreeObject_CopyTree(struct SoultreeNode *, struct SoultreeNode *, struct SoultreeNode *);
void SoultreeObject_Create(struct SoultreeNode *, struct SoultreeNode **);
void SoultreeObject_Deactivate(struct SoultreeNode *);
void SoultreeObject_DeactivateThunk(struct GameObject *);
void SoultreeObject_Load(struct SoultreeNode *, long long);
void SoultreeObject_Reset(struct SoultreeNode *);
void SoultreeObject_UpdateBounds(struct SoultreeNode *);
void *QuadzillaHillScoreHud_vtable[] = {      /* 0x0045ea10 */
    (void *)QuadzillaHillScoreHud_typeinfo, 0, (void *)QuadzillaHillScoreHud_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaDisplayOverlay_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaDisplayOverlay_RenderPre3D,
    (void *)QuadzillaOverlay_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *MarkerLights_vtable_8[] = {             /* 0x0045ea98 */
    (void *)MarkerLights_typeinfo, (void *)-8, (void *)MarkerLights_GO_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)SoultreeObject_DeactivateThunk,
    (void *)GameObject_DeactivateTree, (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)MarkerLights_GO_Tick, (void *)GameObject_Slot13,
    (void *)PSXRenderableObject_GO_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)MarkerLights_GO_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)MarkerLights_dtor,
    (void *)SoultreeObject_Load, (void *)SoultreeObject_Create, (void *)SoultreeObject_UpdateBounds,
    (void *)RenderableObject_ComputeBounds, (void *)SoultreeObject_Reset, (void *)SoultreeObject_Clone,
    (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate, (void *)SoultreeObject_Deactivate,
    (void *)PSXRenderableObject_Load, (void *)PSXRenderableObject_LoadStream,
    (void *)PSXRenderableObject_ReadTransform, (void *)PSXRenderableObject_CopyTransform,
    (void *)RenderableObject_UpdateVisibility, (void *)PSXRenderableObject_virtual_44,
    (void *)PSXRenderableObject_IsVisible, (void *)PSXRenderableObject_virtual_46,
    (void *)MarkerLights_Render3D, (void *)MarkerLights_Tick,
};
void *QuadzillaControllerOverlay_vtable[] = { /* 0x0045eb60 */
    (void *)QuadzillaControllerOverlay_typeinfo, 0, (void *)QuadzillaControllerOverlay_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaControllerOverlay_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaOverlay_RenderPre3D,
    (void *)QuadzillaOverlay_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaSignageOverlay_vtable[] = {    /* 0x0045ebe0 */
    (void *)QuadzillaSignageOverlay_typeinfo, 0, (void *)QuadzillaSignageOverlay_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaSignageOverlay_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaOverlay_RenderPre3D,
    (void *)QuadzillaOverlay_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaSignageOverlay_Place,
};
void *QuadzillaLapTimeHistoryOverlay_vtable[] = { /* 0x0045ec60 */
    (void *)QuadzillaLapTimeHistoryOverlay_typeinfo, 0, (void *)QuadzillaLapTimeHistoryOverlay_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaLapTimeHistoryOverlay_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaOverlay_PrepareGeom,
    (void *)QuadzillaLapTimeHistoryOverlay_RenderPre3D, (void *)QuadzillaOverlay_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaCountdownOverlay_vtable[] = {  /* 0x0045ece0 */
    (void *)QuadzillaCountdownOverlay_typeinfo, 0, (void *)QuadzillaCountdownOverlay_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)QuadzillaCountdownOverlay_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)QuadzillaCountdownOverlay_Tick, (void *)GameObject_Slot13, (void *)QuadzillaOverlay_PrepareGeom,
    (void *)QuadzillaCountdownOverlay_RenderPre3D, (void *)QuadzillaOverlay_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaCompass_vtable[] = {           /* 0x0045ed60 */
    (void *)QuadzillaCompass_typeinfo, 0, (void *)QuadzillaCompass_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaOverlay_RenderPre3D,
    (void *)QuadzillaCompass_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaCompass_Place,
};
void *QuadzillaRadar_vtable[] = {             /* 0x0045ede0 */
    (void *)QuadzillaRadar_typeinfo, 0, (void *)QuadzillaRadar_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaRadar_RenderPre3D, (void *)QuadzillaRadar_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaRadar_Place,
};
void *RunwayLights_vtable_8[] = {             /* 0x0045ee68 */
    (void *)RunwayLights_typeinfo, (void *)-8, (void *)RunwayLights_GO_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)SoultreeObject_DeactivateThunk,
    (void *)GameObject_DeactivateTree, (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)RunwayLights_GO_Tick, (void *)GameObject_Slot13,
    (void *)PSXRenderableObject_GO_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)RunwayLights_GO_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)RunwayLights_dtor,
    (void *)SoultreeObject_Load, (void *)SoultreeObject_Create, (void *)SoultreeObject_UpdateBounds,
    (void *)RenderableObject_ComputeBounds, (void *)SoultreeObject_Reset, (void *)SoultreeObject_Clone,
    (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate, (void *)SoultreeObject_Deactivate,
    (void *)PSXRenderableObject_Load, (void *)PSXRenderableObject_LoadStream,
    (void *)PSXRenderableObject_ReadTransform, (void *)PSXRenderableObject_CopyTransform,
    (void *)RenderableObject_UpdateVisibility, (void *)PSXRenderableObject_virtual_44,
    (void *)PSXRenderableObject_IsVisible, (void *)PSXRenderableObject_virtual_46,
    (void *)RunwayLights_Render3D, (void *)RunwayLights_Tick,
};
void *HeadingArrow_vtable_8[] = {             /* 0x0045ef38 */
    (void *)HeadingArrow_typeinfo, (void *)-8, (void *)HeadingArrow_GO_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)SoultreeObject_DeactivateThunk,
    (void *)GameObject_DeactivateTree, (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)HeadingArrow_GO_Tick, (void *)GameObject_Slot13,
    (void *)PSXRenderableObject_GO_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)HeadingArrow_GO_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)HeadingArrow_dtor,
    (void *)SoultreeObject_Load, (void *)SoultreeObject_Create, (void *)SoultreeObject_UpdateBounds,
    (void *)RenderableObject_ComputeBounds, (void *)SoultreeObject_Reset, (void *)SoultreeObject_Clone,
    (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate, (void *)SoultreeObject_Deactivate,
    (void *)PSXRenderableObject_Load, (void *)PSXRenderableObject_LoadStream,
    (void *)PSXRenderableObject_ReadTransform, (void *)PSXRenderableObject_CopyTransform,
    (void *)RenderableObject_UpdateVisibility, (void *)PSXRenderableObject_virtual_44,
    (void *)PSXRenderableObject_IsVisible, (void *)PSXRenderableObject_virtual_46,
    (void *)HeadingArrow_Render3D, (void *)HeadingArrow_Tick,
};
void *QuadzillaPositionTree_vtable[] = {      /* 0x0045f000 */
    (void *)QuadzillaPositionTree_typeinfo, 0, (void *)QuadzillaPositionTree_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaPositionTree_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaPositionTree_RenderPre3D,
    (void *)QuadzillaOverlay_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaPositionTree_Place,
};
void *QuadzillaStuntText_vtable[] = {         /* 0x0045f080 */
    (void *)QuadzillaStuntText_typeinfo, 0, (void *)QuadzillaStuntText_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaStuntText_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaStuntText_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaStuntText_RenderPre3D,
    (void *)QuadzillaOverlay_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaInfoText_vtable[] = {          /* 0x0045f100 */
    (void *)QuadzillaInfoText_typeinfo, 0, (void *)QuadzillaInfoText_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaInfoText_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaInfoText_PrepareGeom, (void *)QuadzillaOverlay_RenderPre3D,
    (void *)QuadzillaInfoText_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaSpeedometerOverlay_vtable[] = { /* 0x0045f180 */
    (void *)QuadzillaSpeedometerOverlay_typeinfo, 0, (void *)QuadzillaSpeedometerOverlay_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaSpeedometerOverlay_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaOverlay_PrepareGeom,
    (void *)QuadzillaSpeedometerOverlay_RenderPre3D, (void *)QuadzillaOverlay_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaDisplayOverlay_vtable[] = {    /* 0x0045f200 */
    (void *)QuadzillaDisplayOverlay_typeinfo, 0, (void *)QuadzillaDisplayOverlay_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaDisplayOverlay_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaOverlay_PrepareGeom,
    (void *)QuadzillaDisplayOverlay_RenderPre3D, (void *)QuadzillaOverlay_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaOverlay_vtable[] = {           /* 0x0045f280 */
    (void *)QuadzillaOverlay_typeinfo, 0, (void *)QuadzillaOverlay_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaOverlay_PrepareGeom, (void *)QuadzillaOverlay_RenderPre3D,
    (void *)QuadzillaOverlay_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)QuadzillaOverlay_Place,
};
void *QuadzillaOverlayTextItem_vtable[] = {   /* 0x0045f2f8 */
    (void *)QuadzillaOverlayTextItem_typeinfo, 0, (void *)MenuValueText_Refresh,
};
