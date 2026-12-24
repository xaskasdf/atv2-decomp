/* UIGlobalManager.cpp - the front end's global manager (0x22eac0-0x22fcbf):
 * UIGlobalManager, the base of the game's QuadzillaUIGlobalManager: the
 * global widgets read from "<dir>gwidgets.dat" (made by kind), the page
 * shown, and a few files streamed off the CD into fixed buffers (one
 * reading, one waiting).
 */
#include "curated/ui.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_game.h"     /* QuadzillaGame */
#include "curated/data_access.h"        /* DataAccess */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_renderer, g_fileReader */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7980 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7990 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a79a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a79b0 (not used) */

extern int   DataAccess_CdRead(DataAccess *self, void *file, void *dst, s32 n);  /* 0x00183b30 */
extern int   DataAccess_CdStop(DataAccess *self);                               /* 0x00183bb0 */
extern int   DataAccess_CdPoll(DataAccess *self, u32 *read, s32 *error, s32 wait); /* 0x00183be0 */
extern int   DataAccess_CdBusy(DataAccess *self);                               /* 0x00183c30 */
extern PSXSurfaceShaderList *PSXSurfaceShaderList_ctor(PSXSurfaceShaderList *self); /* 0x001bab60 */
extern void *fopen(const char *path, const char *mode);                         /* 0x0033f510 */
extern int   fclose(void *file);                                                /* 0x0033fc70 */
extern "C" int   stricmp(const char *a, const char *b);                             /* 0x0036f6b0 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */

static const char kFile[] = "UIGlobalManager.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define SSL_SLOT_DTOR           0x08    /* the shader list's (vptr at +0x400c) */

/* 0x0022eac0 (92 B) no widgets, no streams */
UIGlobalManager *UIGlobalManager_ctor(UIGlobalManager *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = UIGlobalManager_vtable;
    self->widgets = NULL;
    self->widgetCount = 0;
    self->page = NULL;
    self->dir[0] = '\0';
    self->streams = NULL;
    self->streamCount = 0;
    self->streamSize = 0;
    self->playing = -1;
    self->queued = -1;
    return self;
}

/* 0x0022eb20 (292 B) the widgets released, the surface shader list
   deleted, the streams freed */
UIGlobalManager *UIGlobalManager_dtor(UIGlobalManager *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.vptr = UIGlobalManager_vtable;
        if (self->widgets != NULL) {
            for (i = 0; i < self->widgetCount; i++) {
                if (self->widgets[i] != NULL) {
                    GO_CALL(self->widgets[i], GO_SLOT_RELEASE, void (*)(GameObject *))(self->widgets[i]);
                    self->widgets[i] = NULL;
                }
            }
            Mem_Free(self->widgets, kFile, 49);
            self->widgets = NULL;
        }
        if (g_surfaceShaderList != NULL) {
            if (g_surfaceShaderList != NULL)
                VIRTUAL_CALL(g_surfaceShaderList, vptr, SSL_SLOT_DTOR, void (*)(PSXSurfaceShaderList *, s32))(
                    g_surfaceShaderList, 1);
            g_surfaceShaderList = NULL;
        }
        UIGlobalManager_FreeStreams(self);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0022ec50 (256 B) count streams sharing size bytes of buffers (once).
   1 */
int UIGlobalManager_AllocStreams(UIGlobalManager *self, s32 count, s32 size)
{
    u32 each;
    s32 i;

    if (self->streams == NULL) {
        each = (u32)size / (u32)count;
        self->streamCount = count;
        self->streamSize = size;
        self->streams = (UIStream *)Mem_Alloc(self->streamCount * 0xc, kFile, 82);
        for (i = 0; i < self->streamCount; i++) {
            self->streams[i].buffer = Mem_AllocAligned(0x40, each, kFile, 86);
            self->streams[i].name = (char *)Mem_Alloc(0x104, kFile, 87);
            strcpy(self->streams[i].name, "");
            self->streams[i].file = NULL;
        }
    }
    return 1;
}

/* 0x0022ed50 (216 B) the buffers freed, the files closed */
void UIGlobalManager_FreeStreams(UIGlobalManager *self)
{
    s32 i;

    if (self->streams != NULL) {
        for (i = 0; i < self->streamCount; i++) {
            if (self->streams[i].buffer != NULL)
                Mem_Free(self->streams[i].buffer, kFile, 105);
            if (self->streams[i].name != NULL)
                Mem_FreeUntagged(self->streams[i].name);
            if (self->streams[i].file != NULL)
                fclose(self->streams[i].file);
        }
        Mem_FreeUntagged(self->streams);
        self->streams = NULL;
        self->playing = -1;
        self->queued = -1;
    }
}

/* 0x0022ee30 (480 B) the file name streamed into a free buffer (the CD
   stopped first when idle, or for a restart the one reading dropped):
   read now, or queued while the CD is busy. 0 when none could start */
int UIGlobalManager_PlayStream(UIGlobalManager *self, const char *name, s32 restart)
{
    s32 busy;
    s32 stopped;
    s32 i;

    if (self->streams != NULL) {
        busy = DataAccess_CdBusy((DataAccess *)g_fileReader);
        stopped = !busy;
        if (busy != 0 && self->playing != -1 && restart != 0) {
            if (DataAccess_CdStop((DataAccess *)g_fileReader)) {
                fclose(self->streams[self->playing].file);
                stopped = 1;
                self->streams[self->playing].file = NULL;
                self->playing = -1;
            }
        } else if (self->playing == -1 && busy != 0) {
            DataAccess_CdStop((DataAccess *)g_fileReader);
            stopped = 1;
        }
        if (stopped) {
            for (i = 0; i < self->streamCount; i++) {
                if (self->streams[i].file != NULL)
                    continue;
                self->streams[i].file = fopen(name, "r");
                if (self->streams[i].file != NULL) {
                    u32 n = (u32)self->streamSize / (u32)self->streamCount;

                    strcpy(self->streams[i].name, name);
                    if (DataAccess_CdRead((DataAccess *)g_fileReader, self->streams[i].file,
                                      self->streams[i].buffer, n))
                        self->playing = i;
                    else
                        self->queued = i;
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}

/* 0x0022f010 (288 B) the stream of name stopped (the CD too when it
   reads it), its file closed. 0 when there is none */
int UIGlobalManager_StopStream(UIGlobalManager *self, const char *name)
{
    s32 i;

    if (self->streams != NULL) {
        for (i = 0; i < self->streamCount; i++) {
            if (stricmp(name, self->streams[i].name) != 0)
                continue;
            if (self->playing == i) {
                if (DataAccess_CdBusy((DataAccess *)g_fileReader))
                    DataAccess_CdStop((DataAccess *)g_fileReader);
                self->playing = -1;
                if (self->queued == self->playing)
                    self->queued = -1;
            }
            if (self->streams[i].file != NULL) {
                fclose(self->streams[i].file);
                self->streams[i].file = NULL;
            }
            strcpy(self->streams[i].name, "");
            return 1;
        }
    }
    return 0;
}

/* 0x0022f130 (168 B) the buffer of name's stream (NULL none) */
void *UIGlobalManager_StreamBuffer(UIGlobalManager *self, const char *name)
{
    s32 i;

    if (self->streams != NULL) {
        for (i = 0; i < self->streamCount; i++) {
            if (stricmp(name, self->streams[i].name) == 0)
                return self->streams[i].buffer;
        }
    }
    return NULL;
}

/* 0x0022f1e0 (268 B) the stream reading (or the queued one, started)
   waited for and closed. 1 */
int UIGlobalManager_FinishStream(UIGlobalManager *self)
{
    UIStream *s;
    u32 read;
    s32 error;

    if (!(self->streams == NULL || (self->queued == -1 && self->playing == -1))) {
        read = 0;
        if (self->queued != -1) {
            if (DataAccess_CdRead((DataAccess *)g_fileReader, self->streams[self->queued].file,
                                  self->streams[self->queued].buffer,
                                  (u32)self->streamSize / (u32)self->streamCount)) {
                self->playing = self->queued;
                self->queued = -1;
            }
        }
        DataAccess_CdPoll((DataAccess *)g_fileReader, &read, &error, 1);
        fclose(self->streams[self->playing].file);
        self->streams[self->playing].file = NULL;
        self->playing = -1;
    }
    return 1;
}

/* 0x0022f2f0 (204 B) vtable slot 27: the game's stage the init's; the
   surface shader list made (once); the global widgets read, the page
   selected, the subclass's setup. NULL on a failure */
UIGlobalManager *UIGlobalManager_Init(UIGlobalManager *self, s32 a1, s32 a2, s32 page)
{
    void *p;

    GAME()->base.base.stage = GAMESTAGE_INIT;
    if (g_surfaceShaderList == NULL && (p = Mem_New(0x402c, kFile, 322)) != NULL)
        PSXSurfaceShaderList_ctor((PSXSurfaceShaderList *)p);
    if (!UIGlobalManager_LoadWidgets(self))
        return NULL;
    if (-1 < page)
        UIGlobalManager_SelectPage(self, page);
    GO_CALL(self, UIGM_SLOT_SETUP, void (*)(UIGlobalManager *, s32, s32))(self, a1, a2);
    return self;
}

/* 0x0022f3c0 (52 B) the page shown told its page. 1 */
int UIGlobalManager_SelectPage(UIGlobalManager *self, s32 page)
{
    if (self->page != NULL)
        GO_CALL(self->page, UIPAGE_SLOT_SELECT, void (*)(GameObject *))(self->page);
    return 1;
}

/* 0x0022f400 (220 B) vtable slot 29: the frame finished; the widgets off
   and unlinked, the page released */
void UIGlobalManager_Shutdown(UIGlobalManager *self)
{
    s32 i;

    VIRTUAL_CALL_AT(0x50, RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    VIRTUAL_CALL_AT(0x50, RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    for (i = 0; i < self->widgetCount; i++) {
        GO_CALL(self->widgets[i], GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
            self->widgets[i]);
        GameObject_Unlink(self->widgets[i]);
    }
    if (self->page != NULL) {
        GameObject_Unlink(self->page);
        GO_CALL(self->page, GO_SLOT_RELEASE, void (*)(GameObject *))(self->page);
        self->page = NULL;
    }
}

/* 0x0022f4e0 (472 B) "<dir>gwidgets.dat": "General"'s "NumberOfWidgets",
   each "Widget <n>" made by its "Type" (its "WantsJoystickInput<k>"),
   left off. 0 when one could not be made */
int UIGlobalManager_LoadWidgets(UIGlobalManager *self)
{
    char key[0x100];
    ParameterBlock pb;
    GameObject *w;
    s32 ok;
    s32 i;
    s32 k;
    s32 v;

    ok = 1;
    ParameterBlock_ctor(&pb);
    snprintf(key, 0x100, "%sgwidgets.dat", self->dir);
    if (ParameterBlock_Open(&pb, key, 0)) {
        ParameterBlock_SelectSection(&pb, "General");
        ParameterBlock_GetInt(&pb, "NumberOfWidgets", 0, &self->widgetCount);
        self->widgets = (GameObject **)Mem_AllocTemp(self->widgetCount << 2, kFile, 387);
        for (i = 0; i < self->widgetCount; i++) {
            snprintf(key, 0x100, "Widget %d", i + 1);
            ParameterBlock_SelectSection(&pb, key);
            ParameterBlock_GetText(&pb, "Type", key, 0x100);
            w = (GameObject *)GO_CALL(self, UIGM_SLOT_CREATE_WIDGET,
                        GameObject *(*)(UIGlobalManager *, ParameterBlock *, const char *))(
                self, &pb, key);
            if (w != NULL) {
                for (k = 0; k < 4; k++) {
                    snprintf(key, 0x100, "WantsJoystickInput%d", k + 1);
                    ParameterBlock_GetInt(&pb, key, 0, &v);
                    UIWIDGET_JOYSTICK(w)[k] = v;
                }
                GO_CALL(w, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(w);
                self->widgets[i] = w;
            } else {
                ok = 0;
                self->widgets[i] = NULL;
            }
        }
    }
    ParameterBlock_dtor(&pb, -1);
    return ok;
}

/* a widget made and set up as kind */
static inline GameObject *UIGlobalManager_Make(GameObject *w, s32 kind, ParameterBlock *pb)
{
    return GO_CALL(w, UIWIDGET_SLOT_INIT, GameObject *(*)(GameObject *, s32, ParameterBlock *))(
        w, kind, pb);
}

static inline GameObject * UIGlobalManager_CreateWidget_In(UIGlobalManager *self, ParameterBlock *pb, const char *type)
{
    char name[0x108];               /* (never set: as the original) */
    char path[0x110];
    void *p;
    GameObject *w;
    UIWidgetSoultreeRotate *r;
    s32 dynamic;
    s32 n;

    if (strcmp(type, "Global") == 0) {
        if (ParameterBlock_GetInt(pb, "GlobalWidgetNumber", 0, &n))
            return self->widgets[n - 1];
        return NULL;
    }
    if (strcmp(type, "Soultree") == 0) {
        p = Mem_New(0x170, kFile, 451);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetSoultree_ctor( (UIWidgetSoultree *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_SOULTREE, pb);
    }
    if (strcmp(type, "Soultree_Lightweight") == 0) {
        p = Mem_New(0x170, kFile, 456);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetSoultreeLightweight_ctor( (UIWidgetSoultreeLightweight *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_SOULTREE_LIGHT, pb);
    }
    if (strcmp(type, "Soultree_Character") == 0) {
        snprintf(path, 0x104, "%s%s", g_animPath, name);
        p = Mem_New(0x3b0, kFile, 462);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetSoultreeCharacter_ctor( (UIWidgetSoultreeCharacter *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_CHARACTER, pb);
    }
    if (strcmp(type, "Overlay_Text") == 0) {
        p = Mem_New(0x1b8, kFile, 467);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetOverlayText_ctor( (UIWidgetOverlayText *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_OVERLAY_TEXT, pb);
    }
    if (strcmp(type, "Icon") == 0) {
        p = Mem_New(0x78, kFile, 472);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetIcon_ctor((UIWidgetIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_ICON, pb);
    }
    /* (the name compared, not the type: as the original) */
    if (strcmp(name, "SelectableIcon") == 0) {
        p = Mem_New(0x100, kFile, 477);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetSelectableIcon_ctor( (UIWidgetSelectableIcon *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_SELECTABLE, pb);
    }
    if (strcmp(type, "Movement_Control") == 0) {
        p = Mem_New(0xb0, kFile, 481);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetMovementControl_ctor( (UIWidgetMovementControl *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_MOVEMENT, pb);
    }
    if (strcmp(type, "Movement_Group") == 0) {
        p = Mem_New(0xd0, kFile, 486);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetMovementGroup_ctor( (UIWidgetMovementGroup *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_MOVEMENT_GROUP, pb);
    }
    if (strcmp(type, "User_Rotate") == 0) {
        ParameterBlock_GetInt(pb, "DynamicLoad", 0, &dynamic);
        if (dynamic) {
            p = Mem_New(0x260, kFile, 496);
            if (p != NULL)
                p = (__typeof__(p))(GameObject *)UIWidgetStaticUserRotateDL_ctor( (UIWidgetStaticUserRotateDL *)p, NULL, 1);
            w = (__typeof__(w))p;
            return UIGlobalManager_Make(w, UIWIDGET_USER_ROTATE, pb);
        }
        p = Mem_New(0xc0, kFile, 502);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)UIWidgetStaticUserRotate_ctor( (UIWidgetStaticUserRotate *)p, NULL, 1);
        w = (__typeof__(w))p;
        return UIGlobalManager_Make(w, UIWIDGET_USER_ROTATE, pb);
    }
    if (strcmp(type, "Soultree_Rotate") == 0) {
        p = Mem_New(0x270, kFile, 510);
        if (p != NULL)
            p = (__typeof__(p))UIWidgetSoultreeRotate_ctor((UIWidgetSoultreeRotate *)p, NULL, 1);
        r = (__typeof__(r))p;
        return &UIWidgetSoultreeRotate_Init(r, NULL, UIWIDGET_ROTATE, pb)->base.base;
    }
    return NULL;
}

/* 0x0022f6c0 (1200 B) vtable slot 30: a widget of type ("Global": the
   global "GlobalWidgetNumber"; "Soultree", "Soultree_Lightweight",
   "Soultree_Character", "Overlay_Text", "Icon", "SelectableIcon",
   "Movement_Control", "Movement_Group", "User_Rotate" (with
   "DynamicLoad" its loading kind), "Soultree_Rotate"). NULL for another */
GameObject * UIGlobalManager_CreateWidget(UIGlobalManager *self, ParameterBlock *pb, const char *type)
{
    return UIGlobalManager_CreateWidget_In(self, pb, type);
}

/* 0x0022fb70 (64 B) the global widgets told the page shown */
void UIGlobalManager_SetWidgetsPage(UIGlobalManager *self)
{
    s32 i;

    for (i = 0; i < self->widgetCount; i++)
        UIWIDGET_PAGE(self->widgets[i]) = self->page;
}

/* 0x0022fbb0 (272 B) vtable slot 12: the streams kept going - the one
   reading closed once the CD is idle, the queued one started */
int UIGlobalManager_Tick(UIGlobalManager *self, float dt)
{
    UIStream *s;

    if (self->streams != NULL) {
        if (!(self->playing == -1 || DataAccess_CdBusy((DataAccess *)g_fileReader)))
        {
            fclose(self->streams[self->playing].file);
            self->streams[self->playing].file = NULL;
            self->playing = -1;
            self->queued = -1;
        }
    else
        {
            if (self->queued != -1) {
                if (DataAccess_CdRead((DataAccess *)g_fileReader, self->streams[self->queued].file,
                                  self->streams[self->queued].buffer,
                                      (u32)self->streamSize / (u32)self->streamCount)) {
                    self->playing = self->queued;
                    self->queued = -1;
                }
            }
        }
    }
    return GameObject_Tick(&self->base, dt);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042dad0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042dae8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042daf8 */
static const void *UIGlobalManager_typeinfo_bases[] = {      /* 0x0042db00 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIGlobalManager_typeinfo[2] = { "UIGlobalManager", UIGlobalManager_typeinfo_bases };     /* 0x0042db18 */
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
void *UIGlobalManager_vtable[] = {            /* 0x004581b0 */
    (void *)UIGlobalManager_typeinfo, 0, (void *)UIGlobalManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)UIGlobalManager_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)UIGlobalManager_Init, 0, (void *)UIGlobalManager_Shutdown,
    (void *)UIGlobalManager_CreateWidget,
};
