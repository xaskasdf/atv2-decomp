/* quad_vehicle.h - the quad (ATV) and its helpers, for the curated TUs:
 * ArcadeTireModel (TU 0x1d8400-0x1d931f), QuadVehicle (TU QuadVehicle.cpp,
 * 0x1dc910-0x1def0f) and AnimatedQuadVehicle (TU 0x1d5120-0x1d83ff). The
 * tire, engine and air control models are other TUs; only the fields the
 * quad uses are named.
 */
#ifndef CURATED_QUAD_VEHICLE_H
#define CURATED_QUAD_VEHICLE_H

#include "curated/physics_object.h"     /* PhysicsRigidBody, GameObject, Vec4 */
#include "curated/quad_particles.h"     /* the quad's emitters */
#include "curated/math_util.h"        /* Curve */

struct Water;

/* a surface's handling for the quad (0x20 B, an array at +0x3b0 of the
   quad's physics settings - the ATV's .phy - indexed by the surface
   touched) */
typedef struct QuadSurface {
    float       field_0;            /* +0x00 */
    float       grip;               /* +0x04 the tires' lateral grip */
    float       drag;               /* +0x08 times the speed squared */
    float       traction;           /* +0x0c under 1 (and over 0): a driven wheel spins
                                       that much faster than the ground */
    float       rearGrip;           /* +0x10 the rear's, when the model asks */
    float       brakeGrip;          /* +0x14 the brakes' and bearings' friction scale;
                                       under 1, braking locks the wheel */
    u8          pad18[8];
} QuadSurface;

#define QUAD_SURFACES(s)        (*(QuadSurface **)((u8 *)(s) + 0x3b0))

/* ArcadeTireModel (vtable 0x455900 : GameObject, 0xa0 B): the arcade
   handling forces put on the quad's rigid body each step - the slope's
   pull, the front and rear tires' lateral grip (the front steered),
   the surface's drag and the creep held off at low speed */
typedef struct ArcadeTireModel {
    GameObject  base;               /* +0x00 */
    s32         field_30;           /* +0x30 1 (set by the quad) */
    s32         tiresOn;            /* +0x34 the tire forces */
    s32         slopeOn;            /* +0x38 the slope's pull */
    s32         fullFront;          /* +0x3c 0: the front grip times frontScale */
    u8          surface;            /* +0x40 the QuadSurface used */
    u8          pad41[3];
    float       grip;               /* +0x44 1 */
    float       field_48;           /* +0x48 0.75 */
    float       frontScale;         /* +0x4c 0.25 */
    float       field_50;           /* +0x50 1 */
    float       field_54;           /* +0x54 1 */
    float       holdSpeed;          /* +0x58 3: below it the slope pulls along too */
    float       steer;              /* +0x5c the front wheels' angle */
    float       useRearGrip;        /* +0x60 nonzero: the rear grip is the surface's */
    float       holding;            /* +0x64 nonzero: the creep at rest held off */
    u8          pad68[8];
    Vec4        groundNormal;       /* +0x70 the Y axis at first */
    Vec4        rearVelocity;       /* +0x80 the rear axle's, in the body's frame */
    PhysicsRigidBody *body;         /* +0x90 the quad's */
    PhysicsRigidBody *towed;        /* +0x94 a body the axles move against */
    void       *settings;           /* +0x98 the quad's physics settings (its surfaces; set
                                       by QuadzillaVehicle, as the tires' +0x168) */
    u8          pad9c[4];
} ArcadeTireModel;

ArcadeTireModel *ArcadeTireModel_ctor(ArcadeTireModel *self, int active);      /* 0x001d8400 */
ArcadeTireModel *ArcadeTireModel_dtor(ArcadeTireModel *self, short flag);      /* 0x001d84b0 */
void  ArcadeTireModel_SetBody(ArcadeTireModel *self, PhysicsRigidBody *body);   /* 0x001d8510 */
void  ArcadeTireModel_SetGrip(ArcadeTireModel *self, float grip, float b);      /* 0x001d8520 */
void  ArcadeTireModel_SetHoldSpeed(ArcadeTireModel *self, float a, float b,
                                   float holdSpeed);                            /* 0x001d8530 */

/* TireModel (vtable 0x456200 : GameObject, 0x290 B; TU TireModel.cpp,
   0x1ec200-0x1ede6f): a wheel on a soultree node of the quad's model, its
   suspension pushing the body and its spin. The frame: x the axle, y the
   ground's normal, z ahead */
typedef struct TireModel {
    GameObject  base;               /* +0x000 */
    Vec4        force;              /* +0x030 the suspension's push (world), along the
                                       ground's normal */
    Vec4        point;              /* +0x040 where it pushes: the ground under the wheel */
    Vec4        groundNormal;       /* +0x050 */
    Vec4        offset;             /* +0x060 its node's position on the model */
    Vec4        forceOffset;        /* +0x070 (0, 0, 0): the push at point; else at the
                                       centre of mass plus this */
    Vec4        down;               /* +0x080 the suspension's axis, (0, -1, 0) */
    Vec4        contact;            /* +0x090 the ground's point under it */
    Vec4        field_a0;           /* +0x0a0 */
    Vec4        velocity;           /* +0x0b0 point's, less the ground's (world) */
    Vec4        groundVelocity;     /* +0x0c0 the body under it, at point */
    Vec4        localVelocity;      /* +0x0d0 velocity in the frame */
    Vec4        driveForce;         /* +0x0e0 on the ground: the torque's push ahead
                                       (the frame) */
    Vec4        field_f0;           /* +0x0f0 */
    Vec4        field_100;          /* +0x100 */
    Vec4        brakeTorque;        /* +0x110 in the air, braking: about the axle */
    Vec4        frame[4];           /* +0x120 rows (world): the axle, the normal, ahead */
    PhysicsRigidBody *body;         /* +0x160 */
    SoultreeNode *node;             /* +0x164 the wheel's */
    void       *scene;              /* +0x168 */
    float       coeffs[17];         /* +0x16c by tire type (SetType); not read here */
    float       springRate;         /* +0x1b0 */
    float       damping;            /* +0x1b4 */
    float       field_1b8;          /* +0x1b8 350 */
    float       travel;             /* +0x1bc the suspension's (the .phy's Compression) */
    float       bearing;            /* +0x1c0 the bearing's friction (a force) */
    float       brakeFriction;      /* +0x1c4 */
    float       springScale;        /* +0x1c8 1 */
    float       field_1cc;          /* +0x1cc -100 */
    float       field_1d0;          /* +0x1d0 -100 */
    float       field_1d4;          /* +0x1d4 3 */
    float       field_1d8;          /* +0x1d8 */
    float       field_1dc;          /* +0x1dc */
    u8          pad1e0[4];
    float       spin;               /* +0x1e4 the roll angle, -pi to pi */
    float       spinRate;           /* +0x1e8 */
    float       inertia;            /* +0x1ec at least 2 */
    float       invInertia;         /* +0x1f0 */
    float       field_1f4;          /* +0x1f4 */
    float       field_1f8;          /* +0x1f8 */
    float       field_1fc;          /* +0x1fc */
    float       field_200;          /* +0x200 */
    float       field_204;          /* +0x204 */
    float       halfWidth;          /* +0x208 its node's half extents */
    float       radius;             /* +0x20c */
    float       invRadius;          /* +0x210 */
    struct Terrain *terrain;        /* +0x214 */
    s32         field_218;          /* +0x218 1 (the quad) */
    s32         onGround;           /* +0x21c the suspension pushes */
    float       field_220;          /* +0x220 */
    float       brake;              /* +0x224 */
    u8          surface;            /* +0x228 the QuadSurface touched */
    u8          pad229[3];
    float       torque;             /* +0x22c the drive's, this frame (cleared by Update) */
    float       frictionTorque;     /* +0x230 the brake's and the bearing's */
    float       field_234;          /* +0x234 */
    float       field_238;          /* +0x238 */
    float       compression;        /* +0x23c 0 to travel */
    float       shownCompression;   /* +0x240 the node's */
    float       compressionRate;    /* +0x244 */
    float       decompressionRate;  /* +0x248 the node's extension per second (0.04) */
    float       extension;          /* +0x24c 1 - compression / travel */
    float       invTravel;          /* +0x250 */
    float       springForce;        /* +0x254 */
    float       field_258;          /* +0x258 */
    float       field_25c;          /* +0x25c */
    float       field_260;          /* +0x260 1/330 */
    float       field_264[2];       /* +0x264 */
    float       field_26c[2];       /* +0x26c */
    s32         onTerrain;          /* +0x274 contact is the terrain's ground */
    s32         onObject;           /* +0x278 contact is an object's (the ray hit one) */
    PhysicsRigidBody *under;        /* +0x27c the body the ray rests on, or NULL */
    SoultreeNode *bodyModel;        /* +0x280 the body's model (SetBody) */
    PhysicsIntegrator integrate;    /* +0x284 Ode_AdamsBashforth2 */
    u8          pad288[8];
} TireModel;

/* TireCollisionModel (0x180 B : DynamicRayCollisionObject; TU
   TireCollisionModel.cpp, 0x1ebb30-0x1ec1ff): a tire's ray, down through
   the wheel; it places the tire's contact on what it hits (mud aside) */
typedef struct TireCollisionModel {
    CollisionObject base;           /* +0x000 (0xc8 B, 8-aligned) */
    u8          padC8[0x120 - sizeof(CollisionObject)];   /* 0x58 (0x50 with the aligned opt-in, where the base rounds to 0xd0) */
    s32         field_120;          /* +0x120 1 (the quad) */
    s32         enabled;            /* +0x124 the quad: something near */
    TireModel  *tire;               /* +0x128 */
    struct Terrain *terrain;        /* +0x12c */
    PhysicsRigidBody *touching;     /* +0x130 the body under the tire, or NULL */
    CollisionObject *hitObject;     /* +0x134 the object hit last */
    s32        *nearCount;          /* +0x138 the quad's near objects */
    CollisionObject **near;         /* +0x13c */
    s32         inMud;              /* +0x140 the ray met a "MUD" object */
    u8          pad144[0xc];
    Vec4        mudPoint;           /* +0x150 where */
    Vec4        mudNormal;          /* +0x160 */
    Vec4        offset;             /* +0x170 the ray's, from the wheel */
} TireCollisionModel;

#define TIRECOLL_SLOT_SET_OFFSET 0xa0   /* shapeVptr (const Vec4 *offset) */
#define TIRECOLL_SLOT_STEP      0xa4    /* shapeVptr (float dt) */

/* CarEngineModel (vtable 0x4565e0 : GameObject, 0xd0 B; TU CarEngineModel.cpp,
   0x1f55d0-0x1f611f): the drive to the rear tires: the rpm from the
   wheels' spin through the gear, the horsepower curve's torque through
   it back to them; an automatic box */
typedef struct CarEngineModel {
    GameObject  base;               /* +0x00 */
    float       field_30;           /* +0x30 0.2 */
    TireModel **tires;              /* +0x34 the driven tires (Mem_Realloc'd) */
    float       wheelSpeed;         /* +0x38 their mean spin (rad/s) */
    float       driveTorque;        /* +0x3c each tire's this step */
    s32         rearOnGround;       /* +0x40 the box shifts only then */
    float       throttle;           /* +0x44 0 .. 1 */
    float       smoothThrottle;     /* +0x48 the throttle eased in and out */
    float       field_4c;           /* +0x4c the direction: 1 forward, -1 reverse, 0 neutral
                                       (a tire braking: neutral) */
    float       lastDir;            /* +0x50 field_4c at the last Update */
    float       rise;               /* +0x54 0.02: the easing up */
    float       fall;               /* +0x58 0.02: down */
    float       limitLo;            /* +0x5c 200: the speed the power starts fading at */
    float       limitHi;            /* +0x60 200: and is gone at */
    float       speed;              /* +0x64 the body's, negative rolling back */
    float       boost;              /* +0x68 0 */
    float       boostPower;         /* +0x6c times boost: more horsepower */
    float       boostSpeed;         /* +0x70 times boost: higher limits */
    s32         tireCount;          /* +0x74 */
    s32         gear;               /* +0x78 from 1 */
    float       invTires;           /* +0x7c 1 / tireCount */
    s32         curveCount;         /* +0x80 */
    float      *rpms;               /* +0x84 the power curve's keys */
    float      *horsepower;         /* +0x88 at each */
    s32         gearCount;          /* +0x8c */
    float      *ratios;             /* +0x90 each gear's */
    float       finalRatio;         /* +0x94 1 */
    float       loss;               /* +0x98 the drive train's, 0 .. 1 */
    float       powerBonus;         /* +0x9c taken off over 90% of the top rpm, twice */
    float       speedBonus;         /* +0xa0 on both limits */
    Curve       curve;              /* +0xa4 over rpms */
    float       gearF;              /* +0xb4 gear */
    float       rpm;                /* +0xb8 minRpm .. maxRpm */
    float       maxRpm;             /* +0xbc the curve's last key */
    float       peakRpm;            /* +0xc0 at the most horsepower */
    float       minRpm;             /* +0xc4 the first key */
    s32         field_c8;           /* +0xc8 1 (the quad): Tick does not step it */
    u8          padCC[4];
} CarEngineModel;

CarEngineModel *CarEngineModel_ctor(CarEngineModel *self, int active);          /* 0x001f55d0 */
CarEngineModel *CarEngineModel_dtor(CarEngineModel *self, short flag);          /* 0x001f5740 */
void  CarEngineModel_SetPowerCurve(CarEngineModel *self, s32 count, const float *hp,
                                   const float *rpm);                           /* 0x001f5800 */
void  CarEngineModel_SetGears(CarEngineModel *self, float finalRatio, s32 count, float loss,
                              const float *ratios);                             /* 0x001f5960 */
void  CarEngineModel_AddTire(CarEngineModel *self, TireModel *tire);            /* 0x001f5a00 */
void  CarEngineModel_Reset(CarEngineModel *self);                               /* 0x001f5a90 */
int   CarEngineModel_Tick(CarEngineModel *self, float dt);                      /* 0x001f5ab0 */
int   CarEngineModel_StepAll(CarEngineModel *self, float dt);                   /* 0x001f5b00 */
int   CarEngineModel_Update(CarEngineModel *self, float dt);                    /* 0x001f5b40 */
int   CarEngineModel_Step(CarEngineModel *self, float dt);                      /* 0x001f60f0 */

/* AirborneControlModel (vtable 0x456300 : GameObject, 0xb0 B; TU
   AirborneControlModel.cpp, 0x1f0960-0x1f12cf): the rider's control of
   the quad: in the air the lean and steer turn it (the .phy's Aero*), on
   the ground the throttle pulls a wheelie and a lean back then forward
   preloads a jump */
typedef struct AirborneControlModel {
    GameObject  base;               /* +0x00 */
    PhysicsRigidBody *body;         /* +0x30 SetBody */
    s32         field_34;           /* +0x34 1 (the quad) */
    s32         onGround;           /* +0x38 Control's */
    s32         throttle;           /* +0x3c the engine's throttle is on */
    s32         field_40;           /* +0x40 the engine's field_4c is 0 */
    s32         braking;            /* +0x44 the front tire brakes */
    s32         preloading;         /* +0x48 leaned back at speed, for a while */
    s32         jumping;            /* +0x4c the preload pushes up */
    s32         field_50;           /* +0x50 */
    s32         wheelie;            /* +0x54 the wheelie torque was applied */
    s32         stunt;              /* +0x58 halves the air control */
    float       steer;              /* +0x5c */
    float       lean;               /* +0x60 back positive */
    float       leanRate;           /* +0x64 */
    float       aeroMoment;         /* +0x68 "AeroMoment" (250) */
    float       aeroDamping;        /* +0x6c "AeroDamping" (-20) */
    float       aeroForce;          /* +0x70 "AeroForce" (400) */
    float       unrollGain;         /* +0x74 "UnrollGain" (10) */
    float       wheelieSum;         /* +0x78 the wheelie error's integral */
    float       maxWheelie;         /* +0x7c radians (45 degrees) */
    float       wheelieGain;        /* +0x80 "WheelieGain" (3) */
    float       invTopWheelie;      /* +0x84 1 / "TopWheelieSpeed" (100) */
    float       preloadMinRate;     /* +0x88 "PreloadMinAxisRate" (40) */
    float       preloadMaxRate;     /* +0x8c "PreloadMaxAxisRate" (60) */
    float       preload;            /* +0x90 0 to 1: the lean's rate between them */
    float       preloadTime;        /* +0x94 left */
    float       maxPreload;         /* +0x98 "MaxPreload" (1000): the jump's force */
    u8          pad9c[4];
    Vec4        momentScale;        /* +0xa0 "AeroMomentScaleX/Y/Z" (-0.5, 0.5, -0.25) */
} AirborneControlModel;

#define AIR_SLOT_SET_BODY       0x74    /* 27 (PhysicsRigidBody *) */
#define AIR_SLOT_CONTROL        0x78    /* 28 (float steer, s32 onGround, s32 stunt, float lean,
                                           float leanRate) */

/* QuadVehicle (vtable 0x455dc0 : GameObject, RaceStatusVehicleInterface at
   +0x30 (its vptr at +0x3c: 0x455e34), VehicleAIInterface at +0x40 (its vptr
   at +0x50: 0x455ea4); 0x490 B):
   a rigid body on four tire models and two spring collision models, with
   gravity, the arcade handling, the engine and the air control, stepped
   in steps of 1/60 s at most */
typedef struct QuadVehicle {
    GameObject  base;               /* +0x000 */
    u64        *driver;             /* +0x030 the controls (driver[1] bit 0x10: the physics
                                       off); NULL: no Tick */
    void       *racers;             /* +0x034 the race's racers (QuadzillaRacers; their drivers
                                       listed from +0x34, next at +0x1e0) */
    s32         field_38;           /* +0x038 */
    void      **raceVptr;           /* +0x03c the RaceStatusVehicleInterface's (+0x30) vptr */
    struct VehicleAI *ai;           /* +0x040 the VehicleAIInterface (vehicle_ai.h): the
                                       computer's driver (QuadzillaRacers_CreateVehicle) */
    float       field_44;           /* +0x044 40 */
    float       field_48;           /* +0x048 20 */
    float       field_4c;           /* +0x04c 1: the AI's ramp throttle (its preload slot) */
    void      **aiVptr;             /* +0x050 the VehicleAIInterface's vptr */
    u8          pad54[0xc];
    Vec4        pos;                /* +0x060 Init's, Place's */
    Vec4        dir;                /* +0x070 the heading */
    Vec4        rayPath[3];         /* +0x080 the ground ray's bottom and top; [2] unused */
    Vec4        halfSize;           /* +0x0b0 the model's bounds' half size (z: the ray hit's
                                       back-off, x 0.25) */
    Vec4        peakAccel;          /* +0x0c0 the body's field_80 at its biggest, per axis,
                                       over the last Tick */
    Vec4        peakForce;          /* +0x0d0 ... field_180 */
    Vec4        field_e0;           /* +0x0e0 (1000, 1000, 1000) */
    Vec4        field_f0;           /* +0x0f0 (1000, 1000, 1000) */
    Vec4        wreckLimit;         /* +0x100 the wreck speed limits (ft/s: lateral, vertical,
                                       longitudinal) */
    Vec4        hardLanding;        /* +0x110 those for a hard landing */
    Vec4        cofG;               /* +0x120 "CofG" */
    Vec4        wreckCofG;          /* +0x130 "WreckCofG" */
    Vec4        cofGRange;          /* +0x140 "CofGRange" */
    PhysicsRigidBody *body;         /* +0x150 */
    SelectiveGravityModel *gravity; /* +0x154 */
    TireModel  *tires[4];           /* +0x158 front left, front right, rear left, rear right */
    TireCollisionModel *tireColls[4]; /* +0x168 */
    CarEngineModel *engine;         /* +0x178 */
    SpringCollisionModel *springs;  /* +0x17c 60 points */
    SpringCollisionDetectionModel *detection; /* +0x180 */
    SpringCollisionModel *springs2; /* +0x184 4 points, stopping */
    SpringCollisionDetectionModel *detection2; /* +0x188 (the subclass's) */
    CollisionObject *ray;           /* +0x18c DynamicRayCollisionObject: down to the ground */
    CollisionObject *sphere;        /* +0x190 SphereCollisionObject: the objects near */
    AirborneControlModel *airControl; /* +0x194 */
    ArcadeTireModel *arcade;        /* +0x198 */
    struct Terrain *terrain;        /* +0x19c */
    struct Water *water;            /* +0x1a0 the level's, or NULL */
    SoultreeNode *model;            /* +0x1a4 */
    s32         nearCount;          /* +0x1a8 */
    s32         typedCount;         /* +0x1ac */
    CollisionObject *near[0x40];    /* +0x1b0 the objects within the sphere */
    CollisionObject *typed[0x40];   /* +0x2b0 ... of the type g_collisionObjectType, not COLLF_08:
                                       a second, harder spring pass */
    CollisionList *candidates;      /* +0x3b0 */
    s32         highContact;        /* +0x3b4 a spring contact above 4 ft */
    s32         field_3b8;          /* +0x3b8 -1 */
    char        name[0x80];         /* +0x3bc */
    s32         rayHit;             /* +0x43c the ray met something (RayContact) */
    float       steerAngle;         /* +0x440 the front wheels' turn (radians), for the model */
    float       steer;              /* +0x444 to the arcade model */
    float       steerSpeed1;        /* +0x448 "SteerSpeed1" (10) */
    float       steerSpeed2;        /* +0x44c "SteerSpeed2" (70) */
    float       steerScale1;        /* +0x450 "SteerScale1" (1) */
    float       steerScale2;        /* +0x454 "SteerScale2" (0.3) */
    float       stuntXRate;         /* +0x458 "StuntXAxisRateLimit" (0.15) */
    float       stuntYRate;         /* +0x45c "StuntYAxisRateLimit" (0.3) */
    float       xRate;              /* +0x460 "XAxisRateLimit" (0.3) */
    float       yRate;              /* +0x464 "YAxisRateLimit" (0.6) */
    float       xDeadZone;          /* +0x468 "XAxisDeadZone" */
    float       rayTimer;           /* +0x46c the ray is cast when it runs out */
    float       pitchUpLimit;       /* +0x470 "PitchUpLimit" (70 degrees) */
    float       pitchDownLimit;     /* +0x474 (45) */
    float       rollLimit;          /* +0x478 (70) */
    float       airPitchUpLimit;    /* +0x47c "AirPitchUpLimit" (70) */
    float       airPitchDownLimit;  /* +0x480 (45) */
    float       airRollLimit;       /* +0x484 (70) */
    float       airWeight;          /* +0x488 "AirborneGravity": pulled down x 32.2 with no tire
                                       down */
    s32         placing;            /* +0x48c Place .. all four tires down */
} QuadVehicle;

QuadVehicle *QuadVehicle_ctor(QuadVehicle *self, int active);                  /* 0x001dc9a0 */
QuadVehicle *QuadVehicle_dtor(QuadVehicle *self, short flag);                  /* 0x001dcbe0 */
QuadVehicle *QuadVehicle_Init(QuadVehicle *self, const char *name, const Vec4 *pos,
                              const Vec4 *dir, const Vec4 *vel, const Vec4 *spin,
                              struct Terrain *terrain, struct Water *water,
                              SoultreeNode *model);                             /* 0x001dcc70 */
void  QuadVehicle_Place(QuadVehicle *self, const Vec4 *pos, const Vec4 *dir,
                        const Vec4 *up);                                        /* 0x001dd440 */
void  QuadVehicle_RayContact(CollisionObject *self, CollisionObject *other);   /* 0x001dc910 */
int   QuadVehicle_Tick(QuadVehicle *self, float dt);                            /* 0x001dd830 */

/* AnimatedQuadVehicle (vtable 0x4557f0 : QuadVehicle, its interfaces'
   vtables 0x455864 and 0x4558d4; 0x6c0 B; TU AnimatedQuadVehicle.cpp,
   0x1d5120-0x1d83ff): the quad's model animated from its physics (the
   handlebars, the front suspension and steering, the swingarm and the
   wheels), and its particle effects (dust, dirt, exhaust smoke, water) */
typedef struct AnimatedQuadVehicle {
    QuadVehicle base;               /* +0x000 */
    Vec4        holderUpL;          /* +0x490 the left wheel holder's up (world) at Init */
    Vec4        holderBasisL[4];    /* +0x4a0 the left steering axis's frame */
    Vec4        holderUpR;          /* +0x4e0 */
    Vec4        holderBasisR[4];    /* +0x4f0 */
    Vec4        handlebarsBasis[4]; /* +0x530 */
    Vec4        swingarmBasis[4];   /* +0x570 */
    Vec4        wheelFR;            /* +0x5b0 the wheel in its holder's frame */
    Vec4        wheelFL;            /* +0x5c0 */
    Vec4        wheelRR;            /* +0x5d0 ... in the rear axle's */
    Vec4        wheelRL;            /* +0x5e0 */
    Vec4        handlebarsUp;       /* +0x5f0 local */
    SoultreeNode *handlebars;       /* +0x600 */
    SoultreeNode *wheels[4];        /* +0x604 front left, front right, rear left, rear right */
    SoultreeNode *holderL;          /* +0x614 "wheelholderleft" */
    SoultreeNode *armTopL;          /* +0x618 */
    SoultreeNode *armBottomL;       /* +0x61c */
    SoultreeNode *tierodL;          /* +0x620 */
    SoultreeNode *shockTopL;        /* +0x624 */
    SoultreeNode *shockBottomL;     /* +0x628 */
    SoultreeNode *holderR;          /* +0x62c "wheelholderRight" */
    SoultreeNode *armTopR;          /* +0x630 */
    SoultreeNode *armBottomR;       /* +0x634 */
    SoultreeNode *tierodR;          /* +0x638 */
    SoultreeNode *shockTopR;        /* +0x63c */
    SoultreeNode *shockBottomR;     /* +0x640 */
    SoultreeNode *exhaust[2];       /* +0x644 */
    SoultreeNode *swingarm;         /* +0x64c */
    SoultreeNode *rearAxle;         /* +0x650 */
    float       lastTime;           /* +0x654 time at the last UpdateEffects */
    s32         field_658;          /* +0x658 */
    float       time;               /* +0x65c (set by the subclass) */
    s32         field_660;          /* +0x660 */
    s32         field_664;          /* +0x664 */
    float       elapsed;            /* +0x668 time - lastTime */
    s32         inWater;            /* +0x66c the body was in the water (1 at first) */
    GameObject *effects;            /* +0x670 the emitters' parent */
    QuadzillaParticleManager *particles; /* +0x674 */
    QuadRearTireDustParticleEmitter *dust[2];   /* +0x678 */
    QuadDirtParticleEmitter *chunks[2];         /* +0x680 */
    QuadDirtParticleEmitter *dirtSpray[2];      /* +0x688 */
    QuadSmokeParticleEmitter *smoke[2];         /* +0x690 the second for three models */
    QuadWaterSprayParticleEmitter *waterSpray[5]; /* +0x698 the wheels' (front left, front right,
                                                   rear left, rear right), the body's */
    QuadWaterSplashParticleEmitter *splash[2];  /* +0x6ac with water */
    s32         puffArmed;          /* +0x6b4 a throttle blip puffs smoke (re-armed at 0) */
    u8          pad6b8[8];          /* (the subclass's fields start at +0x6c0) */
} AnimatedQuadVehicle;

AnimatedQuadVehicle *AnimatedQuadVehicle_ctor(AnimatedQuadVehicle *self, int active); /* 0x001d5120 */
AnimatedQuadVehicle *AnimatedQuadVehicle_dtor(AnimatedQuadVehicle *self, short flag); /* 0x001d5210 */
AnimatedQuadVehicle *AnimatedQuadVehicle_Init(AnimatedQuadVehicle *self, const char *name,
                                              const Vec4 *pos, const Vec4 *dir,
                                              const Vec4 *vel, const Vec4 *spin,
                                              struct Terrain *terrain, struct Water *water,
                                              SoultreeNode *model,
                                              QuadzillaParticleManager *particles,
                                              const char *texture, s32 viewport); /* 0x001d5290 */
void  AnimatedQuadVehicle_AnimateQuad(AnimatedQuadVehicle *self);              /* 0x001d65c0 */
void  AnimatedQuadVehicle_UpdateEffects(AnimatedQuadVehicle *self);            /* 0x001d71b0 */

#endif /* CURATED_QUAD_VEHICLE_H */
