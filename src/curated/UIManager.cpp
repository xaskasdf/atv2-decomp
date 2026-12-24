/* UIManager.cpp - a front end's manager (0x22fcc0-0x230cef): UIManager,
 * the pages ("<ui dir>ui.bpb", else "ui.dat": "UIBase"'s pages, each made
 * from its "PageFile" by the subclass) and the widgets ("Widgets.Bpb" /
 * ".Dat", made by the global manager), the page shown and its
 * transitions (in, out back, out to another page, out forward). The TU
 * emitted DynamicArray<T *>'s methods, the weak defaults of UIPage's
 * start and transition and UIWidget's owner and shutdown slots.
 */
#include "curated/vu0.h"
#include "curated/ui.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"     /* QuadzillaGame */
#include "curated/texture_cache.h"      /* g_textureCache */
#include "curated/psx_render.h"         /* Mem_*, snprintf, g_renderer, g_materialTable */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a79c0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a79d0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a79e0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a79f0 (not used) */

extern void  MaterialTable_RebuildShaders(NamedTable *self);                    /* 0x001d29c0 */
extern char  g_uiDir[];                         /* 0x00407680 "ui\frontend\" */

static const char kFile[] = "UIManager.cpp";
static const char kArrayFile[] = "DynamicArray.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define TEXCACHE_SLOT_88        0x88

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0022fcc0 (220 B) no pages, no widgets (room for 10); the first Tick
   starts the page in */
UIManager *UIManager_ctor(UIManager *volatile self, int active)
{
    UIManagerView *p;
    UIManager *s;

    GameObject_ctor(&self->base, active);
    self->base.vptr = UIManager_vtable;
    p = self->views;
    do {
        Vec4_Default(&p->a);
        Vec4_Default(&p->b);
        Vec4_Default(&p->c);
        p++;
    } while (p < (s = self)->views + 4);
    DynamicArray_Ptr_ctor(&s->widgets, 10, 100000);
    self->firstTick = 1;
    self->field_34 = 0;
    self->field_140 = 0;
    self->pageCount = 0;
    self->page = NULL;
    self->exitForward = 0;
    self->finished = 0;
    self->field_174 = 0;
    self->state = 0;
    self->transition = 0;
    DynamicArray_Ptr_Fill(&self->widgets, NULL);
    return self;
}

/* 0x0022fda0 (136 B) */
UIManager *UIManager_dtor(UIManager *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = UIManager_vtable;
        if (self->pages != NULL)
            Mem_Free(self->pages, kFile, 66);
        DynamicArray_Ptr_dtor(&self->widgets, -1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0022fe30 (88 B) vtable slot 27: the global manager (the texture cache
   told when the game's flag 0x20 is on) */
UIManager *UIManager_SetGlobal(UIManager *self, UIGlobalManager *global)
{
    self->global = global;
    if (BIT_OF(GAME()->base.base.flags, 0, 5))
        GO_CALL(g_textureCache, TEXCACHE_SLOT_88, void (*)(PSXTextureMapManager *))(g_textureCache);
    return self;
}

/* 0x0022fe90 (96 B) vtable slot 28: page (from 1) shown and started */
void UIManager_StartPage(UIManager *self, s32 page)
{
    self->pageIndex = page;
    self->page = self->pages[page - 1];
    GO_CALL(self->page, UIPAGE_SLOT_SELECT, void (*)(GameObject *))(self->page);
    GO_CALL(self->page, UIPAGE_SLOT_START, void (*)(GameObject *))(self->page);
}

/* 0x0022fef0 (8 B) UIPage's vtable slot 27 (weak): nothing to start */
void UIPage_Start(GameObject *self)
{
}

/* the page's transition started (dir: 1 in, 2 out) */
static inline void UIManager_Transit(UIManager *self, s32 state, s32 dir)
{
    self->state = state;
    self->transition = dir;
    GO_CALL(self->page, UIPAGE_SLOT_TRANSITION, void (*)(GameObject *, s32))(self->page,
                                                                            self->transition);
}

/* 0x0022ff00 (824 B) vtable slot 12: the page's transitions - the first
   in; a page switch (out, then the next in); out back or forward, then
   finished (the subclass told) */
int UIManager_Tick(UIManager *self, float dt)
{
    GameObject *handler;

    if (self->firstTick == 0)
        {
        switch (self->state) {
        case 1:
            GO_CALL(self, UIM_SLOT_SWITCH_PAGE, int (*)(UIManager *, s32))(self, self->nextPage);
            GO_CALL(self->page, UIPAGE_SLOT_START, void (*)(GameObject *))(self->page);
            GO_CALL(self, UIM_SLOT_ON_STATE, void (*)(UIManager *, s32, s32, s32, s32))(
                self, self->state, 1, 0, 0);
            UIManager_Transit(self, 4, 1);
            handler = UIPAGE_HANDLER(self->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 2:
            GO_CALL(self, UIM_SLOT_ON_STATE, void (*)(UIManager *, s32, s32, s32, s32))(
                self, self->state, 1, 0, 0);
            UIManager_Transit(self, 4, 1);
            handler = UIPAGE_HANDLER(self->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 7:
            UIManager_Transit(self, 4, 2);
            break;
        case 6:
            UIManager_Transit(self, 3, 2);
            break;
        case 8:
            UIManager_Transit(self, 5, 2);
            handler = UIPAGE_HANDLER(self->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 3:
            if (GO_CALL(self->page, UIPAGE_SLOT_TRANSITIONED, int (*)(GameObject *))(self->page)) {
                if (self->transition == 2) {
                    handler = UIPAGE_HANDLER(self->page);
                    GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
                    self->state = 9;
                }
                self->transition = 0;
            }
            break;
        case 4:
            if (GO_CALL(self->page, UIPAGE_SLOT_TRANSITIONED, int (*)(GameObject *))(self->page)) {
                if (self->transition == 1) {
                    handler = UIPAGE_HANDLER(self->page);
                    GO_CALL(handler, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(handler);
                    self->state = 0;
                } else if (self->transition == 2) {
                    handler = UIPAGE_HANDLER(self->page);
                    GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
                    self->state = 1;
                }
                self->transition = 0;
            }
            break;
        case 5:
            if (GO_CALL(self->page, UIPAGE_SLOT_TRANSITIONED, int (*)(GameObject *))(self->page)) {
                if (self->transition == 2)
                    self->state = 10;
                self->transition = 0;
            }
            break;
        case 9:
            self->finished = 1;
            self->exitForward = 0;
            break;
        case 10:
            self->exitForward = 1;
            self->finished = 1;
            break;
        }
    }
    else
        {
        self->state = 2;
        self->firstTick = 0;
    }
    if (self->finished != 0)
        GO_CALL(self, UIM_SLOT_ON_FINISHED, void (*)(UIManager *))(self);
    return GameObject_Tick(&self->base, dt);
}

/* 0x00230240 (8 B) UIPage vtable slot 30 (the inline's copy) */
int UIPage_Transitioned(GameObject *self)
{
    return 1;
}

/* 0x00230250 (8 B) UIPage vtable slot 29 (the inline's copy) */
int UIPage_Transition(GameObject *self, s32 dir)
{
    return 1;
}

/* 0x00230260 (140 B) vtable slot 29: the page shown left for page (from
   1). 1 */
int UIManager_SwitchPage(UIManager *self, s32 page)
{
    GameObject *p = self->pages[self->pageIndex - 1];

    GO_CALL(p, UIPAGE_SLOT_DESELECT, void (*)(GameObject *))(p);
    p = self->pages[page - 1];
    GO_CALL(p, UIPAGE_SLOT_SELECT, void (*)(GameObject *))(p);
    self->pageIndex = page;
    self->page = self->pages[self->pageIndex - 1];
    return 1;
}

/* 0x002302f0 (456 B) vtable slot 32: the pages ("UIBase"'s "TotalPages",
   "Page <n>"'s "PageFile"), made by the subclass and left off. 0 without
   the file */
int UIManager_LoadPages(UIManager *self)
{
    char path[0x100];
    char file[0x100];
    char key[0x100];
    ParameterBlock pb;
    s32 i;

    ParameterBlock_ctor(&pb);
    snprintf(path, 0x100, "%sui.bpb", g_uiDir);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        snprintf(path, 0x100, "%sui.dat", g_uiDir);
        if (!ParameterBlock_Open(&pb, path, 0)) {
            ParameterBlock_dtor(&pb, -1);
            return 0;
        }
    }
    ParameterBlock_SelectSection(&pb, "UIBase");
    ParameterBlock_GetInt(&pb, "TotalPages", 0, &self->pageCount);
    self->pages = (GameObject **)Mem_AllocTemp(self->pageCount << 2, kFile, 278);
    for (i = 0; i < self->pageCount; i++) {
        snprintf(key, 0x100, "Page %d", i + 1);
        ParameterBlock_SelectSection(&pb, key);
        ParameterBlock_GetText(&pb, "PageFile", file, 0x100);
        snprintf(path, 0x100, "%s%s", g_uiDir, file);
        self->pages[i] = GO_CALL(self, UIM_SLOT_CREATE_PAGE,
                                 GameObject *(*)(UIManager *, s32, const char *))(self, i + 1, path);
        GO_CALL(self->pages[i], GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(self->pages[i]);
    }
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* 0x002304c0 (128 B) vtable slot 33: the pages made the manager's
   children. 0 at a missing one */
int UIManager_AttachPages(UIManager *self)
{
    s32 i;

    for (i = 0; i < self->pageCount; i++) {
        if (self->pages[i] != NULL)
            GameObject_AddChild(&self->base, self->pages[i], (u32)-1);
        else
            return 0;
    }
    return 1;
}

/* 0x00230540 (8 B) vtable slot 30 */
void UIManager_OnFinished(UIManager *self)
{
}

/* 0x00230550 (8 B) vtable slot 31 */
void UIManager_OnState(UIManager *self, s32 state, s32 a2, s32 a3, s32 a4)
{
}

/* 0x00230560 (580 B) vtable slot 36: the widgets ("<ui dir>Widgets.Bpb",
   else ".Dat": "General"'s "NumberOfWidgets", each "Widget <n>" made by
   the global manager from its "Type"), owned by the manager, readied and
   left off. 0 when one could not be made or without the file */
int UIManager_LoadWidgets(UIManager *self)
{
    char path[0x110];
    ParameterBlock pb;
    GameObject *w;
    s32 ok;
    s32 i;
    s32 k;
    s32 wants;

    ok = 1;
    snprintf(path, 0x100, "%sWidgets.Bpb", g_uiDir);
    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        snprintf(path, 0x100, "%sWidgets.Dat", g_uiDir);
        if (!ParameterBlock_Open(&pb, path, 0)) {
            ParameterBlock_dtor(&pb, -1);
            return 0;
        }
    }
    ParameterBlock_SelectSection(&pb, "General");
    ParameterBlock_GetInt(&pb, "NumberOfWidgets", 0, &self->widgetCount);
    DynamicArray_Ptr_Resize(&self->widgets, self->widgetCount);
    for (i = 0; i < self->widgetCount; i++) {
        snprintf(path, 0x100, "Widget %d", i + 1);
        ParameterBlock_SelectSection(&pb, path);
        ParameterBlock_GetText(&pb, "Type", path, 0x104);
        w = (GameObject *)GO_CALL(self->global, UIGM_SLOT_CREATE_WIDGET,
                    void *(*)(UIGlobalManager *, ParameterBlock *, const char *))(
            self->global, &pb, path);
        if (w != NULL) {
            for (k = 0; k < 4; k++) {
                snprintf(path, 0x100, "WantsJoystickInput%d", k + 1);
                ParameterBlock_GetInt(&pb, path, 0, &wants);
                UIWIDGET_JOYSTICK(w)[k] |= wants;
            }
            GO_CALL(w, UIWIDGET_SLOT_SET_OWNER, void (*)(GameObject *, GameObject *))(w, &self->base);
            GO_CALL(w, UIWIDGET_SLOT_READY, void (*)(GameObject *))(w);
            GO_CALL(w, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(w);
            *DynamicArray_Ptr_At(&self->widgets, i) = w;
        } else {
            *DynamicArray_Ptr_At(&self->widgets, i) = NULL;
            ok = 0;
        }
    }
    ParameterBlock_dtor(&pb, -1);
    return ok;
}

/* 0x002307b0 (8 B) UIWidget vtable slot 29 (the inline's copy): its owner */
void UIWidget_SetOwner(GameObject *self, GameObject *owner)
{
    UIWIDGET_PAGE(self) = owner;
}

/* 0x002307c0 (144 B) vtable slot 37: the widgets (not the global ones)
   made the manager's children. 1 */
int UIManager_AttachWidgets(UIManager *self)
{
    GameObject *w;
    s32 i;

    for (i = 0; i < self->widgetCount; i++) {
        if (*DynamicArray_Ptr_At(&self->widgets, i) == NULL)
            continue;
        w = (GameObject *)*DynamicArray_Ptr_At(&self->widgets, i);
        if (UIWIDGET_GLOBAL(w) == 0)
            GameObject_AddChild(&self->base,
                                (GameObject *)*DynamicArray_Ptr_At(&self->widgets, i), (u32)-1);
    }
    return 1;
}

/* 0x00230850 (152 B) vtable slot 35: the frame finished, the widgets shut
   down. 1 */
int UIManager_Shutdown(UIManager *self)
{
    GameObject *w;
    s32 i;

    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    for (i = 0; i < self->widgetCount; i++) {
        w = (GameObject *)*DynamicArray_Ptr_At(&self->widgets, i);
        GO_CALL(w, UIWIDGET_SLOT_SHUTDOWN, int (*)(GameObject *))(w);
    }
    return 1;
}

/* 0x002308f0 (8 B) UIWidget vtable slot 42 (the inline's copy) */
int UIWidget_Shutdown(GameObject *self)
{
    return 1;
}

/* 0x00230900 (56 B) vtable slot 38: the materials and textures referenced
   loaded, the shaders made again */
void UIManager_LoadMaterials(UIManager *self)
{
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    MaterialTable_RebuildShaders(g_materialTable);
}

/* 0x00230940 (92 B) vtable slot 39: a widget added (a child) */
void UIManager_AddWidget(UIManager *self, GameObject *widget)
{
    if (widget != NULL) {
        *DynamicArray_Ptr_At(&self->widgets, self->widgetCount) = widget;
        self->widgetCount++;
        GameObject_AddChild(&self->base, widget, (u32)-1);
    }
}

/* ---- DynamicArray<T *> (DynamicArray.h; the TU's copies) ---- */

/* 0x002309a0 (92 B) */
DynamicArray *DynamicArray_Ptr_ctor(DynamicArray *self, s32 capacity, s32 growBy)
{
    self->hasFill = 0;
    self->capacity = capacity;
    self->growBy = growBy;
    self->count = 0;
    if (!(self->capacity < 1))
        self->items = (void **)Mem_Alloc(self->capacity << 2, kArrayFile, 55);
    else
        self->items = NULL;
    return self;
}

/* 0x00230a00 (96 B) */
DynamicArray *DynamicArray_Ptr_dtor(DynamicArray *self, short flag)
{
    if (self != NULL) {
        if (self->items != NULL)
            Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00230a60 (104 B) item i's slot, the array grown (to twice i + 1) as
   needed */
void **DynamicArray_Ptr_At(DynamicArray *self, s32 i)
{
    if (i >= self->capacity)
        DynamicArray_Ptr_Resize(self, (i + 1) * 2);
    if (i + 1 > self->count)
        self->count = i + 1;
    return &self->items[i];
}

/* 0x00230ad0 (480 B) n slots (the items kept, the new ones filled). 0
   for none or out of memory */
int DynamicArray_Ptr_Resize(DynamicArray *self, s32 n)
{
    void **old;
    s32 keep;
    s32 i;

    if (n < 1)
        return 0;
    if (n < self->capacity)
        self->count = n - 1;
    old = self->items;
    self->items = (void **)Mem_Alloc(n << 2, kArrayFile, 75);
    if (self->items == NULL)
        return 0;
    keep = self->capacity;
    keep = (keep < n) ? keep : n;
    for (i = 0; i < keep; i++)
        self->items[i] = old[i];
    i = self->capacity;
    if (i < keep && self->hasFill != 0) {
        for (; i < keep; i++)
            self->items[i] = self->fill;
    }
    Mem_FreeUntagged(old);
    self->capacity = n;
    return 1;
}

/* 0x00230cb0 (64 B) every slot value, the new ones too */
void DynamicArray_Ptr_Fill(DynamicArray *self, void *value)
{
    s32 i;

    for (i = 0; i < self->capacity; i++)
        self->items[i] = value;
    self->fill = value;
    self->hasFill = 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042dc48 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042dc60 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042dc70 */
static const void *UIManager_typeinfo_bases[] = {            /* 0x0042dc80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIManager_typeinfo[2] = { "UIManager", UIManager_typeinfo_bases };           /* 0x0042dc98 */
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
void *UIManager_vtable[] = {                  /* 0x00458240 */
    (void *)UIManager_typeinfo, 0, (void *)UIManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)UIManager_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIManager_SetGlobal, (void *)UIManager_StartPage,
    (void *)UIManager_SwitchPage, (void *)UIManager_OnFinished, (void *)UIManager_OnState,
    (void *)UIManager_LoadPages, (void *)UIManager_AttachPages, 0, (void *)UIManager_Shutdown,
    (void *)UIManager_LoadWidgets, (void *)UIManager_AttachWidgets, (void *)UIManager_LoadMaterials,
    (void *)UIManager_AddWidget,
};
