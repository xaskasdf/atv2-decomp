/* UIWidgets.cpp - the front end's widgets (0x234ed0-0x23bbdf): UIWidget,
 * the element a page's control drives (focus and its trees, enable,
 * keys), and its kinds - the soultree models (Soultree, Lightweight,
 * Rotate, StaticUserRotate and its dynamically loaded DL), the animated
 * character, the overlay text lines, the movement controls (in the
 * group, between the groups), the icons. The TU ends with the inlines'
 * copies (UIWidget's defaults, the DL's dtor) and a string hash table's
 * lookup. UIWidgetEventHandler.cpp ends before it; Toy.cpp follows.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/ui.h"
#include "curated/physics_object.h"     /* Quat */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/renderable_object.h"  /* RenderableObject, PSXRenderableObject_ctor */
#include "curated/character.h"          /* Character */
#include "curated/quadzilla_game.h"     /* QuadzillaGame (the localization) */
#include "curated/screen_text_font.h"   /* ScreenTextFont_GetHeight */
#include "curated/vec4_make.h"
#include "curated/vec4_make.h"
#include "curated/psx_video_card.h"     /* PSXVideoCard (zmask) */
#include "curated/psx_render.h"         /* Mem_*, strcpy, strlen, memset, snprintf, g_renderer */
#include "curated/v4.h"
#include "curated/quat_matrix.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7ac0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7ad0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7ae0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7af0 (not used) */

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern float sqrtf(float x);                                                    /* sqrt.s */
extern int   DIntr(void);                                                       /* FUN_00362de0 */
extern int   EIntr(void);                                                       /* FUN_00362e28 */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 (PSXMain.cpp) */
extern void  Character_PlayByName(Character *self, const char *name);          /* 0x0013eba0 */
extern void  SoultreeObject_SetOrientation(SoultreeNode *self, const Vec4 *fwd, const Vec4 *up,
                                           s32 mode, s32 keep, s32 exact);      /* 0x00164dd0 */
extern void  SoultreeObject_GetLocalAxes(SoultreeNode *self, Vec4 *fwd, Vec4 *up); /* 0x00165330 */
extern void  SoultreeObject_GetAxesIn(SoultreeNode *self, SoultreeNode *space, Vec4 *fwd,
                                      Vec4 *up);                                /* 0x00165420 */
extern void  SoultreeObject_SetPositionVal(SoultreeNode *self, const Vec4 *p);  /* 0x001657c0 */
extern void  SoultreeObject_SetPosition(SoultreeObject *self, const Vec4 *p);   /* 0x00165800 */
extern void  SoultreeObject_GetPosition(SoultreeNode *self, Vec4 *p);           /* 0x00165ad0 */
extern void  SoultreeObject_SetLocalMatrix(SoultreeObject *self, const Vec4 *m); /* 0x00165c40 */
extern void  SoultreeObject_GetLocal(SoultreeObject *self, Vec4 *m);            /* 0x00165ca0 */
extern void  SoultreeObject_Rotate(SoultreeNode *self, const Vec4 *axis, float angle); /* 0x00165fc0 */
extern void  SoultreeObject_SetAxisAngleV(SoultreeNode *self, const Vec4 *axis, float angle); /* 0x001662b0 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_RemoveFromSpace(SoultreeNode *self);                /* 0x00168180 */
extern TextOverlay *TextOverlay_Init(TextOverlay *self, const char *font, const char *text,
                                     Camera *camera, s32 arg);                  /* 0x001890a0 */
extern void  TextOverlay_SetText(TextOverlay *self, const char *text);          /* 0x00189bf0 */
extern void  TextOverlay_SetColorUnlocked(TextOverlay *self, u32 color);        /* 0x00189cc0 */
extern void  TextOverlay_Show(TextOverlay *self, s32 alpha, s32 lock, s32 fadeAlpha, float blink,
                              float duration, float scale, float rotation, float fadeDelay,
                              float fadeScale, float fadeRotation, float alphaTime,
                              float scaleTime, float rotationTime);             /* 0x00189cf0 */
extern void  TextOverlay_Hide(TextOverlay *self);                               /* 0x00189dc0 */
extern void  TextOverlay_SetJustify(TextOverlay *self, s32 justify);            /* 0x00189de0 */
extern void  TextOverlay_MoveTo(TextOverlay *self, s32 x, s32 y, float time);   /* 0x00189e00 */
extern void  TextOverlay_FadeTo(TextOverlay *self, s32 alpha, float time);      /* 0x00189e70 */
extern void  TextOverlay_SetTextSize(TextOverlay *self, float size);            /* 0x00189f30 */

/* the game's localization (Localization.cpp's, built inline elsewhere;
   only what is read here): its strings by index, the indices by name in a
   hash table (HashTable.h) */
typedef struct LocString {          /* 8 B */
    char       *text;               /* +0x0 */
    s32         field_4;            /* +0x4 */
} LocString;

typedef struct StringHashNode {
    s32         value;              /* +0x0 */
    s32         hash;               /* +0x4 the key's */
    const char *key;                /* +0x8 */
    struct StringHashNode *next;    /* +0xc */
} StringHashNode;

typedef struct StringHash {
    StringHashNode **buckets;       /* +0x0 */
    s32         bucketCount;        /* +0x4 */
    s32       (*hash)(const char *key);                 /* +0x8 */
    int       (*equal)(const char *a, const char *b);   /* +0xc */
} StringHash;

typedef struct LocTable {
    char       *text;               /* +0x00 */
    LocString  *strings;            /* +0x04 */
    u8          pad08[0x24];
    StringHash *hash;               /* +0x2c "TextID"s */
} LocTable;

int   StringHash_Find(StringHash *self, const char *key, s32 *value);

static const char kFile[] = "UIWidgets.cpp";

static Vec4 s_noPosition;                       /* 0x004a7ac0 (bss: zeros) */
static UISharedOrientation *s_sharedOrientations; /* 0x004a7b00 */
static s32 s_rotateCount;                       /* 0x004a7b08 the rotating soultrees alive */

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define LOCALIZATION()          ((LocTable *)GAME()->localization)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RO_CALL(o, slot, T)     VIRTUAL_CALL_AT(0x168, (slot), T)
#define RO_LOAD(o, path)        RO_CALL(o, RO_SLOT_LOAD, GameObject *(*)(RenderableObject *, \
                                        const char *, s32, s32))(o, path, 0, 0)
#define T0_COUNT                (*(volatile u32 *)0x10000000)
#define PI                      3.1415927f
#define TWO_PI                  6.2831855f

/* a vector's default as its read takes it: four floats made in place. A
   constructor temporary, so its address is the first argument set
   (a named float[4] local's is set in its turn) */
struct VectorDefault {
    float v[4];
    VectorDefault(float x, float y, float z, float w) { v[0] = x; v[1] = y; v[2] = z; v[3] = w; }
};

/* a Vec4 member's default, (0, 0, 0, 1) from vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

static inline void Vec4_Set(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
}

/* the ms clock: timer 0 counts at 576 kHz, 0xe100 a wrap (inlined) */
static inline u32 Timer_Ms(void)
{
    u32 n, c;

    DIntr();
    n = g_timer0Overflows;
    c = T0_COUNT;
    EIntr();
    return (u32)((float)(n * 57600 + c) * 0.0017361111f);
}

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Cross3(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(out, a, b);
#else
    Vec4 r;

    r.x = a->y * b->z - a->z * b->y;
    r.y = a->z * b->x - a->x * b->z;
    r.z = a->x * b->y - a->y * b->x;
    r.w = 0.0f;
    *out = r;
#endif
}

/* v / |v|, w kept (VU0 RSQRT) (inlined) */
static inline void Normalized(Vec4 *out, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_NORMALIZE(out, v);
#else
    float k = 1.0f / SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);

    out->x = v->x * k;
    out->y = v->y * k;
    out->z = v->z * k;
    out->w = v->w;
#endif
}

/* a rotation (and position) from fwd (z) and up (y), as soultree.cpp's,
   with mode 1: up made square to fwd (inlined) */
static inline void BuildBasis(Vec4 *out, const Vec4 *fwd, const Vec4 *up, const Vec4 *pos)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *fwd;
    y = *up;
    VU0_BASIS_C(out, &x, &y, &z, pos, 1, 0);
}

/* the last '.' of path, NULL with none (inlined) */
static inline char *Path_FindExtension(char *path)
{
    return strrchr(path, '.');
}

/* the first '@' (a line break) of s, NULL with none (inlined) */
static inline char *FindLineBreak(char *s)
{
    while (*s != '\0' && *s != '@')
        s++;
    return *s == '@' ? s : NULL;
}

/* a to -pi .. pi (inlined) */
static inline float WrapAngle(float a)
{
    a -= (float)FTOI(a * 0.15915494f) * TWO_PI;
    if (!(a <= PI))
        return a - TWO_PI;
    if (a < -PI)
        return TWO_PI + a;
    return a;
}

/* ============================================================== UIWidget */

/* 0x00234ed0 (120 B) */
UIWidget *UIWidget_ctor(UIWidget *self, GameObject *owner, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = UIWidget_vtable;
    self->owner = owner;
    self->focused = 0;
    self->kind = 0;
    self->enableOnSelect = 0;
    self->disableOnSelect = 0;
    self->enableOnDeselect = 0;
    self->disableOnDeselect = 0;
    self->disabled = 0;
    self->wantsJoystick[0] = 0;
    self->wantsJoystick[1] = 0;
    self->wantsJoystick[2] = 0;
    self->wantsJoystick[3] = 0;
    self->field_60 = 0;
    return self;
}

/* 0x00234f50 (96 B) */
UIWidget *UIWidget_dtor(UIWidget *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = UIWidget_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00234fb0 (160 B) vtable slot 28: the select flags read; kind */
UIWidget *UIWidget_Init(UIWidget *self, s32 kind, ParameterBlock *pb)
{
    ParameterBlock_GetInt(pb, "EnableOnSelect", 0, &self->enableOnSelect);
    ParameterBlock_GetInt(pb, "DisableOnSelect", 0, &self->disableOnSelect);
    ParameterBlock_GetInt(pb, "EnableOnDeSelect", 0, &self->enableOnDeselect);
    ParameterBlock_GetInt(pb, "DisableOnDeSelect", 0, &self->disableOnDeselect);
    self->kind = kind;
    return self;
}

/* 0x00235050 (116 B) vtable slot 30: focused; the tree activated or
   deactivated as "EnableOnSelect" / "DisableOnSelect" say (neither with
   both) */
void UIWidget_Focus(UIWidget *self)
{
    self->focused = 1;
    if (self->enableOnSelect == 0 || self->disableOnSelect == 0) {
        if (self->enableOnSelect != 0)
            GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base);
        if (self->disableOnSelect != 0)
            GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->base);
    }
}

/* 0x002350d0 (112 B) vtable slot 31: the same on unfocus ("...OnDeSelect") */
void UIWidget_Unfocus(UIWidget *self)
{
    self->focused = 0;
    if (self->enableOnDeselect == 0 || self->disableOnDeselect == 0) {
        if (self->enableOnDeselect != 0)
            GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base);
        if (self->disableOnDeselect != 0)
            GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->base);
    }
}

/* 0x00235140 (8 B) vtable slot 32 */
void UIWidget_Enable(UIWidget *self)
{
    self->disabled = 0;
}

/* 0x00235150 (12 B) vtable slot 33 */
void UIWidget_Disable(UIWidget *self)
{
    self->disabled = 1;
}

/* 0x00235160 (8 B) vtable slot 34: unfocused, the trees left alone */
void UIWidget_Press(UIWidget *self)
{
    self->focused = 0;
}

/* 0x00235170 (16 B) vtable slot 36: the tree activated */
void UIWidget_Ready(UIWidget *self)
{
    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base);
}

/* 0x00235180 (8 B) vtable slot 35: a menu key, ignored */
void UIWidget_OnKey(UIWidget *self, struct ControlEvent *ev, s32 a2, s32 pad, s32 key)
{
}

/* 0x00235190 (28 B) given its pads' keys or not (UIControl_SetEnabled) */
void UIWidget_SetFocused(UIWidget *self, s32 focused)
{
    if (!(focused == 0))
        self->focused = 1;
    else
        self->focused = 0;
}

/* ====================================================== UIWidgetSoultree */

/* 0x002351b0 (148 B) */
UIWidgetSoultree *UIWidgetSoultree_ctor(UIWidgetSoultree *self, GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetSoultree_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->look);
    Vec4_Default(&self->up);
    self->model = NULL;
    Vec4_Set(&self->position, 1.0f, 1.0f, 1.0f, 1.0f);
    Vec4_Set(&self->look, 0.0f, 0.0f, 0.0f, 1.0f);
    Vec4_Set(&self->up, 0.0f, 0.0f, 0.0f, 1.0f);
    self->autoRotate = 0.0f;
    self->angle = 0.0f;
    self->autoRotate = 0.0f;        /* (twice: as the original) */
    self->angle = 0.0f;
    return self;
}

/* 0x00235250 (96 B) */
UIWidgetSoultree *UIWidgetSoultree_dtor(UIWidgetSoultree *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetSoultree_vtable;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the placement and the textures read, the model ("SLT") loaded and made
   a child for events (inlined in the two kinds' Init) */
static inline void Soultree_Read(UIWidgetSoultree *self, ParameterBlock *pb, int line, u32 events)
{
    float up[4];
    float look[4];
    float pos[4];
    char path[0x104];
    void *mem;

    pos[0] = 1.0f; pos[1] = 1.0f; pos[2] = 1.0f; pos[3] = 1.0f;
    ParameterBlock_GetVector(pb, "Position", pos, &self->position.x);
    look[0] = 0.0f; look[1] = 0.0f; look[2] = 1.0f; look[3] = 1.0f;
    ParameterBlock_GetVector(pb, "LookVector", look, &self->look.x);
    up[0] = 0.0f; up[1] = 0.0f; up[2] = 1.0f; up[3] = 1.0f;
    ParameterBlock_GetVector(pb, "UpVector", up, &self->up.x);
    ParameterBlock_GetFloat(pb, "AutoRotate", 0.0f, &self->autoRotate);
    if (!ParameterBlock_GetText(pb, "SelectedTexture", self->selectedTexture, 100))
        strcpy(self->selectedTexture, "NONE");
    if (!ParameterBlock_GetText(pb, "DeSelectedTexture", self->deselectedTexture, 100))
        strcpy(self->deselectedTexture, "NONE");
    ParameterBlock_GetText(pb, "SLT", path, 0x104);
    mem = Mem_New(0x1d0, kFile, line);
    if (mem != NULL)
        mem = (__typeof__(mem))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)mem, 1);
    self->model = (__typeof__(self->model))mem;
    RO_LOAD(self->model, path);
    GameObject_AddChild(&self->base.base, UPCAST_M(self->model, node.go), events);
}

/* 0x002352b0 (420 B) vtable slot 28: "Position", "LookVector",
   "UpVector", "AutoRotate", the textures, the model ("SLT") */
UIWidgetSoultree *UIWidgetSoultree_Init(UIWidgetSoultree *self, s32 kind, ParameterBlock *pb)
{
    UIWidget_Init(&self->base, kind, pb);
    Soultree_Read(self, pb, 203, (u32)-1);
    return self;
}

/* 0x00235460 (60 B) vtable slot 12: turned, then the object's */
int UIWidgetSoultree_Tick(UIWidgetSoultree *self, float dt)
{
    UIWidgetSoultree_Spin(self, dt);
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x002354a0 (76 B) vtable slot 36: the tree activated, the model placed */
void UIWidgetSoultree_Ready(UIWidgetSoultree *self)
{
    UIWidget_Ready(&self->base);
    SoultreeObject_SetPositionVal(&self->model->node, &self->position);
    SoultreeObject_SetOrientation(&self->model->node, &self->look, &self->up, 0, 1, 0);
}

/* 0x002354f0 (44 B) vtable slot 30 */
void UIWidgetSoultree_Focus(UIWidgetSoultree *self)
{
    UIWidget_Focus(&self->base);
    UIWidgetSoultree_ShowSelected(self);
}

/* 0x00235520 (44 B) vtable slot 31 */
void UIWidgetSoultree_Unfocus(UIWidgetSoultree *self)
{
    UIWidget_Unfocus(&self->base);
    UIWidgetSoultree_ShowDeselected(self);
}

/* 0x00235550 (44 B) vtable slot 34 */
void UIWidgetSoultree_Press(UIWidgetSoultree *self)
{
    UIWidget_Press(&self->base);
    UIWidgetSoultree_ShowDeselected(self);
}

/* 0x00235580 (212 B) the turn about z advanced ("AutoRotate" set) */
void UIWidgetSoultree_Spin(UIWidgetSoultree *self, float dt)
{
    Vec4 axis;
    Vec4 axis2;

    if (!(self->autoRotate == 0.0f)) {
        self->angle += dt / (self->autoRotate * 2.0f * PI);
        if (self->angle > TWO_PI)
            self->angle -= TWO_PI;
        if (self->model != NULL) {
            Vec4_Set(&axis, 0.0f, 0.0f, 1.0f, 1.0f);
            SoultreeObject_SetAxisAngleV(&self->model->node, &axis, self->angle);
        } else {
            /* (the same with no model: as the original) */
            Vec4_Set(&axis2, 0.0f, 0.0f, 1.0f, 1.0f);
            SoultreeObject_SetAxisAngleV(&self->model->node, &axis2, self->angle);
        }
    }
}

/* 0x00235660 (16 B) the "SelectedTexture" put on: only its name tested
   (as the original) */
int UIWidgetSoultree_ShowSelected(UIWidgetSoultree *self)
{
    return strcmp(self->selectedTexture, "NONE");
}

/* 0x00235670 (16 B) the "DeSelectedTexture"'s, the same */
int UIWidgetSoultree_ShowDeselected(UIWidgetSoultree *self)
{
    return strcmp(self->deselectedTexture, "NONE");
}

/* =========================================== UIWidgetSoultreeLightweight */

/* 0x00235680 (144 B) */
UIWidgetSoultreeLightweight *UIWidgetSoultreeLightweight_ctor(UIWidgetSoultreeLightweight *self,
                                                              GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetSoultreeLightweight_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->look);
    Vec4_Default(&self->up);
    self->model = NULL;
    Vec4_Set(&self->position, 1.0f, 1.0f, 1.0f, 1.0f);
    Vec4_Set(&self->look, 0.0f, 0.0f, 0.0f, 1.0f);
    Vec4_Set(&self->up, 0.0f, 0.0f, 0.0f, 1.0f);
    self->autoRotate = 0.0f;
    self->angle = 0.0f;
    self->autoRotate = 0.0f;        /* (twice: as the original) */
    return self;
}

/* 0x00235710 (96 B) */
UIWidgetSoultreeLightweight *UIWidgetSoultreeLightweight_dtor(UIWidgetSoultreeLightweight *self,
                                                              short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetSoultreeLightweight_vtable;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00235770 (420 B) vtable slot 28: as UIWidgetSoultree's, the model a
   child for no events */
UIWidgetSoultreeLightweight *UIWidgetSoultreeLightweight_Init(UIWidgetSoultreeLightweight *self,
                                                              s32 kind, ParameterBlock *pb)
{
    UIWidget_Init(&self->base, kind, pb);
    Soultree_Read(self, pb, 351, 0);
    return self;
}

/* 0x00235920 (60 B) vtable slot 12 */
int UIWidgetSoultreeLightweight_Tick(UIWidgetSoultreeLightweight *self, float dt)
{
    UIWidgetSoultreeLightweight_Spin(self, dt);
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x00235960 (76 B) vtable slot 36 */
void UIWidgetSoultreeLightweight_Ready(UIWidgetSoultreeLightweight *self)
{
    UIWidget_Ready(&self->base);
    SoultreeObject_SetPositionVal(&self->model->node, &self->position);
    SoultreeObject_SetOrientation(&self->model->node, &self->look, &self->up, 1, 0, 0);
}

/* 0x002359b0 (44 B) vtable slot 30 */
void UIWidgetSoultreeLightweight_Focus(UIWidgetSoultreeLightweight *self)
{
    UIWidget_Focus(&self->base);
    UIWidgetSoultreeLightweight_ShowSelected(self);
}

/* 0x002359e0 (44 B) vtable slot 31 */
void UIWidgetSoultreeLightweight_Unfocus(UIWidgetSoultreeLightweight *self)
{
    UIWidget_Unfocus(&self->base);
    UIWidgetSoultreeLightweight_ShowDeselected(self);
}

/* 0x00235a10 (44 B) vtable slot 34 */
void UIWidgetSoultreeLightweight_Press(UIWidgetSoultreeLightweight *self)
{
    UIWidget_Press(&self->base);
    UIWidgetSoultreeLightweight_ShowDeselected(self);
}

/* 0x00235a40 (172 B) the turn about z advanced (with a model) */
void UIWidgetSoultreeLightweight_Spin(UIWidgetSoultreeLightweight *self, float dt)
{
    Vec4 axis;

    if (!(self->autoRotate == 0.0f)) {
        self->angle += dt / (self->autoRotate * 2.0f * PI);
        if (self->angle > TWO_PI)
            self->angle -= TWO_PI;
        if (self->model != NULL) {
            Vec4_Set(&axis, 0.0f, 0.0f, 1.0f, 1.0f);
            SoultreeObject_SetAxisAngleV(&self->model->node, &axis, self->angle);
        }
    }
}

/* 0x00235af0 (16 B) */
int UIWidgetSoultreeLightweight_ShowSelected(UIWidgetSoultreeLightweight *self)
{
    return strcmp(self->selectedTexture, "NONE");
}

/* 0x00235b00 (16 B) */
int UIWidgetSoultreeLightweight_ShowDeselected(UIWidgetSoultreeLightweight *self)
{
    return strcmp(self->deselectedTexture, "NONE");
}

/* ============================================= UIWidgetSoultreeCharacter */

/* 0x00235b10 (140 B) */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_ctor(UIWidgetSoultreeCharacter *self,
                                                          GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetSoultreeCharacter_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->look);
    Vec4_Default(&self->up);
    self->character = NULL;
    Vec4_Set(&self->position, 1.0f, 1.0f, 1.0f, 1.0f);
    Vec4_Set(&self->look, 0.0f, 0.0f, 0.0f, 1.0f);
    Vec4_Set(&self->up, 0.0f, 0.0f, 0.0f, 1.0f);
    self->randomCount = 0;
    self->randomMotions = NULL;
    return self;
}

/* 0x00235ba0 (216 B) the random motions' names freed */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_dtor(UIWidgetSoultreeCharacter *self,
                                                          short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = UIWidgetSoultreeCharacter_vtable;
        if (self->randomCount > 0) {
            for (i = 0; i < self->randomCount; i++)
                Mem_Free(self->randomMotions[i], kFile, 474);
            Mem_Free(self->randomMotions, kFile, 476);
        }
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the "NAME" of the .mcf's "Motion <n>" for key's n (> 0) into name
   (inlined) */
static inline void Character_ReadMotion(ParameterBlock *pb, ParameterBlock *mcf, const char *key,
                                 char *name)
{
    char section[0x100];
    s32 n;

    if (ParameterBlock_GetInt(pb, key, 0, &n) && 0 < n) {
        snprintf(section, 0x100, "Motion %d", n);
        ParameterBlock_SelectSection(mcf, section);
        ParameterBlock_GetText(mcf, "NAME", name, 0x100);
    }
}

/* a motion's name read into name: key gives its number in the .mcf
   (over the caller's key buffer and n; three times) */
#define CHARACTER_READ_MOTION(pb, mcf, name_, dst) \
    if (ParameterBlock_GetInt(pb, name_, 0, &n) && n > 0) { \
        snprintf(key, 0x100, "Motion %d", n); \
        ParameterBlock_SelectSection(mcf, key); \
        ParameterBlock_GetText(mcf, "NAME", dst, 0x100); \
    }

/* 0x00235c80 (1028 B) vtable slot 28: the placement, the motions named
   by the .mcf ("MCF"), the character loaded from it */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_Init(UIWidgetSoultreeCharacter *self,
                                                          s32 kind, ParameterBlock *pb)
{
    char path[0x104];
    char key[0x100];
    s32 i;
    ParameterBlock *mcf;
    void *mem;
    GameObject *go;
    s32 n;

    UIWidget_Init(&self->base, kind, pb);
    mem = Mem_New(0x440, kFile, 503);
    mcf = (ParameterBlock *)mem;
    if (mcf)
        mcf = ParameterBlock_ctor(mcf);
    ParameterBlock_GetVector(pb, "Position", VectorDefault(1.0f, 1.0f, 1.0f, 1.0f).v,
                             &self->position.x);
    ParameterBlock_GetVector(pb, "LookVector", VectorDefault(0.0f, 0.0f, 1.0f, 1.0f).v,
                             &self->look.x);
    ParameterBlock_GetVector(pb, "UpVector", VectorDefault(0.0f, 0.0f, 1.0f, 1.0f).v,
                             &self->up.x);
    ParameterBlock_GetText(pb, "MCF", path, 0x104);
    ParameterBlock_Open(mcf, path, 0);
    strcpy(self->selectMotion, "NONE");
    CHARACTER_READ_MOTION(pb, mcf, "SelectionMotion", self->selectMotion)
    strcpy(self->deselectMotion, "NONE");
    CHARACTER_READ_MOTION(pb, mcf, "DeSelectionMotion", self->deselectMotion)
    strcpy(self->initialMotion, "NONE");
    CHARACTER_READ_MOTION(pb, mcf, "InitialMotion", self->initialMotion)
    ParameterBlock_GetInt(pb, "NumberOfRandomMotions", 0, &self->randomCount);
    if (self->randomCount > 0) {
        self->randomMotions = (char **)Mem_AllocTemp(self->randomCount << 2, kFile, 545);
        for (i = 0; i < self->randomCount; i++) {
            self->randomMotions[i] = (char *)Mem_AllocTemp(0x100, kFile, 548);
            snprintf(key, 0x100, "RandomMotion%d", i + 1);
            if (ParameterBlock_GetInt(pb, key, 0, &n)) {
                snprintf(key, 0x100, "Motion %d", n);
                ParameterBlock_SelectSection(mcf, key);
                ParameterBlock_GetText(mcf, "NAME", self->randomMotions[i], 0x100);
            }
        }
    }
    ParameterBlock_dtor(mcf, 1);
    mem = Mem_New(0x270, kFile, 561);
    if (mem != NULL)
        mem = (__typeof__(mem))Character_ctor((Character *)mem, 1, 1);
    self->character = (__typeof__(self->character))mem;
    Character_Load(self->character, path, NULL, 1, 1, 1);
    go = (GameObject *)self->character;         /* (to its GameObject base: the pointer kept */
    if (go != NULL)                             /* when NULL) */
        go = ((Character *)go)->vbase;
    GameObject_AddChild(&self->base.base, go, (u32)-1);
    BIT_OF(self->character->model->flags150, 0, 3) = 1;
    return self;
}

/* 0x00236090 (88 B) vtable slot 27: kind, no motions */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_InitDefault(UIWidgetSoultreeCharacter *self,
                                                                 s32 kind)
{
    self->base.kind = kind;
    strcpy(self->selectMotion, "NONE");
    strcpy(self->deselectMotion, "NONE");
    strcpy(self->initialMotion, "NONE");
    return self;
}

/* 0x002360f0 (84 B) vtable slot 12: the character animated, its place in
   the search space kept */
int UIWidgetSoultreeCharacter_Tick(UIWidgetSoultreeCharacter *self, float dt)
{
    Character_Update(self->character, dt, 0, NULL);
    SoultreeObject_UpdateSearch(self->character->model);
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x00236150 (8 B) vtable slot 16 */
int UIWidgetSoultreeCharacter_Render3D(UIWidgetSoultreeCharacter *self)
{
    return GameObject_Render3D(&self->base.base);
}

/* 0x00236160 (88 B) vtable slot 43: the model moved into space */
void UIWidgetSoultreeCharacter_Insert(UIWidgetSoultreeCharacter *self, void *space, s32 mode)
{
    SoultreeObject_RemoveFromSpace(self->character->model);
    SoultreeObject_InsertInSpace(self->character->model, space, mode);
}

/* 0x002361c0 (12 B) vtable slot 44 */
void UIWidgetSoultreeCharacter_Remove(UIWidgetSoultreeCharacter *self)
{
    SoultreeObject_RemoveFromSpace(self->character->model);
}

/* a motion played from its start (not "NONE") (inlined) */
static inline void Character_Play(UIWidgetSoultreeCharacter *self, const char *motion)
{
    if (strcmp(motion, "NONE") != 0) {
        Character_PlayByName(self->character, motion);
        Character_Update(self->character, 0.001f, 0, NULL);
    }
}

/* 0x002361d0 (148 B) vtable slot 36: the tree activated, the model
   placed, the "InitialMotion" played */
void UIWidgetSoultreeCharacter_Ready(UIWidgetSoultreeCharacter *self)
{
    UIWidget_Ready(&self->base);
    SoultreeObject_SetPositionVal(self->character->model, &self->position);
    SoultreeObject_SetOrientation(self->character->model, &self->look, &self->up, 1, 0, 0);
    Character_Play(self, self->initialMotion);
}

/* 0x00236270 (100 B) vtable slot 30: the "SelectionMotion" played */
void UIWidgetSoultreeCharacter_Focus(UIWidgetSoultreeCharacter *self)
{
    UIWidget_Focus(&self->base);
    Character_Play(self, self->selectMotion);
}

/* 0x002362e0 (100 B) vtable slot 31: the "DeSelectionMotion" played */
void UIWidgetSoultreeCharacter_Unfocus(UIWidgetSoultreeCharacter *self)
{
    UIWidget_Unfocus(&self->base);
    Character_Play(self, self->deselectMotion);
}

/* 0x00236350 (100 B) vtable slot 34 */
void UIWidgetSoultreeCharacter_Press(UIWidgetSoultreeCharacter *self)
{
    UIWidget_Press(&self->base);
    Character_Play(self, self->deselectMotion);
}

/* =================================================== UIWidgetOverlayText */

/* 0x002363c0 (120 B) */
UIWidgetOverlayText *UIWidgetOverlayText_ctor(UIWidgetOverlayText *self, GameObject *owner,
                                              int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetOverlayText_vtable;
    self->lines = NULL;
    self->textId = 0;
    self->lineCount = 0;
    self->color = 0;
    self->hasHighlight = 0;
    self->highlightColor = 0;
    self->highlightAlpha = 0xff;
    self->hasDisabled = 0;
    self->disabledColor = 0;
    self->disabledAlpha = 0xff;
    self->height = 0;
    self->alpha = 0xff;
    self->size = 1.0f;
    self->dynamic = 0;
    self->colorSet = 0;
    return self;
}

/* 0x00236440 (124 B) the lines' table freed (they are children) */
UIWidgetOverlayText *UIWidgetOverlayText_dtor(UIWidgetOverlayText *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetOverlayText_vtable;
        if (self->lines != NULL)
            Mem_Free(self->lines, kFile, 792);
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a colour vector (0 .. 255) and alpha as the text's ARGB (inlined) */
static inline u32 OverlayText_Argb(const Vec4 *c, s32 alpha)
{
    return (u32)(alpha << 24 | (s32)c->x << 16 | (s32)c->y << 8 | (s32)c->z);
}

/* a line made for len characters in the font (Mem_New'd at line)
   (inlined) */
static inline TextOverlay *OverlayText_NewLine(UIWidgetOverlayText *self, s32 i, s32 len, int line)
{
    void *mem = Mem_New(400, kFile, line);

    if (mem != NULL)
        mem = (__typeof__(mem))TextOverlay_ctor((TextOverlay *)mem, 1);
    self->lines[i] = (__typeof__(self->lines[i]))mem;
    TextOverlay_Init(self->lines[i], self->fontName, self->materialName, NULL, len);
    return self->lines[i];
}

/* shown at alpha, steady, for good (the defaults) (inlined) */
static inline void OverlayText_ShowLine(TextOverlay *t, s32 alpha)
{
    TextOverlay_Show(t, alpha, 0, 0xff, 0.0f, -1.0f, 1.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                     0.0f);
}

/* line i's y: leading font heights apart (inlined) */
static inline s32 OverlayText_LineY(UIWidgetOverlayText *self, TextOverlay *t, s32 i)
{
    float h = ScreenTextFont_GetHeight((ScreenTextFont *)t->font);

    return (s32)((float)self->y + (float)i * (self->leading * h));
}

/* the localized text of a string's name (inlined) */
static inline char *OverlayText_Localized(const char *name)
{
    LocTable *loc = LOCALIZATION();
    s32 index = 0;

    StringHash_Find(loc->hash, name, &index);
    return loc->strings[index].text;
}

/* line i made for len characters in the font (Mem_New'd at line): a block,
   the length read when the line is set up */
#define OVERLAY_TEXT_NEW_LINE(self, i, len, line) \
    { \
        void *mem_ = Mem_New(400, kFile, line); \
 \
        if (mem_ != NULL) \
            mem_ = TextOverlay_ctor((TextOverlay *)mem_, 1); \
        (self)->lines[i] = (TextOverlay *)mem_; \
        TextOverlay_Init((self)->lines[i], (self)->fontName, (self)->materialName, NULL, len); \
    }

/* shown at alpha, steady, for good (the defaults), on the object itself */
#define OVERLAY_TEXT_SHOW(t, alpha) \
    { float blink = 0.0f; float duration = -1.0f; float scale = 1.0f; \
      TextOverlay_Show(t, alpha, 0, 0xff, blink, duration, scale, 0.0f, -1.0f, scale, 0.0f, blink, 0.0f, 0.0f); }

/* 0x002364c0 (2476 B) vtable slot 28: the font and place, the colours
   (normal, "Highlight...", "Disabled..."), then the lines: the localized
   "TextID" or "Text" broken at '@' (with "Height"), "NumberOfLines"
   "Line<n>"s, "TextDynamicLineCount" empty ones, or the one "Text" */
UIWidgetOverlayText *UIWidgetOverlayText_Init(UIWidgetOverlayText *self, s32 kind,
                                              ParameterBlock *pb)
{
    Vec4 color;
    Vec4 highlight;
    Vec4 disabled;
    char text[0x1e0];
    char key[0x14];                     /* the justification, then a line's name */
    s32 multi;
    s32 hasId;
    s32 i;

    UIWidget_Init(&self->base, kind, pb);
    Vec4_Default(&color);
    Vec4_Default(&highlight);
    Vec4_Default(&disabled);
    ParameterBlock_GetText(pb, "FontName", self->fontName, 0x80);
    ParameterBlock_GetString(pb, "MaterialName", self->fontName, self->materialName, 0x80);
    ParameterBlock_GetInt(pb, "XPosition", 0, &self->x);
    ParameterBlock_GetInt(pb, "YPosition", 0, &self->y);
    ParameterBlock_GetString(pb, "Justification", "Left", key, 0x14);
    ParameterBlock_GetFloat(pb, "LeadingFactor", 1.0f, &self->leading);
    hasId = ParameterBlock_GetText(pb, "TextID", text, 0x1e0);
    if (!hasId) {
        self->dynamic = ParameterBlock_GetInt(pb, "TextDynamicLineLength", 0, &self->lineLength);
        ParameterBlock_GetInt(pb, "TextDynamicLineCount", 0, &self->lineCount);
    }
    if (self->dynamic == 0)
        multi = ParameterBlock_GetInt(pb, "NumberOfLines", 1, &self->lineCount);
    ParameterBlock_GetFloat(pb, "Depth", 1.0f, &self->size);
    ParameterBlock_GetVector(pb, "Color", &((const Vec4 &)Vec4Make(40.0f, 40.0f, 40.0f, 1.0f)).x, &color.x);
    ParameterBlock_GetInt(pb, "Alpha", 0xff, &self->alpha);
    self->color = OverlayText_Argb(&color, self->alpha);
    if (ParameterBlock_GetVector(pb, "HighlightColor", &color.x, &highlight.x))
        self->hasHighlight = 1;
    if (ParameterBlock_GetInt(pb, "HighlightAlpha", self->alpha, &self->highlightAlpha))
        self->hasHighlight = 1;
    self->highlightColor = OverlayText_Argb(&highlight, self->highlightAlpha);
    if (ParameterBlock_GetVector(pb, "DisabledColor", &color.x, &disabled.x))
        self->hasDisabled = 1;
    if (ParameterBlock_GetInt(pb, "DisabledAlpha", self->alpha, &self->disabledAlpha))
        self->hasDisabled = 1;
    self->disabledColor = OverlayText_Argb(&disabled, self->disabledAlpha);
    ParameterBlock_GetInt(pb, "Height", 0, &self->height);
    if (strcmp(key, "Right") == 0)
        self->justify = UIOT_RIGHT;
    else if (strcmp(key, "CenterBoth") == 0)
        self->justify = UIOT_CENTER_BOTH;
    else if (strcmp(key, "CenterVertical") == 0)
        self->justify = UIOT_CENTER_VERTICAL;
    else if (strcmp(key, "CenterHorizontal") == 0)
        self->justify = UIOT_CENTER_HORIZONTAL;
    else
        self->justify = UIOT_LEFT;

    if (hasId) {
        UIWidgetOverlayText_SetLines(self, OverlayText_Localized(text));
    } else if (self->dynamic != 0) {
        self->lines = (TextOverlay **)Mem_AllocTemp(self->lineCount << 2, kFile, 870);
        for (i = 0; i < self->lineCount; i++) {
            OVERLAY_TEXT_NEW_LINE(self, i, self->lineLength, 874)
            OVERLAY_TEXT_SHOW(self->lines[i], 0xff);
            TextOverlay_SetJustify(self->lines[i], self->justify);
            TextOverlay_SetColorUnlocked(self->lines[i], self->color);
            TextOverlay_SetText(self->lines[i], "");
            TextOverlay_MoveTo(self->lines[i], self->x, OverlayText_LineY(self, self->lines[i], i), 0.0f);
            TextOverlay_FadeTo(self->lines[i], self->alpha, 0.0f);
            TextOverlay_SetTextSize(self->lines[i], self->size);
            GameObject_AddChild(&self->base.base, &self->lines[i]->base, (u32)-1);
        }
    } else if (multi) {
        self->lines = (TextOverlay **)Mem_AllocTemp(self->lineCount << 2, kFile, 889);
        for (i = 0; i < self->lineCount; i++) {
            snprintf(key, 0x14, "Line%d", i + 1);
            ParameterBlock_GetText(pb, key, text, 0x1e0);
            OVERLAY_TEXT_NEW_LINE(self, i, strlen(text), 895)
            GameObject_AddChild(&self->base.base, &self->lines[i]->base, (u32)-1);
            OVERLAY_TEXT_SHOW(self->lines[i], 0xff);
            TextOverlay_SetJustify(self->lines[i], self->justify);
            TextOverlay_SetColorUnlocked(self->lines[i], self->color);
            TextOverlay_SetText(self->lines[i], text);
            TextOverlay_MoveTo(self->lines[i], self->x, OverlayText_LineY(self, self->lines[i], i), 0.0f);
            TextOverlay_FadeTo(self->lines[i], self->alpha, 0.0f);
            TextOverlay_SetTextSize(self->lines[i], self->size);
        }
    } else {
        ParameterBlock_GetText(pb, "Text", text, 0x1e0);
        if (self->height != 0) {
            UIWidgetOverlayText_SetLines(self, text);
        } else {
            self->lineCount = 1;
            self->lines = (TextOverlay **)Mem_AllocTemp(self->lineCount << 2, kFile, 917);
            OVERLAY_TEXT_NEW_LINE(self, 0, strlen(text), 918)
            GameObject_AddChild(&self->base.base, &self->lines[0]->base, (u32)-1);
            OVERLAY_TEXT_SHOW(self->lines[0], 0xff);
            TextOverlay_SetText(self->lines[0], text);
            TextOverlay_SetJustify(self->lines[0], self->justify);
            TextOverlay_SetColorUnlocked(self->lines[0], self->color);
            TextOverlay_MoveTo(self->lines[0], self->x, self->y, 0.0f);
            TextOverlay_FadeTo(self->lines[0], self->alpha, 0.0f);
            TextOverlay_SetTextSize(self->lines[0], self->size);
        }
    }
    return self;
}

/* 0x00236e70 (12 B) vtable slot 27 (the inline's copy) */
UIWidgetOverlayText *UIWidgetOverlayText_InitDefault(UIWidgetOverlayText *self, s32 kind)
{
    self->base.kind = kind;
    return self;
}

/* 0x00236e80 (812 B) the lines made again, one for each part of text
   broken at '@' ("Height" apart, else the font's) */
void UIWidgetOverlayText_SetLines(UIWidgetOverlayText *self, char *text)
{
    s32 k;
    s32 i;
    char *end;
    char *start;
    char *at;

    if (self->lines != NULL) {
        for (k = 0; k < self->lineCount; k++) {
            GameObject_Unlink(&self->lines[k]->base);
            GO_CALL(self->lines[k], GO_SLOT_RELEASE, void (*)(GameObject *))(&self->lines[k]->base);
        }
        Mem_Free(self->lines, kFile, 968);
        self->lines = NULL;
    }
    self->lineCount = 0;
    i = -1;
    end = text + strlen(text);
    start = text;
    at = NULL;
    while (at != end) {
        at = Str_FindChar(text, '@');
        if (at == NULL)
            at = end;
        i++;
        self->lineCount++;
        self->lines = (TextOverlay **)Mem_Realloc(self->lines, self->lineCount << 2, kFile, 991);
        /* (the rest of the text given, the line cut at its length) */
        OverlayText_NewLine(self, i, at - start, 992);
        GameObject_AddChild(&self->base.base, &self->lines[i]->base, (u32)-1);
        TextOverlay_SetText(self->lines[i], start);
        TextOverlay_FadeTo(self->lines[i], self->alpha, 0.0f);
        TextOverlay_SetTextSize(self->lines[i], self->size);
        TextOverlay_SetJustify(self->lines[i], self->justify);
        TextOverlay_SetColorUnlocked(self->lines[i], self->color);
        if (self->height != 0) {
            TextOverlay_MoveTo(self->lines[i], self->x, self->y + self->height * i, 0.0f);
        } else {
            TextOverlay_MoveTo(self->lines[i], self->x, OverlayText_LineY(self, self->lines[i], i), 0.0f);
        }
        OverlayText_ShowLine(self->lines[i], 0xff);
        text = at + 1;
        start = text;
    }
}

/* 0x002371b0 (396 B) the dynamic lines filled with the parts of text
   broken at '@' (no more than there are: not checked, as the original),
   the rest emptied */
void UIWidgetOverlayText_FillLines(UIWidgetOverlayText *self, char *text)
{
    char *end;
    char *start;
    char *at;
    char c;
    s32 i;
    s32 j;

    end = text + strlen(text);
    i = -1;
    start = text;
    at = NULL;
    while (at != end) {
        at = Str_FindChar(text, '@');
        if (at == NULL)
            at = end;
        c = *at;
        i++;
        *at = '\0';
        TextOverlay_SetText(self->lines[i], start);
        OverlayText_ShowLine(self->lines[i], 0xff);
        *at = c;
        text = at + 1;
        start = text;
    }
    for (j = i + 1; j < self->lineCount; j++)
        TextOverlay_SetText(self->lines[j], "");
}

/* 0x00237340 (56 B) text shown (the dynamic lines filled, else made) */
void UIWidgetOverlayText_SetText(UIWidgetOverlayText *self, char *text)
{
    if (self->dynamic != 0)
        UIWidgetOverlayText_FillLines(self, text);
    else
        UIWidgetOverlayText_SetLines(self, text);
}

/* 0x00237380 (44 B) vtable slot 42: the localized textId shown again. 1 */
int UIWidgetOverlayText_Shutdown(UIWidgetOverlayText *self)
{
    if (self->textId != 0)
        UIWidgetOverlayText_SetTextId(self, self->textId);
    return 1;
}

/* 0x002373b0 (100 B) the localized string id shown */
void UIWidgetOverlayText_SetTextId(UIWidgetOverlayText *self, s32 id)
{
    if (self->dynamic != 0)
        UIWidgetOverlayText_FillLines(self, LOCALIZATION()->strings[id].text);
    else
        UIWidgetOverlayText_SetLines(self, LOCALIZATION()->strings[id].text);
}

/* 0x00237420 (200 B) vtable slot 40: the lines moved to x, y (the font's
   spacing) */
void UIWidgetOverlayText_MoveTo(UIWidgetOverlayText *self, s32 x, s32 y)
{
    s32 i;

    self->x = x;
    self->y = y;
    for (i = 0; i < self->lineCount; i++)
    {
            float h = ScreenTextFont_GetHeight((ScreenTextFont *)self->lines[i]->font);

            TextOverlay_MoveTo(self->lines[i], x, (s32)((float)y + (float)i * (self->leading * h)), 0.0f);
        }
}

/* 0x002374f0 (48 B) vtable slot 39: x, y, the size, 1 */
Vec4 *UIWidgetOverlayText_GetPosition(Vec4 *out, UIWidgetOverlayText *self)
{
    VEC4_SET(out, (float)self->x, (float)self->y, self->size, 1.0f);
    return out;
}

/* 0x00237520 (256 B) vtable slot 30: highlighted (with the colours
   given), the lines shown */
void UIWidgetOverlayText_Focus(UIWidgetOverlayText *self)
{
    s32 i;

    UIWidget_Focus(&self->base);
    if (self->hasHighlight != 0) {
        for (i = 0; i < self->lineCount; i++) {
            TextOverlay_SetColorUnlocked(self->lines[i], self->highlightColor);
            TextOverlay_FadeTo(self->lines[i], self->highlightAlpha, 0.0f);
        }
    }
    for (i = 0; i < self->lineCount; i++)
        OverlayText_ShowLine(self->lines[i], self->alpha);
}

/* 0x00237620 (320 B) vtable slot 31: the disabled colours (when given,
   highlighted, and disabled), else the normal ones; with no highlight the
   lines hidden */
void UIWidgetOverlayText_Unfocus(UIWidgetOverlayText *self)
{
    s32 i;

    UIWidget_Unfocus(&self->base);
    if (self->hasHighlight != 0 && self->hasDisabled != 0 && self->base.disabled != 0) {
        for (i = 0; i < self->lineCount; i++) {
            TextOverlay_SetColorUnlocked(self->lines[i], self->disabledColor);
            TextOverlay_FadeTo(self->lines[i], self->disabledAlpha, 0.0f);
        }
    } else if (self->hasHighlight != 0) {
        for (i = 0; i < self->lineCount; i++) {
            TextOverlay_SetColorUnlocked(self->lines[i], self->color);
            TextOverlay_FadeTo(self->lines[i], self->alpha, 0.0f);
        }
    } else {
        for (i = 0; i < self->lineCount; i++)
            TextOverlay_Hide(self->lines[i]);
    }
}

/* 0x00237760 (88 B) vtable slot 32: the look refreshed */
void UIWidgetOverlayText_Enable(UIWidgetOverlayText *self)
{
    UIWidget_Enable(&self->base);
    if (!(self->base.focused == 0))
        GO_CALL(self, UIWIDGET_SLOT_FOCUS, void (*)(UIWidgetOverlayText *))(self);
    else
        GO_CALL(self, UIWIDGET_SLOT_UNFOCUS, void (*)(UIWidgetOverlayText *))(self);
}

/* 0x002377c0 (200 B) vtable slot 33: the disabled colours, else hidden */
void UIWidgetOverlayText_Disable(UIWidgetOverlayText *self)
{
    s32 i;

    UIWidget_Disable(&self->base);
    if (self->hasDisabled != 0)
        {
        for (i = 0; i < self->lineCount; i++) {
            TextOverlay_SetColorUnlocked(self->lines[i], self->disabledColor);
            TextOverlay_FadeTo(self->lines[i], self->disabledAlpha, 0.0f);
        }
    }
    else
        {
        for (i = 0; i < self->lineCount; i++)
            TextOverlay_Hide(self->lines[i]);
    }
}

/* 0x00237890 (144 B) vtable slot 34: the normal colours back */
void UIWidgetOverlayText_Press(UIWidgetOverlayText *self)
{
    s32 i;

    UIWidget_Press(&self->base);
    if (self->hasHighlight != 0) {
        for (i = 0; i < self->lineCount; i++) {
            TextOverlay_SetColorUnlocked(self->lines[i], self->color);
            TextOverlay_FadeTo(self->lines[i], self->alpha, 0.0f);
        }
    }
}

/* 0x00237920 (116 B) the lines' colour */
void UIWidgetOverlayText_SetColor(UIWidgetOverlayText *self, u32 color)
{
    s32 i;

    self->color = color;
    for (i = 0; i < self->lineCount; i++)
        TextOverlay_SetColorUnlocked(self->lines[i], self->color);
    self->colorSet = 1;
}

/* 0x002379a0 (136 B) the lines faded to alpha over time */
void UIWidgetOverlayText_FadeTo(UIWidgetOverlayText *self, u32 alpha, float time)
{
    s32 i;

    self->alpha = alpha;
    for (i = 0; i < self->lineCount; i++)
        TextOverlay_FadeTo(self->lines[i], alpha, time);
}

/* ============================================== UIWidgetStaticUserRotate */

/* 0x00237a30 (156 B) */
UIWidgetStaticUserRotate *UIWidgetStaticUserRotate_ctor(UIWidgetStaticUserRotate *self,
                                                        GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetStaticUserRotate_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->home);
    self->model = NULL;
    self->field_ac[0] = 0;
    self->field_ac[1] = 0;
    self->field_ac[2] = 0;
    self->xRotate = 0;
    self->yRotate = 0;
    self->zRotate = 0;
    self->xVelocity = 0.0f;
    self->yVelocity = 0.0f;
    self->zVelocity = 0.0f;
    {
        Vec4 t;                                     /* Vec4(0, 0, 0, 1): a temporary */

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->position = t;
    }
    self->paused = 1;
    self->twoPi = TWO_PI;
    return self;
}

/* 0x00237ad0 (96 B) */
UIWidgetStaticUserRotate *UIWidgetStaticUserRotate_dtor(UIWidgetStaticUserRotate *self,
                                                        short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetStaticUserRotate_vtable;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00237b30 (620 B) vtable slot 28: the turns, the model ("SLT") placed
   at "Position" (else where it is) and oriented ("LookVector" and
   "UpVector") */
UIWidgetStaticUserRotate *UIWidgetStaticUserRotate_Init(UIWidgetStaticUserRotate *self, s32 kind,
                                                        ParameterBlock *pb)
{
    Vec4 look;
    Vec4 up;
    char path[0x104];
    void *mem;
    s32 isLit;

    UIWidget_Init(&self->base, kind, pb);
    Vec4_Default(&look);
    Vec4_Default(&up);
    ParameterBlock_GetInt(pb, "IsLit", 0, &isLit);  /* (unused: as the original) */
    ParameterBlock_GetInt(pb, "XRotate", 0, &self->xRotate);
    ParameterBlock_GetInt(pb, "YRotate", 0, &self->yRotate);
    ParameterBlock_GetInt(pb, "ZRotate", 0, &self->zRotate);
    ParameterBlock_GetInt(pb, "StartPaused", 1, &self->paused);
    ParameterBlock_GetFloat(pb, "XVelocity", 0.0f, &self->xVelocity);
    ParameterBlock_GetFloat(pb, "YVelocity", 0.0f, &self->yVelocity);
    ParameterBlock_GetFloat(pb, "ZVelocity", 0.0f, &self->zVelocity);
    self->base.kind = kind;
    mem = Mem_New(0x1d0, kFile, 1291);
    if (mem != NULL)
        mem = (__typeof__(mem))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)mem, 1);
    self->model = (__typeof__(self->model))mem;
    ParameterBlock_GetText(pb, "SLT", path, 0x104);
    if (GameObject_AddChild(&self->base.base, RO_LOAD(self->model, path), 0) != NULL) {
        if (ParameterBlock_GetVector(pb, "Position", VectorDefault(1.0f, 1.0f, 1.0f, 1.0f).v,
                                     &self->position.x))
            SoultreeObject_SetPosition(&self->model->node, &self->position);
        else
            SoultreeObject_GetPosition(&self->model->node, &self->position);
        self->home = self->position;
        if (ParameterBlock_GetVector(pb, "LookVector", VectorDefault(0.0f, 0.0f, 1.0f, 1.0f).v,
                                     &look.x) &&
            ParameterBlock_GetVector(pb, "UpVector", VectorDefault(0.0f, 0.0f, 1.0f, 1.0f).v,
                                     &up.x))
            SoultreeObject_SetOrientation(&self->model->node, &look, &up, 1, 0, 0);
    }
    return self;
}

/* 0x00237da0 (56 B) vtable slot 30: turning, the tree activated */
void UIWidgetStaticUserRotate_Focus(UIWidgetStaticUserRotate *self)
{
    UIWidget_Focus(&self->base);
    self->paused = 0;
    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
}

/* 0x00237de0 (60 B) vtable slot 31: still, the tree deactivated */
void UIWidgetStaticUserRotate_Unfocus(UIWidgetStaticUserRotate *self)
{
    UIWidget_Unfocus(&self->base);
    self->paused = 1;
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
}

/* 0x00237e20 (140 B) vtable slot 12: turned about the axes set, kept in
   place */
int UIWidgetStaticUserRotate_Tick(UIWidgetStaticUserRotate *self, float dt)
{
    if (self->paused == 0) {
        if (self->xRotate != 0)
            UIWidgetStaticUserRotate_RotateX(self, dt);
        if (self->yRotate != 0)
            UIWidgetStaticUserRotate_RotateY(self, dt);
        if (self->zRotate != 0)
            UIWidgetStaticUserRotate_RotateZ(self, dt);
        UIWidgetStaticUserRotate_Place(self, dt);
    }
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x00237eb0 (44 B) */
void UIWidgetStaticUserRotate_Place(UIWidgetStaticUserRotate *self, float dt)  /* (dt unused) */
{
    if (self->model != NULL)
        SoultreeObject_SetPosition(&self->model->node, &self->position);
}

/* 0x00237ee0 (80 B) xVelocity turns a second about x */
void UIWidgetStaticUserRotate_RotateX(UIWidgetStaticUserRotate *self, float dt)
{
    Vec4 axis;

    if (self->model != NULL) {
        Vec4_Set(&axis, 1.0f, 0.0f, 0.0f, 1.0f);
        SoultreeObject_Rotate(&self->model->node, &axis, dt * self->xVelocity * self->twoPi);
    }
}

/* 0x00237f30 (80 B) */
void UIWidgetStaticUserRotate_RotateY(UIWidgetStaticUserRotate *self, float dt)
{
    Vec4 axis;

    if (self->model != NULL) {
        Vec4_Set(&axis, 0.0f, 1.0f, 0.0f, 1.0f);
        SoultreeObject_Rotate(&self->model->node, &axis, dt * self->yVelocity * self->twoPi);
    }
}

/* 0x00237f80 (80 B) */
void UIWidgetStaticUserRotate_RotateZ(UIWidgetStaticUserRotate *self, float dt)
{
    Vec4 axis;

    if (self->model != NULL) {
        Vec4_Set(&axis, 0.0f, 0.0f, 1.0f, 1.0f);
        SoultreeObject_Rotate(&self->model->node, &axis, dt * self->zVelocity * self->twoPi);
    }
}

/* =============================================== UIWidgetMovementControl */

/* 0x00237fd0 (116 B) */
UIWidgetMovementControl *UIWidgetMovementControl_ctor(UIWidgetMovementControl *self,
                                                      GameObject *owner, int active)
{
    s32 i;

    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetMovementControl_vtable;
    self->gridSize = 0;
    for (i = 0; i < 16; i++)
        self->actions[i] = 0;
    return self;
}

/* 0x00238050 (96 B) */
UIWidgetMovementControl *UIWidgetMovementControl_dtor(UIWidgetMovementControl *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetMovementControl_vtable;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the buttons' actions, "Lpad_Left" .. "Start" (inlined in both kinds'
   Init) */
static inline void Movement_ReadActions(ParameterBlock *pb, s32 *actions)
{
    ParameterBlock_GetInt(pb, "Lpad_Left", 0, &actions[0]);
    ParameterBlock_GetInt(pb, "Lpad_Right", 0, &actions[1]);
    ParameterBlock_GetInt(pb, "Lpad_Up", 0, &actions[2]);
    ParameterBlock_GetInt(pb, "Lpad_Down", 0, &actions[3]);
    ParameterBlock_GetInt(pb, "Square", 0, &actions[4]);
    ParameterBlock_GetInt(pb, "Circle", 0, &actions[5]);
    ParameterBlock_GetInt(pb, "Triangle", 0, &actions[6]);
    ParameterBlock_GetInt(pb, "X", 0, &actions[7]);
    ParameterBlock_GetInt(pb, "L1", 0, &actions[8]);
    ParameterBlock_GetInt(pb, "L2", 0, &actions[9]);
    ParameterBlock_GetInt(pb, "L3", 0, &actions[10]);
    ParameterBlock_GetInt(pb, "R1", 0, &actions[11]);
    ParameterBlock_GetInt(pb, "R2", 0, &actions[12]);
    ParameterBlock_GetInt(pb, "R3", 0, &actions[13]);
    ParameterBlock_GetInt(pb, "Select", 0, &actions[14]);
    ParameterBlock_GetInt(pb, "Start", 0, &actions[15]);
}

/* 0x002380b0 (460 B) vtable slot 28: "GridSize", the buttons' actions */
UIWidgetMovementControl *UIWidgetMovementControl_Init(UIWidgetMovementControl *self, s32 kind,
                                                      ParameterBlock *pb)
{
    UIWidget_Init(&self->base, kind, pb);
    ParameterBlock_GetInt(pb, "GridSize", 0, &self->gridSize);
    Movement_ReadActions(pb, self->actions);
    return self;
}

/* a button's slot 43 call (index i, pad button b) */
#define ON_BUTTON(i, b)         GO_CALL(self, UIWMC_SLOT_ON_BUTTON,                                         void (*)(UIWidgetMovementControl *, s32, s32, s32))(                                     self, i, pad, b)

/* 0x00238280 (564 B) vtable slot 35: a menu key (0x23 .. 0x32: the d-pad,
   the shapes, the shoulders, Select, Start) to its button (slot 43) with
   its pad button */
void UIWidgetMovementControl_OnKey(UIWidgetMovementControl *self, struct ControlEvent *ev,
                                   s32 a2, s32 pad, s32 key)
{
    switch (key) {
    case 0x23:
        ON_BUTTON(0, 15);
        break;
    case 0x24:
        ON_BUTTON(1, 13);
        break;
    case 0x25:
        ON_BUTTON(2, 12);
        break;
    case 0x26:
        ON_BUTTON(3, 14);
        break;
    case 0x27:
        ON_BUTTON(4, 3);
        break;
    case 0x28:
        ON_BUTTON(5, 1);
        break;
    case 0x29:
        ON_BUTTON(6, 0);
        break;
    case 0x2a:
        ON_BUTTON(7, 2);
        break;
    case 0x2b:
        ON_BUTTON(8, 4);
        break;
    case 0x2c:
        ON_BUTTON(9, 6);
        break;
    case 0x2d:
        ON_BUTTON(10, 11);
        break;
    case 0x2e:
        ON_BUTTON(11, 5);
        break;
    case 0x2f:
        ON_BUTTON(12, 7);
        break;
    case 0x30:
        ON_BUTTON(13, 10);
        break;
    case 0x31:
        ON_BUTTON(14, 8);
        break;
    case 0x32:
        ON_BUTTON(15, 9);
        break;
    }
}

/* 0x002384c0 (276 B) vtable slot 43: button i's action on the pad's
   current group, the manager told of it */
void UIWidgetMovementControl_OnButton(UIWidgetMovementControl *self, s32 i, s32 pad,
                                      s32 button)
{
    UIGroup *group = ((UIPage *)((UIManager *)self->base.owner)->page)->pads[pad]->current;
    s32 action;

    if (group == NULL)
        return;
    action = self->actions[i];
    switch (action) {
    case UIMC_NEXT:
        UIGroup_Next(group, NULL);
        break;
    case UIMC_PREV:
        UIGroup_Prev(group, NULL);
        break;
    case UIMC_RIGHT:
        UIGroup_Right(group, self->gridSize);
        break;
    case UIMC_LEFT:
        UIGroup_Left(group, self->gridSize);
        break;
    case UIMC_UP:
        UIGroup_Up(group, self->gridSize);
        break;
    case UIMC_DOWN:
        UIGroup_Down(group, self->gridSize);
        break;
    default:
        if (action > 0)
            UIGroup_SelectIndex(group, action);
        break;
    }
    if (action != 0) {
        UIManager *manager = (UIManager *)self->base.owner;

        GO_CALL(manager, UIM_SLOT_ON_STATE, void (*)(UIManager *, s32, s32, s32, s32))(
            manager, action, 1, 0, 0);
    }
}

/* 0x002385e0 (52 B) vtable slot 30 */
void UIWidgetMovementControl_Focus(UIWidgetMovementControl *self)
{
    UIWidget_Focus(&self->base);
    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
}

/* 0x00238620 (52 B) vtable slot 31 */
void UIWidgetMovementControl_Unfocus(UIWidgetMovementControl *self)
{
    UIWidget_Unfocus(&self->base);
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
}

/* ================================================= UIWidgetMovementGroup */

/* 0x00238660 (80 B) */
UIWidgetMovementGroup *UIWidgetMovementGroup_ctor(UIWidgetMovementGroup *volatile self, GameObject *owner,
                                                  int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetMovementGroup_vtable;
    memset(self->actions, 0, 0x60);
    self->useAllJoysticks = 0;
    return self;
}

/* 0x002386b0 (96 B) */
UIWidgetMovementGroup *UIWidgetMovementGroup_dtor(UIWidgetMovementGroup *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetMovementGroup_vtable;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00238710 (460 B) vtable slot 28: the buttons' actions,
   "UseAllJoysticks" */
UIWidgetMovementGroup *UIWidgetMovementGroup_Init(UIWidgetMovementGroup *self, s32 kind,
                                                  ParameterBlock *pb)
{
    UIWidget_Init(&self->base, kind, pb);
    Movement_ReadActions(pb, self->actions);
    ParameterBlock_GetInt(pb, "UseAllJoysticks", 0, &self->useAllJoysticks);
    return self;
}

/* 0x002388e0 (436 B) vtable slot 35: a menu key to its button */
void UIWidgetMovementGroup_OnKey(UIWidgetMovementGroup *self, struct ControlEvent *ev, s32 a2,
                                 s32 pad, s32 key)
{
    switch (key) {
    case 0x23:
        UIWidgetMovementGroup_OnButton(self, 0, pad, 15);
        break;
    case 0x24:
        UIWidgetMovementGroup_OnButton(self, 1, pad, 13);
        break;
    case 0x25:
        UIWidgetMovementGroup_OnButton(self, 2, pad, 12);
        break;
    case 0x26:
        UIWidgetMovementGroup_OnButton(self, 3, pad, 14);
        break;
    case 0x27:
        UIWidgetMovementGroup_OnButton(self, 4, pad, 3);
        break;
    case 0x28:
        UIWidgetMovementGroup_OnButton(self, 5, pad, 1);
        break;
    case 0x29:
        UIWidgetMovementGroup_OnButton(self, 6, pad, 0);
        break;
    case 0x2a:
        UIWidgetMovementGroup_OnButton(self, 7, pad, 2);
        break;
    case 0x2b:
        UIWidgetMovementGroup_OnButton(self, 8, pad, 4);
        break;
    case 0x2c:
        UIWidgetMovementGroup_OnButton(self, 9, pad, 6);
        break;
    case 0x2d:
        UIWidgetMovementGroup_OnButton(self, 10, pad, 11);
        break;
    case 0x2e:
        UIWidgetMovementGroup_OnButton(self, 11, pad, 5);
        break;
    case 0x2f:
        UIWidgetMovementGroup_OnButton(self, 12, pad, 7);
        break;
    case 0x30:
        UIWidgetMovementGroup_OnButton(self, 13, pad, 10);
        break;
    case 0x31:
        UIWidgetMovementGroup_OnButton(self, 14, pad, 8);
        break;
    case 0x32:
        UIWidgetMovementGroup_OnButton(self, 15, pad, 9);
        break;
    }
}

/* the page shown by the widget's manager (inlined) */
static inline UIPage *Widget_Page(UIWidget *w)
{
    return (UIPage *)((UIManager *)w->owner)->page;
}

/* 0x00238aa0 (288 B) button i's action: the pad (or every pad) moved to
   the previous, the next or the given group of the page */
void UIWidgetMovementGroup_OnButton(UIWidgetMovementGroup *self, s32 i, s32 pad, s32 button)
{
    s32 action = self->actions[i];
    UIPage *page;

    if (self->useAllJoysticks != 0) {
        switch (action) {
        case UIMC_NEXT:
            page = Widget_Page(&self->base);
            GO_CALL(page, UIPAGE_SLOT_NEXT_GROUP_ALL, void (*)(UIPage *, s32))(page, pad);
            break;
        case UIMC_PREV:
            page = Widget_Page(&self->base);
            GO_CALL(page, UIPAGE_SLOT_PREV_GROUP_ALL, void (*)(UIPage *, s32))(page, pad);
            break;
        default:
            if (action > 0)
                UIPage_SelectGroupAll(Widget_Page(&self->base), pad, action);
            break;
        }
    } else {
        switch (action) {
        case UIMC_NEXT:
            page = Widget_Page(&self->base);
            GO_CALL(page, UIPAGE_SLOT_NEXT_GROUP, void (*)(UIPage *, s32))(page, pad);
            break;
        case UIMC_PREV:
            page = Widget_Page(&self->base);
            GO_CALL(page, UIPAGE_SLOT_PREV_GROUP, void (*)(UIPage *, s32))(page, pad);
            break;
        default:
            if (action > 0)
                UIPage_SelectGroup(Widget_Page(&self->base), pad, action);
            break;
        }
    }
}

/* 0x00238bc0 (52 B) vtable slot 30 */
void UIWidgetMovementGroup_Focus(UIWidgetMovementGroup *self)
{
    UIWidget_Focus(&self->base);
    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
}

/* 0x00238c00 (52 B) vtable slot 31 */
void UIWidgetMovementGroup_Unfocus(UIWidgetMovementGroup *self)
{
    UIWidget_Unfocus(&self->base);
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
}

/* ============================================ UIWidgetStaticUserRotateDL */

/* 0x00238c40 (140 B) */
UIWidgetStaticUserRotateDL *UIWidgetStaticUserRotateDL_ctor(UIWidgetStaticUserRotateDL *self,
                                                            GameObject *owner, int active)
{
    UIWidgetStaticUserRotate_ctor(&self->base, owner, active);
    self->base.base.base.vptr = UIWidgetStaticUserRotateDL_vtable;
    Vec4_Default(&self->look);
    Vec4_Default(&self->up);
    self->isLit = 0;
    self->loadDelay = 0.0f;
    {
        Vec4 t0;
        Vec4 t1;

        t0.z = 0.0f;
        t0.y = 0.0f;
        t0.x = 0.0f;
        t0.w = 1.0f;
        t1.w = 1.0f;
        t1.z = 0.0f;
        t1.y = 0.0f;
        t1.x = 0.0f;
    }
    self->loaded = 0;
    self->loadPending = 0;
    self->cleanFromMemory = 0;
    self->field_20c = 0;
    self->matrixSaved = 0;
    self->hasPosition = 0;
    self->hasOrientation = 0;
    return self;
}

/* 0x00238cd0 (472 B) vtable slot 28: the placement, the turns, the model
   named ("SLT"; loaded on focus) */
UIWidgetStaticUserRotateDL *UIWidgetStaticUserRotateDL_Init(UIWidgetStaticUserRotateDL *self,
                                                            s32 kind, ParameterBlock *pb)
{
    float pos[4];
    float lookDef[4];
    UIWidgetStaticUserRotate *r = &self->base;
    bool ok;

    UIWidget_Init(&r->base, kind, pb);
    pos[0] = 1.0f; pos[1] = 1.0f; pos[2] = 1.0f; pos[3] = 1.0f;
    self->hasPosition = ParameterBlock_GetVector(pb, "Position", pos, &r->position.x);
    lookDef[0] = 0.0f; lookDef[1] = 0.0f; lookDef[2] = 1.0f; lookDef[3] = 1.0f;
    self->hasOrientation = ParameterBlock_GetVector(pb, "LookVector", lookDef, &self->look.x);
    ok = false;
    if (self->hasOrientation) {
        float upDef[4];

        upDef[0] = 0.0f; upDef[1] = 0.0f; upDef[2] = 1.0f; upDef[3] = 1.0f;
        if (ParameterBlock_GetVector(pb, "UpVector", upDef, &self->up.x))
            ok = true;
    }
    self->hasOrientation = ok;
    ParameterBlock_GetInt(pb, "IsLit", 0, &self->isLit);
    ParameterBlock_GetInt(pb, "XRotate", 0, &r->xRotate);
    ParameterBlock_GetInt(pb, "YRotate", 0, &r->yRotate);
    ParameterBlock_GetInt(pb, "ZRotate", 0, &r->zRotate);
    ParameterBlock_GetInt(pb, "StartPaused", 1, &r->paused);
    ParameterBlock_GetFloat(pb, "XVelocity", 0.0f, &r->xVelocity);
    ParameterBlock_GetFloat(pb, "YVelocity", 0.0f, &r->yVelocity);
    ParameterBlock_GetFloat(pb, "ZVelocity", 0.0f, &r->zVelocity);
    ParameterBlock_GetInt(pb, "CleanFromMemory", 0, &self->cleanFromMemory);
    ParameterBlock_GetText(pb, "SLT", self->slt, 0x104);
    return self;
}

/* 0x00238eb0 (320 B) vtable slot 30: the model loaded (or the delay
   started), then as UIWidgetStaticUserRotate's (focused twice: as the
   original) */
void UIWidgetStaticUserRotateDL_Focus(UIWidgetStaticUserRotateDL *self)
{
    UIWidget_Focus(&self->base.base);
    if (self->loaded == 0) {
        if (self->loadDelay > 0.0f) {
            self->loadStart = Timer_Ms();
            self->loadPending = 1;
        } else {
            self->loaded = UIWidgetStaticUserRotateDL_Load(self);
        }
    }
    UIWidgetStaticUserRotate_Focus(&self->base);
}

/* 0x00238ff0 (96 B) vtable slot 31: the model dropped
   ("CleanFromMemory"), then as UIWidgetStaticUserRotate's */
void UIWidgetStaticUserRotateDL_Unfocus(UIWidgetStaticUserRotateDL *self)
{
    UIWidget_Unfocus(&self->base.base);
    if (self->cleanFromMemory != 0 && self->loaded != 0)
        self->loaded = !UIWidgetStaticUserRotateDL_Unload(self);
    UIWidgetStaticUserRotate_Unfocus(&self->base);
}

/* 0x00239050 (304 B) the model loaded and made a child, placed (as given
   or where it is), its matrix put back when kept; the manager's materials
   loaded. 0 when it could not be added */
int UIWidgetStaticUserRotateDL_Load(UIWidgetStaticUserRotateDL *self)
{
    UIWidgetStaticUserRotate *r = &self->base;
    GameObject *owner;
    GameObject *go;
    void *mem;
    int ok = 1;

    mem = Mem_New(0x1d0, kFile, 1870);
    if (mem != NULL)
        mem = (__typeof__(mem))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)mem, 1);
    r->model = (__typeof__(r->model))mem;
    go = RO_LOAD(r->model, self->slt);
    if (GameObject_AddChild(&r->base.base, go, (u32)-1) == NULL) {
        ok = 0;
    } else {
        if (!(self->hasPosition == 0))
        SoultreeObject_SetPosition(&r->model->node, &r->position);
    else
        SoultreeObject_GetPosition(&r->model->node, &r->position);
    if (!(self->hasOrientation == 0))
    SoultreeObject_SetOrientation(&r->model->node, &self->look, &self->up, 1, 0, 0);
    else
        SoultreeObject_GetLocalAxes(&r->model->node, &self->look, &self->up);
    if (self->matrixSaved != 0)
        SoultreeObject_SetLocalMatrix(&r->model->node, self->matrix);
    self->matrixSaved = 0;
    }
    owner = r->base.owner;
    GO_CALL(owner, UIM_SLOT_LOAD_MATERIALS, void (*)(GameObject *))(owner);
    return ok;
}

/* 0x00239180 (100 B) the model's matrix kept, the model dropped. 1 */
int UIWidgetStaticUserRotateDL_Unload(UIWidgetStaticUserRotateDL *self)
{
    if (self->base.model != NULL) {
        self->matrixSaved = 1;
        SoultreeObject_GetLocal(&self->base.model->node, self->matrix);
        GameObject_Unlink(&self->base.model->node.go);
        GO_CALL(&self->base.model->node.go, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->base.model->node.go);
        self->base.model = NULL;
    }
    return 1;
}

/* 0x002391f0 (356 B) vtable slot 12: the delayed load done once the
   delay is over; turned when loaded */
int UIWidgetStaticUserRotateDL_Tick(UIWidgetStaticUserRotateDL *self, float dt)
{
    if (self->loadPending != 0 &&
        (float)(((s64)Timer_Ms() - self->loadStart) / 1000) > self->loadDelay) {
        self->loaded = UIWidgetStaticUserRotateDL_Load(self);
        self->loadPending = 0;
    }
    if (!(self->loaded != 0))
        return GameObject_Tick(&self->base.base.base, dt);
    return UIWidgetStaticUserRotate_Tick(&self->base, dt);
}

/* ========================================================= UIWidgetIcon */

/* 0x00239360 (64 B) */
UIWidgetIcon *UIWidgetIcon_ctor(UIWidgetIcon *self, GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetIcon_vtable;
    self->object = NULL;
    self->materialId = -1;
    return self;
}

/* 0x002393a0 (120 B) */
UIWidgetIcon *UIWidgetIcon_dtor(UIWidgetIcon *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetIcon_vtable;
        if (self->object != NULL)
            ScreenObject_dtor(self->object, 1);
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a texture name read (key, else alt), its extension cut (inlined) */
static inline void Icon_ReadTexture(ParameterBlock *pb, const char *key, const char *alt, char *name)
{
    char *ext;

    if (!ParameterBlock_GetString(pb, key, "*INVALID*", name, 0x104))
        ParameterBlock_GetString(pb, alt, "*INVALID*", name, 0x104);
    ext = Path_FindExtension(name);
    if (ext != NULL)
        memset(ext, 0, strlen(ext));
}

/* where the rectangle goes: the "...MapRect", else the "...XLocation",
   "...YLocation" it starts at with the part's size (inlined) */
static inline void Icon_ReadMap(ParameterBlock *pb, const char *mapKey, const char *xKey,
                         const char *yKey, const s32 *def, const s32 *part, s32 *map)
{
    s32 y;
    s32 x;

    if (!ParameterBlock_GetColor(pb, mapKey, def, map)) {
        x = 0;
        y = 0;
        ParameterBlock_GetInt(pb, xKey, 0, &x);
        ParameterBlock_GetInt(pb, yKey, 0, &y);
        map[0] = x;
        map[1] = y;
        map[2] = map[0] + (part[2] - part[0]);
        map[3] = map[1] + (part[3] - part[1]);
    }
}

/* the rectangle set to map (inlined) */
static inline void Icon_SetPos(ScreenObject *o, float x, float y)
{
    o->x = x;
    o->y = y;
}
static inline void Icon_SetW(ScreenObject *o, float w)
{
    o->w = w;
}
static inline void Icon_SetH(ScreenObject *o, float h)
{
    o->h = h;
}
static inline void Icon_SetAlpha(ScreenObject *o, s16 a)
{
    o->alpha = a;
}
static inline void Icon_SetDepth(ScreenObject *o, float d)
{
    o->depth = d;
}
static inline void Icon_SetArgb(ScreenObject *o, s32 c)
{
    o->field_14 = c;
}
static inline void Icon_Place(ScreenObject *o, const s32 *map)
{
    Icon_SetPos(o, (float)map[0], (float)map[1]);
    o->w = (float)(map[2] - map[0]);
    o->h = (float)(map[3] - map[1]);
}

/* the texture's part drawn (inlined) */
static inline void Icon_SetRect(ScreenObject *o, float u0, float v0, float u1, float v1)
{
    o->rect[0] = u0;
    o->rect[1] = v0;
    o->rect[2] = u1;
    o->rect[3] = v1;
    BIT_OF(o->flags40, 0, 0) = 1;
}
static inline void Icon_SetPart(ScreenObject *o, const s32 *part)
{
    Icon_SetRect(o, (float)part[0], (float)part[2], (float)part[1], (float)part[3]);
}
static inline void Icon_SetPivot(ScreenObject *o, float x, float y)
{
    o->pivotX = x;
    o->pivotY = y;
}
static inline void Icon_SetAngle(ScreenObject *o, float a, float x, float y)
{
    o->angle = a;
    o->pivotX = x;
    o->pivotY = y;
}

/* a "...Depth" below 0: just in front of the far end (inlined) */
static inline float Icon_Depth(float depth)
{
    if (depth < 0.0f)
        depth = (float)(g_videoCard->zmask - 300);
    return depth;
}

/* a colour vector (0 .. 255) as the rectangle's opaque ARGB (inlined) */
static inline s32 Icon_Argb(const Vec4 *c)
{
    return (s32)0xff000000 | (s32)c->x << 16 | (s32)c->y << 8 | (s32)c->z;
}

/* 0x00239420 (1304 B) vtable slot 28: the rectangle of the "Material"
   (else "Texture"): its part ("PartialRect"), where it goes, turned
   ("Angle" about "PivotX", "PivotY"), "Alpha", "Depth", "Color" */
UIWidgetIcon *UIWidgetIcon_Init(UIWidgetIcon *self, s32 kind, ParameterBlock *pb)
{
    char name[0x104];
    s32 def[4];
    s32 map[4];
    s32 part[4];
    Vec4 color;
    void *mem;
    float angle;
    float pivotX;
    float pivotY;
    s32 alpha;
    float depth;
    s32 hasPart;

    UIWidget_Init(&self->base, kind, pb);
    angle = 0.0f;
    pivotX = 0.0f;
    hasPart = 0;
    pivotY = 0.0f;
    Vec4_Default(&color);
    Icon_ReadTexture(pb, "Material", "Texture", name);
    mem = (void *)Mem_New(0x4c, kFile, 1988);
    if (mem != NULL)
        mem = (__typeof__(mem))ScreenObject_ctor((ScreenObject *)mem);
    self->object = ScreenObject_Setup((ScreenObject *)mem, name, 0.0f, 0.0f, 0);
    self->materialId = (*self->object->geom)->materialId;
    def[0] = 0;
    def[2] = (s32)self->object->w;
    def[1] = 0;
    def[3] = (s32)self->object->h;
    if (ParameterBlock_GetFloat(pb, "Angle", 0.0f, &angle)) {
        ParameterBlock_GetFloat(pb, "PivotX", 0.0f, &pivotX);
        ParameterBlock_GetFloat(pb, "PivotY", 0.0f, &pivotY);
    }
    if (ParameterBlock_GetColor(pb, "PartialRect", def, part))
        hasPart = 1;
    Icon_ReadMap(pb, "MapRect", "XLocation", "YLocation", def, part, map);
    ParameterBlock_GetInt(pb, "Alpha", 0xff, &alpha);
    ParameterBlock_GetFloat(pb, "Depth", 1.0f, &depth);
    ParameterBlock_GetVector(pb, "Color", &Vec4Make(255.0f, 255.0f, 255.0f, 1.0f).x, &color.x);
    if (depth < 0.0f)
        depth = (float)(g_videoCard->zmask - 300);
    Icon_SetPos(self->object, (float)map[0], (float)map[1]);
    Icon_SetW(self->object, (float)(map[2] - map[0]));
    Icon_SetH(self->object, (float)(map[3] - map[1]));
    Icon_SetAlpha(self->object, (s16)alpha);
    Icon_SetDepth(self->object, depth);
    Icon_SetArgb(self->object, Icon_Argb(&color));
    if (angle > 0.0f) {
        self->object->angle = WrapAngle(angle);
        Icon_SetPivot(self->object, pivotX, pivotY);
    }
    if (hasPart)
        Icon_SetPart(self->object, part);
    return self;
}

/* 0x00239940 (12 B) vtable slot 27 (the inline's copy) */
UIWidgetIcon *UIWidgetIcon_InitDefault(UIWidgetIcon *self, s32 kind)
{
    self->base.kind = kind;
    return self;
}

/* 0x00239950 (48 B) vtable slot 16: the rectangle drawn */
int UIWidgetIcon_Render3D(UIWidgetIcon *self)
{
    ScreenObject_Draw(self->object);
    return GameObject_Render3D(&self->base.base);
}

/* 0x00239980 (36 B) vtable slot 40 */
void UIWidgetIcon_MoveTo(UIWidgetIcon *self, s32 x, s32 y)
{
    __typeof__(self->object) h0 = self->object;
    h0->x = (float)x;
    h0->y = (float)y;
}

/* 0x002399b0 (40 B) vtable slot 39: x, y, 0, 1 */
Vec4 *UIWidgetIcon_GetPosition(Vec4 *out, UIWidgetIcon *self)
{
    VEC4_SET(out, self->object->x, self->object->y, 0.0f, 1.0f);
    return out;
}

/* 0x002399e0 (8 B) vtable slot 30 (the inline's copy) */
void UIWidgetIcon_Focus(UIWidgetIcon *self)
{
    UIWidget_Focus(&self->base);
}

/* 0x002399f0 (8 B) vtable slot 31 (the inline's copy) */
void UIWidgetIcon_Unfocus(UIWidgetIcon *self)
{
    UIWidget_Unfocus(&self->base);
}

/* 0x00239a00 (8 B) vtable slot 12 (the inline's copy) */
int UIWidgetIcon_Tick(UIWidgetIcon *self, float dt)
{
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x00239a10 (12 B) vtable slot 41 */
void UIWidgetIcon_SetAlpha(UIWidgetIcon *self, s16 alpha)
{
    self->object->alpha = alpha;
}

/* 0x00239a20 (100 B) the rectangle's material swapped for materialId */
s32 UIWidgetIcon_SetMaterial(UIWidgetIcon *self, s32 materialId)
{
    PSXSurfaceGeometry *g;
    s32 id = self->materialId;

    if (id != materialId) {
        g = *self->object->geom;
        if (g != NULL)
            VIRTUAL_CALL(g, vptr, 0x14, s32 (*)(PSXSurfaceGeometry *, s32, s32))(g, g->materialId,
                                                                        materialId);
        id = (*self->object->geom)->materialId;
        self->materialId = id;
    }
    return id;
}

/* =============================================== UIWidgetSelectableIcon */

/* 0x00239a90 (76 B) */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_ctor(UIWidgetSelectableIcon *volatile self,
                                                    GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetSelectableIcon_vtable;
    ScreenObject_ctor(&self->selected);
    ScreenObject_ctor(&self->deselected);
    return self;
}

/* 0x00239ae0 (124 B) */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_dtor(UIWidgetSelectableIcon *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetSelectableIcon_vtable;
        ScreenObject_dtor(&self->deselected, -1);
        ScreenObject_dtor(&self->selected, -1);
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* one rectangle read from the keys P... (its colour COLOR), with the
   caller's buffers and the defaults it set once */
#define SELICON_READ(o, P, COLOR) \
    { \
        char *ext; \
 \
        ParameterBlock_GetString(pb, P "Texture", "*INVALID*", name, 0x104); \
        ext = Path_FindExtension(name); \
        if (ext != NULL) \
            memset(ext, 0, strlen(ext)); \
        ScreenObject_Setup((o), name, 0.0f, 0.0f, 0); \
        def[0] = 0; \
        def[2] = (s32)(o)->w; \
        def[1] = 0; \
        def[3] = (s32)(o)->h; \
        if (ParameterBlock_GetColor(pb, P "PartialRect", def, part)) \
            Icon_SetPart((o), part); \
        Icon_ReadMap(pb, P "MapRect", P "XLocation", P "YLocation", def, part, map); \
        Icon_Place((o), map); \
        if (ParameterBlock_GetFloat(pb, P "Angle", 0.0f, &angle)) { \
            ParameterBlock_GetFloat(pb, P "PivotX", 0.0f, &pivotX); \
            ParameterBlock_GetFloat(pb, P "PivotY", 0.0f, &pivotY); \
            (o)->angle = WrapAngle(angle); \
            Icon_SetPivot((o), pivotX, pivotY); \
        } \
        ParameterBlock_GetInt(pb, P "Alpha", 0xff, &alpha); \
        Icon_SetAlpha((o), (s16)alpha); \
        ParameterBlock_GetFloat(pb, P "Depth", 1.0f, &depth); \
        if (depth < 0.0f) \
            depth = (float)(g_videoCard->zmask - 300); \
        Icon_SetDepth((o), depth); \
        ParameterBlock_GetVector(pb, COLOR, &Vec4Make(255.0f, 255.0f, 255.0f, 1.0f).x, &color.x); \
        Icon_SetArgb((o), Icon_Argb(&color)); \
    }

/* 0x00239b60 (2132 B) vtable slot 28: the focused rectangle
   ("Selected...", its colour "Color") and the other ("Deselected...") */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_Init(UIWidgetSelectableIcon *self, s32 kind,
                                                    ParameterBlock *pb)
{
    char name[0x104];
    s32 def[4];
    s32 map[4];
    s32 part[4];
    Vec4 color;
    float angle;
    float pivotX;
    float pivotY;
    s32 alpha;
    float depth;

    UIWidget_Init(&self->base, kind, pb);
    angle = 0.0f;
    pivotX = 0.0f;
    pivotY = 0.0f;
    Vec4_Default(&color);
    SELICON_READ(&self->selected, "Selected", "Color");
    SELICON_READ(&self->deselected, "Deselected", "DeselectedColor");
    return self;
}

/* 0x0023a3c0 (12 B) vtable slot 27 (the inline's copy) */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_InitDefault(UIWidgetSelectableIcon *self,
                                                           s32 kind)
{
    self->base.kind = kind;
    return self;
}

/* 0x0023a3d0 (76 B) vtable slot 16: the focused or the other rectangle */
int UIWidgetSelectableIcon_Render3D(UIWidgetSelectableIcon *self)
{
    if (!(self->base.focused == 0))
        ScreenObject_Draw(&self->selected);
    else
        ScreenObject_Draw(&self->deselected);
    return GameObject_Render3D(&self->base.base);
}

/* 0x0023a420 (8 B) vtable slot 30 (the inline's copy) */
void UIWidgetSelectableIcon_Focus(UIWidgetSelectableIcon *self)
{
    UIWidget_Focus(&self->base);
}

/* 0x0023a430 (8 B) vtable slot 31 (the inline's copy) */
void UIWidgetSelectableIcon_Unfocus(UIWidgetSelectableIcon *self)
{
    UIWidget_Unfocus(&self->base);
}

/* 0x0023a440 (8 B) vtable slot 12 (the inline's copy) */
int UIWidgetSelectableIcon_Tick(UIWidgetSelectableIcon *self, float dt)
{
    return GameObject_Tick(&self->base.base, dt);
}

/* =============================================== UIWidgetSoultreeRotate */

/* 0x0023a450 (280 B) */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_ctor(UIWidgetSoultreeRotate *self,
                                                    GameObject *owner, int active)
{
    UIWidget_ctor(&self->base, owner, active);
    self->base.base.vptr = UIWidgetSoultreeRotate_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->field_80);
    Vec4_Default(&self->look);
    Vec4_Default(&self->up);
    self->model = NULL;
    self->field_24c[0] = 0;
    self->field_24c[1] = 0;
    self->field_24c[2] = 0;
    self->xRotate = 0;
    self->yRotate = 0;
    self->zRotate = 0;
    self->xVelocity = 0.0f;
    self->yVelocity = 0.0f;
    self->zVelocity = 0.0f;
    self->position = Vec4Make(0.0f, 0.0f, 0.0f, 1.0f);
    self->paused = 1;
    self->twoPi = TWO_PI;
    self->isLit = 0;
    self->loadDelay = 0.0f;
    {
        Vec4 t0;
        Vec4 t1;

        t0.z = 0.0f;
        t0.y = 0.0f;
        t0.x = 0.0f;
        t0.w = 1.0f;
        t1.w = 1.0f;
        t1.z = 0.0f;
        t1.y = 0.0f;
        t1.x = 0.0f;
    }
    self->loaded = 0;
    self->loadPending = 0;
    self->cleanFromMemory = 0;
    self->field_1fc = 0;
    self->field_1f0 = 0;
    self->hasPosition = 0;
    self->hasOrientation = 0;
    self->shared = 0;
    self->sharedLook = NULL;
    self->sharedUp = NULL;
    self->space = NULL;
    self->dynamicLoad = 0;
    s_rotateCount++;
    return self;
}

/* 0x0023a570 (152 B) the shared orientations freed with the last one */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_dtor(UIWidgetSoultreeRotate *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = UIWidgetSoultreeRotate_vtable;
        s_rotateCount--;
        if (s_rotateCount < 1)
            UIWidgetSoultreeRotate_FreeShared();
        self->sharedLook = NULL;
        self->sharedUp = NULL;
        UIWidget_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023a610 (44 B) vtable slot 2: the model dropped first */
s32 UIWidgetSoultreeRotate_Release(UIWidgetSoultreeRotate *self)
{
    UIWidgetSoultreeRotate_Unload(self);
    return GameObject_Release(&self->base.base);
}

/* 0x0023a640 (640 B) the select flags, the turns, the placement, the
   shared orientation, the model ("SLT") in space (loaded now without
   "DynamicLoad") */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_Init(UIWidgetSoultreeRotate *self, void *space,
                                                    s32 kind, ParameterBlock *pb)
{
    Vec4 look;
    Vec4 up;
    s32 id;
    bool ok;

    UIWidget_Init(&self->base, kind, pb);
    Vec4_Default(&look);            /* (unused: as the original) */
    Vec4_Default(&up);
    self->space = space;
    ParameterBlock_GetInt(pb, "XRotate", 0, &self->xRotate);
    ParameterBlock_GetInt(pb, "YRotate", 0, &self->yRotate);
    ParameterBlock_GetInt(pb, "ZRotate", 0, &self->zRotate);
    ParameterBlock_GetInt(pb, "StartPaused", 1, &self->paused);
    ParameterBlock_GetFloat(pb, "XVelocity", 0.0f, &self->xVelocity);
    ParameterBlock_GetFloat(pb, "YVelocity", 0.0f, &self->yVelocity);
    ParameterBlock_GetFloat(pb, "ZVelocity", 0.0f, &self->zVelocity);
    self->hasPosition = ParameterBlock_GetVector(pb, "Position",
                                                 VectorDefault(1.0f, 1.0f, 1.0f, 1.0f).v,
                                                 &self->position.x);
    self->hasOrientation = ParameterBlock_GetVector(pb, "LookVector",
                                                    VectorDefault(0.0f, 0.0f, 1.0f, 1.0f).v,
                                                    &self->look.x);
    ok = false;
    if (self->hasOrientation) {
        if (ParameterBlock_GetVector(pb, "UpVector", VectorDefault(0.0f, 0.0f, 1.0f, 1.0f).v,
                                     &self->up.x))
            ok = true;
    }
    self->hasOrientation = ok;
    ParameterBlock_GetInt(pb, "SharedOrientation", 0, &self->shared);
    if (self->shared != 0) {
        ParameterBlock_GetInt(pb, "SharedOrientationID", 0, &id);
        UIWidgetSoultreeRotate_Share(self, id);
    }
    ParameterBlock_GetInt(pb, "DynamicLoad", 0, &self->dynamicLoad);
    ParameterBlock_GetInt(pb, "IsLit", 0, &self->isLit);
    ParameterBlock_GetInt(pb, "CleanFromMemory", 0, &self->cleanFromMemory);
    ParameterBlock_GetText(pb, "SLT", self->slt, 0x104);
    self->base.kind = kind;
    if (self->dynamicLoad == 0)
        self->loaded = UIWidgetSoultreeRotate_Load(self);
    return self;
}

/* 0x0023a8c0 (252 B) the same from settings given in code */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_InitFrom(UIWidgetSoultreeRotate *self,
                                                        void *space, s32 kind,
                                                        const UISoultreeRotateInfo *info)
{
    self->base.kind = kind;
    self->space = space;
    self->xRotate = info->rotate[0];
    self->yRotate = info->rotate[1];
    self->zRotate = info->rotate[2];
    self->paused = info->startPaused;
    self->xVelocity = info->velocity[0];
    self->yVelocity = info->velocity[1];
    self->zVelocity = info->velocity[2];
    self->position = info->position;
    self->look = info->look;
    self->up = info->up;
    self->shared = info->shared;
    {
        s32 id = info->sharedId;
        if (self->shared != 0)
            UIWidgetSoultreeRotate_Share(self, id);
    }
    self->hasPosition = 1;
    self->hasOrientation = 1;
    self->dynamicLoad = info->dynamicLoad;
    self->isLit = info->isLit;
    self->cleanFromMemory = info->cleanFromMemory;
    strcpy(self->slt, info->slt);
    self->base.kind = kind;
    if (self->dynamicLoad == 0)
        self->loaded = UIWidgetSoultreeRotate_Load(self);
    return self;
}

/* 0x0023a9c0 (368 B) vtable slot 30: the model loaded (or the delay
   started), the shared orientation put on, turning, the tree activated,
   then focused */
void UIWidgetSoultreeRotate_Focus(UIWidgetSoultreeRotate *self)
{
    if (self->loaded == 0) {
        if (self->loadDelay > 0.0f) {
            self->loadStart = Timer_Ms();
            self->loadPending = 1;
        } else {
            self->loaded = UIWidgetSoultreeRotate_Load(self);
        }
    }
    if (self->shared != 0)
        SoultreeObject_SetOrientation(&self->model->node, self->sharedLook, self->sharedUp, 1, 0,
                                      0);
    self->paused = 0;
    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
    UIWidget_Focus(&self->base);
}

/* 0x0023ab30 (120 B) vtable slot 31: the model dropped (loaded
   dynamically, "CleanFromMemory"), still, the tree deactivated, then
   unfocused */
void UIWidgetSoultreeRotate_Unfocus(UIWidgetSoultreeRotate *self)
{
    if (self->dynamicLoad != 0 && self->cleanFromMemory != 0 && self->loaded != 0)
        self->loaded = !UIWidgetSoultreeRotate_Unload(self);
    self->paused = 1;
    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->base.base);
    UIWidget_Unfocus(&self->base);
}

/* 0x0023abb0 (352 B) vtable slot 12: the delayed load done once the
   delay is over; turned when loaded */
int UIWidgetSoultreeRotate_Tick(UIWidgetSoultreeRotate *self, float dt)
{
    if (self->loadPending != 0 &&
        (float)(((s64)Timer_Ms() - self->loadStart) / 1000) > self->loadDelay) {
        self->loaded = UIWidgetSoultreeRotate_Load(self);
        self->loadPending = 0;
    }
    if (self->loaded != 0)
        UIWidgetSoultreeRotate_Spin(self, dt);
    return GameObject_Tick(&self->base.base, dt);
}

/* 0x0023ad10 (444 B) turned about the axes set, the orientation made
   square again and shared */
void UIWidgetSoultreeRotate_Spin(UIWidgetSoultreeRotate *self, float dt)
{
    Vec4 m[4];
    Vec4 look;
    Vec4 up;

    if (self->paused == 0) {
        if (self->xRotate != 0)
            UIWidgetSoultreeRotate_RotateX(self, dt);
        if (self->yRotate != 0)
            UIWidgetSoultreeRotate_RotateY(self, dt);
        if (self->zRotate != 0)
            UIWidgetSoultreeRotate_RotateZ(self, dt);
        if (self->model == NULL)
            return;
        Vec4_Default(&look);
        Vec4_Default(&up);
        SoultreeObject_GetLocalAxes(&self->model->node, &look, &up);
        BuildBasis(m, &look, &up, &self->position);
        SoultreeObject_SetLocalMatrix(&self->model->node, m);
        if (self->shared != 0) {
            *self->sharedLook = look;
            *self->sharedUp = up;
            return;
        }
    }
}

/* 0x0023aed0 (80 B) xVelocity turns a second about x */
void UIWidgetSoultreeRotate_RotateX(UIWidgetSoultreeRotate *self, float dt)
{
    Vec4 axis;

    if (self->model != NULL) {
        Vec4_Set(&axis, 1.0f, 0.0f, 0.0f, 1.0f);
        SoultreeObject_Rotate(&self->model->node, &axis, dt * self->xVelocity * self->twoPi);
    }
}

/* 0x0023af20 (80 B) */
void UIWidgetSoultreeRotate_RotateY(UIWidgetSoultreeRotate *self, float dt)
{
    Vec4 axis;

    if (self->model != NULL) {
        Vec4_Set(&axis, 0.0f, 1.0f, 0.0f, 1.0f);
        SoultreeObject_Rotate(&self->model->node, &axis, dt * self->yVelocity * self->twoPi);
    }
}

/* 0x0023af70 (80 B) */
void UIWidgetSoultreeRotate_RotateZ(UIWidgetSoultreeRotate *self, float dt)
{
    Vec4 axis;

    if (self->model != NULL) {
        Vec4_Set(&axis, 0.0f, 0.0f, 1.0f, 1.0f);
        SoultreeObject_Rotate(&self->model->node, &axis, dt * self->zVelocity * self->twoPi);
    }
}

/* 0x0023afc0 (360 B) the model loaded and made a child, placed and
   oriented (as given, shared, or as it is), put in the space; the
   manager's materials loaded when dynamic. 0 when it could not be added */
int UIWidgetSoultreeRotate_Load(UIWidgetSoultreeRotate *self)
{
    GameObject *owner;
    GameObject *go;
    void *mem;
    int ok = 1;

    mem = Mem_New(0x1d0, kFile, 2708);
    if (mem != NULL)
        mem = (__typeof__(mem))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)mem, 1);
    self->model = (__typeof__(self->model))mem;
    go = RO_LOAD(self->model, self->slt);
    if (GameObject_AddChild(&self->base.base, go, 2) == NULL) {
        ok = 0;
    } else {
        if (!(self->hasPosition == 0))
        SoultreeObject_SetPosition(&self->model->node, &self->position);
    else
        SoultreeObject_GetPosition(&self->model->node, &self->position);
    if (self->shared != 0)
        SoultreeObject_SetOrientation(&self->model->node, self->sharedLook, self->sharedUp, 1,
                                      0, 0);
    else if (self->hasOrientation != 0)
        SoultreeObject_SetOrientation(&self->model->node, &self->look, &self->up, 1, 0, 0);
    else
        SoultreeObject_GetLocalAxes(&self->model->node, &self->look, &self->up);
    if (self->space != NULL)
        SoultreeObject_InsertInSpace(&self->model->node, self->space, 2);
    }
    if (self->dynamicLoad != 0) {
        owner = self->base.owner;
        GO_CALL(owner, UIM_SLOT_LOAD_MATERIALS, void (*)(GameObject *))(owner);
    }
    return ok;
}

/* 0x0023b130 (168 B) the frame finished, the model's matrix kept, the
   model taken out of its space and dropped. 1 */
int UIWidgetSoultreeRotate_Unload(UIWidgetSoultreeRotate *self)
{
    if (self->model != NULL) {
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        GO_CALL(&self->model->node.go, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(&self->model->node.go);
        SoultreeObject_GetLocal(&self->model->node, self->matrix);
        SoultreeObject_RemoveFromSpace(&self->model->node);
        GameObject_Unlink(&self->model->node.go);
        GO_CALL(&self->model->node.go, GO_SLOT_RELEASE, void (*)(GameObject *))(&self->model->node.go);
        self->model = NULL;
    }
    return 1;
}

/* 0x0023b1e0 (8 B) vtable slot 16 */
int UIWidgetSoultreeRotate_Render3D(UIWidgetSoultreeRotate *self)
{
    return GameObject_Render3D(&self->base.base);
}

/* 0x0023b1f0 (8 B) */
void UIWidgetSoultreeRotate_SetCleanFromMemory(UIWidgetSoultreeRotate *self, s32 clean)
{
    self->cleanFromMemory = clean;
}

/* 0x0023b200 (260 B) the orientation shared with the others of id (made
   from this one's when the first). Its index in the list */
s32 UIWidgetSoultreeRotate_Share(UIWidgetSoultreeRotate *self, s32 id)
{
    UISharedOrientation *s;
    UISharedOrientation *last = NULL;
    s32 index = 0;
    int found = 0;

    for (s = s_sharedOrientations; s != NULL && !found;) {
        if (s->id == id) {
            found = 1;
        } else {
            index++;
            last = s;
            s = s->next;
        }
    }
    if (!found) {
        s = (UISharedOrientation *)Mem_New(0x40, kFile, 2819);
        if (s != NULL) {
            Vec4_Default(&s->look);
            Vec4_Default(&s->up);
        }
        s->id = id;
        s->look = self->look;
        s->up = self->up;
        s->next = NULL;
        if (last != NULL)
            last->next = s;
        if (s_sharedOrientations == NULL)
            s_sharedOrientations = s;
    }
    self->sharedLook = &s->look;
    self->sharedUp = &s->up;
    return index;
}

/* 0x0023b310 (80 B) */
void UIWidgetSoultreeRotate_FreeShared(void)
{
    UISharedOrientation *s = s_sharedOrientations;
    UISharedOrientation *next;

    while (s != NULL) {
        next = s->next;
        Mem_Delete(s);
        s = next;
    }
    s_sharedOrientations = NULL;
}

/* 0x0023b360 (344 B) oriented to look and up (made square), shared. The
   two vectors come by value (the function copies them in) */
void UIWidgetSoultreeRotate_SetOrientation(UIWidgetSoultreeRotate *self, UIVecArg look, UIVecArg up)
{
    Vec4 m[4];

    BuildBasis(m, &look.v, &up.v, &self->position);
    SoultreeObject_SetLocalMatrix(&self->model->node, m);
    if (self->shared != 0) {
        *self->sharedLook = look.v;
        *self->sharedUp = up.v;
    }
}

/* 0x0023b4c0 (416 B) oriented by the quaternion q (w, x, y, z): its
   matrix's z row the look, y row the up (the matrix and the two rows are
   class values: the frame keeps the matrix's return temporary, the rows'
   and then the functions' own locals) */
void UIWidgetSoultreeRotate_SetRotation(UIWidgetSoultreeRotate *self, const float *q)
{
    Quat qq;
    QuatMatrix r;
    Quat *p;
    float zq;
    float y;
    float x;
    float w;

    w = q[0];
    x = q[1];
    y = q[2];
    zq = q[3];
    p = &qq;
    p->w = w;
    p->x = x;
    p->y = y;
    p->z = zq;
    r = Quat_ToMatrix(&qq);
    UIWidgetSoultreeRotate_SetOrientation(self, UI_VEC_ARG(V4_Row(&r.r[2])), UI_VEC_ARG(V4_Row(&r.r[1])));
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

/* 0x0023b660 (976 B) the orientation as a quaternion (w, x, y, z) */
void UIWidgetSoultreeRotate_GetRotation(UIWidgetSoultreeRotate *self, float *q)
{
    Vec4 look;
    Vec4 up;
    Vec4 m[4];

    Vec4_Default(&look);
    Vec4_Default(&up);
    UIWidgetSoultreeRotate_GetAxes(self, &look, &up);
    BuildBasis(m, &look, &up, &self->position);
    *(Quat *)q = Quat_FromMatrix(m);
}

/* =========================================== the inlines' copies, last */

/* 0x0023ba40 (20 B) the model's axes */
void UIWidgetSoultreeRotate_GetAxes(UIWidgetSoultreeRotate *self, Vec4 *look, Vec4 *up)
{
    SoultreeObject_GetAxesIn(&self->model->node, NULL, look, up);
}

/* 0x0023ba60 (12 B) UIWidget vtable slot 27 */
UIWidget *UIWidget_InitDefault(UIWidget *self, s32 kind)
{
    self->kind = kind;
    return self;
}

/* 0x0023ba70 (16 B) UIWidget vtable slot 39: no position (zeros) */
void UIWidget_GetPosition(Vec4 *out, UIWidget *self)
{
    *out = s_noPosition;                /* (the Vec4 returned by value) */
}

/* 0x0023ba80 (8 B) UIWidget vtable slot 40 */
void UIWidget_MoveTo(UIWidget *self, s32 x, s32 y)
{
}

/* 0x0023ba90 (8 B) UIWidget vtable slot 41 */
void UIWidget_SetAlpha(UIWidget *self, s16 alpha)
{
}

/* 0x0023baa0 (96 B) */
UIWidgetStaticUserRotateDL *UIWidgetStaticUserRotateDL_dtor(UIWidgetStaticUserRotateDL *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.base.base.vptr = UIWidgetStaticUserRotateDL_vtable;
        UIWidgetStaticUserRotate_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0023bb00 (212 B) HashTable<const char *, int>::Find: the value of key.
   0 for none */
int StringHash_Find(StringHash *self, const char *key, s32 *value)
{
    StringHashNode *n;
    s32 h = self->hash(key);
    s32 a = (h < 0) ? -h : h;

    a %= self->bucketCount;
    for (n = self->buckets[a]; n != NULL; n = n->next) {
        if (n->hash == h && self->equal(n->key, key)) {
            *value = n->value;
            return 1;
        }
    }
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042e778 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042e790 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042e7a0 */
static const void *UIWidget_typeinfo_bases[] = {             /* 0x0042e7c0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIWidget_typeinfo[2] = { "UIWidget", UIWidget_typeinfo_bases };            /* 0x0042e7d8 */
static const void *UIWidgetSoultreeRotate_typeinfo_bases[] = { /* 0x0042e800 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetSoultreeRotate_typeinfo[2] = { "UIWidgetSoultreeRotate", UIWidgetSoultreeRotate_typeinfo_bases }; /* 0x0042e820 */
static const void *UIWidgetSelectableIcon_typeinfo_bases[] = { /* 0x0042e850 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetSelectableIcon_typeinfo[2] = { "UIWidgetSelectableIcon", UIWidgetSelectableIcon_typeinfo_bases }; /* 0x0042e870 */
static const void *UIWidgetIcon_typeinfo_bases[] = {         /* 0x0042e890 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetIcon_typeinfo[2] = { "UIWidgetIcon", UIWidgetIcon_typeinfo_bases };        /* 0x0042e8b0 */
static const void *UIWidgetStaticUserRotate_typeinfo_bases[] = { /* 0x0042e900 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetStaticUserRotate_typeinfo[2] = { "UIWidgetStaticUserRotate", UIWidgetStaticUserRotate_typeinfo_bases }; /* 0x0042e920 */
static const void *UIWidgetStaticUserRotateDL_typeinfo_bases[] = { /* 0x0042e930 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, (void *)UIWidgetStaticUserRotate_typeinfo, 0, 0, 0,
};
static const void *UIWidgetStaticUserRotateDL_typeinfo[2] = { "UIWidgetStaticUserRotateDL", UIWidgetStaticUserRotateDL_typeinfo_bases }; /* 0x0042e958 */
static const void *UIWidgetMovementGroup_typeinfo_bases[] = { /* 0x0042e980 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetMovementGroup_typeinfo[2] = { "UIWidgetMovementGroup", UIWidgetMovementGroup_typeinfo_bases }; /* 0x0042e9a0 */
static const void *UIWidgetMovementControl_typeinfo_bases[] = { /* 0x0042e9d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetMovementControl_typeinfo[2] = { "UIWidgetMovementControl", UIWidgetMovementControl_typeinfo_bases }; /* 0x0042e9f0 */
static const void *UIWidgetOverlayText_typeinfo_bases[] = {  /* 0x0042ea20 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetOverlayText_typeinfo[2] = { "UIWidgetOverlayText", UIWidgetOverlayText_typeinfo_bases }; /* 0x0042ea40 */
static const void *UIWidgetSoultreeCharacter_typeinfo_bases[] = { /* 0x0042ea70 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetSoultreeCharacter_typeinfo[2] = { "UIWidgetSoultreeCharacter", UIWidgetSoultreeCharacter_typeinfo_bases }; /* 0x0042ea90 */
static const void *UIWidgetSoultreeLightweight_typeinfo_bases[] = { /* 0x0042eac0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetSoultreeLightweight_typeinfo[2] = { "UIWidgetSoultreeLightweight", UIWidgetSoultreeLightweight_typeinfo_bases }; /* 0x0042eae0 */
static const void *UIWidgetSoultree_typeinfo_bases[] = {     /* 0x0042eb10 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIWidget_typeinfo, 0, 0, 0,
};
static const void *UIWidgetSoultree_typeinfo[2] = { "UIWidgetSoultree", UIWidgetSoultree_typeinfo_bases };    /* 0x0042eb30 */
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
void *UIWidgetSoultreeRotate_vtable[] = {     /* 0x00458530 */
    (void *)UIWidgetSoultreeRotate_typeinfo, 0, (void *)UIWidgetSoultreeRotate_dtor,
    (void *)BaseObject_AddRef, (void *)UIWidgetSoultreeRotate_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIWidgetSoultreeRotate_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)UIWidgetSoultreeRotate_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)UIWidget_Init, (void *)UIWidget_SetOwner, (void *)UIWidgetSoultreeRotate_Focus,
    (void *)UIWidgetSoultreeRotate_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable,
    (void *)UIWidget_Press, (void *)UIWidget_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidgetSelectableIcon_vtable[] = {     /* 0x004585f0 */
    (void *)UIWidgetSelectableIcon_typeinfo, 0, (void *)UIWidgetSelectableIcon_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIWidgetSelectableIcon_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)UIWidgetSelectableIcon_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidgetSelectableIcon_InitDefault,
    (void *)UIWidgetSelectableIcon_Init, (void *)UIWidget_SetOwner, (void *)UIWidgetSelectableIcon_Focus,
    (void *)UIWidgetSelectableIcon_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable,
    (void *)UIWidget_Press, (void *)UIWidget_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidgetIcon_vtable[] = {               /* 0x004586b0 */
    (void *)UIWidgetIcon_typeinfo, 0, (void *)UIWidgetIcon_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)UIWidgetIcon_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)UIWidgetIcon_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidgetIcon_InitDefault, (void *)UIWidgetIcon_Init,
    (void *)UIWidget_SetOwner, (void *)UIWidgetIcon_Focus, (void *)UIWidgetIcon_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidget_Press, (void *)UIWidget_OnKey,
    (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38,
    (void *)UIWidgetIcon_GetPosition, (void *)UIWidgetIcon_MoveTo, (void *)UIWidgetIcon_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidgetStaticUserRotateDL_vtable[] = { /* 0x00458770 */
    (void *)UIWidgetStaticUserRotateDL_typeinfo, 0, (void *)UIWidgetStaticUserRotateDL_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIWidgetStaticUserRotateDL_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)UIWidgetStaticUserRotateDL_Init, (void *)UIWidget_SetOwner,
    (void *)UIWidgetStaticUserRotateDL_Focus, (void *)UIWidgetStaticUserRotateDL_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidget_Press, (void *)UIWidget_OnKey,
    (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition,
    (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha, (void *)UIWidget_Shutdown,
};
void *UIWidgetMovementGroup_vtable[] = {      /* 0x00458830 */
    (void *)UIWidgetMovementGroup_typeinfo, 0, (void *)UIWidgetMovementGroup_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault, (void *)UIWidgetMovementGroup_Init,
    (void *)UIWidget_SetOwner, (void *)UIWidgetMovementGroup_Focus, (void *)UIWidgetMovementGroup_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidget_Press,
    (void *)UIWidgetMovementGroup_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidgetMovementControl_vtable[] = {    /* 0x004588f0 */
    (void *)UIWidgetMovementControl_typeinfo, 0, (void *)UIWidgetMovementControl_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)UIWidgetMovementControl_Init, (void *)UIWidget_SetOwner, (void *)UIWidgetMovementControl_Focus,
    (void *)UIWidgetMovementControl_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable,
    (void *)UIWidget_Press, (void *)UIWidgetMovementControl_OnKey, (void *)UIWidget_Ready,
    (void *)UIWidget_Slot37, (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo,
    (void *)UIWidget_SetAlpha, (void *)UIWidget_Shutdown, (void *)UIWidgetMovementControl_OnButton,
};
void *UIWidgetStaticUserRotate_vtable[] = {   /* 0x004589b0 */
    (void *)UIWidgetStaticUserRotate_typeinfo, 0, (void *)UIWidgetStaticUserRotate_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIWidgetStaticUserRotate_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)UIWidgetStaticUserRotate_Init, (void *)UIWidget_SetOwner, (void *)UIWidgetStaticUserRotate_Focus,
    (void *)UIWidgetStaticUserRotate_Unfocus, (void *)UIWidget_Enable, (void *)UIWidget_Disable,
    (void *)UIWidget_Press, (void *)UIWidget_OnKey, (void *)UIWidget_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidgetOverlayText_vtable[] = {        /* 0x00458a70 */
    (void *)UIWidgetOverlayText_typeinfo, 0, (void *)UIWidgetOverlayText_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidgetOverlayText_InitDefault,
    (void *)UIWidgetOverlayText_Init, (void *)UIWidget_SetOwner, (void *)UIWidgetOverlayText_Focus,
    (void *)UIWidgetOverlayText_Unfocus, (void *)UIWidgetOverlayText_Enable,
    (void *)UIWidgetOverlayText_Disable, (void *)UIWidgetOverlayText_Press, (void *)UIWidget_OnKey,
    (void *)UIWidget_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38,
    (void *)UIWidgetOverlayText_GetPosition, (void *)UIWidgetOverlayText_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidgetOverlayText_Shutdown,
};
void *UIWidgetSoultreeCharacter_vtable[] = {  /* 0x00458b30 */
    (void *)UIWidgetSoultreeCharacter_typeinfo, 0, (void *)UIWidgetSoultreeCharacter_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIWidgetSoultreeCharacter_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)UIWidgetSoultreeCharacter_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidgetSoultreeCharacter_InitDefault,
    (void *)UIWidgetSoultreeCharacter_Init, (void *)UIWidget_SetOwner,
    (void *)UIWidgetSoultreeCharacter_Focus, (void *)UIWidgetSoultreeCharacter_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidgetSoultreeCharacter_Press,
    (void *)UIWidget_OnKey, (void *)UIWidgetSoultreeCharacter_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown, (void *)UIWidgetSoultreeCharacter_Insert,
    (void *)UIWidgetSoultreeCharacter_Remove,
};
void *UIWidgetSoultreeLightweight_vtable[] = { /* 0x00458bf0 */
    (void *)UIWidgetSoultreeLightweight_typeinfo, 0, (void *)UIWidgetSoultreeLightweight_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)UIWidgetSoultreeLightweight_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault,
    (void *)UIWidgetSoultreeLightweight_Init, (void *)UIWidget_SetOwner,
    (void *)UIWidgetSoultreeLightweight_Focus, (void *)UIWidgetSoultreeLightweight_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidgetSoultreeLightweight_Press,
    (void *)UIWidget_OnKey, (void *)UIWidgetSoultreeLightweight_Ready, (void *)UIWidget_Slot37,
    (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidgetSoultree_vtable[] = {           /* 0x00458cb0 */
    (void *)UIWidgetSoultree_typeinfo, 0, (void *)UIWidgetSoultree_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)UIWidgetSoultree_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault, (void *)UIWidgetSoultree_Init,
    (void *)UIWidget_SetOwner, (void *)UIWidgetSoultree_Focus, (void *)UIWidgetSoultree_Unfocus,
    (void *)UIWidget_Enable, (void *)UIWidget_Disable, (void *)UIWidgetSoultree_Press, (void *)UIWidget_OnKey,
    (void *)UIWidgetSoultree_Ready, (void *)UIWidget_Slot37, (void *)UIWidget_Slot38,
    (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo, (void *)UIWidget_SetAlpha,
    (void *)UIWidget_Shutdown,
};
void *UIWidget_vtable[] = {                   /* 0x00458d70 */
    (void *)UIWidget_typeinfo, 0, (void *)UIWidget_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidget_InitDefault, (void *)UIWidget_Init,
    (void *)UIWidget_SetOwner, (void *)UIWidget_Focus, (void *)UIWidget_Unfocus, (void *)UIWidget_Enable,
    (void *)UIWidget_Disable, (void *)UIWidget_Press, (void *)UIWidget_OnKey, (void *)UIWidget_Ready,
    (void *)UIWidget_Slot37, (void *)UIWidget_Slot38, (void *)UIWidget_GetPosition, (void *)UIWidget_MoveTo,
    (void *)UIWidget_SetAlpha, (void *)UIWidget_Shutdown,
};
