/* MemoryPoolManager.cpp - curated reconstruction of TU
 * "MemoryPoolManager.cpp" (0x1004d0-0x101e8f, asserts at 0x41d580): the
 * memory system of curated/memory_pool.h - the pool manager (the pools'
 * names and sizes, g_memPoolManager made by the static initializer
 * 0x0044c180), the heap manager's methods (its instance is the Mem TU's),
 * and the heaps: blocks with 0x10 B headers and size footers, the free
 * ones of 0x10, 0x20 and 0x30 B kept in three bins, the others in a tree
 * by size; best fit, splitting, coalescing with both neighbours, each
 * call under the heap's lock; the debug checks and the free-list dump
 * (their tests compiled out). It ends with two inline virtuals of the
 * object headers (BaseObject's RefCount, GameObject's slot 13), emitted
 * here first. The VU0 clip helpers come before it; the vsnprintf block
 * follows at 0x101e90.
 *
 * Checked against the disassembly (the readable dump drops parts).
 */
#include "curated/vcall.h"
#include "curated/memory_pool.h"

typedef struct PeakStat PeakStat;
#include "curated/game_object.h"        /* BaseObject, GameObject */
#include "curated/psx_render.h"         /* Mem_*, strcpy, memset, memcpy */
#include "curated/psx_file_io.h"       /* fopen, fprintf, fclose */

extern PeakStat *PeakStat_ctor(PeakStat *self, u32 holdMs);                     /* 0x001458e0 */
extern void  PeakStat_Update(PeakStat *self, s32 value);                        /* 0x001459e0 */
extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);       /* 0x0034d060 */
extern void *__nw(u32 size);                                                    /* 0x0034d5a0 operator new */
extern int   GetThreadId(void);                                                 /* 0x0035a090 */
extern "C" int   snprintf(char *buf, u32 n, const char *fmt, ...);                  /* 0x001039d0 */

static const char kFile[] = "MemoryPoolManager.cpp";

MemoryPoolManager g_memPoolManager;             /* 0x004617a0 (static initializer
                                                   0x0044c180) */
MemoryPoolManager *g_memPools = &g_memPoolManager; /* 0x00404500 */
static u32  s_binSizes[3] = { 0x10, 0x20, 0x30 }; /* 0x00404508 */

static s32  s_trackTag;                         /* 0x004617c0 passed to Track */
static s32  s_field_4617d0;                     /* 0x004617d0 cleared by Init */
static s32  s_checkTree;                        /* 0x004617d8 the debug checks' switches */
static s32  s_checkFree;                        /* 0x004617e0 */
s32   g_memUseSystem;                           /* 0x004617e8 (cleared by Init) */
static void *s_dumpFile;                        /* 0x004617f0 */

/* a request rounded up to 0x10 (0 to 0x10) */
static inline s32 Heap_Round16(s32 size)
{
    if (size == 0)
        return 0x10;
    if (size % 16 != 0)
        size += 0x10 - size % 16;
    return size;
}

/* a block's size read as the 31-bit field it is (dsll32 / dsrl32 by 1;
   HEAPBLOCK_SIZE's mask is the word and-ed with 0x7fffffff) */
struct HeapSize31 { u32 n : 31; };
#define HEAPBLOCK_SIZE31(b)     (((HeapSize31 *)&(b)->size)->n)
#define HEAPBLOCK_NEXT31(b)     ((HeapBlock *)((u8 *)(b) + HEAPBLOCK_SIZE31(b) + 0x10))

/* a block made free of size n: flagged, unlinked, its footer written (the
   flag an unsigned long here: another type than the size's, or MWCC shares
   the two constants as an object and BinAdd's registers change) */
static inline void Block_SetFree(HeapBlock *b, u32 n, HeapBlock *parent)
{
    b->field_04 = 0;
    b->size = (b->size & 0x80000000ul) | n;
    b->size |= 0x80000000ul;
    b->parent = parent;
    b->left = NULL;
    b->right = NULL;
    HEAPBLOCK_FOOTER(b, n) = n;
}

/* a block taken: size n, owned by heap */
static inline void Block_SetUsed(HeapBlock *b, u32 n, MemoryHeap *heap)
{
    b->size &= ~HEAPBLOCK_FREE;
    b->size = (b->size & HEAPBLOCK_FREE) | n;
    b->heap = heap->id;
    HEAPBLOCK_FOOTER(b, n) = n;
}

/* a block taken: size n, owned by the heap of that id (inlined) */
static inline void Block_SetUsedBy(HeapBlock *b, u32 n, s16 id)
{
    b->size &= ~HEAPBLOCK_FREE;
    b->size = (b->size & HEAPBLOCK_FREE) | n;
    b->heap = id;
    HEAPBLOCK_FOOTER(b, n) = n;
}

/* ===================================================== the pool manager */

/* 0x001004d0 (164 B) MemoryPoolManager::MemoryPoolManager: one pool,
   "Unclaimed", of size 0 */
MemoryPoolManager *MemoryPoolManager_ctor(MemoryPoolManager *self)
{
    self->field_14 = -1;
    self->count = 1;
    self->field_10 = 0;
    self->names = (char (*)[0x80])Mem_AllocTemp(0x80, kFile, 0x44);
    self->sizes = (u32 *)Mem_AllocTemp(4, kFile, 0x45);
    self->field_0c = (u32 *)Mem_AllocTemp(4, kFile, 0x46);
    strcpy(self->names[0], "Unclaimed");
    self->sizes[0] = 0;
    self->field_0c[0] = 0;
    self->field_18 = 0;
    return self;
}

/* 0x00100580 (156 B) MemoryPoolManager::~MemoryPoolManager */
MemoryPoolManager *MemoryPoolManager_dtor(MemoryPoolManager *self, short flag)
{
    if (self != NULL) {
        if (self->names != NULL)
            Mem_Free(self->names, kFile, 0x4f);
        if (self->sizes != NULL)
            Mem_Free(self->sizes, kFile, 0x50);
        if (self->field_0c != NULL)
            Mem_Free(self->field_0c, kFile, 0x51);
        g_memPools = NULL;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00100620 (68 B) the bin of a free block of size (0 .. 2), or -1 */
s32 Heap_BinIndex(u32 size)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        if (size == s_binSizes[i])
            return i;
    }
    return -1;
}

/* ===================================================== the heap manager */

/* 0x00100670 (68 B) HeapManager::HeapManager: eight heaps */
HeapManager *HeapManager_ctor(HeapManager *self)
{
    __construct_array(self->heaps, (void *)MemoryHeap_ctor, (void *)MemoryHeap_dtor,
                      sizeof(MemoryHeap), 8);
    return self;
}

/* 0x001006c0 (152 B) HeapManager::~HeapManager */
HeapManager *HeapManager_dtor(HeapManager *self, short flag)
{
    s32 i;

    if (self != NULL) {
        for (i = 0; i < 8; i++)
            MemoryHeap_Reset(&self->heaps[i]);
        __destroy_arr(self->heaps, (void *)MemoryHeap_dtor, sizeof(MemoryHeap), 8);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00100760 (16 B) */
void HeapManager_Reset(HeapManager *self)
{
    self->current = -1;
    self->count = 0;
}

/* 0x00100770 (344 B) the region base (size bytes, to end) made a heap:
   the first time all are cleared and heap 0 is used, then the first
   unused one (none: a crash, as the original); its id */
s32 HeapManager_AddHeap(HeapManager *self, void *base, s32 size, void *end)
{
    static s32 s_started = 0;           /* 0x004617c8, guarded */
    MemoryHeap *heap = NULL;
    s32 i, id;
    s32 j;

    if (s_started == 0) {
        HeapManager_Reset(self);
        s_started = 1;
        self->field_00 = 1;
        for (i = 0; i < 8; i++)
            MemoryHeap_Clear(&self->heaps[i]);
        heap = &self->heaps[0];
        id = self->count++;
        MemoryHeap_Init(heap, base, size, (s16)id, end);
        return self->count - 1;
    }
    for (j = 0; j < 8; j++) {
        if (self->heaps[j].id == -1) {
            heap = &self->heaps[j];
            break;
        }
    }
    id = self->count++;
    MemoryHeap_Init(heap, base, size, (s16)id, end);
    return self->count - 1;
}

/* 0x001008d0 (12 B) makes id the current heap; the previous one back */
s32 HeapManager_SetCurrent(HeapManager *self, s32 id)
{
    s32 old = self->current;

    self->current = id;
    return old;
}

/* 0x001008e0 (8 B..) the current heap (none: NULL) */
MemoryHeap *HeapManager_Current(HeapManager *self)
{
    return HeapManager_Find(self, self->current);
}

/* 0x001008f0 (64 B) the heap of id */
MemoryHeap *HeapManager_Find(HeapManager *self, s32 id)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        MemoryHeap *h = &self->heaps[i];

        if (id == h->id)
            return h;
    }
    return NULL;
}

/* ============================================================ the heaps */

/* 0x00100930 (48 B) MemoryHeap::MemoryHeap: its peak statistic (held 5 s) */
MemoryHeap *MemoryHeap_ctor(MemoryHeap *self)
{
    PeakStat_ctor((PeakStat *)self->peak, 5000);
    return self;
}

/* 0x00100960 (160 B) MemoryHeap::~MemoryHeap: its objects destroyed */
MemoryHeap *MemoryHeap_dtor(MemoryHeap *self, short flag)
{
    BaseObject *o;
    s32 i;

    if (self != NULL) {
        for (i = 0; i < 5; i++) {
            o = (BaseObject *)self->objects[i];
            if (o != NULL)
                VIRTUAL_CALL(o, vptr, 0x08, void (*)(BaseObject *, short))(o, 1);
        }
        MemoryHeap_Reset(self);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00100a00 (12 B) unused */
void MemoryHeap_Clear(MemoryHeap *self)
{
    self->id = -1;
}

/* 0x00100a10 (308 B) the region base (size bytes, to end) as one free
   block and an end marker; the bins, the objects and the checks cleared;
   the lock made */
void MemoryHeap_Init(MemoryHeap *self, void *base, s32 size, s16 id, void *end)
{
    void *lock;

    if (self->initialized == 0) {
        self->field_40 = 0;
        self->field_44 = 0;
        self->base = (HeapBlock *)base;
        self->size = size;
        self->id = id;
        {
            HeapBlock *first = self->base;

            first->prevSize = 0;
            first->left = NULL;
            first->right = NULL;
            MemoryHeap_AddFree(self, first, size - 0x20);
        }
        self->last = HEAPBLOCK_NEXT31(self->freeTree);
        self->last->size = 0x10;
        self->last->size = HEAPBLOCK_SIZE31(self->last);
        self->end = (u8 *)end;
        self->span = (s32)((u8 *)self->end - (u8 *)self->base);
        self->field_48 = 0;
        s_field_4617d0 = 0;
        s_checkTree = 0;
        s_checkFree = 0;
        self->bins[0] = NULL;
        self->bins[1] = NULL;
        self->bins[2] = NULL;
        self->objects[0] = NULL;
        self->objects[1] = NULL;
        self->objects[2] = NULL;
        self->objects[3] = NULL;
        self->objects[4] = NULL;
        g_memUseSystem = 0;
        self->field_4c = 1;
        PeakStat_Update((PeakStat *)self->peak, self->field_4c);
        lock = __nw(0x18);
        if (lock != NULL)
            lock = PSXEOLock_ctor(lock);
        self->lock = (Lock *)lock;
        self->initialized = 1;
    }
}

/* 0x00100b50 (40 B) a used heap marked unused */
void MemoryHeap_Reset(MemoryHeap *self)
{
    if (!(self->id == -1)) {
        self->initialized = 0;
        self->size = 0;
        self->base = NULL;
        self->id = -1;
    }
}

/* 0x00100b80 (528 B) size bytes (rounded to 0x10), best fit; a larger
   block is split (refound with room for the rest's header) */
void *MemoryHeap_Alloc(MemoryHeap *self, u32 size, const char *file, int line)
{
    AutoLock al;
    HeapBlock *b;
    u32 bsize;
    HeapBlock *rest;
    u32 restSize;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    size = (u32)Heap_Round16((s32)size);
    b = MemoryHeap_FindFree(self, self->freeTree, size);
    if (b == NULL) {
        MemoryHeap_OutOfMemory(self);
        AutoLock_dtor(&al, -1);
        return NULL;
    }
    bsize = (u32)b->size & 0x7fffffff;
    rest = NULL;
    if ((s32)size < (s32)bsize) {
        b = MemoryHeap_FindFree(self, self->freeTree, size + 0x20);
        if (b == NULL) {
            MemoryHeap_OutOfMemory(self);
            AutoLock_dtor(&al, -1);
            return NULL;
        }
        bsize = HEAPBLOCK_SIZE(b);
        rest = (HeapBlock *)((u8 *)b + size + 0x10);
        restSize = bsize - size - 0x10;
    }
    if (rest != NULL) {
        MemoryHeap_RemoveFree(self, b, bsize);
        MemoryHeap_AddFree(self, rest, restSize);
    } else {
        MemoryHeap_RemoveFree(self, b, bsize);
    }
    if (rest == NULL) {
        Block_SetUsedBy(b, bsize, self->id);
    } else {
        Block_SetUsedBy(b, size, self->id);
    }
    MemoryHeap_Track(self, (s32)size, s_trackTag);
    AutoLock_dtor(&al, -1);
    return (u8 *)b + 0x10;
}

/* an alignment rounded up to a power of two, 0x20 the least (inlined) */
static inline s32 Heap_Pow2(s32 a)
{
    s32 n;

    if ((a & (a - 1)) != 0) {
        for (n = 0x20; (u64)n < (u64)a; n <<= 1)
            ;
        return n;
    }
    return a;
}

/* 0x00100d90 (716 B) size bytes on an align boundary (a power of two from
   0x20; up to 0x10 a plain Alloc): enough taken for the alignment, the
   block moved up to it, the space before and after given back */
void *MemoryHeap_AllocAligned(MemoryHeap *self, s32 align, u32 size, const char *file, int line)
{
    AutoLock al;
    u8 *p;
    u8 *q;
    HeapBlock *b;
    s32 total, gap, end;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    if ((s32)align < 0x11) {
        void *r = MemoryHeap_Alloc(self, size, file, line);

        AutoLock_dtor(&al, -1);
        return r;
    }
    align = Heap_Pow2(align);
    size = (u32)Heap_Round16((s32)size);
    total = (s32)(align + size + 0x30);
    p = (u8 *)MemoryHeap_Alloc(self, (u32)total, file, line);
    if ((u64)(u32)p % align == 0) {                 /* (__umoddi3) */
        MemoryHeap_AddFree(self, (HeapBlock *)(p + size), (u32)(total - (s32)size - 0x10));
        HeapBlock *b2 = (HeapBlock *)(p - 0x10);
        Block_SetUsedBy(b2, size, self->id);
        MemoryHeap_Track(self, -total, s_trackTag);
        MemoryHeap_Track(self, (s32)size, s_trackTag);
        AutoLock_dtor(&al, -1);
        return p;
    }
    q = (u8 *)(s32)(-(s64)align & (u64)(u32)(p + align - 1));
    b = (HeapBlock *)(q - 0x10);
    gap = (s32)((u8 *)b - p);
    end = (s32)(p + total);
    if (gap < 0x10) {
        q = (u8 *)(s32)(-(s64)align & (u64)(u32)(align + (u32)q));
        b = (HeapBlock *)(q - 0x10);
        gap = (s32)((u8 *)b - p);
    }
    MemoryHeap_AddFree(self, (HeapBlock *)(q + size), (u32)(end - (s32)(q + size + 0x10)));
    Block_SetUsedBy(b, size, self->id);
    MemoryHeap_AddFree(self, (HeapBlock *)(p - 0x10), (u32)gap);
    MemoryHeap_Track(self, -total, s_trackTag);
    MemoryHeap_Track(self, (s32)size, s_trackTag);
    AutoLock_dtor(&al, -1);
    return q;
}

/* 0x00101060 (160 B) n x size bytes, zeroed */
void *MemoryHeap_Calloc(MemoryHeap *self, u32 n, u32 size, const char *file, int line)
{
    AutoLock al;
    void *p;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    p = MemoryHeap_Alloc(self, n * size, file, line);
    memset(p, 0, n * size);
    AutoLock_dtor(&al, -1);
    return p;
}

/* 0x00101100 (344 B) p given back, merged with a free block before and
   after it */
void MemoryHeap_Free(MemoryHeap *self, void *p)
{
    AutoLock al;
    HeapBlock *next;
    HeapBlock *prev;
    u32 total;
    u32 prevSize;
    HeapBlock *b;
    u32 size;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    if (p == NULL) {
        AutoLock_dtor(&al, -1);
        return;
    }
    b = (HeapBlock *)((u8 *)p - 0x10);
    size = (u32)b->size & 0x7fffffff;
    if (self->freeTree == NULL) {
        MemoryHeap_AddFree(self, b, size);
        AutoLock_dtor(&al, -1);
        return;
    }
    prevSize = b->prevSize;
    prev = (HeapBlock *)(((s32)prevSize > 0) ? (HeapBlock *)((u8 *)b - (prevSize + 0x10)) : NULL);
    next = (HeapBlock *)((u8 *)b + size + 0x10);
    total = size;
    if (prev != NULL && (prev->size & HEAPBLOCK_FREE)) {
        total += prevSize + 0x10;
        MemoryHeap_RemoveFree(self, prev, HEAPBLOCK_SIZE(prev));
    } else {
        prev = b;
    }
    if (next != NULL && (next->size & HEAPBLOCK_FREE)) {
        total += HEAPBLOCK_SIZE(next) + 0x10;
        MemoryHeap_RemoveFree(self, next, HEAPBLOCK_SIZE(next));
    }
    prev->parent = NULL;
    prev->left = NULL;
    prev->right = NULL;
    MemoryHeap_AddFree(self, prev, total);
    AutoLock_dtor(&al, -1);
}

/* 0x00101260 (592 B) p resized: in place when the next block is free and
   large enough (its rest split off unless 0x20 or less), else moved */
void *MemoryHeap_Realloc(MemoryHeap *self, void *p, u32 size, const char *file, int line)
{
    AutoLock al;
    HeapBlock *b, *next, *rest;
    u32 cur, nsize, need;
    s32 left;
    void *q;

    AutoLock_ctor(&al, GetThreadId(), self->lock);
    if (size == 0 && p != NULL) {
        MemoryHeap_Free(self, p);
        AutoLock_dtor(&al, -1);
        return NULL;
    }
    if (p == NULL) {
        q = MemoryHeap_Alloc(self, size, file, line);
        AutoLock_dtor(&al, -1);
    } else {
        size = (u32)Heap_Round16((s32)size);
        b = (HeapBlock *)((u8 *)p - 0x10);
        cur = (u32)b->size & 0x7fffffff;
        if (size == cur) {
            AutoLock_dtor(&al, -1);
            return p;
        }
        next = (HeapBlock *)((u8 *)b + cur + 0x10);
        need = size - cur;
        nsize = HEAPBLOCK_SIZE(next);
        if ((s32)cur < (s32)size && (next->size & HEAPBLOCK_FREE) &&
            (s32)nsize >= (s32)need) {
            left = (s32)(nsize - need);
            rest = NULL;
            if (!(left <= 0x20))
            rest = (HeapBlock *)((u8 *)b + size + 0x10);
        else
            size = cur + nsize + 0x10;
        MemoryHeap_RemoveFree(self, next, nsize);
        Block_SetUsedBy(b, size, self->id);
        if (rest != NULL)
            MemoryHeap_AddFree(self, rest, (u32)left);
        AutoLock_dtor(&al, -1);
        return p;
        }
        q = MemoryHeap_Alloc(self, size, file, line);
        memcpy(q, p, (!((s32)size > (s32)cur)) ? size : cur);
        MemoryHeap_Free(self, p);
        AutoLock_dtor(&al, -1);
    }
    return q;
}

/* 0x001014b0 (164 B) the free tree written to MemPoolFreeList<n>.txt */
void MemoryHeap_DumpFree(MemoryHeap *self)
{
    static s32 s_dumpIndex = 0;         /* 0x004617f8, guarded */
    char name[0x104];

    s_dumpIndex++;
    snprintf(name, 0x104, "MemPoolFreeList%02d.txt", s_dumpIndex);
    s_dumpFile = fopen(name, "w");
    if (s_dumpFile != NULL) {
        MemoryHeap_DumpTree(self, self->freeTree);
        fclose(s_dumpFile);
    }
}

/* 0x00101560 (104 B) a subtree in size order: "address size" */
void MemoryHeap_DumpTree(MemoryHeap *self, HeapBlock *b)
{
    if (b != NULL) {
        MemoryHeap_DumpTree(self, b->left);
        fprintf(s_dumpFile, "0x%08x\t%d\r\n", b, HEAPBLOCK_SIZE(b));
        MemoryHeap_DumpTree(self, b->right);
    }
}

/* 0x001015d0 (8 B) empty (Mem_Report's) */
void MemoryHeap_Report(MemoryHeap *self, s32 a, s32 b)
{
}

/* 0x001015e0 (92 B) Check with both checks on */
void MemoryHeap_CheckAll(MemoryHeap *self)
{
    s32 tree = s_checkTree, free = s_checkFree;

    s_checkTree = 1;
    s_checkFree = 1;
    MemoryHeap_Check(self);
    s_checkTree = tree;
    s_checkFree = free;
}

/* 0x00101640 (76 B) */
void MemoryHeap_Check(MemoryHeap *self)
{
    if (s_checkTree != 0)
        MemoryHeap_CheckTree(self);
    if (s_checkFree != 0)
        MemoryHeap_CheckFree(self);
}

/* 0x00101690 (160 B) every free block found in the tree or its bin (one
   missing: the free list dumped) */
void MemoryHeap_CheckFree(MemoryHeap *self)
{
    HeapBlock *b;

    for (b = self->base; b != self->last; b = HEAPBLOCK_NEXT(b)) {
        u32 size = HEAPBLOCK_SIZE(b);

        if ((b->size & HEAPBLOCK_FREE) && s_checkTree != 0 &&
            !MemoryHeap_TreeHolds(self, self->freeTree, b, size))
            MemoryHeap_DumpFree(self);
    }
}

/* 0x00101730 (224 B) b (of size) in the subtree node, or in its bin */
s32 MemoryHeap_TreeHolds(MemoryHeap *self, HeapBlock *node, HeapBlock *b, u32 size)
{
    s32 bin;

    if (node == NULL)
        return 0;
    if (node == b)
        return 1;
    bin = Heap_BinIndex(size);
    if (bin != -1)
        return MemoryHeap_BinHolds(self, self->bins[bin], b);
    if (!((s32)size >= (s32)HEAPBLOCK_SIZE(node)))
        return MemoryHeap_TreeHolds(self, node->left, b, size);
    return MemoryHeap_TreeHolds(self, node->right, b, size);
}

/* 0x00101810 (64 B) b in the bin list */
s32 MemoryHeap_BinHolds(MemoryHeap *self, HeapBlock *list, HeapBlock *b)
{
    if (list == NULL)
        return 0;
    for (; list != NULL; list = list->right) {
        if (list == b)
            return 1;
    }
    return 0;
}

/* 0x00101860 (8 B) the tree walked (its checks compiled out) */
void MemoryHeap_CheckTree(MemoryHeap *self)
{
    MemoryHeap_WalkTree(self, self->freeTree);
}

/* 0x00101870 (80 B) */
void MemoryHeap_WalkTree(MemoryHeap *self, HeapBlock *b)
{
    if (b != NULL) {
        MemoryHeap_WalkTree(self, b->left);
        MemoryHeap_WalkTree(self, b->right);
    }
}

/* 0x001018c0 (144 B) b made a free block of the bin's size, pushed on it */
void MemoryHeap_BinAdd(MemoryHeap *self, HeapBlock *b, s32 bin)
{
    HeapBlock *head;
    u32 n;

    head = self->bins[bin];
    n = s_binSizes[bin];
    Block_SetFree(b, n, NULL);
    b->left = NULL;
    if (head == NULL) {
        self->bins[bin] = b;
        b->right = NULL;
    } else {
        b->right = head;
        b->right->left = b;
        self->bins[bin] = b;
    }
}

/* 0x00101950 (96 B) b unlinked from its bin */
void MemoryHeap_BinRemove(MemoryHeap *self, HeapBlock *b, s32 bin)
{
    HeapBlock *prev, *next;

    if (b == self->bins[bin]) {
        self->bins[bin] = b->right;
        if (b->right != NULL)
            b->right->left = NULL;
        return;
    }
    prev = b->left;
    next = b->right;
    prev->right = next;
    if (next != NULL)
        next->left = prev;
}

/* 0x001019b0 (368 B) b made a free block of size: into its bin, or into
   the tree (equal sizes to the right) */
void MemoryHeap_AddFree(MemoryHeap *self, HeapBlock *b, u32 size)
{
    HeapBlock *node;
    HeapBlock *next;
    s32 bin = Heap_BinIndex(size);

    if (bin != -1) {
        MemoryHeap_BinAdd(self, b, bin);
        return;
    }
    node = self->freeTree;
    if (node == NULL) {
        Block_SetFree(b, size, node);
        self->freeTree = b;
        return;
    }
    for (;;) {
        if (size >= HEAPBLOCK_SIZE(node)) {
            next = node->right;
            if (next == NULL) {
                Block_SetFree(b, size, node);
                node->right = b;
                return;
            }
            node = next;
        } else {
            next = node->left;
            if (next == NULL) {
                Block_SetFree(b, size, node);
                node->left = b;
                return;
            }
            node = next;
        }
    }
}

/* 0x00101b20 (608 B) b (of size) taken out of its bin or the tree (a node
   with two children replaced by its right child, the left subtree hung
   under the right's leftmost) */
void MemoryHeap_RemoveFree(MemoryHeap *self, HeapBlock *b, u32 size)
{
    HeapBlock *n;
    s32 bin = Heap_BinIndex(size);

    if (bin != -1) {
        MemoryHeap_BinRemove(self, b, bin);
        return;
    }
    if (b->left == NULL && b->right == NULL) {
        if (b->parent != NULL) {
            if (b->parent->left == b)
                b->parent->left = NULL;
            if (b->parent->right == b)
                b->parent->right = NULL;
        }
        if (b == self->freeTree)
            self->freeTree = NULL;
    } else if (b->left == NULL && b->right != NULL) {
        if (b->parent != NULL) {
            if (b->parent->left == b)
                b->parent->left = b->right;
            if (b->parent->right == b)
                b->parent->right = b->right;
            b->right->parent = b->parent;
        }
        if (b == self->freeTree) {
            self->freeTree = b->right;
            if (self->freeTree != NULL)
                self->freeTree->parent = NULL;
        }
    } else if (b->left != NULL && b->right == NULL) {
        if (b->parent != NULL) {
            if (b->parent->left == b)
                b->parent->left = b->left;
            if (b->parent->right == b)
                b->parent->right = b->left;
            b->left->parent = b->parent;
        }
        if (b == self->freeTree) {
            self->freeTree = b->left;
            if (self->freeTree != NULL)
                self->freeTree->parent = NULL;
        }
    } else {
        n = b->right;
        while (n->left != NULL)
            n = n->left;
        n->left = b->left;
        b->left->parent = n;
        if (b->parent != NULL) {
            if (b->parent->left == b)
                b->parent->left = b->right;
            else if (b->parent->right == b)
                b->parent->right = b->right;
            if (b->right != NULL)
                b->right->parent = b->parent;
        }
        if (b == self->freeTree) {
            self->freeTree = b->right;
            if (self->freeTree != NULL)
                self->freeTree->parent = NULL;
        }
    }
}

/* 0x00101d80 (208 B) a free block for size: its bin's first, else the
   smallest in the subtree node of at least size (an exact one at once) */
HeapBlock *MemoryHeap_FindFree(MemoryHeap *self, HeapBlock *node, u32 size)
{
    HeapBlock *r;
    u32 n;
    s32 bin = Heap_BinIndex(size);

    if (bin != -1 && self->bins[bin] != NULL)
        return self->bins[bin];
    if (node == NULL || HEAPBLOCK_SIZE(node) == size)
        return node;
    n = HEAPBLOCK_SIZE(node);
    if (n < size)
        return MemoryHeap_FindFree(self, node->right, size);
    r = MemoryHeap_FindFree(self, node->left, size);
    return (r == NULL) ? node : r;
}

/* 0x00101e50 (8 B) the allocation statistics (compiled out) */
void MemoryHeap_Track(MemoryHeap *self, s32 bytes, s32 tag)
{
}

/* 0x00101e60 (8 B) out of memory (compiled out) */
void MemoryHeap_OutOfMemory(MemoryHeap *self)
{
}

/* ================================== inline virtuals emitted here first */

/* 0x00101e70 (8 B) GameObject vtable slot 13 (between Tick and
   PrepareGeom): 1 */
int GameObject_Slot13(GameObject *self)
{
    return 1;
}

/* 0x00101e80 (8 B) BaseObject vtable slot 3 */
s64 BaseObject_RefCount(BaseObject *self)
{
    return self->refCount;
}
