/* scene.h - the level (TU Scene.cpp, 0x1fb830-0x20824f), for the curated
 * TUs: BasicScene (vtable 0x456e10 : GameObject) reads a level's .scn
 * (sections SceneInfo, Environment, InstanceMasters, StaticModelParams,
 * PhysicsObjects, ...) and builds it zone by zone: the static models and
 * physics objects (StaticModels, per zone), the collision objects
 * (CollisionObjects), the lights, the fog, the sounds, the portals and
 * terrain zones, the sky and the player's start. The *TempData classes
 * hold a section's values until the object is made.
 *
 * Reconstructed in parts; the struct's unnamed fields are named as the
 * functions that use them are curated.
 */
#ifndef CURATED_SCENE_H
#define CURATED_SCENE_H

#include "curated/game_object.h"
#include "curated/collision_object.h"   /* Vec4, CollisionObject */
#include "curated/parameter_block.h"
#include "curated/renderable_object.h"  /* RenderableObject */
#include "curated/sound_emitters.h"     /* SoundEmitterParams */
#include "curated/trigger_object.h"     /* TriggerObject */
#include "curated/psx_sprite.h"         /* SpriteTweak */

struct PhysicsObject;
struct Terrain;
struct Water;
struct ZoneInfo;
struct BasicScene;
struct PSXSoundGroup;
struct CamFilter;
struct SearchNode;
struct SearchList;
struct Fog;
struct SkyCube;
struct PSXWater;
struct PSXWaterDisplacement;
struct EcoSystem;
struct ProjectedShadow;
struct TerrainShadow;
struct Particles;

/* an object's values from its section (StaticModelTempData, vtable 0x4569b0
   at +0x14c; 0x150 B): its name (the file's, up to its '.', 50 at most)
   and placement */
typedef struct StaticModelTempData {
    char        name[0x110];        /* +0x000 */
    Vec4        pos;                /* +0x110 "Position" */
    Vec4        look;               /* +0x120 "LookVector" (z) */
    Vec4        up;                 /* +0x130 "UpVector" (y) */
    s32         useLighting;        /* +0x140 "UseLighting" (1) */
    s32         useDynamicLighting; /* +0x144 "UseDynamicLighting" (0) */
    s32         shadowReceiver;     /* +0x148 (1) */
    void      **vptr;               /* +0x14c TEMPDATA_SLOT_* */
} StaticModelTempData;

/* StandardStaticTempData (vtable 0x4569a0, 0x260 B): a standard model */
typedef struct StandardStaticTempData {
    StaticModelTempData base;       /* +0x000 */
    char        file[0x110];        /* +0x150 "<name>.slt" ("none") */
} StandardStaticTempData;

/* PhysicsObjectTempData (vtable 0x456990, 0x290 B): a physics object's */
typedef struct PhysicsObjectTempData {
    StaticModelTempData base;       /* +0x000 */
    char        file[0x104];        /* +0x150 "SLT" ("none") */
    float       weight;             /* +0x254 "Weight" (0) */
    float       inertiaScale;       /* +0x258 "InertiaScale" (1) */
    float       restitution;        /* +0x25c "Restitution" */
    float       friction;           /* +0x260 "Friction" */
    float       drag;               /* +0x264 "Drag" (not used) */
    float       angularRateDrag;    /* +0x268 "AngularRateDrag" (not used) */
    float       angularImpulseScale; /* +0x26c "AngularImpulseScale" */
    float       frictionTorqueScale; /* +0x270 "FrictionTorqueScale" (1) */
    float       unpenetrationScale; /* +0x274 "UnpenetrationScale" (0.5) */
    float       unrotationScale;    /* +0x278 "UnrotationScale" (0) */
    u8          pad27c[4];
    Vec4        cg;                 /* +0x280 "CG": the centre of mass (0, 0, 0, 1) */
} PhysicsObjectTempData;

/* CollisionObjectTempData (vtable 0x456980, 0x160 B): a collision mesh */
typedef struct CollisionObjectTempData {
    StaticModelTempData base;       /* +0x000 its name "COL" (else "SLT") */
    s32         material;           /* +0x150 (0) the object's field_84 */
    s32         soundMaterial;      /* +0x154 (0) the .aud's collision material (from 1):
                                       its field_85 when above 0 */
    u8          field_158;          /* +0x158 (0) */
    u8          pad159[7];
} CollisionObjectTempData;

/* InstanceMasterTempData (vtable 0x4569c0 at +0x104, 0x108 B) */
typedef struct InstanceMasterTempData {
    char        model[0x104];       /* +0x000 "Model" ("") */
    void      **vptr;               /* +0x104 */
} InstanceMasterTempData;

/* the TempData vtables' slots (byte offsets) */
#define TEMPDATA_SLOT_READ      0x08    /* 0 (ParameterBlock *): the shared values; 1 */
#define TEMPDATA_SLOT_READ_KIND 0x0c    /* 1 (ParameterBlock *): the kind's own (Physics...,
                                           CollisionObjectTempData) */

/* the static models' kinds (StaticModelsCreation, "StaticType") */
#define STATIC_STANDARD         1       /* "Standard" (also anything unknown) */
#define STATIC_PHYSICS_OBJECT   2       /* "PhysicsObject" */

/* BasicStaticModel (vtable 0x456960 at +4, 8 B) */
typedef struct BasicStaticModel {
    s32         type;               /* +0x0 STATIC_* */
    void      **vptr;               /* +0x4 STATICMODEL_SLOT_* */
} BasicStaticModel;

#define STATICMODEL_SLOT_DTOR   0x08    /* 0 */
#define STATICMODEL_SLOT_READ   0x0c    /* 1 (ParameterBlock *) */
#define STATICMODEL_SLOT_CREATE 0x10    /* 2 (BasicScene *): 0 when there is none */
#define STATICMODEL_SLOT_3      0x14    /* 3 (nothing) */

/* StandardStaticModel (vtable 0x456940, 0x10 B) */
typedef struct StandardStaticModel {
    BasicStaticModel base;          /* +0x0 */
    RenderableObject *model;        /* +0x8 a PSXRenderableObject */
    StandardStaticTempData *data;   /* +0xc until it is made */
} StandardStaticModel;

/* PhysicsObjectStaticModel (vtable 0x456910, 0x10 B) */
typedef struct PhysicsObjectStaticModel {
    BasicStaticModel base;          /* +0x0 */
    struct PhysicsObject *object;   /* +0x8 */
    PhysicsObjectTempData *data;    /* +0xc until it is made */
} PhysicsObjectStaticModel;

/* BasicCollisionObject (vtable 0x456930 at +0xc, 0x10 B) */
typedef struct BasicCollisionObject {
    s32         type;               /* +0x0 STATIC_* (2: none) */
    CollisionObject *object;        /* +0x4 */
    CollisionObjectTempData *data;  /* +0x8 until it is made */
    void      **vptr;               /* +0xc COLLOBJ_SLOT_* */
} BasicCollisionObject;

#define COLLOBJ_SLOT_READ       0x08    /* 0 (ParameterBlock *) */
#define COLLOBJ_SLOT_CREATE     0x0c    /* 1 (BasicScene *) */

/* a factory of a zone's static models or collision objects
   (StaticModelsCreation vtable 0x456880, CollisionObjectsCreation 0x4567f0;
   4 B) */
typedef struct SceneCreation {
    void      **vptr;               /* +0x0 CREATION_SLOT_* */
} SceneCreation;

#define CREATION_SLOT_MAKE      0x08    /* 0 (s32 *type, void **out) */
#define CREATION_SLOT_TYPE_OF   0x0c    /* 1 (const char *name): STATIC_* */

/* StaticModels, CollisionObjects (vtables 0x456890, 0x456800 :
   GameObject, 0x38 B): a zone's objects, its children */
typedef struct SceneObjectList {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 */
    void      **items;              /* +0x34 BasicStaticModel / BasicCollisionObject */
} SceneObjectList;

#define OBJLIST_SLOT_LOAD       0x74    /* 27 */
#define OBJLIST_SLOT_CREATE     0x78    /* 28 (CollisionObjects') */

/* the physics objects of each zone (0x10 B) */
typedef struct ZonePhysics {
    s32         zoneCount;          /* +0x0 */
    s32        *capacity;           /* +0x4 per zone */
    s32        *used;               /* +0x8 */
    struct PhysicsObject ***objects; /* +0xc per zone, [capacity] */
} ZonePhysics;


/* ---- the level's layout (SceneInfo, Environment, zones, portals, lights) ---- */

/* FogInfo (vtable 0x456d00 at +0x18, 0x1c B; section "Fog", a zone's own) */
typedef struct FogInfo {
    float       color[4];           /* +0x00 "ColorRGB" / "FogColorRGB" (0-255) */
    float       visibility;         /* +0x10 "Visibility" (1) */
    float       haziness;           /* +0x14 "Haziness" (0.5) */
    void      **vptr;               /* +0x18 slot 0: Read */
} FogInfo;

/* PlayerStart (vtable 0x456e00 at +0x20; section "SceneInfo") */
typedef struct PlayerStart {
    Vec4        pos;                /* +0x00 "DefaultStartPosition" */
    Vec4        dir;                /* +0x10 "DefaultStartDirection" (z) */
    void      **vptr;               /* +0x20 slot 0: Read */
    u8          pad24[0xc];
} PlayerStart;

/* the search kinds of a zone's spaces */
#define SEARCH_NONE             0
#define SEARCH_LIST             1       /* "List" */
#define SEARCH_QUADTREE         2       /* "QuadTree" */

/* ZoneInfo (vtable 0x456df0 at +0x15c, 0x160 B; section "Zone<n>", for a
   single zone also "StaticModels") */
typedef struct ZoneInfo {
    s32         index;              /* +0x000 from 0 */
    char        name[0x104];        /* +0x004 its section */
    s32         modelCount;         /* +0x108 "NumberOfStaticModels" */
    s32         objectCount;        /* +0x10c "NumberOfCollisionObjects" (the models': -1) */
    s32         visDynamic;         /* +0x110 SEARCH_* ("SearchType", "VisibilitySearchType",
                                       "DynamicVisibilitySearchType") */
    s32         collDynamic;        /* +0x114 ("CollisionSearchType", "Dynamic...") */
    s32         visStatic;          /* +0x118 ("StaticVisibilitySearchType") */
    s32         collStatic;         /* +0x11c ("StaticCollisionSearchType") */
    s32        *exclusions;         /* +0x120 "ExclusionList": zones, from 0 */
    s32         exclusionCount;     /* +0x124 */
    s32         reverb;             /* +0x128 "ZoneReverb" */
    FogInfo     fog;                /* +0x12c "FogColorRGB", "FogVisibility", "FogHaziness"
                                       (the scene's by default) */
    u8          flags;              /* +0x148 ZONEF_* */
    u8          pad149[3];
    float       xMin;               /* +0x14c "Xmin" */
    float       xMax;               /* +0x150 "Xmax" */
    float       zMin;               /* +0x154 "Zmin" */
    float       zMax;               /* +0x158 "Zmax" */
    void      **vptr;               /* +0x15c slot 0: Read */
} ZoneInfo;

/* ZoneInfo.flags */
#define ZONEF_OBJECT_NAMES      0x01    /* its collision objects have their own count (and
                                           sections "...Object%d") */
#define ZONEF_ENV_VISIBLE       0x02    /* "EnvironmentNodeVisible" (1) */
#define ZONEF_PLAIN_NAMES       0x04    /* the single zone "StaticModels": its sections have
                                           no zone name first */

/* PortalInfo (vtable 0x456de0 at +0x48, 0x50 B; section "Portal<n>") */
typedef struct PortalInfo {
    Vec4        vertex[4];          /* +0x00 "Vertex1" .. "Vertex4" */
    s32         connect1;           /* +0x40 "Connect1": a zone */
    s32         connect2;           /* +0x44 "Connect2" */
    void      **vptr;               /* +0x48 slot 0: Read */
    u8          pad4c[4];
} PortalInfo;

/* TerrainZoneInfo (vtable 0x456dd0 at +0x1c, 0x20 B; section
   "TerrainZone<n>"): a surface's handling */
typedef struct TerrainZoneInfo {
    float       friction;           /* +0x00 "SurfaceFriction" (1) */
    float       drag;               /* +0x04 "SurfaceDrag" (0) */
    float       traction;           /* +0x08 "SurfaceTraction" (1) */
    float       powerslide;         /* +0x0c "PowerslideFrictionScale" (1) */
    float       braking;            /* +0x10 "SurfaceBraking" (1) */
    s32         generateDust;       /* +0x14 "GenerateDust" (1) */
    s32         generateDirt;       /* +0x18 "GenerateDirt" (1) */
    void      **vptr;               /* +0x1c slot 0: Read (all found) */
} TerrainZoneInfo;

/* TerrainZone (vtable 0x456dc0 at +0x144, 0x148 B): up to 10 */
typedef struct TerrainZone {
    s32         count;              /* +0x000 */
    TerrainZoneInfo zones[10];      /* +0x004 */
    void      **vptr;               /* +0x144 slot 0: Read */
} TerrainZone;

/* EnvironmentInfo (vtable 0x456db0 at +0x550, 0x554 B; section
   "Environment"): the sky, terrain, ecosystem and water files */
typedef struct EnvironmentInfo {
    s32         skyCount;           /* +0x000 "NumberOfSkyCubes" (1; 0 for "none") */
    char      **cubeFiles;          /* +0x004 "CubeFile<n>" ("CubeFile") */
    s32        *cubeForZone;        /* +0x008 "CubeFileForZone<n>", from 0 */
    char        terrainFile[0x104]; /* +0x00c "TerrainFile" */
    char        waterFile[0x104];   /* +0x110 "WaterFile" */
    char        field_214[0x104];   /* +0x214 */
    char        ecoFile[0x104];     /* +0x318 "tracks\<EcosystemFile>.est" */
    char        particleTexture[0x104]; /* +0x41c "ParticleTextureMapName" */
    float       terrainWidth;       /* +0x520 "TerrainWidth" */
    float       terrainBreadth;     /* +0x524 "TerrainBreadth" */
    float       widthScale;         /* +0x528 "TerrainWidthScale" */
    float       breadthScale;       /* +0x52c "TerrainBreadthScale" */
    float       borderWidth;        /* +0x530 "TerrainBorderWidth" */
    float       xMin;               /* +0x534 "Xmin" (-border) */
    float       xMax;               /* +0x538 "Xmax" (border + width x scale x 256) */
    float       zMin;               /* +0x53c "Zmin" */
    float       zMax;               /* +0x540 "Zmax" */
    float       minDivisionSize;    /* +0x544 "MinDivisionSize" (96) */
    float       ecoDistance2D;      /* +0x548 "EcoDistance2D" (180) */
    float       ecoDistance3D;      /* +0x54c "EcoDistance3D" (120) */
    void      **vptr;               /* +0x550 slot 0: Read */
} EnvironmentInfo;

/* LightTempData (vtable 0x456da0 at +0xf4, 0xf8 B; section "Light<n>") */
typedef struct LightTempData {
    s32         type;               /* +0x00 LIGHT_TYPE_* ("Type": "Ambient", "Directional",
                                       "ObjectPoint", "Spotlight") */
    float       color[4];           /* +0x04 "ColorRGB" */
    Vec4       *pos;                /* +0x14 "Position" */
    Vec4       *dir;                /* +0x18 "LookVector" (or towards "TargetPosition") */
    Vec4       *atten;              /* +0x1c "Attenuation" (0.03, 0.002, 0.001) */
    s32         zone;               /* +0x20 "InitialZone", from 0 */
    float       range;              /* +0x24 "Range" */
    u8          flags;              /* +0x28 LIGHTF_* */
    u8          pad29[3];
    float       innerCone;          /* +0x2c "InnerConeAngle" (30) */
    float       outerCone;          /* +0x30 "OuterConeAngle" (45) */
    u8          lensLayers[5];      /* +0x34 "LensFlareLayersVisible" ("T,T,T,T,T") */
    u8          pad39[3];
    float       lensColor[4];       /* +0x3c "LensFlareColorRGB" */
    float       lensBrightness;     /* +0x4c "LensFlareBrightness" (1) */
    char        lensTexture[0x40];  /* +0x50 "LensFlareTextureMapName" */
    float       flareColor[4];      /* +0x90 "LightFlareColorRGB" */
    float       flareSize;          /* +0xa0 "LightFlareSize" (1) */
    char        flareTexture[0x40]; /* +0xa4 "LightFlareTextureMapName" (without its extension) */
    s32         flareTurning;       /* +0xe4 "LightFlareTurning" (1) */
    u32         flashPattern;       /* +0xe8 "FlashPattern": a bit per digit, last lowest */
    float       flashPeriod;        /* +0xec "FlashPeriod" (1) */
    float       flashFilter;        /* +0xf0 "FlashFilter" (1) */
    void      **vptr;               /* +0xf4 slot 0: Read */
} LightTempData;

/* LightTempData.flags */
#define LIGHTF_AT_INFINITY      0x01    /* "PlaceLightAtInfinity" (1) */
#define LIGHTF_SHADOWS          0x02    /* "CastsShadows" (1) */
#define LIGHTF_EMITS            0x04    /* "EmitsLight" (1) */
#define LIGHTF_LENS_FLARE       0x08    /* "HasLensFlare" */
#define LIGHTF_LIGHT_FLARE      0x10    /* "HasLightFlare" */
#define LIGHTF_FLASHER          0x20    /* "HasFlasher" */
#define LIGHTF_DEBUG_SPHERE     0x40    /* "ShowDebugSphere" */

struct LightEmitter;

/* Light (vtable 0x456d90 at +8, 0xc B) */
typedef struct Light {
    struct LightEmitter *emitter;   /* +0x0 */
    LightTempData *data;            /* +0x4 until it is made */
    void      **vptr;               /* +0x8 slot 0: Read, 1: Create */
} Light;

/* Lights (vtable 0x456d10 : GameObject, 0x48 B; section "Lights") */
typedef struct Lights {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 "NumberOfLights" */
    s32         zoneCount;          /* +0x34 */
    Light      *lights;             /* +0x38 new[count] */
    float     (*zoneColors)[4];     /* +0x3c "DirectionalLightColorForZone<n>" (-256: none) */
    s32        *zoneApply;          /* +0x40 "ApplyDirectionalLightForZone<n>" (1) */
    u8          pad44[4];
} Lights;

void  Scene_Unhandled(void);                                                    /* 0x001fb930 */
/* The callers' view of Scene_ParseColor. The function itself returns a
   SceneColor (four floats) by value: MWCC passes the result's address in a0,
   so `c = Scene_ParseColor(s)` into a local is this call. Scene.cpp defines
   the by-value overload; this one's symbol is its alias for the link
   (config/symbol_aliases.csv). */
void  Scene_ParseColor(float out[4], char *s);                                  /* 0x001fb940 */
PlayerStart *PlayerStart_ctor(PlayerStart *self);                               /* 0x00201d30 */
int   PlayerStart_Read(PlayerStart *self, ParameterBlock *pb);                  /* 0x00201d70 */
ZoneInfo *ZoneInfo_ctor(ZoneInfo *self);                                        /* 0x00201e00 */
ZoneInfo *ZoneInfo_dtor(ZoneInfo *self, short flag);                            /* 0x00201ef0 */
int   ZoneInfo_Read(ZoneInfo *self, struct BasicScene *scene, ParameterBlock *pb, s32 n); /* 0x00201f60 */
s32   ZoneInfo_SearchType(ZoneInfo *self, const char *name);                    /* 0x002025a0 */
PortalInfo *PortalInfo_ctor(PortalInfo *self);                                  /* 0x00202600 */
int   PortalInfo_Read(PortalInfo *self, ParameterBlock *pb, s32 n);             /* 0x00202670 */
TerrainZoneInfo *TerrainZoneInfo_ctor(TerrainZoneInfo *self);                   /* 0x00202770 */
int   TerrainZoneInfo_Read(TerrainZoneInfo *self, ParameterBlock *pb);          /* 0x002027b0 */
TerrainZone *TerrainZone_ctor(TerrainZone *self);                               /* 0x002028f0 */
int   TerrainZone_Read(TerrainZone *self, ParameterBlock *pb);                  /* 0x00202950 */
EnvironmentInfo *EnvironmentInfo_ctor(EnvironmentInfo *self);                   /* 0x00202a20 */
EnvironmentInfo *EnvironmentInfo_dtor(EnvironmentInfo *self, short flag);       /* 0x00202b00 */
int   EnvironmentInfo_Read(EnvironmentInfo *self, ParameterBlock *pb, s32 zones); /* 0x00202bd0 */
LightTempData *LightTempData_ctor(LightTempData *self);                         /* 0x00203100 */
LightTempData *LightTempData_dtor(LightTempData *self, short flag);             /* 0x00203270 */
int   LightTempData_Read(LightTempData *self, ParameterBlock *pb, s32 i);       /* 0x00203310 */
s32   LightTempData_TypeOf(LightTempData *self, const char *name);              /* 0x00203ac0 */
Light *Light_ctor(Light *self);                                                 /* 0x00203b60 */
Light *Light_dtor(Light *self, short flag);                                     /* 0x00203b80 */
void  Light_Read(Light *self, ParameterBlock *pb, s32 i);                       /* 0x00203bf0 */
int   Light_Create(Light *self, s32 id, struct BasicScene *scene);              /* 0x00203c70 */
Lights *Lights_ctor(Lights *self, int active);                                  /* 0x00203f00 */
Lights *Lights_dtor(Lights *self, short flag);                                  /* 0x00203f50 */
void  Lights_SetZones(Lights *self, s32 zones);                                 /* 0x00204000 */
int   Lights_Load(Lights *self, ParameterBlock *pb);                            /* 0x00204070 */
FogInfo *FogInfo_ctor(FogInfo *self);                                           /* 0x00204260 */
int   FogInfo_Equal(const FogInfo *a, const FogInfo *b);                        /* 0x002042b0 */
int   FogInfo_Read(FogInfo *self, ParameterBlock *pb);                          /* 0x00204390 */

/* ---- the sounds (section "Sounds" of the .aud) ---- */

/* a sound's values (BasicSoundTempData, vtable 0x456cf0 at +0x178; 0x180 B) */
typedef struct BasicSoundTempData {
    char        file[0x110];        /* +0x000 "SoundResourceFile" ("none") */
    Vec4        pos;                /* +0x110 "Position" */
    float       maxDistance;        /* +0x120 "MaxDistance" */
    float       minDistance;        /* +0x124 "MinDistance" */
    s32         looping;            /* +0x128 "Looping" */
    s32         oneShot;            /* +0x12c "OneShot" */
    s32         resetWhenInaudible; /* +0x130 "ResetWhenInaudible" */
    s32         force2D;            /* +0x134 "Force2D" */
    s32         stereo;             /* +0x138 "Stereo" (not used) */
    float       oneShotDistance;    /* +0x13c "OneShotDistance" (20) */
    float       triggerPercent;     /* +0x140 "RandomTriggerPercent" (100) */
    u8          pad144[4];
    SoundEmitterParams params;      /* +0x148 its distances */
    s32         priority;           /* +0x170 "Priority" (10): the emitter's id */
    s32         isStream;           /* +0x174 "IsStream" */
    void      **vptr;               /* +0x178 slot 0: Read (0 without a file) */
    u8          pad17c[4];
} BasicSoundTempData;

/* DriveOnSoundTempData (vtable 0x456ce0, 0x1a0 B): a surface's loop */
typedef struct DriveOnSoundTempData {
    BasicSoundTempData base;        /* +0x000 */
    s32         sampleSpeed;        /* +0x180 "MaterialSampleSpeed" */
    s32         minVolume;          /* +0x184 "MaterialMinVolume" */
    s32         minSpeed;           /* +0x188 "MaterialMinSpeed" */
    s32         maxSpeed;           /* +0x18c "MaterialMaxSpeed" */
    s32         resonantSpeed;      /* +0x190 "MaterialResonantFreqSpeed" */
    float       freqSlope;          /* +0x194 "MaterialFreqSlope" */
    u8          pad198[8];
} DriveOnSoundTempData;

/* ContinuousSoundTempData (vtable 0x456cd0, 0x390 B): a looping sound on
   a model's node, maybe keyed to a toy's animation */
typedef struct ContinuousSoundTempData {
    BasicSoundTempData base;        /* +0x000 */
    char        attachTo[0x104];    /* +0x180 "AttachToObject" ("body") */
    char        configFile[0x104];  /* +0x284 "SoundConfigFile" (""): keyed to an animation */
    s32         startDisabled;      /* +0x388 "StartDisabled" */
    u8          pad38c[4];
} ContinuousSoundTempData;

/* SoultreeSoundTempData (vtable 0x456cc0, 0x290 B) */
typedef struct SoultreeSoundTempData {
    BasicSoundTempData base;        /* +0x000 */
    char        attachTo[0x110];    /* +0x180 "AttachToObject" ("body") */
} SoultreeSoundTempData;

/* AmbientSoundTempData (vtable 0x456cb0, 0x190 B) */
typedef struct AmbientSoundTempData {
    BasicSoundTempData base;        /* +0x000 */
    float       cycleTime;          /* +0x180 "CycleTime" */
    u8          pad184[0xc];
} AmbientSoundTempData;

struct SoundEmitter;
struct AmbientEmitter;
struct PSXSound;

/* the sounds (BasicSound vtable 0x456ca0 at +0) */
typedef struct BasicSound {
    void      **vptr;               /* +0x0 SOUND_OBJ_SLOT_* */
} BasicSound;

#define SOUND_OBJ_SLOT_READ     0x08    /* 0 (ParameterBlock *): bool */
#define SOUND_OBJ_SLOT_CREATE   0x0c    /* 1 */
#define SOUND_OBJ_SLOT_CREATE2  0x10    /* 2 */

/* SoultreeSound (vtable 0x456c90, 0xc B): on a model's node */
typedef struct SoultreeSound {
    BasicSound  base;               /* +0x0 */
    struct SoundEmitter *emitter;   /* +0x4 */
    SoultreeSoundTempData *data;    /* +0x8 until it is made */
} SoultreeSound;

/* ContinuousAnimObjectSound (vtable 0x456c60, 0x10 B) */
typedef struct ContinuousAnimObjectSound {
    BasicSound  base;               /* +0x0 */
    struct SoundEmitter *emitter;   /* +0x4 a SoultreeSoundEmitter */
    struct SoundEmitter *animEmitter; /* +0x8 a KeyFramedAnimSoundEmitter */
    ContinuousSoundTempData *data;  /* +0xc until it is made */
} ContinuousAnimObjectSound;

/* AmbientSound (vtable 0x456c50, 0xc B) */
typedef struct AmbientSound {
    BasicSound  base;               /* +0x0 */
    struct AmbientEmitter *emitter; /* +0x4 */
    AmbientSoundTempData *data;     /* +0x8 until it is made */
} AmbientSound;

/* TriggeredAnimObjectSound (vtable 0x456c78 at +0x110, 0x114 B): a sound
   an animation plays at a time */
typedef struct TriggeredAnimObjectSound {
    char        name[0x104];        /* +0x000 "Sound%d" ("None") */
    float       timeStart;          /* +0x104 "Sound%dTimeStart" */
    s32         played;             /* +0x108 played this time through (a reset re-arms) */
    struct PSXSound *voice;         /* +0x10c */
    void      **vptr;               /* +0x110 slot 0: Play */
} TriggeredAnimObjectSound;

/* AmbientSounds, ContinuousAnimObjectSounds, SoultreeSounds,
   CollisionSounds (vtables 0x456bd0, 0x456b50, 0x456ad0, 0x456a50 :
   GameObject; 0x38 B, SoultreeSounds 0x3c): new[]'d sounds or values */
typedef struct SoundList {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 */
    void       *items;              /* +0x34 an array of count */
    s32         field_38;           /* +0x38 (SoultreeSounds: 0) */
} SoundList;

/* DriveOnSounds (vtable 0x4569d0 : GameObject, 0x40 B) */
typedef struct DriveOnSounds {
    GameObject  base;               /* +0x00 */
    s32         materialCount;      /* +0x30 "NumMaterialDriveOnSounds" */
    DriveOnSoundTempData *materials; /* +0x34 */
    s32         terrainCount;       /* +0x38 "NumTerrainDriveOnSounds" */
    DriveOnSoundTempData *terrains; /* +0x3c */
} DriveOnSounds;

#define SOUNDLIST_SLOT_LOAD     0x74    /* 27 (ParameterBlock *) */
#define SOUNDLIST_SLOT_CREATE   0x78    /* 28 */
#define SOUNDLIST_SLOT_FREE     0x7c    /* 29 the values (Collision/DriveOn) */

BasicSoundTempData *BasicSoundTempData_ctor(BasicSoundTempData *self);          /* 0x00204460 */
int   BasicSoundTempData_Read(BasicSoundTempData *self, ParameterBlock *pb);    /* 0x00204530 */
DriveOnSoundTempData *DriveOnSoundTempData_ctor(DriveOnSoundTempData *self);    /* 0x002046d0 */
int   DriveOnSoundTempData_Read(DriveOnSoundTempData *self, ParameterBlock *pb); /* 0x00204720 */
ContinuousSoundTempData *ContinuousSoundTempData_ctor(ContinuousSoundTempData *self); /* 0x002047f0 */
int   ContinuousSoundTempData_Read(ContinuousSoundTempData *self, ParameterBlock *pb); /* 0x00204870 */
SoultreeSoundTempData *SoultreeSoundTempData_ctor(SoultreeSoundTempData *self); /* 0x00204910 */
int   SoultreeSoundTempData_Read(SoultreeSoundTempData *self, ParameterBlock *pb); /* 0x00204990 */
AmbientSoundTempData *AmbientSoundTempData_ctor(AmbientSoundTempData *self);    /* 0x002049f0 */
int   AmbientSoundTempData_Read(AmbientSoundTempData *self, ParameterBlock *pb); /* 0x00204a30 */
BasicSound *BasicSound_ctor(BasicSound *self);                                  /* 0x00204a90 */
SoultreeSound *SoultreeSound_ctor(SoultreeSound *self);                         /* 0x00204ab0 */
int   SoultreeSound_Read(SoultreeSound *self, ParameterBlock *pb);              /* 0x00204af0 */
int   SoultreeSound_Create(SoultreeSound *self, SoultreeNode *model, void *group); /* 0x00204b80 */
TriggeredAnimObjectSound *TriggeredAnimObjectSound_ctor(TriggeredAnimObjectSound *self); /* 0x00204c50 */
int   TriggeredAnimObjectSound_Load(TriggeredAnimObjectSound *self, void *group); /* 0x00204c80 */
int   TriggeredAnimObjectSound_Play(TriggeredAnimObjectSound *self);            /* 0x00204cd0 */
int   TriggeredAnimObjectSound_Read(TriggeredAnimObjectSound *self, ParameterBlock *pb,
                                    s32 i);                                     /* 0x00204d30 */
ContinuousAnimObjectSound *ContinuousAnimObjectSound_ctor(ContinuousAnimObjectSound *self); /* 0x00204dd0 */
int   ContinuousAnimObjectSound_Read(ContinuousAnimObjectSound *self, ParameterBlock *pb); /* 0x00204e10 */
int   ContinuousAnimObjectSound_CreateAnimated(ContinuousAnimObjectSound *self, struct BasicScene *scene,
                                               SoultreeNode *model, const char *toy,
                                               void *group);                    /* 0x00204ea0 */
int   ContinuousAnimObjectSound_Create(ContinuousAnimObjectSound *self, SoultreeNode *model,
                                       void *group);                            /* 0x00205070 */
AmbientSound *AmbientSound_ctor(AmbientSound *self);                            /* 0x00205160 */
int   AmbientSound_Read(AmbientSound *self, ParameterBlock *pb);                /* 0x002051a0 */
int   AmbientSound_Create(AmbientSound *self, void *group);                     /* 0x00205230 */
SoundList *AmbientSounds_ctor(SoundList *self, int active);                     /* 0x00205310 */
SoundList *AmbientSounds_dtor(SoundList *self, short flag);                     /* 0x00205350 */
int   AmbientSounds_Load(SoundList *self, ParameterBlock *pb);                  /* 0x002053d0 */
int   AmbientSounds_Create(SoundList *self, void *group);                       /* 0x002054f0 */
SoundList *ContinuousAnimObjectSounds_ctor(SoundList *self, int active);        /* 0x00205580 */
SoundList *ContinuousAnimObjectSounds_dtor(SoundList *self, short flag);        /* 0x002055c0 */
int   ContinuousAnimObjectSounds_Load(SoundList *self, ParameterBlock *pb);     /* 0x00205640 */
int   ContinuousAnimObjectSounds_Create(SoundList *self, struct BasicScene *scene, SoultreeNode *model,
                                        const char *toy, void *group);          /* 0x00205760 */
SoundList *SoultreeSounds_ctor(SoundList *self, int active);                    /* 0x00205860 */
SoundList *SoultreeSounds_dtor(SoundList *self, short flag);                    /* 0x002058a0 */
int   SoultreeSounds_Load(SoundList *self, ParameterBlock *pb);                 /* 0x00205920 */
int   SoultreeSounds_Create(SoundList *self, void *group);                      /* 0x00205a40 */
SoundList *CollisionSounds_ctor(SoundList *self, int active);                   /* 0x00205ae0 */
SoundList *CollisionSounds_dtor(SoundList *self, short flag);                   /* 0x00205b20 */
int   CollisionSounds_Load(SoundList *self, ParameterBlock *pb);                /* 0x00205ba0 */
int   CollisionSounds_Create(SoundList *self, void *unused, struct MaterialSoundEmitter *emitter); /* 0x00205cc0 */
void  CollisionSounds_Free(SoundList *self);                                    /* 0x00205d90 */
DriveOnSounds *DriveOnSounds_ctor(DriveOnSounds *self, int active);             /* 0x00205dd0 */
DriveOnSounds *DriveOnSounds_dtor(DriveOnSounds *self, short flag);             /* 0x00205e20 */
int   DriveOnSounds_Load(DriveOnSounds *self, ParameterBlock *pb);              /* 0x00205ec0 */
int   DriveOnSounds_Create(DriveOnSounds *self, void *unused, struct MaterialSoundEmitter *emitter); /* 0x002060c0 */
void  DriveOnSounds_Free(DriveOnSounds *self);                                  /* 0x00206340 */

/* ---- the toys (TU Toy.cpp, not yet curated) and the classes the scene
   drives ---- */

/* the toys' lists (vtables : GameObject, 0x38 B): DynamicModels 0x459170
   (the toys), Triggers 0x459000, ParticleEmitters 0x458f50,
   CameraFacingObjects 0x458ed0, SegmentedCords 0x458e30 */
typedef struct ToyList {
    GameObject  base;               /* +0x00 */
    s32         count;              /* +0x30 */
    void      **items;              /* +0x34 */
} ToyList;

#define TOYLIST_SLOT_LOAD       0x74    /* 27 (ParameterBlock *); Triggers': (BasicScene *,
                                           ParameterBlock *, SceneCreation *, s32) */
#define TOYLIST_SLOT_CREATE     0x78    /* 28 (BasicScene *); Triggers': (ParameterBlock *) */
#define TOYLIST_SLOT_CREATE2    0x7c    /* 29 DynamicModels' (BasicScene *) */
#define TOYLIST_SLOT_RESTART    0x80    /* 30 Triggers' (BasicScene *) */

ToyList *DynamicModels_ctor(ToyList *self, int active);                         /* 0x0023d8d0 */
ToyList *Triggers_ctor(ToyList *self, int active);                              /* 0x00240410 */
ToyList *ParticleEmitters_ctor(ToyList *self, int active);                      /* 0x002426a0 */
ToyList *CameraFacingObjects_ctor(ToyList *self, int active);                   /* 0x00242a90 */
ToyList *SegmentedCords_ctor(ToyList *self, int active);                        /* 0x002444e0 */

/* AnimationManager (vtable 0x4572d0 : GameObject, 0x40 B; the TU after
   QuadzillaScene.cpp, not yet curated): plays the toys' animations */
typedef struct AnimationManager {
    GameObject  base;               /* +0x00 */
    float       dt;                 /* +0x30 the frame's step: speed x dt */
    float       speed;              /* +0x34 (1) */
    ToyList    *models;             /* +0x38 the scene's DynamicModels */
    u8          pad3c[4];
} AnimationManager;

AnimationManager *AnimationManager_ctor(AnimationManager *self, int active);    /* 0x0020cb40 */
AnimationManager *AnimationManager_SetModels(AnimationManager *self, ToyList *models); /* 0x0020cb90 */
void  AnimationManager_Stop(AnimationManager *self, s32 toy, s32 anim);         /* 0x0020d390 */
void  AnimationManager_Reset(AnimationManager *self);                           /* 0x0020d670 */
struct KeyFramedModel;
struct ProceduralModel;
struct BasicDynamicModel;
void  AnimationManager_UpdateKeyFramed(AnimationManager *self, struct KeyFramedModel *m,
                                       s32 roll);                               /* 0x0020cba0 */
void  AnimationManager_UpdateProcedural(AnimationManager *self, struct ProceduralModel *m); /* 0x0020d090 */
int   AnimationManager_Tick(AnimationManager *self, float dt);                  /* 0x0020d0b0 */
void  AnimationManager_Play(AnimationManager *self, struct KeyFramedModel *m, s32 seq,
                            s32 now);                                           /* 0x0020d260 */
void  AnimationManager_ChangeSequence(AnimationManager *self, s32 toy, const char *name,
                                      s32 now);                                 /* 0x0020d400 */
void  AnimationManager_StopCurrent(AnimationManager *self, s32 toy);            /* 0x0020d580 */
void  AnimationManager_RestartAll(AnimationManager *self, float t);             /* 0x0020d5f0 */
int   AnimationManager_ResetToy(AnimationManager *self, float t, s32 toy, s32 restart,
                                s32 full);                                      /* 0x0020d6e0 */
int   AnimationManager_ResetModel(AnimationManager *self, float t, struct BasicDynamicModel *toy,
                                  s32 restart, s32 full);                       /* 0x0020d720 */
AnimationManager *AnimationManager_dtor(AnimationManager *self, short flag);    /* 0x0020d970 */
extern AnimationManager *g_animationManager;    /* 0x004a74d0 */

/* a shadow receiver on objects (TU ObjectShadow.cpp; curated/object_shadow.h,
   0x378 B) */
typedef struct ObjectShadow ObjectShadow;

ObjectShadow *ObjectShadow_ctor(ObjectShadow *self, int active);                /* 0x00253d00 */
ObjectShadow *ObjectShadow_Init(ObjectShadow *self, struct ProjectedShadow *caster,
                                const char *name);                              /* 0x00253e30 */

/* ---- the sun's glare (TU sunflare.cpp) ---- */

/* RetrieveTweak (vtable 0x4573d0 : PSXRenderQueueTweak, 0x10 B): loads
   the tables' pending entries when the queue reaches it */
typedef struct RetrieveTweak {
    PSXRenderQueueTweak base;       /* +0x0 */
    s32         field_c;            /* +0xc (0) */
} RetrieveTweak;

/* SunFlare (vtable 0x457350 : GameObject, 0xa0 B) */
typedef struct SunFlare {
    GameObject  base;               /* +0x00 */
    s32         zones;              /* +0x30 */
    float       minScale;           /* +0x34 */
    float       scale;              /* +0x38 4 */
    float       intensity;          /* +0x3c 1 at the screen's centre, 0 behind */
    s32         depth;              /* +0x40 the sun's projected z */
    Vec4       *minColors;          /* +0x44 [zones] the saturation's */
    Vec4       *maxColors;          /* +0x48 [zones] */
    u8          pad4c[4];
    Vec4        dir;                /* +0x50 toward the sun, unit */
    struct VideoFXManager *fx;      /* +0x60 the event's fades (SetFX) */
    SpriteTweak *sprite;            /* +0x64 */
    RetrieveTweak retrieve;         /* +0x68 */
    u8         *buffer;             /* +0x78 0x400 B, 64-aligned */
    s32         field_7c;           /* +0x7c */
    s32         field_80;           /* +0x80 (-1) */
    s32         field_84;           /* +0x84 (-1) */
    s32         field_88;           /* +0x88 (-1) */
    s32         field_8c;           /* +0x8c (-1) */
    float       screenX;            /* +0x90 where the sun projects */
    float       screenY;            /* +0x94 */
    u8          flags;              /* +0x98 SUNF_* */
    u8          alpha;              /* +0x99 (0x80) */
    u8          pad9a[6];
} SunFlare;

#define SUNF_VISIBLE            0x01    /* the sun is not clipped */
#define SUNF_SATURATION         0x02    /* the zones' saturation colours are set */
#define SUNF_NO_SUBMIT          0x04    /* drawn by its owner */

RetrieveTweak *RetrieveTweak_ctor(RetrieveTweak *self);                         /* 0x0020d9d0 */
SunFlare *SunFlare_ctor(SunFlare *self, int active);                            /* 0x0020da10 */
RetrieveTweak *RetrieveTweak_dtor(RetrieveTweak *self, short flag);             /* 0x0020db20 */
SunFlare *SunFlare_dtor(SunFlare *self, short flag);                            /* 0x0020db80 */
SunFlare *SunFlare_Init(SunFlare *self, const char *texture, const char *material, const Vec4 *dir,
                        float minScale, float maxScale, s32 width, s32 height, s32 zones,
                        const float color[4], s32 flag);                        /* 0x0020dcd0 */
void  SunFlare_UpdateDepth(SunFlare *self);                                     /* 0x0020e010 */
void  SunFlare_SetSaturation(SunFlare *self, const float minColor[4], const float maxColor[4],
                             s32 zone);                                         /* 0x0020e290 */
void  SunFlare_SetFX(SunFlare *self, struct VideoFXManager *fx);                /* 0x0020e350 */
float SunFlare_ScreenDistance(struct SunFlare *self, float x, float y);         /* 0x0020e360 */
int   SunFlare_PrepareGeom(SunFlare *self);                                     /* 0x0020e3a0 */
int   SunFlare_Render3D(SunFlare *self);                                        /* 0x0020e610 */
void  SunFlare_Deactivate(SunFlare *self);                                      /* 0x0020e770 */
int   RetrieveTweak_Run(RetrieveTweak *self);                                   /* 0x0020e780 */

/* BasicScene (vtable 0x456e10 : GameObject, 0x500 B; g_scene) */
typedef struct BasicScene {
    GameObject  base;               /* +0x000 */
    s32         field_30;           /* +0x030 (1) */
    ParameterBlock *scn;            /* +0x034 the .scn (or toy file) while loading */
    ParameterBlock *sounds;         /* +0x038 the .aud while loading */
    char        dir[0x104];         /* +0x03c "tracks\<path>" */
    char        name[0x104];        /* +0x140 the .scn's name */
    char        sceneName[0x104];   /* +0x244 "SceneName" */
    PlayerStart *start;             /* +0x348 */
    s32         zoneCount;          /* +0x34c "NumZones" (1) */
    struct ZoneInfo *zones;         /* +0x350 new[zoneCount] (0x160 B each) */
    s32         zone;               /* +0x354 the zone being built / current */
    s32         portalCount;        /* +0x358 "NumPortals" */
    s32         useEnvironmentNode; /* +0x35c "UseEnvironmentNode" */
    float       flashTime;          /* +0x360 the ambient colour flash's */
    float       flashIdleTime;      /* +0x364 "AmbientColorFlashIdleTime" */
    float       flashMinIdleTime;   /* +0x368 "AmbientColorFlashMinIdleTime" */
    float       flashIdle;          /* +0x36c */
    float       flashDuration;      /* +0x370 "AmbientColorFlashDuration" */
    float       flashMinDuration;   /* +0x374 "AmbientColorFlashMinDuration" */
    float       flashLength;        /* +0x378 */
    u8          pad37c[4];
    Vec4        flashColor;         /* +0x380 "AmbientColorFlashColorRGB" / 2, alpha 64 */
    u8          flags390;           /* +0x390 bit 0: the ambient colour flashes */
    u8          pad391[0xf];
    PortalInfo *portals;            /* +0x3a0 new[portalCount] */
    EnvironmentInfo *environment;   /* +0x3a4 */
    Lights     *lights;             /* +0x3a8 */
    FogInfo    *fog;                /* +0x3ac */
    TerrainZone *terrainZones;      /* +0x3b0 */
    SoundList  *ambientSounds;      /* +0x3b4 */
    SoundList  *soultreeSounds;     /* +0x3b8 */
    SoundList  *collisionSounds;    /* +0x3bc */
    DriveOnSounds *driveOnSounds;   /* +0x3c0 */
    SceneObjectList **zoneModels;   /* +0x3c4 StaticModels per zone (NULL: none built) */
    ToyList    *dynamicModels;      /* +0x3c8 DynamicModels: the toys */
    SceneObjectList **zoneColliders; /* +0x3cc CollisionObjects per zone */
    ToyList    *triggers;           /* +0x3d0 Triggers */
    ZonePhysics *physics;           /* +0x3d4 */
    ToyList    *cameraFacing;       /* +0x3d8 CameraFacingObjects */
    ToyList    *particleEmitters;   /* +0x3dc ParticleEmitters (in groups) */
    ToyList    *cords;              /* +0x3e0 SegmentedCords */
    s32         particleEmitterBase; /* +0x3e4 the groups before the toy file's */
    InstanceMasterTempData *instanceMasters; /* +0x3e8 new[instanceMasterCount] */
    s32         instanceMasterCount; /* +0x3ec "NumberOfInstanceMasters" */
    s32         cameraCount;        /* +0x3f0 "CSCameras"' "NumberOfCameras" */
    s32        *cameraZones;        /* +0x3f4 each camera's "InitialZone" */
    struct Fog *distanceFog;        /* +0x3f8 from the fog's values (slot 69) */
    struct SkyCube **skyCubes;      /* +0x3fc [environment->skyCount] (NULL for "none") */
    struct Terrain *terrain;        /* +0x400 */
    struct PSXWater *water;         /* +0x404 */
    struct PSXWaterDisplacement *waterDisplacement; /* +0x408 */
    struct EcoSystem *ecoSystem;    /* +0x40c */
    struct ProjectedShadow *shadowCasters[12]; /* +0x410 [shadowCount] */
    ObjectShadow *shadowReceivers[12]; /* +0x440 */
    struct TerrainShadow *terrainShadows[12]; /* +0x470 with a terrain */
    AnimationManager *animations;   /* +0x4a0 the toys' (when there are toys) */
    struct Particles *particles;    /* +0x4a4 the environment's */
    SunFlare  **sunFlares;          /* +0x4a8 [sunFlareCount] */
    s32         sunFlareCount;      /* +0x4ac "NumberOfSunFlares" */
    s32         shadowCount;        /* +0x4b0 */
    s32         physicsObjectCount; /* +0x4b4 "NumberOfPhysicsObjects" */
    PhysicsObjectTempData **physicsObjects; /* +0x4b8 [physicsObjectCount] */
    GameObject *physicsRoot;        /* +0x4bc the physics objects' parent */
    RenderableObject *skyMounts;    /* +0x4c0 the static model "skymnts..." */
    GameObject *spaces;             /* +0x4c4 the search nodes' and portals' parent */
    struct SearchNode **visSpaces;  /* +0x4c8 per zone: the models' search node */
    struct SearchNode **collSpaces; /* +0x4cc per zone: the collision objects' */
    struct SearchList **visStaticLists; /* +0x4d0 per zone (NULL: none or a quad tree) */
    struct SearchList **collStaticLists; /* +0x4d4 */
    struct SearchList **visDynamicLists; /* +0x4d8 */
    struct SearchList **collDynamicLists; /* +0x4dc */
    struct PSXSoundGroup *soundGroup; /* +0x4e0 the scene's sounds (a child) */
    struct CamFilter *fogFilters[5]; /* +0x4e4 when the zones' fogs differ */
    u8          flags4f8;           /* +0x4f8 bit 0: the zones' fogs differ; bit 1: the sky
                                       cubes are made */
    u8          pad4f9[7];
} BasicScene;

/* BasicScene's vtable slots past GameObject's (byte offsets) */
#define SCENE_SLOT_RESTART      0x74    /* 27 */
#define SCENE_SLOT_CLEAR        0x78    /* 28 */
#define SCENE_SLOT_OPEN         0x7c    /* 29 (const char *path): the .scn */
#define SCENE_SLOT_LOAD_INFO    0x80    /* 30 */
#define SCENE_SLOT_LOAD_MASTERS 0x84    /* 31 */
#define SCENE_SLOT_LOAD_MODELS  0x88    /* 32 */
#define SCENE_SLOT_LOAD_COLLIDERS 0x8c  /* 33 */
#define SCENE_SLOT_LOAD_TERRAIN_ZONES 0x90 /* 34 */
#define SCENE_SLOT_LOAD_DYNAMIC_MODELS 0x94 /* 35 */
#define SCENE_SLOT_CREATE_PHYSICS_MODELS 0x98 /* 36 */
#define SCENE_SLOT_CLOSE        0x9c    /* 37 */
#define SCENE_SLOT_OPEN_TOY     0xa0    /* 38 (const char *name) */
#define SCENE_SLOT_LOAD_TOY     0xa4    /* 39 */
#define SCENE_SLOT_LOAD_TRIGGERS 0xa8   /* 40 */
#define SCENE_SLOT_LOAD_PHYSICS_OBJECTS 0xac /* 41 */
#define SCENE_SLOT_LOAD_MODEL_PARAMS 0xb0 /* 42 */
#define SCENE_SLOT_READ_TRIGGERS 0xb4   /* 43 */
#define SCENE_SLOT_LOAD_CAMERAS 0xb8    /* 44 */
#define SCENE_SLOT_TERRAIN_COLLISION 0xbc /* 45 */
#define SCENE_SLOT_LOAD_SUN_FLARES 0xc0 /* 46 (s32 flag) */
#define SCENE_SLOT_LOAD_EMITTERS 0xc4   /* 47 */
#define SCENE_SLOT_LOAD_CORDS   0xc8    /* 48 */
#define SCENE_SLOT_LOAD_CAMERA_FACING 0xcc /* 49 */
#define SCENE_SLOT_LOAD_EXTRA   0xd0    /* 50 */
#define SCENE_SLOT_CREATE_TRIGGERS 0xd4 /* 51 */
#define SCENE_SLOT_BIND_TRIGGERS 0xd8   /* 52 */
#define SCENE_SLOT_IGNORE_PLAYER 0xdc   /* 53 (BasicTrigger *): the player never sets it
                                           off */
#define SCENE_SLOT_IGNORE_AI    0xe0    /* 54 (BasicTrigger *) */
#define SCENE_SLOT_PAIR_TRIGGER 0xe4    /* 55 (TriggerObject **) */
#define SCENE_SLOT_CLOSE_TOY    0xe8    /* 56 */
#define SCENE_SLOT_OPEN_SOUNDS  0xec    /* 57 (const char *name) */
#define SCENE_SLOT_LOAD_SOUNDS  0xf0    /* 58 */
#define SCENE_SLOT_LOAD_SOUND_LISTS 0xf4 /* 59 */
#define SCENE_SLOT_SOUND_MATERIALS 0xf8 /* 60 */
#define SCENE_SLOT_TOY_MATERIALS 0xfc   /* 61 */
#define SCENE_SLOT_CLOSE_SOUNDS 0x100   /* 62 */
#define SCENE_SLOT_LOAD_START   0x104   /* 63 */
#define SCENE_SLOT_CREATE_SPACES 0x108  /* 64 */
#define SCENE_SLOT_ENVIRONMENT_NODE 0x10c /* 65 */
#define SCENE_SLOT_STATIC_SPACES 0x110  /* 66 (s32 zone) */
#define SCENE_SLOT_DYNAMIC_SPACES 0x114 /* 67 (s32 zone) */
#define SCENE_SLOT_CREATE_LIGHTS 0x118  /* 68 */
#define SCENE_SLOT_CREATE_FOG   0x11c   /* 69 (float far, float near) */
#define SCENE_SLOT_CREATE_PARTICLES 0x120 /* 70 (capacity, useVu, vuSlots, vuBatch,
                                           vuCapacity) */
#define SCENE_SLOT_CREATE_INSTANCE_MASTERS 0x124 /* 71 */
#define SCENE_SLOT_CREATE_ZONE_MODELS 0x128 /* 72 */
#define SCENE_SLOT_CREATE_ANIMATIONS 0x12c /* 73 */
#define SCENE_SLOT_CREATE_EMITTERS 0x130 /* 74 */
#define SCENE_SLOT_CREATE_CORDS 0x134   /* 75 */
#define SCENE_SLOT_CREATE_COLLIDERS 0x138 /* 76 */
#define SCENE_SLOT_CREATE_TERRAIN 0x13c /* 77 */
#define SCENE_SLOT_CREATE_WATER 0x140   /* 78 (s32 quality, s32 layers) */
#define SCENE_SLOT_CREATE_WATER_DISPLACEMENT 0x144 /* 79 (s32, s32 count) */
#define SCENE_SLOT_CREATE_ECO_SYSTEM 0x148 /* 80 */
#define SCENE_SLOT_CREATE_SKY_CUBES 0x14c /* 81 (s32 useVu) */
#define SCENE_SLOT_CREATE_SHADOWS 0x150 /* 82 (s32 count) */
#define SCENE_SLOT_CREATE_CAMERA_FACING 0x154 /* 83 */
#define SCENE_SLOT_LINK_TRIGGERS 0x158  /* 84 */
#define SCENE_SLOT_CREATE_PHYSICS_OBJECTS 0x15c /* 85 */
#define SCENE_SLOT_PLACE_PHYSICS_OBJECTS 0x160 /* 86 */
#define SCENE_SLOT_CREATE_AMBIENT_SOUNDS 0x164 /* 87 */
#define SCENE_SLOT_CREATE_SOULTREE_SOUNDS 0x168 /* 88 */
#define SCENE_SLOT_CREATE_COLLISION_SOUNDS 0x16c /* 89 (MaterialSoundEmitter *) */
#define SCENE_SLOT_FREE_COLLISION_SOUNDS 0x170 /* 90 */
#define SCENE_SLOT_CREATE_DRIVE_ON_SOUNDS 0x174 /* 91 (MaterialSoundEmitter *) */
#define SCENE_SLOT_FREE_DRIVE_ON_SOUNDS 0x178 /* 92 */
#define SCENE_SLOT_GLOBAL_SOUNDS 0x17c  /* 93 the sound directory the global one */
#define SCENE_SLOT_TRACK_SOUNDS 0x180   /* 94 the track's */
#define SCENE_SLOT_REAPPLY_MATERIALS 0x184 /* 95 */
#define SCENE_SLOT_FIND_MODEL   0x188   /* 96 (const char *name) */
#define SCENE_SLOT_FIND_TOY_MODEL 0x18c /* 97 (const char *name) */

/* Lights' slots */
#define LIGHTS_SLOT_SET_ZONES   0x74    /* 27 (s32 zones) */
#define LIGHTS_SLOT_LOAD        0x78    /* 28 (ParameterBlock *) */

void  Scene_PlayTriggerSound(CollisionObject *other, TriggerObject *trigger, void *data,
                             int entering);                                     /* 0x001fb830 */
void  Scene_DisableTriggerEmitter(CollisionObject *other, TriggerObject *trigger, void *data,
                                  int entering);                                /* 0x001fb8e0 */
BasicScene *BasicScene_ctor(BasicScene *self, int active);                      /* 0x001fbb50 */
BasicScene *BasicScene_dtor(BasicScene *self, short flag);                      /* 0x001fbdb0 */
void  BasicScene_ReapplyMaterials(BasicScene *self);                            /* 0x001fc220 */
void  BasicScene_Restart(BasicScene *self);                                     /* 0x001fc2f0 */
void  BasicScene_Clear(BasicScene *self);                                       /* 0x001fc550 */
BasicScene *BasicScene_Self(BasicScene *self);                                  /* 0x001fc670 */
int   BasicScene_Open(BasicScene *self, const char *path);                      /* 0x001fc680 */
int   BasicScene_LoadInfo(BasicScene *self);                                    /* 0x001fc850 */
void  BasicScene_LoadInstanceMasters(BasicScene *self);                         /* 0x001fced0 */
void  BasicScene_LoadZoneModels(BasicScene *self);                              /* 0x001fd000 */
void  BasicScene_LoadZoneColliders(BasicScene *self);                           /* 0x001fd150 */
void  BasicScene_LoadTerrainZones(BasicScene *self);                            /* 0x001fd2a0 */
void  BasicScene_LoadDynamicModels(BasicScene *self);                           /* 0x001fd320 */
void  BasicScene_LoadSoundLists(BasicScene *self);                              /* 0x001fd3b0 */
void  BasicScene_LoadSoundMaterials(BasicScene *self);                          /* 0x001fd550 */
void  BasicScene_LoadToyMaterials(BasicScene *self);                            /* 0x001fd7a0 */
void  BasicScene_LoadTriggers(BasicScene *self);                                /* 0x001fda90 */
void  BasicScene_LoadPhysicsObjects(BasicScene *self);                          /* 0x001fdb30 */
void  BasicScene_LoadStaticModelParams(BasicScene *self);                       /* 0x001fdc90 */
void  BasicScene_ReadTriggers(BasicScene *self);                                /* 0x001fdec0 */
void  BasicScene_Close(BasicScene *self);                                       /* 0x001fdf00 */
int   BasicScene_OpenToy(BasicScene *self, const char *name);                   /* 0x001fdf40 */
int   BasicScene_LoadToy(BasicScene *self);                                     /* 0x001fe070 */
void  BasicScene_LoadSunFlares(BasicScene *self, s32 flag);                     /* 0x001fe180 */
void  BasicScene_LoadParticleEmitters(BasicScene *self);                        /* 0x001fe6c0 */
void  BasicScene_LoadCords(BasicScene *self);                                   /* 0x001fe750 */
void  BasicScene_LoadCameraFacing(BasicScene *self);                            /* 0x001fe7e0 */
void  BasicScene_LoadCameras(BasicScene *self);                                 /* 0x001fe840 */
void  BasicScene_LoadTerrainZoneCollision(BasicScene *self);                    /* 0x001fe970 */
void  BasicScene_LoadExtra(BasicScene *self);                                   /* 0x001feb80 */
void  BasicScene_CreateTriggers(BasicScene *self);                              /* 0x001feb90 */
void  BasicScene_BindTriggers(BasicScene *self);                                /* 0x001febc0 */
void  BasicScene_IgnorePlayer(BasicScene *self, struct BasicTrigger *trigger);   /* 0x001fec00 */
void  BasicScene_IgnoreAI(BasicScene *self, struct BasicTrigger *trigger);       /* 0x001fec10 */
void  BasicScene_PairTrigger(BasicScene *self, TriggerObject **trigger);        /* 0x001fec20 */
void  BasicScene_CloseToy(BasicScene *self);                                    /* 0x001fecb0 */
int   BasicScene_OpenSounds(BasicScene *self, const char *name);                /* 0x001fecf0 */
int   BasicScene_LoadSounds(BasicScene *self);                                  /* 0x001fee10 */
void  BasicScene_CloseSounds(BasicScene *self);                                 /* 0x001fee50 */
int   BasicScene_LoadStart(BasicScene *self);                                   /* 0x001fee90 */
int   BasicScene_CreateSpaces(BasicScene *self);                                /* 0x001fef10 */
int   BasicScene_CreateEnvironmentNode(BasicScene *self);                       /* 0x001ff530 */
int   BasicScene_CreateStaticSpaces(BasicScene *self, s32 zone);                /* 0x001ff6a0 */
int   BasicScene_CreateDynamicSpaces(BasicScene *self, s32 zone);               /* 0x001ff980 */
int   BasicScene_CreateLights(BasicScene *self);                                /* 0x001ffc60 */
int   BasicScene_CreateFog(BasicScene *self, float far, float near);            /* 0x001ffda0 */
int   BasicScene_CreateParticles(BasicScene *self, s32 capacity, s32 useVu, s32 vuSlots,
                                 s32 vuBatch, s32 vuCapacity);                  /* 0x001fff10 */
int   BasicScene_CreateInstanceMasters(BasicScene *self);                       /* 0x00200030 */
int   BasicScene_CreateZoneModels(BasicScene *self);                            /* 0x00200110 */
void  BasicScene_CreatePhysicsModels(BasicScene *self);                         /* 0x002001f0 */
int   BasicScene_CreateAnimations(BasicScene *self);                            /* 0x00200290 */
int   BasicScene_CreateParticleEmitters(BasicScene *self);                      /* 0x00200310 */
int   BasicScene_CreateCords(BasicScene *self);                                 /* 0x00200350 */
int   BasicScene_CreateCameraFacing(BasicScene *self);                          /* 0x00200390 */
int   BasicScene_CreateColliders(BasicScene *self);                             /* 0x002003c0 */
int   BasicScene_CreateTerrain(BasicScene *self);                               /* 0x00200450 */
int   BasicScene_CreateWater(BasicScene *self, s32 quality, s32 layers);        /* 0x00200650 */
int   BasicScene_CreateWaterDisplacement(BasicScene *self, s32 arg, s32 count); /* 0x00200800 */
int   BasicScene_CreateEcoSystem(BasicScene *self);                             /* 0x00200900 */
int   BasicScene_CreateSkyCubes(BasicScene *self, s32 useVu);                   /* 0x00200aa0 */
int   BasicScene_CreateShadows(BasicScene *self, s32 count);                    /* 0x00200c30 */
int   BasicScene_LinkTriggers(BasicScene *self);                                /* 0x00200e40 */
int   BasicScene_CreatePhysicsObjects(BasicScene *self);                        /* 0x00200e80 */
int   BasicScene_PlacePhysicsObjects(BasicScene *self);                         /* 0x002011b0 */
int   BasicScene_CreateAmbientSounds(BasicScene *self);                         /* 0x00201280 */
int   BasicScene_CreateSoultreeSounds(BasicScene *self);                        /* 0x002012c0 */
int   BasicScene_CreateCollisionSounds(BasicScene *self, struct MaterialSoundEmitter *emitter); /* 0x00201300 */
void  BasicScene_FreeCollisionSounds(BasicScene *self);                         /* 0x00201340 */
int   BasicScene_CreateDriveOnSounds(BasicScene *self, struct MaterialSoundEmitter *emitter); /* 0x00201370 */
void  BasicScene_FreeDriveOnSounds(BasicScene *self);                           /* 0x002013b0 */
int   BasicScene_Slot93(BasicScene *self);                                      /* 0x002013e0 */
int   BasicScene_Slot94(BasicScene *self);                                      /* 0x002013f0 */
SoultreeNode *BasicScene_FindModel(BasicScene *self, const char *name);         /* 0x00201400 */
SoultreeNode *BasicScene_FindToyModel(BasicScene *self, const char *name);      /* 0x00201500 */
int   BasicScene_Tick(BasicScene *self, float dt);                              /* 0x00201610 */
int   BasicScene_Pause(BasicScene *self, int paused);                           /* 0x00201760 */
int   BasicScene_PrepareGeom(BasicScene *self);                                 /* 0x002017d0 */
void  BasicScene_BlendFog(BasicScene *self, FogInfo *out);                      /* 0x00201b50 */

/* the zones' static models and collision objects */
StaticModelTempData *StaticModelTempData_ctor(StaticModelTempData *self);       /* 0x00206420 */
int   StaticModelTempData_Read(StaticModelTempData *self, ParameterBlock *pb);  /* 0x002064f0 */
StandardStaticTempData *StandardStaticTempData_ctor(StandardStaticTempData *self); /* 0x00206610 */
int   StandardStaticTempData_Read(StandardStaticTempData *self, ParameterBlock *pb); /* 0x00206690 */
PhysicsObjectTempData *PhysicsObjectTempData_ctor(PhysicsObjectTempData *self); /* 0x002066b0 */
PhysicsObjectTempData *PhysicsObjectTempData_dtor(PhysicsObjectTempData *self, short flag); /* 0x00206740 */
int   PhysicsObjectTempData_Read(PhysicsObjectTempData *self, ParameterBlock *pb); /* 0x00206790 */
CollisionObjectTempData *CollisionObjectTempData_ctor(CollisionObjectTempData *self); /* 0x00206900 */
int   CollisionObjectTempData_Read(CollisionObjectTempData *self, ParameterBlock *pb); /* 0x00206940 */
InstanceMasterTempData *InstanceMasterTempData_ctor(InstanceMasterTempData *self); /* 0x002063a0 */
int   InstanceMasterTempData_Read(InstanceMasterTempData *self, ParameterBlock *pb); /* 0x002063e0 */
BasicStaticModel *BasicStaticModel_ctor(BasicStaticModel *self);               /* 0x00206a00 */
BasicStaticModel *BasicStaticModel_dtor(BasicStaticModel *self, short flag);    /* 0x00206a20 */
StandardStaticModel *StandardStaticModel_ctor(StandardStaticModel *self);      /* 0x00206a70 */
StandardStaticModel *StandardStaticModel_dtor(StandardStaticModel *self, short flag); /* 0x00206ab0 */
void  StandardStaticModel_Read(StandardStaticModel *self, ParameterBlock *pb);  /* 0x00206b30 */
int   StandardStaticModel_Create(StandardStaticModel *self, BasicScene *scene); /* 0x00206ba0 */
BasicCollisionObject *BasicCollisionObject_ctor(BasicCollisionObject *self);   /* 0x00206d90 */
BasicCollisionObject *BasicCollisionObject_dtor(BasicCollisionObject *self, short flag); /* 0x00206db0 */
void  BasicCollisionObject_Read(BasicCollisionObject *self, ParameterBlock *pb); /* 0x00206e20 */
int   BasicCollisionObject_Create(BasicCollisionObject *self, BasicScene *scene); /* 0x00206e90 */
PhysicsObjectStaticModel *PhysicsObjectStaticModel_ctor(PhysicsObjectStaticModel *self); /* 0x002070e0 */
PhysicsObjectStaticModel *PhysicsObjectStaticModel_dtor(PhysicsObjectStaticModel *self,
                                                        short flag);            /* 0x00207120 */
void  PhysicsObjectStaticModel_Read(PhysicsObjectStaticModel *self, ParameterBlock *pb); /* 0x002071a0 */
int   PhysicsObjectStaticModel_Create(PhysicsObjectStaticModel *self, BasicScene *scene); /* 0x00207210 */
void  PhysicsObjectStaticModel_Slot3(PhysicsObjectStaticModel *self);           /* 0x00207410 */
SceneObjectList *StaticModels_ctor(SceneObjectList *self, int active);          /* 0x00207420 */
SceneObjectList *StaticModels_dtor(SceneObjectList *self, short flag);          /* 0x00207460 */
int   StaticModels_Load(SceneObjectList *self, ZonePhysics *physics, ParameterBlock *pb,
                        struct ZoneInfo *zone, SceneCreation *creation);        /* 0x00207550 */
int   StaticModels_Create(SceneObjectList *self, BasicScene *scene);            /* 0x00207720 */
void  StaticModelsCreation_Make(SceneCreation *self, s32 *type, BasicStaticModel **out); /* 0x002077a0 */
s32   StaticModelsCreation_TypeOf(SceneCreation *self, const char *name);       /* 0x00207890 */
SceneObjectList *CollisionObjects_ctor(SceneObjectList *self, int active);      /* 0x002078f0 */
SceneObjectList *CollisionObjects_dtor(SceneObjectList *self, short flag);      /* 0x00207930 */
int   CollisionObjects_Load(SceneObjectList *self, ParameterBlock *pb, struct ZoneInfo *zone,
                            SceneCreation *creation);                           /* 0x00207a10 */
int   CollisionObjects_Create(SceneObjectList *self, BasicScene *scene);        /* 0x00207bf0 */
void  CollisionObjectsCreation_Make(SceneCreation *self, s32 *type,
                                    BasicCollisionObject **out);                /* 0x00207c70 */
s32   CollisionObjectsCreation_TypeOf(SceneCreation *self, const char *name);   /* 0x00207ce0 */
ZonePhysics *ZonePhysics_ctor(ZonePhysics *self);                               /* 0x00207d40 */
ZonePhysics *ZonePhysics_dtor(ZonePhysics *self, short flag);                   /* 0x00207d60 */
int   ZonePhysics_Init(ZonePhysics *self, s32 zones);                           /* 0x00207e40 */
int   ZonePhysics_Alloc(ZonePhysics *self, s32 zone, s32 count);                /* 0x00207f20 */
int   ZonePhysics_Add(ZonePhysics *self, s32 zone, struct PhysicsObject *object); /* 0x002080b0 */
void  ZonePhysics_Reset(ZonePhysics *self);                                     /* 0x00208150 */

extern BasicScene *g_scene;                     /* 0x004a7430 */

#endif /* CURATED_SCENE_H */
