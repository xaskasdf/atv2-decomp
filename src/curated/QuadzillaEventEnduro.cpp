/* QuadzillaEventEnduro.cpp - the user's enduros (0x227ba0-0x22eabf):
 * EnduroRaceEvent, a QuadzillaRaceEvent run on a course of waypoint gates
 * the player laid out (the settings' waypoints, "<track>endwgate.slt"
 * gates, the last "<track>endfgate.slt"), each gate's arrows turned to
 * the next one; or, in the waypoint editor (the settings' editing), the
 * course laid out from above: a free camera and a cursor ("wp_arrow.slt")
 * placing the gates (at most 49 from a pool), the course saved to the
 * memory card or a file.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/ingame_menus.h"      /* Menu_* */
#include "curated/quadzilla_racers.h"  /* QuadzillaRacers: the first player's axes */
#include "curated/psx_camera.h"         /* PSXCamera_* */
#include "curated/psx_audio.h"          /* PSXSoundGroup_DestroySound */
#include "curated/renderable_object.h"  /* PSXRenderableObject_ctor, RenderableObject_* */
#include "curated/bounding_box_tree.h"  /* SoultreeCollisionObject_* */
#include "curated/search_node.h"        /* NodeSearch */
#include "curated/data_access.h"        /* File_*, Stream_Read, DataAccess_SetDiscOnly */
#include "curated/sound_emitters.h"     /* AuralScape_StopAll */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_control.h"        /* ControlInterface, PSXInputDevice */
#include "curated/terrain.h"            /* Terrain */
#include "curated/quadzilla_camera.h"   /* QuadzillaCameraController, QuadzillaFollowCamera */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, g_materialTable */
#include "curated/v4.h"                 /* V4: the camera's frame through VU0 */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern void  SoultreeObject_Invalidate(SoultreeObject *self);                  /* 0x00164b30 */
extern s32   DataAccess_SetDiscOnly(DataAccess *self, s32 discOnly);           /* 0x00182eb0 */
extern void  SoultreeObject_InsertInSpace(SoultreeNode *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_RemoveFromSpace(SoultreeObject *self);              /* 0x00168180 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern float FastAtan2(float y, float x);                                       /* FUN_001ab880 */
extern float RenderableObject_ExchangeW190(RenderableObject *self, float w);   /* 0x001b42e0 */
extern Vec4  RenderableObject_ExchangeVec190(RenderableObject *self, float x, float y, float z); /* 0x001b4280 */
extern void  NamedTable_Release(NamedTable *t, s32 id);                         /* 0x001d2c00 */
extern u32   NamedTable_GetData(NamedTable *t, s32 id);                         /* 0x001d2c80 */
extern void  PhysicsRigidBody_SetMoveAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466e0 */
extern void  PhysicsRigidBody_SetSpinAxes(PhysicsRigidBody *self, s32 x, s32 y, s32 z); /* 0x001466f0 */
extern int   ControlBinding_Matches(s32 code, s32 kind, const struct ControlBinding *b,
                                    s32 modifiers);                             /* 0x00121c40 */
extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern "C" char *strcat(char *dst, const char *src);                               /* 0x0036f788 */
extern "C" u32   strlen(const char *s);                                             /* 0x0036fb98 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* 0x0036cb20 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */

static const char kFile[] = "QuadzillaEventEnduro.cpp";

/* the vector header (static initializer, not yet curated) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7760 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a7770 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a7780 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a7790 */

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define RO_CALL(o, slot, T)     VIRTUAL_CALL_AT(0x168, (slot), T)
#define NT_CALL(t, slot, T)     VIRTUAL_CALL((t), vtbl, (slot), T)
#define NT_SLOT_ACQUIRE         0x1c    /* (this, id, data) */
#define SOUND_SLOT_PLAY         0x1c    /* 5 (s32) a PSXSound's */
#define SOUND_SLOT_STOP         0x20    /* 6 (s32) */
#define GROUP_SLOT_SET_PAUSED   0x84    /* 31 (int paused, int now) */
#define IFACE_SLOT_RELEASE_UI   0x40    /* 14 the sound interface's (vptr at +0x2c) */
#define RIDER_MODEL(r)          (*(SoultreeNode **)((u8 *)(r) + 4))
#define RECF_02                 0x02    /* held out of the race */
/* the in-game menus' list (QuadzillaInGameMenus.cpp, not yet curated) */
#define MENUS_ITEMS(m)          (*(GameObject ***)((u8 *)(m) + 0xa0))
#define MENUS_COUNT(m)          (*(s32 *)((u8 *)(m) + 0xa4))
#define MENUS_ON_COLOR(m)       (*(s16 *)((u8 *)(m) + 0xf4))
#define MENU_ITEM_ID(i)         (*(s16 *)((u8 *)(i) + 0x38))
#define MENU_ITEM_FLAGS(i)      (*((u8 *)(i) + 0x30))
#define MENU_ITEM_TEXT(i)       (*(GameObject **)(i))
#define MENU_ITEM_SAVE          0x19
#define UIWIDGET_SLOT_SET_COLOR 0x3c    /* (s16) */

/* a model and its collision loaded from name ("<name>.col") */
/* "textures\<name>" (a separator added when the directory has none) */
static inline void Enduro_TexturePath(char *out, const char *name)
{
    if (g_texturePath[0] != '\0')
        {
        strcpy(out, g_texturePath);
        if (g_texturePath[strlen(g_texturePath) - 1] != '\\')
            strcat(out, "\\");
        strcat(out, name);
    }
    else
        {
        strcpy(out, name);
    }
}

/* every reference to a material dropped */
#define Enduro_ReleaseMaterial(id) \
    do { \
    if (((NamedEntry *)g_materialTable->entries)[(id)].refCount > 0) { \
        do \
            NamedTable_Release(g_materialTable, (id)); \
        while (((NamedEntry *)g_materialTable->entries)[(id)].refCount > 0); \
    } \
    } while (0)

/* "<textures dir><track><arrow>": a material acquired with data */
static inline s32 Enduro_ArrowMaterial(const char *dir, const char *arrow, u32 data)
{
    char name[0x104];
    s32 id;

    snprintf(name, 0x104, "%s%s%s", dir, GAME()->settings->track, arrow);
    id = NamedTable_FindIndex(g_materialTable, name, 1);
    NT_CALL(g_materialTable, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(
        g_materialTable, id, data);
    return id;
}

/* Enduro_ArrowMaterial into the caller's buffers (inlined) */
static inline s32 Enduro_ArrowMaterial_In(char *name, const char *dir, const char *arrow, u32 data)
{
    s32 id;

    snprintf(name, 0x104, "%s%s%s", dir, GAME()->settings->track, arrow);
    id = NamedTable_FindIndex(g_materialTable, name, 1);
    NT_CALL(g_materialTable, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(
        g_materialTable, id, data);
    return id;
}

/* 0x00227ba0 (276 B) no waypoints; the gate "waygate.slt" */
EnduroRaceEvent *EnduroRaceEvent_ctor(EnduroRaceEvent *volatile self, int active)
{
    QuadzillaRaceEvent_ctor(&self->base, active);
    self->base.base.base.vptr = ENDURORACEEVENT_VTABLE;
    self->base.base.iface.vptr = ENDURORACEEVENT_VTABLE2;
    ContainerList_Int_ctor(&self->freeGates);
    VU0_SET_DEFAULT(&self->editPos);
    self->field_200 = 0;
    strcpy(self->name, "waygate.slt");
    self->saved = 0;
    self->waypointCount = 0;
    self->base.base.settle = 0;
    self->field_22c = 0;
    self->waypoints = NULL;
    { EnduroRaceEvent * s_ = self; s_->tail = &s_->waypoints; }
    self->lastAdded = NULL;
    self->hudSwap = 1;
    self->cursor = NULL;
    self->startGate = NULL;
    self->editCamera = NULL;
    self->frontPart = -1;
    self->backPart = -1;
    self->finishGate = NULL;
    self->gateModels = NULL;
    self->gateColls = NULL;
    self->editState = 0;
    self->music = NULL;
    return self;
}

/* 0x00227cc0 (1420 B) the models released (the pool's in use, the
   course's), the arrows' materials dropped, the music freed, the editing
   over */
EnduroRaceEvent *EnduroRaceEvent_dtor(EnduroRaceEvent *self, short flag)
{
    Waypoint *w;
    RenderableObject *m;
    s32 i;

    if (self != NULL) {
        self->base.base.base.vptr = ENDURORACEEVENT_VTABLE;
        self->base.base.iface.vptr = ENDURORACEEVENT_VTABLE2;
        if (self->startGate != NULL)
            GO_CALL((u8 *)self->startGate + 8, GO_SLOT_RELEASE, void (*)(GameObject *))(
                (GameObject *)((u8 *)self->startGate + 8));
        i = 0;
        if (self->gateModels != NULL) {
            for (; i < self->freeGates.count; i++) {
                m = self->gateModels[ContainerList_Int_Get(&self->freeGates, i)];
                GO_CALL((u8 *)m + 8, GO_SLOT_RELEASE, void (*)(GameObject *))(
                    (GameObject *)((u8 *)m + 8));
            }
            Mem_Free(self->gateColls, kFile, 99);
            Mem_Free(self->gateModels, kFile, 100);
        }
        while ((w = self->waypoints) != NULL) {
            self->waypoints = w->next;
            if (w->model != NULL)
                GO_CALL((u8 *)w->model + 8, GO_SLOT_RELEASE, void (*)(GameObject *))(
                    (GameObject *)((u8 *)w->model + 8));
            Mem_Free(w, kFile, 109);
        }
        Enduro_ReleaseMaterial(self->arrows[0]);
        Enduro_ReleaseMaterial(self->arrows[1]);
        Enduro_ReleaseMaterial(self->arrows[2]);
        Enduro_ReleaseMaterial(self->arrows[3]);
        Enduro_ReleaseMaterial(self->arrows[5]);
        Enduro_ReleaseMaterial(self->arrows[4]);
        Enduro_ReleaseMaterial(self->arrows[6]);
        Enduro_ReleaseMaterial(self->arrows[7]);
        Enduro_ReleaseMaterial(self->arrows[8]);
        Enduro_ReleaseMaterial(self->frontArrow);
        Enduro_ReleaseMaterial(self->backArrow);
        for (i = 0; i < g_materialTable->count; i++) {
            if (self->music != NULL) {
                PSXSoundGroup_DestroySound(GAME()->musicGroup, (PSXSound *)self->music);
                self->music = NULL;
            }
        }
        GAME()->settings->editing = 0;
        if (&self->freeGates != NULL)
            Mem_FreeUntagged(self->freeGates.items);
        QuadzillaRaceEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* a collision object seen as its game object: a second base at +8 (the
   conversion null-checked) */
struct EE_Pad8 { u8 pad_[8]; };
struct EE_Coll : EE_Pad8, GameObject {};

/* 0x00228250 (3152 B) vtable slot 10: the race event's and the tree's;
   the gates ("<track>endwgate.slt": its arrows' parts found; the finish
   "<track>endfgate.slt" and its collision), the arrows' materials
   ("arrow1" .. "arrow8"); the course from the settings' waypoints. In
   the editor: a free camera 200 above the quad looking down, the pool of
   49 gates, the cursor ("wp_arrow.slt"), the HUD's editing modes, the
   music ("Music\waytune1.vag"), the quad held. The radars' waypoints. NULL
   on a failure */
GameObject *EnduroRaceEvent_Initialize(EnduroRaceEvent *self)
{
    char name_[0x104];
    char dir[0x110];
    SoultreeNode *target;
    PSXCamera *cam;
    QuadzillaVehicle *quad;
    GameObject *o;
    void *p;
    s32 disc;
    s32 i;

    if (QuadzillaRaceEvent_Initialize(&self->base) == NULL)
        return NULL;
    if (!GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(EnduroRaceEvent *))(self))
        return NULL;
    strcpy(self->name, GAME()->settings->track);
    strcat(self->name, "endwgate.slt");
    p = Mem_New(0x1d0, kFile, 179);
    if (p != NULL)
        p = (__typeof__(p))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)p, 1);
    self->startGate = (__typeof__(self->startGate))p;
    RO_CALL(self->startGate, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
        self->startGate, self->name, 0, 1);
    BIT_OF(self->startGate->flags173, 0, 3) = 0;
    if (self->frontPart == -1 || self->backPart == -1)
        EnduroRaceEvent_FindArrowParts(self, self->startGate);
    if (self->finishGate == NULL) {
        strcpy(self->name, GAME()->settings->track);
        strcat(self->name, "endfgate.slt");
        {
            char *c;

            p = Mem_New(0x1d0, kFile, 188);
            if (p != NULL)
                p = (__typeof__(p))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)p, 1);
            self->finishGate = (RenderableObject *)p;
            RO_CALL(self->finishGate, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
                self->finishGate, self->name, 0, 1);
            BIT_OF(self->finishGate->flags173, 0, 3) = 0;
            char *s;

            for (s = c = self->name; *c++ != '\0';)
                ;
            do {
                c--;
            } while (c != s && *c != '.');
            c = (*c == '.') ? c : NULL;
            if (c != NULL)
                strcpy(c, ".col");
            else
                strcat(self->name, ".col");
            p = Mem_New(0x200, kFile, 192);
            if (p != NULL)
                p = (__typeof__(p))SoultreeCollisionObject_ctor((CollisionObject *)p, 1);
            self->finishColl = (CollisionObject *)p;
            SoultreeCollisionObject_SetFlags(self->finishColl, 5);
            self->finishColl->field_80 = g_collStaticObject;
            self->finishColl->owner = self->finishGate;
            SoultreeCollisionObject_Load(self->finishColl, &self->finishGate->node, self->name);
            GameObject_AddChild((GameObject *)((u8 *)self->finishGate + 8),
                                (GameObject *)(EE_Coll *)self->finishColl, 0);
        }
    }
    if (g_texturePath[0] != '\0') {
        strcpy(dir, g_texturePath);
        if (g_texturePath[strlen(g_texturePath) - 1] != '\\')
            strcat(dir, "\\");
    }
#define ENDURO_ARROW(dst, arrow) \
    snprintf(name_, 0x104, "%s%s%s", dir, GAME()->settings->track, arrow); \
    dst = NamedTable_FindIndex(g_materialTable, name_, 1); \
    NT_CALL(g_materialTable, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(g_materialTable, dst, \
                                                                             self->frontData)
    ENDURO_ARROW(self->arrows[0], "arrow1");
    ENDURO_ARROW(self->arrows[1], "arrow2");
    ENDURO_ARROW(self->arrows[2], "arrow3");
    ENDURO_ARROW(self->arrows[3], "arrow4");
    ENDURO_ARROW(self->arrows[5], "arrow5l");
    ENDURO_ARROW(self->arrows[4], "arrow5r");
    ENDURO_ARROW(self->arrows[6], "arrow6");
    ENDURO_ARROW(self->arrows[7], "arrow7");
    ENDURO_ARROW(self->arrows[8], "arrow8");
#undef ENDURO_ARROW
    self->editing = GAME()->settings->editing;
    if (self->editing != 0) {
        self->field_2ac = 0;
        p = Mem_New(0x350, kFile, 251);
        if (p != NULL)
            p = (__typeof__(p))PSXCamera_ctor((PSXCamera *)p, 0);
        cam = (__typeof__(cam))p;
        self->editCamera = cam;
        if (cam == NULL)
            return NULL;
        if (PSXCamera_Init(self->editCamera, 640, 448, 1.3333334f) == NULL)
            return NULL;
        Camera_CopyViewport((Camera *)self->editCamera, (Camera *)self->base.base.cameras[0]);
        Camera_Place((Camera *)self->editCamera, self->base.base.scene->base.visSpaces[0], 2);
        GameObject_InsertBefore((GameObject *)self->editCamera,
                                (GameObject *)self->base.base.cameras[0], (u32)-3);
        *(float *)&self->field_250 = *(float *)((u8 *)self->base.base.scene->base.distanceFog + 0x38);
        target = RACERS_VEHICLES(self->base.base.racers)[0]->base.base.model;
        self->editPos.x = target->world[3].x;
        self->editPos.y = target->world[3].y;
        self->editPos.z = target->world[3].z;
        self->editCamera->base.pos = self->editPos;
        self->editCamera->base.pos.y += 200.0f;
        self->editCamera->base.prevPos = self->editCamera->base.pos;
        {
            Vec4 t;

            t.x = -s_axisY.x;
            t.y = -s_axisY.y;
            t.z = -s_axisY.z;
            t.w = 1.0f;
            self->editCamera->base.dir = t;
        }
        self->editCamera->base.up = s_axisZ;
        self->editCamera->base.fov = 80.718384f;
        self->editCamera->base.focal = 376.5419f;
        self->editCamera->base.nearZ = 1.0f;
        self->editCamera->base.farZ = 100000.0f;
        self->editCamera->base.roll = 0.0f;
        GO_CALL(self->editCamera, CAM_SLOT_UPDATE, void (*)(PSXCamera *))(self->editCamera);
        ContainerList_Int_Init(&self->freeGates, 49, 1);
        self->gateModels = (RenderableObject **)Mem_AllocTemp(0xc4, kFile, 292);
        self->gateColls = (CollisionObject **)Mem_AllocTemp(0xc4, kFile, 293);
        for (i = 0; i < 49; i++) {
            strcpy(self->name, GAME()->settings->track);
            strcat(self->name, "endwgate.slt");
            p = Mem_New(0x1d0, kFile, 300);
            if (p != NULL)
                p = (__typeof__(p))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)p, 1);
            self->gateModels[i] = (RenderableObject *)p;
            RO_CALL(self->gateModels[i], RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
                self->gateModels[i], self->name, 0, 1);
            p = Mem_New(0x200, kFile, 303);
            if (p != NULL)
                p = (__typeof__(p))SoultreeCollisionObject_ctor((CollisionObject *)p, 1);
            self->gateColls[i] = (CollisionObject *)p;
            SoultreeCollisionObject_SetFlags(self->gateColls[i], 5);
            self->gateColls[i]->field_80 = g_collStaticObject;
            self->gateColls[i]->owner = self->gateModels[i];
            SoultreeCollisionObject_Load(self->gateColls[i], &self->gateModels[i]->node, self->name);
            GameObject_AddChild((GameObject *)((u8 *)self->gateModels[i] + 8),
                                (GameObject *)(EE_Coll *)self->gateColls[i], 0);
            ContainerList_Int_Add(&self->freeGates, i);
        }
        EnduroRaceEvent_BuildCourse(self);
        p = Mem_New(0x1d0, kFile, 318);
        if (p != NULL)
            p = (__typeof__(p))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)p, 1);
        self->cursor = (__typeof__(self->cursor))p;
        disc = DataAccess_SetDiscOnly((DataAccess *)g_fileReader, 0);
        RO_CALL(self->cursor, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
            self->cursor, "wp_arrow.slt", 0, 1);
        DataAccess_SetDiscOnly((DataAccess *)g_fileReader, (u8)((disc != 0) ^ 1));
        GameObject_AddChild(&self->base.base.base,
                            (GameObject *)UPCASTV(8, self->cursor), 0);
        SoultreeObject_InsertInSpace(&self->cursor->node, self->base.base.scene->base.visSpaces[0], 2);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 14);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 1);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 9);
        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 7);
        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 13);
        QuadzillaAudio_LoopSound(&self->music, "Music\\waytune1.vag", 0xc2, GAME()->musicGroup);
        GO_CALL(self->base.base.scene->base.soundGroup, GROUP_SLOT_SET_PAUSED,
                void (*)(PSXSoundGroup *, s32, s32))(self->base.base.scene->base.soundGroup, 1, 0);
        quad = RACERS_VEHICLES(self->base.base.racers)[0];
        REC_FLAGS(quad->base.base.driver) |= RECF_02;
        PhysicsRigidBody_SetMoveAxes(RACERS_VEHICLES(self->base.base.racers)[0]->base.base.body,
                                     1, 1, 1);
        PhysicsRigidBody_SetSpinAxes(RACERS_VEHICLES(self->base.base.racers)[0]->base.base.body,
                                     1, 1, 1);
        EnduroRaceEvent_EnterEditor(self);
    } else {
        EnduroRaceEvent_BuildCourse(self);
        GAME()->settings->field_36c = 1;
        GO_CALL(self, EVENT_SLOT_ACTIVATE_RACERS, void (*)(EnduroRaceEvent *, s32))(self, 1);
    }
    for (i = 0; i < 4; i++) {
        o = (GameObject *)((QuadzillaOverlayManager *)self->base.base.overlays)->placeTexts[i];
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
        o = (GameObject *)((QuadzillaOverlayManager *)self->base.base.overlays)->compasses[i];
        if (o != NULL)
            QuadzillaCompass_SetWaypoints(o, self);
    }
    RetrieveTweak_Run(NULL);
    if (self->music != NULL)
        GO_CALL(self->music, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->music, 0);
    return &self->base.base.base;
}

/* 0x00228ea0 (240 B) vtable slot 14: racing, the gates dim but the view's
   racer's next one (and all in a replay) */
int EnduroRaceEvent_PrepareGeom(EnduroRaceEvent *self)
{
    Waypoint *w;
    void *next;
    s32 view;

    if (self->editing == 0) {
        w = self->waypoints;
        if (!(!GAME()->settings->network))
        view = GAME()->settings->local.id;
    else
        view = GAME()->base.base.curCamera;
    for (; w != NULL; w = w->next) {
        next = REC_NEXT_GATE(RACERS_VEHICLES(self->base.base.racers)[view]->base.base.driver);
        if (!((next == NULL || next != w->trigger) && self->base.base.replay == 0))
    RenderableObject_ExchangeW190(w->model, 1.0f);
    else
        RenderableObject_ExchangeW190(w->model, 0.4f);
        }
    }
    return GameObject_PrepareGeom(&self->base.base.base);
}

/* 0x00228f90 (48 B) vtable slot 66: the event's begin (not editing). 1 */
int EnduroRaceEvent_Begin(EnduroRaceEvent *self)
{
    if (self->editing != 0)
        return 1;
    return QuadzillaEvent_Begin(&self->base.base);
}

/* 0x00228fc0 (376 B) the editor's view: the racers, their models and
   riders and arrows off, the first view's camera off, the far plane 0, the
   racers and the race status inactive, the sounds stopped and paused */
void EnduroRaceEvent_EnterEditor(EnduroRaceEvent *self)
{
    QuadzillaVehicle **quad;
    GameObject ***ai;
    s32 i;
    s32 count;

    count = RACERS_COUNT(self->base.base.racers);
    quad = RACERS_VEHICLES(self->base.base.racers);
    ai = RACERS_AI(self->base.base.racers);
    for (i = 0; i < count; i++, quad++, ai++) {
        if (!GAME()->settings->network || GAME()->settings->padUsed[i]) {
            RO_CALL((*quad)->base.base.body->model, ST_SLOT_DEACTIVATE, void (*)(void *))(
                (*quad)->base.base.body->model);
            GO_CALL(*quad, GO_SLOT_DEACTIVATE, void (*)(QuadzillaVehicle *))(*quad);
            RO_CALL((*ai)[1], ST_SLOT_DEACTIVATE, void (*)(void *))((*ai)[1]);
            if ((*quad)->arrow != NULL)
                RO_CALL((*quad)->arrow, ST_SLOT_DEACTIVATE, void (*)(void *))((*quad)->arrow);
        }
    }
    GO_CALL(self->base.base.controllers[0], GO_SLOT_DEACTIVATE,
            void (*)(struct QuadzillaCameraController *))(self->base.base.controllers[0]);
    self->base.base.scene->shadowDistance = 0.0f;
    ((GameObject *)self->base.base.racers)->events &= ~GOEVENT_TICK;
    ((GameObject *)self->base.base.iface.status)->events &= ~GOEVENT_TICK;
    if (GAME()->base.base.sound != NULL)
        AuralScape_StopAll(GAME()->base.base.sound);
    GO_CALL(self->base.base.scene->base.soundGroup, GROUP_SLOT_SET_PAUSED,
            void (*)(PSXSoundGroup *, s32, s32))(self->base.base.scene->base.soundGroup, 1, 0);
}

/* 0x00229140 (324 B) the editor left for a test run: the racers back on,
   the player's quad shown and free, the first view's camera on, the far
   plane 250 */
void EnduroRaceEvent_LeaveEditor(EnduroRaceEvent *self)
{
    QuadzillaVehicle **quad;
    GameObject ***ai;

    GO_CALL(self, EVENT_SLOT_ACTIVATE_RACERS, void (*)(EnduroRaceEvent *, s32))(self, 1);
    quad = RACERS_VEHICLES(self->base.base.racers);
    ai = RACERS_AI(self->base.base.racers);
    if (!GAME()->settings->network || GAME()->settings->padUsed[0]) {
        GO_CALL(*quad, GO_SLOT_ACTIVATE, void (*)(QuadzillaVehicle *))(*quad);
        RO_CALL((*quad)->base.base.body->model, ST_SLOT_ACTIVATE, void (*)(void *))(
            (*quad)->base.base.body->model);
        RO_CALL((*ai)[1], ST_SLOT_ACTIVATE, void (*)(void *))((*ai)[1]);
        PhysicsRigidBody_SetMoveAxes((*quad)->base.base.body, 1, 1, 1);
        PhysicsRigidBody_SetSpinAxes((*quad)->base.base.body, 1, 1, 1);
    }
    GO_CALL(self->base.base.controllers[0], GO_SLOT_ACTIVATE,
            void (*)(struct QuadzillaCameraController *))(self->base.base.controllers[0]);
    self->base.base.scene->shadowDistance = 250.0f;
    ((GameObject *)self->base.base.racers)->events |= GOEVENT_TICK;
    ((GameObject *)self->base.base.iface.status)->events |= GOEVENT_TICK;
    GO_CALL(self->base.base.scene->base.soundGroup, GROUP_SLOT_SET_PAUSED,
            void (*)(PSXSoundGroup *, s32, s32))(self->base.base.scene->base.soundGroup, 0, 0);
}

/* 0x00229290 (116 B) a waypoint (but skip's) within 50 of pos (in x, z) */
int EnduroRaceEvent_NearWaypoint(EnduroRaceEvent *self, const float *pos, RenderableObject *skip)
{
    Waypoint *w;
    float dx;
    float dz;

    for (w = self->waypoints; w != NULL; w = w->next) {
        if (w->model == skip)
            continue;
        dz = pos[2] - TRIGGER_POS(w->trigger).z;
        dx = pos[0] - TRIGGER_POS(w->trigger).x;
        if (dx * dx + dz * dz < 2500.0f)
            return 1;
    }
    return 0;
}

/* 0x00229310 (712 B) the ground under a gate placed at pos (look, side)
   searched: the rays' box 80, the search ray's two ends at width's sides
   and 16 rays across the gate's front, 40 ahead, 3 above */
int EnduroRaceEvent_GateRays(EnduroRaceEvent *self, float unused, float height, const Vec4 *pos,
                             const Vec4 *look, const Vec4 *side, void *skip)
{
    NodeSearch search;
    float top;
    RaysCollision *ray;
    float t;
    s32 i;

    NodeSearch_Init(&search);
    if (pos == NULL || look == NULL || side == NULL)
        return 0;
    self->base.base.searchExtent.x = 80.0f;
    self->base.base.searchExtent.y = 80.0f;
    self->base.base.searchExtent.z = 80.0f;
    ((RaysCollision *)self->base.base.searchRay)->radius = 80.0f;
    ((RaysCollision *)self->base.base.searchRay)->count = 0x21;
    ((RaysCollision *)self->base.base.searchRay)->center = *pos;
    ((RaysCollision *)self->base.base.searchRay)->lengths[0] = height;
    ((RaysCollision *)self->base.base.searchRay)->dirs[0].x = 0.0f;
    ((RaysCollision *)self->base.base.searchRay)->dirs[0].y = -1.0f;
    ((RaysCollision *)self->base.base.searchRay)->dirs[0].z = 0.0f;
    ((RaysCollision *)self->base.base.searchRay)->origins[0].x = pos->x - side->x;
    ((RaysCollision *)self->base.base.searchRay)->origins[0].y = pos->y + height;
    ((RaysCollision *)self->base.base.searchRay)->origins[0].z = pos->z - side->z;
    ((RaysCollision *)self->base.base.searchRay)->lengths[1] = height;
    ((RaysCollision *)self->base.base.searchRay)->dirs[1].x = 0.0f;
    ((RaysCollision *)self->base.base.searchRay)->dirs[1].y = -1.0f;
    ((RaysCollision *)self->base.base.searchRay)->dirs[1].z = 0.0f;
    ((RaysCollision *)self->base.base.searchRay)->origins[1].x = pos->x + side->x;
    ((RaysCollision *)self->base.base.searchRay)->origins[1].y = pos->y + height;
    ((RaysCollision *)self->base.base.searchRay)->origins[1].z = pos->z + side->z;
    for (i = 2; i < 0x11; i++) {
        t = ((float)i - 9.5f) / 15.0f;
        ((RaysCollision *)self->base.base.searchRay)->lengths[i] = 80.0f;
        ((RaysCollision *)self->base.base.searchRay)->dirs[i].x = look->x;
        ((RaysCollision *)self->base.base.searchRay)->dirs[i].y = look->y;
        ((RaysCollision *)self->base.base.searchRay)->dirs[i].z = look->z;
        ((RaysCollision *)self->base.base.searchRay)->origins[i].x = (pos->x + side->x * t) - look->x * 40.0f;
        ((RaysCollision *)self->base.base.searchRay)->origins[i].y = pos->y + 3.0f;
        ((RaysCollision *)self->base.base.searchRay)->origins[i].z = (pos->z + side->z * t) - look->z * 40.0f;
    }
    return QuadzillaEvent_RaysHit(&self->base.base, 3, &search, &self->base.base.searchExtent,
                                  self->base.base.placement, ((RaysCollision *)self->base.base.searchRay), &top, skip);
}

/* 0x002295e0 (60 B) vtable slot 12: the race's, or the editor's. 1 */
int EnduroRaceEvent_Tick(EnduroRaceEvent *self, float dt)
{
    if (!(self->editing == 0))
        EnduroRaceEvent_EditorTick(self, dt);
    else
        QuadzillaRaceEvent_Tick(&self->base, dt);
    return 1;
}

/* 0x00229620 (80 B) the part of model whose material is id (-1 none) */
s32 EnduroRaceEvent_FindPart(EnduroRaceEvent *self, RenderableObject *model, s32 id)
{
    s32 i;

    for (i = 0; i < model->materialCount && id != model->materialIds[i]; i++)
        ;
    if (i >= model->materialCount)
        i = -1;
    return i;
}

/* the arrows' materials for a turn of angle (radians, from straight on):
   the front's and the back's names */
static inline void Enduro_ArrowNames(float a, char *front, char *back)
{
    if (a >= 0.0f) {
        if (a <= 1.5707964f) {
            if (a <= 0.7853982f) {
                if (a <= 0.3926991f) {
                    strcat(front, "arrow1");
                    strcat(back, "arrow5r");
                } else {
                    strcat(front, "arrow2");
                    strcat(back, "arrow6");
                }
            } else if (a <= 1.1780972f) {
                strcat(front, "arrow2");
                strcat(back, "arrow6");
            } else {
                strcat(front, "arrow3");
                strcat(back, "arrow7");
            }
        } else if (a <= 2.3561945f) {
            if (a <= 1.9634955f) {
                strcat(front, "arrow3");
                strcat(back, "arrow7");
            } else {
                strcat(front, "arrow4");
                strcat(back, "arrow8");
            }
        } else if (a <= 2.7488937f) {
            strcat(front, "arrow4");
            strcat(back, "arrow8");
        } else {
            strcat(front, "arrow5r");
            strcat(back, "arrow1");
        }
    } else if (a >= -1.5707964f) {
        if (a >= -0.7853982f) {
            if (a >= -0.3926991f) {
                strcat(front, "arrow1");
                strcat(back, "arrow5l");
            } else {
                strcat(front, "arrow8");
                strcat(back, "arrow4");
            }
        } else if (a >= -1.1780972f) {
            strcat(front, "arrow8");
            strcat(back, "arrow4");
        } else {
            strcat(front, "arrow7");
            strcat(back, "arrow3");
        }
    } else if (a >= -2.3561945f) {
        if (a >= -1.9634955f) {
            strcat(front, "arrow7");
            strcat(back, "arrow3");
        } else {
            strcat(front, "arrow6");
            strcat(back, "arrow2");
        }
    } else if (a >= -2.7488937f) {
        strcat(front, "arrow6");
        strcat(back, "arrow2");
    } else {
        strcat(front, "arrow5l");
        strcat(back, "arrow1");
    }
}

/* 0x00229670 (1592 B) a gate's arrows turned to the next: its front and
   back arrow parts' materials by the turn (in eighths) */
int EnduroRaceEvent_SetArrows(EnduroRaceEvent *self, Waypoint *w)
{
    char front[0x100];
    char back[0x100];
    char path[0x100];
    s32 id;

    strcpy(front, GAME()->settings->track);
    strcpy(back, GAME()->settings->track);
    Enduro_ArrowNames(w->turn, front, back);
    Enduro_TexturePath(path, front);
    id = NamedTable_FindIndex(g_materialTable, path, 1);
    w->model->lodStamp = g_materialTable->generation - 1;
    NT_CALL(g_materialTable, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(
        g_materialTable, id, self->frontData);
    w->model->materialIds[self->frontPart] = id;
    Enduro_TexturePath(path, back);
    id = NamedTable_FindIndex(g_materialTable, path, 1);
    w->model->lodStamp = g_materialTable->generation - 1;
    NT_CALL(g_materialTable, NT_SLOT_ACQUIRE, void (*)(NamedTable *, s32, u32))(
        g_materialTable, id, self->backData);
    w->model->materialIds[self->backPart] = id;
    return 1;
}

/* 0x00229cb0 (472 B) the gate model's arrow parts ("frontarrow",
   "backarrow"): their parts and materials' data */
int EnduroRaceEvent_FindArrowParts(EnduroRaceEvent *self, RenderableObject *model)
{
    char name[0x100];
    char path[0x100];

    strcpy(name, "frontarrow");
    Enduro_TexturePath(path, name);
    self->frontArrow = NamedTable_FindIndex(g_materialTable, path, 1);
    self->frontPart = EnduroRaceEvent_FindPart(self, model, self->frontArrow);
    self->frontData = NamedTable_GetData(g_materialTable, self->frontArrow);
    strcpy(name, "backarrow");
    Enduro_TexturePath(path, name);
    self->backArrow = NamedTable_FindIndex(g_materialTable, path, 1);
    self->backPart = EnduroRaceEvent_FindPart(self, model, self->backArrow);
    self->backData = NamedTable_GetData(g_materialTable, self->backArrow);
    return 1;
}

/* the turn from one trigger towards another, about the first's direction */
static inline float Waypoint_TurnTo(void *a, void *b)
{
    float dx = TRIGGER_POS(b).x - TRIGGER_POS(a).x;
    float dz = TRIGGER_POS(b).z - TRIGGER_POS(a).z;

    return FastAtan2(dx * TRIGGER_DIR(a).z - dz * TRIGGER_DIR(a).x,
                     dx * TRIGGER_DIR(a).x + dz * TRIGGER_DIR(a).z);
}

/* 0x00229e90 (232 B) each gate's turn to the next (the last's to the
   first) in its own terms, its arrows set */
int EnduroRaceEvent_UpdateArrows(EnduroRaceEvent *self)
{
    Waypoint *w;

    for (w = self->waypoints; w != NULL; w = w->next) {
        if (w->next != NULL) {
            w->turn = Waypoint_TurnTo(w->trigger, w->next->trigger);
        } else {
            w->turn = Waypoint_TurnTo(w->trigger, self->waypoints->trigger);
        }
        EnduroRaceEvent_SetArrows(self, w);
    }
    return 1;
}

/* a model's matrix (its four rows) */
static inline void Enduro_CopyMatrix(Vec4 *dst, const Vec4 *src)
{
    VU0_MATCOPY(dst, src);
}

/* 0x00229f80 (700 B) the last gate made the finish: the finish model
   swapped in (its place, the old gate back in the pool; or exchanged with
   the gate holding the finish) */
int EnduroRaceEvent_SetFinish(EnduroRaceEvent *self)
{
    Waypoint *last;
    Waypoint *finish;
    Waypoint *w;
    RenderableObject *m;
    CollisionObject *c;
    Vec4 tmp[4];
    s32 i;

    finish = NULL;
    last = NULL;
    for (w = self->waypoints; w != NULL; w = w->next) {
        if (w->model == self->finishGate)
            finish = w;
        if (!(w->next))
            last = w;
    }
    if (!(last == NULL || last == finish)) {
        if (finish != NULL) {
            m = last->model;
            {
                float y = 1.0f, z = 1.0f;

                RenderableObject_ExchangeVec190(m, 1.0f, y, z);
            }
            Enduro_CopyMatrix(tmp, finish->model->node.local);
            Enduro_CopyMatrix(finish->model->node.local, m->node.local);
            SoultreeObject_Invalidate(&finish->model->node);
            SoultreeObject_UpdateSearch(&finish->model->node);
            Enduro_CopyMatrix(m->node.local, tmp);
            SoultreeObject_Invalidate(&m->node);
            SoultreeObject_UpdateSearch(&m->node);
            last->model = finish->model;
            finish->model = m;
            c = last->coll;
            VIRTUAL_CALL(finish->coll, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(finish->coll);
            CollisionObject_Replace(finish->coll);
            last->coll = finish->coll;
            VIRTUAL_CALL(c, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(c);
            CollisionObject_Replace(c);
            finish->coll = c;
        } else {
            m = last->model;
            {
                float y = 1.0f;

                RenderableObject_ExchangeVec190(m, 1.0f, y, 1.0f);
            }
            c = last->coll;
            Enduro_CopyMatrix(self->finishGate->node.local, m->node.local);
            SoultreeObject_Invalidate(&self->finishGate->node);
            SoultreeObject_InsertInSpace(&self->finishGate->node,
                                         self->base.base.scene->base.visSpaces[0], 2);
            last->model = self->finishGate;
            VIRTUAL_CALL(self->finishColl, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(
                self->finishColl);
            CollisionObject_Place(self->finishColl, self->base.base.scene->base.collSpaces[0], 2);
            last->coll = self->finishColl;
            for (i = 0; i < 49; i++) {
                if (self->gateModels[i] == m) {
                    ContainerList_Int_Add(&self->freeGates, i);
                    break;
                }
            }
            CollisionObject_Remove(c);
            SoultreeObject_RemoveFromSpace(&m->node);
        }
    }
    return 1;
}

/* 0x0022a240 (248 B) the course (two gates at least) into the settings'
   waypoints, saved to the card (the settings' slot) or, without a card,
   marked saved. 9 when there is nothing to save */
s32 EnduroRaceEvent_SaveCourse(EnduroRaceEvent *self, s32 cardPort, s32 arg)
{
    QuadzillaSettings *s;
    Waypoint *w;
    float *out;

    if (self->saved != 0 || self->waypointCount < 2)
        return 9;
    GAME()->settings->wpCount = self->waypointCount;
    out = &GAME()->settings->waypoints[0][0];
    for (w = self->waypoints; w != NULL; w = w->next) {
        out[0] = TRIGGER_POS(w->trigger).x;
        out[1] = TRIGGER_POS(w->trigger).z;
        out[2] = TRIGGER_DIR(w->trigger).x;
        out[3] = TRIGGER_DIR(w->trigger).z;
        out = out + 4;
    }
    memset(out, 0, (0x32 - self->waypointCount) * 0x10);
    s = GAME()->settings;
    if (!(s->field_1c == -1)) {
        return QuadzillaSettings_CardSaveEnduros(s, s->field_20, s->field_2c, 1, 0);
    }
    self->saved = 1;
        return 0;
}

/* 0x0022a340 (1432 B) the course rebuilt: the waypoints dropped; with no
   card ("<track path>.way" when there is one) read the settings' header and
   waypoints; a gate each on the ground (the pool's in the editor, else a
   new one; the last the finish), its trigger, its arrows */
int EnduroRaceEvent_BuildCourse(EnduroRaceEvent *self)
{
    Vec4 pos;
    Vec4 look;
    Vec4 side;
    char file[0x110];
    char path[0x110];
    s32 i;
    float (*wp)[4];
    RenderableObject *model;
    CollisionObject *coll;
    Waypoint *w;
    float *in;
    float half;
    float height;
    s64 f;
    s32 k;

    /* eight front-end temporaries in place of the ones the gate-loading inline used to make: the TU-wide
       numbering EnduroRaceEvent_EditorTick (next) is laid out by */
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    (void)sizeof(self->waypointCount + 1);
    Vec4_Default(&pos);
    Vec4_Default(&look);
    Vec4_Default(&side);
    while (self->waypoints != NULL) {
        w = self->waypoints;
        VAssign_(&self->waypoints, &w->next);
        Mem_Free(w, kFile, 1037);
    }
    self->tail = &self->waypoints;
    self->lastAdded = NULL;
    if (GAME()->settings->field_1c == -1) {
        QuadzillaSettings_GetTrackPath(GAME()->settings, path, 0x104, -1, -1);
        snprintf(file, 0x104, "%s.wpt", path);
        if (File_Exists(g_fileReader, file)) {
            f = File_Open(g_fileReader, file, "rb");
            Stream_Read(g_fileReader, f, GAME()->settings->field_30, 0x1c, 1);
            Stream_Read(g_fileReader, f, GAME()->settings->waypoints, 0x10,
                        GAME()->settings->wpCount);
            File_Close(g_fileReader, f);
        }
    }
    self->waypointCount = GAME()->settings->wpCount;
    wp = GAME()->settings->waypoints;
    look.y = 0.0f;
    side.y = 0.0f;
    for (i = 0; i < self->waypointCount; i++) {
        in = wp[i];
        pos.x = in[0];
        pos.z = in[1];
        look.x = in[2];
        look.z = in[3];
        Terrain_GetGround(self->base.base.scene->base.terrain, &pos, NULL, 0, NULL);
        if (self->gateModels != NULL) {
            if (i == self->waypointCount - 1) {
                model = self->finishGate;
                coll = self->finishColl;
            } else {
                k = ContainerList_Int_Get(&self->freeGates, 0);
                ContainerList_Int_RemoveAt(&self->freeGates, 0);
                model = self->gateModels[k];
                coll = self->gateColls[k];
            }
        } else if (i != self->waypointCount - 1) {
            strcpy(self->name, GAME()->settings->track);
            strcat(self->name, "endwgate.slt");
            {
                char *p, *s;
                void *mem;

                mem = Mem_New(0x1d0, kFile, 1108);
                if (mem != NULL)
                    mem = (__typeof__(mem))(RenderableObject *)PSXRenderableObject_ctor((SoultreeNode *)mem, 1);
                model = (__typeof__(model))mem;
                RO_CALL(model, RO_SLOT_LOAD, int (*)(RenderableObject *, const char *, s32, s32))(
                    model, self->name, 0, 1);
                for (s = p = self->name; *p++ != '\0';)
                    ;
                do {
                    p--;
                } while (p != s && *p != '.');
                p = (*p == '.') ? p : NULL;
                if (p != NULL)
                    strcpy(p, ".col");
                else
                    strcat(self->name, ".col");
                mem = Mem_New(0x200, kFile, 1112);
                if (mem != NULL)
                    mem = (__typeof__(mem))SoultreeCollisionObject_ctor((CollisionObject *)mem, 1);
                coll = (__typeof__(coll))mem;
                SoultreeCollisionObject_SetFlags(coll, 5);
                coll->field_80 = g_collStaticObject;
                coll->owner = model;
                SoultreeCollisionObject_Load(coll, &model->node, self->name);
            {
                    u8 *c = (u8 *)coll;

                    if (c != NULL)
                        c += 8;
                    GameObject_AddChild((GameObject *)((u8 *)model + 8), (GameObject *)c, 0);
            }
            }
        } else {
            model = self->finishGate;
            coll = self->finishColl;
        }
        if (i == 0) {
            EnduroRaceEvent_FindArrowParts(self, model);
            RetrieveTweak_Run(NULL);
        }
        half = model->node.half.x;
        side.x = look.z * half;
        side.z = -look.x * half;
        half *= 2.0f;
        height = model->node.center.y + model->node.half.y;
        if ((w = (Waypoint *)Mem_Calloc(1, 0x18, kFile, 1142)) == NULL)
            return 0;
        w->trigger = RaceStatus_AddGate(self->base.base.iface.status, half, height, 0.0f, -1.0f, 5, VEC4_ARG(&pos), VEC4_ARG(&look), VEC4_ARG(&side));
        w->coll = coll;
        w->model = model;
        if (*self->tail != NULL)
            w->next = (*self->tail)->next;
        *self->tail = w;
        self->tail = &w->next;
        w->prev = self->lastAdded;
        self->lastAdded = w;
        model->node.local[0].x = look.z;
        model->node.local[0].y = 0.0f;
        model->node.local[0].z = -look.x;
        model->node.local[1].x = 0.0f;
        model->node.local[1].y = 1.0f;
        model->node.local[1].z = 0.0f;
        model->node.local[2].x = look.x;
        model->node.local[2].y = 0.0f;
        model->node.local[2].z = look.z;
        model->node.local[3].x = pos.x;
        model->node.local[3].y = pos.y + 2.0f;
        model->node.local[3].z = pos.z;
        SoultreeObject_Invalidate(&model->node);
        VIRTUAL_CALL(coll, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(coll);
        CollisionObject_Place(coll, self->base.base.scene->base.collSpaces[0], 2);
        SoultreeObject_InsertInSpace(&model->node, self->base.base.scene->base.visSpaces[0], 2);
    }
    EnduroRaceEvent_UpdateArrows(self);
    return 1;
}

/* 0x0022a8e0 (208 B) vtable slot 23: racing, the event's; editing, the
   HUD's help (code 3) swapped (in the editor's first states) */
int EnduroRaceEvent_KeyDown(EnduroRaceEvent *self, struct ControlEvent *ev, s32 a2)
{
    s32 st;

    if (self->editing == 0) {
        if (QuadzillaEvent_KeyDown(&self->base.base, ev, a2))
            return 1;
    } else if (ControlBinding_Matches(3, 2, (const struct ControlBinding *)ev, 0x80000000)) {
        st = self->editState;
        if (st == 0 || (u32)(st - 1) <= 1 || st == 3) {
            if (self->hudSwap != 0)
            {
                QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 13);
                QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 14);
                self->hudSwap = 0;
            }
        else
            {
                QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 14);
                QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 13);
                self->hudSwap = 1;
            }
        }
    }
    return 0;
}

/* 0x0022a9b0 (16 B) vtable slot 68 */
int EnduroRaceEvent_Restart(EnduroRaceEvent *self)
{
    self->field_22c = 0;
    return QuadzillaRaceEvent_Restart(&self->base);
}

/* ---- the waypoint editor's state (EditorTick's statics; each guarded on
   its first use in the original, all reset when the editor (re)starts) ---- */

static Vec4  s_gatePos;                         /* 0x004a77a0 the gate held */
static Vec4  s_gateDir;                         /* 0x004a77b0 */
static Vec4  s_gateSize;                        /* 0x004a77c0 its half side */
static float s_gateWidth;                       /* 0x004a77d0 */
static float s_gateHeight;                      /* 0x004a77d8 */
static Vec4  s_savedPos;                        /* 0x004a77e0 a moved gate's, for a cancel */
static Vec4  s_savedDir;                        /* 0x004a77f0 */
static Vec4  s_savedSize;                       /* 0x004a7800 */
static CollisionObject *s_heldColl;             /* 0x004a7810 */
static RenderableObject *s_heldModel;           /* 0x004a7818 */
static Waypoint **s_held;                       /* 0x004a7820 the link of the gate moved */
static Waypoint *s_selected;                    /* 0x004a7828 the gate the cursor jumps from */
static Vec4  s_savedMatrix[4];                  /* 0x004a7830 a moved gate's model's */
static struct QuadzillaRacers *s_racers;        /* 0x004a7870 */
static QuadzillaVehicle *s_quad;                /* 0x004a7878 the player's */
static SoultreeNode *s_quadModel;               /* 0x004a7880 */
static Vec4 *s_quadWorld;                       /* 0x004a7890 its world matrix */
static float s_baseDist;                        /* 0x004a7898 200 */
static float s_viewTan;                         /* 0x004a78a0 0.8498 */
static float s_viewHalf;                        /* 0x004a78a8 the view's half width on the ground */
static struct Terrain *s_terrain;               /* 0x004a78b0 */
static float s_minX;                            /* 0x004a78b8 the terrain's bounds */
static float s_maxX;                            /* 0x004a78c0 */
static float s_minZ;                            /* 0x004a78c8 */
static float s_maxZ;                            /* 0x004a78d0 */
static float s_startX;                          /* 0x004a78d8 the quad's at the start */
static float s_startZ;                          /* 0x004a78e0 */
static s32   s_latch;                           /* 0x004a78e8 a button handled: wait for none */
static s32   s_rotating;                        /* 0x004a78f0 */
static float s_lastX;                           /* 0x004a78f8 the cursor jumped to */
static float s_lastZ;                           /* 0x004a7900 */
static float s_holdTime;                        /* 0x004a7908 a selection button held */
static float s_pitch;                           /* 0x004a7910 the camera's from above (pi/4) */
static float s_yaw;                             /* 0x004a7918 */
static float s_sinPitch;                        /* 0x004a7920 */
static float s_cosPitch;                        /* 0x004a7928 */
static float s_sinYaw;                          /* 0x004a7930 */
static float s_cosYaw;                          /* 0x004a7938 */
static float s_dist;                            /* 0x004a7940 the camera's from the cursor (150) */
static float s_pickRadius2;                     /* 0x004a7948 100: a gate under the cursor */
static Waypoint **s_hover;                      /* 0x004a7950 the link of the gate under it */
static s32   s_badPlace;                        /* 0x004a7958 the held gate can't go there */
static float s_marginX;                         /* 0x004a7960 the terrain's border */
static float s_marginZ;                         /* 0x004a7968 */

/* the guards of their first-use initialisations (C++ function statics in the original;
   kept at file scope for the inlines above, the guards written out) */
static s8   s_gatePosInit;                       /* 0x00461444 */
static s8   s_gateDirInit;                       /* 0x00461448 */
static s8   s_gateSizeInit;                      /* 0x0046144c */
static s8   s_savedPosInit;                      /* 0x00461450 */
static s8   s_savedDirInit;                      /* 0x00461454 */
static s8   s_savedSizeInit;                     /* 0x00461458 */
static s8   s_heldInit;                          /* 0x0046145c */
static s8   s_selectedInit;                      /* 0x00461460 */
static s8   s_racersInit;                        /* 0x00461464 */
static s8   s_quadInit;                          /* 0x00461468 */
static s8   s_quadModelInit;                     /* 0x0046146c */
static s8   s_quadWorldInit;                     /* 0x00461470 */
static s8   s_baseDistInit;                      /* 0x00461474 */
static s8   s_viewTanInit;                       /* 0x00461478 */
static s8   s_viewHalfInit;                      /* 0x0046147c */
static s8   s_terrainInit;                       /* 0x00461480 */
static s8   s_minXInit;                          /* 0x00461484 */
static s8   s_maxXInit;                          /* 0x00461488 */
static s8   s_minZInit;                          /* 0x0046148c */
static s8   s_maxZInit;                          /* 0x00461490 */
static s8   s_startXInit;                        /* 0x00461494 */
static s8   s_startZInit;                        /* 0x00461498 */
static s8   s_latchInit;                         /* 0x0046149c */
static s8   s_rotatingInit;                      /* 0x004614a0 */
static s8   s_lastXInit;                         /* 0x004614a4 */
static s8   s_lastZInit;                         /* 0x004614a8 */
static s8   s_holdTimeInit;                      /* 0x004614ac */
static s8   s_pitchInit;                         /* 0x004614b0 */
static s8   s_yawInit;                           /* 0x004614b4 */
static s8   s_sinPitchInit;                      /* 0x004614b8 */
static s8   s_cosPitchInit;                      /* 0x004614bc */
static s8   s_sinYawInit;                        /* 0x004614c0 */
static s8   s_cosYawInit;                        /* 0x004614c4 */
static s8   s_distInit;                          /* 0x004614c8 */
static s8   s_pickRadius2Init;                   /* 0x004614cc */
static s8   s_hoverInit;                         /* 0x004614d0 */
static s8   s_badPlaceInit;                      /* 0x004614d4 */
static s8   s_marginXInit;                       /* 0x004614d8 */
static s8   s_marginZInit;                       /* 0x004614dc */

/* the editor's buttons (the pad's actions) */
#define EDIT_DELETE             0       /* the held gate removed */
#define EDIT_CANCEL             1
#define EDIT_GRAB               2       /* a gate picked (or a new one), then put down */
#define EDIT_PREV               4       /* the cursor to the previous gate; held: turn left */
#define EDIT_NEXT               5       /* to the next; held: turn right */
#define EDIT_TEST               8       /* the course driven (and back) */
#define EDIT_MENU               9
#define EDIT_UP                 12
#define EDIT_RIGHT              13
#define EDIT_DOWN               14
#define EDIT_LEFT               15
#define ED_HELD(code)           VIRTUAL_CALL(( \
                                    &GAME()->base.base.control->base), vptr, 0x14, int (*)(ControlInterface *, s32, s32, s32, s32))( \
                                    &GAME()->base.base.control->base, code, 2, 0x3f, 0)
/* the race status's gates (RaceStatus.cpp, not yet curated) */
#define RS_GATES(rs)            (*(GateClass **)((u8 *)(rs) + 0x6c))
#define RS_GATE_TAIL(rs)        (*(GateClass ***)((u8 *)(rs) + 0x70))
#define GATE_NEXT(g)            (*(GateClass **)&(g)->field_88)
/* a record's steering (RaceStatus.cpp) */
#define REC_PREV_DIST(r)        (*(float *)((u8 *)(r) + 0x10))
#define REC_GATE_DIST(r)        (*(float *)((u8 *)(r) + 0x14))
#define REC_POS(r)              (*(Vec4 *)((u8 *)(r) + 0x60))
#define REC_PREV_POS(r)         (*(Vec4 *)((u8 *)(r) + 0x70))
#define REC_HEADING(r)          (*(Vec4 *)((u8 *)(r) + 0x1a0))
#define REC_LINK_CALL(l, slot, T) VIRTUAL_CALL_AT(0xc, (slot), T)

extern void  TireModel_Reset(TireModel *self);                                  /* 0x001ecae0 */
extern void  SoultreeObject_UpdateWorld(SoultreeNode *self);                    /* 0x00164a30 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern void  FastSinCos(float x, float *s, float *c);                           /* 0x001ab4d0 */
extern float FastSin(float x);                                                  /* 0x001aafe0 */
extern float FastCos(float x);                                                  /* 0x001ab060 */
extern float sqrtf(float x);                                                    /* sqrt.s, VU0 */
extern float fabsf(float x);                                                    /* abs.s */

#define GAME_CALL(slot, T)      VIRTUAL_CALL(GAME(), base.base.vptr, (slot), T)
#define INDEV_CALL(d, slot, T)  VIRTUAL_CALL((d), vptr, (slot), T)
#define INDEV_SLOT_PRESENT      0x48    /* 16 the pad plugged in */
#define MENU_UP(m)              (*((u8 *)(m) + 0x29) & 1)

/* the editor's tick's end: with the pad pulled (no fade, the pad's menu
   not up) the buttons wait; then the race event's tick */
/* |v| (inlined: x x + y y on the accumulator, then z z) */
static inline float Enduro_Length(const V4 &v)
{
    return SQRTF(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline float Enduro_Stick(InputAxisBinding *axis)
{
    return axis->value;
}

/* an angle brought back into [-pi, pi] */
static inline float Enduro_WrapAngle(float a)
{
    float r = a - (float)FTOI_N(a * 0.15915494f) * 6.2831855f;

    if (!(r <= 3.1415927f))
        r = r - 6.2831855f;
    else if (r < -3.1415927f)
        r = r + 6.2831855f;
    return r;
}

static inline int Enduro_EditorEnd(EnduroRaceEvent *self, float dt)
{
    PSXInputDevice *pad;
    GameObject *menu;

    if (!VideoFXManager_IsFaded(self->base.base.fx)) {
        pad = GAME()->base.base.control->base.devices[0];
        if (!INDEV_CALL(pad, INDEV_SLOT_PRESENT, int (*)(PSXInputDevice *))(pad) &&
            (menu = OVERLAYS_FIELD(self->base.base.overlays, padMenu)) != NULL && !MENU_UP(menu))
            s_latch = 1;
    }
    return QuadzillaRaceEvent_Tick(&self->base, dt);
}

/* the camera s_dist from the cursor at the pitch and yaw (10 above the
   ground at least), looking at it; its up across the yaw when it looks
   straight down */
/* *a += *b (x, y, z) */
static inline void Enduro_AddTo(Vec4 *a, const Vec4 *b)
{
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}

/* the edit camera s_dist away from the cursor at s_pitch / s_yaw, 10 above
   the ground at least, looking at it; its up: (dir x a) x dir, a across the
   yaw when it looks straight down (SETY: what the first use also does, a's y
   cleared). Macros, not inlines: their temporaries are the function's */
#define Enduro_AimCamera(self, ground, a, SETY) \
{ \
    self->editCamera->base.pos.y = s_dist * s_cosPitch; \
    t = s_dist * s_sinPitch; \
    self->editCamera->base.pos.z = -t * s_cosYaw; \
    self->editCamera->base.pos.x = -t * s_sinYaw; \
    Enduro_AddTo(&self->editCamera->base.pos, &self->editPos); \
    *(ground) = self->editCamera->base.pos; \
    Terrain_GetGround(s_terrain, ground, NULL, 0, NULL); \
    if (!((ground)->y <= self->editCamera->base.pos.y - 10.0f)) \
        self->editCamera->base.pos.y = (ground)->y + 10.0f; \
    *(V4 *)&self->editCamera->base.dir = \
        V4_Normalized(*(V4 *)&self->editPos - *(V4 *)&self->editCamera->base.pos); \
    if (self->editCamera->base.dir.y <= -0.99f) { \
        (a)->x = s_sinYaw; \
        SETY \
        (a)->z = s_cosYaw; \
        *(V4 *)&self->editCamera->base.up = V4_Normalized(V4_Cross2(V4_Cross2(*(V4 *)&self->editCamera->base.dir, *(V4 *)(a)), \
                                                       *(V4 *)&self->editCamera->base.dir)); \
    } else { \
        *(V4 *)&self->editCamera->base.up = V4_Normalized(V4_Cross2(V4_Cross2(*(V4 *)&self->editCamera->base.dir, *(V4 *)&s_axisY), \
                                                       *(V4 *)&self->editCamera->base.dir)); \
    } \
    GO_CALL(self->editCamera, CAM_SLOT_UPDATE, void (*)(PSXCamera *))(self->editCamera); \
}

/* the cursor's model 10 times its size facing (fx, fz), 10 above the
   cursor less (ox, oz) */
#define Enduro_SetCursor(self, fx, fz, ox, oz) \
{ \
    self->cursor->node.local[0].x = (fz) * 10.0f; \
    self->cursor->node.local[0].y = 0.0f; \
    self->cursor->node.local[0].z = -(fx) * 10.0f; \
    self->cursor->node.local[1].x = 0.0f; \
    self->cursor->node.local[1].y = 10.0f; \
    self->cursor->node.local[1].z = 0.0f; \
    self->cursor->node.local[2].x = (fx) * 10.0f; \
    self->cursor->node.local[2].y = 0.0f; \
    self->cursor->node.local[2].z = (fz) * 10.0f; \
    self->cursor->node.local[3].x = self->editPos.x - (ox); \
    self->cursor->node.local[3].y = self->editPos.y + 10.0f; \
    self->cursor->node.local[3].z = self->editPos.z - (oz); \
    SoultreeObject_Invalidate(&self->cursor->node); \
    SoultreeObject_UpdateSearch(&self->cursor->node); \
}

/* the view's forward on the ground (the up's when it looks straight down) */
static inline void Enduro_ViewForward(EnduroRaceEvent *self, Vec4 *v)
{
    if (!(self->editCamera->base.dir.y < -0.99f) && self->editCamera->base.dir.y <= 0.99f) {
        v->x = self->editCamera->base.dir.x;
        v->z = self->editCamera->base.dir.z;
    } else {
        v->x = self->editCamera->base.up.x;
        v->z = self->editCamera->base.up.z;
    }
    v->y = 0.0f;
    VU0_NORMALIZE(v, v);
}

/* the race status's gates rebuilt from the course */
static inline void Enduro_LinkGates(EnduroRaceEvent *self)
{
    Waypoint *w;

    RS_GATE_TAIL(self->base.base.iface.status) = &RS_GATES(self->base.base.iface.status);
    for (w = self->waypoints; w != NULL && w->next != NULL; w = w->next) {
        *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
        RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
    }
    if (w != NULL) {
        *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
        RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
    }
}

/* a gate model back to the pool (or the finish uncolored) */
#define Enduro_FreeModel(self, m) \
{ \
    s32 i; \
 \
    if ((m) != self->finishGate) { \
        for (i = 0; i < 49; i++) { \
            if (self->gateModels[i] == (m)) { \
                ContainerList_Int_Add(&self->freeGates, i); \
                break; \
            } \
        } \
    } else { \
        RenderableObject_ExchangeVec190(m, 1.0f, 1.0f, 1.0f); \
    } \
}

/* the cursor (and the view) at a gate */
#define Enduro_JumpTo(self, w, ground, v) \
{ \
    self->editPos = TRIGGER_POS((w)->trigger); \
    s_lastX = self->editPos.x; \
    s_lastZ = self->editPos.z; \
    Enduro_AimCamera(self, ground, v, ;); \
    s_gateDir = TRIGGER_DIR((w)->trigger); \
    Enduro_SetCursor(self, s_gateDir.x, s_gateDir.z, s_gateDir.x * 0.2f, s_gateDir.z * 0.2f); \
    self->lastAdded = (w); \
    self->tail = &(w)->next; \
}

/* 0x0022a9c0 (16008 B) the course's editor and the test drive's: the free camera over the
   course (the sticks pan, turn and tilt it; the d-pad slides), the gate
   under the cursor lit; a gate grabbed (or a new one from the pool),
   turned and put down where it fits (not under water, clear of the
   ground and the other gates), cancelled or removed; the cursor jumped
   from gate to gate; the menu; the test drive on the course (the quad at
   the last gate, the gates in the race status) and back. Then the race
   event's tick (its result).
   The (void)0 stand for something the original had here, not known what: MWCC
   never sets the "has a call" byte of a constant's node, it keeps whatever the
   parser's memory held, and so how much was parsed before a call decides which
   of its constants are loaded first. */
int EnduroRaceEvent_EditorTick(EnduroRaceEvent *self, float dt)
{
    (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0;
    (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0;
    (void)0; (void)0; (void)0; (void)0; (void)0;
    struct RaceStatus *rs;
    s32 found;
    GateClass *gate;
    GateClass *next;
    Waypoint **link;
    Waypoint *w;
    void *rec;
    void *p;
    Vec4 ground;
    Vec4 v;
    Vec4 d;
    float hold;
    float speed;
    float angle;
    float fwd;
    float strafe;
    float turn;
    float tilt;
    float step;
    float c;
    float s;
    float inv;
    float t;
    float fx;
    float fz;
    s32 k;

    if (!s_gatePosInit) {
        Vec4_Default(&s_gatePos);
        s_gatePosInit = 1;
    }
    if (!s_gateDirInit) {
        Vec4_Default(&s_gateDir);
        s_gateDirInit = 1;
    }
    if (!s_gateSizeInit) {
        Vec4_Default(&s_gateSize);
        s_gateSizeInit = 1;
    }
    if (!s_savedPosInit) {
        Vec4_Default(&s_savedPos);
        s_savedPosInit = 1;
    }
    if (!s_savedDirInit) {
        Vec4_Default(&s_savedDir);
        s_savedDirInit = 1;
    }
    if (!s_savedSizeInit) {
        Vec4_Default(&s_savedSize);
        s_savedSizeInit = 1;
    }
    Vec4_Default(&ground);
    angle = 0.0f;
    if (!s_heldInit) {
        s_held = NULL;
        s_heldInit = 1;
    }
    if (!s_selectedInit) {
        s_selected = NULL;
        s_selectedInit = 1;
    }
    if (!s_racersInit) {
        s_racers = ((QuadzillaEvent *)GAME()->event)->racers;
        s_racersInit = 1;
    }
    if (!s_quadInit) {
        s_quad = RACERS_VEHICLES(s_racers)[0];
        s_quadInit = 1;
    }
    if (!s_quadModelInit) {
        s_quadModel = s_quad->base.base.model;
        s_quadModelInit = 1;
    }
    if (!s_quadWorldInit) {
        s_quadWorld = s_quadModel->world;
        s_quadWorldInit = 1;
    }
    Vec4_Default(&v);
    if (!s_baseDistInit) {
        s_baseDist = 200.0f;
        s_baseDistInit = 1;
    }
    if (!s_viewTanInit) {
        s_viewTan = 0.8498393f;
        s_viewTanInit = 1;
    }
    if (!s_viewHalfInit) {
        s_viewHalf = s_viewTan * s_baseDist;
        s_viewHalfInit = 1;
    }
    if (!s_terrainInit) {
        s_terrain = self->base.base.scene->base.terrain;
        s_terrainInit = 1;
    }
    if (!s_minXInit) {
        s_minX = s_terrain->boundsMin.x;
        s_minXInit = 1;
    }
    if (!s_maxXInit) {
        s_maxX = s_terrain->boundsMax.x;
        s_maxXInit = 1;
    }
    if (!s_minZInit) {
        s_minZ = s_terrain->boundsMin.z;
        s_minZInit = 1;
    }
    if (!s_maxZInit) {
        s_maxZ = s_terrain->boundsMax.z;
        s_maxZInit = 1;
    }
    if (!s_startXInit) {
        s_startX = 0.0f;
        s_startXInit = 1;
    }
    if (!s_startZInit) {
        s_startZ = 0.0f;
        s_startZInit = 1;
    }
    if (!s_latchInit) {
        s_latch = 0;
        s_latchInit = 1;
    }
    if (!s_rotatingInit) {
        s_rotating = 0;
        s_rotatingInit = 1;
    }
    if (!s_lastXInit) {
        s_lastX = s_quadWorld[3].x;
        s_lastXInit = 1;
    }
    if (!s_lastZInit) {
        s_lastZ = s_quadWorld[3].z;
        s_lastZInit = 1;
    }
    if (!s_holdTimeInit) {
        s_holdTime = 0.0f;
        s_holdTimeInit = 1;
    }
    if (!s_pitchInit) {
        s_pitch = 0.7853982f;
        s_pitchInit = 1;
    }
    if (!s_yawInit) {
        s_yaw = 0.0f;
        s_yawInit = 1;
    }
    if (!s_sinPitchInit) {
        s_sinPitch = 0.70710677f;
        s_sinPitchInit = 1;
    }
    if (!s_cosPitchInit) {
        s_cosPitch = 0.70710677f;
        s_cosPitchInit = 1;
    }
    if (!s_sinYawInit) {
        s_sinYaw = 0.0f;
        s_sinYawInit = 1;
    }
    if (!s_cosYawInit) {
        s_cosYaw = 1.0f;
        s_cosYawInit = 1;
    }
    if (!s_distInit) {
        s_dist = 150.0f;
        s_distInit = 1;
    }
    if (!s_pickRadius2Init) {
        s_pickRadius2 = 100.0f;
        s_pickRadius2Init = 1;
    }
    if (!s_hoverInit) {
        s_hover = NULL;
        s_hoverInit = 1;
    }
    if (!s_badPlaceInit) {
        s_badPlace = 0;
        s_badPlaceInit = 1;
    }
    if (!s_marginXInit) {
        s_marginX = self->base.base.scene->base.environment->widthScale * 150.0f;
        s_marginXInit = 1;
    }
    if (!s_marginZInit) {
        s_marginZ = self->base.base.scene->base.environment->breadthScale * 150.0f;
        s_marginZInit = 1;
    }
    if (self->field_2ac == 0) {
        s_held = NULL;
        s_selected = NULL;
        s_racers = ((QuadzillaEvent *)GAME()->event)->racers;
        s_quad = RACERS_VEHICLES(s_racers)[0];
        s_quadModel = s_quad->base.base.model;
        s_quadWorld = s_quadModel->world;
        s_baseDist = 200.0f;
        s_viewTan = 0.8498393f;
        s_viewHalf = 0.8498393f * s_baseDist;
        s_terrain = self->base.base.scene->base.terrain;
        s_minX = s_terrain->boundsMin.x;
        s_maxX = s_terrain->boundsMax.x;
        s_minZ = s_terrain->boundsMin.z;
        s_maxZ = s_terrain->boundsMax.z;
        s_startX = 0.0f;
        s_startZ = 0.0f;
        s_latch = 0;
        s_rotating = 0;
        s_lastX = s_quadWorld[3].x;
        s_lastZ = s_quadWorld[3].z;
        s_holdTime = 0.0f;
        s_pitch = 0.7853982f;
        s_yaw = 0.0f;
        s_sinPitch = 0.70710677f;
        s_cosPitch = 0.70710677f;
        s_sinYaw = 0.0f;
        s_cosYaw = 1.0f;
        s_dist = 150.0f;
        s_pickRadius2 = 100.0f;
        s_hover = NULL;
        s_badPlace = 0;
        s_marginX = self->base.base.scene->base.environment->widthScale * 150.0f;
        s_marginZ = self->base.base.scene->base.environment->breadthScale * 150.0f;
        GO_CALL(self->base.base.cameras[0], GO_SLOT_DEACTIVATE, void (*)(PSXCamera *))(
            self->base.base.cameras[0]);
        GO_CALL(self->editCamera, GO_SLOT_ACTIVATE, void (*)(PSXCamera *))(self->editCamera);
        GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *, Camera *,
                                                  Camera *))(
            GAME(), (Camera *)self->editCamera, NULL, NULL, NULL);
    }
    if (self->editState != 5 && self->editState != 8) {
        if (self->field_2ac == 0) {
            /* the editor's start: the cursor at the quad, the view around it */
            self->field_2ac = 1;
            s_startX = s_quadWorld[3].x;
            s_startZ = s_quadWorld[3].z;
            self->editPos.x = s_quadWorld[3].x;
            self->editPos.z = s_quadWorld[3].z;
            s_lastX = s_quadWorld[3].x;
            s_lastZ = s_quadWorld[3].z;
            Terrain_GetGround(s_terrain, &self->editPos, NULL, 0, NULL);
            Enduro_AimCamera(self, &ground, &v, v.y = 0.0f;);
            Enduro_ViewForward(self, &v);
            v.x *= 10.0f;
            v.z *= 10.0f;
            self->cursor->node.local[0].x = v.z;
            self->cursor->node.local[0].y = 0.0f;
            self->cursor->node.local[0].z = -v.x;
            self->cursor->node.local[1].x = 0.0f;
            self->cursor->node.local[1].y = 10.0f;
            self->cursor->node.local[1].z = 0.0f;
            self->cursor->node.local[2].x = v.x;
            self->cursor->node.local[2].y = 0.0f;
            self->cursor->node.local[2].z = v.z;
            self->cursor->node.local[3].x = self->editPos.x - v.x;
            self->cursor->node.local[3].y = self->editPos.y + 10.0f;
            self->cursor->node.local[3].z = self->editPos.z - v.z;
            SoultreeObject_Invalidate(&self->cursor->node);
            SoultreeObject_UpdateSearch(&self->cursor->node);
        }

        /* the sticks: the cursor moved (faster higher up), the view turned and
           tilted; the d-pad slides it */
        fwd = Enduro_Stick(s_racers->steer[0]);
        fwd = fwd * fwd * fwd;
        speed = self->editPos.y * 0.5f * dt;
        strafe = Enduro_Stick(s_racers->lean[0]);
        strafe = strafe * strafe * strafe;
        turn = Enduro_Stick(s_racers->turn[0]);
        tilt = Enduro_Stick(s_racers->tilt[0]);
        v.x = self->editPos.x + speed * (fwd * s_cosYaw - strafe * s_sinYaw);
        v.z = self->editPos.z - speed * (strafe * s_cosYaw + fwd * s_sinYaw);
        if (ED_HELD(EDIT_UP)) {
            v.z = v.z + s_cosYaw * speed * 0.5f;
            v.x = v.x + s_sinYaw * speed * 0.5f;
        }
        if (ED_HELD(EDIT_DOWN)) {
            v.z = v.z - s_cosYaw * speed * 0.5f;
            v.x = v.x - s_sinYaw * speed * 0.5f;
        }
        if (ED_HELD(EDIT_LEFT)) {
            v.x = v.x - s_cosYaw * speed * 0.5f;
            v.z = v.z + s_sinYaw * speed * 0.5f;
        }
        if (ED_HELD(EDIT_RIGHT)) {
            v.x = v.x + s_cosYaw * speed * 0.5f;
            v.z = v.z - s_sinYaw * speed * 0.5f;
        }
        self->editPos.x = v.x;
        self->editPos.z = v.z;
        t = tilt * tilt * tilt * dt * 0.2f;
        if (!(FABSF(t) <= 0.0f)) {
            s_pitch = s_pitch + t;
            if (s_pitch < 0.0f)
                s_pitch = 0.0f;
            else if (s_pitch > 1.5707964f)
                s_pitch = 1.5707964f;
            FastSinCos(s_pitch, &s_sinPitch, &s_cosPitch);
        }
        t = turn * turn * turn * dt * 0.2f;
        if (!(FABSF(t) <= 0.0f)) {
            s_yaw = Enduro_WrapAngle(s_yaw + t);
            FastSinCos(s_yaw, &s_sinYaw, &s_cosYaw);
        }
        ground = self->editPos;
        Terrain_GetGround(s_terrain, &ground, NULL, 0, NULL);
        self->editPos.y = ground.y;
        /* inside the terrain less its border, the view's width kept */
        s_viewHalf = s_viewTan * s_dist;
        if (self->editPos.x + s_viewHalf > s_maxX - s_marginX)
            self->editPos.x = (s_maxX - s_marginX) - s_viewHalf;
        else if (self->editPos.x - s_viewHalf < s_minX + s_marginX)
            self->editPos.x = s_minX + s_marginX + s_viewHalf;
        if (self->editPos.z + s_viewHalf > s_maxZ - s_marginZ)
            self->editPos.z = (s_maxZ - s_marginZ) - s_viewHalf;
        else if (self->editPos.z - s_viewHalf < s_minZ + s_marginZ)
            self->editPos.z = s_minZ + s_marginZ + s_viewHalf;
        Enduro_AimCamera(self, &ground, &v, ;);

        /* the gate under the cursor lit (and the cursor) */
        (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0; (void)0;
        (void)0; (void)0; (void)0; (void)0; (void)0;
        link = &self->waypoints;
        found = 0;
        while (*link != NULL && !found) {
            fz = (*link)->model->node.world[3].z - self->editPos.z;
            fx = (*link)->model->node.world[3].x - self->editPos.x;
            t = fz * fz + fx * fx;
            if (!(t <= s_pickRadius2))
                link = &(*link)->next;
            else
                found = 1;
        }
        if (found) {
            if (s_hover != link) {
                if (s_hover != NULL)
                    RenderableObject_ExchangeVec190((*s_hover)->model, 1.0f, 1.0f, 1.0f);
                s_hover = link;
                RenderableObject_ExchangeVec190(self->cursor, 1.0f, 2.0f, 1.0f);
                RenderableObject_ExchangeVec190((*s_hover)->model, 1.0f, 2.0f, 1.0f);
            }
        } else {
            if (s_hover != NULL)
                RenderableObject_ExchangeVec190((*s_hover)->model, 1.0f, 1.0f, 1.0f);
            s_hover = NULL;
            RenderableObject_ExchangeVec190(self->cursor, 1.0f, 1.0f, 1.0f);
        }

        if (self->editState == 2 && s_heldModel != NULL) {
            /* the held gate turned (prev/next held), at the cursor on the
               ground; red where it can't go */
            if (ED_HELD(EDIT_PREV) || ED_HELD(EDIT_NEXT)) {
                float fz, fx, nx, nz;

                if (ED_HELD(EDIT_PREV)) {
                    angle = -0.031415f;
                    s_rotating = 1;
                } else if (ED_HELD(EDIT_NEXT)) {
                    angle = 0.031415f;
                    s_rotating = 1;
                }
                c = FastCos(angle);
                s = FastSin(angle);
                fx = s_heldModel->node.local[0].x;
                fz = s_heldModel->node.local[0].z;
                nx = c * fx + s * fz;
                s_heldModel->node.local[0].x = nx;
                nz = c * fz - s * fx;
                s_heldModel->node.local[0].z = nz;
                fx = s_heldModel->node.local[2].x;
                fz = s_heldModel->node.local[2].z;
                nx = c * fx + s * fz;
                s_heldModel->node.local[2].x = nx;
                nz = c * fz - s * fx;
                s_heldModel->node.local[2].z = nz;
            }
            s_gatePos.x = self->editPos.x;
            s_gatePos.z = self->editPos.z;
            s_gateDir.x = s_heldModel->node.local[2].x;
            s_gateDir.y = 0.0f;
            s_gateDir.z = s_heldModel->node.local[2].z;
            VU0_NORMALIZE(&s_gateDir, &s_gateDir);
            s_gateSize.x = s_gateDir.z * s_gateWidth * 0.5f;
            s_gateSize.z = -s_gateDir.x * s_gateWidth * 0.5f;
            Terrain_GetGround(self->base.base.scene->base.terrain, &s_gatePos, NULL, 0, NULL);
            s_heldModel->node.local[3].x = s_gatePos.x;
            s_heldModel->node.local[3].y = s_gatePos.y + 2.0f;
            s_heldModel->node.local[3].z = s_gatePos.z;
            SoultreeObject_Invalidate(&s_heldModel->node);
            SoultreeObject_UpdateSearch(&s_heldModel->node);
            VIRTUAL_CALL(s_heldColl, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(s_heldColl);
            if (s_held != NULL && *s_held != NULL) {
                GateClass *gate = (GateClass *)(*s_held)->trigger;

                TRIGGER_POS(gate) = s_gatePos;
                TRIGGER_DIR(gate) = s_gateDir;
                gate->size = s_gateSize;
            }
            Enduro_SetCursor(self, s_gateDir.x, s_gateDir.z, s_gateDir.x * 0.2f, s_gateDir.z * 0.2f);
            v = s_gatePos;
            if (self->base.base.scene->base.water != NULL)
                Water_GetHeight((struct Water *)self->base.base.scene->base.water, &v, NULL, 0);
            if (v.y > s_gatePos.y ||
                EnduroRaceEvent_GateRays(self, s_gateWidth, s_gateHeight, &s_gatePos, &s_gateDir,
                                         &s_gateSize, s_heldColl) ||
                EnduroRaceEvent_NearWaypoint(self, &s_gatePos.x, s_heldModel)) {
                RenderableObject_ExchangeVec190(s_heldModel, 2.0f, 1.0f, 1.0f);
                s_badPlace = 1;
            } else {
                RenderableObject_ExchangeVec190(s_heldModel, 2.0f, 2.0f, 1.0f);
                s_badPlace = 0;
            }
        } else {
            /* the cursor facing the view (its last offset, as the original) */
            Enduro_ViewForward(self, &v);
            Enduro_SetCursor(self, v.x, v.z, self->cursor->node.world[2].x,
                             self->cursor->node.world[2].z);
        }

        if (ED_HELD(EDIT_TEST)) {
            /* the test drive: the quad at the last gate facing the first, the
               gates in the race status, the player's view */
            if (self->editState == 0 && s_latch == 0 && 1 < self->waypointCount) {
                self->editState = 5;
                s_latch = 1;
                QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 14);
                QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 1);
                QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 9);
                QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 13);
                EnduroRaceEvent_LeaveEditor(self);
                RS_GATE_TAIL(self->base.base.iface.status) = &RS_GATES(self->base.base.iface.status);
                for (w = self->waypoints; w != NULL && w->next != NULL; w = w->next) {
                    *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
                    RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
                }
                if (w != NULL) {
                    *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
                    RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
                }
                self->base.base.controllers[0]->follow->base.snap = 1;
                if (w != NULL) {
                    *(V4 *)&v = *(V4 *)&TRIGGER_POS(self->waypoints->trigger) - *(V4 *)&TRIGGER_POS(w->trigger);
                    v.y = 0.0f;
                    VU0_NORMALIZE(&v, &v);
                    s_quadWorld[0].x = v.z;
                    s_quadWorld[0].y = 0.0f;
                    s_quadWorld[0].z = -v.x;
                    s_quadWorld[2].x = v.x;
                    s_quadWorld[2].y = 0.0f;
                    s_quadWorld[2].z = v.z;
                    s_quadWorld[3].x = TRIGGER_POS(w->trigger).x;
                    s_quadWorld[3].y = TRIGGER_POS(w->trigger).y;
                    s_quadWorld[3].z = TRIGGER_POS(w->trigger).z;
                    REC_HEADING(s_quad->base.base.driver) = v;
                } else {
                    s_quadWorld[0].x = 1.0f;
                    s_quadWorld[0].y = 0.0f;
                    s_quadWorld[0].z = 0.0f;
                    s_quadWorld[2].x = 0.0f;
                    s_quadWorld[2].y = 0.0f;
                    s_quadWorld[2].z = 1.0f;
                    v = self->editPos;
                    Terrain_GetGround(s_terrain, &v, NULL, 0, NULL);
                    s_quadWorld[3].x = v.x;
                    s_quadWorld[3].y = v.y + 3.0f;
                    s_quadWorld[3].z = v.z;
                }
                s_quadWorld[1].x = 0.0f;
                s_quadWorld[1].y = 1.0f;
                s_quadWorld[1].z = 0.0f;
                SoultreeObject_UpdateWorld(s_quadModel);
                REC_NEXT_GATE(s_quad->base.base.driver) = RS_GATES(self->base.base.iface.status);
                TireModel_Reset(s_quad->base.base.tires[0]);
                TireModel_Reset(s_quad->base.base.tires[1]);
                TireModel_Reset(s_quad->base.base.tires[2]);
                TireModel_Reset(s_quad->base.base.tires[3]);
                GO_CALL(s_quad->base.base.body, RB_SLOT_47, void (*)(PhysicsRigidBody *))(
                    s_quad->base.base.body);
                GO_CALL(self->base.base.cameras[0], GO_SLOT_TICK, int (*)(PSXCamera *, float))(
                    self->base.base.cameras[0], dt);
                GO_CALL(s_quad, GO_SLOT_TICK, int (*)(QuadzillaVehicle *, float))(s_quad, dt);
                GO_CALL(self->base.base.cameras[0], GO_SLOT_TICK, int (*)(PSXCamera *, float))(
                    self->base.base.cameras[0], dt);
                GO_CALL(s_quad, GO_SLOT_TICK, int (*)(QuadzillaVehicle *, float))(s_quad, dt);
                GO_CALL(self->base.base.cameras[0], GO_SLOT_ACTIVATE, void (*)(PSXCamera *))(
                    self->base.base.cameras[0]);
                GO_CALL(self->editCamera, GO_SLOT_DEACTIVATE, void (*)(PSXCamera *))(
                    self->editCamera);
                GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *,
                                                          Camera *, Camera *))(
                    GAME(), (Camera *)self->base.base.cameras[0], NULL, NULL, NULL);
                if (s_quad->arrow != NULL && self->waypoints != NULL)
                    RO_CALL(s_quad->arrow, ST_SLOT_ACTIVATE, void (*)(void *))(s_quad->arrow);
                RO_CALL(self->cursor, ST_SLOT_DEACTIVATE, void (*)(void *))(self->cursor);
                if (s_quad->markers != NULL) {
                    RO_CALL(s_quad->markers, ST_SLOT_ACTIVATE, void (*)(void *))(s_quad->markers);
                    /* (the hold time not kept: as the original) */
                    goto end;
                }
            }
        } else if (ED_HELD(EDIT_DELETE)) {
            /* the held gate removed (and its waypoint) */
            if (self->editState == 2 && s_latch == 0) {
                s_latch = 1;
                CollisionObject_Remove(s_heldColl);
                SoultreeObject_RemoveFromSpace(&s_heldModel->node);
                Enduro_FreeModel(self, s_heldModel);
                s_heldColl = NULL;
                s_heldModel = NULL;
                if (s_held != NULL && *s_held != NULL) {
                    RaceStatus_RemoveGate(self->base.base.iface.status, (GateClass *)(*s_held)->trigger);
                    w = *s_held;
                    *s_held = w->next;
                    if (*s_held != NULL)
                        (*s_held)->prev = w->prev;
                    s_selected = *s_held;
                    if (w == self->lastAdded) {
                        self->lastAdded = w->prev;
                        if (!(self->lastAdded == NULL))
                            self->tail = &self->lastAdded->next;
                        else
                            self->tail = &self->waypoints;
                    }
                    s_held = NULL;
                    Mem_Free(w, kFile, 1791);
                    self->waypointCount--;
                    if (self->waypointCount < 2)
                        self->tail = &self->waypoints;
                    s_hover = NULL;
                }
                EnduroRaceEvent_UpdateArrows(self);
                EnduroRaceEvent_SetFinish(self);
                self->editState = 0;
            }
        } else if (ED_HELD(EDIT_MENU)) {
            if (s_latch == 0) {
                EnduroRaceEvent_UpdateArrows(self);
                EnduroRaceEvent_SetFinish(self);
                RS_GATE_TAIL(self->base.base.iface.status) = &RS_GATES(self->base.base.iface.status);
                for (w = self->waypoints; w != NULL && w->next != NULL; w = w->next) {
                    *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
                    RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
                }
                if (w != NULL) {
                    *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
                    RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
                }
                GO_CALL(self, EVENT_SLOT_MENU, void (*)(EnduroRaceEvent *, s32, s32, GameObject *,
                                                        s32))(
                    self, 1, 0, OVERLAYS_FIELD(self->base.base.overlays, pauseMenu), 0);
                s_latch = 1;
            }
        } else if (ED_HELD(EDIT_GRAB)) {
            if (s_latch == 0) {
                s_latch = 1;
                if (self->editState == 0) {
                    /* the gate under the cursor picked up, or a new one from
                       the pool facing the view */
                    self->editState = 2;
                    if (s_hover != NULL) {
                        found = 1;
                        s_held = s_hover;
                        s_selected = *s_hover;
                    }
                    if (found) {
                        s_heldModel = (*s_held)->model;
                        s_heldColl = (*s_held)->coll;
                        VU0_MATCOPY(s_savedMatrix, s_heldModel->node.world);
                        s_gatePos = TRIGGER_POS((*s_held)->trigger);
                        s_gateDir = TRIGGER_DIR((*s_held)->trigger);
                        s_gateSize = ((GateClass *)(*s_held)->trigger)->size;
                        s_gateWidth = ((GateClass *)(*s_held)->trigger)->field_70;
                        s_gateHeight = ((GateClass *)(*s_held)->trigger)->field_74;
                        s_savedPos = s_gatePos;
                        s_savedDir = s_gateDir;
                        s_savedSize = s_gateSize;
                        RenderableObject_ExchangeVec190(s_heldModel, 2.0f, 2.0f, 1.0f);
                    } else if (self->freeGates.count < 1) {
                        s_latch = 0;
                        self->editState = 0;
                    } else {
                        s_gatePos.x = self->editPos.x;
                        s_gatePos.z = self->editPos.z;
                        s_gateDir.x = self->cursor->node.local[2].x;
                        s_gateDir.y = 0.0f;
                        s_gateDir.z = self->cursor->node.local[2].z;
                        VU0_NORMALIZE(&s_gateDir, &s_gateDir);
                        Terrain_GetGround(self->base.base.scene->base.terrain, &s_gatePos, NULL, 0,
                                          NULL);
                        strcpy(self->name, GAME()->settings->track);
                        strcat(self->name, "endwgate.slt");
                        k = ContainerList_Int_Get(&self->freeGates, 0);
                        ContainerList_Int_RemoveAt(&self->freeGates, 0);
                        s_heldModel = self->gateModels[k];
                        s_gateWidth = s_heldModel->node.half.x;
                        s_gateSize.x = s_gateDir.z * s_gateWidth;
                        s_gateSize.z = -s_gateDir.x * s_gateWidth;
                        s_gateWidth *= 2.0f;
                        s_gateHeight = s_heldModel->node.half.y * 2.0f;
                        s_heldColl = self->gateColls[k];
                        s_heldModel->node.local[0].x = s_gateDir.z;
                        s_heldModel->node.local[0].y = 0.0f;
                        s_heldModel->node.local[0].z = -s_gateDir.x;
                        s_heldModel->node.local[1].x = 0.0f;
                        s_heldModel->node.local[1].y = 1.0f;
                        s_heldModel->node.local[1].z = 0.0f;
                        s_heldModel->node.local[2].x = s_gateDir.x;
                        s_heldModel->node.local[2].y = 0.0f;
                        s_heldModel->node.local[2].z = s_gateDir.z;
                        s_heldModel->node.local[3].x = s_gatePos.x;
                        s_heldModel->node.local[3].y = s_gatePos.y + 2.0f;
                        s_heldModel->node.local[3].z = s_gatePos.z;
                        SoultreeObject_Invalidate(&s_heldModel->node);
                        VIRTUAL_CALL(s_heldColl, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(
                            s_heldColl);
                        CollisionObject_Place(s_heldColl, self->base.base.scene->base.collSpaces[0], 2);
                        SoultreeObject_InsertInSpace(&s_heldModel->node,
                                                     self->base.base.scene->base.visSpaces[0], 2);
                        RenderableObject_ExchangeVec190(s_heldModel, 2.0f, 2.0f, 1.0f);
                    }
                } else if (self->editState == 2 && s_badPlace == 0) {
                    /* put down: a new gate's waypoint after the last added (the
                       first stays the head, as the original) */
                    if (s_held == NULL || *s_held == NULL) {
                        if ((w = (Waypoint *)Mem_Calloc(1, 0x18, kFile, 1934)) == NULL)
                            return 0;
                        p = Mem_New(0x90, kFile, 1940);
                        if (p != NULL)
                            p = (__typeof__(p))GateClass_ctor((GateClass *)p, 1);
                        gate = (__typeof__(gate))p;
                        w->trigger = GateClass_Set(gate, 5, &s_gatePos, &s_gateDir, &s_gateSize,
                                                   &s_gateWidth, &s_gateHeight);
                        ((GateClass *)w->trigger)->field_78 = 0.0f;
                        ((GateClass *)w->trigger)->range = -1.0f;
                        if (self->base.base.iface.track != NULL &&
                            !Track_PlaceGate(self->base.base.iface.track, (GateClass *)w->trigger))
                            return 0;
                        w->model = s_heldModel;
                        w->coll = s_heldColl;
                        w->prev = self->lastAdded;
                        if (!(self->waypointCount <= 0))
                            self->lastAdded = w;
                        w->next = *self->tail;
                        if (w->next != NULL)
                            w->next->prev = w;
                        s_selected = w;
                        *self->tail = w;
                        if (!(self->waypointCount <= 0))
                            self->tail = &w->next;
                        self->waypointCount++;
                    } else {
                        s_held = NULL;
                    }
                    RenderableObject_ExchangeVec190(s_heldModel, 1.0f, 2.0f, 1.0f);
                    EnduroRaceEvent_UpdateArrows(self);
                    EnduroRaceEvent_SetFinish(self);
                    self->editState = 0;
                    s_heldModel = NULL;
                    s_heldColl = NULL;
                }
            }
        } else if (ED_HELD(EDIT_CANCEL)) {
            if (self->editState == 2) {
                if (s_held == NULL || *s_held == NULL) {
                    /* a new gate dropped back into the pool */
                    CollisionObject_Remove(s_heldColl);
                    SoultreeObject_RemoveFromSpace(&s_heldModel->node);
                    {
                        s32 i;

                        /* Enduro_FreeModel written out: the middle constant a
                           variable of its own */
                        if (s_heldModel != self->finishGate) {
                            for (i = 0; i < 49; i++) {
                                if (self->gateModels[i] == s_heldModel) {
                                    ContainerList_Int_Add(&self->freeGates, i);
                                    break;
                                }
                            }
                        } else {
                            float green = 1.0f;

                            RenderableObject_ExchangeVec190(s_heldModel, 1.0f, green, 1.0f);
                        }
                    }
                    s_heldModel = NULL;
                    s_heldColl = NULL;
                    EnduroRaceEvent_UpdateArrows(self);
                    EnduroRaceEvent_SetFinish(self);
                } else {
                    /* a moved gate put back */
                    VU0_MATCOPY(s_heldModel->node.local, s_savedMatrix);
                    SoultreeObject_Invalidate(&s_heldModel->node);
                    SoultreeObject_UpdateSearch(&s_heldModel->node);
                    VIRTUAL_CALL(s_heldColl, shapeVptr, SHAPE_SLOT_UPDATE, void (*)(CollisionObject *))(
                        s_heldColl);
                    TRIGGER_POS((*s_held)->trigger) = s_savedPos;
                    TRIGGER_DIR((*s_held)->trigger) = s_savedDir;
                    ((GateClass *)(*s_held)->trigger)->size = s_savedSize;
                    RenderableObject_ExchangeVec190(s_heldModel, 1.0f, 2.0f, 1.0f);
                    s_heldModel = NULL;
                    s_heldColl = NULL;
                    s_held = NULL;
                    if (s_selected != NULL) {
                        s_selected = s_selected->next;
                        if (s_selected == NULL)
                            s_selected = self->waypoints;
                    }
                }
                self->editState = 0;
            }
        } else if (ED_HELD(EDIT_NEXT)) {
            /* the cursor to the next gate (the first after the last); held,
               again each half second after a second */
            if (self->editState != 2) {
                if (s_latch == 0 || !(s_holdTime <= 1.0f)) {
                    s_latch = 1;
                    if (!(s_holdTime <= 1.0f))
                        s_holdTime = s_holdTime - 0.5f;
                    if (s_selected == NULL) {
                        s_selected = self->waypoints;
                    } else if (s_hover != NULL) {
                        s_selected = s_selected->next;
                        if (s_selected == NULL)
                            s_selected = self->waypoints;
                    }
                    if (s_selected != NULL) {
                        Enduro_JumpTo(self, s_selected, &ground, &v);
                        goto nextDone;
                        /* never reached: the original's frame keeps the
                           slots of a second copy of the jump here */
                        Enduro_JumpTo(self, s_selected, &ground, &v);
                    }
                nextDone:;
                } else {
                    s_holdTime = s_holdTime + dt;
                }
            }
        } else if (ED_HELD(EDIT_PREV)) {
            /* to the previous (the last before the first) */
            if (self->editState != 2) {
                if (s_latch == 0 || !(s_holdTime <= 1.0f)) {
                    s_latch = 1;
                    if (!(s_holdTime <= 1.0f))
                        s_holdTime = s_holdTime - 0.5f;
                    if (s_selected == NULL) {
                        for (s_selected = self->waypoints;
                             s_selected != NULL && s_selected->next != NULL;
                             s_selected = s_selected->next)
                            ;
                    } else if (s_hover != NULL) {
                        s_selected = s_selected->prev;
                        if (s_selected == NULL) {
                            for (s_selected = self->waypoints;
                                 s_selected != NULL && s_selected->next != NULL;
                                 s_selected = s_selected->next)
                                ;
                        }
                    }
                    if (s_selected != NULL) {
                        Enduro_JumpTo(self, s_selected, &ground, &v);
                        goto prevDone;
                        /* never reached: the original's frame keeps the
                           slots of a second copy of the jump here */
                        Enduro_JumpTo(self, s_selected, &ground, &v);
                    }
                prevDone:;
                } else {
                    s_holdTime = s_holdTime + dt;
                }
            }
        } else {
            s_latch = 0;
            s_holdTime = 0.0f;
        }
    } else {
        if (self->editState == 5) {
            /* the test drive: the player's record steered to its next gate
               (eased onto the one after within 50), a lap told */
            rec = s_quad->base.base.driver;
            REC_PREV_POS(rec) = REC_POS(rec);
            REC_POS(rec).x = s_quadModel->world[3].x;
            REC_POS(rec).y = s_quadModel->world[3].y;
            REC_POS(rec).z = s_quadModel->world[3].z;
            gate = (GateClass *)REC_NEXT_GATE(rec);
            if (gate != NULL) {
                REC_PREV_DIST(rec) = Enduro_Length(*(V4 *)&gate->pos - *(V4 *)&REC_PREV_POS(rec));
                gate = (GateClass *)REC_NEXT_GATE(rec);
                REC_GATE_DIST(rec) = Enduro_Length(*(V4 *)&gate->pos - *(V4 *)&REC_POS(rec));
                if (!(REC_PREV_DIST(rec) <= 50.0f)) {
                    gate = (GateClass *)REC_NEXT_GATE(rec);
                    *(V4 *)&REC_HEADING(rec) = *(V4 *)&gate->pos - *(V4 *)&REC_POS(rec);
                } else {
                    {
                        GateClass *next = (GateClass *)REC_NEXT_GATE(rec);
                        if (GATE_NEXT(next) != NULL) {
                            *(V4 *)&v = *(V4 *)&GATE_NEXT(next)->pos - *(V4 *)&((GateClass *)REC_NEXT_GATE(rec))->pos;
                            t = 0.02f * (50.0f - REC_PREV_DIST(rec));
                            *(V4 *)&REC_HEADING(rec) = (*(V4 *)&((GateClass *)REC_NEXT_GATE(rec))->pos + *(V4 *)&v * t) - *(V4 *)&REC_POS(rec);
                        } else {
                            *(V4 *)&v = *(V4 *)&RS_GATES(self->base.base.iface.status)->pos - *(V4 *)&((GateClass *)REC_NEXT_GATE(rec))->pos;
                            t = 0.02f * (50.0f - REC_PREV_DIST(rec));
                            *(V4 *)&REC_HEADING(rec) = (*(V4 *)&((GateClass *)REC_NEXT_GATE(rec))->pos + *(V4 *)&v * t) - *(V4 *)&REC_POS(rec);
                        }
                    }
                }
                VU0_NORMALIZE(&REC_HEADING(rec), &REC_HEADING(rec));
                {
                    void *link = REC_LINK(rec);
                    if (link != NULL)
                        REC_LINK_CALL(link, 0x20, void (*)(void *, Vec4 *, Vec4 *))(link, &REC_POS(rec),
                                                                                &REC_HEADING(rec));
                    if (GateClass_Crossed((GateClass *)REC_NEXT_GATE(rec), &REC_POS(rec),
                                          &REC_PREV_POS(rec)) == 1) {
                        REC_NEXT_GATE(rec) = GATE_NEXT((GateClass *)REC_NEXT_GATE(rec));
                        if (REC_NEXT_GATE(rec) == NULL) {
                            REC_NEXT_GATE(rec) = RS_GATES(self->base.base.iface.status);
                            QuadzillaInfoText_Show(OVERLAYS_FIELD(self->base.base.overlays, infoText), 1.0f, "Lap Completed", 0, 1, -1.0f, -1);
                        }
                    }
                }
            }
            if (ED_HELD(EDIT_TEST)) {
                if (s_latch == 0) {
                    /* back to the editor */
                    self->editState = 0;
                    s_latch = 1;
                    RO_CALL(self->cursor, ST_SLOT_ACTIVATE, void (*)(void *))(self->cursor);
                    if (s_quad->markers != NULL)
                        RO_CALL(s_quad->markers, ST_SLOT_DEACTIVATE, void (*)(void *))(s_quad->markers);
                    GO_CALL(self->base.base.cameras[0], GO_SLOT_DEACTIVATE, void (*)(PSXCamera *))(
                        self->base.base.cameras[0]);
                    GO_CALL(self->editCamera, GO_SLOT_ACTIVATE, void (*)(PSXCamera *))(
                        self->editCamera);
                    GAME_CALL(GAME_SLOT_SET_CAMERAS, void (*)(QuadzillaGame *, Camera *, Camera *,
                                                              Camera *, Camera *))(
                        GAME(), (Camera *)self->editCamera, NULL, NULL, NULL);
                    if (self->hudSwap != 0) {
                        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 14);
                        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 13);
                    } else {
                        QuadzillaOverlayManager_SetMode((QuadzillaOverlayManager *)self->base.base.overlays, 14);
                        QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 13);
                    }
                    QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 1);
                    QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 9);
                    QuadzillaOverlayManager_ClearMode((QuadzillaOverlayManager *)self->base.base.overlays, 7);
                    EnduroRaceEvent_EnterEditor(self);
                }
            } else {
                if (ED_HELD(EDIT_MENU)) {
                    if (s_latch == 0) {
                        EnduroRaceEvent_UpdateArrows(self);
                        EnduroRaceEvent_SetFinish(self);
                        RS_GATE_TAIL(self->base.base.iface.status) = &RS_GATES(self->base.base.iface.status);
                        for (w = self->waypoints; w != NULL && w->next != NULL; w = w->next) {
                            *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
                            RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
                        }
                        if (w != NULL) {
                            *RS_GATE_TAIL(self->base.base.iface.status) = (GateClass *)w->trigger;
                            RS_GATE_TAIL(self->base.base.iface.status) = &GATE_NEXT((GateClass *)w->trigger);
                        }
                        GO_CALL(self, EVENT_SLOT_MENU, void (*)(EnduroRaceEvent *, s32, s32,
                                                                GameObject *, s32))(
                            self, 1, 0, OVERLAYS_FIELD(self->base.base.overlays, pauseMenu), 0);
                        s_latch = 1;
                    }
                } else {
                    s_latch = 0;
                }
            }
        }
    }
end:
    return Enduro_EditorEnd(self, dt);
}

/* 0x0022e850 (184 B) vtable slot 102: the menus' save item updated; the
   cursor hidden while a menu is up (but in the editor's last state) */
int EnduroRaceEvent_ShowMenu(EnduroRaceEvent *self, s32 show, s32 player, GameObject *menu,
                             s32 arg)
{
    EnduroRaceEvent_UpdateSaveItem(self);
    if (self->cursor != NULL && self->editState != 5) {
        if (!(show == 0))
        RO_CALL(self->cursor, ST_SLOT_DEACTIVATE, void (*)(void *))(self->cursor);
    else
        RO_CALL(self->cursor, ST_SLOT_ACTIVATE, void (*)(void *))(self->cursor);
    }
    return QuadzillaEvent_ShowMenu(&self->base.base, show, player, menu, arg);
}

/* 0x0022e910 (108 B) vtable slot 72: the race event's; once gone, the
   music stopped and the UI's sounds released */
void EnduroRaceEvent_Exit(EnduroRaceEvent *self, s32 how)
{
    PSXSoundInterface *audio;

    QuadzillaRaceEvent_Exit(&self->base, how);
    if (self->base.base.field_144 != 0 && self->music != NULL) {
        GO_CALL(self->music, SOUND_SLOT_STOP, void (*)(void *, s32))(self->music, 0);
        audio = GAME()->base.base.sound->audio;
        VIRTUAL_CALL_AT(0x2c, IFACE_SLOT_RELEASE_UI, void (*)(PSXSoundInterface *))(
            audio);
    }
}

/* 0x0022e980 (320 B) editing, the in-game menu's save item greyed out
   below two waypoints (else in its color) */
void EnduroRaceEvent_UpdateSaveItem(EnduroRaceEvent *self)
{
    s32 i;
    GameObject *menus;
    GameObject *item;

    if (GAME()->settings->editing != 0) {
        for (i = 0; i < MENUS_COUNT(OVERLAYS_FIELD(self->base.base.overlays, pauseMenu)); i++) {
            if (MENU_ITEM_ID(MENUS_ITEMS(OVERLAYS_FIELD(self->base.base.overlays, pauseMenu))[i]) != MENU_ITEM_SAVE)
                continue;
            if (self->waypointCount < 2) {
                item = MENUS_ITEMS(OVERLAYS_FIELD(self->base.base.overlays, pauseMenu))[i];
                BIT_OF(MENU_ITEM_FLAGS(item), 0, 0) = 0;
                item = MENU_ITEM_TEXT(MENUS_ITEMS(OVERLAYS_FIELD(self->base.base.overlays, pauseMenu))[i]);
                GO_CALL(item, UIWIDGET_SLOT_SET_COLOR, void (*)(GameObject *, s16))(item, 0x78);
            } else {
                item = MENUS_ITEMS(OVERLAYS_FIELD(self->base.base.overlays, pauseMenu))[i];
                BIT_OF(MENU_ITEM_FLAGS(item), 0, 0) = 1;
                menus = OVERLAYS_FIELD(self->base.base.overlays, pauseMenu);
                item = MENU_ITEM_TEXT(MENUS_ITEMS(menus)[i]);
                GO_CALL(item, UIWIDGET_SLOT_SET_COLOR, void (*)(GameObject *, s16))(
                    item, MENUS_ON_COLOR(menus));
            }
            Menu_ListSelectables((Menu *)OVERLAYS_FIELD(self->base.base.overlays, pauseMenu));
            break;
        }
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0042d800 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042d818 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042d830 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042d840 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0042d860 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0042d880 */
static const void *QuadzillaRaceEvent_typeinfo_bases[] = {   /* 0x0042d8b0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *QuadzillaRaceEvent_typeinfo[2] = { "QuadzillaRaceEvent", QuadzillaRaceEvent_typeinfo_bases };  /* 0x0042d8d8 */
static const void *EnduroRaceEvent_typeinfo_bases[] = {      /* 0x0042d8e0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, (void *)QuadzillaRaceEvent_typeinfo, 0, 0, 0,
};
static const void *EnduroRaceEvent_typeinfo[2] = { "EnduroRaceEvent", EnduroRaceEvent_typeinfo_bases };     /* 0x0042d910 */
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
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnCountdownThunk(struct RaceStatusEventInterface *, float, float, float);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceOverThunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnRaceStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int QuadzillaRaceEvent_OnAirTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaRaceEvent_OnFinishThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaRaceEvent_OnLapThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaRaceEvent_OnStuntsEndThunk(struct RaceStatusEventInterface *, float, void *, int);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *EnduroRaceEvent_vtable[] = {            /* 0x00457ff0 */
    (void *)EnduroRaceEvent_typeinfo, 0, (void *)EnduroRaceEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaRaceEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaRaceEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)EnduroRaceEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)EnduroRaceEvent_Tick, (void *)GameObject_Slot13,
    (void *)EnduroRaceEvent_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)EnduroRaceEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *EnduroRaceEvent_vtable_30[] = {         /* 0x00458064 */
    (void *)EnduroRaceEvent_typeinfo, (void *)-48, (void *)QuadzillaRaceEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaRaceEvent_OnFinishThunk, (void *)QuadzillaEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)QuadzillaRaceEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)QuadzillaEvent_OnRaceStartThunk, (void *)QuadzillaRaceEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)QuadzillaEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers,
    (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)EnduroRaceEvent_Begin, (void *)QuadzillaEvent_Start,
    (void *)EnduroRaceEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)EnduroRaceEvent_Exit, (void *)QuadzillaEvent_ArenaCenter,
    (void *)QuadzillaRaceEvent_CloseMenus, (void *)QuadzillaRaceEvent_ShowPopup,
    (void *)QuadzillaRaceEvent_Quit, (void *)QuadzillaEvent_Finish, (void *)QuadzillaRaceEvent_End,
    (void *)QuadzillaEvent_Slot79, (void *)QuadzillaRaceEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)QuadzillaEvent_Scored, (void *)QuadzillaRaceEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)QuadzillaRaceEvent_OnFinish, (void *)QuadzillaEvent_OnRaceOver,
    (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8,
    (void *)QuadzillaEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10,
    (void *)QuadzillaEvent_Iface11, (void *)QuadzillaRaceEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)QuadzillaEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)EnduroRaceEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)QuadzillaEvent_OnCountdown,
    (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaRaceEvent_OnAirTime,
};
