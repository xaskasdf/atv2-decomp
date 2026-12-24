/* PSXInstanceMaster.cpp - curated reconstruction of TU
 * "PSXInstanceMaster.cpp" (0x1d4e50-0x1d511f, asserts at 0x426480):
 * PSXInstanceData (vtable 0x4557e0 : InstanceData) and PSXInstanceMaster
 * (vtable 0x455760 : InstanceMaster), filling in the instance loading
 * their bases leave pure (see curated/instance_master.h).
 * PSXSurfaceGeometryInstance.cpp ends before it; the handlebars code
 * follows at 0x1d5120.
 *
 * Checked against the disassembly.
 */
#include "curated/instance_master.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_*, Stream_Read */

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */

static const char kFile[] = "PSXInstanceMaster.cpp";

#define PSXINSTANCEDATA_VTABLE  (PSXInstanceData_vtable)
#define PSXINSTANCEMASTER_VTABLE (PSXInstanceMaster_vtable)

PSXSurfaceGeometryInstance *PSXSurfaceGeometryInstance_ctorDefault(PSXSurfaceGeometryInstance *self);

/* 0x001d4e50 (52 B) */
InstanceData *PSXInstanceData_ctor(InstanceData *self)
{
    InstanceData_ctor(self);
    self->vptr = PSXINSTANCEDATA_VTABLE;
    return self;
}

/* 0x001d4e90 (96 B) vtable slot 0 */
InstanceData *PSXInstanceData_dtor(InstanceData *self, short flag)
{
    if (self != NULL) {
        self->vptr = PSXINSTANCEDATA_VTABLE;
        InstanceData_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d4ef0 (212 B) vtable slot 1: the count, then that many instances
   each loading itself */
void PSXInstanceData_Load(InstanceData *self, s64 stream)
{
    PSXSurfaceGeometryInstance *inst;
    s32 i;

    Stream_Read(g_fileReader, stream, &self->count, 4, 1);
    self->instances = (PSXSurfaceGeometryInstance *)__construct_new_array(
        Mem_Alloc(self->count * sizeof(PSXSurfaceGeometryInstance) + 0x10, kFile, 23),
        (void *)PSXSurfaceGeometryInstance_ctorDefault, (void *)PSXSurfaceGeometryInstance_dtor,
        sizeof(PSXSurfaceGeometryInstance), self->count);
    for (i = 0; i < self->count; i++) {
        inst = &self->instances[i];
        VIRTUAL_CALL(inst, base.vptr, SGI_SLOT_LOAD, void (*)(PSXSurfaceGeometryInstance *, s64))(inst,
                                                                                         stream);
    }
}

/* 0x001d4fd0 (8 B) the instances' array ctor: active (a tail call) */
PSXSurfaceGeometryInstance *PSXSurfaceGeometryInstance_ctorDefault(PSXSurfaceGeometryInstance *self)
{
    return PSXSurfaceGeometryInstance_ctor(self, 1);
}

/* 0x001d4fe0 (52 B) */
InstanceMaster *PSXInstanceMaster_ctor(InstanceMaster *self, int active)
{
    InstanceMaster_ctor(self, active);
    self->base.vptr = PSXINSTANCEMASTER_VTABLE;
    return self;
}

/* 0x001d5020 (96 B) vtable slot 0 */
InstanceMaster *PSXInstanceMaster_dtor(InstanceMaster *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = PSXINSTANCEMASTER_VTABLE;
        InstanceMaster_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d5080 (104 B) vtable slot 27: the instances of the file */
void PSXInstanceMaster_LoadInstances(InstanceMaster *self, s64 file)
{
    InstanceData *d = (InstanceData *)Mem_New(sizeof(InstanceData), kFile, 43);

    self->data = (d != NULL) ? PSXInstanceData_ctor(d) : d;
    VIRTUAL_CALL(self->data, vptr, ID_SLOT_LOAD, void (*)(InstanceData *, s64))(self->data, file);
}

/* 0x001d50f0 (40 B) */
InstanceMaster *PSXInstanceMaster_Load(InstanceMaster *self, const char *name)
{
    InstanceMaster_Load(self, name);
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004264c8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004264e0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004264f0 */
static const void *InstanceMaster_typeinfo_bases[] = {       /* 0x00426510 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *InstanceMaster_typeinfo[2] = { "InstanceMaster", InstanceMaster_typeinfo_bases };      /* 0x00426528 */
static const void *PSXInstanceMaster_typeinfo_bases[] = {    /* 0x00426530 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)InstanceMaster_typeinfo, 0, 0, 0,
};
static const void *PSXInstanceMaster_typeinfo[2] = { "PSXInstanceMaster", PSXInstanceMaster_typeinfo_bases };   /* 0x00426550 */
static const void *InstanceData_typeinfo[2] = { "InstanceData", 0 };        /* 0x00426580 */
static const void *PSXInstanceData_typeinfo_bases[] = {      /* 0x00426588 */
    (void *)InstanceData_typeinfo, 0, 0, 0,
};
static const void *PSXInstanceData_typeinfo[2] = { "PSXInstanceData", PSXInstanceData_typeinfo_bases };     /* 0x00426598 */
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
void *PSXInstanceMaster_vtable[] = {          /* 0x00455760 */
    (void *)PSXInstanceMaster_typeinfo, 0, (void *)PSXInstanceMaster_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)PSXInstanceMaster_LoadInstances,
};
void *PSXInstanceData_vtable[] = {            /* 0x004557e0 */
    (void *)PSXInstanceData_typeinfo, 0, (void *)PSXInstanceData_dtor, (void *)PSXInstanceData_Load,
};
