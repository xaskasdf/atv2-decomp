/* AgeManager.cpp - curated reconstruction of TU "AgeManager.cpp"
 * (0x16f0c0-0x16f4cf, asserts at 0x420548): a cache of entries evicted
 * oldest first (see age_manager.h). VisibilityQuadTree.cpp ends before it;
 * PhysicsObject.cpp follows at 0x16f4d0. The inline Touch is emitted at
 * the end of the TU.
 *
 * It replaces the earlier partial file (dtor and Add only). The readable
 * module TriggerObject.c.gen holds this TU; the qsort comparator 0x16f360
 * is missing from the catalog. Checked against the disassembly.
 */
#include "curated/age_manager.h"

extern void *Mem_Realloc(void *ptr, u32 size, const char *file, int line);     /* FUN_00103cf0 */
extern void  Mem_Free(void *ptr, const char *file, int line);                   /* FUN_00103df0 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */

static const char kFile[] = "AgeManager.cpp";

/* 0x0016f0c0 (28 B) AgeManager::AgeManager */
AgeManager *AgeManager_ctor(AgeManager *self)
{
    self->count = 0;
    self->capacity = 0;
    self->items = NULL;
    self->time = 0;
    self->total = 0;
    return self;
}

/* 0x0016f0e0 (104 B) AgeManager::~AgeManager; the entries belong to their
   owners */
AgeManager *AgeManager_dtor(AgeManager *self, short flag)
{
    if (self != NULL) {
        if (self->items != NULL)
            Mem_Free(self->items, kFile, 19);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016f150 (16 B) advances the clock */
void AgeManager_Tick(AgeManager *self)
{
    self->time++;
}

/* 0x0016f160 (224 B) adds e, stamped with the current clock; nothing when
   the array cannot grow */
void AgeManager_Add(AgeManager *self, Age *e, AgeFreeFn freeFn, void *arg0, void *arg1,
                    s32 size)
{
    Age **items;

    if (self->count == self->capacity) {
        items = (Age **)Mem_Realloc(self->items, (self->capacity + 1000) * 4, kFile, 40);
        if (items == NULL)
            return;
        self->items = items;
        self->capacity += 1000;
    }
    self->items[self->count] = e;
    e->freeFn = freeFn;
    e->arg1 = arg1;
    e->arg0 = arg0;
    e->time = self->time;
    e->size = size;
    self->count++;
    self->total += size;
}

/* 0x0016f240 (168 B) takes e out (the last entry moves into its slot); the
   total is not reduced */
void AgeManager_Remove(AgeManager *self, Age *e)
{
    s32 i;

    if (self->items != NULL && self->count != 0) {
        for (i = 0; i < self->count; i++) {
            if (self->items[i] == e) {
                self->count--;
                if (self->count != 0) {
                    self->items[i] = self->items[self->count];
                    self->items[self->count] = NULL;
                } else {
                    self->items[0] = NULL;
                }
                return;
            }
        }
    }
}

/* 0x0016f2f0 (104 B) the total size; olderSize (if given) gets the size of
   the entries older than the current clock */
s32 AgeManager_GetTotal(AgeManager *self, s32 *olderSize)
{
    s32 i;

    if (olderSize != NULL) {
        *olderSize = 0;
        for (i = 0; i < self->count; i++) {
            if (self->items[i]->time < self->time)
                *olderSize += self->items[i]->size;
        }
    }
    return self->total;
}

/* 0x0016f360 (48 B, missing from the catalog) qsort order: newest first */
int AgeManager_CompareAge(const void *a, const void *b)
{
    s32 d = (s32)((*(Age *const *)b)->time - (*(Age *const *)a)->time);

    if (d < 0)
        return -1;
    return (!(d == 0)) ? 1 : 0;
}

/* 0x0016f3a0 (284 B) frees the oldest entries (not those of the current
   clock, and only when their callback agrees) until the total is down to
   limit; returns the size freed. The last `removed` slots are dropped from
   the array, whichever entries they hold (as in the original). */
s32 AgeManager_Free(AgeManager *self, s32 limit)
{
    Age *e;
    s32 removed;
    s32 freed;
    s32 i;
    s32 size;

    if (self->total < limit)
        return 0;
    qsort(self->items, self->count, 4, AgeManager_CompareAge);
    removed = 0;
    freed = 0;
    for (i = self->count - 1; i >= 0; i--) {
        e = self->items[i];
        if (e->time < self->time) {
            size = e->size;
            if (e->freeFn(e->arg0, e->arg1)) {
                freed += size;
                removed++;
                if (!(limit < self->total - freed))
                    break;
            }
        }
    }
    self->count -= removed;
    self->total -= freed;
    return freed;
}

/* 0x0016f4c0 (12 B) inline: stamps e with the current clock */
void AgeManager_Touch(AgeManager *self, Age *e)
{
    e->time = self->time;
}
