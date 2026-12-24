/* icon.h - the screen icons (TU Icon.cpp, 0x343d10-0x34495f, and
 * PSXIcon.cpp, 0x342030-0x343d0f), for the curated TUs: an Icon draws a
 * material (a PSXSurfaceGeometry, its data) as quads; an ImageIcon one
 * quad, a TextIcon a quad per character of a TextIconData in a font.
 * The quads' vertices carry flags of what changed since they were last
 * given to the PS2 side (PSXIcon.cpp), which keeps them in a packet.
 */
#ifndef CURATED_ICON_H
#define CURATED_ICON_H

#include "curated/psx_render.h"         /* PSXSurfaceGeometry, Mem_* */
#include "curated/screen_text_font.h"   /* ScreenTextFont */

/* a vertex of an icon (0x1c B) */
typedef struct IconVertex {
    float       x;                  /* +0x00 */
    float       y;                  /* +0x04 */
    float       z;                  /* +0x08 10 */
    u32         color;              /* +0x0c 0xffffffff */
    float       u;                  /* +0x10 */
    float       v;                  /* +0x14 */
    u16         flags;              /* +0x18 ICONV_*: what changed */
    u8          pad1a[2];
} IconVertex;

#define ICONV_POS               0x1
#define ICONV_COLOR             0x2
#define ICONV_UV                0x4

#define ICON_ALIGN_START        0       /* left, top */
#define ICON_ALIGN_CENTER       1
#define ICON_ALIGN_END          2       /* right, bottom */

/* a quad (0x78 B): v[0] top left, v[1] bottom left, v[2] top right, v[3]
   bottom right */
typedef struct IconQuad {
    s32         vAlign;             /* +0x00 ICON_ALIGN_* */
    s32         hAlign;             /* +0x04 */
    IconVertex  v[4];               /* +0x08 */
} IconQuad;

/* Icon (vtable 0x460e60, 0xc B): ImageIcon (0x460e50), TextIcon
   (0x460e30) */
typedef struct Icon {
    PSXSurfaceGeometry *data;       /* +0x00 the material drawn (deleted with it) */
    s32         visible;            /* +0x04 1 */
    void      **vptr;               /* +0x08 slot 2 dtor, 3 Draw */
} Icon;

#define ICON_SLOT_DTOR          0x08
#define ICON_SLOT_DRAW          0x0c

/* the text of a TextIcon (vtable 0x460e40 at +0x30, 0x34 B) */
typedef struct TextIconData {
    char       *text;               /* +0x00 */
    s32         len;                /* +0x04 */
    s32         capacity;           /* +0x08 */
    ScreenTextFont *font;           /* +0x0c */
    s32         vAlign;             /* +0x10 ICON_ALIGN_* */
    s32         hAlign;             /* +0x14 */
    float       x;                  /* +0x18 */
    float       y;                  /* +0x1c */
    u32         color;              /* +0x20 0xffffffff */
    float       scale;              /* +0x24 1 */
    float       rotation;           /* +0x28 */
    float       z;                  /* +0x2c 1 */
    void      **vptr;               /* +0x30 */
} TextIconData;

IconVertex *IconVertex_ctor(IconVertex *self);                                  /* 0x00343d10 */
Icon *Icon_ctor(Icon *self);                                                    /* 0x00343d40 */
Icon *Icon_dtor(Icon *self, short flag);                                        /* 0x00343d60 */
IconQuad *IconQuad_ctor(IconQuad *self);                                        /* 0x00343de0 */
void  IconQuad_Layout(IconQuad *self, float x, float y, float w, float h, float cx, float cy,
                      float angle, float scale, s32 hAlign, s32 vAlign);        /* 0x00343e80 */
void  IconQuad_Copy(IconQuad *self, const IconQuad *src);                       /* 0x003440a0 */
Icon *ImageIcon_ctor(Icon *self);                                               /* 0x003441a0 */
Icon *ImageIcon_dtor(Icon *self, short flag);                                   /* 0x003441e0 */
void  ImageIcon_SetImage(Icon *self, const char *material, IconQuad *quad);     /* 0x00344240 */
TextIconData *TextIconData_ctor(TextIconData *self, const char *text,
                                ScreenTextFont *font);                          /* 0x003442d0 */
TextIconData *TextIconData_ctorSize(TextIconData *self, s32 capacity);          /* 0x003443a0 */
TextIconData *TextIconData_dtor(TextIconData *self, short flag);                /* 0x00344430 */
float TextIconData_Width(TextIconData *self);                                   /* 0x003444a0 */
s32   TextIconData_Fit(TextIconData *self, float width);                        /* 0x003446c0 */
float TextIconData_Height(TextIconData *self);                                  /* 0x00344750 */
void  TextIconData_Assign(TextIconData *self, const TextIconData *src);         /* 0x003447a0 */
Icon *TextIcon_ctor(Icon *self);                                                /* 0x00344850 */
Icon *TextIcon_dtor(Icon *self, short flag);                                    /* 0x00344890 */
void  TextIcon_SetMaterial(Icon *self, const char *material, void *data); /* data unused */                   /* 0x003448f0 */

/* ---------------------------------------------- PSXIcon.cpp (the PS2 side) */

/* a vertex as the icons' VU program takes it (0x30 B; RGBA halved) */
typedef struct IconPacketVertex {
    s32         r, g, b, a;         /* +0x00 */
    float       x, y, z, w;         /* +0x10 w 1 */
    float       s, t, q;            /* +0x20 q 1 */
    float       field_2c;           /* +0x2c 0 */
} IconPacketVertex;

/* the packet of a batch of vertices (0x1c B): a REF tag, the VIF unpack,
   a GIF tag (TRISTRIP, or SPRITE pairs, gouraud, textured, blended; ST
   RGBAQ XYZ2 per vertex), the screen size, the vertices, MSCAL */
typedef struct PSXIconPacket {
    s32         sprites;            /* +0x00 0: a strip; 1: sprites */
    s32         capacity;           /* +0x04 */
    s32         count;              /* +0x08 the vertices drawn (the GIF tag's NLOOP) */
    DmaTag     *packet;             /* +0x0c */
    GifTag     *gif;                /* +0x10 */
    Vec4       *screen;             /* +0x14 x, y the screen's size, z 1 or 6 */
    IconPacketVertex **vertices;    /* +0x18 [capacity] in the packet */
} PSXIconPacket;

/* a batch (PSXIconGeometryDataItem : IconGeometryDataItem, vtable
   0x460e10 at +0x20, 0x40 B) */
typedef struct PSXIconGeometryDataItem {
    u8          pad0[0x20];
    void      **vptr;               /* +0x20 slot 2 SetVertex */
    u8          pad24[0xc];
    PSXIconPacket *packet;          /* +0x30 */
    u8          pad34[0xc];
} PSXIconGeometryDataItem;

#define ICONITEM_SLOT_SET_VERTEX 0x08   /* (this, i, IconVertex *) */

/* PSXImageIcon (vtable 0x460e00 : ImageIcon, 0x10 B), PSXDynamicImageIcon
   (0x460df0, 0x14 B: its own copy of the quad) */
typedef struct PSXImageIcon {
    Icon        base;               /* +0x00 */
    PSXIconGeometryDataItem *item;  /* +0x0c */
    IconQuad   *quad;               /* +0x10 PSXDynamicImageIcon's */
} PSXImageIcon;

/* PSXTextIcon (vtable 0x460dd0 : TextIcon, 0x38 B), PSXDynamicTextIcon
   (0x460db0, 0x40 B): a batch and a geometry per 72 vertices (36 chars) */
typedef struct PSXTextIcon {
    Icon        base;               /* +0x00 slot 4 Build(data, items) */
    s32         count;              /* +0x0c the batches */
    ContainerList items;            /* +0x10 PSXIconGeometryDataItem */
    ContainerList geoms;            /* +0x24 PSXSurfaceGeometry */
    TextIconData *data;             /* +0x38 PSXDynamicTextIcon's own copy */
    s32         used;               /* +0x3c the batches its text needs */
} PSXTextIcon;

#define ICON_SLOT_BUILD         0x10    /* (this, TextIconData *, ContainerList *) */
#define ICON_BATCH_VERTICES     0x48

PSXIconPacket *PSXIconPacket_ctor(PSXIconPacket *self);                         /* 0x00342030 */
PSXIconPacket *PSXIconPacket_dtor(PSXIconPacket *self, short flag);             /* 0x00342060 */
void  PSXIconPacket_Build(PSXIconPacket *self, s32 capacity, s32 sprites);      /* 0x003420e0 */
IconPacketVertex *PSXIconPacket_GetVertex(PSXIconPacket *self, s32 i);          /* 0x003423f0 */
void  PSXIconPacket_SetCount(PSXIconPacket *self, s32 count);                   /* 0x00342430 */
void  PSXIconPacket_SetScreen(PSXIconPacket *self, float w, float h);           /* 0x00342460 */
PSXIconGeometryDataItem *PSXIconGeometryDataItem_ctor(PSXIconGeometryDataItem *self); /* 0x00342480 */
PSXIconGeometryDataItem *PSXIconGeometryDataItem_dtor(PSXIconGeometryDataItem *self,
                                                      short flag);              /* 0x003424b0 */
void  PSXIconGeometryDataItem_Init(PSXIconGeometryDataItem *self, s32 capacity,
                                   s32 sprites);                                /* 0x00342520 */
void  PSXIconGeometryDataItem_SetVertex(PSXIconGeometryDataItem *self, s32 i,
                                        const IconVertex *v);                   /* 0x00342590 */
PSXImageIcon *PSXImageIcon_ctor(PSXImageIcon *self);                            /* 0x00342690 */
PSXImageIcon *PSXImageIcon_dtor(PSXImageIcon *self, short flag);                /* 0x003426d0 */
void  PSXImageIcon_SetImage(PSXImageIcon *self, const char *material, IconQuad *quad); /* 0x00342750 */
void  PSXImageIcon_Draw(PSXImageIcon *self);                                    /* 0x003427e0 */
void  PSXImageIcon_UpdateVertices(PSXImageIcon *self, IconQuad *quad,
                                  PSXIconGeometryDataItem *item);               /* 0x003428b0 */
PSXImageIcon *PSXDynamicImageIcon_ctor(PSXImageIcon *self);                     /* 0x00342980 */
PSXImageIcon *PSXDynamicImageIcon_dtor(PSXImageIcon *self, short flag);         /* 0x003429c0 */
void  PSXDynamicImageIcon_Set(PSXImageIcon *self, const char *material,
                              const IconQuad *quad);                            /* 0x00342a40 */
void  PSXDynamicImageIcon_Update(PSXImageIcon *self, const IconQuad *quad);     /* 0x00342ad0 */
void  PSXDynamicImageIcon_Draw(PSXImageIcon *self);                             /* 0x00342b10 */
PSXTextIcon *PSXTextIcon_ctor(PSXTextIcon *self);                               /* 0x00342b20 */
PSXTextIcon *PSXTextIcon_dtor(PSXTextIcon *self, short flag);                   /* 0x00342b80 */
void  PSXTextIcon_Draw(PSXTextIcon *self);                                      /* 0x00342c90 */
void  PSXTextIcon_Build(PSXTextIcon *self, TextIconData *data, ContainerList *items); /* 0x00342db0 */
s32   PSXTextIcon_SetMaterialId(PSXTextIcon *self, s32 id);                     /* 0x003430f0 */
s32   PSXTextIcon_SwapMaterial(PSXTextIcon *self, s32 id);                      /* 0x00343160 */
PSXTextIcon *PSXDynamicTextIcon_ctor(PSXTextIcon *self);                        /* 0x003431e0 */
PSXTextIcon *PSXDynamicTextIcon_dtor(PSXTextIcon *self, short flag);            /* 0x00343220 */
void  PSXDynamicTextIcon_Set(PSXTextIcon *self, const char *material, TextIconData *data,
                             s32 capacity);                                     /* 0x003432b0 */
void  PSXDynamicTextIcon_SetText(PSXTextIcon *self, const TextIconData *data);  /* 0x00343570 */
int   PSXDynamicTextIcon_SetFont(PSXTextIcon *self, ScreenTextFont *font);      /* 0x003435b0 */
void  PSXDynamicTextIcon_Draw(PSXTextIcon *self);                               /* 0x00343630 */
void  PSXDynamicTextIcon_Build(PSXTextIcon *self, TextIconData *data,
                               ContainerList *items);                           /* 0x00343750 */

#endif /* CURATED_ICON_H */
