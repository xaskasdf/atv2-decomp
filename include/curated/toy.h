/* toy.h - the level's toys (TU Toy.cpp, 0x23bbe0-0x244abf), for the
 * curated TUs: what a level's toy file adds to the scene. The dynamic
 * models (DynamicModels: keyframed characters, path-driven procedural
 * cars), the triggers and their actions (Triggers, BasicTrigger,
 * BasicTriggerAction and its kinds), the particle emitters, camera
 * facing objects and segmented cords. Their lists are the scene's
 * ToyLists (scene.h); the *TempData classes hold a section's values
 * until the object is made.
 *
 */
#ifndef CURATED_TOY_H
#define CURATED_TOY_H

#include "curated/scene.h"
#include "curated/character.h"          /* CollisionCharacter, CharacterMotion */
#include "curated/car_procedural.h"     /* CarProcedural */
#include "curated/renderable_object.h"  /* RenderableObject */
#include "curated/bounding_box_tree.h"  /* MeshCollision */

/* ---- the dynamic models (section "Animations", "Animation<n>") ---- */

/* the kinds ("AnimationType") */
#define TOY_KEYFRAMED           1       /* "KeyFramed" (also anything unknown) */
#define TOY_PROCEDURAL          2       /* "Procedural" */

/* DynamicModelTempData (vtable 0x459268 at +0x110, 0x114 B) */
typedef struct DynamicModelTempData {
    char        name[0x104];        /* +0x000 its file's stem (50 at most; "none") */
    s32         isGlobal;           /* +0x104 "IsGlobal" (0) */
    s32         useLighting;        /* +0x108 "UseLighting" (1) */
    s32         startingZone;       /* +0x10c "StartingZone" (1), from 0 */
    void      **vptr;               /* +0x110 slot 0: Read */
} DynamicModelTempData;

/* ProceduralTempData (vtable 0x459258, 0x234 B): a car on a path */
typedef struct ProceduralTempData {
    DynamicModelTempData base;      /* +0x000 its name "SLT"'s */
    char        path[0x104];        /* +0x114 "VUE" ("none") */
    float       fps;                /* +0x218 "FPS" (0): the path's duration */
    s32         lagDistance;        /* +0x21c "LagDistance" */
    s32         frontWheelsTurn;    /* +0x220 "FrontWheelsTurn" */
    s32         pathIsLevel;        /* +0x224 "PathIsLevel" (1) */
    s32         driveOnSoultrees;   /* +0x228 "DriveOnSoultrees" (1) */
    s32         tireCount;          /* +0x22c "NumberOfTires" */
    s32         triggersTriggers;   /* +0x230 "NeedsToTriggerTriggers" */
} ProceduralTempData;

/* KeyFramedTempData (vtable 0x459248, 0x118 B): a character */
typedef struct KeyFramedTempData {
    DynamicModelTempData base;      /* +0x000 its name "MCF"'s */
    s32         useCollision;       /* +0x114 "UseCollision" (1) */
} KeyFramedTempData;

/* BasicDynamicModel (vtable 0x459230 at +0x60, 0x70 B) */
typedef struct BasicDynamicModel {
    s32         kind;               /* +0x00 TOY_* */
    u8          pad04[0xc];
    Vec4        offset;             /* +0x10 "Offset": its position */
    Vec4        look;               /* +0x20 "Look" (none: from the angles) */
    Vec4        up;                 /* +0x30 "Up" */
    float       yaw;                /* +0x40 "Yaw" (degrees) */
    float       pitch;              /* +0x44 "Pitch" */
    float       roll;               /* +0x48 "Roll" */
    struct SearchNode *visSpace;    /* +0x4c its starting zone's */
    struct SearchNode *collSpace;   /* +0x50 */
    s32         soundCount;         /* +0x54 "NumberOfSounds" */
    TriggeredAnimObjectSound **sounds; /* +0x58 [soundCount] (NULL: not read) */
    SoundList  *loopSounds;         /* +0x5c ContinuousAnimObjectSounds */
    void      **vptr;               /* +0x60 DYNMODEL_SLOT_* */
    u8          pad64[0xc];
} BasicDynamicModel;

#define DYNMODEL_SLOT_DTOR      0x08    /* 0 (short flag) */
#define DYNMODEL_SLOT_READ      0x0c    /* 1 (ParameterBlock *) */
#define DYNMODEL_SLOT_CREATE    0x10    /* 2 (BasicScene *): pure in the base */

/* KeyFramedModel (vtable 0x459210, 0x1d0 B): a character playing
   sequences of motions */
typedef struct KeyFramedModel {
    BasicDynamicModel base;         /* +0x000 */
    s32         motionCount;        /* +0x070 "NumberOfMotions" */
    char      **motions;            /* +0x074 "MotionToPlay<n>" (0x104 B each) */
    s32         sequenceCount;      /* +0x078 "NumberOfSequences" (1) */
    s32        *sequenceLengths;    /* +0x07c "NumberInSequence<n>" (1) */
    s32       **sequences;          /* +0x080 "MotionSequence<n>": motions, from 1 ("none":
                                       all 1) */
    s32       **probabilities;      /* +0x084 "ProbabilityList<n>" ("none": all 100) */
    s32        *loop;               /* +0x088 "LoopSequence<n>" (1) */
    s32        *startActive;        /* +0x08c active as made */
    s32        *active;             /* +0x090 "SequenceActive<n>" (1) */
    char      **sequenceNames;      /* +0x094 "NameOfSequence<n>" (0x104 B each) */
    s32         startSequence;      /* +0x098 the first active one */
    s32         sequence;           /* +0x09c playing */
    s32         nextSequence;       /* +0x0a0 (-1) */
    s32         step;               /* +0x0a4 in the sequence */
    s32         nextStep;           /* +0x0a8 */
    s32        *blend;              /* +0x0ac "BlendSequence<n>" (1) */
    s32         changeMotion;       /* +0x0b0 the next step's motion differs (1) */
    float       elapsed;            /* +0x0b4 in the step */
    char        refName[0x104];     /* +0x0b8 "ReferenceName" ("none") */
    CollisionCharacter *character;  /* +0x1bc */
    KeyFramedTempData *data;        /* +0x1c0 until it is made */
    CharacterMotion **charMotions;  /* +0x1c4 [motionCount] the character's */
    u8          pad1c8[8];
} KeyFramedModel;

/* ProceduralModel (vtable 0x4591f0, 0x80 B): a car driven along a path */
typedef struct ProceduralModel {
    BasicDynamicModel base;         /* +0x000 */
    CarProcedural *car;             /* +0x070 */
    ProceduralTempData *data;       /* +0x074 until it is made */
    u8          pad78[8];
} ProceduralModel;

/* DynamicModels (vtable 0x459170 : GameObject, ToyList, 0x38 B): the
   models, BasicDynamicModel *items */
#define DYNMODELS_SLOT_LOAD     0x74    /* 27 (ParameterBlock *): bool */
#define DYNMODELS_SLOT_MAKE     0x78    /* 28 (s32 kind, s32 index) */
#define DYNMODELS_SLOT_CREATE   0x7c    /* 29 (BasicScene *) */

DynamicModelTempData *DynamicModelTempData_ctor(DynamicModelTempData *self);    /* 0x0023bbe0 */
DynamicModelTempData *DynamicModelTempData_dtor(DynamicModelTempData *self, short flag); /* 0x0023bc70 */
int   DynamicModelTempData_Read(DynamicModelTempData *self, ParameterBlock *pb); /* 0x0023bcc0 */
ProceduralTempData *ProceduralTempData_ctor(ProceduralTempData *self);          /* 0x0023bd50 */
int   ProceduralTempData_Read(ProceduralTempData *self, ParameterBlock *pb);    /* 0x0023be10 */
KeyFramedTempData *KeyFramedTempData_ctor(KeyFramedTempData *self);             /* 0x0023bf80 */
int   KeyFramedTempData_Read(KeyFramedTempData *self, ParameterBlock *pb);      /* 0x0023bfc0 */
BasicDynamicModel *BasicDynamicModel_ctor(BasicDynamicModel *self);             /* 0x0023c080 */
BasicDynamicModel *BasicDynamicModel_dtor(BasicDynamicModel *self, short flag); /* 0x0023c100 */
int   BasicDynamicModel_Read(BasicDynamicModel *self, ParameterBlock *pb);      /* 0x0023c1e0 */
KeyFramedModel *KeyFramedModel_ctor(KeyFramedModel *self);                      /* 0x0023c390 */
KeyFramedModel *KeyFramedModel_dtor(KeyFramedModel *self, short flag);          /* 0x0023c4c0 */
void  KeyFramedModel_Read(KeyFramedModel *self, ParameterBlock *pb);            /* 0x0023c760 */
int   KeyFramedModel_Create(KeyFramedModel *self, BasicScene *scene);           /* 0x0023cdc0 */
CharacterMotion *KeyFramedModel_CurrentMotion(KeyFramedModel *self);            /* 0x0023d3b0 */
CharacterMotion *KeyFramedModel_NextMotion(KeyFramedModel *self);               /* 0x0023d3f0 */
s32   KeyFramedModel_FindSequence(KeyFramedModel *self, const char *name);      /* 0x0023d430 */
ProceduralModel *ProceduralModel_ctor(ProceduralModel *self);                   /* 0x0023d4c0 */
ProceduralModel *ProceduralModel_dtor(ProceduralModel *self, short flag);       /* 0x0023d500 */
void  ProceduralModel_Read(ProceduralModel *self, ParameterBlock *pb);          /* 0x0023d5a0 */
int   ProceduralModel_Create(ProceduralModel *self, BasicScene *scene);         /* 0x0023d670 */
ToyList *DynamicModels_dtor(ToyList *self, short flag);                         /* 0x0023d910 */
int   DynamicModels_Load(ToyList *self, ParameterBlock *pb);                    /* 0x0023d9f0 */
void  DynamicModels_Make(ToyList *self, s32 kind, s32 index);                   /* 0x0023db90 */
s32   DynamicModels_TypeOf(ToyList *self, const char *name);                    /* 0x0023dcb0 */
int   DynamicModels_Create(ToyList *self, BasicScene *scene);                   /* 0x0023dd10 */

/* ---- the trigger actions ("Trigger<t>Action<a>") ---- */

/* the kinds ("ActionType"; QuadzillaScene.cpp's creation adds 12-14) */
#define TRIGACT_ANIMATION       1       /* "Animation": plays a toy's animation */
#define TRIGACT_CHANGE_SEQUENCE 2       /* "ChangeAnimSequence" */
#define TRIGACT_RESET_ANIMATION 3       /* "ResetAnimation" */
#define TRIGACT_HIDE_ANIMATION  4       /* "HideAnimation" */
#define TRIGACT_ENABLE_TRIGGER  5       /* "EnableTrigger" */
#define TRIGACT_ANIM_TEXMAP     6       /* "AnimTexmapTrigger" */
#define TRIGACT_SOUND           7       /* "Sound" */
#define TRIGACT_STOP_SOUND      8       /* "StopSound" */
#define TRIGACT_PHYSICS_OBJECT  9       /* "PhysicsObject": wakes one */
#define TRIGACT_SHADER_PASS     10      /* "ShaderPass" */
#define TRIGACT_PARTICLES       11      /* "Particles": starts or stops an emitter */

/* BasicTriggerAction (vtable 0x459160 at +0x108, 0x10c B; its slots
   pure) */
typedef struct BasicTriggerAction {
    s32         kind;               /* +0x000 TRIGACT_* */
    char        specificObject[0x104]; /* +0x004 "SpecificObject" ("") */
    void      **vptr;               /* +0x108 TRIGACT_SLOT_* */
} BasicTriggerAction;

#define TRIGACT_SLOT_READ       0x08    /* 0 (ParameterBlock *, BasicScene *) */
#define TRIGACT_SLOT_SETUP      0x0c    /* 1 (BasicScene *, TriggerObject *): its trigger
                                           callback added (when there is a trigger) */

/* AnimationTriggerAction (vtable 0x459150, 0x18c B) */
typedef struct AnimationTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    float       timeTillReset;      /* +0x10c "TimeTillReset" */
    s32         toy;                /* +0x110 the keyframed toy, from 0 (-1: by name; the
                                       file's from 1) */
    char        animName[0x78];     /* +0x114 "AnimationNameRef": its "ReferenceName" */
} AnimationTriggerAction;

/* AnimationSequenceChangeTriggerAction (vtable 0x459140, 0x204 B) */
typedef struct AnimationSequenceChangeTriggerAction {
    AnimationTriggerAction base;    /* +0x000 */
    char        newSequence[0x78];  /* +0x18c "NewSequence" */
} AnimationSequenceChangeTriggerAction;

/* ResetAnimationTriggerAction (vtable 0x459130, 0x204 B) */
typedef struct ResetAnimationTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    s32         toy;                /* +0x10c */
    char        animName[0x78];     /* +0x110 "AnimationNameRef" */
    char        triggerName[0x78];  /* +0x188 "TriggerToResetNameRef" */
    ToyList    *triggers;           /* +0x200 the scene's */
} ResetAnimationTriggerAction;

/* HideAnimationTriggerAction (vtable 0x459120, 0x188 B) */
typedef struct HideAnimationTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    s32         toy;                /* +0x10c */
    char        animName[0x78];     /* +0x110 "AnimationNameRef" */
} HideAnimationTriggerAction;

/* EnableTriggerAction (vtable 0x459110, 0x184 B) */
typedef struct EnableTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    char        triggerName[0x78];  /* +0x10c "TriggerNameRef" */
} EnableTriggerAction;

/* a model's animated texture, on or off (8 B) */
typedef struct AnimTexMapRef {
    s32         enabled;            /* +0x0 the variant's update runs */
    RenderableObject *model;        /* +0x4 */
} AnimTexMapRef;

/* AnimatedTexMapTriggerAction (vtable 0x459100, 0x290 B) */
typedef struct AnimatedTexMapTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    char        objectName[0x78];   /* +0x10c "ObjectName": a zone model */
    char        textureName[0x104]; /* +0x184 "TextureName": a material */
    AnimTexMapRef *ref;             /* +0x288 */
    s32         startEnabled;       /* +0x28c "StartEnabled" (1) */
} AnimatedTexMapTriggerAction;

/* SoundTriggerAction (vtable 0x4590f0, 0x224 B) */
typedef struct SoundTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    char        fileName[0x104];    /* +0x10c "FileName" */
    struct PSXSound *voice;         /* +0x210 */
    s32         positional;         /* +0x214 "Positional": 3D at the trigger */
    s32         isGlobal;           /* +0x218 "IsGlobalSound": from the global sounds */
    float       minDistance;        /* +0x21c "MinDistance" (10) */
    float       maxDistance;        /* +0x220 "MaxDistance" (50) */
} SoundTriggerAction;

/* StopSoundTriggerAction (vtable 0x4590e0, 0x210 B) */
typedef struct StopSoundTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    char        fileName[0x104];    /* +0x10c "FileName": the emitter's */
} StopSoundTriggerAction;

/* PhysicsObjectTriggerAction (vtable 0x4590d0, 0x110 B) */
typedef struct PhysicsObjectTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    s32         modelNumber;        /* +0x10c "ModelNumber": in the first zone's models */
} PhysicsObjectTriggerAction;

/* a DynamicArray of ints (DynamicArray.h, 0x18 B) */
typedef struct IntArray {
    s32        *data;               /* +0x00 */
    s32         capacity;           /* +0x04 */
    s32         maxSize;            /* +0x08 */
    s32         used;               /* +0x0c one past the highest element touched */
    s32         useDefault;         /* +0x10 new elements take def */
    s32         def;                /* +0x14 */
} IntArray;

/* ShaderPassTriggerAction (vtable 0x4590c0, 0x148 B): a model's shader
   animation run on entering */
typedef struct ShaderPassTriggerAction {
    BasicTriggerAction base;        /* +0x000 its model "SpecificObject" */
    s32         type;               /* +0x10c "ShaderPassTriggerType" SHADERPASS_* */
    RenderableObject *model;        /* +0x110 the zone model named */
    IntArray    enterShaders;       /* +0x114 "EnterShader" ("1"; a list) */
    IntArray    exitShaders;        /* +0x12c "ExitShader" */
    s32         pending;            /* +0x144 entered: the animation restarts */
} ShaderPassTriggerAction;

#define SHADERPASS_EXIT         0       /* stops on leaving */
#define SHADERPASS_ENTER_ONLY   1       /* "EnterOnNoExit" */
#define SHADERPASS_WAIT         2       /* "Wait": runs to its end */

/* ParticlesTriggerAction (vtable 0x4590b0, 0x118 B) */
typedef struct ParticlesTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    s32         group;              /* +0x10c "EmitterNumber" (after the groups before the
                                       toy file's), from 1 */
    s32         instance;           /* +0x110 "InstanceNumber", from 1 */
    s32         turnOn;             /* +0x114 "TurnOn" (1) */
} ParticlesTriggerAction;

/* a trigger action factory (BasicTriggerActionCreation vtable 0x4590a0;
   SceneCreation's slots: Make (s32 *kind, BasicTriggerAction **out),
   TypeOf (name)) */

BasicTriggerAction *BasicTriggerAction_ctor(BasicTriggerAction *self);          /* 0x0023dd90 */
int   BasicTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb,
                              struct BasicScene *scene);              /* 0x0023ddb0 */
AnimationTriggerAction *AnimationTriggerAction_ctor(AnimationTriggerAction *self); /* 0x0023ddf0 */
void  AnimationTriggerAction_Read(AnimationTriggerAction *self, ParameterBlock *pb,
                                  BasicScene *scene);                           /* 0x0023de40 */
int   AnimationTriggerAction_Setup(AnimationTriggerAction *self, BasicScene *scene,
                                   TriggerObject *trigger);                     /* 0x0023dec0 */
AnimationSequenceChangeTriggerAction *AnimationSequenceChangeTriggerAction_ctor(
    AnimationSequenceChangeTriggerAction *self);                                /* 0x0023dfd0 */
void  AnimationSequenceChangeTriggerAction_Read(AnimationSequenceChangeTriggerAction *self,
                                                ParameterBlock *pb, BasicScene *scene); /* 0x0023e020 */
int   AnimationSequenceChangeTriggerAction_Setup(AnimationSequenceChangeTriggerAction *self,
                                                 BasicScene *scene, TriggerObject *trigger); /* 0x0023e0c0 */
ResetAnimationTriggerAction *ResetAnimationTriggerAction_ctor(ResetAnimationTriggerAction *self); /* 0x0023e1d0 */
void  ResetAnimationTriggerAction_Read(ResetAnimationTriggerAction *self, ParameterBlock *pb,
                                       BasicScene *scene);                      /* 0x0023e220 */
int   ResetAnimationTriggerAction_Setup(ResetAnimationTriggerAction *self, BasicScene *scene,
                                        TriggerObject *trigger);                /* 0x0023e2b0 */
HideAnimationTriggerAction *HideAnimationTriggerAction_ctor(HideAnimationTriggerAction *self); /* 0x0023e3d0 */
void  HideAnimationTriggerAction_Read(HideAnimationTriggerAction *self, ParameterBlock *pb,
                                      BasicScene *scene);                       /* 0x0023e410 */
int   HideAnimationTriggerAction_Setup(HideAnimationTriggerAction *self, BasicScene *scene,
                                       TriggerObject *trigger);                 /* 0x0023e480 */
void  EnableTriggerAction_Run(CollisionObject *other, TriggerObject *trigger, void *data,
                              int entering);                                    /* 0x0023e570 */
EnableTriggerAction *EnableTriggerAction_ctor(EnableTriggerAction *self);       /* 0x0023e5a0 */
void  EnableTriggerAction_Read(EnableTriggerAction *self, ParameterBlock *pb,
                               BasicScene *scene);                              /* 0x0023e5e0 */
int   EnableTriggerAction_Setup(EnableTriggerAction *self, BasicScene *scene,
                                TriggerObject *trigger);                        /* 0x0023e640 */
void  AnimatedTexMapTriggerAction_Run(CollisionObject *other, TriggerObject *trigger, void *data,
                                      int entering);                            /* 0x0023e720 */
AnimatedTexMapTriggerAction *AnimatedTexMapTriggerAction_ctor(AnimatedTexMapTriggerAction *self); /* 0x0023e740 */
AnimatedTexMapTriggerAction *AnimatedTexMapTriggerAction_dtor(AnimatedTexMapTriggerAction *self,
                                                              short flag);      /* 0x0023e790 */
void  AnimatedTexMapTriggerAction_Read(AnimatedTexMapTriggerAction *self, ParameterBlock *pb,
                                       BasicScene *scene);                      /* 0x0023e800 */
int   AnimatedTexMapTriggerAction_Setup(AnimatedTexMapTriggerAction *self, BasicScene *scene,
                                        TriggerObject *trigger);                /* 0x0023e890 */
SoundTriggerAction *SoundTriggerAction_ctor(SoundTriggerAction *self);          /* 0x0023e940 */
void  SoundTriggerAction_Read(SoundTriggerAction *self, ParameterBlock *pb,
                              BasicScene *scene);                               /* 0x0023e990 */
int   SoundTriggerAction_Setup(SoundTriggerAction *self, BasicScene *scene,
                               TriggerObject *trigger);                         /* 0x0023ea60 */
StopSoundTriggerAction *StopSoundTriggerAction_ctor(StopSoundTriggerAction *self); /* 0x0023eb20 */
void  StopSoundTriggerAction_Read(StopSoundTriggerAction *self, ParameterBlock *pb,
                                  BasicScene *scene);                           /* 0x0023eb60 */
int   StopSoundTriggerAction_Setup(StopSoundTriggerAction *self, BasicScene *scene,
                                   TriggerObject *trigger);                     /* 0x0023ebc0 */
PhysicsObjectTriggerAction *PhysicsObjectTriggerAction_ctor(PhysicsObjectTriggerAction *self); /* 0x0023ebf0 */
void  PhysicsObjectTriggerAction_Read(PhysicsObjectTriggerAction *self, ParameterBlock *pb,
                                      BasicScene *scene);                       /* 0x0023ec30 */
int   PhysicsObjectTriggerAction_Setup(PhysicsObjectTriggerAction *self, BasicScene *scene,
                                       TriggerObject *trigger);                 /* 0x0023ec90 */
void  ShaderPassTriggerAction_Run(CollisionObject *other, TriggerObject *trigger, void *data,
                                  int entering);                                /* 0x0023ece0 */
int   ShaderPassTriggerAction_OnPass(void *arg, struct ShaderAnim *anim);       /* 0x0023ed20 */
ShaderPassTriggerAction *ShaderPassTriggerAction_ctor(ShaderPassTriggerAction *self); /* 0x0023ee40 */
void  ShaderPassTriggerAction_Read(ShaderPassTriggerAction *self, ParameterBlock *pb,
                                   BasicScene *scene);                          /* 0x0023eec0 */
int   ShaderPassTriggerAction_Setup(ShaderPassTriggerAction *self, BasicScene *scene,
                                    TriggerObject *trigger);                    /* 0x0023f040 */
void  ShaderPassTriggerAction_Enter(ShaderPassTriggerAction *self);             /* 0x0023f180 */
void  ShaderPassTriggerAction_Exit(ShaderPassTriggerAction *self);              /* 0x0023f260 */
void  ShaderPassTriggerAction_Stop(ShaderPassTriggerAction *self);              /* 0x0023f2a0 */
s32   ShaderPassTriggerAction_TypeOf(ShaderPassTriggerAction *self, const char *name); /* 0x0023f320 */
ParticlesTriggerAction *ParticlesTriggerAction_ctor(ParticlesTriggerAction *self); /* 0x0023f380 */
void  ParticlesTriggerAction_Read(ParticlesTriggerAction *self, ParameterBlock *pb,
                                  BasicScene *scene);                           /* 0x0023f3c0 */
int   ParticlesTriggerAction_Setup(ParticlesTriggerAction *self, BasicScene *scene,
                                   TriggerObject *trigger);                     /* 0x0023f460 */
int   AnimTexMapRef_IsEnabled(void *arg, struct ShaderAnim *anim);              /* 0x0023f750 */
AnimTexMapRef *AnimTexMapRef_ctor(AnimTexMapRef *self, RenderableObject *model, s32 enabled); /* 0x0023f770 */
void  AnimTexMapRef_SetTexture(AnimTexMapRef *self, const char *material);      /* 0x0023f7a0 */
AnimTexMapRef *AnimTexMapRef_dtor(AnimTexMapRef *self, short flag);             /* 0x0023f810 */
void  AnimTexMapRef_Enable(AnimTexMapRef *self);                                /* 0x0023f860 */
void  BasicTriggerActionCreation_Make(SceneCreation *self, s32 *kind,
                                      BasicTriggerAction **out);                /* 0x0023f870 */
s32   BasicTriggerActionCreation_TypeOf(SceneCreation *self, const char *name); /* 0x0023fb30 */
IntArray *IntArray_ctor(IntArray *self, s32 capacity, s32 maxSize);             /* 0x00244810 */
s32  *IntArray_At(IntArray *self, s32 i);                                       /* 0x00244870 */
int   IntArray_Resize(IntArray *self, s32 n);                                   /* 0x002448e0 */

/* the trigger actions of the TU after QuadzillaScene.cpp (data: the toy
   or the action) */
void  AnimationManager_PlayAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                  int entering);                                /* 0x0020c910 */
void  AnimationManager_SequenceAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                      int entering);                            /* 0x0020c940 */
void  AnimationManager_HideAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                  int entering);                                /* 0x0020c990 */
void  AnimationManager_ResetAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                   int entering);                               /* 0x0020c9c0 */

/* ---- the triggers (section "Triggers", "Trigger<n>") ---- */

/* a trigger's shape until it is placed (0x50 B) */
typedef struct TriggerShape {
    Vec4        pos;                /* +0x00 "Position" */
    Vec4        box;                /* +0x10 "Box": the extents */
    Vec4        look;               /* +0x20 "LookVector" (z) */
    Vec4        up;                 /* +0x30 "UpVector" (y) */
    float       yaw;                /* +0x40 "Yaw" (degrees; given, the look and up are the
                                       angles') */
    float       pitch;              /* +0x44 "Pitch" */
    float       roll;               /* +0x48 "Roll" */
    float       radius;             /* +0x4c "Radius": above 0, a sphere */
} TriggerShape;

/* BasicTrigger (vtable 0x459090 at +0x10c, 0x110 B) */
typedef struct BasicTrigger {
    TriggerObject *object;          /* +0x000 */
    s32         actionCount;        /* +0x004 "NumberOfActions" */
    s32         zone;               /* +0x008 "Zone" (1), from 0 */
    s32         startEnabled;       /* +0x00c "StartEnabled" (1) */
    s32         chance;             /* +0x010 "RandomTriggerPercent" (100) */
    char        name[0x78];         /* +0x014 "Name" */
    char        ignoreTrigger[0x78]; /* +0x08c "IgnoreTrigger" */
    TriggerShape *shape;            /* +0x104 until it is placed */
    BasicTriggerAction **actions;   /* +0x108 [actionCount] */
    void      **vptr;               /* +0x10c slot 0: Read, 1: Setup */
} BasicTrigger;

/* Triggers (vtable 0x459000 : GameObject, ToyList, 0x38 B): BasicTrigger
   *items */
#define TRIGGERS_SLOT_LOAD      0x74    /* 27 (BasicScene *, ParameterBlock *, SceneCreation *,
                                           const float *clock): bool */
#define TRIGGERS_SLOT_READ_SHAPES 0x78  /* 28 (ParameterBlock *) */
#define TRIGGERS_SLOT_SETUP     0x7c    /* 29 (BasicScene *) */
#define TRIGGERS_SLOT_RESTART   0x80    /* 30 (BasicScene *) */

TriggerShape *TriggerShape_ctor(TriggerShape *self);                            /* 0x0023fc90 */
int   TriggerShape_Read(TriggerShape *self, ParameterBlock *pb, s32 n);         /* 0x0023fd00 */
BasicTrigger *BasicTrigger_ctor(BasicTrigger *self);                            /* 0x0023fe40 */
BasicTrigger *BasicTrigger_dtor(BasicTrigger *self, short flag);                /* 0x0023fe70 */
int   BasicTrigger_Read(BasicTrigger *self, ParameterBlock *pb, BasicScene *scene, s32 n,
                        SceneCreation *creation, const float *clock);           /* 0x0023ff80 */
int   BasicTrigger_Setup(BasicTrigger *self, BasicScene *scene);                /* 0x00240360 */
ToyList *Triggers_dtor(ToyList *self, short flag);                              /* 0x00240450 */
void  Triggers_Create(ToyList *self, BasicScene *scene);                        /* 0x002406f0 */
void  Triggers_BindModels(ToyList *self, ToyList *models);                      /* 0x00240820 */
int   Triggers_Load(ToyList *self, BasicScene *scene, ParameterBlock *pb, SceneCreation *creation,
                    const float *clock);                                        /* 0x00240520 */
int   Triggers_ReadShapes(ToyList *self, ParameterBlock *pb);                   /* 0x00240a90 */
int   Triggers_Setup(ToyList *self, BasicScene *scene);                         /* 0x00240b90 */
void  Triggers_Restart(ToyList *self, BasicScene *scene);                       /* 0x00240c40 */

/* ---- the particle emitters (section "ParticleEmitters") ---- */

/* the emitter kinds ("TypeID") */
#define EMITTER_SMOKE           0       /* SmokeParticleEmitter */
#define EMITTER_DUST            1       /* DustParticleEmitter */
#define EMITTER_SPARK           2       /* SparkParticleEmitter */
#define EMITTER_FIRE            8       /* FireParticleEmitter */
#define EMITTER_EXPLOSION       9       /* ExplosionParticleEmitter */
#define EMITTER_FIREWORK        11      /* FireworkParticleEmitter */
#define EMITTER_FOG             12      /* FogParticleEmitter */
#define EMITTER_SNOW            13      /* SnowParticleEmitter */

/* ParticleEmitterTempData (vtable 0x458fe8 at +0x338, 0x340 B) */
typedef struct ParticleEmitterTempData {
    s32         startingZone;       /* +0x000 "StartingZone" (0) */
    s32         type;               /* +0x004 "TypeID": EMITTER_* */
    char        attachTo[0x104];    /* +0x008 "AttachToSoultree" ("NONE": one alone) */
    char        childObject[0x104]; /* +0x10c "ChildObject" ("NONE") */
    char        emitterFile[0x104]; /* +0x210 "EmitterFilename" */
    u8          pad314[0xc];
    Vec4        offset;             /* +0x320 "Position" alone, else "OffsetFromSoultree" */
    s32         instanceCount;      /* +0x330 "NumberOfInstances" (1) */
    s32         startOn;            /* +0x334 "StartOn" (1) */
    void      **vptr;               /* +0x338 slot 0: Read */
    u8          pad33c[4];
} ParticleEmitterTempData;

/* SceneParticleEmitter (vtable 0x458fd0 at +0x14, 0x18 B): a group of
   instances of one emitter */
typedef struct SceneParticleEmitter {
    GameObject **emitters;          /* +0x00 [count] the kind's emitters */
    ParticleEmitterTempData *data;  /* +0x04 until it is made */
    s32         type;               /* +0x08 EMITTER_* */
    s32         count;              /* +0x0c */
    s32         started;            /* +0x10 "StartOn" */
    void      **vptr;               /* +0x14 SCENEEMIT_SLOT_* */
} SceneParticleEmitter;

#define SCENEEMIT_SLOT_READ     0x08    /* 0 (ParameterBlock *) */
#define SCENEEMIT_SLOT_CREATE   0x0c    /* 1 (BasicScene *) */
#define SCENEEMIT_SLOT_ATTACH   0x10    /* 2 (BasicScene *, GameObject *emitter,
                                           SoultreeNode *node) */

/* ParticleEmitters (vtable 0x458f50 : GameObject, ToyList, 0x38 B):
   SceneParticleEmitter *items */
#define EMITTERS_SLOT_LOAD      0x74    /* 27 (ParameterBlock *): bool */
#define EMITTERS_SLOT_CREATE    0x78    /* 28 (BasicScene *) */
#define EMITTERS_SLOT_FIND      0x7c    /* 29 (const char *name) */

ParticleEmitterTempData *ParticleEmitterTempData_ctor(ParticleEmitterTempData *self); /* 0x00240dd0 */
int   ParticleEmitterTempData_Read(ParticleEmitterTempData *self, ParameterBlock *pb); /* 0x00240eb0 */
SceneParticleEmitter *SceneParticleEmitter_ctor(SceneParticleEmitter *self);    /* 0x00241000 */
SceneParticleEmitter *SceneParticleEmitter_dtor(SceneParticleEmitter *self, short flag); /* 0x00241020 */
void  SceneParticleEmitter_Read(SceneParticleEmitter *self, ParameterBlock *pb); /* 0x002410b0 */
int   SceneParticleEmitter_Create(SceneParticleEmitter *self, BasicScene *scene); /* 0x00241120 */
int   SceneParticleEmitter_Attach(SceneParticleEmitter *self, BasicScene *scene, GameObject *e,
                                  SoultreeNode *node);                          /* 0x00242120 */
ToyList *ParticleEmitters_dtor(ToyList *self, short flag);                      /* 0x002426e0 */
int   ParticleEmitters_Load(ToyList *self, ParameterBlock *pb);                 /* 0x002427b0 */
int   ParticleEmitters_Tick(ToyList *self, float dt);                           /* 0x00242940 */
int   ParticleEmitters_Create(ToyList *self, BasicScene *scene);                /* 0x00242950 */
GameObject *ParticleEmitters_Find(ToyList *self, const char *name);             /* 0x002429d0 */

/* ---- the camera facing objects (section "CameraFacingObjects") ---- */

/* a camera facing object (0x170 B) */
typedef struct CameraFacingObject {
    char        name[0x104];        /* +0x000 "ObjectName": a model */
    s32         instanceCount;      /* +0x104 "NumberOfInstances" (1; 0: its own model made) */
    u8          pad108[4];
    float       minDistance;        /* +0x10c "MinDistance": hidden nearer */
    float       maxDistance;        /* +0x110 "MaxDistance": hidden farther */
    float       fadeDistance;       /* +0x114 "FadeDistance" */
    u8          pad118[8];
    Vec4        lockedAxis;         /* +0x120 "LockedAxis" (none: turns freely) */
    Vec4        pos;                /* +0x130 "Position" (its own model's) */
    Vec4        look;               /* +0x140 "Look" */
    Vec4        up;                 /* +0x150 "Up" */
    SoultreeNode **instances;       /* +0x160 [instanceCount] */
    u8          pad164[0xc];
} CameraFacingObject;

/* CameraFacingObjects (vtable 0x458ed0 : GameObject, ToyList, 0x38 B):
   CameraFacingObject *items; slot 14 turns them */
ToyList *CameraFacingObjects_dtor(ToyList *self, short flag);                   /* 0x00242ad0 */
int   CameraFacingObjects_Load(ToyList *self, ParameterBlock *pb);              /* 0x00242bb0 */
void  CameraFacingObjects_Create(ToyList *self, BasicScene *scene);             /* 0x00242ff0 */
int   CameraFacingObjects_PrepareGeom(ToyList *self);                           /* 0x00243450 */

/* ---- the segmented cords (section "SegmentedCords") ---- */

/* SegmentedCordTempData (vtable 0x458ec0 at +0x330, 0x340 B) */
typedef struct SegmentedCordTempData {
    s32         segmentCount;       /* +0x000 "NumberOfSegments" */
    s32         instanceCount;      /* +0x004 "NumberOfInstances" (1) */
    float       separation;         /* +0x008 "SeparationDistance" */
    char        attachTo[0x104];    /* +0x00c "AttachToSoultree" ("NONE") */
    char        childObject[0x104]; /* +0x110 "ChildObject" ("NONE") */
    char        segmentFile[0x104]; /* +0x214 "SegmentFilename" */
    char       *endSegmentFile;     /* +0x318 "EndSegmentFilename" (NULL for "NONE") */
    u8          pad31c[4];
    Vec4        offset;             /* +0x320 "OffsetFromSoultree" */
    void      **vptr;               /* +0x330 slot 0: Read */
    u8          pad334[0xc];
} SegmentedCordTempData;

struct SegmentedCord;

/* SceneSegmentedCord (vtable 0x458eb0 at +0xc, 0x10 B): cords of one
   kind */
typedef struct SceneSegmentedCord {
    struct SegmentedCord **cords;   /* +0x0 [count] */
    SegmentedCordTempData *data;    /* +0x4 until they are made */
    s32         count;              /* +0x8 */
    void      **vptr;               /* +0xc slot 0: Read, 1: Create */
} SceneSegmentedCord;

/* SegmentedCords (vtable 0x458e30 : GameObject, ToyList, 0x38 B):
   SceneSegmentedCord *items; slots 27 Load, 28 Create */

SegmentedCordTempData *SegmentedCordTempData_ctor(SegmentedCordTempData *self); /* 0x00243c80 */
int   SegmentedCordTempData_Read(SegmentedCordTempData *self, ParameterBlock *pb); /* 0x00243d60 */
SceneSegmentedCord *SceneSegmentedCord_ctor(SceneSegmentedCord *self);          /* 0x00243eb0 */
SceneSegmentedCord *SceneSegmentedCord_dtor(SceneSegmentedCord *self, short flag); /* 0x00243ed0 */
void  SceneSegmentedCord_Read(SceneSegmentedCord *self, ParameterBlock *pb);    /* 0x00243f60 */
int   SceneSegmentedCord_Create(SceneSegmentedCord *self, BasicScene *scene);   /* 0x00243fd0 */
ToyList *SegmentedCords_dtor(ToyList *self, short flag);                        /* 0x00244520 */
int   SegmentedCords_Load(ToyList *self, ParameterBlock *pb);                   /* 0x002445f0 */
int   SegmentedCords_Tick(ToyList *self, float dt);                             /* 0x00244780 */
int   SegmentedCords_Create(ToyList *self, BasicScene *scene);                  /* 0x00244790 */

#endif /* CURATED_TOY_H */
