/* Griddraw.cpp - curated reconstruction of TU "Griddraw.cpp"
 * (0x12cfb0-0x13211f, asserts at 0x41e6b0): the terrain grid tree's
 * nodes as built from the terrain file and drawn - DrawableGridNode
 * (every node of Terrain.tree; see curated/grid_node.h). Gridbase.cpp
 * (the cells) ends before it; the GridNode TU (GridNode.cpp) follows at
 * 0x132120.
 *
 * In address order: the vertex dependence table; construction from the
 * file (the children read recursively), the patches and the dtor; the
 * "TRN" patches' strips - rebuilt where changed (the cells' vertices
 * brought to the scratchpad by DMA), one strip per patch round its four
 * quarters, packed for VU1 into packets kept in the AgeManager; drawing
 * ("TRN" patches from their packets, "TR2" ones through the plain or the
 * clipping microprograms) and the textures; and the distances that pick a
 * patch's levels, with the vertex test of the refinement.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#define CURATED_STRIPBUF_CLASS                 /* StripBuf's ctor / dtor (curated/gridbase.h) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/grid_node.h"
#include "curated/v4.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Mem_*, memcpy, Stream_Read, g_fileReader */
#include "curated/age_manager.h"        /* AgeManager_Remove */
#include "curated/texture_cache.h"      /* g_textureCache */

/* VU1 microprograms this file sends (named as MicroProgramStringTable names
   them; the original relocates their addresses) */
extern u32 ScissorCoreCode[];
extern u32 TerrainScisPreambleCode[];
extern u32 TerrainScissorCode[];
extern u32 TerrainRendererClipCode[];
extern u32 TerrainRendererHalfResCode[];

extern int   File_Seek(void *reader, s64 file, s64 offset, s32 whence);         /* 0x00180410 */
extern void *Mem_Calloc(u32 count, u32 size, const char *file, int line);       /* 0x00103d80 */
extern GridNode *GridNode_dtor(GridNode *self, short flag);                     /* 0x00133d20 */
extern float sqrtf(float x);                                                    /* (sqrt.s) */
extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *self);                           /* 0x00159e80 */
extern void  FlushCache(int mode);                                              /* 0x0035a420 */
extern int   Culler_TestBox(void *self, const void *planes, const Vec4 *center, const Vec4 *half,
                            s32 *partial);                                      /* 0x0016f030 */
extern void *g_culler;                          /* 0x00404dd8 */
void  GridNode_DrawPatch(GridNode *self, u64 *tex, u64 *detail, s32 unused);
void  GridNode_FillClipPacket(GridNode *self, u8 *pkt, const u64 *tex);
void  GridNode_DrawClipped(GridNode *self, s32 first, u64 *tex, u64 *detail);
void  GridNode_DrawUnclipped(GridNode *self, s32 first, u64 *tex, u64 *detail);
extern DmaChan *sceDmaGetChan(int ch);                                          /* 0x0034fad8 */
extern int   sceDmaSync(DmaChan *d, int mode, int timeout);                     /* 0x003500a8 */
int   GridNode_BuildStrips(GridNode *self);
void  GridNode_RebuildChanged(GridNode *self);
int   GridNode_Rebuild(GridNode *self);
int   GridNode_FreePatchData(GridNode *self);
int   GridNode_EmitPatch(GridNode *self);
s32   GridNode_PackVerts(u8 **cur, const StripVert *v, s32 n);
s32   GridNode_PackStrip(u8 **cur, const u16 *idx, s32 n);
int   GridNode_AllocPackets(GridNode *self);
void  GridNode_FillPackets(GridNode *self);
void  GridNode_AgePatch(GridNode *self);
extern u8   *g_sprBuf0;                         /* 0x00404800 a cell's vertices in the scratchpad */
extern u8   *g_sprBuf1;                         /* 0x00478278 the other */
extern s32   g_gridDrawClipped;                 /* 0x004047d8 */
extern s32   g_gridDrawUnclipped;               /* 0x004047e0 */

static const char kFile[] = "Griddraw.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_gridDrawClipped = 1;                          /* 0x004047d8 */
s32 g_gridDrawUnclipped = 1;                        /* 0x004047e0 */
s32 g_terrainTexBits = 9;                           /* 0x004047e8 */
u8 * g_sprBuf0 = (u8 *)0x70002330;                  /* 0x00404800 */

#define GRIDNODE_VTABLE         (GridNode_vtable)
#define DRAWABLEGRIDNODE_VTABLE (DrawableGridNode_vtable)
#define STREAM(file)            ((void *)(u32)(file))
#define VERT_STAMP(t, v)        (((s32 *)((u8 *)(t) + 0xdc))[v])

GridVertex g_gridVertex[GRID_VERTS];            /* 0x004782a0 */
s32   g_gridPatchBytes;                         /* 0x00489158 the patches' packets' */
static s32 s_patchBytesPeak;                    /* 0x00489150 */
static u32 g_gridVertexPack[GRID_VERTS];        /* 0x00474ed0 */
extern u16 *g_gridError;                        /* 0x00478288 a vertex level's error (below) */
static s32 g_gridTablesBuilt;                   /* 0x00475f08 */

DrawableGridNode *DrawableGridNode_Init(DrawableGridNode *self, s64 file, s32 loadChildren,
                                        GridNode *parent, s32 levels, s32 shift, s32 cellX,
                                        s32 cellZ, s32 index, Vec4 *bmin, Vec4 *bmax);
void  GridNode_MakePatch(GridNode *self);

/* ============================== the vertex dependence table */

/* 0x0012cfb0 (212 B) vertex (x, z) of a level d apart (k: the rows
   apart, 0 on an edge row): the two it depends on, by the diamond's
   orientation */
void GridVertex_Set(s32 x, s32 z, s32 d, s32 k, s32 maskX, s32 maskZ, GridVertex *r)
{
    if (k == 0) {
        if (z & d) {
            r->ax = x - d;
            r->az = z;
            r->abit = 4;
            r->bx = x + d;
            r->bz = z;
            r->bbit = 1;
        } else {
            r->ax = x;
            r->az = z - d;
            r->abit = 8;
            r->bx = x;
            r->bz = z + d;
            r->bbit = 2;
        }
    } else {
        if ((maskZ & (z - k)) == (maskX & (x - d))) {
            r->ax = x + d;
            r->az = z - k;
            r->abit = 4;
            r->bx = x - d;
            r->bz = z + k;
            r->bbit = 2;
        } else {
            r->ax = x - d;
            r->az = z - k;
            r->abit = 8;
            r->bx = x + d;
            r->bz = z + k;
            r->bbit = 1;
        }
    }
}

/* 0x0012d090 (288 B) the vertices of a level: rows from z0 stepZ apart,
   columns from start step apart (the odd rows of an edge level from 0) */
void GridVertex_SetRows(s32 start, s32 z0, s32 step, s32 stepZ)
{
    s32 z, x, odd = 0;

    z = z0;
    if (z0 < 17) {
        do {
            if (z0 == 0) {
                if (odd & 1)
                    x = 0;
                else
                    x = start;
            } else
                x = start;
            for (; x <= 16; x += step)
                GridVertex_Set(x, z, start, z0, step, stepZ, &g_gridVertex[x + (z + z * 16)]);
            z += stepZ;
            odd++;
        } while (z <= 16);
    }
}

/* 0x0012d1b0 (408 B) g_gridVertex built level by level, then each
   vertex's own place */
void GridVertex_BuildTable(void)
{
    s32 z, x, first, step, h, sz, n;

    first = 0;
    h = 1;
    step = 2;
    sz = h;
    do {
        GridVertex_SetRows(h, first, step, sz);
        sz <<= 1;
        first = h;
        GridVertex_SetRows(h, first, step, sz);
        h <<= 1;
        step <<= 1;
        first = 0;
    } while (h < 16);
    /* (h: the row times 16; step: the row's first index) */
    for (z = 0, h = 0; z <= 16; z++, h += 16) {
        for (x = 0, step = z + h; x <= 16; x++) {
            n = x + step;
            g_gridVertex[n].x = x;
            g_gridVertex[n].z = z;
        }
    }
}

/* ============================== construction */

/* 0x0012d350 (640 B) (built without optimization) a node read from the
   file at its current place (see Init); the shared tables built by the
   first */
DrawableGridNode *DrawableGridNode_ctor(DrawableGridNode *volatile self, s64 file, s32 loadChildren,
                                        GridNode *parent, Terrain *terrain, s32 levels,
                                        s32 shift, s32 cellX, s32 cellZ, s32 index, Vec4 *bmin,
                                        Vec4 *bmax)
{
    s32 i, c, r;

    self->base.vptr = GRIDNODE_VTABLE;
    self->base.vptr = DRAWABLEGRIDNODE_VTABLE;
    VU0_SET_DEFAULT(&self->base.center);   /* (vf0) */
    VU0_SET_DEFAULT(&self->base.half);
    self->base.terrain = terrain;
    if (g_gridTablesBuilt == 0) {
        GridLevels_Build();
        GridVertex_BuildTable();
        for (i = 0; i < GRID_VERTS; i++)
            VERT_STAMP(self->base.terrain, i) = 0;
        for (i = 0; i < GRID_VERTS; i++) {
            c = i % 17;
            r = i / 17;
            {
                s32 patch = c / 4 + r * 5;
                s32 inPatch = c % 4;

                g_gridVertexPack[i] = inPatch | (r << 8 | (c << 24 | patch << 16));
            }
        }
        g_gridTablesBuilt = 1;
    }
    self->base.children = NULL;
    self->base.childOffsets = NULL;
    self->base.parent = parent;
    self->base.cell = NULL;
    self->base.level = 0;
    self->base.patch = NULL;
    self->base.lod = NULL;
    self->base.shadowed = 0;
    {
        DrawableGridNode *s_ = self;

        s_->gif[0] = 0x11000000;
        s_->gif[1] = 0x03000000;
        s_->gif[2] = 0x02000000;
        s_->gif[3] = 0x6c048015;
    }
    self->field_90 = 6;
    self->field_92 = 0;
    self->field_93 = 0x30;
    {
        DrawableGridNode *s_ = self;

        s_->packet = s_->gif;
    }
    self->field_98 = 0;
    self->field_9c = 0;
    DrawableGridNode_Init(self, file, loadChildren, parent, levels, shift, cellX, cellZ, index,
                          bmin, bmax);
    return self;
}

/* 0x0012d5d0 (256 B) a "TRN" node's vertex states (the extension with a
   texture index) */
void GridNode_MakePatch(GridNode *self)
{
    GridPatch *p;

    if (self->lod->texIndex != NULL)
        {
        self->patch = (GridPatch *)Mem_Calloc(1, 0x224, kFile, 0x2a2);
        self->patch->ext = (u8 *)self->patch + 0x164;
    }
    else
        {
        self->patch = (GridPatch *)Mem_Calloc(1, 0x164, kFile, 0x2a7);
        self->patch->ext = NULL;
    }
    p = self->patch;
    BIT_OF(p->flags, 0, 1) = 1;
    self->patch->invScale = 1.0f / (self->heightScale * self->blend);
    if (self->patch->invScale < 0.0f)
        self->patch->invScale = -self->patch->invScale;
    self->patch->nextLevel = 0;
    self->patch->level = 0;
    self->patch->hiLevel = 0xffff;
    self->patch->loLevel = 0xffff;
}

/* a file texture index: 0xfffe none (-1), else halved (inlined) */
#define GridIndex_Decode(x)                                                             do {                                                                                    (x) &= 0xfffe;                                                                      if ((x) == 0xfffe)                                                                      (x) = -1;                                                                       else                                                                                    (x) = (s32)(x) >> 1;                                                        } while (0)

/* the half extents below 0.1 in every axis (inlined); the limits are a vector */
static inline s32 GridNode_Small(const Vec4 *v)
{
    Vec4 e;

    e.x = e.y = e.z = 0.1f;
    return v->x < e.x && v->y < e.y && v->z < e.z;
}

/* 0x0012d6d0 (1812 B) the node's record read: blend, height scale and
   range, the cell, the texture indices (a GridLod with a table when any is
   set), its box; the children, each from its offset, when loadChildren.
   bmin and bmax grow over the cells and heights. */
DrawableGridNode *DrawableGridNode_Init(DrawableGridNode *self, s64 file, s32 loadChildren,
                                        GridNode *parent, s32 levels, s32 shift, s32 cellX,
                                        s32 cellZ, s32 index, Vec4 *bmin, Vec4 *bmax)
{
    GridNode *n = &self->base;
    void *mem;
    volatile u32 v;
    u32 tex[16];
    u8 skip[4];
    float x0, z0, x1, z1;
    s32 i, any;
    s32 i_2;

    Stream_Read(g_fileReader, file, &n->blend, 4, 1);
    Stream_Read(g_fileReader, file, &n->heightScale, 4, 1);
    Stream_Read(g_fileReader, file, &n->minZ, 4, 1);
    Stream_Read(g_fileReader, file, &n->maxZ, 4, 1);
    Stream_Read(g_fileReader, file, &n->field_1c, 2, 1);
    n->levels = (u8)levels;
    n->shift = (u8)shift;
    n->cellX = (u16)cellX;
    n->cellZ = (u16)cellZ;
    n->index = (u8)index;
    if (bmin != NULL && bmax != NULL) {
        if ((float)cellX < bmin->x)
            bmin->x = (float)cellX;
        if ((float)cellZ < bmin->z)
            bmin->z = (float)cellZ;
        if ((float)cellX > bmax->x)
            bmax->x = (float)cellX;
        if ((float)cellZ > bmax->z)
            bmax->z = (float)cellZ;
        if (n->minZ < bmin->y)
            bmin->y = n->minZ;
        if (n->maxZ > bmax->y)
            bmax->y = n->maxZ;
    }
    Stream_Read(g_fileReader, file, &n->cellIndex, 2, 1);
    n->cell = (GridCellData *)n->terrain->cells[n->cellIndex];
    Stream_Read(g_fileReader, file, (void *)&v, 4, 1);
    Stream_Read(g_fileReader, file, tex, 4, 16);
    v &= 0xfffe;
    {
        s32 t = v;

        if (t == 0xfffe)
            v = -1;
        else
            v = t >> 1;
    }
    for (i = 0; i < 16; i++)
        GridIndex_Decode(tex[i]);
    any = 0;
    for (i = 0; i < 16; i++) {
        if (tex[i] != (u32)-1) {
            any = 1;
            break;
        }
    }
    if (any) {
        n->lod = (GridLod *)Mem_Calloc(1, 0x90, kFile, 0x324);
        n->lod->texIndex = (s32 *)((u8 *)n->lod + 0x10);
        for (i = 0; i < 16; i++)
            memcpy(&n->lod->texIndex[2 * i], &tex[i], 4);
    } else {
        n->lod = (GridLod *)Mem_Calloc(1, 0x10, kFile, 0x32c);
        n->lod->texIndex = NULL;
    }
    memcpy(&n->lod->field_4, (const void *)&v, 4);
    Stream_Read(g_fileReader, file, skip, 4, 1);
    Stream_Read(g_fileReader, file, &n->field_27, 1, 1);
    Stream_Read(g_fileReader, file, &n->childOffset, 4, 1);
    x0 = n->terrain->scale * (float)(s32)((u32)n->cellX << n->shift);
    z0 = n->terrain->scale * (float)(s32)((u32)n->cellZ << n->shift);
    x1 = x0 + n->terrain->scale * (float)(0x10 << n->shift);
    z1 = z0 + n->terrain->scale * (float)(0x10 << n->shift);
    n->center.x = (x0 + x1) / 2.0f;
    n->center.y = (n->terrain->scale * (n->minZ + n->maxZ)) / 2.0f;
    n->center.z = (z0 + z1) / 2.0f;
    n->half.x = n->center.x - x0;
    n->half.y = n->center.y - n->minZ * n->terrain->scale;
    if ((u8)GridNode_Small(&n->half)) {         /* (z tested before it is set, as the original) */
        n->half.x = 0.1f;
        n->half.y = 0.1f;
        n->half.z = 0.1f;
        n->half.w = 1.0f;
    }
    n->half.z = n->center.z - z0;
    if (n->terrain->format == 0)
        GridNode_MakePatch(n);
    else
        n->patch = NULL;
    if (parent != NULL)
        n->terrain = parent->terrain;
    if (loadChildren && n->childOffset != 0) {
        n->childOffsets = (s32 *)Mem_Alloc(0x400, kFile, 0x35f);
        n->children = (GridNode **)Mem_Alloc(0x400, kFile, 0x360);
        File_Seek(g_fileReader, file, n->childOffset, 0);
        Stream_Read(g_fileReader, file, n->childOffsets, 0x400, 1);
        for (i_2 = 0; i_2 < GRID_SIDE * GRID_SIDE; i_2++) {
            if (n->childOffsets[i_2] != 0) {
                File_Seek(g_fileReader, file, n->childOffsets[i_2], 0);
                mem = Mem_New(0x100, kFile, 0x36b);
                if (mem != NULL)
                    mem = (__typeof__(mem))&DrawableGridNode_ctor((DrawableGridNode *)mem, file, loadChildren, n, n->terrain, n->levels - 1, n->shift - 4, (n->cellX + i_2 % 16) << 4, (n->cellZ + i_2 / 16) << 4, i_2, bmin, bmax)->base;
                n->children[i_2] = (__typeof__(n->children[i_2]))mem;
            } else {
                n->children[i_2] = NULL;
            }
        }
    }
    return self;
}

/* 0x0012ddf0 (148 B) vtable slot 0 */
DrawableGridNode *DrawableGridNode_dtor(DrawableGridNode *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = DRAWABLEGRIDNODE_VTABLE;
        if (self->base.lod != NULL)
            Mem_Free(self->base.lod, kFile, 0x37a);
        if (self->base.patch != NULL)
            Mem_Free(self->base.patch, kFile, 0x37d);
        GridNode_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0012de90 (236 B) the patch's buffers freed, its levels reset */
int GridNode_FreePatchData(GridNode *self)
{
    GridPatch *p = self->patch;

    if (p->bufA != NULL) {
        g_gridPatchBytes -= p->sizeA;
        Mem_Free(p->bufA, kFile, 0x38d);
        p->bufA = NULL;
    }
    if (p->bufB != NULL) {
        g_gridPatchBytes -= p->sizeB;
        Mem_Free(p->bufB, kFile, 0x392);
        p->bufB = NULL;
    }
    p->nverts = 0;
    p->sizeA = 0;
    p->sizeB = 0;
    p->age.size = 0;
    p->nextLevel = 0;
    p->level = 0;
    p->hiLevel = 0xffff;
    p->loLevel = 0xffff;
    p->triangles = 0;
    BIT_OF(p->flags, 0, 1) = 1;
    BIT_OF(p->flags, 0, 0) = 0;
    return 1;
}

/* 0x0012df80 (432 B) Terrain.cpp's TerrainTree_Free: the patch's buffers
   freed (the children's too with recurse) and its age entry dropped */
void GridNode_Free(GridNode *self, s32 recurse)
{
    s32 i;

    if (self->patch != NULL) {
        self->patch->triangles = 0;
        BIT_OF(self->patch->flags, 0, 1) = 1;
        BIT_OF(self->patch->flags, 0, 0) = 0;
        if (recurse && self->children != NULL) {
            for (i = 0; i < GRID_SIDE * GRID_SIDE; i++) {
                if (self->children[i] != NULL)
                    GridNode_Free(self->children[i], recurse);
            }
        }
        if (self->patch->bufA != NULL) {
            g_gridPatchBytes -= self->patch->sizeA;
            Mem_Free(self->patch->bufA, kFile, 0x3c2);
            self->patch->bufA = NULL;
        }
        if (self->patch->bufB != NULL) {
            g_gridPatchBytes -= self->patch->sizeB;
            Mem_Free(self->patch->bufB, kFile, 0x3c7);
            self->patch->bufB = NULL;
        }
        self->patch->nverts = 0;
        self->patch->sizeA = 0;
        self->patch->sizeB = 0;
        self->patch->nextLevel = 0;
        self->patch->level = 0;
        self->patch->hiLevel = 0xffff;
        self->patch->loLevel = 0xffff;
        if (self->patch->age.size != 0) {
            AgeManager_Remove(self->terrain->ageManager, &self->patch->age);
            self->patch->age.size = 0;
        }
    }
}

/* ============================== the strips' rebuild ("TRN" files) */

#define DMA_CHAN_TOSPR          9
#define DMACH_MADR(c)           (*(u32 *)((u8 *)(c) + 0x10))
#define DMACH_QWC(c)            (*(u32 *)((u8 *)(c) + 0x20))
#define DMACH_SADR(c)           (*(u32 *)((u8 *)(c) + 0x80))
#define DMACH_CHCR_B1(c)        (*((u8 *)(c) + 1))  /* bit 0: STR */

static DmaChan *s_toSpr;                        /* 0x0047a6c8 */
extern GridPatch *g_gridCurPatch;               /* 0x00478280 the patch being rebuilt (below) */
u8   *g_gridSprSrc;                             /* 0x00478290 its vertices in the scratchpad */
StripBuf *g_stripCur;                           /* 0x00478298 */

/* 0x0012e130 (204 B) the node's cell vertices (0x91 qwords) sent to
   scratchpad buffer buf by DMA */
void GridNode_KickToSpr(GridNode *self, s32 buf)
{
    if (s_toSpr == NULL)
        s_toSpr = sceDmaGetChan(DMA_CHAN_TOSPR);
    DMACH_MADR(s_toSpr) = (u32)((u8 *)self->cell + 0x10);
    if (buf == 0)
        DMACH_SADR(s_toSpr) = (u32)g_sprBuf0 & 0x0fffffff;
    else
        DMACH_SADR(s_toSpr) = (u32)g_sprBuf1 & 0x0fffffff;
    DMACH_QWC(s_toSpr) = 0x91;
    BIT_OF(DMACH_CHCR_B1(s_toSpr), 0, 0) = 1;
}

/* 0x0012e200 (452 B) the changed patches among the queued ones rebuilt,
   each one's vertices brought in to the scratchpad by DMA while the one
   before is rebuilt (two buffers in turn) */
void GridNode_RebuildChanged(GridNode *self)
{
    s32 i;
    GridNode **list;
    s32 buf;
    GridNode *prev;

    if (self->terrain->format != 0)
        return;
    buf = 0;
    prev = NULL;
    for (i = 0; i < self->terrain->field_c50; i++) {
        prev = ((GridNode **)self->terrain->scratch)[i];
        if (BIT_OF(prev->patch->flags, 0, 1)) {
            GridNode_KickToSpr(prev, 0);
            i++;
            break;
        }
    }
    for (; i < self->terrain->field_c50; i++) {
        GridNode *n;

        n = ((GridNode **)self->terrain->scratch)[i];
        if (!BIT_OF(n->patch->flags, 0, 1))
            continue;
        sceDmaSync(s_toSpr, 0, 0);
        if (buf == 0)
            g_gridSprSrc = g_sprBuf0;
        else
            g_gridSprSrc = g_sprBuf1;
        buf = 1 - buf;
        GridNode_KickToSpr(n, buf);
        g_gridCurPatch = prev->patch;
        GridNode_Rebuild(prev);
        prev = n;
    }
    if (prev != NULL) {
        sceDmaSync(s_toSpr, 0, 0);
        if (buf == 0)
            g_gridSprSrc = g_sprBuf0;
        else
            g_gridSprSrc = g_sprBuf1;
        g_gridCurPatch = prev->patch;
        GridNode_Rebuild(prev);
    }
}

/* 0x0012e3d0 (96 B) a changed patch's strips rebuilt */
int GridNode_Rebuild(GridNode *self)
{
    if (BIT_OF(self->patch->flags, 0, 1)) {
        GridNode_BuildStrips(self);
        BIT_OF(self->patch->flags, 0, 1) = 0;
    }
    return 1;
}

/* ============================== the strips and their packets ("TRN" files) */

#define GV(x, z)                ((x) + (z) * GRID_ROW)  /* a cell vertex */
#define STRIP_LEVELS            7       /* a quarter's halvings below it */

static s32 s_strip[0x400];                      /* 0x00473ed0 the strip being built (its
                                                   vertices, its parity after them) */

/* a word or a halfword written at the cursor (inlined) */
static inline void Put32(u8 **cur, u32 v)
{
    *(*(u32 **)cur)++ = v;
}

static inline void Put16(u8 **cur, u16 v)
{
    *(*(u16 **)cur)++ = v;
}

/* the strip (its last two vertices before p, its parity at p) taken on to
   vertex v of parity par: nothing when v is one of the last two, the one
   before them repeated first when the parity has not changed (a turn); p
   moved on (inlined) */
static inline s32 *GridNode_StripAppend(s32 *p, s32 v, s32 par)
{
    s32 prev = p[-2];
    s32 last = p[-1];
    s32 cur = *p;

    if (v != prev && v != last) {
        if (par == cur) {
            StripBuf_Emit(g_stripCur, prev);
            *p = prev;
            p++;
        }
        StripBuf_Emit(g_stripCur, v);
        *p++ = v;
        *p = par;
    }
    return p;
}

/* 0x0012e430 (3072 B) triangle a (its right angle), b, c of the patch
   added to the strip: halved at m, the middle of b..c, while that vertex
   is on (the halves at level 1 not looked into) */
s32 *GridNode_Strip(s32 *p, s32 level, s32 a, s32 b, s32 c)
{
    s32 m = (b + c) / 2;

    if (g_gridCurPatch->vflags[m] & GV_ON) {
        if (level == 1) {
            p = GridNode_StripAppend(p, m, 0);
            p = GridNode_StripAppend(p, a, level & 1);
            return GridNode_StripAppend(p, m, 0);
        }
        p = GridNode_Strip(p, level - 1, m, b, a);
        p = GridNode_StripAppend(p, a, level & 1);
        return GridNode_Strip(p, level - 1, m, a, c);
    }
    return GridNode_StripAppend(p, a, level & 1);
}

/* the strip turned at corner c: c three times, the parity reset (inlined) */
static inline s32 *GridNode_StripCorner(s32 *p, s32 c)
{
    s32 *q;

    p[0] = c;
    StripBuf_Emit(g_stripCur, c);
    p[1] = c;
    p[2] = c;
    q = p + 1;
    StripBuf_Emit(g_stripCur, c);
    StripBuf_Emit(g_stripCur, c);
    return q;
}

/* a side of the patch from q + 2 (the parity before it reset), b to c (inlined) */
static inline s32 *GridNode_StripSide(s32 *q, s32 b, s32 c)
{
    q[2] = 0;
    return GridNode_Strip(q + 2, STRIP_LEVELS, GV(8, 8), b, c);
}

/* 0x0012f030 (2652 B) a "TRN" leaf's strip built from its cell's vertices
   in the scratchpad (into the strip buffers): from corner (0, 0) round the
   patch's four quarters, centre to each side, turned at each corner; its
   triangles counted, its packets made */
int GridNode_BuildStrips(GridNode *self)
{
    s32 *strip;
    s32 *p;

    if (self->levels != 0)
        return 1;
    self->terrain->field_a8[8]++;               /* (+0xc8) */
    StripBuf_Begin(g_stripBufA, self, 0, 0);
    StripBuf_Begin(g_stripBufB, self, 0, 0);
    strip = s_strip;
    s_strip[0] = 0;
    s_strip[1] = 0;
    g_stripCur = g_stripBufA;
    StripBuf_Emit(g_stripCur, GV(0, 0));
    StripBuf_Emit(g_stripCur, GV(0, 0));
    strip[2] = 0;
    p = GridNode_Strip(strip + 2, STRIP_LEVELS, GV(8, 8), GV(0, 0), GV(16, 0));
    p = GridNode_StripCorner(p, GV(16, 0));
    p = GridNode_StripSide(p, GV(16, 0), GV(16, 16));
    p = GridNode_StripCorner(p, GV(16, 16));
    p = GridNode_StripSide(p, GV(16, 16), GV(0, 16));
    p = GridNode_StripCorner(p, GV(0, 16));
    p = GridNode_StripSide(p, GV(0, 16), GV(0, 0));
    *p = GV(0, 0);
    StripBuf_Emit(g_stripCur, GV(0, 0));
    self->patch->triangles = (p + 1) - s_strip - 2;
    return GridNode_EmitPatch(self);
}

/* 0x0012fa90 (104 B) the patch's packets made from the strip buffers
   (none without triangles) and its age entry kept; 0 when out of memory */
int GridNode_EmitPatch(GridNode *self)
{
    GridPatch *p = self->patch;

    if (p->triangles == 0) {
        p->nverts = 0;
        self->patch->nidx = 0;
    } else {
        if (!GridNode_AllocPackets(self))
            return 0;
        GridNode_FillPackets(self);
        GridNode_AgePatch(self);
    }
    return 1;
}

/* a strip vertex written at the cursor (inlined) */
static inline const StripVert *GridNode_PutVert(u8 **cur, const StripVert *v)
{
    Put16(cur, v->x);
    Put16(cur, v->height);
    Put16(cur, v->z);
    return v + 1;
}

/* 0x0012fb00 (772 B) n strip vertices (up to 163) packed at the cursor
   for VU1: their count to 0x99, the vertices (V3-16) from 0x9a, padded to
   a word, an MSCAL 0xb0; the words written (with cur NULL: the words they
   take) */
s32 GridNode_PackVerts(u8 **cur, const StripVert *v, s32 n)
{
    u8 *start;

    if (n > 0xa3)
        return 0;
    if (cur != NULL) {
        start = *cur;
        Put32(cur, 0x60018099);                     /* UNPACK S-32, 1, to 0x99 */
        Put32(cur, n);
        Put32(cur, (n & 0xff) << 16 | 0x6900c09a);  /* UNPACK V3-16, n, to 0x9a (unsigned) */
        while (n > 0) {
            switch (n) {
            default:
            case 8:
                v = GridNode_PutVert(cur, v);
            case 7:
                v = GridNode_PutVert(cur, v);
            case 6:
                v = GridNode_PutVert(cur, v);
            case 5:
                v = GridNode_PutVert(cur, v);
            case 4:
                v = GridNode_PutVert(cur, v);
            case 3:
                v = GridNode_PutVert(cur, v);
            case 2:
                v = GridNode_PutVert(cur, v);
            case 1:
                v = GridNode_PutVert(cur, v);
            }
            n -= 8;
        }
        while ((u32)*cur & 3)
            *(*cur)++ = 0;
        Put32(cur, VIF_MSCAL(0xb0));
        return (s32)(*cur - start) >> 2;
    }
    return (n * 3 + 1) / 2 + 4;
}

/* a quadword (Sony's u_long128) */
typedef unsigned int u128 __attribute__((mode(TI)));

/* 0x0012fe10 (1556 B) n strip indices packed at the cursor for VU1, in
   pieces of up to 12 overlapping by 2: each the two GIF tags (the patch's,
   the detail's in the second context) to 0, the indices (V4-16, padded to
   a multiple of 4 with the last) from 2, an MSCNT; the words written (with
   cur NULL: an estimate) */
s32 GridNode_PackStrip(u8 **cur, const u16 *idx, s32 n)
{
    static s32 s_tagsMade = 0;                  /* 0x0047a6f0, guarded */
    static GifTag s_tag;                        /* 0x0047a6d0 */
    static GifTag s_detailTag;                  /* 0x0047a6e0 */
    u8 *start;
    s32 i, k, pad;

    if (s_tagsMade == 0) {
        s_tagsMade = 1;
        s_tag.EOP = 1;
        s_tag.PRE = 1;
        s_tag.PRIM = 0x7c;                      /* a strip: Gouraud, textured, fogged, blended */
        s_tag.FLG = GIF_PACKED;
        s_tag.NREG = 3;
        s_tag.REGS0 = GIF_REG_ST;
        s_tag.REGS1 = GIF_REG_RGBAQ;
        s_tag.REGS2 = GIF_REG_XYZF2;
        s_detailTag.EOP = 1;
        s_detailTag.PRE = 1;
        s_detailTag.PRIM = 0x27c;               /* (the second context) */
        s_detailTag.FLG = GIF_PACKED;
        s_detailTag.REGS0 = GIF_REG_ST;
        s_detailTag.REGS1 = GIF_REG_RGBAQ;
        s_detailTag.REGS2 = GIF_REG_XYZF2;
        s_detailTag.NREG = 3;
    }
    if (cur != NULL) {
        start = *cur;
        for (i = 0; i < n - 2; i += k, i -= 2) {
            const u16 *src;

            k = n - i;
            k = (k < 12) ? k : 12;
            Put32(cur, 0);
            while ((u32)*cur & 0xf)
                Put32(cur, 0);
            *cur -= 4;
            Put32(cur, VIF_UNPACK_V4_32(2, 0));
            s_tag.NLOOP = k;
            *(*(u128 **)cur)++ = *(u128 *)&s_tag;
            s_detailTag.NLOOP = k;
            *(*(u128 **)cur)++ = *(u128 *)&s_detailTag;
            Put32(cur, (k + 3) / 4 << 16 | 0x6d008002);   /* UNPACK V4-16, to 2 */
            src = idx + i;
            switch (k) {
            case 18:
            default: Put16(cur, *src++);
            case 17: Put16(cur, *src++);
            case 16: Put16(cur, *src++);
            case 15: Put16(cur, *src++);
            case 14: Put16(cur, *src++);
            case 13: Put16(cur, *src++);
            case 12: Put16(cur, *src++);
            case 11: Put16(cur, *src++);
            case 10: Put16(cur, *src++);
            case 9: Put16(cur, *src++);
            case 8: Put16(cur, *src++);
            case 7: Put16(cur, *src++);
            case 6: Put16(cur, *src++);
            case 5: Put16(cur, *src++);
            case 4: Put16(cur, *src++);
            case 3: Put16(cur, *src++);
            case 2: Put16(cur, *src++);
            case 1: Put16(cur, *src);
            }
            pad = k + 1;
            if (k & 1)
                Put16(cur, *src);
            if (pad & 2) {
                Put16(cur, *src);
                Put16(cur, *src);
            }
            Put32(cur, 0x17000000);                 /* MSCNT */
        }
        return (s32)(*cur - start) >> 2;
    }
    return (n + 9) / 10 * 20;
}

/* 0x00130430 (808 B) the patch's packet buffers (re)allocated for the
   strip buffers' contents (the second only when used), 128-aligned and
   counted in g_gridPatchBytes; its vertex and index counts; 0 when out of
   memory */
int GridNode_AllocPackets(GridNode *self)
{
    s32 grew, size;

    grew = 0;
    size = 0;
    size += 3;
    size += GridNode_PackVerts(NULL, NULL, g_stripBufA->nverts);
    size += GridNode_PackStrip(NULL, NULL, g_stripBufA->nidx);
    size = ((size + 6) * 4 + 0x8f) & ~0x7fu;
    if (self->patch->sizeA < size && self->patch->bufA != NULL) {
        Mem_Free(self->patch->bufA, kFile, 0x69a);
        self->patch->bufA = NULL;
        g_gridPatchBytes -= self->patch->sizeA;
    }
    if (self->patch->bufA == NULL) {
        self->patch->bufA = Mem_AllocAligned(0x80, size, kFile, 0x6a4);
        if (self->patch->bufA == NULL) {
            self->patch->bufA = NULL;
            self->patch->sizeA = 0;
            self->patch->nverts = 0;
            self->patch->nidx = 0;
            return 0;
        }
        self->patch->sizeA = size;
        g_gridPatchBytes += self->patch->sizeA;
        grew = 1;
        if (s_patchBytesPeak < g_gridPatchBytes)
            s_patchBytesPeak = g_gridPatchBytes;
    }
    if (g_stripBufB->nverts != 0) {
        size = 0;
        size += 3;
        size += GridNode_PackVerts(NULL, NULL, g_stripBufB->nverts);
        size += GridNode_PackStrip(NULL, NULL, g_stripBufB->nidx);
        size = ((size + 6) * 4 + 0x8f) & ~0x7fu;
        if (self->patch->sizeB < size && self->patch->bufB != NULL) {
            Mem_Free(self->patch->bufB, kFile, 0x6c3);
            self->patch->bufB = NULL;
            g_gridPatchBytes -= self->patch->sizeB;
        }
        if (self->patch->bufB == NULL) {
            self->patch->bufB = Mem_AllocAligned(0x80, size, kFile, 0x6cd);
            if (self->patch->bufB == NULL) {
                self->patch->bufB = NULL;
                self->patch->sizeB = 0;
                self->patch->nverts = 0;
                self->patch->nidx = 0;
                return 0;
            }
            self->patch->sizeB = size;
            g_gridPatchBytes += self->patch->sizeB;
            grew = 1;
            if (s_patchBytesPeak < g_gridPatchBytes)
                s_patchBytesPeak = g_gridPatchBytes;
        }
    }
    if (grew)
        FlushCache(0);
    self->patch->nverts = g_stripBufA->nverts + g_stripBufB->nverts;
    self->patch->nidx = g_stripBufA->nidx + g_stripBufB->nidx;
    return 1;
}

/* a strip buffer's packet built in buf (written uncached): a REF tag to
   the rest - BASE and OFFSET 0, the vertices, FLUSHE, BASE 0x32c and
   OFFSET 0x6a, the strip, FLUSH - padded to a qword (inlined) */
#define GridNode_FillPacket(buf, b) \
    do { \
    pkt = (u8 *)((u32)(buf) | 0x30000000); \
    start = pkt + 0x10; \
    cur = start; \
    *(u32 *)cur = VIF_BASE(0); \
    cur += 4; \
    *(u32 *)cur = VIF_OFFSET(0); \
    cur += 4; \
    GridNode_PackVerts(&cur, (b)->verts, (b)->nverts); \
    *(u32 *)cur = VIF_FLUSHE; \
    cur += 4; \
    *(u32 *)cur = VIF_BASE(0x32c); \
    cur += 4; \
    *(u32 *)cur = VIF_OFFSET(0x6a); \
    cur += 4; \
    GridNode_PackStrip(&cur, (b)->idx, (b)->nidx); \
    *(u32 *)cur = VIF_FLUSH; \
    for (cur += 4; (u32)cur & 0xf; cur += 4) \
        *(u32 *)cur = 0; \
    next = (buf) + 0x10; \
    *(u16 *)pkt = (s32)(cur - start) >> 4; \
    pkt[2] = 0; \
    pkt[3] = DMA_ID_REF; \
    *(u8 **)(pkt + 4) = next; \
    *(u32 *)(pkt + 8) = 0; \
    *(u32 *)(pkt + 0xc) = 0; \
    } while (0)

/* 0x00130760 (704 B) the patch's packets built from the strip buffers
   (the second emptied when unused) */
void GridNode_FillPackets(GridNode *self)
{
    u8 *pkt;
    u8 *start;
    u8 *cur;
    u8 *next;

    GridNode_FillPacket((u8 *)self->patch->bufA, g_stripBufA);
    switch (g_stripBufB->nverts) {
    default:
        GridNode_FillPacket((u8 *)self->patch->bufB, g_stripBufB);
        break;
    case 0:
        if (self->patch->bufB != NULL)
            *(u16 *)self->patch->bufB = 0;
        break;
    }
}

/* 0x00130a20 (100 B) the patch put in the terrain's AgeManager (freed by
   GridNode_FreePatchData when old), or its size there updated */
void GridNode_AgePatch(GridNode *self)
{
    GridPatch *p = self->patch;
    s32 cur;
    s32 *ps;
    s32 size = p->sizeA + p->sizeB;

    ps = &p->age.size;
    if ((cur = *ps) == 0)
        AgeManager_Add(self->terrain->ageManager, &p->age, (AgeFreeFn)GridNode_FreePatchData,
                       self, NULL, size);
    else if (cur != size)
        *ps = size;
}

/* ============================== drawing */

extern char g_vuTerrainA[];                     /* 0x00404160 the "TRN" microprograms (DMA packets) */
extern char g_vuTerrainB[];                     /* 0x004039b0 */
#define VU_TERRAIN_A            ((void *)g_vuTerrainA)
#define VU_TERRAIN_B            ((void *)g_vuTerrainB)
#define VU_CLIP_A               ((void *)ScissorCoreCode)    /* the clipping ones ("TR2") */
#define VU_CLIP_B               ((void *)TerrainScisPreambleCode)
#define VU_CLIP_C               ((void *)TerrainScissorCode)
#define GS_TEX0_1               6
#define GS_TEX0_2               7
#define TEX0_TCC                0x400000000ull          /* bit 34 */
#define TEX0_CLD1               0x2000000000000000ull   /* bit 61 */

u64   g_gridTexAD[2];                           /* 0x00475ed0 the patch texture's TEX0 and
                                                   its register */
u64   g_gridDetailAD[2];                        /* 0x00475ee0 the detail texture's */
static TextureMap *s_lastTex;                   /* 0x00475ef0 */
s32   g_dat_00475f10;                           /* 0x00475f10 */
u32   g_dat_0047a700;                           /* 0x0047a700 */
extern s32   g_terrainTexBits;                  /* 0x004047e8 */
extern u8   *g_scratchpad;                      /* 0x00404808: 0x70000000 */
/* the terrain texture's width, the strip buffers kept and the scratchpad's pointers: the static
   initializer 0x0044c8f0 */
s32   g_terrainTexWidth = 1 << (g_terrainTexBits - 1);   /* 0x00475f00 */
static StripBuf s_stripBackA;                   /* 0x00475f30 the strip buffers kept */
static StripBuf s_stripBackB;                   /* 0x004770e0 */
u8   *g_sprBuf1 = g_sprBuf0 + 0x910;            /* 0x00478278 */
GridPatch *g_gridCurPatch = (GridPatch *)(g_sprBuf1 + 0x910);   /* 0x00478280 */
u16  *g_gridError = (u16 *)g_scratchpad;        /* 0x00478288 */

/* 0x00130a90 (388 B) the detail texture made resident and its TEX0
   built by its format (the second context's for "TRN" files; psm unset
   for other formats, as the original) */
void GridNode_SetupDetail(GridNode *self, TextureMap *detail)
{
    TexLevel *lvl;
    PSXTexMap *detailp;
    s32 cbp, cpsm, cld, psm;

    if (detail == NULL)
        return;
    detailp = (PSXTexMap *)detail;
    PSXTextureMapManager_Acquire(g_textureCache, detailp);
    PSXTextureMapManager_FlushLists(g_textureCache);
    lvl = PSXTexMap_GetLevel(detailp);
    cld = cpsm = cbp = 0;
    switch (detailp->format) {
    case 8888:
    case 4444:
        psm = 0;                                /* PSMCT32 */
        break;
    case 1555:
    case 555:
    case 565:
        psm = 2;                                /* PSMCT16 */
        break;
    case 8:
        cbp = detailp->cbp;
        psm = 0x13;                             /* PSMT8 */
        cld = 1;
        break;
    case 4:
        cbp = detailp->cbp;
        psm = 0x14;                             /* PSMT4 */
        cld = 1;
        break;
    }
    g_gridDetailAD[0] = (u64)detailp->tbp | (u64)lvl->tbw << 14 | (u64)psm << 20 | (u64)lvl->tw << 26 | (u64)lvl->th << 30 | TEX0_TCC | (u64)cbp << 37 | (u64)cpsm << 51 | (u64)cld << 61;
    if (self->terrain->format == 0)
        g_gridDetailAD[1] = GS_TEX0_2;
    else
        g_gridDetailAD[1] = GS_TEX0_1;
}

/* 0x00130c20 (288 B) the patch texture made resident and its TEX0 built,
   when it changes */
void GridNode_SetTexture(GridNode *self, TextureMap *tex)
{
    TexLevel *lvl;

    if (tex != s_lastTex) {
        if (tex != NULL) {
            PSXTextureMapManager_AddDraw(g_textureCache, ((PSXTexMap *)tex));
            PSXTextureMapManager_FlushLists(g_textureCache);
            lvl = PSXTexMap_GetLevel(((PSXTexMap *)tex));
            if (((PSXTexMap *)tex)->format == 8)
                g_gridTexAD[0] = (u64)((PSXTexMap *)tex)->tbp | (u64)lvl->tbw << 14 | 0x1300000ull | (u64)lvl->tw << 26 |
                                 (u64)lvl->th << 30 | TEX0_TCC | (u64)((PSXTexMap *)tex)->cbp << 37 | TEX0_CLD1;
            else
                g_gridTexAD[0] = (u64)((PSXTexMap *)tex)->tbp | (u64)lvl->tbw << 14 | 0x200000ull | (u64)lvl->tw << 26 |
                                 (u64)lvl->th << 30 | TEX0_TCC;
            g_gridTexAD[1] = GS_TEX0_1;
        }
        s_lastTex = tex;
    }
}

/* 0x00130d40 (940 B) Terrain.cpp's TerrainTree_Draw: the queued patches
   drawn - "TRN" files' strips rebuilt where changed (the strip buffers in
   the scratchpad meanwhile), "TR2" files' through the clipping
   microprograms for the first 8 crossing the view planes; the detail
   texture released after */
int GridNode_Draw(GridNode *self, TextureMap *detail)
{
    s32 first;
    s32 j;
    s32 i;

    GridNode_SetupDetail(self, detail);
    s_lastTex = NULL;
    if (self->terrain->format == 0) {
        Dma_SetMicroProgram(g_renderer, VU_TERRAIN_A);
        Dma_SetMicroProgram(g_renderer, VU_TERRAIN_B);
        Dma_AddRef(g_renderer, self->terrain->setupPacket, 1);
        memcpy(g_stripBufA, &s_stripBackA, 0x1198);
        memcpy(g_stripBufB, &s_stripBackB, 0x1198);
        GridNode_RebuildChanged(self);
        memcpy(&s_stripBackA, g_stripBufA, 0x1198);
        memcpy(&s_stripBackB, g_stripBufB, 0x1198);
        FlushCache(0);
        for (i = 0; i < self->terrain->field_c50; i++) {
            GridNode *n = ((GridNode **)self->terrain->scratch)[i];
            if (n->patch->nidx != 0) {
                GridNode_SetTexture(self, n->lod->tex);
                GridNode_DrawPatch(n, g_gridTexAD, g_gridDetailAD, -1);
            }
        }
    } else {
        s32 count = 0;
        s32 clipped = 0;
        static s32 s_byTexture = 1;                         /* 0x0047a6f8, guarded */
        TextureMap *prevTex = NULL;
        g_dat_00475f10 = 0;
        u8 *planes = (u8 *)g_renderer->camera + 0x2e0;
        for (j = 0; j < self->terrain->field_c50; j++) {
            GridNode *n = ((GridNode **)self->terrain->scratch)[j];
            TextureMap *tex = n->lod->tex;
            first = 0;
            if ((s_byTexture == 0 && prevTex == NULL) || (s_byTexture == 1 && tex != prevTex)) {
                prevTex = tex;
                first = 1;
                GridNode_SetTexture(self, tex);
            }
            g_dat_0047a700 = 0x40000000;
            if (n->clip != 0) {
                Culler_TestBox(g_culler, planes, &n->center, &n->half, &n->clip);
                n->clip &= ~0x10;
            }
            if (count < 8 && n->clip != 0 && g_gridDrawClipped != 0) {
                if (!clipped) {
                    first = 1;
                    Dma_SetMicroProgram(g_renderer, VU_CLIP_A);
                    Dma_SetMicroProgram(g_renderer, VU_CLIP_B);
                    Dma_SetMicroProgram(g_renderer, VU_CLIP_C);
                }
                clipped = 1;
                GridNode_DrawClipped(n, first, g_gridTexAD, g_gridDetailAD);
                count++;
            } else if (g_gridDrawUnclipped != 0) {
                if (clipped)
                    first = 1;
                clipped = 0;
                GridNode_DrawUnclipped(n, first, g_gridTexAD, g_gridDetailAD);
            }
        }
    }
    if (detail != NULL)
        PSXTextureMapManager_Release(g_textureCache, (PSXTexMap *)detail, 0);
    Dma_SetMicroProgram(g_renderer, VU_CLIP_A);
    return 1;
}

typedef unsigned int GridQ128 __attribute__((mode(TI)));

/* 0x001310f0 (580 B) a "TRN" leaf's patch drawn: its packet (the two
   textures, the uv quarter, the height terms, a mode by the detail's
   distance) and its strips referenced; its age refreshed and the strip
   counts summed */
void GridNode_DrawPatch(GridNode *self, u64 *tex, u64 *detail, s32 unused)
{
    u16 *b;
    u32 f, mode;
    GridQ128 *p;

    if (self->levels != 0)
        return;
    f = 0;
    if (self->clip == 0)
        f |= 8;
    p = (GridQ128 *)&((DrawableGridNode *)self)->detailAD[0];
    {
    static s32 s_farMode = 0x66;                        /* 0x0047a708, guarded */

    if (detail != NULL) {
        p[0] = *(const GridQ128 *)detail;
        if (self->lod->size > (float)self->terrain->range) {
            mode = 0x7f;
        } else {
            f |= 0x200;
            mode = s_farMode;
        }
    } else {
        mode = 0x7e;
        f |= 0x200;
    }
    }
    p[1] = *(const GridQ128 *)tex;
    ((float *)p)[8] = self->u0 * 0.9375f + 0.03125f;
    ((float *)p)[9] = self->v0 * 0.9375f + 0.03125f;
    ((u32 *)p)[10] = mode;
    ((float *)p)[11] = (float)self->cell->base;
    ((float *)p)[12] = (float)self->cellX;
    ((float *)p)[13] = (float)self->cell->base * self->heightScale;
    ((float *)p)[14] = (float)self->cellZ;
    ((float *)p)[15] = self->blend * self->heightScale;
    ((u32 *)p)[16] = 0x6001c045;
    ((u32 *)p)[17] = f;
    ((u32 *)p)[18] = 0x14000010;
    ((u32 *)p)[19] = 0x10000000;
    Dma_AddRef(g_renderer, &((DrawableGridNode *)self)->field_90, 1);
    Dma_AddRef(g_renderer, self->patch->bufA, 1);
    b = (u16 *)self->patch->bufB;
    if (b != NULL && *b != 0)
        Dma_AddRef(g_renderer, b, 1);
    AgeManager_Touch(self->terrain->ageManager, &self->patch->age);
    self->terrain->field_a8[1] += self->patch->triangles;          /* (+0xac) */
    self->terrain->field_a8[2] += self->patch->nverts;             /* (+0xb0) */
}

#define PKT_F32(p, off)         (*(float *)((u8 *)(p) + (off)))

/* 0x00131340 (644 B) a clipped patch's VU1 constants: the camera's
   matrices, the clip scale (1.01 either way, as the original), the eye,
   the fog terms, the patch texture and the patch's uv and height terms */
#pragma global_optimizer off
void GridNode_FillClipPacket(GridNode *self, u8 *pkt, const u64 *tex)
{
    Camera *cam = g_renderer->camera;
    Vec4 *p = (Vec4 *)(pkt + 0x60);

    asm {
        lq $t0, 608(cam)
        lq $t1, 624(cam)
        lq $t2, 640(cam)
        lq $t3, 656(cam)
        sq $t0, 0(p)
        sq $t1, 16(p)
        sq $t2, 32(p)
        sq $t3, 48(p)
    }
    p += 4;
    asm {
        lq $t0, 256(cam)
        lq $t1, 272(cam)
        lq $t2, 288(cam)
        lq $t3, 304(cam)
        sq $t0, 0(p)
        sq $t1, 16(p)
        sq $t2, 32(p)
        sq $t3, 48(p)
    }
    p += 4;
    asm {
        lq $t0, 320(cam)
        lq $t1, 336(cam)
        lq $t2, 352(cam)
        lq $t3, 368(cam)
        sq $t0, 0(p)
        sq $t1, 16(p)
        sq $t2, 32(p)
        sq $t3, 48(p)
    }
    p += 4;
    asm {
        lq $t0, 192(cam)
        lq $t1, 208(cam)
        lq $t2, 224(cam)
        lq $t3, 240(cam)
        sq $t0, 0(p)
        sq $t1, 16(p)
        sq $t2, 32(p)
        sq $t3, 48(p)
    }
    asm { addiu p, p, 80 }
    asm { addiu p, p, 16 }
    asm { addiu p, p, 64 }
    if (self->terrain->scale > 6.0f)
        p->w = 1.01f;
    else
        p->w = 1.01f;
    asm { addiu p, p, 96 }
    p->x = CAM_F32(cam, 0x180);
    p->y = CAM_F32(cam, 0x184);
    p->z = CAM_F32(cam, 0x188);
    p->w = 1.0f;
    asm { addiu p, p, 16 }
    p->x = 1.9999999e-05f;                      /* (0x37a7c5ac) */
    p->y = -16.0f;
    p->z = g_renderer->vuConstZ;
    p->w = *(float *)((u8 *)g_renderer + 0xc0);
    asm { addiu p, p, 80 }
    *p = *(const Vec4 *)tex;
    asm { addiu p, p, 16 }
    asm { addiu p, p, 32 }
    asm { addiu p, p, 16 }
    asm { addiu p, p, 16 }
    p->x = CAM_F32(cam, 0x140);
    p->y = CAM_F32(cam, 0x154);
    p->z = CAM_F32(cam, 0x168);
    p->w = CAM_F32(cam, 0x344);
    asm { addiu p, p, 16 }
    p->x = CAM_F32(cam, 0x170);
    p->y = CAM_F32(cam, 0x174);
    p->z = CAM_F32(cam, 0x178);
    p->w = CAM_F32(cam, 0x348);
    asm { addiu p, p, 16 }
    asm { addiu p, p, 16 }
    asm { addiu p, p, 16 }
    p->x = self->u0 * 0.9375f + 0.03125f;
    p->y = self->v0 * 0.9375f + 0.03125f;
    p->z = 1.0f;
    p->w = (float)self->cell->base;
    asm { addiu p, p, 16 }
    p->x = (float)self->cellX;
    p->y = (float)self->cell->base * self->heightScale;
    p->z = (float)self->cellZ;
    p->w = self->blend * self->heightScale;
}
#pragma global_optimizer reset

#define VU_PLAIN                ((void *)TerrainRendererClipCode)    /* the unclipped microprograms */
#define VU_PLAIN_COARSE         ((void *)TerrainRendererHalfResCode)
#define RT_SLOT_SYNC            0x24    /* vtbl50: (renderer, 1) */
#define RT_SLOT_RESUME          0x28
#define CELL_PACKET(c)          (&((GridNodeGeometryPlain *)(c))->qwc) /* a "TR2" cell's heights */

s32   g_gridClipWait;                           /* 0x00475ef8 */

/* the renderer drained around a clipped patch (inlined) */
static inline void GridNode_ClipWait(void)
{
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_RESUME, void (*)(Renderer *))(g_renderer);
}

/* 0x001315d0 (448 B) a "TR2" patch drawn through the clipping
   microprograms: its constants built in the next of the terrain's 8
   packets (and its blend packet for the detail), then the cell's strips
   referenced after each (first not read) */
void GridNode_DrawClipped(GridNode *self, s32 first, u64 *tex, u64 *detail)
{
    u8 *a, *b;

    if (7 < g_dat_00475f10 || g_dat_00475f10 < 0)
        g_dat_00475f10 = 0;
    if (g_gridClipWait != 0)
        GridNode_ClipWait();
    a = (u8 *)self->terrain->packets[g_dat_00475f10];
    b = (u8 *)self->terrain->blendPackets[g_dat_00475f10];
    GridNode_FillClipPacket(self, a, tex);
    if (detail != NULL)
        GridNode_FillClipPacket(self, b, detail);
    Dma_AddRef(g_renderer, self->terrain->setupPacket, 1);
    Dma_AddRef(g_renderer, a, 1);
    Dma_AddRef(g_renderer, CELL_PACKET(self->cell), 1);
    if (g_gridClipWait != 0)
        GridNode_ClipWait();
    if (detail != NULL) {
        Dma_AddRef(g_renderer, b, 1);
        Dma_AddRef(g_renderer, CELL_PACKET(self->cell), 1);
    }
    g_dat_00475f10++;
    if (8 <= g_dat_00475f10)
        g_dat_00475f10 = 0;
}

/* 0x00131790 (632 B) a "TR2" patch drawn plainly: the microprogram (the
   coarse one for coarse terrains) and setup packet when first, then its
   packet as DrawPatch builds it and the cell's strips */
void GridNode_DrawUnclipped(GridNode *self, s32 first, u64 *tex, u64 *detail)
{
    static V4 s_unusedA;                                    /* 0x0047a710, guarded */
    static V4 s_unusedB;                                    /* 0x0047a720, guarded */
    u32 f, mode;
    GridQ128 *p;

    (void)s_unusedA;
    (void)s_unusedB;
    if (first) {
        Dma_SetMicroProgram(g_renderer, (self->terrain->coarse != 0) ? VU_PLAIN_COARSE : VU_PLAIN);
        Dma_AddRef(g_renderer, self->terrain->setupPacket, 1);
    }
    f = 0;
    if (self->clip == 0)
        f |= 8;
    p = (GridQ128 *)&((DrawableGridNode *)self)->detailAD[0];
    {
    static s32 s_farMode = 0x66;                            /* 0x0047a730, guarded */

    mode = 0x7e;
    if (detail != NULL) {
        *p = *(const GridQ128 *)detail;
        if (self->lod->size > (float)self->terrain->range) {
            mode = 0x7f;
        } else {
            f |= 0x200;
            mode = s_farMode;
        }
    } else {
        f |= 0x200;
    }
    }
    p++;
    {
        GridQ128 *q = p++;

        *q = *(const GridQ128 *)tex;
    }
    ((float *)p)[0] = self->u0 * 0.9375f + 0.03125f;
    ((float *)p)[1] = self->v0 * 0.9375f + 0.03125f;
    ((u32 *)p)[2] = mode;
    ((float *)p)[3] = (float)self->cell->base;
    p++;
    ((float *)p)[0] = (float)self->cellX;
    ((float *)p)[1] = (float)self->cell->base * self->heightScale;
    ((float *)p)[2] = (float)self->cellZ;
    ((float *)p)[3] = self->blend * self->heightScale;
    p++;
    ((u32 *)p)[0] = 0x6001c045;
    ((u32 *)p)[1] = f;
    ((u32 *)p)[2] = 0x14000010;
    ((u32 *)p)[3] = 0x10000000;
    Dma_AddRef(g_renderer, &((DrawableGridNode *)self)->field_90, 1);
    Dma_AddRef(g_renderer, CELL_PACKET(self->cell), 1);
}

/* ============================== the levels of detail */

/* a patch level from a distance d (and the height part h2), capped at
   0xffff (inlined) */
static inline u16 GridNode_LevelFor(GridNode *self, float d, float h2)
{
    s32 v;

    {
        float f = self->patch->invScale * (self->terrain->lodRatio * (d + h2 / d)) /
                  self->terrain->scale;

        asm { cvt.w.s $f8, f; mfc1 v, $f8 }
    }

    return (v >= 0xffff) ? 0xffff : (u16)v;
}

/* the greater of two values. GridNode_LodDistance takes it through a second
   inline: the original's maximum sits one inline deeper than its square
   roots (its objects are numbered after theirs) */
static inline float GridNode_Greater(float a, float b)
{
    if (!(a <= b))
        return a;
    return b;
}

static inline float GridNode_Max(float a, float b)
{
    return GridNode_Greater(a, b);
}

/* 0x00131a10 (1196 B) the node's distance from the viewpoint
   (Terrain.field_50, terrain units) to its box; unless flags, the patch's
   levels set from the nearest and farthest corners (the previous ones
   kept as next and hi) */
float GridNode_LodDistance(GridNode *self, u32 flags)
{
    Terrain *t = self->terrain;
    /* declared in the original's colouring order (the first one takes the
       lowest register) */
    float dist, d, k2, hix, farX, nearZ, dy2, nearX, k1, lox, farZ, dyh, loz, sn, hiz, sf, cx, cy,
          dy, cz, near2, far2, dyl, lev;
    s32 v;

    cx = t->field_50.x;
    lox = self->center.x - self->half.x;
    loz = self->center.z - self->half.z;
    hiz = self->center.z + self->half.z;
    d = cx - lox;
    cy = t->field_50.y;
    cz = t->field_50.z;
    hix = self->center.x + self->half.x;
    nearX = 0.0f;
    if (d < 0.0f) {
        nearX = d * d;
        farX = (cx - hix);
        farX *= (cx - hix);
    } else if (cx - hix > 0.0f) {
        nearX = (cx - hix) * (cx - hix);
        farX = d * d;
    } else {
        if (cx + cx < lox + hix)
            hix = hix - cx;
        else
            hix = lox - cx;
        farX = hix * hix;
    }
    d = cz - loz;
    nearZ = 0.0f;
    if (d < 0.0f) {
        nearZ = d * d;
        farZ = cz - hiz;
        farZ *= farZ;
    } else if (cz - hiz > 0.0f) {
        nearZ = (cz - hiz) * (cz - hiz);
        farZ = d * d;
    } else {
        /* d keeps the doubled coordinate while the far side is taken, as
           the original does */
        d = cz + cz;
        farZ = loz - cz;
        if (d < loz + hiz)
            farZ = hiz - cz;
        farZ = farZ * farZ;
    }
    far2 = farX + farZ;
    near2 = nearX + nearZ;
    dy2 = 0.0f;
    dyl = cy - self->minZ * self->terrain->scale;
    dyh = cy - self->maxZ * self->terrain->scale;
    if (dyl < 0.0f) {
        dy2 = dyl * dyl;
        dy = dyl;
    } else {
        dy = 0.0f;
        if (dyh > 0.0f) {
            dy2 = dyh * dyh;
            dy = dyh;
        }
    }
    dist = SQRTF(near2 + dy2);
    if (flags != 0)
        return dist;
    self->terrain->field_a8[5]++;               /* (+0xbc) */
    self->patch->nextLevel = self->patch->level;
    self->patch->hiLevel = self->patch->loLevel;
    if (self->terrain->level == 0) {
        self->patch->loLevel = 0;
    } else if (near2 == 0.0f) {
        self->patch->loLevel = 0xffff;
    } else if (far2 == 0.0f) {
        self->patch->loLevel = 0xffff;
    } else {
        {
            sn = SQRTF(near2);
            sf = SQRTF(far2);
            if (dy2 < near2)
                dy = sn;
            else if (!(dy2 <= far2))
                dy = sf;
            if (dy == 0.0f)
                self->patch->level = 0;
            else
                self->patch->level = GridNode_LevelFor(self, dy, dy2);
            if (dyl < 0.0f)
                dyl = -dyl;
            if (dyh < 0.0f)
                dyh = -dyh;
            dyl = GridNode_Max(dyl, dyh);
            dy2 = dyl * dyl;
            k1 = (near2 + dy2) / sn;
            k2 = (far2 + dy2) / sf;
            k1 = (k1 > k2) ? k1 : k2;
            v = FTOI(self->patch->invScale * (self->terrain->lodRatio * k1) / self->terrain->scale);
            self->patch->loLevel = ((float)v >= 65535.0f) ? 0xffff : (u16)v;
            return dist;
        }
    }
    if (dy2 < near2)
        lev = SQRTF(near2);
    else if (!(dy2 <= far2))
        lev = SQRTF(far2);
    else
        lev = dy;
    if (lev == 0.0f)
        self->patch->level = 0;
    else
        self->patch->level = GridNode_LevelFor(self, lev, dy2);
    return dist;
}

/* 0x00131ec0 (292 B) the distance from the viewpoint (Terrain.field_50) to
   the node's box, "TR2" files' */
float GridNode_ViewDistance(GridNode *self)
{
    float d, s, dx, dz, dy, x0, x1, z0, z1, pz, px, py;

    x0 = self->center.x - self->half.x;
    x1 = self->center.x + self->half.x;
    z0 = self->center.z - self->half.z;
    Terrain *t = self->terrain;
    z1 = self->center.z + self->half.z;
    px = t->field_50.x;
    py = t->field_50.y;
    float tz = t->field_50.z;
    pz = tz;
    dx = px - x0;
    if (dx >= 0.0f) {
        dx = px - x1;
        if (dx <= 0.0f)
            dx = 0.0f;
    }
    dz = pz - z0;
    if (dz >= 0.0f) {
        dz = pz - z1;
        if (dz <= 0.0f)
            dz = 0.0f;
    }
    s = self->terrain->scale;
    dy = py - self->minZ * s;
    if (dy < 0.0f) {
        d = dx * dx + dz * dz + dy * dy;
    } else {
        dy = py - self->maxZ * s;
        if (dy > 0.0f)
            d = dx * dx + dz * dz + dy * dy;
        else
            d = dx * dx + dz * dz;
    }
    return SQRTF(d);
}

/* 0x00131ff0 (292 B) vertex v at (x, z) of the patch may be left out:
   its error (by its level) seen from the viewpoint (Terrain.field_60)
   small enough for the detail level */
int GridNode_CanDropVertex(GridNode *self, s32 x, s32 z, s32 v)
{
    float dx, dz, h2, dy, e, d2;
    float lhs, rhs;
    const GridCellVert *vert;

    vert = &self->cell->verts[v];
    dx = self->terrain->field_60.x - (float)(s32)((u32)(self->cellX + x) << self->shift);
    dz = self->terrain->field_60.z - (float)(s32)((u32)(self->cellZ + z) << self->shift);
    h2 = dx * dx + dz * dz;
    dy = self->terrain->field_60.y -
         self->heightScale * ((float)self->cell->base + self->blend * (float)(s32)(vert->height - self->cell->base));
    e = self->blend * (self->heightScale * (float)g_gridError[vert->level]);
    d2 = h2 + dy * dy;
    /* both sides before the counter: the original stores it last and reads the ratio without
       reloading the terrain */
    lhs = h2 * (e * e);
    rhs = self->terrain->lodRatio2 * (d2 * d2);
    self->terrain->field_a8[3]++;                           /* (+0xb4) */
    return (lhs <= rhs) ? 1 : 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *GridNode_typeinfo[2] = { "GridNode", 0 };            /* 0x0041e768 */
static const void *DrawableGridNode_typeinfo_bases[] = {     /* 0x0041e770 */
    (void *)GridNode_typeinfo, 0, 0, 0,
};
static const void *DrawableGridNode_typeinfo[2] = { "DrawableGridNode", DrawableGridNode_typeinfo_bases };    /* 0x0041e780 */
void *DrawableGridNode_vtable[] = {           /* 0x00452290 */
    (void *)DrawableGridNode_typeinfo, 0, (void *)DrawableGridNode_dtor, (void *)GridNode_Intersect,
    (void *)GridNode_Collect,
};
