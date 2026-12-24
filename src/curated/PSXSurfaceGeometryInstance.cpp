/* PSXSurfaceGeometryInstance.cpp - curated reconstruction of TU
 * "PSXSurfaceGeometryInstance.cpp" (0x1d4bf0-0x1d4e4f, asserts at
 * 0x426310): PSXSurfaceGeometryInstance (vtable 0x455660), one instance of
 * a .pgm file (see curated/instance_master.h), and the ctor and dtor of
 * its base SurfaceGeometryInstance (vtable 0x4556e0 : GameObject, its
 * slot 27 pure). VideoFXManager.cpp ends before it; PSXInstanceMaster.cpp
 * follows at 0x1d4e50. (This file replaces the legacy
 * PSXSurfaceGeometryInstance.cpp stubs, whose entries were
 * RenderableObject.cpp's, curated there.)
 *
 * Checked against the disassembly.
 */
#include "curated/instance_master.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"         /* Mem_*, Stream_Read */

static const char kFile[] = "PSXSurfaceGeometryInstance.cpp";

#define PSXSGI_VTABLE           (PSXSurfaceGeometryInstance_vtable)
#define SGI_VTABLE              (SurfaceGeometryInstance_vtable)

/* 0x001d4bf0 (60 B) */
PSXSurfaceGeometryInstance *PSXSurfaceGeometryInstance_ctor(PSXSurfaceGeometryInstance *self,
                                                            int active)
{
    SurfaceGeometryInstance_ctor(self, active);
    self->base.vptr = PSXSGI_VTABLE;
    self->info = NULL;
    self->wordCount = 0;
    self->words = NULL;
    return self;
}

/* 0x001d4c30 (140 B) vtable slot 0 */
PSXSurfaceGeometryInstance *PSXSurfaceGeometryInstance_dtor(PSXSurfaceGeometryInstance *self,
                                                            short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXSGI_VTABLE;
        if (self->info != NULL)
            Mem_Free(self->info, kFile, 20);
        if (self->words != NULL)
            Mem_FreeUntagged(self->words);
        SurfaceGeometryInstance_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d4cc0 (228 B) vtable slot 27: two blocks read, each after its
   size in bytes: the info, then the words */
void PSXSurfaceGeometryInstance_Load(PSXSurfaceGeometryInstance *self, s64 stream)
{
    s32 size;

    Stream_Read(g_fileReader, stream, &size, 4, 1);
    self->info = (u8 *)Mem_AllocTemp(size, kFile, 32);
    Stream_Read(g_fileReader, stream, self->info, size, 1);
    Stream_Read(g_fileReader, stream, &size, 4, 1);
    self->wordCount = size / 4;
    self->words = (u32 *)Mem_Alloc(self->wordCount * 4, kFile, 37);
    Stream_Read(g_fileReader, stream, self->words, size, 1);
}

/* 0x001d4db0 (52 B) SurfaceGeometryInstance::SurfaceGeometryInstance */
PSXSurfaceGeometryInstance *SurfaceGeometryInstance_ctor(PSXSurfaceGeometryInstance *self,
                                                         int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SGI_VTABLE;
    return self;
}

/* 0x001d4df0 (96 B) SurfaceGeometryInstance::~SurfaceGeometryInstance
   (vtable slot 0) */
PSXSurfaceGeometryInstance *SurfaceGeometryInstance_dtor(PSXSurfaceGeometryInstance *self,
                                                         short flag)
{
    if (self != NULL) {
        self->base.vptr = SGI_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00426360 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00426378 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00426388 */
static const char kSurfaceTypeName[] = "SurfaceGeometryInstance";       /* 0x00426390 */
static const void *SurfaceGeometryInstance_typeinfo_bases[] = { /* 0x004263b0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SurfaceGeometryInstance_typeinfo[2] = { kSurfaceTypeName, SurfaceGeometryInstance_typeinfo_bases }; /* 0x004263c8 */
static const void *PSXSurfaceGeometryInstance_typeinfo_bases[] = { /* 0x004263d0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SurfaceGeometryInstance_typeinfo, 0, 0, 0,
};
static const void *PSXSurfaceGeometryInstance_typeinfo[2] = { "PSXSurfaceGeometryInstance", PSXSurfaceGeometryInstance_typeinfo_bases }; /* 0x004263f0 */
static const char kBaseObjectTypeName[] = "BaseObject";          /* 0x00426418 */
static const void *BaseObject_typeinfo_426428[2] = { kBaseObjectTypeName, 0 };          /* 0x00426428 */
static const void *GameObject_typeinfo_426450_bases[] = {    /* 0x00426440 */
    (void *)BaseObject_typeinfo_426428, 0, 0, 0,
};
static const char kGameObjectTypeName[] = "GameObject";          /* 0x00426430 */
static const void *GameObject_typeinfo_426450[2] = { kGameObjectTypeName, GameObject_typeinfo_426450_bases };          /* 0x00426450 */
static const void *SurfaceGeometryInstance_typeinfo_426478_bases[] = { /* 0x00426460 */
    (void *)BaseObject_typeinfo_426428, 0, (void *)GameObject_typeinfo_426450, 0, 0, 0,
};
static const void *SurfaceGeometryInstance_typeinfo_426478[2] = { "SurfaceGeometryInstance", SurfaceGeometryInstance_typeinfo_426478_bases }; /* 0x00426478 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *PSXSurfaceGeometryInstance_vtable[] = { /* 0x00455660 */
    (void *)PSXSurfaceGeometryInstance_typeinfo, 0, (void *)PSXSurfaceGeometryInstance_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)PSXSurfaceGeometryInstance_Load,
};
void *SurfaceGeometryInstance_vtable[] = {    /* 0x004556e0 */
    (void *)SurfaceGeometryInstance_typeinfo_426478, 0, (void *)SurfaceGeometryInstance_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)GameObject_Tick,
    (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
