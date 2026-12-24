/* projected_shadow.h - ProjectedShadow (TU ProjectedShadow.cpp,
 * 0x1fa140-0x1fb82f), for the curated TUs.
 *
 * A ProjectedShadow is a texture (a material's render target) drawn from
 * a light's camera: its casters (models) are drawn into it each frame and
 * its receivers (the terrain's TerrainShadow, the objects' shadows) draw
 * themselves again with it, through the matrix from the world to the
 * texture. The camera is fitted each frame to the box around the casters:
 * a frustum aimed at it from a point light, a box seen from far along a
 * directional light.
 */
#ifndef CURATED_PROJECTED_SHADOW_H
#define CURATED_PROJECTED_SHADOW_H

#include "curated/game_object.h"
#include "curated/psx_camera.h"         /* PSXCamera, Camera */
#include "curated/psx_render.h"         /* Vec4, DmaTag */

struct RenderableObject;
struct ShadowReceiver;

/* a caster (ShadowCaster, vtable 0x45e4b0, 0xc B; the PSXShadowCaster
   0x45e490 the shadows make draws it; their ctors and dtors are in the
   code after QuadzillaAudio.cpp) */
typedef struct ShadowCaster {
    struct RenderableObject *model; /* +0x0 */
    s32         lod;                /* +0x4 the level drawn (at most the model's last) */
    void      **vptr;               /* +0x8 */
} ShadowCaster;

#define SC_SLOT_DRAW            0x0c    /* 1 (this, ProjectedShadow *) */
#define SC_SLOT_SET             0x10    /* 2 (this, model): ShadowCaster_Set */

/* the light's camera (ShadowCamera, vtable 0x456760 : PSXCamera, 0x350 B):
   it does not tick nor take events */
typedef struct ShadowCamera {
    PSXCamera   base;               /* +0x000 */
} ShadowCamera;

/* the lights (lightType) */
#define PS_LIGHT_POINT          1       /* a frustum from the light's position */
#define PS_LIGHT_DIRECTIONAL    3       /* a box from g_shadowLightDistance along it */

/* ProjectedShadow (vtable 0x4566e0 : GameObject, 0x170 B) */
typedef struct ProjectedShadow {
    GameObject  base;               /* +0x000 */
    u8          pad30[0x40];
    Vec4        matrix[4];          /* +0x070 world to shadow texture (Fit's) */
    Vec4        half;               /* +0x0b0 the casters' box's half size */
    Vec4        pos;                /* +0x0c0 its center */
    Vec4        boxMin;             /* +0x0d0 the casters' box */
    Vec4        boxMax;             /* +0x0e0 */
    ShadowCaster **casters;         /* +0x0f0 */
    s32         casterCount;        /* +0x0f4 0: nothing cast */
    s32         casterCap;          /* +0x0f8 the casters made (kept when cleared) */
    ShadowCamera *camera;           /* +0x0fc the light's (made by the first PrepareGeom) */
    u8          pad100[4];
    s32         rect[4];            /* +0x104 x0, y0, x1, y1: the texture */
    s32         texShift;           /* +0x114 log2 of texSize */
    s32         lightType;          /* +0x118 PS_LIGHT_* (1) */
    u8          pad11c[4];
    s32         field_120;          /* +0x120 1 */
    u8          pad124[8];
    float       size;               /* +0x12c the box's radius times scale */
    float       invSize;            /* +0x130 */
    float       scale;              /* +0x134 1 */
    s32         receiverCap;        /* +0x138 */
    s32         receiverCount;      /* +0x13c */
    struct ShadowReceiver **receivers; /* +0x140 */
    u32         receiverFlags;      /* +0x144 the receivers' slot 29 or'ed */
    s32         texSize;            /* +0x148 the material's target's width */
    s32         texHeight;          /* +0x14c */
    s32         field_150;          /* +0x150 set: nothing to draw */
    s32         materialId;         /* +0x154 g_materialTable's (-1) */
    void      **excluded;           /* +0x158 objects not to draw it on */
    s32         excludedCount;      /* +0x15c */
    DmaTag     *constants;          /* +0x160 its camera's frame constants */
    u8          pad164[0xc];
} ProjectedShadow;

extern s32   g_projectedShadows;    /* 0x00408468: the shadows are drawn */
extern float g_shadowLightDistance; /* 0x00408470: a directional light's camera's */

void  ShadowCaster_Set(ShadowCaster *self, struct RenderableObject *model);     /* 0x001fa690 */
ShadowCaster *PSXShadowCaster_ctor(ShadowCaster *self, struct RenderableObject *model); /* 0x002ce580 */
ShadowCaster *ShadowCaster_dtor(ShadowCaster *self, short flag);                /* 0x002ce5b0 */
ShadowCaster *PSXShadowCaster_dtor(ShadowCaster *self, short flag);             /* 0x002ce600 */
void  PSXShadowCaster_Draw(ShadowCaster *self, struct ProjectedShadow *shadow);  /* 0x002ce660 */
void  ShadowCaster_Draw(ShadowCaster *self, struct ProjectedShadow *shadow);     /* 0x002ce7c0 */
u16   AsciiToSjisChar(u8 c);                                                    /* 0x002ce370 */
void  AsciiToSjis(const char *src, char *dst);                                  /* 0x002ce4d0 */

ShadowCamera *ShadowCamera_ctor(ShadowCamera *self, int active);                /* 0x001fa140 */
ShadowCamera *ShadowCamera_dtor(ShadowCamera *self, short flag);                /* 0x001fb790 */
int   ShadowCamera_Tick(ShadowCamera *self, float dt);                          /* 0x001fb800 */
int   ShadowCamera_HandleEvent(ShadowCamera *self, s32 a, s32 b);               /* 0x001fb810 */
int   ShadowCamera_KeyUp(ShadowCamera *self, s32 a, s32 b);                     /* 0x001fb820 */

ProjectedShadow *ProjectedShadow_ctor(ProjectedShadow *self, int active);      /* 0x001fa180 */
ProjectedShadow *ProjectedShadow_dtor(ProjectedShadow *self, short flag);       /* 0x001fa2c0 */
void  ProjectedShadow_SetScale(ProjectedShadow *self, float scale);             /* 0x001fa420 */
ProjectedShadow *ProjectedShadow_Load(ProjectedShadow *self, const char *material); /* 0x001fa430 */
void  ProjectedShadow_AddCaster(ProjectedShadow *self, struct RenderableObject *model,
                                s32 lod);                                       /* 0x001fa510 */
void  ProjectedShadow_RemoveCaster(ProjectedShadow *self, struct RenderableObject *model); /* 0x001fa6a0 */
void  ProjectedShadow_ClearCasters(ProjectedShadow *self);                      /* 0x001fa770 */
void  ProjectedShadow_AddReceiver(ProjectedShadow *self, struct ShadowReceiver *r); /* 0x001fa780 */
int   ProjectedShadow_SetLight(ProjectedShadow *self, Vec4 *pos, Vec4 *dir, s32 type); /* 0x001fa840 */
int   ProjectedShadow_PrepareGeom(ProjectedShadow *self);                       /* 0x001faa90 */
int   ProjectedShadow_Fit(ProjectedShadow *self);                               /* 0x001fad20 */
int   ProjectedShadow_Render3D(ProjectedShadow *self);                          /* 0x001fb630 */
int   ProjectedShadow_Accepts(ProjectedShadow *self, void *object);             /* 0x001fb710 */
int   ProjectedShadow_KeyDown(ProjectedShadow *self, s32 a, s32 b);             /* 0x001fb770 */

#endif /* CURATED_PROJECTED_SHADOW_H */
