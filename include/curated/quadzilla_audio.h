/* quadzilla_audio.h - the game's sounds (TU QuadzillaAudio.cpp,
 * 0x2c9b00-0x2ce36f): the sound-name sets the event reads (the riders'
 * voices, each racer's engine, the impacts), the voice helpers the
 * events use, and the game's emitters - the quad's engine
 * (QuadzillaEngineSoundEmitter), the crowd (QuadzillaCrowdReaction-
 * SoundEmitter), the rider's voice and body impacts (QuadzillaRider-,
 * QuadzillaRiderImpactSoundEmitter) and the quad's surfaces, landings,
 * splashes and quad-to-quad impacts (QuadzillaCollisionSoundEmitter).
 */
#ifndef CURATED_QUADZILLA_AUDIO_H
#define CURATED_QUADZILLA_AUDIO_H

#include "curated/sound_emitters.h"     /* SoundEmitter, VehicleEmitter, MaterialSoundEmitter */

struct QuadzillaVehicle;
struct TireModel;

/* ---- the sounds' names (an event's, read from its .aud files) ---- */

/* the riders' voices (0x104 B; ContainerLists of names) */
typedef struct RiderSounds {
    ContainerList femaleBang;       /* +0x00 */
    ContainerList femaleSmallWreck; /* +0x14 */
    ContainerList femaleMedWreck;   /* +0x28 */
    ContainerList femaleHardWreck;  /* +0x3c */
    ContainerList femaleJostle;     /* +0x50 */
    ContainerList femaleFall;       /* +0x64 */
    ContainerList maleBang;         /* +0x78 */
    ContainerList maleSmallWreck;   /* +0x8c */
    ContainerList maleMedWreck;     /* +0xa0 */
    ContainerList maleHardWreck;    /* +0xb4 */
    ContainerList maleJostle;       /* +0xc8 */
    ContainerList maleFall;         /* +0xdc */
    ContainerList bodyImpact;       /* +0xf0 */
} RiderSounds;

/* a racer's engine sounds (0xd0 B) */
typedef struct EngineSoundSet {
    ContainerList idle;             /* +0x00 "Idle-<set>" */
    ContainerList lowAccel;         /* +0x14 */
    ContainerList midAccel;         /* +0x28 */
    ContainerList highAccel;        /* +0x3c */
    ContainerList decel;            /* +0x50 */
    ContainerList power;            /* +0x64 */
    ContainerList sputter;          /* +0x78 */
    ContainerList rev;              /* +0x8c */
    ContainerList reset;            /* +0xa0 */
    float       lowTorqueSpeed;     /* +0xb4 "<set> Params"' (mph; 15) */
    float       midTorqueSpeed;     /* +0xb8 (30) */
    float       airborneTimeToDecel; /* +0xbc (0.5) */
    float       minAttenuationDistance; /* +0xc0 (70) */
    float       maxAttenuationDistance; /* +0xc4 (100) */
    float       dopplerFactor;      /* +0xc8 (1) */
    float       overlapTime;        /* +0xcc (0.15): the next sound starts this early */
} EngineSoundSet;

/* the impacts (0x28 B) */
typedef struct ImpactSounds {
    ContainerList quadToQuad;       /* +0x00 "QuadToQuadImpact" */
    ContainerList wreck;            /* +0x14 "Wreck" */
} ImpactSounds;

/* ---- the emitters ---- */

/* QuadzillaEngineSoundEmitter (vtable 0x45e3f0 : VehicleEmitter, 0x310 B):
   the engine's loops and one-shots, switched by the throttle, the speed
   and the ground (QES_* states) */
typedef struct QuadzillaEngineSoundEmitter {
    VehicleEmitter base;            /* +0x000 */
    u8          pad1f8[8];
    struct QuadzillaVehicle *quad;  /* +0x200 Init's */
    float      *throttle;           /* +0x204 the engine's (0 .. 1) */
    s32        *onGround;           /* +0x208 the quad's */
    s32         state;              /* +0x20c QES_* playing */
    s32         next;               /* +0x210 QES_* to follow it (0, idle, power, sputter) */
    float       letOff;             /* +0x214 0.25 s off the throttle before a decel */
    float       airborneTimeToDecel; /* +0x218 the set's */
    float       airTime;            /* +0x21c left before an airborne decel */
    s32         isPlayer;           /* +0x220 (VEHF_08) the decel waits letOff */
    s32         changed;            /* +0x224 a sound switched this frame */
    s32         wasOnGround;        /* +0x228 (1) */
    s32         throttleOn;         /* +0x22c at the last frame */
    s32         paused;             /* +0x230 */
    float       lowTorqueSpeed;     /* +0x234 ft/s (the set's mph x 1.46666) */
    float       midTorqueSpeed;     /* +0x238 */
    float       overlapTime;        /* +0x23c */
    ContainerList idle;             /* +0x240 PSXSound* (looping) */
    ContainerList lowAccel;         /* +0x254 */
    ContainerList midAccel;         /* +0x268 */
    ContainerList highAccel;        /* +0x27c */
    ContainerList decel;            /* +0x290 */
    ContainerList power;            /* +0x2a4 */
    ContainerList sputter;          /* +0x2b8 */
    ContainerList rev;              /* +0x2cc */
    ContainerList reset;            /* +0x2e0 */
    s32         lastLow;            /* +0x2f4 the last picked of lowAccel (-1) */
    s32         lastMid;            /* +0x2f8 */
    s32         lastHigh;           /* +0x2fc */
    s32         lastPower;          /* +0x300 */
    s32         lastSputter;        /* +0x304 */
    u8          pad308[8];
} QuadzillaEngineSoundEmitter;

#define QES_NONE                0
#define QES_IDLE                1
#define QES_LOW_ACCEL           2
#define QES_MID_ACCEL           3
#define QES_HIGH_ACCEL          4
#define QES_POWER               5
#define QES_SPUTTER             6
#define QES_DECEL               7
#define QES_REV                 8
#define QES_RESET               9

/* QuadzillaCrowdReactionSoundEmitter (vtable 0x45e350 : SoundEmitter,
   0x240 B): the crowd's boos, cheers, gasps, the win's roar and its
   stomping ("Audio\Crowd\crowd.aud": "Am..."/"Pro..." sections) */
typedef struct QuadzillaCrowdReactionSoundEmitter {
    SoundEmitter base;              /* +0x000 */
    s32         lastBoo;            /* +0x1e0 (-1) */
    s32         lastCheer;          /* +0x1e4 (-1) */
    s32         lastOh;             /* +0x1e8 (-1) */
    ContainerList boo;              /* +0x1ec PSXSound* */
    ContainerList cheer;            /* +0x200 */
    ContainerList oh;               /* +0x214 */
    ContainerList win;              /* +0x228 */
    PSXSound   *stomp;              /* +0x23c looping */
} QuadzillaCrowdReactionSoundEmitter;

/* QuadzillaRiderSoundEmitter (vtable 0x45e2b0 : SoundEmitter, 0x270 B):
   the rider's voice (the man's or the woman's set) */
typedef struct QuadzillaRiderSoundEmitter {
    SoundEmitter base;              /* +0x000 */
    s32         lastBang;           /* +0x1e0 (-1) */
    s32         lastJostle;         /* +0x1e4 (-1) */
    s32         lastFall;           /* +0x1e8 (-1) */
    ContainerList bang;             /* +0x1ec PSXSound* */
    ContainerList smallWreck;       /* +0x200 */
    ContainerList medWreck;         /* +0x214 */
    ContainerList hardWreck;        /* +0x228 */
    ContainerList jostle;           /* +0x23c */
    ContainerList fall;             /* +0x250 */
    void       *rider;              /* +0x264 the QuadzillaRider */
    struct QuadzillaVehicle *quad;  /* +0x268 its quad */
    s32         kind;               /* +0x26c QRV_* playing (0 none) */
} QuadzillaRiderSoundEmitter;

#define QRV_BANG                1
#define QRV_JOSTLE              2
#define QRV_WRECK               3       /* small, medium or hard by the speed */
#define QRV_FALL                4

/* QuadzillaRiderImpactSoundEmitter (vtable 0x45e210 : SoundEmitter,
   0x208 B): the rider's body hitting the ground while down */
typedef struct QuadzillaRiderImpactSoundEmitter {
    SoundEmitter base;              /* +0x000 */
    s32         step;               /* +0x1e0 70 / the sounds: the speed per sound */
    s32         playing;            /* +0x1e4 an impact played this fall */
    ContainerList impacts;          /* +0x1e8 PSXSound*, softest first */
    void       *rider;              /* +0x1fc */
    Vec4       *impulse;            /* +0x200 the rider's wrecker's peakImpulse */
    struct QuadzillaVehicle *quad;  /* +0x204 */
} QuadzillaRiderImpactSoundEmitter;

/* QuadzillaCollisionSoundEmitter (vtable 0x45e190 : GameObject, 0x98 B):
   the quad's two sides' surface sounds (drive-on loops and impacts), its
   landings, splashes, quad-to-quad impacts and wreck tumbles */
typedef struct QuadzillaCollisionSoundEmitter {
    GameObject  base;               /* +0x00 */
    MaterialSoundEmitter *left;     /* +0x30 the left tires' */
    MaterialSoundEmitter *right;    /* +0x34 */
    struct QuadzillaVehicle *quad;  /* +0x38 Init's */
    AuralScape *scape;              /* +0x3c */
    void       *group;              /* +0x40 */
    PSXSound   *landing;            /* +0x44 "impact\landing.vag" */
    PSXSound   *splash;             /* +0x48 "impact\h2ohit02.vag" (with water) */
    ContainerList quadToQuad;       /* +0x4c PSXSound* */
    s32         lastQuadToQuad;     /* +0x60 (-1) */
    ContainerList wreck;            /* +0x64 PSXSound*, softest first */
    s32         airborne;           /* +0x78 a landing to play */
    s32         tumbling;           /* +0x7c the wreck's loops on */
    struct TireModel *leftTire;     /* +0x80 the front ones */
    struct TireModel *rightTire;    /* +0x84 */
    s32         wreckStep;          /* +0x88 60 / the wreck sounds: the speed per sound */
    SoundEmitter *impacts;          /* +0x8c the landings', impacts' voice */
    SoundEmitter *splashes;         /* +0x90 */
    u8          pad94[4];
} QuadzillaCollisionSoundEmitter;

/* the helpers */
s32   QuadzillaAudio_PickRandom(s32 count, s32 *last);                          /* 0x002c9b00 */
void  QuadzillaAudio_CreateSounds(ContainerList *names, ContainerList *sounds, void *group,
                                  u32 flags);                                   /* 0x002c9ba0 */
void  QuadzillaAudio_DestroySounds(ContainerList *sounds, struct PSXSoundGroup *group); /* 0x002c9c50 */
int   QuadzillaAudio_LoopSound(void **out, const char *name, s32 flags,
                               struct PSXSoundGroup *group);                    /* 0x002c9cc0 */
void  QuadzillaAudio_FreeNames(ContainerList *names);                           /* 0x002c9dc0 */
RiderSounds *RiderSounds_ctor(RiderSounds *self);                               /* 0x002c9e30 */
RiderSounds *RiderSounds_dtor(RiderSounds *self, short flag);                   /* 0x002c9ff0 */
EngineSoundSet *EngineSoundSet_ctor(EngineSoundSet *self);                      /* 0x002ca1f0 */
EngineSoundSet *EngineSoundSet_dtor(EngineSoundSet *self, short flag);          /* 0x002ca380 */
ImpactSounds *ImpactSounds_ctor(ImpactSounds *self);                            /* 0x002ca4d0 */
ImpactSounds *ImpactSounds_dtor(ImpactSounds *self, short flag);                /* 0x002ca530 */

QuadzillaEngineSoundEmitter *QuadzillaEngineSoundEmitter_ctor(
    QuadzillaEngineSoundEmitter *self, AuralScape *scape, struct PSXSoundGroup *group, s16 id,
    int active);                                                                /* 0x002ca5b0 */
QuadzillaEngineSoundEmitter *QuadzillaEngineSoundEmitter_dtor(QuadzillaEngineSoundEmitter *self,
                                                              short flag);      /* 0x002ca7d0 */
QuadzillaEngineSoundEmitter *QuadzillaEngineSoundEmitter_Init(
    QuadzillaEngineSoundEmitter *self, struct QuadzillaVehicle *quad, EngineSoundSet *set,
    u32 flags);                                                                 /* 0x002ca8f0 */
int   QuadzillaEngineSoundEmitter_Pause(QuadzillaEngineSoundEmitter *self, int pause); /* 0x002caa00 */
int   QuadzillaEngineSoundEmitter_Tick(QuadzillaEngineSoundEmitter *self, float dt); /* 0x002caac0 */
int   QuadzillaEngineSoundEmitter_SetMotion(QuadzillaEngineSoundEmitter *self); /* 0x002cab30 */
void  QuadzillaEngineSoundEmitter_Reset(QuadzillaEngineSoundEmitter *self);     /* 0x002cab70 */
int   QuadzillaEngineSoundEmitter_Restart(QuadzillaEngineSoundEmitter *self);   /* 0x002cabe0 */
int   QuadzillaEngineSoundEmitter_FreeSounds(QuadzillaEngineSoundEmitter *self); /* 0x002cac00 */
void  QuadzillaEngineSoundEmitter_Load(QuadzillaEngineSoundEmitter *self, EngineSoundSet *set); /* 0x002cae30 */
void  QuadzillaEngineSoundEmitter_Update(QuadzillaEngineSoundEmitter *self, float dt); /* 0x002cb1f0 */
void  QuadzillaEngineSoundEmitter_Accelerate(QuadzillaEngineSoundEmitter *self); /* 0x002cb480 */
void  QuadzillaEngineSoundEmitter_Decelerate(QuadzillaEngineSoundEmitter *self); /* 0x002cb5c0 */
void  QuadzillaEngineSoundEmitter_Idle(QuadzillaEngineSoundEmitter *self);      /* 0x002cb610 */
void  QuadzillaEngineSoundEmitter_Power(QuadzillaEngineSoundEmitter *self);     /* 0x002cb670 */
void  QuadzillaEngineSoundEmitter_Sputter(QuadzillaEngineSoundEmitter *self);   /* 0x002cb6d0 */
void  QuadzillaEngineSoundEmitter_Rev(QuadzillaEngineSoundEmitter *self);       /* 0x002cb730 */
void  QuadzillaEngineSoundEmitter_Continue(QuadzillaEngineSoundEmitter *self, float dt); /* 0x002cb790 (dt not read) */
int   QuadzillaEngineSoundEmitter_Play(QuadzillaEngineSoundEmitter *self);      /* 0x002cb880 */
int   QuadzillaEngineSoundEmitter_Switch(QuadzillaEngineSoundEmitter *self, PSXSound *sound,
                                         int keep);                             /* 0x002cb8e0 */

QuadzillaCrowdReactionSoundEmitter *QuadzillaCrowdReactionSoundEmitter_ctor(
    QuadzillaCrowdReactionSoundEmitter *self, AuralScape *scape, struct PSXSoundGroup *group,
    s16 id, int active);                                                        /* 0x002cb9b0 */
QuadzillaCrowdReactionSoundEmitter *QuadzillaCrowdReactionSoundEmitter_dtor(
    QuadzillaCrowdReactionSoundEmitter *self, short flag);                      /* 0x002cba90 */
QuadzillaCrowdReactionSoundEmitter *QuadzillaCrowdReactionSoundEmitter_Setup(
    QuadzillaCrowdReactionSoundEmitter *self);                                  /* 0x002cbb50 */
void  QuadzillaCrowdReactionSoundEmitter_FreeSounds(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cbbb0 */
void  QuadzillaCrowdReactionSoundEmitter_Load(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cbc20 */
void  QuadzillaCrowdReactionSoundEmitter_Boo(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cc070 */
void  QuadzillaCrowdReactionSoundEmitter_Cheer(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cc130 */
void  QuadzillaCrowdReactionSoundEmitter_Oh(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cc1f0 */
void  QuadzillaCrowdReactionSoundEmitter_Win(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cc2b0 */
void  QuadzillaCrowdReactionSoundEmitter_Stomp(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cc2f0 */
void  QuadzillaCrowdReactionSoundEmitter_StopStomp(QuadzillaCrowdReactionSoundEmitter *self); /* 0x002cc320 */
int   QuadzillaCrowdReactionSoundEmitter_PlaySound(QuadzillaCrowdReactionSoundEmitter *self,
                                                   PSXSound *sound);            /* 0x002cc370 */

QuadzillaRiderSoundEmitter *QuadzillaRiderSoundEmitter_ctor(QuadzillaRiderSoundEmitter *self,
                                                            AuralScape *scape,
                                                            struct PSXSoundGroup *group,
                                                            s16 id, int active); /* 0x002cc430 */
QuadzillaRiderSoundEmitter *QuadzillaRiderSoundEmitter_dtor(QuadzillaRiderSoundEmitter *self,
                                                            short flag);        /* 0x002cc560 */
QuadzillaRiderSoundEmitter *QuadzillaRiderSoundEmitter_Init(float range,
                                                            QuadzillaRiderSoundEmitter *self,
                                                            void *rider,
                                                            RiderSounds *sounds); /* 0x002cc640 */
void  QuadzillaRiderSoundEmitter_FreeSounds(QuadzillaRiderSoundEmitter *self);  /* 0x002cc760 */
void  QuadzillaRiderSoundEmitter_Load(QuadzillaRiderSoundEmitter *self, RiderSounds *sounds); /* 0x002cc7d0 */
void  QuadzillaRiderSoundEmitter_Say(QuadzillaRiderSoundEmitter *self, s32 kind, float speed); /* 0x002cc920 */
int   QuadzillaRiderSoundEmitter_Tick(QuadzillaRiderSoundEmitter *self, float dt); /* 0x002ccc60 */
int   QuadzillaRiderSoundEmitter_SetMotion(QuadzillaRiderSoundEmitter *self);   /* 0x002ccd90 */
int   QuadzillaRiderSoundEmitter_PlaySound(QuadzillaRiderSoundEmitter *self, PSXSound *sound); /* 0x002ccdc0 */

QuadzillaRiderImpactSoundEmitter *QuadzillaRiderImpactSoundEmitter_ctor(
    QuadzillaRiderImpactSoundEmitter *self, AuralScape *scape, struct PSXSoundGroup *group,
    s16 id, int active);                                                        /* 0x002cce90 */
QuadzillaRiderImpactSoundEmitter *QuadzillaRiderImpactSoundEmitter_dtor(
    QuadzillaRiderImpactSoundEmitter *self, short flag);                        /* 0x002ccf10 */
QuadzillaRiderImpactSoundEmitter *QuadzillaRiderImpactSoundEmitter_Init(
    float range, QuadzillaRiderImpactSoundEmitter *self, void *rider,
    RiderSounds *sounds);                                                       /* 0x002ccf90 */
void  QuadzillaRiderImpactSoundEmitter_FreeSounds(QuadzillaRiderImpactSoundEmitter *self); /* 0x002cd0e0 */
void  QuadzillaRiderImpactSoundEmitter_Load(QuadzillaRiderImpactSoundEmitter *self,
                                            RiderSounds *sounds);               /* 0x002cd140 */
void  QuadzillaRiderImpactSoundEmitter_Hit(QuadzillaRiderImpactSoundEmitter *self, float speed); /* 0x002cd1f0 */
int   QuadzillaRiderImpactSoundEmitter_Tick(QuadzillaRiderImpactSoundEmitter *self, float dt); /* 0x002cd2e0 */
int   QuadzillaRiderImpactSoundEmitter_SetMotion(QuadzillaRiderImpactSoundEmitter *self); /* 0x002cd3f0 */
int   QuadzillaRiderImpactSoundEmitter_PlaySound(QuadzillaRiderImpactSoundEmitter *self,
                                                 PSXSound *sound);              /* 0x002cd420 */

QuadzillaCollisionSoundEmitter *QuadzillaCollisionSoundEmitter_ctor(
    QuadzillaCollisionSoundEmitter *self, AuralScape *scape, void *group, int active); /* 0x002cd4e0 */
QuadzillaCollisionSoundEmitter *QuadzillaCollisionSoundEmitter_dtor(
    QuadzillaCollisionSoundEmitter *self, short flag);                          /* 0x002cd5f0 */
QuadzillaCollisionSoundEmitter *QuadzillaCollisionSoundEmitter_Init(
    QuadzillaCollisionSoundEmitter *self, struct QuadzillaVehicle *quad, void *scene,
    ImpactSounds *sounds);                                                      /* 0x002cd6c0 */
int   QuadzillaCollisionSoundEmitter_QuadImpact(QuadzillaCollisionSoundEmitter *self,
                                                float force);                   /* 0x002cd990 */
int   QuadzillaCollisionSoundEmitter_Splash(QuadzillaCollisionSoundEmitter *self, float volume); /* 0x002cdad0 */
int   QuadzillaCollisionSoundEmitter_Tick(QuadzillaCollisionSoundEmitter *self, float dt); /* 0x002cdb80 */
void  QuadzillaCollisionSoundEmitter_StopAll(QuadzillaCollisionSoundEmitter *self); /* 0x002ce240 */

int   ContainerList_Sound_RemoveAt(ContainerList *self, s32 i);                 /* 0x002ce2b0 */
PSXSound *ContainerList_Sound_Random(ContainerList *self);                      /* 0x002ce310 */

#endif /* CURATED_QUADZILLA_AUDIO_H */
