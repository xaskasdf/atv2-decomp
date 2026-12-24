/* character.h - curated: Character (TU Motnctrl.cpp, 0x13c390-0x140d8f),
 * a skinned soultree model (the riders) driven by motions from the
 * MotionLibrary: its ".mcf" names the model (an .slt), the bone file
 * (VUTFilename: bone names and flags), the mirror file (MIRFilename:
 * bone pairs swapped when mirrored) and the motions ("MOTION <n>").
 *
 * Character derives virtually from GameObject: the GameObject sits at
 * +0x238 and +0x000 points at it. CollisionCharacter (TU
 * CollisionCharacter.cpp, 0x11e030-0x11e6df) derives from it.
 */
#ifndef CURATED_CHARACTER_H
#define CURATED_CHARACTER_H

#include "curated/soultree.h"           /* SoultreeNode, GameObject, Vec4 */
#include "curated/motion.h"             /* Motion, MotionLibrary */

typedef struct ParameterBlock ParameterBlock;

/* a bone of the model (0x40 B) */
typedef struct CharacterBone {
    char        name[0x34];         /* +0x00 the node's name, upper case */
    SoultreeNode *node;             /* +0x34 */
    s32         flag;               /* +0x38 the bone file's third field starts with 'T' */
    s32         listed;             /* +0x3c named by the bone file */
} CharacterBone;

/* a motion the character plays (8 B) */
typedef struct CharacterMotion {
    u8         *boneMap;            /* +0x0 per motion track, the character's bone */
    Motion     *motion;             /* +0x4 */
} CharacterMotion;

typedef struct Character {
    GameObject *vbase;              /* +0x000 the virtual base (at +0x238) */
    SoultreeNode *model;            /* +0x004 a PSXRenderableObject (0x1d0 B) */
    ParameterBlock *config;         /* +0x008 the .mcf while loading */
    s32         mirrorAxis;         /* +0x00c "MirrorAxis" 0 X, 1 Y, 2 Z */
    s32         field_10;           /* +0x010 1; set when a motion ends (Update stops) */
    s32         motionCount;        /* +0x014 */
    CharacterMotion *motions;       /* +0x018 */
    ContainerList boneMaps;         /* +0x01c the motions' bone maps (Mem_AllocTemp'd) */
    CharacterMotion *current;       /* +0x030 the motion played */
    CharacterMotion *previous;      /* +0x034 the one blended from (NULL: the saved pose) */
    s32         interpolatePosition; /* +0x038 "InterpolatePosition" (1) */
    s32         interpolateRotation; /* +0x03c "InterpolateRotation" (1) */
    s32         rotType;            /* +0x040 "RotationType" MOTION_ROT_* */
    s32         posType;            /* +0x044 "PositionType" MOTION_POS_* (1) */
    s32         blending;           /* +0x048 */
    float       time;               /* +0x04c into the current motion */
    float       blendTime;          /* +0x050 */
    float       blendEnd;           /* +0x054 */
    float       blendStart;         /* +0x058 */
    float       blendLength;        /* +0x05c */
    char        name[0x50];         /* +0x060 the .mcf */
    char        boneFile[0x50];     /* +0x0b0 "VUTFilename" */
    char        mirrorFile[0x50];   /* +0x100 "MIRFilename" */
    char        modelFile[0x50];    /* +0x150 "SLTFile" (or the one Load was given) */
    s32         modelGiven;         /* +0x1a0 Load was given the model file */
    u8          pad1a4[4];
    char        directory[0x50];    /* +0x1a8 "ContentDirectory" (else "anim\") */
    s32         boneCount;          /* +0x1f8 the model's nodes but its root */
    CharacterBone *bones;           /* +0x1fc */
    s32        *mirror;             /* +0x200 [boneCount] each bone's mirror */
    s32         hasMirror;          /* +0x204 a mirror file was named */
    Vec4      (*poses)[4];          /* +0x208 the bones' local matrices saved (SavePose) */
    s32         bonesLoaded;        /* +0x20c the bone file was read */
    Vec4       *blendRots;          /* +0x210 the rotations blended from */
    Vec4       *blendPoss;          /* +0x214 the positions blended from */
    s32         attachmentsOn;      /* +0x218 */
    s32         attachmentCount;    /* +0x21c */
    void      **attachments;        /* +0x220 [attachmentCount] IKChains (+0x8: the end node),
                                       deleted with it */
    Vec4       *attachmentOffsets;  /* +0x224 [attachmentCount] */
    s32         partialCount;       /* +0x228 */
    s32        *partialBones;       /* +0x22c the bones a partial pose sets */
    void      **vptr;               /* +0x230 0x452500 (slot 0: the dtor) */
    u8          pad234[4];
    GameObject  go;                 /* +0x238 the virtual base */
    u8          pad268[8];          /* (new'd as 0x270 B: 16-aligned) */
} Character;

/* CollisionCharacter (vtable 0x451e20 at +0x230 : Character, 0x2f0 B; TU
   CollisionCharacter.cpp): a Character whose model carries collision
   meshes (a ".col" next to the .mcf), each followed by a
   PhysicsAnimatedBody. Character's own part is repeated up to its vptr;
   the GameObject (virtual base) moves to +0x2b0 */
typedef struct CollisionCharacter {
    GameObject *vbase;              /* +0x000 the virtual base (at +0x2b0) */
    SoultreeNode *model;            /* +0x004 Character's */
    u8          pad8[0x228];        /* Character's other fields */
    void      **vptr;               /* +0x230 0x451e20 (slot 0: the dtor) */
    u8          pad234[0xc];
    Vec4        field_240;          /* +0x240 (0, 0, 0, 1) */
    Vec4        field_250;          /* +0x250 */
    Vec4        field_260;          /* +0x260 */
    Vec4        field_270;          /* +0x270 */
    Vec4        field_280;          /* +0x280 */
    Vec4        field_290;          /* +0x290 */
    struct CollisionObject **colliders; /* +0x2a0 the meshes (Mem_AllocTemp'd) */
    s32         colliderCount;      /* +0x2a4 */
    SoultreeNode *body;             /* +0x2a8 the model's first child */
    u8          pad2ac[4];
    GameObject  go;                 /* +0x2b0 the virtual base */
    s32         goDelta;            /* +0x2e0 the vbase's distance to the object (the
                                       thunks') */
    u8          pad2e4[0xc];
} CollisionCharacter;

Character *Character_ctor(Character *self, short inCharge, int active);         /* 0x0013c950 */
GameObject *Character_Load(Character *self, const char *mcf, const char *modelFile, s32 a3,
                           s32 t0, s32 modelArg);                               /* 0x0013cb10 */
Character *Character_dtor(Character *self, short flag);                         /* 0x0013d140 */
CharacterMotion *Character_AddMotion(Character *self, Motion *m);              /* 0x0013d5e0 */
void  Character_Update(Character *self, float dt, int mirrored, const s32 *skip); /* 0x0013d7a0 */
void  Character_ResetPose(Character *self);                                     /* 0x0013e960 */
void  Character_SetMotion(Character *self, CharacterMotion *e);                /* 0x0013ebf0 */
void  Character_PoseAt(Character *self, CharacterMotion *e, int mirrored, const s32 *skip,
                       const Vec4 *rots, const Vec4 *poss, float phase, float blend); /* 0x0013ed10 */
void  Character_MakeMask(Character *self, s32 **mask, s32 value);              /* 0x001402d0 */
void  Character_SetMaskBone(Character *self, s32 *mask, const char *name, s32 value); /* 0x00140360 */

CollisionCharacter *CollisionCharacter_ctor(CollisionCharacter *self, int inCharge,
                                            int active);                        /* 0x0011e030 */
CollisionCharacter *CollisionCharacter_dtor(CollisionCharacter *self, short flag); /* 0x0011e120 */
GameObject *CollisionCharacter_Load(CollisionCharacter *self, const char *mcf, const char *colFile,
                                    const char *modelFile, s32 a4, s32 a5, s32 withCollision,
                                    s32 modelArg);                              /* 0x0011e1d0 */
int   CollisionCharacter_Tick(CollisionCharacter *self, float dt);              /* 0x0011e470 */
int   CollisionCharacter_Render3D(CollisionCharacter *self);                    /* 0x0011e510 */
void  CollisionCharacter_InsertInSpace(CollisionCharacter *self, void *space, void *collSpace,
                                       s32 mode);                               /* 0x0011e520 */
void  CollisionCharacter_UpdateSearch(CollisionCharacter *self);                /* 0x0011e5c0 */
void  CollisionCharacter_RemoveFromSpace(CollisionCharacter *self);             /* 0x0011e640 */

#endif
