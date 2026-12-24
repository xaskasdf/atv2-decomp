/* instance_master.h - the geometry instances of a .pgm file (TUs
 * InstanceMaster.cpp 0x1d3770-, PSXSurfaceGeometryInstance.cpp 0x1d4bf0-,
 * PSXInstanceMaster.cpp 0x1d4e50-), for the curated TUs.
 */
#ifndef CURATED_INSTANCE_MASTER_H
#define CURATED_INSTANCE_MASTER_H

#include "curated/game_object.h"

/* PSXSurfaceGeometryInstance (vtable 0x455660 : SurfaceGeometryInstance
   0x4556e0 : GameObject, 0x40 B; slot 27 Load(stream), pure in the base) */
typedef struct PSXSurfaceGeometryInstance {
    GameObject  base;               /* +0x00 */
    u8         *info;               /* +0x30 the first block read */
    s32         wordCount;          /* +0x34 */
    u32        *words;              /* +0x38 the second block read */
    u8          pad3c[4];
} PSXSurfaceGeometryInstance;

/* InstanceData (vtable 0x455450, 0xc B; slot 1 Load(stream), pure here)
   and PSXInstanceData (vtable 0x4557e0) */
typedef struct InstanceData {
    void      **vptr;               /* +0x0 */
    s32         count;              /* +0x4 */
    PSXSurfaceGeometryInstance *instances; /* +0x8 new PSXSurfaceGeometryInstance[count] */
} InstanceData;

/* InstanceMaster (vtable 0x4553d0 : GameObject, 0x34 B; slot 27
   LoadInstances(file), pure here) and PSXInstanceMaster (vtable 0x455760) */
typedef struct InstanceMaster {
    GameObject  base;               /* +0x00 */
    InstanceData *data;             /* +0x30 */
} InstanceMaster;

#define IM_SLOT_LOAD_INSTANCES  0x74    /* 27 (file) */
#define SGI_SLOT_LOAD           0x74    /* 27 (stream) */
#define ID_SLOT_LOAD            0x0c    /* 1 (stream) */

InstanceData *InstanceData_ctor(InstanceData *self);                            /* 0x001d3770 */
InstanceData *InstanceData_dtor(InstanceData *self, short flag);                /* 0x001d3790 */
InstanceMaster *InstanceMaster_ctor(InstanceMaster *self, int active);          /* 0x001d3800 */
InstanceMaster *InstanceMaster_dtor(InstanceMaster *self, short flag);          /* 0x001d3840 */
InstanceMaster *InstanceMaster_Load(InstanceMaster *self, const char *name);    /* 0x001d38e0 */
InstanceMaster *PSXInstanceMaster_ctor(InstanceMaster *self, int active);       /* 0x001d4fe0 */
InstanceMaster *PSXInstanceMaster_Load(InstanceMaster *self, const char *name); /* 0x001d50f0 */

PSXSurfaceGeometryInstance *PSXSurfaceGeometryInstance_ctor(PSXSurfaceGeometryInstance *self,
                                                            int active);        /* 0x001d4bf0 */
PSXSurfaceGeometryInstance *PSXSurfaceGeometryInstance_dtor(PSXSurfaceGeometryInstance *self,
                                                            short flag);        /* 0x001d4c30 */
PSXSurfaceGeometryInstance *SurfaceGeometryInstance_ctor(PSXSurfaceGeometryInstance *self,
                                                         int active);           /* 0x001d4db0 */
PSXSurfaceGeometryInstance *SurfaceGeometryInstance_dtor(PSXSurfaceGeometryInstance *self,
                                                         short flag);           /* 0x001d4df0 */

#endif /* CURATED_INSTANCE_MASTER_H */
