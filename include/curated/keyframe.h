/* keyframe.h - the key-frame controllers (TU KeyFrameController.cpp,
 * 0x1c7a40-0x1c9dbf), for the curated TUs: a time-sorted array of keys
 * giving a position or a rotation at any time.
 */
#ifndef CURATED_KEYFRAME_H
#define CURATED_KEYFRAME_H

#include "curated/psx_render.h"         /* Vec4, Mem_* */

#ifndef CURATED_VEC3_DEFINED
#define CURATED_VEC3_DEFINED
typedef struct Vec3 { float x, y, z; } Vec3;
#endif

/* PositionController (vtable 0x4551e0) and RotationController (vtable
   0x455150), and their subclasses: no BaseObject, the vptr at +0x10
   (0x18 B, allocated in arrays by MotionLibrary) */
typedef struct KeyFrameController {
    s32         field_0;            /* +0x00 0 */
    s32         interpolate;        /* +0x04 1: between the keys (else the key before) */
    s32         keyCount;           /* +0x08 */
    s32         capacity;           /* +0x0c */
    void      **vptr;               /* +0x10 */
    void       *keys;               /* +0x14 the subclass's keys, sorted by time */
} KeyFrameController;

/* a position key: LinearPositionController's (16 B) and
   BezierPositionController's, with the tangents of a Hermite curve
   (40 B) */
typedef struct LinearPosKey {
    float       time;               /* +0x00 */
    Vec3        pos;                /* +0x04 */
} LinearPosKey;

typedef struct BezierPosKey {
    float       time;               /* +0x00 */
    Vec3        pos;                /* +0x04 */
    Vec3        inTan;              /* +0x10 into this key */
    Vec3        outTan;             /* +0x1c out of it */
} BezierPosKey;

/* a rotation key: the time and a quaternion packed in 4 shorts
   (ShortAxisRotationController) or 4 bytes (ByteAxisRotationController) */
typedef struct ShortRotKey {
    float       time;               /* +0x0 */
    s16         q[4];               /* +0x4 */
} ShortRotKey;

typedef struct ByteRotKey {
    float       time;               /* +0x0 */
    u8          q[4];               /* +0x4 */
} ByteRotKey;

/* PositionController's slots (byte offsets from the vptr at +0x10) */
#define POS_SLOT_ADD_KEY        0x0c    /* 1 (t, const Vec3 *pos) */
#define POS_SLOT_ADD_TAN_KEY    0x10    /* 2 (t, pos, const Vec3 *inTan, const Vec3 *outTan) */
#define POS_SLOT_EVALUATE       0x14    /* 3 (t, Vec3 *out) */
#define POS_SLOT_SET_KEY        0x18    /* 4 (i, pos, const float *time, inTan, outTan) */
#define POS_SLOT_GET_KEY        0x1c    /* 5 (i, Vec3 *pos, float *time, inTan, outTan) */
#define POS_SLOT_IS_DONE        0x20    /* 6 (t) */
#define POS_SLOT_RESERVE        0x24    /* 7 (n) */

/* RotationController's */
#define ROT_SLOT_ADD_KEY        0x0c    /* 1 (t, const Vec4 *q) */
#define ROT_SLOT_EVALUATE       0x10    /* 2 (t, Vec4 *out) */
#define ROT_SLOT_GET_KEY        0x14    /* 3 (i, float *time, Vec4 *q) */
#define ROT_SLOT_SET_KEY        0x18    /* 4 (i, const float *time, const Vec4 *q) */
#define ROT_SLOT_IS_DONE        0x1c    /* 5 (t) */
#define ROT_SLOT_RESERVE        0x20    /* 6 (n) */

KeyFrameController *PositionController_ctor(KeyFrameController *self);         /* 0x001c7a40 */
KeyFrameController *PositionController_dtor(KeyFrameController *self, short flag); /* 0x001c7a70 */
KeyFrameController *LinearPositionController_ctor(KeyFrameController *self);   /* 0x001c7ac0 */
KeyFrameController *LinearPositionController_dtor(KeyFrameController *self, short flag); /* 0x001c7b00 */
KeyFrameController *BezierPositionController_ctor(KeyFrameController *self);   /* 0x001c7c00 */
KeyFrameController *BezierPositionController_dtor(KeyFrameController *self, short flag); /* 0x001c7c40 */
KeyFrameController *RotationController_ctor(KeyFrameController *self);         /* 0x001c7d50 */
KeyFrameController *RotationController_dtor(KeyFrameController *self, short flag); /* 0x001c7d80 */
KeyFrameController *ByteAxisRotationController_ctor(KeyFrameController *self); /* 0x001c7dd0 */
KeyFrameController *ByteAxisRotationController_dtor(KeyFrameController *self, short flag); /* 0x001c7e10 */
KeyFrameController *ShortAxisRotationController_ctor(KeyFrameController *self); /* 0x001c7e90 */
KeyFrameController *ShortAxisRotationController_dtor(KeyFrameController *self, short flag); /* 0x001c7ed0 */

#endif /* CURATED_KEYFRAME_H */
