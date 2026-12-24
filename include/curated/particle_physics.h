/* particle_physics.h - the constrained particles (TU
 * ConstrainedParticlePhysics.cpp, 0x333c90-0x33496f) and the cord made of
 * them (TU SegmentedCord.cpp), for the curated TUs: a ParticleSystem
 * moves its particles by Verlet steps (their forces from a callback),
 * then satisfies its constraints (distances between particles or to an
 * anchor, half-spaces) a number of times.
 */
#ifndef CURATED_PARTICLE_PHYSICS_H
#define CURATED_PARTICLE_PHYSICS_H

#include "curated/game_object.h"
#include "curated/collision_object.h"  /* Vec4 */

/* a particle (vtable 0x460658 at +0x50, 0x60 B) */
typedef struct PhysicsParticle {
    s32         index;              /* +0x00 in its system */
    u8          pad4[0xc];
    Vec4        prev;               /* +0x10 the position a step ago (the origin: none) */
    Vec4        pos;                /* +0x20 */
    Vec4        vel;                /* +0x30 from the last step */
    Vec4        accel;              /* +0x40 the forces this step (cleared by it) */
    void      **vptr;               /* +0x50 */
    u8          pad54[0xc];
} PhysicsParticle;

/* a constraint (ParticleConstraint, vtable 0x4605d0, 4 B; slot 3 Apply) */
typedef struct ParticleConstraint {
    void      **vptr;               /* +0x00 */
} ParticleConstraint;

#define CONSTRAINT_SLOT_APPLY   0x0c

/* a distance (ParticleDistanceConstraint, vtable 0x4605c0, 0x18 B): b kept
   length from a (both moved halfway) or from the anchor (b only) */
typedef struct ParticleDistanceConstraint {
    ParticleConstraint base;        /* +0x00 */
    s32         fixed;              /* +0x04 only b moves */
    float       length;             /* +0x08 */
    Vec4       *anchor;             /* +0x0c instead of a; NULL */
    PhysicsParticle *a;             /* +0x10 */
    PhysicsParticle *b;             /* +0x14 */
} ParticleDistanceConstraint;

/* a half-space (ParticlePlaneConstraint, vtable 0x4605b0, 0x14 B): the
   particles pushed out to the plane through point along normal */
typedef struct ParticlePlaneConstraint {
    ParticleConstraint base;        /* +0x00 */
    Vec4       *point;              /* +0x04 */
    Vec4       *normal;             /* +0x08 */
    s32         count;              /* +0x0c */
    PhysicsParticle **particles;    /* +0x10 Mem_Alloc'd copy */
} ParticlePlaneConstraint;

/* ParticleSystem (vtable 0x4605e0 : GameObject, 0x58 B) */
typedef struct ParticleSystem {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 */
    s32         preCount;           /* +0x34 */
    s32         postCount;          /* +0x38 */
    s32         iterations;         /* +0x3c 1: the post constraints' passes */
    PhysicsParticle *particles;     /* +0x40 new[] */
    ParticleConstraint **pre;       /* +0x44 applied once before the step */
    ParticleConstraint **post;      /* +0x48 after it */
    void       *userData;           /* +0x4c */
    void      (*forces)(PhysicsParticle *p, struct ParticleSystem *sys); /* +0x50 each
                                       particle before its step */
    void      (*after)(struct ParticleSystem *sys, void *userData); /* +0x54 */
} ParticleSystem;

/* a cord (SegmentedCord, vtable 0x460670 : GameObject, 0x80 B; TU
   SegmentedCord.cpp): segments of a model hanging from a point on a node,
   each a particle of its system, kept a length apart */
typedef struct SegmentedCord {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 the segments */
    u8          pad34[0xc];
    Vec4        offset;             /* +0x40 the hanging point, on attach */
    Vec4        anchor;             /* +0x50 it in the world (each Tick) */
    void       *owner;              /* +0x60 its +0x4c8: the search spaces */
    struct SoultreeNode **segments; /* +0x64 */
    struct SoultreeNode *attach;    /* +0x68 */
    ParticleDistanceConstraint **links; /* +0x6c */
    ParticleSystem *system;         /* +0x70 */
    u8          pad74[0xc];
} SegmentedCord;

PhysicsParticle *PhysicsParticle_ctor(PhysicsParticle *self);                   /* 0x00333c90 */
PhysicsParticle *PhysicsParticle_dtor(PhysicsParticle *self, short flag);       /* 0x00333d00 */
void  PhysicsParticle_Step(PhysicsParticle *self, float dt);                    /* 0x00333d50 */
ParticleSystem *ParticleSystem_ctor(ParticleSystem *self, int active);          /* 0x00333f70 */
ParticleSystem *ParticleSystem_dtor(ParticleSystem *self, short flag);          /* 0x00333fd0 */
void  ParticleSystem_Init(ParticleSystem *self, s32 count, s32 preCount,
                          ParticleConstraint **pre, s32 postCount, ParticleConstraint **post,
                          void *userData);                                      /* 0x00334070 */
int   ParticleSystem_Tick(ParticleSystem *self, float dt);                      /* 0x003341d0 */
ParticleConstraint *ParticleConstraint_ctor(ParticleConstraint *self);          /* 0x00334350 */
ParticleConstraint *ParticleConstraint_dtor(ParticleConstraint *self, short flag); /* 0x00334370 */
void  ParticleConstraint_Apply(ParticleConstraint *self);                       /* 0x003343c0 */
ParticleDistanceConstraint *ParticleDistanceConstraint_ctor(ParticleDistanceConstraint *self); /* 0x003343d0 */
ParticleDistanceConstraint *ParticleDistanceConstraint_dtor(ParticleDistanceConstraint *self,
                                                            short flag);        /* 0x00334420 */
void  ParticleDistanceConstraint_Set(ParticleDistanceConstraint *self, float length,
                                    PhysicsParticle *a, PhysicsParticle *b, Vec4 *anchor,
                                    s32 fixed);                                 /* 0x00334480 */
void  ParticleDistanceConstraint_Apply(ParticleDistanceConstraint *self);       /* 0x003344a0 */
ParticlePlaneConstraint *ParticlePlaneConstraint_ctor(ParticlePlaneConstraint *self); /* 0x00334710 */
ParticlePlaneConstraint *ParticlePlaneConstraint_dtor(ParticlePlaneConstraint *self,
                                                      short flag);              /* 0x00334760 */
void  ParticlePlaneConstraint_Set(ParticlePlaneConstraint *self, Vec4 *point, Vec4 *normal,
                                  s32 count, PhysicsParticle **particles);      /* 0x003347e0 */
void  ParticlePlaneConstraint_Apply(ParticlePlaneConstraint *self);             /* 0x00334850 */

SegmentedCord *SegmentedCord_ctor(SegmentedCord *self, int active);           /* 0x00334a00 */
SegmentedCord *SegmentedCord_dtor(SegmentedCord *self, short flag);             /* 0x00334a70 */
void  SegmentedCord_Init(SegmentedCord *self, s32 count, float length, const char *model,
                         void *owner, s32 space, struct SoultreeNode *attach,
                         const Vec4 *offset, const char *lastModel);            /* 0x00334b70 */
int   SegmentedCord_Tick(SegmentedCord *self, float dt);                        /* 0x00334f80 */

#endif /* CURATED_PARTICLE_PHYSICS_H */
