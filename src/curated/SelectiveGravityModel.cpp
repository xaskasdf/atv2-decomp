/* SelectiveGravityModel.cpp - curated reconstruction of TU
 * "SelectiveGravityModel.cpp" (0x164220-0x16442f, asserts at 0x41fc70):
 * SelectiveGravityModel (vtable 0x452e00 : GameObject), gravity for the
 * rigid bodies it lists. Each step a PhysicsObject has it add each body's
 * weight (mass x 32.2 feet/s^2, downwards) to the body's force.
 * RenderTarget.cpp ends before it; SkyCube's TU follows at 0x164430.
 *
 * It replaces the earlier partial SelectiveGravityModel.cpp (Init and
 * Apply). Slots 28 and 29 (0x164350, 0x164420) are missing from the
 * catalog. Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/physics_object.h"
#include "curated/vtables.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00489040 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00489050 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00489060 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00489070 (not used) */

extern void *Mem_Alloc(u32 size, const char *file, int line);                  /* FUN_00103ee0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */


static const char kFile[] = "SelectiveGravityModel.cpp";

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x00164220 (96 B) SelectiveGravityModel::SelectiveGravityModel */
SelectiveGravityModel *SelectiveGravityModel_ctor(SelectiveGravityModel *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SelectiveGravityModel_vtable;
    Vec4_Default(&self->accel);
    self->capacity = 0;
    self->count = 0;
    self->gravity = 32.2f;
    self->accel = s_origin;
    self->bodies = NULL;
    return self;
}

/* 0x00164280 (120 B) SelectiveGravityModel::~SelectiveGravityModel (vtable
   slot 0) */
SelectiveGravityModel *SelectiveGravityModel_dtor(SelectiveGravityModel *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SelectiveGravityModel_vtable;
        if (self->bodies != NULL)
            Mem_FreeUntagged(self->bodies);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00164300 (68 B) vtable slot 27: room for capacity bodies (the list is
   not freed first) */
void SelectiveGravityModel_Init(SelectiveGravityModel *self, s32 capacity)
{
    self->count = 0;
    self->capacity = capacity;
    self->bodies = (PhysicsRigidBody **)Mem_Alloc(self->capacity * 4, kFile, 32);
}

/* 0x00164350 (56 B, missing from the catalog) vtable slot 28: lists body
   (ignored when full) */
void SelectiveGravityModel_AddBody(SelectiveGravityModel *self, PhysicsRigidBody *body)
{
    if (self->count < self->capacity) {
        self->bodies[self->count] = body;
        self->count++;
    }
}

/* 0x00164390 (136 B) adds each listed body's weight, -mass x gravity on y,
   to its force (accel's x and z go in as well) */
int SelectiveGravityModel_Apply(SelectiveGravityModel *self, float step)
{
    Vec4               a;
    Vec4              *pa;
    s32                i;
    PhysicsRigidBody **p = self->bodies;
    PhysicsRigidBody  *body;

    /* the copy goes through a pointer to a taken once, ahead of the loop */
    for (i = 0, pa = &a; i < self->count; i++) {
        self->accel.y = -(*p)->mass * self->gravity;
        body = *p++;
        *pa = self->accel;
        body->force.x += a.x;
        body->force.y += a.y;
        body->force.z += a.z;
    }
    return 1;
}

/* 0x00164420 (8 B, missing from the catalog) vtable slot 29 */
void SelectiveGravityModel_SetGravity(SelectiveGravityModel *self, float gravity)
{
    self->gravity = gravity;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041fcb8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041fcd0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041fce0 */
static const void *SelectiveGravityModel_typeinfo_bases[] = { /* 0x0041fcf0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SelectiveGravityModel_typeinfo[2] = { "SelectiveGravityModel", SelectiveGravityModel_typeinfo_bases }; /* 0x0041fd08 */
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
void *SelectiveGravityModel_vtable[] = {      /* 0x00452e00 */
    (void *)SelectiveGravityModel_typeinfo, 0, (void *)SelectiveGravityModel_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)SelectiveGravityModel_Init,
    (void *)SelectiveGravityModel_AddBody, (void *)SelectiveGravityModel_SetGravity,
};
