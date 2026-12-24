/* MediaControl.cpp - curated reconstruction of the MediaControl TU
 * (0x189fa0-0x18a25f, no asserts; its typeinfo names follow
 * TextOverlay.cpp's at 0x420b90): MediaControl (vtable 0x4535c0 :
 * GameObject, 0x48 B; see curated/media_control.h). TextOverlay.cpp ends
 * before it; PSXMediaControl.cpp follows at 0x18a260.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/media_control.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */

void GameObject_OnDeactivate(GameObject *self);                                 /* 0x00105c90 */
void GameObject_OnActivate(GameObject *self);                                   /* 0x00105cf0 */
void GameObject_Deactivate(GameObject *self);                                   /* 0x00105d50 */
int  GameObject_Restore(GameObject *self);                                      /* 0x001066e0 */
int  GameObject_LostFocus(GameObject *self);                                    /* 0x00106760 */

#define MC_PAUSE(o, paused) \
    (VIRTUAL_CALL(&((o))->base, vptr, GO_SLOT_PAUSE, int (*)(GameObject *, int))(&(o)->base, (paused)))

/* 0x00189fa0 (92 B) */
MediaControl *MediaControl_ctor(MediaControl *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = MediaControl_vtable;
    self->field_30 = 0;
    self->field_34 = 0;
    self->field_3c = 0;
    self->field_40 = 0;
    BIT_OF(self->flags, 0, 0) = 0;
    return self;
}

/* 0x0018a000 (96 B) vtable slot 0 */
MediaControl *MediaControl_dtor(MediaControl *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = MediaControl_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0018a060 (72 B) vtable slot 27 */
MediaControl *MediaControl_Init(MediaControl *self, s32 arg, s32 a, s32 b)
{
    (void)arg;
    GameObject_Self(&self->base);
    self->field_3c = a;
    self->field_40 = b;
    return self;
}

/* 0x0018a0b0 (8 B) vtable slot 12 */
int MediaControl_Tick(MediaControl *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* 0x0018a0c0 (56 B) vtable slot 4 */
void MediaControl_Deactivate(MediaControl *self)
{
    GameObject_Deactivate(&self->base);
    MC_PAUSE(self, 1);
}

/* 0x0018a100 (56 B) vtable slot 6 */
void MediaControl_Activate(MediaControl *self)
{
    GameObject_Activate(&self->base);
    MC_PAUSE(self, 0);
}

/* 0x0018a140 (56 B) vtable slot 8 */
void MediaControl_OnDeactivate(MediaControl *self)
{
    GameObject_OnDeactivate(&self->base);
    MC_PAUSE(self, 1);
}

/* 0x0018a180 (56 B) vtable slot 9 */
void MediaControl_OnActivate(MediaControl *self)
{
    GameObject_OnActivate(&self->base);
    MC_PAUSE(self, 0);
}

/* 0x0018a1c0 (56 B) vtable slot 19 */
int MediaControl_LostFocus(MediaControl *self)
{
    MC_PAUSE(self, 1);
    return GameObject_LostFocus(&self->base);
}

/* 0x0018a200 (56 B) vtable slot 20 */
int MediaControl_Restore(MediaControl *self)
{
    MC_PAUSE(self, 0);
    return GameObject_Restore(&self->base);
}

/* 0x0018a240 (8 B) vtable slot 39 */
void MediaControl_Set38(MediaControl *self, s32 value)
{
    self->field_38 = value;
}

/* 0x0018a250 (8 B) vtable slot 40 */
int MediaControl_virtual_40(MediaControl *self)
{
    (void)self;
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420bb0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420bc8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420bd8 */
static const void *MediaControl_typeinfo_bases[] = {         /* 0x00420be0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *MediaControl_typeinfo[2] = { "MediaControl", MediaControl_typeinfo_bases };        /* 0x00420bf8 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *MediaControl_vtable[] = {               /* 0x004535c0 */
    (void *)MediaControl_typeinfo, 0, (void *)MediaControl_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)MediaControl_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)MediaControl_Activate, (void *)GameObject_ActivateTree,
    (void *)MediaControl_OnDeactivate, (void *)MediaControl_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)MediaControl_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, 0, (void *)MediaControl_LostFocus, (void *)MediaControl_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)MediaControl_Init, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, (void *)MediaControl_Set38,
    (void *)MediaControl_virtual_40,
};
