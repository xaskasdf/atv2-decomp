/* TypeRegistry.cpp - curated reconstruction of TU "TypeRegistry.cpp"
 * (0x16d6f0-0x16d83f, asserts at 0x4203c0): TypeRegistry (game_object.h),
 * the table that gives class names small ids. Tokenizer.cpp ends before
 * it; VideoCard.cpp follows at 0x16d840.
 *
 * Checked against the disassembly.
 */
#define CURATED_TYPE_REGISTRY_CLASS          /* TypeRegistry's ctor / dtor (curated/game_object.h) */
#include "curated/game_object.h"
#include "curated/psx_render.h"                /* Mem_*, memset */

extern "C" int   strncmp(const char *a, const char *b, u32 n);                      /* FUN_0036ffa8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */

static const char kFile[] = "TypeRegistry.cpp";

/* the registry (the static initializer 0x0044d220 builds it and registers its destructor) */
TypeRegistry g_typeRegistryObject;               /* 0x0048a1d8 */
TypeRegistry *g_typeRegistry = &g_typeRegistryObject;  /* 0x00404dd0 */

/* 0x0016d6f0 (104 B) TypeRegistry::~TypeRegistry */
TypeRegistry *TypeRegistry_dtor(TypeRegistry *self, short flag)
{
    if (self != NULL) {
        if (self->names != NULL)
            Mem_Free(self->names, kFile, 21);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016d760 (224 B) the id of name (its index), added at the end when new
   (names are kept to 0x80 characters; the id is the low byte) */
u8 TypeRegistry_GetId(TypeRegistry *self, const char *name)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (strncmp(name, self->names[i], 0x80) == 0)
            return (u8)i;
    }
    self->count++;
    self->names = (char (*)[0x80])Mem_Realloc(self->names, self->count << 7, kFile, 43);
    memset(self->names[i], 0, 0x80);
    strncpy(self->names[i], name, 0x80);
    return (u8)((s8)self->count - 1);
}
