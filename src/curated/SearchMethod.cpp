/* SearchMethod.cpp - curated reconstruction of TU "SearchMethod.cpp"
 * (0x1a20c0-0x1a262f, asserts only in ContainerList.h): SearchMethod
 * (vtable 0x454070 : BaseObject, 0x30 B; see curated/quadtree.h), the base
 * of the spatial searches, and its ContainerList<GameObject*> copy.
 * SnowParticleEmitter.cpp ends before it; SearchNode.cpp follows at
 * 0x1a2630.
 *
 * A search hands back SearchableObject pointers. Collect keeps those to
 * draw: soultree nodes (their GameObject at +0x8) that are active and
 * drawable after preparing their geometry, and searchable game objects
 * (their GameObject 0x30 before) likewise; it then waits for the frame.
 * Render draws what Collect kept.
 *
 * Checked against the disassembly.
 */
#include "curated/quadtree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/soultree.h"                   /* SoultreeNode */
#include "curated/psx_render.h"                 /* g_renderer, Mem_*, memset, memcpy */

static const char kListFile[] = "ContainerList.h";

/* SearchableObject.flags (+0x3) */
#define SO_PLACED               0x01    /* in a search space */
#define SO_DRAWN                0x02    /* a searchable game object that draws */
#define SO_HIDDEN               0x04

/* a result: bit 1 marks an entry that is not an object, bit 0 is a mark */
#define RESULT_NOT_OBJECT       0x2
#define RESULT_MARK             0x1

ContainerList *ContainerList_GameObject_ctor(ContainerList *self);
int   ContainerList_GameObject_Init(ContainerList *self, s32 capacity, s32 growBy);
int   ContainerList_GameObject_Add(ContainerList *self, GameObject *item);
GameObject *ContainerList_GameObject_Get(ContainerList *self, s32 i);
void  ContainerList_GameObject_Clear(ContainerList *self);
int   ContainerList_GameObject_Grow(ContainerList *self, s32 capacity);

/* 0x001a20c0 (148 B) */
SearchMethod *SearchMethod_ctor(SearchMethod *volatile self)
{
    BaseObject_ctor(self);
    self->vptr = SearchMethod_vtable;
    ContainerList_GameObject_ctor(&self->drawList);
    self->field_10 = 0;
    ContainerList_GameObject_Init(&self->drawList, 30, 30);
    self->soultreeType = TypeRegistry_GetId(g_typeRegistry, "SoultreeObject");
    self->searchableType = TypeRegistry_GetId(g_typeRegistry, "SearchableGameObject");
    return self;
}

/* 0x001a2160 (116 B) vtable slot 0 */
SearchMethod *SearchMethod_dtor(SearchMethod *self, short flag)
{
    if (self != NULL) {
        self->vptr = SearchMethod_vtable;
        if (&self->drawList != NULL)                            /* ~ContainerList (inlined) */
            Mem_FreeUntagged(self->drawList.items);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a21e0 (424 B): the drawable objects of the results into drawList
   (each prepares its geometry first); then the frame is waited for */
void SearchMethod_Collect(SearchMethod *self, void **results, s32 *count)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00498540, guarded */
    u32 entry;
    s32 i;
    SearchableObject *obj;
    GameObject *go;

    (void)s_unused;
    ContainerList_GameObject_Clear(&self->drawList);
    for (i = 0; i < *count; i++) {
        entry = (u32)results[i];
        if (entry & RESULT_NOT_OBJECT)
            continue;
        obj = (SearchableObject *)(entry & ~RESULT_MARK);
        if (!(obj->flags & SO_PLACED) || (BIT_OF(obj->flags, 0, 2)))
            continue;
        if (obj->field_2 == self->soultreeType) {
            if (!(((SoultreeNode *)obj)->go.flags & GOFLAG_ACTIVE))
                continue;
            VIRTUAL_CALL(&((SoultreeNode *)obj)->go, vptr, GO_SLOT_PREPARE_GEOM, void (*)(GameObject *))(&((SoultreeNode *)obj)->go);
            if (!(((SoultreeNode *)obj)->flags151 & 1))
                continue;
            ContainerList_GameObject_Add(&self->drawList, UPCAST_M((SoultreeNode *)obj, go));
        } else if (obj->field_2 == self->searchableType) {
            go = (GameObject *)DOWNCASTV(0x30, obj);
            if (!(go->flags & GOFLAG_ACTIVE))
                continue;
            VIRTUAL_CALL(go, vptr, GO_SLOT_PREPARE_GEOM, void (*)(GameObject *))(go);
            if (!(BIT_OF(obj->flags, 0, 1)))
                continue;
            ContainerList_GameObject_Add(&self->drawList, go);
        }
    }
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 0);
}

/* 0x001a2390 (92 B): Render3D (GameObject slot 16) of each kept object;
   results and count are not read */
void SearchMethod_Render(SearchMethod *self, void **results, s32 count)
{
    GameObject *go;
    s32 i;

    (void)results;
    (void)count;
    for (i = 0; i < self->drawList.count; i++) {
        go = ContainerList_GameObject_Get(&self->drawList, i);
        VIRTUAL_CALL(go, vptr, GO_SLOT_RENDER3D, void (*)(GameObject *))(go);
    }
}

/* 0x001a23f0 (8 B) vtable slot 8: nothing */
void SearchMethod_virtual_8(SearchMethod *self)
{
    (void)self;
}

/* ======================================== ContainerList<T*> (ContainerList.h) */

/* 0x001a2400 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_GameObject_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x001a2430 (124 B) allocates capacity slots */
int ContainerList_GameObject_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x001a24b0 (124 B) appends, growing by growBy */
int ContainerList_GameObject_Add(ContainerList *self, GameObject *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_GameObject_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x001a2530 (20 B) the i-th item */
GameObject *ContainerList_GameObject_Get(ContainerList *self, s32 i)
{
    return (GameObject *)self->items[i];
}

/* 0x001a2550 (56 B) empties it (the slots zeroed) */
void ContainerList_GameObject_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count * 4);
    self->count = 0;
}

/* 0x001a2590 (152 B) at least capacity slots (the items are copied over) */
int ContainerList_GameObject_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00421fb8 */
static const void *SearchMethod_typeinfo_bases[] = {         /* 0x00421fc0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *SearchMethod_typeinfo[2] = { "SearchMethod", SearchMethod_typeinfo_bases };        /* 0x00421fd0 */
s64 BaseObject_RefCount(struct BaseObject *);
void SearchMethod_Cull(struct QuadTree *);
void SearchMethod_Draw(struct QuadTree *);
void *SearchMethod_vtable[] = {               /* 0x00454070 */
    (void *)SearchMethod_typeinfo, 0, (void *)SearchMethod_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, 0, 0, 0, 0, (void *)SearchMethod_virtual_8, 0, 0,
    0, 0, 0, 0, (void *)SearchMethod_Cull, (void *)SearchMethod_Draw,
};
