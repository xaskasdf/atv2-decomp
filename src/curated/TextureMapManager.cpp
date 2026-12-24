/* TextureMapManager.cpp - curated reconstruction of TU
 * "TextureMapManager.cpp" (0x16b7f0-0x16bf0f, asserts at 0x420020):
 * TextureMapManager (vtable 0x4530d0 : GameObject), which owns the
 * ManagedTextureGroup and two scratch buffers for texture loading, and the
 * texture format tables. The format ids (0 .. 0x2b) map to pixel layouts
 * written as decimal digits: 8888, 888, 565, 555, 1555, 4444 and 8
 * (indexed). TextureMap.cpp ends before it; Tgafile.cpp follows at
 * 0x16bf10.
 *
 * Checked against the disassembly; the switch tables (0x4200c0, 0x420170,
 * 0x420220, 0x4202d0, 0x420380) were resolved to their cases.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"                /* Mem_* */
#include "curated/texture_cache.h"             /* TextureMapManager, TexList */

extern TextureMap *TexList_First(TexList *list);                                /* 0x00174970 */
extern TextureMap *TexList_Next(TexList *list);                                 /* 0x00174990 */
struct ControlBinding;
extern int   ControlBinding_Matches(s32 code, s32 kind, const ControlBinding *b,
                                    s32 modifiers);                             /* 0x00121c40 */

void TextureMapManager_Flush(TextureMapManager *self);

static const char kFile[] = "TextureMapManager.cpp";

/* 0x0016b7f0 (76 B) TextureMapManager::TextureMapManager */
TextureMapManager *TextureMapManager_ctor(TextureMapManager *self)
{
    GameObject_ctor(&self->base, 1);
    self->base.vptr = TextureMapManager_vtable;
    self->group = NULL;
    self->bufferA = NULL;
    self->sizeA = 0;
    self->bufferB = NULL;
    self->sizeB = 0;
    return self;
}

/* 0x0016b840 (180 B) TextureMapManager::~TextureMapManager (vtable slot 0) */
TextureMapManager *TextureMapManager_dtor(TextureMapManager *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = TextureMapManager_vtable;
        if (self->group != NULL) {
            BASEOBJECT_RELEASE((GameObject *)self->group);
            self->group = NULL;
        }
        if (self->bufferA != NULL)
            Mem_Free(self->bufferA, kFile, 31);
        if (self->bufferB != NULL)
            Mem_Free(self->bufferB, kFile, 32);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016b900 (80 B) vtable slot 10: makes the texture group first */
GameObject *TextureMapManager_Self(TextureMapManager *self)
{
    void *mem = Mem_New(0x28, kFile, 37);

    if (mem != NULL)
        mem = (__typeof__(mem))ManagedTextureGroup_ctor((ManagedTextureGroup *)mem);
    self->group = (__typeof__(self->group))mem;
    return GameObject_Self(&self->base);
}

/* 0x0016b950 (136 B) vtable slot 30: scratch buffer A of at least size
   bytes (kept and grown); NULL when it cannot be had */
void *TextureMapManager_GetBufferA(TextureMapManager *self, u32 size)
{
    if (self->sizeA < size) {
        if (self->bufferA != NULL) {
            Mem_Free(self->bufferA, kFile, 48);
            self->bufferA = NULL;
        }
        if ((self->bufferA = Mem_AllocTemp(size, kFile, 51)) == NULL)
            return NULL;
        self->sizeA = size;
    }
    return self->bufferA;
}

/* 0x0016b9e0 (136 B) vtable slot 31: scratch buffer B */
void *TextureMapManager_GetBufferB(TextureMapManager *self, u32 size)
{
    if (self->sizeB < size) {
        if (self->bufferB != NULL) {
            Mem_Free(self->bufferB, kFile, 63);
            self->bufferB = NULL;
        }
        if ((self->bufferB = Mem_AllocTemp(size, kFile, 66)) == NULL)
            return NULL;
        self->sizeB = size;
    }
    return self->bufferB;
}

/* 0x0016ba70 (108 B) vtable slot 23: key 0x25 (a debug key) walks the
   group's textures; the key goes on to the children */
int TextureMapManager_KeyDown(TextureMapManager *self, s32 a, s32 b)
{
    if (ControlBinding_Matches(0x25, 0, (const ControlBinding *)a, 0x80))
        TextureMapManager_Flush(self);
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x0016bae0 (80 B) walks the group's texture list (the body is empty) */
void TextureMapManager_Flush(TextureMapManager *self)
{
    if (TexList_First(&self->group->list) != NULL) {
        while (TexList_Next(&self->group->list) != NULL)
            ;
    }
}

/* 0x0016bb30 (164 B) the bits per pixel of a format id */
s32 Tex_FormatBits(u32 format)
{
    switch (format) {
    case 0x0c: case 0x0f: case 0x1b: case 0x1e:
        return 32;
    case 0x01: case 0x09: case 0x10: case 0x18:
        return 24;
    case 0x02: case 0x07: case 0x11: case 0x16:
        return 16;
    case 0x03: case 0x08: case 0x12: case 0x17:
        return 16;
    case 0x0a: case 0x0d: case 0x19: case 0x1c:
        return 16;
    case 0x0b: case 0x0e: case 0x1a: case 0x1d:
        return 16;
    case 0x04: case 0x06: case 0x13: case 0x15:
        return 8;
    case 0x1f: case 0x20:
        return 24;
    case 0x21: case 0x22:
        return 16;
    case 0x23: case 0x24:
        return 16;
    case 0x25: case 0x26:
        return 4;
    case 0x27: case 0x28:
        return 8;
    case 0x29: case 0x2a:
        return 4;
    case 0x2b:
        return 32;
    default:
        return 0;
    }
}

/* 0x0016bbe0 (68 B) a property of the format id (table 0x420170) */
int Tex_0016bbe0(u32 format)
{
    switch (format) {
    case 0x00:
    case 0x01:
    case 0x02:
    case 0x03:
    case 0x04:
    case 0x0d:
    case 0x0e:
    case 0x0f:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x1c:
    case 0x1d:
    case 0x1e:
    case 0x27:
    case 0x28:
    case 0x2b:
        return 0;
    case 0x06:
    case 0x07:
    case 0x08:
    case 0x09:
    case 0x0a:
    case 0x0b:
    case 0x0c:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1a:
    case 0x1b:
    case 0x1f:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x29:
    case 0x2a:
        return 1;
    case 0x05:
    case 0x14:
    default:
        return 0;
    }
}

/* 0x0016bc30 (68 B) another property of the format id (table 0x420220) */
int Tex_0016bc30(u32 format)
{
    switch (format) {
    case 0x00: case 0x01: case 0x02: case 0x03: case 0x04: case 0x06: case 0x07: case 0x08:
    case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f: case 0x1f:
    case 0x21: case 0x23: case 0x25: case 0x27: case 0x29: case 0x2b:
        return 0;
    case 0x10: case 0x11: case 0x12: case 0x13: case 0x15: case 0x16: case 0x17: case 0x18:
    case 0x19: case 0x1a: case 0x1b: case 0x1c: case 0x1d: case 0x1e: case 0x20: case 0x22:
    case 0x24: case 0x26: case 0x28: case 0x2a:
        return 1;
    case 0x05:
    case 0x14:
    default:
        return 0;
    }
}

/* 0x0016bc80 (140 B) the pixel layout of a format id */
s32 Tex_FormatLayout(u32 format)
{
    switch (format) {
    case 0x0c: case 0x0f: case 0x1b: case 0x1e:
        return 8888;
    case 0x01: case 0x09: case 0x10: case 0x18:
        return 888;
    case 0x02: case 0x07: case 0x11: case 0x16:
        return 555;
    case 0x03: case 0x08: case 0x12: case 0x17:
        return 565;
    case 0x0a: case 0x0d: case 0x19: case 0x1c:
        return 1555;
    case 0x0b: case 0x0e: case 0x1a: case 0x1d:
        return 4444;
    case 0x04: case 0x06: case 0x13: case 0x15:
        return 8;
    case 0x21: case 0x22:
        return 1555;
    case 0x23: case 0x24:
        return 8888;
    case 0x27: case 0x28:
        return 8;
    case 0x2b:
        return 8888;
    default:
        return 0;
    }
}

/* 0x0016bd10 (64 B) the bits of a depth class: 0 -> 4, 1 -> 8, 2 -> 16 */
s32 Tex_DepthBits(s32 depth)
{
    switch (depth) {
    case 0:
        return 4;
    case 1:
        return 8;
    case 2:
        return 16;
    }
    return -1;
}

/* 0x0016bd50 (64 B) the layout of a depth class: 0 -> 4, 1 -> 8, 2 -> 1555 */
s32 Tex_DepthLayout(s32 depth)
{
    switch (depth) {
    case 0:
        return 4;
    case 1:
        return 8;
    case 2:
        return 1555;
    }
    return -1;
}

s32 Tex_LayoutBits(s32 layout);

/* 0x0016bd90 (48 B) the bytes per pixel of a layout */
s32 Tex_LayoutBytes(s32 layout)
{
    return Tex_LayoutBits(layout) / 8;
}

/* 0x0016bdc0 (176 B) the bits per pixel of a layout */
s32 Tex_LayoutBits(s32 layout)
{
    switch (layout) {
    case 8888:
        return 32;
    case 888:
        return 24;
    case 565:
        return 16;
    case 555:
        return 16;
    case 1555:
        return 16;
    case 4444:
        return 16;
    case 8:
        return 8;
    }
    return 0;
}

/* 0x0016be70 (96 B) a ".tri" texture's format id to the one used:
   0x21/0x22 -> 0x20, 0x1f/0x20 -> 0x1f; nonzero when it is one of them */
int Texture_ConvertFormat(s32 *format)
{
    int r = 0;

    switch (*format) {
    case 0x1f:
    case 0x20:
        *format = 0x1f;
        r = 1;
        break;
    case 0x21:
    case 0x22:
        *format = 0x20;
        r = 1;
        break;
    }
    return r;
}

/* 0x0016bed0 (64 B) the format ids 0x1f .. 0x24 */
int Tex_0016bed0(s32 format)
{
    switch (format) {
    case 0x1f: case 0x20: case 0x21: case 0x22: case 0x23: case 0x24:
        return 1;
    default:
        return 0;
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00420068 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00420080 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00420090 */
static const void *TextureMapManager_typeinfo_bases[] = {    /* 0x004200a0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TextureMapManager_typeinfo[2] = { "TextureMapManager", TextureMapManager_typeinfo_bases };   /* 0x004200b8 */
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
void *TextureMapManager_vtable[] = {          /* 0x004530d0 */
    (void *)TextureMapManager_typeinfo, 0, (void *)TextureMapManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TextureMapManager_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)TextureMapManager_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, 0, 0, 0, (void *)TextureMapManager_GetBufferA,
    (void *)TextureMapManager_GetBufferB,
};
