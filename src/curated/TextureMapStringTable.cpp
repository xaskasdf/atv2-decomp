/* TextureMapStringTable.cpp - curated reconstruction of TU
 * "TextureMapStringTable.cpp" (0x1d2ca0-0x1d30cf, asserts at 0x425ff0):
 * TextureMapStringTable (vtable 0x4553a0 : DynamicStringTable, the
 * NamedTable of curated/psx_render.h), g_textureTable: the textures by
 * name, each loaded (1555 format, its data the load flags) once
 * referenced. MaterialStringTable.cpp ends before it; DynamicArray.h's
 * inlines and InstanceMaster follow at 0x1d30d0. (This file replaces the
 * legacy TextureMapStringTable.cpp stubs, whose other entries were those
 * of the TUs before it.)
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"

/* the texture table: the original's class (constructor and destructor compiled from TextureMapStringTable_ctor /
   _dtor, config/symbol_aliases.csv); the static initializer 0x0044e8d0 builds it and registers the destructor */
struct TextureMapStringTable : NamedTable {
    TextureMapStringTable();
    ~TextureMapStringTable();
};
TextureMapStringTable g_TextureMapStringTableObject;                                   /* 0x004a2540 */
NamedTable *g_textureTable = &g_TextureMapStringTableObject;                    /* 0x004083a0 */

extern NamedTable *DynamicStringTable_ctor(NamedTable *self);                   /* 0x001ae6f0 */
extern NamedTable *DynamicStringTable_dtor(NamedTable *self, short flag);       /* 0x001ae730 */
extern void  NamedTable_Acquire(NamedTable *self, s32 id, u32 data);            /* 0x001ae5f0 */
extern void  NamedTable_DropRef(NamedTable *self, s32 id);                      /* 0x001ae640 */
extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);      /* 0x00159090 */

static const char kFile[] = "TextureMapStringTable.cpp";

#define TMST_VTABLE             (TextureMapStringTable_vtable)
#define OBJ_RELEASE(o)          BASEOBJECT_RELEASE((BaseObject *)(o))
#define TEXMAP_SLOT_6           0x20    /* (this, u32 *out) */

void  TextureTable_Clear(NamedTable *self);

/* 0x001d2ca0 (52 B) */
NamedTable *TextureMapStringTable_ctor(NamedTable *self)
{
    DynamicStringTable_ctor(self);
    self->vtbl = TMST_VTABLE;
    return self;
}

/* 0x001d2ce0 (104 B) vtable slot 0 */
NamedTable *TextureMapStringTable_dtor(NamedTable *self, short flag)
{
    if (self != NULL) {
        self->vtbl = TMST_VTABLE;
        TextureTable_Clear(self);
        DynamicStringTable_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d2d50 (204 B) every texture released and every name freed: the
   table emptied */
void TextureTable_Clear(NamedTable *self)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->entries[i].object != NULL) {
            OBJ_RELEASE(self->entries[i].object);
            self->entries[i].object = NULL;
        }
        if (self->entries[i].name != NULL) {
            Mem_Free((void *)self->entries[i].name, kFile, 34);
            self->entries[i].name = NULL;
        }
        self->entries[i].refCount = 0;
    }
    self->count = 0;
}

/* 0x001d2e20 (144 B) each referenced texture not loaded yet loaded */
void TextureTable_LoadPending(NamedTable *self)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->entries[i].refCount > 0 && self->entries[i].object == NULL)
            self->entries[i].object = PSXTexMap_Load(self->entries[i].name, TEXFMT_1555,
                                                     self->entries[i].data);
    }
}

/* 0x001d2eb0 (224 B) with all, vtable slot 6 of each loaded texture (its
   answer not used); else a walk of the entries (the body is empty: the
   leak report label titled is gone) */
void TextureTable_Query(NamedTable *self, int all, const char *label)
{
    u32 out[4];
    s32 i;

    if (all == 0) {
        for (i = 0; i < self->count; i++)
            ;
    } else {
        for (i = 0; i < self->count; i++) {
            if (self->entries[i].object != NULL)
                VIRTUAL_CALL(((BaseObject *)self->entries[i].object), vptr, TEXMAP_SLOT_6, void (*)(void *, u32 *))(self->entries[i].object, out);
        }
    }
}

/* 0x001d2f90 (8 B) empty (GameObject.cpp calls it) */
void TextureTable_Nop(NamedTable *self, s32 a, s32 b)
{
}

/* 0x001d2fa0 (24 B) vtable slot 5: data added to the entry's flags (a
   tail call) */
void TextureMapStringTable_Acquire(NamedTable *self, s32 id, u32 data)
{
    NamedTable_Acquire(self, id, data | self->entries[id].data);
}

/* 0x001d2fc0 (112 B) a reference to texture id dropped; the texture
   released with the last */
void TextureTable_Release(NamedTable *t, s32 id)
{
    NamedTable_DropRef(t, id);
    if (t->entries[id].refCount == 0 && t->entries[id].object != NULL) {
        OBJ_RELEASE(t->entries[id].object);
        t->entries[id].object = NULL;
    }
}

/* 0x001d3030 (160 B) the unused entries at the end dropped */
void TextureTable_Trim(NamedTable *self)
{
    s32 i;

    for (i = self->count - 1; i >= 0; i--) {
        if (self->entries[i].refCount != 0 || self->entries[i].object != NULL)
            break;
        if (self->entries[i].name != NULL) {
            Mem_Free((void *)self->entries[i].name, kFile, 265);
            self->entries[i].name = NULL;
        }
        self->count--;
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00426038 */
static const void *StringTable_typeinfo_bases[] = {          /* 0x00426050 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *StringTable_typeinfo[2] = { "StringTable", StringTable_typeinfo_bases };         /* 0x00426060 */
static const void *DynamicStringTable_typeinfo_bases[] = {   /* 0x00426090 */
    (void *)BaseObject_typeinfo, 0, (void *)StringTable_typeinfo, 0, 0, 0,
};
static const void *DynamicStringTable_typeinfo[2] = { "DynamicStringTable", DynamicStringTable_typeinfo_bases };  /* 0x004260a8 */
static const void *TextureMapStringTable_typeinfo_bases[] = { /* 0x004260b0 */
    (void *)BaseObject_typeinfo, 0, (void *)StringTable_typeinfo, 0, (void *)DynamicStringTable_typeinfo, 0, 0, 0,
};
static const void *TextureMapStringTable_typeinfo[2] = { "TextureMapStringTable", TextureMapStringTable_typeinfo_bases }; /* 0x004260d0 */
s64 BaseObject_RefCount(struct BaseObject *);
s32 DynamicStringTable_Add(struct NamedTable *, char const *, void *);
s32 DynamicStringTable_LoadWords(struct NamedTable *, char const *);
void NamedTable_AddRef(struct NamedTable *, int);
void *TextureMapStringTable_vtable[] = {      /* 0x004553a0 */
    (void *)TextureMapStringTable_typeinfo, 0, (void *)TextureMapStringTable_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)DynamicStringTable_LoadWords,
    (void *)TextureMapStringTable_Acquire, (void *)NamedTable_AddRef, (void *)DynamicStringTable_Add,
};
