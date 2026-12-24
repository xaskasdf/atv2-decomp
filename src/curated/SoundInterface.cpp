/* SoundInterface.cpp - curated reconstruction of class SoundInterface
 * (vtable 0x451b40, no base class, 0x107160-0x10723f): two ContainerLists
 * and a flag, with a vtable whose slots past the dtor are pure virtual.
 *
 * The ctor keeps this on the stack between calls (unoptimized code), unlike
 * its dtor. Checked against the disassembly. This file replaces a
 * mislabeled stub whose entries (0x107240, 0x1072c0) are class Sound, now
 * in Sound.cpp.
 */
#include "curated/game_object.h"
#include "curated/psx_audio.h"
#include "curated/vtables.h"

extern void Mem_Delete(void *ptr);                                              /* FUN_00103e70 */
extern void Mem_FreeUntagged(void *ptr);                                        /* FUN_00103f20 */
extern ContainerList *ContainerList_ctor_001073c0(ContainerList *self);         /* BaseObject.cpp */

/* 0x00107160 (92 B) SoundInterface::SoundInterface */
SoundInterface *SoundInterface_ctor(SoundInterface *volatile self)
{
    self->vptr = SoundInterface_vtable;
    ContainerList_ctor_001073c0(&self->list0);
    ContainerList_ctor_001073c0(&self->list14);
    BIT_OF(self->flags, 0, 0) = 0;
    return self;
}

/* 0x001071c0 (120 B) SoundInterface::~SoundInterface (vtable slot 0); the
   lists' destructors are inlined, the last member first */
SoundInterface *SoundInterface_dtor(SoundInterface *self, short flag)
{
    if (self != NULL) {
        self->vptr = SoundInterface_vtable;
        if (&self->list14 != NULL)
            Mem_FreeUntagged(self->list14.items);
        if (&self->list0 != NULL)
            Mem_FreeUntagged(self->list0.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SoundInterface_typeinfo[2] = { "SoundInterface", 0 };      /* 0x0041daa0 */
void *SoundInterface_vtable[] = {             /* 0x00451b40 */
    (void *)SoundInterface_typeinfo, 0, (void *)SoundInterface_dtor,
};
