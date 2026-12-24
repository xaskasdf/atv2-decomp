/* fog.cpp - curated reconstruction of TU "fog.cpp" (0x12b110-0x12b6cf,
 * asserts at 0x41e5a0): Fog, the level's distance fog (see curated/fog.h),
 * and Vec4_RotateAbout (no asserts; it sits between the Fog code and
 * Gridbase.cpp). EcoSystem.cpp ends before it (its last function, 0x12b0f0,
 * is a slot of the EcoSystem vtable); Gridbase.cpp follows at 0x12b6d0.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/fog.h"
#include "curated/vtables.h"

extern void  Camera_SetClip(Camera *cam, float nearZ, float farZ);              /* 0x0011ad20 */
extern void  FastSinCos(float x, float *s, float *c);                           /* 0x001ab4d0 */

static const char kFile[] = "fog.cpp";

#define FOG_VTABLE              (Fog_vtable)

/* 0x0012b110 (76 B) */
Fog *Fog_ctor(Fog *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = FOG_VTABLE;
    self->field_44 = 0;
    self->field_4c = 0;
    self->field_48 = 1;
    self->dirty = 1;
    self->packet = NULL;
    return self;
}

/* 0x0012b160 (120 B) vtable slot 0 */
Fog *Fog_dtor(Fog *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = FOG_VTABLE;
        if (self->packet != NULL)
            DmaRenderItem_dtor(self->packet, 1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0012b1e0 (188 B) the fog's range terms, its FOGCOL packet and its
   colour; itself (the base's Self called first, as the original) */
Fog *Fog_Init(Fog *self, u32 color, float blend, float density, float far, float near,
              float depth)
{
    GameObject_Self(&self->base);
    self->far = far;
    self->near = near;
    self->depth = depth;
    {
        DmaRenderItem *m = (DmaRenderItem *)Mem_New(0x30, kFile, 0x41);
        if (m != NULL)
            m = (__typeof__(m))DmaRenderItem_ctor(m);
        self->packet = (__typeof__(self->packet))m;
    }
    Fog_SetColor(self, color, blend, density, 0);
    return self;
}

/* 0x0012b2a0 (144 B) the colour (opaque), the end blended from near to
   far, the start from the density (at most 1); the renderer's fog colour
   set and the GS's due */
void Fog_SetColor(Fog *self, u32 color, float blend, float density, s32 unused)
{
    self->color = color;
    self->color |= 0xff000000;
    self->blend = blend;
    self->density = FMIN(density, 1.0f);     /* min.s */
    self->end = self->near + self->blend * (self->far - self->near);
    self->start = (1.0f - self->density) * (self->end - self->depth);
    g_renderer->fogColor = self->color;
    self->dirty = 1;
}

/* 0x0012b330 (32 B) the range terms changed, the colour set again */
void Fog_SetRange(Fog *self, float far, float near, float depth)
{
    self->far = far;
    self->near = near;
    self->depth = depth;
    Fog_SetColor(self, self->color, self->blend, self->density, 0);
}

/* 0x0012b350 (8 B) vtable slot 12 (Tick) */
int Fog_Tick(Fog *self, float dt)
{
    return 1;
}

/* 0x0012b360 (92 B) vtable slot 14 (PrepareGeom): the camera's far clip
   and the renderer's fog range */
int Fog_PrepareGeom(Fog *self)
{
    Camera_SetClip(g_renderer->camera, 1.0f, self->end);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SET_FOG_RANGE, void (*)(Renderer *, float, float))(
        g_renderer, self->start, self->end);
    return 1;
}

/* 0x0012b3c0 (384 B) vtable slot 16 (Render3D): when active and changed,
   the fog colour sent to the GS (FOGCOL, through a GIF A+D block) */
int Fog_Render3D(Fog *self)
{
    GifTag tag;
    u64 ad[2];

    if ((self->base.flags & GOFLAG_ACTIVE) && self->dirty != 0) {
        *(VU0Qword *)&tag = 0;
        DmaRenderItem_Init(self->packet, 1, 0x80);
        DmaRenderItem_AddWord(self->packet, VIF_FLUSH);
        DmaRenderItem_AddWord(self->packet, VIF_BASE(0));
        DmaRenderItem_AddWord(self->packet, VIF_OFFSET(0));
        DmaRenderItem_BeginBlock(self->packet, 0x320, 0xc);
        tag.FLG = GIF_PACKED;
        tag.EOP = 1;
        tag.NREG = 1;
        tag.NLOOP = 1;
        tag.REGS0 = GIF_REG_AD;
        DmaRenderItem_AddQword(self->packet, &tag);
        ad[0] = (self->color >> 16 & 0xff) | (u64)(self->color >> 8 & 0xff) << 8 |
                (u64)(self->color & 0xff) << 16;
        ad[1] = SCE_GS_FOGCOL;
        DmaRenderItem_AddAD(self->packet, ad);
        DmaRenderItem_EndBlock(self->packet);
        DmaRenderItem_AddWord(self->packet, VIF_MSCAL(0));
        DmaRenderItem_Close(self->packet);
        Dma_AddTag(g_renderer, self->packet);
        self->dirty = 0;
    }
    return 1;
}

/* 0x0012b540 (8 B) vtable slot 23 (KeyDown) */
int Fog_KeyDown(Fog *self, s32 a, s32 b)
{
    return 0;
}

/* 0x0012b550 (376 B) v turned by angle about the unit axis: its part along
   the axis kept, the rest turned in the plane across it (Rodrigues); 0
   without out */
int Vec4_RotateAbout(const Vec4 *axis, const Vec4 *v, Vec4 *out, float angle)
{
    Vec4 a;
    Vec4 b;

    VEC4_COPY_CTOR2(&a, axis, &b, v);
    Vec4 perp;
    VU0_SET_DEFAULT(&perp);
    Vec4 cross;
    VU0_SET_DEFAULT(&cross);
    Vec4 along;
    VU0_SET_DEFAULT(&along);
    float c, s, d;

    if (out == NULL)
        return 0;
    FastSinCos(angle, &s, &c);
    d =VU0_DOT3(&a, &b);      /* (VU0) */
    along.x = d * a.x;
    along.y = d * a.y;
    along.z = d * a.z;
    perp.x = b.x - along.x;
    perp.y = b.y - along.y;
    perp.z = b.z - along.z;
    cross.x = perp.z * a.y - perp.y * a.z;
    cross.y = perp.x * a.z - perp.z * a.x;
    cross.z = perp.y * a.x - perp.x * a.y;
    out->x = along.x + (c * perp.x + s * cross.x);
    out->y = along.y + (c * perp.y + s * cross.y);
    out->z = along.z + (c * perp.z + s * cross.z);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041e5c0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041e5d8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041e5e8 */
static const void *Fog_typeinfo_bases[] = {                  /* 0x0041e5f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *Fog_typeinfo[2] = { "Fog", Fog_typeinfo_bases };                 /* 0x0041e608 */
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
void *Fog_vtable[] = {                        /* 0x00452120 */
    (void *)Fog_typeinfo, 0, (void *)Fog_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)Fog_Tick,
    (void *)GameObject_Slot13, (void *)Fog_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)Fog_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)Fog_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
