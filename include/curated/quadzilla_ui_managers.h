/* quadzilla_ui_managers.h - the front end's page managers (TU
 * QuadzillaUIManagers.cpp, 0x2d18e0-0x2d592f), for the curated TUs:
 * QuadzillaUIManager, a UIManager with the UI scene's camera, fog and
 * lights ("<dir>ui.dat"), and its two kinds - QuadzillaUISoloManager (the
 * front end's pages, "ui\frontend\UIPages\<page>\", loaded one at a time)
 * and QuadzillaUIPreGameManager (the memory card page before the front end,
 * "<dir>pui.dat").
 */
#ifndef CURATED_QUADZILLA_UI_MANAGERS_H
#define CURATED_QUADZILLA_UI_MANAGERS_H

#include "curated/ui.h"
#include "curated/parameter_block.h"    /* ParameterBlock */

struct QuadzillaScene;
struct PSXCamera;
struct QuadzillaUILoadManager;
struct QuadzillaUIGlobalManager;
struct Fog;

/* a name's value in a table ending with "" */
typedef struct UINameValue {
    const char *name;
    s32         value;
} UINameValue;

/* a light of the UI scene ("Light<n>", 0x90 B) */
typedef struct UILight {
    Vec4        pos;                /* +0x00 "Position" ("PlaceLightAtInfinity": 80000 out) */
    Vec4        dir;                /* +0x10 "LookVector", or toward "TargetPosition" */
    float       color[4];           /* +0x20 "ColorRGB" (0 .. 255) */
    float       range;              /* +0x30 "Range" */
    u8          flareLayers[5];     /* +0x34 "LensFlareLayersVisible" (T,F,F,F,F) */
    u8          pad39[3];
    u32         flareColor;         /* +0x3c "LensFlareColorRGB" 0xRRGGBB */
    float       flareBrightness;    /* +0x40 "LensFlareBrightness" (1) */
    char        flareTexture[0x40]; /* +0x44 "LensFlareTextureMapName" ("overlay\lensflare.tga") */
    s32         type;               /* +0x84 "Type": LIGHT_TYPE_* */
    u8          flags;              /* +0x88 UILIGHT_* */
    u8          pad89[7];
} UILight;

#define UILIGHT_DEBUG_SPHERE    0x01    /* "ShowDebugSphere" */
#define UILIGHT_EMITS           0x02    /* "EmitsLight" (1): a LightEmitter made */
#define UILIGHT_LENS_FLARE      0x04    /* "HasLensFlare" */

/* QuadzillaUIManager (vtable 0x45e800 : UIManager, 0x3e0 B) */
typedef struct QuadzillaUIManager {
    UIManager   base;               /* +0x000 */
    u8          pad190[0x10];
    struct QuadzillaScene *scene;   /* +0x1a0 drawn with the camera (not set here) */
    char        name[0x100];        /* +0x1a4 Init's ("UIScene"): the pages' */
    struct PSXCamera *camera;       /* +0x2a4 the UI's (640 x 448) */
    struct QuadzillaUILoadManager *loadManager; /* +0x2a8 the game's */
    GameObject *field_2ac;          /* +0x2ac released by the dtor (not set here) */
    s32         field_2b0;          /* +0x2b0 */
    s32         field_2b4;          /* +0x2b4 */
    s32         field_2b8;          /* +0x2b8 */
    GameObject *root;               /* +0x2bc the page's widgets' parent */
    s32         field_2c0;          /* +0x2c0 */
    s32         field_2c4;          /* +0x2c4 */
    u8          pad2c8[0x104];
    ParameterBlock *pb;             /* +0x3cc "<dir>ui.dat" while Init reads it */
    UILight    *lights;             /* +0x3d0 new[] "Lights"' "NumberOfLights" */
    struct Fog *fog;                /* +0x3d4 the scene's (a child) */
    u8          pad3d8[8];
} QuadzillaUIManager;

/* QuadzillaUISoloManager (vtable 0x45e750) and QuadzillaUIPreGameManager
   (vtable 0x45e6a0) : QuadzillaUIManager, 0x3f0 B: the pages made when
   shown, from their folder under "ui\frontend\UIPages\" */
typedef struct QuadzillaUISoloManager {
    QuadzillaUIManager base;        /* +0x000 */
    char      **pageNames;          /* +0x3e0 [pageCount] "PageFile" without its extension */
    s32         widgetsLoaded;      /* +0x3e4 the shown page's widgets */
    u8          pad3e8[8];
} QuadzillaUISoloManager;

typedef QuadzillaUISoloManager QuadzillaUIPreGameManager;

/* QuadzillaUIManager's own slots past UIManager's */
#define QUIM_SLOT_CREATE_POOL   0xa8    /* 40: the texture cache's pool (1 MB) */
#define QUIM_SLOT_DESTROY_POOL  0xac    /* 41 */

int   QuadzillaUIManager_LookupName(s32 *out, const char *name,
                                    const UINameValue *table);           /* 0x002d18e0 */
QuadzillaUIManager *QuadzillaUIManager_ctor(QuadzillaUIManager *self, int active); /* 0x002d1950 */
QuadzillaUIManager *QuadzillaUIManager_dtor(QuadzillaUIManager *self, short flag); /* 0x002d19c0 */
void  QuadzillaUIManager_OnState(QuadzillaUIManager *self, s32 state, s32 a2, s32 a3,
                                 s32 a4);                                       /* 0x002d1a90 */
int   QuadzillaUIManager_LoadPages(QuadzillaUIManager *self);                   /* 0x002d1aa0 */
int   QuadzillaUIManager_CreateCamera(QuadzillaUIManager *self);                /* 0x002d1be0 */
int   QuadzillaUIManager_LoadLights(QuadzillaUIManager *self);                  /* 0x002d1d60 */
UILight *UILight_ctor(UILight *self);                                           /* 0x002d1f10 */
int   QuadzillaUIManager_ReadLight(QuadzillaUIManager *self, s32 i);            /* 0x002d1f30 */
int   QuadzillaUIManager_LoadFog(QuadzillaUIManager *self);                     /* 0x002d2640 */
int   QuadzillaUIManager_Attach(QuadzillaUIManager *self);                      /* 0x002d2810 */
int   QuadzillaUIManager_Tick(QuadzillaUIManager *self, float dt);              /* 0x002d28c0 */
int   QuadzillaUIManager_PrepareGeom(QuadzillaUIManager *self);                 /* 0x002d2c30 */
int   QuadzillaUIManager_RenderPre3D(QuadzillaUIManager *self);                 /* 0x002d2c40 */
int   QuadzillaUIManager_KeyDown(QuadzillaUIManager *self, s32 a, s32 b);       /* 0x002d2c50 */
int   QuadzillaUIManager_ReadVector(QuadzillaUIManager *self, float *out, const char *section,
                                    const char *key, const char *def);          /* 0x002d2c60 */
int   QuadzillaUIManager_ReadColor(QuadzillaUIManager *self, u32 *out, const char *section,
                                   const char *key, const char *def);           /* 0x002d2d40 */
int   QuadzillaUIManager_ReadBools(QuadzillaUIManager *self, u8 *out, s32 count,
                                   const char *section, const char *key, const char *def,
                                   s32 a6, ParameterBlock *pb);                 /* 0x002d2e20 */
void  QuadzillaUIManager_CreatePool(QuadzillaUIManager *self);                  /* 0x002d2fb0 */
void  QuadzillaUIManager_DestroyPool(QuadzillaUIManager *self);                 /* 0x002d2fc0 */
QuadzillaUISoloManager *QuadzillaUISoloManager_ctor(QuadzillaUISoloManager *self,
                                                    int active);                /* 0x002d2fd0 */
QuadzillaUISoloManager *QuadzillaUISoloManager_dtor(QuadzillaUISoloManager *self,
                                                    short flag);                /* 0x002d3010 */
QuadzillaUISoloManager *QuadzillaUISoloManager_Init(QuadzillaUISoloManager *self,
                                                    const char *scene, s32 a2,
                                                    struct QuadzillaUIGlobalManager *owner); /* 0x002d30f0 */
int   QuadzillaUISoloManager_SwitchPage(QuadzillaUISoloManager *self, s32 page);  /* 0x002d32e0 */
int   QuadzillaUISoloManager_ReadPageNames(QuadzillaUISoloManager *self);       /* 0x002d33d0 */
int   QuadzillaUISoloManager_SetPage(QuadzillaUISoloManager *self, s32 page);   /* 0x002d35a0 */
void  QuadzillaUISoloManager_ReleasePage(QuadzillaUISoloManager *self, s32 page); /* 0x002d3970 */
void  QuadzillaUISoloManager_SelectPage(QuadzillaUISoloManager *self, s32 i);   /* 0x002d39d0 */
int   QuadzillaUISoloManager_AttachGlobals(QuadzillaUISoloManager *self);       /* 0x002d39f0 */
GameObject *QuadzillaUISoloManager_CreatePage(QuadzillaUISoloManager *self, s32 page,
                                              const char *file);                /* 0x002d3a80 */
int   QuadzillaUISoloManager_Tick(QuadzillaUISoloManager *self, float dt);      /* 0x002d4ed0 */
QuadzillaUIPreGameManager *QuadzillaUIPreGameManager_ctor(QuadzillaUIPreGameManager *self,
                                                          int active);          /* 0x002d4ee0 */
QuadzillaUIPreGameManager *QuadzillaUIPreGameManager_dtor(QuadzillaUIPreGameManager *self,
                                                          short flag);          /* 0x002d4f20 */
QuadzillaUIPreGameManager *QuadzillaUIPreGameManager_Init(QuadzillaUIPreGameManager *self,
                                                          const char *scene, s32 a2,
                                                          struct QuadzillaUIGlobalManager *owner); /* 0x002d5000 */
int   QuadzillaUIPreGameManager_SwitchPage(QuadzillaUIPreGameManager *self, s32 page); /* 0x002d51f0 */
int   QuadzillaUIPreGameManager_ReadPageNames(QuadzillaUIPreGameManager *self); /* 0x002d52e0 */
int   QuadzillaUIPreGameManager_SetPage(QuadzillaUIPreGameManager *self, s32 page); /* 0x002d54b0 */
void  QuadzillaUIPreGameManager_ReleasePage(QuadzillaUIPreGameManager *self, s32 page); /* 0x002d5770 */
void  QuadzillaUIPreGameManager_SelectPage(QuadzillaUIPreGameManager *self, s32 i); /* 0x002d57d0 */
int   QuadzillaUIPreGameManager_AttachGlobals(QuadzillaUIPreGameManager *self); /* 0x002d57f0 */
GameObject *QuadzillaUIPreGameManager_CreatePage(QuadzillaUIPreGameManager *self, s32 page,
                                                 const char *file);             /* 0x002d5880 */
int   QuadzillaUIPreGameManager_Tick(QuadzillaUIPreGameManager *self, float dt); /* 0x002d5920 */

#endif /* CURATED_QUADZILLA_UI_MANAGERS_H */
