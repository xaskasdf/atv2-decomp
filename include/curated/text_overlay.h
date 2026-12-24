/* text_overlay.h - TextOverlay (TU TextOverlay.cpp, vtable 0x453540 :
 * GameObject, 0x190 B): a line of screen text that blinks, moves, fades,
 * scales, turns and counts, drawn through a PSXScreenText; and the screen
 * objects of PSXScreenObjects.cpp (0x2b4710-0x2b706f): PSXScreenText
 * (vtable 0x45d910, 0x4c B: a PSXDynamicTextIcon), ScreenObject (a
 * textured rectangle: a PSXDynamicImageIcon) and PSXScreenObject (a
 * polygon of screen vertices, drawn in batches by a VU1 program).
 */
#ifndef CURATED_TEXT_OVERLAY_H
#define CURATED_TEXT_OVERLAY_H

#include "curated/vcall.h"
#include "curated/psx_render.h"         /* GameObject, Camera, Vec4 */

struct PSXTextIcon;
struct PSXImageIcon;
struct ScreenTextFont;
struct ShaderAnim;

typedef struct ScreenText {
    s32         field_0;            /* +0x00 */
    s32         field_4;            /* +0x04 */
    void      **vptr;               /* +0x08 */
    float       x;                  /* +0x0c */
    float       y;                  /* +0x10 */
    s32         field_14;           /* +0x14 */
    s32         field_18;           /* +0x18 */
    s16         alpha;              /* +0x1c 0xff */
    u8          pad1e[2];
    u32         color;              /* +0x20 0x00ffffff | alpha << 24 */
    float       size;               /* +0x24 1; PSXScreenText's depth (< 0: -depth; else
                                       from the far end) */
    float       scale;              /* +0x28 1 */
    float       rotation;           /* +0x2c */
    float       drawX;              /* +0x30 */
    float       drawY;              /* +0x34 */
    s32         justify;            /* +0x38 0 left top, 1 centred, 2 middle, 3 both, 4 right */
    /* PSXScreenText's */
    struct PSXTextIcon *icon;       /* +0x3c a PSXDynamicTextIcon */
    struct ScreenTextFont *font;    /* +0x40 */
    char       *text;               /* +0x44 [capacity + 1] */
    s32         capacity;           /* +0x48 */
} ScreenText;

/* ScreenText vtable slots (byte offsets) */
#define STEXT_SLOT_DTOR         0x08    /* 0 (this, flag) */
#define STEXT_SLOT_INIT         0x0c    /* 1 (this, font, text, arg, "") */
#define STEXT_SLOT_INIT2        0x10    /* 2 (this, font, text, material) */
#define STEXT_SLOT_DRAW         0x14    /* 3 */
#define STEXT_SLOT_SET_TEXT     0x1c    /* 5 (this, text) */
#define STEXT_SLOT_GET_TEXT     0x20    /* 6 */
#define STEXT_SLOT_SET_POS      0x24    /* 7 (this, x, y) */
#define STEXT_SLOT_GET_DRAW_POS 0x28    /* 8 (out, this): x, y, 0, 1 (PSXScreenText's) */
#define STEXT_SLOT_GET_POS      0x30    /* 10 (out, this): x, y, 0, 1 */
#define STEXT_SLOT_SET_COLOR    0x34    /* 11 (this, rgb) */
#define STEXT_SLOT_GET_COLOR    0x38    /* 12 */
#define STEXT_SLOT_SET_ALPHA    0x3c    /* 13 (this, short) */
#define STEXT_SLOT_GET_ALPHA    0x40    /* 14 */
#define STEXT_SLOT_SET_ROTATION 0x44    /* 15 (this, float) */
#define STEXT_SLOT_GET_ROTATION 0x48    /* 16 */
#define STEXT_SLOT_SET_PIVOT    0x4c    /* 17 (this, x, y) */
#define STEXT_SLOT_SET_SCALE    0x54    /* 19 (this, float) */
#define STEXT_SLOT_GET_SCALE    0x58    /* 20 */
#define STEXT_SLOT_SET_SIZE     0x5c    /* 21 (this, float) */
#define STEXT_SLOT_GET_SIZE     0x60    /* 22 */
#define STEXT_SLOT_GET_FONT     0x64    /* 23 (PSXScreenText's: +0x40) */
#define STEXT_SLOT_SET_JUSTIFY  0x68    /* 24 (this, int) */

#define STEXT_CALL(t, slot, T)  VIRTUAL_CALL((t), vptr, (slot), T)

ScreenText *ScreenText_ctor(ScreenText *self);                                  /* 0x00220090 */
ScreenText *ScreenText_dtor(ScreenText *self, short flag);                      /* 0x002200b0 */
ScreenText *PSXScreenText_ctor(void *self);                                     /* 0x002b4f30 */
ScreenText *PSXScreenText_dtor(ScreenText *self, short flag);                   /* 0x002b4fd0 */
void  PSXScreenText_Init(ScreenText *self, struct ScreenTextFont *font, const char *material,
                         s32 capacity, const char *text);                       /* 0x002b5070 */
void  PSXScreenText_InitText(ScreenText *self, struct ScreenTextFont *font, const char *text,
                             const char *material);                             /* 0x002b51e0 */
void  PSXScreenText_Draw(ScreenText *self);                                     /* 0x002b5320 */
void  PSXScreenText_Slot4(ScreenText *self);                                    /* 0x002b54f0 */
void  PSXScreenText_Slot27(ScreenText *self);                                   /* 0x002b5500 */
void  PSXScreenText_SetText(ScreenText *self, const char *text);                /* 0x002b5510 */
s32   PSXScreenText_Wrap(ScreenText *self, const char *text, s32 width);        /* 0x002b5550 */
const char *PSXScreenText_GetText(ScreenText *self);                            /* 0x002b5600 */
s32   PSXScreenText_Width(ScreenText *self);                                    /* 0x002b5610 */
s32   PSXScreenText_PrefixWidth(ScreenText *self, s32 n);                       /* 0x002b5690 */
s32   PSXScreenText_Height(ScreenText *self);                                   /* 0x002b5770 */
Vec4 *PSXScreenText_GetPosition(Vec4 *out, ScreenText *self);                   /* 0x002b6fe0 */
u32   PSXScreenText_GetColor(ScreenText *self);                                 /* 0x002b7010 */
Vec4 *PSXScreenText_GetDrawPosition(Vec4 *out, ScreenText *self);               /* 0x002b7020 */
float PSXScreenText_GetDepth(ScreenText *self);                                 /* 0x002b7050 */
struct ScreenTextFont *PSXScreenText_GetFont(ScreenText *self);                 /* 0x002b7060 */

/* a screen object of PSXScreenObjects.cpp (0x4c B): a textured rectangle,
   its material's quad (a PSXDynamicImageIcon) */
typedef struct ScreenObject {
    float       x;                  /* +0x00 */
    float       y;                  /* +0x04 */
    float       w;                  /* +0x08 */
    float       h;                  /* +0x0c */
    s16         alpha;              /* +0x10 0xff (halved when textured) */
    u8          pad12[2];
    s32         field_14;           /* +0x14 the colour (0xff000000 | r << 16 | g << 8 | b) */
    float       depth;              /* +0x18 1 (< 0: -depth; else from the far end) */
    float       rect[4];            /* +0x1c the texture's part drawn: x0, x1, y0, y1
                                       (flags40 bit 0) */
    float       field_2c;           /* +0x2c 1: the scale */
    float       angle;              /* +0x30 -pi .. pi */
    float       pivotX;             /* +0x34 */
    float       pivotY;             /* +0x38 */
    PSXSurfaceGeometry **geom;      /* +0x3c its PSXDynamicImageIcon (its first field the
                                       geometry) */
    u8          flags40;            /* +0x40 SOF_* */
    u8          pad41[3];
    s32         animState;          /* +0x44 the texture animation: 1 frozen, 2 restarted */
    s32         animHooked;         /* +0x48 the material's callback set */
} ScreenObject;

#define SOF_RECT_TEXELS         0x01    /* rect in texels: made 0..1 at the next Draw */
#define SOF_SPRITE              0x02    /* laid out from its centre (Setup's sprite) */
#define SOF_UNTEXTURED          0x04    /* the material has no texture: the alpha not halved */

int   ScreenObject_AnimCallback(void *arg, struct ShaderAnim *anim);            /* 0x002b4710 */
void  ScreenObject_HookAnim(ScreenObject *self);                                /* 0x002b47a0 */
ScreenObject *ScreenObject_ctor(ScreenObject *self);                            /* 0x002b47f0 */
ScreenObject *ScreenObject_dtor(ScreenObject *self, short flag);                /* 0x002b48b0 */
ScreenObject *ScreenObject_Setup(ScreenObject *self, const char *material, float a, float b,
                                 s32 c);                                        /* 0x002b4920 */
void  ScreenObject_Draw(ScreenObject *self);                                    /* 0x002b4bd0 */
struct PSXTexMap *ScreenObject_Texture(ScreenObject *self);                     /* 0x002b4ee0 */

/* a PSXScreenObject's vertex (0x30 B): its point and where its copies sit
   in the batches' packets (a vertex at a batch's seam is in two) */
typedef struct PSXScreenVertex {
    Vec4        pos;                /* +0x00 x, y on the screen (z the depth, w 1) */
    s32         copies;             /* +0x10 the packets it is in (1 or 2) */
    Vec4       *posCopy;            /* +0x14 its XYZ in the packet */
    Vec4       *posCopy2;           /* +0x18 or NULL */
    s32        *rgba;               /* +0x1c r, g, b, a (128 is 1) */
    s32        *rgba2;              /* +0x20 or NULL */
    float      *st;                 /* +0x24 s, t, q */
    float      *st2;                /* +0x28 or NULL */
    u8          pad2c[4];
} PSXScreenVertex;

/* a batch of a PSXScreenObject (0x14 B): up to 72 vertices in a packet */
typedef struct PSXScreenBatch {
    DmaTag     *packet;             /* +0x00 64-aligned: REF tag, VIF codes, GIF tag, the
                                       screen, the vertices (RGBA, XYZ, STQ), MSCAL */
    u32        *vif;                /* +0x04 */
    u64        *gif;                /* +0x08 the GIF tag (its PRIM set by the kind) */
    float      *screen;             /* +0x0c width, height, kind */
    s32         field_10;           /* +0x10 */
} PSXScreenBatch;

#define PSO_BATCH_VERTICES      0x48
#define PSO_KIND_STRIP          1       /* a triangle strip */
#define PSO_KIND_TRIANGLES      2
#define PSO_KIND_LINES          3       /* a line strip: batches share a vertex */
#define PSO_KIND_STRIP2         4       /* a strip: batches share two */
#define PSO_KIND_RIBBON         5       /* a strip two vertices a point, width wide */

/* PSXScreenObject (0x50 B): a polygon drawn on the screen */
typedef struct PSXScreenObject {
    PSXScreenVertex *vertices;      /* +0x00 */
    s32         capacity;           /* +0x04 */
    s32         count;              /* +0x08 the vertices drawn */
    s32         kind;               /* +0x0c PSO_KIND_* */
    float       scale;              /* +0x10 1 */
    float       angle;              /* +0x14 about pivot */
    float       depth;              /* +0x18 1 (< 0: -depth; else from the far end) */
    s32         field_1c;           /* +0x1c */
    Vec4        pivot;              /* +0x20 */
    PSXSurfaceGeometry **geoms;     /* +0x30 one a batch */
    s32         geomCount;          /* +0x34 */
    s32         ownsVertices;       /* +0x38 */
    s32         dirty;              /* +0x3c the vertices to be put in the packets */
    u8          width;              /* +0x40 a ribbon's half width (3) */
    u8          pad41[3];
    PSXScreenBatch *batches;        /* +0x44 */
    s32         batchCount;         /* +0x48 */
    s32         batchesUsed;        /* +0x4c */
} PSXScreenObject;

PSXScreenObject *PSXScreenObject_ctor(PSXScreenObject *self);                   /* 0x002b57f0 */
PSXScreenObject *PSXScreenObject_dtor(PSXScreenObject *self, short flag);       /* 0x002b5850 */
PSXScreenVertex *PSXScreenVertex_dtor(PSXScreenVertex *self, short flag);       /* 0x002b59b0 */
PSXScreenObject *PSXScreenObject_Init(PSXScreenObject *self, PSXScreenVertex *vertices,
                                      s32 count, s32 kind, const char *material); /* 0x002b5a00 */
PSXScreenVertex *PSXScreenVertex_ctor(PSXScreenVertex *self);                   /* 0x002b5dc0 */
void  PSXScreenObject_Update(PSXScreenObject *self);                            /* 0x002b5e00 */
void  PSXScreenObject_BuildBatch(PSXScreenObject *self, PSXScreenBatch *batch, s32 count,
                                 s32 first);                                    /* 0x002b5ff0 */
void  PSXScreenObject_SetPrims(PSXScreenObject *self);                          /* 0x002b6560 */
void  PSXScreenObject_Transform(PSXScreenObject *self);                         /* 0x002b6630 */

typedef struct TextOverlay {
    GameObject  base;               /* +0x000 */
    ScreenText *text;               /* +0x030 */
    void       *font;               /* +0x034 from g_gameConfig's font list (+0x2a4) */
    s32         rect[4];            /* +0x038 x, y, x + 128, y + 16 */
    s32         from[4];            /* +0x048 where a move started (x, y) */
    s32         target[4];          /* +0x058 where it goes */
    float       moveElapsed;        /* +0x068 */
    float       moveTime;           /* +0x06c */
    s32         active;             /* +0x070 shown */
    s32         justify;            /* +0x074 3 */
    float       blinkTimer;         /* +0x078 */
    float       blinkPeriod;        /* +0x07c 0: steady */
    s32         visible;            /* +0x080 the blink's state */
    float       duration;           /* +0x084 -1: none */
    s32         forever;            /* +0x088 */
    Camera     *camera;             /* +0x08c drawn only from it; NULL: always */
    s32         alphaFrom;          /* +0x090 */
    s32         alpha;              /* +0x094 0..255 */
    s32         alphaNow;           /* +0x098 */
    float       alphaElapsed;       /* +0x09c */
    float       alphaTime;          /* +0x0a0 */
    float       scaleFrom;          /* +0x0a4 */
    float       scale;              /* +0x0a8 */
    float       scaleElapsed;       /* +0x0ac */
    float       scaleTime;          /* +0x0b0 */
    float       rotation;           /* +0x0b4 */
    float       rotationFrom;       /* +0x0b8 */
    float       rotationElapsed;    /* +0x0bc */
    float       rotationTime;       /* +0x0c0 */
    float       screenScaleX;       /* +0x0c4 640 / the camera's screen width */
    float       screenScaleY;       /* +0x0c8 448 / its height */
    s32         locked;             /* +0x0cc a Show with a fade runs to its end */
    float       fadeDelay;          /* +0x0d0 -1: none */
    s32         fadeAlpha;          /* +0x0d4 */
    float       fadeScale;          /* +0x0d8 */
    float       fadeRotation;       /* +0x0dc */
    s32         counting;           /* +0x0e0 */
    s32         count;              /* +0x0e4 */
    s32         countTarget;        /* +0x0e8 */
    float       countRate;          /* +0x0ec a second */
    char        prefix[0x40];       /* +0x0f0 */
    char        suffix[0x40];       /* +0x130 */
    u32         color;              /* +0x170 what Render3D sets on the text */
    float       alphaValue;         /* +0x174 */
    float       scaleValue;         /* +0x178 */
    float       rotationValue;      /* +0x17c */
    s32         colorSet;           /* +0x180 set this frame */
    s32         alphaSet;           /* +0x184 */
    s32         scaleSet;           /* +0x188 */
    s32         rotationSet;        /* +0x18c */
} TextOverlay;

TextOverlay *TextOverlay_ctor(TextOverlay *self, int active);                   /* 0x00188ea0 */
TextOverlay *TextOverlay_dtor(TextOverlay *self, short flag);                   /* 0x00189010 */

#endif
