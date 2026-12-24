/* Localization.cpp - curated reconstruction of TU "Localization.cpp"
 * (0x1d2580-0x1d279f, asserts at 0x425f20): what is left of it out of
 * line - the dtor of the game's string localization (g_gameConfig +0x2a8,
 * built by inline code elsewhere) and of its hash table, and LoadingIcon
 * (vtable 0x455340, its two virtuals empty; curated/loading_icon.h). ParticleVUPhysics.cpp ends
 * before it; MaterialStringTable.cpp follows at 0x1d27a0.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/loading_icon.h"       /* LoadingIcon */

static const char kFile[] = "Localization.cpp";

/* a hash table of the strings: chains linked through +0xc */
typedef struct LocNode {
    u8          pad0[0xc];
    struct LocNode *next;           /* +0xc */
} LocNode;

typedef struct LocHash {
    LocNode   **buckets;            /* +0x0 */
    s32         bucketCount;        /* +0x4 */
} LocHash;

/* the localization (only what the dtor frees) */
typedef struct Localization {
    char       *text;               /* +0x00 the strings' file */
    char      **strings;            /* +0x04 */
    u8          pad08[0x1c];
    void       *field_24;           /* +0x24 */
    void       *field_28;           /* +0x28 */
    LocHash    *hash;               /* +0x2c */
} Localization;

LocHash *LocHash_dtor(LocHash *self, short flag);

/* 0x001d2580 (180 B) */
Localization *Localization_dtor(Localization *self, short flag)
{
    if (self != NULL) {
        if (self->text != NULL)
            Mem_Free(self->text, kFile, 18);
        if (self->strings != NULL)
            Mem_FreeUntagged(self->strings);
        if (self->field_24 != NULL)
            Mem_Delete(self->field_24);
        if (self->field_28 != NULL)
            Mem_Delete(self->field_28);
        if (self->hash != NULL)
            LocHash_dtor(self->hash, 1);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d2640 (188 B) every chain's nodes deleted, then the buckets */
LocHash *LocHash_dtor(LocHash *self, short flag)
{
    LocNode *n, *next;
    s32 i;

    if (self != NULL) {
        for (i = 0; i < self->bucketCount; i++) {
            for (n = self->buckets[i]; n != NULL; ) {
                next = n;
                n = n->next;
                Mem_Delete(next);
            }
        }
        Mem_FreeUntagged(self->buckets);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d2700 (48 B) */
LoadingIcon *LoadingIcon_ctor(LoadingIcon *self)
{
    self->vptr = LOADINGICON_VTABLE;
    self->frameCount = 0;
    self->animCount = 0;
    self->refresh = 1;
    self->frames = NULL;
    self->anims = NULL;
    self->running = 0;
    return self;
}

/* 0x001d2730 (76 B, not virtual) */
LoadingIcon *LoadingIcon_dtor(LoadingIcon *self, short flag)
{
    if (self != NULL) {
        self->vptr = LOADINGICON_VTABLE;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d2780 (8 B) vtable slot 0 */
void LoadingIcon_Slot0(LoadingIcon *self)
{
}

/* 0x001d2790 (8 B) vtable slot 1 */
void LoadingIcon_Slot1(LoadingIcon *self)
{
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *LoadingIcon_typeinfo[2] = { "LoadingIcon", 0 };         /* 0x00425f48 */
void *LoadingIcon_vtable[] = {                /* 0x00455340 */
    (void *)LoadingIcon_typeinfo, 0, (void *)LoadingIcon_Slot0, (void *)LoadingIcon_Slot1,
};
