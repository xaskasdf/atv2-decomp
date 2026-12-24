/* Cube.cpp - curated reconstruction of TU "Cube.cpp" (0x1231b0-0x123c8f,
 * asserts at 0x41e1b0): Cube (see curated/sky_cube.h), a cube's six faces
 * read from its file - a header, then each face's levels, loaded one at a
 * time (as textures, or as models in format 0x2b) and the missing ones
 * streamed in later. ControlInterface.cpp ends before it; Cubedraw.cpp
 * (DrawableCube) follows at 0x123c90.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/sky_cube.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/data_access.h"        /* File_Tell, File_Seek */
#include "curated/renderable_object.h"  /* RO_SLOT_LOAD_STREAM */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462e80 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462e90 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00462ea0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00462eb0 (not used) */

extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *node, int active);  /* 0x001b10d0 */
extern PSXTexMap *PSXTexMap_ctor(PSXTexMap *self, s32 add);                     /* 0x00159910 */
extern int   Tex_0016bbe0(u32 format);                                          /* 0x0016bbe0 */
extern s32   Tex_FormatBits(u32 format);                                        /* 0x0016bb30 */
extern s32   Tex_FormatLayout(u32 format);                                      /* 0x0016bc80 */
extern int   Texture_ConvertFormat(s32 *format);                                /* 0x0016be70 */
extern s64   __moddi3(s64 a, s64 b);                                            /* 0x003b3238 */
extern s32   g_texSequential;                   /* 0x00489000 */

static const char kFile[] = "Cube.cpp";

#define CUBE_VTABLE             (Cube_vtable)
#define CUBE_FORMAT_MODELS      0x2b
#define CUBE_SECTOR             0x800
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define PSXTEXMAP_SLOT_0x38     0x38    /* 14 (this, 1, 0, 0) after the load */
#define STREAM(file)            ((void *)(u32)(file))


/* 0x001231b0 (104 B) a level's side from its 2-bit code (codes: 4 levels
   to a byte) */
s32 Cube_LevelSize(u32 codes, s32 shift, s32 byte)
{
    switch (((s32)codes >> (shift * 2)) >> (byte * 8) & 3) {
    case 0:
        return 0x200;
    case 1:
        return 0x40;
    case 2:
        return 0x80;
    case 3:
        return 0x100;
    }
    return 0;
}

/* 0x00123220 (108 B) the file moved on to the next sector */
void Cube_AlignToSector(s64 file)
{
    s32 pad = CUBE_SECTOR - File_Tell(g_fileReader, file) % CUBE_SECTOR;

    if (pad != CUBE_SECTOR)
        File_Seek(g_fileReader, file, pad, 1);
}

/* 0x00123290 (296 B) everything cleared */
void Cube_Clear(Cube *self)
{
    s32 i, k;

    self->dataStart = 0;
    self->file = -1;
    self->format = 0;
    self->flags = 0;
    self->field_4e = 0xffff;
    self->vectors[0] = s_origin;
    self->vectors[1] = s_origin;
    self->vectors[2] = s_origin;
    for (i = 0; i < 6; i++) {
        self->faces[i].sizeCodes = 0;
        self->faces[i].mask = 0;
        self->faces[i].field_6 = 0;
        for (k = 0; k < 16; k++) {
            self->faces[i].levels[k] = NULL;
            self->faces[i].offsets[k] = 0;
            self->faces[i].field_88[k] = 0xffff;
            self->faces[i].field_a8[k] = -1;
        }
        self->faces[i].field_f0.x = 0.0f;
        self->faces[i].field_f0.y = 0.0f;
        self->faces[i].field_f0.z = 0.0f;
    }
}

/* 0x001233c0 (136 B) (built without optimization) */
Cube *Cube_ctor(Cube *volatile self)
{
    CubeFace *f;

    BaseObject_ctor(self);
    self->vptr = CUBE_VTABLE;
    VU0_SET_DEFAULT(&self->vectors[0]);
    VU0_SET_DEFAULT(&self->vectors[1]);
    VU0_SET_DEFAULT(&self->vectors[2]);
    f = self->faces;
    do {
        VU0_SET_DEFAULT(&f->field_f0);
        f++;
    } while (f < self->faces + 6);
    Cube_Clear(self);
    return self;
}

/* 0x00123450 (696 B) the header read from file: the level format, the
   flags, each face's level mask and size codes, the vectors, then (by the
   flags) the faces' 0x88 tables and level offsets, the levels aligned to a
   sector; NULL (released) on a short read (and when fail is set, as the
   original) */
Cube *Cube_Load(Cube *self, s64 file, s32 fail)
{
    u16 flags;
    s32 i, k;

    self->file = file;
    if (Stream_Read(g_fileReader, self->file, &self->format, 4, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, self->file, &flags, 2, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, self->file, &self->field_4e, 2, 1) != 1)
        goto fail;
    for (i = 0; i < 6; i++) {
        if (Stream_Read(g_fileReader, self->file, &self->faces[i].mask, 2, 1) != 1)
            goto fail;
    }
    for (i = 0; i < 6; i++) {
        if (Stream_Read(g_fileReader, self->file, &self->faces[i].sizeCodes, 4, 1) != 1)
            goto fail;
    }
    if (Stream_Read(g_fileReader, self->file, &self->vectors[0], 12, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, self->file, &self->vectors[1], 12, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, self->file, &self->vectors[2], 12, 1) != 1)
        goto fail;
    if (flags & 4) {
        for (i = 0; i < 6; i++) {
            if (Stream_Read(g_fileReader, self->file, self->faces[i].field_88, 0x20, 1) !=
                1)
                goto fail;
        }
    }
    if (flags & 1) {
        for (i = 0; i < 6; i++) {
            for (k = 0; k < 16; k++) {
                if (Stream_Read(g_fileReader, self->file, &self->faces[i].offsets[k], 4,
                                1) != 1)
                    goto fail;
            }
        }
    }
    if (flags & 2)
        Cube_AlignToSector(self->file);
    self->dataStart = File_Tell(g_fileReader, self->file);
    if (fail == 0)
        return self;
fail:
    VIRTUAL_CALL(self, vptr, GO_SLOT_RELEASE, s32 (*)(Cube *))(self);
    return NULL;
}

/* 0x00123710 (116 B) the vectors given set */
int Cube_SetVectors(Cube *self, const Vec4 *a, const Vec4 *b, const Vec4 *c)
{
    if (a != NULL)
        memcpy(&self->vectors[0], a, 16);
    if (b != NULL)
        memcpy(&self->vectors[1], b, 16);
    if (c != NULL)
        memcpy(&self->vectors[2], c, 16);
    return 1;
}

/* 0x00123790 (816 B) a face's level loaded from where the file is: a
   model named "Cube <face> <level>" in format 0x2b, else a texture of its
   side (its byte count read first when the format has the property, the
   level then read as a ".tri" one); colorMapper is not used */
int Cube_LoadLevel(Cube *self, s32 face, s32 level, void *colorMapper)
{
    s32 side = Cube_LevelSize((u32)(s32)self->faces[face].sizeCodes, level % 4, level / 4);
    s32 bytes, hdr0, hdr1, hdr2, hdr3, hdr4;   /* bytes, then a texture header (format, ..) */
    char name[0x80];
    void *m;
    void *t;

    if (self->format == CUBE_FORMAT_MODELS) {
        m = Mem_New(0x1d0, kFile, 375);
        if (m != NULL)
            m = (__typeof__(m))(void *)PSXRenderableObject_ctor((SoultreeNode *)m, 1);
        self->faces[face].levels[level] = (__typeof__(self->faces[face].levels[level]))m;
        snprintf(name, 0x80, "Cube %d %d", face, level);
        VIRTUAL_CALL_AT(0x168, RO_SLOT_LOAD_STREAM, void (*)(void *, s64, const char *, s32, s32))(self->faces[face].levels[level],
                                                                       self->file, name, 0, 0);
    } else {
        if (Tex_0016bbe0(self->format))
            Stream_Read(g_fileReader, self->file, &bytes, 4, 1);
        else
            bytes = side * side * Tex_FormatBits(self->format) / 8;
        {
            t = Mem_New(0x280, kFile, 395);
            if (t != NULL)
                t = (__typeof__(t))(void *)PSXTexMap_ctor((PSXTexMap *)t, 1);
            self->faces[face].levels[level] = (__typeof__(self->faces[face].levels[level]))t;
            if (self->faces[face].levels[level] != NULL) {

                if (Tex_0016bbe0(self->format)) {
                    hdr1 = 0;
                    hdr2 = 0;
                    hdr3 = 0;
                    hdr4 = 0;
                    Stream_Read(g_fileReader, self->file, &hdr0, 4, 1);
                    Stream_Read(g_fileReader, self->file, &hdr1, 4, 1);
                    Stream_Read(g_fileReader, self->file, &hdr2, 4, 1);
                    Stream_Read(g_fileReader, self->file, &hdr3, 4, 1);
                    Stream_Read(g_fileReader, self->file, &hdr4, 4, 1);
                    if (hdr3 != 0x1000)
                        Texture_ConvertFormat(&hdr0);
                    hdr3 = hdr2;
                    g_texSequential = 1;
                    PSXTEXMAP_CALL(((PSXTexMap *)t), PSXTEXMAP_SLOT_LOAD_LEVELS,
                                   int (*)(PSXTexMap *, s64, s32, s32, s32, s32, s32, u32, u32,
                                           void *))(((PSXTexMap *)t), self->file, side, side, 1, 0x20, bytes,
                                                    0x613, 0, NULL);
                } else {
                    PSXTEXMAP_CALL(((PSXTexMap *)t), PSXTEXMAP_SLOT_LOAD_LEVELS,
                                   int (*)(PSXTexMap *, s64, s32, s32, s32, s32, s32, u32, u32,
                                           void *))(((PSXTexMap *)t), self->file, side, side, 1, self->format,
                                                    bytes, Tex_FormatLayout(self->format), 0,
                                                    NULL);
                }
                PSXTEXMAP_CALL(((PSXTexMap *)t), PSXTEXMAP_SLOT_0x38, void (*)(PSXTexMap *, s32, s32, s32))(((PSXTexMap *)t), 1, 0,
                                                                                           0);
            }
        }
    }
    if (self->flags & 2)
        Cube_AlignToSector(self->file);
    return 1;
}

/* 0x00123ac0 (208 B) the levels in the file not loaded yet loaded, from
   the levels' start */
int Cube_LoadMissing(Cube *self, void *colorMapper)
{
    s32 i, k;

    File_Seek(g_fileReader, self->file, self->dataStart, 0);
    for (i = 0; i < 6; i++) {
        for (k = 0; k < 16; k++) {
            if ((self->faces[i].mask & (1 << k)) && self->faces[i].levels[k] == NULL)
                Cube_LoadLevel(self, i, k, colorMapper);
        }
    }
    return 1;
}

/* 0x00123b90 (248 B) vtable slot 0: the levels released, the last face's
   last level first */
Cube *Cube_dtor(Cube *self, short flag)
{
    GameObject *o;
    s32 i, k;

    if (self != NULL) {
        self->vptr = CUBE_VTABLE;
        for (i = 5; i >= 0; i--) {
            for (k = 15; k >= 0; k--) {
                if (self->faces[i].levels[k] == NULL)
                    continue;
                if (self->format == CUBE_FORMAT_MODELS) {
                    o = (GameObject *)((u8 *)self->faces[i].levels[k] + 8);   /* its node */
                    VIRTUAL_CALL(o, vptr, GO_SLOT_RELEASE, s32 (*)(GameObject *))(o);
                } else {
                    VIRTUAL_CALL_AT(8, GO_SLOT_RELEASE, s32 (*)(void *))(self->faces[i].levels[k]);
                }
            }
        }
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041e1e8 */
static const void *Cube_typeinfo_bases[] = {                 /* 0x0041e1f0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *Cube_typeinfo[2] = { "Cube", Cube_typeinfo_bases };                /* 0x0041e200 */
s64 BaseObject_RefCount(struct BaseObject *);
void *Cube_vtable[] = {                       /* 0x00451f80 */
    (void *)Cube_typeinfo, 0, (void *)Cube_dtor, (void *)BaseObject_AddRef, (void *)BaseObject_Release,
    (void *)BaseObject_RefCount,
};
