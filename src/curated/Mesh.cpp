/* Mesh.cpp - curated reconstruction of TU "Mesh.cpp" (0x1acb00-0x1ace0f,
 * asserts at 0x422498): Mesh (vtable 0x454460 : GameObject, 0x48 B; see
 * curated/mesh.h), a GameObject with a surface geometry for its material
 * and a list of parts. SimpleTVCamera.cpp ends before it;
 * CameraController.cpp follows at 0x1ace10.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/mesh.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern u32   g_dat_00408360;                                                    /* the data the tables'
                                                                                   entries take */

static const char kFile[] = "Mesh.cpp";

/* PSXSurfaceGeometry vtable offsets (its vptr at +0x08) */
#define GEOM_SLOT_DTOR          0x08
#define GEOM_SLOT_SET_MATERIAL  0x0c

#define GEOM_CALL(g, slot, T)   VIRTUAL_CALL((g), vptr, (slot), T)

/* 0x001acb00 (140 B) */
Mesh *Mesh_ctor(Mesh *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = Mesh_vtable;
    self->partCount = 0;
    self->partVerts = NULL;
    self->vertexFormat = 0;
    self->colorMode = 1;
    self->color = 0x007f7f7f;
    self->geom = NULL;
    BIT_OF(self->flags, 0, 0) = 1;
    BIT_OF(self->flags, 0, 1) = 0;
    return self;
}

/* 0x001acb90 (156 B) vtable slot 0: the parts list (freed untagged) and
   the geometry go */
Mesh *Mesh_dtor(Mesh *self, short flag)
{
    PSXSurfaceGeometry *g;

    if (self != NULL) {
        self->base.vptr = Mesh_vtable;
        if (self->partVerts != NULL)
            Mem_FreeUntagged(self->partVerts);
        g = self->geom;
        if (g != NULL && g != NULL)                             /* (delete's own check) */
            GEOM_CALL(g, GEOM_SLOT_DTOR, PSXSurfaceGeometry *(*)(PSXSurfaceGeometry *, short))(g, 1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001acc30 (424 B) the parts copied, the colour mode (1 unless
   noColorMode), a new geometry with the material */
Mesh *Mesh_Setup(Mesh *self, const char *material, u8 vertexFormat, s32 partCount,
                 const s32 *partVerts, s32 noColorMode)
{
    PSXSurfaceGeometry *g;
    s32 i;

    self->vertexFormat = vertexFormat;
    self->partCount = partCount;
    self->partVerts = (s32 *)Mem_Alloc(partCount * 4, kFile, 38);
    self->colorMode = (!(noColorMode != 0)) ? 1 : 0;
    for (i = 0; i < partCount; i++)
        self->partVerts[i] = partVerts[i];
    g = (PSXSurfaceGeometry *)Mem_New(0x2c, kFile, 46);
    if (g != NULL)
        g = (__typeof__(g))PSXSurfaceGeometry_ctor(g);
    self->geom = (__typeof__(self->geom))g;
    GEOM_CALL(self->geom, GEOM_SLOT_SET_MATERIAL, int (*)(PSXSurfaceGeometry *, const char *, u32))(
        self->geom, material, g_dat_00408360);              /* (geom not checked) */
    return self;
}

/* 0x001acde0 (40 B) a constant colour (mode 2) */
void Mesh_SetColor(Mesh *self, u32 color)
{
    self->colorMode = 2;
    self->color = color;
    BIT_OF(self->flags, 0, 0) = 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004224c0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004224d8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004224e8 */
static const void *Mesh_typeinfo_bases[] = {                 /* 0x004224f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Mesh_typeinfo[2] = { "Mesh", Mesh_typeinfo_bases };                /* 0x00422508 */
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
void *Mesh_vtable[] = {                       /* 0x00454460 */
    (void *)Mesh_typeinfo, 0, (void *)Mesh_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
