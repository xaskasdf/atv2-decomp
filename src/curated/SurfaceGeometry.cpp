/* SurfaceGeometry.cpp - curated reconstruction of the base class
 * SurfaceGeometry (vtable 0x454b10, 0x1c0860-0x1c0b2f): a drawable chunk
 * of geometry that references one material in g_materialTable.
 *
 * vtable: slot 0 dtor, slot 1 SetMaterial, slot 2 pure virtual, slot 3
 * ReplaceMaterial (PSXSurfaceGeometry overrides it). The only subclass is
 * PSXSurfaceGeometry (curated in animatedMapInitialFrame.cpp), so the
 * functions take the PSX struct.
 *
 * The readable module "SurfaceGeometry.c.gen" also holds 0x1c0820/0x1c0840
 * (SurfaceShaderList, curated in SurfaceShader.cpp) and 0x1c0b30-0x1c0def,
 * an audio helper from the sound emitter code. Every body was checked
 * against the disassembly; Ghidra dropped the id argument of
 * NamedTable_Release in the dtor.
 */
#include "curated/psx_render.h"
#include "curated/vtables.h"

extern char g_texturePath[];                    /* 0x00406ad0, "textures\\" */

/* ======================================================== SurfaceGeometry */

/* 0x001c0860 (32 B) SurfaceGeometry::SurfaceGeometry */
PSXSurfaceGeometry *SurfaceGeometry_ctor(PSXSurfaceGeometry *self)
{
    self->vptr = SurfaceGeometry_vtable;
    self->materialId = -1;
    self->callback = NULL;
    return self;
}

/* 0x001c0880 (128 B) SurfaceGeometry::~SurfaceGeometry (vtable slot 0):
   releases the material and frees the callback record */
PSXSurfaceGeometry *SurfaceGeometry_dtor(PSXSurfaceGeometry *self, short flag)
{
    if (self != NULL) {
        self->vptr = SurfaceGeometry_vtable;
        if (self->materialId >= 0)
            NamedTable_Release(g_materialTable, self->materialId);
        if (self->callback != NULL)
            Mem_Delete(self->callback);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c0900 (48 B) reads the material id from the geometry stream */
int SurfaceGeometry_Load(PSXSurfaceGeometry *self, s64 stream)
{
    Stream_Read(g_fileReader, stream, &self->materialId, 4, 1);
    return 1;
}

/* 0x001c0930 (348 B) vtable slot 1: uses the material <g_texturePath>\<name>
   (extension dropped) and acquires it in g_materialTable with data */
int SurfaceGeometry_SetMaterial(PSXSurfaceGeometry *self, const char *name, u32 data)
{
    char  path[0x110];
    char *p;

    if (g_texturePath[0] != '\0') {
        strcpy(path, g_texturePath);
        if (g_texturePath[strlen(g_texturePath) - 1] != '\\')
            strcat(path, "\\");
        strcat(path, name);
    } else {
        strcpy(path, name);
    }
    p = strrchr(path, '.');                 /* inlined backwards scan */
    if (p != NULL)
        memset(p, 0, strlen(p));
    self->materialId = NamedTable_FindIndex(g_materialTable, path, 1);
    NAMEDTABLE_ACQUIRE(g_materialTable, self->materialId, data);
    return 1;
}

/* 0x001c0a90 (152 B) vtable slot 3: swaps material oldId for newId. The new
   one is acquired with the old entry's data, and the old one released while
   referenced. Returns the material id in use. */
s32 SurfaceGeometry_ReplaceMaterial(PSXSurfaceGeometry *self, s32 oldId, s32 newId)
{
    if (self->materialId == oldId) {
        self->materialId = newId;
        NAMEDTABLE_ACQUIRE(g_materialTable, newId, NamedTable_GetData(g_materialTable, oldId));
        if (g_materialTable->entries[oldId].refCount != 0)
            NamedTable_Release(g_materialTable, oldId);
    }
    return self->materialId;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SurfaceGeometry_typeinfo[2] = { "SurfaceGeometry", 0 };     /* 0x00425480 */
void *SurfaceGeometry_vtable[] = {            /* 0x00454b10 */
    (void *)SurfaceGeometry_typeinfo, 0, (void *)SurfaceGeometry_dtor, (void *)SurfaceGeometry_SetMaterial, 0,
    (void *)SurfaceGeometry_ReplaceMaterial,
};
