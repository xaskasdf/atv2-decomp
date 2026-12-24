/* UIPage.cpp - a front end page (0x232970-0x23476f): UIPage, read from its
 * page file ("PageInfo": the background - a ".tga"/".pst" texture or a
 * ".pss" movie - "PageNo", the controls made of the manager's widgets,
 * the groups ringing the controls with their associations), its widget
 * event handler, the four pads' current groups (moved next / previous,
 * one pad or all), the pads plugged in or out told through the control
 * interface. The TU emitted its DynamicArray<T *> copy (the groups).
 */
#include "curated/ui.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"     /* QuadzillaGame */
#include "curated/psx_control.h"        /* ControlInterface, PSXInputDevice */
#include "curated/media_control.h"      /* PSXMediaControl_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_renderer */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7a40 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7a50 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7a60 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7a70 (not used) */

extern TextureMap *PSXTexMap_Load(const char *path, s32 format, s32 flags);     /* 0x00159090 */
extern void  ControlInterface_AddAddedFn(ControlInterface *self, ControlDeviceFn fn, void *data); /* 0x00122530 */
extern void  ControlInterface_AddRemovedFn(ControlInterface *self, ControlDeviceFn fn, void *data); /* 0x00122600 */
extern void  ControlInterface_RemoveAddedFn(ControlInterface *self, ControlDeviceFn fn, void *data); /* 0x001226d0 */
extern void  ControlInterface_RemoveRemovedFn(ControlInterface *self, ControlDeviceFn fn, void *data); /* 0x00122760 */
extern PSXMediaControl *PSXMediaControl_Load(PSXMediaControl *self, const char *path, s32 arg, s32 x,
                                             s32 y, s32 width, s32 height, s32 unused8, s32 unused9, float z); /* 0x0018a510 */
extern "C" char *strstr(const char *s, const char *sub);                            /* 0x003703a8 */
extern char  g_uiTextureDir[260];                  /* 0x00406cf0 "ui\frontend\textures\" */


static const char kFile[] = "UIPage.cpp";
static const char kArrayFile[] = "DynamicArray.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define CONTROL()               (&GAME()->base.base.control->base)
#define RT_SLOT_BACKGROUND      0x18    /* 4 (this, a1, texture, a3, a4): the frame's backdrop */
#define MC_SLOT_STOP            0x90    /* 34 */
#define TEXFMT_UI               0x22b8  /* the page textures' load format */

#define GROUP(self, i)          ((UIGroup *)*DynamicArray_Page_At(&(self)->groups, (i)))

/* 0x00232970 (36 B) the control interface's device-added callback: the
   page told */
void UIPage_DeviceAdded(PSXInputDevice *dev, s32 slot, void *data)
{
    GO_CALL(data, UIPAGE_SLOT_DEVICE_ADDED, void (*)(GameObject *, PSXInputDevice *, s32))(
        (GameObject *)data, dev, slot);
}

/* 0x002329a0 (36 B) the device-removed callback */
void UIPage_DeviceRemoved(PSXInputDevice *dev, s32 slot, void *data)
{
    GO_CALL(data, UIPAGE_SLOT_DEVICE_REMOVED, void (*)(GameObject *, PSXInputDevice *, s32))(
        (GameObject *)data, dev, slot);
}

/* 0x002329d0 (220 B) no groups (room for 10), no background */
UIPage *UIPage_ctor(UIPage *volatile self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = UIPage_vtable;
    DynamicArray_Page_ctor(&self->groups, 10, 100000);
    self->staticWidgets = 0;
    self->controlCount = 0;
    self->handler = NULL;
    self->groupCount = 0;
    self->pageNo = 0;
    self->pads = NULL;
    self->backgroundTex = NULL;
    self->media = NULL;
    self->media = NULL;
    self->movie[0] = '\0';
    self->movieArg = 0;
    self->selected = 0;
    self->acceptsInput = 1;
    DynamicArray_Page_Fill(&self->groups, NULL);
    strcpy(self->background, "");
    return self;
}

/* 0x00232ab0 (372 B) the background, the groups released; the device
   callbacks removed; the pads freed */
UIPage *UIPage_dtor(UIPage *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = UIPage_vtable;
        if (self->backgroundTex != NULL)
            GO_CALL(self->backgroundTex, GO_SLOT_RELEASE, void (*)(TextureMap *))(self->backgroundTex);
        for (i = 0; i <= self->groupCount; i++) {
            if (GROUP(self, i) != NULL)
                GO_CALL(GROUP(self, i), GO_SLOT_RELEASE, void (*)(UIGroup *))(GROUP(self, i));
        }
        ControlInterface_RemoveAddedFn(CONTROL(), UIPage_DeviceAdded, self);
        ControlInterface_RemoveRemovedFn(CONTROL(), UIPage_DeviceRemoved, self);
        for (i = 0; i < 4; i++) {
            if (self->pads[i] != NULL)
                Mem_Delete(self->pads[i]);
        }
        if (self->pads != NULL)
            Mem_FreeUntagged(self->pads);
        DynamicArray_Page_dtor(&self->groups, -1);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00232c30 (1512 B) vtable slot 31: the page file read ("PageInfo"): its
   "Background" (and "UseVideoAsTexture"), "PageNo"; the event handler made
   and attached; "NumberOfStaticWidgets", the controls ("Control <n>": the
   manager's widgets "WidgetID<k>", also the handler's) and the groups
   ("Group <n>": "ControlID<k>" ringed, "AssociationID<k>" the others,
   "KeepEnabled"); the pads reset; the device callbacks added. NULL
   without the file */
UIPage *UIPage_Load(UIPage *self, const char *name, const char *path, UIManager *manager)
{
    char key[0x110];
    char bg[0x110];
    ParameterBlock pb;
    UIControl **controls;
    UIControl *c;
    UIGroup *g;
    GameObject *w;
    void *p;
    s32 id;
    s32 useVideo;
    s32 count;
    s32 n;
    s32 assoc;
    s32 i;
    s32 k;

    self->manager = manager;
    g_renderer->field_2c = 0;
    self->movieArg = 0;
    strcpy(self->name, name);
    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return NULL;
    }
    ParameterBlock_SelectSection(&pb, "PageInfo");
    ParameterBlock_GetString(&pb, "Background", "*INVALID*", bg, 0x104);
    strcpy(self->background, bg);
    useVideo = 0;
    ParameterBlock_GetInt(&pb, "UseVideoAsTexture", 0, &useVideo);
    /* (the movie's argument not passed: as the original) */
    GO_CALL(self, UIPAGE_SLOT_SET_BACKGROUND, int (*)(UIPage *, const char *, s32))(self, bg, 0);
    ParameterBlock_GetInt(&pb, "PageNo", 0, &self->pageNo);
    GO_CALL(self, UIPAGE_SLOT_CREATE_HANDLER, int (*)(UIPage *))(self);
    GO_CALL(self, UIPAGE_SLOT_ATTACH_HANDLER, int (*)(UIPage *))(self);
    ParameterBlock_GetInt(&pb, "NumberOfStaticWidgets", 0, &self->staticWidgets);
    ParameterBlock_GetInt(&pb, "NumberOfControls", 0, &self->controlCount);
    controls = (UIControl **)Mem_AllocTemp((self->controlCount + 1) * 4, kFile, 171);
    ParameterBlock_GetInt(&pb, "NumberOfGroups", 0, &self->groupCount);
    DynamicArray_Page_Resize(&self->groups, self->groupCount + 1);
    self->pads = (UIPagePad **)Mem_Alloc(0x10, kFile, 176);
    for (i = 0; i < 4; i++) {
        self->pads[i] = (UIPagePad *)Mem_New(8, kFile, 178);
        self->pads[i]->current = NULL;
        self->pads[i]->group = -1;
    }
    for (i = 0; i <= self->controlCount; i++) {
        p = Mem_New(0x68, kFile, 191);
        if (p != NULL)
            p = (__typeof__(p))UIControl_ctor((UIControl *)p, 1);
        controls[i] = (__typeof__(controls[i]))p;
        c = controls[i];
        snprintf(key, 0x100, "Control %d", i);
        c->enabled = ParameterBlock_SelectSection(&pb, key);
        if (c->enabled == 0)
            continue;
        ParameterBlock_GetInt(&pb, "NumberOfWidgets", 0, &count);
        if (count <= 0)
            continue;
        UIControl_ResizeWidgets(c, count);
        for (k = 0; k < count; k++) {
            snprintf(key, 0x100, "WidgetID%d", k + 1);
            ParameterBlock_GetInt(&pb, key, 0, &id);
            if (*DynamicArray_Ptr_At(&self->manager->widgets, id - 1) != NULL) {
                UIControl_AddWidget(c, (GameObject *)*DynamicArray_Ptr_At(&self->manager->widgets,
                                                                          id - 1));
                w = (GameObject *)*DynamicArray_Ptr_At(&self->manager->widgets, id - 1);
                UIWidgetEventHandler_AddWidget(self->handler, w);
            }
        }
    }
    for (i = 0; i <= self->groupCount; i++) {
        p = Mem_New(0x68, kFile, 220);
        if (p != NULL)
            p = (__typeof__(p))UIGroup_ctor((UIGroup *)p, 1);
        *DynamicArray_Page_At(&self->groups, i) = (__typeof__(*DynamicArray_Page_At(&self->groups, i)))p;
        g = GROUP(self, i);
        g->enabled = 1;
        snprintf(key, 0x100, "Group %d", i);
        ParameterBlock_SelectSection(&pb, key);
        ParameterBlock_GetInt(&pb, "NumberOfControls", 0, &n);
        if (n > 0) {
            for (k = 1; k <= n; k++) {
                snprintf(key, 0x100, "ControlID%d", k);
                ParameterBlock_GetInt(&pb, key, -1, &id);
                if (id != -1)
                    UIGroup_AddControl(g, controls[id]);
            }
        }
        ParameterBlock_GetInt(&pb, "NumberOfAssociations", 0, &assoc);
        g->otherCount = assoc;
        if (!(assoc < 1)) {
            DynamicArray_Group_Resize(&g->others, assoc);
            for (k = 0; k < assoc; k++) {
                snprintf(key, 0x100, "AssociationID%d", k + 1);
                ParameterBlock_GetInt(&pb, key, 0, &id);
                *DynamicArray_Group_At(&g->others, k) = controls[id];
            }
        } else {
            DynamicArray_Group_Resize(&g->others, 1);
        }
        ParameterBlock_GetInt(&pb, "KeepEnabled", 1, &g->keepEnabled);
    }
    if (controls != NULL)
        Mem_Free(controls, kFile, 262);
    ControlInterface_AddAddedFn(CONTROL(), UIPage_DeviceAdded, self);
    ControlInterface_AddRemovedFn(CONTROL(), UIPage_DeviceRemoved, self);
    ParameterBlock_dtor(&pb, -1);
    return self;
}

/* 0x00233220 (8 B) vtable slot 32 */
void UIPage_Slot32(UIPage *self)
{
}

/* the media control stopped, unlinked and released */
static inline void UIPage_DropMedia(UIPage *self)
{
    GO_CALL(self->media, MC_SLOT_STOP, void (*)(PSXMediaControl *))(self->media);
    GameObject_Unlink((GameObject *)self->media);
    GO_CALL(self->media, GO_SLOT_RELEASE, void (*)(PSXMediaControl *))(self->media);
    self->media = NULL;
}

/* 0x00233230 (480 B) vtable slot 33: the background "<ui textures dir>
   <name>" (the old one dropped): a ".tga" or ".pst" texture, a ".pss"
   movie (started now when the page is shown); "*..." none. Whether there
   is one */
int UIPage_SetBackground(UIPage *self, const char *name, s32 arg)
{
    char path[0x110];

    snprintf(path, 0x104, "%s%s", g_uiTextureDir, name);
    if (self->backgroundTex != NULL) {
        GO_CALL(self->backgroundTex, GO_SLOT_RELEASE, void (*)(TextureMap *))(self->backgroundTex);
        self->backgroundTex = NULL;
    }
    if (self->media != NULL)
        UIPage_DropMedia(self);
    if (!(*name == '*')) {
        if (strstr(path, ".tga") != NULL) {
        g_renderer->field_2c = 0;
        self->backgroundTex = PSXTexMap_Load(path, TEXFMT_UI, 0);
    }
    if (strstr(path, ".pst") != NULL) {
        g_renderer->field_2c = 0;
        self->backgroundTex = PSXTexMap_Load(path, TEXFMT_UI, 0);
    } else if (strstr(path, ".pss") != NULL) {
        snprintf(self->movie, 0x104, "%s", path);
        self->movieArg = arg;
        if (self->selected != 0) {
            GO_CALL(self, UIPAGE_SLOT_CREATE_MEDIA, int (*)(UIPage *))(self);
            if (self->media != NULL)
                PSXMediaControl_Load(self->media, self->movie, self->movieArg, 0, 0, 0, 0, 0, 0, 0.0f);
        }
    }
    if (self->backgroundTex != NULL || self->movie[0] != '\0')
        return 1;
    } else {
        self->backgroundTex = NULL;
        self->media = NULL;
    }
    return 0;
}

/* 0x00233410 (172 B) vtable slot 34: texture the background (referenced;
   the old one and any movie dropped). 1 */
int UIPage_SetBackgroundTexture(UIPage *self, TextureMap *texture)
{
    if (self->backgroundTex != NULL) {
        GO_CALL(self->backgroundTex, GO_SLOT_RELEASE, void (*)(TextureMap *))(self->backgroundTex);
        self->backgroundTex = NULL;
    }
    if (self->media != NULL)
        UIPage_DropMedia(self);
    g_renderer->field_2c = 0;
    self->backgroundTex = texture;
    BASEOBJECT_ADDREF((GameObject *)self->backgroundTex);
    return 1;
}

/* 0x002334c0 (376 B) vtable slot 35: shown - the tree on, the pads'
   groups reset, the groups readied; the movie started; the frame cleared
   when there is no background */
void UIPage_Select(UIPage *self)
{
    s32 i;

    GO_CALL(self, GO_SLOT_ACTIVATE_TREE, void (*)(UIPage *))(self);
    self->selected = 1;
    for (i = 0; i < 4; i++) {
        if (self->pads != NULL) {
            self->pads[i]->group = -1;
            self->pads[i]->current = NULL;
        }
    }
    for (i = 0; i <= self->groupCount; i++) {
        if (GROUP(self, i) != NULL)
            UIGroup_ReadyAll(GROUP(self, i));
    }
    if (self->movie[0] != '\0' && self->media == NULL) {
        GO_CALL(self, UIPAGE_SLOT_CREATE_MEDIA, int (*)(UIPage *))(self);
        if (self->media != NULL)
            PSXMediaControl_Load(self->media, self->movie, self->movieArg, 0, 0, 0, 0, 0, 0, 0.0f);
    }
    if (self->media != NULL)
        GO_CALL(self->media, MC_SLOT_SET_38, void (*)(PSXMediaControl *, s32))(self->media,
                                                                             self->movieArg);
    if (self->backgroundTex == NULL && self->media == NULL)
        g_renderer->field_2c = 1;
    else
        g_renderer->field_2c = 0;
}

/* 0x00233640 (196 B) vtable slot 36: hidden - the tree off, the groups'
   widgets off, the movie dropped */
void UIPage_Deselect(UIPage *self)
{
    s32 i;

    GO_CALL(self, GO_SLOT_DEACTIVATE_TREE, void (*)(UIPage *))(self);
    self->selected = 0;
    for (i = 0; i <= self->groupCount; i++) {
        if (GROUP(self, i) != NULL)
            UIGroup_DeactivateAll(GROUP(self, i));
    }
    if (self->media != NULL)
        UIPage_DropMedia(self);
    g_renderer->field_2c = 0;
}

/* a pad's group moved (by step, wrapping 1 .. groupCount) to an enabled
   one: the old one refreshed, the new one's others focused and its
   selection shown. The group and its index */
static inline UIGroup *UIPage_StepGroup(UIPage *self, s32 pad, s32 step, s32 *index)
{
    UIPagePad *p = self->pads[pad];
    UIGroup *g;
    s32 i = p->group;

    UIGroup_Refresh(p->current);
    do {
        i += step;
        if (step > 0) {
            if (self->groupCount < i)
                i = 1;
        } else if (i < 1) {
            i = self->groupCount;
        }
        g = GROUP(self, i);
    } while (g->enabled == 0);
    UIGroup_FocusOthers(g);
    UIGroup_Select(g, g->selIndex);
    *index = i;
    return g;
}

/* every pad on group i */
static inline void UIPage_AllPads(UIPage *self, s32 i, UIGroup *g)
{
    self->pads[0]->current = g;
    self->pads[0]->group = i;
    self->pads[1]->current = g;
    self->pads[1]->group = i;
    self->pads[2]->current = g;
    self->pads[2]->group = i;
    self->pads[3]->current = g;
    self->pads[3]->group = i;
}

/* 0x00233710 (196 B) vtable slot 37: pad's group the next enabled one */
void UIPage_NextGroup(UIPage *self, s32 pad)
{
    UIPagePad *pp = self->pads[pad];
    s32 g = pp->group;
    UIGroup *grp = pp->current;

    if (grp == NULL)
        return;
    UIGroup_Refresh(grp);
    do {
        g++;
        if (self->groupCount < g)
            g = 1;
        grp = GROUP(self, g);
    } while (grp->enabled == 0);
    UIGroup_FocusOthers(grp);
    UIGroup_Select(grp, grp->selIndex);
    self->pads[pad]->group = g;
    self->pads[pad]->current = grp;
}

/* 0x002337e0 (256 B) vtable slot 38: every pad on the next enabled group
   from pad's */
void UIPage_NextGroupAll(UIPage *self, s32 pad)
{
    UIPagePad *pp = self->pads[pad];
    s32 g = pp->group;
    UIGroup *grp;

    if (pp->current == NULL)
        return;
    UIGroup_Refresh(pp->current);
    do {
        g++;
        if (self->groupCount < g)
            g = 1;
        grp = GROUP(self, g);
    } while (grp->enabled == 0);
    UIGroup_FocusOthers(grp);
    UIGroup_Select(grp, grp->selIndex);
    UIPage_AllPads(self, g, grp);
}

/* 0x002338e0 (196 B) vtable slot 39: pad's group the previous enabled one */
void UIPage_PrevGroup(UIPage *self, s32 pad)
{
    UIPagePad *pp = self->pads[pad];
    s32 g = pp->group;
    UIGroup *grp = pp->current;

    if (grp == NULL)
        return;
    UIGroup_Refresh(grp);
    do {
        g--;
        if (g < 1)
            g = self->groupCount;
        grp = GROUP(self, g);
    } while (grp->enabled == 0);
    UIGroup_FocusOthers(grp);
    UIGroup_Select(grp, grp->selIndex);
    self->pads[pad]->group = g;
    self->pads[pad]->current = grp;
}

/* 0x002339b0 (292 B) vtable slot 40: every pad on the previous enabled
   group from pad's */
void UIPage_PrevGroupAll(UIPage *self, s32 pad)
{
    UIPagePad *pp = self->pads[pad];
    s32 g = pp->group;
    UIGroup *grp = pp->current;

    if (grp == NULL)
        return;
    UIGroup_Refresh(grp);
    do {
        g--;
        if (g < 1)
            g = self->groupCount;
        grp = GROUP(self, g);
    } while (grp->enabled == 0);
    UIGroup_FocusOthers(grp);
    UIGroup_Select(grp, grp->selIndex);
    UIPage_AllPads(self, g, grp);
    self->pads[pad]->group = g;
    self->pads[pad]->current = grp;
}

/* 0x00233ae0 (188 B) pad's group made group (when enabled; the pad has
   one) */
void UIPage_SelectGroup(UIPage *self, s32 pad, s32 group)
{
    UIGroup *cur = self->pads[pad]->current;
    UIGroup *g;

    if (cur == NULL)
        return;
    g = GROUP(self, group);
    if (!(g == NULL || g->enabled == 0)) {
        UIGroup_Refresh(cur);
    UIGroup_FocusOthers(g);
    UIGroup_Select(g, g->selIndex);
    self->pads[pad]->group = group;
    self->pads[pad]->current = g;
    }
}

/* 0x00233ba0 (244 B) every pad on group (as SelectGroup) */
void UIPage_SelectGroupAll(UIPage *self, s32 pad, s32 group)
{
    UIGroup *cur = self->pads[pad]->current;
    UIGroup *g;

    if (cur == NULL)
        return;
    g = GROUP(self, group);
    if (!(g == NULL || g->enabled == 0)) {
        UIGroup_Refresh(cur);
    UIGroup_FocusOthers(g);
    UIGroup_Select(g, g->selIndex);
    UIPage_AllPads(self, group, g);
    }
}

/* 0x00233ca0 (52 B) group's control index selected */
void UIPage_SelectInGroup(UIPage *self, s32 group, s32 index)
{
    UIGroup_Select(GROUP(self, group), index);
}

/* the groups no pad is on refreshed */
static inline void UIPage_RefreshFree(UIPage *self)
{
    int free;
    s32 g;
    s32 k;

    for (g = 1; g <= self->groupCount; g++) {
        free = 1;
        for (k = 0; k < 4; k++) {
            if (g == self->pads[k]->group)
                free = 0;
        }
        if (free)
            UIGroup_Refresh(GROUP(self, g));
    }
}

/* 0x00233ce0 (280 B) pad put on group (its control index selected), the
   groups no pad is on refreshed */
void UIPage_SetPadGroup(UIPage *self, s32 group, s32 index, s32 pad)
{
    UIGroup *g;

    self->pads[pad]->current = GROUP(self, group);
    self->pads[pad]->group = group;
    if (group > self->groupCount)
        return;
    UIPage_RefreshFree(self);
    g = GROUP(self, group);
    UIGroup_FocusOthers(g);
    UIGroup_Select(g, index);
}

/* 0x00233e00 (208 B) pad off its group, the free groups refreshed */
void UIPage_ClearPadGroup(UIPage *self, s32 pad)
{
    UIPage_RefreshFree(self);
    self->pads[pad]->current = NULL;
    self->pads[pad]->group = -1;
}

/* 0x00233ed0 (40 B) */
int UIPage_PadHasGroup(UIPage *self, s32 pad)
{
    return !(self->pads[pad]->current == NULL);
}

/* 0x00233f00 (84 B) group enabled, its widgets on */
void UIPage_EnableGroup(UIPage *self, s32 group)
{
    UIGroup_SetEnabled(GROUP(self, group), 1);
    UIGroup_ActivateAll(GROUP(self, group));
}

/* 0x00233f60 (84 B) group disabled, its widgets off */
void UIPage_DisableGroup(UIPage *self, s32 group)
{
    UIGroup_SetEnabled(GROUP(self, group), 0);
    UIGroup_DeactivateAll(GROUP(self, group));
}

/* 0x00233fc0 (88 B) group's control index enabled or not. 1 */
int UIPage_SetControlEnabled(UIPage *self, s32 enabled, s32 group, s32 index)
{
    UIControl *c = UIGroup_Find(GROUP(self, group), index);

    if (c != NULL)
        UIControl_SetEnabled(c, enabled);
    return 1;
}

/* 0x00234020 (80 B) vtable slot 15: the background texture the frame's
   backdrop */
int UIPage_RenderPre3D(UIPage *self)
{
    if (self->backgroundTex != NULL)
        VIRTUAL_CALL_AT(0x50, RT_SLOT_BACKGROUND, void (*)(Renderer *, s32, TextureMap *, s32, s32))(g_renderer, 0, self->backgroundTex, 0, 0);
    return GameObject_RenderPre3D(&self->base);
}

/* 0x00234070 (120 B) vtable slot 41: the media control made (a child).
   0 when there is one already or none could be made */
int UIPage_CreateMedia(UIPage *self)
{
    void *p;

    if (self->media == NULL) {
        p = Mem_New(0x208, kFile, 963);
        if (p != NULL)
            p = (__typeof__(p))PSXMediaControl_ctor((PSXMediaControl *)p, 1);
        self->media = (__typeof__(self->media))p;
        if (self->media != NULL) {
            GameObject_AddChild(&self->base, (GameObject *)self->media, (u32)-1);
            return 1;
        }
        return 0;
    }
    return 0;
}

/* 0x002340f0 (28 B) the selection of pad's group */
s32 UIPage_PadSelIndex(UIPage *self, s32 pad)
{
    return self->pads[pad]->current->selIndex;
}

/* 0x00234110 (24 B) pad's group */
s32 UIPage_PadGroup(UIPage *self, s32 pad)
{
    return self->pads[pad]->group;
}

/* 0x00234130 (36 B) group's selection */
s32 UIPage_GroupSelIndex(UIPage *self, s32 group)
{
    return GROUP(self, group)->selIndex;
}

/* 0x00234160 (172 B) the control index of any group (index < 0: pad's
   selected one) */
UIControl *UIPage_FindControl(UIPage *self, s32 index, s32 pad)
{
    UIControl *c;
    s32 i;

    if (index < 0) {
        if (!(self->pads[pad]->current))
            return NULL;
        return UIGroup_Selected(self->pads[pad]->current);
    }
    for (i = 0; i <= self->groupCount; i++) {
        c = UIGroup_Find(GROUP(self, i), index);
        if (c != NULL)
            return c;
    }
    return NULL;
}

/* 0x00234210 (92 B) group's control index's widget (from 1) */
GameObject *UIPage_ControlWidget(UIPage *self, s32 group, s32 index, s32 widget)
{
    UIControl *c = UIGroup_Find(GROUP(self, group), index);

    if (c != NULL)
        return UIControl_Widget(c, widget - 1);
    return NULL;
}

/* 0x00234270 (92 B) group's other control i's widget (from 1) */
GameObject *UIPage_OtherWidget(UIPage *self, s32 group, s32 i, s32 widget)
{
    UIControl *c = UIGroup_Other(GROUP(self, group), i);

    if (c != NULL)
        return UIControl_Widget(c, widget - 1);
    return NULL;
}

/* 0x002342d0 (112 B) control added to group (1 .. groupCount). Whether it
   was */
int UIPage_AddControl(UIPage *self, UIControl *control, s32 group, s32 index)
{
    (void)index;                                /* (the callers pass it; unused) */
    if (control != NULL) {
        if (!(group > self->groupCount || group < 1)) {
            self->controlCount++;
            UIGroup_AddControl(GROUP(self, group), control);
            return 1;
        }
    }
    return 0;
}

/* 0x00234340 (112 B) vtable slot 42: the widget event handler made for
   the page and its manager. Whether it was */
int UIPage_CreateHandler(UIPage *self)
{
    void *p;
    UIWidgetEventHandler *h;

    p = Mem_New(0x40, kFile, 1120);
    if (p != NULL)
        p = (__typeof__(p))UIWidgetEventHandler_ctor((UIWidgetEventHandler *)p, 1);
    h = (__typeof__(h))p;
    self->handler = UIWidgetEventHandler_Init(h, self, self->manager);
    if (self->handler != NULL)
        return 1;
    return 0;
}

/* 0x002343b0 (44 B) vtable slot 43: the handler made a child. Whether
   there is one */
int UIPage_AttachHandler(UIPage *self)
{
    if (self->handler != NULL) {
        GameObject_AddChild(&self->base, (GameObject *)self->handler, (u32)-1);
        return 1;
    }
    return 0;
}

/* 0x002343e0 (8 B) vtable slot 44: a pad plugged in */
void UIPage_OnDeviceAdded(UIPage *self, PSXInputDevice *dev, s32 slot)
{
}

/* 0x002343f0 (8 B) vtable slot 45: a pad pulled */
void UIPage_OnDeviceRemoved(UIPage *self, PSXInputDevice *dev, s32 slot)
{
}

/* 0x00234400 (8 B) vtable slot 28 */
int UIPage_OnKey(UIPage *self, s32 pad, s32 key)
{
    return 1;
}

/* 0x00234410 (8 B) vtable slot 12 */
int UIPage_Tick(UIPage *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* ---- DynamicArray<T *> (DynamicArray.h; the pages' copy) ---- */

/* 0x00234420 (92 B) */
DynamicArray *DynamicArray_Page_ctor(DynamicArray *self, s32 capacity, s32 growBy)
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

/* 0x00234480 (96 B) */
DynamicArray *DynamicArray_Page_dtor(DynamicArray *self, short flag)
{
    if (self != NULL) {
        if (self->items != NULL)
            Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002344e0 (104 B) */
void **DynamicArray_Page_At(DynamicArray *self, s32 i)
{
    if (i >= self->capacity)
        DynamicArray_Page_Resize(self, (i + 1) * 2);
    if (i + 1 > self->count)
        self->count = i + 1;
    return &self->items[i];
}

/* 0x00234550 (480 B) (the fill never reaches the new slots: as the
   original) */
int DynamicArray_Page_Resize(DynamicArray *self, s32 n)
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

/* 0x00234730 (64 B) */
void DynamicArray_Page_Fill(DynamicArray *self, void *value)
{
    s32 i;

    for (i = 0; i < self->capacity; i++)
        self->items[i] = value;
    self->fill = value;
    self->hasFill = 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042def0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042df08 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042df18 */
static const void *UIPage_typeinfo_bases[] = {               /* 0x0042df20 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIPage_typeinfo[2] = { "UIPage", UIPage_typeinfo_bases };              /* 0x0042df38 */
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
void *UIPage_vtable[] = {                     /* 0x004583f0 */
    (void *)UIPage_typeinfo, 0, (void *)UIPage_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)UIPage_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)UIPage_RenderPre3D, (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
    (void *)UIPage_Start, (void *)UIPage_OnKey, (void *)UIPage_Transition, (void *)UIPage_Transitioned,
    (void *)UIPage_Load, (void *)UIPage_Slot32, (void *)UIPage_SetBackground,
    (void *)UIPage_SetBackgroundTexture, (void *)UIPage_Select, (void *)UIPage_Deselect,
    (void *)UIPage_NextGroup, (void *)UIPage_NextGroupAll, (void *)UIPage_PrevGroup,
    (void *)UIPage_PrevGroupAll, (void *)UIPage_CreateMedia, (void *)UIPage_CreateHandler,
    (void *)UIPage_AttachHandler, (void *)UIPage_OnDeviceAdded, (void *)UIPage_OnDeviceRemoved,
};
