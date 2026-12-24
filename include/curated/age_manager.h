/* age_manager.h - AgeManager (TU AgeManager.cpp), for the curated TUs.
 *
 * An AgeManager keeps a cache by age: each entry carries the manager's
 * clock when it was added or last touched, its size and a callback that
 * frees it. Free evicts the oldest entries (never the ones stamped with
 * the current clock) until the total size is down to a limit.
 */
#ifndef CURATED_AGE_MANAGER_H
#define CURATED_AGE_MANAGER_H

#include "types.h"

/* types.h defines the C-style NULL ((void *)0), which C++ cannot assign to
   typed pointers (as in game_object.h) */
#ifdef __cplusplus
#undef NULL
#define NULL 0
#endif

/* frees the cached thing; nonzero when it did */
typedef int (*AgeFreeFn)(void *arg0, void *arg1);

/* one cached thing (0x14 B), usually embedded in its owner */
typedef struct Age {
    u32       time;                 /* +0x00 the manager's clock when added or touched */
    AgeFreeFn freeFn;               /* +0x04 */
    void     *arg0;                 /* +0x08 */
    void     *arg1;                 /* +0x0c */
    s32       size;                 /* +0x10 */
} Age;

/* AgeManager (0x14 B, no vtable) */
typedef struct AgeManager {
    u32       time;                 /* +0x00 clock, advanced by Tick */
    s32       count;                /* +0x04 */
    s32       capacity;             /* +0x08 grows by 1000 */
    Age     **items;                /* +0x0c */
    s32       total;                /* +0x10 sum of the sizes */
} AgeManager;

AgeManager *AgeManager_ctor(AgeManager *self);                                  /* 0x0016f0c0 */
AgeManager *AgeManager_dtor(AgeManager *self, short flag);                      /* 0x0016f0e0 */
void AgeManager_Tick(AgeManager *self);                                         /* 0x0016f150 */
void AgeManager_Add(AgeManager *self, Age *e, AgeFreeFn freeFn, void *arg0, void *arg1,
                    s32 size);                                                  /* 0x0016f160 */
void AgeManager_Remove(AgeManager *self, Age *e);                               /* 0x0016f240 */
s32  AgeManager_GetTotal(AgeManager *self, s32 *olderSize);                     /* 0x0016f2f0 */
s32  AgeManager_Free(AgeManager *self, s32 limit);                              /* 0x0016f3a0 */
void AgeManager_Touch(AgeManager *self, Age *e);                                /* 0x0016f4c0 */

#endif /* CURATED_AGE_MANAGER_H */
