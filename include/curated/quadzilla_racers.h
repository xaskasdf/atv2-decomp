/* quadzilla_racers.h - the event's quads and riders (TU QuadzillaRacers.cpp,
 * 0x1f6120-0x1fa13f), for the curated TUs: QuadzillaRacers loads each
 * racer's rider and quad, places them on the grid, records them for the
 * replays and keeps the riders posed.
 */
#ifndef CURATED_QUADZILLA_RACERS_H
#define CURATED_QUADZILLA_RACERS_H

#include "curated/game_object.h"
#include "curated/input_device.h"       /* InputAxisBinding */

#ifndef CURATED_VEC4_DEFINED
#define CURATED_VEC4_DEFINED
typedef struct Vec4 {
    float x, y, z, w;
#ifdef __MWERKS__
    /* the original's vector assignment: one 128-bit copy (lq/sq) */
    struct Vec4 &operator=(const struct Vec4 &o)
    {
        typedef unsigned int Q __attribute__((mode(TI)));

        *(Q *)this = *(const Q *)&o;
        return *this;
    }
#endif
}
#if defined(__MWERKS__) && defined(CURATED_VEC4_ALIGNED)
__attribute__((aligned(16)))           /* the original type (by-value copies: lq/sq block moves); a
                                          TU opts in: structs such as CollisionObject (0xc8 B) hold
                                          another, unaligned 4-float type our headers call Vec4 too */
#endif
Vec4;
#include "curated/vec4_arg.h"
#endif

struct QuadzillaEvent;
struct QuadzillaScene;
struct QuadzillaVehicle;
struct Terrain;

/* QuadzillaRacers (vtable 0x456660 : GameObject, 0xc0 B) */
typedef struct QuadzillaRacers {
    GameObject  base;               /* +0x00 */
    struct QuadzillaEvent *event;   /* +0x30 Init's */
    struct QuadzillaVehicle **vehicles; /* +0x34 [count] */
    struct QuadzillaVehicle **ghosts; /* +0x38 [count] settings mode 2: a local player's
                                       copy the replay drives (else NULL) */
    void      **riders;             /* +0x3c [count] QuadzillaRider (a Character) */
    void      **ghostRiders;        /* +0x40 [count] the ghosts' (mode 2) */
    InputAxisBinding *steer[4];     /* +0x44 a local pad's axis 0 (-1 .. 1): the rider's steer */
    InputAxisBinding *lean[4];      /* +0x54 axis 1 (-1 .. 1): the rider's lean */
    InputAxisBinding *turn[4];      /* +0x64 axis 2 (-2 .. 2) */
    InputAxisBinding *tilt[4];      /* +0x74 axis 5 (-2 .. 2) */
    s32         field_84;           /* +0x84 1 */
    s32         count;              /* +0x88 the racers */
    s32         field_8c;           /* +0x8c */
    s32         field_90;           /* +0x90 */
    s32         field_94;           /* +0x94 */
    u8          pad98[0x14];
    float       dt;                 /* +0xac Tick's: the riders posed with it */
    s32         field_b0;           /* +0xb0 0 */
    s32         plateMaterial;      /* +0xb4 "quadnumberplate"'s material (-1): the number
                                       put on it */
    s32        *grid;               /* +0xb8 [count] a racer's place on the grid, from 1
                                       (shuffled offline) */
    u8          padbc[4];
} QuadzillaRacers;

/* a replay of a lap read back (QuadzillaRacers_SetReplay) */
typedef struct RacerReplay {
    s32         field_0;            /* +0x0 */
    float       lapTime;            /* +0x4 */
    u32         size;               /* +0x8 */
    s8          data[4];            /* +0xc the recorders' (size B) */
} RacerReplay;

QuadzillaRacers *QuadzillaRacers_ctor(QuadzillaRacers *self);                   /* 0x001f6120 */
QuadzillaRacers *QuadzillaRacers_dtor(QuadzillaRacers *self, short flag);       /* 0x001f61e0 */
QuadzillaRacers *QuadzillaRacers_Init(QuadzillaRacers *self, struct QuadzillaEvent *event,
                                      struct QuadzillaScene *scene, struct Terrain *terrain,
                                      s32 count);                               /* 0x001f6350 */
void  QuadzillaRacers_EnableColor(QuadzillaRacers *self);                       /* 0x001f6590 */
void  QuadzillaRacers_AddToReplay(QuadzillaRacers *self, struct QuadzillaVehicle *src,
                                  struct QuadzillaVehicle *dst, s32 i);         /* 0x001f6640 */
int   QuadzillaRacers_Load(QuadzillaRacers *self, struct QuadzillaEvent *event,
                           struct QuadzillaScene *scene, struct Terrain *terrain); /* 0x001f6c60 */
void  QuadzillaRacers_SetNumbers(QuadzillaRacers *self, s32 i);                 /* 0x001f7ad0 */
void  QuadzillaRacers_SetRiderMaterials(QuadzillaRacers *self, s32 i);          /* 0x001f7be0 */
void  QuadzillaRacers_ApplyRiderMaterials(QuadzillaRacers *self, void *rider, s32 i); /* 0x001f7c90 */
void  QuadzillaRacers_Unfade(QuadzillaRacers *self);                            /* 0x001f7eb0 */
int   QuadzillaRacers_Tick(QuadzillaRacers *self, float dt);                    /* 0x001f7fa0 */
int   QuadzillaRacers_PrepareGeom(QuadzillaRacers *self);                       /* 0x001f7fb0 */
int   QuadzillaRacers_ResetToStart(QuadzillaRacers *self, struct QuadzillaEvent *event,
                                   s32 hold);                                   /* 0x001f80e0 */
void  QuadzillaRacers_StartPosition(QuadzillaRacers *self, Vec4 *pos, Vec4 *dir,
                                    struct QuadzillaEvent *event, s32 slot,
                                    struct Terrain *terrain);                   /* 0x001f8410 */
void  QuadzillaRacers_AveragePose(QuadzillaRacers *self, Vec4 *pos, Vec4 *fwd); /* 0x001f8ee0 */
int   QuadzillaRacers_CreateGhostRiders(QuadzillaRacers *self);                 /* 0x001f9090 */
struct QuadzillaVehicle *QuadzillaRacers_CreateGhost(QuadzillaRacers *self, s32 i); /* 0x001f9170 */
void *QuadzillaRacers_CreateRider(QuadzillaRacers *self, struct QuadzillaScene *scene,
                                  struct QuadzillaEvent *event, s32 i);         /* 0x001f9280 */
struct QuadzillaVehicle *QuadzillaRacers_CreateVehicle(QuadzillaRacers *self,
                                                       struct QuadzillaScene *scene,
                                                       struct Terrain *terrain,
                                                       Vec4Arg pos, Vec4Arg dir,
                                                       struct QuadzillaEvent *event,
                                                       s32 quad, s32 i); /* 0x001f9690 */
void  QuadzillaRacers_NearestAhead(QuadzillaRacers *self, struct QuadzillaVehicle *quad,
                                   struct QuadzillaVehicle **out, float *dist,
                                   const Vec4 *dir);                            /* 0x001f9d50 */
void  QuadzillaRacers_DeactivateAll(QuadzillaRacers *self);                     /* 0x001f9e90 */
void  QuadzillaRacers_ActivateAll(QuadzillaRacers *self);                       /* 0x001f9f60 */
void  QuadzillaRacers_SetReplay(QuadzillaRacers *self, RacerReplay *replay);    /* 0x001fa020 */

#endif /* CURATED_QUADZILLA_RACERS_H */
