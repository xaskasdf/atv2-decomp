/* tire_track.h - TireTrack (TU TireTrack.cpp, 0x31fc80-0x320d7f), for the
 * curated TUs: the marks a tire leaves, a ribbon of quads (two vertices a
 * point, the left and right of the tire's contact raised along the
 * ground's normal) drawn as strips of a PSXMesh, each strip 16 vertices,
 * reused round robin; the marks fade in and out by their alpha.
 */
#ifndef CURATED_TIRE_TRACK_H
#define CURATED_TIRE_TRACK_H

#include "curated/game_object.h"
#include "curated/collision_object.h"   /* Vec4 */

struct PSXMesh;
struct TireModel;

#define TIRETRACK_STRIP_VERTS   16

/* TireTrack (vtable 0x460050 : GameObject, 0xc0 B) */
typedef struct TireTrack {
    GameObject  base;               /* +0x00 */
    struct PSXMesh *mesh;           /* +0x30 its child */
    s32         stripCount;         /* +0x34 */
    s32         strip;              /* +0x38 the one being laid */
    s32         vertCount;          /* +0x3c laid in it */
    s32         restart;            /* +0x40 the next point starts a new ribbon (Break's) */
    s32         first;              /* +0x44 the strip's first pair is laid again at its second
                                       point (square to the ribbon) */
    s32         clear;              /* +0x48 the strips cleared at the next Render3D */
    u8          pad4c[4];
    Vec4        lastPos;            /* +0x50 the last point kept */
    Vec4        lastNormal;         /* +0x60 */
    Vec4        pos;                /* +0x70 this point */
    Vec4        normal;             /* +0x80 */
    Vec4        left;               /* +0x90 its vertices */
    Vec4        right;              /* +0xa0 */
    float       vAccum;             /* +0xb0 the texture's v along the strip */
    float       lift;               /* +0xb4 the marks above the ground (Init's) */
    u8          r, g, b;            /* +0xb8 the marks' colour */
    u8          padbb[5];
} TireTrack;

TireTrack *TireTrack_ctor(TireTrack *self, int active);                         /* 0x0031fc80 */
TireTrack *TireTrack_Init(TireTrack *self, const char *material, s32 strips, u32 color,
                          float lift);                                          /* 0x0031fd70 */
void  TireTrack_AddPoint(TireTrack *self, const Vec4 *at, const Vec4 *normal,
                         struct TireModel *tire, float halfWidth, float minDist,
                         float alpha);                                          /* 0x0031fed0 */
void  TireTrack_Break(TireTrack *self);                                         /* 0x00320bc0 */
void  TireTrack_Clear(TireTrack *self);                                         /* 0x00320c10 */
int   TireTrack_Render3D(TireTrack *self);                                      /* 0x00320ce0 */
TireTrack *TireTrack_dtor(TireTrack *self, short flag);                         /* 0x00320d20 */

#endif /* CURATED_TIRE_TRACK_H */
