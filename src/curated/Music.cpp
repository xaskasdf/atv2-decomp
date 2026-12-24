/* Music.cpp - curated reconstruction of class Music (vtable 0x451a20 :
 * GameObject, 0x107320-0x1073bf), the music player base; its Tick (slot 12)
 * is pure virtual. Checked against the disassembly.
 */
#include "curated/psx_audio.h"
#include "curated/vtables.h"

extern void Mem_Delete(void *ptr);                                              /* FUN_00103e70 */

/* 0x00107320 (64 B) Music::Music */
Music *Music_ctor(Music *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = Music_vtable;
    self->currentTrack = 1;
    self->trackCount = 0;
    return self;
}

/* 0x00107360 (96 B) Music::~Music (vtable slot 0) */
Music *Music_dtor(Music *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = Music_vtable;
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
static const void *Music_typeinfo_bases[] = {                /* 0x0041da50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Music_typeinfo[2] = { "Music", Music_typeinfo_bases };               /* 0x0041da68 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *Music_vtable[] = {                      /* 0x00451a20 */
    (void *)Music_typeinfo, 0, (void *)Music_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive, 0,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, 0, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
