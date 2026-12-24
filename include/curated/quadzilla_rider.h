/* quadzilla_rider.h - the rider (TU QuadzillaRider.cpp, 0x2d5930-0x2dacbf),
 * for the curated TUs: QuadzillaRider, a Character on a QuadzillaVehicle -
 * its 64 motions ("M_"/"F_" + "TurnFwd" .. "LandHard"), its Wrecker (the
 * fall), its hair (a particle chain), its first-person arms, its sounds and
 * the stunts' poses; and the homogeneous polygon clipper the portals use.
 */
#ifndef CURATED_QUADZILLA_RIDER_H
#define CURATED_QUADZILLA_RIDER_H

#include "curated/character.h"          /* Character, CharacterMotion, GameObject, Vec4 */
#include "curated/vtables.h"

struct QuadzillaVehicle;
struct QuadzillaEvent;
struct QuadzillaScene;
struct Terrain;
struct Wrecker;
struct InputAxisBinding;
struct IKChain;
struct ParticleSystem;
struct ParticleDistanceConstraint;
struct ParticlePlaneConstraint;
struct QuadzillaFirstPersonLeftArm;
struct QuadzillaFirstPersonRightArm;
struct QuadzillaRiderSoundEmitter;
struct QuadzillaRiderImpactSoundEmitter;
struct ShaderAnim;

#define RIDER_MOTIONS           64      /* QRM_* */
#define RIDER_HAIR              7       /* "Hair01" .. "Hair07" */
#define RIDER_POSE_WEIGHTS      0x18

/* the motions' indices (QuadzillaRider.motions) */
#define QRM_TURN_FWD            0       /* "TurnFwd", "TurnMid", "TurnBck" */
#define QRM_LEAN_FWD            3       /* "LeanFwd", "LeanMid", "LeanBck" */
#define QRM_LEAN_DOWN_FWD       6       /* "LeanFwdD", "LeanMidD", "LeanBckD" */
#define QRM_CROSS_FWD           9       /* "CrosFwd", "CrosMid", "CrosBck" */
#define QRM_REVERSE             12      /* "Reverse" */
#define QRM_LOOK_LR             13      /* "Look_LR" */
#define QRM_STUNT               14      /* 24: "Stunt<Cir|Tri|CirTri><|L1><Up|Down|Left|Right>" */
#define QRM_HOLD                38      /* 24: "Hold..." the same */
#define QRM_LAND_HARD_F         62      /* "LandHardF" */
#define QRM_LAND_HARD           63      /* "LandHard" */

#define QRS_NONE                0xff    /* trick, combo, landing: none */

/* QuadzillaRider.state: the pose */
#define QRP_REVERSE             0       /* "Reverse" (the engine in reverse) */
#define QRP_SIT                 1       /* "Turn*" below the stand-up speed */
#define QRP_STAND               2       /* "Lean*", "Lean*D" with the crouch */
#define QRP_AIR                 3       /* "Cros*" */
#define QRP_TRICK               4       /* "Stunt*" */
#define QRP_HOLD                5       /* "Hold*" */
#define QRP_LAND                6       /* "LandHardF", "LandHard" */

/* the trick buttons (QuadzillaRider.combo): the stunts' groups of four */
#define QRB_CIRCLE              1       /* action 0xc */
#define QRB_TRIANGLE            2       /* action 0xd */
#define QRB_L1                  4       /* action 0xe */

/* QuadzillaRider (vtable 0x45e8b0 at +0x230 : Character; its GameObject,
   the virtual base, at +0x5c8 (vtable 0x45e8c4); 0x600 B) */
typedef struct QuadzillaRider {
    GameObject *vbase;              /* +0x000 the virtual base (at +0x5c8) */
    SoultreeNode *model;            /* +0x004 Character's */
    u8          pad8[0x228];        /* Character's other fields */
    void      **vptr;               /* +0x230 0x45e8b0 */
    u8          pad234[4];
    struct QuadzillaVehicle *quad;  /* +0x238 Init's a1 (SetRider: the quad it rides) */
    struct QuadzillaVehicle *lookTarget; /* +0x23c the racer ahead looked at (within 500) */
    float       lookDistance;       /* +0x240 its distance (FLT_MAX: none) */
    struct Terrain *terrain;        /* +0x244 the scene's */
    void       *water;              /* +0x248 the scene's */
    struct Wrecker *wrecker;        /* +0x24c the fall ("mrider.col"/"frider.col") */
    struct InputAxisBinding *steerAxis; /* +0x250 a local player's */
    struct InputAxisBinding *leanAxis;  /* +0x254 */
    char        name[0x10];         /* +0x258 "Default Rider" */
    s32         male;               /* +0x268 a man (the "M_" motions, "mrider") */
    s32         local;              /* +0x26c this console's player */
    s32         canLook;            /* +0x270 the head turns (ShowArms: the first-person arms
                                       hidden while racing) */
    u8          pad274[0xc];
    Vec4        seatOffset;         /* +0x280 */
    Vec4        pos;                /* +0x290 the sounds' place */
    Vec4        lastPos;            /* +0x2a0 pos a frame ago (the origin: none yet) */
    Vec4        vel;                /* +0x2b0 from pos and lastPos */
    s32        *headMask;           /* +0x2c0 every bone but "Head" skipped: the look poses
                                       the head alone */
    CharacterMotion *motions[RIDER_MOTIONS]; /* +0x2c4 QRM_* */
    float       steerPose;          /* +0x3c4 the turn's phase: 0.5 - stickX / 2 */
    float       leanPose;           /* +0x3c8 the lean's: (stickY + 1) / 2 */
    float       crouch;             /* +0x3cc 0.5 */
    float       standUpSpeed;       /* +0x3d0 "RiderStandUpSpeed" (10) */
    float       blend;              /* +0x3d4 from the pose before a change: 1, down 4 a second */
    float       phase;              /* +0x3d8 the pose's motion's (0 .. 1) */
    float       look;               /* +0x3dc the head's turn ("Look_LR"'s phase; 0.5 ahead) */
    float       lookGoal;           /* +0x3e0 */
    float       lookVel;            /* +0x3e4 the turn's speed */
    float       lookAccel;          /* +0x3e8 0.5 .. 1.5 */
    float       lookHold;           /* +0x3ec an idle look's time left */
    float       lookTimer;          /* +0x3f0 the next idle look's (4) */
    float       leanMix;            /* +0x3f4 the lean's mix of two motions */
    float       crouchMix;          /* +0x3f8 the crouch's (standing) */
    float       trickTime;          /* +0x3fc the trick's time */
    float       holdTime;           /* +0x400 the held pose's */
    s32         lastState;          /* +0x404 the state posed last (QRP_AIR) */
    s32         state;              /* +0x408 QRP_* (QRP_AIR) */
    s32         landing;            /* +0x40c QRS_NONE or the hard landing shown (Wince's) */
    u8          newTrick;           /* +0x410 a trick started: the pose blended anew */
    u8          letGo;              /* +0x411 LetGo: the next pose not blended */
    u8          pad412[2];
    struct IKChain *ikLeft;         /* +0x414 "HandL", its forearm, its upper arm */
    struct IKChain *ikRight;        /* +0x418 "HandR"'s */
    s32         reach;              /* +0x41c the hands' IK to the grips (cleared by each pose) */
    float       hairDrag;           /* +0x420 the hair's velocity damping */
    u8          pad424[0xc];
    Vec4        hairAnchor;         /* +0x430 the chain's root */
    Vec4        hairPlaneA;         /* +0x440 a collision plane: its point */
    Vec4        hairNormalA;        /* +0x450 its normal */
    Vec4        hairPlaneB;         /* +0x460 */
    Vec4        hairNormalB;        /* +0x470 */
    struct ParticleDistanceConstraint *hairLinks[RIDER_HAIR]; /* +0x480 */
    struct ParticlePlaneConstraint *hairPlanes[2]; /* +0x49c */
    struct ParticleSystem *hair;    /* +0x4a4 7 particles (the woman's hair) */
    SoultreeNode *hairParent;       /* +0x4a8 "HairParent" */
    SoultreeNode *hairCollision;    /* +0x4ac "HairCollision" */
    SoultreeNode *hairNodes[RIDER_HAIR]; /* +0x4b0 "Hair01" .. */
    SoultreeNode *head;             /* +0x4cc "Head" */
    s32         firstPerson;        /* +0x4d0 seen from inside */
    s32         field_4d4;          /* +0x4d4 */
    s32         field_4d8;          /* +0x4d8 */
    struct QuadzillaFirstPersonRightArm *armRight; /* +0x4dc "riderarmright.mcf" (a local
                                       player's; else NULL) */
    struct QuadzillaFirstPersonLeftArm *armLeft; /* +0x4e0 "riderarmleft.mcf" */
    s32         trick;              /* +0x4e4 QRS_NONE or the trick's motion (QRM_STUNT+) */
    s32         combo;              /* +0x4e8 QRS_NONE or the trick's buttons (QRB_*) */
    s32         armed;              /* +0x4ec the buttons let go since (1) */
    s32         holding;            /* +0x4f0 the trick held past its hold start */
    float       trickWeights[RIDER_POSE_WEIGHTS]; /* +0x4f4 each trick's multiplier (1): x0.85 a
                                       use, at least 1 / its points */
    float       trickWeightsB[RIDER_POSE_WEIGHTS]; /* +0x554 1 (QuadzillaRacers') */
    float       remoteTrickPoints;  /* +0x5b4 a record's trickPoints (the AI interface's) */
    s32         remoteCombo;        /* +0x5b8 its combo */
    float       comboTimer;         /* +0x5bc 0.5 s between combo checks */
    struct QuadzillaRiderSoundEmitter *voice; /* +0x5c0 */
    struct QuadzillaRiderImpactSoundEmitter *impacts; /* +0x5c4 */
    GameObject  go;                 /* +0x5c8 the virtual base */
    s32         goDelta;            /* +0x5f8 the vbase's distance to the object */
    u8          pad5fc[4];
} QuadzillaRider;

#define QUADZILLARIDER_VTABLE   (QuadzillaRider_vtable)
#define QUADZILLARIDER_GO_VTABLE (QuadzillaRider_vtable_5c8)

int   Poly_ClipHomogeneous(Vec4 *out, Vec4 *in, int count);                     /* 0x002d5930 */
int   QuadzillaRider_MaterialCallback(void *arg, struct ShaderAnim *anim);       /* 0x002d5d00 */
void *QuadzillaRider_ctor(void *self, s32 vbase, int active);                   /* 0x002d5dd0 */
QuadzillaRider *QuadzillaRider_dtor(QuadzillaRider *self, short flag);          /* 0x002d6210 */
int   QuadzillaRider_Init(QuadzillaRider *self, s32 a1, struct QuadzillaEvent *event,
                          struct QuadzillaScene *scene, struct InputAxisBinding *steer,
                          struct InputAxisBinding *lean, s32 index, s32 male);  /* 0x002d6380 */
void  QuadzillaRider_LoadMotions(QuadzillaRider *self);                         /* 0x002d6cc0 */
void  QuadzillaRider_EnableColor(void *rider);                                  /* 0x002d7ae0 */
void  QuadzillaRider_CreateWrecker(QuadzillaRider *self, void *space);          /* 0x002d7dc0 */
void  QuadzillaRider_MotionName(QuadzillaRider *self, char *out, const char *name); /* 0x002d8740 */
void  QuadzillaRider_ReadProperties(QuadzillaRider *self, ParameterBlock *pb);  /* 0x002d87c0 */
int   QuadzillaRider_SetupIK(QuadzillaRider *self);                             /* 0x002d8810 */
void  QuadzillaRider_ShowArms(void *self, s32 on);                              /* 0x002d8970 */
int   QuadzillaRider_Seated(void *rider);                                       /* 0x002d8a20 */
void  QuadzillaRider_UpdateArms(QuadzillaRider *self, float dt);                /* 0x002d8a80 */
void  QuadzillaRider_Tick(QuadzillaRider *rider, float dt);                               /* 0x002d8ba0 */
void  QuadzillaRider_UpdatePose(void *rider, float dt);                         /* 0x002d8e50 */
int   QuadzillaRider_Render3D(QuadzillaRider *self);                            /* 0x002d9480 */
void  QuadzillaRider_ShowTrick(void *rider, u64 *driver);                       /* 0x002d9490 */
void  QuadzillaRider_CheckTricks(QuadzillaRider *self, float dt);               /* 0x002d9530 */
s32   QuadzillaRider_StickDirection(QuadzillaRider *self);                      /* 0x002d9870 */
void  QuadzillaRider_UpdateHair(QuadzillaRider *self);                          /* 0x002d9a20 */
int   QuadzillaRider_GOTick(QuadzillaRider *self, float dt);                    /* 0x002d9c10 */
int   QuadzillaRider_StartTrick(QuadzillaRider *rider, s32 trick);              /* 0x002da6c0 */
void  QuadzillaRider_Wince(void *rider, s32 kind);                              /* 0x002daa50 */
void  QuadzillaRider_LetGo(void *rider);                                        /* 0x002daa90 */
int   QuadzillaRider_Mount(struct QuadzillaRider *rider, struct QuadzillaVehicle *quad, const Vec4 *seat,
                           const Vec4 *m);                                      /* 0x002dab60 */
int   QuadzillaRider_Render3DThunk(GameObject *go);                             /* 0x002dac90 */
int   QuadzillaRider_TickThunk(GameObject *go, float dt);                       /* 0x002daca0 */
QuadzillaRider *QuadzillaRider_GameObjectDtor(GameObject *go, short flag);      /* 0x002dacb0 */

#endif /* CURATED_QUADZILLA_RIDER_H */
