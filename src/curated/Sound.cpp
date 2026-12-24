/* Sound.cpp - curated reconstruction of class Sound (vtable 0x451ad0 :
 * BaseObject, 0x107240-0x10731f), the voice interface PSXSound implements
 * (vtable slots 4-23 are pure virtual).
 *
 * Checked against the disassembly. This file replaces the stub that listed
 * Music's ctor/dtor (now in Music.cpp).
 */
#include "curated/psx_audio.h"
#include "curated/vtables.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern "C" char *strcpy(char *dst, const char *src);                                /* FUN_0036fa00 */

/* 0x00107240 (120 B) Sound::Sound: no name yet */
Sound *Sound_ctor(Sound *volatile self)
{
    BaseObject_ctor(self);
    self->vptr = Sound_vtable;
    self->createFlags = 0;
    self->field_118 = 0;
    self->field_11c = 0;
    self->field_120 = 0;
    self->duration = 0.0f;
    self->playTime = 0.0f;
    strcpy(self->name, "");                 /* 0x41da00 */
    return self;
}

/* 0x001072c0 (96 B) Sound::~Sound (vtable slot 0) */
Sound *Sound_dtor(Sound *self, short flag)
{
    if (self != NULL) {
        self->vptr = Sound_vtable;
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041da20 */
static const void *Sound_typeinfo_bases[] = {                /* 0x0041da78 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *Sound_typeinfo[2] = { "Sound", Sound_typeinfo_bases };               /* 0x0041da88 */
s64 BaseObject_RefCount(struct BaseObject *);
void *Sound_vtable[] = {                      /* 0x00451ad0 */
    (void *)Sound_typeinfo, 0, (void *)Sound_dtor, (void *)BaseObject_AddRef, (void *)BaseObject_Release,
    (void *)BaseObject_RefCount,
};
