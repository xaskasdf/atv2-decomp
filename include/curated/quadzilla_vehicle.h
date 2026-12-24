/* quadzilla_vehicle.h - the game's quad (TU QuadzillaVehicle.cpp,
 * 0x1e1ab0-0x1ebb2f), for the curated TUs: QuadzillaVehicle, an
 * AnimatedQuadVehicle (curated/quad_vehicle.h) with the rider's model, the
 * physics settings of its .phy, more collision shapes, its sounds, tire
 * tracks and guide lights. Fields not yet understood keep their offsets
 * as names.
 */
#ifndef CURATED_QUADZILLA_VEHICLE_H
#define CURATED_QUADZILLA_VEHICLE_H

#include "curated/quad_vehicle.h"
#include "curated/collision_object.h"
#include "curated/input_device.h"       /* InputAxisBinding */

struct Character;
typedef struct Character Character;

/* QuadzillaVehicle (0xa10 B; vtable 0x455fe0, its interfaces' 0x456054 and
   0x4560c4) */
typedef struct QuadzillaVehicle {
    AnimatedQuadVehicle base;           /* +0x000 */
    Vec4        field_6c0;              /* +0x6c0 (0, 2.01, -0.2) after Init */
    Vec4        startPos;               /* +0x6d0 Init's position */
    Vec4        startDir;               /* +0x6e0 its heading */
    Vec4        startUp;                /* +0x6f0 its up */
    Vec4        field_700;              /* +0x700 */
    Vec4        field_710;              /* +0x710 */
    Vec4        pos;                    /* +0x720 the search placement's center (Init: the start) */
    Vec4        lastPos;                /* +0x730 */
    Vec4        dir;                    /* +0x740 Init's heading */
    Vec4        field_750;              /* +0x750 */
    Vec4        up;                     /* +0x760 Init's up */
    Vec4        velocity;               /* +0x770 the body's, this frame */
    Vec4        takeoffVelocity;        /* +0x780 as the last tire left the ground */
    Vec4        takeoffPos;             /* +0x790 */
    struct QuadzillaVehicle *ahead;     /* +0x7a0 the racer nearest ahead (QuadzillaRacers_NearestAhead) */
    float       aheadDistance;          /* +0x7a4 how far (FLT_MAX at first) */
    u8          pad7a8[0x8];
    Vec4        field_7b0[4];           /* +0x7b0 */
    s32         wreckState;             /* +0x7f0 0 riding, 1 wrecking, 2 wrecked (the rider down) */
    float       wreckTime;              /* +0x7f4 */
    float       wreckDuration;          /* +0x7f8 1.8; Init: 3 with VEHF_08 */
    float       wheelieGrace;           /* +0x7fc 0.5 s with the front down before the wheelie ends */
    float       ghostTime;              /* +0x800 2 s after a reset (StartGhost): the other quads passed through */
    s32         ghostFades;             /* +0x804 1: a ghost's models fade (0 for a player in split screen) */
    s32         launched;               /* +0x808 out of bounds: thrown back toward the middle */
    float       launchTime;             /* +0x80c */
    float       field_810;              /* +0x810 */
    float       respawnTime;            /* +0x814 5 s under water before the respawn */
    float       wreckFriction;          /* +0x818 "WreckFriction" */
    float       wreckFrictionTorqueScale; /* +0x81c "WreckFrictionTorqueScale" */
    float       wreckAngularImpulseScale; /* +0x820 "WreckAngularImpulseScale" */
    float       defaultFriction;        /* +0x824 "DefaultFriction": the springs' friction per surface (x its grip) */
    float       defaultFrictionTorqueScale; /* +0x828 "DefaultFrictionTorqueScale" */
    float       defaultAngularImpulseScale; /* +0x82c "DefaultAngularImpulseScale" */
    float       crouch;                 /* +0x830 the rider's (0.2 at rest) */
    float       lastVerticalSpeed;      /* +0x834 the body's, in its frame */
    float       dirtTime;               /* +0x838 on a surface past its dirt time, dirt added */
    u8          pad83c[0x8];
    u8          dirt;                   /* +0x844 0 .. 255 (the shader callback's): picked up, washed off in water */
    u8          pad845[0x3];
    float       steer;                  /* +0x848 the stick's x (-1 .. 1), the pad's left and right */
    float       lean;                   /* +0x84c its y: the rider's lean (PollLean; up -1, down 1) */
    float       leanRate;               /* +0x850 its change a second over the last push */
    float       gas;                    /* +0x854 the gas button */
    float       brake;                  /* +0x858 the brake button */
    u8          pad85c[0x4];
    s32         field_860;              /* +0x860 */
    float       pushTime;               /* +0x864 ms, the stick pushed past 0.8 */
    float       pushStart;              /* +0x868 the lean then */
    InputAxisBinding *steerAxis;        /* +0x86c Init's, the rider's */
    InputAxisBinding *leanAxis;         /* +0x870 Init's, the rider's */
    InputAxisBinding *gasAxis;          /* +0x874 an analog gas, before the start */
    s32         useGasAxis;             /* +0x878 */
    float       stickX;                 /* +0x87c steer, at the .phy's rates */
    float       stickY;                 /* +0x880 lean, at the .phy's rates */
    void        *rider;                 /* +0x884 the QuadzillaRider seated (SetRider) */
    u8          pad888[0x8];
    Vec4        malePosition;           /* +0x890 "MalePositionOffset" */
    Vec4        femalePosition;         /* +0x8a0 "FemalePositionOffset" */
    Vec4        rightShoulder;          /* +0x8b0 "Right1stPerShoulderOffset" */
    Vec4        leftShoulder;           /* +0x8c0 "Left1stPerShoulderOffset" */
    Vec4        cameraOffset;           /* +0x8d0 "1PCameraOffset" */
    float       groundHeight;           /* +0x8e0 the terrain under the quad */
    u8          pad8e4[0xc];
    Vec4        groundNormal;           /* +0x8f0 */
    float       waterLevel;             /* +0x900 the water's height there (-256) */
    s32         allOnGround;            /* +0x904 */
    s32         onGround;               /* +0x908 a tire down */
    s32         wasOnGround;            /* +0x90c */
    s32         field_910;              /* +0x910 */
    s32         inWheelie;              /* +0x914 */
    s32         wheelieScored;          /* +0x918 held past a second */
    float       wheelieTime;            /* +0x91c */
    float       wheelieScore;           /* +0x920 1 at its start, 50 a second */
    float       field_924;              /* +0x924 */
    s32         wheelieThisFrame;       /* +0x928 */
    float       speed;                  /* +0x92c the front left wheel's rim speed (ft/s) */
    float       rollInertiaScale;       /* +0x930 "RollInertiaScale" (1) */
    float       pitchInertiaScale;      /* +0x934 (1) */
    float       yawInertiaScale;        /* +0x938 (1) */
    Character   *character;             /* +0x93c the quad's model */
    s32         engineCCs;              /* +0x940 "EngineCCs" (400; 250 by default in the .phy) */
    s32         field_944;              /* +0x944 2 */
    s32         inputBlocked;           /* +0x948 a menu up (online): no drive on the ground */
    s32         inputLocked;            /* +0x94c no player input */
    s32         field_950;              /* +0x950 */
    float       field_954;              /* +0x954 a player's last lap time (QuadzillaEvent) */
    float       field_958;              /* +0x958 */
    float       field_95c;              /* +0x95c */
    s32         field_960;              /* +0x960 */
    void        *scene;                 /* +0x964 Init's: its spaces, surfaces, water */
    s32         field_968;              /* +0x968 */
    s32         field_96c;              /* +0x96c */
    s32         field_970;              /* +0x970 */
    s32         field_974;              /* +0x974 */
    u8          pad978[0x4];
    CollisionObject *aoRay;             /* +0x97c a RayCollisionObject ("ATVnnao.col"), off at first */
    CollisionObject *arRay;             /* +0x980 ... ("ATVnnar.col") */
    CollisionObject *bodyColl;          /* +0x984 a SoultreeCollisionObject ("ATVnnf.col") */
    u8          pad988[0x4];
    CollisionObject *nearSphere;        /* +0x98c a SphereCollisionObject 20 ft past the model */
    void        *leftOn;                /* +0x990 the object both left tires are on */
    s32         field_994;              /* +0x994 */
    void        *rightOn;               /* +0x998 ... right tires */
    s32         field_99c;              /* +0x99c */
    float       field_9a0;              /* +0x9a0 */
    float       field_9a4;              /* +0x9a4 */
    struct TireTrack *tracks[2];        /* +0x9a8 the rear tires' (with tracks) */
    float       trackWidth[2];          /* +0x9b0 the marks' fade-out length (the speed / 10, 2.5 .. 10) */
    float       trackLeft[2];           /* +0x9b8 its rest, off the marking surface */
    float       trackFade[2];           /* +0x9c0 3 ft: the marks' fade-in */
    float       trackFadeLeft[2];       /* +0x9c8 its rest (3) */
    GameObject  *engineSound;           /* +0x9d0 a QuadzillaEngineSoundEmitter */
    GameObject  *collisionSound;        /* +0x9d4 a QuadzillaCollisionSoundEmitter */
    s32         field_9d8;              /* +0x9d8 */
    s32         airborne;               /* +0x9dc over 2 ft above the ground */
    float       bodySpeed;              /* +0x9e0 the body's */
    float       groundSpeed;            /* +0x9e4 along the ground, negative backward */
    u8          pad9e8[0x4];
    void        *arrow;                 /* +0x9ec a HeadingArrow */
    void        *runway;                /* +0x9f0 RunwayLights (national, stadium, supercross) */
    void        *markers;               /* +0x9f4 MarkerLights (the enduros) */
    CollisionObject *searchRay;         /* +0x9f8 a DynamicRayCollisionObject */
    SearchPlacement *placement;         /* +0x9fc searchRay's */
    float       field_a00;              /* +0xa00 */
    u8          pada04[0xc];
} QuadzillaVehicle;

/* Reset's flags */
#define RESETF_CLEAR            0x01    /* moved off the other racers */
#define RESETF_SEARCH           0x02    /* the nearest clear spot searched for */

/* the driver's flags (QuadVehicle.driver[1]) */
#define DRIVERF_GHOST           0x01    /* (re)started: ghosted */
#define DRIVERF_02              0x02
#define DRIVERF_HUMAN           0x04    /* a player's */
#define DRIVERF_08              0x08
#define DRIVERF_10              0x10    /* the physics off */
#define DRIVERF_800             0x800
#define DRIVERF_REMOTE          0x8000  /* a network player's: its pose read */
#define DRIVERF_80000           0x80000 /* cleared while being placed */

/* Wreck's kinds (the rider's fall) */
#define WRECK_FRONT             0       /* over the bars: pitched down, hit in front */
#define WRECK_ROLL_POS          1
#define WRECK_ROLL_NEG          2
#define WRECK_BACK              3       /* looped out backward */
#define WRECK_THROWN            4       /* a hard landing */
#define WRECK_LAUNCHED          5       /* out of bounds */

/* Init's flags */
#define VEHF_04                 0x04    /* a player's: the arrow, the tire tracks */
#define VEHF_08                 0x08    /* field_7f8 3 (else 1.8) */
#define VEHF_10                 0x10    /* the body's shape off, the model's LOD w the scene's */

QuadzillaVehicle *QuadzillaVehicle_ctor(QuadzillaVehicle *self, int active);    /* 0x001e1b10 */
QuadzillaVehicle *QuadzillaVehicle_dtor(QuadzillaVehicle *self, short flag);    /* 0x001e1f10 */
QuadzillaVehicle *QuadzillaVehicle_Init(QuadzillaVehicle *self, void *scene, s32 quad, s32 skin,
                                        const Vec4 *pos, const Vec4 *dir, const Vec4 *up,
                                        struct Terrain *terrain, InputAxisBinding *steerAxis,
                                        InputAxisBinding *leanAxis, void *setup,
                                        s32 player, u32 flags);                 /* 0x001e1fd0 */
void  QuadzillaVehicle_EnableColor(QuadzillaVehicle *self);                     /* 0x001e3570 */
void  QuadzillaVehicle_Reset(QuadzillaVehicle *self, Vec4 *pos, Vec4 *dir, Vec4 *up,
                             u32 flags);                                        /* 0x001e35d0 */
void  QuadzillaVehicle_LoadPhysics(QuadzillaVehicle *self, u32 flags, s32 player); /* 0x001e3b80 */
int   QuadzillaVehicle_SetRider(QuadzillaVehicle *self, void *rider);           /* 0x001e4c90 */
void  QuadzillaVehicle_SetLodScale(QuadzillaVehicle *self, float scale);        /* 0x001e5240 */
int   QuadzillaVehicle_Tick(QuadzillaVehicle *self, float dt);                  /* 0x001e5260 */
void  QuadzillaVehicle_EndWheelie(QuadzillaVehicle *self);                      /* 0x001e70e0 */
void  QuadzillaVehicle_UpdateTrack(QuadzillaVehicle *self, s32 track, s32 tire); /* 0x001e71e0 */
void  QuadzillaVehicle_TickRider(QuadzillaVehicle *self, float dt);             /* 0x001e74e0 */
void  QuadzillaVehicle_UpdateRider(QuadzillaVehicle *self);                     /* 0x001e7600 */
void  QuadzillaVehicle_PlayerInput(QuadzillaVehicle *self, float dt);           /* 0x001e76f0 */
void  QuadzillaVehicle_Drive(QuadzillaVehicle *self, float dt);                 /* 0x001e7940 */
int   QuadzillaVehicle_KeyDown(QuadzillaVehicle *self, struct ControlEvent *ev, s32 b); /* 0x001e8520 */
void  QuadzillaVehicle_CheckWreck(QuadzillaVehicle *self, float dt);            /* 0x001e8690 */
void  QuadzillaVehicle_Wreck(QuadzillaVehicle *self, s32 kind);                 /* 0x001e8a20 */
void  QuadzillaVehicle_EndWreck(QuadzillaVehicle *self, s32 ghost, u32 flags);  /* 0x001e8d10 */
void  QuadzillaVehicle_Respawn(QuadzillaVehicle *self, u32 flags);              /* 0x001e8f90 */
void  QuadzillaVehicle_StartGhost(QuadzillaVehicle *self);                      /* 0x001e9050 */
void  QuadzillaVehicle_EndGhost(QuadzillaVehicle *self);                        /* 0x001e92c0 */
void  QuadzillaVehicle_DeactivateTree(QuadzillaVehicle *self);                  /* 0x001e97a0 */
void  QuadzillaVehicle_ActivateTree(QuadzillaVehicle *self);                    /* 0x001e9810 */
int   QuadzillaVehicle_SpotClear(QuadzillaVehicle *self, Vec4 *pos, const Vec4 *dir,
                                 s32 force);                                    /* 0x001ea4d0 */
void  QuadzillaVehicle_PollLean(QuadzillaVehicle *self, int reset);             /* 0x001eb0d0 */
void  QuadzillaVehicle_RayContact(CollisionObject *self, CollisionObject *other); /* 0x001eb6f0 */

#endif /* CURATED_QUADZILLA_VEHICLE_H */
