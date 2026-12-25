/* WaterObject.cpp - curated reconstruction of the TU of WaterObject
 * (0x1ad290-0x1ad45f, no asserts; the name is the class's): WaterObject
 * (vtables 0x454580 at +0x168 and 0x454588 for its GameObject part at
 * +0x8 : PSXRenderableObject, 0x1e0 B), the model of a water pool (see
 * Water.cpp). CameraController.cpp ends before it; a string table of the
 * microprograms follows at 0x1ad460.
 *
 * A pool's model is loaded from a full path (the geometry folder is set
 * aside meanwhile). Its PrepareGeom and Render3D are the base's. Two of
 * PSXRenderableObject's inline virtuals are emitted here too, and the
 * this-8 thunks of the GameObject part.
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/physics_object.h"             /* MODEL_*, SoultreeNode, GameObject */
#include "curated/vtables.h"
#include "curated/psx_render.h"                 /* Mem_Delete, strcpy */

extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *self, int active);  /* FUN_001b10d0 */
struct PSXRenderableObject;
extern void *PSXRenderableObject_dtor(struct PSXRenderableObject *self, short flag); /* 0x001b1140 */
extern void *PSXRenderableObject_Load(void *self, const char *name, s32 a2, s32 a3); /* 0x001b1430 */
struct RenderableObject;
extern int   RenderableObject_UpdateVisibility(struct RenderableObject *self);  /* 0x001b39e0 */
extern int   PSXRenderableObject_Render3D(void *self);                          /* 0x001b2390 */
extern char  g_geometryPath[];                                                  /* 0x004068b0
                                                                                   "geometry\" */

/* the GameObject part's vptr (the second one, at +0x168, is MODEL_VPTR2) */
#define MODEL_VPTR1(m)          (*(void ***)((u8 *)(m) + 0x10))
#define MODEL_DATA(m)           (*(u8 **)((u8 *)(m) + 0x174))
/* a PSXRenderableObject slot (offset from the vptr at +0x168) */
#define MODEL_SLOT2_AFTER_LOAD  0x8c    /* 0x001b3ed0 */

void *WaterObject_dtor(void *self, short flag);
int   WaterObject_PrepareGeom(void *self);
int   WaterObject_Render3D(void *self);

/* 0x001ad290 (64 B) */
void *WaterObject_ctor(void *self, int active)
{
    PSXRenderableObject_ctor((SoultreeNode *)self, active);
    MODEL_VPTR2(self) = (void **)WaterObject_vtable;
    MODEL_VPTR1(self) = WaterObject_vtable_8;
    return self;
}

/* 0x001ad2d0 (108 B) vtable +0x7c */
void *WaterObject_dtor(void *self, short flag)
{
    if (self != NULL) {
        MODEL_VPTR2(self) = (void **)WaterObject_vtable;
        MODEL_VPTR1(self) = WaterObject_vtable_8;
        PSXRenderableObject_dtor((struct PSXRenderableObject *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001ad340 (152 B) vtable +0xa4 (MODEL_SLOT2_LOAD): the model from name,
   a full path (the geometry folder emptied meanwhile); its GameObject part
   (NULL for none) */
GameObject *WaterObject_Load(void *self, const char *name, s32 a2, s32 a3)
{
    char saved[0x110];

    (void)a2;
    (void)a3;
    strcpy(saved, g_geometryPath);
    strcpy(g_geometryPath, "");
    PSXRenderableObject_Load(self, name, 0, 0);
    VIRTUAL_CALL_AT(0x168, MODEL_SLOT2_AFTER_LOAD, void (*)(void *))(self);
    strcpy(g_geometryPath, saved);
    {
        GameObject *g = (GameObject *)self;         /* the upcast: NULL stays NULL */

        if (self != NULL)
            g = MODEL_NODE(self);
        return g;
    }
}

/* 0x001ad3e0 (8 B) vtable +0xb4: the base's (a tail call) */
int WaterObject_PrepareGeom(void *self)
{
    return RenderableObject_UpdateVisibility((struct RenderableObject *)self);
}

/* 0x001ad3f0 (8 B) vtable +0xc4: the base's (a tail call) */
int WaterObject_Render3D(void *self)
{
    return PSXRenderableObject_Render3D(self);
}

/* 0x001ad400 (20 B) PSXRenderableObject vtable +0xc0 (an inline emitted
   here): whether its model data's +0x20 is set (the skinned path of
   PSXRenderableObject's set-up) */
int PSXRenderableObject_virtual_46(void *self)
{
    return *(void **)(MODEL_DATA(self) + 0x20) != NULL ? 1 : 0;
}

/* 0x001ad420 (8 B) PSXRenderableObject vtable +0xb8 (an inline emitted
   here): 0 */
int PSXRenderableObject_virtual_44(void *self)
{
    (void)self;
    return 0;
}

/* 0x001ad430 (8 B) the GameObject part's Render3D (slot 16): this - 8 */
int WaterObject_GO_Render3D(GameObject *go)
{
    return WaterObject_Render3D((u8 *)go - 8);
}

/* 0x001ad440 (8 B) the GameObject part's PrepareGeom (slot 14): this - 8 */
int WaterObject_GO_PrepareGeom(GameObject *go)
{
    return WaterObject_PrepareGeom((u8 *)go - 8);
}

/* 0x001ad450 (8 B) the GameObject part's destructor (slot 0): this - 8 */
void *WaterObject_GO_dtor(GameObject *go, short flag)
{
    return WaterObject_dtor((u8 *)go - 8, flag);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004225d8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004225f0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00422600 */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00422628 */
static const void *SoultreeObject_typeinfo_bases[] = {       /* 0x00422640 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, 0, 0,
};
static const void *SoultreeObject_typeinfo[2] = { "SoultreeObject", SoultreeObject_typeinfo_bases };      /* 0x00422660 */
static const void *RenderableObject_typeinfo_bases[] = {     /* 0x00422690 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, 0, 0,
};
static const void *RenderableObject_typeinfo[2] = { "RenderableObject", RenderableObject_typeinfo_bases };    /* 0x004226b8 */
static const void *PSXRenderableObject_typeinfo_bases[] = {  /* 0x004226e0 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, 0, 0,
};
static const void *PSXRenderableObject_typeinfo[2] = { "PSXRenderableObject", PSXRenderableObject_typeinfo_bases }; /* 0x00422710 */
static const void *WaterObject_typeinfo_bases[] = {          /* 0x00422720 */
    (void *)BaseObject_typeinfo, (void *)8, (void *)GameObject_typeinfo, (void *)8, (void *)SearchableObject_typeinfo, 0, (void *)SoultreeObject_typeinfo, 0, (void *)RenderableObject_typeinfo, 0, (void *)PSXRenderableObject_typeinfo, 0, 0, 0,
};
static const void *WaterObject_typeinfo[2] = { "WaterObject", WaterObject_typeinfo_bases };         /* 0x00422758 */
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
void PSXRenderableObject_CopyTransform(struct PSXRenderableObject *, struct PSXRenderableObject *);
int PSXRenderableObject_IsVisible(struct PSXRenderableObject *);
void * PSXRenderableObject_LoadStream(void *, long long, char const *, int, int);
void PSXRenderableObject_ReadTransform(struct PSXRenderableObject *, long long);
void RenderableObject_ComputeBounds(struct RenderableObject *);
void SoultreeObject_Activate(struct SoultreeNode *);
void SoultreeObject_ActivateThunk(struct GameObject *);
void SoultreeObject_Clone(struct SoultreeNode *, struct SoultreeNode *);
void SoultreeObject_CopyTree(struct SoultreeNode *, struct SoultreeNode *, struct SoultreeNode *);
void SoultreeObject_Create(struct SoultreeNode *, struct SoultreeNode **);
void SoultreeObject_Deactivate(struct SoultreeNode *);
void SoultreeObject_DeactivateThunk(struct GameObject *);
void SoultreeObject_Load(struct SoultreeNode *, long long);
void SoultreeObject_Reset(struct SoultreeNode *);
void SoultreeObject_UpdateBounds(struct SoultreeNode *);
void *WaterObject_vtable[] = {                /* 0x00454580 */
    (void *)WaterObject_typeinfo, 0 };
void *WaterObject_vtable_8[] = {              /* 0x00454588 */
    (void *)WaterObject_typeinfo, (void *)-8, (void *)WaterObject_GO_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)SoultreeObject_DeactivateThunk,
    (void *)GameObject_DeactivateTree, (void *)SoultreeObject_ActivateThunk, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)WaterObject_GO_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)WaterObject_GO_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)WaterObject_dtor, (void *)SoultreeObject_Load,
    (void *)SoultreeObject_Create, (void *)SoultreeObject_UpdateBounds,
    (void *)RenderableObject_ComputeBounds, (void *)SoultreeObject_Reset, (void *)SoultreeObject_Clone,
    (void *)SoultreeObject_CopyTree, (void *)SoultreeObject_Activate, (void *)SoultreeObject_Deactivate,
    (void *)WaterObject_Load, (void *)PSXRenderableObject_LoadStream,
    (void *)PSXRenderableObject_ReadTransform, (void *)PSXRenderableObject_CopyTransform,
    (void *)WaterObject_PrepareGeom, (void *)PSXRenderableObject_virtual_44,
    (void *)PSXRenderableObject_IsVisible, (void *)PSXRenderableObject_virtual_46,
    (void *)WaterObject_Render3D,
};
