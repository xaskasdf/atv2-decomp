/* SearchList.cpp - curated reconstruction of TU "SearchList.cpp"
 * (0x1abae0-0x1ac0cf, asserts at 0x4223b8): SearchList (vtable 0x4543e0 :
 * SearchMethod, 0x50 B; see curated/quadtree.h), a search that finds
 * every object it holds, wherever it is. fastmath.cpp ends before it;
 * SimpleTVCamera.cpp follows at 0x1ac0d0.
 *
 * A key is the address of the slot the object goes in: the last removed
 * slot when there is one, else the next one of the last block (a new
 * block when it is full). Insert takes the slot it was given; NextObject
 * walks the blocks, skipping freed slots (bit 1).
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/quadtree.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"                 /* Mem_*, Vec4 */

static const char kFile[] = "SearchList.cpp";

#define SL_FREE         2                       /* a freed slot's tag */

void **SearchList_Slot(SearchList *self, void **key);

/* 0x001abae0 (88 B) blocks of blockSize objects; the first insert makes
   the first one */
SearchList *SearchList_ctor(SearchList *self, s32 blockSize)
{
    SearchMethod_ctor(&self->base);
    self->base.vptr = SearchList_vtable;
    self->blockSize = blockSize;
    self->blocks = NULL;
    self->blockCount = 0;
    self->freeSlot = NULL;
    self->lastUsed = self->blockSize;
    return self;
}

/* 0x001abb40 (216 B) vtable slot 0 */
SearchList *SearchList_dtor(SearchList *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = SearchList_vtable;
        if (self->blocks != NULL) {
            for (i = 0; i < self->blockCount; i++) {
                if (self->blocks[i] != NULL)
                    Mem_Free(self->blocks[i], kFile, 30);
            }
            Mem_Free(self->blocks, kFile, 32);
        }
        SearchMethod_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001abc20 (8 B) vtable slot 4: the key for a point (a tail call) */
void **SearchList_KeyForPoint(SearchList *self, const Vec4 *p, void **key)
{
    (void)p;
    return SearchList_Slot(self, key);
}

/* 0x001abc30 (8 B) vtable slot 5: the same for x, y, z (a tail call) */
void **SearchList_KeyForXYZ(SearchList *self, void **key, float x, float y, float z)
{
    (void)x;
    (void)y;
    (void)z;
    return SearchList_Slot(self, key);
}

/* 0x001abc40 (8 B) vtable slot 6: the same for a box (a tail call) */
void **SearchList_KeyForBox(SearchList *self, const Vec4 *center, const Vec4 *half, void **key)
{
    (void)center;
    (void)half;
    return SearchList_Slot(self, key);
}

/* 0x001abc50 (208 B) key itself when given, else the last removed slot,
   else the last block's next slot (a block added when it is full) */
void **SearchList_Slot(SearchList *self, void **key)
{
    if (key != NULL)
        return key;
    if (self->freeSlot != NULL)
        return self->freeSlot;
    if (self->lastUsed == self->blockSize) {
        self->blocks = (void ***)Mem_Realloc(self->blocks, (self->blockCount + 1) * 4, kFile, 86);
        self->blocks[self->blockCount] = (void **)Mem_AllocTemp(self->blockSize * 4, kFile, 89);
        self->blockCount++;
        self->lastUsed = 0;
    }
    return &self->blocks[self->blockCount - 1][self->lastUsed];
}

/* 0x001abd20 (60 B) vtable slot 7: obj into its slot, which leaves the
   free list or takes the last block's next place */
void SearchList_Insert(SearchList *self, void *obj, void **key, const Vec4 *center,
                       const Vec4 *half)
{
    (void)center;
    (void)half;
    if (self->freeSlot != NULL && key == self->freeSlot)
        self->freeSlot = (void **)((u32)*self->freeSlot & ~3);
    else
        self->lastUsed++;
    *key = obj;
}

/* 0x001abd60 (20 B) vtable slot 9: the slot freed */
void SearchList_Remove(SearchList *self, void *obj, void **key)
{
    (void)obj;
    *key = (void *)((u32)self->freeSlot | SL_FREE);
    self->freeSlot = key;
}

/* 0x001abd80 (40 B) vtable slot 10: a search over everything held */
int SearchList_BeginArea(SearchList *self, const Vec4 *center, const Vec4 *half, Vec4 *outMin,
                         Vec4 *outMax)
{
    (void)center;
    (void)half;
    (void)outMin;
    (void)outMax;
    self->curBlock = 0;
    self->curIndex = 0;
    BIT_OF(self->base.flags, 0, 0) = 1;                     /* a search held */
    return 1;
}

/* 0x001abdb0 (40 B) vtable slot 11: the same (nothing collected; count
   untouched) */
int SearchList_Query(SearchList *self, const Vec4 *center, const Vec4 *half, s32 *count,
                     void ***resultsOut, void **buffer)
{
    (void)center;
    (void)half;
    (void)count;
    (void)resultsOut;
    (void)buffer;
    self->curBlock = 0;
    self->curIndex = 0;
    BIT_OF(self->base.flags, 0, 0) = 1;
    return 1;
}

/* 0x001abde0 (328 B) vtable slot 12: the next object held, NULL at the
   end */
void *SearchList_NextObject(SearchList *self)
{
    void **block;

    if (self->blocks != NULL) {
        block = self->blocks[self->curBlock];
        while (self->curBlock < self->blockCount - 1) {
            while (self->curIndex < self->blockSize && ((u32)block[self->curIndex] & SL_FREE))
                self->curIndex++;
            if (self->curIndex < self->blockSize)
                return block[self->curIndex++];
            self->curBlock++;
            block = self->blocks[self->curBlock];
            self->curIndex = 0;
        }
        if (self->curBlock < self->blockCount) {
            while (self->curIndex < self->lastUsed && ((u32)block[self->curIndex] & SL_FREE))
                self->curIndex++;
            if (self->curIndex < self->lastUsed)
                return block[self->curIndex++];
            self->curBlock++;
        }
    }
    return NULL;
}

/* 0x001abf30 (36 B) vtable slot 13: NextObject starts over */
void SearchList_Restart(SearchList *self)
{
    self->curBlock = 0;
    self->curIndex = 0;
    BIT_OF(self->base.flags, 0, 0) = 1;
}

/* 0x001abf60 (36 B) vtable slot 14: the search dropped */
void SearchList_EndSearch(SearchList *self)
{
    self->curBlock = 0;
    self->curIndex = 0;
    BIT_OF(self->base.flags, 0, 0) = 0;
}

/* 0x001abf90 (152 B) vtable slot 15: every block's objects collected (the
   last one's taken slots) */
void SearchList_Cull(SearchList *self)
{
    s32 i;

    if (self->blocks != NULL) {
        for (i = 0; i < self->blockCount - 1; i++)
            SearchMethod_Collect(&self->base, self->blocks[i], &self->blockSize);
        SearchMethod_Collect(&self->base, self->blocks[i], &self->lastUsed);
    }
}

/* 0x001ac030 (152 B) vtable slot 16: every block's objects drawn */
void SearchList_Draw(SearchList *self)
{
    s32 i;

    if (self->blocks != NULL) {
        for (i = 0; i < self->blockCount - 1; i++)
            SearchMethod_Render(&self->base, self->blocks[i], self->blockSize);
        SearchMethod_Render(&self->base, self->blocks[i], self->lastUsed);
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004223e8 */
static const void *SearchMethod_typeinfo_bases[] = {         /* 0x00422400 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *SearchMethod_typeinfo[2] = { "SearchMethod", SearchMethod_typeinfo_bases };        /* 0x00422410 */
static const void *SearchList_typeinfo_bases[] = {           /* 0x00422420 */
    (void *)BaseObject_typeinfo, 0, (void *)SearchMethod_typeinfo, 0, 0, 0,
};
static const void *SearchList_typeinfo[2] = { "SearchList", SearchList_typeinfo_bases };          /* 0x00422438 */
s64 BaseObject_RefCount(struct BaseObject *);
void SearchMethod_virtual_8(struct SearchMethod *);
void *SearchList_vtable[] = {                 /* 0x004543e0 */
    (void *)SearchList_typeinfo, 0, (void *)SearchList_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)SearchList_KeyForPoint,
    (void *)SearchList_KeyForXYZ, (void *)SearchList_KeyForBox, (void *)SearchList_Insert,
    (void *)SearchMethod_virtual_8, (void *)SearchList_Remove, (void *)SearchList_BeginArea,
    (void *)SearchList_Query, (void *)SearchList_NextObject, (void *)SearchList_Restart,
    (void *)SearchList_EndSearch, (void *)SearchList_Cull, (void *)SearchList_Draw,
};
