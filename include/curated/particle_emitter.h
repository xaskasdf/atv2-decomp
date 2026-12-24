/* particle_emitter.h - ParticleEmitter (TU ParticleEmitter.cpp,
 * 0x19a470-0x19b7cf), the base of the particle emitters (Mass, Smoke,
 * Dust, Spark, Fire, Explosion, Firework ...), MassParticleEmitter (TU
 * MassParticleEmitter.cpp, 0x19b7d0-0x19bfdf) and the particles they feed,
 * for the curated TUs.
 *
 * An emitter sits at a position (or follows a soultree node) and, by its
 * emit mode, is on always, once for a while, at random intervals or at
 * timed ones; its Tick says whether the subclass emits this frame. The
 * particles' look comes from a config file (LoadConfig).
 */
#ifndef CURATED_PARTICLE_EMITTER_H
#define CURATED_PARTICLE_EMITTER_H

#include "curated/soultree.h"           /* GameObject, Vec4, SoultreeNode, SoultreeNode_InView */
#include "curated/psx_render.h"         /* DmaRenderItem, GifTag, PSXSurfaceGeometry */

/* a vector's length (inlined). SQRTF is an inline nested in it, so its
   temporary is placed after those of the caller's own inlines (FMAX's):
   the emitters' speed and distance */
static inline float Vec4Length(const Vec4 *v)
{
    return SQRTF(v->x * v->x + v->y * v->y + v->z * v->z);
}

struct ParticleEmitter;
typedef struct ParameterBlock ParameterBlock;

/* a particle (0x50 B, from the Particles pool) */
typedef struct Particle {
    Vec4        pos;                /* +0x00 */
    Vec4        vel;                /* +0x10 */
    struct Particle *next;          /* +0x20 the next in its depth bucket (PrepareGeom) */
    s32         field_24;           /* +0x24 */
    s32         frame;              /* +0x28 the texture frame */
    float       age;                /* +0x2c */
    float       life;               /* +0x30 */
    float       invLife;            /* +0x34 */
    float       width;              /* +0x38 */
    float       height;             /* +0x3c the size at birth (FadeNonLinear: alpha x
                                       (height / width)^3) */
    float       growth;             /* +0x40 PEP_GROWS: the size's rate */
    u32         props;              /* +0x44 PEP_* (the emitter's) */
    struct ParticleEmitter *owner;  /* +0x48 */
    s32         field_4c;           /* +0x4c */
} Particle;

/* a range of the particle texture's frames (8 B) */
typedef struct ParticleFrameSet {
    s32         first;              /* +0x0 */
    s32         last;               /* +0x4 */
} ParticleFrameSet;

/* a particle of the VU system (0x40 B) */
typedef struct VUParticle {
    Vec4        pos;                /* +0x00 */
    Vec4        vel;                /* +0x10 */
    float       age;                /* +0x20 */
    float       life;               /* +0x24 */
    float       invLife;            /* +0x28 */
    float       size;               /* +0x2c */
    float       growth;             /* +0x30 */
    u32         mirror;             /* +0x34 bit 0: about x, bit 1: about y */
    u8          pad38[8];
} VUParticle;

/* ParticleVUPhysics (vtable 0x455320 : BaseObject, 0x140 B; TU
   ParticleVUPhysics.cpp): particles moved and drawn by a VU1
   microprogram (the "_gpu" material). Its particles are drawn in batches,
   each into one of slotCount DMA lists reused once the particles in it
   have died. Times are in milliseconds. */
typedef struct ParticleVUPhysics {
    u8          pad00[8];           /* BaseObject refCount */
    void      **vptr;               /* +0x008 */
    u8          pad0c[4];
    VUParticle *particles;          /* +0x010 new VUParticle[capacity] */
    float       time;               /* +0x014 ms, while active */
    s32         active;             /* +0x018 Activate */
    s32         count;              /* +0x01c particles to draw (cleared by Render) */
    float       frameTime;          /* +0x020 the mean of 0.5 / fps (0.0183) */
    float       frames;             /* +0x024 updates so far */
    float       minAlpha;           /* +0x028 SetAlpha */
    float       maxAlpha;           /* +0x02c */
    float       gravityX;           /* +0x030 the acceleration (0, -20, 0) */
    float       gravity;            /* +0x034 */
    float       gravityZ;           /* +0x038 */
    float       gravityW;           /* +0x03c 1 */
    Vec4        color;              /* +0x040 (128, 128, 128, 128) */
    float       u0, v0;             /* +0x050 the texture rectangle drawn */
    u8          pad58[8];
    float       u1, v1;             /* +0x060 */
    u8          pad68[8];
    float       scale[3];           /* +0x070 32767 / SetScale's: velocity to s16 */
    u8          pad7c[4];
    s32         slotCount;          /* +0x080 DMA lists */
    s32         batch;              /* +0x084 particles per list (12) */
    s32         capacity;           /* +0x088 */
    u8          pad8c[4];
    float       groundX;            /* +0x090 (-100000, -100000, -100000) */
    float       groundLevel;        /* +0x094 */
    float       groundZ;            /* +0x098 */
    u8          pad9c[4];
    Vec4       *field_a0;           /* +0x0a0 new Vec4[8] */
    s32         field_a4;           /* +0x0a4 0 */
    s32         field_a8;           /* +0x0a8 Init done: Activate needs it set */
    s32         deferRender;        /* +0x0ac Render without force waits while set */
    s32         field_b0;           /* +0x0b0 1: the lists in turn; 0: the next one free */
    float       field_b4;           /* +0x0b4 a list counts as free this long (3400 ms)
                                       before its particles die */
    float       field_b8;           /* +0x0b8 and 10 ms less for each list passed */
    void       *texture;            /* +0x0bc Activate's */
    DmaRenderItem *items;           /* +0x0c0 new DmaRenderItem[slotCount] */
    u8          padc4[0xc];
    DmaRenderItem header;           /* +0x0d0 the per-frame constants and matrix */
    GifTag      gifTag;             /* +0x100 a sprite per particle */
    PSXSurfaceGeometry *geom;       /* +0x110 the "_gpu" material's, drawing the lists */
    PSXSurfaceShaderInstance *shader; /* +0x114 its first pass's */
    s32        *slotTime;           /* +0x118 per list: when its last particle dies */
    s32        *slotField;          /* +0x11c per list: 0 */
    float      *slotGround;         /* +0x120 per list */
    s32         curSlot;            /* +0x124 */
    u8          pad128[4];
    s32         drawn;              /* +0x12c particles drawn this frame */
    s32         lastSlot;           /* +0x130 */
    s32         queued;             /* +0x134 lists queued this frame */
    u8          pad138[8];
} ParticleVUPhysics;

void  ParticleVUPhysics_Activate(ParticleVUPhysics *self, void *texture, s32 a, s32 b,
                                 s32 c);                                        /* 0x001d16e0 (a-c unused) */
void  ParticleVUPhysics_SetScale(ParticleVUPhysics *self, float x, float y, float z); /* 0x001d1780 */
void  ParticleVUPhysics_SetAlpha(ParticleVUPhysics *self, float lo, float hi);   /* 0x001d17b0 */
void  ParticleVUPhysics_Render(ParticleVUPhysics *self, s32 first, s32 count, s32 mode,
                               s32 force);                                      /* 0x001d1be0 */

/* a corner of the particle quad (0x20 B) */
typedef struct ParticleCorner {
    Vec4        offset;             /* +0x00 (+-1, +-1, 0) */
    u32         color;              /* +0x10 the lights' 0x00BBGGRR (PrepareGeom) */
    u32         field_14;           /* +0x14 cleared by the lighting */
    u8          pad18[8];
} ParticleCorner;

/* a depth bucket of the visible particles (8 B) */
typedef struct ParticleBucket {
    u32         stamp;              /* +0x0 the frame it was filled in */
    Particle   *head;               /* +0x4 linked by Particle.next */
} ParticleBucket;

/* Particles (class ParticleManager by its typeinfo; TU Particles.cpp,
   vtable 0x452580 : GameObject, 0x1e0 B): the particle system the
   emitters feed - a pool of particles aged, moved and animated by Tick,
   sorted by depth and lit by PrepareGeom, drawn as camera-facing quads by
   a VU1 program (Render3D); optionally a ParticleVUPhysics for the GPU
   particles */
typedef struct Particles {
    GameObject  base;               /* +0x000 */
    Vec4        field_30;           /* +0x030 a drift (scaled by dt in Tick, not applied) */
    Vec4        gravity;            /* +0x040 (0, -64, 0) */
    Vec4        cornerNormals[4];   /* +0x050 lit by PrepareGeom: (+-1, +-1, 0.25) normalized */
    ParticleCorner corners[4];      /* +0x090 */
    float     (*frameUV)[8];        /* +0x110 [frameCount] the 4 corners' u, v */
    u32         frameStamp;         /* +0x114 bumped each PrepareGeom */
    s32         bucketCount;        /* +0x118 capacity / 2 */
    ParticleBucket *buckets;        /* +0x11c [bucketCount] */
    s32         minBucket;          /* +0x120 */
    s32         maxBucket;          /* +0x124 */
    s32         count;              /* +0x128 live particles */
    s32         visibleCount;       /* +0x12c in the buckets */
    s32         capacity;           /* +0x130 */
    void       *texture;            /* +0x134 an object of its own (released with it) */
    Particle  **particles;          /* +0x138 [capacity], the live ones first */
    Particle   *pool;               /* +0x13c */
    ParticleFrameSet *frameSets;    /* +0x140 by ParticleGroup, or NULL */
    s32         groupCount;         /* +0x144 "NumGroups" */
    s32         field_148;          /* +0x148 1 */
    float       glowScalar;         /* +0x14c "GlowScalar" (255): Glows' alpha */
    PSXSurfaceShaderInstance *shaderInstance; /* +0x150 the material's first pass's */
    PSXSurfaceGeometry *geom;       /* +0x154 its material from the texture name */
    s32         frameCount;         /* +0x158 "NumFrames" */
    s32         uvScaled;           /* +0x15c frameUV in texture units */
    DmaTag     *packets;            /* +0x160 the VU1 batches, behind a REF tag */
    u8          pad164[0xc];
    DmaRenderItem header;           /* +0x170 the VU1 program's constants */
    DmaRenderItem field_1a0;        /* +0x1a0 */
    s32         field_1d0;          /* +0x1d0 */
    s32         field_1d4;          /* +0x1d4 */
    ParticleVUPhysics *vu;          /* +0x1d8 the VU particles (Firework's "UseGpuParticles") */
    u8          pad1dc[4];
} Particles;

/* the group's frame set i, NULL without frame sets (inlined) */
static inline ParticleFrameSet *Particles_FrameSet(Particles *ps, s32 i)
{
    return (ps->frameSets != NULL) ? &ps->frameSets[i] : NULL;
}

Particles *Particles_ctor(Particles *self, int active);                  /* 0x00143310 */
Particles *Particles_dtor(Particles *self, short flag);                  /* 0x00143490 */
Particles *Particles_Init(Particles *self, const char *texture, s32 capacity,
                          s32 useVu, s32 vuSlots, s32 vuBatch,
                          s32 vuCapacity);                               /* 0x001435f0 (vtable slot 27) */
void  Particles_KeepFog(Particles *self);                                 /* 0x00144a30 */

/* ParticleEmitter (vtable 0x453fd0 : GameObject, 0x220 B) */
typedef struct ParticleEmitter {
    GameObject  base;               /* +0x000 */
    Vec4        pos;                /* +0x030 */
    Vec4        prevPos;            /* +0x040 the last frame's */
    Vec4        offset;             /* +0x050 from the node followed, in its frame */
    Vec4        velocity;           /* +0x060 "Velocity" */
    Particles  *group;              /* +0x070 fed (Init, SetGroup) */
    SoultreeNode *attach;           /* +0x074 followed (Init, SetAttach) */
    char        path[0x104];        /* +0x078 the config file (Reload) */
    float       life;               /* +0x17c "ParticleLife" (1000; ctor 4000) */
    float       growth;             /* +0x180 "Growth" (0; ctor 6) */
    float       initialSize;        /* +0x184 "InitialSize" (1) */
    float       emitRate;           /* +0x188 "EmitRate" (500; ctor 10) */
    float       minPerFrame;        /* +0x18c "MinParticlesPerFrame" */
    float       size;               /* +0x190 initialSize as the subclass emits */
    s32         frame;              /* +0x194 the next particle's frame */
    u32         field_198;          /* +0x198 0xffffff */
    u32         props;              /* +0x19c PEP_* */
    float       accum;              /* +0x1a0 time not emitting */
    float       ageAtBirth;         /* +0x1a4 "AgeAtBirth" x life */
    float       groundLevel;        /* +0x1a8 "GroundLevel" (FLT_MAX: none) */
    float       gravity;            /* +0x1ac "GravityMultiplier" (3) */
    float       restitution;        /* +0x1b0 "Restitution" (0.55) */
    s32         firstFrame;         /* +0x1b4 the frame set (Particles.frameSets[particleGroup]) */
    s32         lastFrame;          /* +0x1b8 (Mass wraps before it) */
    s32         particleGroup;      /* +0x1bc "ParticleGroup" (-1) */
    float       framesPerSet;       /* +0x1c0 "FramesPerSet" (-1) */
    float       invFramesPerSet;    /* +0x1c4 */
    s32        *forcedSets;         /* +0x1c8 "ForcedSet<n>" - 1 */
    s32         forcedSetCount;     /* +0x1cc "NumberOfForcedSets" */
    s32         mirrorX;            /* +0x1d0 "RandomMirrorAboutX" */
    s32         mirrorY;            /* +0x1d4 "RandomMirrorAboutY" */
    u8          flags;              /* +0x1d8 PE_* */
    u8          pad1d9[3];
    s32         emitMode;           /* +0x1dc "EmitMode": PE_MODE_* */
    float       delay;              /* +0x1e0 left of delayTime */
    float       delayTime;          /* +0x1e4 "DelayTime" */
    float       timer;              /* +0x1e8 */
    float       minTimeOn;          /* +0x1ec "RandomMinTimeOn" */
    float       timeOn;             /* +0x1f0 "RandomMaxTimeOn", "OneShotTime", "TimedTimeOn" */
    float       minTimeOff;         /* +0x1f4 "RandomMinTimeOff" */
    float       timeOff;            /* +0x1f8 "RandomMaxTimeOff", "TimedTimeOff" */
    float       minAlpha;           /* +0x1fc "MinAlpha" */
    float       maxAlpha;           /* +0x200 "MaxAlpha" (128) */
    u8          pad204[0xc];
    Vec4        color;              /* +0x210 "ParticleColor" (110, 110, 110, 128) */
} ParticleEmitter;

/* flags */
#define PE_SHOT_DONE            0x01    /* a one shot emitter's shot is over */
#define PE_FIRST                0x02    /* the first Tick only notes the position */
#define PE_ON                   0x04    /* Start .. Stop */
#define PE_EMITTING             0x08    /* emitting since the last stop */

/* emit modes */
#define PE_MODE_ALWAYS          0
#define PE_MODE_ONE_SHOT        1       /* on for timeOn, then stopped */
#define PE_MODE_RANDOM          2       /* on and off for random times */
#define PE_MODE_TIMED           3       /* on for timeOn, off for timeOff */

/* props ("Properties" section) */
#define PEP_ADDITIVE            0x0001  /* "Additive" */
#define PEP_FADES               0x0002  /* "Fades" */
#define PEP_HAS_VELOCITY        0x0004  /* "HasVelocity" */
#define PEP_GROWS               0x0008  /* "Grows" */
#define PEP_GRAVITY             0x0020  /* "Gravity" */
#define PEP_FOG                 0x0080  /* a fog volume's particles (FogParticleEmitter) */
#define PEP_GROUND              0x0200  /* a "GroundLevel" was given */
#define PEP_ANIMATED            0x0400  /* "FramesPerSet" over 1 */
#define PEP_UNLIT               0x0800  /* not "Lit" */
#define PEP_FADE_NON_LINEAR     0x1000  /* "FadeNonLinear" */
#define PEP_GLOWS               0x2000  /* "Glows" */
#define PEP_MIRROR_X            0x4000  /* a particle's: its texture mirrored about x */
#define PEP_MIRROR_Y            0x8000  /* a particle's: its texture mirrored about y */

/* vtable slots (byte offsets) */
#define PE_SLOT_INIT            0x74    /* 27 (s32 group, SoultreeNode *attach, const Vec4 *off) */
#define PE_SLOT_SET_GROUP       0x78    /* 28 */
#define PE_SLOT_SET_ATTACH      0x7c    /* 29 (node, offset) */
#define PE_SLOT_START           0x80    /* 30 */
#define PE_SLOT_STOP            0x84    /* 31 */
#define PE_SLOT_RESET           0x88    /* 32 */
#define PE_SLOT_COPY            0x8c    /* 33 (const ParticleEmitter *src, s32 withPos) */
#define PE_SLOT_LOAD_FILE       0x90    /* 34 (const char *path) */
#define PE_SLOT_LOAD_CONFIG     0x94    /* 35 (ParameterBlock *) */
#define PE_SLOT_RELOAD          0x98    /* 36 */

extern Vec4 g_particleOrigin;   /* 0x00497b50 (0, 0, 0, 1): the configs' default vector */

ParticleEmitter *ParticleEmitter_ctor(ParticleEmitter *self, int active);       /* 0x0019a470 */
ParticleEmitter *ParticleEmitter_dtor(ParticleEmitter *self, short flag);       /* 0x0019a600 */
int   ParticleEmitter_Tick(ParticleEmitter *self, float dt);                    /* 0x0019a680 */
ParticleEmitter *ParticleEmitter_Init(ParticleEmitter *self, Particles *group, SoultreeNode *attach,
                                      const Vec4 *offset);                      /* 0x0019aaf0 */
void  ParticleEmitter_SetPosition(ParticleEmitter *self, const Vec4 *p);        /* 0x0019ab90 */
void  ParticleEmitter_Stop(ParticleEmitter *self);                              /* 0x0019abe0 */
int   ParticleEmitter_LoadFile(ParticleEmitter *self, const char *path);        /* 0x0019ad00 */
int   ParticleEmitter_LoadConfig(ParticleEmitter *self, ParameterBlock *pb);    /* 0x0019ad90 */
void  ParticleEmitter_Copy(ParticleEmitter *self, const ParticleEmitter *src, s32 withPos); /* 0x0019b550 */

/* MassParticleEmitter (vtable 0x453f30 : ParticleEmitter, 0x840 B): emits
   emitRate particles a second (at least minPerFrame a frame) along the
   path moved, at emitVelocity scaled per particle by a jitter table, with
   sizes from a random table */
typedef struct MassParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    Vec4        emitVelocity;       /* +0x220 */
    Vec4        jitter[0x20];       /* +0x230 x, y, z from 0.5 to 1.5 */
    s32         sizeIndex;          /* +0x430 into sizes */
    s32         jitterIndex;        /* +0x434 into jitter (wraps past 0x20) */
    float       sizes[0x100];       /* +0x438 0 to 0.25 */
    float       carry;              /* +0x838 time owed to the next frame's count */
    u8          pad83c[4];
} MassParticleEmitter;

MassParticleEmitter *MassParticleEmitter_ctor(MassParticleEmitter *self, int active); /* 0x0019b7d0 */
MassParticleEmitter *MassParticleEmitter_dtor(MassParticleEmitter *self, short flag); /* 0x0019b980 */
int   MassParticleEmitter_Tick(MassParticleEmitter *self, float dt);            /* 0x0019b9e0 */
void  MassParticleEmitter_Stop(MassParticleEmitter *self);                      /* 0x0019bf60 */
void  MassParticleEmitter_Copy(MassParticleEmitter *self, const MassParticleEmitter *src,
                               s32 withPos);                                    /* 0x0019bf70 */

/* SmokeParticleEmitter (vtable 0x453e90 : ParticleEmitter, 0x280 B): emits
   as it moves, more, bigger and longer lived the faster; the particles
   start along the path moved, at velocity turned to the path (side, up,
   along) plus noise */
typedef struct SmokeParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    float       carry;              /* +0x220 the part of a particle owed */
    float       rateScale;          /* +0x224 (1) */
    float       minInitialSize;     /* +0x228 "MinimumInitialSize" (0) */
    float       maxInitialSize;     /* +0x22c "MaximumInitialSize" (5) */
    float       sizeToSpeed;        /* +0x230 "InitialSizeToSpeedRatio" (0.01) */
    float       minLife;            /* +0x234 "MinimumLife" (500) */
    float       maxLife;            /* +0x238 "MaximumLife" (3500) */
    float       minPercentLife;     /* +0x23c "MinimumPercentLife" (0.5) */
    float       percentLifeConvergence; /* +0x240 "MinimumPercentLifeConvergance" (1) */
    float       lifeToSpeed;        /* +0x244 "LifeToSpeedRatio" (5) */
    float       initialPercentAge;  /* +0x248 "InitialPercentAge" (0) */
    float       minEmitRate;        /* +0x24c "MinimumEmitRate" (0) */
    float       maxEmitRate;        /* +0x250 "MaximumEmitRate" (10; ctor 1) */
    float       particlesToDistance; /* +0x254 "ParticlesToDistanceRatio" (0.01) */
    float       particlesToSpeed;   /* +0x258 "ParticlesToSpeedRatio" (0) */
    float       minEmissionSpeed;   /* +0x25c "MinimumEmissionSpeed" (0; ctor 25) */
    Vec4        minVelocityNoise;   /* +0x260 "MinimumVelocityNoise" */
    Vec4        maxVelocityNoise;   /* +0x270 "MaximumVelocityNoise" */
} SmokeParticleEmitter;

SmokeParticleEmitter *SmokeParticleEmitter_ctor(SmokeParticleEmitter *self, int active); /* 0x0019bfe0 */
SmokeParticleEmitter *SmokeParticleEmitter_dtor(SmokeParticleEmitter *self, short flag); /* 0x0019c0c0 */
SmokeParticleEmitter *SmokeParticleEmitter_Setup(SmokeParticleEmitter *self, Particles *group,
                                                 const char *name, SoultreeNode *attach,
                                                 const Vec4 *offset);           /* 0x0019c120 */
int   SmokeParticleEmitter_Tick(SmokeParticleEmitter *self, float dt);          /* 0x0019c200 */
int   SmokeParticleEmitter_LoadConfig(SmokeParticleEmitter *self, ParameterBlock *pb); /* 0x0019cbb0 */

/* DustParticleEmitter (vtable 0x453df0 : ParticleEmitter, 0x230 B): a
   dust trail; size, life and count grow with the speed, at most 4
   particles a frame */
typedef struct DustParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    float       sizeScale;          /* +0x220 SetPositionScale (0: 1) */
    float       carry;              /* +0x224 the part of a particle owed */
    u8          pad228[8];
} DustParticleEmitter;

DustParticleEmitter *DustParticleEmitter_ctor(DustParticleEmitter *self, int active); /* 0x0019ce10 */
DustParticleEmitter *DustParticleEmitter_dtor(DustParticleEmitter *self, short flag); /* 0x0019ce50 */
DustParticleEmitter *DustParticleEmitter_Setup(DustParticleEmitter *self, Particles *group,
                                               const char *name, SoultreeNode *attach,
                                               const Vec4 *offset);             /* 0x0019ceb0 */
void  DustParticleEmitter_SetPositionScale(DustParticleEmitter *self, float sizeScale,
                                           const Vec4 *p);                      /* 0x0019cfd0 */
int   DustParticleEmitter_Tick(DustParticleEmitter *self, float dt);            /* 0x0019d020 */
int   DustParticleEmitter_LoadConfig(DustParticleEmitter *self, ParameterBlock *pb); /* 0x0019d5c0 */

/* SparkParticleEmitter (vtable 0x453d50 : ParticleEmitter, 0x260 B): a
   burst of short lived sparks at the emitter, each at its velocity plus a
   random vector of the range */
typedef struct SparkParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    s32         movingEmitter;      /* +0x220 "MovingEmitter" (1): fewer below speed 5 */
    u8          pad224[0xc];
    Vec4        minRange;           /* +0x230 "MinRange" (-1, 0, -1) */
    Vec4        maxRange;           /* +0x240 "MaxRange" (1, 0, 1) */
    float       carry;              /* +0x250 the part of a particle owed */
    u8          pad254[0xc];
} SparkParticleEmitter;

SparkParticleEmitter *SparkParticleEmitter_ctor(SparkParticleEmitter *self, int active); /* 0x0019d640 */
SparkParticleEmitter *SparkParticleEmitter_dtor(SparkParticleEmitter *self, short flag); /* 0x0019d6a0 */
SparkParticleEmitter *SparkParticleEmitter_Setup(SparkParticleEmitter *self, Particles *group,
                                                 const char *name, SoultreeNode *attach,
                                                 const Vec4 *offset);           /* 0x0019d700 */
int   SparkParticleEmitter_Tick(SparkParticleEmitter *self, float dt);          /* 0x0019d870 */
int   SparkParticleEmitter_LoadConfig(SparkParticleEmitter *self, ParameterBlock *pb); /* 0x0019dde0 */

/* FireParticleEmitter (vtable 0x453cb0 : ParticleEmitter, 0x250 B):
   flames spread about the last position, each on a frame set (one of
   three, or the forced ones), rising; the faster the emitter, the older
   they start */
typedef struct FireParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    Vec4        minRange;           /* +0x220 "MinRange" (-1, 0, -1): the spread in x and z */
    Vec4        maxRange;           /* +0x230 "MaxRange" (1, 0, 1) */
    float       riseSpeed;          /* +0x240 the config's Velocity y (10) */
    float       carry;              /* +0x244 the part of a particle owed */
    s32         applySpreadToVelocity; /* +0x248 "ApplySpreadToVelocity" (1): a random rise */
    u8          pad24c[4];
} FireParticleEmitter;

FireParticleEmitter *FireParticleEmitter_ctor(FireParticleEmitter *self, int active); /* 0x0019dee0 */
FireParticleEmitter *FireParticleEmitter_dtor(FireParticleEmitter *self, short flag); /* 0x0019df40 */
FireParticleEmitter *FireParticleEmitter_Setup(FireParticleEmitter *self, Particles *group,
                                               const char *name, SoultreeNode *attach,
                                               const Vec4 *offset);             /* 0x0019dfa0 */
int   FireParticleEmitter_Tick(FireParticleEmitter *self, float dt);            /* 0x0019e150 */
int   FireParticleEmitter_LoadConfig(FireParticleEmitter *self, ParameterBlock *pb); /* 0x0019e7e0 */

/* ExplosionParticleEmitter (vtable 0x453c10 : ParticleEmitter, 0x250 B;
   Fire's layout): a burst spread about the emitter, on one of two frame
   sets (animated) or any frame of the set; a one shot burst is not cut
   short by Stop */
typedef struct ExplosionParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    Vec4        minRange;           /* +0x220 "MinRange" (-1, 0, -1): the spread in x and z */
    Vec4        maxRange;           /* +0x230 "MaxRange" (1, 0, 1) */
    float       riseSpeed;          /* +0x240 the config's Velocity y (10) */
    float       carry;              /* +0x244 the part of a particle owed */
    s32         applySpreadToVelocity; /* +0x248 "ApplySpreadToVelocity" (1): a random rise */
    u8          pad24c[4];
} ExplosionParticleEmitter;

ExplosionParticleEmitter *ExplosionParticleEmitter_ctor(ExplosionParticleEmitter *self,
                                                        int active);            /* 0x0019e8f0 */
ExplosionParticleEmitter *ExplosionParticleEmitter_dtor(ExplosionParticleEmitter *self,
                                                        short flag);            /* 0x0019e950 */
ExplosionParticleEmitter *ExplosionParticleEmitter_Setup(ExplosionParticleEmitter *self,
                                                         Particles *group, const char *name,
                                                         SoultreeNode *attach,
                                                         const Vec4 *offset);   /* 0x0019e9b0 */
int   ExplosionParticleEmitter_Tick(ExplosionParticleEmitter *self, float dt);  /* 0x0019eb60 */
int   ExplosionParticleEmitter_LoadConfig(ExplosionParticleEmitter *self,
                                          ParameterBlock *pb);                  /* 0x0019f1f0 */
void  ExplosionParticleEmitter_Stop(ExplosionParticleEmitter *self);            /* 0x0019f300 */

/* FireworkParticleEmitter (vtable 0x453b70 : ParticleEmitter, 0x270 B):
   rockets thrown at the emitter's velocity plus a random vector, each a
   stream of segments along its flight, thicker toward the head, the tail
   shorter lived; on the CPU particles or the VU ones */
typedef struct FireworkParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    float       minStreamLength;    /* +0x220 "MinStreamLength" (3): segments */
    float       maxStreamLength;    /* +0x224 "MaxStreamLength" (5) */
    float       separation;         /* +0x228 "ParticleSeparationFactor" (1.5): segment step per size */
    float       tailLifeModifier;   /* +0x22c "TailLifeModifier" (0.6) */
    float       tailThickness;      /* +0x230 "TailThickness" (1): particles per segment */
    float       headThickness;      /* +0x234 "HeadThickness" (2) */
    s32         superbrightHead;    /* +0x238 "SuperbrightHead" (1): one more at the head */
    s32         movingEmitter;      /* +0x23c "MovingEmitter" (0): shorter below speed 20 */
    Vec4        minRange;           /* +0x240 "MinRange" (-1, 0, -1) */
    Vec4        maxRange;           /* +0x250 "MaxRange" (1, 0, 1) */
    s32         useGpuParticles;    /* +0x260 "UseGpuParticles" (0) */
    u8          pad264[0xc];
} FireworkParticleEmitter;

FireworkParticleEmitter *FireworkParticleEmitter_ctor(FireworkParticleEmitter *self,
                                                      int active);              /* 0x0019f360 */
FireworkParticleEmitter *FireworkParticleEmitter_dtor(FireworkParticleEmitter *self,
                                                      short flag);              /* 0x0019f3c0 */
FireworkParticleEmitter *FireworkParticleEmitter_Setup(FireworkParticleEmitter *self,
                                                       Particles *group, const char *name,
                                                       SoultreeNode *attach,
                                                       const Vec4 *offset);     /* 0x0019f420 */
int   FireworkParticleEmitter_TickVu(FireworkParticleEmitter *self, float dt);  /* 0x0019f580 */
int   FireworkParticleEmitter_Tick(FireworkParticleEmitter *self, float dt);    /* 0x001a0130 */
int   FireworkParticleEmitter_LoadConfig(FireworkParticleEmitter *self,
                                         ParameterBlock *pb);                   /* 0x001a0a70 */

/* FogParticleEmitter (vtable 0x453ad0 : ParticleEmitter, 0x270 B): fills
   a box about the emitter with ParticlesInVolume fog particles once (at
   LoadConfig), sized MinSize..MaxSize; they drift back and forth with the
   oscillation */
typedef struct FogParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    Vec4        minRange;           /* +0x220 "MinRange" (-1, 0, -1): the box about the emitter */
    Vec4        maxRange;           /* +0x230 "MaxRange" (1, 0, 1) */
    float       minSize;            /* +0x240 "MinSize" (initialSize) */
    float       maxSize;            /* +0x244 "MaxSize" (initialSize) */
    float       fadeDist2;          /* +0x248 "DistanceToFade" (200), squared */
    float       invFadeDist2;       /* +0x24c 1 / fadeDist2 (-1 without a config) */
    float       particlesInVolume;  /* +0x250 "ParticlesInVolume" (100) */
    float       oscillationSpeed;   /* +0x254 "OscillationSpeed" (10; -1: still): a half swing's time */
    float       oscillationTime;    /* +0x258 -speed .. speed */
    float       oscillationMagnitude; /* +0x25c "OscillationMagnitude" (1): the drift's speed */
    float       oscillation;        /* +0x260 time / speed, -1 .. 1 */
    u8          oscFlags;           /* +0x264 FOG_RISING */
    u8          pad265[0xb];
} FogParticleEmitter;

#define FOG_RISING              0x01    /* the oscillation time grows */

FogParticleEmitter *FogParticleEmitter_ctor(FogParticleEmitter *self, int active); /* 0x001a0c50 */
FogParticleEmitter *FogParticleEmitter_dtor(FogParticleEmitter *self, short flag); /* 0x001a0ca0 */
FogParticleEmitter *FogParticleEmitter_Setup(FogParticleEmitter *self, Particles *group,
                                             const char *name, SoultreeNode *attach,
                                             const Vec4 *offset);               /* 0x001a0d00 */
int   FogParticleEmitter_Tick(FogParticleEmitter *self, float dt);              /* 0x001a0f30 */
int   FogParticleEmitter_LoadConfig(FogParticleEmitter *self, ParameterBlock *pb); /* 0x001a1070 */
void  FogParticleEmitter_Stop(FogParticleEmitter *self);                        /* 0x001a1280 */
void  FogParticleEmitter_Fill(FogParticleEmitter *self);                        /* 0x001a12e0 */

/* SnowParticleEmitter (vtable 0x453a30 : ParticleEmitter, 0x260 B): snow
   flakes on the group's VU particles, at the emitter's height, spread
   about it along their velocity (the emitter's plus a random vector of
   the range), random numbers from a shared table */
typedef struct SnowParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    s32         movingEmitter;      /* +0x220 "MovingEmitter" (1) */
    u8          pad224[0xc];
    Vec4        minRange;           /* +0x230 "MinRange" (-1, 0, -1) */
    Vec4        maxRange;           /* +0x240 "MaxRange" (1, 0, 1) */
    float       spread;             /* +0x250 "EmitterSpread" (1): the start along the velocity */
    u8          pad254[0xc];
} SnowParticleEmitter;

SnowParticleEmitter *SnowParticleEmitter_ctor(SnowParticleEmitter *self, int active); /* 0x001a1910 */
SnowParticleEmitter *SnowParticleEmitter_dtor(SnowParticleEmitter *self, short flag); /* 0x001a1970 */
SnowParticleEmitter *SnowParticleEmitter_Setup(SnowParticleEmitter *self, Particles *group,
                                               const char *name, SoultreeNode *attach,
                                               const Vec4 *offset);             /* 0x001a19d0 */
int   SnowParticleEmitter_Tick(SnowParticleEmitter *self, float dt);            /* 0x001a1ba0 */
int   SnowParticleEmitter_LoadConfig(SnowParticleEmitter *self, ParameterBlock *pb); /* 0x001a1fa0 */

#endif
