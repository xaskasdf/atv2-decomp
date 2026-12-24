/* Cubedraw.cpp - curated reconstruction of TU "Cubedraw.cpp"
 * (0x123c90-0x126fcf, asserts at 0x41e210): DrawableCube (see
 * curated/sky_cube.h), a cube of six faces of 4 x 4 panels drawn around
 * the camera from a file of Cubes (one per animation frame) with a ".acb"
 * file of animation sequences mapped onto the panels. Cube.cpp ends before
 * it; a message-log TU (no asserts) follows at 0x126fd0.
 *
 * Part 1 (0x123c90-0x125fcf): the number lists, ctor and dtors, the load
 * (the cubes, the sequences, the packets) and the panels' geometry.
 * Part 2 (0x126000-0x126fcf): the panels in view, Tick (the sequences),
 * Render3D, PrepareGeom and KeyDown.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/sky_cube.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/color_mapper.h"
#include "curated/tokenizer.h"
#include "curated/data_access.h"        /* File_Open, File_Tell, File_Seek, File_Close */
#include "curated/parameter_block.h"
#include "curated/search_node.h"        /* SearchPlacement_dtor */
#include "curated/texture_cache.h"      /* g_textureCache */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462ec0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462ed0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00462ee0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00462ef0 (not used) */

/* VU1 microprograms this file sends (named as MicroProgramStringTable names
   them; the original relocates their addresses) */
extern u32 TriStripPrologue[];


extern GameObject *SearchableGameObject_ctor(GameObject *self, int active);     /* 0x001c7760 */
extern "C" int   atoi(const char *s);                                               /* 0x00369570 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern s32   PSXVideoCard_GetZbp(PSXVideoCard *self);                           /* 0x00161320 */
extern s32   PSXVideoCard_GetZpsm(PSXVideoCard *self);                          /* 0x00161330 */
extern s32   NamedTable_Find(NamedTable *t, const char *name, s32 flag);        /* 0x001ae660 */
extern int   Culler_Project(void *self, void *camera, const Vec4 *m, const Vec4 *p, Vec4 *out,
                            u32 *clip);                                         /* 0x0016eea0 */
extern void *g_culler;                          /* 0x00404dd8 */
extern TexLevel *PSXTexMap_GetLevel(PSXTexMap *self);                           /* 0x00159e80 */
extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */
extern s32   g_vuNopLoop;                       /* 0x00498c28 a nop microprogram instead */

static const char kFile[] = "Cubedraw.cpp";

#define DRAWABLECUBE_VTABLE     (DrawableCube_vtable)
#define SEARCHABLEGAMEOBJECT_VTABLE (SearchableGameObject_vtable)
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define STREAM(file)            ((void *)(u32)(file))
#define P32(p, o)               (*(u32 *)((u8 *)(p) + (o)))
#define P64(p, o)               (*(u64 *)((u8 *)(p) + (o)))
#define PF(p, o)                (*(float *)((u8 *)(p) + (o)))
#define PGIF(p, o)              ((GifTag *)((u8 *)(p) + (o)))
#define VIF_MSCNT               0x17000000
#define GS_TEX0_1               0x06
#define GS_TEX1_1               0x14
#define GS_TEST_1               0x47
#define GS_ZBUF_1               0x4e
#define CUBE_PANELS             96      /* 6 faces x 4 x 4 */
#define CUBE_FACE_SIDE          25600.0f

s32   g_cubeZWrite;                             /* 0x00462f10 0: the cube writes no depth */
/* the faces' normals and corners and an unused array: V4 arrays (the static initializer builds them with
   __construct_array and V4's constructor) */
V4    g_cubeFaceNormals[6];                     /* 0x00462f20 */
V4    g_cubeFaceVerts[6 * 25];                  /* 0x00462f80 each face's 5 x 5 corners */
static V4 s_unusedVecs[25];                     /* 0x004638e0 (not used) */
static void *s_field_463a70;                    /* 0x00463a70 freed by the dtor */
static s32 s_field_463a78;                      /* 0x00463a78 */
s32   g_cubeTessX = 3;                          /* 0x00404790 a panel's columns */
s32   g_cubeTessY = 2;                          /* 0x00404798 its rows */
s32   g_cubeTextured = 1;                       /* 0x004047a0 0: each level shown by size */
s32   g_cubeUseVU = 1;                          /* 0x004047a8 the panels tessellated by VU1 */
s32   g_cubeEnabled = 1;                        /* 0x004047b0 */

void  DrawableCube_FillPanelPacket(DrawableCube *self, u8 *pp, PSXTexMap *t);
void *DrawableCube_FetchLevel(DrawableCube *self, s32 face, s32 k);
void  DrawableCube_UpdateView(DrawableCube *self);

/* the GIF tag of a panel's strips (inlined): a textured Gouraud strip, fogged
   when the level is missing (as the original) */
static inline void Cubedraw_StripTag(GifTag *tag, s32 missing)
{
    GIFTAG_CLEAR(tag);
    tag->EOP = 1;
    tag->PRE = 1;
    tag->PRIM = (u64)missing << 5 | 0x1c;
    tag->FLG = GIF_PACKED;
    tag->NREG = 3;
    tag->REGS0 = GIF_REG_ST;
    tag->REGS1 = GIF_REG_RGBAQ;
    tag->REGS2 = GIF_REG_XYZF2;
}

/* 0x00123c90 (172 B) the comma-separated numbers of s into out[0], out[5],
   out[10]... (s cut in place) */
void Cubedraw_ParseList(char *s, s32 *out)
{
    Tokenizer tok;
    char *t;
    s32 i, k;

    Tokenizer_Set(&tok, s);
    k = 0;
    for (i = 0; i < 16; i++) {
        for (t = Tokenizer_Next(&tok, ","); t != NULL; t = Tokenizer_Next(&tok, ","), k++)
            out[5 * k] = atoi(t);
    }
}

/* 0x00123d40 (136 B) */
DrawableCube *DrawableCube_ctor(DrawableCube *self, int active)
{
    SearchableGameObject_ctor(&self->base, active);
    self->base.vptr = DRAWABLECUBE_VTABLE;
    BIT_OF(self->search.flags, 0, 0) = 1;
    BIT_OF(self->search.flags, 0, 1) = 1;
    self->cube = NULL;
    self->cubes = NULL;
    self->cubeIndex = 0;
    self->activeSequence = 0;
    self->sequences = NULL;
    self->sequenceCount = 0;
    self->cubeCount = 0;
    self->colorMapper = NULL;
    self->placement = NULL;
    return self;
}

/* 0x00123dd0 (96 B) SearchableGameObject's dtor (its vtable's slot 0,
   emitted here) */
GameObject *SearchableGameObject_dtor(GameObject *self, short flag)
{
    if (self != NULL) {
        self->vptr = SEARCHABLEGAMEOBJECT_VTABLE;
        GameObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00123e30 (480 B) vtable slot 0: the panels' lists and packets, the
   packets, the cubes and the placement freed */
DrawableCube *DrawableCube_dtor(DrawableCube *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = DRAWABLECUBE_VTABLE;
        for (i = 0; i < CUBE_PANELS; i++) {
            if (self->items[i] != NULL)
                DmaRenderItem_dtor(self->items[i], 1);
            if (self->panelPackets[i] != NULL)
                Mem_Free(self->panelPackets[i], kFile, 137);
        }
        if (self->mainPacket != NULL)
            Mem_Free(self->mainPacket, kFile, 139);
        if (self->endPacket != NULL)
            Mem_Free(self->endPacket, kFile, 140);
        if (s_field_463a70 != NULL)
            Mem_Free(s_field_463a70, kFile, 148);
        s_field_463a70 = NULL;
        s_field_463a78 = 0;
        if (self->colorMapper != NULL)
            VIRTUAL_CALL_AT(8, GO_SLOT_RELEASE, s32 (*)(void *))(
                self->colorMapper);
        for (i = 0; i < self->cubeCount; i++) {
            if (self->cubes[i] != NULL)
                VIRTUAL_CALL(self->cubes[i], vptr, GO_SLOT_RELEASE, s32 (*)(Cube *))(self->cubes[i]);
        }
        if (self->placement != NULL)
            SearchPlacement_dtor(self->placement, 1);
        if (self->cubes != NULL)
            Mem_FreeUntagged(self->cubes);
        if (self->sequences != NULL)
            Mem_FreeUntagged(self->sequences);
        if (self != NULL) {
            self->base.vptr = SEARCHABLEGAMEOBJECT_VTABLE;
            GameObject_dtor(&self->base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00124010 (1020 B) the cube file read: its colour maps (only the last
   kept, released after), its cubes (each at an offset), the panels'
   lists and packets made, the faces built, the sequences read; NULL
   (released) on failure */
DrawableCube *DrawableCube_Load(DrawableCube *self, const char *path)
{
    s32 off;
    s32 n, i, pos;
    s64 f;
    void *m;

    GameObject_Self(&self->base);
    f = File_Open(g_fileReader, path, "rb");
    if (f == -1) {
        VIRTUAL_CALL(self, base.vptr, GO_SLOT_RELEASE, s32 (*)(DrawableCube *))(self);
        return NULL;
    }
    if (Stream_Read(g_fileReader, f, &n, 4, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, f, &self->cubeCount, 4, 1) != 1)
        goto fail;
    for (i = 0; i < n; i++) {
        if (Stream_Read(g_fileReader, f, &off, 4, 1) != 1)
            goto fail;
        pos = File_Tell(g_fileReader, f);
        if (File_Seek(g_fileReader, f, off, 0) != 0)
            goto fail;
        if (self->colorMapper != NULL)
            VIRTUAL_CALL_AT(8, GO_SLOT_RELEASE, s32 (*)(void *))(
                self->colorMapper);
        m = Mem_New(0x18b18, kFile, 204);
        if (m != NULL)
            m = (__typeof__(m))ColorMapper_ctor((ColorMapper *)m, f);
        self->colorMapper = (__typeof__(self->colorMapper))m;
        if (File_Seek(g_fileReader, f, pos, 0) != 0)
            goto fail;
    }
    self->cubeIndex = 0;
    self->cubes = (Cube **)Mem_Alloc(self->cubeCount * 4, kFile, 212);
    for (i = 0; i < self->cubeCount; i++) {
        Cube *c;

        if (Stream_Read(g_fileReader, f, &off, 4, 1) != 1)
            goto fail;
        pos = File_Tell(g_fileReader, f);
        if (File_Seek(g_fileReader, f, off, 0) != 0)
            goto fail;
        m = Mem_New(sizeof(Cube), kFile, 219);
        if (m != NULL)
            m = (__typeof__(m))Cube_ctor((Cube *)m);
        c = (__typeof__(c))m;
        self->cubes[i] = Cube_Load(c, f, 0);
        if (self->cubes[i] == NULL || File_Seek(g_fileReader, f, pos, 0) != 0)
            goto fail;
    }
    for (i = 0; i < self->cubeCount; i++)
        DrawableCube_SetCube(self, self->cubes[i]);
    self->cubeIndex = 0;
    self->cube = self->cubes[self->cubeIndex];
    self->mainPacket = DrawableCube_MakeMainPacket(self);
    for (i = 0; i < CUBE_PANELS; i++) {
        m = Mem_New(sizeof(DmaRenderItem), kFile, 238);
        if (m != NULL)
            m = (__typeof__(m))DmaRenderItem_ctor((DmaRenderItem *)m);
        self->items[i] = (__typeof__(self->items[i]))m;
        if (self->items[i] == NULL)
            goto fail;
        self->panelPackets[i] = DrawableCube_MakePanelPacket(self);
        if (self->panelPackets[i] == NULL)
            goto fail;
    }
    self->endPacket = DrawableCube_MakeEndPacket(self);
    DrawableCube_BuildFaces(self);
    VIRTUAL_CALL_AT(8, GO_SLOT_RELEASE, s32 (*)(void *))(
        self->colorMapper);
    self->colorMapper = NULL;
    File_Close(g_fileReader, f);
    DrawableCube_LoadSequences(self, path);
    return self;
fail:
    VIRTUAL_CALL(self, base.vptr, GO_SLOT_RELEASE, s32 (*)(DrawableCube *))(self);
    return NULL;
}

/* 0x00124410 (1256 B) the ".acb" file beside path: the animation
   sequences (frames counted from 1 in the file), each face's panel
   mapping and each mapped panel's sequences */
void DrawableCube_LoadSequences(DrawableCube *self, const char *path)
{
    char name[0x110];
    char key[0x110];
    ParameterBlock pb;
    char list[0x110];
    char text[0x110];
    char seq[0x110];
    s32 j;
    CubeSequence *s;
    CubePanel *p;
    Tokenizer tok;
    char *e, *t;
    float begin;
    s32 i, k, n;

    strcpy(name, path);
    e = strrchr(name, '.');
    if (e != NULL)
        strcpy(e, ".acb");
    else
        strcat(name, ".acb");
    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, name, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return;
    }
    ParameterBlock_SelectSection(&pb, "Sequences");
    ParameterBlock_GetInt(&pb, "NumSequences", 0, &self->sequenceCount);
    if (self->sequenceCount < 1) {
        ParameterBlock_dtor(&pb, -1);
        return;
    }
    self->sequences = (CubeSequence *)Mem_Alloc(self->sequenceCount * sizeof(CubeSequence),
                                                kFile, 309);
    for (j = 0; j < self->sequenceCount; j++) {
        s = &self->sequences[j];
        snprintf(key, 0x104, "Sequence%d", j + 1);
        ParameterBlock_SelectSection(&pb, key);
        ParameterBlock_GetFloat(&pb, "StartFrame", 0.0f, &s->start);
        s->start -= 1.0f;
        ParameterBlock_GetFloat(&pb, "EndFrame", 0.0f, &s->end);
        s->end -= 1.0f;
        s->length = (s32)(s->end - s->start);
        ParameterBlock_GetFloat(&pb, "FramesPerSecond", 0.0f, &s->fps);
        ParameterBlock_GetFloat(&pb, "IdleTime", 0.0f, &s->idleTime);
        ParameterBlock_GetInt(&pb, "RandomStartChance", 100, &s->randomStart);
        ParameterBlock_GetFloat(&pb, "BeginTime", 0.0f, &begin);
        s->waited = begin;
        s->rollTimer = 1.0f;
        s->frame = 0.0f;
        BIT_OF(s->flags, 0, 0) = 0;
    }
    ParameterBlock_SelectSection(&pb, "CubeMapping");
    for (i = 0; i < 6; i++) {
        snprintf(text, 0x104, "Face%dMapping", i + 1);
        ParameterBlock_GetString(&pb, text, "", list, -1);
        Cubedraw_ParseList(list, &self->panels[i][0].map);
    }
    for (i = 0; i < 6; i++) {
        snprintf(text, 0x104, "Face%dMapping", i + 1);
        ParameterBlock_GetString(&pb, text, "", list, -1);
        Cubedraw_ParseList(list, &self->panels[i][0].map);
    }
    for (i = 0; i < 6; i++) {
        for (k = 0; k < 16; k++) {
            p = &self->panels[i][k];
            if (p->map == 0)
                continue;
            snprintf(key, 0x104, "Panel%d", p->map);
            ParameterBlock_SelectSection(&pb, key);
            ParameterBlock_GetString(&pb, "SequenceList", "", seq, -1);
            p->count = 0;
            if (strcmp(seq, "") == 0)
                continue;
            Tokenizer_Set(&tok, seq);
            for (t = Tokenizer_Next(&tok, ","); t != NULL; t = Tokenizer_Next(&tok, ","), p->count++) {
                p->seqs[p->count] = atoi(t) - 1;
                s = &self->sequences[p->seqs[p->count]];
                for (n = (s32)s->start; (float)n < s->end; n++)
                    ;                                   /* (an empty loop) */
            }
        }
    }
    ParameterBlock_dtor(&pb, -1);
}

/* 0x00124900 (12 B) */
void Cubedraw_SetZWrite(s32 on)
{
    g_cubeZWrite = on;
}

/* 0x00124910 (12 B) */
void Cubedraw_SetUseVU(s32 on)
{
    g_cubeUseVU = on;
}

/* 0x00124920 (1044 B) the packet drawn first: the TEST register, the view
   constants (the cube's position), the colours and the GIF tags of the
   fans, then BASE/OFFSET for the panels */
u8 *DrawableCube_MakeMainPacket(DrawableCube *self)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, 0x340, kFile, 418);
    u32 *p;
    GifTag *g;
    s32 i;

    memset(tag, 0, 0x340);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(2, 0x320);
    g = (GifTag *)(p + 4);
    *(VU0Qword *)(g) = 0;
    g->FLG = GIF_PACKED;
    g->EOP = 1;
    g->NREG = 1;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    ((u64 *)p)[4] = 0x5000c;                     /* depth test on, alpha test off */
    ((u64 *)p)[5] = GS_TEST_1;
    p[0xc] = VIF_MSCAL(0);
    p[0xf] = VIF_UNPACK_V4_32(0x2a, 0);
    ((float *)p)[0x10] = 1.0f;
    ((float *)p)[0x15] = 1.0f;
    ((float *)p)[0x1a] = 1.0f;
    ((float *)p)[0x1c] = self->cube->vectors[0].x;
    ((float *)p)[0x1d] = self->cube->vectors[0].y;
    ((float *)p)[0x1e] = self->cube->vectors[0].z;
    ((float *)p)[0x1f] = 1.0f;
    ((float *)p)[0x60] = 1.0f;
    ((float *)p)[0x65] = 1.0f;
    ((float *)p)[0x6a] = 1.0f;
    ((float *)p)[0x6f] = 1.0f;
    for (i = 0; i < 4; i++) {                   /* the corners' colour */
        ((float *)p)[0x76 + i * 4] = 127.0f;
        ((float *)p)[0x75 + i * 4] = 127.0f;
        ((float *)p)[0x74 + i * 4] = 127.0f;
    }
    g = (GifTag *)(p + 0x98);
    *(VU0Qword *)(g) = 0;
    g->EOP = 1;
    g->PRE = 1;
    g->PRIM = 0x1d;                             /* a fan: Gouraud, textured */
    g->FLG = GIF_PACKED;
    g->NREG = 3;
    g->REGS0 = GIF_REG_ST;
    g->REGS1 = GIF_REG_RGBAQ;
    g->REGS2 = GIF_REG_XYZF2;
    g->NLOOP = 5;
    for (i = 0; i < 2; i++) {
        g = (GifTag *)(p + 0x9c + i * 8);
        *(VU0Qword *)(g) = 0;
        g->NLOOP = 1;
        g->EOP = 1;
        g->PRE = 1;
        g->FLG = GIF_PACKED;
        g->NREG = 1;
        g->REGS0 = GIF_REG_NOP;
        p[0xa3 + i * 8] = SCE_GS_NOP;
    }
    for (i = 0; i < 2; i++) {                   /* two quadwords cleared, w first */
        p[0xaf + i * 4] = 0;
        p[0xae + i * 4] = 0;
        p[0xad + i * 4] = 0;
        p[0xac + i * 4] = 0;
    }
    p[0xb4] = 6;
    p[0xb7] = 0;
    p[0xbb] = VIF_UNPACK_V4_32(2, 0x2b);
    p[0xc4] = VIF_MSCAL(0x10);
    p[0xc5] = VIF_FLUSHE;
    p[0xc6] = VIF_BASE(0x99);
    p[0xc7] = VIF_OFFSET(0x1b3);
    INIT_REF_TAG(tag, 0x33);
    return (u8 *)tag;
}

/* 0x00124d40 (580 B) a panel's packet: its texture, the depth buffer (and
   depth writes when g_cubeZWrite) and TEX1, the view constants */
u8 *DrawableCube_MakePanelPacket(DrawableCube *self)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, 0xd0, kFile, 587);
    u32 *p;
    GifTag *g;

    memset(tag, 0, 0xd0);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(4, 0x320);
    g = (GifTag *)(p + 4);
    *(VU0Qword *)(g) = 0;
    g->FLG = GIF_PACKED;
    g->EOP = 1;
    g->NREG = 3;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    g->REGS1 = GIF_REG_AD;
    g->REGS2 = GIF_REG_AD;
    ((u64 *)p)[5] = GS_TEX0_1;
    ((u64 *)p)[6] = (u64)(s64)PSXVideoCard_GetZbp(g_videoCard) | (u64)(s64)PSXVideoCard_GetZpsm(g_videoCard) << 24 |
                    (u64)(s64)(g_cubeZWrite ? 0 : 1) << 32;
    ((u64 *)p)[7] = GS_ZBUF_1;
    ((u64 *)p)[8] = 0x120;
    ((u64 *)p)[9] = GS_TEX1_1;
    p[0x14] = VIF_MSCAL(0);
    p[0x17] = VIF_UNPACK_V4_32(4, 0);
    ((float *)p)[0x18] = 1.0f;
    ((float *)p)[0x1d] = 1.0f;
    ((float *)p)[0x22] = 1.0f;
    ((float *)p)[0x24] = self->cube->vectors[0].x;
    ((float *)p)[0x25] = self->cube->vectors[0].y;
    ((float *)p)[0x26] = self->cube->vectors[0].z;
    ((float *)p)[0x27] = 1.0f;
    p[0x28] = VIF_MSCAL(0x10);
    p[0x29] = VIF_FLUSHE;
    p[0x2a] = VIF_BASE(0x99);
    p[0x2b] = VIF_OFFSET(0x1b3);
    INIT_REF_TAG(tag, 0xc);
    return (u8 *)tag;
}

/* 0x00124f90 (372 B) the packet drawn last: the depth buffer restored */
u8 *DrawableCube_MakeEndPacket(DrawableCube *self)
{
    DmaTag *tag = (DmaTag *)Mem_AllocAligned(0x40, 0x50, kFile, 664);
    u32 *p;
    GifTag *g;

    memset(tag, 0, 0x50);
    p = (u32 *)(tag + 1);
    p[0] = VIF_FLUSH;
    p[1] = VIF_BASE(0);
    p[2] = VIF_OFFSET(0);
    p[3] = VIF_UNPACK_V4_32(2, 0x320);
    g = (GifTag *)(p + 4);
    *(VU0Qword *)(g) = 0;
    g->FLG = GIF_PACKED;
    g->EOP = 1;
    g->NREG = 1;
    g->NLOOP = 1;
    g->REGS0 = GIF_REG_AD;
    ((u64 *)p)[4] = (u64)(s64)PSXVideoCard_GetZbp(g_videoCard) |
                    (u64)(s64)PSXVideoCard_GetZpsm(g_videoCard) << 24;
    ((u64 *)p)[5] = GS_ZBUF_1;
    p[12] = VIF_MSCAL(0);
    p[13] = VIF_FLUSHE;
    INIT_REF_TAG(tag, 4);
    return (u8 *)tag;
}

/* the same from the tessellation counts read by the caller (one switch:
   faces 0 and 2 in x, 1 and 3 in z, 4 and 5 in y) (inlined) */
static inline s32 Cubedraw_PanelStepsT(const float *v, s32 face, s32 tx, s32 ty, float *dx, float *dy,
                                       float *dz)
{
    *dx = *dy = *dz = 0.0f;
    switch (face) {
    case 0:
    case 2:
        *dx = (v[6] - v[0]) / (float)tx;
        *dy = (v[31] - v[1]) / (float)ty;
        return 0;
    case 1:
    case 3:
        *dz = (v[8] - v[2]) / (float)tx;
        *dy = (v[31] - v[1]) / (float)ty;
        return 1;
    }
    *dx = (v[6] - v[0]) / (float)tx;
    *dz = (v[32] - v[2]) / (float)ty;
    return 2;
}


/* a position in a table of floats */
static inline void SetXYZ(float *p, float x, float y, float z)
{
    p[0] = x;
    p[1] = y;
    p[2] = z;
}

/* 0x00125110 (1116 B) the six faces' 5 x 5 corners (at +-25600, the
   texture's quarters), their normals, each panel's list built from its
   corner (missing levels fogged), the corners kept */
int DrawableCube_BuildFaces(DrawableCube *self)
{
    float v[25][6];
    s32 face, row, col, missing;
    s32 k, n, j;

    n = 0;
    for (face = 0; face < 6; face++) {
        for (row = 0, j = 0; row < 5; row++) {
            for (col = 0; col < 5; col++, j++) {
                switch (face) {
                case 0:
                    SetXYZ(v[j], (float)((s32)((u32)col << 7) - 0x100) * 100.0f, (float)(0x100 - (s32)((u32)row << 7)) * 100.0f, CUBE_FACE_SIDE);
                    g_cubeFaceNormals[face].y = 0.0f;
                    g_cubeFaceNormals[face].x = 0.0f;
                    g_cubeFaceNormals[face].z = -1.0f;
                    break;
                case 1:
                    SetXYZ(v[j], -CUBE_FACE_SIDE, (float)(0x100 - (s32)((u32)row << 7)) * 100.0f, (float)((s32)((u32)col << 7) - 0x100) * 100.0f);
                    g_cubeFaceNormals[face].y = 0.0f;
                    g_cubeFaceNormals[face].z = 0.0f;
                    g_cubeFaceNormals[face].x = 1.0f;
                    break;
                case 2:
                    SetXYZ(v[j], (float)(0x100 - (s32)((u32)col << 7)) * 100.0f, (float)(0x100 - (s32)((u32)row << 7)) * 100.0f, -CUBE_FACE_SIDE);
                    g_cubeFaceNormals[face].y = 0.0f;
                    g_cubeFaceNormals[face].x = 0.0f;
                    g_cubeFaceNormals[face].z = 1.0f;
                    break;
                case 3:
                    SetXYZ(v[j], CUBE_FACE_SIDE, (float)(0x100 - (s32)((u32)row << 7)) * 100.0f, (float)(0x100 - (s32)((u32)col << 7)) * 100.0f);
                    g_cubeFaceNormals[face].y = 0.0f;
                    g_cubeFaceNormals[face].z = 0.0f;
                    g_cubeFaceNormals[face].x = -1.0f;
                    break;
                case 4:
                    SetXYZ(v[j], (float)((s32)((u32)col << 7) - 0x100) * 100.0f, CUBE_FACE_SIDE, (float)((s32)((u32)row << 7) - 0x100) * 100.0f);
                    g_cubeFaceNormals[face].z = 0.0f;
                    g_cubeFaceNormals[face].x = 0.0f;
                    g_cubeFaceNormals[face].y = -1.0f;
                    break;
                case 5:
                    SetXYZ(v[j], (float)((s32)((u32)col << 7) - 0x100) * 100.0f, -CUBE_FACE_SIDE, (float)(0x100 - (s32)((u32)row << 7)) * 100.0f);
                    g_cubeFaceNormals[face].z = 0.0f;
                    g_cubeFaceNormals[face].x = 0.0f;
                    g_cubeFaceNormals[face].y = 1.0f;
                    break;
                }
                *(s32 *)&v[j][3] = -1;
                v[j][4] = (float)col / 4.0f;
                v[j][5] = (float)row / 4.0f;
            }
        }
        for (k = 0, row = 0; row < 4; row++, k++) {
            for (col = 0; col < 4; col++, k++, n++) {
                DmaRenderItem *item = self->items[n];

                missing = 1;
                if ((self->cube->faces[face].mask & 1 << (row * 4 + col)) > 0)
                    missing = 0;
                if (g_cubeUseVU != 0)
                    DrawableCube_BuildPanelVU(self, item,
                                              v[k], missing, face);
                else
                    DrawableCube_BuildPanel(self, item,
                                            v[k], missing, face);
            }
        }
        for (k = 0; k < 25; k++) {
            memcpy(&g_cubeFaceVerts[face * 25 + k], v[k], 12);
            g_cubeFaceVerts[face * 25 + k].w = 1.0f;
        }
    }
    return 1;
}

/* 0x00125570 (1000 B) a panel's list for VU1 to tessellate: its strips'
   tag, its two opposite corners (with the face's axis), the texture
   inset, the steps and the counts */
void DrawableCube_BuildPanelVU(DrawableCube *self, DmaRenderItem *it, const float *v,
                               s32 missing, s32 face)
{
    GifTag tag;
    float dx, dy, dz;
    s32 axis;
    s32 tx, ty, nloop;
    const float *p, *corner;
    struct {
        float x, y, z;
        s32 w;
    } q;

    Cubedraw_StripTag(&tag, missing);
    DmaRenderItem_Init(it, 1, 0x80);
    ty = g_cubeTessY;
    tx = g_cubeTessX;
    nloop = (tx + 1) * 2;
    p = v;
    dx = dy = dz = 0.0f;
    switch (face) {
    case 0:
    case 2:
        axis = 0;
        dx = (v[6] - v[0]) / (float)tx;
        v += 30;
        dy = (v[1] - p[1]) / (float)ty;
        break;
    case 1:
    case 3:
        axis = 1;
        dz = (v[8] - v[2]) / (float)tx;
        v += 30;
        dy = (v[1] - p[1]) / (float)ty;
        break;
    default:
        axis = 2;
        dx = (v[6] - v[0]) / (float)tx;
        v += 30;
        dz = (v[2] - p[2]) / (float)ty;
        break;
    }
    corner = v + 6;
    DmaRenderItem_AddWord(it, VIF_FLUSH);
    DmaRenderItem_BeginBlock(it, 0, 0xc);
    tag.NLOOP = nloop;
    DmaRenderItem_AddQword(it, &tag);
    DmaRenderItem_EndBlock(it);
    DmaRenderItem_BeginBlock(it, -1, 0xc);
    q.x = p[0];
    q.y = p[1];
    q.z = p[2];
    q.w = axis;
    DmaRenderItem_AddAD(it, (const u64 *)&q);
    q.x = corner[0];
    q.y = corner[1];
    q.z = corner[2];
    q.w = axis;
    DmaRenderItem_AddAD(it, (const u64 *)&q);
    q.x = 0.03125f;
    q.y = 0.03125f;
    q.z = 0.0f;
    q.w = 0;
    DmaRenderItem_AddAD(it, (const u64 *)&q);
    q.x = dx;
    q.y = dy;
    q.z = dz;
    q.w = 0;
    DmaRenderItem_AddAD(it, (const u64 *)&q);
    q.x = 0.9375f / (float)tx;
    q.y = 0.9375f / (float)ty;
    *(s32 *)&q.z = tx;
    q.w = ty;
    DmaRenderItem_AddAD(it, (const u64 *)&q);
    DmaRenderItem_EndBlock(it);
    DmaRenderItem_AddWord(it, VIF_MSCNT);
    DmaRenderItem_Close(it);
}

/* 0x00125960 (1648 B) a panel's list tessellated here: per row a strip of
   positions (w 0xe) and their texture coordinates (V2-32) */
void DrawableCube_BuildPanel(DrawableCube *self, DmaRenderItem *it, const float *v, s32 missing,
                             s32 face)
{
    GifTag tag;
    float dx, dy, dz, du, dv;
    s32 row, col;
    struct {
        float x, y, z;
        s32 w;
    } q;
    float uv[2];
    s32 tx, ty, nloop;

    Cubedraw_StripTag(&tag, missing);
    DmaRenderItem_Init(it, 1, 0x80);
    ty = g_cubeTessY;
    tx = g_cubeTessX;
    nloop = (tx + 1) * 2;
    Cubedraw_PanelStepsT(v, face, tx, ty, &dx, &dy, &dz);
    du = 0.9375f / (float)tx;
    dv = 0.9375f / (float)ty;
    for (row = 0; row < ty; row++) {
        DmaRenderItem_BeginBlock(it, 0, 0xc);
        tag.NLOOP = nloop;
        DmaRenderItem_AddQword(it, &tag);
        DmaRenderItem_EndBlock(it);
        DmaRenderItem_BeginBlock(it, -1, 0xc);
        for (col = 0; col < tx + 1; col++) {
            switch (face) {
            case 0:
            case 2:
                q.x = v[0] + dx * (float)col;
                q.y = v[1] + dy * (float)row;
                q.z = v[2];
                q.w = 0xe;
                DmaRenderItem_AddAD(it, (const u64 *)&q);
                q.x = v[0] + dx * (float)col;
                q.y = v[1] + dy * (float)(row + 1);
                q.z = v[2];
                q.w = 0xe;
                DmaRenderItem_AddAD(it, (const u64 *)&q);
                break;
            case 1:
            case 3:
                q.x = v[0];
                q.y = v[1] + dy * (float)row;
                q.z = v[2] + dz * (float)col;
                q.w = 0xe;
                DmaRenderItem_AddAD(it, (const u64 *)&q);
                q.x = v[0];
                q.y = v[1] + dy * (float)(row + 1);
                q.z = v[2] + dz * (float)col;
                q.w = 0xe;
                DmaRenderItem_AddAD(it, (const u64 *)&q);
                break;
            default:
                q.x = v[0] + dx * (float)col;
                q.y = v[1];
                q.z = v[2] + dz * (float)row;
                q.w = 0xe;
                DmaRenderItem_AddAD(it, (const u64 *)&q);
                q.x = v[0] + dx * (float)col;
                q.y = v[1];
                q.z = v[2] + dz * (float)(row + 1);
                q.w = 0xe;
                DmaRenderItem_AddAD(it, (const u64 *)&q);
                break;
            }
        }
        DmaRenderItem_EndBlock(it);
        DmaRenderItem_BeginBlock(it, nloop * 2 + 1, 4);
        for (col = 0; col < tx + 1; col++) {
            uv[0] = du * (float)col + 0.03125f;
            uv[1] = dv * (float)row + 0.03125f;
            DmaRenderItem_AddWords(it, uv, 2);
            uv[1] += dv;
            DmaRenderItem_AddWords(it, uv, 2);
        }
        DmaRenderItem_EndBlock(it);
        DmaRenderItem_AddWord(it, VIF_MSCNT);
    }
    DmaRenderItem_Close(it);
}

/* 0x00125fd0 (40 B) cube made the current one, its missing levels loaded */
int DrawableCube_SetCube(DrawableCube *self, Cube *cube)
{
    self->cube = cube;
    Cube_LoadMissing(self->cube, self->colorMapper);
    return 1;
}

/* ============================== drawing (part 2) */

#define CAM_F(off)              CAM_F32(g_renderer->camera, off)
#define NT_OBJECT(t, id)        ((t)->entries[id].object)

static s32 s_rebuild;                           /* 0x00462f00 the faces rebuilt each frame */
static s32 s_testSize;                          /* 0x00462f08 the size test texture's side */
static Vec4 s_model[4];                         /* 0x00463a80 the cube's position */
static Vec4 s_modelView[4];                     /* 0x00463ac0 */

/* 0x00126000 (100 B) a face turned towards the view: its normal against
   the view direction, within an allowance for the camera's angle */
int DrawableCube_FaceFacing(DrawableCube *self, Camera *cam, const Vec4 *dir, const Vec4 *n)
{
    float limit = 0.00461538f * (CAM_F32(cam, 0x1e0) - 10.0f);
    float d = VU0_DOT3(dir, n);  /* (VU0) */

    if (d > limit)
        return 0;
    return 1;
}

/* 0x00126070 (964 B) the panels in view found: for each face turned to the
   camera, its 25 corners clipped and each panel whose four corners are not
   all out on one side marked visible (a model shown, a texture's level
   range clamped to 8) */
void DrawableCube_UpdateView(DrawableCube *self)
{
    V4 dir, unused;
    Vec4 rel;
    u32 clip[25];
    Camera *cam;
    CubeFace *f;
    s32 face, k, i;
    u32 m;

    dir.x = CAM_F(0xc8);
    dir.y = CAM_F(0xd8);
    dir.z = CAM_F(0xe8);
    cam = g_renderer->camera;
    {
        Vec4 t_;
        VEC4_SET(&t_, self->cube->vectors[0].x - CAM_F32(cam, 0x180), self->cube->vectors[0].y - CAM_F32(cam, 0x184), self->cube->vectors[0].z - CAM_F32(cam, 0x188), 1.0f);
        rel = t_;
    }
    (void)rel;
    VU0_IDENTITY(s_model);
    s_model[0].x = 1.0f;
    s_model[1].y = 1.0f;
    s_model[2].z = 1.0f;
    s_model[3].x = self->cube->vectors[0].x;
    s_model[3].y = self->cube->vectors[0].y;
    s_model[3].z = self->cube->vectors[0].z;
    VU0_MATMUL(s_modelView, s_model, (const Vec4 *)((u8 *)g_renderer->camera + 0x100));    /* model x camera */
    for (face = 0; face < 6; face++) {
        self->cube->faces[face].visible = 0;      /* the panels visible */
        if (!DrawableCube_FaceFacing(self, g_renderer->camera, &dir, &g_cubeFaceNormals[face]))
            continue;
        {
            const Vec4 *v = &g_cubeFaceVerts[face * 25];
            u32 *c = clip;

            for (k = 0; k < 25; k++) {
                Culler_Project(g_culler, g_renderer->camera, s_modelView, v, NULL, c);
                v++;
                c++;
            }
        }
        for (k = 0; k < 16; k++) {
            i = k + k / 4;
            m = ~0x10;
            m &= clip[i];
            m &= clip[i + 1];
            m &= clip[i + 6];
            m &= clip[i + 5];
            if (m)
                continue;
            self->cube->faces[face].visible |= 1 << k;
            if (self->cube->format == 0x2b) {
                u8 *o = (u8 *)self->cube->faces[face].levels[k];

                if (o != NULL)
                    BIT_OF(o[0x151], 0, 0) = 1;
            } else {
                u8 *t = (u8 *)self->cube->faces[face].levels[k];

                if (t != NULL) {
                    if (!(8.0f <= *(float *)(t + 0x1c)))
                        *(float *)(t + 0x1c) = 8.0f;
                    if (8.0f < *(float *)(t + 0x20) ||
                        !(*(float *)(t + 0x20) <= *(float *)(t + 0x1c)))
                        *(float *)(t + 0x20) = 8.0f;
                }
            }
        }
    }
}

/* 0x00126440 (688 B) vtable slot 12 (Tick): the sequences run - while none
   plays, each waits out its idle time, then once a second rolls its chance
   to start; the playing one advances and stops at its end */
int DrawableCube_Tick(DrawableCube *self, float dt)
{
    CubeSequence *s;
    s32 i, idle, chance;

    if (self->sequences == NULL)
        return GameObject_Tick(&self->base, dt);
    idle = 1;
    for (i = 0; i < self->sequenceCount; i++) {
        s = &self->sequences[i];
        if ((s->flags & 1) == 1)
            idle = 0;
        else
            s->waited += dt;
    }
    if (idle) {
        for (i = 0; i < self->sequenceCount; i++) {
            s = &self->sequences[i];
            if (s->waited <= s->idleTime)
                continue;
            if (s->rollTimer >= 1.0f) {
                s->rollTimer = 0.0f;
                chance = Random_Range(0, 100);
                if (chance < s->randomStart) {
                    BIT_OF(s->flags, 0, 0) = 1;
                    self->activeSequence = i;
                    break;
                }
            } else {
                s->rollTimer += dt;
            }
        }
    } else {
        s = &self->sequences[self->activeSequence];
        s->frame += dt * s->fps;
        if (!(s->frame <= s->end - s->start)) {
            s->frame = 0.0f;
            s->waited = 0.0f;
            BIT_OF(s->flags, 0, 0) = 0;
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* the microprogram id of the table made the renderer's (inlined) */
static inline void Cube_SetProgram(s32 id)
{
    Dma_SetMicroProgram(g_renderer, (void *)NT_OBJECT(g_microProgramTable, id));
}

/* 0x001266f0 (1540 B) vtable slot 16 (Render3D): the microprogram (a nop
   loop, VU1 tessellation or the plain strips), the view constants in the
   main packet, then each visible panel whose level is in the file - its
   texture made resident and set, its packet and strips - and the end
   packet; the renderer synced */
#pragma opt_strength_reduction off
#pragma opt_loop_invariants off
#pragma opt_propagation off
int DrawableCube_Render3D(DrawableCube *self)
{
    Camera *cam;
    PSXTexMap *t;
    s32 face, k, n, i;
    Vec4 *p;

    if (g_cubeEnabled == 0)
        return 1;
    if (g_terrainSync != 0) {
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    static s32 s_unused00 = -1;                 /* 0x00463b00, guarded */
    static s32 s_subdiv = NamedTable_Find(g_microProgramTable, "CubeSubdiv", 1);
                                                /* 0x00463b08, guarded */
    static s32 s_diffuse = NamedTable_Find(g_microProgramTable, "Diffuse", 1);
                                                /* 0x00463b10, guarded */
    static s32 s_stripUnlit = NamedTable_Find(g_microProgramTable, "StripUnlitCode", 1);
                                                /* 0x00463b18, guarded */
    static s32 s_nopLoop = NamedTable_Find(g_microProgramTable, "NopLoop", 1);
                                                /* 0x00463b20, guarded */

    (void)s_unused00;
    (void)s_diffuse;
    Dma_SetMicroProgram(g_renderer, (void *)TriStripPrologue);
    if (g_vuNopLoop != 0)
        Cube_SetProgram(s_nopLoop);
    else if (g_cubeUseVU != 0)
        Cube_SetProgram(s_subdiv);
    else
        Cube_SetProgram(s_stripUnlit);
    cam = g_renderer->camera;
    p = (Vec4 *)((u8 *)self->mainPacket + 0x80);
    p->x = self->cube->vectors[0].x;
    p->y = self->cube->vectors[0].y;
    p->z = self->cube->vectors[0].z;
    p->w = 1.0f;
    p++;
    asm {
        lq $t0, 672(cam)
        lq $t1, 688(cam)
        lq $t2, 704(cam)
        lq $t3, 720(cam)
        sq $t0, 0(p)
        sq $t1, 16(p)
        sq $t2, 32(p)
        sq $t3, 48(p)
    }
    p += 4;
    asm {
        lq $t0, 128(cam)
        lq $t1, 144(cam)
        lq $t2, 160(cam)
        lq $t3, 176(cam)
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
    p = (Vec4 *)((u8 *)self->mainPacket + 0x250);
    p->x = CAM_F32(cam, 0x180);
    p->y = CAM_F32(cam, 0x184);
    p->z = CAM_F32(cam, 0x188);
    p->w = 1.0f;
    asm { addiu p, p, 16 }
    p->x = 1.9999999e-05f;                      /* (0x37a7c5ac) */
    p->y = -16.0f;
    p->z = g_renderer->vuConstZ;
    p->w = *(float *)((u8 *)g_renderer + 0xc0);
    p = (Vec4 *)((u8 *)self->mainPacket + 0x300);
    p->x = CAM_F32(cam, 0x140);
    p->y = CAM_F32(cam, 0x154);
    p->z = CAM_F32(cam, 0x168);
    p->w = CAM_F32(cam, 0x344);
    asm { addiu p, p, 16 }
    p->x = CAM_F32(cam, 0x170);
    p->y = CAM_F32(cam, 0x174);
    p->z = CAM_F32(cam, 0x178);
    p->w = CAM_F32(cam, 0x348);
    Dma_AddRef(g_renderer, self->mainPacket, 1);
    n = 0;
    for (face = 0; face < 6; face++) {
        for (k = 0; k < 16; k++, n++) {
            __typeof__(self->panelPackets[0]) pk;

            if (!(self->cube->faces[face].visible & 1 << k) || !(self->cube->faces[face].mask & 1u << k))
                continue;
            {
                PSXTexMap *tex = (PSXTexMap *)DrawableCube_FetchLevel(self, face, k);
                if (g_cubeTextured == 0) {
                    switch (s_testSize) {
                    default:
                    case 0x20:
                        i = 0;
                        break;
                    case 0x40:
                        i = 1;
                        break;
                    case 0x80:
                        i = 2;
                        break;
                    case 0x100:
                        i = 3;
                        break;
                    }
                    tex = (PSXTexMap *)NT_OBJECT(g_textureTable, i);
                    *(float *)((u8 *)tex + 0x1c) = 10.0f;
                }
                PSXTextureMapManager_AddDraw(g_textureCache, tex);
                PSXTextureMapManager_FlushLists(g_textureCache);
                pk = ((__typeof__(self->panelPackets[0]) *)self->panelPackets)[n];
                DrawableCube_FillPanelPacket(self, pk, tex);
            }
            Dma_AddRef(g_renderer, pk, 1);
            Dma_AddTag(g_renderer, self->items[(u32)n]);
        }
    }
    Dma_AddRef(g_renderer, self->endPacket, 1);
    if (g_terrainSync == 0)
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 0);
    if (g_terrainSync != 0) {
        static s32 s_unused28 = -1;         /* 0x00463b28, guarded */

        (void)s_unused28;
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
        VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    } else {
        VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 0);
    }
    return 1;
}
#pragma opt_strength_reduction reset
#pragma opt_loop_invariants reset
#pragma opt_propagation reset


/* 0x00126d00 (172 B) a panel's packet given its texture (TEX0, with
   colour) and the cube's position */
void DrawableCube_FillPanelPacket(DrawableCube *self, u8 *pp, PSXTexMap *t)
{
    u8 *q = pp + 0x30;
    TexLevel *lvl = PSXTexMap_GetLevel(t);

    *(u64 *)q = (u64)t->tbp | (u64)lvl->tbw << 14 | 0x200000ull | (u64)lvl->tw << 26 |
                (u64)lvl->th << 30 | 4ull << 32;
    PF(q, 0x70) = self->cube->vectors[0].x;
    PF(q, 0x74) = self->cube->vectors[0].y;
    PF(q, 0x78) = self->cube->vectors[0].z;
    PF(q, 0x7c) = 1.0f;
}

/* 0x00126db0 (328 B) a panel's level now: the current cube's, or, while a
   sequence mapped to the panel plays, that frame's cube's (the current's
   when that one lacks it) */
void *DrawableCube_FetchLevel(DrawableCube *self, s32 face, s32 k)
{
    CubePanel *p;
    CubeSequence *s;
    void *t;
    s32 i, n;

    if (self->sequences == NULL)
        return self->cube->faces[face].levels[k];
    p = &self->panels[face][k];
    if (p->map != 0) {
        s = &self->sequences[self->activeSequence];
        for (i = 0; i < p->count; i++) {
            if ((s->flags & 1) && p->seqs[i] == self->activeSequence) {
                FTOI_STORE_S(n, s->frame + s->start);
                t = self->cubes[n]->faces[face].levels[k];
                t = (t == NULL) ? self->cube->faces[face].levels[k] : t;
                return t;
            }
        }
    }
    return self->cube->faces[face].levels[k];
}

/* 0x00126f00 (152 B) vtable slot 14 (PrepareGeom): (the faces rebuilt when
   asked) the panels in view found */
int DrawableCube_PrepareGeom(DrawableCube *self)
{
    if (g_cubeEnabled == 0)
        return 1;
    static s32 s_unused30 = -1;                 /* 0x00463b30, guarded */
    static s32 s_unused38 = -1;                 /* 0x00463b38, guarded */

    (void)s_unused30;
    (void)s_unused38;
    if (s_rebuild != 0)
        DrawableCube_BuildFaces(self);
    DrawableCube_UpdateView(self);
    return 1;
}

/* 0x00126fa0 (32 B) vtable slot 23 (KeyDown) */
int DrawableCube_KeyDown(DrawableCube *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b) != 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041e388 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041e3a0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041e3b8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041e3c8 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x0041e3f0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x0041e410 */
static const void *DrawableCube_typeinfo_bases[] = {         /* 0x0041e420 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *DrawableCube_typeinfo[2] = { "DrawableCube", DrawableCube_typeinfo_bases };        /* 0x0041e448 */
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
void *DrawableCube_vtable[] = {               /* 0x00451fa0 */
    (void *)DrawableCube_typeinfo, 0, (void *)DrawableCube_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)DrawableCube_Tick, (void *)GameObject_Slot13,
    (void *)DrawableCube_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)DrawableCube_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)DrawableCube_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *SearchableGameObject_vtable[] = {       /* 0x00452020 */
    (void *)SearchableGameObject_typeinfo, 0, (void *)SearchableGameObject_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
