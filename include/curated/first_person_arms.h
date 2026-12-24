/* first_person_arms.h - the rider's arms seen in the first-person view
 * (TU QuadzillaFirstPersonArms.cpp, 0x313090-0x31409f), for the curated
 * TUs. Each arm is a Character (virtual GameObject base after its own
 * fields) placed on the quad at the shoulder's offset, posed by motions
 * with the steering (Turn), the right hand's throttle and brake and the
 * left hand's clutch, the upper arm turned with a lean, and the hand
 * brought to the handlebar's grip ("IKNullHand<L|R>" of the quad's model)
 * by a two-bone IK chain.
 */
#ifndef CURATED_FIRST_PERSON_ARMS_H
#define CURATED_FIRST_PERSON_ARMS_H

#include "curated/character.h"          /* Character, CharacterMotion, GameObject */

struct IKChain;

/* the fields every arm has, up to +0x2a8 (Character's, then its own) */
#define FPARM_FIELDS                                                                       \
    GameObject *vbase;              /* +0x000 the virtual base */                          \
    SoultreeNode *model;            /* +0x004 Character's */                               \
    u8          pad8[0x228];        /* Character's other fields */                         \
    void      **vptr;               /* +0x230 */                                           \
    u8          pad234[4];                                                                 \
    SoultreeNode *hand;             /* +0x238 "LeftHand" / "RightHand" */                  \
    SoultreeNode *forearm;          /* +0x23c its parent */                                \
    SoultreeNode *upperArm;         /* +0x240 the forearm's: turned with the lean */       \
    SoultreeNode *grip;             /* +0x244 the quad's "IKNullHand<L|R>" reached for */  \
    u8          pad248[8];                                                                 \
    Vec4        rest[4];            /* +0x250 the upper arm's local matrix at Init */      \
    struct QuadzillaVehicle *vehicle; /* +0x290 the rider's at Init */                    \
    void       *rider;              /* +0x294 the QuadzillaRider */                        \
    CharacterMotion *turn;          /* +0x298 "TurnL" / "TurnR", by the steering */        \
    struct IKChain *ik;             /* +0x29c upper arm, forearm, hand */                  \
    float      *lean;               /* +0x2a0 Init's: the arm turned by (0.8 - *lean) */  \
    float       shoulder;           /* +0x2a4 the turn given */

/* QuadzillaFirstPersonArm (vtable 0x45fc00 at +0x230 : Character, its
   GameObject's 0x45fc1c; 0x2e0 B) */
typedef struct QuadzillaFirstPersonArm {
    FPARM_FIELDS
    GameObject  go;                 /* +0x2a8 the virtual base */
    s32         goDelta;            /* +0x2d8 the vbase's distance to the object (the thunks') */
    u8          pad2dc[4];
} QuadzillaFirstPersonArm;

/* QuadzillaFirstPersonLeftArm (vtable 0x45fb70, its GameObject's 0x45fb8c;
   0x2f0 B): the clutch lever's hand */
typedef struct QuadzillaFirstPersonLeftArm {
    FPARM_FIELDS
    CharacterMotion *clutch;        /* +0x2a8 "ClutchL" */
    s32        *clutchMask;         /* +0x2ac its bones: "LeftLever", "LeftFingers" */
    float       clutchPos;          /* +0x2b0 the pose's phase, eased */
    s32         field_2b4;          /* +0x2b4 (0) */
    GameObject  go;                 /* +0x2b8 */
    s32         goDelta;            /* +0x2e8 */
    u8          pad2ec[4];
} QuadzillaFirstPersonLeftArm;

/* QuadzillaFirstPersonRightArm (vtable 0x45fae0, its GameObject's
   0x45fafc; 0x300 B): the throttle's and the brake lever's hand */
typedef struct QuadzillaFirstPersonRightArm {
    FPARM_FIELDS
    CharacterMotion *throttle;      /* +0x2a8 "ThrottleR" */
    CharacterMotion *brake;         /* +0x2ac "BrakeR" */
    s32        *throttleMask;       /* +0x2b0 its bones: "throttle", "RightThumb" */
    s32        *brakeMask;          /* +0x2b4 "RightLever", "RightFingers" */
    float       throttlePos;        /* +0x2b8 the poses' phases, eased */
    float       brakePos;           /* +0x2bc */
    GameObject  go;                 /* +0x2c0 */
    s32         goDelta;            /* +0x2f0 */
    u8          pad2f4[0xc];
} QuadzillaFirstPersonRightArm;

/* the arms' vtable slots (byte offsets from the vptr at +0x230) */
#define FPARM_SLOT_DTOR         0x08    /* 0 */
#define FPARM_SLOT_LOADED       0x0c    /* 1 (nothing) */
#define FPARM_SLOT_BUILD_IK     0x10    /* 2 the chain, the pose kept */
#define FPARM_SLOT_RENDER3D     0x14    /* 3 GameObject slot 16 */
#define FPARM_SLOT_TICK         0x18    /* 4 (float dt) GameObject slot 12 */

QuadzillaFirstPersonArm *QuadzillaFirstPersonArm_ctor(QuadzillaFirstPersonArm *self,
                                                      s32 inCharge, int active); /* 0x00313090 */
QuadzillaFirstPersonArm *QuadzillaFirstPersonArm_dtor(QuadzillaFirstPersonArm *self,
                                                      short flag);              /* 0x003131f0 */
GameObject *QuadzillaFirstPersonArm_Init(QuadzillaFirstPersonArm *self, const char *mcf,
                                         void *rider, void *scene, float *lean); /* 0x003132a0 */
void  QuadzillaFirstPersonArm_Loaded(QuadzillaFirstPersonArm *self);            /* 0x00313360 */
void  QuadzillaFirstPersonArm_HookMaterials(QuadzillaFirstPersonArm *self);     /* 0x00313370 */
int   QuadzillaFirstPersonArm_BuildIK(QuadzillaFirstPersonArm *self);           /* 0x003133c0 */
int   QuadzillaFirstPersonArm_Render3D(QuadzillaFirstPersonArm *self);          /* 0x003133d0 */
int   QuadzillaFirstPersonArm_Tick(QuadzillaFirstPersonArm *self, float dt);    /* 0x003133e0 */
QuadzillaFirstPersonLeftArm *QuadzillaFirstPersonLeftArm_ctor(QuadzillaFirstPersonLeftArm *self,
                                                              short inCharge,
                                                              int active);      /* 0x003133f0 */
QuadzillaFirstPersonLeftArm *QuadzillaFirstPersonLeftArm_dtor(QuadzillaFirstPersonLeftArm *self,
                                                              short flag);      /* 0x003134b0 */
GameObject *QuadzillaFirstPersonLeftArm_Init(QuadzillaFirstPersonLeftArm *self, const char *mcf,
                                             void *rider, void *scene, float *lean); /* 0x00313560 */
void  QuadzillaFirstPersonLeftArm_Loaded(QuadzillaFirstPersonLeftArm *self);    /* 0x00313670 */
int   QuadzillaFirstPersonLeftArm_BuildIK(QuadzillaFirstPersonLeftArm *self);   /* 0x00313680 */
void  QuadzillaFirstPersonLeftArm_Update(QuadzillaFirstPersonLeftArm *self, float dt,
                                         float clutch);                         /* 0x00313700 */
QuadzillaFirstPersonRightArm *QuadzillaFirstPersonRightArm_ctor(QuadzillaFirstPersonRightArm *self,
                                                                short inCharge,
                                                                int active);    /* 0x00313970 */
QuadzillaFirstPersonRightArm *QuadzillaFirstPersonRightArm_dtor(QuadzillaFirstPersonRightArm *self,
                                                                short flag);    /* 0x00313a40 */
GameObject *QuadzillaFirstPersonRightArm_Init(QuadzillaFirstPersonRightArm *self, const char *mcf,
                                              void *rider, void *scene,
                                              float *lean);                     /* 0x00313b10 */
void  QuadzillaFirstPersonRightArm_Loaded(QuadzillaFirstPersonRightArm *self);  /* 0x00313c90 */
int   QuadzillaFirstPersonRightArm_BuildIK(QuadzillaFirstPersonRightArm *self); /* 0x00313ca0 */
void  QuadzillaFirstPersonRightArm_Update(QuadzillaFirstPersonRightArm *self, float dt,
                                          float throttle, float brake);         /* 0x00313d50 */

#endif /* CURATED_FIRST_PERSON_ARMS_H */
