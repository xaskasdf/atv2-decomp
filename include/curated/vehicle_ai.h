/* vehicle_ai.h - the computer's driver (TU VehicleAI.cpp, 0x24ebb0-0x253cff),
 * for the curated TUs: VehicleAI, a GameObject child of the quad it drives
 * through the quad's VehicleAIInterface (its +0x40): each tick the quad
 * writes its state in, the AI follows the track (or an enduro's gates),
 * keeps a lane, avoids the others and the obstacles (a fan of rays),
 * jumps where the track allows, and the quad reads the controls back.
 */
#ifndef CURATED_VEHICLE_AI_H
#define CURATED_VEHICLE_AI_H

#include "curated/race_status.h"        /* RaceRecord, RaceStatus, Track, TrackPos, Vec4 */
#include "curated/collision_object.h"   /* SearchableObject, CollisionObject */

struct VehicleAI;
struct SearchPlacement;
struct QuadzillaScene;

/* what the AI asks of its quad (0x14 B; QuadVehicle's +0x40, its vptr at
   +0x10: QuadVehicle.aiVptr) */
typedef struct VehicleAIInterface {
    struct VehicleAI *ai;           /* +0x00 */
    float       field_4;            /* +0x04 40 */
    float       field_8;            /* +0x08 20 */
    float       throttle;           /* +0x0c 1: the preload's (slot 8) */
    void      **vptr;               /* +0x10 */
} VehicleAIInterface;

/* its slots (byte offsets; (iface, ...)) */
#define VAII_SLOT_WRITE_STATE   0x08    /* 0: the quad's state into the AI */
#define VAII_SLOT_READ_CONTROLS 0x0c    /* 1: the AI's controls into the quad */
#define VAII_SLOT_JUMP          0x14    /* 3 (s32 id): the jump found taken */
#define VAII_SLOT_ASSIST        0x18    /* 4: the quad nudged to the AI's wish */
#define VAII_SLOT_FIND_JUMP     0x24    /* 7 (float height, s32 *id): 0 none */
#define VAII_SLOT_PRELOAD       0x28    /* 8 (float dt): a ramp's preload and lean */

/* VehicleAI (vtables 0x459540 at +0x420, 0x459548 at +0x10 : SearchableObject,
   GameObject at +8; 0x430 B) */
typedef struct VehicleAI {
    SearchableObject search;        /* +0x000 */
    u8          pad4[4];
    GameObject  go;                 /* +0x008 */
    s64         flags;              /* +0x038 VAIF_* (signed: masks sign-extend) */
    VehicleAIInterface *link;       /* +0x040 the quad's */
    float       leadMax;            /* +0x044 a lead past it: slowed to the floor x leadSpeed
                                       (50; the track's field_60) */
    float       leadSpeed;          /* +0x048 (0.5; field_64) */
    float       field_4c;           /* +0x04c (0.8; field_68) */
    float       leadSlow;           /* +0x050 its speed's share once slowed (0.5; field_6c) */
    u8          pad54[0xc];
    Vec4        pos;                /* +0x060 WRITE_STATE's */
    Vec4        velocity;           /* +0x070 */
    Vec4        accel;              /* +0x080 */
    Vec4        spin;               /* +0x090 (ASSIST eases it to angles) */
    float       speed;              /* +0x0a0 */
    u8          padA4[0xc];
    Vec4        heading;            /* +0x0b0 */
    Vec4        up;                 /* +0x0c0 */
    s32         kind;               /* +0x0d0 VAI_KIND_* (the event's) */
    s32         mode;               /* +0x0d4 1 a race, 2 practice (the settings') */
    RaceRecord *record;             /* +0x0d8 the quad's */
    RaceStatus *status;             /* +0x0dc */
    Track      *track;              /* +0x0e0 NULL: an enduro's gates */
    float       gas;                /* +0x0e4 0 or 1 */
    float       brake;              /* +0x0e8 0 or 1 */
    u8          padEC[4];
    Vec4        controls;           /* +0x0f0 x the steering, y the lean (-1 .. 1) */
    Vec4        controlRate;        /* +0x100 SMOOTH: the most a second (2) */
    Vec4        controlFine;        /* +0x110 below it a fixed step (0.2) */
    Vec4        smoothed;           /* +0x120 */
    Vec4        controlStep;        /* +0x130 that step, of controlFine (0.1) */
    s32         ignoreCount;        /* +0x140 the objects the rays skip */
    CollisionObject **ignore;       /* +0x144 */
    float       jumpDelay;          /* +0x148 s between jumps (10) */
    float       jumpTimer;          /* +0x14c */
    float       jumpChance;         /* +0x150 % (0) */
    float       field_154;          /* +0x154 */
    float       lane;               /* +0x158 the side offset from the line (-6 .. 6) */
    float       laneWant;           /* +0x15c picked each node */
    float       laneRate;           /* +0x160 a second (10) */
    float       laneMax;            /* +0x164 (5; the track's field_70) */
    u8          pad168[4];
    float       field_16c;          /* +0x16c 0 */
    float       field_170;          /* +0x170 1 */
    float       field_174;          /* +0x174 0 */
    u8          pad178[8];
    Vec4        field_180;          /* +0x180 */
    s32         level;              /* +0x190 (4): 2 never leans forward */
    s32         field_194;          /* +0x194 */
    float       jumpHeight;         /* +0x198 */
    s32         jumpId;             /* +0x19c FIND_JUMP's */
    s32         field_1a0[3];       /* +0x1a0 */
    u8          pad1ac[4];
    Vec4        target;             /* +0x1b0 the place aimed at */
    Vec4        wantVelocity;       /* +0x1c0 ASSIST's (x, z) */
    Vec4        targetDir;          /* +0x1d0 the way there (flat, unit) */
    Vec4        field_1e0;          /* +0x1e0 */
    float       targetSpeed;        /* +0x1f0 */
    u8          pad1f4[0xc];
    Vec4        angles;             /* +0x200 the turns wanted: pitch, yaw, roll */
    struct SearchPlacement *placement; /* +0x210 SetScene's: the obstacles searched */
    u8          pad214[0xc];
    Vec4        searchHalf;         /* +0x220 (50, 50, 50) */
    float       airTime;            /* +0x230 */
    float       groundHeight;       /* +0x234 WRITE_STATE's */
    float       yawGain;            /* +0x238 (2.5) */
    float       pitchGain;          /* +0x23c (0.5) */
    float       lookMin;            /* +0x240 ft ahead (20) */
    float       lookMax;            /* +0x244 (100) */
    float       lookPerDist;        /* +0x248 more per ft off the line (3) */
    float       turnGain;           /* +0x24c (1.5) */
    float       field_250;          /* +0x250 pi/4 */
    float       leanSpeed;          /* +0x254 faster leans forward on a straight (50) */
    float       leanForward;        /* +0x258 (0.6) */
    float       field_25c;          /* +0x25c */
    float       preloadScale;       /* +0x260 (0.1) */
    float       preloadBase;        /* +0x264 (0) */
    float       field_268;          /* +0x268 -10 */
    float       stepHeight;         /* +0x26c TNODE_STEP's (-2.5) */
    float       dropHeight;         /* +0x270 TNODE_DROP's (-1) */
    TrackPos    lookPos;            /* +0x274 the place followed */
    float       random[10];         /* +0x280 Track_LookAhead's (new each segment) */
    float       gateSpeed;          /* +0x2a8 an enduro's (40) */
    float       gateSpeedScale;     /* +0x2ac more heading at the gate (100) */
    float       gateLook;           /* +0x2b0 (160) */
    float       gasBand;            /* +0x2b4 under the target speed less it: gas (10) */
    float       brakeBand;          /* +0x2b8 over it more: brake (10) */
    u8          pad2bc[4];
    Vec4        flatHeading;        /* +0x2c0 */
    float       racerPush;          /* +0x2d0 a racer within racerNear2 (1) */
    float       racerPushFar;       /* +0x2d4 within racerFar2 (100) */
    float       racerNear2;         /* +0x2d8 (144) */
    float       racerFar2;          /* +0x2dc (10000) */
    float       plantPush;          /* +0x2e0 the same for the vegetation (1) */
    float       plantPushFar;       /* +0x2e4 (200) */
    float       plantNear2;         /* +0x2e8 (144) */
    float       plantFar2;          /* +0x2ec (10000) */
    float       borderPush;         /* +0x2f0 off the track ahead (1) */
    float       borderProbe;        /* +0x2f4 ft ahead (20) */
    float       repel;              /* +0x2f8 (1) */
    float       field_2fc;          /* +0x2fc 0.7071 */
    float       field_300;          /* +0x300 0.7071 */
    u8          pad304[0xc];
    Vec4        keptPos;            /* +0x310 an enduro's at keptPlace */
    Vec4        rayDirs[8];         /* +0x320 the rays' last */
    s32         rayHits[8];         /* +0x3a0 */
    CollisionObject *rays;          /* +0x3c0 a DynamicRayCollisionObject (Sense) */
    s32         rayCount;           /* +0x3c4 (8) */
    float       rayHeight;          /* +0x3c8 (1) */
    float       rayLength;          /* +0x3cc (100) */
    float       field_3d0;          /* +0x3d0 5 */
    float       slopeHeight;        /* +0x3d4 the slope steered on under it (1) */
    float       airLeanHeight;      /* +0x3d8 higher: the pitch leaned to (20) */
    float       slopeDot;           /* +0x3dc the ground ahead this flat or less (0.8) */
    float       field_3e0;          /* +0x3e0 2 */
    u8          pad3e4[0xc];
    Vec4        groundNormal;       /* +0x3f0 ahead (WRITE_STATE) */
    float       leanGain;           /* +0x400 (10) */
    float       leanBlend;          /* +0x404 (0.1) */
    float       slopeGain;          /* +0x408 (10) */
    float       field_40c;          /* +0x40c 0.1 */
    float       offTrackSpeed;      /* +0x410 (50) */
    float       minSpeed;           /* +0x414 the lead's floor (60) */
    float       leadMin;            /* +0x418 a lead past it: slowed gradually (25) */
    float       groundLook;         /* +0x41c s ahead the ground is read (0.5) */
    void      **vptr2;              /* +0x420 0x459540 */
    u8          pad424[0xc];
} VehicleAI;

/* VehicleAI.kind */
#define VAI_KIND_RACE           2       /* the track followed */
#define VAI_KIND_OBJECTIVE      3       /* no driving */
#define VAI_KIND_ENDURO         4       /* the track (or the gates) to the next gate */

/* VehicleAI.flags */
#define VAIF_AVOID              0x0000001 /* the racers and obstacles avoided */
#define VAIF_JUMPS              0x0000002 /* may jump (with 0x8) */
#define VAIF_JUMP_READY         0x0000008 /* landed since the last */
#define VAIF_WRECKED            0x0000010 /* (the quad's) the rider down */
#define VAIF_ON_GROUND          0x0000020 /* (the quad's) */
#define VAIF_ON_TRACK           0x0000080 /* (VAIF_CHECK_TRACK): no static obstacles */
#define VAIF_SENSED             0x0000100
#define VAIF_DEBUG              0x0000200 /* Render3D's lines */
#define VAIF_LIMIT_SPEED        0x0000400 /* slowed when far ahead of the first player */
#define VAIF_ASSIST             0x0000800 /* the quad nudged (ASSIST) */
#define VAIF_CHECK_TRACK        0x0001000
#define VAIF_JUMP_ANYWHERE      0x0002000 /* not only at TNODE_JUMP */
#define VAIF_SMOOTH             0x0004000 /* the controls eased */
#define VAIF_LEAN_BACK          0x0008000 /* a drop's lean held */
#define VAIF_AIR_LEAN           0x0010000 /* (the quad's air control) */
#define VAIF_AIR_PRELOAD        0x0020000 /* (the quad's air control) */
#define VAIF_BLEND_SPEED        0x0040000 /* the nodes' speeds blended along */
#define VAIF_DAMP_YAW           0x0200000 /* the yaw steered on its difference from the spin */
#define VAIF_STAY_ON_TRACK      0x0400000 /* pushed back from the border */
#define VAIF_LEAN_FORWARD       0x0800000 /* on fast straights */
#define VAIF_PRELOADED          0x1000000 /* the ramp's throttle set */
#define VAIF_JUMPED             0x2000000
#define VAIF_RAM_PLAYERS        0x4000000 /* the players not avoided */

/* a track node's flags (TrackNode.field_4) the AI reads */
#define TNODE_DROP              0x02    /* lean back off it till dropHeight under */
#define TNODE_STEP              0x04    /* the same to stepHeight */
#define TNODE_LEAN              0x08    /* lean forward */
#define TNODE_NARROW            0x10    /* no lane change; the avoidance damped */
#define TNODE_JUMP              0x20    /* a jump may be taken */
#define TNODE_RAMP              0x40    /* a ramp: the preload */

VehicleAI *VehicleAI_ctor(VehicleAI *self, int active);                         /* 0x0024ef20 */
GameObject *VehicleAI_Init(VehicleAI *self, VehicleAIInterface *link, s32 flags); /* 0x0024f680 */
int   VehicleAI_SetScene(VehicleAI *self, struct QuadzillaScene *scene);        /* 0x0024f6e0 */
VehicleAI *VehicleAI_dtor(VehicleAI *self, short flag);                         /* 0x0024f780 */
int   VehicleAI_Tick(VehicleAI *self, float dt);                                /* 0x0024ee40 */
int   VehicleAI_Avoid(VehicleAI *self, s32 count, CollisionObject **ignore, const Vec4 *pos,
                      const Vec4 *dir, Vec4 *outDir, float speed, float *speedOut); /* 0x0024f840 */
int   VehicleAI_RaceTick(VehicleAI *self, float dt);                            /* 0x0024f9d0 */
int   VehicleAI_EnduroTick(VehicleAI *self, float dt);                          /* 0x00250ae0 */
int   VehicleAI_Sense(VehicleAI *self, float unused, const Vec4 *pos, s32 count,
                      CollisionObject **ignore, const Vec4 *vel, Vec4 *out);    /* 0x00252080 */
int   VehicleAI_LimitSpeed(VehicleAI *self, float *speed);                      /* 0x002536b0 */
int   VehicleAI_Refind(VehicleAI *self);                                        /* 0x002537d0 */
int   VehicleAI_Render3D(VehicleAI *self);                                      /* 0x002537e0 */
int   VehicleAI_Smooth(VehicleAI *self, float dt);                              /* 0x00253a30 */
int   VehicleAI_Render3DThunk(GameObject *go);                                  /* 0x00253cd0 */
int   VehicleAI_TickThunk(GameObject *go, float dt);                            /* 0x00253ce0 */
VehicleAI *VehicleAI_dtorThunk(GameObject *go, short flag);                     /* 0x00253cf0 */
int   VehicleAIInterface_Preload(VehicleAIInterface *self, float dt);           /* 0x0024ebb0 */

#endif /* CURATED_VEHICLE_AI_H */
