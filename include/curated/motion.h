/* motion.h - Motion and MotionLibrary (TU MotionLibrary.cpp,
 * 0x1c9dc0-0x1cb7df), for the curated TUs: a motion is a set of
 * key-frame position and rotation tracks loaded from a .MOT file; the
 * library (g_motionLibrary) shares them by name, counting references.
 */
#ifndef CURATED_MOTION_H
#define CURATED_MOTION_H

#include "curated/keyframe.h"

/* Motion (0x4c B, no vtable) */
typedef struct Motion {
    char       *name;               /* +0x00 */
    KeyFrameController *linearPos;  /* +0x04 new LinearPositionController[posCount] */
    KeyFrameController *bezierPos;  /* +0x08 new BezierPositionController[posCount] */
    KeyFrameController *byteRots;   /* +0x0c new ByteAxisRotationController[rotCount] */
    KeyFrameController *shortRots;  /* +0x10 new ShortAxisRotationController[rotCount] */
    KeyFrameController **positions; /* +0x14 posCount, into linearPos or bezierPos */
    KeyFrameController **rotations; /* +0x18 rotCount, into byteRots or shortRots */
    s32         posCount;           /* +0x1c */
    s32         rotCount;           /* +0x20 */
    u8          looping : 1;        /* +0x24 bit 0 */
    u8          interpolatePosition : 1; /* bit 1 */
    u8          interpolateRotation : 1; /* bit 2 */
    s32         rotType;            /* +0x28 MOTION_ROT_* */
    s32         posType;            /* +0x2c MOTION_POS_* (1 at first) */
    s32         fps;                /* +0x30 */
    s32         frameCount;         /* +0x34 */
    float       duration;           /* +0x38 */
    float       transitionTime;     /* +0x3c */
    s32         refCount;           /* +0x40 */
    s32         nameCount;          /* +0x44 the names in a version 3 file */
    char      **names;              /* +0x48 */
} Motion;

#define MOTION_ROT_BYTE_AXIS    0       /* "BYTEAXIS" */
#define MOTION_ROT_SHORT_AXIS   1       /* "SHORTAXIS" */
#define MOTION_POS_LINEAR       0       /* "LINEAR" */
#define MOTION_POS_BEZIER       1       /* "BEZIER" */

/* MotionLibrary (0x1c B) */
typedef struct MotionLibrary {
    s32         count;              /* +0x00 */
    s32         memUsed;            /* +0x04 sizeof(Motion) per motion loaded */
    s32         field_8;            /* +0x08 0 */
    s32         field_c;            /* +0x0c 0 */
    s32         keepLoaded;         /* +0x10 non-zero: released motions stay */
    s32         field_14;           /* +0x14 1 */
    Motion    **motions;            /* +0x18 */
} MotionLibrary;

extern MotionLibrary *g_motionLibrary;                                          /* 0x004991f0 */

Motion *Motion_ctor(Motion *self);                                              /* 0x001c9dc0 */
Motion *Motion_dtor(Motion *self, short flag);                                  /* 0x001c9e30 */
int     Motion_IsPast(Motion *self, float t);                                   /* 0x001c9f90 */
MotionLibrary *MotionLibrary_ctor(MotionLibrary *self);                         /* 0x001ca670 */
int     MotionLibrary_Release(MotionLibrary *self, Motion *m);                  /* 0x001ca6a0 */
void    MotionLibrary_Add(MotionLibrary *self, Motion *m);                      /* 0x001cafc0 */
Motion *MotionLibrary_Find(MotionLibrary *self, const char *name, int unused);  /* 0x001cb030 */
int     MotionLibrary_Load(MotionLibrary *self, const char *path);              /* 0x001cb6a0 */

#endif /* CURATED_MOTION_H */
