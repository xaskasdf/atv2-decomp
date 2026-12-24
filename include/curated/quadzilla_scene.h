/* quadzilla_scene.h - the game's level (TU QuadzillaScene.cpp,
 * 0x208250-0x20c90f), for the curated TUs: QuadzillaScene (vtable
 * 0x457050 : BasicScene) adds the multi-start player start, the mud
 * collision objects, the weather (WeatherInfo, WeatherParticleEmitter,
 * the screen rain), the terrain zones' tracks, the championship points,
 * the crowd's camera flashes and the racers' shadows, and the game's
 * trigger actions (king of the hill, cherry picking, treasure, hockey
 * goals, alpha fades).
 */
#ifndef CURATED_QUADZILLA_SCENE_H
#define CURATED_QUADZILLA_SCENE_H

#include "curated/toy.h"                /* BasicScene, BasicTriggerAction */

struct ScreenRain;
struct ParticleEmitter;
struct Camera;

/* QuadzillaPlayerStart (vtable 0x456fa0 at +0x20, 0x40 B; "SceneInfo"):
   the racers' starts */
typedef struct QuadzillaPlayerStart {
    PlayerStart base;               /* +0x00 the first start */
    Vec4       *positions;          /* +0x30 "Start<n>" */
    Vec4       *directions;         /* +0x34 "Direction<n>" (z) */
    s32         count;              /* +0x38 "NumStartPositions" */
    u8          pad3c[4];
} QuadzillaPlayerStart;

/* a weather emitter's place ("WeatherEmitter<n>", 0x20 B) */
typedef struct WeatherEmitterInfo {
    s32         group;              /* +0x00 "EmitterNumber": a toy file's group, from 1 */
    s32         instance;           /* +0x04 "InstanceNumber", from 1 */
    u8          pad08[8];
    Vec4        offset;             /* +0x10 "OffsetFromCamera" */
} WeatherEmitterInfo;

/* the weather kinds ("WeatherType") */
#define WEATHER_NONE            0
#define WEATHER_RAIN            1       /* "RAIN" */
#define WEATHER_SNOW            2       /* "SNOW" */

/* WeatherInfo (vtable 0x457258 at +0x94, 0xa0 B; section "Weather") */
typedef struct WeatherInfo {
    s32         emitterCount;       /* +0x00 "NumParticleEmitters" */
    WeatherEmitterInfo *emitters;   /* +0x04 [emitterCount] (without rings) */
    float       chance;             /* +0x08 "ChanceOfWeather": 0..1 */
    char        sltName[0x40];      /* +0x0c "SltName": the models hidden without weather
                                       ("screenrain": the screen's drops) */
    s32         maxLensDrops;       /* +0x4c "MaxLensDrops" (20) */
    s32         maxWorldDrops;      /* +0x50 "MaxWorldDrops" (100) */
    u8          pad54[0xc];
    Vec4        color;              /* +0x60 "Color" */
    s32         colorOffsetStart;   /* +0x70 "ColorOffsetStart" */
    s32         colorOffsetEnd;     /* +0x74 "ColorOffsetEnd" */
    s32         type;               /* +0x78 "WeatherType" WEATHER_* */
    s32         useRings;           /* +0x7c "UseRingEmitters": snow in rings around the
                                       camera */
    s32         ringCount;          /* +0x80 "NumberOfRings" (4) */
    float       ringHeight;         /* +0x84 "RingHeight" (60) */
    float       ringRadius;         /* +0x88 "RingInitialRadius" (50) */
    float       ringDelta;          /* +0x8c "RingDeltaRadius" (50) */
    s32         ringDivisions;      /* +0x90 "RingInitialDivisions" (4): doubled per ring */
    void      **vptr;               /* +0x94 slot 0: Read */
    u8          pad98[8];
} WeatherInfo;

/* an emitter kept at an offset from the camera (0x30 B) */
typedef struct WeatherEmitter {
    struct ParticleEmitter *emitter; /* +0x00 */
    u8          pad04[0xc];
    Vec4        offset;             /* +0x10 */
    Vec4        dir;                /* +0x20 the offset's direction: on while ahead */
} WeatherEmitter;

/* WeatherParticleEmitter (vtable 0x4571e0 : GameObject, 0x58 B) */
typedef struct WeatherParticleEmitter {
    GameObject  base;               /* +0x00 */
    ToyList    *groups;             /* +0x30 the scene's particle emitters */
    struct Camera *camera;          /* +0x34 followed (none: still) */
    ContainerList emitters;         /* +0x38 WeatherEmitter * */
    GameObject **ringEmitters;      /* +0x4c the snow rings' emitters */
    s32         ringEmitterCount;   /* +0x50 */
    u8          pad54[4];
} WeatherParticleEmitter;

/* a terrain zone's tire tracks ("TerrainZone<n>", 0xc B) */
typedef struct TerrainZoneTrack {
    float       dirtAnimChangeTime; /* +0x0 "DirtAnimChangeTime" (FLT_MAX) */
    s32         dirtAnimChangeAmount; /* +0x4 "DirtAnimChangeAmount" */
    s32         generateTireTrack;  /* +0x8 "GenerateTireTrack" */
} TerrainZoneTrack;

/* QuadzillaScene (vtable 0x457050 : BasicScene, 0x680 B) */
typedef struct QuadzillaScene {
    BasicScene  base;               /* +0x000 its start a QuadzillaPlayerStart */
    WeatherInfo *weather;           /* +0x500 */
    WeatherParticleEmitter *weatherEmitter; /* +0x504 */
    s32         weatherType;        /* +0x508 WEATHER_* made */
    struct ScreenRain *screenRain;  /* +0x50c */
    float       resetOpacity;       /* +0x510 "ResetOpacity" (0.2) */
    float       ghostOpacity;       /* +0x514 "GhostOpacity" (0.4) */
    TerrainZoneTrack zoneTracks[8]; /* +0x518 */
    s32         champQuadGroup;     /* +0x578 "ChampQuadGroup" (-1) */
    s32         amNormalPoints[5];  /* +0x57c "AmNormalPoints<n>" */
    s32         proNormalPoints[5]; /* +0x590 "ProNormalPoints<n>" */
    s32         amHardPoints[5];    /* +0x5a4 "AmHardPoints<n>" */
    s32         proHardPoints[5];   /* +0x5b8 "ProHardPoints<n>" */
    GameObject *renderRoot;         /* +0x5cc what is drawn (MakeRenderList) */
    char        cursorName[0x40];   /* +0x5d0 the last model a trigger action looked up */
    s32         cursor;             /* +0x610 its index in the first zone's models (-1) */
    u8          pad614[0xc];
    Vec4        shadowLightPos;     /* +0x620 */
    Vec4        shadowLightDir;     /* +0x630 */
    float       shadowDistance;     /* +0x640 shadows farther are off (150; hockey 250) */
    s32         racerShadows;       /* +0x644 the shadows of racers */
    s32         splitScreen;        /* +0x648 more views: each view its racer's shadow */
    s32         field_64c;          /* +0x64c */
    s32         shadowLod;          /* +0x650 (2) */
    s32         field_654;          /* +0x654 (2) */
    s32         crowdPresent;       /* +0x658 "Sounds"' "CrowdPresent" */
    float       burstDuration;      /* +0x65c "CameraFlash": "BurstDuration" (2) */
    float       playerWinBurst;     /* +0x660 "PlayerWinBurstPercent" (0.4) */
    float       playerStuntBurst;   /* +0x664 "PlayerStuntBurstPercent" (0.4) */
    float       aiFinishBurst;      /* +0x668 "AIFinishBurstPercent" (0.3) */
    float       aiStuntWinBurst;    /* +0x66c "AIStuntWinBurstPercent" (0.3) */
    float       constantFlash;      /* +0x670 "ConstantFlashPercent" (0.1) */
    char       *mudTexture;         /* +0x674 "Environment"'s "MudTrackTexture" */
    u8          pad678[8];
} QuadzillaScene;

/* the game's trigger action kinds (QuadzillaTriggerActionCreation) */
#define TRIGACT_EVENT           12      /* "Hilltop", "Treasure", "Goal": the event's */
#define TRIGACT_ALPHA_TEST_DEC  13      /* "AlphaTestDec" */
#define TRIGACT_CHERRY          14      /* "Cherry" */

/* AlphaTestDecTriggerAction (vtable 0x4572b0, 0x118 B): a zone model
   fades out a step each entry */
typedef struct AlphaTestDecTriggerAction {
    BasicTriggerAction base;        /* +0x000 its model "SpecificObject" */
    SoultreeNode *model;            /* +0x10c */
    s32         alpha;              /* +0x110 the alpha test's reference (255) */
    s32         step;               /* +0x114 "AlphaStep" (10) */
} AlphaTestDecTriggerAction;

/* HilltopTriggerAction (vtable 0x4572a0, 0x114 B): a hill of king of
   the hill */
typedef struct HilltopTriggerAction {
    BasicTriggerAction base;        /* +0x000 */
    s32         hill;               /* +0x10c "HillNumber" (1) */
    SoultreeNode *model;            /* +0x110 */
} HilltopTriggerAction;

/* CherryPickTriggerAction, TreasureTriggerAction, HockeyGoalTriggerAction
   (vtables 0x457290, 0x457280, 0x457270; 0x10c B): their events' */

/* QuadzillaCollisionObject (vtable 0x456fb0 : BasicCollisionObject) and
   QuadzillaCollisionObjects (vtable 0x456fc0 : CollisionObjects): the
   track's mud ("<track>MUD...") */

void AlphaTestDec_Run(CollisionObject *other, TriggerObject *trigger,
                      void *data, int entering);                                /* 0x00208250 */
int AlphaTestDec_OnPass(void *arg, struct ShaderAnim *anim);                    /* 0x00208290 */
void QuadzillaTriggerActionCreation_Make(SceneCreation *self, s32 *kind,
                                         BasicTriggerAction **out);             /* 0x002082f0 */
s32 QuadzillaTriggerActionCreation_TypeOf(SceneCreation *self,
                                          const char *name);                    /* 0x002084c0 */
AlphaTestDecTriggerAction *AlphaTestDecTriggerAction_ctor(AlphaTestDecTriggerAction *self);  /* 0x00208590 */
void AlphaTestDecTriggerAction_Read(AlphaTestDecTriggerAction *self,
                                    ParameterBlock *pb, BasicScene *scene);     /* 0x002085e0 */
int AlphaTestDecTriggerAction_Setup(AlphaTestDecTriggerAction *self,
                                    QuadzillaScene *scene, TriggerObject *trigger);/* 0x00208640 */
HilltopTriggerAction *HilltopTriggerAction_ctor(HilltopTriggerAction *self);    /* 0x00208800 */
void HilltopTriggerAction_Read(HilltopTriggerAction *self, ParameterBlock *pb,
                               BasicScene *scene);                              /* 0x00208840 */
int HilltopTriggerAction_Setup(HilltopTriggerAction *self,
                               QuadzillaScene *scene, TriggerObject *trigger);  /* 0x002088a0 */
BasicTriggerAction *CherryPickTriggerAction_ctor(BasicTriggerAction *self);     /* 0x00208a40 */
int CherryPickTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb,
                                 BasicScene *scene);                            /* 0x00208a80 */
int CherryPickTriggerAction_Setup(BasicTriggerAction *self, BasicScene *scene,
                                  TriggerObject *trigger);                      /* 0x00208a90 */
BasicTriggerAction *TreasureTriggerAction_ctor(BasicTriggerAction *self);       /* 0x00208ac0 */
int TreasureTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb,
                               BasicScene *scene);                              /* 0x00208b00 */
int TreasureTriggerAction_Setup(BasicTriggerAction *self, BasicScene *scene,
                                TriggerObject *trigger);                        /* 0x00208b10 */
BasicTriggerAction *HockeyGoalTriggerAction_ctor(BasicTriggerAction *self);     /* 0x00208b40 */
int HockeyGoalTriggerAction_Read(BasicTriggerAction *self, ParameterBlock *pb,
                                 BasicScene *scene);                            /* 0x00208b80 */
int HockeyGoalTriggerAction_Setup(BasicTriggerAction *self, BasicScene *scene,
                                  TriggerObject *trigger);                      /* 0x00208b90 */
WeatherInfo *WeatherInfo_ctor(WeatherInfo *self);                               /* 0x00208bc0 */
WeatherInfo *WeatherInfo_dtor(WeatherInfo *self, short flag);                   /* 0x00208c40 */
int WeatherInfo_Read(WeatherInfo *self, ParameterBlock *pb);                    /* 0x00208cc0 */
ContainerList *ContainerList_Weather_ctor(ContainerList *self);                 /* 0x0020c720 */
int ContainerList_Weather_Init(ContainerList *self, s32 capacity, s32 growBy);  /* 0x0020c750 */
int ContainerList_Weather_Add(ContainerList *self, WeatherEmitter *item);       /* 0x0020c7d0 */
WeatherEmitter *ContainerList_Weather_Get(ContainerList *self, s32 i);          /* 0x0020c850 */
int ContainerList_Weather_Grow(ContainerList *self, s32 n);                     /* 0x0020c870 */
WeatherParticleEmitter *WeatherParticleEmitter_ctor(WeatherParticleEmitter *self, int active);  /* 0x00208fc0 */
WeatherParticleEmitter *WeatherParticleEmitter_dtor(WeatherParticleEmitter *self, short flag);  /* 0x00209040 */
GameObject *WeatherParticleEmitter_SetGroups(WeatherParticleEmitter *self,
                                             ToyList *groups);                  /* 0x00209120 */
void WeatherParticleEmitter_SetCamera(WeatherParticleEmitter *self,
                                      struct Camera *camera);                   /* 0x00209130 */
void WeatherParticleEmitter_AddInstance(WeatherParticleEmitter *self,
                                        s32 group, s32 instance, const Vec4 *offset);/* 0x00209140 */
void WeatherParticleEmitter_Add(WeatherParticleEmitter *self,
                                struct ParticleEmitter *e, const Vec4 *offset); /* 0x00209240 */
int WeatherParticleEmitter_Tick(WeatherParticleEmitter *self, float dt);        /* 0x00209310 */
QuadzillaScene *QuadzillaScene_ctor(QuadzillaScene *self, int active);          /* 0x00209460 */
QuadzillaScene *QuadzillaScene_dtor(QuadzillaScene *self, short flag);          /* 0x00209590 */
void QuadzillaScene_Clear(QuadzillaScene *self);                                /* 0x00209640 */
QuadzillaScene *QuadzillaScene_Self(QuadzillaScene *self);                      /* 0x00209650 */
int QuadzillaScene_LoadInfo(QuadzillaScene *self);                              /* 0x00209680 */
int QuadzillaScene_CreateLights(QuadzillaScene *self);                          /* 0x00209780 */
int QuadzillaScene_CreateParticles(QuadzillaScene *self);                       /* 0x00209790 */
int QuadzillaScene_CreateZoneModels(QuadzillaScene *self);                      /* 0x00209890 */
int QuadzillaScene_CreateAnimations(QuadzillaScene *self);                      /* 0x002098a0 */
int QuadzillaScene_CreateTerrain(QuadzillaScene *self);                         /* 0x002098b0 */
int QuadzillaScene_CreateWater(QuadzillaScene *self, s32 quality, s32 layers);  /* 0x00209b50 */
int QuadzillaScene_CreateWaterDisplacement(QuadzillaScene *self, s32 arg,
                                           s32 count);                          /* 0x00209d10 */
void QuadzillaScene_LoadDynamicModels(QuadzillaScene *self);                    /* 0x00209da0 */
int QuadzillaScene_CreateEcoSystem(QuadzillaScene *self);                       /* 0x00209db0 */
int QuadzillaScene_CreateSkyCubes(QuadzillaScene *self);                        /* 0x00209dc0 */
int QuadzillaScene_CreateWeather(QuadzillaScene *self);                         /* 0x00209dd0 */
int QuadzillaScene_LoadWeather(QuadzillaScene *self);                           /* 0x0020a210 */
int QuadzillaScene_LoadZoneTracks(QuadzillaScene *self);                        /* 0x0020a2a0 */
int QuadzillaScene_LoadCameraFlash(QuadzillaScene *self);                       /* 0x0020a380 */
void QuadzillaScene_SetupForEvent(QuadzillaScene *self);                        /* 0x0020a480 */
int QuadzillaScene_LoadToy(QuadzillaScene *self);                               /* 0x0020a7e0 */
int QuadzillaScene_LoadStart(QuadzillaScene *self);                             /* 0x0020a830 */
int QuadzillaScene_LoadStartPositions(QuadzillaScene *self);                    /* 0x0020a840 */
int QuadzillaScene_LoadChampionship(QuadzillaScene *self);                      /* 0x0020a8d0 */
QuadzillaScene *QuadzillaScene_MakeRenderList(QuadzillaScene *self,
                                              GameObject **extra, s32 count);   /* 0x0020aa10 */
void QuadzillaScene_LoadTriggers(QuadzillaScene *self);                         /* 0x0020ae00 */
int QuadzillaScene_KeyDown(QuadzillaScene *self, s32 a, s32 b);                 /* 0x0020aeb0 */
int QuadzillaScene_IsOffTerrain(QuadzillaScene *self, float margin,
                                const Vec4 *p);                                 /* 0x0020aec0 */
int QuadzillaScene_CrowdCenter(QuadzillaScene *self, Vec4 *center,
                               float *radius);                                  /* 0x0020af90 */
int QuadzillaScene_UseGlobalSounds(QuadzillaScene *self);                       /* 0x0020b260 */
int QuadzillaScene_UseTrackSounds(QuadzillaScene *self);                        /* 0x0020b2a0 */
int QuadzillaScene_CreateColliders(QuadzillaScene *self);                       /* 0x0020b2e0 */
void QuadzillaScene_LoadZoneColliders(QuadzillaScene *self);                    /* 0x0020b370 */
SceneObjectList *QuadzillaCollisionObjects_ctor(SceneObjectList *self,
                                                int active);                    /* 0x0020b4c0 */
int QuadzillaCollisionObjects_Load(SceneObjectList *self, ParameterBlock *pb,
                                   ZoneInfo *zone, SceneCreation *creation);    /* 0x0020b500 */
void QuadzillaCollisionObjectsCreation_Make(SceneCreation *self, s32 *kind,
                                            BasicCollisionObject **out);        /* 0x0020b6e0 */
int QuadzillaCollisionObjects_Create(SceneObjectList *self, BasicScene *scene); /* 0x0020b760 */
int QuadzillaCollisionObject_Create(BasicCollisionObject *self,
                                    BasicScene *scene);                         /* 0x0020b7e0 */
int QuadzillaScene_SetShadowLight(QuadzillaScene *self, float far);             /* 0x0020b8a0 */
int QuadzillaScene_CreateRacerShadows(QuadzillaScene *self, s32 n, s32 lod,
                                      s32 m, s32 lod2);                         /* 0x0020b960 */
int QuadzillaScene_AddEmptyShadows(QuadzillaScene *self, s32 n, s32 a);         /* 0x0020bae0 */
int QuadzillaScene_AddShadow(QuadzillaScene *self, SoultreeNode *target,
                             s32 lod);                                          /* 0x0020bb50 */
int QuadzillaScene_AssignShadow(QuadzillaScene *self, SoultreeNode *target,
                                SoultreeNode *owner, s32 lod);                  /* 0x0020bd20 */
int QuadzillaScene_PrepareGeom(QuadzillaScene *self);                           /* 0x0020be90 */
QuadzillaPlayerStart *QuadzillaPlayerStart_ctor(QuadzillaPlayerStart *self);    /* 0x0020c480 */
QuadzillaPlayerStart *QuadzillaPlayerStart_dtor(QuadzillaPlayerStart *self,
                                                short flag);                    /* 0x0020c4c0 */
int QuadzillaPlayerStart_Read(QuadzillaPlayerStart *self, ParameterBlock *pb);  /* 0x0020c570 */
SceneObjectList *QuadzillaCollisionObjects_dtor(SceneObjectList *self,
                                                short flag);                    /* 0x0020c6c0 */

#endif /* CURATED_QUADZILLA_SCENE_H */
