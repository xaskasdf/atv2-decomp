/* InstanceMaster.cpp - curated reconstruction of the TU at
 * 0x1d3770-0x1d3a3f (no asserts; the name is the class's):
 * InstanceMaster (vtable 0x4553d0 : GameObject, its slot 27 pure),
 * which reads a geometry\<name>.pgm file of instances, and InstanceData
 * (vtable 0x455450), the instances it keeps (see curated/instance_master.h).
 * StripLibraries.cpp ends before it; VideoFXManager.cpp follows at
 * 0x1d3a40.
 *
 * Checked against the disassembly.
 */
#include "curated/instance_master.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_*, File_*, Stream_Read */
#include "curated/data_access.h"

extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern char  g_geometryPath[];                  /* 0x004068b0 "geometry\" */

#define INSTANCEDATA_VTABLE     (InstanceData_vtable)
#define INSTANCEMASTER_VTABLE   (InstanceMaster_vtable)

/* the last '.' of path, NULL with none (inlined) */
static inline char *Path_FindExtension(char *path)
{
    return strrchr(path, '.');
}

/* 0x001d3770 (28 B) */
InstanceData *InstanceData_ctor(InstanceData *self)
{
    self->vptr = INSTANCEDATA_VTABLE;
    self->count = 0;
    self->instances = NULL;
    return self;
}

/* 0x001d3790 (108 B) vtable slot 0 */
InstanceData *InstanceData_dtor(InstanceData *self, short flag)
{
    if (self != NULL) {
        self->vptr = INSTANCEDATA_VTABLE;
        if (self->instances != NULL)
            __destroy_new_array(self->instances, (void *)PSXSurfaceGeometryInstance_dtor);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d3800 (52 B) */
InstanceMaster *InstanceMaster_ctor(InstanceMaster *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = INSTANCEMASTER_VTABLE;
    self->data = NULL;
    return self;
}

/* 0x001d3840 (156 B) vtable slot 0: the instances destroyed, then their
   data deleted */
InstanceMaster *InstanceMaster_dtor(InstanceMaster *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = INSTANCEMASTER_VTABLE;
        if (self->data != NULL) {
            __destroy_new_array(self->data->instances, (void *)PSXSurfaceGeometryInstance_dtor);
            if (self->data != NULL)
                VIRTUAL_CALL(self->data, vptr, 8, void (*)(InstanceData *, int))(self->data, 1);
        }
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d38e0 (344 B) geometry\<name>.pgm read by vtable slot 27 after its
   two header words; NULL when it does not open (its handle tested
   against 0, as the original) */
InstanceMaster *InstanceMaster_Load(InstanceMaster *self, const char *name)
{
    char path[260];
    s32 header[2];
    char *ext;
    s64 file;

    snprintf(path, 0x104, "%s%s", g_geometryPath, name);
    ext = Path_FindExtension(path);
    if (ext != NULL)
        strcpy(ext, ".pgm");
    else
        strcat(path, ".pgm");
    file = File_Open(g_fileReader, path, "rb");
    if (file == 0)
        return NULL;
    Stream_Read(g_fileReader, file, &header[0], 4, 1);
    Stream_Read(g_fileReader, file, &header[1], 4, 1);
    VIRTUAL_CALL(self, base.vptr, IM_SLOT_LOAD_INSTANCES, void (*)(InstanceMaster *, s64))(
        self, file);
    File_Close(g_fileReader, file);
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00426120 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00426138 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00426148 */
static const void *InstanceMaster_typeinfo_bases[] = {       /* 0x00426150 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *InstanceMaster_typeinfo[2] = { "InstanceMaster", InstanceMaster_typeinfo_bases };      /* 0x00426168 */
static const void *InstanceData_typeinfo[2] = { "InstanceData", 0 };        /* 0x00426180 */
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
void *InstanceMaster_vtable[] = {             /* 0x004553d0 */
    (void *)InstanceMaster_typeinfo, 0, (void *)InstanceMaster_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *InstanceData_vtable[] = {               /* 0x00455450 */
    (void *)InstanceData_typeinfo, 0, (void *)InstanceData_dtor,
};
