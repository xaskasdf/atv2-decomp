/* wrecker.h - Wrecker (TU wrecker2.cpp, 0x1ede70-0x1f095f): the rider
 * thrown off the quad, a 150 lb rigid body with spring points on the
 * bones, its collision mesh, a ray and (over water) buoyancy, while the
 * character plays the separation, air, bounce or swim motions.
 */
#ifndef CURATED_WRECKER_H
#define CURATED_WRECKER_H

#include "curated/physics_object.h"     /* PhysicsRigidBody, the spring models, CollisionList */
#include "curated/character.h"          /* Character, CharacterMotion */

struct Water;
struct BuoyancyModel;
struct QuadWaterSplashParticleEmitter;

/* a motion and the one of the next set it leads to (-1: a random one) */
typedef struct WreckerMotion {
    CharacterMotion *motion;        /* +0x0 */
    s32         next;               /* +0x4 */
} WreckerMotion;

typedef struct WreckerSepMotion {
    CharacterMotion *motion;        /* +0x0 */
    s32         kind;               /* +0x4 WRECK_SEP_* */
    s32         next;               /* +0x8 the air motion (-1: a random one) */
} WreckerSepMotion;

/* Wrecker (vtable 0x456280 : GameObject, 0x1a0 B) */
typedef struct Wrecker {
    GameObject  base;               /* +0x000 */
    struct Terrain *terrain;        /* +0x030 */
    struct Water *water;            /* +0x034 or NULL */
    Character  *rider;              /* +0x038 a QuadzillaRider */
    SpringCollisionModel *springs;  /* +0x03c the bones' points */
    SpringCollisionDetectionModel *detection; /* +0x040 */
    struct BuoyancyModel *buoyancy; /* +0x044 with water */
    CollisionObject *bodyColl;      /* +0x048 SoultreeCollisionObject, the rider's F.col */
    CollisionObject *ray;           /* +0x04c DynamicRayCollisionObject */
    CollisionList *candidates;      /* +0x050 the quad's near objects */
    SelectiveGravityModel *gravity; /* +0x054 */
    PhysicsRigidBody *body;         /* +0x058 */
    PhysicsRigidBody *quadBody;     /* +0x05c the quad's: the rider leaves with its motion */
    struct QuadWaterSplashParticleEmitter *splash; /* +0x060 */
    u8          pad64[0xc];
    Vec4        field_70[2];        /* +0x070 cleared by Separate */
    Vec4        root[4];            /* +0x090 the model's root bone's world rows, each Tick */
    s32         state;              /* +0x0d0 WRECKER_* */
    float       motionSet;          /* +0x0d4 WRECKER_SET_* (0: none) */
    float       lastMotionSet;      /* +0x0d8 */
    s32         motion;             /* +0x0dc in the set */
    WreckerSepMotion *sepMotions;   /* +0x0e0 */
    s32         sepMotionCount;     /* +0x0e4 */
    s32         sepKindCount[6];    /* +0x0e8 by kind */
    WreckerMotion *airMotions;      /* +0x100 */
    s32         airMotionCount;     /* +0x104 */
    CharacterMotion **bounceMotions; /* +0x108 */
    s32         bounceMotionCount;  /* +0x10c */
    WreckerMotion *swimMotions;     /* +0x110 */
    s32         swimMotionCount;    /* +0x114 */
    CollisionObject **paired;       /* +0x118 objects the detection's never collide with */
    s32         pairedCount;        /* +0x11c */
    u8          pad120[4];
    float       linearDrag;         /* +0x124 0.03: of the velocity per Simulate, grounded */
    float       angularDrag;        /* +0x128 0: of the spin */
    float       speedChange;        /* +0x12c |the speed's change| over the last Simulate */
    s32         wasInWater;         /* +0x130 */
    u8          pad134[0xc];
    Vec4        peakAccel;          /* +0x140 the largest acceleration per axis (Simulate) */
    Vec4        peakImpulse;        /* +0x150 the largest spring impulse per axis (Tick..) */
    s32         landed;             /* +0x160 touched something since Separate */
    s32         touching;           /* +0x164 touching something this frame */
    SoultreeNode *rootBone;         /* +0x168 the model's first child */
    s32         field_16c;          /* +0x16c */
    s32         field_170;          /* +0x170 the quad's body collision object, as a number */
    u8          pad174[0x10];
    float       blendTime;          /* +0x184 0.5: into each motion; the separation's
                                       motion hands over this long before its end */
    float       lastBlend;          /* +0x188 the rider's blend time at the last Tick */
    s32         anchored;           /* +0x18c the model follows the body (Anchor) */
    u8          pad190[0x10];
} Wrecker;

/* Wrecker.state */
#define WRECKER_OFF             0
#define WRECKER_SEPARATING      1       /* the separation motion, off the quad */
#define WRECKER_AIR             2
#define WRECKER_BOUNCE          3
#define WRECKER_SWIM            4

/* Wrecker.motionSet */
#define WRECKER_SET_SEP         1.0f
#define WRECKER_SET_AIR         2.0f
#define WRECKER_SET_BOUNCE      3.0f
#define WRECKER_SET_SWIM        4.0f

/* WreckerSepMotion.kind (Separate; 5: a random one) */
#define WRECK_SEP_FRONT         0
#define WRECK_SEP_LEFT          1
#define WRECK_SEP_RIGHT         2
#define WRECK_SEP_REAR          3
#define WRECK_SEP_UP            4

Wrecker *Wrecker_ctor(Wrecker *self, int active);                               /* 0x001ede70 */
Wrecker *Wrecker_dtor(Wrecker *self, short flag);                               /* 0x001edfb0 */
Wrecker *Wrecker_Init(Wrecker *self, Character *rider, struct Terrain *terrain,
                      struct Water *water, PhysicsRigidBody *quadBody,
                      const char *colFile, void *space);                        /* 0x001ee090 */
void  Wrecker_LoadCollision(Wrecker *self, void *space, const char *file,
                            SoultreeNode *model);                               /* 0x001ee480 */
void  Wrecker_CreateDetection(Wrecker *self, void *space);                      /* 0x001ee580 */
void  Wrecker_SetCandidates(Wrecker *self, CollisionList *list);                /* 0x001ee630 */
void  Wrecker_AddBounceMotion(Wrecker *self, CharacterMotion *motion);          /* 0x001ee650 */
s32   Wrecker_AddAirMotion(Wrecker *self, CharacterMotion *motion, s32 next);   /* 0x001ee6c0 */
s32   Wrecker_AddSwimMotion(Wrecker *self, CharacterMotion *motion, s32 next);  /* 0x001ee760 */
s32   Wrecker_AddSepMotion(Wrecker *self, s32 kind, CharacterMotion *motion, s32 next); /* 0x001ee800 */
void  Wrecker_AddPaired(Wrecker *self, CollisionObject *coll);                 /* 0x001ee8f0 */
void  Wrecker_SetField170(Wrecker *self, struct CollisionObject *coll);        /* 0x001ee980 */
void  Wrecker_Tick(Wrecker *self, float dt);                                    /* 0x001ee990 */
void  Wrecker_Separate(Wrecker *self, s32 kind, s32 unused);                    /* 0x001efb90 */
void  Wrecker_Stop(Wrecker *self);                                              /* 0x001f0740 */
void  Wrecker_SetQuadBody(Wrecker *self, PhysicsRigidBody *body);               /* 0x001f07d0 */
void  Wrecker_AddPoint(Wrecker *self, const Vec4 *offset, SoultreeNode *bone);  /* 0x001f07e0 */
void  Wrecker_AddFloatPoint(Wrecker *self, const Vec4 *offset, SoultreeNode *bone); /* 0x001f0820 */

#endif
