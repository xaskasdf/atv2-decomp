/* Memory.cpp - curated reconstruction of the assert-less TU of the Mem_*
 * front-ends (0x103af0-0x103faf; our name): the heap manager g_heaps
 * (made with an unused heap by the static initializer 0x0044c1c0), the
 * default heap set up on the first allocation - the largest block the C
 * library gives from the RDRAM above the program and its stack - and the
 * allocation calls the engine makes (file and line passed, not kept),
 * through the C library's heap instead while g_memUseSystem is set. The
 * vsnprintf block ends before it; Game.cpp follows at 0x103fb0.
 *
 * Checked against the disassembly.
 */
#include "curated/memory_pool.h"
#include "curated/psx_render.h"         /* the Mem_* prototypes */

extern void *malloc(u32 size);                                                  /* 0x0036bd98 */
extern void  free(void *p);                                                     /* 0x0036bdf0 */

#define MEM_TOP                 0x02000000      /* 32 MB of RDRAM */
extern char _end[];                     /* 0x00525900 the program's end (linker) */
extern char _stack_size[];              /* 0x00080000 (linker) */
#define PROGRAM_END             ((u32)_end)
#define STACK_SIZE              ((u32)_stack_size)

#define BLOCK_HEAP(p)           (((HeapBlock *)((u8 *)(p) - 0x10))->heap)

static MemoryHeap s_unusedHeap;                 /* 0x00461810 constructed, not used */
static MemoryHeap *s_defaultHeap;               /* 0x00461870 */
HeapManager g_heapManager;                      /* 0x00461890 */
HeapManager *g_heaps = &g_heapManager;          /* 0x00404518 */

/* 0x00103af0 (8 B) nothing to do (the heap is made on demand) */
void Mem_Init(void)
{
}

/* 0x00103b00 (8 B) the hook after the region is claimed */
void Mem_OnClaimed(void)
{
}

/* 0x00103b10 (8 B) the hook before */
void Mem_OnSetup(void)
{
}

/* 0x00103b20 (256 B) the default heap made once: the RDRAM above the
   program, its stack and two pages, 4 KB less each time the C library
   refuses it; added to the heap manager and made current */
void Mem_Setup(void)
{
    HeapManager *m = g_heaps;
    s32 size, id;
    u32 top;
    void *p;
    u8 *end;

    if (m->field_00 != 0)
        return;
    m->base = NULL;
    Mem_OnSetup();
    top = PROGRAM_END + (STACK_SIZE + 0x1000);
    top += 0x1000;
    size = MEM_TOP - (s32)top;
    size -= 0x10;
    p = malloc((u32)size);
    while (p == NULL) {
        size -= 0x1000;
        p = malloc((u32)size);
    }
    g_heaps->size = size;
    g_heaps->base = p;
    end = (u8 *)g_heaps->base + size;
    Mem_OnClaimed();
    id = HeapManager_AddHeap(g_heaps, g_heaps->base, g_heaps->size, end);
    HeapManager_SetCurrent(g_heaps, id);
    s_defaultHeap = HeapManager_Find(g_heaps, id);
}

/* 0x00103c20 (92 B) from the current heap */
void *Mem_AllocTemp(u32 size, const char *file, int line)
{
    Mem_Setup();
    return MemoryHeap_Alloc(HeapManager_Current(g_heaps), size, file, line);
}

/* 0x00103c80 (108 B) */
void *Mem_AllocAligned(u32 align, u32 size, const char *file, int line)
{
    Mem_Setup();
    return MemoryHeap_AllocAligned(HeapManager_Current(g_heaps), align, size, file, line);
}

/* 0x00103cf0 (136 B) in ptr's heap (none: the current one) */
void *Mem_Realloc(void *ptr, u32 size, const char *file, int line)
{
    MemoryHeap *heap;

    Mem_Setup();
    heap = (ptr != NULL) ? HeapManager_Find(g_heaps, BLOCK_HEAP(ptr)) : HeapManager_Current(g_heaps);
    return MemoryHeap_Realloc(heap, ptr, size, file, line);
}

/* 0x00103d80 (108 B) */
void *Mem_Calloc(u32 n, u32 size, const char *file, int line)
{
    Mem_Setup();
    return MemoryHeap_Calloc(HeapManager_Current(g_heaps), n, size, file, line);
}

/* 0x00103df0 (64 B) to its heap */
void Mem_Free(void *ptr, const char *file, int line)
{
    if (ptr != NULL)
        MemoryHeap_Free(HeapManager_Find(g_heaps, BLOCK_HEAP(ptr)), ptr);
}

/* 0x00103e30 (60 B) operator new's */
void *Mem_New(u32 size, const char *file, int line)
{
    if (g_memUseSystem != 0)
        return malloc(size);
    return Mem_AllocTemp(size, file, line);
}

/* 0x00103e70 (100 B) operator delete's */
void Mem_Delete(void *ptr)
{
    if (ptr != NULL) {
        if (g_memUseSystem == 1)
            free(ptr);
        else
            MemoryHeap_Free(HeapManager_Find(g_heaps, BLOCK_HEAP(ptr)), ptr);
    }
}

/* 0x00103ee0 (60 B) the same as Mem_New */
void *Mem_Alloc(u32 size, const char *file, int line)
{
    if (g_memUseSystem != 0)
        return malloc(size);
    return Mem_AllocTemp(size, file, line);
}

/* 0x00103f20 (96 B) */
void Mem_FreeUntagged(void *ptr)
{
    if (ptr != NULL) {
        if (g_memUseSystem != 0)
            free(ptr);
        else
            MemoryHeap_Free(HeapManager_Find(g_heaps, BLOCK_HEAP(ptr)), ptr);
    }
}

/* 0x00103f80 (28 B) the default heap's report */
void Mem_Report(void)
{
    MemoryHeap_Report(s_defaultHeap, 0, 1);
}

/* 0x00103fa0 (12 B) the default heap checked */
void Mem_Check(void)
{
    MemoryHeap_CheckAll(s_defaultHeap);
}
