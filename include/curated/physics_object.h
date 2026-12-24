/* physics_object.h - PhysicsObject (TU PhysicsObject.cpp) and the parts of
 * the physics classes it drives, for the curated TUs.
 *
 * A PhysicsObject is a prop that can be knocked about: a soultree model
 * (PSXRenderableObject), a PhysicsRigidBody, a SelectiveGravityModel, a
 * SpringCollisionModel with its SpringCollisionDetectionModel, and three
 * collision objects (the model's "m.col" and "f.col" meshes and a ray).
 * All of them are children in the object tree.
 */
#ifndef CURATED_PHYSICS_OBJECT_H
#define CURATED_PHYSICS_OBJECT_H

#include "curated/trigger_object.h"     /* CollisionObject, SearchableObject, Vec4,
                                           SoultreeNode */

/* a ray contact (CollisionObject.hit of a ray object) */
typedef struct RayHit {
    u8          pad0[0x20];
    Vec4        normal;             /* +0x20 */
    Vec4        point;              /* +0x30 */
} RayHit;

typedef struct SearchPlacement SearchPlacement; /* 0x30 B */

/* the soultree model a PhysicsObject owns (PSXRenderableObject, 0x1d0 B):
   its GameObject part is at +0x8, a second vptr at +0x168 */
#define MODEL_NODE(m)           ((GameObject *)((u8 *)(m) + 0x8))
#define MODEL_VPTR2(m)          (*(void ***)((u8 *)(m) + 0x168))
#define MODEL_FLAGS173(m)       (*(u8 *)((u8 *)(m) + 0x173))
#define MODEL_SLOT2_LOAD        0xa4    /* (const char *name, s32, s32) */

/* a quaternion (copied member by member, not a Vec4) */
typedef struct Quat {
    float       w;                  /* +0x0 */
    float       x;                  /* +0x4 */
    float       y;                  /* +0x8 */
    float       z;                  /* +0xc */
} Quat;

/* a body's integrator: y[i] advanced by dt from its derivative dydt[i]
   (dydt[n..2n-1] keep the previous step's) */
typedef void (*PhysicsIntegrator)(float dt, s32 n, float *y, float *dydt);

/* PhysicsRigidBody (vtable 0x4526d0, 0x340 B; TU PhysicsRigidBody.cpp) :
   PhysicsBody (vtable 0x452600, 0x2b0 B; TU PhysicsBody.cpp) : GameObject.
   A body driven by forces and torques: Step integrates them (second order
   Adams-Bashforth by default) and moves its soultree model; distances in
   feet, the mass in slugs. One struct for both classes. */
typedef struct PhysicsRigidBody {
    GameObject  base;               /* +0x000 */
    s32         field_30;           /* +0x030 0 */
    float       speed;              /* +0x034 |velocity|, set by Tick */
    u8          pad38[8];
    Vec4        field_40;           /* +0x040 */
    Vec4        field_50;           /* +0x050 */
    Vec4        position;           /* +0x060 the centre of mass (world), set by Step */
    Vec4        lastVelocity;       /* +0x070 the velocity before the step */
    Vec4        field_80;           /* +0x080 the acceleration: force x invMass (Step) */
    Vec4        field_90;           /* +0x090 the angular acceleration: invInertia x
                                       torque (Step) */
    Vec4        angles;             /* +0x0a0 the orientation as angles (Tick) */
    Vec4        field_b0;           /* +0x0b0 */
    Vec4        inertia[4];         /* +0x0c0 rows, in the body's frame */
    Vec4        invInertia[4];      /* +0x100 */
    Vec4        force;              /* +0x140 accumulated per step, then cleared */
    Vec4        torque;             /* +0x150 */
    Vec4        shift;              /* +0x160 a position correction (AddShift), added
                                       after the step, then cleared */
    Vec4        turn;               /* +0x170 a rotation correction (AddTurn): axis x
                                       angle, the body's frame */
    Vec4        field_180;          /* +0x180 the spring collisions' impulses; cleared
                                       per step */
    Vec4        field_190;          /* +0x190 their spin counterpart */
    Vec4        centreOfMass;       /* +0x1a0 local */
    Quat        orientation;        /* +0x1b0 from the model's matrix each step */
    s32         field_1c0;          /* +0x1c0 0 (PhysicsRigidBody's ctor) */
    s32         awake;              /* +0x1c4 nonzero: simulated */
    s32         wokeAttached;       /* +0x1c8 the attached bodies were woken */
    s32         touchCount;         /* +0x1cc */
    struct PhysicsRigidBody *touching[8]; /* +0x1d0 the bodies touched this frame */
    s32         handledCount;       /* +0x1f0 */
    struct PhysicsRigidBody *handled[8];  /* +0x1f4 the bodies whose contact with this
                                       one is handled this step */
    u32         ignoreGroups;       /* +0x214 contacts with these collision groups do
                                       not push it */
    s32         field_218;          /* +0x218 */
    s32         attachedCount;      /* +0x21c */
    float       mass;               /* +0x220 weight / 32.2 (slugs) */
    float       invMass;            /* +0x224 */
    float       field_228;          /* +0x228 966 squared */
    float       field_22c;          /* +0x22c 500 squared */
    float       maxSpeed2;          /* +0x230 the velocity's limit, squared (135 ft/s) */
    float       maxSpin2;           /* +0x234 |maxSpin| squared */
    u8          pad238[8];
    Vec4        maxSpin;            /* +0x240 the spin's limit about each axis (25) */
    Vec4        minSpin;            /* +0x250 -maxSpin */
    float       field_260;          /* +0x260 (slot 32 sets it) */
    SoultreeNode *model;            /* +0x264 */
    struct PhysicsRigidBody **attached; /* +0x268 woken with it (freed by the dtor) */
    PhysicsIntegrator integrate;    /* +0x26c */
    Vec4        velocity;           /* +0x270 world */
    Vec4        localVelocity;      /* +0x280 in the body's frame */
    Vec4        worldSpin;          /* +0x290 the angular velocity in world terms */
    Vec4        spin;               /* +0x2a0 angular velocity (the body's frame) */
    /* PhysicsRigidBody's own */
    s32         moveAxes[3];        /* +0x2b0 0: the velocity along that axis held at 0 */
    s32         spinAxes[3];        /* +0x2bc 0: the spin about that axis held at 0 */
    float       velocityHist[2][3]; /* +0x2c8 the integrators' derivatives: this step's,
                                       the last */
    float       accelHist[2][3];    /* +0x2e0 */
    u8          pad2f8[8];
    Quat        spinHist[2];        /* +0x300 the orientation's derivative */
    float       angAccelHist[2][3]; /* +0x320 */
    s32         field_338;          /* +0x338 nonzero: its owner steps it (Tick does
                                       not) */
    u8          pad33c[4];
} PhysicsRigidBody;

/* PhysicsRigidBody vtable slots (byte offsets) */
#define RB_SLOT_STEP            0x3c    /* 13 (float dt); the gravity and spring models use
                                           the same slot */
#define RB_SLOT_SET_MODEL       0x74    /* 27 (SoultreeNode *) */
#define RB_SLOT_SET_MASS        0x78    /* 28 (float) */
#define RB_SLOT_SET_INERTIA     0x7c    /* 29 (const Vec4 m[4]) */
#define RB_SLOT_SET_MAX_SPEED   0x80    /* 30 (float) */
#define RB_SLOT_SET_MAX_SPIN    0x84    /* 31 (const Vec4 *) */
#define RB_SLOT_SET_AWAKE       0x98    /* 36 (int) */
#define RB_SLOT_CLEAR_TOUCHING  0x9c    /* 37 */
#define RB_SLOT_ADD_TOUCHING    0xa0    /* 38 (PhysicsRigidBody *) */
#define RB_SLOT_CLEAR_HANDLED   0xa4    /* 39 */
#define RB_SLOT_ADD_HANDLED     0xa8    /* 40 (PhysicsRigidBody *) */
#define RB_SLOT_IS_HANDLED      0xac    /* 41 (PhysicsRigidBody *) */
#define RB_SLOT_CLEAR_HISTORY   0xb0    /* 42 */
#define RB_SLOT_GET_LOCAL_VELOCITY 0xb4 /* 43 (Vec4 *out) */
#define RB_SLOT_GET_VELOCITY    0xb8    /* 44 (Vec4 *out): the velocity (world) */
#define RB_SLOT_GET_LOCAL_SPIN  0xbc    /* 45 (Vec4 *out) */
#define RB_SLOT_GET_SPIN        0xc0    /* 46 (Vec4 *out): the spin (world) */
#define RB_SLOT_47              0xc4    /* 47 Reset: forces, motion and the integrators'
                                           history cleared */

/* SelectiveGravityModel (vtable 0x452e00 : GameObject, 0x60 B; TU
   SelectiveGravityModel.cpp): gravity for the bodies it lists */
typedef struct SelectiveGravityModel {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 */
    s32         capacity;           /* +0x34 */
    float       gravity;            /* +0x38 force per unit mass (32.2: feet/s^2) */
    u8          pad3c[4];
    Vec4        accel;              /* +0x40 y is -mass x gravity of the body last done */
    PhysicsRigidBody **bodies;      /* +0x50 */
    u8          pad54[0xc];         /* Vec4 alignment */
} SelectiveGravityModel;

#define GRAV_SLOT_INIT          0x74    /* 27 (int capacity) */
#define GRAV_SLOT_ADD_BODY      0x78    /* 28 (PhysicsRigidBody *) */
#define GRAV_SLOT_SET_GRAVITY   0x7c    /* 29 (float) */

struct Terrain;

/* a spring point or contact (0x60 B): the points are fixed on the model
   (AddPoint), the contacts come from the collision callback (AddContact) */
typedef struct SpringContact {
    Vec4        from;               /* +0x00 contacts: where the hit came from (body frame) */
    Vec4        local;              /* +0x10 on node (contacts without one: the body's model) */
    Vec4        normal;             /* +0x20 of the surface touched */
    Vec4        point;              /* +0x30 on that surface (world) */
    SoultreeNode *node;             /* +0x40 */
    u32         group;              /* +0x44 contacts: the other's collision group */
    PhysicsRigidBody *other;        /* +0x48 contacts: the other body */
    float       radius;             /* +0x4c points: added to the depth (a sphere's) */
    s32         surface;            /* +0x50 0-9, the friction used */
    u8          flags;              /* +0x54 SPRC_* */
    u8          pad55[0xb];
} SpringContact;

#define SPRC_FLAG               0x01    /* AddPoint's flag */
#define SPRC_TOUCHING           0x02    /* at the last Step */
#define SPRC_APPLY              0x04    /* contacts: the forces are applied here (not when the
                                           bodies were touching already) */

/* SpringCollisionModel (vtable 0x4538b0 : GameObject, 0x180 B; TU
   SpringCollisionModel.cpp): a rigid body held off the surfaces it
   touches by springs at its points and at the contacts the detection
   model finds, with friction */
typedef struct SpringCollisionModel {
    GameObject  base;               /* +0x000 */
    PhysicsRigidBody *body;         /* +0x030 SetBody */
    s32         field_34;           /* +0x034 1 (PhysicsObject) */
    s32         fresh;              /* +0x038 1 from ClearContacts to the next Step */
    s32         onGround;           /* +0x03c touching something after the last step */
    s32         onFloor;            /* +0x040 a contact with no body, its normal up (y > 0.8) */
    s32         onBody;             /* +0x044 a contact with another body */
    s32         groundContacts;     /* +0x048 the points are tested (the detection model sets
                                       them on the terrain; cleared without one) */
    s32         useSprings;         /* +0x04c SpringForce */
    s32         useFriction;        /* +0x050 FrictionForce */
    s32         bodyFriction;       /* +0x054 ... against other bodies too */
    s32         useImpulses;        /* +0x058 1: Impulse at each contact, stiffness2 and
                                       damping2 */
    s32         bodySprings;        /* +0x05c contacts with bodies: only SpringForce (and
                                       friction) */
    s32         bodyImpulses;       /* +0x060 the other body gets the opposite impulse, force
                                       and push */
    s32         impulseAtCentre;    /* +0x064 impulses at the centre of mass (no turning) */
    s32         wallImpulseAtCentre; /* +0x068 ... on walls (normal y < 0.8) */
    s32         bodyImpulseAtCentre; /* +0x06c ... against bodies */
    s32         stopAtMaxDepth;     /* +0x070 Stop at maxDepth (without useImpulses) */
    s32         pushOut;            /* +0x074 Impulse moves the body out by the depth
                                       (PhysicsObject 1) */
    s32         alwaysStop;         /* +0x078 Stop at every contact */
    s32         yawOnly;            /* +0x07c the forces only turn it about y */
    s32         useCentre;          /* +0x080 centre for the centre of mass */
    s32         restByForce;        /* +0x084 Impulse takes out the force into the surface
                                       (else the acceleration) */
    s32         pointsTouching;     /* +0x088 */
    s32         contactsTouching;   /* +0x08c */
    u32         group;              /* +0x090 its collision object's group (field_80) */
    s32         pointCount;         /* +0x094 */
    SpringContact *points;          /* +0x098 Alloc */
    s32         contactCount;       /* +0x09c */
    s32         capacity;           /* +0x0a0 of each */
    SpringContact *contacts;        /* +0x0a4 Alloc */
    float       maxDepth;           /* +0x0a8 the most a spring is pressed in */
    float       maxSpeed;           /* +0x0ac 10000: the speed into the surface damped at
                                       most */
    float       restScale;          /* +0x0b0 1.0: how much of it */
    float       stiffness;          /* +0x0b4 |k x mass x 32.2| (SetSprings) */
    float       damping;            /* +0x0b8 c x 2 sqrt(mass x stiffness) */
    float       stiffness2;         /* +0x0bc the same with useImpulses */
    float       damping2;           /* +0x0c0 */
    float       field_c4;           /* +0x0c4 1.0 */
    float       impulseSpin;        /* +0x0c8 1.0: the impulses' turning scale */
    float       springTorque;       /* +0x0cc the spring forces' torque scale (1.0) */
    float       bounceWall;         /* +0x0d0 restitution on walls (SetSprings) */
    float       bounceFloor;        /* +0x0d4 on floors (normal y > 0.8) */
    float       bounceLight;        /* +0x0d8 against bodies of mass 1000 or less (heavier:
                                       0.25) */
    float       frictionTorque;     /* +0x0dc the friction forces' torque scale (1.0) */
    u8          padE0[4];
    float       pushLinear;         /* +0x0e4 0.05 (PhysicsObject 0.005): of the depth moved
                                       out */
    float       pushAngular;        /* +0x0e8 0: of the turn out */
    s32         surface;            /* +0x0ec the last surface met */
    float       friction[10];       /* +0x0f0 a surface's (SetFriction) */
    u8          pad118[8];
    Vec4        centre;             /* +0x120 the centre of mass with useCentre */
    Vec4        worldCentre;        /* +0x130 the centre of mass (world), each Step */
    Vec4        relVel;             /* +0x140 the contact's velocity less the other's */
    Vec4        contactPoint;       /* +0x150 the contact worked on (world) */
    Vec4        contactNormal;      /* +0x160 */
    CollisionObject *lastContact;   /* +0x170 the first collision object touched, unless
                                       a physics object (another object replaces it) */
    u8          pad174[0xc];
} SpringCollisionModel;

/* CollisionList (0x840 B, no vtable; TU CollisionList.cpp,
   0x33e2a0-0x33e87f): the collision objects (and vegetation) near one,
   each with its distance (CollisionList_Gather). A search finds them
   within range of the center; while the object stays inside that range
   the same ones are kept and only their distances refreshed */
typedef struct CollisionListEntry {
    CollisionObject *obj;           /* +0x0 or an EcoInstance */
    float       dist;               /* +0x4 */
} CollisionListEntry;

typedef struct CollisionList {
    CollisionListEntry entries[0x100]; /* +0x000 */
    s32         count;              /* +0x800 */
    u8          pad804[0xc];
    Vec4        center;             /* +0x810 the last search's */
    float       range;              /* +0x820 what it covered around center (the nearest
                                       side of the area searched), minRange .. maxRange */
    float       minRange;           /* +0x824 the ctor's (40); the search's half size */
    float       maxRange;           /* +0x828 (50) */
    s32         noVegetation;       /* +0x82c */
    s32         valid;              /* +0x830 searched once */
    u8          pad834[0xc];
} CollisionList;

CollisionList *CollisionList_ctor(CollisionList *self, float minRange, float maxRange); /* 0x0033e2a0 */
void  CollisionList_Gather(CollisionList *self, CollisionObject *obj, u32 mask); /* 0x0033e4b0 */

/* SpringCollisionDetectionModel (vtable 0x453830 : GameObject, 0x80 B; TU
   SpringCollisionDetectionModel.cpp): finds the contacts of a spring
   model's points, through a collision object (rays from the points' box
   centre to each point, or the model's own collision object) and the
   terrain */
typedef struct SpringCollisionDetectionModel {
    GameObject  base;               /* +0x00 */
    SpringCollisionModel *springs;  /* +0x30 */
    struct Terrain *terrain;        /* +0x34 */
    CollisionObject *coll;          /* +0x38 */
    u8          pad3c[4];
    Vec4        centre;             /* +0x40 the box of the points (dynamic rays) */
    Vec4        halfSize;           /* +0x50 */
    Vec4       *rays;               /* +0x60 new[] dynamic rays: the centre, a point */
    s32         field_64;           /* +0x64 0; PhysicsObject sets 1 */
    s32         enabled;            /* +0x68 1: Step collides */
    s32         clearContacts;      /* +0x6c 1: Step clears the spring model's contacts */
    s32        *candidateCount;     /* +0x70 with candidates: CollisionObject_CollideWith */
    CollisionObject **candidates;   /* +0x74 the objects to collide with (else all) */
    struct CollisionList *list;     /* +0x78 CollisionObject_CollideList instead */
    u8          pad7c[4];
} SpringCollisionDetectionModel;

/* PhysicsObject (vtable 0x453210 : SearchableGameObject, 0x1a0 B). The
   drags settle from their base towards their rest values while the object
   lies still (settleTime), and the body sleeps once slow enough. */
typedef struct PhysicsObject {
    GameObject  base;               /* +0x000 */
    SearchableObject search;        /* +0x030 */
    u8          pad34[4];
    s32         wakeOnHit;          /* +0x038 1: an f.col hit wakes the body */
    s32         sleepOffscreen;     /* +0x03c 1: sleeps when grounded and not drawn */
    s32         bounces;            /* +0x040 may switch to bouncing */
    s32         bouncing;           /* +0x044 airborne longer than bounceDelay: ray contacts */
    s32         geomPrepared;       /* +0x048 set by PrepareGeom, cleared by Tick */
    s32         enteredWater;       /* +0x04c in water at this step, not at the last */
    s32         inWater;            /* +0x050 */
    u8          pad54[0xc];
    Vec4        position;           /* +0x060 */
    Vec4        axisA;              /* +0x070 orientation (the model's node 0) */
    Vec4        axisB;              /* +0x080 */
    Vec4        sweep[2];           /* +0x090 last safe position, current position */
    Vec4        hitNormal;          /* +0x0b0 of the last ray contact */
    void       *water;              /* +0x0c0 water surface (General_Info), or NULL */
    void       *renderSpace;        /* +0x0c4 the model's search space */
    void       *collisionSpace;     /* +0x0c8 the collision objects' space */
    SearchPlacement *placement;     /* +0x0cc */
    Vec4        impulse;            /* +0x0d0 */
    PhysicsRigidBody *body;         /* +0x0e0 */
    SelectiveGravityModel *gravity; /* +0x0e4 */
    SpringCollisionDetectionModel *detection; /* +0x0e8 */
    SpringCollisionModel *springs;  /* +0x0ec */
    CollisionObject *meshColl;      /* +0x0f0 RayCollisionObject, <name>m.col */
    CollisionObject *shapeColl;     /* +0x0f4 SoultreeCollisionObject, <name>f.col */
    CollisionObject *ray;           /* +0x0f8 DynamicRayCollisionObject */
    float       airDrag;            /* +0x0fc force -airDrag * speed * speed */
    float       waterDrag;          /* +0x100 */
    float       waterSpinDrag;      /* +0x104 */
    float       buoyancy;           /* +0x108 */
    float       righting;           /* +0x10c torque towards upright in water */
    float       floatOffset;        /* +0x110 */
    float       airDragBase;        /* +0x114 */
    float       airDragRest;        /* +0x118 50 */
    float       restitution;        /* +0x11c 0 */
    float       spinScale;          /* +0x120 1 */
    float       size;               /* +0x124 length of the model's bounds vector */
    float       invSize;            /* +0x128 */
    u8          pad12c[4];
    Vec4        spinDrag;           /* +0x130 per component */
    Vec4        spinDragBase;       /* +0x140 */
    Vec4        spinDragRest;       /* +0x150 (200, 200, 200) */
    float       airTime;            /* +0x160 */
    float       bounceDelay;        /* +0x164 0.5 */
    float       maxSpeed;           /* +0x168 in the last Tick */
    float       maxSpin;            /* +0x16c */
    float       restTimer;          /* +0x170 0 .. 2 x settleTime */
    float       settleTime;         /* +0x174 <= 0: no settling */
    float       sleepSpeed;         /* +0x178 10 */
    float       sleepSpin;          /* +0x17c 0.5 */
    float       sleepMaxSpeed;      /* +0x180 10 */
    float       sleepMaxSpin;       /* +0x184 1 */
    s32        *rayCount;           /* +0x188 with rayObjects: what the ray is cast against */
    CollisionObject **rayObjects;   /* +0x18c (else all) */
    SoultreeNode *model;            /* +0x190 PSXRenderableObject */
    s32         field_194;          /* +0x194 */
    u8          pad198[8];
} PhysicsObject;

/* PhysicsObject vtable slots past GameObject's (byte offsets) */
#define PO_SLOT_SET_PHYSICS     0x74    /* 27 */
#define PO_SLOT_STEP            0x78    /* 28 (float dt) */
#define PO_SLOT_PLACE           0x7c    /* 29 */

PhysicsObject *PhysicsObject_ctor(PhysicsObject *self, int active);             /* 0x0016f540 */
PhysicsObject *PhysicsObject_dtor(PhysicsObject *self, short flag);             /* 0x0016f6f0 */
PhysicsObject *PhysicsObject_Create(PhysicsObject *self, Vec4 pos, Vec4 axisA,
                                    Vec4 axisB, void *detectArg, void *water,
                                    const char *name, void *renderSpace,
                                    void *collisionSpace);                     /* 0x0016f780 */
PhysicsObject *PhysicsObject_Attach(PhysicsObject *self, SoultreeNode *model, void *detectArg,
                                    void *water, const char *name, void *renderSpace,
                                    void *collisionSpace);                     /* 0x0016f940 */

void  PhysicsObject_WakeAction(CollisionObject *other, TriggerObject *trigger, void *data,
                              int entering);                            /* 0x0016f510 */

/* PhysicsAnimatedBody (vtable 0x45e940 : PhysicsBody, 0x330 B; TU
   PhysicsAnimatedBody.cpp): a body its model moves - its velocity and
   spin read back from the model's world matrix this frame and the last;
   the PhysicsBody fields (to +0x2b0) through the PhysicsRigidBody view */
typedef struct PhysicsAnimatedBody {
    u8          body[0x2b0];        /* +0x000 PhysicsBody's (a PhysicsRigidBody view) */
    Vec4        matrix[4];          /* +0x2b0 the model's world matrix at this Tick */
    Vec4        lastMatrix[4];      /* +0x2f0 at the last */
} PhysicsAnimatedBody;

#define PAB(b)                  ((PhysicsAnimatedBody *)(b))

PhysicsRigidBody *PhysicsAnimatedBody_ctor(PhysicsRigidBody *self, int active); /* 0x002dacc0 */
PhysicsRigidBody *PhysicsAnimatedBody_dtor(PhysicsRigidBody *self, short flag); /* 0x002dad10 */
void  PhysicsAnimatedBody_Reset(PhysicsRigidBody *self);                        /* 0x002dad70 */
void  PhysicsAnimatedBody_GetLocalVelocity(Vec4 *out, PhysicsRigidBody *self);  /* 0x002dae40 */
void  PhysicsAnimatedBody_GetVelocity(Vec4 *out, PhysicsRigidBody *self);       /* 0x002daea0 */
void  PhysicsAnimatedBody_GetLocalSpin(Vec4 *out, PhysicsRigidBody *self);      /* 0x002daf80 */
void  PhysicsAnimatedBody_GetSpin(Vec4 *out, PhysicsRigidBody *self);           /* 0x002dafe0 */
int   PhysicsAnimatedBody_Tick(PhysicsRigidBody *self, float dt);               /* 0x002db170 */

#endif /* CURATED_PHYSICS_OBJECT_H */
