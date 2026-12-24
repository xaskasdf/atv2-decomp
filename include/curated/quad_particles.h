/* quad_particles.h - the quad's particle system and emitters (TU
 * QuadzillaParticleManager.cpp, 0x1d9320-0x1dc90f), for the curated TUs:
 * the dust behind the rear tires, the dirt chunks and spray thrown by the
 * wheels, the exhaust smoke, and the water spray and splash (drawn by the
 * group's VU particles). The quad (AnimatedQuadVehicle) makes and feeds
 * them.
 */
#ifndef CURATED_QUAD_PARTICLES_H
#define CURATED_QUAD_PARTICLES_H

#include "curated/particle_emitter.h"   /* ParticleEmitter, MassParticleEmitter, Particles */

extern float g_quadRandom[16];          /* 0x004a6f10 0 .. 1, filled by the first water spray */

/* QuadzillaParticleManager (vtable 0x455d40 : Particles, 0x1f0 B): the
   quad's particle system, drawn only in its viewport */
typedef struct QuadzillaParticleManager {
    Particles   base;               /* +0x000 (0x1e0 B, 16-aligned) */
    s32         viewport;           /* +0x1e0 drawn in (-1: any) */
    u8          pad1e4[0xc];
} QuadzillaParticleManager;

QuadzillaParticleManager *QuadzillaParticleManager_ctor(QuadzillaParticleManager *self,
                                                        int active);           /* 0x001d9320 */
QuadzillaParticleManager *QuadzillaParticleManager_dtor(QuadzillaParticleManager *self,
                                                        short flag);           /* 0x001d9360 */
Particles *QuadzillaParticleManager_Init(QuadzillaParticleManager *self, const char *texture,
                                         s32 capacity, s32 viewport);          /* 0x001d93c0 */

/* QuadRearTireDustParticleEmitter (vtable 0x455ca0 : ParticleEmitter,
   0x250 B): the dust behind a rear tire, more, bigger and longer lived the
   faster it moves, swaying along dir */
typedef struct QuadRearTireDustParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    float       field_220;          /* +0x220 SetSurface's (3; not read here) */
    float       maxLife;            /* +0x224 the config's life (1000) */
    s32         surface;            /* +0x228 the frame set's: Particles.frameSets[surface] */
    u8          pad22c[4];
    Vec4        dir;                /* +0x230 the sway's (1, 0, 1) */
    float       angle;              /* +0x240 the sway's phase, 0 .. 2 pi */
    u8          pad244[0xc];
} QuadRearTireDustParticleEmitter;

QuadRearTireDustParticleEmitter *QuadRearTireDustParticleEmitter_ctor(
    QuadRearTireDustParticleEmitter *self, int active);                         /* 0x001d9430 */
QuadRearTireDustParticleEmitter *QuadRearTireDustParticleEmitter_dtor(
    QuadRearTireDustParticleEmitter *self, short flag);                         /* 0x001d9500 */
QuadRearTireDustParticleEmitter *QuadRearTireDustParticleEmitter_Init(
    QuadRearTireDustParticleEmitter *self, Particles *group, SoultreeNode *attach,
    const Vec4 *offset, const Vec4 *dir);                                       /* 0x001d9560 */
void  QuadRearTireDustParticleEmitter_Copy(QuadRearTireDustParticleEmitter *self,
                                           const QuadRearTireDustParticleEmitter *src,
                                           s32 withPos);                        /* 0x001d9700 */
void  QuadRearTireDustParticleEmitter_SetSurface(QuadRearTireDustParticleEmitter *self,
                                                 const Vec4 *pos, s32 surface, float f); /* 0x001d9840 */

/* QuadDirtChunkParticleEmitter (vtable 0x455c00 : MassParticleEmitter,
   0x850 B) and QuadDirtSprayParticleEmitter (vtable 0x455b60, the same):
   the clods and spray off the wheels, their frames by the surface */
typedef struct QuadDirtParticleEmitter {
    MassParticleEmitter base;       /* +0x000 */
    s32         surface;            /* +0x840 the frame set's: 18 (chunks) or 10 (spray) + it */
    u8          pad844[0xc];
} QuadDirtParticleEmitter;

QuadDirtParticleEmitter *QuadDirtChunkParticleEmitter_ctor(QuadDirtParticleEmitter *self,
                                                           int active);         /* 0x001d9f10 */
QuadDirtParticleEmitter *QuadDirtChunkParticleEmitter_dtor(QuadDirtParticleEmitter *self,
                                                           short flag);         /* 0x001da120 */
void  QuadDirtChunkParticleEmitter_SetSurface(QuadDirtParticleEmitter *self, const Vec4 *pos,
                                              s32 surface);                     /* 0x001da200 */
QuadDirtParticleEmitter *QuadDirtSprayParticleEmitter_ctor(QuadDirtParticleEmitter *self,
                                                           int active);         /* 0x001da380 */
QuadDirtParticleEmitter *QuadDirtSprayParticleEmitter_dtor(QuadDirtParticleEmitter *self,
                                                           short flag);         /* 0x001da550 */
void  QuadDirtSprayParticleEmitter_SetSurface(QuadDirtParticleEmitter *self, const Vec4 *pos,
                                              s32 surface);                     /* 0x001da630 */

/* QuadSmokeParticleEmitter (vtable 0x455ac0 : ParticleEmitter, 0x660 B):
   exhaust puffs, emitted for puffTime after each Puff along the path moved
   (or 200 a second at fixedVelocity, or 5 a frame in a burst) */
typedef struct QuadSmokeParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    s32         puffing;            /* +0x220 Puff .. timeLeft out */
    s32         burst;              /* +0x224 5 a frame (set by the quad) */
    float       puffTime;           /* +0x228 0.25 */
    float       timeLeft;           /* +0x22c */
    float       growths[0x100];     /* +0x230 1 to 3 (LoadConfig: 1 to 1 + growth) */
    s32         growthIndex;        /* +0x630 into growths */
    u8          pad634[0xc];
    Vec4        fixedVelocity;      /* +0x640 */
    s32         useFixed;           /* +0x650 (set by the quad) */
    u8          pad654[0xc];
} QuadSmokeParticleEmitter;

QuadSmokeParticleEmitter *QuadSmokeParticleEmitter_ctor(QuadSmokeParticleEmitter *self,
                                                        int active);            /* 0x001da7b0 */
QuadSmokeParticleEmitter *QuadSmokeParticleEmitter_dtor(QuadSmokeParticleEmitter *self,
                                                        short flag);            /* 0x001da930 */
void  QuadSmokeParticleEmitter_Puff(QuadSmokeParticleEmitter *self);            /* 0x001dadd0 */

/* QuadWaterSprayParticleEmitter (vtable 0x455a20 : ParticleEmitter,
   0x290 B): a fan of VU particles thrown from a ring about origin, the
   fan's middle turned against dir */
typedef struct QuadWaterSprayParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    s32         ringIndex;          /* +0x220 into the ring of 120 directions */
    s32         randIndex;          /* +0x224 into the 16 random scales */
    s32         firstCell;          /* +0x228 the texture's cells picked from (0) */
    s32         lastCell;           /* +0x22c (15) */
    s32         ringStep;           /* +0x230 (5): 90 / it particles a frame, it apart */
    u8          pad234[0xc];
    Vec4        origin;             /* +0x240 SetSpray's */
    Vec4        dir;                /* +0x250 SetSpray's, up to twice it with the speed */
    u8          pad260[8];
    float       spread;             /* +0x268 6: the speed out of the ring */
    float       rise;               /* +0x26c the speed up: 12 x 0.25 .. 0.5 */
    u8          pad270[4];
    float       radius;             /* +0x274 SetSpray's: the ring's */
    u8          pad278[8];
    Vec4        color;              /* +0x280 the scene's light */
} QuadWaterSprayParticleEmitter;

QuadWaterSprayParticleEmitter *QuadWaterSprayParticleEmitter_ctor(
    QuadWaterSprayParticleEmitter *self, int active);                           /* 0x001daed0 */
QuadWaterSprayParticleEmitter *QuadWaterSprayParticleEmitter_dtor(
    QuadWaterSprayParticleEmitter *self, short flag);                           /* 0x001db290 */
void  QuadWaterSprayParticleEmitter_SetSpray(QuadWaterSprayParticleEmitter *self,
                                             const Vec4 *origin, const Vec4 *dir,
                                             const Vec4 *vel, float radius);   /* 0x001db330 */
void  QuadWaterSprayParticleEmitter_SetLook(QuadWaterSprayParticleEmitter *self, s32 firstCell,
                                            s32 lastCell, s32 ringStep);       /* 0x001db490 */

/* QuadWaterSplashParticleEmitter (vtable 0x455980 : ParticleEmitter,
   0x280 B): a ring of VU particles for duration after a Splash, fewer as
   it ends */
typedef struct QuadWaterSplashParticleEmitter {
    ParticleEmitter base;           /* +0x000 */
    s32         ringIndex;          /* +0x220 into the ring of 1024 directions */
    u8          pad224[0xc];
    Vec4        origin;             /* +0x230 */
    Vec4        velocity;           /* +0x240 half the quad's, y 0 */
    Vec4        color;              /* +0x250 the scene's light */
    float       time;               /* +0x260 since the Splash */
    float       duration;           /* +0x264 0.2 */
    float       invDuration;        /* +0x268 */
    float       riseScale;          /* +0x26c 0.5 (overridden) */
    float       spread;             /* +0x270 the speed out of the ring */
    float       rise;               /* +0x274 the speed up */
    float       radius;             /* +0x278 the ring's */
    s32         active;             /* +0x27c */
} QuadWaterSplashParticleEmitter;

QuadWaterSplashParticleEmitter *QuadWaterSplashParticleEmitter_ctor(
    QuadWaterSplashParticleEmitter *self, int active);                          /* 0x001dbe10 */
QuadWaterSplashParticleEmitter *QuadWaterSplashParticleEmitter_dtor(
    QuadWaterSplashParticleEmitter *self, short flag);                          /* 0x001dc040 */
void  QuadWaterSplashParticleEmitter_Splash(QuadWaterSplashParticleEmitter *self,
                                            const Vec4 *pos, const Vec4 *vel, float scale); /* 0x001dc0a0 */

#endif /* CURATED_QUAD_PARTICLES_H */
