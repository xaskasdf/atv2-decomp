/* QuadzillaUIManagers.cpp - curated reconstruction of TU
 * "QuadzillaUIManagers.cpp" (0x2d18e0-0x2d592f, its name at 0x439660):
 * the front end's page managers (curated/quadzilla_ui_managers.h) -
 * QuadzillaUIManager, a UIManager that sets the UI scene up from
 * "<dir>ui.dat" (its fog, its lights with their lens flares, its camera)
 * and runs the pages' transitions with the loading screen; the
 * QuadzillaUISoloManager, whose pages (QuadzillaUIPages.cpp) are made one
 * at a time from their folders (their resource pack, widgets and file),
 * and the QuadzillaUIPreGameManager with the memory card page shown before
 * the front end.
 * QuadzillaEventTreasure.cpp ends before it; QuadzillaRider.cpp follows
 * (its polygon clipper at 0x2d5930 first).
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/quadzilla_ui_managers.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadzilla_ui_pages.h"   /* the pages' ctors and Loads */
#include "curated/ui_load_manager.h"      /* QuadzillaUILoadManager_SetState */
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_scene.h"      /* QuadzillaScene_MakeRenderList */
#include "curated/psx_camera.h"           /* PSXCamera_*, Camera_* */
#include "curated/fog.h"                  /* Fog_* */
#include "curated/light.h"                /* LightEmitter_*, LightManager_*, g_lightManager */
#include "curated/texture_cache.h"        /* g_textureCache */
#include "curated/data_access.h"          /* DataAccess */
#include "curated/psx_render.h"           /* Mem_*, snprintf, strcpy, g_renderer */
#include "curated/vec4_make.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a91f0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a9200 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a9210 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a9220 (not used) */

extern float sqrtf(float x);                                                    /* sqrt.s */
extern "C" double atof(const char *s);                                              /* 0x00369558 */
extern "C" int   atoi(const char *s);                                               /* 0x00369570 */
extern char *strtok(char *s, const char *delims);                               /* 0x00371398 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  PSXTextureMapManager_CreatePool(PSXTextureMapManager *self, s32 vramBytes); /* 0x00177060 */
extern void  PSXTextureMapManager_DestroyPool(PSXTextureMapManager *self);      /* 0x001770e0 */
extern int   DataAccess_Clear(DataAccess *self);                                /* 0x00181ee0 */
extern void  Network_Update(s32 arg);                                          /* 0x00309070 */
extern char  g_uiDir[];                         /* 0x00407680 "ui\frontend\" */

static const char kFile[] = "QuadzillaUIManagers.cpp";

#define QUIM_VTABLE             (QuadzillaUIManager_vtable)
#define QUISOLO_VTABLE          (QuadzillaUISoloManager_vtable)
#define QUIPREGAME_VTABLE       (QuadzillaUIPreGameManager_vtable)
#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define GO(o)                   ((GameObject *)(o))
#define RT_CALL(slot, T)        VIRTUAL_CALL(g_renderer, vtbl50, (slot), T)
#define GAME_VCALL(slot, T)     VIRTUAL_CALL(GAME(), base.base.vptr, (slot), T)
#define TEXMGR_SLOT_88          0x88    /* the cache's slot run after a debug (GAMEF_20) set-up */
#define TEXMGR_CALL(slot)       VIRTUAL_CALL_AT(8, (slot), void (*)(PSXTextureMapManager *))(g_textureCache)
#define GLOBAL_WIDGETS(m)       ((m)->base.global)
#define UI_SPACE(m)             (((QuadzillaUIGlobalManager *)(m)->base.global)->space)
#define FIRST_PACK_B            0x1f    /* the pages from it are packed in "pageB" */
#define PAGE_CREDITS            0x12    /* its models loaded once the page is made */

/* the light kinds of "Type" (0x00408740) */
static const UINameValue s_lightTypes[] = {
    { "Undefined", LIGHT_TYPE_0 },
    { "ObjectPoint", LIGHT_TYPE_POINT },
    { "Directional", LIGHT_TYPE_DIRECTIONAL },
    { "Ambient", LIGHT_TYPE_AMBIENT },
    { "", 0 },
};

/* the defaults of an unread vector (0, 0, 0, 1) */
static const float s_point[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

/* k v (x, y, z), w 1, as a temporary */
struct UIM_Scaled : Vec4 {
    UIM_Scaled(const Vec4 &v, float k) { VEC4_SET(this, k * v.x, k * v.y, k * v.z, 1.0f); }
};

/* v pushed out to 80000 from the origin (at infinity; inlined) */
static inline float UILight_InfinityScale(const Vec4 *v)
{
    float len;
    float d = v->x * v->x + v->y * v->y + v->z * v->z;

    if (0.0f == d)
        len = 0.0f;
    else
        len = 1.0f / RSQRTF(1.0f, d);
    return 80000.0f / len;
}
#define UILight_ToInfinity(v)   (*(v) = UIM_Scaled(*(v), UILight_InfinityScale(v)))

/* x of a temporary vector, for a default argument; v / |v| of a temporary into out (VU0) */
static inline const float *UIM_Ptr(const Vec4 &v)
{
    return &v.x;
}
static inline void UIM_Normalize(Vec4 *out, const Vec4 &v)
{
    VU0_NORMALIZE(out, &v);
}

/* src's characters into a buffer of size bytes (at most size - 1) and a NUL (inlined) */
#define Str_CopySize(dst, src, size) \
    { \
        s32 n = (size); \
        s32 len = strlen((src)); \
 \
        if (n - 1 < len) \
            len = n - 1; \
        n = len; \
        strncpy((dst), (src), n); \
        (dst)[n] = '\0'; \
    }

/* the page names' "PageFile" without its extension (inlined in both
   managers' ReadPageNames) */
static inline char *FindExtension(char *name)
{
    return strrchr(name, '.');
}

static inline void StripExtension(char *name)
{
    char *p = FindExtension(name);

    if (p != NULL)
        memset(p, 0, strlen(p));
}

/* 0x002d18e0 (112 B) name's value in table (ending with ""), any case. 0
   for none */
int QuadzillaUIManager_LookupName(s32 *out, const char *name, const UINameValue *table)
{
    for (; *table->name != '\0'; table++) {
        if (stricmp(name, table->name) == 0) {
            *out = table->value;
            return 1;
        }
    }
    return 0;
}

/* 0x002d1950 (104 B) */
QuadzillaUIManager *QuadzillaUIManager_ctor(QuadzillaUIManager *self, int active)
{
    UIManager_ctor(&self->base, active);
    self->base.base.vptr = QUIM_VTABLE;
    self->root = NULL;
    self->scene = NULL;
    self->name[0] = '\0';
    self->camera = NULL;
    self->loadManager = NULL;
    self->field_2ac = NULL;
    self->field_2b0 = 0;
    self->field_2b4 = 0;
    self->field_2b8 = 0;
    self->field_2c0 = 0;
    self->field_2c4 = 0;
    self->pb = NULL;
    self->fog = NULL;
    return self;
}

/* 0x002d19c0 (196 B) the lights cleared off the manager and freed */
QuadzillaUIManager *QuadzillaUIManager_dtor(QuadzillaUIManager *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QUIM_VTABLE;
        if (self->field_2ac != NULL) {
            GO_CALL(self->field_2ac, GO_SLOT_RELEASE, int (*)(GameObject *))(self->field_2ac);
            self->field_2ac = NULL;
        }
        LightManager_Clear(g_lightManager);
        if (self->lights != NULL && self->lights != NULL)
            Mem_FreeUntagged((u8 *)self->lights - 0x10);    /* delete[] */
        if (self->pb != NULL) {
            ParameterBlock_dtor(self->pb, 1);
            self->pb = NULL;
        }
        UIManager_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002d1a90 (8 B) vtable slot 31 */
void QuadzillaUIManager_OnState(QuadzillaUIManager *self, s32 state, s32 a2, s32 a3, s32 a4)
{
}

/* 0x002d1aa0 (308 B) vtable slot 32: "UIBase"'s "TotalPages" pages, each
   "Page <n>"'s "PageFile" under the UI's folder, made off */
int QuadzillaUIManager_LoadPages(QuadzillaUIManager *self)
{
    char path[0x100];
    char file[0x100];
    char section[0x100];
    s32 i;

    ParameterBlock_SelectSection(self->pb, "UIBase");
    ParameterBlock_GetInt(self->pb, "TotalPages", 0, &self->base.pageCount);
    self->base.pages = (GameObject **)Mem_AllocTemp(self->base.pageCount << 2, kFile, 332);
    for (i = 0; i < self->base.pageCount; i++) {
        snprintf(section, 0x100, "Page %d", i + 1);
        ParameterBlock_SelectSection(self->pb, section);
        ParameterBlock_GetText(self->pb, "PageFile", file, 0x100);
        snprintf(path, 0x100, "%s%s", g_uiDir, file);
        self->base.pages[i] = GO_CALL(self, UIM_SLOT_CREATE_PAGE,
                                      GameObject *(*)(QuadzillaUIManager *, s32, const char *))(
            self, i + 1, path);
        GO_CALL(self->base.pages[i], GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
            self->base.pages[i]);
    }
    return 1;
}

/* 0x002d1be0 (380 B) the UI's camera (640 x 448, 4:3 or the settings'
   16:9 screen), at the origin looking down z with a 35 degree view, in
   the 3D widgets' space; the game's only camera */
int QuadzillaUIManager_CreateCamera(QuadzillaUIManager *self)
{
    Vec4 pos;
    Vec4 dir;
    Vec4 up;
    float fov;
    float roll;
    void *p;

    VEC4_SET(&pos, 0.0f, 0.0f, 0.0f, 1.0f);
    VEC4_SET(&dir, 0.0f, 0.0f, 1.0f, 1.0f);
    VEC4_SET(&up, 0.0f, 1.0f, 0.0f, 1.0f);
    fov = 35.0f;
    roll = 0.0f;
    p = Mem_New(0x350, kFile, 366);
    if (p != NULL)
        p = (__typeof__(p))PSXCamera_ctor((PSXCamera *)p, 1);
    self->camera = (__typeof__(self->camera))p;
    PSXCamera_Init(self->camera, 640, 448, 1.3333334f);
    Camera_SetView(&self->camera->base, &pos, &dir, &up, &roll, &fov);
    Camera_Place(&self->camera->base, UI_SPACE(self), 2);
    if (GAME()->settings->widescreen != 0) {
        Camera_SetScreen(&self->camera->base, 1.7777778f, 640, 448);
    } else {
        Camera_SetScreen(&self->camera->base, 1.3333334f, 640, 448);
    }
    Camera_SetViewportClamped(&self->camera->base, 0, 0, self->camera->base.width, self->camera->base.height);
    GameObject_AddChild(GO(self), GO(self->camera), 0xffffffff);
    GAME_VCALL(GAME_SLOT_SET_CAMERAS, void (*)(Game *, Camera *, Camera *, Camera *, Camera *))(
        &GAME()->base.base, &self->camera->base, NULL, NULL, NULL);
    return 1;
}

/* 0x002d1d60 (424 B) "Lights"' "NumberOfLights" (2) read; the ones that
   emit made (with their lens flares), on the light manager, children. 0
   on a bad light */
int QuadzillaUIManager_LoadLights(QuadzillaUIManager *self)
{
    LightEmitter *l;
    UILight *info;
    void *p;
    s32 count;
    s32 i;
    __typeof__(self->lights->flareTexture + 0) tex;

    ParameterBlock_SelectSection(self->pb, "Lights");
    ParameterBlock_GetInt(self->pb, "NumberOfLights", 2, &count);
    {
        s32 n = count;

        p = Mem_Alloc(n * 0x90 + 0x10, kFile, 424);
        self->lights = (UILight *)__construct_new_array(p, (void *)UILight_ctor, NULL, 0x90, n);
    }
    for (i = 0; i < count; i++) {
        if (!QuadzillaUIManager_ReadLight(self, i))
            return 0;
        if (!BIT_OF(self->lights[i].flags, 0, 1))
            continue;
        tex = BIT_OF(self->lights[i].flags, 0, 2) ? self->lights[i].flareTexture : NULL;
        p = Mem_New(0xe0, kFile, 440);
        if (p != NULL)
            p = (__typeof__(p))LightEmitter_ctor((LightEmitter *)p, 1);
        l = (__typeof__(l))p;
        info = &self->lights[i];
        l = LightEmitter_Setup(l, info->type, info->color, &info->pos, &info->dir, NULL,
                               info->flags & UILIGHT_DEBUG_SPHERE, 0,
                               tex, i,
                               info->range);
        if (l == NULL)
            return 0;
        LightManager_Add(g_lightManager, l, 0);
        GameObject_AddChild(GO(self), GO(l), 0);
    }
    return 1;
}

/* 0x002d1f10 (20 B) the array's element ctor: at the origin, no direction */
UILight *UILight_ctor(UILight *self)
{
    VU0_SET_DEFAULT(&self->pos);
    VU0_SET_DEFAULT(&self->dir);   /* (vf0: constructed, not copied) */
    return self;
}

/* 0x002d1f30 (1808 B) "Light<i+1>": its type, colour, place (at infinity
   80000 out), direction (looked along or toward a target), range and
   flags, then its lens flare's colour, brightness, layers and texture.
   Without the section: the first an ambient grey (90), the others a white
   (200) sun far up the -x -y +z way. 0 on a bad type or colour */
int QuadzillaUIManager_ReadLight(QuadzillaUIManager *self, s32 i)
{
    char section[0x10];
    char text[0x210];
    Vec4 look;
    s32 atInfinity;
    s32 debugSphere;
    s32 emits;
    s32 lensFlare;
    s32 found;

    snprintf(section, 0x10, "Light%d", i + 1);
    found = ParameterBlock_SelectSection(self->pb, section);
    if (!found) {
        UILight *info = &self->lights[i];

        if (i == 0) {
            info->type = LIGHT_TYPE_AMBIENT;
            info->color[0] = 90.0f;
            info->color[1] = 90.0f;
            info->color[2] = 90.0f;
            info->color[3] = 0.0f;
            info->dir = Vec4Make(0.0f, 0.0f, 0.0f, 1.0f);
            info->range = 0.0f;
            BIT_OF(info->flags, 0, 0) = 0;
            BIT_OF(info->flags, 0, 1) = 1;
            BIT_OF(info->flags, 0, 2) = 0;
        } else {
            info->type = LIGHT_TYPE_DIRECTIONAL;
            info->color[0] = 200.0f;
            info->color[1] = 200.0f;
            info->color[2] = 200.0f;
            info->color[3] = 0.0f;
            info->pos = Vec4Make(-2000.0f, -4000.0f, 1252.0f, 1.0f);
            UILight_ToInfinity(&info->pos);
            info->dir = Vec4Make(1.0f, 0.0f, 0.0f, 1.0f);
            info->range = 0.0f;
            BIT_OF(info->flags, 0, 0) = 0;
            BIT_OF(info->flags, 0, 1) = 1;
            BIT_OF(info->flags, 0, 2) = 0;
        }
    } else if (found) {
        UILight *info = &self->lights[i];

        ParameterBlock_GetString(self->pb, "Type", "BLANK", text, 0x100);
        if (!QuadzillaUIManager_LookupName(&info->type, text, s_lightTypes))
            return 0;
        if (!QuadzillaUIManager_ReadVector(self, info->color, section, "ColorRGB", ""))
            return 0;
        ParameterBlock_GetVector(self->pb, "Position", UIM_Ptr(Vec4Make(0.0f, 0.0f, 0.0f, 1.0f)), &info->pos.x);
        ParameterBlock_GetInt(self->pb, "PlaceLightAtInfinity", 0, &atInfinity);
        if (atInfinity != 0)
            UILight_ToInfinity(&info->pos);
        VU0_SET_DEFAULT(&look);
        if (ParameterBlock_GetVector(self->pb, "LookVector", UIM_Ptr(Vec4Make(0.0f, 0.0f, 0.0f, 1.0f)), &look.x))
            info->dir = look;
        else if (ParameterBlock_GetVector(self->pb, "TargetPosition", UIM_Ptr(Vec4Make(0.0f, 0.0f, 0.0f, 1.0f)),
                                          &look.x))
            UIM_Normalize(&info->dir, Vec4Diff(look, info->pos));
        else
            info->dir = Vec4Make(0.0f, 0.0f, 0.0f, 1.0f);
        ParameterBlock_GetFloat(self->pb, "Range", 0.0f, &info->range);
        ParameterBlock_GetInt(self->pb, "ShowDebugSphere", 0, &debugSphere);
        BIT_OF(info->flags, 0, 0) = debugSphere;
        ParameterBlock_GetInt(self->pb, "EmitsLight", 1, &emits);
        BIT_OF(info->flags, 0, 1) = emits;
        ParameterBlock_GetInt(self->pb, "HasLensFlare", 0, &lensFlare);
        BIT_OF(info->flags, 0, 2) = lensFlare;
        if (BIT_OF(info->flags, 0, 2)) {
            QuadzillaUIManager_ReadColor(self, &info->flareColor, section, "LensFlareColorRGB", "");
            ParameterBlock_GetFloat(self->pb, "LensFlareBrightness", 1.0f, &info->flareBrightness);
            if (QuadzillaUIManager_ReadBools(self, info->flareLayers, 5, section,
                                             "LensFlareLayersVisible", "T,F,F,F,F", 0, NULL))
                /* a debug line, not shown */
                snprintf(text, 0x204, "[%s].LensFlareLayersVisible=%s,%s,%s,%s,%s", section,
                         info->flareLayers[0] ? "T" : "F", info->flareLayers[1] ? "T" : "F",
                         info->flareLayers[2] ? "T" : "F", info->flareLayers[3] ? "T" : "F",
                         info->flareLayers[4] ? "T" : "F");
            if (!ParameterBlock_GetString(self->pb, "LensFlareTextureMapName", "", info->flareTexture,
                                          0x3f))
                Str_CopySize(info->flareTexture, "overlay\\lensflare.tga", 0x40);
        }
    } else
        return 0;
    return 1;
}

/* 0x002d2640 (464 B) the scene's fog from the file's fog info: its colour,
   visibility and haziness, "MaxFarClip" (768) and "MinFarClip" (64); a
   child. 0 when it can't be set (the fog released) */
int QuadzillaUIManager_LoadFog(QuadzillaUIManager *self)
{
    u32 color;
    FogInfo *info;
    float maxFar;
    float minFar;
    float farClip;
    float nearClip;
    void *p;

    p = Mem_New(0x1c, kFile, 590);
    info = (FogInfo *)p;
    if (info)
        info = FogInfo_ctor(info);
    if (info == NULL)
        return 1;
    VIRTUAL_CALL(info, vptr, 0x08, int (*)(FogInfo *, ParameterBlock *))(info, self->pb);
    ParameterBlock_ReadFloat(self->pb, "MaxFarClip", &maxFar);
    ParameterBlock_ReadFloat(self->pb, "MinFarClip", &minFar);
    color = (s32)info->color[3] << 24 | (s32)info->color[0] << 16 | (s32)info->color[1] << 8 |
            (s32)info->color[2];
    p = Mem_New(0x68, kFile, 603);
    if (p != NULL)
        p = (__typeof__(p))Fog_ctor((Fog *)p, 1);
    self->fog = (__typeof__(self->fog))p;
    farClip = maxFar;
    nearClip = minFar;
    if (farClip == -1.0f)
        farClip = 768.0f;
    if (nearClip == -1.0f)
        nearClip = 64.0f;
    if (Fog_Init(self->fog, color, info->visibility, info->haziness, farClip, nearClip,
                 0.0f) == NULL) {
        Scene_Unhandled();
        GO_CALL(self->fog, GO_SLOT_RELEASE, int (*)(GameObject *))(GO(self->fog));
        self->fog = NULL;
        return 0;                       /* the info leaks (as the original) */
    }
    if (self->fog != NULL)
        GameObject_AddChild(GO(self), GO(self->fog), 0xffffffff);
    Mem_Delete(info);
    return 1;
}

/* 0x002d2810 (176 B) the scene's render list (with the camera), the
   loose widgets under the root, the root: children */
int QuadzillaUIManager_Attach(QuadzillaUIManager *self)
{
    GameObject *w;
    s32 i;

    if (self->scene != NULL)
        GameObject_AddChild(GO(self),
                            GO(QuadzillaScene_MakeRenderList(self->scene,
                                                              (GameObject **)&self->camera, 1)),
                            0xffffffff);
    for (i = 0; i < self->base.widgetCount; i++) {
        w = (GameObject *)*DynamicArray_Ptr_At(&self->base.widgets, i);
        if (w->parent == NULL)
            GameObject_AddChild(self->root, (GameObject *)*DynamicArray_Ptr_At(&self->base.widgets,
                                                                                i),
                                0xffffffff);
    }
    GameObject_AddChild(GO(self), self->root, 0xffffffff);
    return 1;
}

/* 0x002d28c0 (868 B) vtable slot 12: the base's transitions, the exits
   through the loading screen (backward: the title, 9; forward: the
   event's loading, 10); then the object's */
int QuadzillaUIManager_Tick(QuadzillaUIManager *self, float dt)
{
    UIManager *m = &self->base;
    GameObject *handler;

    if (m->firstTick == 0) {
        switch (m->state) {
        case 1:
            GO_CALL(self, UIM_SLOT_SWITCH_PAGE, int (*)(UIManager *, s32))(m, m->nextPage);
            GO_CALL(m->page, UIPAGE_SLOT_START, void (*)(GameObject *))(m->page);
            GO_CALL(self, UIM_SLOT_ON_STATE, void (*)(UIManager *, s32, s32, s32, s32))(
                m, m->state, 0, 0, 0);
            m->state = 4;
            m->transition = 1;
            GO_CALL(m->page, UIPAGE_SLOT_TRANSITION, void (*)(GameObject *, s32))(m->page,
                                                                               m->transition);
            handler = UIPAGE_HANDLER(m->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 2:
            GO_CALL(self, UIM_SLOT_ON_STATE, void (*)(UIManager *, s32, s32, s32, s32))(
                m, m->state, 0, 0, 0);
            m->state = 4;
            m->transition = 1;
            GO_CALL(m->page, UIPAGE_SLOT_TRANSITION, void (*)(GameObject *, s32))(m->page,
                                                                               m->transition);
            handler = UIPAGE_HANDLER(m->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 7:
            m->state = 4;
            m->transition = 2;
            GO_CALL(m->page, UIPAGE_SLOT_TRANSITION, void (*)(GameObject *, s32))(m->page,
                                                                               m->transition);
            handler = UIPAGE_HANDLER(m->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 6:
            m->state = 3;
            m->transition = 2;
            GO_CALL(m->page, UIPAGE_SLOT_TRANSITION, void (*)(GameObject *, s32))(m->page,
                                                                               m->transition);
            handler = UIPAGE_HANDLER(m->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 8:
            m->state = 5;
            m->transition = 2;
            GO_CALL(m->page, UIPAGE_SLOT_TRANSITION, void (*)(GameObject *, s32))(m->page,
                                                                               m->transition);
            handler = UIPAGE_HANDLER(m->page);
            GO_CALL(handler, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(handler);
            break;
        case 3:
            if (GO_CALL(m->page, UIPAGE_SLOT_TRANSITIONED, int (*)(GameObject *))(m->page)) {
                if (m->transition == 2)
                    m->state = 9;
                m->transition = 0;
            }
            break;
        case 4:
            if (GO_CALL(m->page, UIPAGE_SLOT_TRANSITIONED, int (*)(GameObject *))(m->page)) {
                if (m->transition == 1) {
                    handler = UIPAGE_HANDLER(m->page);
                    GO_CALL(handler, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(handler);
                    m->state = 0;
                } else if (m->transition == 2) {
                    m->state = 1;
                }
                m->transition = 0;
            }
            break;
        case 5:
            if (GO_CALL(m->page, UIPAGE_SLOT_TRANSITIONED, int (*)(GameObject *))(m->page)) {
                if (m->transition == 2)
                    m->state = 10;
                m->transition = 0;
            }
            break;
        case 9:
            QuadzillaUILoadManager_SetState((QuadzillaUILoadManager *)GAME()->loadManager,
                                            LM_STATE_TITLE);
            m->state = 0;
            m->state = 0;
            m->finished = 1;
            m->exitForward = 0;
            break;
        case 10:
            QuadzillaUILoadManager_SetState((QuadzillaUILoadManager *)GAME()->loadManager,
                                            LM_STATE_LOAD_EVENT);
            m->state = 0;
            m->exitForward = 1;
            m->finished = 1;
            break;
        }
    } else {
        m->state = 2;
        m->firstTick = 0;
    }
    if (m->finished != 0)
        GO_CALL(self, UIM_SLOT_ON_FINISHED, void (*)(UIManager *))(m);
    return GameObject_Tick(GO(self), dt);
}

/* 0x002d2c30 (8 B) vtable slot 14 (the inline's copy) */
int QuadzillaUIManager_PrepareGeom(QuadzillaUIManager *self)
{
    return GameObject_PrepareGeom(GO(self));
}

/* 0x002d2c40 (8 B) vtable slot 15 (the inline's copy) */
int QuadzillaUIManager_RenderPre3D(QuadzillaUIManager *self)
{
    return GameObject_RenderPre3D(GO(self));
}

/* 0x002d2c50 (8 B) vtable slot 23 (the inline's copy) */
int QuadzillaUIManager_KeyDown(QuadzillaUIManager *self, s32 a, s32 b)
{
    return GameObject_KeyDown(GO(self), a, b);
}

/* 0x002d2c60 (220 B) section's key as three numbers "x,y,z" into out
   (def not used: an empty default). Whether there was one */
int QuadzillaUIManager_ReadVector(QuadzillaUIManager *self, float *out, const char *section,
                                  const char *key, const char *def)
{
    char text[0x190];

    ParameterBlock_SelectSection(self->pb, section);
    if (ParameterBlock_GetString(self->pb, key, "", text, 0x80)) {
        out[0] = (float)atof(strtok(text, ","));
        out[1] = (float)atof(strtok(NULL, ","));
        out[2] = (float)atof(strtok(NULL, "\n"));
        return 1;
    }
    return 0;
}

/* 0x002d2d40 (224 B) section's key "r,g,b" as 0xRRGGBB (0 without one).
   Whether there was one */
int QuadzillaUIManager_ReadColor(QuadzillaUIManager *self, u32 *out, const char *section,
                                 const char *key, const char *def)
{
    char text[0x190];
    s32 r;
    s32 g;
    s32 b;

    ParameterBlock_SelectSection(self->pb, section);
    if (ParameterBlock_GetString(self->pb, key, def, text, 0x80)) {
        r = atoi(strtok(text, ","));
        g = atoi(strtok(NULL, ","));
        b = atoi(strtok(NULL, "\n"));
        *out = (u32)b | (r << 16 | g << 8);
        return 1;
    }
    *out = 0;
    return 0;
}

/* 0x002d2e20 (396 B) section's key as count comma-separated flags (Y, T
   or 1 true) from pb (NULL: the manager's); all false without it.
   Whether there was one */
int QuadzillaUIManager_ReadBools(QuadzillaUIManager *self, u8 *out, s32 count,
                                 const char *section, const char *key, const char *def, s32 a6,
                                 ParameterBlock *pb)
{
    char text[0x190];
    char *t;
    s32 i;
    s32 j;

    if (pb == NULL)
        pb = self->pb;
    ParameterBlock_SelectSection(pb, section);
    if (ParameterBlock_GetString(pb, key, def, text, 0x80)) {
        t = strtok(text, ",");
    for (i = 0; i < count; i++) {
        out[i] = 0;
        if (t != NULL && (t[0] == 'Y' || t[0] == 'y' || t[0] == 'T' || t[0] == 't' ||
                          t[0] == '1'))
            out[i] = 1;
        t = strtok(NULL, ",");
    }
    return 1;
    }
    for (j = 0; j < count; j++)
            out[j] = 0;
        return 0;
}

/* 0x002d2fb0 (16 B) vtable slot 40: the texture cache's pool (1 MB) */
void QuadzillaUIManager_CreatePool(QuadzillaUIManager *self)
{
    PSXTextureMapManager_CreatePool(g_textureCache, 0x100000);
}

/* 0x002d2fc0 (16 B) vtable slot 41 */
void QuadzillaUIManager_DestroyPool(QuadzillaUIManager *self)
{
    PSXTextureMapManager_DestroyPool(g_textureCache);
}

/* ---- the solo pages ---- */

/* 0x002d2fd0 (60 B) */
QuadzillaUISoloManager *QuadzillaUISoloManager_ctor(QuadzillaUISoloManager *self, int active)
{
    QuadzillaUIManager_ctor(&self->base, active);
    self->base.base.base.vptr = QUISOLO_VTABLE;
    self->pageNames = NULL;
    self->widgetsLoaded = 0;
    return self;
}

/* 0x002d3010 (216 B) the page names freed */
QuadzillaUISoloManager *QuadzillaUISoloManager_dtor(QuadzillaUISoloManager *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.base.vptr = QUISOLO_VTABLE;
        if (self->pageNames != NULL) {
            for (i = 0; i < self->base.base.pageCount; i++) {
                if (self->pageNames[i] != NULL)
                    Mem_Free(self->pageNames[i], kFile, 1185);
            }
            Mem_Free(self->pageNames, kFile, 1187);
        }
        QuadzillaUIManager_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002d30f0 (492 B) from "<dir>ui.dat"; NULL on a failure */
QuadzillaUISoloManager *QuadzillaUISoloManager_Init(QuadzillaUISoloManager *self,
                                                    const char *scene, s32 a2,
                                                    struct QuadzillaUIGlobalManager *owner)
{
    QuadzillaUIManager *m = &self->base;
    char path[0x110];
    void *p;

    GAME()->base.base.stage = GAMESTAGE_INIT;
    m->base.global = (UIGlobalManager *)owner;
    m->loadManager = (struct QuadzillaUILoadManager *)GAME()->loadManager;
    p = Mem_New(0x30, kFile, 1211);
    if (p != NULL)
        p = (__typeof__(p))GameObject_ctor((GameObject *)p, 1);
    m->root = (__typeof__(m->root))p;
    m->base.global = (UIGlobalManager *)owner;
    strcpy(m->name, scene);
    LightManager_Init(g_lightManager, 1, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    p = Mem_New(0x440, kFile, 1232);
    if (p != NULL)
        p = (__typeof__(p))ParameterBlock_ctor((ParameterBlock *)p);
    m->pb = (__typeof__(m->pb))p;
    snprintf(path, 0x104, "%sui.dat", g_uiDir);
    ParameterBlock_Open(m->pb, path, 0);
    if (!QuadzillaUIManager_LoadFog(m))
        return NULL;
    if (!QuadzillaUIManager_LoadLights(m))
        return NULL;
    if (!QuadzillaUISoloManager_AttachGlobals(self))
        return NULL;
    if (!QuadzillaUIManager_CreateCamera(m))
        return NULL;
    QuadzillaUISoloManager_ReadPageNames(self);
    g_renderer->field_2c = 1;
    GO_CALL(self, UIM_SLOT_LOAD_MATERIALS, void (*)(UIManager *))(&m->base);
    if (BIT_OF(GAME()->base.base.flags, 0, 5))
        TEXMGR_CALL(TEXMGR_SLOT_88);
    if (m->pb != NULL) {
        ParameterBlock_dtor(m->pb, 1);
        m->pb = NULL;
    }
    return self;
}

/* the managers' SwitchPage (both the same; the release and the set-up
   theirs): the page shown deselected, the renderer synced, it released;
   page made if it wasn't, selected and shown */
static inline int QuadzillaUIManager_SwitchWith(QuadzillaUISoloManager *self, s32 page,
                                         void (*release)(QuadzillaUISoloManager *, s32),
                                         int (*setPage)(QuadzillaUISoloManager *, s32))
{
    UIManager *m = &self->base.base;
    GameObject *p;

    p = m->pages[m->pageIndex - 1];
    GO_CALL(p, UIPAGE_SLOT_DESELECT, void (*)(GameObject *, s32))(p, page);
    RT_CALL(RT_SLOT_SYNC, void (*)(Renderer *, s32))(g_renderer, 1);
    RT_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    release(self, m->pageIndex);
    if (m->pages[page - 1] == NULL)
        setPage(self, page);
    p = m->pages[page - 1];
    GO_CALL(p, UIPAGE_SLOT_SELECT, void (*)(GameObject *))(p);
    m->pageIndex = page;
    m->page = m->pages[m->pageIndex - 1];
    return 1;
}

/* 0x002d32e0 (236 B) vtable slot 29 */
int QuadzillaUISoloManager_SwitchPage(QuadzillaUISoloManager *self, s32 page)
{
    return QuadzillaUIManager_SwitchWith(self, page, QuadzillaUISoloManager_ReleasePage,
                                         QuadzillaUISoloManager_SetPage);
}

/* the managers' ReadPageNames (both the same): "UIBase"'s pages, none
   made, each one's "PageFile" kept without its extension */
static inline int QuadzillaUIManager_ReadNamesWith(QuadzillaUISoloManager *self, s32 pagesLine,
                                            s32 namesLine, s32 nameLine)
{
    UIManager *m = &self->base.base;
    char section[0x110];
    char name[0x40];
    s32 i;

    ParameterBlock_SelectSection(self->base.pb, "UIBase");
    ParameterBlock_GetInt(self->base.pb, "TotalPages", 0, &m->pageCount);
    m->pages = (GameObject **)Mem_AllocTemp(m->pageCount << 2, kFile, pagesLine);
    self->pageNames = (char **)Mem_AllocTemp(m->pageCount << 2, kFile, namesLine);
    for (i = 0; i < m->pageCount; i++) {
        snprintf(section, 0x100, "Page %d", i + 1);
        ParameterBlock_SelectSection(self->base.pb, section);
        ParameterBlock_GetText(self->base.pb, "PageFile", name, 0x40);
        StripExtension(name);
        self->pageNames[i] = (char *)Mem_AllocTemp(0x40, kFile, nameLine);
        self->pageNames[i] = strcpy(self->pageNames[i], name);
        m->pages[i] = NULL;
    }
    return 1;
}

/* 0x002d33d0 (456 B) */
int QuadzillaUISoloManager_ReadPageNames(QuadzillaUISoloManager *self)
{
    return QuadzillaUIManager_ReadNamesWith(self, 1327, 1329, 1339);
}

/* the managers' SetPage body after the pack opens: the global widgets
   taken off; the last page's widgets released (online the network told
   per widget), the root off; the globals back; page's widgets read from
   its folder, the page made off from "<folder>\<name>.dat", attached,
   selected; the materials loaded */
static inline void QuadzillaUIManager_MakePage(QuadzillaUISoloManager *self, s32 page,
                                        void (*select)(QuadzillaUISoloManager *, s32),
                                        int online)
{
    QuadzillaUIManager *m = &self->base;
    GameObject *w;
    char saved[0x110];
    char dir[0x110];
    const char *name;
    s32 idx = page - 1;
    s32 i;

#define NET(mode)   if (online && GAME()->settings->network) Network_Update(mode)
    GAME()->base.base.stage = GAMESTAGE_INIT;
    for (i = 0; i < GLOBAL_WIDGETS(m)->widgetCount; i++)
        GameObject_Unlink(GLOBAL_WIDGETS(m)->widgets[i]);
    if (self->widgetsLoaded != 0) {
        if (m->base.widgetCount != 0) {
            for (i = 0; i < m->base.widgets.count; i++) {
                w = (GameObject *)*DynamicArray_Ptr_At(&m->base.widgets, i);
                if (w->parent != NULL) {
                    w = (GameObject *)*DynamicArray_Ptr_At(&m->base.widgets, i);
                    GO_CALL(w, GO_SLOT_RELEASE, int (*)(GameObject *))(w);
                }
                NET(0);
            }
        }
        DynamicArray_Ptr_Fill(&m->base.widgets, NULL);
        GameObject_Unlink(m->root);
    }
    for (i = 0; i < GLOBAL_WIDGETS(m)->widgetCount; i++) {
        GameObject_AddChild(GO(self), GLOBAL_WIDGETS(m)->widgets[i], 0xffffffff);
        NET(0);
    }
    name = self->pageNames[idx];
    snprintf(dir, 0x104, "%s%s\\", "ui\\frontend\\UIPages\\", name);
    strcpy(saved, g_uiDir);
    strcpy(g_uiDir, dir);
    self->widgetsLoaded = GO_CALL(self, UIM_SLOT_LOAD_WIDGETS, int (*)(UIManager *))(&m->base);
    strcpy(g_uiDir, saved);
    name = self->pageNames[idx];
    snprintf(dir, 0x104, "%s%s\\%s.dat", "ui\\frontend\\UIPages\\", name, name);
    NET(1);
    m->base.pages[idx] = GO_CALL(self, UIM_SLOT_CREATE_PAGE,
                                 GameObject *(*)(UIManager *, s32, const char *))(&m->base, page,
                                                                                  dir);
    GO_CALL(m->base.pages[idx], GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
        m->base.pages[idx]);
    QuadzillaUIManager_Attach(m);
    NET(1);                             /* with idx too (as the original) */
    select(self, idx);
    NET(1);
    GO_CALL(self, UIM_SLOT_LOAD_MATERIALS, void (*)(UIManager *))(&m->base);
    NET(1);
#undef NET
}

/* 0x002d35a0 (976 B) page made: its resource pack ("ui\Resource\pageA\"
   below 31, "pageB\" from it) open while its widgets and file load; the
   credits' models loaded after */
int QuadzillaUISoloManager_SetPage(QuadzillaUISoloManager *self, s32 page)
{
    char pack[0x20];
    QuadzillaUIManager *m = &self->base;
    GameObject *w;
    char dir[0x110];
    char saved[0x110];
    const char *name;
    s32 i;
    s32 idx;

    DIntr();
    EIntr();
    snprintf(pack, 0x20, "%sPage%02d",
             page < FIRST_PACK_B ? "ui\\Resource\\pageA\\" : "ui\\Resource\\pageB\\", page);
    ResourcePack_Open(pack, 0x400, 0, 0, 0, 0, 0);
    if (GAME()->settings->network)
        Network_Update(1);
#define NET(mode)   if (GAME()->settings->network) Network_Update(mode)
    idx = page - 1;
    GAME()->base.base.stage = GAMESTAGE_INIT;
    for (i = 0; i < GLOBAL_WIDGETS(m)->widgetCount; i++)
        GameObject_Unlink(GLOBAL_WIDGETS(m)->widgets[i]);
    if (self->widgetsLoaded != 0) {
        if (m->base.widgetCount != 0) {
            for (i = 0; i < m->base.widgets.count; i++) {
                w = (GameObject *)*DynamicArray_Ptr_At(&m->base.widgets, i);
                if (w->parent != NULL) {
                    w = (GameObject *)*DynamicArray_Ptr_At(&m->base.widgets, i);
                    GO_CALL(w, GO_SLOT_RELEASE, int (*)(GameObject *))(w);
                }
                NET(0);
            }
        }
        DynamicArray_Ptr_Fill(&m->base.widgets, NULL);
        GameObject_Unlink(m->root);
    }
    for (i = 0; i < GLOBAL_WIDGETS(m)->widgetCount; i++) {
        GameObject_AddChild(GO(self), GLOBAL_WIDGETS(m)->widgets[i], 0xffffffff);
        NET(0);
    }
    name = self->pageNames[idx];
    snprintf(dir, 0x104, "%s%s\\", "ui\\frontend\\UIPages\\", name);
    strcpy(saved, g_uiDir);
    strcpy(g_uiDir, dir);
    self->widgetsLoaded = GO_CALL(self, UIM_SLOT_LOAD_WIDGETS, int (*)(UIManager *))(&m->base);
    strcpy(g_uiDir, saved);
    name = self->pageNames[idx];
    snprintf(dir, 0x104, "%s%s\\%s.dat", "ui\\frontend\\UIPages\\", name, name);
    NET(1);
    m->base.pages[idx] = GO_CALL(self, UIM_SLOT_CREATE_PAGE,
                                 GameObject *(*)(UIManager *, s32, const char *))(&m->base, page,
                                                                                  dir);
    GO_CALL(m->base.pages[idx], GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(
        m->base.pages[idx]);
    QuadzillaUIManager_Attach(m);
    NET(1);                             /* with idx too (as the original) */
    QuadzillaUISoloManager_SelectPage(self, idx);
    NET(1);
    GO_CALL(self, UIM_SLOT_LOAD_MATERIALS, void (*)(UIManager *))(&m->base);
    NET(1);
#undef NET
    ResourcePack_Close(pack, 0x400, 0, 0);
    switch (page) {
    case PAGE_CREDITS:
        QuadzillaUIPageCredits_LoadModels(
            (QuadzillaUIPageCredits *)self->base.base.pages[idx]);
        break;
    }
    return 1;
}

/* 0x002d3970 (96 B) page released */
void QuadzillaUISoloManager_ReleasePage(QuadzillaUISoloManager *self, s32 page)
{
    s32 i = page - 1;
    GameObject *p = self->base.base.pages[i];

    if (p != NULL) {
        GO_CALL(p, GO_SLOT_RELEASE, int (*)(GameObject *))(p);
        self->base.base.pages[i] = NULL;
    }
}

/* 0x002d39d0 (32 B) the i'th page's slot 46 */
void QuadzillaUISoloManager_SelectPage(QuadzillaUISoloManager *self, s32 i)
{
    GameObject *p = self->base.base.pages[i];

    GO_CALL(p, QUIP_SLOT_46, void (*)(GameObject *))(p);
}

/* 0x002d39f0 (136 B) the global widgets children. 0 if one isn't */
int QuadzillaUISoloManager_AttachGlobals(QuadzillaUISoloManager *self)
{
    UIGlobalManager *g;
    s32 i;
    int ok = 1;

    for (i = 0; g = GLOBAL_WIDGETS(&self->base), i < g->widgetCount; i++) {
        if (GameObject_AddChild(GO(self), g->widgets[i], 0xffffffff) == NULL)
            ok = 0;
    }
    return ok;
}

/* a page made from file, loaded (the manager's name, kind) and a child */
#define MAKE_PAGE(T, size, line, ctor, load)                                    \
    p = Mem_New(size, kFile, line);                                             \
    if (p != NULL)                                                              \
        p = (__typeof__(p))(GameObject *)ctor((T *)p, 1);                       \
    page = (__typeof__(page))p;                                                 \
    page = (GameObject *)load((T *)page, self->base.name, file, &self->base.base, kind); \
    r = GameObject_AddChild(GO(self), page, 0xffffffff);                        \
    break

/* 0x002d3a80 (5192 B) vtable slot 34: the page of kind (1 .. 0x3b) */
GameObject *QuadzillaUISoloManager_CreatePage(QuadzillaUISoloManager *self, s32 kind,
                                              const char *file)
{
    GameObject *page;
    void *p;
    GameObject *r = NULL;

    switch (kind) {
    case 1:
        MAKE_PAGE(QuadzillaUIPageMain, 0x568, 1514, QuadzillaUIPageMain_ctor,
                  QuadzillaUIPageMain_Load);
    case 2:
        MAKE_PAGE(QuadzillaUIPageSinglePlayer, 0x560, 1518, QuadzillaUIPageSinglePlayer_ctor,
                  QuadzillaUIPageSinglePlayer_Load);
    case 3:
        MAKE_PAGE(QuadzillaUIPageMultiPlayer, 0x568, 1522, QuadzillaUIPageMultiPlayer_ctor,
                  QuadzillaUIPageMultiPlayer_Load);
    case 4:
    case 0x38:
        MAKE_PAGE(QuadzillaUIPageMultiPlayerSelect, 0x580, 1527,
                  QuadzillaUIPageMultiPlayerSelect_ctor, QuadzillaUIPageMultiPlayerSelect_Load);
    case 5:
        MAKE_PAGE(QuadzillaUIPageChampionship, 0x568, 1531, QuadzillaUIPageChampionship_ctor,
                  QuadzillaUIPageChampionship_Load);
    case 6:
        MAKE_PAGE(QuadzillaUIPageTrackSelect, 0x5c8, 1535, QuadzillaUIPageTrackSelect_ctor,
                  QuadzillaUIPageTrackSelect_Load);
    case 7:
        MAKE_PAGE(QuadzillaUIPageATVRiderSelect, 0xa60, 1539, QuadzillaUIPageATVRiderSelect_ctor,
                  QuadzillaUIPageATVRiderSelect_Load);
    case 8:
        MAKE_PAGE(QuadzillaUIPageMultiATVRiderSelect, 0xd10, 1543,
                  QuadzillaUIPageMultiATVRiderSelect_ctor, QuadzillaUIPageMultiATVRiderSelect_Load);
    case 9:
        MAKE_PAGE(QuadzillaUIPageWPEditor, 0x568, 1547, QuadzillaUIPageWPEditor_ctor,
                  QuadzillaUIPageWPEditor_Load);
    case 10:
        MAKE_PAGE(QuadzillaUIPageHOF, 0x568, 1551, QuadzillaUIPageHOF_ctor,
                  QuadzillaUIPageHOF_Load);
    case 0xb:
        MAKE_PAGE(QuadzillaUIPageLobby, 0x5b0, 1555, QuadzillaUIPageLobby_ctor,
                  QuadzillaUIPageLobby_Load);
    case 0x37:
        MAKE_PAGE(QuadzillaUIOnlineLegal, 0x2c88, 1559, QuadzillaUIOnlineLegal_ctor,
                  QuadzillaUIOnlineLegal_Load);
    case 0xc:
        MAKE_PAGE(QuadzillaUIPageSettings_Connection, 0x580, 1563,
                  QuadzillaUIPageSettings_Connection_ctor, QuadzillaUIPageSettings_Connection_Load);
    case 0xd:
        MAKE_PAGE(QuadzillaUIPage, 0x560, 1567, QuadzillaUIPageOptions_Main_ctor,
                  QuadzillaUIPageOptions_Main_Load);
    case 0xe:
        MAKE_PAGE(QuadzillaUIPageJukebox, 0x578, 1571, QuadzillaUIPageJukebox_ctor,
                  QuadzillaUIPageJukebox_Load);
    case 0xf:
        MAKE_PAGE(QuadzillaUIPageSettings_Game, 0x578, 1575, QuadzillaUIPageSettings_Game_ctor,
                  QuadzillaUIPageSettings_Game_Load);
    case 0x10:
        MAKE_PAGE(QuadzillaUIPage, 0x560, 1579, QuadzillaUIPageControllerSelect_ctor,
                  QuadzillaUIPageControllerSelect_Load);
    case 0x11:
        MAKE_PAGE(QuadzillaUIPageControllerSettings, 0x990, 1583,
                  QuadzillaUIPageControllerSettings_ctor, QuadzillaUIPageControllerSettings_Load);
    case 0x12:
        MAKE_PAGE(QuadzillaUIPageCredits, 0x5b8, 1587, QuadzillaUIPageCredits_ctor,
                  QuadzillaUIPageCredits_Load);
    case 0x13:
        MAKE_PAGE(QuadzillaUIPage, 0x560, 1591, QuadzillaUIPageProfile_Main_ctor,
                  QuadzillaUIPageProfile_Main_Load);
    case 0x14:
        MAKE_PAGE(QuadzillaUIPageATVRiderSelect, 0xa60, 1595, QuadzillaUIPageATVRiderSelect_ctor,
                  QuadzillaUIPageATVRiderSelect_Load);
    case 0x15:
        MAKE_PAGE(QuadzillaUIPageProfileNameEntry, 0x780, 1599,
                  QuadzillaUIPageProfileNameEntry_ctor, QuadzillaUIPageProfileNameEntry_Load);
    case 0x16:
        MAKE_PAGE(QuadzillaUIPageProfileCopy, 0x778, 1603, QuadzillaUIPageProfileCopy_ctor,
                  QuadzillaUIPageProfileCopy_Load);
    case 0x17:
        MAKE_PAGE(QuadzillaUIPageMemCard, 0x760, 1607, QuadzillaUIPageProfileLoad_ctor,
                  QuadzillaUIPageProfileLoad_Load);
    case 0x18:
        MAKE_PAGE(QuadzillaUIPage, 0x560, 1611, QuadzillaUIPageProfileView_Menu_ctor,
                  QuadzillaUIPageProfileView_Menu_Load);
    case 0x19:
        MAKE_PAGE(QuadzillaUIPageProfileView_Common, 0x570, 1615,
                  QuadzillaUIPageProfileView_Main_ctor, QuadzillaUIPageProfileView_Main_Load);
    case 0x1a:
        MAKE_PAGE(QuadzillaUIPageProfileView_Champ, 0x600, 1619,
                  QuadzillaUIPageProfileView_Champ_ctor, QuadzillaUIPageProfileView_Champ_Load);
    case 0x1b:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1623,
                  QuadzillaUIPageProfileView_AmNats_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x1c:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1627,
                  QuadzillaUIPageProfileView_ProNats_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x1d:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1631,
                  QuadzillaUIPageProfileView_AmEnduro_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x1e:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1635,
                  QuadzillaUIPageProfileView_ProEnduro_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x1f:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1639,
                  QuadzillaUIPageProfileView_AmSx_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x20:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1643,
                  QuadzillaUIPageProfileView_ProSx_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x21:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1647,
                  QuadzillaUIPageProfileView_AmStunt_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x22:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1651,
                  QuadzillaUIPageProfileView_ProStunt_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x23:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1655,
                  QuadzillaUIPageProfileView_ShTracks_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x24:
        MAKE_PAGE(QuadzillaUIPage, 0x560, 1659, QuadzillaUIPageProfileStore_Menu_ctor,
                  QuadzillaUIPageProfileStore_Menu_Load);
    case 0x25:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1663,
                  QuadzillaUIPageProfileView_AmNats_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x26:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1667,
                  QuadzillaUIPageProfileView_ProNats_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x27:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1671,
                  QuadzillaUIPageProfileView_AmEnduro_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x28:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1675,
                  QuadzillaUIPageProfileView_ProEnduro_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x29:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1679,
                  QuadzillaUIPageProfileView_AmSx_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x2a:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1683,
                  QuadzillaUIPageProfileView_ProSx_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x2b:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1687,
                  QuadzillaUIPageProfileView_AmStunt_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x2c:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1691,
                  QuadzillaUIPageProfileView_ProStunt_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x2d:
        MAKE_PAGE(QuadzillaUIPageProfileView_Event, 0x6a0, 1695,
                  QuadzillaUIPageProfileView_ShTracks_ctor, QuadzillaUIPageProfileView_Event_Load);
    case 0x2e:
        MAKE_PAGE(QuadzillaUIPageProfileStore_Games, 0x6a0, 1699,
                  QuadzillaUIPageProfileStore_Games_ctor, QuadzillaUIPageProfileStore_Games_Load);
    case 0x2f:
        MAKE_PAGE(QuadzillaUIPageProfileStore_ATV, 0x6c0, 1703,
                  QuadzillaUIPageProfileStore_ATV_ctor, QuadzillaUIPageProfileStore_ATV_Load);
    case 0x30:
        MAKE_PAGE(QuadzillaUIPageProfileStore_Gear, 0x6b0, 1707,
                  QuadzillaUIPageProfileStore_Jersey_ctor, QuadzillaUIPageProfileStore_Gear_Load);
    case 0x31:
        MAKE_PAGE(QuadzillaUIPageProfileStore_Gear, 0x6b0, 1711,
                  QuadzillaUIPageProfileStore_Helmet_ctor, QuadzillaUIPageProfileStore_Gear_Load);
    case 0x32:
        MAKE_PAGE(QuadzillaUIPageProfileStore_Gear, 0x6b0, 1715,
                  QuadzillaUIPageProfileStore_Goggle_ctor, QuadzillaUIPageProfileStore_Gear_Load);
    case 0x33:
        MAKE_PAGE(QuadzillaUIPageProfileStore_Gear, 0x6b0, 1719,
                  QuadzillaUIPageProfileStore_Glove_ctor, QuadzillaUIPageProfileStore_Gear_Load);
    case 0x34:
        MAKE_PAGE(QuadzillaUIPageProfileStore_Gear, 0x6b0, 1723,
                  QuadzillaUIPageProfileStore_Boot_ctor, QuadzillaUIPageProfileStore_Gear_Load);
    case 0x35:
        MAKE_PAGE(QuadzillaUIPageMemCard, 0x760, 1727, QuadzillaUIPageProfileDelete_ctor,
                  QuadzillaUIPageProfileDelete_Load);
    case 0x36:
        MAKE_PAGE(QuadzillaUIPageTrophy, 0x568, 1731, QuadzillaUIPageTrophy_ctor,
                  QuadzillaUIPageTrophy_Load);
    case 0x39:
        MAKE_PAGE(QuadzillaUIPageHockeyTeamSelect, 0x5f8, 1735,
                  QuadzillaUIPageHockeyTeamSelect_ctor, QuadzillaUIPageHockeyTeamSelect_Load);
    case 0x3a:
        MAKE_PAGE(QuadzillaUIPageLANParty, 0x5e0, 1739, QuadzillaUIPageLANParty_ctor,
                  QuadzillaUIPageLANParty_Load);
    case 0x3b:
        MAKE_PAGE(QuadzillaUIPageAttract, 0x698, 1743, QuadzillaUIPageAttract_ctor,
                  QuadzillaUIPageAttract_Load);
    }
    return r;
}

/* 0x002d4ed0 (8 B) vtable slot 12 (the inline's copy) */
int QuadzillaUISoloManager_Tick(QuadzillaUISoloManager *self, float dt)
{
    return QuadzillaUIManager_Tick(&self->base, dt);
}

/* ---- the pre-game pages ---- */

/* 0x002d4ee0 (60 B) */
QuadzillaUIPreGameManager *QuadzillaUIPreGameManager_ctor(QuadzillaUIPreGameManager *self,
                                                          int active)
{
    QuadzillaUIManager_ctor(&self->base, active);
    self->base.base.base.vptr = QUIPREGAME_VTABLE;
    self->pageNames = NULL;
    self->widgetsLoaded = 0;
    return self;
}

/* 0x002d4f20 (216 B) the page names freed */
QuadzillaUIPreGameManager *QuadzillaUIPreGameManager_dtor(QuadzillaUIPreGameManager *self,
                                                          short flag)
{
    s32 i;

    if (self != NULL) {
        self->base.base.base.vptr = QUIPREGAME_VTABLE;
        if (self->pageNames != NULL) {
            for (i = 0; i < self->base.base.pageCount; i++) {
                if (self->pageNames[i] != NULL)
                    Mem_Free(self->pageNames[i], kFile, 1774);
            }
            Mem_Free(self->pageNames, kFile, 1776);
        }
        QuadzillaUIManager_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002d5000 (492 B) from "<dir>pui.dat"; NULL on a failure */
QuadzillaUIPreGameManager *QuadzillaUIPreGameManager_Init(QuadzillaUIPreGameManager *self,
                                                          const char *scene, s32 a2,
                                                          struct QuadzillaUIGlobalManager *owner)
{
    QuadzillaUIManager *m = &self->base;
    char path[0x110];
    void *p;

    GAME()->base.base.stage = GAMESTAGE_INIT;
    m->base.global = (UIGlobalManager *)owner;
    m->loadManager = (struct QuadzillaUILoadManager *)GAME()->loadManager;
    p = Mem_New(0x30, kFile, 1800);
    if (p != NULL)
        p = (__typeof__(p))GameObject_ctor((GameObject *)p, 1);
    m->root = (__typeof__(m->root))p;
    m->base.global = (UIGlobalManager *)owner;
    strcpy(m->name, scene);
    LightManager_Init(g_lightManager, 1, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    p = Mem_New(0x440, kFile, 1821);
    if (p != NULL)
        p = (__typeof__(p))ParameterBlock_ctor((ParameterBlock *)p);
    m->pb = (__typeof__(m->pb))p;
    snprintf(path, 0x104, "%spui.dat", g_uiDir);
    ParameterBlock_Open(m->pb, path, 0);
    if (!QuadzillaUIManager_LoadFog(m))
        return NULL;
    if (!QuadzillaUIManager_LoadLights(m))
        return NULL;
    if (!QuadzillaUIPreGameManager_AttachGlobals(self))
        return NULL;
    if (!QuadzillaUIManager_CreateCamera(m))
        return NULL;
    QuadzillaUIPreGameManager_ReadPageNames(self);
    g_renderer->field_2c = 1;
    GO_CALL(self, UIM_SLOT_LOAD_MATERIALS, void (*)(UIManager *))(&m->base);
    if (BIT_OF(GAME()->base.base.flags, 0, 5))
        TEXMGR_CALL(TEXMGR_SLOT_88);
    if (m->pb != NULL) {
        ParameterBlock_dtor(m->pb, 1);
        m->pb = NULL;
    }
    return self;
}

/* 0x002d51f0 (236 B) vtable slot 29 */
int QuadzillaUIPreGameManager_SwitchPage(QuadzillaUIPreGameManager *self, s32 page)
{
    return QuadzillaUIManager_SwitchWith(self, page, QuadzillaUIPreGameManager_ReleasePage,
                                         QuadzillaUIPreGameManager_SetPage);
}

/* 0x002d52e0 (456 B) */
int QuadzillaUIPreGameManager_ReadPageNames(QuadzillaUIPreGameManager *self)
{
    return QuadzillaUIManager_ReadNamesWith(self, 1917, 1919, 1929);
}

/* 0x002d54b0 (704 B) page made with its pack ("ui\Resource\PPage<n>")
   open; the reader's buffers cleared after */
int QuadzillaUIPreGameManager_SetPage(QuadzillaUIPreGameManager *self, s32 page)
{
    char pack[0x20];

    DIntr();
    EIntr();
    snprintf(pack, 0x20, "%sPPage%02d", "ui\\Resource\\", page);
    ResourcePack_Open(pack, 0x400, 0, 0, 0, 0, 0);
    QuadzillaUIManager_MakePage(self, page, QuadzillaUIPreGameManager_SelectPage, 0);
    ResourcePack_Close(pack, 0x400, 0, 0);
    DataAccess_Clear((DataAccess *)g_fileReader);
    return 1;
}

/* 0x002d5770 (96 B) page released */
void QuadzillaUIPreGameManager_ReleasePage(QuadzillaUIPreGameManager *self, s32 page)
{
    s32 i = page - 1;
    GameObject *p = self->base.base.pages[i];

    if (p != NULL) {
        GO_CALL(p, GO_SLOT_RELEASE, int (*)(GameObject *))(p);
        self->base.base.pages[i] = NULL;
    }
}

/* 0x002d57d0 (32 B) the i'th page's slot 46 */
void QuadzillaUIPreGameManager_SelectPage(QuadzillaUIPreGameManager *self, s32 i)
{
    GameObject *p = self->base.base.pages[i];

    GO_CALL(p, QUIP_SLOT_46, void (*)(GameObject *))(p);
}

/* 0x002d57f0 (136 B) the global widgets children. 0 if one isn't */
int QuadzillaUIPreGameManager_AttachGlobals(QuadzillaUIPreGameManager *self)
{
    UIGlobalManager *g;
    s32 i;
    int ok = 1;

    for (i = 0; g = GLOBAL_WIDGETS(&self->base), i < g->widgetCount; i++) {
        if (GameObject_AddChild(GO(self), g->widgets[i], 0xffffffff) == NULL)
            ok = 0;
    }
    return ok;
}

/* 0x002d5880 (156 B) vtable slot 34: page 1 the memory card's */
GameObject *QuadzillaUIPreGameManager_CreatePage(QuadzillaUIPreGameManager *self, s32 kind,
                                                 const char *file)
{
    GameObject *page;
    GameObject *r = NULL;
    void *p;

    switch (kind) {
    case 1:
        p = Mem_New(0x568, kFile, 2070);
        if (p != NULL)
            p = (__typeof__(p))(GameObject *)QuadzillaUIPageMemoryCard_ctor( (QuadzillaUIPageMemoryCard *)p, 1);
        page = (__typeof__(page))p;
        page = (GameObject *)QuadzillaUIPageMemoryCard_Load((QuadzillaUIPageMemoryCard *)page,
                                                            self->base.name, file,
                                                            &self->base.base, kind);
        r = GameObject_AddChild(GO(self), page, 0xffffffff);
        break;
    }
    return r;
}

/* 0x002d5920 (8 B) vtable slot 12 (the inline's copy) */
int QuadzillaUIPreGameManager_Tick(QuadzillaUIPreGameManager *self, float dt)
{
    return QuadzillaUIManager_Tick(&self->base, dt);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00439a20 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00439a38 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00439a48 */
static const void *UIManager_typeinfo_bases[] = {            /* 0x00439a80 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *UIManager_typeinfo[2] = { "UIManager", UIManager_typeinfo_bases };           /* 0x00439a98 */
static const void *QuadzillaUIManager_typeinfo_bases[] = {   /* 0x00439ac0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIManager_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIManager_typeinfo[2] = { "QuadzillaUIManager", QuadzillaUIManager_typeinfo_bases };  /* 0x00439ae0 */
static const void *QuadzillaUIPreGameManager_typeinfo_bases[] = { /* 0x00439af0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIManager_typeinfo, 0, (void *)QuadzillaUIManager_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUIPreGameManager_typeinfo[2] = { "QuadzillaUIPreGameManager", QuadzillaUIPreGameManager_typeinfo_bases }; /* 0x00439b18 */
static const void *QuadzillaUISoloManager_typeinfo_bases[] = { /* 0x00439b40 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)UIManager_typeinfo, 0, (void *)QuadzillaUIManager_typeinfo, 0, 0, 0,
};
static const void *QuadzillaUISoloManager_typeinfo[2] = { "QuadzillaUISoloManager", QuadzillaUISoloManager_typeinfo_bases }; /* 0x00439b68 */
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
void *QuadzillaUIPreGameManager_vtable[] = {  /* 0x0045e6a0 */
    (void *)QuadzillaUIPreGameManager_typeinfo, 0, (void *)QuadzillaUIPreGameManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaUIPreGameManager_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaUIManager_PrepareGeom, (void *)QuadzillaUIManager_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)QuadzillaUIManager_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIManager_SetGlobal,
    (void *)UIManager_StartPage, (void *)QuadzillaUIPreGameManager_SwitchPage, (void *)UIManager_OnFinished,
    (void *)QuadzillaUIManager_OnState, (void *)QuadzillaUIManager_LoadPages, (void *)UIManager_AttachPages,
    (void *)QuadzillaUIPreGameManager_CreatePage, (void *)UIManager_Shutdown, (void *)UIManager_LoadWidgets,
    (void *)UIManager_AttachWidgets, (void *)UIManager_LoadMaterials, (void *)UIManager_AddWidget,
    (void *)QuadzillaUIManager_CreatePool, (void *)QuadzillaUIManager_DestroyPool,
};
void *QuadzillaUISoloManager_vtable[] = {     /* 0x0045e750 */
    (void *)QuadzillaUISoloManager_typeinfo, 0, (void *)QuadzillaUISoloManager_dtor,
    (void *)BaseObject_AddRef, (void *)GameObject_Release, (void *)BaseObject_RefCount,
    (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree, (void *)GameObject_Activate,
    (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate,
    (void *)GameObject_Self, (void *)GameObject_TickInactive, (void *)QuadzillaUISoloManager_Tick,
    (void *)GameObject_Slot13, (void *)QuadzillaUIManager_PrepareGeom, (void *)QuadzillaUIManager_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)QuadzillaUIManager_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIManager_SetGlobal,
    (void *)UIManager_StartPage, (void *)QuadzillaUISoloManager_SwitchPage, (void *)UIManager_OnFinished,
    (void *)QuadzillaUIManager_OnState, (void *)QuadzillaUIManager_LoadPages, (void *)UIManager_AttachPages,
    (void *)QuadzillaUISoloManager_CreatePage, (void *)UIManager_Shutdown, (void *)UIManager_LoadWidgets,
    (void *)UIManager_AttachWidgets, (void *)UIManager_LoadMaterials, (void *)UIManager_AddWidget,
    (void *)QuadzillaUIManager_CreatePool, (void *)QuadzillaUIManager_DestroyPool,
};
void *QuadzillaUIManager_vtable[] = {         /* 0x0045e800 */
    (void *)QuadzillaUIManager_typeinfo, 0, (void *)QuadzillaUIManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)QuadzillaUIManager_Tick, (void *)GameObject_Slot13,
    (void *)QuadzillaUIManager_PrepareGeom, (void *)QuadzillaUIManager_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)QuadzillaUIManager_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy, (void *)UIManager_SetGlobal,
    (void *)UIManager_StartPage, (void *)UIManager_SwitchPage, (void *)UIManager_OnFinished,
    (void *)QuadzillaUIManager_OnState, (void *)QuadzillaUIManager_LoadPages, (void *)UIManager_AttachPages,
    0, (void *)UIManager_Shutdown, (void *)UIManager_LoadWidgets, (void *)UIManager_AttachWidgets,
    (void *)UIManager_LoadMaterials, (void *)UIManager_AddWidget, (void *)QuadzillaUIManager_CreatePool,
    (void *)QuadzillaUIManager_DestroyPool,
};
