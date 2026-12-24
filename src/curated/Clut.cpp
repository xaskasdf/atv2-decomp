/* Clut.cpp - curated reconstruction of TU "Clut.cpp" (0x1cdee0-0x1ce19f,
 * asserts at 0x425cf0): the colour tables of palettized textures (Clut in
 * curated/psx_render.h): Clut (vtable 0x455260 : BaseObject, its read
 * slot pure), Clut4 (0x455240, 16 colours) and Clut8 (0x455220, 256).
 * The ctors of the subclasses were built without optimization.
 * ScreenTextFontManager.cpp ends before it; SimpleVCR follows at
 * 0x1ce1a0.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"

static const char kFile[] = "Clut.cpp";

#define CLUT_VTABLE             (Clut_vtable)
#define CLUT4_VTABLE            (Clut4_vtable)
#define CLUT8_VTABLE            (Clut8_vtable)

/* 0x001cdee0 (60 B) */
Clut *Clut_ctor(Clut *self)
{
    BaseObject_ctor(self);
    self->vptr = CLUT_VTABLE;
    self->count = 0;
    self->colors = NULL;
    return self;
}

/* 0x001cdf20 (124 B) vtable slot 0 */
Clut *Clut_dtor(Clut *self, short flag)
{
    if (self != NULL) {
        self->vptr = CLUT_VTABLE;
        if (self->colors != NULL)
            Mem_Free(self->colors, kFile, 21);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001cdfa0 (128 B) 16 colours, 128-byte aligned, black */
Clut *Clut4_ctor(Clut *volatile self)
{
    Clut_ctor(self);
    self->vptr = CLUT4_VTABLE;
    self->count = 16;
    self->colors = (u32 *)Mem_AllocAligned(0x80, self->count * 4, kFile, 28);
    {
        Clut *s = self;

        memset(s->colors, 0, s->count * 4);
    }
    return self;
}

/* 0x001ce020 (28 B) vtable slot 4: the colours read from the file (a tail
   call) */
void Clut4_Read(Clut *self, s64 file)
{
    Stream_Read(g_fileReader, file, self->colors, self->count * 4, 1);
}

/* 0x001ce040 (128 B) 256 colours */
Clut *Clut8_ctor(Clut *volatile self)
{
    Clut_ctor(self);
    self->vptr = CLUT8_VTABLE;
    self->count = 256;
    self->colors = (u32 *)Mem_AllocAligned(0x80, self->count * 4, kFile, 41);
    {
        Clut *s = self;

        memset(s->colors, 0, s->count * 4);
    }
    return self;
}

/* 0x001ce0c0 (28 B) vtable slot 4 */
void Clut8_Read(Clut *self, s64 file)
{
    Stream_Read(g_fileReader, file, self->colors, self->count * 4, 1);
}

/* 0x001ce0e0 (96 B) vtable slot 0 */
Clut *Clut8_dtor(Clut *self, short flag)
{
    if (self != NULL) {
        self->vptr = CLUT8_VTABLE;
        Clut_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ce140 (96 B) vtable slot 0 */
Clut *Clut4_dtor(Clut *self, short flag)
{
    if (self != NULL) {
        self->vptr = CLUT4_VTABLE;
        Clut_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425d18 */
static const void *Clut_typeinfo_bases[] = {                 /* 0x00425d28 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *Clut_typeinfo[2] = { "Clut", Clut_typeinfo_bases };                /* 0x00425d38 */
static const void *Clut8_typeinfo_bases[] = {                /* 0x00425d40 */
    (void *)BaseObject_typeinfo, 0, (void *)Clut_typeinfo, 0, 0, 0,
};
static const void *Clut8_typeinfo[2] = { "Clut8", Clut8_typeinfo_bases };               /* 0x00425d58 */
static const void *Clut4_typeinfo_bases[] = {                /* 0x00425d70 */
    (void *)BaseObject_typeinfo, 0, (void *)Clut_typeinfo, 0, 0, 0,
};
static const void *Clut4_typeinfo[2] = { "Clut4", Clut4_typeinfo_bases };               /* 0x00425d88 */
s64 BaseObject_RefCount(struct BaseObject *);
void *Clut8_vtable[] = {                      /* 0x00455220 */
    (void *)Clut8_typeinfo, 0, (void *)Clut8_dtor, (void *)BaseObject_AddRef, (void *)BaseObject_Release,
    (void *)BaseObject_RefCount, (void *)Clut8_Read,
};
void *Clut4_vtable[] = {                      /* 0x00455240 */
    (void *)Clut4_typeinfo, 0, (void *)Clut4_dtor, (void *)BaseObject_AddRef, (void *)BaseObject_Release,
    (void *)BaseObject_RefCount, (void *)Clut4_Read,
};
void *Clut_vtable[] = {                       /* 0x00455260 */
    (void *)Clut_typeinfo, 0, (void *)Clut_dtor, (void *)BaseObject_AddRef, (void *)BaseObject_Release,
    (void *)BaseObject_RefCount,
};
