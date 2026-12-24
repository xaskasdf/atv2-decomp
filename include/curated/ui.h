/* ui.h - the front end's engine classes, for the curated TUs:
 * UIGlobalManager (UIGlobalManager.cpp: the global widgets of
 * "<dir>gwidgets.dat" and the streamed files), UIManager (UIManager.cpp:
 * the pages and widgets, the transitions; DynamicArray<T *>), UIGroup and
 * UIControl (UIGroup.cpp), UIPage (UIPage.cpp: a page, its controls and
 * groups, the pads' groups), UIWidgetEventHandler (UIWidgetEventHandler.cpp)
 * and UIWidget with its kinds (UIWidgets.cpp).
 */
#ifndef CURATED_UI_H
#define CURATED_UI_H

#include "curated/psx_render.h"         /* GameObject, Vec4 */
#include "curated/parameter_block.h"    /* ParameterBlock */
#include "curated/text_overlay.h"       /* ScreenObject, TextOverlay */

/* a vector passed by value as one quadword: the caller passes the object's
   address and the function copies it in (lq / sq), its `this` pointers taken
   last first */
typedef unsigned int UIQ128 __attribute__((mode(TI)));
typedef union UIVecArg { UIQ128 q; Vec4 v; } UIVecArg;
/* a V4 temporary (a function's result) as such an argument */
#define UI_VEC_ARG(e)   (*(const UIVecArg *)&(const V4 &)(e))

/* UIWidget (UIWidgets.cpp; vtable 0x458d70 : GameObject, 0x64 B, 0x68
   made): an element of a page, driven by its control (focused, enabled,
   given its pads' keys); the kinds below derive from it */
typedef struct UIWidget {
    GameObject  base;               /* +0x00 */
    GameObject *owner;              /* +0x30 its UIManager (SetOwner) */
    s32         kind;               /* +0x34 UIWIDGET_* */
    s32         focused;            /* +0x38 given its pads' keys (Focus .. Press) */
    s32         enableOnSelect;     /* +0x3c "EnableOnSelect": the tree activated by Focus */
    s32         disableOnSelect;    /* +0x40 "DisableOnSelect": deactivated (neither with
                                       both) */
    s32         enableOnDeselect;   /* +0x44 "EnableOnDeSelect": the same by Unfocus */
    s32         disableOnDeselect;  /* +0x48 "DisableOnDeSelect" */
    s32         disabled;           /* +0x4c (Disable / Enable) */
    s32         wantsJoystick[4];   /* +0x50 "WantsJoystickInput<n>" */
    s32         field_60;           /* +0x60 */
} UIWidget;

#define UIWIDGET_PAGE(w)        (((UIWidget *)(w))->owner)
#define UIWIDGET_JOYSTICK(w)    (((UIWidget *)(w))->wantsJoystick)
#define UIWIDGET_FOCUSED(w)     (((UIWidget *)(w))->focused)
#define UIWIDGET_GLOBAL(w)      (*(s32 *)((u8 *)(w) + 0x1c))    /* a global one */

/* UIWidget vtable slots (byte offsets) */
#define UIWIDGET_SLOT_INIT_DEFAULT 0x74 /* 27 (s32 kind): set up without a block */
#define UIWIDGET_SLOT_INIT      0x78    /* 28 (s32 kind, ParameterBlock *): the widget */
#define UIWIDGET_SLOT_SET_OWNER 0x7c    /* 29 (owner) */
#define UIWIDGET_SLOT_FOCUS     0x80    /* 30 */
#define UIWIDGET_SLOT_UNFOCUS   0x84    /* 31 */
#define UIWIDGET_SLOT_ENABLE    0x88    /* 32: disabled cleared (the look refreshed) */
#define UIWIDGET_SLOT_DISABLE   0x8c    /* 33 (the "Disabled" look) */
#define UIWIDGET_SLOT_PRESS     0x90    /* 34: unfocused, the trees left alone */
#define UIWIDGET_SLOT_KEY       0x94    /* 35 (ev, a2, s32 pad, s32 key) */
#define UIWIDGET_SLOT_READY     0x98    /* 36: the tree activated (placed) */
#define UIWIDGET_SLOT_37        0x9c    /* 37 */
#define UIWIDGET_SLOT_38        0xa0    /* 38 */
#define UIWIDGET_SLOT_GET_POSITION 0xa4 /* 39 (Vec4 *out): x, y, depth, 1 */
#define UIWIDGET_SLOT_MOVE_TO   0xa8    /* 40 (s32 x, s32 y) */
#define UIWIDGET_SLOT_SET_ALPHA 0xac    /* 41 (s16) */
#define UIWIDGET_SLOT_SHUTDOWN  0xb0    /* 42 */
#define UIWIDGET_SLOT_INSERT    0xb4    /* 43 UIWidgetSoultreeCharacter (space, s32 mode) */
#define UIWIDGET_SLOT_REMOVE    0xb8    /* 44 UIWidgetSoultreeCharacter */
#define UIWIDGET_SLOT_LOAD      0xb8    /* 44 the game's rider (QuadzillaUIWidgetSoultreeCharacter):
                                           the character loaded from its .mcf */
#define UIWMC_SLOT_ON_BUTTON    0xb4    /* 43 UIWidgetMovementControl (s32 i, s32 pad,
                                           s32 button) */

#define UIPAGE_SLOT_SELECT      0x94    /* 35 (no page: the callers leave a1) */

/* the widget kinds ("Type") */
#define UIWIDGET_SOULTREE       1       /* "Soultree" */
#define UIWIDGET_SOULTREE_LIGHT 2       /* "Soultree_Lightweight" */
#define UIWIDGET_CHARACTER      3       /* "Soultree_Character" */
#define UIWIDGET_OVERLAY_TEXT   4       /* "Overlay_Text" */
#define UIWIDGET_ICON           5       /* "Icon" */
#define UIWIDGET_SELECTABLE     6       /* "SelectableIcon" */
#define UIWIDGET_MOVEMENT       9       /* "Movement_Control" */
#define UIWIDGET_MOVEMENT_GROUP 10      /* "Movement_Group" */
#define UIWIDGET_USER_ROTATE    11      /* "User_Rotate" */
#define UIWIDGET_ROTATE         12      /* "Soultree_Rotate" */

/* a streamed file (0xc B) */
typedef struct UIStream {
    void       *buffer;             /* +0x0 64-aligned, size / count */
    void       *file;               /* +0x4 fopen'd while it streams */
    char       *name;               /* +0x8 (0x104 B) */
} UIStream;

/* UIGlobalManager (vtable 0x4581b0 : GameObject, 0x154 B; 0x158 aligned) */
typedef struct UIGlobalManager {
    GameObject  base;               /* +0x000 */
    GameObject *page;               /* +0x030 the UIPage shown */
    s32         widgetCount;        /* +0x034 "NumberOfWidgets" */
    GameObject **widgets;           /* +0x038 the global widgets */
    char        dir[0x104];         /* +0x03c "<dir>gwidgets.dat" */
    UIStream   *streams;            /* +0x140 [streamCount] */
    s32         playing;            /* +0x144 the stream reading (-1) */
    s32         queued;             /* +0x148 the stream waiting for the CD (-1) */
    s32         streamCount;        /* +0x14c */
    s32         streamSize;         /* +0x150 all the buffers' */
} UIGlobalManager;

#define UIGM_SLOT_INIT          0x74    /* 27 (a1, a2, s32 page) */
#define UIGM_SLOT_SETUP         0x78    /* 28 pure (a1, a2) */
#define UIGM_SLOT_SHUTDOWN      0x7c    /* 29 */
#define UIGM_SLOT_CREATE_WIDGET 0x80    /* 30 (ParameterBlock *, const char *type) */

UIGlobalManager *UIGlobalManager_ctor(UIGlobalManager *self, int active);       /* 0x0022eac0 */
UIGlobalManager *UIGlobalManager_dtor(UIGlobalManager *self, short flag);       /* 0x0022eb20 */
int   UIGlobalManager_AllocStreams(UIGlobalManager *self, s32 count, s32 size); /* 0x0022ec50 */
void  UIGlobalManager_FreeStreams(UIGlobalManager *self);                       /* 0x0022ed50 */
int   UIGlobalManager_PlayStream(UIGlobalManager *self, const char *name, s32 restart); /* 0x0022ee30 */
int   UIGlobalManager_StopStream(UIGlobalManager *self, const char *name);      /* 0x0022f010 */
void *UIGlobalManager_StreamBuffer(UIGlobalManager *self, const char *name);    /* 0x0022f130 */
int   UIGlobalManager_FinishStream(UIGlobalManager *self);                      /* 0x0022f1e0 */
UIGlobalManager *UIGlobalManager_Init(UIGlobalManager *self, s32 a1, s32 a2, s32 page); /* 0x0022f2f0 */
int   UIGlobalManager_SelectPage(UIGlobalManager *self, s32 page);              /* 0x0022f3c0 */
void  UIGlobalManager_Shutdown(UIGlobalManager *self);                          /* 0x0022f400 */
int   UIGlobalManager_LoadWidgets(UIGlobalManager *self);                       /* 0x0022f4e0 */
GameObject *UIGlobalManager_CreateWidget(UIGlobalManager *self, ParameterBlock *pb,
                                         const char *type);                     /* 0x0022f6c0 */
void  UIGlobalManager_SetWidgetsPage(UIGlobalManager *self);                    /* 0x0022fb70 */
int   UIGlobalManager_Tick(UIGlobalManager *self, float dt);                    /* 0x0022fbb0 */

/* a DynamicArray<T *> (DynamicArray.h; 0x18 B): grown on demand */
typedef struct DynamicArray {
    void      **items;              /* +0x00 */
    s32         capacity;           /* +0x04 */
    s32         growBy;             /* +0x08 (unused here) */
    s32         count;              /* +0x0c the highest index used + 1 */
    s32         hasFill;            /* +0x10 new slots get fill */
    void       *fill;               /* +0x14 */
} DynamicArray;

/* a UIManager view (0x40 B) */
typedef struct UIManagerView {
    Vec4        a;                  /* +0x00 */
    u8          pad10[0x10];
    Vec4        b;                  /* +0x20 */
    Vec4        c;                  /* +0x30 */
} UIManagerView;

/* UIManager (vtable 0x458240 : GameObject, 0x190 B): a front end's
   pages ("<ui dir>ui.bpb" / "ui.dat") and widgets ("Widgets.Bpb" /
   ".Dat"), the page transitions */
typedef struct UIManager {
    GameObject  base;               /* +0x000 */
    UIGlobalManager *global;        /* +0x030 */
    s32         field_34;           /* +0x034 */
    u8          pad38[8];
    UIManagerView views[4];         /* +0x040 */
    s32         field_140;          /* +0x140 */
    GameObject **pages;             /* +0x144 [pageCount] "Page <n>"'s "PageFile" */
    s32         pageCount;          /* +0x148 "UIBase"'s "TotalPages" */
    GameObject *page;               /* +0x14c the page shown */
    s32         pageIndex;          /* +0x150 from 1 */
    DynamicArray widgets;           /* +0x154 */
    s32         widgetCount;        /* +0x16c "NumberOfWidgets" */
    s32         finished;           /* +0x170 the exit's transition over (OnFinished) */
    s32         field_174;          /* +0x174 */
    u8          pad178[4];
    s32         nextPage;           /* +0x17c */
    s32         firstTick;          /* +0x180 (1) */
    s32         state;              /* +0x184 UIM_STATE_* */
    s32         transition;         /* +0x188 the page's: 1 in, 2 out */
    s32         exitForward;        /* +0x18c */
} UIManager;

#define UIM_SLOT_SET_GLOBAL     0x74    /* 27 (UIGlobalManager *) */
#define UIM_SLOT_START_PAGE     0x78    /* 28 (s32 page) */
#define UIM_SLOT_SWITCH_PAGE    0x7c    /* 29 (s32 page) */
#define UIM_SLOT_ON_FINISHED    0x80    /* 30 */
#define UIM_SLOT_ON_STATE       0x84    /* 31 (s32 state, s32, s32, s32) */
#define UIM_SLOT_LOAD_PAGES     0x88    /* 32 */
#define UIM_SLOT_ATTACH_PAGES   0x8c    /* 33 */
#define UIM_SLOT_CREATE_PAGE    0x90    /* 34 pure (s32 n, const char *file) */
#define UIM_SLOT_SHUTDOWN       0x94    /* 35 */
#define UIM_SLOT_LOAD_WIDGETS   0x98    /* 36 */
#define UIM_SLOT_ATTACH_WIDGETS 0x9c    /* 37 */
#define UIM_SLOT_LOAD_MATERIALS 0xa0    /* 38 */
#define UIM_SLOT_ADD_WIDGET     0xa4    /* 39 (GameObject *) */
/* a UIPage's (UIPage.cpp) */
#define UIPAGE_SLOT_START       0x74    /* 27 */
#define UIPAGE_SLOT_TRANSITION  0x7c    /* 29 (s32 dir) */
#define UIPAGE_SLOT_TRANSITIONED 0x80   /* 30: the transition over */
#define UIPAGE_SLOT_DESELECT    0x98    /* 36 */
#define UIPAGE_HANDLER(p)       ((GameObject *)((struct UIPage *)(p))->handler)

UIManager *UIManager_ctor(UIManager *self, int active);                         /* 0x0022fcc0 */
UIManager *UIManager_dtor(UIManager *self, short flag);                         /* 0x0022fda0 */
UIManager *UIManager_SetGlobal(UIManager *self, UIGlobalManager *global);       /* 0x0022fe30 */
void  UIManager_StartPage(UIManager *self, s32 page);                           /* 0x0022fe90 */
void  UIPage_Start(GameObject *self);                                           /* 0x0022fef0 */
int   UIManager_Tick(UIManager *self, float dt);                                /* 0x0022ff00 */
int   UIPage_Transitioned(GameObject *self);                                    /* 0x00230240 */
int   UIPage_Transition(GameObject *self, s32 dir);                             /* 0x00230250 */
int   UIManager_SwitchPage(UIManager *self, s32 page);                          /* 0x00230260 */
int   UIManager_LoadPages(UIManager *self);                                     /* 0x002302f0 */
int   UIManager_AttachPages(UIManager *self);                                   /* 0x002304c0 */
void  UIManager_OnFinished(UIManager *self);                                    /* 0x00230540 */
void  UIManager_OnState(UIManager *self, s32 state, s32 a2, s32 a3, s32 a4);    /* 0x00230550 */
int   UIManager_LoadWidgets(UIManager *self);                                   /* 0x00230560 */
void  UIWidget_SetOwner(GameObject *self, GameObject *owner);                   /* 0x002307b0 */
int   UIManager_AttachWidgets(UIManager *self);                                 /* 0x002307c0 */
int   UIManager_Shutdown(UIManager *self);                                      /* 0x00230850 */
int   UIWidget_Shutdown(GameObject *self);                                      /* 0x002308f0 */
void  UIManager_LoadMaterials(UIManager *self);                                 /* 0x00230900 */
void  UIManager_AddWidget(UIManager *self, GameObject *widget);                 /* 0x00230940 */
DynamicArray *DynamicArray_Ptr_ctor(DynamicArray *self, s32 capacity, s32 growBy); /* 0x002309a0 */
DynamicArray *DynamicArray_Ptr_dtor(DynamicArray *self, short flag);            /* 0x00230a00 */
void **DynamicArray_Ptr_At(DynamicArray *self, s32 i);                          /* 0x00230a60 */
int   DynamicArray_Ptr_Resize(DynamicArray *self, s32 n);                       /* 0x00230ad0 */
void  DynamicArray_Ptr_Fill(DynamicArray *self, void *value);                  /* 0x00230cb0 */

/* UIControl (vtable 0x4582f0 : GameObject, 0x64 B; 0x68 aligned): widgets driven
   together; a ring's member */
typedef struct UIControl {
    GameObject  base;               /* +0x00 */
    s32         enabled;            /* +0x30 selectable */
    s32         widgetCount;        /* +0x34 */
    s32         disabled;           /* +0x38 (Disable / Enable) */
    DynamicArray widgets;           /* +0x3c */
    s32         field_54;           /* +0x54 -1 */
    s32         index;              /* +0x58 in its group's ring, from 1 (-1) */
    struct UIControl *next;         /* +0x5c the ring's */
    struct UIControl *prev;         /* +0x60 */
} UIControl;

/* UIGroup (vtable 0x458370 : GameObject, 0x68 B): a ring of controls (the
   selection moved along it) and other controls */
typedef struct UIGroup {
    GameObject  base;               /* +0x00 */
    s32         enabled;            /* +0x30 the controls' */
    s32         controlCount;       /* +0x34 */
    UIControl  *controls;           /* +0x38 the ring's first */
    s32         selIndex;           /* +0x3c */
    UIControl  *selected;           /* +0x40 */
    s32         otherCount;         /* +0x44 */
    DynamicArray others;            /* +0x48 UIControl * */
    s32         keepEnabled;        /* +0x60 "KeepEnabled" (1): the ring pressed, not
                                       unfocused (Refresh) */
    s32         disabledAll;        /* +0x64 (DisableAll / EnableAll) */
} UIGroup;

UIGroup *UIGroup_ctor(UIGroup *self, int active);                               /* 0x00230cf0 */
UIGroup *UIGroup_dtor(UIGroup *self, short flag);                               /* 0x00230d90 */
void  UIGroup_ActivateAll(UIGroup *self);                                       /* 0x00230e10 */
void  UIGroup_DeactivateAll(UIGroup *self);                                     /* 0x00230e90 */
void  UIGroup_EnableAll(UIGroup *self);                                         /* 0x00230f10 */
void  UIGroup_DisableAll(UIGroup *self);                                        /* 0x00230fa0 */
void  UIGroup_ActivateTree(UIGroup *self);                                      /* 0x00231030 */
void  UIGroup_DeactivateTree(UIGroup *self);                                    /* 0x002310d0 */
void  UIGroup_FocusOthers(UIGroup *self);                                       /* 0x00231170 */
void  UIGroup_Refresh(UIGroup *self);                                           /* 0x002311d0 */
void  UIGroup_Select(UIGroup *self, s32 index);                                 /* 0x002312b0 */
void  UIGroup_SetEnabled(UIGroup *self, s32 enabled);                           /* 0x00231330 */
s32   UIGroup_Next(UIGroup *self, UIControl **out);                             /* 0x002313e0 */
s32   UIGroup_Prev(UIGroup *self, UIControl **out);                             /* 0x002314b0 */
void  UIGroup_SelectIndex(UIGroup *self, s32 index);                            /* 0x00231580 */
void  UIGroup_SelectControl(UIGroup *self, UIControl *control);                 /* 0x002315f0 */
void  UIGroup_Right(UIGroup *self, s32 columns);                                /* 0x00231660 */
void  UIGroup_Left(UIGroup *self, s32 columns);                                 /* 0x00231820 */
void  UIGroup_Up(UIGroup *self, s32 n);                                         /* 0x002319e0 */
void  UIGroup_Down(UIGroup *self, s32 n);                                       /* 0x00231af0 */
void  UIGroup_ReadyAll(UIGroup *self);                                          /* 0x00231c00 */
int   UIGroup_AddControl(UIGroup *self, UIControl *control);                    /* 0x00231ca0 */
void  UIGroup_RemoveControls(UIGroup *self);                                    /* 0x00231d30 */
void  UIGroup_ReleaseOthers(UIGroup *self);                                     /* 0x00231df0 */
UIControl *UIGroup_Find(UIGroup *self, s32 index);                              /* 0x00231e80 */
UIControl *UIGroup_FirstEnabled(UIGroup *self);                                 /* 0x00231ec0 */
UIControl *UIGroup_Selected(UIGroup *self);                                     /* 0x00231f10 */
UIControl *UIGroup_Other(UIGroup *self, s32 i);                                 /* 0x00231f20 */
UIControl *UIControl_ctor(UIControl *self, int active);                         /* 0x00231f70 */
UIControl *UIControl_dtor(UIControl *self, short flag);                         /* 0x00232010 */
void  UIControl_ActivateTree(UIControl *self);                                  /* 0x00232080 */
void  UIControl_DeactivateTree(UIControl *self);                                /* 0x002320b0 */
void  UIControl_ActivateWidgets(UIControl *self);                               /* 0x002320e0 */
void  UIControl_DeactivateWidgets(UIControl *self);                             /* 0x00232150 */
void  UIControl_Enable(UIControl *self);                                        /* 0x002321c0 */
void  UIControl_Disable(UIControl *self);                                       /* 0x00232230 */
void  UIControl_Focus(UIControl *self);                                         /* 0x002322a0 */
void  UIControl_Unfocus(UIControl *self);                                       /* 0x00232310 */
void  UIControl_Press(UIControl *self);                                         /* 0x00232390 */
void  UIControl_SetEnabled(UIControl *self, s32 enabled);                       /* 0x00232400 */
int   UIWidget_Slot38(GameObject *self);                                        /* 0x00232490 */
void  UIControl_Ready(UIControl *self);                                         /* 0x002324a0 */
void  UIControl_AddWidget(UIControl *self, GameObject *widget);                 /* 0x00232520 */
int   UIControl_ResizeWidgets(UIControl *self, s32 n);                          /* 0x00232570 */
GameObject *UIControl_Widget(UIControl *self, s32 i);                           /* 0x00232580 */
UIControl *UIControl_NextEnabled(UIControl *self);                              /* 0x002325c0 */
UIControl *UIControl_PrevEnabled(UIControl *self);                              /* 0x002325f0 */
DynamicArray *DynamicArray_Group_ctor(DynamicArray *self, s32 capacity, s32 growBy); /* 0x00232620 */
DynamicArray *DynamicArray_Group_dtor(DynamicArray *self, short flag);          /* 0x00232680 */
void **DynamicArray_Group_At(DynamicArray *self, s32 i);                        /* 0x002326e0 */
int   DynamicArray_Group_Resize(DynamicArray *self, s32 n);                     /* 0x00232750 */
void  DynamicArray_Group_Fill(DynamicArray *self, void *value);                 /* 0x00232930 */

/* a pad's group on a page (8 B) */
typedef struct UIPagePad {
    s32         group;              /* +0x0 its index (-1) */
    UIGroup    *current;            /* +0x4 */
} UIPagePad;

/* UIPage (vtable 0x4583f0 : GameObject, 0x380 B): a front end page - its
   background (texture or movie), the controls (of the manager's widgets)
   ringed by the groups, the widget event handler, the four pads' groups */
typedef struct UIPage {
    GameObject  base;               /* +0x000 */
    char        name[0x100];        /* +0x030 */
    char        background[0x104];  /* +0x130 "Background" ("*INVALID*") */
    UIManager  *manager;            /* +0x234 */
    struct UIWidgetEventHandler *handler; /* +0x238 (a child) */
    s32         pageNo;             /* +0x23c "PageNo" */
    s32         staticWidgets;      /* +0x240 "NumberOfStaticWidgets" */
    s32         controlCount;       /* +0x244 "NumberOfControls" (0 .. count read) */
    s32         groupCount;         /* +0x248 "NumberOfGroups" (0 .. count made) */
    DynamicArray groups;            /* +0x24c UIGroup * */
    UIPagePad **pads;               /* +0x264 [4] */
    TextureMap *backgroundTex;      /* +0x268 */
    struct PSXMediaControl *media;  /* +0x26c the ".pss" background's player (a child) */
    char        movie[0x104];       /* +0x270 the ".pss" background's path */
    s32         movieArg;           /* +0x374 */
    s32         selected;           /* +0x378 shown */
    s32         acceptsInput;       /* +0x37c (1) the handler passes keys on */
} UIPage;

#define UIPAGE_SLOT_KEY         0x78    /* 28 (s32 pad, s32 key): a menu key (1) */
#define UIPAGE_SLOT_LOAD        0x84    /* 31 (name, path, UIManager *) */
#define UIPAGE_SLOT_32          0x88    /* 32 */
#define UIPAGE_SLOT_SET_BACKGROUND 0x8c /* 33 (const char *name, s32 arg) */
#define UIPAGE_SLOT_SET_BACKGROUND_TEX 0x90 /* 34 (TextureMap *) */
#define UIPAGE_SLOT_NEXT_GROUP  0x9c    /* 37 (s32 pad) */
#define UIPAGE_SLOT_NEXT_GROUP_ALL 0xa0 /* 38 (s32 pad) */
#define UIPAGE_SLOT_PREV_GROUP  0xa4    /* 39 (s32 pad) */
#define UIPAGE_SLOT_PREV_GROUP_ALL 0xa8 /* 40 (s32 pad) */
#define UIPAGE_SLOT_CREATE_MEDIA 0xac   /* 41 */
#define UIPAGE_SLOT_CREATE_HANDLER 0xb0 /* 42 */
#define UIPAGE_SLOT_ATTACH_HANDLER 0xb4 /* 43 */
#define UIPAGE_SLOT_DEVICE_ADDED 0xb8   /* 44 (PSXInputDevice *, s32 slot) */
#define UIPAGE_SLOT_DEVICE_REMOVED 0xbc /* 45 (PSXInputDevice *, s32 slot) */

struct PSXInputDevice;

void  UIPage_DeviceAdded(struct PSXInputDevice *dev, s32 slot, void *data);     /* 0x00232970 */
void  UIPage_DeviceRemoved(struct PSXInputDevice *dev, s32 slot, void *data);   /* 0x002329a0 */
UIPage *UIPage_ctor(UIPage *self, int active);                                  /* 0x002329d0 */
UIPage *UIPage_dtor(UIPage *self, short flag);                                  /* 0x00232ab0 */
UIPage *UIPage_Load(UIPage *self, const char *name, const char *path, UIManager *manager); /* 0x00232c30 */
void  UIPage_Slot32(UIPage *self);                                              /* 0x00233220 */
int   UIPage_SetBackground(UIPage *self, const char *name, s32 arg);            /* 0x00233230 */
int   UIPage_SetBackgroundTexture(UIPage *self, TextureMap *texture);           /* 0x00233410 */
void  UIPage_Select(UIPage *self);                                              /* 0x002334c0 */
void  UIPage_Deselect(UIPage *self);                                            /* 0x00233640 */
void  UIPage_NextGroup(UIPage *self, s32 pad);                                  /* 0x00233710 */
void  UIPage_NextGroupAll(UIPage *self, s32 pad);                               /* 0x002337e0 */
void  UIPage_PrevGroup(UIPage *self, s32 pad);                                  /* 0x002338e0 */
void  UIPage_PrevGroupAll(UIPage *self, s32 pad);                               /* 0x002339b0 */
void  UIPage_SelectGroup(UIPage *self, s32 pad, s32 group);                     /* 0x00233ae0 */
void  UIPage_SelectGroupAll(UIPage *self, s32 pad, s32 group);                  /* 0x00233ba0 */
void  UIPage_SelectInGroup(UIPage *self, s32 group, s32 index);                 /* 0x00233ca0 */
void  UIPage_SetPadGroup(UIPage *self, s32 group, s32 index, s32 pad);          /* 0x00233ce0 */
void  UIPage_ClearPadGroup(UIPage *self, s32 pad);                              /* 0x00233e00 */
int   UIPage_PadHasGroup(UIPage *self, s32 pad);                                /* 0x00233ed0 */
void  UIPage_EnableGroup(UIPage *self, s32 group);                              /* 0x00233f00 */
void  UIPage_DisableGroup(UIPage *self, s32 group);                             /* 0x00233f60 */
int   UIPage_SetControlEnabled(UIPage *self, s32 enabled, s32 group, s32 index); /* 0x00233fc0 */
int   UIPage_RenderPre3D(UIPage *self);                                         /* 0x00234020 */
int   UIPage_CreateMedia(UIPage *self);                                         /* 0x00234070 */
s32   UIPage_PadSelIndex(UIPage *self, s32 pad);                                /* 0x002340f0 */
s32   UIPage_PadGroup(UIPage *self, s32 pad);                                   /* 0x00234110 */
s32   UIPage_GroupSelIndex(UIPage *self, s32 group);                            /* 0x00234130 */
UIControl *UIPage_FindControl(UIPage *self, s32 index, s32 pad);                /* 0x00234160 */
GameObject *UIPage_ControlWidget(UIPage *self, s32 group, s32 index, s32 widget); /* 0x00234210 */
GameObject *UIPage_OtherWidget(UIPage *self, s32 group, s32 i, s32 widget);     /* 0x00234270 */
int   UIPage_AddControl(UIPage *self, UIControl *control, s32 group, s32 index); /* 0x002342d0 */
int   UIPage_CreateHandler(UIPage *self);                                       /* 0x00234340 */
int   UIPage_AttachHandler(UIPage *self);                                       /* 0x002343b0 */
void  UIPage_OnDeviceAdded(UIPage *self, struct PSXInputDevice *dev, s32 slot); /* 0x002343e0 */
void  UIPage_OnDeviceRemoved(UIPage *self, struct PSXInputDevice *dev, s32 slot); /* 0x002343f0 */
int   UIPage_OnKey(UIPage *self, s32 pad, s32 key);                                                /* 0x00234400 */
int   UIPage_Tick(UIPage *self, float dt);                                      /* 0x00234410 */
DynamicArray *DynamicArray_Page_ctor(DynamicArray *self, s32 capacity, s32 growBy); /* 0x00234420 */
DynamicArray *DynamicArray_Page_dtor(DynamicArray *self, short flag);           /* 0x00234480 */
void **DynamicArray_Page_At(DynamicArray *self, s32 i);                         /* 0x002344e0 */
int   DynamicArray_Page_Resize(DynamicArray *self, s32 n);                      /* 0x00234550 */
void  DynamicArray_Page_Fill(DynamicArray *self, void *value);                  /* 0x00234730 */

/* a pad's widget (0xc B) */
typedef struct UIKeyNode {
    GameObject *widget;             /* +0x0 */
    s32         active;             /* +0x4 focused when the key came */
    struct UIKeyNode *next;         /* +0x8 */
} UIKeyNode;

typedef struct UIKeyList {
    UIKeyNode  *head;               /* +0x0 */
    UIKeyNode  *tail;               /* +0x4 */
} UIKeyList;

/* UIWidgetEventHandler (vtable 0x4584b0 : GameObject, 0x3c B; 0x40 made):
   each pad's widgets wanting its keys */
typedef struct UIWidgetEventHandler {
    GameObject  base;               /* +0x00 */
    struct UIManager *manager;      /* +0x30 */
    struct UIPage *page;            /* +0x34 */
    UIKeyList **pads;               /* +0x38 [4] */
} UIWidgetEventHandler;

#define UIWEH_SLOT_MAP_KEY      0x74    /* 27 (ev, a2, s32 *pad, s32 *key) */

UIWidgetEventHandler *UIWidgetEventHandler_ctor(UIWidgetEventHandler *self, int active); /* 0x00234770 */
UIWidgetEventHandler *UIWidgetEventHandler_dtor(UIWidgetEventHandler *self, short flag); /* 0x002347b0 */
UIWidgetEventHandler *UIWidgetEventHandler_Init(UIWidgetEventHandler *self, struct UIPage *page,
                                                struct UIManager *manager);     /* 0x00234890 */
void  UIWidgetEventHandler_AddWidget(UIWidgetEventHandler *self, GameObject *widget); /* 0x00234940 */
int   UIWidgetEventHandler_KeyDown(UIWidgetEventHandler *self, struct ControlEvent *ev, s32 a2); /* 0x00234a30 */
int   UIWidgetEventHandler_MapKey(UIWidgetEventHandler *self, struct ControlEvent *ev, s32 a2,
                                  s32 *pad, s32 *key);                          /* 0x00234bb0 */
void  UIWidget_Slot37(GameObject *self);                                        /* 0x00232480 */

/* ---------------------------------------------------------------- widgets */

struct RenderableObject;
struct Character;
struct ControlEvent;

/* UIWidgetSoultree (vtable 0x458cb0 : UIWidget, 0x170 B), also
   UIWidgetSoultreeLightweight (vtable 0x458bf0): a model ("SLT") placed,
   turning about z ("AutoRotate"); the textures named are never put on */
typedef struct UIWidgetSoultree {
    UIWidget    base;               /* +0x000 */
    struct RenderableObject *model; /* +0x068 (its object a child) */
    u8          pad6c[4];
    Vec4        position;           /* +0x070 "Position" */
    Vec4        look;               /* +0x080 "LookVector" */
    Vec4        up;                 /* +0x090 "UpVector" */
    float       autoRotate;         /* +0x0a0 "AutoRotate" (0: still) */
    float       angle;              /* +0x0a4 0 .. 2 pi */
    char        selectedTexture[100];   /* +0x0a8 "SelectedTexture" ("NONE") */
    char        deselectedTexture[100]; /* +0x10c "DeSelectedTexture" ("NONE") */
} UIWidgetSoultree;

typedef UIWidgetSoultree UIWidgetSoultreeLightweight;

/* UIWidgetSoultreeCharacter (vtable 0x458b30 : UIWidget, 0x3a8 B; 0x3b0
   made): a Character ("MCF") playing its motions ("Motion <n>"'s "NAME")
   on select and deselect */
typedef struct UIWidgetSoultreeCharacter {
    UIWidget    base;               /* +0x000 */
    struct Character *character;    /* +0x068 (its object a child) */
    u8          pad6c[4];
    Vec4        position;           /* +0x070 "Position" */
    Vec4        look;               /* +0x080 "LookVector" */
    Vec4        up;                 /* +0x090 "UpVector" */
    char        initialMotion[0x100]; /* +0x0a0 "InitialMotion" ("NONE") */
    char        selectMotion[0x100];  /* +0x1a0 "SelectionMotion" ("NONE") */
    char        deselectMotion[0x100]; /* +0x2a0 "DeSelectionMotion" ("NONE") */
    s32         randomCount;        /* +0x3a0 "NumberOfRandomMotions" */
    char      **randomMotions;      /* +0x3a4 "RandomMotion<n>"'s (0x100 B each) */
    u8          pad3a8[8];
} UIWidgetSoultreeCharacter;

/* the "Justification"s */
#define UIOT_LEFT               0
#define UIOT_CENTER_HORIZONTAL  1
#define UIOT_CENTER_VERTICAL    2
#define UIOT_CENTER_BOTH        3
#define UIOT_RIGHT              4

/* UIWidgetOverlayText (vtable 0x458a70 : UIWidget, 0x1b8 B): lines of
   screen text (TextOverlays, children): "Text" (split at '@' when "Height"
   is given), "Line<n>", a localized "TextID", or "TextDynamicLineCount"
   lines filled later; coloured as highlighted (focused) or disabled */
typedef struct UIWidgetOverlayText {
    UIWidget    base;               /* +0x000 */
    TextOverlay **lines;            /* +0x068 [lineCount] */
    s32         textId;             /* +0x06c the localized string put back by Shutdown (0:
                                       none) */
    char        fontName[0x80];     /* +0x070 "FontName" */
    char        materialName[0x80]; /* +0x0f0 "MaterialName" (the font's) */
    s32         lineCount;          /* +0x170 "NumberOfLines" (1), "TextDynamicLineCount" */
    s32         lineLength;         /* +0x174 "TextDynamicLineLength" */
    s32         justify;            /* +0x178 UIOT_* */
    float       leading;            /* +0x17c "LeadingFactor" (1): the lines' spacing in font
                                       heights */
    s32         dynamic;            /* +0x180 "TextDynamicLineLength" given: the lines kept */
    u32         color;              /* +0x184 "Color" (40, 40, 40) with "Alpha" */
    s32         x;                  /* +0x188 "XPosition" */
    s32         y;                  /* +0x18c "YPosition" */
    s32         height;             /* +0x190 "Height": the lines' spacing (0: the font's) */
    s32         alpha;              /* +0x194 "Alpha" (0xff) */
    float       size;               /* +0x198 "Depth" (1): the text's size */
    s32         hasHighlight;       /* +0x19c "HighlightColor" or "HighlightAlpha" given */
    u32         highlightColor;     /* +0x1a0 */
    s32         highlightAlpha;     /* +0x1a4 (0xff) */
    s32         hasDisabled;        /* +0x1a8 "DisabledColor" or "DisabledAlpha" given */
    u32         disabledColor;      /* +0x1ac */
    s32         disabledAlpha;      /* +0x1b0 (0xff) */
    s32         colorSet;           /* +0x1b4 SetColor called */
} UIWidgetOverlayText;

/* UIWidgetStaticUserRotate (vtable 0x4589b0 : UIWidget, 0xbc B; 0xc0
   made): a model ("SLT") turning about its axes ("XRotate" ..
   "ZVelocity" turns a second) while focused */
typedef struct UIWidgetStaticUserRotate {
    UIWidget    base;               /* +0x000 */
    struct RenderableObject *model; /* +0x068 (its object a child) */
    u8          pad6c[4];
    Vec4        position;           /* +0x070 "Position" (else the model's) */
    Vec4        home;               /* +0x080 the position first set */
    float       xVelocity;          /* +0x090 "XVelocity" */
    float       yVelocity;          /* +0x094 "YVelocity" */
    float       zVelocity;          /* +0x098 "ZVelocity" */
    s32         xRotate;            /* +0x09c "XRotate" */
    s32         yRotate;            /* +0x0a0 "YRotate" */
    s32         zRotate;            /* +0x0a4 "ZRotate" */
    s32         paused;             /* +0x0a8 "StartPaused" (1): unfocused */
    s32         field_ac[3];        /* +0x0ac */
    float       twoPi;              /* +0x0b8 */
    u8          padbc[4];
} UIWidgetStaticUserRotate;

/* UIWidgetStaticUserRotateDL (vtable 0x458770 : UIWidgetStaticUserRotate,
   0x260 B): the same, its model loaded on focus ("DynamicLoad"; after
   loadDelay seconds) and dropped on unfocus ("CleanFromMemory") */
typedef struct UIWidgetStaticUserRotateDL {
    UIWidgetStaticUserRotate base;  /* +0x000 */
    s32         isLit;              /* +0x0c0 "IsLit" */
    u8          padc4[0xc];
    Vec4        look;               /* +0x0d0 "LookVector" */
    Vec4        up;                 /* +0x0e0 "UpVector" */
    char        slt[0x104];         /* +0x0f0 "SLT" */
    s32         loaded;             /* +0x1f4 */
    s32         loadPending;        /* +0x1f8 the delay running */
    s32         cleanFromMemory;    /* +0x1fc "CleanFromMemory" */
    s32         matrixSaved;        /* +0x200 matrix kept from the last model */
    s32         hasPosition;        /* +0x204 "Position" given */
    s32         hasOrientation;     /* +0x208 "LookVector" and "UpVector" given */
    s32         field_20c;          /* +0x20c */
    Vec4        matrix[4];          /* +0x210 */
    float       loadDelay;          /* +0x250 seconds */
    u8          pad254[4];
    s64         loadStart;          /* +0x258 ms */
} UIWidgetStaticUserRotateDL;

/* the movement actions ("Lpad_Left" .. "Start"; n > 0: the control or
   group n) */
#define UIMC_DOWN               -6      /* gridSize rows down */
#define UIMC_UP                 -5
#define UIMC_LEFT               -4      /* gridSize columns left */
#define UIMC_RIGHT              -3
#define UIMC_PREV               -2      /* the previous control (group) */
#define UIMC_NEXT               -1

/* UIWidgetMovementControl (vtable 0x4588f0 : UIWidget, 0xac B; 0xb0
   made): the pad's buttons moving the selection in its group */
typedef struct UIWidgetMovementControl {
    UIWidget    base;               /* +0x00 */
    s32         gridSize;           /* +0x68 "GridSize" */
    s32         actions[16];        /* +0x6c UIMC_* per button */
} UIWidgetMovementControl;

/* UIWidgetMovementGroup (vtable 0x458830 : UIWidget, 0xcc B; 0xd0 made):
   the pad's buttons moving it to another group ("UseAllJoysticks": every
   pad's) */
typedef struct UIWidgetMovementGroup {
    UIWidget    base;               /* +0x00 */
    s32         actions[16];        /* +0x68 UIMC_PREV, UIMC_NEXT or a group */
    s32         field_a8[8];        /* +0xa8 */
    s32         useAllJoysticks;    /* +0xc8 "UseAllJoysticks" */
} UIWidgetMovementGroup;

/* UIWidgetIcon (vtable 0x4586b0 : UIWidget, 0x74 B; 0x78 made): a
   textured rectangle ("Material" or "Texture") */
typedef struct UIWidgetIcon {
    UIWidget    base;               /* +0x00 */
    ScreenObject *object;           /* +0x68 */
    u8          pad6c[4];
    s32         materialId;         /* +0x70 its geometry's (-1) */
} UIWidgetIcon;

/* UIWidgetSelectableIcon (vtable 0x4585f0 : UIWidget, 0x100 B): one
   rectangle drawn focused ("Selected..."), another not ("Deselected...") */
typedef struct UIWidgetSelectableIcon {
    UIWidget    base;               /* +0x00 */
    ScreenObject selected;          /* +0x68 "SelectedTexture" */
    ScreenObject deselected;        /* +0xb4 "DeselectedTexture" */
} UIWidgetSelectableIcon;

/* an orientation the rotating soultrees of an id share (0x40 B) */
typedef struct UISharedOrientation {
    s32         id;                 /* +0x00 "SharedOrientationID" */
    u8          pad04[0xc];
    Vec4        look;               /* +0x10 */
    Vec4        up;                 /* +0x20 */
    struct UISharedOrientation *next; /* +0x30 */
    u8          pad34[0xc];
} UISharedOrientation;

/* a rotating soultree's settings, given in code (0x164 B; 0x170 with the
   vectors' alignment) */
typedef struct UISoultreeRotateInfo {
    float       velocity[3];        /* +0x000 */
    s32         rotate[3];          /* +0x00c */
    s32         startPaused;        /* +0x018 */
    s32         isLit;              /* +0x01c */
    Vec4        position;           /* +0x020 */
    Vec4        look;               /* +0x030 */
    Vec4        up;                 /* +0x040 */
    char        slt[0x104];         /* +0x050 */
    s32         cleanFromMemory;    /* +0x154 */
    s32         dynamicLoad;        /* +0x158 */
    s32         shared;             /* +0x15c */
    s32         sharedId;           /* +0x160 */
    u8          pad164[0xc];
} UISoultreeRotateInfo;

/* UIWidgetSoultreeRotate (vtable 0x458530 : UIWidget, 0x268 B; 0x270
   made): a model ("SLT", in a search space) turning about its axes while
   focused, its orientation kept square and maybe shared
   ("SharedOrientation"); loaded on focus with "DynamicLoad" */
typedef struct UIWidgetSoultreeRotate {
    UIWidget    base;               /* +0x000 */
    struct RenderableObject *model; /* +0x068 (its object a child) */
    u8          pad6c[4];
    Vec4        position;           /* +0x070 "Position" (else the model's) */
    Vec4        field_80;           /* +0x080 */
    float       xVelocity;          /* +0x090 "XVelocity": turns a second */
    float       yVelocity;          /* +0x094 */
    float       zVelocity;          /* +0x098 */
    s32         xRotate;            /* +0x09c "XRotate" */
    s32         yRotate;            /* +0x0a0 */
    s32         zRotate;            /* +0x0a4 */
    s32         paused;             /* +0x0a8 "StartPaused" (1): unfocused */
    s32         isLit;              /* +0x0ac "IsLit" */
    s32         shared;             /* +0x0b0 "SharedOrientation" */
    Vec4       *sharedLook;         /* +0x0b4 its UISharedOrientation's */
    Vec4       *sharedUp;           /* +0x0b8 */
    u8          padbc[4];
    Vec4        look;               /* +0x0c0 "LookVector" */
    Vec4        up;                 /* +0x0d0 "UpVector" */
    char        slt[0x104];         /* +0x0e0 "SLT" */
    s32         loaded;             /* +0x1e4 */
    s32         loadPending;        /* +0x1e8 the delay running */
    s32         cleanFromMemory;    /* +0x1ec "CleanFromMemory" */
    s32         field_1f0;          /* +0x1f0 */
    s32         hasPosition;        /* +0x1f4 "Position" given */
    s32         hasOrientation;     /* +0x1f8 "LookVector" and "UpVector" given */
    s32         field_1fc;          /* +0x1fc */
    Vec4        matrix[4];          /* +0x200 the model's when unloaded */
    float       loadDelay;          /* +0x240 seconds */
    void       *space;              /* +0x244 the search space the model joins */
    s32         dynamicLoad;        /* +0x248 "DynamicLoad" */
    s32         field_24c[3];       /* +0x24c */
    float       twoPi;              /* +0x258 */
    u8          pad25c[4];
    s64         loadStart;          /* +0x260 ms */
    u8          pad268[8];          /* (new'd as 0x270 B) */
} UIWidgetSoultreeRotate;

UIWidget *UIWidget_ctor(UIWidget *self, GameObject *owner, int active);        /* 0x00234ed0 */
UIWidget *UIWidget_dtor(UIWidget *self, short flag);                            /* 0x00234f50 */
UIWidget *UIWidget_Init(UIWidget *self, s32 kind, ParameterBlock *pb);          /* 0x00234fb0 */
void  UIWidget_Focus(UIWidget *self);                                           /* 0x00235050 */
void  UIWidget_Unfocus(UIWidget *self);                                         /* 0x002350d0 */
void  UIWidget_Enable(UIWidget *self);                                          /* 0x00235140 */
void  UIWidget_Disable(UIWidget *self);                                         /* 0x00235150 */
void  UIWidget_Press(UIWidget *self);                                           /* 0x00235160 */
void  UIWidget_Ready(UIWidget *self);                                           /* 0x00235170 */
void  UIWidget_OnKey(UIWidget *self, struct ControlEvent *ev, s32 a2, s32 pad, s32 key); /* 0x00235180 */
void  UIWidget_SetFocused(UIWidget *self, s32 focused);                         /* 0x00235190 */
UIWidgetSoultree *UIWidgetSoultree_ctor(UIWidgetSoultree *self, GameObject *owner,
                                        int active);                            /* 0x002351b0 */
UIWidgetSoultree *UIWidgetSoultree_dtor(UIWidgetSoultree *self, short flag);    /* 0x00235250 */
UIWidgetSoultree *UIWidgetSoultree_Init(UIWidgetSoultree *self, s32 kind, ParameterBlock *pb); /* 0x002352b0 */
int   UIWidgetSoultree_Tick(UIWidgetSoultree *self, float dt);                  /* 0x00235460 */
void  UIWidgetSoultree_Ready(UIWidgetSoultree *self);                           /* 0x002354a0 */
void  UIWidgetSoultree_Focus(UIWidgetSoultree *self);                           /* 0x002354f0 */
void  UIWidgetSoultree_Unfocus(UIWidgetSoultree *self);                         /* 0x00235520 */
void  UIWidgetSoultree_Press(UIWidgetSoultree *self);                           /* 0x00235550 */
void  UIWidgetSoultree_Spin(UIWidgetSoultree *self, float dt);                  /* 0x00235580 */
int   UIWidgetSoultree_ShowSelected(UIWidgetSoultree *self);                    /* 0x00235660 */
int   UIWidgetSoultree_ShowDeselected(UIWidgetSoultree *self);                  /* 0x00235670 */
UIWidgetSoultreeLightweight *UIWidgetSoultreeLightweight_ctor(UIWidgetSoultreeLightweight *self,
                                                              GameObject *owner,
                                                              int active);      /* 0x00235680 */
UIWidgetSoultreeLightweight *UIWidgetSoultreeLightweight_dtor(UIWidgetSoultreeLightweight *self,
                                                              short flag);      /* 0x00235710 */
UIWidgetSoultreeLightweight *UIWidgetSoultreeLightweight_Init(UIWidgetSoultreeLightweight *self,
                                                              s32 kind,
                                                              ParameterBlock *pb); /* 0x00235770 */
int   UIWidgetSoultreeLightweight_Tick(UIWidgetSoultreeLightweight *self, float dt); /* 0x00235920 */
void  UIWidgetSoultreeLightweight_Ready(UIWidgetSoultreeLightweight *self);    /* 0x00235960 */
void  UIWidgetSoultreeLightweight_Focus(UIWidgetSoultreeLightweight *self);    /* 0x002359b0 */
void  UIWidgetSoultreeLightweight_Unfocus(UIWidgetSoultreeLightweight *self);  /* 0x002359e0 */
void  UIWidgetSoultreeLightweight_Press(UIWidgetSoultreeLightweight *self);    /* 0x00235a10 */
void  UIWidgetSoultreeLightweight_Spin(UIWidgetSoultreeLightweight *self, float dt); /* 0x00235a40 */
int   UIWidgetSoultreeLightweight_ShowSelected(UIWidgetSoultreeLightweight *self); /* 0x00235af0 */
int   UIWidgetSoultreeLightweight_ShowDeselected(UIWidgetSoultreeLightweight *self); /* 0x00235b00 */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_ctor(UIWidgetSoultreeCharacter *self,
                                                          GameObject *owner, int active); /* 0x00235b10 */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_dtor(UIWidgetSoultreeCharacter *self,
                                                          short flag);          /* 0x00235ba0 */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_Init(UIWidgetSoultreeCharacter *self,
                                                          s32 kind, ParameterBlock *pb); /* 0x00235c80 */
UIWidgetSoultreeCharacter *UIWidgetSoultreeCharacter_InitDefault(UIWidgetSoultreeCharacter *self,
                                                                 s32 kind);     /* 0x00236090 */
int   UIWidgetSoultreeCharacter_Tick(UIWidgetSoultreeCharacter *self, float dt); /* 0x002360f0 */
int   UIWidgetSoultreeCharacter_Render3D(UIWidgetSoultreeCharacter *self);     /* 0x00236150 */
void  UIWidgetSoultreeCharacter_Insert(UIWidgetSoultreeCharacter *self, void *space,
                                       s32 mode);                               /* 0x00236160 */
void  UIWidgetSoultreeCharacter_Remove(UIWidgetSoultreeCharacter *self);       /* 0x002361c0 */
void  UIWidgetSoultreeCharacter_Ready(UIWidgetSoultreeCharacter *self);        /* 0x002361d0 */
void  UIWidgetSoultreeCharacter_Focus(UIWidgetSoultreeCharacter *self);        /* 0x00236270 */
void  UIWidgetSoultreeCharacter_Unfocus(UIWidgetSoultreeCharacter *self);      /* 0x002362e0 */
void  UIWidgetSoultreeCharacter_Press(UIWidgetSoultreeCharacter *self);        /* 0x00236350 */
UIWidgetOverlayText *UIWidgetOverlayText_ctor(UIWidgetOverlayText *self, GameObject *owner,
                                              int active);                      /* 0x002363c0 */
UIWidgetOverlayText *UIWidgetOverlayText_dtor(UIWidgetOverlayText *self, short flag); /* 0x00236440 */
UIWidgetOverlayText *UIWidgetOverlayText_Init(UIWidgetOverlayText *self, s32 kind,
                                              ParameterBlock *pb);              /* 0x002364c0 */
UIWidgetOverlayText *UIWidgetOverlayText_InitDefault(UIWidgetOverlayText *self, s32 kind); /* 0x00236e70 */
void  UIWidgetOverlayText_SetLines(UIWidgetOverlayText *self, char *text);     /* 0x00236e80 */
void  UIWidgetOverlayText_FillLines(UIWidgetOverlayText *self, char *text);    /* 0x002371b0 */
void  UIWidgetOverlayText_SetText(UIWidgetOverlayText *self, char *text);      /* 0x00237340 */
int   UIWidgetOverlayText_Shutdown(UIWidgetOverlayText *self);                 /* 0x00237380 */
void  UIWidgetOverlayText_SetTextId(UIWidgetOverlayText *self, s32 id);        /* 0x002373b0 */
void  UIWidgetOverlayText_MoveTo(UIWidgetOverlayText *self, s32 x, s32 y);     /* 0x00237420 */
Vec4 *UIWidgetOverlayText_GetPosition(Vec4 *out, UIWidgetOverlayText *self);   /* 0x002374f0 */
void  UIWidgetOverlayText_Focus(UIWidgetOverlayText *self);                    /* 0x00237520 */
void  UIWidgetOverlayText_Unfocus(UIWidgetOverlayText *self);                  /* 0x00237620 */
void  UIWidgetOverlayText_Enable(UIWidgetOverlayText *self);                   /* 0x00237760 */
void  UIWidgetOverlayText_Disable(UIWidgetOverlayText *self);                  /* 0x002377c0 */
void  UIWidgetOverlayText_Press(UIWidgetOverlayText *self);                    /* 0x00237890 */
void  UIWidgetOverlayText_SetColor(UIWidgetOverlayText *self, u32 color);      /* 0x00237920 */
void  UIWidgetOverlayText_FadeTo(UIWidgetOverlayText *self, u32 alpha, float time); /* 0x002379a0 */
UIWidgetStaticUserRotate *UIWidgetStaticUserRotate_ctor(UIWidgetStaticUserRotate *self,
                                                        GameObject *owner, int active); /* 0x00237a30 */
UIWidgetStaticUserRotate *UIWidgetStaticUserRotate_dtor(UIWidgetStaticUserRotate *self,
                                                        short flag);            /* 0x00237ad0 */
UIWidgetStaticUserRotate *UIWidgetStaticUserRotate_Init(UIWidgetStaticUserRotate *self, s32 kind,
                                                        ParameterBlock *pb);    /* 0x00237b30 */
void  UIWidgetStaticUserRotate_Focus(UIWidgetStaticUserRotate *self);          /* 0x00237da0 */
void  UIWidgetStaticUserRotate_Unfocus(UIWidgetStaticUserRotate *self);        /* 0x00237de0 */
int   UIWidgetStaticUserRotate_Tick(UIWidgetStaticUserRotate *self, float dt); /* 0x00237e20 */
void  UIWidgetStaticUserRotate_Place(UIWidgetStaticUserRotate *self, float dt); /* 0x00237eb0 */
void  UIWidgetStaticUserRotate_RotateX(UIWidgetStaticUserRotate *self, float dt); /* 0x00237ee0 */
void  UIWidgetStaticUserRotate_RotateY(UIWidgetStaticUserRotate *self, float dt); /* 0x00237f30 */
void  UIWidgetStaticUserRotate_RotateZ(UIWidgetStaticUserRotate *self, float dt); /* 0x00237f80 */
UIWidgetMovementControl *UIWidgetMovementControl_ctor(UIWidgetMovementControl *self,
                                                      GameObject *owner, int active); /* 0x00237fd0 */
UIWidgetMovementControl *UIWidgetMovementControl_dtor(UIWidgetMovementControl *self,
                                                      short flag);              /* 0x00238050 */
UIWidgetMovementControl *UIWidgetMovementControl_Init(UIWidgetMovementControl *self, s32 kind,
                                                      ParameterBlock *pb);      /* 0x002380b0 */
void  UIWidgetMovementControl_OnKey(UIWidgetMovementControl *self, struct ControlEvent *ev,
                                    s32 a2, s32 pad, s32 key);                  /* 0x00238280 */
void  UIWidgetMovementControl_OnButton(UIWidgetMovementControl *self, s32 i, s32 pad,
                                       s32 button);                             /* 0x002384c0 */
void  UIWidgetMovementControl_Focus(UIWidgetMovementControl *self);            /* 0x002385e0 */
void  UIWidgetMovementControl_Unfocus(UIWidgetMovementControl *self);          /* 0x00238620 */
UIWidgetMovementGroup *UIWidgetMovementGroup_ctor(UIWidgetMovementGroup *self, GameObject *owner,
                                                  int active);                  /* 0x00238660 */
UIWidgetMovementGroup *UIWidgetMovementGroup_dtor(UIWidgetMovementGroup *self, short flag); /* 0x002386b0 */
UIWidgetMovementGroup *UIWidgetMovementGroup_Init(UIWidgetMovementGroup *self, s32 kind,
                                                  ParameterBlock *pb);          /* 0x00238710 */
void  UIWidgetMovementGroup_OnKey(UIWidgetMovementGroup *self, struct ControlEvent *ev, s32 a2,
                                  s32 pad, s32 key);                            /* 0x002388e0 */
void  UIWidgetMovementGroup_OnButton(UIWidgetMovementGroup *self, s32 i, s32 pad,
                                     s32 button);                               /* 0x00238aa0 */
void  UIWidgetMovementGroup_Focus(UIWidgetMovementGroup *self);                /* 0x00238bc0 */
void  UIWidgetMovementGroup_Unfocus(UIWidgetMovementGroup *self);              /* 0x00238c00 */
UIWidgetStaticUserRotateDL *UIWidgetStaticUserRotateDL_ctor(UIWidgetStaticUserRotateDL *self,
                                                            GameObject *owner,
                                                            int active);        /* 0x00238c40 */
UIWidgetStaticUserRotateDL *UIWidgetStaticUserRotateDL_Init(UIWidgetStaticUserRotateDL *self,
                                                            s32 kind,
                                                            ParameterBlock *pb); /* 0x00238cd0 */
void  UIWidgetStaticUserRotateDL_Focus(UIWidgetStaticUserRotateDL *self);      /* 0x00238eb0 */
void  UIWidgetStaticUserRotateDL_Unfocus(UIWidgetStaticUserRotateDL *self);    /* 0x00238ff0 */
int   UIWidgetStaticUserRotateDL_Load(UIWidgetStaticUserRotateDL *self);       /* 0x00239050 */
int   UIWidgetStaticUserRotateDL_Unload(UIWidgetStaticUserRotateDL *self);     /* 0x00239180 */
int   UIWidgetStaticUserRotateDL_Tick(UIWidgetStaticUserRotateDL *self, float dt); /* 0x002391f0 */
UIWidgetIcon *UIWidgetIcon_ctor(UIWidgetIcon *self, GameObject *owner, int active); /* 0x00239360 */
UIWidgetIcon *UIWidgetIcon_dtor(UIWidgetIcon *self, short flag);                /* 0x002393a0 */
UIWidgetIcon *UIWidgetIcon_Init(UIWidgetIcon *self, s32 kind, ParameterBlock *pb); /* 0x00239420 */
UIWidgetIcon *UIWidgetIcon_InitDefault(UIWidgetIcon *self, s32 kind);          /* 0x00239940 */
int   UIWidgetIcon_Render3D(UIWidgetIcon *self);                               /* 0x00239950 */
void  UIWidgetIcon_MoveTo(UIWidgetIcon *self, s32 x, s32 y);                   /* 0x00239980 */
Vec4 *UIWidgetIcon_GetPosition(Vec4 *out, UIWidgetIcon *self);                 /* 0x002399b0 */
void  UIWidgetIcon_Focus(UIWidgetIcon *self);                                  /* 0x002399e0 */
void  UIWidgetIcon_Unfocus(UIWidgetIcon *self);                                /* 0x002399f0 */
int   UIWidgetIcon_Tick(UIWidgetIcon *self, float dt);                         /* 0x00239a00 */
void  UIWidgetIcon_SetAlpha(UIWidgetIcon *self, s16 alpha);                    /* 0x00239a10 */
s32   UIWidgetIcon_SetMaterial(UIWidgetIcon *self, s32 materialId);            /* 0x00239a20 */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_ctor(UIWidgetSelectableIcon *self,
                                                    GameObject *owner, int active); /* 0x00239a90 */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_dtor(UIWidgetSelectableIcon *self,
                                                    short flag);                /* 0x00239ae0 */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_Init(UIWidgetSelectableIcon *self, s32 kind,
                                                    ParameterBlock *pb);        /* 0x00239b60 */
UIWidgetSelectableIcon *UIWidgetSelectableIcon_InitDefault(UIWidgetSelectableIcon *self,
                                                           s32 kind);           /* 0x0023a3c0 */
int   UIWidgetSelectableIcon_Render3D(UIWidgetSelectableIcon *self);           /* 0x0023a3d0 */
void  UIWidgetSelectableIcon_Focus(UIWidgetSelectableIcon *self);              /* 0x0023a420 */
void  UIWidgetSelectableIcon_Unfocus(UIWidgetSelectableIcon *self);            /* 0x0023a430 */
int   UIWidgetSelectableIcon_Tick(UIWidgetSelectableIcon *self, float dt);     /* 0x0023a440 */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_ctor(UIWidgetSoultreeRotate *self,
                                                    GameObject *owner, int active); /* 0x0023a450 */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_dtor(UIWidgetSoultreeRotate *self,
                                                    short flag);                /* 0x0023a570 */
s32   UIWidgetSoultreeRotate_Release(UIWidgetSoultreeRotate *self);            /* 0x0023a610 */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_Init(UIWidgetSoultreeRotate *self, void *space,
                                                    s32 kind, ParameterBlock *pb); /* 0x0023a640 */
UIWidgetSoultreeRotate *UIWidgetSoultreeRotate_InitFrom(UIWidgetSoultreeRotate *self,
                                                        void *space, s32 kind,
                                                        const UISoultreeRotateInfo *info); /* 0x0023a8c0 */
void  UIWidgetSoultreeRotate_Focus(UIWidgetSoultreeRotate *self);              /* 0x0023a9c0 */
void  UIWidgetSoultreeRotate_Unfocus(UIWidgetSoultreeRotate *self);            /* 0x0023ab30 */
int   UIWidgetSoultreeRotate_Tick(UIWidgetSoultreeRotate *self, float dt);     /* 0x0023abb0 */
void  UIWidgetSoultreeRotate_Spin(UIWidgetSoultreeRotate *self, float dt);     /* 0x0023ad10 */
void  UIWidgetSoultreeRotate_RotateX(UIWidgetSoultreeRotate *self, float dt);  /* 0x0023aed0 */
void  UIWidgetSoultreeRotate_RotateY(UIWidgetSoultreeRotate *self, float dt);  /* 0x0023af20 */
void  UIWidgetSoultreeRotate_RotateZ(UIWidgetSoultreeRotate *self, float dt);  /* 0x0023af70 */
int   UIWidgetSoultreeRotate_Load(UIWidgetSoultreeRotate *self);               /* 0x0023afc0 */
int   UIWidgetSoultreeRotate_Unload(UIWidgetSoultreeRotate *self);             /* 0x0023b130 */
int   UIWidgetSoultreeRotate_Render3D(UIWidgetSoultreeRotate *self);           /* 0x0023b1e0 */
void  UIWidgetSoultreeRotate_SetCleanFromMemory(UIWidgetSoultreeRotate *self, s32 clean); /* 0x0023b1f0 */
s32   UIWidgetSoultreeRotate_Share(UIWidgetSoultreeRotate *self, s32 id);      /* 0x0023b200 */
void  UIWidgetSoultreeRotate_FreeShared(void);                                 /* 0x0023b310 */
void  UIWidgetSoultreeRotate_SetOrientation(UIWidgetSoultreeRotate *self, UIVecArg look,
                                            UIVecArg up);                       /* 0x0023b360 */
void  UIWidgetSoultreeRotate_SetRotation(UIWidgetSoultreeRotate *self, const float *q); /* 0x0023b4c0 */
void  UIWidgetSoultreeRotate_GetRotation(UIWidgetSoultreeRotate *self, float *q); /* 0x0023b660 */
void  UIWidgetSoultreeRotate_GetAxes(UIWidgetSoultreeRotate *self, Vec4 *look, Vec4 *up); /* 0x0023ba40 */
UIWidget *UIWidget_InitDefault(UIWidget *self, s32 kind);                       /* 0x0023ba60 */
void  UIWidget_GetPosition(Vec4 *out, UIWidget *self);                          /* 0x0023ba70 */
void  UIWidget_MoveTo(UIWidget *self, s32 x, s32 y);                            /* 0x0023ba80 */
void  UIWidget_SetAlpha(UIWidget *self, s16 alpha);                             /* 0x0023ba90 */
UIWidgetStaticUserRotateDL *UIWidgetStaticUserRotateDL_dtor(UIWidgetStaticUserRotateDL *self,
                                                            short flag);        /* 0x0023baa0 */

/* ---- the game's front end (QuadzillaUIGlobalManager.cpp) ---- */

struct ResponseEmitter;
struct SearchNode;
struct SearchList;

/* QuadzillaUIGlobalManager (vtable 0x459690 : UIGlobalManager, 0x198 B):
   the game's UI - its page managers (the pre-game front end, the solo
   pages), its own widget kinds, the UI's sounds and music, the ambient
   rider, the 3D widgets' search node and the views around them */
typedef struct QuadzillaUIGlobalManager {
    UIGlobalManager base;           /* +0x000 */
    GameObject *field_158;          /* +0x158 released by the dtor (not set here) */
    struct ResponseEmitter *sounds; /* +0x15c "UI\ui.aud" */
    struct UISoundList *music;      /* +0x160 "UIMusic"'s tracks (curated/jukebox.h) */
    GameObject *ambient;            /* +0x164 "GlobalAmbientWidget" (a Q_Ambient_Character) */
    struct SearchNode *space;       /* +0x168 the 3D widgets' search node */
    struct SearchList *listA;       /* +0x16c its two lists */
    struct SearchList *listB;       /* +0x170 */
    void       *viewBegin;          /* +0x174 a PSXViewportChangeTweak ("viewBegin") */
    void       *viewEnd;            /* +0x178 ("viewEnd") */
    u8          field_17c;          /* +0x17c 0 */
    u8          field_17d;          /* +0x17d 1 */
    u8          pad17e[2];
    s32         field_180[4];       /* +0x180 -1 */
    s32         kind;               /* +0x190 the page manager's: 5 solo, 6 pre-game (2) */
    s32         field_194;          /* +0x194 */
} QuadzillaUIGlobalManager;

#define QUIGM_KIND_SOLO         5       /* QuadzillaUISoloManager */
#define QUIGM_KIND_PREGAME      6       /* QuadzillaUIPreGameManager */

QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_ctor(QuadzillaUIGlobalManager *self,
                                                        int active);            /* 0x00254a50 */
QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_dtor(QuadzillaUIGlobalManager *self,
                                                        short flag);            /* 0x00254ae0 */
QuadzillaUIGlobalManager *QuadzillaUIGlobalManager_Init(QuadzillaUIGlobalManager *self, s32 a1,
                                                        s32 a2, s32 page);      /* 0x00254c40 */
int   QuadzillaUIGlobalManager_Setup(QuadzillaUIGlobalManager *self, s32 kind, s32 a2); /* 0x00254f50 */
int   QuadzillaUIGlobalManager_SetPage(QuadzillaUIGlobalManager *self, s32 kind, s32 page); /* 0x002550d0 */
void  QuadzillaUIGlobalManager_PlaySound(QuadzillaUIGlobalManager *self, s32 index,
                                         int restart);                          /* 0x00255180 */
GameObject *QuadzillaUIGlobalManager_CreateWidget(QuadzillaUIGlobalManager *self,
                                                  ParameterBlock *pb, const char *type); /* 0x002551b0 */
void  QuadzillaUIGlobalManager_ReleaseInfo(QuadzillaUIGlobalManager *self);     /* 0x00255800 */
void  QuadzillaUIGlobalManager_RestoreInfo(QuadzillaUIGlobalManager *self);     /* 0x00255880 */
int   QuadzillaUIGlobalManager_LoadConfig(QuadzillaUIGlobalManager *self);      /* 0x002558f0 */
void  QuadzillaUIGlobalManager_ShowAmbient(QuadzillaUIGlobalManager *self, s32 on); /* 0x002559d0 */
void  QuadzillaUIGlobalManager_CreateProfiles(QuadzillaUIGlobalManager *self);  /* 0x00255a40 */
int   QuadzillaUIGlobalManager_LoadSounds(QuadzillaUIGlobalManager *self);      /* 0x00255b50 */

#endif /* CURATED_UI_H */
