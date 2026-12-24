/* memory_pool.h - the memory system (TU MemoryPoolManager.cpp,
 * 0x1004d0-0x101e8f, and the Mem_* front-ends of psx_render.h), for the
 * curated TUs: the heaps (each a region of blocks with 0x10 B headers and
 * size footers; the free blocks of 0x10, 0x20 and 0x30 B in three bins,
 * the others in a tree by size), the heap manager holding eight of them,
 * and the pool manager naming the pools (the debug console lists them).
 */
#ifndef CURATED_MEMORY_POOL_H
#define CURATED_MEMORY_POOL_H

#include "types.h"

struct PeakStat;                                /* PeakStat.cpp */

/* a block's header (0x10 B before the payload; a free block's payload
   holds its links) */
typedef struct HeapBlock {
    u16         field_00;           /* +0x00 */
    s16         heap;               /* +0x02 the owner heap's id */
    s32         field_04;           /* +0x04 0 when free */
    u32         prevSize;           /* +0x08 the block before's size (its footer) */
    u32         size;               /* +0x0c the payload's, HEAPBLOCK_FREE */
    struct HeapBlock *left;         /* +0x10 the size tree's smaller (a bin's previous) */
    struct HeapBlock *right;        /* +0x14 larger (a bin's next) */
    struct HeapBlock *parent;       /* +0x18 */
} HeapBlock;

#define HEAPBLOCK_FREE          0x80000000u
#define HEAPBLOCK_SIZE(b)       ((b)->size & 0x7fffffff)
#define HEAPBLOCK_NEXT(b)       ((HeapBlock *)((u8 *)(b) + HEAPBLOCK_SIZE(b) + 0x10))
#define HEAPBLOCK_FOOTER(b, n)  (*(u32 *)((u8 *)(b) + (n) + 0x18))  /* the next's prevSize */

/* the mutex a heap is locked with and the scoped holder of it (the
   engine's thread library, 0x341xxx) */
typedef struct Lock {
    void      **vptr;               /* +0x00 slot 2 Acquire(owner), 3 Release(owner) */
} Lock;

typedef struct AutoLock {
    s32         owner;              /* +0x00 the thread */
    Lock       *lock;               /* +0x04 */
} AutoLock;

#define LOCK_SLOT_ACQUIRE       0x08    /* 2 (this, owner) */
#define LOCK_SLOT_RELEASE       0x0c    /* 3 (this, owner) */

/* the EE's lock (vtable 0x460d90 : Lock 0x460da0, 0x18 B; TU PSXEOLock.cpp,
   0x341da0-0x34202f): recursive, one owner (a thread) at a time; the
   others wait on a second semaphore */
typedef struct PSXEOLock {
    Lock        base;               /* +0x00 */
    s32         sema;               /* +0x04 guards the fields */
    s32         owner;              /* +0x08 -1: none */
    s32         count;              /* +0x0c the owner's holds */
    s32         waitSema;           /* +0x10 the waiters wait on it */
    s32         waiters;            /* +0x14 */
} PSXEOLock;

Lock *PSXEOLock_ctor(void *self);                                               /* 0x00341da0 */
void  PSXEOLock_Acquire(PSXEOLock *self, s32 owner);                            /* 0x00341e60 */
void  PSXEOLock_Release(PSXEOLock *self, s32 owner);                            /* 0x00341f30 */
AutoLock *AutoLock_ctor(AutoLock *self, s32 owner, Lock *lock);                 /* 0x00341f90 */
AutoLock *AutoLock_dtor(AutoLock *self, short flag);                            /* 0x00341fd0 */

/* a heap (0x60 B) */
typedef struct MemoryHeap {
    s32         initialized;        /* +0x00 */
    s32         size;               /* +0x04 the region's */
    s32         span;               /* +0x08 end - base */
    HeapBlock  *base;               /* +0x0c the first block */
    HeapBlock  *last;               /* +0x10 the end marker (a used block of 0x10) */
    u8         *end;                /* +0x14 */
    HeapBlock  *freeTree;           /* +0x18 the free blocks by size */
    HeapBlock  *bins[3];            /* +0x1c the free blocks of 0x10, 0x20, 0x30 B */
    s16         id;                 /* +0x28 -1: unused */
    u8          pad2a[2];
    void       *objects[5];         /* +0x2c destroyed with the heap */
    s32         field_40;           /* +0x40 */
    s32         field_44;           /* +0x44 */
    s32         field_48;           /* +0x48 */
    s32         field_4c;           /* +0x4c 1 */
    u8          peak[0xc];          /* +0x50 a PeakStat (PeakStat.cpp) */
    Lock       *lock;               /* +0x5c */
#ifdef __cplusplus
    /* the original's constructor and destructor: 0x00100930 / 0x00100960, compiled from MemoryHeap_ctor / _dtor
       (config/symbol_aliases.csv); the static initializer 0x0044c1c0 builds the global one and registers
       the destructor */
    MemoryHeap();
    ~MemoryHeap();
#endif
} MemoryHeap;

/* the heap manager (0x314 B; the Mem TU's at 0x00461890) */
typedef struct HeapManager {
    s32         field_00;           /* +0x000 1 once set up */
    void       *base;               /* +0x004 the C library block the default heap is */
    s32         size;               /* +0x008 its size */
    s32         count;              /* +0x00c heaps added */
    s32         current;            /* +0x010 the current heap's id, -1 */
    MemoryHeap  heaps[8];           /* +0x014 */
#ifdef __cplusplus
    /* the original's constructor and destructor: 0x00100670 / 0x001006c0, compiled from HeapManager_ctor / _dtor
       (config/symbol_aliases.csv); the static initializer 0x0044c1c0 builds the global one and registers
       the destructor */
    HeapManager();
    ~HeapManager();
#endif
} HeapManager;

/* the pool manager (0x1c B, g_memPoolManager): the pools' names and
   sizes */
typedef struct MemoryPoolManager {
    s32         count;              /* +0x00 1 */
    char      (*names)[0x80];       /* +0x04 "Unclaimed" */
    u32        *sizes;              /* +0x08 */
    u32        *field_0c;           /* +0x0c */
    s32         field_10;           /* +0x10 */
    s32         field_14;           /* +0x14 -1 */
    s32         field_18;           /* +0x18 */
#ifdef __cplusplus
    /* the original's constructor and destructor: 0x001004d0 / 0x00100580, compiled from
       MemoryPoolManager_ctor / _dtor (config/symbol_aliases.csv); g_memPoolManager is built by the
       static initializer (0x0044c180), which registers the destructor */
    MemoryPoolManager();
    ~MemoryPoolManager();
#endif
} MemoryPoolManager;

extern MemoryPoolManager g_memPoolManager;      /* 0x004617a0 */
extern s32   g_memUseSystem;                    /* 0x004617e8 1: Mem_New, Mem_Alloc and
                                                   Mem_Delete use the C library's heap */
extern HeapManager g_heapManager;               /* 0x00461890 (Memory.cpp) */
extern HeapManager *g_heaps;                    /* 0x00404518 it */
extern MemoryPoolManager *g_memPools;           /* 0x00404500 it (cleared by its dtor) */

MemoryPoolManager *MemoryPoolManager_ctor(MemoryPoolManager *self);           /* 0x001004d0 */
MemoryPoolManager *MemoryPoolManager_dtor(MemoryPoolManager *self, short flag); /* 0x00100580 */
s32   Heap_BinIndex(u32 size);                                                  /* 0x00100620 */
HeapManager *HeapManager_ctor(HeapManager *self);                               /* 0x00100670 */
HeapManager *HeapManager_dtor(HeapManager *self, short flag);                   /* 0x001006c0 */
void  HeapManager_Reset(HeapManager *self);                                     /* 0x00100760 */
s32   HeapManager_AddHeap(HeapManager *self, void *base, s32 size, void *end);  /* 0x00100770 */
s32   HeapManager_SetCurrent(HeapManager *self, s32 id);                        /* 0x001008d0 */
MemoryHeap *HeapManager_Current(HeapManager *self);                             /* 0x001008e0 */
MemoryHeap *HeapManager_Find(HeapManager *self, s32 id);                        /* 0x001008f0 */
MemoryHeap *MemoryHeap_ctor(MemoryHeap *self);                                  /* 0x00100930 */
MemoryHeap *MemoryHeap_dtor(MemoryHeap *self, short flag);                      /* 0x00100960 */
void  MemoryHeap_Clear(MemoryHeap *self);                                       /* 0x00100a00 */
void  MemoryHeap_Init(MemoryHeap *self, void *base, s32 size, s16 id, void *end); /* 0x00100a10 */
void  MemoryHeap_Reset(MemoryHeap *self);                                       /* 0x00100b50 */
void *MemoryHeap_Alloc(MemoryHeap *self, u32 size, const char *file, int line); /* 0x00100b80 */
void *MemoryHeap_AllocAligned(MemoryHeap *self, s32 align, u32 size, const char *file,
                              int line);                                        /* 0x00100d90 */
void *MemoryHeap_Calloc(MemoryHeap *self, u32 n, u32 size, const char *file,
                        int line);                                              /* 0x00101060 */
void  MemoryHeap_Free(MemoryHeap *self, void *p);                               /* 0x00101100 */
void *MemoryHeap_Realloc(MemoryHeap *self, void *p, u32 size, const char *file,
                         int line);                                             /* 0x00101260 */
void  MemoryHeap_DumpFree(MemoryHeap *self);                                    /* 0x001014b0 */
void  MemoryHeap_DumpTree(MemoryHeap *self, HeapBlock *b);                      /* 0x00101560 */
void  MemoryHeap_Report(MemoryHeap *self, s32 a, s32 b);                        /* 0x001015d0 */
void  MemoryHeap_CheckAll(MemoryHeap *self);                                    /* 0x001015e0 */
void  MemoryHeap_Check(MemoryHeap *self);                                       /* 0x00101640 */
void  MemoryHeap_CheckFree(MemoryHeap *self);                                   /* 0x00101690 */
s32   MemoryHeap_TreeHolds(MemoryHeap *self, HeapBlock *node, HeapBlock *b, u32 size); /* 0x00101730 */
s32   MemoryHeap_BinHolds(MemoryHeap *self, HeapBlock *list, HeapBlock *b);    /* 0x00101810 */
void  MemoryHeap_CheckTree(MemoryHeap *self);                                   /* 0x00101860 */
void  MemoryHeap_WalkTree(MemoryHeap *self, HeapBlock *b);                      /* 0x00101870 */
void  MemoryHeap_BinAdd(MemoryHeap *self, HeapBlock *b, s32 bin);               /* 0x001018c0 */
void  MemoryHeap_BinRemove(MemoryHeap *self, HeapBlock *b, s32 bin);            /* 0x00101950 */
void  MemoryHeap_AddFree(MemoryHeap *self, HeapBlock *b, u32 size);             /* 0x001019b0 */
void  MemoryHeap_RemoveFree(MemoryHeap *self, HeapBlock *b, u32 size);          /* 0x00101b20 */
HeapBlock *MemoryHeap_FindFree(MemoryHeap *self, HeapBlock *node, u32 size);   /* 0x00101d80 */
void  MemoryHeap_Track(MemoryHeap *self, s32 bytes, s32 tag);                   /* 0x00101e50 */
void  MemoryHeap_OutOfMemory(MemoryHeap *self);                                 /* 0x00101e60 */

/* the front-ends (Memory.cpp; the others are in psx_render.h) */
void  Mem_Init(void);                                                           /* 0x00103af0 */
void  Mem_OnClaimed(void);                                                      /* 0x00103b00 */
void  Mem_OnSetup(void);                                                        /* 0x00103b10 */
void  Mem_Setup(void);                                                          /* 0x00103b20 */
void *Mem_Calloc(u32 n, u32 size, const char *file, int line);                  /* 0x00103d80 */
void  Mem_Report(void);                                                         /* 0x00103f80 */
void  Mem_Check(void);                                                          /* 0x00103fa0 */

#endif /* CURATED_MEMORY_POOL_H */
