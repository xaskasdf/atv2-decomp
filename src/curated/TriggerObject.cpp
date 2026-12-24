/* TriggerObject.cpp - curated reconstruction of TU "TriggerObject.cpp"
 * (0x171af0-0x172e6f, asserts at 0x420680): TriggerObject (vtable
 * 0x453290), a trigger volume. Its collision object, a sphere or an
 * oriented box, is a child in the object tree; the collision code calls
 * TriggerObject_OnHit for every object that touches it. AuralScape.cpp
 * follows at 0x172e70.
 *
 * The readable module AuralScape.c.gen holds this TU (plus 0x171600, the
 * end of PhysicsObject.cpp). Checked against the disassembly; the VU0 code
 * (normalise, cross product, 4x4 product) is written as plain float math.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/trigger_object.h"
#include "curated/vtables.h"
#include "curated/bounding_box_tree.h"  /* SphereCollisionObject_*, BoxCollisionObject_* */
#include "curated/psx_audio.h"                  /* SEED_RANDOM_ONCE */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a2d0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x0048a2e0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x0048a2f0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x0048a300 (not used) */

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern void *Mem_Alloc(u32 size, const char *file, int line);                   /* FUN_00103ee0 */
extern void  Mem_FreeUntagged(void *ptr);                                       /* FUN_00103f20 */
extern float sqrtf(float x);                                                    /* VU0 rsqrt */

/* soultree.c: copies the node's matrix at +0x80 */
extern void SoultreeObject_GetLocal(SoultreeNode *self, Vec4 *m);                /* 0x00165ca0: the
                                                                                   local matrix */

extern Vec4 g_vec_0048a2d0;                     /* compared with the extents: no box */
extern s32  g_dat_00404de0;                     /* triggers react only while nonzero */

void TriggerObject_Enter(TriggerObject *self, CollisionObject *other);
void TriggerObject_RecordTime(TriggerObject *self);

static const char kFile[] = "TriggerObject.cpp";

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the inlined matrix builder (its other modes are dead here): up and look
   normalised, right = up x look, then the position with w 1 */
static inline void BuildOrientation(Vec4 *m, const Vec4 *pos, const Vec4 *look, const Vec4 *up, s32 mode, s32 keep)
{
    Vec4 x, z, y;

    VU0_SET_DEFAULT(&x);
    z = *look;
    y = *up;
    VU0_BASIS_C(m, &x, &y, &z, pos, mode, keep);
}

/* out = a * b, row vectors (VU0 mula/madd per row) */
static inline void MatrixMul(Vec4 *out, const Vec4 *a, const Vec4 *b)
{
    VU0_MATMUL(out, a, b);
}

static inline u8 IsNoBox(const Vec4 *extents)
{
    u8 r = extents->x == g_vec_0048a2d0.x && extents->y == g_vec_0048a2d0.y &&
           extents->z == g_vec_0048a2d0.z;

    return r;
}

/* 0x00171af0 (464 B) the collision object's hit callback. While triggers
   are on and the trigger is active, it marks the touch; unless it is a
   used-up TRIGF_ONCE trigger, it rolls its chance (not again while the
   object stays in touch), counts the trigger and enters other. */
void TriggerObject_OnHit(CollisionObject *coll, CollisionObject *other)
{
    TriggerObject *self;
    int            allowed;

    if (g_dat_00404de0 != 0) {
        self = (TriggerObject *)coll->owner;
        if (!BIT_OF(self->base.flags, 0, 0))
            return;
        BIT_OF(self->flags, 0, 5) = 1;
        allowed = 1;
        if (BIT_OF(self->flags, 0, 3) && BIT_OF(self->flags, 0, 4))
            allowed = 0;
        if (!allowed)
            return;
        if (self->chance != 100) {
            if (BIT_OF(self->flags, 0, 6) == 1)
                return;
            if (RandomRange(1, 100) > self->chance)
                return;
        }
        BIT_OF(self->flags, 0, 4) = 1;
        self->counter++;
        TriggerObject_Enter(self, other);
        TriggerObject_RecordTime(self);
    }
}

/* 0x00171cc0 (468 B) TriggerObject::TriggerObject: enter and exit actions
   and contact tracking on, chance 100, identity orientation */
TriggerObject *TriggerObject_ctor(TriggerObject *self, int active)
{
    s32 i;

    GameObject_ctor(&self->base, active);
    self->base.vptr = TriggerObject_vtable;
    Vec4_Default(&self->position);
    Vec4_Default(&self->extents);
    BIT_OF(self->flags, 0, 0) = 1;
    BIT_OF(self->flags, 0, 1) = 1;
    BIT_OF(self->flags, 0, 2) = 1;
    self->actionData = NULL;
    self->actionFns = NULL;
    self->node = NULL;
    self->counterEquals = NULL;
    self->counterAbove = NULL;
    self->delays = NULL;
    self->timers = NULL;
    BIT_OF(self->flags, 0, 3) = 0;
    BIT_OF(self->flags, 0, 4) = 0;
    BIT_OF(self->flags, 0, 5) = 0;
    BIT_OF(self->flags, 0, 6) = 0;
    self->chance = 100;
    self->position = g_vec_0048a2d0;
    self->radius = 0.0f;
    {
        Vec4 m[4];

        {
            Vec4 t[4];

            VU0_IDENTITY(t);
            VU0_MATASSIGN(m, t);
        }
        VU0_MATCOPY(self->orientation, m);
    }
    self->actionCapacity = 0;
    self->actionCount = 0;
    self->lastEntered = NULL;
    self->clock = NULL;
    self->counter = 0;
    for (i = 0; i < 5; i++)
        self->times[i] = -1.0f;
    return self;
}

/* 0x00171ea0 (240 B) TriggerObject::~TriggerObject (vtable slot 0); the
   collision object goes with the tree */
TriggerObject *TriggerObject_dtor(TriggerObject *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TriggerObject_vtable;
        if (self->actionData != NULL)
            Mem_FreeUntagged(self->actionData);
        if (self->actionFns != NULL)
            Mem_FreeUntagged(self->actionFns);
        if (self->counterEquals != NULL)
            Mem_FreeUntagged(self->counterEquals);
        if (self->counterAbove != NULL)
            Mem_FreeUntagged(self->counterAbove);
        if (self->timers != NULL)
            Mem_FreeUntagged(self->timers);
        if (self->delays != NULL)
            Mem_FreeUntagged(self->delays);
        if (self->pending != NULL)
            Mem_FreeUntagged(self->pending);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00171f90 (1096 B) builds the volume: a sphere when radius > 0, else an
   oriented box unless extents is g_vec_0048a2d0 (then no collision object
   is made, and the code below uses whatever +0x2e4 holds). The collision
   object reports hits to OnHit and becomes a child. Room for actionCount
   actions (at least 1). */
TriggerObject *TriggerObject_Create(TriggerObject *self, const Vec4 *pos, const Vec4 *extents,
                                    const Vec4 *look, const Vec4 *up, s32 actionCount,
                                    s32 chance, float radius, const float *clock)
{
    Vec4 p, e, l, u;

    VEC4_COPY_CTOR4(&p, pos, &e, extents, &l, look, &u, up);
    CollisionObject *obj;
    void            *mem;
    s32              i;

    GameObject_Self(&self->base);
    self->position = p;
    self->extents = e;
    self->radius = radius;
    self->chance = chance;
    if (clock != NULL)
        self->clock = clock;
    if (!(self->radius <= 0.0f)) {
        mem = Mem_New(0x140, kFile, 162);
        if (mem != NULL)
            mem = (__typeof__(mem))SphereCollisionObject_ctor((CollisionObject *)mem, 1);
        obj = (__typeof__(obj))mem;
        SphereCollisionObject_SetFlags(obj, 7);
        SphereCollisionObject_Set(obj, self->radius, &self->position, 0);
        SphereCollisionObject_Update(obj);
        self->collision = obj;
    } else if (!IsNoBox(&self->extents)) {
        mem = Mem_New(0x130, kFile, 171);
        if (mem != NULL)
            mem = (__typeof__(mem))BoxCollisionObject_ctor((CollisionObject *)mem, 1);
        obj = (__typeof__(obj))mem;
        BoxCollisionObject_SetFlags(obj, 7);
        BoxCollisionObject_SetBox(obj, &g_vec_0048a2d0, &self->extents);
        BuildOrientation(self->orientation, &self->position, &l, &u, 0, 1);
        BoxCollisionObject_Update(obj);
        self->collision = obj;
    }
    self->collision->field_80 = g_collTrigger;
    CollisionObject_SetContactMode(self->collision, 1);
    self->collision->owner = self;
    self->collision->onHit = TriggerObject_OnHit;
    GameObject_AddChild(&self->base, UPCAST_M(self->collision, node),
                        GOEVENT_TICK);
    if (actionCount < 1)
        actionCount = 1;
    else
        actionCount = actionCount;
    self->actionData = (void **)Mem_Alloc(actionCount << 2, kFile, 199);
    self->actionFns = (TriggerActionFn *)Mem_Alloc(actionCount << 2, kFile, 201);
    self->counterEquals = (s32 *)Mem_Alloc(actionCount << 2, kFile, 202);
    self->counterAbove = (s32 *)Mem_Alloc(actionCount << 2, kFile, 203);
    self->delays = (float *)Mem_Alloc(actionCount << 2, kFile, 204);
    self->timers = (float *)Mem_Alloc(actionCount << 2, kFile, 205);
    self->pending = (CollisionObject **)Mem_Alloc(actionCount << 2, kFile, 206);
    for (i = 0; i < actionCount; i++) {
        self->actionFns[i] = NULL;
        self->counterEquals[i] = -1;
        self->counterAbove[i] = -1;
        self->delays[i] = 0.0f;
        self->timers[i] = 0.0f;
    }
    self->actionCapacity = actionCount;
    self->actionCount = 0;
    return self;
}

/* 0x001723e0 (96 B) enters other and the trigger in each other's pair
   list */
int TriggerObject_AddPair(TriggerObject *self, CollisionObject *other)
{
    if (other == NULL)
        return 0;
    CollisionObject_SetPaired(self->collision, 1);
    CollisionObject_AddPair(self->collision, other);
    CollisionObject_AddPair(other, self->collision);
    return 1;
}

/* 0x00172440 (80 B) */
int TriggerObject_RemovePair(TriggerObject *self, CollisionObject *other)
{
    if (other == NULL)
        return 0;
    CollisionObject_RemovePair(self->collision, other);
    CollisionObject_RemovePair(other, self->collision);
    return 1;
}

/* 0x00172490 (580 B) moves or resizes the volume. Only the existing
   shape is updated: a sphere when radius > 0, else a box when extents is
   not g_vec_0048a2d0. */
int TriggerObject_SetShape(TriggerObject *self, const Vec4 *pos, const Vec4 *extents,
                           const Vec4 *look, const Vec4 *up, float radius)
{
    CollisionObject *obj;

    self->position = *pos;
    self->extents = *extents;
    self->radius = radius;
    if (!(radius <= 0.0f) && self->collision->type == COLL_SPHERE) {
        obj = self->collision;
        SphereCollisionObject_SetCenterRadius(obj, pos, &self->radius);
        SphereCollisionObject_Update(obj);
        CollisionObject_Replace(obj);
    } else if (!IsNoBox(&self->extents) && self->collision->type == COLL_BOX) {
        obj = self->collision;
        BoxCollisionObject_SetExtents(obj, NULL, extents);
        BuildOrientation(self->orientation, pos, look, up, 0, 1);
        VIRTUAL_CALL(obj, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(
            obj, self->orientation);
        CollisionObject_Replace(obj);
    }
    return 1;
}

/* 0x001726e0 (92 B) stores the clock in the first free of the five trigger
   time slots */
void TriggerObject_RecordTime(TriggerObject *self)
{
    s32 i;

    if (self->clock == NULL)
        return;
    for (i = 0; i < 5; i++) {
        if (self->times[i] == -1.0f) {
            self->times[i] = *self->clock;
            return;
        }
    }
}

/* 0x00172740 (76 B) ignored when full */
void TriggerObject_AddAction(TriggerObject *self, void *data, TriggerActionFn fn)
{
    if (self->actionCount < self->actionCapacity) {
        self->actionData[self->actionCount] = data;
        self->actionFns[self->actionCount] = fn;
        self->actionCount++;
    }
}

/* 0x00172790 (332 B) gives the collision object its matrix (relative to
   the followed node, if any) and places it in space */
void TriggerObject_Place(TriggerObject *self, void *space)
{
    Vec4 world[4];
    Vec4 m[4];

    if (self->node != NULL) {
        SoultreeObject_GetLocal(self->node, world);
#ifdef __MWERKS__
        {
            Vec4 t[4];                  /* the product, returned by value */

            VU0_MATMUL_S(t, self->orientation, world);
            VU0_MATASSIGN(m, t);
        }
#else
        MatrixMul(m, self->orientation, world);
#endif
        VU0_MATCOPY(world, m);
        VIRTUAL_CALL(self->collision, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(
            self->collision, world);
        CollisionObject_Place(self->collision, space, 2);
    } else {
        VIRTUAL_CALL(self->collision, shapeVptr, SHAPE_SLOT_SET_MATRIX, void (*)(CollisionObject *, const Vec4 *))(
            self->collision, self->orientation);
        CollisionObject_Place(self->collision, space, 1);
    }
}

/* 0x001728e0 (712 B) vtable slot 12: follows the node, drops the contacts
   that have left (running the exit actions with TRIGF_EXIT_ACTIONS), runs
   the delayed actions whose time is up, then ticks the children */
int TriggerObject_Tick(TriggerObject *self, float dt)
{
    CollisionObject *coll;
    Vec4             m[4];
    s32 i;
    CollisionObject *other;
    s32 j;
    int inside;

    BIT_OF(self->flags, 0, 6) = BIT_OF(self->flags, 0, 5);
    BIT_OF(self->flags, 0, 5) = 0;
    if (self->node != NULL) {
        const Vec4 *world = (const Vec4 *)((u8 *)self->node + 0xc0);

        MatrixMul(m, self->orientation, world);
        CollisionObject_UpdateMatrix(self->collision, m);
    }
    for (i = 0; i < self->collision->contactCount; i++) {
        coll = self->collision;
        if (coll->contacts[i] == NULL)
            continue;
        if (coll->type == COLL_SPHERE)
            inside = SphereCollisionObject_Overlaps(coll, coll->contacts[i]);
        else
            inside = BoxCollisionObject_Overlaps(coll, coll->contacts[i]);
        if (inside)
            continue;
        other = self->collision->contacts[i];
        CollisionObject_RemoveContact(other, self->collision);
        CollisionObject_RemoveContact(self->collision, self->collision->contacts[i]);
        self->collision->contacts[i] = NULL;
        if (self->flags & TRIGF_EXIT_ACTIONS) {
            for (j = 0; j < self->actionCount; j++)
                self->actionFns[j](other, self, self->actionData[j], 0);
        }
    }
    for (i = 0; i < self->actionCount; i++) {
        if (self->timers[i] > 0.0f) {
            self->timers[i] = self->timers[i] - dt;
            if (self->timers[i] <= 0.0f) {
                self->timers[i] = 0.0f;
                self->actionFns[i](self->pending[i], self, self->actionData[i], 1);
            }
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* 0x00172bb0 (8 B, missing from the catalog) vtable slot 23 */
int TriggerObject_KeyDown(TriggerObject *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* runs (or, with a delay, schedules) action i for other */
static inline void RunAction(TriggerObject *self, s32 i, CollisionObject *other)
{
    if (self->delays[i] > 0.0f) {
        self->pending[i] = other;
        self->timers[i] = self->delays[i];
    } else {
        self->actionFns[i](other, self, self->actionData[i], 1);
    }
}

/* 0x00172bc0 (676 B) other enters: nothing if it is a contact already.
   With TRIGF_ENTER_ACTIONS, runs each action whose counter condition
   holds; with TRIGF_TRACK, other becomes a contact (both ways). The action
   code is repeated three times in the binary. */
void TriggerObject_Enter(TriggerObject *self, CollisionObject *other)
{
    s32 i;

    self->lastEntered = other;
    for (i = 0; i < self->collision->contactCount; i++) {
        if (self->collision->contacts[i] == other)
            return;
    }
    if (BIT_OF(self->flags, 0, 1)) {
        for (i = 0; i < self->actionCount; i++) {
            if (self->counterEquals[i] == -1 && self->counterAbove[i] == -1)
                RunAction(self, i, other);
            else if (self->counter == self->counterEquals[i])
                RunAction(self, i, other);
            else if (self->counterAbove[i] != -1 && self->counterAbove[i] < self->counter)
                RunAction(self, i, other);
        }
    }
    if (BIT_OF(self->flags, 0, 2) == 1) {
        CollisionObject_AddContact(self->collision, other);
        CollisionObject_AddContact(other, self->collision);
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004206b8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004206d0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004206e0 */
static const void *TriggerObject_typeinfo_bases[] = {        /* 0x004206f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TriggerObject_typeinfo[2] = { "TriggerObject", TriggerObject_typeinfo_bases };       /* 0x00420708 */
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
void *TriggerObject_vtable[] = {              /* 0x00453290 */
    (void *)TriggerObject_typeinfo, 0, (void *)TriggerObject_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)TriggerObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)TriggerObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
