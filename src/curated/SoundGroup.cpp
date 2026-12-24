/* SoundGroup.cpp - curated reconstruction of class SoundGroup (vtable
 * 0x451b90 : GameObject, 0x1070a0-0x10715f), the base PSXSoundGroup
 * implements. Voices (PSXSound) are created in a group.
 *
 * The readable module also holds two runtime functions that sit just before
 * SoundGroup (0x107060, 0x107090). Which TU they belong to is not known;
 * they are kept here with their neighbours.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/psx_audio.h"
#include "curated/vtables.h"

extern void Mem_Delete(void *ptr);                                              /* FUN_00103e70 */
extern void __initialize_cpp_rts(void (**begin)(void), void (**end)(void),
                                  void *a2, void *a3);                         /* FUN_0034d9f0 */
extern void __destroy_global_chain(void);                                   /* FUN_0034d970 */

/* the static initializer tables (linker symbols) */
extern void (*_sinit_start[])(void);                                            /* 0x00451670 */
extern void (*_sinit_end[])(void);                                              /* 0x00451900 */
extern char _sinit2_start[];                                                    /* 0x00460ef0 (empty) */
extern char _sinit2_end[];                                                      /* 0x00460ef0 */

/* ========================================================= runtime glue */

/* 0x00107060 (36 B) calls each function of the static initializer table
   0x451670-0x4518ff (a tail jump; the second range is empty) */
void Runtime_InitStatics(void)
{
    __initialize_cpp_rts(_sinit_start, _sinit_end, _sinit2_start, _sinit2_end);
}

/* 0x00107090 (8 B) a jump to 0x34d970, which pops the registered global
   destructors ({next, dtor, object} nodes from 0x004fd7b8) and calls
   dtor(object, -1) */
void Runtime_DestroyStatics(void)
{
    __destroy_global_chain();
}

/* ============================================================ SoundGroup */

/* 0x001070a0 (84 B) SoundGroup::SoundGroup */
SoundGroup *SoundGroup_ctor(SoundGroup *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SoundGroup_vtable;
    BIT_OF(self->flags, 0, 0) = 1;
    self->volume = 0;
    self->slot = 0;
    return self;
}

/* 0x00107100 (96 B) SoundGroup::~SoundGroup (vtable slot 0) */
SoundGroup *SoundGroup_dtor(SoundGroup *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SoundGroup_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041da20 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041da38 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041da48 */
static const void *SoundGroup_typeinfo_bases[] = {           /* 0x0041dac0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SoundGroup_typeinfo[2] = { "SoundGroup", SoundGroup_typeinfo_bases };          /* 0x0041dad8 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *SoundGroup_vtable[] = {                 /* 0x00451b90 */
    (void *)SoundGroup_typeinfo, 0, (void *)SoundGroup_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, 0, (void *)GameObject_DeactivateTree, 0,
    (void *)GameObject_ActivateTree, 0, 0, (void *)GameObject_Self, (void *)GameObject_TickInactive, 0,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
