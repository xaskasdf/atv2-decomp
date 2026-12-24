/* ConstrainedParticlePhysics.cpp - curated reconstruction of TU
 * "ConstrainedParticlePhysics.cpp" (0x333c90-0x33496f, asserts at
 * 0x4462a0): PhysicsParticle, ParticleSystem (vtable 0x4605e0 :
 * GameObject) and the constraints (curated/particle_physics.h). The
 * IOP module loader ends before it; SegmentedCord.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/particle_physics.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/vec4_make.h"
#include "curated/psx_render.h"         /* Mem_*, memcpy */
#include "curated/v4.h"

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern float sqrtf(float x);                                                    /* sqrt.s */

static const char kFile[] = "ConstrainedParticlePhysics.cpp";

#define PARTICLE_VTABLE         (PhysicsParticle_vtable)
#define PARTICLESYSTEM_VTABLE   (ParticleSystem_vtable)
#define CONSTRAINT_VTABLE       (ParticleConstraint_vtable)
#define DISTANCE_VTABLE         (ParticleDistanceConstraint_vtable)
#define PLANE_VTABLE            (ParticlePlaneConstraint_vtable)

/* the vector header (static initializer 0x00451170) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b82f0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8300 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8310 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8320 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* ============================== PhysicsParticle */

/* 0x00333c90 (104 B) at the origin, still */
PhysicsParticle *PhysicsParticle_ctor(PhysicsParticle *self)
{
    self->vptr = PARTICLE_VTABLE;
    Vec4_Default(&self->prev);
    Vec4_Default(&self->pos);
    Vec4_Default(&self->vel);
    Vec4_Default(&self->accel);
    self->index = 0;
    self->prev = s_origin;
    self->pos = s_origin;
    self->vel = s_origin;
    self->accel = s_origin;
    return self;
}

/* 0x00333d00 (76 B) */
PhysicsParticle *PhysicsParticle_dtor(PhysicsParticle *self, short flag)
{
    if (self != NULL) {
        self->vptr = PARTICLE_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00333d50 (536 B) a Verlet step of dt (none at 0): the velocity from
   the last one (a particle never moved starts from where it is), the
   forces used up */
void PhysicsParticle_Step(PhysicsParticle *self, float dt)
{
    V4 next;

    if (0.0f == dt)
        return;
    u8 c_ = self->prev.x == s_origin.x && self->prev.y == s_origin.y && self->prev.z == s_origin.z;

    if (c_ != 0)
        self->prev = self->pos;
    /* Verlet: 2 pos - prev + accel dt^2; the velocity from the last step */
    next = *(const V4 *)&self->pos * 2.0f - *(const V4 *)&self->prev + *(const V4 *)&self->accel * dt * dt;
    *(V4 *)&self->vel = (*(const V4 *)&self->pos - *(const V4 *)&self->prev) / dt;
    self->prev = self->pos;
    self->pos = next;
    self->accel = s_origin;
}

/* ============================== ParticleSystem */

/* 0x00333f70 (96 B) */
ParticleSystem *ParticleSystem_ctor(ParticleSystem *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = PARTICLESYSTEM_VTABLE;
    self->count = 0;
    self->preCount = 0;
    self->postCount = 0;
    self->iterations = 1;
    self->particles = NULL;
    self->pre = NULL;
    self->post = NULL;
    self->forces = NULL;
    self->after = NULL;
    self->userData = NULL;
    return self;
}

/* 0x00333fd0 (156 B) GameObject vtable slot 0: the particles and the
   constraint lists (not the constraints) */
ParticleSystem *ParticleSystem_dtor(ParticleSystem *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PARTICLESYSTEM_VTABLE;
        if (self->particles != NULL)
            __destroy_new_array(self->particles, (void *)PhysicsParticle_dtor);
        if (self->pre != NULL)
            Mem_FreeUntagged(self->pre);
        if (self->post != NULL)
            Mem_FreeUntagged(self->post);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00334070 (352 B) count particles (numbered) and copies of the
   constraint lists */
void ParticleSystem_Init(ParticleSystem *self, s32 count, s32 preCount, ParticleConstraint **pre,
                         s32 postCount, ParticleConstraint **post, void *userData)
{
    s32 i;

    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    self->count = count;
    self->particles = (PhysicsParticle *)__construct_new_array(
        Mem_Alloc(self->count * 0x60 + 0x10, kFile, 107), (void *)PhysicsParticle_ctor,
        (void *)PhysicsParticle_dtor, 0x60, self->count);
    for (i = 0; i < self->count; i++)
        self->particles[i].index = i;
    self->preCount = preCount;
    if (self->preCount > 0) {
        self->pre = (ParticleConstraint **)Mem_Alloc(self->preCount * 4, kFile, 118);
        memcpy(self->pre, pre, self->preCount * 4);
    }
    self->postCount = postCount;
    if (self->postCount > 0) {
        self->post = (ParticleConstraint **)Mem_Alloc(self->postCount * 4, kFile, 126);
        memcpy(self->post, post, self->postCount * 4);
    }
    self->userData = userData;
    GameObject_Self(&self->base);
}

/* the constraint's Apply (its slot 3) */
#define CONSTRAINT_APPLY(c)     VIRTUAL_CALL((c), vptr, CONSTRAINT_SLOT_APPLY, void (*)(ParticleConstraint *))(c)

/* 0x003341d0 (380 B) GameObject vtable slot 12: the pre constraints, each
   particle's forces and step, the post constraints iterations times, the
   after callback */
int ParticleSystem_Tick(ParticleSystem *self, float dt)
{
    static s32 s_unused = -1;       /* 0x004b8330, guarded (gp-0x7930) */
    PhysicsParticle *p, *end;
    s32 i, j;

    (void)s_unused;
    for (i = 0; i < self->preCount; i++)
        CONSTRAINT_APPLY(self->pre[i]);
    end = self->particles + self->count;
    for (p = self->particles; p < end; p++) {
        if (self->forces != NULL)
            self->forces(p, self);
        PhysicsParticle_Step(p, dt);
    }
    for (i = 0; i < self->iterations; i++)
        for (j = 0; j < self->postCount; j++)
            CONSTRAINT_APPLY(self->post[j]);
    if (self->after != NULL)
        self->after(self, self->userData);
    return GameObject_Tick(&self->base, dt);
}

/* ============================== the constraints */

/* 0x00334350 (16 B) */
ParticleConstraint *ParticleConstraint_ctor(ParticleConstraint *self)
{
    self->vptr = CONSTRAINT_VTABLE;
    return self;
}

/* 0x00334370 (76 B) slot 2 */
ParticleConstraint *ParticleConstraint_dtor(ParticleConstraint *self, short flag)
{
    if (self != NULL) {
        self->vptr = CONSTRAINT_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003343c0 (8 B) slot 3: nothing */
void ParticleConstraint_Apply(ParticleConstraint *self)
{
    (void)self;
}

/* 0x003343d0 (72 B) */
ParticleDistanceConstraint *ParticleDistanceConstraint_ctor(ParticleDistanceConstraint *self)
{
    ParticleConstraint_ctor(&self->base);
    self->base.vptr = DISTANCE_VTABLE;
    self->fixed = 0;
    self->length = 0.0f;
    self->anchor = NULL;
    self->a = NULL;
    self->b = NULL;
    return self;
}

/* 0x00334420 (96 B) */
ParticleDistanceConstraint *ParticleDistanceConstraint_dtor(ParticleDistanceConstraint *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.vptr = DISTANCE_VTABLE;
        ParticleConstraint_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00334480 (24 B) */
void ParticleDistanceConstraint_Set(ParticleDistanceConstraint *self, float length,
                                    PhysicsParticle *a, PhysicsParticle *b, Vec4 *anchor,
                                    s32 fixed)
{
    self->fixed = fixed;
    self->length = length;
    self->a = a;
    self->b = b;
    self->anchor = anchor;
}

/* b's x, y and z added to a's (inlined) */
static inline void Vec4_AddTo3(Vec4 *a, const Vec4 &b)
{
    a->x = a->x + b.x;
    a->y = a->y + b.y;
    a->z = a->z + b.z;
}

/* b's x, y and z taken from a's (inlined) */
static inline void Vec4_SubFrom3(Vec4 *a, const Vec4 &b)
{
    a->x = a->x - b.x;
    a->y = a->y - b.y;
    a->z = a->z - b.z;
}

/* 0x003344a0 (620 B) slot 3: b set length from a (each moved half the
   error) or from the anchor (b moved all of it); nothing at distance 0 */
void ParticleDistanceConstraint_Apply(ParticleDistanceConstraint *self)
{
    Vec4 d, dir;
    float len2, len, inv, k;

    Vec4_Default(&d);
    Vec4_Default(&dir);
    if (self->anchor != NULL)
        d = Vec4Diff(self->b->pos, *self->anchor);
    else
        d = Vec4Diff(self->b->pos, self->a->pos);
    len2 = (d.x * d.x + d.y * d.y) + d.z * d.z;
    if (0.0f == len2)
        return;
    len = SQRTF(len2);
    inv = 1.0f / len;
    dir = Vec4Scaled(d, inv);
    if (self->anchor != NULL || self->fixed != 0) {
        k = self->length - len;
        d = Vec4Scaled(dir, k);
        Vec4_AddTo3(&self->b->pos, d);
    } else {
        k = 0.5f * (self->length - len);
        d = Vec4Scaled(dir, k);
        Vec4_SubFrom3(&self->a->pos, d);
        Vec4_AddTo3(&self->b->pos, d);
    }
}

/* 0x00334710 (68 B) */
ParticlePlaneConstraint *ParticlePlaneConstraint_ctor(ParticlePlaneConstraint *self)
{
    ParticleConstraint_ctor(&self->base);
    self->base.vptr = PLANE_VTABLE;
    self->point = NULL;
    self->normal = NULL;
    self->count = 0;
    self->particles = NULL;
    return self;
}

/* 0x00334760 (124 B) the particle list */
ParticlePlaneConstraint *ParticlePlaneConstraint_dtor(ParticlePlaneConstraint *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PLANE_VTABLE;
        if (self->particles != NULL)
            Mem_FreeUntagged(self->particles);
        ParticleConstraint_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x003347e0 (108 B) the plane and a copy of the particle list */
void ParticlePlaneConstraint_Set(ParticlePlaneConstraint *self, Vec4 *point, Vec4 *normal,
                                 s32 count, PhysicsParticle **particles)
{
    self->point = point;
    self->normal = normal;
    self->count = count;
    if (self->count > 0) {
        self->particles = (PhysicsParticle **)Mem_Alloc(self->count * 4, kFile, 397);
        memcpy(self->particles, particles, self->count * 4);
    }
}

/* 0x00334850 (288 B) slot 3: each particle behind the plane moved onto
   it along the normal (VU0 dot) */
void ParticlePlaneConstraint_Apply(ParticlePlaneConstraint *self)
{
    PhysicsParticle *p;
    Vec4 d;
    float dist;
    s32 i;

    VU0_SET_DEFAULT(&d);
    for (i = 0; i < self->count; i++) {
        p = self->particles[i];
        d = Vec4Diff(*self->point, p->pos);
        dist = VU0_DOT3(self->normal, &d);
        if (dist <= 0.0f)
            continue;
        Vec4_AddTo3(&p->pos, Vec4Scaled(*self->normal, dist));
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *ParticleConstraint_typeinfo[2] = { "ParticleConstraint", 0 };  /* 0x004462f8 */
static const void *ParticlePlaneConstraint_typeinfo_bases[] = { /* 0x00446300 */
    (void *)ParticleConstraint_typeinfo, 0, 0, 0,
};
static const void *ParticlePlaneConstraint_typeinfo[2] = { "ParticlePlaneConstraint", ParticlePlaneConstraint_typeinfo_bases }; /* 0x00446310 */
static const void *ParticleDistanceConstraint_typeinfo_bases[] = { /* 0x00446340 */
    (void *)ParticleConstraint_typeinfo, 0, 0, 0,
};
static const void *ParticleDistanceConstraint_typeinfo[2] = { "ParticleDistanceConstraint", ParticleDistanceConstraint_typeinfo_bases }; /* 0x00446350 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00446378 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00446390 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004463a0 */
static const void *ParticleSystem_typeinfo_bases[] = {       /* 0x004463b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ParticleSystem_typeinfo[2] = { "ParticleSystem", ParticleSystem_typeinfo_bases };      /* 0x004463c8 */
static const void *PhysicsParticle_typeinfo[2] = { "PhysicsParticle", 0 };     /* 0x004463e0 */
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
void *ParticlePlaneConstraint_vtable[] = {    /* 0x004605b0 */
    (void *)ParticlePlaneConstraint_typeinfo, 0, (void *)ParticlePlaneConstraint_dtor,
    (void *)ParticlePlaneConstraint_Apply,
};
void *ParticleDistanceConstraint_vtable[] = { /* 0x004605c0 */
    (void *)ParticleDistanceConstraint_typeinfo, 0, (void *)ParticleDistanceConstraint_dtor,
    (void *)ParticleDistanceConstraint_Apply,
};
void *ParticleConstraint_vtable[] = {         /* 0x004605d0 */
    (void *)ParticleConstraint_typeinfo, 0, (void *)ParticleConstraint_dtor, (void *)ParticleConstraint_Apply,
};
void *ParticleSystem_vtable[] = {             /* 0x004605e0 */
    (void *)ParticleSystem_typeinfo, 0, (void *)ParticleSystem_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)ParticleSystem_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *PhysicsParticle_vtable[] = {            /* 0x00460658 */
    (void *)PhysicsParticle_typeinfo, 0, (void *)PhysicsParticle_dtor,
};
