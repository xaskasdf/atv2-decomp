/* UIGroup.cpp - the front end's controls (0x230cf0-0x23296f; our name,
 * the TU has no assert of its own): UIGroup, a ring of UIControls (the
 * selection moved along it, by steps or a grid's columns) and other
 * controls outside it; UIControl, the widgets a control drives together
 * (focus, enable, activate). The TU emitted a DynamicArray<T *> copy (the
 * groups' other controls) and UIWidget's slot 38 default.
 */
#include "curated/ui.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_* */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7a00 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7a10 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7a20 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7a30 (not used) */


static const char kArrayFile[] = "DynamicArray.h";

#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)

/* the ring's next and previous controls */
#define NEXT(c)                 ((c)->next)
#define PREV(c)                 ((c)->prev)

/* 0x00230cf0 (152 B) no controls; the ring wraps */
UIGroup *UIGroup_ctor(UIGroup *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = UIGroup_vtable;
    DynamicArray_Group_ctor(&self->others, 10, 100000);
    self->keepEnabled = 1;
    self->selected = NULL;
    self->controlCount = 0;
    self->selIndex = 0;
    self->otherCount = 0;
    self->disabledAll = 0;
    self->controls = NULL;
    DynamicArray_Group_Fill(&self->others, NULL);
    return self;
}

/* 0x00230d90 (124 B) the controls released */
UIGroup *UIGroup_dtor(UIGroup *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = UIGroup_vtable;
        UIGroup_RemoveControls(self);
        UIGroup_ReleaseOthers(self);
        DynamicArray_Group_dtor(&self->others, -1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

#define OTHER(self, i)          ((UIControl *)*DynamicArray_Group_At(&(self)->others, (i)))

/* 0x00230e10 (124 B) every control's widgets activated */
void UIGroup_ActivateAll(UIGroup *self)
{
    UIControl *c;
    s32 i;

    if ((c = self->controls) != NULL) {
        do {
            UIControl_ActivateWidgets(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++)
        UIControl_ActivateWidgets(OTHER(self, i));
}

/* 0x00230e90 (124 B) every control's widgets deactivated */
void UIGroup_DeactivateAll(UIGroup *self)
{
    UIControl *c;
    s32 i;

    if ((c = self->controls) != NULL) {
        do {
            UIControl_DeactivateWidgets(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++)
        UIControl_DeactivateWidgets(OTHER(self, i));
}

/* 0x00230f10 (132 B) every control enabled */
void UIGroup_EnableAll(UIGroup *self)
{
    UIControl *c;
    s32 i;

    self->disabledAll = 0;
    if ((c = self->controls) != NULL) {
        do {
            UIControl_Enable(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++)
        UIControl_Enable(OTHER(self, i));
}

/* 0x00230fa0 (132 B) every control disabled */
void UIGroup_DisableAll(UIGroup *self)
{
    UIControl *c;
    s32 i;

    self->disabledAll = 1;
    if ((c = self->controls) != NULL) {
        do {
            UIControl_Disable(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++)
        UIControl_Disable(OTHER(self, i));
}

/* 0x00231030 (148 B) vtable slot 7: the controls' trees activated, then
   the group's */
void UIGroup_ActivateTree(UIGroup *self)
{
    UIControl *c;
    s32 i;

    if ((c = self->controls) != NULL) {
        do {
            GO_CALL(c, GO_SLOT_ACTIVATE_TREE, void (*)(UIControl *))(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++)
        GO_CALL(OTHER(self, i), GO_SLOT_ACTIVATE_TREE, void (*)(UIControl *))(OTHER(self, i));
    GameObject_ActivateTree(&self->base);
}

/* 0x002310d0 (148 B) vtable slot 5: the controls' trees deactivated, then
   the group's */
void UIGroup_DeactivateTree(UIGroup *self)
{
    UIControl *c;
    s32 i;

    if ((c = self->controls) != NULL) {
        do {
            GO_CALL(c, GO_SLOT_DEACTIVATE_TREE, void (*)(UIControl *))(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++)
        GO_CALL(OTHER(self, i), GO_SLOT_DEACTIVATE_TREE, void (*)(UIControl *))(OTHER(self, i));
    GameObject_DeactivateTree(&self->base);
}

/* 0x00231170 (84 B) the other controls focused */
void UIGroup_FocusOthers(UIGroup *self)
{
    s32 i;

    for (i = 0; i < self->otherCount; i++)
        UIControl_Focus(OTHER(self, i));
}

/* 0x002311d0 (216 B) the others unfocused; the ring unfocused (or, when it
   wraps, pressed) */
void UIGroup_Refresh(UIGroup *self)
{
    UIControl *c = self->controls;
    s32 i;

    for (i = 0; i < self->otherCount; i++) {
        if (OTHER(self, i) != NULL)
            UIControl_Unfocus(OTHER(self, i));
    }
    if (self->keepEnabled == 0) {
        if (c != NULL) {
            do {
                UIControl_Unfocus(c);
                c = NEXT(c);
            } while (c != self->controls);
        }
    } else if (c != NULL) {
        do {
            UIControl_Press(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
}

/* 0x002312b0 (128 B) the control index selected: the others unfocused, it
   focused */
void UIGroup_Select(UIGroup *self, s32 index)
{
    UIControl *c;

    if (self->controlCount != 0) {
        self->selIndex = index;
        self->selected = UIGroup_Find(self, index);
        if ((c = self->controls) != NULL) {
            do {
                if (c != self->selected)
                    UIControl_Unfocus(c);
                c = NEXT(c);
            } while (c != self->controls);
        }
        if (self->selected != NULL)
            UIControl_Focus(self->selected);
    }
}

/* 0x00231330 (168 B) every control enabled for enabled */
void UIGroup_SetEnabled(UIGroup *self, s32 enabled)
{
    UIControl *c;
    s32 i;

    self->enabled = enabled;
    if ((c = self->controls) != NULL) {
        do {
            UIControl_SetEnabled(c, enabled);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++) {
        if (OTHER(self, i) != NULL)
            UIControl_SetEnabled(OTHER(self, i), enabled);
    }
}

/* 0x002313e0 (196 B) the next enabled control selected */
s32 UIGroup_Next(UIGroup *self, UIControl **out)
{
    UIControl *c;
    s32 steps = 0;

    if (self->controlCount == 0)
        return 0;
    c = self->selected;
    if (c != NULL) {
        UIControl_Unfocus(c);
        do {
            c = NEXT(c);
            steps++;
            if (c->enabled != 0)
                break;
        } while (c != self->selected);
        if (self->selected == c)
            steps = 0;
        self->selected = c;
        self->selIndex = self->selected->index;
    }
    if (out != NULL)
        *out = self->selected;
    else
        UIControl_Focus(self->selected);
    return steps;
}

/* 0x002314b0 (196 B) the previous enabled control selected */
s32 UIGroup_Prev(UIGroup *self, UIControl **out)
{
    UIControl *c;
    s32 steps = 0;

    if (self->controlCount == 0)
        return 0;
    c = self->selected;
    if (c != NULL) {
        UIControl_Unfocus(c);
        do {
            c = PREV(c);
            steps++;
            if (c->enabled != 0)
                break;
        } while (c != self->selected);
        if (self->selected == c)
            steps = 0;
        self->selected = c;
        self->selIndex = self->selected->index;
    }
    if (out != NULL)
        *out = self->selected;
    else
        UIControl_Focus(self->selected);
    return steps;
}

/* 0x00231580 (112 B) the control index selected (focused when enabled) */
void UIGroup_SelectIndex(UIGroup *self, s32 index)
{
    if (self->selected != NULL)
        UIControl_Unfocus(self->selected);
    self->selIndex = index;
    self->selected = UIGroup_Find(self, index);
    if (self->selected != NULL && self->selected->enabled != 0)
        UIControl_Focus(self->selected);
}

/* 0x002315f0 (108 B) control selected (focused when enabled) */
void UIGroup_SelectControl(UIGroup *self, UIControl *control)
{
    if (self->selected != NULL)
        UIControl_Unfocus(self->selected);
    self->selected = control;
    self->selIndex = self->selected->index;
    if (self->selected != NULL && self->selected->enabled != 0)
        UIControl_Focus(self->selected);
}

/* 0x00231660 (436 B) the selection to the right in a grid of columns
   (wrapping within its row; when the row has no other, the next rows'
   same column) */
void UIGroup_Right(UIGroup *self, s32 columns)
{
    s32 start;
    s32 row;
    s32 col;
    s32 first;

    if (self->selected != NULL)
        UIControl_Unfocus(self->selected);
    start = self->selIndex;
    do {
        self->selIndex++;
        if (self->selIndex % columns == 1)
            self->selIndex -= columns;
        self->selected = UIGroup_Find(self, self->selIndex);
    } while (self->selected == NULL || self->selected->enabled == 0);
    if (self->selIndex == start) {
        col = self->selIndex % columns;
        do {
            self->selIndex++;
            row = self->selIndex % columns;
            if (row == 1)
                self->selIndex -= columns;
            if (row == col)
                break;
            first = self->selIndex;
            do {
                row = self->selIndex + columns;
                if (self->controlCount < row)
                    self->selIndex = row - self->controlCount;
                else
                    self->selIndex = row;
                self->selected = UIGroup_Find(self, self->selIndex);
            } while (first != self->selIndex &&
                     (self->selected == NULL || self->selected->enabled == 0));
        } while (first == self->selIndex);
        if (row == col) {
            self->selIndex = start;
            self->selected = UIGroup_Find(self, self->selIndex);
        }
    }
    if (self->selected != NULL)
        UIControl_Focus(self->selected);
}

/* 0x00231820 (436 B) the selection to the left (as Right, backward) */
void UIGroup_Left(UIGroup *self, s32 columns)
{
    s32 start;
    s32 row;
    s32 col;
    s32 first;

    if (self->selected != NULL)
        UIControl_Unfocus(self->selected);
    start = self->selIndex;
    do {
        self->selIndex--;
        if (self->selIndex % columns == 0)
            self->selIndex += columns;
        self->selected = UIGroup_Find(self, self->selIndex);
    } while (self->selected == NULL || self->selected->enabled == 0);
    if (self->selIndex == start) {
        col = self->selIndex % columns;
        do {
            self->selIndex--;
            row = self->selIndex % columns;
            if (row == 0)
                self->selIndex += columns;
            if (row == col)
                break;
            first = self->selIndex;
            do {
                row = self->selIndex + columns;
                if (self->controlCount < row)
                    self->selIndex = row - self->controlCount;
                else
                    self->selIndex = row;
                self->selected = UIGroup_Find(self, self->selIndex);
            } while (first != self->selIndex &&
                     (self->selected == NULL || self->selected->enabled == 0));
        } while (first == self->selIndex);
        if (row == col) {
            self->selIndex = start;
            self->selected = UIGroup_Find(self, self->selIndex);
        }
    }
    if (self->selected != NULL)
        UIControl_Focus(self->selected);
}

/* the selection moved n controls along the ring (to an enabled one) */
static inline void UIGroup_Move(UIGroup *self, s32 n, int forward)
{
    s32 i;
    UIControl *c;

    if (self->controlCount != 0) {
        c = self->selected;
        if (c != NULL) {
            UIControl_Unfocus(c);
            do {
                for (i = 0; i < n; i++)
                    c = forward ? NEXT(c) : PREV(c);
            } while (c->enabled == 0 && c != self->selected);
            self->selected = c;
            self->selIndex = self->selected->index;
        }
        if (self->selected != NULL)
            UIControl_Focus(self->selected);
    }
}

/* 0x002319e0 (260 B) the selection a grid row up (n back) */
void UIGroup_Up(UIGroup *self, s32 n)
{
    UIGroup_Move(self, n, 0);
}

/* 0x00231af0 (260 B) a grid row down (n on) */
void UIGroup_Down(UIGroup *self, s32 n)
{
    UIGroup_Move(self, n, 1);
}

/* 0x00231c00 (148 B) every control readied */
void UIGroup_ReadyAll(UIGroup *self)
{
    UIControl *c;
    s32 i;

    if ((c = self->controls) != NULL) {
        do {
            UIControl_Ready(c);
            c = NEXT(c);
        } while (c != self->controls);
    }
    for (i = 0; i < self->otherCount; i++) {
        if (OTHER(self, i) != NULL)
            UIControl_Ready(OTHER(self, i));
    }
}

/* 0x00231ca0 (144 B) control added at the ring's end (its index the
   count, enabled as the group, referenced). 0 for none */
int UIGroup_AddControl(UIGroup *self, UIControl *control)
{
    if (control == NULL)
        return 0;
    if (self->controls == NULL) {
        self->controls = control;
        control->prev = control;
        control->next = control;
    } else {
        control->prev = self->controls->prev;
        control->next = self->controls;
        self->controls->prev->next = control;
        self->controls->prev = control;
    }
    self->controlCount++;
    control->index = self->controlCount;
    control->enabled = self->enabled;
    BASEOBJECT_ADDREF(&control->base);
    return 1;
}

/* 0x00231d30 (184 B) the ring emptied: each control unlinked and released
   (twice when it had another reference) */
void UIGroup_RemoveControls(UIGroup *self)
{
    UIControl *c;
    UIControl *next;

    if ((c = self->controls) != NULL) {
        do {
            next = NEXT(c);
            next->prev = c->prev;
            c->prev->next = c->next;
            self->controlCount--;
            GameObject_Unlink(&c->base);
            if (GO_CALL(c, GO_SLOT_RELEASE, s32 (*)(UIControl *))(c) == 1)
                GO_CALL(c, GO_SLOT_RELEASE, s32 (*)(UIControl *))(c);
            c = next;
        } while (self->controlCount != 0 && c != self->controls);
    }
    self->selected = NULL;
    self->controlCount = 0;
    self->selIndex = 0;
    self->controls = NULL;
}

/* 0x00231df0 (140 B) the other controls released (twice when they had
   another reference) */
void UIGroup_ReleaseOthers(UIGroup *self)
{
    s32 i;

    for (i = 0; i < self->otherCount; i++) {
        if (GO_CALL(OTHER(self, i), GO_SLOT_RELEASE, s32 (*)(UIControl *))(OTHER(self, i)) == 1)
            GO_CALL(OTHER(self, i), GO_SLOT_RELEASE, s32 (*)(UIControl *))(OTHER(self, i));
    }
}

/* 0x00231e80 (60 B) the ring's control index (NULL none) */
UIControl *UIGroup_Find(UIGroup *self, s32 index)
{
    UIControl *c = self->controls;

    if (c != NULL) {
        do {
            if (c->index == index)
                return c;
            c = NEXT(c);
        } while (c != self->controls);
    }
    return NULL;
}

/* 0x00231ec0 (68 B) the ring's first enabled control */
UIControl *UIGroup_FirstEnabled(UIGroup *self)
{
    UIControl *c = self->controls;

    if (c != NULL) {
        do {
            if (c != NULL && c->enabled != 0)
                return c;
            c = NEXT(c);
        } while (c != self->controls);
    }
    return NULL;
}

/* 0x00231f10 (8 B) */
UIControl *UIGroup_Selected(UIGroup *self)
{
    return self->selected;
}

/* 0x00231f20 (72 B) the other control i (from 1; NULL past them) */
UIControl *UIGroup_Other(UIGroup *self, s32 i)
{
    if (i > self->otherCount || i <= 0)
        return NULL;
    return OTHER(self, i - 1);
}

/* ---- UIControl (vtable 0x4582f0 : GameObject, 0x64 B) ---- */

/* 0x00231f70 (152 B) no widgets, alone in its ring */
UIControl *UIControl_ctor(UIControl *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = UIControl_vtable;
    DynamicArray_Ptr_ctor(&self->widgets, 10, 100000);
    self->enabled = 0;
    self->widgetCount = 0;
    self->disabled = 0;
    DynamicArray_Ptr_Fill(&self->widgets, NULL);
    self->field_54 = -1;
    self->index = -1;
    { UIControl * s_ = self; s_->next = s_; }
    { UIControl * s_ = self; s_->prev = s_; }
    return self;
}

/* 0x00232010 (112 B) */
UIControl *UIControl_dtor(UIControl *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = UIControl_vtable;
        DynamicArray_Ptr_dtor(&self->widgets, -1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00232080 (44 B) vtable slot 7: the widgets activated, then the tree */
void UIControl_ActivateTree(UIControl *self)
{
    UIControl_ActivateWidgets(self);
    GameObject_ActivateTree(&self->base);
}

/* 0x002320b0 (44 B) vtable slot 5 */
void UIControl_DeactivateTree(UIControl *self)
{
    UIControl_DeactivateWidgets(self);
    GameObject_DeactivateTree(&self->base);
}

#define WIDGET(self, i)         ((GameObject *)*DynamicArray_Ptr_At(&(self)->widgets, (i)))

/* 0x002320e0 (100 B) the widgets' trees activated */
void UIControl_ActivateWidgets(UIControl *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++)
        GO_CALL(WIDGET(self, i), GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(WIDGET(self, i));
}

/* 0x00232150 (100 B) the widgets' trees deactivated */
void UIControl_DeactivateWidgets(UIControl *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++)
        GO_CALL(WIDGET(self, i), GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(WIDGET(self, i));
}

/* 0x002321c0 (100 B) the widgets enabled */
void UIControl_Enable(UIControl *self)
{
    s32 i;

    self->disabled = 0;
    for (i = 0; i < self->widgetCount; i++)
        GO_CALL(WIDGET(self, i), UIWIDGET_SLOT_ENABLE, void (*)(GameObject *))(WIDGET(self, i));
}

/* 0x00232230 (108 B) the widgets disabled */
void UIControl_Disable(UIControl *self)
{
    s32 i;

    self->disabled = 1;
    for (i = 0; i < self->widgetCount; i++)
        GO_CALL(WIDGET(self, i), UIWIDGET_SLOT_DISABLE, void (*)(GameObject *))(WIDGET(self, i));
}

/* 0x002322a0 (100 B) the widgets focused */
void UIControl_Focus(UIControl *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++)
        GO_CALL(WIDGET(self, i), UIWIDGET_SLOT_FOCUS, void (*)(GameObject *))(WIDGET(self, i));
}

/* 0x00232310 (124 B) the widgets unfocused */
void UIControl_Unfocus(UIControl *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++) {
        if (WIDGET(self, i) != NULL)
            GO_CALL(WIDGET(self, i), UIWIDGET_SLOT_UNFOCUS, void (*)(GameObject *))(WIDGET(self, i));
    }
}

/* 0x00232390 (100 B) the widgets pressed */
void UIControl_Press(UIControl *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++)
        GO_CALL(WIDGET(self, i), UIWIDGET_SLOT_PRESS, void (*)(GameObject *))(WIDGET(self, i));
}

/* 0x00232400 (128 B) the control and its widgets enabled for enabled */
void UIControl_SetEnabled(UIControl *self, s32 enabled)
{
    s32 i;

    self->enabled = enabled;
    for (i = 0; i < self->widgetCount; i++) {
        if (WIDGET(self, i) != NULL)
            UIWidget_SetFocused((UIWidget *)WIDGET(self, i), enabled);
    }
}

/* 0x00232480 (8 B) UIWidget vtable slot 37 (the inline's copy) */
void UIWidget_Slot37(GameObject *self)
{
}

/* 0x00232490 (8 B) UIWidget vtable slot 38 (the inline's copy) */
int UIWidget_Slot38(GameObject *self)
{
    return 1;
}

/* 0x002324a0 (124 B) the widgets readied */
void UIControl_Ready(UIControl *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++) {
        if (WIDGET(self, i) != NULL)
            GO_CALL(WIDGET(self, i), UIWIDGET_SLOT_READY, void (*)(GameObject *))(WIDGET(self, i));
    }
}

/* 0x00232520 (76 B) a widget added */
void UIControl_AddWidget(UIControl *self, GameObject *widget)
{
    if (widget != NULL) {
        *DynamicArray_Ptr_At(&self->widgets, self->widgetCount) = widget;
        self->widgetCount++;
    }
}

/* 0x00232570 (8 B) room for n widgets */
int UIControl_ResizeWidgets(UIControl *self, s32 n)
{
    return DynamicArray_Ptr_Resize(&self->widgets, n);
}

/* 0x00232580 (60 B) widget i (NULL past them) */
GameObject *UIControl_Widget(UIControl *self, s32 i)
{
    if (!(i >= self->widgetCount))
        return WIDGET(self, i);
    return NULL;
}

/* 0x002325c0 (48 B) the ring's next enabled control (itself when none) */
UIControl *UIControl_NextEnabled(UIControl *self)
{
    UIControl *c = self;

    if (self != NULL) {
        do {
            c = NEXT(c);
            if (c->enabled != 0)
                break;
        } while (c != self);
    }
    return c;
}

/* 0x002325f0 (48 B) the previous enabled control (itself when none) */
UIControl *UIControl_PrevEnabled(UIControl *self)
{
    UIControl *c = self;

    if (self != NULL) {
        do {
            c = PREV(c);
            if (c->enabled != 0)
                break;
        } while (c != self);
    }
    return c;
}

/* ---- DynamicArray<T *> (DynamicArray.h; the groups' copy) ---- */

/* 0x00232620 (92 B) */
DynamicArray *DynamicArray_Group_ctor(DynamicArray *self, s32 capacity, s32 growBy)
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

/* 0x00232680 (96 B) */
DynamicArray *DynamicArray_Group_dtor(DynamicArray *self, short flag)
{
    if (self != NULL) {
        if (self->items != NULL)
            Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002326e0 (104 B) */
void **DynamicArray_Group_At(DynamicArray *self, s32 i)
{
    if (i >= self->capacity)
        DynamicArray_Group_Resize(self, (i + 1) * 2);
    if (i + 1 > self->count)
        self->count = i + 1;
    return &self->items[i];
}

/* 0x00232750 (480 B) (the fill never reaches the new slots: as the
   original) */
int DynamicArray_Group_Resize(DynamicArray *self, s32 n)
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

/* 0x00232930 (64 B) */
void DynamicArray_Group_Fill(DynamicArray *self, void *value)
{
    s32 i;

    for (i = 0; i < self->capacity; i++)
        self->items[i] = value;
    self->fill = value;
    self->hasFill = 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042dcd0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042dce8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042dcf8 */
static const void *UIControl_typeinfo_bases[] = {            /* 0x0042dd00 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIControl_typeinfo[2] = { "UIControl", UIControl_typeinfo_bases };           /* 0x0042dd18 */
static const void *UIGroup_typeinfo_bases[] = {              /* 0x0042dd30 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIGroup_typeinfo[2] = { "UIGroup", UIGroup_typeinfo_bases };             /* 0x0042dd48 */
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
void *UIControl_vtable[] = {                  /* 0x004582f0 */
    (void *)UIControl_typeinfo, 0, (void *)UIControl_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)UIControl_DeactivateTree, (void *)GameObject_Activate, (void *)UIControl_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *UIGroup_vtable[] = {                    /* 0x00458370 */
    (void *)UIGroup_typeinfo, 0, (void *)UIGroup_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)UIGroup_DeactivateTree,
    (void *)GameObject_Activate, (void *)UIGroup_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)GameObject_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
