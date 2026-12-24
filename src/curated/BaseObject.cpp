/* BaseObject.cpp - curated reconstruction of class BaseObject (vtable
 * 0x451c20), the reference-counted root of the engine's classes
 * (0x1073c0-0x1074bf). GameObject, Sound, SurfaceMaterial and the shader
 * descriptors derive from it.
 *
 * vtable 0x451c20: slot 0 dtor, 1 AddRef, 2 Release, 3 RefCount (0x101e80,
 * `return refCount`, outside this range); slots 4 and 5 are pure virtual.
 *
 * Checked against the disassembly. AddRef (0x107460, 16 B) is missing from
 * the catalog. This file replaces a mislabeled stub whose entries
 * (0x107060-0x1071c0) belong to SoundGroup.cpp and SoundInterface.cpp.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern void Mem_Delete(void *ptr);                                              /* FUN_00103e70 */

/* 0x001073c0 (48 B) ContainerList<T*>::ContainerList, out of line. Its
   only caller is SoundInterface's ctor; which TU emitted this copy is not
   known. */
ContainerList *ContainerList_ctor_001073c0(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001073f0 (28 B) BaseObject::BaseObject: one reference */
void *BaseObject_ctor(void *self)
{
    BaseObject *o = (BaseObject *)self;

    o->vptr = BaseObject_vtable;
    o->refCount = 1;
    return self;
}

/* 0x00107410 (76 B) BaseObject::~BaseObject (vtable slot 0) */
void *BaseObject_dtor(void *self, short flag)
{
    if (self != NULL) {
        ((BaseObject *)self)->vptr = BaseObject_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00107460 (16 B, missing from the catalog) vtable slot 1 */
s64 BaseObject_AddRef(void *self)
{
    return ++((BaseObject *)self)->refCount;
}

/* 0x00107470 (72 B) vtable slot 2: drops a reference; at zero, deletes the
   object through its vtable. Returns the count left. */
s32 BaseObject_Release(void *self)
{
    BaseObject *o = (BaseObject *)self;

    o->refCount--;
    if (o->refCount == 0) {
        if (o != NULL)
            VIRTUAL_CALL(o, vptr, 8, void (*)(BaseObject *, short))(o, 1);
        return 0;
    }
    return (s32)o->refCount;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041daf0 */
s64 BaseObject_RefCount(struct BaseObject *);
void *BaseObject_vtable[] = {                 /* 0x00451c20 */
    (void *)BaseObject_typeinfo, 0, (void *)BaseObject_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
