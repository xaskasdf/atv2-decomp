/* CameraBehavior.cpp - curated reconstruction of the TU of CameraBehavior
 * (0x1a8e50-0x1a8edf, no asserts; the name is the class's): the base of
 * the camera behaviours (vtable 0x4542e0, its vptr at +0, no BaseObject;
 * see curated/camera_behavior.h).
 * IopRpcClient.cpp ends before it; AnimTexMap.cpp follows at 0x1a8ee0.
 *
 * Checked against the disassembly.
 */
#include "curated/camera_behavior.h"
#include "curated/vtables.h"

#include "curated/vu0.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* the shared vector block (built by __sinit_CameraBehavior, 0x0044dda0; none used here) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498760 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498770 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498780 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498790 (not used) */

/* 0x001a8e50 (20 B) */
CameraBehavior *CameraBehavior_ctor(CameraBehavior *self)
{
    self->vptr = CameraBehavior_vtable;
    return self;
}

/* 0x001a8e70 (76 B) */
CameraBehavior *CameraBehavior_dtor(CameraBehavior *self, short flag)
{
    if (self != NULL) {
        self->vptr = CameraBehavior_vtable;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a8ec0 (8 B) vtable slot 2: nothing */
void CameraBehavior_Update(CameraBehavior *self)
{
    (void)self;
}

/* 0x001a8ed0 (16 B) vtable slot 1 (Leave): the state handed on is cleared
   (a tail call) */
void *CameraBehavior_Leave(CameraBehavior *self, CameraState *state)
{
    (void)self;
    return memset(state, 0, 0x60);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x00422248 */
void *CameraBehavior_vtable[] = {             /* 0x004542e0 */
    (void *)CameraBehavior_typeinfo, 0, 0, (void *)CameraBehavior_Leave, (void *)CameraBehavior_Update,
};
