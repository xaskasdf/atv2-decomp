/* MaterialStringTable.cpp - curated reconstruction of TU
 * "MaterialStringTable.cpp" (0x1d27a0-0x1d2c9f, asserts at 0x425f50):
 * MaterialStringTable (vtable 0x455370 : StringTable, the NamedTable of
 * curated/psx_render.h), g_materialTable: the materials by name, each
 * loaded (a PSXSurfaceMaterial) once referenced, and the table functions
 * the other tables use too (FindIndex, Release, GetData). Localization.cpp
 * ends before it; TextureMapStringTable.cpp follows at 0x1d2ca0.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/psx_render.h"

/* the material table: the original's class (constructor and destructor compiled from MaterialStringTable_ctor /
   _dtor, config/symbol_aliases.csv); the static initializer 0x0044e890 builds it and registers the destructor */
struct MaterialStringTable : NamedTable {
    MaterialStringTable();
    ~MaterialStringTable();
};
MaterialStringTable g_MaterialStringTableObject;                                   /* 0x004a24f0 */
NamedTable *g_materialTable = &g_MaterialStringTableObject;                    /* 0x00408398 */

extern NamedTable *NamedTable_ctor(NamedTable *self);                           /* 0x001ae000 */
extern NamedTable *NamedTable_dtor(NamedTable *self, short flag);               /* 0x001ae050 */
extern s32   NamedTable_LoadWords(NamedTable *self, const char *file);          /* 0x001ae150 */
extern void  NamedTable_Acquire(NamedTable *self, s32 id, u32 data);            /* 0x001ae5f0 */
extern void  NamedTable_DropRef(NamedTable *self, s32 id);                      /* 0x001ae640 */
extern PSXSurfaceMaterial *PSXSurfaceMaterial_ctor(PSXSurfaceMaterial *self);   /* 0x001b8d30 */
extern int   SurfaceMaterial_Load(PSXSurfaceMaterial *self, const char *name);  /* 0x001bf430 */
extern void  SurfaceMaterial_ReleaseShaderInstances(PSXSurfaceMaterial *self);  /* 0x001bfeb0 */
extern void  SurfaceMaterial_AcquireShaderInstances(PSXSurfaceMaterial *self);  /* 0x001bff40 */
extern void  SurfaceShaderList_Clear(PSXSurfaceShaderList *self);               /* 0x001c0650 */

static const char kFile[] = "MaterialStringTable.cpp";

#define MST_VTABLE              (MaterialStringTable_vtable)
#define OBJ_RELEASE(o)          BASEOBJECT_RELEASE((BaseObject *)(o))

/* NamedTable_FindIndex found nothing (callers probing save and restore
   it) */
s32 g_stringTableMiss;                          /* 0x004a2520 */

void  MaterialStringTable_ReleaseAll(NamedTable *self);

/* 0x001d27a0 (56 B) */
NamedTable *MaterialStringTable_ctor(NamedTable *self)
{
    NamedTable_ctor(self);
    self->vtbl = MST_VTABLE;
    self->generation = 0;
    return self;
}

/* 0x001d27e0 (104 B) vtable slot 0 */
NamedTable *MaterialStringTable_dtor(NamedTable *self, short flag)
{
    if (self != NULL) {
        self->vtbl = MST_VTABLE;
        MaterialStringTable_ReleaseAll(self);
        NamedTable_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d2850 (144 B) every material released, every reference dropped */
void MaterialStringTable_ReleaseAll(NamedTable *self)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (self->entries[i].object != NULL) {
            OBJ_RELEASE(self->entries[i].object);
            self->entries[i].object = NULL;
            self->entries[i].refCount = 0;
        }
    }
}

/* 0x001d28e0 (8 B) vtable slot 4 (a tail call) */
s32 MaterialStringTable_LoadWords(NamedTable *self, const char *file)
{
    return NamedTable_LoadWords(self, file);
}

/* 0x001d28f0 (196 B) each referenced material not loaded yet loaded */
void MaterialTable_LoadPending(NamedTable *self)
{
    s32 i;
    PSXSurfaceMaterial *m;

    for (i = 0; i < self->count; i++) {
        if (self->entries[i].refCount > 0 && self->entries[i].object == NULL) {
            m = (PSXSurfaceMaterial *)Mem_New(0x1f8, kFile, 61);
            if (m != NULL)
                m = PSXSurfaceMaterial_ctor(m);
            SurfaceMaterial_Load(m, self->entries[i].name);
            self->entries[i].object = m;
        }
    }
}

/* 0x001d29c0 (212 B) the shader instances made again: the list cleared
   and every material's dropped (when there is a list), then every
   material's acquired; the generation bumped */
void MaterialTable_RebuildShaders(NamedTable *self)
{
    s32 i;

    if (g_surfaceShaderList != NULL) {
        SurfaceShaderList_Clear(g_surfaceShaderList);
        for (i = 0; i < self->count; i++) {
            if (self->entries[i].object != NULL)
                SurfaceMaterial_ReleaseShaderInstances(
                    (PSXSurfaceMaterial *)self->entries[i].object);
        }
    }
    for (i = 0; i < self->count; i++) {
        if (self->entries[i].object != NULL)
            SurfaceMaterial_AcquireShaderInstances((PSXSurfaceMaterial *)self->entries[i].object);
    }
    self->generation++;
}

/* 0x001d2aa0 (104 B) a walk of the entries (the body is empty: the leak
   report label titled is gone) */
void MaterialTable_Walk(NamedTable *self, const char *label)
{
    s32 i;

    for (i = 0; i < self->count; i++)
        ;
}

/* 0x001d2b10 (232 B) the id of name (any case); with flag, else the first
   entry with a value (as the original); -1 and g_stringTableMiss set when
   none */
s32 NamedTable_FindIndex(NamedTable *t, const char *name, int flag)
{
    s32 i;

    for (i = 0; i < t->count; i++) {
        if (stricmp(name, t->entries[i].name) == 0)
            return i;
    }
    if (flag) {
        for (i = 0; i < t->count; i++) {
            if (t->entries[i].object != NULL)
                return i;
        }
    }
    g_stringTableMiss = 1;
    return -1;
}

/* 0x001d2c00 (112 B) a reference to entry id dropped; its value released
   with the last */
void NamedTable_Release(NamedTable *t, s32 id)
{
    NamedTable_DropRef(t, id);
    if (t->entries[id].refCount == 0 && t->entries[id].object != NULL) {
        OBJ_RELEASE(t->entries[id].object);
        t->entries[id].object = NULL;
    }
}

/* 0x001d2c70 (8 B) vtable slot 5 (a tail call) */
void MaterialStringTable_Acquire(NamedTable *self, s32 id, u32 data)
{
    NamedTable_Acquire(self, id, data);
}

/* 0x001d2c80 (20 B) entry id's data */
u32 NamedTable_GetData(NamedTable *t, s32 id)
{
    return t->entries[id].data;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425f98 */
static const void *StringTable_typeinfo_bases[] = {          /* 0x00425fb0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *StringTable_typeinfo[2] = { "StringTable", StringTable_typeinfo_bases };         /* 0x00425fc0 */
static const void *MaterialStringTable_typeinfo_bases[] = {  /* 0x00425fd0 */
    (void *)BaseObject_typeinfo, 0, (void *)StringTable_typeinfo, 0, 0, 0,
};
static const void *MaterialStringTable_typeinfo[2] = { "MaterialStringTable", MaterialStringTable_typeinfo_bases }; /* 0x00425fe8 */
s64 BaseObject_RefCount(struct BaseObject *);
s32 NamedTable_Add(struct NamedTable *, char const *, void *);
void NamedTable_AddRef(struct NamedTable *, int);
void *MaterialStringTable_vtable[] = {        /* 0x00455370 */
    (void *)MaterialStringTable_typeinfo, 0, (void *)MaterialStringTable_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)MaterialStringTable_LoadWords,
    (void *)MaterialStringTable_Acquire, (void *)NamedTable_AddRef, (void *)NamedTable_Add,
};
