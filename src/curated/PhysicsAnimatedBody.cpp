/* PhysicsAnimatedBody.cpp - curated reconstruction of the assert-less TU
 * 0x2dacc0-0x2db1cf (the file name is ours): PhysicsAnimatedBody (vtable
 * 0x45e940 : PhysicsBody; curated/physics_object.h), a body its model
 * moves - CarProcedural's and the collision characters' - whose velocity
 * and spin are read back from the model's world matrix this frame and the
 * last (times the game's frame rate). Its slots 27-42 are PhysicsBody's
 * inline copies emitted in CarProcedural.cpp.
 * QuadzillaRider.cpp ends before it; the UI value texts follow.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/physics_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/game.h"               /* Game (g_gameConfig): frameRate */
#include "curated/soultree.h"           /* SoultreeNode.world */
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/v4.h"                 /* V4: the vector class */

extern PhysicsRigidBody *PhysicsBody_ctor(PhysicsRigidBody *self, int active); /* 0x00145c00 */
extern PhysicsRigidBody *PhysicsBody_dtor(PhysicsRigidBody *self, short flag); /* 0x00145ee0 */
extern void  SoultreeObject_DirToWorld(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x001662f0 */
extern void  SoultreeObject_DirToLocal(Vec4 *out, SoultreeNode *self, const Vec4 *v); /* 0x00166400 */
extern void *g_gameConfig;                      /* 0x00404818 */

#define PAB_VTABLE              (PhysicsAnimatedBody_vtable)
#define FRAME_RATE()            (((Game *)g_gameConfig)->frameRate)
#define RB_VCALL(b, slot, T)    VIRTUAL_CALL((b), base.vptr, (slot), T)

/* the vector header (static initializer 0x004500f0; X, Y and Z at
   0x004a94e0-0x004a9500 not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a94d0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a94e0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a94f0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a9500 (not used) */

/* m = the identity (VU0's vf0 shuffled) (inlined) */
static inline void Mat4_Identity(Vec4 *m)
{
#ifdef __MWERKS__
    VU0_IDENTITY(m);
#else
    m[0].x = 1.0f; m[0].y = 0.0f; m[0].z = 0.0f; m[0].w = 0.0f;
    m[1].x = 0.0f; m[1].y = 1.0f; m[1].z = 0.0f; m[1].w = 0.0f;
    m[2].x = 0.0f; m[2].y = 0.0f; m[2].z = 1.0f; m[2].w = 0.0f;
    m[3].x = 0.0f; m[3].y = 0.0f; m[3].z = 0.0f; m[3].w = 1.0f;
#endif
}

/* a x b (VU0 OPMULA/OPMSUB), w 0 (inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(r, a, b);
#else
    float x = a->y * b->z - a->z * b->y;
    float y = a->z * b->x - a->x * b->z;
    float z = a->x * b->y - a->y * b->x;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* 0x002dacc0 (72 B) a PhysicsBody of kind 2, at rest */
PhysicsRigidBody *PhysicsAnimatedBody_ctor(PhysicsRigidBody *volatile self, int active)
{
    PhysicsBody_ctor(self, active);
    self->base.vptr = PAB_VTABLE;
    self->field_1c0 = 2;
    PhysicsAnimatedBody_Reset(self);
    return self;
}

/* 0x002dad10 (96 B) vtable slot 0 */
PhysicsRigidBody *PhysicsAnimatedBody_dtor(PhysicsRigidBody *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PAB_VTABLE;
        PhysicsBody_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002dad70 (196 B) the motion cleared, both matrices the identity */
void PhysicsAnimatedBody_Reset(PhysicsRigidBody *self)
{
    self->force = s_origin;
    self->torque = s_origin;
    self->field_80 = s_origin;
    self->field_90 = s_origin;
    self->velocity = s_origin;
    self->localVelocity = s_origin;
    self->lastVelocity = s_origin;
    self->spin = s_origin;
    self->worldSpin = s_origin;
    Mat4_Identity(PAB(self)->matrix);
    Mat4_Identity(PAB(self)->lastMatrix);
    self->speed = 0.0f;
}

/* a vector turned into / out of a model's frame, as a temporary: built in
   place by the turn function, it gets its slot after the virtual call's
   temporary (a named local would come first) */
struct Vec4ToLocal : Vec4 {
    Vec4ToLocal(SoultreeNode *m, const Vec4 *v) { SoultreeObject_DirToLocal(this, m, v); }
};
struct Vec4ToWorld : Vec4 {
    Vec4ToWorld(SoultreeNode *m, const Vec4 *v) { SoultreeObject_DirToWorld(this, m, v); }
};

/* 0x002dae40 (96 B) vtable slot 43: the velocity (slot 44) kept, and in the
   model's frame */
void PhysicsAnimatedBody_GetLocalVelocity(Vec4 *out, PhysicsRigidBody *self)
{
    self->velocity = RB_VCALL(self, RB_SLOT_GET_VELOCITY, Vec4 (*)(PhysicsRigidBody *))(self);
    *out = self->localVelocity = Vec4ToLocal(self->model, &self->velocity);
}

/* 0x002daea0 (224 B) vtable slot 44: the model's move since the last Tick
   x the frame rate */
void PhysicsAnimatedBody_GetVelocity(Vec4 *out, PhysicsRigidBody *self)
{
    V4 pos = V4_Row(&self->model->world[3]);
    V4 last = V4_Row(&PAB(self)->lastMatrix[3]);

    *out = self->velocity = (pos - last) * FRAME_RATE();
}

/* 0x002daf80 (96 B) vtable slot 45: the spin (slot 46) kept, then turned
   by the model's frame - DirToWorld again (as the original) */
void PhysicsAnimatedBody_GetLocalSpin(Vec4 *out, PhysicsRigidBody *self)
{
    self->worldSpin = RB_VCALL(self, RB_SLOT_GET_SPIN, Vec4 (*)(PhysicsRigidBody *))(self);
    *out = self->spin = Vec4ToWorld(self->model, &self->worldSpin);
}

/* 0x002dafe0 (396 B) vtable slot 46: the turn since the last Tick - the
   last z and y axes crossed with this frame's, summed - x the frame rate */
void PhysicsAnimatedBody_GetSpin(Vec4 *out, PhysicsRigidBody *self)
{
    V4M cz;
    V4M cy;
    V4 y1 = V4_Row(&self->model->world[1]);
    V4 y0 = V4_Row(&PAB(self)->lastMatrix[1]);
    V4 z1 = V4_Row(&self->model->world[2]);
    V4 z0 = V4_Row(&PAB(self)->lastMatrix[2]);

    Vec4_Cross(&cz, &z0, &z1);
    Vec4_Cross(&cy, &y0, &y1);
    *out = self->worldSpin = (cz + cy) * FRAME_RATE();
}

/* 0x002db170 (84 B) vtable slot 12: the matrices moved on (the model's
   world matrix now); then the object's */
int PhysicsAnimatedBody_Tick(PhysicsRigidBody *self, float dt)
{
    VU0_MATCOPY(PAB(self)->lastMatrix, PAB(self)->matrix);
    VU0_MATCOPY(PAB(self)->matrix, self->model->world);
    return GameObject_Tick(&self->base, dt);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0043a508 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0043a520 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0043a530 */
static const void *PhysicsBody_typeinfo_bases[] = {          /* 0x0043a550 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *PhysicsBody_typeinfo[2] = { "PhysicsBody", PhysicsBody_typeinfo_bases };         /* 0x0043a568 */
static const void *PhysicsAnimatedBody_typeinfo_bases[] = {  /* 0x0043a570 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)PhysicsBody_typeinfo, 0, 0, 0,
};
static const void *PhysicsAnimatedBody_typeinfo[2] = { "PhysicsAnimatedBody", PhysicsAnimatedBody_typeinfo_bases }; /* 0x0043a590 */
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
void PhysicsAnimatedBody_ClearHistory(struct PhysicsRigidBody *);
void PhysicsBody_AddHandled(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
void PhysicsBody_AddTouching(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
void PhysicsBody_ClearHandled(struct PhysicsRigidBody *);
void PhysicsBody_ClearTouching(struct PhysicsRigidBody *);
int PhysicsBody_IsHandled(struct PhysicsRigidBody *, struct PhysicsRigidBody *);
int PhysicsBody_Render3D(struct PhysicsRigidBody *);
void PhysicsBody_SetAwake(struct PhysicsRigidBody *, int);
void PhysicsBody_SetField260(struct PhysicsRigidBody *, float);
void PhysicsBody_SetField40(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetField50(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetFieldB0(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetInertia(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetMass(struct PhysicsRigidBody *, float);
void PhysicsBody_SetMaxSpeed(struct PhysicsRigidBody *, float);
void PhysicsBody_SetMaxSpin(struct PhysicsRigidBody *, struct Vec4 const *);
void PhysicsBody_SetModel(struct PhysicsRigidBody *, struct SoultreeNode *);
void *PhysicsAnimatedBody_vtable[] = {        /* 0x0045e940 */
    (void *)PhysicsAnimatedBody_typeinfo, 0, (void *)PhysicsAnimatedBody_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)PhysicsAnimatedBody_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)PhysicsBody_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PhysicsBody_SetModel, (void *)PhysicsBody_SetMass,
    (void *)PhysicsBody_SetInertia, (void *)PhysicsBody_SetMaxSpeed, (void *)PhysicsBody_SetMaxSpin,
    (void *)PhysicsBody_SetField260, (void *)PhysicsBody_SetFieldB0, (void *)PhysicsBody_SetField40,
    (void *)PhysicsBody_SetField50, (void *)PhysicsBody_SetAwake, (void *)PhysicsBody_ClearTouching,
    (void *)PhysicsBody_AddTouching, (void *)PhysicsBody_ClearHandled, (void *)PhysicsBody_AddHandled,
    (void *)PhysicsBody_IsHandled, (void *)PhysicsAnimatedBody_ClearHistory,
    (void *)PhysicsAnimatedBody_GetLocalVelocity, (void *)PhysicsAnimatedBody_GetVelocity,
    (void *)PhysicsAnimatedBody_GetLocalSpin, (void *)PhysicsAnimatedBody_GetSpin,
};
