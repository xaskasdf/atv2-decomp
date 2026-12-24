/* ColorMapper.cpp - curated reconstruction of TU "ColorMapper.cpp"
 * (0x2b8e60-0x2b93af, its name at 0x4378a0): ColorMapper
 * (curated/color_mapper.h), a palette read from a file with its inverse
 * tables (stored or LZW-packed), magenta added as the key.
 * IKChain.cpp ends before it; QuadzillaInGameMenus.cpp follows (its
 * first function 0x2b93b0, a menu callback).
 *
 * Checked against the disassembly.
 */
#include "curated/color_mapper.h"
#include "curated/data_access.h"        /* DataAccess */
#include "curated/psx_render.h"         /* Mem_*, Stream_Read, g_fileReader */

extern void  Lzw_Decompress(u8 *dst, const u8 *src, s32 srcBytes);              /* 0x0013b840 */
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);               /* 0x00182cc0 */

static const char kFile[] = "ColorMapper.cpp";

#define STREAM(file)            ((void *)(u32)(file))
#define KEY_555                 0x7c1f  /* magenta */
#define KEY_565                 0xf81f


/* 0x002b8e60 (136 B) the palette's 555 and 565 forms */
void ColorMapper_Make16(ColorMapper *self)
{
    u8 *c;
    s32 i;

    i = 0;
    do {
        c = self->palette[i];
        self->palette555[i] = (u16)((c[0] >> 3) << 10 | (c[1] >> 3) << 5 | c[2] >> 3);
        self->palette565[i] = (u16)((c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3);
        i++;
    } while (i < 0x100);
}

/* 0x002b8ef0 (1028 B) read from file: the first entry and the count, a
   packed flag, the palette and the 555 and 565 inverses (stored, or each
   with its size and LZW-packed when it differs); a palette short of 256
   entries gets magenta after them, both inverses' magenta mapped to it; the
   16-bit forms made. A failed read leaves it as far as it got (as the
   original) */
/* a table: its stored size, then the table itself or (packed) its LZW form
   read into buf and unpacked; a failed read leaves the constructor (fail) */
#define COLORMAPPER_READ_TABLE(dst, size) \
    if (Stream_Read(g_fileReader, file, &n, 4, 1) != 1) \
        goto fail; \
    if (n == (size)) { \
        if (Stream_Read(g_fileReader, file, (dst), n, 1) != 1) \
            goto fail; \
    } else { \
        if (Stream_Read(g_fileReader, file, buf, n, 1) != 1) \
            goto fail; \
        Lzw_Decompress((dst), buf, (size)); \
    }

ColorMapper *ColorMapper_ctor(ColorMapper *volatile self, s64 file)
{
    u8 *buf;
    s32 packed;
    s32 n;

    BaseObject_ctor(&self->base);
    self->base.vptr = COLORMAPPER_VTABLE;
    if (Stream_Read(g_fileReader, file, &self->first, 4, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, file, &self->count, 4, 1) != 1)
        goto fail;
    if (Stream_Read(g_fileReader, file, &packed, 4, 1) != 1)
        goto fail;
    if (packed != 0) {
        if ((buf = (u8 *)Mem_AllocTemp(0x10000, kFile, 176)) == NULL)
            goto fail;
        COLORMAPPER_READ_TABLE(&self->palette[0][0], 0x300);
        COLORMAPPER_READ_TABLE(self->inverse, 0x8000);
        COLORMAPPER_READ_TABLE(self->inverse565, 0x10000);
        Mem_Free(buf, kFile, 240);
    } else {
        if (Stream_Read(g_fileReader, file, self->palette, 0x300, 1) != 1)
            goto fail;
        if (Stream_Read(g_fileReader, file, self->inverse, 0x8000, 1) != 1)
            goto fail;
        if (Stream_Read(g_fileReader, file, self->inverse565, 0x10000, 1) != 1)
            goto fail;
    }
    {
        ColorMapper *s_ = self;

        if (s_->count != 0x100) {
            s_->palette[s_->first + s_->count][0] = 0xff;
            { ColorMapper *t_ = self; t_->palette[t_->first + t_->count][1] = 0; }
            { ColorMapper *t_ = self; t_->palette[t_->first + t_->count][2] = 0xff; }
            { ColorMapper *t_ = self; t_->inverse[KEY_555] = (u8)(t_->first + t_->count); }
            { ColorMapper *t_ = self; t_->inverse565[KEY_565] = (u8)(t_->first + t_->count); }
            self->count++;
        }
    }
    ColorMapper_Make16(self);
    return self;
fail:
    return self;
}

/* 0x002b9300 (116 B) vtable slot 0: the file reader forgets it */
ColorMapper *ColorMapper_dtor(ColorMapper *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = COLORMAPPER_VTABLE;
        DataAccess_DropOwner((DataAccess *)g_fileReader, self);
        BaseObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002b9380 (8 B) */
u8 *ColorMapper_Palette(ColorMapper *self)
{
    return &self->palette[0][0];
}

/* 0x002b9390 (8 B) */
u8 *ColorMapper_Inverse(ColorMapper *self)
{
    return self->inverse;
}

/* 0x002b93a0 (12 B) */
u8 *ColorMapper_Inverse565(ColorMapper *self)
{
    return self->inverse565;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004378d0 */
static const void *ColorMapper_typeinfo_bases[] = {          /* 0x004378d8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *ColorMapper_typeinfo[2] = { "ColorMapper", ColorMapper_typeinfo_bases };         /* 0x004378e8 */
s64 BaseObject_RefCount(struct BaseObject *);
void *ColorMapper_vtable[] = {                /* 0x0045d990 */
    (void *)ColorMapper_typeinfo, 0, (void *)ColorMapper_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
