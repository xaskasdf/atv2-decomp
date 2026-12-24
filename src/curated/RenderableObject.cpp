/* RenderableObject.cpp - curated reconstruction of TU "RenderableObject.cpp"
 * (0x1b2610-0x1b42ff, asserts at 0x4234c0): RenderableObjectData (vtable
 * 0x454910 : BaseObject) and RenderableObject (vtables 0x454840/0x454848 :
 * SoultreeObject; see curated/renderable_object.h), a drawn model.
 * PSXRenderableObject.cpp ends before it; PSXSurfaceMaterial.cpp follows
 * at 0x1b4300. Its last functions (0x1b3930-0x1b42ff: bounds, visibility,
 * levels of detail, materials) are curated in PSXPixelAnimationData.cpp.
 *
 * A model file (.psg, under the geometry folder) holds a 4-byte format
 * ("pgi", "dgi" and "ggi" use the strip libraries), the node tree, the
 * materials, the transform and the levels of detail. A file already
 * loaded is shared: the new model clones the first one's tree and takes
 * its data. A ghost model hangs a copy of the tree under itself.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/renderable_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/data_access.h"                /* DataAccess, File_* */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498b60 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498b70 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498b80 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498b90 (not used) */

struct StripLibrary;

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_dtor(PSXSurfaceGeometry *self, short flag); /* 0x001bd180 */
extern int   PSXSurfaceGeometry_Load(PSXSurfaceGeometry *self, s64 stream,
                                     struct StripLibrary *strips, s32 set,
                                     u32 data);                                 /* 0x001bd220 */
extern RenderableObjectData *PSXRenderableObjectData_ctor(RenderableObjectData *self); /* 0x001b0e10 */
extern SoultreeObject *SoultreeObject_ctor(SoultreeObject *self, int active);   /* 0x00164610 */
extern SoultreeObject *SoultreeObject_dtor(SoultreeObject *self, short flag);   /* 0x00164950 */
extern void  SoultreeObject_AddChild(SoultreeObject *self, SoultreeObject *child); /* 0x00166610 */
extern void  SoultreeObject_CollectChildren(SoultreeObject *self, s32 *count,
                                            SoultreeObject **out);              /* 0x001667e0 */
extern s32   SoultreeObject_LoadNodes(SoultreeObject *self, s64 stream,
                                      SoultreeObject **nodes);                  /* 0x00166d10 */
extern int   DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner);    /* 0x00182ca0 */
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);               /* 0x00182cc0 */
extern void  SplitPath(const char *path, char *drive, char *dir, char *fname,
                       char *ext);                                              /* 0x0033fd40 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */
extern "C" char *strcat(char *dst, const char *src);                                /* 0x0036f788 */
extern char  g_texturePath[260];                                                   /* 0x00406ad0 "textures\" */
extern char  g_geometryPath[];                                                  /* 0x004068b0 "geometry\" */
extern u32   g_dat_00408360;                                                    /* the data the tables'
                                                                                   entries take */

static const char kFile[] = "RenderableObject.cpp";

#define RO_FLAG173_STRIPS       0x04    /* a strip-library format */
#define RO_FLAG173_8            0x08    /* set by the ctor */
#define RO_FLAG173_10           0x10    /* cleared by the loads */
#define RO_FLAG151_GHOST        0x02
#define ST_SLOT_CLONE           0x94    /* (src) */
/* RenderableObjectData slots (BaseObject's 2 and 3, and its Load) */
#define ROD_SLOT_RELEASE        0x10    /* the references left */
#define ROD_SLOT_ADD_REF        0x0c
#define ROD_SLOT_REF_COUNT      0x14
#define ROD_SLOT_LOAD           0x18    /* (stream, strips) */

#define RO_CALL(o, slot, T)     VIRTUAL_CALL_AT(0x168, (slot), T)
#define ROD_CALL(d, slot, T)    VIRTUAL_CALL((d), vptr, (slot), T)

/* ===================================================== RenderableObjectData */

/* 0x001b2610 (68 B) */
RenderableObjectData *RenderableObjectData_ctor(RenderableObjectData *self)
{
    BaseObject_ctor(self);
    self->vptr = RenderableObjectData_vtable;
    self->levelCount = 0;
    self->levels = NULL;
    self->scale = 1.0f;
    return self;
}

/* 0x001b2660 (204 B) vtable slot 0: each level's parts deleted */
RenderableObjectData *RenderableObjectData_dtor(RenderableObjectData *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = RenderableObjectData_vtable;
        for (i = 0; i < self->levelCount; i++)
            __destroy_new_array(self->levels[i].parts, (void *)PSXSurfaceGeometry_dtor);
        if (self->levels != NULL)
            Mem_Free(self->levels, kFile, 42);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b2730 (456 B) vtable slot 4: the levels of detail, each its
   threshold and parts (surface geometries, with strips for a strip format) */
void RenderableObjectData_Load(RenderableObjectData *self, s64 stream,
                               struct StripLibrary *strips)
{
    LodLevel *l;
    s32 n, i, j;

    Stream_Read(g_fileReader, stream, &self->levelCount, 4, 1);
    self->levels = (LodLevel *)Mem_AllocTemp(self->levelCount * 12, kFile, 54);
    memset(self->levels, 0, self->levelCount * 12);
    for (i = 0; i < self->levelCount; i++) {
        Stream_Read(g_fileReader, stream, &self->levels[i].threshold, 4, 1);
        Stream_Read(g_fileReader, stream, &n, 4, 1);
        self->levels[i].partCount = n;
        self->levels[i].parts = (PSXSurfaceGeometry *)__construct_new_array(
            Mem_Alloc(n * 0x2c + 0x10, kFile, 65), (void *)PSXSurfaceGeometry_ctor,
            (void *)PSXSurfaceGeometry_dtor, 0x2c, n);
        for (j = 0; j < n; j++)
            PSXSurfaceGeometry_Load((PSXSurfaceGeometry *)((u8 *)self->levels[i].parts + j * 0x2c), stream,
                                    strips, j, g_dat_00408360);
    }
}

/* ========================================================= RenderableObject */

/* 0x001b2900 (216 B) */
SoultreeNode *RenderableObject_ctor(SoultreeNode *node, int active)
{
    RenderableObject *self = (RenderableObject *)node;

    SoultreeObject_ctor(node, active);
    RO_VPTR2(self) = (void **)RenderableObject_vtable;
    RO_VPTR1(self) = RenderableObject_vtable_8;
    BIT_OF(*((u8 *)self + 3), 0, 0) = 1;                    /* SearchableObject flags */
    BIT_OF(*((u8 *)self + 3), 0, 1) = 1;
    self->data = NULL;
    self->lodTables = NULL;
    self->lod = 0;
    BIT_OF(self->node.flags151, 0, 0) = 0;
    self->boneNodes = NULL;
    *(u16 *)&self->flags172 = 0;
    self->materialCount = 0;
    self->materialIds = NULL;
    self->shaderInstance = NULL;
    BIT_OF(self->flags173, 0, 3) = 1;
    self->lodStamp = 0xff;
    self->color.x = 1.0f;
    self->color.y = 1.0f;
    self->color.z = 1.0f;
    self->color.w = 1.0f;
    return node;
}

/* 0x001b29e0 (492 B) vtable +0x7c: the materials released (the last user
   of the data also unsets every part's material, once per material, as
   the original), the data released (the file reader told when it goes),
   the tables freed */
void *RenderableObject_dtor(RenderableObject *self, short flag)
{
    RenderableObjectData *d;
    s32 i, j, k;

    if (self != NULL) {
        RO_VPTR2(self) = (void **)RenderableObject_vtable;
        RO_VPTR1(self) = RenderableObject_vtable_8;
        if (self->data != NULL) {
            if (self->materialIds != NULL) {
                for (i = 0; i < self->materialCount; i++)
                    NamedTable_Release(g_materialTable, self->materialIds[i]);
                if (ROD_CALL(self->data, ROD_SLOT_REF_COUNT, s32 (*)(RenderableObjectData *))(self->data) == 1) {
                    for (i = 0; i < self->materialCount; i++) {
                        for (j = 0; j < self->data->levelCount; j++) {
                            for (k = 0; k < self->data->levels[j].partCount; k++)
                                ((PSXSurfaceGeometry *)((u8 *)self->data->levels[j].parts +
                                                        k * 0x2c))->materialId = -1;
                        }
                    }
                }
            }
            if ((s32)ROD_CALL(self->data, ROD_SLOT_RELEASE, s64 (*)(RenderableObjectData *))(self->data) ==
                0)
                DataAccess_DropOwner((DataAccess *)g_fileReader, self->data);
        }
        if (self->lodTables != NULL)
            Mem_FreeUntagged(self->lodTables);
        if (self->boneNodes != NULL)
            Mem_FreeUntagged(self->boneNodes);
        if (self->materialIds != NULL)
            Mem_Free(self->materialIds, kFile, 145);
        SoultreeObject_dtor(&self->node, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001b2bd0 (356 B) the materials: their count, then each name (0x40 B,
   under the texture folder), looked up in g_materialTable and acquired */
void RenderableObject_LoadMaterials(RenderableObject *self, s64 stream)
{
    char name[0x40];
    char path[0x110];
    s32 i, id;

    Stream_Read(g_fileReader, stream, &self->materialCount, 4, 1);
    self->materialIds = (s32 *)Mem_AllocTemp(self->materialCount * 4, kFile, 162);
    for (i = 0; i < self->materialCount; i++) {
        Stream_Read(g_fileReader, stream, name, 0x40, 1);
        if (g_texturePath[0] != '\0') {
            strcpy(path, g_texturePath);
            if (g_texturePath[strlen(g_texturePath) - 1] != '\\')
                strcat(path, "\\");
            strcat(path, name);
        } else {
            strcpy(path, name);
        }
        id = NamedTable_FindIndex(g_materialTable, path, 1);
        self->materialIds[i] = id;
        NAMEDTABLE_ACQUIRE(g_materialTable, id, g_dat_00408360);
    }
}

/* every part's LOD table unset (FLT_MAX), when there are none yet (inlined) */
#define RenderableObject_InitLodTables(self, line) \
    do { \
    s32 n, i, j; \
 \
    if ((self)->lodTables == NULL) { \
        n = (self)->data->levels[0].partCount; \
        (self)->lodTables = (float (*)[32][2])Mem_Alloc(n << 8, kFile, (line)); \
        for (i = 0; i < n; i++) { \
            for (j = 0; j < 32; j++) {                          /* (unrolled by 8) */ \
                (self)->lodTables[i][j][0] = 3.4028235e38f; \
                (self)->lodTables[i][j][1] = 3.4028235e38f; \
            } \
        } \
    } \
    } while (0)

/* the name the model goes by: its path, at most 0x3f characters (inlined) */
static inline void RenderableObject_SetName(RenderableObject *self, const char *path)
{
    s32 len = strlen(path);

    len = (len > 0x3f) ? 0x3f : len;
    strncpy(self->node.name, path, len);
    self->node.name[len] = '\0';
}

/* 0x001b2d40 (2028 B) vtable +0xa4: the model of name (under the geometry
   folder, lower case, ".psg"), shared with a model that loaded it already;
   ghost hangs the tree on a new node under this one; lit leaves room for
   the lights. Its GameObject part, NULL when the file is missing (the
   object is released then). */
void *RenderableObject_Load(void *obj, const char *name, s32 ghost, s32 lit)
{
    RenderableObject *self = (RenderableObject *)obj;
    SoultreeObject *tree, *mem, *saved;
    SoultreeObject *nodes[0x100];
    char path[0x104], fname[0x104];
    char *p, *dot;
    struct StripLibrary *strips;
    s64 file;
    s32 count;
    RenderableObjectData *shared;
    char magic[4], version[4];
    s32 i;

    GameObject_Self(&self->node.go);
    count = 0;
    BIT_OF(self->flags173, 0, 0) = lit;
    tree = &self->node;
    if (g_geometryPath[0] != '\0') {
        strcpy(path, g_geometryPath);
        if (g_geometryPath[strlen(g_geometryPath) - 1] != '\\')
            strcat(path, "\\");
        strcat(path, name);
    } else {
        strcpy(path, name);
    }
    for (p = path; *p != '\0'; p++)
        *p = (char)tolower(*p);
    dot = strrchr(path, '.');
    if (dot != NULL)
        strcpy(dot, ".psg");
    else
        strcat(path, ".psg");
    RenderableObject_SetName(self, path);
    file = -1;
    shared = NULL;
    if (ghost != 0) {
        BIT_OF(self->node.flags151, 0, 1) = 1;
        mem = (SoultreeObject *)Mem_New(0x170, kFile, 253);
        if (mem != NULL)
            mem = (__typeof__(mem))SoultreeObject_ctor(mem, 1);
        tree = (__typeof__(tree))mem;
        SoultreeObject_AddChild(&self->node, mem);
    }
    if (!File_OpenShared(g_fileReader, path, "rb", &file, (struct TextureMap **)&shared, 0)) {
        VIRTUAL_CALL(&(self)->node.go, vptr, 0x10, s32 (*)(GameObject *))(&self->node.go);   /* Release */
        return NULL;
    }

    if (shared != NULL) {
        RenderableObject *src;

        /* the data another model loaded: clone its tree */
        self->data = shared;
        ROD_CALL(self->data, ROD_SLOT_ADD_REF, void (*)(RenderableObjectData *))(self->data);
        src = self->data->owner;
        if (ghost != 0) {
            if (BIT_OF(src->node.flags151, 0, 1)) {
                saved = tree->parent;
                RO_CALL(tree, ST_SLOT_CLONE, void (*)(SoultreeObject *, SoultreeObject *))(
                    tree, src->node.firstChild);
                tree->parent = saved;
            } else {
                RO_CALL(tree, ST_SLOT_CLONE, void (*)(SoultreeObject *, SoultreeObject *))(
                    tree, &src->node);
            }
        } else if (BIT_OF(src->node.flags151, 0, 1)) {
            RO_CALL(self, ST_SLOT_CLONE, void (*)(SoultreeObject *, SoultreeObject *))(
                &self->node, src->node.firstChild);
        } else if (src->node.firstChild == NULL) {
            self->node.center = src->node.center;
            self->node.half = src->node.half;
            self->node.radius = src->node.radius;
            BIT_OF(self->node.flags150, 0, 5) = 1;
            BIT_OF(self->node.flags150, 0, 2) = 1;
        } else {
            RO_CALL(self, ST_SLOT_CLONE, void (*)(SoultreeObject *, SoultreeObject *))(
                &self->node, &src->node);
        }
        count = 1;
        nodes[0] = tree;
        SoultreeObject_CollectChildren(tree, &count, nodes);
        self->node.nodeCount = count;
        self->materialCount = src->materialCount;
        self->materialIds = (s32 *)Mem_AllocTemp(self->materialCount * 4, kFile, 340);
        memcpy(self->materialIds, src->materialIds, self->materialCount * 4);
        for (i = 0; i < self->materialCount; i++)
            NAMEDTABLE_ACQUIRE(g_materialTable, self->materialIds[i], g_dat_00408360);
        RO_CALL(self, RO_SLOT_COPY_TRANSFORM, void (*)(RenderableObject *, RenderableObject *))(
            self, src);
    } else {
        /* the file: the format, the nodes, the materials, the transform,
           the levels */
        Stream_Read(g_fileReader, file, magic, 4, 1);
        Stream_Read(g_fileReader, file, version, 4, 1);
        if (stricmp(magic, "pgi") == 0 || stricmp(magic, "dgi") == 0 ||
            stricmp(magic, "ggi") == 0)
            BIT_OF(self->flags173, 0, 2) = 1;
        if (stricmp(magic, "psg") != 0 && stricmp(magic, "dxg") != 0)
            stricmp(magic, "gcg");                          /* (not used) */
        if (ghost != 0) {
            count = SoultreeObject_LoadNodes(tree, file, nodes);
            self->node.nodeCount = count;
        } else {
            count = SoultreeObject_LoadNodes(&self->node, file, nodes);
        }
        strips = NULL;
        if (BIT_OF(self->flags173, 0, 2)) {
            SplitPath(path, NULL, NULL, fname, NULL);
            fname[strlen(fname) - 2] = '\0';
            strips = StripLibraries_Find(g_stripLibraries, fname);
        }
        RenderableObject_LoadMaterials(self, file);
        RO_CALL(self, RO_SLOT_READ_TRANSFORM, void (*)(RenderableObject *, s64))(
            self, file);
        mem = (SoultreeObject *)Mem_New(0x28, kFile, 420);
        if (mem != NULL)
            mem = (__typeof__(mem))PSXRenderableObjectData_ctor((RenderableObjectData *)mem);
        self->data = (__typeof__(self->data))mem;
        ROD_CALL(self->data, ROD_SLOT_LOAD,
                 void (*)(RenderableObjectData *, s64, struct StripLibrary *))(
            self->data, file, strips);
        self->data->owner = self;
        DataAccess_SetOwner((DataAccess *)g_fileReader, file, self->data);
        File_Close(g_fileReader, file);
    }
    RenderableObject_InitLodTables(self, 439);
    self->boneNodes = (SoultreeObject **)Mem_Alloc(count * 4, kFile, 454);
    memcpy(self->boneNodes, nodes, count * 4);
    BIT_OF(self->flags173, 0, 4) = 0;
    {
        void *g_ = self;

        if (self != NULL)
            g_ = (void *)((u8 *)self + 8);
        return g_;
    }
}

/* 0x001b3530 (8 B) vtable +0xac: nothing (PSXRenderableObject reads its
   transform) */
void RenderableObject_ReadTransform(RenderableObject *self, s64 stream)
{
    (void)self;
    (void)stream;
}

/* 0x001b3540 (8 B) vtable +0xb0: nothing */
void RenderableObject_CopyTransform(RenderableObject *self, RenderableObject *other)
{
    (void)self;
    (void)other;
}

/* 0x001b3550 (984 B) vtable +0xa8: the same from a stream (an embedded
   model of that name; never shared, no strips). Its GameObject part. */
void *RenderableObject_LoadStream(RenderableObject *self, s64 stream, const char *name, s32 ghost, s32 lit)
{
    SoultreeObject *tree, *mem;
    SoultreeObject *nodes[0x100];
    char magic[4], version[4];
    s32 count;

    GameObject_Self(&self->node.go);
    BIT_OF(self->flags173, 0, 0) = lit;
    tree = &self->node;
    RenderableObject_SetName(self, name);
    Stream_Read(g_fileReader, stream, magic, 4, 1);
    Stream_Read(g_fileReader, stream, version, 4, 1);
    if (stricmp(magic, "psg") != 0 && stricmp(magic, "dxg") != 0)
        stricmp(magic, "gcg");                              /* (not used) */
    if (ghost != 0) {
        BIT_OF(self->node.flags151, 0, 1) = 1;
        mem = (SoultreeObject *)Mem_New(0x170, kFile, 510);
        if (mem != NULL)
            mem = (__typeof__(mem))SoultreeObject_ctor(mem, 1);
        tree = (__typeof__(tree))mem;
        SoultreeObject_AddChild(&self->node, mem);
    }
    if (ghost != 0) {
        count = SoultreeObject_LoadNodes(tree, stream, nodes);
        self->node.nodeCount = count;
    } else {
        count = SoultreeObject_LoadNodes(&self->node, stream, nodes);
    }
    RenderableObject_LoadMaterials(self, stream);
    RO_CALL(self, RO_SLOT_READ_TRANSFORM, void (*)(RenderableObject *, s64))(self, stream);
    mem = (SoultreeObject *)Mem_New(0x28, kFile, 541);
    if (mem != NULL)
        mem = (__typeof__(mem))PSXRenderableObjectData_ctor((RenderableObjectData *)mem);
    self->data = (__typeof__(self->data))mem;
    ROD_CALL(self->data, ROD_SLOT_LOAD,
             void (*)(RenderableObjectData *, s64, struct StripLibrary *))(self->data, stream,
                                                                              NULL);
    self->data->owner = self;
    RenderableObject_InitLodTables(self, 552);
    self->boneNodes = (SoultreeObject **)Mem_Alloc(count * 4, kFile, 567);
    memcpy(self->boneNodes, nodes, count * 4);
    BIT_OF(self->flags173, 0, 4) = 0;
    {
        void *g_ = self;

        if (self != NULL)
            g_ = (void *)((u8 *)self + 8);
        return g_;
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00423548 */
static const void *RenderableObjectData_typeinfo_bases[] = { /* 0x00423628 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *RenderableObjectData_typeinfo[2] = { "RenderableObjectData", RenderableObjectData_typeinfo_bases }; /* 0x00423638 */
s64 BaseObject_RefCount(struct BaseObject *);
void *RenderableObjectData_vtable[] = {       /* 0x00454910 */
    (void *)RenderableObjectData_typeinfo, 0, (void *)RenderableObjectData_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)RenderableObjectData_Load,
};
