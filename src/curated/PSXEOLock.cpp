/* PSXEOLock.cpp - curated reconstruction of the EE lock's TU
 * (0x341da0-0x34202f, no asserts): PSXEOLock (curated/memory_pool.h;
 * vtable 0x460d90 : Lock 0x460da0, whose slots are pure), a recursive
 * lock on two kernel semaphores, and AutoLock, which holds a Lock for its
 * life. The heaps lock with them. PSXOcclusionFlare.cpp ends before it;
 * PSXIcon.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/memory_pool.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_Delete */

typedef struct SemaParam {
    int         count;              /* +0x00 */
    int         maxCount;           /* +0x04 */
    int         initCount;          /* +0x08 */
    int         waitThreads;        /* +0x0c */
    u32         attr;               /* +0x10 */
    u32         option;             /* +0x14 */
} SemaParam;

extern int   CreateSema(SemaParam *param);                                      /* 0x0035a1a0 */
extern int   SignalSema(int sid);                                               /* 0x0035a1c0 */
extern int   WaitSema(int sid);                                                 /* 0x0035a1e0 */

#define LOCK_VTABLE             ((void **)EOLock_vtable)
#define PSXEOLOCK_VTABLE        (PSXEOLock_vtable)

/* 0x00341da0 (152 B) the fields' semaphore (one count) and the waiters'
   (none: its counts all 0, as the original) */
Lock *PSXEOLock_ctor(void *self)
{
    PSXEOLock *l = (PSXEOLock *)self;
    SemaParam p;

    l->base.vptr = LOCK_VTABLE;
    l->base.vptr = PSXEOLOCK_VTABLE;
    p.count = 1;
    p.maxCount = 1;
    p.initCount = 1;
    l->sema = CreateSema(&p);
    p.count = 0;
    p.maxCount = 0;
    p.initCount = 0;
    l->waitSema = CreateSema(&p);
    l->owner = -1;
    l->count = 0;
    l->waiters = 0;
    return &l->base;
}

/* 0x00341e40 (8 B) the fields taken */
static int PSXEOLock_Enter(PSXEOLock *self)
{
    return WaitSema(self->sema);
}

/* 0x00341e50 (8 B) the fields let go */
static int PSXEOLock_Leave(PSXEOLock *self)
{
    return SignalSema(self->sema);
}

/* 0x00341e60 (200 B) Lock slot 2: held by owner (again, when it holds it
   already); else waited for */
void PSXEOLock_Acquire(PSXEOLock *self, s32 owner)
{
    int done;

    PSXEOLock_Enter(self);
    done = 0;
    do {
        if (self->owner == -1) {
            self->owner = owner;
            done = 1;
            self->count++;
        } else if (self->owner == owner) {
            done = 1;
            self->count++;
        } else {
            self->waiters++;
            PSXEOLock_Leave(self);
            WaitSema(self->waitSema);
            PSXEOLock_Enter(self);
            self->waiters--;
        }
    } while (!done);
    PSXEOLock_Leave(self);
}

/* 0x00341f30 (88 B) Lock slot 3: one hold let go; with the last, a waiter
   woken and no owner (owner not checked) */
void PSXEOLock_Release(PSXEOLock *self, s32 owner)
{
    (void)owner;
    PSXEOLock_Enter(self);
    if (--self->count == 0) {
        if (self->waiters > 0)
            SignalSema(self->waitSema);
        self->owner = -1;
    }
    PSXEOLock_Leave(self);
}

/* 0x00341f90 (64 B) lock acquired for owner */
AutoLock *AutoLock_ctor(AutoLock *self, s32 owner, Lock *lock)
{
    self->owner = owner;
    self->lock = lock;
    VIRTUAL_CALL(self->lock, vptr, LOCK_SLOT_ACQUIRE, void (*)(Lock *, s32))(self->lock, self->owner);
    return self;
}

/* 0x00341fd0 (96 B) and released */
AutoLock *AutoLock_dtor(AutoLock *self, short flag)
{
    if (self != NULL) {
        VIRTUAL_CALL(self->lock, vptr, LOCK_SLOT_RELEASE, void (*)(Lock *, s32))(self->lock, self->owner);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *EOLock_typeinfo[2] = { "EOLock", 0 };              /* 0x004475f0 */
void *EOLock_vtable[4] = {                    /* 0x00460da0 pure */
    (void *)EOLock_typeinfo, 0, 0, 0 };
static const void *PSXEOLock_typeinfo_bases[] = {            /* 0x004475f8 */
    (void *)EOLock_typeinfo, 0, 0, 0,
};
static const void *PSXEOLock_typeinfo[2] = { "PSXEOLock", PSXEOLock_typeinfo_bases };           /* 0x00447608 */
void *PSXEOLock_vtable[] = {                  /* 0x00460d90 */
    (void *)PSXEOLock_typeinfo, 0, (void *)PSXEOLock_Acquire, (void *)PSXEOLock_Release,
};
