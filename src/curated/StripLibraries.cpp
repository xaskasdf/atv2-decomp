/* StripLibraries.cpp - curated reconstruction of the TU at
 * 0x1d30d0-0x1d376f (no asserts but DynamicArray.h's; the name is ours):
 * the strip libraries by name, g_stripLibraries (see
 * curated/renderable_object.h), and the DynamicArray.h template
 * functions for its entries. TextureMapStringTable.cpp ends before it;
 * InstanceMaster.cpp follows at 0x1d3770.
 *
 * Checked against the disassembly.
 */
#include "curated/renderable_object.h"

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */

static const char kArrayFile[] = "DynamicArray.h";

StripLibraries *g_stripLibraries;               /* 0x004a2568 */

StripLibArray *StripLibArray_ctor(StripLibArray *self, s32 capacity, s32 maxSize);
StripLibArray *StripLibArray_dtor(StripLibArray *self, short flag);
StripLibEntry *StripLibArray_At(StripLibArray *self, s32 i);

/* 0x001d30d0 (64 B) room for 10 to start, made the global one */
StripLibraries *StripLibraries_ctor(StripLibraries *self)
{
    StripLibArray_ctor(&self->array, 10, 100000);
    g_stripLibraries = self;
    self->count = 0;
    return self;
}

/* 0x001d3110 (92 B) */
StripLibraries *StripLibraries_dtor(StripLibraries *self, short flag)
{
    if (self != NULL) {
        g_stripLibraries = NULL;
        StripLibArray_dtor(&self->array, -1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d3170 (104 B) */
void StripLibraries_Add(StripLibraries *self, const char *name, struct StripLibrary *lib)
{
    StripLibArray_At(&self->array, self->count)->lib = lib;
    strcpy(StripLibArray_At(&self->array, self->count)->name, name);
    self->count++;
}

/* 0x001d31e0 (132 B) the library of that name, NULL with none */
struct StripLibrary *StripLibraries_Find(StripLibraries *self, const char *name)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (strcmp(StripLibArray_At(&self->array, i)->name, name) == 0)
            return StripLibArray_At(&self->array, i)->lib;
    }
    return NULL;
}

/* ============================================= DynamicArray<StripLibEntry> */

/* 0x001d3270 (100 B) */
StripLibArray *StripLibArray_ctor(StripLibArray *self, s32 capacity, s32 maxSize)
{
    self->useDefault = 0;
    self->capacity = capacity;
    self->maxSize = maxSize;
    self->used = 0;
    if (self->capacity > 0)
        self->data = (StripLibEntry *)Mem_Alloc(self->capacity * sizeof(StripLibEntry),
                                                kArrayFile, 55);
    else
        self->data = NULL;
    return self;
}

/* 0x001d32e0 (96 B) */
StripLibArray *StripLibArray_dtor(StripLibArray *self, short flag)
{
    if (self != NULL) {
        if (self->data != NULL)
            Mem_FreeUntagged(self->data);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

int   StripLibArray_Resize(StripLibArray *self, s32 n);

/* 0x001d3340 (112 B) element i, the array grown to twice past it when
   needed */
StripLibEntry *StripLibArray_At(StripLibArray *self, s32 i)
{
    if (!(i < self->capacity))
        StripLibArray_Resize(self, (i + 1) * 2);
    if (i + 1 > self->used)
        self->used = i + 1;
    return &self->data[i];
}

/* 0x001d33b0 (960 B) room for n elements, the old ones copied; 0 when n
   is not positive or the memory is not there. The new elements would
   take def, but the count compared is already the smaller (as the
   original). */
int StripLibArray_Resize(StripLibArray *self, s32 n)
{
    StripLibEntry *old;
    s32 m, i;

    if (n < 1)
        return 0;
    if (n < self->capacity)
        self->used = n - 1;
    old = self->data;
    self->data = (StripLibEntry *)Mem_Alloc(n * sizeof(StripLibEntry), kArrayFile, 75);
    if (self->data == NULL)
        return 0;
    m = self->capacity;
    m = (m < n) ? m : n;
    for (i = 0; i < m; i++)
        self->data[i] = old[i];
    if (self->capacity < m && self->useDefault != 0) {
        for (i = self->capacity; i < m; i++)
            self->data[i] = self->def;
    }
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}
