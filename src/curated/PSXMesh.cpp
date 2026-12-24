/* PSXMesh.cpp - curated reconstruction of TU "PSXMesh.cpp" (0x1c5060-0x1c65cf,
 * asserts at 0x425800): PSXMesh (vtable 0x454fd0 : Mesh, 0x70 B; see
 * curated/mesh.h), a mesh whose vertices the game sets one by one.
 * The surface geometry TUs end before it; LightFlare.cpp follows at
 * 0x1c65d0.
 *
 * Each part is a run of triangle strips of at most 16 vertices, each one
 * starting 14 vertices after the one before. The vertex data lives in a
 * DmaRenderItem: per strip a GIF tag (ST, RGBAQ, XYZF2, PRIM 0x6c) and the
 * blocks the vertex format asks for, then MSCNT. A vertex shared by two
 * strips is written twice (VertMap). A small VU1 packet before it sets
 * the matrices and the colour.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/mesh.h"
#include "curated/vtables.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499090 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004990a0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004990b0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004990c0 (not used) */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern void  PSXSurfaceGeometry_Submit(PSXSurfaceGeometry *self, DmaTag *extraPacket,
                                       const float (*lod)[2], s32 animKey, int singlePass,
                                       s32 materialOverride);                   /* 0x001bd690 */

static const char kFile[] = "PSXMesh.cpp";

#define VIF_MSCNT               0x17000000

void  PSXMesh_BuildPacket(PSXMesh *self);
void  PSXMesh_FillItem(PSXMesh *self, DmaRenderItem *item, s32 parts, const s32 *verts,
                       MeshPart *mparts);
MeshPart *MeshPart_dtor(MeshPart *self, short flag);
MeshPart *MeshPart_ctor(MeshPart *self);
VertMap *VertMap_ctor(VertMap *self);

/* the strips' GIF tag: EOP, PRE, PRIM 0x6c (a Gouraud, fogged, blended
   triangle strip), PACKED, 3 registers ST, RGBAQ, XYZF2 (inlined) */
static inline void Strip_GifTag(u64 *tag)
{
    tag[0] = ((u64)1 << 15) | ((u64)1 << 46) | ((u64)0x6c << 47) | ((u64)3 << 60);
    tag[1] = 0x412;                                         /* ST, RGBAQ, XYZF2 */
}

/* a strip tag's NLOOP (inlined) */
#define GIF_SET_NLOOP(tag, n)   (*(u16 *)(tag) = (u16)((*(u16 *)(tag) & 0x8000) | ((n) & 0x7fff)))

/* 0x001c5060 (72 B) */
PSXMesh *PSXMesh_ctor(PSXMesh *self, int active)
{
    Mesh_ctor(&self->base, active);
    self->base.base.vptr = PSXMesh_vtable;
    self->packet = NULL;
    self->item = NULL;
    self->meshParts = NULL;
    self->partMax = 0;
    self->partMaxVerts = NULL;
    return self;
}

/* 0x001c50b0 (184 B) vtable slot 0 */
PSXMesh *PSXMesh_dtor(PSXMesh *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = PSXMesh_vtable;
        if (self->packet != NULL)
            Mem_Free(self->packet, kFile, 40);
        if (self->item != NULL)
            DmaRenderItem_dtor(self->item, 1);
        if (self->meshParts != NULL)
            __destroy_new_array(self->meshParts, (void *)MeshPart_dtor);
        if (self->partMaxVerts != NULL)
            Mem_FreeUntagged(self->partMaxVerts);
        Mesh_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c5170 (244 B) a part's tables freed (no vtable) */
MeshPart *MeshPart_dtor(MeshPart *self, short flag)
{
    if (self != NULL) {
        if (self->blockVerts != NULL)
            Mem_FreeUntagged(self->blockVerts);
        if (self->gifTag != NULL)
            Mem_FreeUntagged(self->gifTag);
        if (self->positions != NULL)
            Mem_FreeUntagged(self->positions);
        if (self->normals != NULL)
            Mem_FreeUntagged(self->normals);
        if (self->extras != NULL)
            Mem_FreeUntagged(self->extras);
        if (self->colors != NULL)
            Mem_FreeUntagged(self->colors);
        if (self->uvs != NULL)
            Mem_FreeUntagged(self->uvs);
        if (self->map != NULL && self->map != NULL)             /* delete[] */
            Mem_FreeUntagged((u8 *)self->map - 0x10);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c5270 (440 B) vtable +0x74: the mesh, its parts (each verts[i]
   vertices at most), the VU1 packet and the vertex data */
PSXMesh *PSXMesh_Build(PSXMesh *self, const char *material, u8 vertexFormat, s32 partCount,
                       const s32 *verts, s32 noColorMode)
{
    DmaRenderItem *item;
    s32 n, i;

    Mesh_Setup(&self->base, material, vertexFormat, partCount, verts, noColorMode);
    n = self->base.partCount;
    self->meshParts = (MeshPart *)__construct_new_array(
        Mem_Alloc(n * sizeof(MeshPart) + 0x10, kFile, 68), (void *)MeshPart_ctor,
        (void *)MeshPart_dtor, sizeof(MeshPart), n);
    PSXMesh_BuildPacket(self);
    self->partMax = self->base.partCount;
    self->partMaxVerts = (s32 *)Mem_Alloc(self->partMax * 4, kFile, 73);
    for (i = 0; i < self->partMax; i++)
        self->partMaxVerts[i] = verts[i];
    item = (DmaRenderItem *)Mem_New(0x30, kFile, 80);
    if (item != NULL)
        item = (__typeof__(item))DmaRenderItem_ctor(item);
    self->item = (__typeof__(self->item))item;
    DmaRenderItem_Init(self->item, 1, 0x80);
    PSXMesh_FillItem(self, self->item, self->partMax, self->partMaxVerts, self->meshParts);
    DmaRenderItem_Close(self->item);
    self->base.geom->packet = (DmaTag *)self->item;
    BIT_OF(self->base.geom->flags, 0, 0) = 0;                                         /* not its own packet */
    self->base.geom->statB = (u16)partCount;
    for (i = 0; i < self->partMax; i++)
        self->base.geom->statA += *(const u16 *)&verts[i];
    return self;
}

/* 0x001c5430 (64 B) */
MeshPart *MeshPart_ctor(MeshPart *self)
{
    self->start = 0;
    self->end = 0;
    self->size = 0;
    self->vertCount = 0;
    self->blockCount = -1;
    self->blockVerts = NULL;
    self->gifTag = NULL;
    self->positions = NULL;
    self->normals = NULL;
    self->extras = NULL;
    self->colors = NULL;
    self->uvs = NULL;
    self->map = NULL;
    return self;
}

/* where vertex v of part p sits in table (word index k words apart)
   (inlined) */
#define VERT_WORDS(self, mp, table, m, i, k) \
    ((u32 *)(self)->item->data + ((mp)->table[(m)->block[i]] + (k) * (m)->offset[i]))

/* 0x001c5470 (200 B) vtable +0x78: a vertex's position */
void PSXMesh_SetPosition(PSXMesh *self, s32 part, s32 vert, const float *xyz)
{
    static s32 s_unused = -1;                               /* 0x004990d0, guarded */
    MeshPart *mp = &self->meshParts[part];
    float *w;
    s32 i;
    VertMap *m = &mp->map[vert];

    (void)s_unused;
    for (i = 0; i < m->count; i++) {
        w = (float *)VERT_WORDS(self, mp, positions, m, i, 4);
        w[0] = xyz[0];
        w[1] = xyz[1];
        w[2] = xyz[2];
    }
}

/* 0x001c5540 (200 B) vtable +0x7c: a vertex's normal */
void PSXMesh_SetNormal(PSXMesh *self, s32 part, s32 vert, const float *xyz)
{
    static s32 s_unused = -1;                               /* 0x004990d8, guarded */
    MeshPart *mp = &self->meshParts[part];
    float *w;
    s32 i;
    VertMap *m = &mp->map[vert];

    (void)s_unused;
    for (i = 0; i < m->count; i++) {
        w = (float *)VERT_WORDS(self, mp, normals, m, i, 3);
        w[0] = xyz[0];
        w[1] = xyz[1];
        w[2] = xyz[2];
    }
}

/* 0x001c5610 (200 B) vtable +0x80: a vertex's extra vector */
void PSXMesh_SetExtra(PSXMesh *self, s32 part, s32 vert, const float *xyz)
{
    static s32 s_unused = -1;                               /* 0x004990e0, guarded */
    MeshPart *mp = &self->meshParts[part];
    float *w;
    s32 i;
    VertMap *m = &mp->map[vert];

    (void)s_unused;
    for (i = 0; i < m->count; i++) {
        w = (float *)VERT_WORDS(self, mp, extras, m, i, 3);
        w[0] = xyz[0];
        w[1] = xyz[1];
        w[2] = xyz[2];
    }
}

/* 0x001c56e0 (216 B) vtable +0x84: a vertex's colour (0xAARRGGBB, a word
   each) */
void PSXMesh_SetColor(PSXMesh *self, s32 part, s32 vert, u32 argb)
{
    static s32 s_unused = -1;                               /* 0x004990e8, guarded */
    MeshPart *mp = &self->meshParts[part];
    VertMap *m = &mp->map[vert];
    u32 *w;
    s32 i;

    (void)s_unused;
    for (i = 0; i < m->count; i++) {
        w = VERT_WORDS(self, mp, colors, m, i, 4);
        w[0] = (argb >> 16) & 0xff;
        w[1] = (argb >> 8) & 0xff;
        w[2] = argb & 0xff;
        w[3] = (argb >> 24) & 0xff;
    }
}

/* 0x001c57c0 (184 B) vtable +0x88: a vertex's texture coordinates */
void PSXMesh_SetUV(PSXMesh *self, s32 part, s32 vert, float u, float v)
{
    static s32 s_unused = -1;                               /* 0x004990f0, guarded */
    MeshPart *mp = &self->meshParts[part];
    float *w;
    s32 i;
    VertMap *m = &self->meshParts[part].map[vert];

    (void)s_unused;
    for (i = 0; i < m->count; i++) {
        w = (float *)VERT_WORDS(self, mp, uvs, m, i, 2);
        w[0] = u;
        w[1] = v;
    }
}

/* 0x001c5880 (220 B) GameObject slot 16 (Render3D): unless hidden, the
   VU1 packet (made when missing) with the colour mode's colour, and the
   geometry; then the children */
int PSXMesh_Render3D(PSXMesh *self)
{
    Mesh *m = &self->base;

    if (!BIT_OF(m->flags, 0, 1)) {
        if (self->packet == NULL)
            PSXMesh_BuildPacket(self);
        *(u32 *)((u8 *)self->packet + 0x20) = 7;
        switch (m->colorMode) {
        case 0:
            break;
        case 1:
            /* the colour's UNPACK goes too (NOPs): no colour */
            *(VU0Qword *)((u8 *)self->packet + 0xa0) = 0;
            break;
        case 2:
            if (BIT_OF(m->flags, 0, 0)) {
                {
                    typedef unsigned int Q_ __attribute__((mode(TI)));
                    Q_ q_;
                    void *pk = self->packet;

                    q_ = *(const Q_ *)&self->color;
                    __asm__("sq %0, 0xb0(%1)" : : "r"(q_), "r"(pk) : "memory");
                }
                BIT_OF(m->flags, 0, 0) = 0;
            }
            break;
        }
        PSXSurfaceGeometry_Submit(m->geom, self->packet, NULL, 0, 0, -1);
    }
    return GameObject_Render3D(&m->base);
}

/* 0x001c5960 (484 B) the VU1 packet: no bones, the model matrix (identity),
   the scale (1), then, in colour mode 0, two 4-qword unpacks to 0x14 (an
   identity) and 0x18, else the colour to 0x1b; MSCAL 0x10 */
void PSXMesh_BuildPacket(PSXMesh *self)
{
    u32 *w;
    float *f;
    u32 size;

    size = 0xb0;
    if (self->base.colorMode == 0)
        size += 0xa0;
    else
        size += 0x20;
    self->packet = (DmaTag *)Mem_AllocAligned(0x40, size, kFile, 381);
    memset(self->packet, 0, size);
    DmaTag_Set(self->packet, (size - 0x10) >> 4, DMA_ID_REF, self->packet + 1);
    w = (u32 *)self->packet;
    f = (float *)w;
    w[4] = VIF_FLUSH;
    w[5] = VIF_BASE(0);
    w[6] = VIF_OFFSET(0);
    w[7] = VIF_UNPACK_V4_32(1, 0x29);
    w[11] = 0;
    w[15] = VIF_UNPACK_V4_32(4, 0);
    f[16] = 1.0f; f[17] = 0.0f; f[18] = 0.0f; f[19] = 0.0f;
    f[20] = 0.0f; f[21] = 1.0f; f[22] = 0.0f; f[23] = 0.0f;
    f[24] = 0.0f; f[25] = 0.0f; f[26] = 1.0f; f[27] = 0.0f;
    f[28] = 0.0f; f[29] = 0.0f; f[30] = 0.0f; f[31] = 1.0f;
    w[35] = VIF_UNPACK_V4_32(1, 0x2a);
    f[36] = 1.0f; f[37] = 1.0f; f[38] = 1.0f; f[39] = 1.0f;
    w = (u32 *)((u8 *)w + 0x10);
    f = (float *)w;
    if (self->base.colorMode == 0) {
        w[39] = VIF_UNPACK_V4_32(4, 0x14);
        f[40] = 1.0f; f[41] = 0.0f; f[42] = 0.0f; f[43] = 0.0f;
        f[44] = 0.0f; f[45] = 1.0f; f[46] = 0.0f; f[47] = 0.0f;
        f[48] = 0.0f; f[49] = 0.0f; f[50] = 1.0f; f[51] = 0.0f;
        f[52] = 0.0f; f[53] = 0.0f; f[54] = 0.0f; f[55] = 1.0f;
        w[59] = VIF_UNPACK_V4_32(4, 0x18);
        *(VU0Qword *)(&w[60]) = 0;
        *(VU0Qword *)(&w[64]) = 0;
        *(VU0Qword *)(&w[68]) = 0;
        *(VU0Qword *)(&w[72]) = 0;
        w += 76;
    } else {
        w[39] = VIF_UNPACK_V4_32(1, 0x1b);
        *(VU0Qword *)(&w[40]) = 0;
        w += 44;
    }
    w[0] = VIF_MSCAL(0x10);
    w[1] = VIF_FLUSHE;
    w[2] = VIF_BASE(0x99);
    w[3] = VIF_OFFSET(0x1b3);
}

typedef unsigned int MeshQ128 __attribute__((mode(TI)));
struct StripGifTagBits {
    u64 nloop : 15;
    u64 eop : 1;
    u64 pad16 : 16;
    u64 id : 14;
    u64 pre : 1;
    u64 prim : 11;
    u64 flg : 2;
    u64 nreg : 4;
    u64 regs0 : 4;
    u64 regs1 : 4;
    u64 regs2 : 4;
    u64 regs3 : 4;
    u64 regs4 : 4;
    u64 regs5 : 4;
    u64 regs6 : 4;
    u64 regs7 : 4;
    u64 regs8 : 4;
    u64 regs9 : 4;
    u64 regs10 : 4;
    u64 regs11 : 4;
    u64 regs12 : 4;
    u64 regs13 : 4;
    u64 regs14 : 4;
    u64 regs15 : 4;
};
union StripGifTag {
    MeshQ128 q;
    StripGifTagBits t;
};

/* 0x001c5b50 (1672 B) the vertex data of n parts (verts[i] vertices each)
   into item: per strip of 16 (each 14 on, the last taking the rest plus
   the overlaps) its GIF tag and the blocks of the vertex format, every
   vertex's places noted in its VertMap; per part the qwords it spans */
void PSXMesh_FillItem(PSXMesh *self, DmaRenderItem *item, s32 n, const s32 *verts,
                      MeshPart *mparts)
{
    u32 q[4];
    StripGifTag g;
    s32 i, b, v, k, first, count, nv;

    g.q = 0;
    g.t.eop = 1;
    g.t.pre = 1;
    g.t.prim = 0x6c;
    g.t.flg = 0;
    g.t.nreg = 3;
    g.t.regs0 = 2;
    g.t.regs1 = 1;
    g.t.regs2 = 4;
    for (i = 0; i < n; i++) {
        MeshPart *mp;

        mp = &mparts[i];
        count = verts[i];
        self->base.partVerts[i] = count;
        mp->vertCount = count;
        mp->blockCount = mp->vertCount / 16;
        mp->blockCount++;
        mp->blockVerts = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 591);
        mp->gifTag = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 592);
        mp->positions = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 593);
        mp->normals = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 594);
        mp->extras = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 595);
        mp->colors = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 596);
        mp->uvs = (s32 *)Mem_Alloc(mp->blockCount * 4, kFile, 597);
        mp->map = (VertMap *)__construct_new_array(
            Mem_Alloc(mp->vertCount * sizeof(VertMap) + 0x10, kFile, 599), (void *)VertMap_ctor,
            NULL, sizeof(VertMap), mp->vertCount);
        mp->size = 0;
        mp->start = item->used;
        for (b = 0; b < mp->blockCount; b++) {
            u8 fmt;

            if (b != mp->blockCount - 1) {
                nv = 16;
            } else {
                nv = mp->vertCount - b * 16;
                if (mp->blockCount > 1)
                    nv += (mp->blockCount - 1) * 2;
            }
            mp->blockVerts[b] = nv;
            first = b * 14;
            for (k = 0, v = first; v < first + nv; v++, k++) {
                VertMap *m;

                m = &mp->map[v];
                m->block[m->count] = b;
                m->offset[m->count] = k;
                m->count++;
            }
            DmaRenderItem_BeginBlock(item, 0, 0xc);
            mp->gifTag[b] = item->used;
            g.t.nloop = nv;
            DmaRenderItem_AddQword(item, (u64 *)&g);
            DmaRenderItem_EndBlock(item);
            if ((self->base.vertexFormat & MESH_VF_POSITION) ? 1 : 0) {
                DmaRenderItem_BeginBlock(item, -1, 0xc);
                mp->positions[b] = item->used;
                for (k = 0; k < nv; k++) {
                    q[3] = (k < 2) ? (u32)-14 : 14;         /* ADC: no kick for the first two */
                    DmaRenderItem_AddAD(item, (const u64 *)q);
                }
                DmaRenderItem_EndBlock(item);
            }
            if ((self->base.vertexFormat & MESH_VF_NORMAL) ? 1 : 0) {
                DmaRenderItem_BeginBlock(item, -1, 8);
                mp->normals[b] = item->used;
                for (k = 0; k < nv; k++)
                    DmaRenderItem_AddWords(item, q, 3);
                DmaRenderItem_EndBlock(item);
            }
            if ((self->base.vertexFormat & MESH_VF_EXTRA) ? 1 : 0) {
                DmaRenderItem_BeginBlock(item, -1, 8);
                mp->extras[b] = item->used;
                for (k = 0; k < count; k++)                 /* (the part's count, as the */
                    DmaRenderItem_AddWords(item, q, 3);     /*  original) */
                DmaRenderItem_EndBlock(item);
            }
            if ((self->base.vertexFormat & MESH_VF_UV) ? 1 : 0) {
                DmaRenderItem_BeginBlock(item, -1, 4);
                mp->uvs[b] = item->used;
                for (k = 0; k < nv; k++)
                    DmaRenderItem_AddWords(item, q, 2);
                DmaRenderItem_EndBlock(item);
            }
            if ((self->base.vertexFormat & MESH_VF_COLOR) ? 1 : 0) {
                DmaRenderItem_BeginBlock(item, -1, 0xc);
                mp->colors[b] = item->used;
                for (k = 0; k < nv; k++)
                    DmaRenderItem_AddWords(item, q, 4);
                DmaRenderItem_EndBlock(item);
            }
            DmaRenderItem_AddWord(item, VIF_MSCNT);
        }
        mp->end = item->used;
        mp->size = mp->end - mp->start;
    }
}

/* 0x001c61e0 (28 B) */
VertMap *VertMap_ctor(VertMap *self)
{
    self->count = 0;
    self->block[1] = 0;
    self->block[0] = 0;
    self->offset[1] = 0;
    self->offset[0] = 0;
    return self;
}

/* 0x001c6200 (644 B) vtable +0x94: the part drawn with count vertices
   (fewer than it was built with): each strip's NLOOP set again, 16 a
   strip (not 14, as the original) */
void PSXMesh_SetVertCount(PSXMesh *self, s32 part, s32 count)
{
    MeshPart *mp = &self->meshParts[part];
    static s32 s_unused = -1;                               /* 0x004990f8, guarded */
    GifTag tag;
    s32 b;
    u32 *dst;

    (void)s_unused;
    if (!(count < self->partMaxVerts[part]))
        return;
    if (mp->vertCount == count)
        return;
    self->base.partVerts[part] = count;
    mp->vertCount = count;
    tag.EOP = 1;
    tag.PRE = 1;
    tag.PRIM = 0x6c;
    tag.FLG = 0;
    tag.NREG = 3;
    tag.REGS0 = 2;
    tag.REGS1 = 1;
    tag.REGS2 = 4;
    for (b = 0; b < mp->blockCount; b++) {
        dst = (u32 *)self->item->data + mp->gifTag[b];
        if (count == 0) {
            mp->blockVerts[b] = 0;
            tag.NLOOP = 0;
        } else if (count - 16 > 0) {
            mp->blockVerts[b] = 16;
            tag.NLOOP = 16;
            count -= 16;
        } else {
            mp->blockVerts[b] = count;
            tag.NLOOP = count;
            count = 0;
        }
        memcpy(dst, &tag, 0x10);
    }
}

/* 0x001c6490 (120 B) vtable +0x98: only the first n parts drawn (the
   item's length cut after part n) */
void PSXMesh_SetPartCount(PSXMesh *self, s32 n)
{
    s32 end;

    if (!(n <= 0 || !(n < self->partMax))) {
        self->base.partCount = n;
    end = self->meshParts[self->base.partCount - 1].end;
    *(u16 *)self->item = (u16)((s32)(0.5f + (float)(end >> 2)) + 1);
    }   /* its tag's qwc */
}

/* 0x001c6510 (8 B) vtable +0x8c: nothing */
void PSXMesh_virtual_33(PSXMesh *self)
{
    (void)self;
}

/* 0x001c6520 (8 B) vtable +0x90: nothing */
void PSXMesh_virtual_34(PSXMesh *self)
{
    (void)self;
}

/* 0x001c6530 (148 B) vtable +0x9c: the constant colour (mode 2), kept as
   PS2 colour values (halved, the alpha quartered) for the packet */
void PSXMesh_SetMeshColor(PSXMesh *self, u32 argb)
{
    s32 c = (s32)argb;

    Mesh_SetColor(&self->base, argb);
    self->color.x = (float)(((c >> 16) & 0xff) >> 1);
    self->color.y = (float)(((c >> 8) & 0xff) >> 1);
    self->color.z = (float)((c & 0xff) >> 1);
    self->color.w = (float)(((c >> 24) & 0xff) >> 2);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425828 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00425840 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00425850 */
static const void *Mesh_typeinfo_bases[] = {                 /* 0x00425860 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Mesh_typeinfo[2] = { "Mesh", Mesh_typeinfo_bases };                /* 0x00425878 */
static const void *PSXMesh_typeinfo_bases[] = {              /* 0x00425880 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)Mesh_typeinfo, 0, 0, 0,
};
static const void *PSXMesh_typeinfo[2] = { "PSXMesh", PSXMesh_typeinfo_bases };             /* 0x004258a0 */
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
void *PSXMesh_vtable[] = {                    /* 0x00454fd0 */
    (void *)PSXMesh_typeinfo, 0, (void *)PSXMesh_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)PSXMesh_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)PSXMesh_Build, (void *)PSXMesh_SetPosition, (void *)PSXMesh_SetNormal, (void *)PSXMesh_SetExtra,
    (void *)PSXMesh_SetColor, (void *)PSXMesh_SetUV, (void *)PSXMesh_virtual_33, (void *)PSXMesh_virtual_34,
    (void *)PSXMesh_SetVertCount, (void *)PSXMesh_SetPartCount, (void *)PSXMesh_SetMeshColor,
};
