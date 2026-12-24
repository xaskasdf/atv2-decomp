/* Gridbase.cpp - curated reconstruction of TU "Gridbase.cpp"
 * (0x12b6d0-0x12cfaf, asserts at 0x41e610): the terrain cells' geometry
 * (see curated/gridbase.h) - GridNodeGeometryLOD for "TRN" terrains and
 * GridNodeGeometryPlain for "TR2" ones, read from the terrain file, each
 * table LZW-packed or not, with their accessors - plus a 2D segment
 * intersection, the vertex levels' error tables and the strip buffers'
 * start and overflow. fog.cpp ends before it; Griddraw.cpp follows at
 * 0x12cfb0.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/grid_node.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Mem_*, memset, Stream_Read, g_fileReader */
#include "curated/vu0.h"
#include "curated/v4.h"

/* Stand-in: the original TU had, before the functions below, one the linker
   dropped as unused, and which is not known. All that is left of it is that it
   made a runtime call with two integer arguments (a double or 64-bit
   operation): the compiler never clears its mask of runtime-call argument
   registers, so every later runtime call of the TU lists $a0 and $a1 and no
   temporary is put there. Unused: its own section, which the linker drops
   again. */
static double Stripped_RuntimeCall(double a, double b)
{
    return a * b;
}

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00463c70 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00463c80 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00463c90 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00463ca0 (not used) */

extern float powf(float x, float y);                                            /* 0x003694f0 */
extern void  Lzw_Decompress(u8 *dst, const u8 *src, s32 srcBytes);              /* 0x0013b840 */

static const char kFile[] = "Gridbase.cpp";

#define GEOMETRYBASE_VTABLE     (GridNodeGeometryBase_vtable)
#define GEOMETRYLOD_VTABLE      (GridNodeGeometryLOD_vtable)
#define GEOMETRYPLAIN_VTABLE    (GridNodeGeometryPlain_vtable)
#define STREAM(file)            ((void *)(u32)(file))
/* added to a vertex index for its height (rows of 17 vertices, of 20 heights) */
#define PLAIN_HEIGHT_SKIP(i)    ((i) / GRID_ROW * (GRID_PLAIN_ROW - GRID_ROW))

static s32 s_levelsBuilt;                       /* 0x00463cb0 */
u16   g_gridLevelError[0x100];                  /* 0x00463cc0 */
u8    g_gridErrorLevel[0x10000];                /* 0x00463ec0 */
static u8 *s_readBuf;                           /* 0x00473ec0 the packed tables read (the
                                                   cells' in turn) */

/* 0x0012b6d0 (184 B) where segments a + sa x ad and b + sb x bd cross
   (in x, z); 0 when parallel (sa then holding the 0 cross product, as the
   original) */
int Segment_Intersect2D(float ax, float az, float adx, float adz, float bx, float bz,
                        float bdx, float bdz, float *sa, float *sb)
{
    if (sa == NULL || sb == NULL)
        return 0;
    *sa = adz * bdx - bdz * adx;
    if (*sa == 0.0f)
        return 0;
    *sa = (bdx * (bz - az) + bdz * (ax - bx)) / *sa;
    if (bdx != 0.0f)
        *sb = (ax + adx * *sa - bx) / bdx;
    else
        *sb = (az + adz * *sa - bz) / bdz;
    return 1;
}

/* 0x0012b790 (324 B) the vertex levels' errors built once - level i's
   (i + 1)^(1 + (i / 255)^2) - 1, from 0 to 65535 - and each error's
   level */
void GridLevels_Build(void)
{
    s32 i, e;

    if (s_levelsBuilt == 0) {
        for (i = 0, e = 0; i < 0x100; i++) {
            g_gridLevelError[i] = (s32)powf(1.0 + i, 1.0 + (double)i * i / (255.0 * 255.0)) - 1;
            for (; e <= g_gridLevelError[i]; e++)
                g_gridErrorLevel[e] = i;
        }
        s_levelsBuilt = 1;
    }
}

/* 0x0012b8e0 (76 B) */
GridNodeGeometryBase *GridNodeGeometryBase_dtor(GridNodeGeometryBase *self, short flag)
{
    if (self != NULL) {
        self->vptr = GEOMETRYBASE_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ============================== GridNodeGeometryLOD ("TRN") */

/* 0x0012b930 (144 B) the read buffer freed with it */
GridNodeGeometryLOD *GridNodeGeometryLOD_dtor(GridNodeGeometryLOD *self, short flag)
{
    if (self != NULL) {
        self->vptr = GEOMETRYLOD_VTABLE;
        if (s_readBuf != NULL) {
            Mem_Free(s_readBuf, kFile, 67);
            s_readBuf = NULL;
        }
        if (self != NULL)
            self->vptr = GEOMETRYBASE_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* bytes of the file into dst: the packed and plain sizes, then the data,
   LZW-packed when smaller (bytes given as the packed data's bound)
   (inlined) */
static inline void Gridbase_ReadTable(s64 file, void *dst, s32 bytes, s32 &packed, s32 &size)
{
    Stream_Read(g_fileReader, file, &packed, 4, 1);
    Stream_Read(g_fileReader, file, &size, 4, 1);
    if (packed < size) {
        Stream_Read(g_fileReader, file, s_readBuf, 1, packed);
        Lzw_Decompress((u8 *)dst, s_readBuf, bytes);
    } else {
        Stream_Read(g_fileReader, file, dst, 1, size);
    }
}

/* 0x0012b9c0 (676 B) a "TRN" cell read: the levels' starts, the vertices
   by level, the vertices, then the base */
GridNodeGeometryLOD *GridNodeGeometryLOD_ctor(GridNodeGeometryLOD *volatile self, s64 file)
{
    GridCellVert *v;
    s32 packed, size;

    self->vptr = GEOMETRYBASE_VTABLE;
    self->vptr = GEOMETRYLOD_VTABLE;
    {
        GridNodeGeometryLOD *o = self;

        v = o->verts;
        do {
            v++;                                /* (the vertices' empty ctors) */
        } while (v < o->verts + GRID_VERTS);
    }
    if (s_readBuf == NULL)
        s_readBuf = (u8 *)Mem_AllocTemp(sizeof(self->verts), kFile, 83);
    Gridbase_ReadTable(file, self->levelStart, sizeof(self->levelStart), packed, size);
    Gridbase_ReadTable(file, self->order, sizeof(self->order), packed, size);
    Gridbase_ReadTable(file, self->verts, sizeof(self->verts), packed, size);
    Stream_Read(g_fileReader, file, &self->base, 4, 1);
    return self;
}

/* ============================== the accessors (as the binary orders them) */

/* 0x0012bc70 (48 B) */
void GridNodeGeometryPlain_SetMaterialAt(GridNodeGeometryPlain *self, s32 i, u8 m)
{
    self->verts[i].material = m & 0x7f;
}

/* 0x0012bca0 (16 B) */
u8 GridNodeGeometryLOD_MaterialAt(GridNodeGeometryLOD *self, s32 i)
{
    return self->verts[i].material;
}

/* 0x0012bcb0 (36 B) */
void GridNodeGeometryPlain_SetFlagAt(GridNodeGeometryPlain *self, s32 i, u8 f)
{
    self->verts[i].flag = f;
}

/* 0x0012bce0 (20 B) */
u8 GridNodeGeometryLOD_FlagAt(GridNodeGeometryLOD *self, s32 i)
{
    return self->verts[i].flag;
}

/* 0x0012bd00 (36 B) */
void GridNodeGeometryPlain_CopyNormalAt(GridNodeGeometryPlain *self, s32 i, const s8 *n)
{
    self->verts[i].normal[0] = n[0];
    self->verts[i].normal[1] = n[1];
    self->verts[i].normal[2] = n[2];
}

/* 0x0012bd30 (16 B) */
u8 *GridNodeGeometryLOD_NormalAt(GridNodeGeometryLOD *self, s32 i)
{
    return self->verts[i].normal;
}

/* 0x0012bd40 (64 B) */
void GridNodeGeometryPlain_SetHeightAt(GridNodeGeometryPlain *self, s32 i, u16 h)
{
    i += PLAIN_HEIGHT_SKIP(i);
    self->heights[i] = h;
}

/* 0x0012bd80 (16 B) */
u16 GridNodeGeometryLOD_HeightAt(GridNodeGeometryLOD *self, s32 i)
{
    return self->verts[i].height;
}

/* ============================== GridNodeGeometryPlain ("TR2") */

/* 0x0012bd90 (144 B) the read buffer freed with it */
GridNodeGeometryPlain *GridNodeGeometryPlain_dtor(GridNodeGeometryPlain *self, short flag)
{
    if (self != NULL) {
        self->vptr = GEOMETRYPLAIN_VTABLE;
        if (s_readBuf != NULL) {
            Mem_Free(s_readBuf, kFile, 160);
            s_readBuf = NULL;
        }
        if (self != NULL)
            self->vptr = GEOMETRYBASE_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* (the original unrolls both copy loops in full: its frame keeps the slots of the
   unrolled copies' addresses) */
#pragma opt_unroll_count 17
/* the height at from moved to to, both one place down */
#define PLAIN_MOVE_HEIGHT(g, o, to, from) (o) = (g); (o)->heights[(to)--] = (o)->heights[(from)--]

/* 0x0012be20 (1532 B) a "TR2" cell read: the base, the heights and the
   vertices; the heights' packet made around them (a REF tag, the UNPACK
   to VU1 at 0x19, an MSCNT and a FLUSH), their rows spread from 17 to 20
   in place */
GridNodeGeometryPlain *GridNodeGeometryPlain_ctor(GridNodeGeometryPlain *volatile self, s64 file)
{
    GridPlainVert *v;
    GridNodeGeometryPlain *o;
    s32 to, from;
    s32 packed, size;

    self->vptr = GEOMETRYBASE_VTABLE;
    self->vptr = GEOMETRYPLAIN_VTABLE;
    o = self;
    {
        v = o->verts;
        do {
            v++;                                /* (the vertices' empty ctors) */
        } while (v < o->verts + GRID_VERTS);
        Stream_Read(g_fileReader, file, &o->base, 4, 1);
    }
    if (s_readBuf == NULL)
        s_readBuf = (u8 *)Mem_AllocTemp(sizeof(self->verts), kFile, 185);
    Gridbase_ReadTable(file, self->heights, sizeof(self->heights), packed, size);
    Gridbase_ReadTable(file, self->verts, sizeof(self->verts), packed, size);
    self->qwc = 0x2d;
    self->field_492 = 0;
    self->id = 0x30;
    o = self;
    o->addr = o->head;
    self->vif[0] = 0;
    self->vif[1] = 0;
    self->head[0] = 0;
    self->head[1] = 0x6d558019;                 /* UNPACK V4-16, 0x55, to 0x19 (FLG) */
    self->head[1] |= 0x4000;                    /* (USN) */
    self->tail[1] = 0;
    self->tail[0] = 0;
    self->tail[2] = 0;
    self->tail[3] = 0x17000000;                 /* MSCNT */
    self->tail[4] = 0x11000000;                 /* FLUSH */
    self->tail[7] = 0;
    self->tail[6] = 0;
    self->tail[5] = 0;
    to = GRID_ROW * GRID_PLAIN_ROW - 1;
    from = GRID_VERTS - 1;
    do {
        self->heights[to--] = 0;
        self->heights[to--] = 0;
        self->heights[to--] = 0;
        /* the row's 17 heights, last first (written out in the original) */
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
        PLAIN_MOVE_HEIGHT(self, o, to, from);
    } while (to > 0);
    return self;
}
#pragma opt_unroll_count reset

/* 0x0012c420 (64 B) */
u16 GridNodeGeometryPlain_HeightAt(GridNodeGeometryPlain *self, s32 i)
{
    i += PLAIN_HEIGHT_SKIP(i);
    return self->heights[i];
}

/* 0x0012c460 (32 B) */
u16 GridNodeGeometryPlain_Height(GridNodeGeometryPlain *self, s32 x, s32 z)
{
    return self->heights[x + z * GRID_PLAIN_ROW];
}

/* 0x0012c480 (32 B) */
void GridNodeGeometryPlain_SetHeight(GridNodeGeometryPlain *self, s32 x, s32 z, u16 h)
{
    self->heights[x + z * GRID_PLAIN_ROW] = h;
}

/* 0x0012c4a0 (16 B) */
u8 *GridNodeGeometryPlain_NormalAt(GridNodeGeometryPlain *self, s32 i)
{
    return self->verts[i].normal;
}

/* 0x0012c4b0 (28 B) */
u8 *GridNodeGeometryPlain_Normal(GridNodeGeometryPlain *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].normal;
}

/* 0x0012c4d0 (284 B) the normal stored in bytes (x 127) */
void GridNodeGeometryPlain_SetNormalAt(GridNodeGeometryPlain *self, s32 i, const float *n)
{
    self->verts[i].normal[0] = (u8)(127.0f * n[0]);
    self->verts[i].normal[1] = (u8)(127.0f * n[1]);
    self->verts[i].normal[2] = (u8)(127.0f * n[2]);
}

/* 0x0012c5f0 (296 B) */
void GridNodeGeometryPlain_SetNormal(GridNodeGeometryPlain *self, s32 x, s32 z, const float *n)
{
    self->verts[GRID_IDX(x, z)].normal[0] = (u8)(127.0f * n[0]);
    self->verts[GRID_IDX(x, z)].normal[1] = (u8)(127.0f * n[1]);
    self->verts[GRID_IDX(x, z)].normal[2] = (u8)(127.0f * n[2]);
}

/* 0x0012c720 (20 B) */
u8 GridNodeGeometryPlain_FlagAt(GridNodeGeometryPlain *self, s32 i)
{
    return self->verts[i].flag;
}

/* 0x0012c740 (32 B) */
u8 GridNodeGeometryPlain_Flag(GridNodeGeometryPlain *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].flag;
}

/* 0x0012c760 (48 B) */
void GridNodeGeometryPlain_SetFlag(GridNodeGeometryPlain *self, s32 x, s32 z, u8 f)
{
    self->verts[GRID_IDX(x, z)].flag = f;
}

/* 0x0012c790 (24 B) */
u8 GridNodeGeometryPlain_MaterialAt(GridNodeGeometryPlain *self, s32 i)
{
    return self->verts[i].material;
}

/* 0x0012c7b0 (36 B) */
u8 GridNodeGeometryPlain_Material(GridNodeGeometryPlain *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].material;
}

/* 0x0012c7e0 (60 B) */
void GridNodeGeometryPlain_SetMaterial(GridNodeGeometryPlain *self, s32 x, s32 z, u8 m)
{
    self->verts[GRID_IDX(x, z)].material = m & 0x7f;
}

/* 0x0012c820 (28 B) */
u16 GridNodeGeometryLOD_Height(GridNodeGeometryLOD *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].height;
}

/* 0x0012c840 (16 B) */
void GridNodeGeometryLOD_SetHeightAt(GridNodeGeometryLOD *self, s32 i, u16 h)
{
    self->verts[i].height = h;
}

/* 0x0012c850 (28 B) */
void GridNodeGeometryLOD_SetHeight(GridNodeGeometryLOD *self, s32 x, s32 z, u16 h)
{
    self->verts[GRID_IDX(x, z)].height = h;
}

/* 0x0012c870 (28 B) */
u8 *GridNodeGeometryLOD_Normal(GridNodeGeometryLOD *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].normal;
}

/* 0x0012c890 (36 B) */
void GridNodeGeometryLOD_CopyNormalAt(GridNodeGeometryLOD *self, s32 i, const s8 *n)
{
    self->verts[i].normal[0] = n[0];
    self->verts[i].normal[1] = n[1];
    self->verts[i].normal[2] = n[2];
}

/* 0x0012c8c0 (284 B) */
void GridNodeGeometryLOD_SetNormalAt(GridNodeGeometryLOD *self, s32 i, const float *n)
{
    self->verts[i].normal[0] = (u8)(127.0f * n[0]);
    self->verts[i].normal[1] = (u8)(127.0f * n[1]);
    self->verts[i].normal[2] = (u8)(127.0f * n[2]);
}

/* 0x0012c9e0 (296 B) */
void GridNodeGeometryLOD_SetNormal(GridNodeGeometryLOD *self, s32 x, s32 z, const float *n)
{
    self->verts[GRID_IDX(x, z)].normal[0] = (u8)(127.0f * n[0]);
    self->verts[GRID_IDX(x, z)].normal[1] = (u8)(127.0f * n[1]);
    self->verts[GRID_IDX(x, z)].normal[2] = (u8)(127.0f * n[2]);
}

/* 0x0012cb10 (32 B) */
u8 GridNodeGeometryLOD_Flag(GridNodeGeometryLOD *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].flag;
}

/* 0x0012cb30 (36 B) */
void GridNodeGeometryLOD_SetFlagAt(GridNodeGeometryLOD *self, s32 i, u8 f)
{
    self->verts[i].flag = f;
}

/* 0x0012cb60 (48 B) */
void GridNodeGeometryLOD_SetFlag(GridNodeGeometryLOD *self, s32 x, s32 z, u8 f)
{
    self->verts[GRID_IDX(x, z)].flag = f;
}

/* 0x0012cb90 (28 B) */
u8 GridNodeGeometryLOD_Material(GridNodeGeometryLOD *self, s32 x, s32 z)
{
    return self->verts[GRID_IDX(x, z)].material;
}

/* 0x0012cbb0 (16 B) */
void GridNodeGeometryLOD_SetMaterialAt(GridNodeGeometryLOD *self, s32 i, u8 m)
{
    self->verts[i].material = m;
}

/* 0x0012cbc0 (28 B) */
void GridNodeGeometryLOD_SetMaterial(GridNodeGeometryLOD *self, s32 x, s32 z, u8 m)
{
    self->verts[GRID_IDX(x, z)].material = m;
}

/* ============================== the strip buffers */

/* 0x0012cbe0 (244 B) a buffer started for owner: its counts emptied, the
   next frame (the stamps and places cleared when it wraps), the vertices
   cleared without an owner */
void StripBuf_Begin(StripBuf *self, struct GridNode *owner, s32 unusedA, s32 unusedB)
{
    s32 i;

    self->owner = owner;
    self->nverts = 0;
    self->nidx = 0;
    if (++self->frame == 0) {
        for (i = 0; i < GRID_VERTS; i++) {
            self->stamp[i] = 0;
            self->vidx[i] = 0;
        }
        self->frame++;
    }
    if (self->owner == NULL)
        memset(self->verts, 0, sizeof(self->verts));
}

/* 0x0012cce0 (712 B) a buffer full at vertex v: the strip carried on in
   the second buffer, from the first one's last two vertices, and the
   second made current (from either, as the original) */
void StripBuf_Carry(s32 v)
{
    StripBuf *a = g_stripBufA;
    s32 i0 = a->idx[a->nidx - 2];
    s32 i1 = a->idx[a->nidx - 1];

    StripBuf_Add(g_stripBufB, a->verts[i0].z, a->verts[i0].x);
    StripBuf_Add(g_stripBufB, g_stripBufA->verts[i1].z, g_stripBufA->verts[i1].x);
    StripBuf_Emit(g_stripBufB, v);
    g_stripCur = g_stripBufB;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *GridNodeGeometryBase_typeinfo[2] = { "GridNodeGeometryBase", 0 }; /* 0x0041e658 */
static const void *GridNodeGeometryPlain_typeinfo_bases[] = { /* 0x0041e660 */
    (void *)GridNodeGeometryBase_typeinfo, 0, 0, 0,
};
static const void *GridNodeGeometryPlain_typeinfo[2] = { "GridNodeGeometryPlain", GridNodeGeometryPlain_typeinfo_bases }; /* 0x0041e670 */
static const void *GridNodeGeometryLOD_typeinfo_bases[] = {  /* 0x0041e698 */
    (void *)GridNodeGeometryBase_typeinfo, 0, 0, 0,
};
static const void *GridNodeGeometryLOD_typeinfo[2] = { "GridNodeGeometryLOD", GridNodeGeometryLOD_typeinfo_bases }; /* 0x0041e6a8 */
void *GridNodeGeometryPlain_vtable[] = {      /* 0x004521a0 */
    (void *)GridNodeGeometryPlain_typeinfo, 0, (void *)GridNodeGeometryPlain_dtor,
    (void *)GridNodeGeometryPlain_Height, (void *)GridNodeGeometryPlain_HeightAt,
    (void *)GridNodeGeometryPlain_SetHeight, (void *)GridNodeGeometryPlain_SetHeightAt,
    (void *)GridNodeGeometryPlain_Normal, (void *)GridNodeGeometryPlain_NormalAt,
    (void *)GridNodeGeometryPlain_SetNormal, (void *)GridNodeGeometryPlain_SetNormalAt,
    (void *)GridNodeGeometryPlain_CopyNormalAt, (void *)GridNodeGeometryPlain_Flag,
    (void *)GridNodeGeometryPlain_FlagAt, (void *)GridNodeGeometryPlain_SetFlagAt,
    (void *)GridNodeGeometryPlain_SetFlag, (void *)GridNodeGeometryPlain_Material,
    (void *)GridNodeGeometryPlain_SetMaterial, (void *)GridNodeGeometryPlain_MaterialAt,
    (void *)GridNodeGeometryPlain_SetMaterialAt,
};
void *GridNodeGeometryLOD_vtable[] = {        /* 0x004521f0 */
    (void *)GridNodeGeometryLOD_typeinfo, 0, (void *)GridNodeGeometryLOD_dtor,
    (void *)GridNodeGeometryLOD_Height, (void *)GridNodeGeometryLOD_HeightAt,
    (void *)GridNodeGeometryLOD_SetHeight, (void *)GridNodeGeometryLOD_SetHeightAt,
    (void *)GridNodeGeometryLOD_Normal, (void *)GridNodeGeometryLOD_NormalAt,
    (void *)GridNodeGeometryLOD_SetNormal, (void *)GridNodeGeometryLOD_SetNormalAt,
    (void *)GridNodeGeometryLOD_CopyNormalAt, (void *)GridNodeGeometryLOD_Flag,
    (void *)GridNodeGeometryLOD_FlagAt, (void *)GridNodeGeometryLOD_SetFlagAt,
    (void *)GridNodeGeometryLOD_SetFlag, (void *)GridNodeGeometryLOD_Material,
    (void *)GridNodeGeometryLOD_SetMaterial, (void *)GridNodeGeometryLOD_MaterialAt,
    (void *)GridNodeGeometryLOD_SetMaterialAt,
};
void *GridNodeGeometryBase_vtable[] = {       /* 0x00452240 */
    (void *)GridNodeGeometryBase_typeinfo, 0, (void *)GridNodeGeometryBase_dtor,
};
