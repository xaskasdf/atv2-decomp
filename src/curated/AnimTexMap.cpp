/* AnimTexMap.cpp - curated reconstruction of TU "AnimTexMap.cpp"
 * (0x1a8ee0-0x1a93ff, asserts at 0x422250): AnimTextureMap (vtable
 * 0x454300 : BaseTextureMap 0x4530a0, 0x30 B), a texture of several
 * frames, each a PSXTexMap. CameraBehavior.cpp ends before it;
 * Gates.cpp follows at 0x1a9400.
 *
 * Its file (after the texture header) holds the version (1), the frame
 * count and whether the frames are .tga images (each after its size) or
 * .pst data; the frames are named "<name>-Frame<n>".
 *
 * Checked against the disassembly.
 */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"                 /* TextureMap, PSXTexMap, TgaImage, Mem_*,
                                                   g_fileReader, Stream_Read, snprintf */
#include "curated/data_access.h"                /* File_* */

extern TextureMap *BaseTextureMap_ctor(TextureMap *self);                       /* FUN_001c7880 */
extern PSXTexMap *PSXTexMap_ctor(PSXTexMap *self, s32 add);                     /* 0x00159910 */
extern void  DataAccess_DropOwner(struct DataAccess *self, void *owner);         /* 0x00182cc0 */
extern TgaImage *Tga_Load(s64 stream, TgaImage *img);                         /* 0x0016ce60 */
extern void  Tga_Free(TgaImage *img);                                           /* 0x0016d520 */

static const char kFile[] = "AnimTexMap.cpp";

/* AnimTextureMap (vtable 0x454300 : BaseTextureMap, 0x30 B) */
/* BaseTextureMap: the first 0x2c B of the header's TextureMap (which goes on with
   PSXTexMap's fields, its group links at +0xa8) */
typedef struct BaseTextureMap {
    u8      pad0[8];
    void  **vtbl;                   /* +0x08 */
    u8      pad0c[4];
    u32     flags;                  /* +0x10 TEXMAP_* */
    s32     width;                  /* +0x14 */
    s32     height;                 /* +0x18 */
    float   lodMin;                 /* +0x1c */
    float   lodMax;                 /* +0x20 */
    u8      pad24[4];
    s32     frameCount;             /* +0x28 animation frames */
} BaseTextureMap;

typedef struct AnimTextureMap {
    BaseTextureMap base;            /* +0x00 */
    PSXTexMap    **frames;          /* +0x2c */
} AnimTextureMap;

#define TEX_CALL(t, slot, T)    VIRTUAL_CALL(((PSXTexMap *)(t)), vtbl, (slot), T)

void AnimTextureMap_FreeFrames(AnimTextureMap *self);

/* 0x001a8ee0 (20 B) vtable slot 4: frame's image */
PSXTexMap *AnimTextureMap_GetImage(AnimTextureMap *self, s32 frame)
{
    return self->frames[frame];
}

/* 0x001a8f00 (60 B) */
AnimTextureMap *AnimTextureMap_ctor(AnimTextureMap *self)
{
    BaseTextureMap_ctor((TextureMap *)&self->base);
    self->base.vtbl = AnimTextureMap_vtable;
    self->base.frameCount = 0;
    self->frames = NULL;
    return self;
}

/* 0x001a8f40 (140 B) vtable slot 0: the frames released, the file reader
   told */
AnimTextureMap *AnimTextureMap_dtor(AnimTextureMap *self, short flag)
{
    if (self != NULL) {
        self->base.vtbl = AnimTextureMap_vtable;
        AnimTextureMap_FreeFrames(self);
        DataAccess_DropOwner((struct DataAccess *)g_fileReader, self);
        if (self != NULL) {                                     /* ~BaseTextureMap (inlined) */
            self->base.vtbl = BaseTextureMap_vtable;
            BaseObject_dtor(self, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a8fd0 (144 B) */
void AnimTextureMap_FreeFrames(AnimTextureMap *self)
{
    PSXTexMap *t;
    s32 i;

    if (self->frames != NULL) {
        for (i = 0; i < self->base.frameCount; i++) {
            t = self->frames[i];
            if (t != NULL)
                TEX_CALL(t, 0x10, s32 (*)(PSXTexMap *))(t);    /* Release */
        }
        Mem_FreeUntagged(self->frames);
        self->frames = NULL;
    }
    self->base.frameCount = 0;
}

/* 0x001a9060 (740 B) the frames from file; the map takes the first one's
   size. Another version: the file is closed and the map released (NULL). */
AnimTextureMap *AnimTextureMap_Load(AnimTextureMap *self, const char *name, s64 file)
{
    s32 version, isTga, size, pos, i;

    self->base.flags |= TEXMAP_FRAME_IMAGES;
    Stream_Read(g_fileReader, file, &version, 4, 1);
    if (version != 1) {
        File_Close(g_fileReader, file);
    } else {
        Stream_Read(g_fileReader, file, &self->base.frameCount, 4, 1);
        Stream_Read(g_fileReader, file, &isTga, 4, 1);
        self->frames = (PSXTexMap **)Mem_Alloc(self->base.frameCount * 4, kFile, 71);
        for (i = 0; i < self->base.frameCount; i++) {
            PSXTexMap *t;

            t = (PSXTexMap *)Mem_New(0x280, kFile, 73);
            if (t != NULL)
                t = (__typeof__(t))PSXTexMap_ctor(t, 1);
            self->frames[i] = (__typeof__(self->frames[i]))t;
            snprintf(self->frames[i]->name, 0x80, "%s-Frame%d", name, i);
            if (isTga == 0) {
                TEX_CALL(self->frames[i], PSXTEXMAP_SLOT_LOAD_PST,
                         int (*)(PSXTexMap *, s64, const char *, u32))(self->frames[i], file, name, 0);
            } else {
                TgaImage *tga;
                s32 w, h;

                Stream_Read(g_fileReader, file, &size, 4, 1);
                pos = File_Tell(g_fileReader, file);
                tga = Tga_Load(file, NULL);
                w = tga->width;
                h = tga->height;
                TEX_CALL(self->frames[i], PSXTEXMAP_SLOT_CREATE,
                         int (*)(PSXTexMap *, void *, s32, s32, s32, s32, s32, s32, u32, Clut *))(
                    self->frames[i], tga->pixels, w, h, w, 16,
                    (tga->bpp == 16) ? TEXFMT_555 : (tga->bpp == 24) ? TEXFMT_888 : TEXFMT_8888,
                    (tga->bpp == 16) ? TEXFMT_1555 : (tga->bpp == 24) ? TEXFMT_1555 : TEXFMT_8888,
                    2, NULL);
                Tga_Free(tga);
                File_Seek(g_fileReader, file, (s64)(pos + size), 0);
            }
        }
        if (self->base.frameCount > 0) {
            self->base.width = self->frames[0]->width;
            self->base.height = self->frames[0]->height;
        }
        return self;
    }
    VIRTUAL_CALL(&(self)->base, vtbl, 0x10, s32 (*)(BaseTextureMap *))(&self->base);      /* Release */
    return NULL;
}

/* 0x001a9350 (172 B) vtable slot 6: the frames' sizes (the last one's
   format, the bytes summed) */
void AnimTextureMap_GetSizes(AnimTextureMap *self, s32 *sizes)
{
    PSXTexMap *t;
    s32 s[3], i;

    for (i = 0; i < self->base.frameCount; i++) {
        t = self->frames[i];
        if (t == NULL)
            continue;
        TEX_CALL(t, 0x20, void (*)(PSXTexMap *, s32 *))(t, s);
        sizes[0] = s[0];
        sizes[1] = sizes[1] + s[1];
        sizes[2] = sizes[2] + s[2];
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422290 */
static const void *BaseTextureMap_typeinfo_bases[] = {       /* 0x004222a8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *BaseTextureMap_typeinfo[2] = { "BaseTextureMap", BaseTextureMap_typeinfo_bases };      /* 0x004222b8 */
static const void *AnimTextureMap_typeinfo_bases[] = {       /* 0x004222c0 */
    (void *)BaseObject_typeinfo, 0, (void *)BaseTextureMap_typeinfo, 0, 0, 0,
};
static const void *AnimTextureMap_typeinfo[2] = { "AnimTextureMap", AnimTextureMap_typeinfo_bases };      /* 0x004222d8 */
s64 BaseObject_RefCount(struct BaseObject *);
void BaseTextureMap_ResetLod(struct TextureMap *);
void *AnimTextureMap_vtable[] = {             /* 0x00454300 */
    (void *)AnimTextureMap_typeinfo, 0, (void *)AnimTextureMap_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)AnimTextureMap_GetImage,
    (void *)BaseTextureMap_ResetLod, (void *)AnimTextureMap_GetSizes,
};
