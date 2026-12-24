/* UIWidgetEventHandler.cpp - the front end's key dispatch (0x234770-0x234ecf):
 * UIWidgetEventHandler, each pad's list of the widgets wanting its keys
 * ("WantsJoystickInput<n>"); a key mapped to one of the menu codes
 * (0x23 .. 0x32) goes to the pad's focused widgets, then to the page.
 */
#include "curated/ui.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_control.h"        /* ControlEvent */
#include "curated/psx_render.h"         /* Mem_*, g_renderer */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7a80 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7a90 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7aa0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7ab0 (not used) */

extern int   ControlBinding_IsMapped(s32 action, s32 kind, const struct ControlBinding *b,
                                     u32 modifiers);                            /* 0x00121cb0 */

static const char kFile[] = "UIWidgetEventHandler.cpp";

#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)

/* 0x00234770 (56 B) no lists yet */
UIWidgetEventHandler *UIWidgetEventHandler_ctor(UIWidgetEventHandler *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = UIWidgetEventHandler_vtable;
    self->pads = NULL;
    return self;
}

/* 0x002347b0 (224 B) the pads' lists freed */
UIWidgetEventHandler *UIWidgetEventHandler_dtor(UIWidgetEventHandler *self, short flag)
{
    UIKeyList *list;
    UIKeyNode *n;
    UIKeyNode *next;
    s32 i;

    if (self != NULL) {
        self->base.vptr = UIWidgetEventHandler_vtable;
        for (i = 0; i < 4; i++) {
            list = self->pads[i];
            for (n = list->head; n != NULL; ) {
                next = n;
                n = n->next;
                Mem_Delete(next);
            }
            Mem_Delete(list);
        }
        Mem_FreeUntagged(self->pads);
        self->pads = NULL;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00234890 (172 B) the page's and its manager's; four empty lists */
UIWidgetEventHandler *UIWidgetEventHandler_Init(UIWidgetEventHandler *self, struct UIPage *page,
                                                struct UIManager *manager)
{
    s32 i;

    self->page = page;
    self->manager = manager;
    self->pads = (UIKeyList **)Mem_Alloc(0x10, kFile, 59);
    for (i = 0; i < 4; i++) {
        self->pads[i] = (UIKeyList *)Mem_New(8, kFile, 63);
        self->pads[i]->tail = NULL;
        self->pads[i]->head = NULL;
    }
    return self;
}

/* 0x00234940 (240 B) widget listed for each pad it wants the keys of */
void UIWidgetEventHandler_AddWidget(UIWidgetEventHandler *self, GameObject *widget)
{
    UIKeyList *list;
    UIKeyNode *n;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (UIWIDGET_JOYSTICK(widget)[i] == 0)
            continue;
        list = self->pads[i];
        if (list->head == NULL) {
            list->head = (UIKeyNode *)Mem_New(0xc, kFile, 85);
            n = list->head;
            n->widget = widget;
            n->next = NULL;
            n->active = 0;
            list->tail = n;
        } else {
            list->tail->next = (UIKeyNode *)Mem_New(0xc, kFile, 93);
            list->tail = list->tail->next;
            list->tail->widget = widget;
            list->tail->active = 0;
            list->tail->next = NULL;
        }
    }
}

/* 0x00234a30 (376 B) vtable slot 23: a menu key (with the page taking
   input) to the pad's widgets focused now, then the page; then the
   object's */
int UIWidgetEventHandler_KeyDown(UIWidgetEventHandler *self, struct ControlEvent *ev, s32 a2)
{
    UIKeyList *list;
    UIKeyNode *n;
    GameObject *page;
    s32 pad;
    s32 key;

    pad = 0;
    key = 0;
    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    if (GO_CALL(self, UIWEH_SLOT_MAP_KEY,
                int (*)(UIWidgetEventHandler *, struct ControlEvent *, s32, s32 *, s32 *))(
            self, ev, a2, &pad, &key) &&
        ((UIPage *)self->manager->page)->acceptsInput != 0) {
        list = self->pads[pad];
        for (n = list->head; n != NULL; n = n->next) {
            if (!(UIWIDGET_FOCUSED(n->widget) == 0))
        n->active = 1;
    else
        n->active = 0;
        }
        for (n = list->head; n != NULL; n = n->next) {
            if (n->active != 0)
                GO_CALL(n->widget, UIWIDGET_SLOT_KEY,
                        void (*)(GameObject *, struct ControlEvent *, s32, s32, s32))(
                    n->widget, ev, a2, pad, key);
        }
        page = self->manager->page;
        GO_CALL(page, UIPAGE_SLOT_KEY, void (*)(GameObject *, s32, s32))(page, pad, key);
    }
    return GameObject_KeyDown(&self->base, (s32)ev, a2);
}

/* one key code tried (MapKey tries 0x23 .. 0x32 in one else-if chain) */
#define MAPKEY_IS(c) ControlBinding_IsMapped((c), 2, (const struct ControlBinding *)ev, 0x80000000)

/* 0x00234bb0 (792 B) vtable slot 27: the event's menu code (the first of
   0x23 .. 0x32 it is bound to) and its pad. 0 for none */
int UIWidgetEventHandler_MapKey(UIWidgetEventHandler *self, struct ControlEvent *ev, s32 a2,
                                s32 *pad, s32 *key)
{
    s32 found = 1;

    *pad = 0;
    *key = 0;
    if (MAPKEY_IS(0x23)) {
        *pad = ev->device;
        *key = 0x23;
    } else if (MAPKEY_IS(0x24)) {
        *pad = ev->device;
        *key = 0x24;
    } else if (MAPKEY_IS(0x25)) {
        *pad = ev->device;
        *key = 0x25;
    } else if (MAPKEY_IS(0x26)) {
        *pad = ev->device;
        *key = 0x26;
    } else if (MAPKEY_IS(0x27)) {
        *pad = ev->device;
        *key = 0x27;
    } else if (MAPKEY_IS(0x28)) {
        *pad = ev->device;
        *key = 0x28;
    } else if (MAPKEY_IS(0x29)) {
        *pad = ev->device;
        *key = 0x29;
    } else if (MAPKEY_IS(0x2a)) {
        *pad = ev->device;
        *key = 0x2a;
    } else if (MAPKEY_IS(0x2b)) {
        *pad = ev->device;
        *key = 0x2b;
    } else if (MAPKEY_IS(0x2c)) {
        *pad = ev->device;
        *key = 0x2c;
    } else if (MAPKEY_IS(0x2d)) {
        *pad = ev->device;
        *key = 0x2d;
    } else if (MAPKEY_IS(0x2e)) {
        *pad = ev->device;
        *key = 0x2e;
    } else if (MAPKEY_IS(0x2f)) {
        *pad = ev->device;
        *key = 0x2f;
    } else if (MAPKEY_IS(0x30)) {
        *pad = ev->device;
        *key = 0x30;
    } else if (MAPKEY_IS(0x31)) {
        *pad = ev->device;
        *key = 0x31;
    } else if (MAPKEY_IS(0x32)) {
        *pad = ev->device;
        *key = 0x32;
    } else {
        found = 0;
    }
    return found;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042df98 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042dfb0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042dfc0 */
static const void *UIWidgetEventHandler_typeinfo_bases[] = { /* 0x0042dfd0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIWidgetEventHandler_typeinfo[2] = { "UIWidgetEventHandler", UIWidgetEventHandler_typeinfo_bases }; /* 0x0042dfe8 */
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
void *UIWidgetEventHandler_vtable[] = {       /* 0x004584b0 */
    (void *)UIWidgetEventHandler_typeinfo, 0, (void *)UIWidgetEventHandler_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)UIWidgetEventHandler_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIWidgetEventHandler_MapKey,
};
