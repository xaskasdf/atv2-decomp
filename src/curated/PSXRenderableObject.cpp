/* PSXRenderableObject.cpp - curated reconstruction of TU
 * "PSXRenderableObject.cpp" (0x1b0e10-0x1b260f, asserts at 0x4232e0):
 * PSXRenderableObjectData (vtable 0x454820 : RenderableObjectData) and
 * PSXRenderableObject (vtables 0x454750/0x454758 : RenderableObject, 0x1d0
 * B; see curated/renderable_object.h), the PS2 side of a drawn model.
 * FirstPersonCam.cpp ends before it; RenderableObject.cpp follows at
 * 0x1b2610.
 *
 * A loaded model gets its VIF packets: one per part for a skinned model
 * (each part's bone matrices unpacked to VU1 0x9a + 16 n), one otherwise
 * (an optional translation matrix). Both carry the model's scale (with
 * 1 / scale x for the normals) and end with MSCAL 0x10.
 *
 * IsVisible tests the subtree's box against the view (of the screen part
 * its search nodes see); UpdatePackets fills the matrices, lights and
 * colour in before Render3D queues the level of detail's parts.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/renderable_object.h"
#include "curated/vtables.h"
#include "curated/search_node.h"                /* SearchPlacement, SearchNode */
#include "curated/light.h"                      /* LightManager_Gather */
#include "curated/vu0_clip.h"                   /* Vu0_BoxClip */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498b00 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498b10 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498b20 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498b30 (not used) */

extern int   RenderableObject_UpdateVisibility(RenderableObject *self);         /* 0x001b39e0 */
extern void  SoultreeObject_UpdateWorld(SoultreeNode *self);                    /* 0x00164a30 */
extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern void  PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                                       const float (*lod)[2], s32 animKey, int singlePass,
                                       s32 materialOverride);                   /* 0x001bd690 */
extern s32   g_dat_00405000;                    /* 1: the search nodes' screen parts clip */
extern float g_dat_00408348;                    /* SetNearDistance's */
extern s32   g_dat_00498b40;                    /* RO_INSIDE_GUARD wanted */
extern s32   g_dat_00498b48;                    /* near rigid models in one pass */

int   PSXRenderableObject_Render3D(void *self);

static const char kFile[] = "PSXRenderableObject.cpp";

DmaTag **PSXRenderableObject_BuildSkinned(PSXRenderableObject *self, s32 extra);
DmaTag *PSXRenderableObject_BuildRigid(PSXRenderableObject *self, s32 extra);

/* =================================================== PSXRenderableObjectData */

/* PSXRenderableObjectData (RenderableObjectData + its bone table, 0x24 B) */
typedef struct PSXRenderableObjectData {
    RenderableObjectData base;      /* +0x00 (skin at +0x20) */
} PSXRenderableObjectData;

/* 0x001b0e10 (56 B) */
RenderableObjectData *PSXRenderableObjectData_ctor(RenderableObjectData *self)
{
    RenderableObjectData_ctor(self);
    self->vptr = PSXRenderableObjectData_vtable;
    self->skin = NULL;
    return self;
}

/* 0x001b0e50 (200 B) vtable slot 0: the bone table freed */
RenderableObjectData *PSXRenderableObjectData_dtor(RenderableObjectData *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXRenderableObjectData_vtable;
        if (self->skin != NULL) {
            if (self->skin->boneCounts != NULL)
                Mem_FreeUntagged(self->skin->boneCounts);
            if (self->skin->bones != NULL)
                Mem_FreeUntagged(self->skin->bones);
            if (self->skin->data != NULL)
                Mem_FreeUntagged(self->skin->data);
            Mem_Free(self->skin, kFile, 52);
        }
        RenderableObjectData_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b0f20 (432 B) vtable slot 4: after the base's data, the bone table
   (a count of parts, the size of their lists, then each list as its size
   and bytes, 4-aligned); none when the count is 0 */
void PSXRenderableObjectData_Load(RenderableObjectData *self, s64 stream,
                                  struct StripLibrary *strips)
{
    s32 count;
    u32 size;
    s32 len, off, i;

    RenderableObjectData_Load(self, stream, strips);
    Stream_Read(g_fileReader, stream, &count, 4, 1);
    if (count == 0)
        return;
    self->skin = (BoneTable *)Mem_AllocTemp(0x10, kFile, 76);
    self->skin->count = count;
    self->skin->boneCounts = (s32 *)Mem_Alloc(count * 4, kFile, 78);
    self->skin->bones = (u8 **)Mem_Alloc(count * 4, kFile, 79);
    Stream_Read(g_fileReader, stream, &size, 4, 1);
    self->skin->data = (u8 *)Mem_Alloc(size, kFile, 82);
    Stream_Read(g_fileReader, stream, self->skin->data, 1, size);
    off = 0;
    for (i = 0; i < count; i++) {
        Stream_Read(g_fileReader, stream, &len, 4, 1);
        self->skin->boneCounts[i] = len;
        self->skin->bones[i] = self->skin->data + off;
        off += len + ((4 - (len & 3)) & 3);
    }
}

/* ======================================================= PSXRenderableObject */

/* 0x001b10d0 (104 B) */
SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *node, int active)
{
    PSXRenderableObject *self = (PSXRenderableObject *)node;

    RenderableObject_ctor(node, active);
    RO_VPTR2(self) = (void **)PSXRenderableObject_vtable;
    RO_VPTR1(self) = PSXRenderableObject_vtable_8;
    self->packets = NULL;
    self->base.scale.x = 1.0f;
    self->base.scale.y = 1.0f;
    self->base.scale.z = 1.0f;
    self->base.scale.w = 1.0f;
    self->base.offset.x = 0.0f;
    self->base.offset.y = 0.0f;
    self->base.offset.z = 0.0f;
    self->base.useOffset = 0;
    return node;
}

/* 0x001b1140 (280 B) vtable +0x7c: the packets freed (each part's, for a
   skinned model) */
void *PSXRenderableObject_dtor(PSXRenderableObject *self, short flag)
{
    s32 n, i;

    if (self != NULL) {
        RO_VPTR2(self) = (void **)PSXRenderableObject_vtable;
        RO_VPTR1(self) = PSXRenderableObject_vtable_8;
        if (self->base.data != NULL && self->base.data->skin != NULL) {
            n = self->base.data->skin->count;
            if (self->packets != NULL) {
                for (i = 0; i < n; i++) {
                    if (((DmaTag **)self->packets)[i] != NULL)
                        Mem_Free(((DmaTag **)self->packets)[i], kFile, 131);
                }
                Mem_FreeUntagged(self->packets);
            }
        } else if (self->packets != NULL) {
            Mem_Free(self->packets, kFile, 139);
        }
        RenderableObject_dtor((RenderableObject *)(self), 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b1260 (356 B) vtable +0xac: the scale and offset (and whether it
   is used) from stream; RO_SCALED unless scale x and y are 1 */
void PSXRenderableObject_ReadTransform(PSXRenderableObject *self, s64 stream)
{
    RenderableObject *o = &self->base;

    Stream_Read(g_fileReader, stream, &o->scale.x, 4, 1);
    Stream_Read(g_fileReader, stream, &o->scale.y, 4, 1);
    Stream_Read(g_fileReader, stream, &o->scale.z, 4, 1);
    Stream_Read(g_fileReader, stream, &o->scale.w, 4, 1);
    Stream_Read(g_fileReader, stream, &o->offset.x, 4, 1);
    Stream_Read(g_fileReader, stream, &o->offset.y, 4, 1);
    Stream_Read(g_fileReader, stream, &o->offset.z, 4, 1);
    Stream_Read(g_fileReader, stream, &o->useOffset, 4, 1);
    BIT_OF(o->flags172, 0, 6) = (o->scale.x != 1.0f || o->scale.y != 1.0f) ? 1 : 0;
}

/* 0x001b13d0 (84 B) vtable +0xb0: other's scale, offset and flags */
void PSXRenderableObject_CopyTransform(PSXRenderableObject *self, PSXRenderableObject *other)
{
    self->base.scale.x = other->base.scale.x;       /* field by field (not the 128-bit */
    self->base.scale.y = other->base.scale.y;       /* vector copy) */
    self->base.scale.z = other->base.scale.z;
    self->base.scale.w = other->base.scale.w;
    self->base.offset = other->base.offset;
    self->base.useOffset = other->base.useOffset;
    self->base.flags172 = other->base.flags172;
    self->base.flags173 = other->base.flags173;
}

/* 0x001b1430 (128 B) vtable +0xa4: the model, then its packets (extra
   leaves room for two more 4-qword unpacks); its GameObject part, NULL
   when the load fails */
void *PSXRenderableObject_Load(void *obj, const char *name, s32 ghost, s32 lit)
{

    if (RenderableObject_Load(((PSXRenderableObject *)obj), name, ghost, lit) == NULL)
        return NULL;
    if (((PSXRenderableObject *)obj)->base.data->skin != NULL)
        ((PSXRenderableObject *)obj)->packets = PSXRenderableObject_BuildSkinned(((PSXRenderableObject *)obj), lit);
    else
        ((PSXRenderableObject *)obj)->packets = PSXRenderableObject_BuildRigid(((PSXRenderableObject *)obj), lit);
    {
        void *g = obj;

        if (obj != NULL)
            g = (u8 *)obj + 8;
        return g;
    }
}

/* 0x001b14b0 (128 B) vtable +0xa8: the same from a stream */
void *PSXRenderableObject_LoadStream(void *obj, s64 stream, const char *name, s32 ghost,
                                     s32 lit)
{

    if (RenderableObject_LoadStream(((PSXRenderableObject *)obj), stream, name, ghost, lit) == NULL)
        return NULL;
    if (((PSXRenderableObject *)obj)->base.data->skin != NULL)
        ((PSXRenderableObject *)obj)->packets = PSXRenderableObject_BuildSkinned(((PSXRenderableObject *)obj), lit);
    else
        ((PSXRenderableObject *)obj)->packets = PSXRenderableObject_BuildRigid(((PSXRenderableObject *)obj), lit);
    {
        void *g = obj;

        if (obj != NULL)
            g = (u8 *)obj + 8;
        return g;
    }
}

/* the packet's tail: (1, 1, 1, 1) to 0x3b, MSCAL 0x10, FLUSHE, BASE,
   OFFSET (inlined) */
static inline void Packet_Tail(u32 *w, u32 base, u32 offset)
{
    w[3] = VIF_UNPACK_V4_32(1, 0x3b);
    ((float *)w)[4] = 1.0f;
    ((float *)w)[5] = 1.0f;
    ((float *)w)[6] = 1.0f;
    ((float *)w)[7] = 1.0f;
    w[8] = VIF_MSCAL(0x10);
    w[9] = VIF_FLUSHE;
    w[10] = VIF_BASE(base);
    w[11] = VIF_OFFSET(offset);
}

/* the REF tag before the VIF codes (inlined) */
static inline void Packet_Tag(DmaTag *t, u32 size)
{
    u8 *b = (u8 *)t;

    *(u16 *)b = (u16)((size - 0x10) >> 4);
    b[2] = 0;
    b[3] = 0x30;                                            /* REF */
    *(u32 *)(b + 4) = (u32)(b + 0x10);
    *(u32 *)(b + 8) = 0;
    *(u32 *)(b + 0xc) = 0;
}

/* 0x001b1530 (772 B) a packet per part of a skinned model: the bone count,
   the scale, (extra: two 4-qword unpacks to 0x14 and 0x18), the model
   matrix to 0, each bone's to 0x9a + 16 n (filled when drawn) */
DmaTag **PSXRenderableObject_BuildSkinned(PSXRenderableObject *self, s32 extra)
{
    BoneTable *skin = self->base.data->skin;
    DmaTag **parts;
    u32 *w;
    s32 n, i, addr, j, bones, size;
    u32 code;

    n = skin->count;
    parts = (DmaTag **)Mem_Alloc(n * 4, kFile, 258);
    for (i = 0; i < n; i++) {
        bones = self->base.data->skin->boneCounts[i];
        size = ((bones + 12) + bones * 4) * 16 + 0x10;
        if (extra != 0)
            size += 0xa0;
        parts[i] = (DmaTag *)Mem_AllocAligned(0x40, size, kFile, 287);
        memset(parts[i], 0, size);
        w = (u32 *)(parts[i] + 1);
        w[0] = VIF_FLUSH;
        w[1] = VIF_BASE(0);
        w[2] = VIF_OFFSET(0);
        w[3] = VIF_UNPACK_V4_32(1, 0x29);
        w[7] = bones;
        w[11] = VIF_UNPACK_V4_32(1, 0x2a);
        ((float *)w)[12] = self->base.scale.x;
        ((float *)w)[13] = self->base.scale.y;
        ((float *)w)[14] = self->base.scale.z;
        ((float *)w)[15] = 1.0f / self->base.scale.x;
        w += 16;
        if (extra != 0) {
            w[3] = VIF_UNPACK_V4_32(4, 0x14);
            w[23] = VIF_UNPACK_V4_32(4, 0x18);
            w += 40;
        }
        w[3] = VIF_UNPACK_V4_32(4, 0);
        w += 20;
        addr = 0x9a;
        for (j = 0; j < bones; j++) {                       /* (unrolled by 8) */
            code = addr | 0x8000;
            w[3] = code | 0x6c040000;
            w += 20;
            addr += 0x10;
        }
        Packet_Tail(w, 0x2a9, 0xab);
        Packet_Tag(parts[i], size);
    }
    return parts;
}

/* 0x001b1840 (516 B) the packet of a rigid model: no bones, the scale,
   (extra: as above), the model matrix to 0, then (with useOffset) a
   translation by offset */
DmaTag *PSXRenderableObject_BuildRigid(PSXRenderableObject *self, s32 extra)
{
    DmaTag *pkt;
    Vec4 m[4];
    u32 *p;
    s32 size;

    size = 0xd0;
    if (extra != 0)
        size += 0xa0;
    pkt = (DmaTag *)Mem_AllocAligned(0x40, size, kFile, 380);
    memset(pkt, 0, size);
    p = (u32 *)(pkt + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(1, 0x29);
    p += 4;
    p[3] = 0;                                   /* no bones */
    p += 4;
    p[3] = VIF_UNPACK_V4_32(1, 0x2a);
    p += 4;
    ((float *)p)[0] = self->base.scale.x;
    ((float *)p)[1] = self->base.scale.y;
    ((float *)p)[2] = self->base.scale.z;
    ((float *)p)[3] = 1.0f / self->base.scale.x;
    p += 4;
    if (extra != 0) {
        p[3] = VIF_UNPACK_V4_32(4, 0x14);
        p += 20;
        p[3] = VIF_UNPACK_V4_32(4, 0x18);
        p += 20;
    }
    p[3] = VIF_UNPACK_V4_32(4, 0);
    p += 4;
    if (self->base.useOffset != 0) {
        VU0_IDENTITY(m);
        m[3].x = self->base.offset.x;
        m[3].y = self->base.offset.y;
        m[3].z = self->base.offset.z;
        Mat44_CopyQ(p, m);
    }
    p += 16;
    p[3] = VIF_UNPACK_V4_32(1, 0x3b);
    p += 4;
    ((float *)p)[0] = 1.0f;
    ((float *)p)[1] = 1.0f;
    ((float *)p)[2] = 1.0f;
    ((float *)p)[3] = 1.0f;
    p += 4;
    p[0] = VIF_MSCAL(0x10);
    p[1] = VIF_FLUSHE;
    p[2] = VIF_BASE(0x99);
    p[3] = VIF_OFFSET(0x1b3);
    Packet_Tag(pkt, size);
    return pkt;
}

/* ===================================================================== drawing */

/* a model matrix times a view matrix, row by row (VU0) (inlined) */
static inline void Mat_Mul(Vec4 *out, const Vec4 *m, const Vec4 *v)
{
#ifdef __MWERKS__
    VU0_MATMUL(out, m, v);
#else
    s32 i;

    for (i = 0; i < 4; i++) {
        out[i].x = v[0].x * m[i].x + v[1].x * m[i].y + v[2].x * m[i].z + v[3].x * m[i].w;
        out[i].y = v[0].y * m[i].x + v[1].y * m[i].y + v[2].y * m[i].z + v[3].y * m[i].w;
        out[i].z = v[0].z * m[i].x + v[1].z * m[i].y + v[2].z * m[i].z + v[3].z * m[i].w;
        out[i].w = v[0].w * m[i].x + v[1].w * m[i].y + v[2].w * m[i].z + v[3].w * m[i].w;
    }
#endif
}

/* the camera's view-projection, and a wider one */
#define CAM_VIEW_PROJ(r)        ((const Vec4 *)((u8 *)(r)->camera + 0x100))
#define CAM_VIEW_PROJ_WIDE(r)   ((const Vec4 *)((u8 *)(r)->camera + 0x2e0))

/* 0x001b1a50 (1188 B) vtable +0xbc (IsVisible): whether the subtree's box
   is in view: of the screen part its search nodes see (with portals), or
   the camera's. Sets RO_INSIDE when wholly inside (RO_INSIDE_GUARD instead,
   inside only the wider view, with g_dat_00498b40), RO_PARTIAL and
   RO_CLIPPED when partly outside. */
int PSXRenderableObject_IsVisible(PSXRenderableObject *self)
{
    static s32 s_unused = 1;                                /* 0x00498b50, guarded */
    SearchPlacement *place;
    SearchExtra *e;
    SearchNode *node, *n;
    const Vec4 *view;
    Vec4 m[4], m2[4], rect[4];
    Vec4 spare[18];
    float l, r, b, t;
    s32 clip, visible;

    (void)s_unused;
    (void)sizeof(spare);
    if (0)
        Mat_Mul(spare, spare, spare);
    if (!(self->base.node.flags150 & 1))
        SoultreeObject_UpdateWorld(&self->base.node);
    BIT_OF(self->base.flags172, 0, 2) = 1;
    BIT_OF(self->base.flags172, 0, 3) = 0;
    BIT_OF(self->base.flags172, 0, 7) = 0;
    if (g_dat_00405000 != 0 && self->base.node.placement != NULL) {
        node = self->base.node.placement->node;
        e = self->base.node.placement->extra;
        view = node->proj;
        if (e != NULL) {
            l = node->minX;
            r = node->maxX;
            b = l;
            t = r;
            for (; e != NULL; e = e->next) {
                n = e->node;
                l = FMIN(n->minX, l);
                r = FMAX(n->maxX, r);
                b = FMIN(n->minX, b);            /* (x again for y, as the */
                t = FMAX(n->maxX, t);            /*  original) */
                if (l == n->minX && r == n->maxX && b == n->minX && t == n->maxX)
                    node = n;
            }
            if (l != node->minX || r != node->maxX || b != node->minX || t != node->maxX) {
                SearchNode_ViewProjection(l, r, b, t, rect);
                view = rect;
            } else {
                view = node->proj;
            }
        }
        Mat_Mul(m, (const Vec4 *)&self->base.node.world[0], view);
    } else {
        Mat_Mul(m, (const Vec4 *)&self->base.node.world[0], CAM_VIEW_PROJ(g_renderer));
    }
    clip = 0;
    visible = 1 - Vu0_BoxClip(m, &self->base.node.boundsCenter, &self->base.node.boundsHalf, &clip);
    if (visible != 0) {
        if (clip == 0) {
            BIT_OF(self->base.flags172, 0, 3) = 1;
        } else {
            Mat_Mul(m2, (const Vec4 *)&self->base.node.world[0], CAM_VIEW_PROJ_WIDE(g_renderer));
            Vu0_BoxClip(m2, &self->base.node.boundsCenter, &self->base.node.boundsHalf, &clip);
            if (clip == 0) {
                if (g_dat_00498b40 != 0)
                    BIT_OF(self->base.flags172, 0, 7) = 1;
                else
                    BIT_OF(self->base.flags172, 0, 3) = 1;
            }
        }
    }
    clip &= ~0x10;
    if (visible != 0) {
        BIT_OF(self->base.flags172, 0, 2) = (clip != 0) ? 1 : 0;
        BIT_OF(self->base.flags172, 0, 0) = (clip != 0) ? 1 : 0;
    }
    return visible;
}

/* 0x001b1f00 (12 B) the distance past which skinned parts are drawn in one
   pass (g_dat_00408348) */
void PSXRenderableObject_SetNearDistance(float d)
{
    g_dat_00408348 = d;
}

/* copy 4 qwords (lq/sq) (inlined) */
static inline void Copy4(void *dst, const void *src)
{
    memcpy(dst, src, 0x40);
}

/* 0x001b1f10 (1144 B) the packets brought up to date: the flags word, the
   lights (RO_LIT), the model matrix, each part's bone matrices (skinned)
   and the colour; a rigid model also learns the shader instance its one
   material uses when the material table changed. 1. */
#pragma global_optimizer off
int PSXRenderableObject_UpdatePackets(PSXRenderableObject *self)
{
    RenderableObject *o = &self->base;
    BoneTable *skin;
    SoultreeObject *bone;
    NamedEntry *ent;
    u8 *mat, *w, *list;
    Vec4 pos, ambient[4], lightDirs[4], lightColors[4];
    float r;
    s32 n, i, j, k, first, same;

    if (!(o->node.flags150 & 1))
        SoultreeObject_UpdateWorld(&o->node);
    VEC4_SET(&pos, o->node.local[3].x, o->node.local[3].y, o->node.local[3].z, 1.0f);
    r = (o->node.nodeCount == 1) ? o->node.radius : o->node.boundsRadius;
    BIT_OF(o->flags172, 0, 1) = (o->distance + r < g_renderer->fogStart) ? 0 : 1;

    if (o->data->skin != NULL) {
        if ((o->flags173 & RO_LIT) && o->node.placement != NULL)
            LightManager_Gather(g_lightManager, o->node.placement, &pos, lightDirs, lightColors,
                                ambient,
                         o->node.boundsRadius);
        skin = o->data->skin;
        n = skin->count;
        BIT_OF(o->flags173, 0, 1) = (o->distance > g_dat_00408348) ? 1 : 0;
        for (i = 0; i < n; i++) {
            *(u32 *)((u8 *)((DmaTag **)self->packets)[i] + 0x20) = *(u16 *)&o->flags172;
            w = (u8 *)((DmaTag **)self->packets)[i] + 0x60;
            if (o->flags173 & RO_LIT) {
                Mat44_CopyQ(w, lightDirs);
                w += 0x50;
                Mat44_CopyQ(w, lightColors);
                w += 0x50;
            }
            Mat44_CopyQ(w, &o->node.world[0]);
            k = skin->boneCounts[i];
            list = skin->bones[i];
            w += 0x50;
            for (j = 0; j < k; j++) {
                bone = o->boneNodes[*list];
                if (bone != NULL) {
                    SoultreeObject_UpdateWorld(bone);
                    Mat44_CopyQ(w, &bone->world[0]);
                }
                list++;
                w += 0x50;
            }
            ((float *)w)[0] = o->color.x; ((float *)w)[1] = o->color.y; ((float *)w)[2] = o->color.z; ((float *)w)[3] = o->color.w;
        }
        o->lodStamp = g_materialTable->generation;
    } else {

        *(u32 *)((u8 *)self->packets + 0x20) = *(u16 *)&o->flags172;
        w = (u8 *)self->packets + 0x60;
        if (o->flags173 & RO_LIT) {
            if (o->node.placement != NULL)
                LightManager_Gather(g_lightManager, o->node.placement, &pos, (Vec4 *)w,
                                    (Vec4 *)(w + 0x50),
                             ambient, o->node.radius);
            w += 0xa0;
        }
        if (o->useOffset == 0)
            Mat44_CopyQ(w, &o->node.world[0]);
        w += 0x50;
        ((float *)w)[0] = o->color.x; ((float *)w)[1] = o->color.y; ((float *)w)[2] = o->color.z; ((float *)w)[3] = o->color.w;
        if (o->lodStamp != g_materialTable->generation) {
            first = o->materialIds[0];
            same = 1;
            for (i = 1; i < o->materialCount; i++) {
                if (first != o->materialIds[i]) {
                    same = 0;
                    break;
                }
            }
            if (same) {
                ent = g_materialTable->entries;
                mat = ((u8 **)((u8 *)ent + 4))[first * 4];
                if (*(s32 *)(mat + 0x58) == 1 && *(s32 *)(*(u8 **)(mat + 0x5c) + 0x1c) == 0)
                    o->shaderInstance = ((PSXSurfaceShaderInstance **)g_surfaceShaderList->instances)[*(s32 *)(mat + 0xdc)];
            }
            o->lodStamp = g_materialTable->generation;
        }
    }
    return 1;
}
#pragma global_optimizer reset

/* the material of id: its flag byte at +0x1e4, bit 1 (inlined) */
#define MAT_FLAG2(id)   BIT_OF(((u8 *)g_materialTable->entries[id].object)[0x1e4], 0, 1)

/* 0x001b2390 (588 B) vtable +0xc4 (Render3D): when visible this frame, the
   packets updated and the level of detail's parts queued (all at once
   through the shared shader instance, else part by part), then the
   children */
int PSXRenderableObject_Render3D(void *obj)
{
    RenderableObject *o = &((PSXRenderableObject *)obj)->base;
    s32 i;
    s32 skinned;
    LodLevel *lod;
    s32 matId, single;

    if (!(o->node.flags151 & 1))
        return 1;
    {
        static s32 s_unused = -1;                           /* 0x00498b58, guarded */

        (void)s_unused;
    }
    PSXRenderableObject_UpdatePackets(((PSXRenderableObject *)obj));
    skinned = 0;
    if (o->data->skin != NULL)
        skinned = o->data->skin->count;
    lod = &o->data->levels[o->lod];
    if (o->shaderInstance != NULL) {
        if (MAT_FLAG2(o->materialIds[0]))
            *(u32 *)((u8 *)((PSXRenderableObject *)obj)->packets + 0x20) |= 0x2000;
        PSXSurfaceShaderList_Queue((PSXSurfaceShaderInstance *)o->shaderInstance, lod->parts,
                                   (DmaTag *)((PSXRenderableObject *)obj)->packets, NULL, NULL, NULL);
    } else {
        for (i = 0; i < lod->partCount; i++) {
            matId = o->materialIds[(&lod->parts[i])->materialId];
            if (MAT_FLAG2(matId))                           /* (into the part list of a */
                *(u32 *)((u8 *)((PSXRenderableObject *)obj)->packets + 0x20) |= 0x2000; /* skinned model too) */
            if (skinned != 0) {
                single = 0;
                if (o->distance > g_dat_00408348)
                    single = 1;
                PSXSurfaceGeometry_Submit((&lod->parts[i]), ((DmaTag **)((PSXRenderableObject *)obj)->packets)[(&lod->parts[i])->field_e],
                                          (const float (*)[2])o->lodTables, (s32)((PSXRenderableObject *)obj), single,
                                          matId);
            } else {
                single = 0;
                if (o->distance > g_dat_00408348 || g_dat_00498b48 != 0)
                    single = 1;
                PSXSurfaceGeometry_Submit((&lod->parts[i]), (DmaTag *)((PSXRenderableObject *)obj)->packets,
                                          (const float (*)[2])o->lodTables, (s32)((PSXRenderableObject *)obj), single,
                                          matId);
            }
        }
    }
    GameObject_Render3D(&o->node.go);
    return 1;
    return 1;
}

/* ================================================== the GameObject part's thunks */

/* 0x001b25e0 (8 B) Render3D (slot 16): this - 8 */
int PSXRenderableObject_GO_Render3D(GameObject *go)
{
    return PSXRenderableObject_Render3D((u8 *)go - 8);
}

/* 0x001b25f0 (8 B) PrepareGeom (slot 14): this - 8 */
int PSXRenderableObject_GO_PrepareGeom(GameObject *go)
{
    return RenderableObject_UpdateVisibility((RenderableObject *)((u8 *)go - 8));
}

/* 0x001b2600 (8 B) the destructor (slot 0): this - 8 */
void *PSXRenderableObject_GO_dtor(GameObject *go, short flag)
{
    return PSXRenderableObject_dtor((PSXRenderableObject *)((u8 *)go - 8), flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00423328 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00423340 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00423350 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00423378 */
static const void *SoultreeObject_typeinfo_bases[] = {       /* 0x00423390 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeObject_typeinfo[2] = { "SoultreeObject", SoultreeObject_typeinfo_bases };      /* 0x004233b0 */
static const void *RenderableObject_typeinfo_bases[] = {     /* 0x004233e0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, 0, 0,
};
static const void *RenderableObject_typeinfo[2] = { "RenderableObject", RenderableObject_typeinfo_bases };    /* 0x00423408 */
static const void *PSXRenderableObject_typeinfo_bases[] = {  /* 0x00423410 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, 0, 0,
};
static const void *PSXRenderableObject_typeinfo[2] = { "PSXRenderableObject", PSXRenderableObject_typeinfo_bases }; /* 0x00423440 */
static const void *RenderableObjectData_typeinfo_bases[] = { /* 0x00423488 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *RenderableObjectData_typeinfo[2] = { "RenderableObjectData", RenderableObjectData_typeinfo_bases }; /* 0x00423498 */
static const void *PSXRenderableObjectData_typeinfo_bases[] = { /* 0x004234a0 */
    (void *)BaseObject_typeinfo, 0, (void *)RenderableObjectData_typeinfo, 0, 0, 0,
};
static const void *PSXRenderableObjectData_typeinfo[2] = { "PSXRenderableObjectData", PSXRenderableObjectData_typeinfo_bases }; /* 0x004234b8 */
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
int PSXRenderableObject_virtual_44(void *);
int PSXRenderableObject_virtual_46(void *);
void RenderableObject_ComputeBounds(struct RenderableObject *);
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
void *PSXRenderableObject_vtable_8[] = {      /* 0x00454758 */
    (void *)PSXRenderableObject_typeinfo, (void *)-8, (void *)PSXRenderableObject_GO_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)SoultreeObject_DeactivateThunk, (void *)GameObject_DeactivateTree,
    (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)PSXRenderableObject_GO_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)PSXRenderableObject_GO_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)PSXRenderableObject_dtor, (void *)SoultreeObject_Load, (void *)SoultreeObject_Create,
    (void *)SoultreeObject_UpdateBounds, (void *)RenderableObject_ComputeBounds, (void *)SoultreeObject_Reset,
    (void *)SoultreeObject_Clone, (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate,
    (void *)SoultreeObject_Deactivate, (void *)PSXRenderableObject_Load,
    (void *)PSXRenderableObject_LoadStream, (void *)PSXRenderableObject_ReadTransform,
    (void *)PSXRenderableObject_CopyTransform, (void *)RenderableObject_UpdateVisibility,
    (void *)PSXRenderableObject_virtual_44, (void *)PSXRenderableObject_IsVisible,
    (void *)PSXRenderableObject_virtual_46, (void *)PSXRenderableObject_Render3D,
};
void *PSXRenderableObjectData_vtable[] = {    /* 0x00454820 */
    (void *)PSXRenderableObjectData_typeinfo, 0, (void *)PSXRenderableObjectData_dtor,
    (void *)BaseObject_AddRef, (void *)BaseObject_Release, (void *)BaseObject_RefCount,
    (void *)PSXRenderableObjectData_Load,
};
