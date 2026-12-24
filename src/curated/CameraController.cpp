/* CameraController.cpp - curated reconstruction of TU "CameraController.cpp"
 * (0x1ace10-0x1ad28f, asserts at 0x422510): CameraController (vtable
 * 0x454500 : GameObject, 0x40 B; see curated/camera_behavior.h), which
 * runs one camera behaviour at a time on its camera. Mesh.cpp ends before
 * it; the HUD marker model follows at 0x1ad290.
 *
 * Each tick the running behaviour gets the camera's view (position,
 * direction, up, roll, field of view) and changes what it will; the
 * camera then looks at the look-at it gave, or takes the direction it
 * gave. Switching behaviour hands the camera's state from the one left
 * to the one entered.
 *
 * Checked against the disassembly.
 */
#include "curated/camera_behavior.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/search_node.h"                /* SearchPlacement */
#include "curated/vu0.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* the shared vector block (built by __sinit, 0x0044df20; none used here) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498980 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498990 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004989a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004989b0 (not used) */
/* an unused static object the same __sinit builds (its type unknown: 0, 0, 0, 64 then 0, -1, 0, 1; the TU is a guess among Mesh, CameraController, WaterObject by link order) */
struct Unused4989c0 {
    s32 a, b, c, n;
    float x, y, z, w;
    Unused4989c0() : a(0), b(0), c(0), n(64), x(0.0f), y(-1.0f), z(0.0f), w(1.0f) { }
};
static Unused4989c0 s_unused4989c0;                          /* 0x004989c0 (not used) */

extern void  Camera_GetView(Camera *cam, Vec4 *pos, Vec4 *dir, Vec4 *up, float *roll,
                            float *fov);                                        /* 0x0011ae30: each
                                                                                   pointer may be
                                                                                   NULL */
extern void  Camera_SetView(Camera *cam, const Vec4 *pos, const Vec4 *dir, const Vec4 *up,
                            const float *roll, const float *fov);               /* 0x0011ad90: the
                                                                                   same; dir and up
                                                                                   normalized */
extern void  Camera_Unplace(Camera *cam);                                       /* 0x0011a7c0: its
                                                                                   search placement
                                                                                   dropped */
extern void  Camera_Place(Camera *cam, void *space, s32 mode);                  /* 0x0011a730: a new
                                                                                   one at its
                                                                                   position */

static const char kFile[] = "CameraController.cpp";

#define CAMERA_POS(cam)         (*(Vec4 *)((u8 *)(cam) + 0x180))
#define CAMERA_PLACEMENT(cam)   (*(SearchPlacement **)((u8 *)(cam) + 0x34))
/* Camera slots (a GameObject: its vptr at +0x08) */
#define CAMERA_SLOT_LOOK_AT     0x80    /* 30 (const Vec4 *target) */
#define CAMERA_CALL(cam, slot, T) VIRTUAL_CALL_AT(8, (slot), T)
#define BEH_CALL(b, slot, T)    VIRTUAL_CALL((b), vptr, (slot), T)

/* 0x001ace10 (68 B) */
CameraController *CameraController_ctor(CameraController *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = CameraController_vtable;
    self->behaviorCount = 0;
    self->current = 0;
    self->behaviors = NULL;
    self->camera = NULL;
    return self;
}

/* 0x001ace60 (124 B) vtable slot 0: the list freed (not the behaviours) */
CameraController *CameraController_dtor(CameraController *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = CameraController_vtable;
        if (self->behaviors != NULL)
            Mem_Free(self->behaviors, kFile, 26);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001acee0 (108 B) the camera driven; without one the controller is
   released (NULL) */
CameraController *CameraController_Init(CameraController *self, Camera *camera)
{
    if (GameObject_Self(&self->base) == NULL)
        return NULL;
    if (camera != NULL) {
        self->camera = camera;
    } else {
        VIRTUAL_CALL(&(self)->base, vptr, 0x10, s32 (*)(GameObject *))(&self->base);    /* Release */
        return NULL;
    }
    return self;
}

/* 0x001acf50 (292 B) vtable slot 12: the running behaviour's view onto the
   camera, which then ticks */
void CameraController_Tick(CameraController *self, float dt)
{
    Vec4 pos, up, dir, look;

    VU0_SET_DEFAULT(&pos);
    VU0_SET_DEFAULT(&up);
    VU0_SET_DEFAULT(&dir);
    VU0_SET_DEFAULT(&look);
    float fov, roll;
    s32 lookSet = 1;

    Camera_GetView(self->camera, &pos, &dir, &up, &roll, &fov);
    CameraBehavior *b = self->behaviors[self->current];

    BEH_CALL(b, CAM_SLOT_GET_VIEW,
             void (*)(CameraBehavior *, float, s32 *, Vec4 *, Vec4 *, float *, Vec4 *, Vec4 *,
                      float *))(b, dt, &lookSet, &pos, &look, &fov, &dir, &up, &roll);
    if (lookSet != 0) {
        Camera_SetView(self->camera, &pos, NULL, &up, &roll, &fov);
        CAMERA_CALL(self->camera, CAMERA_SLOT_LOOK_AT, void (*)(Camera *, const Vec4 *))(
            self->camera, &look);
    } else {
        Camera_SetView(self->camera, &pos, &dir, &up, &roll, &fov);
    }
    CAMERA_CALL(self->camera, GO_SLOT_TICK, int (*)(Camera *, float))(self->camera, dt);
    GameObject_Tick(&self->base, dt);
}

/* 0x001ad080 (132 B) b added to the list; 0 when out of memory */
int CameraController_AddBehavior(CameraController *self, CameraBehavior *b)
{
    self->behaviors = (CameraBehavior **)Mem_Realloc(self->behaviors,
                                                     (self->behaviorCount + 1) * 4, kFile, 80);
    if (self->behaviors == NULL)
        return 0;
    self->behaviors[self->behaviorCount] = b;
    self->behaviorCount++;
    return 1;
}

/* 0x001ad110 (376 B) b (one of the list) made the running behaviour: the
   one running leaves with the camera's state, b enters with it (and arg).
   With space, pos and placePos the camera is also moved to pos and placed
   anew in space, its placement at placePos. 0 when b is not in the list. */
int CameraController_SetBehavior(CameraController *self, CameraBehavior *b, s32 arg,
                                 void *space, const Vec4 *pos, const Vec4 *placePos)
{
    CameraState state;
    CameraBehavior *cur;
    s32 i;

    for (i = 0; i < self->behaviorCount; i++) {
        if (b != self->behaviors[i])
            continue;
        VU0_SET_DEFAULT(&state.pos);
        VU0_SET_DEFAULT(&state.dir);
        VU0_SET_DEFAULT(&state.up);
        memset(&state, 0, sizeof(state));                   /* (after vf0) */
        if (self->current >= 0) {
            cur = self->behaviors[self->current];
            BEH_CALL(cur, CAM_SLOT_LEAVE, void (*)(CameraBehavior *, CameraState *))(cur, &state);
        }
        Camera_GetView(self->camera, &state.pos, &state.dir, &state.up, &state.roll, &state.fov);
        self->current = i;
        cur = self->behaviors[self->current];
        BEH_CALL(cur, CAM_SLOT_ENTER, void (*)(CameraBehavior *, const CameraState *, s32))(
            cur, &state, arg);
        if (space != NULL && pos != NULL && placePos != NULL) {
            Camera_Unplace(self->camera);
            CAMERA_POS(self->camera) = *pos;
            Camera_Place(self->camera, space, 2);
            CAMERA_PLACEMENT(self->camera)->pos = *placePos;
        }
        return 1;
    }
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422558 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00422570 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00422580 */
static const void *CameraController_typeinfo_bases[] = {     /* 0x00422590 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *CameraController_typeinfo[2] = { "CameraController", CameraController_typeinfo_bases };    /* 0x004225a8 */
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
void *CameraController_vtable[] = {           /* 0x00454500 */
    (void *)CameraController_typeinfo, 0, (void *)CameraController_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)CameraController_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
