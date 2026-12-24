/* SurfaceShader.cpp - curated reconstruction of TU "SurfaceShader.cpp"
 * (0x1c0390-0x1c085f), the platform-independent base of
 * PSXSurfaceShader.cpp:
 *
 *   SurfaceShaderInstance  vtable 0x454af0 (slot 0 dtor, slot 1 Init; slots
 *                          2 and 3, the render modes, are pure virtual)
 *   SurfaceShaderList      vtable 0x454ad8 (slot 0 dtor)
 *
 * The list owns one instance per distinct shader setup. Each frame,
 * geometry is queued on the instance it draws with, and
 * PSXSurfaceShaderList_RenderAll walks the instances in order. Each
 * instance gets the material pass's prologue (first pass) and epilogue
 * (last pass). An instance may redirect its queue to a later, equal
 * instance (see AddInstance).
 *
 * The functions take the PSX structs: each base class has one subclass in
 * this build. The allocator asserts name the TU ("SurfaceShader.cpp", lines
 * 81 and 150). Bodies were checked against the disassembly; Ghidra dropped
 * the owner argument of Enqueue's recursive call and the third argument of
 * AddInstance.
 *
 * This file replaces a mislabeled stub whose addresses (0x1bdae0-0x1be5d0)
 * belong to SurfaceMaterial.cpp.
 */
#include "curated/psx_render.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern NodePool *NodePool_ctor(NodePool *self, s32 nodeSize, s32 count);       /* FUN_00107ff0 */
extern void *NodePool_Alloc(NodePool *self);                                    /* FUN_001080e0 */
extern void  NodePool_Reset(NodePool *self);                                    /* FUN_00108370 */

/* PSXSurfaceShader.cpp (curated in PSXRenderEpilogue.cpp) */
extern PSXSurfaceShaderInstance *PSXSurfaceShaderInstance_ctor(PSXSurfaceShaderInstance *self,
                                                               s32 renderMode); /* 0x001b9e80 */

static const char kFile[] = "SurfaceShader.cpp";

/* descriptor vtable slot 5: whether two passes can share one instance */
#define DESC_EQUALS(a, b) \
    (VIRTUAL_CALL((a), vptr, 0x1c, int (*)(PSXShaderDescriptor *, PSXShaderDescriptor *))((a), (b)))

/* ================================================== SurfaceShaderInstance */

/* 0x001c0390 (72 B) SurfaceShaderInstance::SurfaceShaderInstance */
PSXSurfaceShaderInstance *SurfaceShaderInstance_ctor(PSXSurfaceShaderInstance *self,
                                                     s32 renderMode)
{
    self->vptr = SurfaceShaderInstance_vtable;
    self->prologue = NULL;
    self->epilogue = NULL;
    self->desc = NULL;
    self->queueHead = NULL;
    self->queueTail = NULL;
    self->queueFrame = 0;
    self->redirect = NULL;
    self->redirectLimit = 0x7fffffff;
    self->renderMode = renderMode;
    self->frameOverride = -1;
    return self;
}

/* 0x001c03e0 (76 B) SurfaceShaderInstance::~SurfaceShaderInstance (vtable slot 0) */
PSXSurfaceShaderInstance *SurfaceShaderInstance_dtor(PSXSurfaceShaderInstance *self, short flag)
{
    if (self != NULL) {
        self->vptr = SurfaceShaderInstance_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c0430 (164 B) queues geom for this frame. A redirected instance
   forwards to its target; *owner keeps the first instance asked. The queue
   restarts on the first node of a new list frame. */
RenderNode *SurfaceShaderInstance_Enqueue(PSXSurfaceShaderInstance *self, PSXSurfaceGeometry *geom,
                                          PSXSurfaceShaderInstance **owner)
{
    RenderNode *node;

    if (self->redirect != NULL) {
        if (*owner == NULL)
            *owner = self;
        return SurfaceShaderInstance_Enqueue(self->redirect, geom, owner);
    }
    node = (RenderNode *)NodePool_Alloc(g_surfaceShaderList->nodePool);
    node->next = NULL;
    node->geom = geom;
    if (self->queueFrame != g_surfaceShaderList->frame)
        {
        self->queueFrame = g_surfaceShaderList->frame;
        self->queueTail = node;
        self->queueHead = node;
    }
    else
        {
        self->queueTail->next = node;
        self->queueTail = node;
    }
    return node;
}

/* ====================================================== SurfaceShaderList */

/* 0x001c04e0 (140 B) SurfaceShaderList::SurfaceShaderList: the first list
   made becomes g_surfaceShaderList */
PSXSurfaceShaderList *SurfaceShaderList_ctor(PSXSurfaceShaderList *self)
{
    void *mem;

    self->vptr = SurfaceShaderList_vtable;
    memset(self->instances, 0, sizeof(self->instances));
    self->count = 0;
    mem = Mem_New(0x38, kFile, 81);
    if (mem != NULL)
        mem = (__typeof__(mem))NodePool_ctor((NodePool *)mem, sizeof(RenderNode), 0x1000);
    self->nodePool = (__typeof__(self->nodePool))mem;
    self->frame = 1;
    if (g_surfaceShaderList == NULL)
        g_surfaceShaderList = self;
    return self;
}

/* 0x001c0570 (224 B) SurfaceShaderList::~SurfaceShaderList (vtable slot 0) */
PSXSurfaceShaderList *SurfaceShaderList_dtor(PSXSurfaceShaderList *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = SurfaceShaderList_vtable;
        if (self->nodePool != NULL)
            BASEOBJECT_RELEASE(self->nodePool);
        if (g_surfaceShaderList == self)
            g_surfaceShaderList = NULL;
        for (i = 0; i < self->count; i++) {
            if (self->instances[i] != NULL)
                if (self->instances[i] != NULL)                 /* delete: its own test */
                    VIRTUAL_CALL(self->instances[i], vptr, 8, void (*)(PSXSurfaceShaderInstance *, short))(
                        self->instances[i], 1);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c0650 (160 B) drops every instance and the queued nodes */
void SurfaceShaderList_Clear(PSXSurfaceShaderList *self)
{
    s32 i;

    if (self->nodePool != NULL)
        NodePool_Reset(self->nodePool);
    for (i = 0; i < self->count; i++) {
        if (self->instances[i] != NULL)
            if (self->instances[i] != NULL)                 /* delete: its own test */
                VIRTUAL_CALL(self->instances[i], vptr, 8, void (*)(PSXSurfaceShaderInstance *, short))(
                    self->instances[i], 1);
        self->instances[i] = NULL;
    }
    self->count = 0;
}

/* 0x001c06f0 (296 B) adds an instance for desc and returns its index (the
   slot's instance is made only if the slot is empty). Every earlier instance
   whose descriptor equals desc is redirected to the new one, unless the
   new index reaches its redirectLimit (the index of the next pass of its
   material). shared is never written here; the material's
   descriptor-replacement code depends on it and so never runs. */
s32 SurfaceShaderList_AddInstance(PSXSurfaceShaderList *self, PSXShaderDescriptor *desc,
                                  PSXShaderDescriptor **shared)
{
    s32 i, index;
    void                     *mem;
    PSXSurfaceShaderInstance *inst;

    index = self->count++;
    if (self->instances[index] == NULL) {
        mem = Mem_New(sizeof(PSXSurfaceShaderInstance), kFile, 150);
        if (mem != NULL)
            mem = (__typeof__(mem))PSXSurfaceShaderInstance_ctor((PSXSurfaceShaderInstance *)mem, desc->renderMode);
        self->instances[index] = (__typeof__(self->instances[index]))mem;
    }
    self->instances[index]->desc = desc;
    for (i = 0; i < self->count - 1; i++) {
        inst = self->instances[i];
        if (inst != NULL && inst->desc != NULL && DESC_EQUALS(desc, inst->desc)) {
            if (index < self->instances[i]->redirectLimit)
                self->instances[i]->redirect = self->instances[index];
        }
    }
    return index;
}

/* 0x001c0820 (20 B) */
void SurfaceShaderList_SetPrologue(PSXSurfaceShaderList *self, PSXRenderPrologue *prologue,
                                   s32 index)
{
    self->instances[index]->prologue = prologue;
}

/* 0x001c0840 (20 B) */
void SurfaceShaderList_SetEpilogue(PSXSurfaceShaderList *self, PSXRenderEpilogue *epilogue,
                                   s32 index)
{
    self->instances[index]->epilogue = epilogue;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SurfaceShaderList_typeinfo[2] = { "SurfaceShaderList", 0 };   /* 0x00425438 */
static const void *SurfaceShaderInstance_typeinfo[2] = { "SurfaceShaderInstance", 0 }; /* 0x00425458 */
void SurfaceShaderInstance_Init(struct PSXSurfaceShaderInstance *, struct PSXShaderDescriptor *);
void *SurfaceShaderList_vtable[] = {          /* 0x00454ad8 */
    (void *)SurfaceShaderList_typeinfo, 0, (void *)SurfaceShaderList_dtor,
};
void *SurfaceShaderInstance_vtable[] = {      /* 0x00454af0 */
    (void *)SurfaceShaderInstance_typeinfo, 0, (void *)SurfaceShaderInstance_dtor,
    (void *)SurfaceShaderInstance_Init,
};
