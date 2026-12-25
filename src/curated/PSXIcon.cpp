/* PSXIcon.cpp - curated reconstruction of TU "PSXIcon.cpp"
 * (0x342030-0x343d0f, asserts at 0x447610): the PS2 side of the screen
 * icons (curated/icon.h): the vertex packets the icons' VU program draws
 * (PSXIconPacket, held by a PSXIconGeometryDataItem), PSXImageIcon and
 * PSXDynamicImageIcon (one quad strip), PSXTextIcon and
 * PSXDynamicTextIcon (a sprite per character, in batches of 36), and the
 * two ContainerList instances they use. PSXEOLock's code ends before it;
 * Icon.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/icon.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/camera.h"             /* Camera.vpW, vpH */

extern void  PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                                       const float (*lod)[2], s32 animKey, int singlePass,
                                       s32 materialOverride);                   /* 0x001bd690 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern "C" char *strcpy(char *dst, const char *src);                                /* 0x0036fa00 */
extern PSXShaderParams *g_defaultShaderParams;  /* DAT_00408368 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */
extern char  g_fontPath[];                      /* 0x00405f20 "Fonts\" */

static const char kFile[] = "PSXIcon.cpp";
static const char kListFile[] = "ContainerList.h";

#define W8(b, off)              (*(u8 *)((u8 *)(b) + (off)))
#define W16(b, off)             (*(u16 *)((u8 *)(b) + (off)))
#define W32(b, off)             (*(u32 *)((u8 *)(b) + (off)))
#define W64(b, off)             (*(u64 *)((u8 *)(b) + (off)))

#define ICONITEM_BASE_VTABLE    ((void **)IconGeometryDataItem_vtable)
#define ICONITEM_VTABLE         (PSXIconGeometryDataItem_vtable)
#define PSXIMAGEICON_VTABLE     (PSXImageIcon_vtable)
#define PSXDYNIMAGEICON_VTABLE  (PSXDynamicImageIcon_vtable)
#define PSXTEXTICON_VTABLE      (PSXTextIcon_vtable)
#define PSXDYNTEXTICON_VTABLE   (PSXDynamicTextIcon_vtable)
#define GEOM_SLOT_SET_MATERIAL  0x0c    /* (this, name, params) */
#define GEOM_SLOT_SWAP_MATERIAL 0x14    /* (this, oldId, newId) */

static s32 s_drawImageIcons = 1;                /* 0x00410260 */
static s32 s_drawTextIcons = 1;                 /* 0x00410268 */

ContainerList *ContainerList_Geom_ctor(ContainerList *self);
int   ContainerList_Geom_Init(ContainerList *self, s32 capacity, s32 growBy);
int   ContainerList_Geom_Add(ContainerList *self, PSXSurfaceGeometry *item);
PSXSurfaceGeometry *ContainerList_Geom_Get(ContainerList *self, s32 i);
ContainerList *ContainerList_Item_ctor(ContainerList *self);
int   ContainerList_Item_Init(ContainerList *self, s32 capacity, s32 growBy);
int   ContainerList_Item_Add(ContainerList *self, PSXIconGeometryDataItem *item);
PSXIconGeometryDataItem *ContainerList_Item_Get(ContainerList *self, s32 i);
int   ContainerList_Geom_Grow(ContainerList *self, s32 capacity);
int   ContainerList_Item_Grow(ContainerList *self, s32 capacity);

/* ============================== PSXIconPacket */

/* 0x00342030 (40 B) */
PSXIconPacket *PSXIconPacket_ctor(PSXIconPacket *self)
{
    self->sprites = 0;
    self->capacity = 0;
    self->count = 0;
    self->packet = NULL;
    self->gif = NULL;
    self->screen = NULL;
    self->vertices = NULL;
    return self;
}

/* 0x00342060 (120 B) */
PSXIconPacket *PSXIconPacket_dtor(PSXIconPacket *self, short flag)
{
    if (self != NULL) {
        if (self->packet != NULL)
            Mem_Free(self->packet, kFile, 45);
        if (self->vertices != NULL)
            Mem_FreeUntagged(self->vertices);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003420e0 (784 B) the packet of capacity vertices (white, at the
   origin, UV 0): a strip (TRISTRIP, the screen z 1) or sprites (z 6) */
void PSXIconPacket_Build(PSXIconPacket *self, s32 capacity, s32 sprites)
{
    GifTag *gif;
    u32 *p;
    u8 mode;
    u8 prim;
    u8 one;
    s32 size, i;

    self->sprites = sprites;
    self->capacity = capacity;
    self->count = self->capacity;
    size = (self->count * 3 + 5) * 0x10 + 0x10;
    self->packet = (DmaTag *)Mem_AllocAligned(0x40, size, kFile, 70);
    memset(self->packet, 0, size);
    self->vertices = (IconPacketVertex **)Mem_Alloc(self->count * 4, kFile, 73);
    p = (u32 *)(self->packet + 1);
    one = 1;
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0x200);
    p[3] = 0x6c008000 | ((self->count * 3 + 2) << 16);          /* UNPACK V4-32 to 0 */
    gif = (GifTag *)(p + 4);
    *(VU0Qword *)(gif) = 0;
    gif->EOP = 1;
    gif->PRE = 1;
    if (self->sprites == 0) {
        mode = one;
        prim = 4;                               /* TRISTRIP */
    } else {
        mode = prim = 6;                        /* SPRITE */
    }
    gif->PRIM = (u64)prim | 0x58;                                 /* IIP TME ABE */
    gif->FLG = GIF_PACKED;
    gif->NREG = 3;
    gif->REGS0 = GIF_REG_ST;
    gif->REGS1 = GIF_REG_RGBAQ;
    gif->REGS2 = GIF_REG_XYZ2;
    gif->NLOOP = self->count;
    self->gif = (GifTag *)(p + 4);
    p[8] = 0;
    p[9] = 0;
    ((float *)p)[10] = (float)mode;
    p[11] = 0;
    self->screen = (Vec4 *)(p + 8);
    p += 12;                                    /* the vertices */
    for (i = 0; i < self->count; i++) {
        p[0] = 0xff;                            /* r, g, b, a */
        p[1] = 0xff;
        p[2] = 0xff;
        p[3] = 0xff;
        ((float *)p)[4] = 0.0f;                 /* x, y, z, w */
        ((float *)p)[5] = 0.0f;
        ((float *)p)[6] = 0.0f;
        ((float *)p)[7] = 1.0f;
        ((float *)p)[8] = 0.0f;                 /* s, t, q */
        ((float *)p)[9] = 0.0f;
        ((float *)p)[10] = 1.0f;
        ((float *)p)[11] = 0.0f;
        self->vertices[i] = (IconPacketVertex *)p;
        p += 12;
    }
    p[0] = VIF_MSCAL(0xb0);
    p[1] = VIF_FLUSHE;
    p[2] = 0;
    p[3] = 0;
    DmaTag_Set(self->packet, (s16)self->count * 3 + 4, DMA_ID_REF, self->packet + 1);
}

/* 0x003423f0 (52 B) vertex i, NULL out of range */
IconPacketVertex *PSXIconPacket_GetVertex(PSXIconPacket *self, s32 i)
{
    if (!(i < 0)) {
        if (i < self->count)
            return self->vertices[i];
    }
    return NULL;
}

/* the GIF tag's first halfword: NLOOP (15 bits) and EOP */
typedef struct GifNloop {
    u16 nloop : 15;
    u16 eop : 1;
} GifNloop;

/* 0x00342430 (36 B) the vertices drawn */
void PSXIconPacket_SetCount(PSXIconPacket *self, s32 count)
{
    self->count = count;
    ((GifNloop *)self->gif)->nloop = self->count;
}

/* 0x00342460 (24 B) the screen's size for the VU program */
void PSXIconPacket_SetScreen(PSXIconPacket *self, float w, float h)
{
    self->screen->x = w;
    self->screen->y = h;
}

/* ============================== PSXIconGeometryDataItem */

/* 0x00342480 (40 B) */
PSXIconGeometryDataItem *PSXIconGeometryDataItem_ctor(PSXIconGeometryDataItem *self)
{
    self->vptr = ICONITEM_BASE_VTABLE;
    self->vptr = ICONITEM_VTABLE;
    self->packet = NULL;
    return self;
}

/* 0x003424b0 (108 B) */
PSXIconGeometryDataItem *PSXIconGeometryDataItem_dtor(PSXIconGeometryDataItem *self, short flag)
{
    if (self != NULL) {
        self->vptr = ICONITEM_VTABLE;
        if (self->packet != NULL)
            PSXIconPacket_dtor(self->packet, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00342520 (112 B) a packet of capacity vertices */
void PSXIconGeometryDataItem_Init(PSXIconGeometryDataItem *self, s32 capacity, s32 sprites)
{
    PSXIconPacket *p = (PSXIconPacket *)Mem_New(0x1c, kFile, 223);

    if (p != NULL)
        p = PSXIconPacket_ctor(p);
    self->packet = p;
    PSXIconPacket_Build(self->packet, capacity, sprites);
}

/* 0x00342590 (256 B) slot 2: vertex i from v, what it flags (the colour
   halved; a strip's alpha rounded, sprites' quartered) */
void PSXIconGeometryDataItem_SetVertex(PSXIconGeometryDataItem *self, s32 i, const IconVertex *v)
{
    IconPacketVertex *p = PSXIconPacket_GetVertex(self->packet, i);

    if (v->flags & ICONV_POS) {
        p->x = v->x;
        p->y = v->y;
        p->z = v->z;
    }
    if (v->flags & ICONV_COLOR) {
        p->r = ((v->color >> 16) & 0xff) >> 1;
        p->g = ((v->color >> 8) & 0xff) >> 1;
        p->b = (u32)(u8)v->color >> 1;
        if (self->packet->sprites == 0)
            p->a = (((v->color >> 24) & 0xff) + 1) >> 1;
        else
            p->a = ((v->color >> 24) & 0xff) >> 2;
    }
    if (v->flags & ICONV_UV) {
        p->s = v->u;
        p->t = v->v;
    }
}

/* ============================== PSXImageIcon */

/* 0x00342690 (52 B) */
PSXImageIcon *PSXImageIcon_ctor(PSXImageIcon *self)
{
    ImageIcon_ctor(&self->base);
    self->base.vptr = PSXIMAGEICON_VTABLE;
    self->item = NULL;
    return self;
}

/* 0x003426d0 (124 B) */
PSXImageIcon *PSXImageIcon_dtor(PSXImageIcon *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXIMAGEICON_VTABLE;
        if (self->item != NULL)
            PSXIconGeometryDataItem_dtor(self->item, 1);
        ImageIcon_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00342750 (136 B) the material, drawn as a strip of quad's four
   vertices */
void PSXImageIcon_SetImage(PSXImageIcon *self, const char *material, IconQuad *quad)
{
    PSXIconGeometryDataItem *item;

    ImageIcon_SetImage(&self->base, material, quad);
    item = (PSXIconGeometryDataItem *)Mem_New(0x40, kFile, 291);
    if (item != NULL)
        item = PSXIconGeometryDataItem_ctor(item);
    self->item = item;
    PSXIconGeometryDataItem_Init(self->item, 4, 0);
    self->base.data->packet = self->item->packet->packet;
    PSXImageIcon_UpdateVertices(self, quad, self->item);
}

/* the screen's size, from the camera drawn (inlined three times) */
static inline void Icon_ScreenSize(float *w, float *h)
{
    *w = (float)g_renderer->camera->vpW;
    *h = (float)g_renderer->camera->vpH;
}

/* 0x003427e0 (200 B) Icon slot 3: drawn when visible */
void PSXImageIcon_Draw(PSXImageIcon *self)
{
    float w, h;

    if (self->base.visible != 0 && s_drawImageIcons != 0) {
        Icon_ScreenSize(&w, &h);
        PSXIconPacket_SetScreen(self->item->packet, w, h);
        PSXSurfaceGeometry_Submit(self->base.data, NULL, NULL, 0, 0, -1);
    }
}

/* the batch's vertex i from v (its slot 2) */
#define ITEM_SET_VERTEX(item, i, v)                                                         \
    VIRTUAL_CALL((item), vptr, (\
        ICONITEM_SLOT_SET_VERTEX), void (*)(PSXIconGeometryDataItem *, s32, const IconVertex *))(item, i, v)

/* 0x003428b0 (200 B) quad's changed vertices into the strip (v[0], v[2],
   v[1], v[3]: 0, 1, 2, 3) and their flags cleared */
void PSXImageIcon_UpdateVertices(PSXImageIcon *self, IconQuad *quad,
                                 PSXIconGeometryDataItem *item)
{
    (void)self;
    if (quad->v[0].flags != 0)
        ITEM_SET_VERTEX(item, 0, &quad->v[0]);
    if (quad->v[2].flags != 0)
        ITEM_SET_VERTEX(item, 1, &quad->v[2]);
    if (quad->v[1].flags != 0)
        ITEM_SET_VERTEX(item, 2, &quad->v[1]);
    if (quad->v[3].flags != 0)
        ITEM_SET_VERTEX(item, 3, &quad->v[3]);
    quad->v[0].flags = 0;
    quad->v[2].flags = 0;
    quad->v[1].flags = 0;
    quad->v[3].flags = 0;
}

/* ============================== PSXDynamicImageIcon */

/* 0x00342980 (52 B) */
PSXImageIcon *PSXDynamicImageIcon_ctor(PSXImageIcon *self)
{
    PSXImageIcon_ctor(self);
    self->base.vptr = PSXDYNIMAGEICON_VTABLE;
    self->quad = NULL;
    return self;
}

/* 0x003429c0 (120 B) */
PSXImageIcon *PSXDynamicImageIcon_dtor(PSXImageIcon *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXDYNIMAGEICON_VTABLE;
        if (self->quad != NULL)
            Mem_Delete(self->quad);
        PSXImageIcon_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00342a40 (140 B) the material on its own copy of quad */
void PSXDynamicImageIcon_Set(PSXImageIcon *self, const char *material, const IconQuad *quad)
{
    IconQuad *q = (IconQuad *)Mem_New(0x78, kFile, 365);

    if (q != NULL)
        IconQuad_ctor(q);
    self->quad = q;
    IconQuad_Copy(self->quad, quad);
    PSXImageIcon_SetImage(self, material, self->quad);
}

/* 0x00342ad0 (56 B) quad's changes taken */
void PSXDynamicImageIcon_Update(PSXImageIcon *self, const IconQuad *quad)
{
    IconQuad_Copy(self->quad, quad);
    PSXImageIcon_UpdateVertices(self, self->quad, self->item);
}

/* 0x00342b10 (8 B) Icon slot 3 */
void PSXDynamicImageIcon_Draw(PSXImageIcon *self)
{
    PSXImageIcon_Draw(self);
}

/* ============================== PSXTextIcon */

/* 0x00342b20 (84 B) */
PSXTextIcon *PSXTextIcon_ctor(PSXTextIcon *volatile self)
{
    TextIcon_ctor(&self->base);
    self->base.vptr = PSXTEXTICON_VTABLE;
    ContainerList_Item_ctor(&self->items);
    ContainerList_Geom_ctor(&self->geoms);
    self->count = 0;
    return self;
}

/* 0x00342b80 (268 B) the batches and their geometries */
PSXTextIcon *PSXTextIcon_dtor(PSXTextIcon *self, short flag)
{
    PSXSurfaceGeometry *g;
    s32 i;

    if (self != NULL) {
        self->base.vptr = PSXTEXTICON_VTABLE;
        for (i = 0; i < self->count; i++)
            PSXIconGeometryDataItem_dtor(ContainerList_Item_Get(&self->items, i), 1);
        for (i = 0; i < self->count; i++) {
            g = ContainerList_Geom_Get(&self->geoms, i);
            if (g != NULL)
                VIRTUAL_CALL(g, vptr, ((2) * 4), void (*)(PSXSurfaceGeometry *, short))(g, 1);
        }
        if (&self->geoms != NULL)
            Mem_FreeUntagged(self->geoms.items);
        if (&self->items != NULL)
            Mem_FreeUntagged(self->items.items);
        TextIcon_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00342c90 (284 B) Icon slot 3: each batch drawn when visible */
void PSXTextIcon_Draw(PSXTextIcon *self)
{
    float w, h;
    s32 i;

    if (self->base.visible != 0 && s_drawTextIcons != 0) {
        Icon_ScreenSize(&w, &h);
        for (i = 0; i < self->count; i++) {
            PSXIconPacket_SetScreen(ContainerList_Item_Get(&self->items, i)->packet, w, h);
            PSXSurfaceGeometry_Submit(ContainerList_Geom_Get(&self->geoms, i), NULL, NULL, 0, 0,
                                      -1);
        }
    }
}

/* 0x00342db0 (832 B) Icon slot 4: data's glyphs as sprites (two vertices
   a character, its last given twice, as the original) from its position
   by its alignments, into items' batches */
#pragma opt_propagation off
void PSXTextIcon_Build(PSXTextIcon *self, TextIconData *data, ContainerList *items)
{
    const char *text = data->text;
    FontGlyph **glyphs = data->font->glyphs;
    IconVertex v;
    u32 color;
    float x, y, scale, z, x1, y1;
    s32 i, k;

    (void)self;
    IconVertex_ctor(&v);
    color = data->color;
    scale = data->scale;
    z = data->z;
    x = data->x;
    if (data->hAlign == ICON_ALIGN_CENTER)
        x = x - (scale * TextIconData_Width(data)) / 2.0f;
    else if (data->hAlign == ICON_ALIGN_END)
        x = x - scale * TextIconData_Width(data);
    y = data->y;
    if (data->vAlign == ICON_ALIGN_CENTER)
        y = y - (scale * TextIconData_Height(data)) / 2.0f;
    else if (data->vAlign == ICON_ALIGN_END)
        y = y - scale * TextIconData_Height(data);
    for (i = 0, k = 0; i < data->len; i++) {
        FontGlyph *g;
        const s16 *m;
        PSXIconGeometryDataItem *item;
        s32 a, w, h, n;

        g = glyphs[(u8)text[i]];
        m = g->metrics;
        a = m[0];
        w = m[1];
        h = m[3];
        x = x + (float)a * scale;
        v.x = x;
        v.y = y;
        v.z = z;
        v.color = color;
        x1 = x + (float)w * scale;
        v.u = g->u0;
        y1 = y + (float)h * scale;
        v.v = g->v0;
        v.flags = ICONV_POS | ICONV_COLOR | ICONV_UV;
        n = k % ICON_BATCH_VERTICES;
        item = ContainerList_Item_Get(items, k / ICON_BATCH_VERTICES);
        ITEM_SET_VERTEX(item, n, &v);
        v.x = x1;
        v.y = y1;
        v.z = z;
        v.color = color;
        v.u = g->u1;
        v.v = g->v1;
        v.flags = ICONV_POS | ICONV_COLOR | ICONV_UV;
        n = (k + 1) % ICON_BATCH_VERTICES;
        {
            PSXIconGeometryDataItem *item2 = ContainerList_Item_Get(items, (k + 1) / ICON_BATCH_VERTICES);

            ITEM_SET_VERTEX(item2, n, &v);
            ITEM_SET_VERTEX(item2, n, &v);
        }
        k += 2;
        x = x + (float)m[2] * scale;
    }
}
#pragma opt_propagation reset

/* 0x003430f0 (112 B) each geometry's material id; id */
s32 PSXTextIcon_SetMaterialId(PSXTextIcon *self, s32 id)
{
    s32 i;

    for (i = 0; i < self->geoms.count; i++)
        ContainerList_Geom_Get(&self->geoms, i)->materialId = id;
    return id;
}

/* 0x00343160 (120 B) each geometry's material swapped for id; id */
s32 PSXTextIcon_SwapMaterial(PSXTextIcon *self, s32 id)
{
    PSXSurfaceGeometry *g;
    s32 i;

    for (i = 0; i < self->geoms.count; i++) {
        g = ContainerList_Geom_Get(&self->geoms, i);
        VIRTUAL_CALL(g, vptr, GEOM_SLOT_SWAP_MATERIAL, void (*)(PSXSurfaceGeometry *, s32, s32))(
            g, g->materialId, id);
    }
    return id;
}

/* ============================== PSXDynamicTextIcon */

/* 0x003431e0 (60 B) */
PSXTextIcon *PSXDynamicTextIcon_ctor(PSXTextIcon *self)
{
    PSXTextIcon_ctor(self);
    self->base.vptr = PSXDYNTEXTICON_VTABLE;
    self->data = NULL;
    self->used = 0;
    return self;
}

/* 0x00343220 (140 B) its text deleted */
PSXTextIcon *PSXDynamicTextIcon_dtor(PSXTextIcon *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXDYNTEXTICON_VTABLE;
        if (self->data != NULL && self->data != NULL)
            VIRTUAL_CALL(self->data, vptr, ((2) * 4), void (*)(TextIconData *, short))(self->data, 1);
        PSXTextIcon_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003432b0 (704 B) the font's material (from the font directory) and
   batches for capacity chars (data's length when capacity is the default
   40), then data's text */
void PSXDynamicTextIcon_Set(PSXTextIcon *self, const char *material, TextIconData *data,
                            s32 capacity)
{
    char saved[0x110];
    s32 i, n, chunk;
    PSXIconGeometryDataItem *item;
    PSXSurfaceGeometry *g;
    TextIconData *d;

    n = data->len * 2;
    if (n == 0 || capacity != 0x28)
        n = capacity * 2;
    strcpy(saved, g_texturePath);
    strcpy(g_texturePath, g_fontPath);
    TextIcon_SetMaterial(&self->base, material, data);
    if (!(n % ICON_BATCH_VERTICES == 0))
        self->count = n / ICON_BATCH_VERTICES + 1;
    else
        self->count = n / ICON_BATCH_VERTICES;
    if (self->count == 0)
        self->count = 1;
    ContainerList_Item_Init(&self->items, self->count, 0x10);
    ContainerList_Geom_Init(&self->geoms, self->count, 0x10);
    for (i = 0; i < self->count; i++) {
        if (n / ICON_BATCH_VERTICES == 0)
            chunk = n;
        else
            chunk = ICON_BATCH_VERTICES;
        item = (PSXIconGeometryDataItem *)Mem_New(0x40, kFile, 740);
        if (item != NULL)
            item = PSXIconGeometryDataItem_ctor(item);
        PSXIconGeometryDataItem_Init(item, chunk, 1);
        ContainerList_Item_Add(&self->items, item);
        g = (PSXSurfaceGeometry *)Mem_New(0x2c, kFile, 744);
        if (g != NULL)
            g = PSXSurfaceGeometry_ctor(g);
        VIRTUAL_CALL(g, vptr, GEOM_SLOT_SET_MATERIAL, int (*)(PSXSurfaceGeometry *, const char *, u32))(
            g, material, (u32)g_defaultShaderParams);
        BIT_OF(g->flags, 0, 0) = 0;
        g->packet = item->packet->packet;
        ContainerList_Geom_Add(&self->geoms, g);
        n -= chunk;
    }
    d = (TextIconData *)Mem_New(0x34, kFile, 753);
    if (d != NULL)
        d = TextIconData_ctorSize(d, capacity);
    self->data = d;
    PSXDynamicTextIcon_SetText(self, data);
    strcpy(g_texturePath, saved);
}

/* the text's batches rebuilt (Icon slot 4) */
#define ICON_BUILD(t)                                                                       \
    VIRTUAL_CALL((t), base.vptr, (\
        ICON_SLOT_BUILD), void (*)(PSXTextIcon *, TextIconData *, ContainerList *))(t, (t)->data, &(t)->items)

/* 0x00343570 (64 B) data's text and settings, built */
void PSXDynamicTextIcon_SetText(PSXTextIcon *self, const TextIconData *data)
{
    TextIconData_Assign(self->data, data);
    ICON_BUILD(self);
}

/* 0x003435b0 (128 B) another font: its texture's material, rebuilt. 1
   when it changed */
int PSXDynamicTextIcon_SetFont(PSXTextIcon *self, ScreenTextFont *font)
{
    if (font != self->data->font) {
        self->data->font = font;
        PSXTextIcon_SwapMaterial(self, NamedTable_FindIndex(g_materialTable, font->texPath, 1));
        ICON_BUILD(self);
        return 1;
    }
    return 0;
}

/* 0x00343630 (284 B) Icon slot 3: the batches its text uses, drawn when
   visible */
void PSXDynamicTextIcon_Draw(PSXTextIcon *self)
{
    float w, h;
    s32 i;

    if (self->base.visible != 0 && s_drawTextIcons != 0) {
        Icon_ScreenSize(&w, &h);
        for (i = 0; i < self->used; i++) {
            PSXIconPacket_SetScreen(ContainerList_Item_Get(&self->items, i)->packet, w, h);
            PSXSurfaceGeometry_Submit(ContainerList_Geom_Get(&self->geoms, i), NULL, NULL, 0, 0,
                                      -1);
        }
    }
}

/* 0x00343750 (316 B) Icon slot 4: the batches data's text needs, their
   vertex counts, then built */
void PSXDynamicTextIcon_Build(PSXTextIcon *self, TextIconData *data, ContainerList *items)
{
    PSXIconGeometryDataItem *item;
    s32 total, n, chunk, i;

    (void)items;
    total = data->len * 2;
    if (!(total % ICON_BATCH_VERTICES == 0))
        self->used = total / ICON_BATCH_VERTICES + 1;
    else
        self->used = total / ICON_BATCH_VERTICES;
    n = data->len * 2;
    for (i = 0; i < self->used; i++) {
        item = ContainerList_Item_Get(&self->items, i);
        if (n / ICON_BATCH_VERTICES == 0)
            chunk = n;
        else
            chunk = ICON_BATCH_VERTICES;
        n -= chunk;
        PSXIconPacket_SetCount(item->packet, chunk);
    }
    PSXTextIcon_Build(self, data, &self->items);
}

/* ============================== ContainerList<PSXSurfaceGeometry *> and
   <PSXIconGeometryDataItem *> (the template's functions emitted at the
   TU's end, interleaved) */

/* 0x00343890 (48 B) */
ContainerList *ContainerList_Geom_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x003438c0 (124 B) */
int ContainerList_Geom_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00343940 (200 B) appended unless there already, growing by growBy */
int ContainerList_Geom_Add(ContainerList *self, PSXSurfaceGeometry *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity ||
        ContainerList_Geom_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00343a10 (20 B) */
PSXSurfaceGeometry *ContainerList_Geom_Get(ContainerList *self, s32 i)
{
    return (PSXSurfaceGeometry *)self->items[i];
}

/* 0x00343a30 (48 B) */
ContainerList *ContainerList_Item_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00343a60 (124 B) */
int ContainerList_Item_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00343ae0 (200 B) */
int ContainerList_Item_Add(ContainerList *self, PSXIconGeometryDataItem *item)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item)
            return 0;
    }
    if (!(self->count < self->capacity ||
        ContainerList_Item_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00343bb0 (20 B) */
PSXIconGeometryDataItem *ContainerList_Item_Get(ContainerList *self, s32 i)
{
    return (PSXIconGeometryDataItem *)self->items[i];
}

/* 0x00343bd0 (152 B) reallocated to capacity slots */
int ContainerList_Geom_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity))
        return 0;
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

/* 0x00343c70 (152 B) */
int ContainerList_Item_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity))
        return 0;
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

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *Icon_typeinfo[2] = { "Icon", 0 };                /* 0x00447640 */
static const void *TextIcon_typeinfo_bases[] = {             /* 0x00447658 */
    (void *)Icon_typeinfo, 0, 0, 0,
};
static const void *TextIcon_typeinfo[2] = { "TextIcon", TextIcon_typeinfo_bases };            /* 0x00447668 */
static const void *PSXTextIcon_typeinfo_bases[] = {          /* 0x00447680 */
    (void *)Icon_typeinfo, 0, (void *)TextIcon_typeinfo, 0, 0, 0,
};
static const void *PSXTextIcon_typeinfo[2] = { "PSXTextIcon", PSXTextIcon_typeinfo_bases };         /* 0x00447698 */
static const void *PSXDynamicTextIcon_typeinfo_bases[] = {   /* 0x004476a0 */
    (void *)Icon_typeinfo, 0, (void *)TextIcon_typeinfo, 0, (void *)PSXTextIcon_typeinfo, 0, 0, 0,
};
static const void *PSXDynamicTextIcon_typeinfo[2] = { "PSXDynamicTextIcon", PSXDynamicTextIcon_typeinfo_bases };  /* 0x004476c0 */
static const void *ImageIcon_typeinfo_bases[] = {            /* 0x004476f8 */
    (void *)Icon_typeinfo, 0, 0, 0,
};
static const void *ImageIcon_typeinfo[2] = { "ImageIcon", ImageIcon_typeinfo_bases };           /* 0x00447708 */
static const void *PSXImageIcon_typeinfo_bases[] = {         /* 0x00447720 */
    (void *)Icon_typeinfo, 0, (void *)ImageIcon_typeinfo, 0, 0, 0,
};
static const void *PSXImageIcon_typeinfo[2] = { "PSXImageIcon", PSXImageIcon_typeinfo_bases };        /* 0x00447738 */
static const void *PSXDynamicImageIcon_typeinfo_bases[] = {  /* 0x00447740 */
    (void *)Icon_typeinfo, 0, (void *)ImageIcon_typeinfo, 0, (void *)PSXImageIcon_typeinfo, 0, 0, 0,
};
static const void *PSXDynamicImageIcon_typeinfo[2] = { "PSXDynamicImageIcon", PSXDynamicImageIcon_typeinfo_bases }; /* 0x00447760 */
static const void *VifDataItem_typeinfo[2] = { "VifDataItem", 0 };         /* 0x00447798 */
static const void *IconGeometryDataItem_typeinfo_bases[] = { /* 0x004477b8 */
    (void *)VifDataItem_typeinfo, 0, 0, 0,
};
static const void *IconGeometryDataItem_typeinfo[2] = { "IconGeometryDataItem", IconGeometryDataItem_typeinfo_bases }; /* 0x004477c8 */
void *IconGeometryDataItem_vtable[3] = {      /* 0x00460e20 pure */
    (void *)IconGeometryDataItem_typeinfo, 0, 0 };
static const void *PSXIconGeometryDataItem_typeinfo_bases[] = { /* 0x004477d0 */
    (void *)VifDataItem_typeinfo, 0, (void *)IconGeometryDataItem_typeinfo, 0, 0, 0,
};
static const void *PSXIconGeometryDataItem_typeinfo[2] = { "PSXIconGeometryDataItem", PSXIconGeometryDataItem_typeinfo_bases }; /* 0x004477e8 */
void *PSXDynamicTextIcon_vtable[] = {         /* 0x00460db0 */
    (void *)PSXDynamicTextIcon_typeinfo, 0, (void *)PSXDynamicTextIcon_dtor, (void *)PSXDynamicTextIcon_Draw,
    (void *)PSXDynamicTextIcon_Build,
};
void *PSXTextIcon_vtable[] = {                /* 0x00460dd0 */
    (void *)PSXTextIcon_typeinfo, 0, (void *)PSXTextIcon_dtor, (void *)PSXTextIcon_Draw,
    (void *)PSXTextIcon_Build,
};
void *PSXDynamicImageIcon_vtable[] = {        /* 0x00460df0 */
    (void *)PSXDynamicImageIcon_typeinfo, 0, (void *)PSXDynamicImageIcon_dtor,
    (void *)PSXDynamicImageIcon_Draw,
};
void *PSXImageIcon_vtable[] = {               /* 0x00460e00 */
    (void *)PSXImageIcon_typeinfo, 0, (void *)PSXImageIcon_dtor, (void *)PSXImageIcon_Draw,
};
void *PSXIconGeometryDataItem_vtable[] = {    /* 0x00460e10 */
    (void *)PSXIconGeometryDataItem_typeinfo, 0, (void *)PSXIconGeometryDataItem_SetVertex,
};
