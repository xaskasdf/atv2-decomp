/* ManagedTextureGroup.cpp - curated reconstruction of the TU at
 * 0x1d0780-0x1d090f (no asserts; the name is the class's):
 * ManagedTextureGroup (vtable 0x455300 : BaseObject, see
 * curated/texture_cache.h), the list of the TextureMaps a
 * TextureMapManager owns, kept with the TexList functions of
 * PSXTextureMapManager.cpp. SimpleVCR.cpp ends before it;
 * ParticleVUPhysics.cpp follows at 0x1d0910.
 *
 * Checked against the disassembly.
 */
#include "curated/texture_cache.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2400 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2410 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a2420 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a2430 (not used) */

extern TexList *TexList_ctor(TexList *self);                                    /* 0x001748e0 */
extern TexList *TexList_dtor(TexList *self, short flag);                        /* 0x00174900 */
extern TextureMap *TexList_First(TexList *self);                                /* 0x00174970 */
extern TextureMap *TexList_Last(TexList *self);                                 /* 0x00174980 */
extern TextureMap *TexList_Next(TexList *self);                                 /* 0x00174990 */
extern void  TexList_Append(TexList *self, TextureMap *tex);                    /* 0x001749b0 */
extern void  TexList_Remove(TexList *self, TextureMap *tex);                    /* 0x00174a00 */

#define MTG_VTABLE              (ManagedTextureGroup_vtable)
#define TEXMAP_CALL0(t, slot)   (VIRTUAL_CALL((t), vtbl, (slot), void (*)(TextureMap *))(t))
#define TEXMAP_SLOT_RELEASE     0x10    /* 2 (BaseObject) */
#define TEXMAP_SLOT_RESET_LOD   0x1c    /* 5 */

/* 0x001d0780 (76 B, built without optimization) */
ManagedTextureGroup *ManagedTextureGroup_ctor(ManagedTextureGroup *volatile self)
{
    BaseObject_ctor(self);
    self->vptr = MTG_VTABLE;
    TexList_ctor(&self->list);
    self->field_20 = -1;
    return self;
}

/* 0x001d07d0 (188 B) vtable slot 0: each texture taken out (from the
   tail) and released */
ManagedTextureGroup *ManagedTextureGroup_dtor(ManagedTextureGroup *self, short flag)
{
    TextureMap *tex;

    if (self != NULL) {
        self->vptr = MTG_VTABLE;
        tex = TexList_Last(&self->list);
        while (tex != NULL) {
            TexList_Remove(&self->list, tex);
            TEXMAP_CALL0(tex, TEXMAP_SLOT_RELEASE);
            tex = TexList_Last(&self->list);
        }
        TexList_dtor(&self->list, -1);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d0890 (8 B) a tail call */
void ManagedTextureGroup_Add(ManagedTextureGroup *self, TextureMap *tex)
{
    TexList_Append(&self->list, tex);
}

/* 0x001d08a0 (8 B) a tail call */
void ManagedTextureGroup_Remove(ManagedTextureGroup *self, TextureMap *tex)
{
    TexList_Remove(&self->list, tex);
}

/* 0x001d08b0 (88 B) every texture's LOD range reset */
void ManagedTextureGroup_ResetLods(ManagedTextureGroup *self)
{
    TextureMap *tex;

    for (tex = TexList_First(&self->list); tex != NULL; tex = TexList_Next(&self->list))
        TEXMAP_CALL0(tex, TEXMAP_SLOT_RESET_LOD);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425e48 */
static const void *ManagedTextureGroup_typeinfo_bases[] = {  /* 0x00425e50 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *ManagedTextureGroup_typeinfo[2] = { "ManagedTextureGroup", ManagedTextureGroup_typeinfo_bases }; /* 0x00425e60 */
s64 BaseObject_RefCount(struct BaseObject *);
void *ManagedTextureGroup_vtable[] = {        /* 0x00455300 */
    (void *)ManagedTextureGroup_typeinfo, 0, (void *)ManagedTextureGroup_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
