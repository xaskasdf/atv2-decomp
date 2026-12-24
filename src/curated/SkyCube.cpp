/* SkyCube.cpp - curated reconstruction of TU "SkyCube.cpp"
 * (0x164430-0x16460f, no asserts): SkyCube (vtable 0x452e80 :
 * DrawableCube), the sky box. Each tick it moves its cube to the camera,
 * raised by height. SelectiveGravityModel.cpp ends before it; soultree.cpp
 * follows at 0x164610.
 *
 * The legacy SoultreeObject.cpp listed 0x164470-0x1645b0 as soultree
 * functions; those entries are dropped there. Checked against the
 * disassembly.
 */
#include "curated/vu0.h"
#include "curated/sky_cube.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"                /* g_renderer, Camera, Vec4 */

/* DrawableCube (DrawableCube.c.gen, Cubedraw.c, Cube.c) */

/* Camera (Camera.c.gen) */
extern int  Camera_ResetClip(Camera *cam);                                      /* FUN_0011ab50:
                                                                                   near 1, far
                                                                                   100000 */

#define CAM_POS_X(c)            CAM_F32(c, 0x180)
#define CAM_POS_Y(c)            CAM_F32(c, 0x184)
#define CAM_POS_Z(c)            CAM_F32(c, 0x188)

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x00164430 (52 B) SkyCube::SkyCube */
SkyCube *SkyCube_ctor(SkyCube *self, int active)
{
    DrawableCube_ctor(&self->base, active);
    self->base.base.vptr = SkyCube_vtable;
    return self;
}

/* 0x00164470 (112 B) loads "skies\<name>"; the cube sits height above the
   camera (the game gives 1024). NULL when the file does not load. */
SkyCube *SkyCube_Load(SkyCube *self, const char *name, float height)
{
    char path[0x104];

    snprintf(path, sizeof(path), "%s%s", "skies\\", name);
    if (DrawableCube_Load(&self->base, path)) {
        self->height = height;
        return self;
    }
    return NULL;
}

/* 0x001644e0 (132 B) vtable slot 12: the cube goes to the camera's
   position, raised by height */
void SkyCube_Tick(SkyCube *self, float dt)
{
    Vec4 pos;

    Vec4_Default(&pos);
    pos.x = CAM_POS_X(g_renderer->camera);
    pos.y = CAM_POS_Y(g_renderer->camera) + self->height;
    pos.z = CAM_POS_Z(g_renderer->camera);
    Cube_SetVectors(self->base.cube, &pos, NULL, NULL);
    DrawableCube_Tick(&self->base, dt);
}

/* 0x00164570 (64 B) vtable slot 16 */
void SkyCube_Render3D(SkyCube *self)
{
    if (self->base.placement != NULL)
        Camera_ResetClip(g_renderer->camera);
    DrawableCube_Render3D(&self->base);
}

/* 0x001645b0 (96 B) SkyCube::~SkyCube (vtable slot 0) */
SkyCube *SkyCube_dtor(SkyCube *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = SkyCube_vtable;
        DrawableCube_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x0041fd38 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041fd50 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041fd68 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041fd78 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x0041fda0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x0041fdc0 */
static const void *DrawableCube_typeinfo_bases[] = {         /* 0x0041fde0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *DrawableCube_typeinfo[2] = { "DrawableCube", DrawableCube_typeinfo_bases };        /* 0x0041fe08 */
static const void *SkyCube_typeinfo_bases[] = {              /* 0x0041fe10 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, (void *)DrawableCube_typeinfo, 0, 0, 0,
};
static const void *SkyCube_typeinfo[2] = { "SkyCube", SkyCube_typeinfo_bases };             /* 0x0041fe40 */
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
void *SkyCube_vtable[] = {                    /* 0x00452e80 */
    (void *)SkyCube_typeinfo, 0, (void *)SkyCube_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)SkyCube_Tick, (void *)GameObject_Slot13, (void *)DrawableCube_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)SkyCube_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)DrawableCube_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
