// cc: 2.96 -O2 -G0
/* Memory of the network library: the game can give its own allocator */
#include "net.h"

extern void *malloc(u32 size);
extern void free(void *p);
typedef void *(*AllocFunc)(u32 size);
typedef void (*FreeFunc)(void *p);
extern AllocFunc g_mem_alloc; /* 0x00414420 */
extern FreeFunc g_mem_free; /* 0x00414424 */
int memAlignAddress(u32 *out, u32 address, u16 align);

/* 0x0037ccb0 (120 B) with the game's allocator, or malloc */
int memAlloc(void **out, unsigned long size)
{
    if (g_mem_alloc == 0) {
        *out = malloc(size);
        if (*out == 0) return MEM_ERR;
    } else {
        *out = g_mem_alloc(size);
        if (*out == 0) return MEM_ERR;
    }
    return MEM_OK;
}

/* 0x0037cd28 (112 B) memory filled with 0; address: of the pointer */
int memAllocClear(void *address, unsigned long size)
{
    void **out = address;
    int r;

    if (out == 0) return MEM_ERR;
    *out = 0;
    r = memAlloc(out, size);
    if (r != 0) return r;
    if (*out != 0) {
        memset(*out, 0, size);
        return MEM_OK;
    }
    return MEM_ERR;
}

/* 0x0037cd98 (88 B) frees and sets the pointer to 0; address: of the pointer */
int memFree(void *address)
{
    void **p = address;
    if (*p != 0) {
        if (g_mem_free == 0) free(*p);
        else g_mem_free(*p);
        *p = 0;
    }
    return MEM_OK;
}

/* 0x0037cdf0 (144 B) aligned memory, not cleared */
int memAllocAlignedRaw(AlignedMem *m, u32 size, u16 align)
{
    int r;

    if (m == 0 || size == 0) return MEM_ERR;
    m->base = 0;
    m->ptr = 0;
    if (align >= 2) {
        size += align - 1;
        size += align - size % align;
    }
    r = memAlloc(&m->base, size);
    if (r == 0) r = memAlignAddress((u32 *)&m->ptr, (u32)m->base, align);
    return r;
}

/* 0x0037ce80 (112 B) aligned memory filled with 0 */
int memAllocAligned(AlignedMem *m, u32 size, u16 align)
{
    int r;

    if (m != 0 && size != 0) {
        m->base = 0;
        m->ptr = 0;
        r = memAllocAlignedRaw(m, size, align);
        if (r != 0) return r;
        if (m->ptr != 0) {
            memset(m->ptr, 0, size);
            return MEM_OK;
        }
    }
    return MEM_ERR;
}

/* 0x0037cef0 (80 B) frees what memAllocAligned gave */
int memFreeAligned(AlignedMem *m)
{
    int r;

    if (m == 0) return MEM_ERR;
    if (m->base != 0) {
        r = memFree(&m->base);
        if (r != 0) return r;
        m->base = 0;
    }
    m->ptr = 0;
    return MEM_OK;
}

/* 0x0037cf40 (24 B) the game's allocator; 0, 0: malloc and free */
int memSetCallbacks(AllocFunc alloc, FreeFunc release)
{
    g_mem_alloc = alloc;
    g_mem_free = release;
    return MEM_OK;
}

/* 0x0037cf58 (72 B) the next multiple of align */
int memAlignAddress(u32 *out, u32 address, u16 align)
{
    u32 r;

    if (out == 0 || address == 0) return MEM_ERR;
    *out = address;
    if (align >= 2) {
        r = address % align;
        if (r != 0) *out = address + (align - r);
    }
    return MEM_OK;
}
