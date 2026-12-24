/* Gates.cpp - curated reconstruction of TU "Gates.cpp" (0x1a9400-0x1a988f,
 * asserts at 0x4222e0): GateClass (vtable 0x454330 : GameObject, 0x90 B;
 * see curated/track.h), the gates of a track. AnimTexMap.cpp ends before
 * it; the 2D quad library follows at 0x1a9890.
 *
 * A gate is a line across x/z with a height. Crossed tells whether a
 * move from prev to pos went through it (the right way, unless any way
 * will do).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/track.h"
#include "curated/vtables.h"
#include "curated/v4.h"

extern int   Segment_Intersect2D(float ax, float az, float adx, float adz, float bx, float bz,
                                 float bdx, float bdz, float *sa, float *sb);   /* 0x0012b6d0 */

static const char kFile[] = "Gates.cpp";

/* 0x001a9400 (160 B) */
GateClass *GateClass_ctor(GateClass *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = GateClass_vtable;
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->dir);
    VU0_SET_DEFAULT(&self->size);
    self->field_30 = 0;
    self->pos.x = 0.0f;                                     /* (vf0, then set) */
    self->pos.y = 0.0f;
    self->pos.z = 0.0f;
    self->pos.w = 1.0f;
    self->dir.x = 0.0f;
    self->dir.y = 0.0f;
    self->dir.z = 0.0f;
    self->dir.w = 1.0f;
    self->size.x = 0.0f;
    self->size.y = 0.0f;
    self->size.z = 0.0f;
    self->size.w = 1.0f;
    self->field_70 = 0.0f;
    self->field_74 = 0.0f;
    self->field_78 = 0.0f;
    self->range = -1.0f;
    self->trackPos = NULL;
    self->field_88 = 0;
    return self;
}

/* 0x001a94a0 (136 B) vtable slot 0: the track position freed; the base's
   destructor runs twice (as the original) */
GateClass *GateClass_dtor(GateClass *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = GateClass_vtable;
        if (self->trackPos != NULL)
            Mem_Free(self->trackPos, kFile, 34);
        GameObject_dtor(&self->base, -1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a9530 (124 B) the given settings (each pointer may be NULL) */
GateClass *GateClass_Set(GateClass *self, s32 flags, const Vec4 *pos, const Vec4 *dir,
                         const Vec4 *size, const float *f70, const float *height)
{
    self->field_30 = flags;
    if (pos != NULL)
        self->pos = *pos;
    if (dir != NULL)
        self->dir = *dir;
    if (size != NULL)
        self->size = *size;
    if (f70 != NULL)
        self->field_70 = *f70;
    if (height != NULL)
        self->field_74 = *height;
    GameObject_Self(&self->base);
    return self;
}

/* 0x001a95b0 (736 B) the move prev .. pos through the gate: 1 crossed, 2
   across its line but beside the gate, 0 not (out of range, missing it,
   too high, the wrong way, or no move), 4 the gate is not active */
s32 GateClass_Crossed(GateClass *self, const Vec4 *pos, const Vec4 *prev)
{
    V4 d;
    float d2, bx, bz, bdx, bdz, sa, sb;
    float x, z, dx, dz;

    if (pos == NULL || prev == NULL)
        return 0;
    if (!(self->field_30 & GATE_ACTIVE))
        return 4;
    d = *(V4 *)&self->pos - *(V4 *)pos;
    d2 = VU0_DOT3(&d, &d);
    if (!(self->range <= 0.0f) && !(d2 <= self->range))
        return 0;
    if (prev->x == 0.0f && prev->y == 0.0f && prev->z == 0.0f)
        return 0;
    x = prev->x;
    z = prev->z;
    dx = pos->x - prev->x;
    dz = pos->z - prev->z;
    if (self->field_30 & GATE_FROM_POS) {
        bx = self->pos.x;
        bz = self->pos.z;
        bdx = self->size.x;
        bdz = self->size.z;
    } else {
        bx = self->pos.x - self->size.x;
        bz = self->pos.z - self->size.z;
        bdx = 2.0f * self->size.x;
        bdz = 2.0f * self->size.z;
    }
    if (Segment_Intersect2D(x, z, dx, dz, bx, bz, bdx, bdz, &sa, &sb)) {
        if (!(sa < 0.0f) && sa <= 1.0f) {
            if (!(sb < 0.0f) && sb <= 1.0f) {
                if (self->field_74 < 0.0f ||
                    (prev->y + sa * (pos->y - prev->y)) - self->pos.y <= self->field_74) {
                    if ((self->field_30 & GATE_ANY_WAY) ||
                        !(self->dir.x * (pos->x - prev->x) + self->dir.y * (pos->y - prev->y) +
                          self->dir.z * (pos->z - prev->z) < 0.0f))
                        return 1;
                }
            } else {
                return 2;
            }
        }
    }
    return 0;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422310 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00422328 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00422338 */
static const void *GateClass_typeinfo_bases[] = {            /* 0x00422340 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *GateClass_typeinfo[2] = { "GateClass", GateClass_typeinfo_bases };           /* 0x00422358 */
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
void *GateClass_vtable[] = {                  /* 0x00454330 */
    (void *)GateClass_typeinfo, 0, (void *)GateClass_dtor, (void *)BaseObject_AddRef,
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
