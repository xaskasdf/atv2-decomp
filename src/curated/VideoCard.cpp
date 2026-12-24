/* VideoCard.cpp - curated reconstruction of TU "VideoCard.cpp"
 * (0x16d840-0x16dcc7; only ContainerList.h's asserts, at 0x420410):
 * VideoCard (vtable 0x453160, no base), the base of PSXVideoCard
 * (g_videoCard), with the list of VideoPreFlipObjects it calls before each
 * flip, and VideoPreFlipObject (vtable 0x453190), which joins that list
 * while it lives. The ContainerList<VideoPreFlipObject*> copies close the
 * TU. TypeRegistry.cpp ends before it; VisibilityQuadTree.cpp follows at
 * 0x16dcd0.
 *
 * Slots 1 and 10 of VideoCard (0x16d990, 0x16da70) are empty; the other
 * slots are pure. Checked against the disassembly.
 */
#include "curated/game_object.h"              /* ContainerList */
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"                /* Mem_*, memcpy, g_videoCard */
#include "curated/psx_video_card.h"

/* a statistic (peaks held 5000 ms) nothing reads: the static initializer 0x0044d260 builds it */
struct PeakStat {
    u32         time;
    s32         peak;
    u32         holdMs;
    u32         pad;
    PeakStat(u32 holdMs);                        /* PeakStat_ctor (config/symbol_aliases.csv) */
};
static PeakStat s_unusedStat(5000);              /* 0x0048a1e8 */

void VideoCard_AddPreFlip(VideoCard *self, VideoPreFlipObject *obj);
void VideoCard_RemovePreFlip(VideoCard *self, VideoPreFlipObject *obj);
ContainerList *ContainerList_VideoPreFlipObject_ctor(ContainerList *self);
int ContainerList_VideoPreFlipObject_Init(ContainerList *self, s32 capacity, s32 growBy);
int ContainerList_VideoPreFlipObject_Add(ContainerList *self, VideoPreFlipObject *item);
int ContainerList_VideoPreFlipObject_Remove(ContainerList *self, VideoPreFlipObject *item);
int ContainerList_VideoPreFlipObject_Grow(ContainerList *self, s32 capacity);

static const char kListFile[] = "ContainerList.h";

/* 0x0016d840 (64 B) VideoPreFlipObject::VideoPreFlipObject: joins the
   video card's list */
VideoPreFlipObject *VideoPreFlipObject_ctor(VideoPreFlipObject *self)
{
    self->vptr = VideoPreFlipObject_vtable;
    VideoCard_AddPreFlip(&g_videoCard->base, self);
    return self;
}

/* 0x0016d880 (104 B) VideoPreFlipObject::~VideoPreFlipObject (slot 0) */
VideoPreFlipObject *VideoPreFlipObject_dtor(VideoPreFlipObject *self, short flag)
{
    if (self != NULL) {
        self->vptr = VideoPreFlipObject_vtable;
        VideoCard_RemovePreFlip(&g_videoCard->base, self);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016d8f0 (160 B) VideoCard::VideoCard */
VideoCard *VideoCard_ctor(VideoCard *volatile self)
{
    self->vptr = VideoCard_vtable;
    ContainerList_VideoPreFlipObject_ctor(&self->preFlip);
    self->width = 0;
    self->height = 0;
    self->bpp = 0;
    self->field_4 = 0;
    self->frame = 0;
    self->field_c = 0;
    self->vramSize = 0;
    self->field_24 = 0;
    ContainerList_VideoPreFlipObject_Init(&self->preFlip, 1, 1);
    self->field_10 = 2;
    self->field_14 = 2;
    return self;
}

/* 0x0016d990 (8 B, missing from the catalog) vtable slot 1: nothing */
void VideoCard_virtual_1(VideoCard *self)
{
}

/* 0x0016d9a0 (124 B) VideoCard::~VideoCard (slot 0): slot 1 first */
VideoCard *VideoCard_dtor(VideoCard *self, short flag)
{
    if (self != NULL) {
        self->vptr = VideoCard_vtable;
        VIRTUAL_CALL(self, vptr, 0x0c, void (*)(VideoCard *))(self);
        if (&self->preFlip != NULL)                         /* ~ContainerList (inlined) */
            Mem_FreeUntagged(self->preFlip.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0016da20 (8 B) */
void VideoCard_AddPreFlip(VideoCard *self, VideoPreFlipObject *obj)
{
    ContainerList_VideoPreFlipObject_Add(&self->preFlip, obj);
}

/* 0x0016da30 (8 B) */
void VideoCard_RemovePreFlip(VideoCard *self, VideoPreFlipObject *obj)
{
    ContainerList_VideoPreFlipObject_Remove(&self->preFlip, obj);
}

/* 0x0016da40 (24 B) field_10 = 1, and field_14 too when both */
void VideoCard_0016da40(VideoCard *self, s32 both)
{
    self->field_10 = 1;
    if (both)
        self->field_14 = 1;
}

/* 0x0016da60 (12 B) field_10 back to field_14 */
void VideoCard_0016da60(VideoCard *self)
{
    self->field_10 = self->field_14;
}

/* 0x0016da70 (8 B, missing from the catalog) vtable slot 10: nothing */
void VideoCard_virtual_10(VideoCard *self)
{
}

/* ======================================== ContainerList<T*> (ContainerList.h) */

/* 0x0016da80 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_VideoPreFlipObject_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x0016dab0 (124 B) allocates capacity slots */
int ContainerList_VideoPreFlipObject_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x0016db30 (124 B) appends, growing by growBy */
int ContainerList_VideoPreFlipObject_Add(ContainerList *self, VideoPreFlipObject *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_VideoPreFlipObject_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x0016dbb0 (124 B) takes item out, the last one taking its place */
int ContainerList_VideoPreFlipObject_Remove(ContainerList *self, VideoPreFlipObject *item)
{
    s32 i;

    if (self->count <= 0)
        return 0;
    for (i = 0; i < self->count; i++) {
        if (self->items[i] == item) {
            self->items[i] = self->items[self->count - 1];
            self->count--;
            return 1;
        }
    }
    return 0;
}

/* 0x0016dc30 (152 B) at least capacity slots (the items are copied over) */
int ContainerList_VideoPreFlipObject_Grow(ContainerList *self, s32 capacity)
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
static const void *VideoCard_typeinfo[2] = { "VideoCard", 0 };           /* 0x004203e8 */
static const void *VideoPreFlipObject_typeinfo[2] = { "VideoPreFlipObject", 0 };  /* 0x00420408 */
void *VideoCard_vtable[] = {                  /* 0x00453160 */
    (void *)VideoCard_typeinfo, 0, (void *)VideoCard_dtor, (void *)VideoCard_virtual_1, 0, 0, 0, 0, 0, 0,
    (void *)VideoCard_virtual_10,
};
void *VideoPreFlipObject_vtable[] = {         /* 0x00453190 */
    (void *)VideoPreFlipObject_typeinfo, 0, (void *)VideoPreFlipObject_dtor,
};
