/* buoyancy_model.h - BuoyancyModel (TU BuoyancyModel.cpp,
 * 0x33d960-0x33e29f), for the curated TUs: a rigid body's floating. Each
 * Step, every point (on a node of the body's model) under the water's
 * surface pushes the body up by a damped spring on its depth and stirs
 * the water; a body in the water is also dragged by its velocity. Above
 * fastSpeed a second point set and spring would be used (nothing fills
 * it). The wrecked rider (Wrecker) floats with one.
 */
#ifndef CURATED_BUOYANCY_MODEL_H
#define CURATED_BUOYANCY_MODEL_H

#include "curated/physics_object.h"     /* PhysicsRigidBody, GameObject, Vec4 */

struct Water;

/* a point (0x30 B) */
typedef struct BuoyancyPoint {
    Vec4        local;              /* +0x00 on node */
    Vec4        world;              /* +0x10 at the last Step (then its y the surface's) */
    struct SoultreeNode *node;      /* +0x20 */
    s32         field_24;           /* +0x24 0 */
    u8          pad28[8];
} BuoyancyPoint;

/* BuoyancyModel (0x70 B): GameObject (vtable 0x460c90; slot 13 Step) */
typedef struct BuoyancyModel {
    GameObject  base;               /* +0x00 */
    PhysicsRigidBody *body;         /* +0x30 */
    struct Water *water;            /* +0x34 */
    s32         inWater;            /* +0x38 a point was under at the last Step */
    s32         fastCount;          /* +0x3c */
    BuoyancyPoint *fastPoints;      /* +0x40 used above fastSpeed (never set) */
    BuoyancyPoint *fastLast;        /* +0x44 */
    s32         count;              /* +0x48 */
    BuoyancyPoint *points;          /* +0x4c Mem_Realloc'd by AddPoint */
    BuoyancyPoint *last;            /* +0x50 */
    float       maxDepth;           /* +0x54 a point's depth at most */
    float       fastK;              /* +0x58 the springs: stiffness (per foot of depth) */
    float       fastC;              /* +0x5c and damping */
    float       k;                  /* +0x60 */
    float       c;                  /* +0x64 */
    float       drag;               /* +0x68 times the velocity, while in the water */
    float       fastSpeed;          /* +0x6c */
} BuoyancyModel;

BuoyancyModel *BuoyancyModel_ctor(BuoyancyModel *self, int active);             /* 0x0033d960 */
BuoyancyModel *BuoyancyModel_dtor(BuoyancyModel *self, short flag);             /* 0x0033d9e0 */
BuoyancyModel *BuoyancyModel_SetBody(BuoyancyModel *self, PhysicsRigidBody *body,
                                     struct Water *water);                      /* 0x0033da80 */
void  BuoyancyModel_SetParams(BuoyancyModel *self, float maxDepth, float fastStiffness,
                              float fastDamping, float stiffness, float damping,
                              float fastSpeed, float drag);                     /* 0x0033da90 */
void  BuoyancyModel_AddPoint(BuoyancyModel *self, const Vec4 *p,
                             struct SoultreeNode *node);                        /* 0x0033dbd0 */
int   BuoyancyModel_Step(BuoyancyModel *self, float dt);                        /* 0x0033dd90 */

#endif /* CURATED_BUOYANCY_MODEL_H */
