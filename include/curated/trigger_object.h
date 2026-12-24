/* trigger_object.h - TriggerObject (TU TriggerObject.cpp), for the curated
 * TUs.
 *
 * A TriggerObject is a sphere or an oriented box (a Sphere- or
 * BoxCollisionObject child) that runs its actions when a collision object
 * enters it, and optionally when it leaves. CollisionObject itself is in
 * collision_object.h.
 */
#ifndef CURATED_TRIGGER_OBJECT_H
#define CURATED_TRIGGER_OBJECT_H

#include "curated/collision_object.h"  /* CollisionObject, GameObject, Vec4 */

typedef struct SoultreeNode SoultreeNode;       /* soultree.c */

/* ---------------------------------------------------------- TriggerObject */

struct TriggerObject;

/* an action: entering is 1 on entry (or when a delay runs out), 0 on exit */
typedef void (*TriggerActionFn)(CollisionObject *other, struct TriggerObject *trigger, void *data,
                                int entering);

/* TriggerObject (vtable 0x453290 : GameObject, 0x2f0 B) */
typedef struct TriggerObject {
    GameObject  base;               /* +0x000 */
    Vec4        position;           /* +0x030 */
    Vec4        extents;            /* +0x040 box size; g_vec_0048a2d0 means no box */
    Vec4        orientation[4];     /* +0x050 right, up, look, position (the box's matrix) */
    s32         chance;             /* +0x090 percent per entry; 100 always */
    s32         actionCapacity;     /* +0x094 */
    s32         actionCount;        /* +0x098 */
    const float *clock;             /* +0x09c read into times[] when triggered */
    float       times[5];           /* +0x0a0 the first trigger times, -1 empty */
    void      **actionData;         /* +0x0b4 */
    TriggerActionFn *actionFns;     /* +0x0b8 */
    s32        *counterEquals;      /* +0x0bc run only at this trigger count; -1 any */
    s32        *counterAbove;       /* +0x0c0 or above this count; -1 any */
    float      *delays;             /* +0x0c4 seconds; > 0 delays the action */
    float      *timers;             /* +0x0c8 running delays */
    CollisionObject **pending;      /* +0x0cc the object a delayed action gets */
    s32         counter;            /* +0x0d0 times triggered */
    char        parentName[0x104];  /* +0x0d4 a toy it follows ("ParentName") */
    char        parentNodeName[0x104]; /* +0x1d8 its node ("ParentNodeName") */
    SoultreeNode *node;             /* +0x2dc followed node; NULL: fixed */
    float       radius;             /* +0x2e0 > 0: sphere */
    CollisionObject *collision;     /* +0x2e4 */
    CollisionObject *lastEntered;   /* +0x2e8 */
    u8          flags;              /* +0x2ec TRIGF_* */
    u8          pad2ed[3];
} TriggerObject;

#define TRIGF_EXIT_ACTIONS      0x01    /* actions also run (entering 0) when an object leaves */
#define TRIGF_ENTER_ACTIONS     0x02
#define TRIGF_TRACK             0x04    /* entered objects become contacts until they leave */
#define TRIGF_ONCE              0x08    /* with TRIGF_FIRED: no more triggering */
#define TRIGF_FIRED             0x10
#define TRIGF_TOUCHED           0x20    /* hit this frame */
#define TRIGF_WAS_TOUCHED       0x40    /* hit last frame: no new chance roll */

TriggerObject *TriggerObject_ctor(TriggerObject *self, int active);             /* 0x00171cc0 */
TriggerObject *TriggerObject_dtor(TriggerObject *self, short flag);             /* 0x00171ea0 */
TriggerObject *TriggerObject_Create(TriggerObject *self, const Vec4 *pos, const Vec4 *extents,
                                    const Vec4 *look, const Vec4 *up, s32 actionCount,
                                    s32 chance, float radius, const float *clock); /* 0x00171f90 */
int  TriggerObject_AddPair(TriggerObject *self, CollisionObject *other);        /* 0x001723e0 */
int  TriggerObject_RemovePair(TriggerObject *self, CollisionObject *other);     /* 0x00172440 */
int  TriggerObject_SetShape(TriggerObject *self, const Vec4 *pos, const Vec4 *extents,
                            const Vec4 *look, const Vec4 *up, float radius);    /* 0x00172490 */
void TriggerObject_AddAction(TriggerObject *self, void *data, TriggerActionFn fn); /* 0x00172740 */
void TriggerObject_Place(TriggerObject *self, void *space);                     /* 0x00172790 */

#endif /* CURATED_TRIGGER_OBJECT_H */
