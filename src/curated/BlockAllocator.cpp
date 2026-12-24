/* BlockAllocator.cpp - curated reconstruction of TU "BlockAllocator.cpp"
 * (0x107ff0-0x1083bf, asserts at 0x41db40): the fixed-size node pool
 * (BlockAllocator; NodePool in curated/psx_render.h) the quadtrees, the
 * search placements and the render lists take their nodes from. A chunk's
 * first node-sized slot links it to the next; Reset keeps the chunks as
 * spares, FreeAll gives them back. BitString.cpp ends before it; the box
 * tree's collision math follows at 0x1083c0.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"         /* NodePool, Mem_*, BaseObject */
#include "curated/vtables.h"

static const char kFile[] = "BlockAllocator.cpp";

#define BLOCKALLOCATOR_VTABLE   (BlockAllocator_vtable)

/* 0x00107ff0 (128 B) nodes of nodeSize in chunks of chunkSize (no chunk
   yet: the first Alloc makes one) */
NodePool *NodePool_ctor(NodePool *self, s32 nodeSize, s32 chunkSize)
{
    BaseObject_ctor(self);
    self->vptr = BLOCKALLOCATOR_VTABLE;
    self->perChunk = (chunkSize - nodeSize) / nodeSize;
    self->first = NULL;
    self->last = NULL;
    self->used = self->perChunk;
    self->nodeSize = nodeSize;
    self->chunkSize = chunkSize;
    self->freeList = NULL;
    self->allocated = 0;
    self->spare = NULL;
    return self;
}

/* 0x00108070 (104 B) vtable slot 0 */
NodePool *NodePool_dtor(NodePool *self, short flag)
{
    if (self != NULL) {
        self->vptr = BLOCKALLOCATOR_VTABLE;
        NodePool_FreeAll(self);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001080e0 (268 B) a node: carved from the last chunk, else a freed
   one, else from a spare chunk, else from a new chunk; NULL when out of
   memory */
void *NodePool_Alloc(NodePool *self)
{
    void *p;
    s32 i = self->used;

    if (i < self->perChunk) {
        p = (u8 *)self->last + self->nodeSize + i * self->nodeSize;
        self->used = i + 1;
    } else if (self->freeList != NULL) {
        p = self->freeList;
        self->freeList = *(void **)p;
    } else if (self->spare != NULL) {
        if (self->first == NULL) {
            self->first = self->last = self->spare;
        } else {
            *(void **)self->last = self->spare;
            self->last = self->spare;
        }
        self->spare = *(void **)self->spare;
        *(void **)self->last = NULL;
        p = (u8 *)self->last + self->nodeSize;
        self->used = 1;
    } else if (!NodePool_AddChunk(self)) {
        p = NULL;
    } else {
        p = (u8 *)self->last + self->nodeSize;
        self->used = 1;
    }
    if (p != NULL)
        self->inUse += self->nodeSize;
    return p;
}

/* 0x001081f0 (52 B) node back on the free list (nodes too small for the
   link are not reused) */
void NodePool_Free(NodePool *self, void *node)
{
    if (!((u32)self->nodeSize <= 4)) {
        *(void **)node = self->freeList;
        self->freeList = node;
        self->inUse -= self->nodeSize;
    }
}

/* 0x00108230 (132 B) a new chunk at the end; 0 when out of memory */
int NodePool_AddChunk(NodePool *self)
{
    void *c = Mem_AllocTemp(self->chunkSize, kFile, 0x87);

    if (c == NULL)
        return 0;
    if (self->first == NULL) {
        self->last = c;
        self->first = c;
    } else {
        *(void **)self->last = c;
        self->last = c;
    }
    *(void **)self->last = NULL;
    self->allocated += self->chunkSize;
    return 1;
}

/* 0x001082c0 (164 B) every chunk freed, the spares too */
void NodePool_FreeAll(NodePool *self)
{
    void *c, *p;

    c = self->first;
    while (c != NULL) {
        p = c;
        c = *(void **)c;
        Mem_Free(p, kFile, 0xa1);
    }
    c = self->spare;
    while (c != NULL) {
        p = c;
        c = *(void **)c;
        Mem_Free(p, kFile, 0xac);
    }
    self->first = NULL;
    self->last = NULL;
    self->used = self->perChunk;
    self->freeList = NULL;
    self->allocated = 0;
    self->inUse = 0;
    self->spare = NULL;
}

/* 0x00108370 (76 B) every node dropped: the chunks in use become spares
   (ahead of the old ones) */
void NodePool_Reset(NodePool *self)
{
    if (self->first != NULL) {
        if (self->spare != NULL && self->last != NULL)
            *(void **)self->last = self->spare;
        self->spare = self->first;
    }
    self->first = NULL;
    self->last = NULL;
    self->inUse = 0;
    self->used = self->perChunk;
    self->freeList = NULL;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041db78 */
static const void *BlockAllocator_typeinfo_bases[] = {       /* 0x0041db80 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *BlockAllocator_typeinfo[2] = { "BlockAllocator", BlockAllocator_typeinfo_bases };      /* 0x0041db90 */
s64 BaseObject_RefCount(struct BaseObject *);
void *BlockAllocator_vtable[] = {             /* 0x00451c80 */
    (void *)BlockAllocator_typeinfo, 0, (void *)NodePool_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount,
};
