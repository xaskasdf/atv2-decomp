/* TextureMap.cpp - curated reconstruction of TU "TextureMap.cpp"
 * (0x16b610-0x16b7ef, no asserts): TextureMap (vtable 0x453030 :
 * BaseTextureMap 0x4530a0 : BaseObject), a texture the texture cache
 * (g_textureCache, not the TextureMapManager) keeps a list of. The TU emits
 * two BaseTextureMap inlines (its deleting dtor and ResetLod). Terrain.cpp
 * ends before it; TextureMapManager.cpp follows at 0x16b7f0.
 *
 * The ctor and dtor are in the catalog; 0x16b6c0 and 0x16b7d0 are not.
 * Checked against the disassembly.
 */
#include "curated/game_object.h"              /* BaseObject_dtor */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
void *g_textureCache;                             /* 0x0048a1c0 */

/* BaseTextureMap (BaseObject.c.gen) */
extern TextureMap *BaseTextureMap_ctor(TextureMap *self);                       /* FUN_001c7880:
                                                                                   +0x10..+0x18 = 0,
                                                                                   then ResetLod */
struct DataAccess;
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);              /* 0x00182cc0: drops
                                                                                   the owner's pending
                                                                                   reads */

/* the texture cache (its class is not identified yet) */
extern void *g_textureCache;                    /* 0x0048a1c0 */

#define MGR_SLOT_ADD            0x78    /* (TextureMap *) */
#define MGR_SLOT_REMOVE         0x7c    /* (TextureMap *) */
#define MGR_CALL(slot, m, t) \
    (VIRTUAL_CALL_AT(8, (slot), void (*)(void *, TextureMap *))((m), (t)))
#define TM_U8(t, off)           (*(u8 *)((u8 *)(t) + (off)))
#define TM_S32(t, off)          (*(s32 *)((u8 *)(t) + (off)))

/* 0x0016b610 (172 B) TextureMap::TextureMap; with add the cache lists it */
TextureMap *TextureMap_ctor(TextureMap *volatile self, s32 add)
{
    BaseTextureMap_ctor(self);
    self->vtbl = TextureMap_vtable;
    TM_S32(self, 0xa8) = 0;
    TM_S32(self, 0xac) = 0;
    TM_S32(self, 0xb0) = 1;
    TM_S32(self, 0xb4) = -1;
    TM_S32(self, 0xb8) = 0;
    TM_S32(self, 0xbc) = 0;
    TM_S32(self, 0xc0) = 0;
    TM_U8(self, 0x28) = 0;
    if (add && g_textureCache != NULL)
        MGR_CALL(MGR_SLOT_ADD, g_textureCache, self);
    return self;
}

/* 0x0016b6c0 (96 B, missing from the catalog) BaseTextureMap::
   ~BaseTextureMap (vtable 0x4530a0 slot 0), emitted here */
TextureMap *BaseTextureMap_dtor(TextureMap *self, short flag)
{
    if (self != NULL) {
        self->vtbl = BaseTextureMap_vtable;
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016b720 (168 B) TextureMap::~TextureMap: leaves the cache's list and
   drops its pending reads */
TextureMap *TextureMap_dtor(TextureMap *self, short flag)
{
    if (self != NULL) {
        self->vtbl = TextureMap_vtable;
        if (g_textureCache != NULL)
            MGR_CALL(MGR_SLOT_REMOVE, g_textureCache, self);
        DataAccess_DropOwner((DataAccess *)g_fileReader, self);
        if (self != NULL) {                                 /* ~BaseTextureMap (inlined) */
            self->vtbl = BaseTextureMap_vtable;
            BaseObject_dtor(self, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016b7d0 (20 B, missing from the catalog) BaseTextureMap vtable slot
   5, emitted here: no LOD limits */
void BaseTextureMap_ResetLod(TextureMap *self)
{
    self->lodMin = 0.0f;
    *(u32 *)&self->lodMax = 0x7f7fffff;                     /* FLT_MAX */
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041ffd0 */
static const void *BaseTextureMap_typeinfo_bases[] = {       /* 0x0041ffe8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *BaseTextureMap_typeinfo[2] = { "BaseTextureMap", BaseTextureMap_typeinfo_bases };      /* 0x0041fff8 */
static const void *TextureMap_typeinfo_bases[] = {           /* 0x00420000 */
    (void *)BaseObject_typeinfo, 0, (void *)BaseTextureMap_typeinfo, 0, 0, 0,
};
static const void *TextureMap_typeinfo[2] = { "TextureMap", TextureMap_typeinfo_bases };          /* 0x00420018 */
s64 BaseObject_RefCount(struct BaseObject *);
PSXTexMap * TextureMap_GetImage(struct PSXTexMap *, int);
void *TextureMap_vtable[] = {                 /* 0x00453030 */
    (void *)TextureMap_typeinfo, 0, (void *)TextureMap_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)TextureMap_GetImage,
    (void *)BaseTextureMap_ResetLod,
};
void *BaseTextureMap_vtable[] = {             /* 0x004530a0 */
    (void *)BaseTextureMap_typeinfo, 0, (void *)BaseTextureMap_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, 0, (void *)BaseTextureMap_ResetLod,
};
