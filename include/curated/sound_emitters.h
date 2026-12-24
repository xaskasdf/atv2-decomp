/* sound_emitters.h - the sound emitter layer (TU SoundEmitters.cpp) and
 * the PSXAudio objects it drives, for the curated TUs.
 *
 * The audio API mirrors DirectSound 3D: a Listener with position,
 * orientation, velocity and distance/Doppler/rolloff factors, and
 * PSXSound voices with Play/Stop/volume/3D parameters. On the PS2 the
 * listener factors and the voice's velocity and min/max distance setters
 * are stubs. Distances are in feet: the listener's distance factor is
 * 0.3048, and the Doppler code divides by 1125, the speed of sound in ft/s.
 */
#ifndef CURATED_SOUND_EMITTERS_H
#define CURATED_SOUND_EMITTERS_H

#include "curated/psx_audio.h"

/* MW aligns a class with Vec4 (VU0 quadword) members to 16 bytes, so its
   sizeof rounds up to 16; the tail pads below make up for the 4-byte
   aligned Vec4 used here. */

typedef struct AuralScape AuralScape;           /* below */

/* --------------------------------------------------------- SoundEmitters */

/* A listener as the emitters see it (0xc B, no vtable; the name is not in
   the binary) */
typedef struct SoundListener {
    s32       enabled;              /* +0x0 1 from construction; Update3D skips 0 */
    AuralScape *scape;              /* +0x4 */
    Listener *listener;             /* +0x8 */
} SoundListener;

/* Per-emitter sound parameters (0x28 B); PSXAudio_CreateSound gets a copy */
typedef struct SoundEmitterParams {
    u32     field_0;                /* +0x00 */
    u32     field_4;                /* +0x04 */
    u64     field_8;                /* +0x08 */
    float   minDistance;            /* +0x10 full volume inside */
    float   maxDistance;            /* +0x14 silent beyond */
    u32     field_18;               /* +0x18 */
    float   field_1c;               /* +0x1c */
    float   field_20;               /* +0x20 */
    float   field_24;               /* +0x24 */
} SoundEmitterParams;

/* SoundEmitter (vtable 0x454f30 : GameObject, 0x1e0 B): a positioned
   sound source; Update3D mixes its voice for the nearest listener */
typedef struct SoundEmitter {
    GameObject  base;               /* +0x000 */
    void       *group;              /* +0x030 voices are created in this sound group */
    u8          pad34[0xc];
    Vec4        prevPosition;       /* +0x040 */
    s32         serial;             /* +0x050 g_soundEmitterSerial at construction */
    u8          pad54[4];
    SoundEmitterParams params;      /* +0x058 */
    Vec4        field_80;           /* +0x080 */
    Vec4        position;           /* +0x090 */
    Vec4        velocity;           /* +0x0a0 */
    float       nearestDistance;    /* +0x0b0 to the nearest listener */
    SoundListener *nearest;         /* +0x0b4 */
    u32         emitterFlags;       /* +0x0b8 SNDEMIT_* */
    char        name[0x104];        /* +0x0bc sound file given to Load */
    u8          state;              /* +0x1c0 SNDSTATE_* */
    u8          pad1c1[3];
    AuralScape *scape;              /* +0x1c4 */
    float       cullDistance;       /* +0x1c8 SNDEMIT_ONCE: audible range */
    float       playChance;         /* +0x1cc percent; Play rolls once against it */
    u16         id;                 /* +0x1d0 */
    u8          pad1d2[2];
    s32         loopPending;        /* +0x1d4 a looping Play reports playing */
    s32         enabled;            /* +0x1d8 Enable/Disable */
    PSXSound   *voice;              /* +0x1dc */
} SoundEmitter;

#define SNDEMIT_ONCE            0x01    /* triggers once while inside cullDistance */
#define SNDEMIT_02              0x02    /* when clear, Setup sets SNDSTATE_04 */
#define SNDEMIT_04              0x04    /* Load: SOUND_CREATE_10 and SetParams instead of
                                           min/max distance; Setup sets SNDSTATE_04 */
#define SNDEMIT_LOOP            0x08
#define SNDEMIT_RETRIGGER       0x10    /* SNDEMIT_ONCE: re-arm after leaving the range */
#define SNDEMIT_STREAM          0x20
#define SNDEMIT_KEEP            0x40    /* the AuralScape does not stop it out of range */

#define SNDSTATE_TRIGGERED      0x01    /* SNDEMIT_ONCE emitter has played */
#define SNDSTATE_AUDIBLE        0x02    /* in range at the last Update3D */
#define SNDSTATE_04             0x04
#define SNDSTATE_08             0x08    /* from Setup; Load drops SOUND_CREATE_08 */
#define SNDSTATE_ROLLED         0x10    /* Play rolled playChance */

/* SoundEmitter vtable slots past GameObject's (byte offsets) */
#define SE_SLOT_IS_PLAYING      0x74    /* 27 */
#define SE_SLOT_HAS_VOICE       0x78    /* 28 */
#define SE_SLOT_SET_PARAMS      0x7c    /* 29 */
#define SE_SLOT_SET_MOTION      0x80    /* 30 SetPositionVelocity */
#define SE_SLOT_ENABLE          0x84    /* 31 */
#define SE_SLOT_DISABLE         0x88    /* 32 */
#define SE_SLOT_STOP            0x8c    /* 33 */
#define SE_SLOT_PLAY            0x90    /* 34 */
#define SE_SLOT_35              0x94    /* 35 */
#define SE_SLOT_APPLY_3D        0x98    /* 36 */

extern s32  g_soundEmitterSerial;               /* 0x00499080 */
/* the initial velocity / previous position and field_80 are the TU's vector block (s_origin, s_axisY) */

SoundEmitter *SoundEmitter_ctor(SoundEmitter *self, AuralScape *scape, void *group, s16 id,
                                int active);                                   /* 0x001c0ef0 */
SoundEmitter *SoundEmitter_dtor(SoundEmitter *self, short flag);                /* 0x001c1110 */
SoundEmitter *SoundEmitter_Setup(SoundEmitter *self, const SoundEmitterParams *params,
                                 const Vec4 *position, const Vec4 *velocity, u32 flags,
                                 int force04, int state08, float cullDistance,
                                 float playChance);                             /* 0x001c1170 */
int           SoundEmitter_Load(SoundEmitter *self, const char *name, int looping); /* 0x001c1840 */
int           SoundEmitter_Stop(SoundEmitter *self);                            /* 0x001c17d0 */
int           SoundEmitter_Play(SoundEmitter *self);                            /* 0x001c1a50 */

/* ------------------------------------------------------------- subclasses */

/* soultree model nodes (soultree.c): the emitters follow a node's world
   position */
typedef struct SoultreeNode SoultreeNode;

/* SoultreeSoundEmitter (vtable 0x454e90 : SoundEmitter, 0x1f0 B) */
typedef struct SoultreeSoundEmitter {
    SoundEmitter  base;             /* +0x000 */
    SoultreeNode *node;             /* +0x1e0 named node of model, or NULL */
    SoultreeNode *model;            /* +0x1e4 */
    u8            pad1e8[8];        /* alignment */
} SoultreeSoundEmitter;

/* KeyFramedAnimSoundEmitter: one of its sounds (0xc B) */
typedef struct KeyFrameSound {
    PSXSound *voice;                /* +0x0 */
    s32       looping;              /* +0x4 Looping */
    s32       primary;              /* +0x8 Primary: becomes the emitter's voice */
} KeyFrameSound;

/* KeyFramedAnimSoundEmitter: a sound started at an animation frame (0xc B) */
typedef struct KeyFrameStartPoint {
    s32     soundId;                /* +0x0 SoundId, 1-based */
    float   frame;                  /* +0x4 StartPoint */
    s32     fired;                  /* +0x8 already started in this loop */
} KeyFrameStartPoint;

/* the animation a KeyFramedAnimSoundEmitter follows */
typedef struct KeyFrameAnimRef {
    GameObject *object;             /* +0x00 */
    u8          pad04[0xc];
    s32         field_10;           /* +0x10 nonzero: stops the emitter */
    u8          pad14[0x38];
    float       frame;              /* +0x4c current frame (read as a float) */
} KeyFrameAnimRef;

/* KeyFramedAnimSoundEmitter (vtable 0x454df0 : SoultreeSoundEmitter, 0x310 B) */
typedef struct KeyFramedAnimSoundEmitter {
    SoultreeSoundEmitter base;      /* +0x000 */
    ContainerList sounds;           /* +0x1f0 KeyFrameSound* */
    KeyFrameStartPoint startPoints[20]; /* +0x204 */
    KeyFrameAnimRef *anim;          /* +0x2f4 */
    float       lastFrame;          /* +0x2f8 */
    s32         startPointCount;    /* +0x2fc NumberOfStartPoints */
    s32         field_300;          /* +0x300 1; 0 suspends the start points */
    u8          pad304[0xc];        /* alignment */
} KeyFramedAnimSoundEmitter;

/* AmbientEmitter (vtable 0x454d50 : SoundEmitter, 0x1e8 B): plays again
   after an interval */
typedef struct AmbientEmitter {
    SoundEmitter base;              /* +0x000 */
    float       interval;           /* +0x1e0 */
    float       elapsed;            /* +0x1e4 */
} AmbientEmitter;

/* ResponseEmitter: one numbered event sound (8 B) */
typedef struct ResponseEvent {
    s32       index;                /* +0x0 1-based event number */
    PSXSound *voice;                /* +0x4 */
} ResponseEvent;

/* ResponseEmitter (vtable 0x454cb0 : SoundEmitter): sounds triggered by
   event number, loaded from a [<prefix>ResponseEmitter] section */
typedef struct ResponseEmitter {
    SoundEmitter  base;             /* +0x000 */
    s32           playing;          /* +0x1e0 Play sets it, Stop clears it */
    ContainerList events;           /* +0x1e4 ResponseEvent* */
    ContainerList active;           /* +0x1f8 ResponseEvent* being played */
    s32           positional;       /* +0x20c Positional: registered with the AuralScape */
    s32           destroyVoices;    /* +0x210 the dtor destroys the voices */
    void         *eventGroup;       /* +0x214 sound group of the event voices */
} ResponseEmitter;

ResponseEmitter *ResponseEmitter_ctor(ResponseEmitter *self, AuralScape *scape, void *group,
                                      s16 id, int active, s32 destroyVoices); /* 0x001c29c0 */
ResponseEmitter *ResponseEmitter_dtor(ResponseEmitter *self, short flag);       /* 0x001c2a70 */
ResponseEmitter *ResponseEmitter_Setup(ResponseEmitter *self, const SoundEmitterParams *params,
                                       const Vec4 *position, const Vec4 *velocity, u32 flags,
                                       int force04, int state08, float cullDistance,
                                       float playChance);                      /* 0x001c2ba0 */
int   ResponseEmitter_Trigger(ResponseEmitter *self, s32 index, int restart, int keepMix); /* 0x001c2bd0 */
void  ResponseEmitter_StopAll(ResponseEmitter *self);                          /* 0x001c2cc0 */
PSXSound *ResponseEmitter_FindVoice(ResponseEmitter *self, s32 index);         /* 0x001c2d30 */
int   ResponseEmitter_LoadFile(ResponseEmitter *self, const char *name, const char *prefix,
                               s32 maxEvents);                                 /* 0x001c2db0 */
int   ResponseEmitter_Load(ResponseEmitter *self, struct ParameterBlock *pb, const char *prefix,
                           s32 maxEvents);                                     /* 0x001c2e70 */

/* MaterialSoundEmitter: an impact sound (0x10 B) */
typedef struct MaterialImpactSound {
    PSXSound *voice;                /* +0x0 */
    s32       id;                   /* +0x4 given to AddImpactSound (lookups use the position) */
    float     minDistance;          /* +0x8 */
    float     maxDistance;          /* +0xc */
} MaterialImpactSound;

/* MaterialSoundEmitter: a looping sound, filled in by the caller. Its
   volume ramps from minVolume at lowSpeed up to 100 at peakSpeed and back
   down to minVolume at highSpeed; its pitch follows the speed (likely the
   vehicle's) around baseSpeed, minus a random variation. */
typedef struct MaterialLoopSound {
    PSXSound *voice;                /* +0x00 created by AddLoopSound */
    s32       field_4;              /* +0x04 */
    s32       baseSpeed;            /* +0x08 the speed the sample's own pitch is for */
    s32       minVolume;            /* +0x0c percent */
    s32       lowSpeed;             /* +0x10 */
    s32       highSpeed;            /* +0x14 */
    s32       peakSpeed;            /* +0x18 */
    float     pitchRange;           /* +0x1c */
    s32       pitchStep;            /* +0x20 pitch per speed unit, -1 until computed */
    float     minDistance;          /* +0x24 */
    float     maxDistance;          /* +0x28 */
} MaterialLoopSound;

/* MaterialSoundEmitter (vtable 0x454bd0 : SoundEmitter, 52 slots, 0x230 B):
   impact sounds and two sets of speed-driven loops, one loop playing at a
   time */
typedef struct MaterialSoundEmitter {
    SoundEmitter  base;             /* +0x000 */
    ContainerList impacts;          /* +0x1e0 MaterialImpactSound* */
    ContainerList loops1;           /* +0x1f4 MaterialLoopSound*, set != 0 */
    ContainerList loops0;           /* +0x208 MaterialLoopSound*, set 0 */
    s32           currentLoop;      /* +0x21c 1-based, -1 none */
    s32           currentSet;       /* +0x220 */
    u8            pad224[0xc];      /* alignment */
} MaterialSoundEmitter;

/* MaterialSoundEmitter vtable slots past SoundEmitter's (byte offsets) */
#define MSE_SLOT_ADD_IMPACT     0x9c    /* 39 (s32 id, const char *name, const SoundEmitterParams *) */
#define MSE_SLOT_ADD_LOOP       0xa8    /* 42 (const char *name, MaterialLoopSound *, s32 set) */
#define MSE_SLOT_IS_LOOP_PLAYING 0xb4   /* 43 */
#define MSE_SLOT_UPDATE_LOOP    0xb8    /* 44 */
#define MSE_SLOT_LOOP_MIX       0xbc    /* 45 */
#define MSE_SLOT_STOP_LOOP      0xc0    /* 46 */

/* VehicleEmitter (vtable 0x454b30 : SoundEmitter; only the dtor is its
   own here) */
typedef struct VehicleEmitter {
    SoundEmitter  base;             /* +0x000 */
    ContainerList field_1e0;        /* +0x1e0 PSXSound* (ContainerList_Sound_*) */
    s32           field_1f4;        /* +0x1f4 */
} VehicleEmitter;

/* SoundEmitters.cpp functions the AuralScape uses */
SoundListener *SoundListener_ctor(SoundListener *self);                         /* 0x001c0b30 */
SoundListener *SoundListener_dtor(SoundListener *self, short flag);             /* 0x001c0b50 */
int  SoundListener_Init(SoundListener *self, AuralScape *scape, float doppler,
                        float rolloff);                                         /* 0x001c0bc0 */
int  SoundListener_Commit(SoundListener *self);                                 /* 0x001c0c90 */
int  SoundListener_GetOrientation(SoundListener *self, Vec4 *front, Vec4 *top); /* 0x001c0d50 */
int  SoundListener_SetOrientation(SoundListener *self, const Vec4 *front,
                                  const Vec4 *top);                             /* 0x001c0da0 */
int  SoundListener_GetPosition(SoundListener *self, Vec4 *pos);                 /* 0x001c0df0 */
int  SoundListener_SetPosition(SoundListener *self, const Vec4 *pos);           /* 0x001c0e30 */
int  SoundListener_GetVelocity(SoundListener *self, Vec4 *vel);                 /* 0x001c0e70 */
int  SoundListener_SetVelocity(SoundListener *self, const Vec4 *vel);           /* 0x001c0eb0 */
void SoundEmitter_Update3D(SoundEmitter *self, s32 count, SoundListener **listeners); /* 0x001c12e0 */
int  SoundEmitter_SetVolume(SoundEmitter *self, s32 volume);                    /* 0x001c1740 */
s32  SoundEmitter_GetVolume(SoundEmitter *self);                                /* 0x001c1770 */
void SoundEmitter_ReleaseVoice(SoundEmitter *self);                             /* 0x001c19d0 */
SoultreeSoundEmitter *SoultreeSoundEmitter_ctor(SoultreeSoundEmitter *self, AuralScape *scape,
                                                void *group, s16 id, int active); /* 0x001c1b90 */
SoultreeSoundEmitter *SoultreeSoundEmitter_Setup(SoultreeSoundEmitter *self, const char *nodeName,
                                                 SoultreeNode *model,
                                                 const SoundEmitterParams *params,
                                                 const Vec4 *position, const Vec4 *velocity,
                                                 u32 flags, int force04, int state08,
                                                 float cullDistance, float playChance); /* 0x001c1c30 */
KeyFramedAnimSoundEmitter *KeyFramedAnimSoundEmitter_ctor(KeyFramedAnimSoundEmitter *self,
                                                          AuralScape *scape, void *group,
                                                          s16 id, int active); /* 0x001c1e50 */
KeyFramedAnimSoundEmitter *KeyFramedAnimSoundEmitter_Create(KeyFramedAnimSoundEmitter *self,
                                                            const char *name,
                                                            KeyFrameAnimRef *anim,
                                                            const char *nodeName,
                                                            SoultreeNode *model,
                                                            const SoundEmitterParams *params,
                                                            const Vec4 *position,
                                                            const Vec4 *velocity, u32 flags,
                                                            int force04, int state08,
                                                            float cullDistance,
                                                            float playChance); /* 0x001c1f70 */
MaterialSoundEmitter *MaterialSoundEmitter_ctor(MaterialSoundEmitter *self, AuralScape *scape,
                                                void *group, s16 id, int active); /* 0x001c3330 */
MaterialSoundEmitter *MaterialSoundEmitter_Setup(MaterialSoundEmitter *self,
                                                 const SoundEmitterParams *params,
                                                 const Vec4 *position, const Vec4 *velocity,
                                                 u32 flags, int force04, int state08,
                                                 float cullDistance, float playChance); /* 0x001c3550 */

/* ------------------------------------------------------------- AuralScape */

/* AuralScape (vtable 0x453310 : GameObject, 0xc8 B, TU AuralScape.cpp): the
   sound world, first in g_gameConfig. It owns the audio system, up to four
   listeners and the registered emitters. Once every listener has been
   placed in a frame, its Tick mixes each emitter for its nearest listener,
   starts the audible ones and stops the others. */
struct AuralScape {
    GameObject    base;             /* +0x00 */
    s32           field_30;         /* +0x30 */
    s32           audioReady;       /* +0x34 set when the audio system's poll returns 0 */
    s32           listenersPlaced;  /* +0x38 positions set since the last listener change;
                                       the mix waits for listenerCount */
    ContainerList tickers;          /* +0x3c SoundEmitter* the AuralScape also ticks */
    s32           field_50;         /* +0x50 RemoveListener decrements it */
    s32           extraVoices;      /* +0x54 from Init, added to the voice budget */
    s32           driverVoices;     /* +0x58 the audio system's voice count (48) */
    s32           field_5c;         /* +0x5c */
    s32           voicesInUse;      /* +0x60 the mix lowers it when it drops a voice */
    s32           listenerCount;    /* +0x64 */
    s32           enabled;          /* +0x68 mixing on (Enable/Disable) */
    SoundListener *listeners[4];    /* +0x6c */
    ContainerList emitters;         /* +0x7c SoundEmitter* */
    ContainerList audible;          /* +0x90 SoundEmitter* in range at the last mix */
    ContainerList playing;          /* +0xa4 SoundEmitter* playing after the last mix */
    s32           field_b8;         /* +0xb8 -1 */
    u8            flags;            /* +0xbc bit0 set by the ctor; the game clears it after Init */
    u8            padbd[3];
    PSXSoundInterface *audio;       /* +0xc0 */
    u8            padc4[4];
};

/* 0x00172e70: the mix of one sound for a listener (see AuralScape.cpp) */
int Sound3D_Compute(float distance, float minDistance, float maxDistance,
                    const Vec4 *listenerFront, const Vec4 *offset,
                    const Vec4 *listenerVelocity, const Vec4 *emitterVelocity,
                    s32 *volume, s64 *angle, s32 *doppler);

AuralScape *AuralScape_ctor(AuralScape *self, int active);                      /* 0x00173120 */
AuralScape *AuralScape_dtor(AuralScape *self, short flag);                      /* 0x00173230 */
AuralScape *AuralScape_Init(AuralScape *self, s32 extraVoices, s32 capacity, s32 arg); /* 0x00173350 */
int  AuralScape_AddListener(AuralScape *self, s32 index, float doppler, float rolloff); /* 0x00173480 */
int  AuralScape_RemoveListener(AuralScape *self, s32 index);                    /* 0x00173550 */
void AuralScape_SetListener(AuralScape *self, s32 index, const Vec4 *pos, const Vec4 *front,
                            const Vec4 *top, const Vec4 *vel);                  /* 0x001735c0 */
void AuralScape_StopAll(AuralScape *self);                                      /* 0x00173670 */
void AuralScape_Disable(AuralScape *self);                                      /* 0x001736d0 */
void AuralScape_Enable(AuralScape *self);                                       /* 0x001736e0 */
int  AuralScape_DestroyEmitter(AuralScape *self, SoundEmitter *e);              /* 0x00173a60 */
int  AuralScape_DestroyAllEmitters(AuralScape *self);                           /* 0x00173ad0 */
SoultreeSoundEmitter *AuralScape_CreateSoultreeEmitter(AuralScape *self, const char *nodeName,
                                                       SoultreeNode *model, void *group,
                                                       const char *soundName,
                                                       const SoundEmitterParams *params,
                                                       const Vec4 *position, const Vec4 *velocity,
                                                       int active, s16 id, u32 flags, int force04,
                                                       int state08, float cullDistance,
                                                       float playChance);       /* 0x00173b20 */
KeyFramedAnimSoundEmitter *AuralScape_CreateKeyFramedEmitter(
    AuralScape *self, const char *name, KeyFrameAnimRef *anim, const char *nodeName,
    SoultreeNode *model, void *group, const char *soundName, const SoundEmitterParams *params,
    const Vec4 *position, const Vec4 *velocity, int active, s16 id, u32 flags, int force04,
    int state08, float cullDistance, float playChance);                          /* 0x00173cc0 */
MaterialSoundEmitter *AuralScape_CreateMaterialEmitter(AuralScape *self, void *group); /* 0x00173e70 */
int  AuralScape_AddEmitter(AuralScape *self, SoundEmitter *e, int tick);        /* 0x00173f60 */
int  AuralScape_RemoveEmitter(AuralScape *self, SoundEmitter *e);               /* 0x00173fc0 */
SoundEmitter *AuralScape_FindEmitter(AuralScape *self, const char *name);       /* 0x00174010 */
int  AuralScape_Play3D(AuralScape *self, PSXSound *voice, const Vec4 *pos, const Vec4 *vel,
                       float minDistance, float maxDistance);                   /* 0x001742f0 */

AmbientEmitter *AmbientEmitter_ctor(AmbientEmitter *self, AuralScape *scape, void *group, s16 id,
                                    int active);                                /* 0x001c2700 */
AmbientEmitter *AmbientEmitter_Create(AmbientEmitter *self, const char *name,
                                      const SoundEmitterParams *params, const Vec4 *position,
                                      const Vec4 *velocity, u32 flags, int force04, float cullDistance,
                                      int state08, float playChance);    /* 0x001c27a0 */
void AmbientEmitter_SetInterval(AmbientEmitter *self, float interval);          /* 0x001c2800 */

#endif /* CURATED_SOUND_EMITTERS_H */
