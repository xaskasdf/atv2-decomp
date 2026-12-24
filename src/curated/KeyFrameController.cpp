/* KeyFrameController.cpp - curated reconstruction of TU
 * "KeyFrameController.cpp" (0x1c7a40-0x1c9dbf, asserts at 0x4259d0): the
 * key-frame controllers (see curated/keyframe.h). PositionController
 * (vtable 0x4551e0) has LinearPositionController (0x4551b0, 16-byte keys)
 * and BezierPositionController (0x455180, 40-byte keys with Hermite
 * tangents); RotationController (0x455150) has ByteAxisRotationController
 * (0x455120) and ShortAxisRotationController (0x4550f0), their quaternions
 * packed in 4 bytes or 4 shorts. LightFlare.cpp ends before it;
 * MotionLibrary.cpp follows at 0x1c9dc0 (the Motion ctor).
 *
 * Keys are kept sorted by time (a binary search finds a key's place; the
 * shift that makes room only works for appending, see
 * ShortRotKeys_Insert). Between two keys a position is their lerp or
 * Hermite curve and a rotation their slerp, flipped to the second key's
 * side; past the last key a position goes on along the last span and a
 * rotation stays; without interpolation (or with one key) it is the key
 * before.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/keyframe.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499170 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00499180 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00499190 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004991a0 (not used) */

extern void  ShortQuat_Pack(s16 *dst, const Vec4 *q);                           /* 0x001cbb90 */
extern void  ShortQuat_Unpack(const s16 *src, Vec4 *q);                         /* 0x001cbd90 */
extern void  ByteQuat_Pack(u8 *dst, const Vec4 *q);                             /* 0x001cb910 */
extern void  ByteQuat_Unpack(const u8 *src, Vec4 *q);                           /* 0x001cbb10 */
extern void  Quat_Slerp(const Vec4 *a, const Vec4 *b, Vec4 *out, float t);      /* 0x002f8650 */

static const char kFile[] = "KeyFrameController.cpp";

#define KFC_CALL(c, slot, T)    VIRTUAL_CALL((c), vptr, (slot), T)
#define KEY_TIME(keys, stride, i) (*(const float *)((const u8 *)(keys) + (i) * (stride)))

/* the index of the first key later than t: 0 with none, n past the last
   (a binary search) (inlined) */
template <class K>
static inline s32 Keys_Find(K *keys, s32 n, float t)
{
    s32 lo, hi, mid;

    if (n == 0)
        return 0;
    if (!(t < keys[n - 1].time))
        return n;
    if (t < keys[0].time)
        return 0;
    lo = 0;
    hi = n;
    for (;;) {
        mid = (lo + hi) >> 1;
        if (!(t < keys[mid].time))
        {
            if (t < keys[mid + 1].time)
                return mid + 1;
            lo = mid;
        }
    else
        {
            if (!(t < keys[mid - 1].time))
                return mid;
            hi = mid;
        }
    }
}

/* a quaternion turned to b's side (VU0 dot) (inlined) */
static inline void Quat_Align(Vec4 *q, const Vec4 *b)
{
    if (VU0_Dot4(q, b) < 0.0f) {
        q->y = -q->y;
        q->z = -q->z;
        q->w = -q->w;
        q->x = -q->x;
    }
}

/* ======================================================== PositionController */

/* 0x001c7a40 (40 B) */
KeyFrameController *PositionController_ctor(KeyFrameController *self)
{
    self->vptr = PositionController_vtable;
    self->field_0 = 0;
    self->interpolate = 1;
    self->keyCount = 0;
    self->capacity = 0;
    return self;
}

/* 0x001c7a70 (76 B) vtable slot 0 */
KeyFrameController *PositionController_dtor(KeyFrameController *self, short flag)
{
    if (self != NULL) {
        self->vptr = PositionController_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c7ac0 (56 B) */
KeyFrameController *LinearPositionController_ctor(KeyFrameController *self)
{
    PositionController_ctor(self);
    self->vptr = LinearPositionController_vtable;
    self->keys = NULL;
    return self;
}

/* 0x001c7b00 (124 B) vtable slot 0 */
KeyFrameController *LinearPositionController_dtor(KeyFrameController *self, short flag)
{
    if (self != NULL) {
        self->vptr = LinearPositionController_vtable;
        if (self->keys != NULL)
            Mem_Free(self->keys, kFile, 135);
        PositionController_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the keys seen as their structs: indexing one folds `count - 1` into the load */
typedef struct KeyLinear16 {
    float time;
    u8    rest[12];
} KeyLinear16;
typedef struct KeyBezier40 {
    float time;
    u8    rest[36];
} KeyBezier40;

/* 0x001c7b80 (48 B) vtable slot 6: past the last key */
int LinearPositionController_IsDone(KeyFrameController *self, float t)
{
    const KeyLinear16 *k = (const KeyLinear16 *)self->keys;

    return (k[self->keyCount - 1].time < t) ? 1 : 0;
}

/* 0x001c7bb0 (68 B) vtable slot 7: room for n keys */
void LinearPositionController_Reserve(KeyFrameController *self, s32 n)
{
    self->capacity = n;
    self->keys = Mem_Realloc(self->keys, self->capacity * 16, kFile, 222);
}

/* 0x001c7c00 (60 B) */
KeyFrameController *BezierPositionController_ctor(KeyFrameController *self)
{
    PositionController_ctor(self);
    self->vptr = BezierPositionController_vtable;
    self->keyCount = 0;
    self->keys = NULL;
    return self;
}

/* 0x001c7c40 (124 B) vtable slot 0 */
KeyFrameController *BezierPositionController_dtor(KeyFrameController *self, short flag)
{
    if (self != NULL) {
        self->vptr = BezierPositionController_vtable;
        if (self->keys != NULL)
            Mem_Free(self->keys, kFile, 235);
        PositionController_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c7cc0 (56 B) vtable slot 6: past the last key */
int BezierPositionController_IsDone(KeyFrameController *self, float t)
{
    const KeyBezier40 *k = (const KeyBezier40 *)self->keys;

    return (k[self->keyCount - 1].time < t) ? 1 : 0;
}

/* 0x001c7d00 (76 B) vtable slot 7: room for n keys */
void BezierPositionController_Reserve(KeyFrameController *self, s32 n)
{
    self->capacity = n;
    self->keys = Mem_Realloc(self->keys, self->capacity * 40, kFile, 379);
}

/* ======================================================== RotationController */

/* 0x001c7d50 (40 B) */
KeyFrameController *RotationController_ctor(KeyFrameController *self)
{
    self->vptr = RotationController_vtable;
    self->field_0 = 0;
    self->interpolate = 1;
    self->keyCount = 0;
    self->capacity = 0;
    return self;
}

/* 0x001c7d80 (76 B) vtable slot 0 */
KeyFrameController *RotationController_dtor(KeyFrameController *self, short flag)
{
    if (self != NULL) {
        self->vptr = RotationController_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c7dd0 (56 B) */
KeyFrameController *ByteAxisRotationController_ctor(KeyFrameController *self)
{
    RotationController_ctor(self);
    self->vptr = ByteAxisRotationController_vtable;
    self->keys = NULL;
    return self;
}

/* 0x001c7e10 (124 B) vtable slot 0 */
KeyFrameController *ByteAxisRotationController_dtor(KeyFrameController *self, short flag)
{
    if (self != NULL) {
        self->vptr = ByteAxisRotationController_vtable;
        if (self->keys != NULL)
            Mem_Free(self->keys, kFile, 403);
        RotationController_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c7e90 (56 B) */
KeyFrameController *ShortAxisRotationController_ctor(KeyFrameController *self)
{
    RotationController_ctor(self);
    self->vptr = ShortAxisRotationController_vtable;
    self->keys = NULL;
    return self;
}

/* 0x001c7ed0 (124 B) vtable slot 0 */
KeyFrameController *ShortAxisRotationController_dtor(KeyFrameController *self, short flag)
{
    if (self != NULL) {
        self->vptr = ShortAxisRotationController_vtable;
        if (self->keys != NULL)
            Mem_Free(self->keys, kFile, 473);
        RotationController_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ================================================ ShortAxisRotationController */

ShortRotKey *ShortRotKey_ctor(ShortRotKey *self);
void  ShortRotKeys_Insert(ShortRotKey *keys, const ShortRotKey *key, s32 n);
void  ShortRotKeys_Eval(const ShortRotKey *keys, s32 n, s32 interpolate, Vec4 *out, float t);
int   ShortRotKeys_IsDone(const ShortRotKey *keys, s32 n, float t);

/* 0x001c7f50 (140 B) vtable slot 1: a key at t (the array grown by one
   when full) */
void ShortAxisRotationController_AddKey(KeyFrameController *self, float t, const Vec4 *rot)
{
    ShortRotKey k;

    if (!(self->keyCount < self->capacity))
        KFC_CALL(self, ROT_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(self,
                                                                             self->capacity + 1);
    ShortRotKey_ctor(&k);
    ShortQuat_Pack(k.q, rot);
    k.time = t;
    ShortRotKeys_Insert((ShortRotKey *)self->keys, &k, self->keyCount);
    self->keyCount++;
}

/* 0x001c7fe0 (8 B) */
ShortRotKey *ShortRotKey_ctor(ShortRotKey *self)
{
    return self;
}

/* 0x001c7ff0 (356 B) key into its place among n. The shift that makes
   room walks up from the end without stopping (j++ for j--, as the
   original): only appending (its place n) works. The same in the other
   controllers' inserts. */
void ShortRotKeys_Insert(ShortRotKey *keys, const ShortRotKey *key, s32 n)
{
    s32 pos = Keys_Find(keys, n, key->time);
    s32 j;

    for (j = n; j > pos; j++)
        keys[j] = keys[j - 1];
    keys[pos] = *key;
}

/* 0x001c8160 (24 B) vtable slot 2: the rotation at t (a tail call) */
void ShortAxisRotationController_Evaluate(KeyFrameController *self, float t, Vec4 *out)
{
    ShortRotKeys_Eval((const ShortRotKey *)self->keys, self->keyCount, self->interpolate, out, t);
}

/* 0x001c8180 (872 B) the rotation at t: the slerp of the keys around it
   (the last key past them; keys[-1] read before the first, as the
   original), else the key before t */
void ShortRotKeys_Eval(const ShortRotKey *keys, s32 n, s32 interpolate, Vec4 *out, float t)
{
    const ShortRotKey *a, *b;
    Vec4 qa, qb;
    float f;
    s32 i, lerp;

    if (interpolate != 0 && 1 < n) {
        i = Keys_Find(keys, n, t);
        if (i != n) {
            a = &keys[i - 1];
            b = &keys[i];
            {
                float d = keys[i].time - keys[i - 1].time;

                t -= keys[i - 1].time;
                f = t / d;
            }
            lerp = 1;
        } else {
            a = &keys[n - 2];
            b = &keys[n - 1];
            {
                float d = keys[i - 1].time - keys[i - 2].time;

                t -= keys[n - 1].time;
                f = t / d;
            }
            lerp = 0;
        }
        if (lerp) {
            ShortQuat_Unpack(a->q, &qa);
            ShortQuat_Unpack(b->q, &qb);
            Quat_Slerp(&qa, &qb, out, f);
            Quat_Align(out, &qb);
        } else {
            ShortQuat_Unpack(b->q, out);
        }
    } else {
        ShortQuat_Unpack(keys[Keys_Find(keys, n, t) - 1].q, out);
    }
}


/* the key before index i, addressed as the original does: through an array
   based one key back, so the scaled index comes first in the address add */
#define KEY_PREV(keys, T, i) ((*(T (*)[1])((u8 *)(keys) - sizeof(T)))[i])

/* each controller's view of the base: its keys typed (the original's
   per-type classes) */
typedef struct BezierPosKeyView {
    s32 field_0, interpolate, keyCount, capacity;
    void **vptr;
    BezierPosKey *keys;
} BezierPosKeyView;
typedef struct ByteRotKeyView {
    s32 field_0, interpolate, keyCount, capacity;
    void **vptr;
    ByteRotKey *keys;
} ByteRotKeyView;
typedef struct LinearPosKeyView {
    s32 field_0, interpolate, keyCount, capacity;
    void **vptr;
    LinearPosKey *keys;
} LinearPosKeyView;
typedef struct ShortRotKeyView {
    s32 field_0, interpolate, keyCount, capacity;
    void **vptr;
    ShortRotKey *keys;
} ShortRotKeyView;
#define TKEYS(c, T) (((T##View *)(c))->keys)

/* 0x001c84f0 (92 B) vtable slot 3: key i's time and rotation (each
   pointer may be NULL) */
void ShortAxisRotationController_GetKey(KeyFrameController *self, s32 i, float *time, Vec4 *rot)
{
    if (time != NULL)
        *time = TKEYS(self, ShortRotKey)[i].time;
    if (rot != NULL)
        ShortQuat_Unpack(TKEYS(self, ShortRotKey)[i].q, rot);
}

/* 0x001c8550 (92 B) vtable slot 4: key i's time and rotation set */
void ShortAxisRotationController_SetKey(KeyFrameController *self, s32 i, const float *time,
                                        const Vec4 *rot)
{
    if (time != NULL)
        TKEYS(self, ShortRotKey)[i].time = *time;
    if (rot != NULL)
        ShortQuat_Pack(TKEYS(self, ShortRotKey)[i].q, rot);
}

/* 0x001c85b0 (12 B) vtable slot 5: past the last key (a tail call) */
int ShortAxisRotationController_IsDone(KeyFrameController *self, float t)
{
    return ShortRotKeys_IsDone((const ShortRotKey *)self->keys, self->keyCount, t);
}

/* 0x001c85c0 (48 B) */
int ShortRotKeys_IsDone(const ShortRotKey *keys, s32 n, float t)
{
    if (keys[n - 1].time < t)
        return 1;
    return 0;
}

/* 0x001c85f0 (76 B) vtable slot 6: room for n keys */
void ShortAxisRotationController_Reserve(KeyFrameController *self, s32 n)
{
    self->capacity = n;
    self->keys = Mem_Realloc(self->keys, self->capacity * 12, kFile, 530);
}

/* ================================================= ByteAxisRotationController */

ByteRotKey *ByteRotKey_ctor(ByteRotKey *self);
void  ByteRotKeys_Insert(ByteRotKey *keys, const ByteRotKey *key, s32 n);
void  ByteRotKeys_Eval(const ByteRotKey *keys, s32 n, s32 interpolate, Vec4 *out, float t);
int   ByteRotKeys_IsDone(const ByteRotKey *keys, s32 n, float t);

/* 0x001c8640 (140 B) vtable slot 1: a key at t */
void ByteAxisRotationController_AddKey(KeyFrameController *self, float t, const Vec4 *rot)
{
    ByteRotKey k;

    if (!(self->keyCount < self->capacity))
        KFC_CALL(self, ROT_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(self,
                                                                             self->capacity + 1);
    ByteRotKey_ctor(&k);
    ByteQuat_Pack(k.q, rot);
    k.time = t;
    ByteRotKeys_Insert((ByteRotKey *)self->keys, &k, self->keyCount);
    self->keyCount++;
}

/* 0x001c86d0 (8 B) */
ByteRotKey *ByteRotKey_ctor(ByteRotKey *self)
{
    return self;
}

/* 0x001c86e0 (324 B) key into its place among n (the same shift as
   ShortRotKeys_Insert's, as the original) */
void ByteRotKeys_Insert(ByteRotKey *keys, const ByteRotKey *key, s32 n)
{
    s32 pos = Keys_Find(keys, n, key->time);
    s32 j;

    for (j = n; j > pos; j++)
        keys[j] = keys[j - 1];
    keys[pos] = *key;
}

/* 0x001c8830 (24 B) vtable slot 2: the rotation at t (a tail call) */
void ByteAxisRotationController_Evaluate(KeyFrameController *self, float t, Vec4 *out)
{
    ByteRotKeys_Eval((const ByteRotKey *)self->keys, self->keyCount, self->interpolate, out, t);
}

/* 0x001c8850 (784 B) as ShortRotKeys_Eval */
void ByteRotKeys_Eval(const ByteRotKey *keys, s32 n, s32 interpolate, Vec4 *out, float t)
{
    const ByteRotKey *a, *b;
    Vec4 qa, qb;
    float f;
    s32 i, lerp;

    if (interpolate != 0 && 1 < n) {
        i = Keys_Find(keys, n, t);
        if (i != n) {
            a = &keys[i - 1];
            b = &keys[i];
            {
                float d = keys[i].time - keys[i - 1].time;

                t -= keys[i - 1].time;
                f = t / d;
            }
            lerp = 1;
        } else {
            a = &keys[n - 2];
            b = &keys[n - 1];
            {
                float d = keys[i - 1].time - keys[i - 2].time;

                t -= keys[n - 1].time;
                f = t / d;
            }
            lerp = 0;
        }
        if (lerp) {
            ByteQuat_Unpack(a->q, &qa);
            ByteQuat_Unpack(b->q, &qb);
            Quat_Slerp(&qa, &qb, out, f);
            Quat_Align(out, &qb);
        } else {
            ByteQuat_Unpack(b->q, out);
        }
    } else {
        ByteQuat_Unpack(keys[Keys_Find(keys, n, t) - 1].q, out);
    }
}


/* 0x001c8b60 (76 B) vtable slot 3 */
void ByteAxisRotationController_GetKey(KeyFrameController *self, s32 i, float *time, Vec4 *rot)
{
    if (time != NULL)
        *time = TKEYS(self, ByteRotKey)[i].time;
    if (rot != NULL)
        ByteQuat_Unpack(TKEYS(self, ByteRotKey)[i].q, rot);
}

/* 0x001c8bb0 (76 B) vtable slot 4 */
void ByteAxisRotationController_SetKey(KeyFrameController *self, s32 i, const float *time,
                                       const Vec4 *rot)
{
    if (time != NULL)
        TKEYS(self, ByteRotKey)[i].time = *time;
    if (rot != NULL)
        ByteQuat_Pack(TKEYS(self, ByteRotKey)[i].q, rot);
}

/* 0x001c8c00 (12 B) vtable slot 5 (a tail call) */
int ByteAxisRotationController_IsDone(KeyFrameController *self, float t)
{
    return ByteRotKeys_IsDone((const ByteRotKey *)self->keys, self->keyCount, t);
}

/* 0x001c8c10 (40 B) */
int ByteRotKeys_IsDone(const ByteRotKey *keys, s32 n, float t)
{
    if (keys[n - 1].time < t)
        return 1;
    return 0;
}

/* 0x001c8c40 (68 B) vtable slot 6 */
void ByteAxisRotationController_Reserve(KeyFrameController *self, s32 n)
{
    self->capacity = n;
    self->keys = Mem_Realloc(self->keys, self->capacity * 8, kFile, 459);
}

/* =================================================== BezierPositionController */

void  BezierPosKeys_Insert(BezierPosKey *keys, const BezierPosKey *key, s32 n);
int   BezierPosKeys_Segment(const BezierPosKey *keys, s32 n, const BezierPosKey **a,
                            const BezierPosKey **b, float *s, float t);

/* 0x001c8c90 (228 B) vtable slot 2: a key at t with its tangents. Both
   tangents are copied into inTan (outTan left unset, as the original). */
void BezierPositionController_AddTanKey(KeyFrameController *self, float t, const Vec3 *pos,
                                        const Vec3 *inTan, const Vec3 *outTan)
{
    BezierPosKey k;

    if (!(self->keyCount < self->capacity))
        KFC_CALL(self, POS_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(self,
                                                                             self->capacity + 1);
    k.pos = *pos;
    k.time = t;
    k.inTan = *inTan;
    k.inTan = *outTan;
    BezierPosKeys_Insert((BezierPosKey *)self->keys, &k, self->keyCount);
    self->keyCount++;
}

/* 0x001c8d80 (436 B) key into its place among n (the same shift as
   ShortRotKeys_Insert's, as the original) */
void BezierPosKeys_Insert(BezierPosKey *keys, const BezierPosKey *key, s32 n)
{
    s32 pos = Keys_Find(keys, n, key->time);
    s32 j;

    for (j = n; j > pos; j++) {
        keys[j].time = keys[j - 1].time;
        keys[j].pos = keys[j - 1].pos;
        keys[j].inTan = keys[j - 1].inTan;
        keys[j].outTan = keys[j - 1].outTan;
    }
    keys[pos].time = key->time;
    keys[pos].pos = key->pos;
    keys[pos].inTan = key->inTan;
    keys[pos].outTan = key->outTan;
}

/* a Bezier key copied member by member (its vectors' own assignment: each
   float read and written in turn) (inlined) */
static inline void BPK_Copy(BezierPosKey *d, const BezierPosKey *s)
{
    d->time = s->time;
    d->pos.x = s->pos.x;
    d->pos.y = s->pos.y;
    d->pos.z = s->pos.z;
    d->inTan.x = s->inTan.x;
    d->inTan.y = s->inTan.y;
    d->inTan.z = s->inTan.z;
    d->outTan.x = s->outTan.x;
    d->outTan.y = s->outTan.y;
    d->outTan.z = s->outTan.z;
}

/* a key with flat tangents put in place among n (inlined) */
static inline void BPK_InsertFlat(BezierPosKey *keys, s32 n, float t, float x, float y, float z)
{
    s32 at, j;

    at = Keys_Find(keys, n, t);
    for (j = n; j > at; j++) {
        s32 k = j - 1;

        BPK_Copy(&keys[j], &keys[k]);
    }
    keys[at].time = t;
    keys[at].pos.x = x;
    keys[at].pos.y = y;
    keys[at].pos.z = z;
    keys[at].inTan.x = 0.0f;
    keys[at].inTan.y = 0.0f;
    keys[at].inTan.z = 0.0f;
    keys[at].outTan.x = 0.0f;
    keys[at].outTan.y = 0.0f;
    keys[at].outTan.z = 0.0f;
}

/* 0x001c8f40 (532 B) vtable slot 1: a key at t with flat tangents (the
   insert inlined) */
void BezierPositionController_AddKey(KeyFrameController *self, float t, const Vec3 *pos)
{
    float x, y, z;

    if (!(self->keyCount < self->capacity))
        KFC_CALL(self, POS_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(self,
                                                                             self->capacity + 1);
    x = pos->x;
    y = pos->y;
    z = pos->z;
    BPK_InsertFlat((BezierPosKey *)self->keys, self->keyCount, t, x, y, z);
    self->keyCount++;
}

/* 0x001c9160 (672 B) vtable slot 3: the position at t, on the Hermite
   curve between the keys around it (a's outTan, b's inTan); past the last
   key along the last span's line */
void BezierPositionController_Evaluate(KeyFrameController *self, float t, Vec3 *out)
{
    const BezierPosKey *a, *b;
    float s, s2, s3, h00, h01, h10, h11;
    s32 i;

    if (self->interpolate != 0 && self->keyCount > 1) {
        if (BezierPosKeys_Segment((const BezierPosKey *)self->keys, self->keyCount, &a, &b, &s,
                                  t)) {
            s2 = s * s;
            s3 = s * s2;
            h01 = 3.0f * s2 - 2.0f * s3;
            h00 = 1.0f - h01;
            h11 = s3 - s2;
            h10 = s + (h11 - s2);
            out->x = a->pos.x * h00 + b->pos.x * h01 + a->outTan.x * h10 + b->inTan.x * h11;
            out->y = a->pos.y * h00 + b->pos.y * h01 + a->outTan.y * h10 + b->inTan.y * h11;
            out->z = a->pos.z * h00 + b->pos.z * h01 + a->outTan.z * h10 + b->inTan.z * h11;
        } else {
            out->x = b->pos.x + s * (b->pos.x - a->pos.x);
            out->y = b->pos.y + s * (b->pos.y - a->pos.y);
            out->z = b->pos.z + s * (b->pos.z - a->pos.z);
        }
    } else {
        i = Keys_Find((BezierPosKey *)self->keys, self->keyCount, t);
        out->x = KEY_PREV(self->keys, BezierPosKey, i).pos.x;
        out->y = KEY_PREV(self->keys, BezierPosKey, i).pos.y;
        out->z = KEY_PREV(self->keys, BezierPosKey, i).pos.z;
    }
}

/* 0x001c9400 (416 B) the keys around t and how far between them t is (1);
   past the last key the last two and how far beyond, in their span (0)
   (keys[-1] before the first, as the original) */
int BezierPosKeys_Segment(const BezierPosKey *keys, s32 n, const BezierPosKey **a,
                          const BezierPosKey **b, float *s, float t)
{
    s32 i = Keys_Find(keys, n, t);

    if (i != n) {
        *a = &keys[i - 1];
        *b = &keys[i];
        t -= keys[i - 1].time;
        *s = t / (keys[i].time - keys[i - 1].time);
        return 1;
    }
    *a = &keys[n - 2];
    *b = &keys[n - 1];
    t -= keys[n - 1].time;
    *s = t / (keys[i - 1].time - keys[i - 2].time);
    return 0;
}

/* 0x001c95a0 (240 B) vtable slot 4: key i's parts set (each pointer may
   be NULL) */
void BezierPositionController_SetKey(KeyFrameController *self, s32 i, const Vec3 *pos,
                                     const float *time, const Vec3 *inTan, const Vec3 *outTan)
{
    if (pos != NULL) {
        TKEYS(self, BezierPosKey)[i].pos.x = pos->x;
        TKEYS(self, BezierPosKey)[i].pos.y = pos->y;
        TKEYS(self, BezierPosKey)[i].pos.z = pos->z;
    }
    if (time != NULL)
        TKEYS(self, BezierPosKey)[i].time = *time;
    if (inTan != NULL) {
        TKEYS(self, BezierPosKey)[i].inTan.x = inTan->x;
        TKEYS(self, BezierPosKey)[i].inTan.y = inTan->y;
        TKEYS(self, BezierPosKey)[i].inTan.z = inTan->z;
    }
    if (outTan != NULL) {
        TKEYS(self, BezierPosKey)[i].outTan.x = outTan->x;
        TKEYS(self, BezierPosKey)[i].outTan.y = outTan->y;
        TKEYS(self, BezierPosKey)[i].outTan.z = outTan->z;
    }
}

/* 0x001c9690 (248 B) vtable slot 5: key i's parts */
void BezierPositionController_GetKey(KeyFrameController *self, s32 i, Vec3 *pos, float *time,
                                     Vec3 *inTan, Vec3 *outTan)
{
    if (pos != NULL) {
        pos->x = TKEYS(self, BezierPosKey)[i].pos.x;
        pos->y = TKEYS(self, BezierPosKey)[i].pos.y;
        pos->z = TKEYS(self, BezierPosKey)[i].pos.z;
    }
    if (time != NULL)
        *time = TKEYS(self, BezierPosKey)[i].time;
    if (inTan != NULL) {
        inTan->x = TKEYS(self, BezierPosKey)[i].inTan.x;
        inTan->y = TKEYS(self, BezierPosKey)[i].inTan.y;
        inTan->z = TKEYS(self, BezierPosKey)[i].inTan.z;
    }
    if (outTan != NULL) {
        outTan->x = TKEYS(self, BezierPosKey)[i].outTan.x;
        outTan->y = TKEYS(self, BezierPosKey)[i].outTan.y;
        outTan->z = TKEYS(self, BezierPosKey)[i].outTan.z;
    }
}

/* =================================================== LinearPositionController */

void  LinearPosKeys_Insert(LinearPosKey *keys, const LinearPosKey *key, s32 n);
int   LinearPosKeys_Segment(const LinearPosKey *keys, s32 n, const LinearPosKey **a,
                            const LinearPosKey **b, float *s, float t);

/* 0x001c9790 (16 B) vtable slot 2: no tangents here, slot 1's key (a tail
   call) */
void LinearPositionController_AddTanKey(KeyFrameController *self, float t, const Vec3 *pos,
                                        const Vec3 *inTan, const Vec3 *outTan)
{
    KFC_CALL(self, POS_SLOT_ADD_KEY, void (*)(KeyFrameController *, float, const Vec3 *))(self, t,
                                                                                         pos);
}

/* 0x001c97a0 (144 B) vtable slot 1: a key at t */
void LinearPositionController_AddKey(KeyFrameController *self, float t, const Vec3 *pos)
{
    LinearPosKey k;

    if (!(self->keyCount < self->capacity))
        KFC_CALL(self, POS_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(self,
                                                                             self->capacity + 1);
    k.pos = *pos;
    k.time = t;
    LinearPosKeys_Insert((LinearPosKey *)self->keys, &k, self->keyCount);
    self->keyCount++;
}

/* 0x001c9830 (308 B) key into its place among n (the same shift as
   ShortRotKeys_Insert's, as the original) */
void LinearPosKeys_Insert(LinearPosKey *keys, const LinearPosKey *key, s32 n)
{
    s32 pos = Keys_Find(keys, n, key->time);
    s32 j;

    for (j = n; j > pos; j++) {
        keys[j].time = keys[j - 1].time;
        keys[j].pos = keys[j - 1].pos;
    }
    keys[pos].time = key->time;
    keys[pos].pos = key->pos;
}

/* 0x001c9970 (552 B) vtable slot 3: the position at t, the lerp of the
   keys around it (past the last key along the last span). Without
   interpolation the key before, its z stored over x and z left (as the
   original). */
void LinearPositionController_Evaluate(KeyFrameController *self, float t, Vec3 *out)
{
    const LinearPosKey *a, *b;
    float s;
    s32 i;

    if (self->interpolate != 0 && self->keyCount > 1) {
        if (LinearPosKeys_Segment((const LinearPosKey *)self->keys, self->keyCount, &a, &b, &s,
                                  t)) {
            out->x = a->pos.x + s * (b->pos.x - a->pos.x);
            out->y = a->pos.y + s * (b->pos.y - a->pos.y);
            out->z = a->pos.z + s * (b->pos.z - a->pos.z);
        } else {
            out->x = b->pos.x + s * (b->pos.x - a->pos.x);
            out->y = b->pos.y + s * (b->pos.y - a->pos.y);
            out->z = b->pos.z + s * (b->pos.z - a->pos.z);
        }
    } else {
        i = Keys_Find((LinearPosKey *)self->keys, self->keyCount, t);
        out->x = KEY_PREV(self->keys, LinearPosKey, i).pos.x;
        out->y = KEY_PREV(self->keys, LinearPosKey, i).pos.y;
        out->x = KEY_PREV(self->keys, LinearPosKey, i).pos.z;
    }
}

/* 0x001c9ba0 (352 B) as BezierPosKeys_Segment */
int LinearPosKeys_Segment(const LinearPosKey *keys, s32 n, const LinearPosKey **a,
                          const LinearPosKey **b, float *s, float t)
{
    s32 i = Keys_Find(keys, n, t);

    if (i != n) {
        *a = &keys[i - 1];
        *b = &keys[i];
        t -= keys[i - 1].time;
        *s = t / (keys[i].time - keys[i - 1].time);
        return 1;
    }
    *a = &keys[n - 2];
    *b = &keys[n - 1];
    t -= keys[n - 1].time;
    *s = t / (keys[i - 1].time - keys[i - 2].time);
    return 0;
}

/* 0x001c9d00 (96 B) vtable slot 4: key i's position and time set (no
   tangents) */
void LinearPositionController_SetKey(KeyFrameController *self, s32 i, const Vec3 *pos,
                                     const float *time, const Vec3 *inTan, const Vec3 *outTan)
{
    if (pos != NULL) {
        TKEYS(self, LinearPosKey)[i].pos.x = pos->x;
        TKEYS(self, LinearPosKey)[i].pos.y = pos->y;
        TKEYS(self, LinearPosKey)[i].pos.z = pos->z;
    }
    if (time != NULL)
        TKEYS(self, LinearPosKey)[i].time = *time;
}

/* 0x001c9d60 (96 B) vtable slot 5 */
void LinearPositionController_GetKey(KeyFrameController *self, s32 i, Vec3 *pos, float *time,
                                     Vec3 *inTan, Vec3 *outTan)
{
    if (pos != NULL) {
        pos->x = TKEYS(self, LinearPosKey)[i].pos.x;
        pos->y = TKEYS(self, LinearPosKey)[i].pos.y;
        pos->z = TKEYS(self, LinearPosKey)[i].pos.z;
    }
    if (time != NULL)
        *time = TKEYS(self, LinearPosKey)[i].time;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RotationController_typeinfo[2] = { "RotationController", 0 };  /* 0x00425a28 */
static const void *ShortAxisRotationController_typeinfo_bases[] = { /* 0x00425a30 */
    (void *)RotationController_typeinfo, 0, 0, 0,
};
static const void *ShortAxisRotationController_typeinfo[2] = { "ShortAxisRotationController", ShortAxisRotationController_typeinfo_bases }; /* 0x00425a40 */
static const void *ByteAxisRotationController_typeinfo_bases[] = { /* 0x00425a70 */
    (void *)RotationController_typeinfo, 0, 0, 0,
};
static const void *ByteAxisRotationController_typeinfo[2] = { "ByteAxisRotationController", ByteAxisRotationController_typeinfo_bases }; /* 0x00425a80 */
static const void *PositionController_typeinfo[2] = { "PositionController", 0 };  /* 0x00425ac8 */
static const void *BezierPositionController_typeinfo_bases[] = { /* 0x00425ad0 */
    (void *)PositionController_typeinfo, 0, 0, 0,
};
static const void *BezierPositionController_typeinfo[2] = { "BezierPositionController", BezierPositionController_typeinfo_bases }; /* 0x00425ae0 */
static const void *LinearPositionController_typeinfo_bases[] = { /* 0x00425b10 */
    (void *)PositionController_typeinfo, 0, 0, 0,
};
static const void *LinearPositionController_typeinfo[2] = { "LinearPositionController", LinearPositionController_typeinfo_bases }; /* 0x00425b20 */
void *ShortAxisRotationController_vtable[] = { /* 0x004550f0 */
    (void *)ShortAxisRotationController_typeinfo, 0, (void *)ShortAxisRotationController_dtor,
    (void *)ShortAxisRotationController_AddKey, (void *)ShortAxisRotationController_Evaluate,
    (void *)ShortAxisRotationController_GetKey, (void *)ShortAxisRotationController_SetKey,
    (void *)ShortAxisRotationController_IsDone, (void *)ShortAxisRotationController_Reserve,
};
void *ByteAxisRotationController_vtable[] = { /* 0x00455120 */
    (void *)ByteAxisRotationController_typeinfo, 0, (void *)ByteAxisRotationController_dtor,
    (void *)ByteAxisRotationController_AddKey, (void *)ByteAxisRotationController_Evaluate,
    (void *)ByteAxisRotationController_GetKey, (void *)ByteAxisRotationController_SetKey,
    (void *)ByteAxisRotationController_IsDone, (void *)ByteAxisRotationController_Reserve,
};
void *RotationController_vtable[] = {         /* 0x00455150 */
    (void *)RotationController_typeinfo, 0, (void *)RotationController_dtor,
};
void *BezierPositionController_vtable[] = {   /* 0x00455180 */
    (void *)BezierPositionController_typeinfo, 0, (void *)BezierPositionController_dtor,
    (void *)BezierPositionController_AddKey, (void *)BezierPositionController_AddTanKey,
    (void *)BezierPositionController_Evaluate, (void *)BezierPositionController_SetKey,
    (void *)BezierPositionController_GetKey, (void *)BezierPositionController_IsDone,
    (void *)BezierPositionController_Reserve,
};
void *LinearPositionController_vtable[] = {   /* 0x004551b0 */
    (void *)LinearPositionController_typeinfo, 0, (void *)LinearPositionController_dtor,
    (void *)LinearPositionController_AddKey, (void *)LinearPositionController_AddTanKey,
    (void *)LinearPositionController_Evaluate, (void *)LinearPositionController_SetKey,
    (void *)LinearPositionController_GetKey, (void *)LinearPositionController_IsDone,
    (void *)LinearPositionController_Reserve,
};
void *PositionController_vtable[] = {         /* 0x004551e0 */
    (void *)PositionController_typeinfo, 0, (void *)PositionController_dtor,
};
