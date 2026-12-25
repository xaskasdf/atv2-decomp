/* water.h - the water surface: Water (TU Water.cpp, vtable 0x4539b0 :
 * SearchableGameObject, 0x250 B; not curated yet, only the fields its
 * subclass uses are named) and PSXWater (TU PSXWater.cpp, vtable 0x4534c0,
 * 0x450 B), which simulates the waves on the EE (MMI) and draws the
 * surface with a VU1 microprogram.
 */
#ifndef CURATED_WATER_H
#define CURATED_WATER_H

#include "curated/psx_render.h"         /* GameObject, Vec4, Mat44, DmaTag, PSXTexMap,
                                           PSXSurfaceGeometry, PSXSurfaceShaderInstance */

/* the cell of the wave simulation: 8 points of a row (0x40 B). west and
   east are the neighbours' heights, written by the step that made the
   cell and read by the next one */
typedef struct WaterCell {
    s16         h[8];               /* +0x00 height, -127..127 */
    s16         west[8];            /* +0x10 h of the point to the left */
    s16         east[8];            /* +0x20 h of the point to the right */
    s16         vel[8];             /* +0x30 velocity, -16000..16000 */
} WaterCell;

/* a layer of waves (0x50 B, Water.layers[]): two simulation buffers of
   size x cells cells, and the normal map built from them */
typedef struct WaterLayer {
    float       scale;              /* +0x00 world units a point */
    float       invScale;           /* +0x04 */
    u8          pad08[8];
    Vec4        pos;                /* +0x10 the grid's origin, follows target in 8-point steps */
    Vec4        target;             /* +0x20 */
    s32         index;              /* +0x30 the buffer holding the current state */
    PSXTexMap  *normals;            /* +0x34 128 x 128, 32-bit: height, x and z slopes */
    PSXTexMap  *tex2;               /* +0x38 */
    WaterCell  *buf[2];             /* +0x3c */
    u8          pad44[0xc];
} WaterLayer;

/* GifTag: psx_render.h */


typedef struct Water {
    GameObject  base;               /* +0x000 */
    u8          search[8];          /* +0x030 SearchableObject (flags +0x33) */
    float       level;              /* +0x038 "WaterBaseHeight", swelling (PSXWater Tick) */
    WaterLayer *layers;             /* +0x03c new[] */
    WaterLayer *firstLayer;         /* +0x040 */
    WaterLayer *lastLayer;          /* +0x044 */
    s32         layerCount;         /* +0x048 */
    PSXTexMap  *field_4c;           /* +0x04c released by the dtor */
    u8         *heightPixels;       /* +0x050 layer 0's height map texels (Init) */
    u8         *basePixels;         /* +0x054 the displacement's base texture texels */
    float       baseOpacity;        /* +0x058 "BaseOpacity" (32) */
    float       maxOpacity;         /* +0x05c "MaxOpacity" (64) */
    s32         poolCount;          /* +0x060 "NumPools" */
    u8        **pools;              /* +0x064 NULL-terminated: the pools' models (GameObject at
                                       +8) */
    s32         poolMats[2];        /* +0x068 g_materialTable ids, "WaterObjectRender<n>" */
    s32         poolMats2[2];       /* +0x070 ... the next n */
    s32         waveCount;          /* +0x078 "NumSignatureWaves", then the waves made */
    s32         modeCount[6];       /* +0x07c signature waves of each mode */
    s32         modeLayers[6];      /* +0x094 ... their layers (two when animated) */
    u8          padAC[0x18];
    s32         rowWords;           /* +0x0c4 layer 0's height map pitch / 4 */
    s32         baseRes;            /* +0x0c8 texels a row of the base texture */
    s32         size;               /* +0x0cc points a row and rows (cells * 8) */
    s32         cells;              /* +0x0d0 WaterCells a row */
    float       halfSize;           /* +0x0d4 */
    float       baseScale;          /* +0x0d8 baseRes / g_waterWorldSize */
    u8          padDC[4];
    u8         *field_e0;           /* +0x0e0 the WaterDisplacement (SetDisplacement):
                                       +0x34 its base texture, +0xa0, +0xa8: x, z */
    struct SignatureWave **waves;   /* +0x0e4 NULL-terminated */
    u8          padE8[8];
    Vec4        field_f0;           /* +0x0f0 */
    Vec4        field_100;          /* +0x100 */
    Vec4        field_110;          /* +0x110 */
    s32         zoneCount;          /* +0x120 "NumZones" (16) */
    s32        *zoneSees;           /* +0x124 a zone's "SeesWater" */
    s32         visible;            /* +0x128 the camera's zone sees water (PrepareGeom) */
    char        path[0x100];        /* +0x12c the file Load read */
    s32         baseDisplacement;   /* +0x22c "EnableBaseDisplacement" */
    float       scale;              /* +0x230 */
    float       scale2;             /* +0x234 */
    s32         baseBits;           /* +0x238 bits a texel of the base texture */
    PSXSurfaceGeometry *geometry;   /* +0x23c new[] one a zone ("ShaderName") */
    PSXSurfaceShaderInstance *shader; /* +0x240 the camera's zone's (PrepareGeom) */
    u8          pad244[0xc];
} Water;

typedef struct PSXWater {
    Water       water;              /* +0x000 */
    s32         strips;             /* +0x250 (int)(scale * 3 + 0.5) */
    s32         strips2;            /* +0x254 */
    s32         stripLen;           /* +0x258 (int)(scale * 111 + 0.5) * 3 + 1 */
    s32         stripLen2;          /* +0x25c */
    s32         field_260;          /* +0x260 strips * 20 */
    s32         field_264;          /* +0x264 */
    s32         field_268;          /* +0x268 */
    u8          pad26c[4];
    /* the VU1 constants, 0x13 qwords sent by constTag */
    u32         vif[4];             /* +0x270 FLUSH, BASE 0, OFFSET 0, UNPACK V4-32 0x13 to 0x3a */
    Mat44       view;               /* +0x280 the camera's (+0x260) */
    float       vuWave[8];          /* +0x2c0 wave and waveScroll */
    Vec4        cameraPos;          /* +0x2e0 */
    Vec4        vuScale;            /* +0x2f0 -2 / vertsPerStrip, 256, -min * k, k = 255 /
                                       (max - min) */
    Vec4        heightConst;        /* +0x300 vertsPerStrip, base opacity, opacity range */
    GifTag      vuTags[3];          /* +0x310 stripTag, lastStripTag, endTag */
    Vec4        field_340;          /* +0x340 Water.field_100 */
    Vec4        field_350;          /* +0x350 Water.field_f0 */
    Vec4        field_360;          /* +0x360 Water.field_110 */
    u32         colors[8];          /* +0x370 "EnvColorRed".. */
    Vec4        fog;                /* +0x390 0, 1 - k, k / camera +0x324, 1 */
    Vec4        scroll;             /* +0x3a0 */
    /* the GIF tags the microprogram sends */
    GifTag      stripTag;           /* +0x3b0 TRISTRIP, ST RGBAQ XYZF2, 40 loops */
    GifTag      lastStripTag;       /* +0x3c0 the same in context 2, EOP */
    GifTag      adTag;              /* +0x3d0 A+D x4 */
    GifTag      endTag;             /* +0x3e0 EOP */
    u8         *verts;              /* +0x3f0 the VU1 vertex data */
    u8          pad3f4[0xc];
    DmaTag      vertexTag;          /* +0x400 REF to verts */
    DmaTag      constTag;           /* +0x410 REF to the VU1 constants */
    float       wave[4];            /* +0x420 [1]: g_waveAmplitudeMax */
    float       waveScroll;         /* +0x430 -0.031 x g_waveAmplitudeMax */
    s32         waveStrips;         /* +0x434 */
    float       pad438[2];
    s32         vertsPerStrip;      /* +0x440 stripLen */
    s32         stripQwc;           /* +0x444 vertsPerStrip * 18 */
    u8          pad448[8];
} PSXWater;

Water    *Water_ctor(Water *self, int active);                                  /* 0x00198170 */
Water    *Water_dtor(Water *self, short flag);                                  /* 0x00198310 */
Water    *Water_Init(Water *self, const char *path, void *arg2, s32 layers, s32 size, s32 arg5,
                     float arg6, float scale);                                  /* 0x001985d0 */
void      Water_SetDisplacement(Water *self, struct WaterDisplacement *disp);   /* 0x0019a240 */

PSXWater *PSXWater_ctor(PSXWater *self, int active);                            /* 0x00187a10 */
PSXWater *PSXWater_dtor(PSXWater *self, short flag);                            /* 0x00187b20 */

/* WaterDisplacement (TU WaterDisplacement, no asserts; vtable 0x453720 :
   GameObject, 0xf0 B): the base of PSXWaterDisplacement. Its animated
   displacement objects tick with it; PrepareGeom prepares them with the
   camera's far plane and field of view widened. ClipFrustum finds where
   the camera frustum meets the water plane (the quad drawn). */
typedef struct WaterDisplacement {
    GameObject  base;               /* +0x00 */
    s32         field_30;           /* +0x30 Init */
    s32         field_34;           /* +0x34 */
    u8         *field_38;           /* +0x38 +0x38: the far plane PrepareGeom uses */
    s32         field_3c[4];        /* +0x3c */
    float       time;               /* +0x4c */
    float       blend;              /* +0x50 fmod(time * rate, 1) */
    float       blend2;             /* +0x54 1 - blend */
    GameObject **items;             /* +0x58 NULL-terminated */
    GameObject **prepared;          /* +0x5c NULL-terminated */
    u8        **field_60;           /* +0x60 NULL-terminated, prepared through their +0x168
                                       vtable's slot 0xb4 */
    s32         field_64;           /* +0x64 Init */
    u8          pad68[8];
    Vec4        side;               /* +0x70 the camera's side vector, level (Render3D) */
    Vec4        up;                 /* +0x80 its up vector, square to side and the view */
    Vec4        quad[4];            /* +0x90 where the frustum meets the water */
    Vec4        savedCam1a0;        /* +0xd0 the camera's +0x1a0, restored by
                                       PSXWaterDisplacement */
    float       savedCam1e4;        /* +0xe0 */
    float       savedFov;           /* +0xe4 */
    float       savedAspect;        /* +0xe8 */
    float       savedCam1ec;        /* +0xec */
} WaterDisplacement;

WaterDisplacement *WaterDisplacement_ctor(WaterDisplacement *self);              /* 0x0018d650 */
WaterDisplacement *WaterDisplacement_dtor(WaterDisplacement *self, short flag);  /* 0x0018d6f0 */

/* SignatureWave (TU SignatureWave, no asserts, 0x30a9c0-0x30b03f; vtable
   0x45fa10 : GameObject, 0x100 B): a wave pattern, an animated tiled
   texture of heights (frames, blended) drifting over an area of the
   water. Water.cpp makes them (PSXSignatureWave) and WaterDisplacement
   ticks them; mode 0 waves displace the water (PSXWaterDisplacement
   Sample) */
typedef struct SignatureWave {
    GameObject  base;               /* +0x00 */
    struct PSXTexMap **textures;    /* +0x30 the frames (PSXSignatureWave_Load) */
    u32         res;                /* +0x34 texels a row (1 until Load) */
    s32         rowStride;          /* +0x38 bytes a row (Tick) */
    s32         colStride;          /* +0x3c bytes a texel */
    float       sizeX;              /* +0x40 the area the texture covers (tiled) */
    float       sizeZ;              /* +0x44 */
    float       scaleX;             /* +0x48 1 / sizeX */
    float       scaleZ;             /* +0x4c */
    float       weight2;            /* +0x50 SetWeights */
    float       weight;             /* +0x54 1 / the waves of its mode: mode 3's alpha */
    u32         frames;             /* +0x58 */
    u32         frame0;             /* +0x5c the frame shown and the next */
    u32         frame1;             /* +0x60 */
    float       blend;              /* +0x64 frame0's weight */
    u8         *pixels0;            /* +0x68 frame0's texels (Tick) */
    u8         *pixels1;            /* +0x6c */
    Vec4        pos;                /* +0x70 */
    Vec4        halfSize;           /* +0x80 half widthX, widthZ */
    float       scrollX;            /* +0x90 the drift, within the size */
    float       scrollZ;            /* +0x94 */
    float       speedX;             /* +0x98 a second (over res after Load) */
    float       speedZ;             /* +0x9c */
    float       originX;            /* +0xa0 pos + scroll (Draw) */
    float       originZ;            /* +0xa4 */
    float       tileX;              /* +0xa8 "tileX" */
    float       tileZ;              /* +0xac */
    s32         bounded;            /* +0xb0 !unbounded */
    s32         unbounded;          /* +0xb4 tiled over all the water (else over its area) */
    s32         mode;               /* +0xb8 0: displaces the water, its alpha over the
                                       largest amplitude; 1, 2; 3: off (unless
                                       g_signatureWavesAll) */
    u8          padBC[4];
    Vec4        uvScale;            /* +0xc0 256 / sizeX, -256 / sizeZ, 1, 1 */
    const Vec4 *corners[4];         /* +0xd0 the displacement's quad (Draw) */
    s32         physicsType;        /* +0xe0 "PhysicsType" (Sample hands it on) */
    s32         packet;             /* +0xe4 PSXSignatureWave: packets used this frame */
    float       amplitude;          /* +0xe8 */
    s32         additive;           /* +0xec 1: raises the water (else lowers it) */
    float       time;               /* +0xf0 */
    float       rate;               /* +0xf4 frames a second (0: frame 0 alone) */
    s32         lodK;               /* +0xf8 "MipMapK": TEX1.K */
    float       lodBias;            /* +0xfc "LodBias" */
} SignatureWave;

/* PSXSignatureWave (TU PSXSignatureWave.cpp, vtable 0x453930 :
   SignatureWave, 0x110 B): drawn into PSXWaterDisplacement's viewports
   with VU1 packets, six of each a frame */
typedef struct PSXSignatureWave {
    SignatureWave base;             /* +0x000 */
    u8         *texPackets;         /* +0x100 6 x 0xd0: TEX0, TEXFLUSH, TEX1, TEXA, TEST,
                                       ZBUF, CLAMP, ALPHA, MIPTBP1, MIPTBP2 */
    u8         *quadPackets;        /* +0x104 6 x 0xf0: a strip of 4 (ST, RGBAQ, XYZF2) */
    u8          pad108[8];
} PSXSignatureWave;

extern s32   g_signatureWavesAll;               /* 0x00408b58: 1, mode 3 waves too */
extern float g_waveAmplitudeMax;                /* 0x004b7d30 the largest mode 0 amplitude
                                                   (or WakeScale x 16) */

/* a wake (0x14 B) */
typedef struct WaterWake {
    float       x;                  /* +0x00 */
    float       z;                  /* +0x04 */
    float       size;               /* +0x08 */
    float       field_c;            /* +0x0c */
    float       time;               /* +0x10 g_waterTime when made */
} WaterWake;

#define WATER_MAX_WAKES     50

/* PSXWaterDisplacement (TU PSXWaterDisplacement.cpp, vtable 0x4537a0 :
   WaterDisplacement, 0x360 B): the displacement drawn into the water's
   height map with VU1 packets (viewports into the Z buffer's VRAM, the
   wakes, local copies of the frame) */
typedef struct PSXWaterDisplacement {
    WaterDisplacement base;         /* +0x000 */
    s32         layer;              /* +0x0f0 the water layer drawn (-1): Render3D steps it
                                       while CFG_FRAME_SLOT rises, 0 when it wraps */
    s32         lastSlot;           /* +0x0f4 CFG_FRAME_SLOT at the last Render3D */
    u8          padf8[8];
    DmaRenderItem item100;          /* +0x100 */
    DmaRenderItem item130;          /* +0x130 */
    DmaRenderItem items160[2];      /* +0x160 */
    DmaRenderItem *quads;           /* +0x1c0 new[] (count * 4) */
    u8         *clearPacket;        /* +0x1c4 PSXWaterDisplacement_BuildClearPacket */
    u8          pad1c8[4];
    u32         count;              /* +0x1cc layers (Load) */
    s32         viewportCount;      /* +0x1d0 viewport packets used */
    s32         viewport;           /* +0x1d4 the preset set */
    s32         savedViewport[4];   /* +0x1d8 the camera's x, y, w, h (Render3D) */
    PSXTexMap  *wakeTex;            /* +0x1e8 "wakeAdditive.tga" */
    WaterWake  *wakes;              /* +0x1ec new[] WATER_MAX_WAKES */
    DmaRenderItem *wakeItems;       /* +0x1f0 new[] WATER_MAX_WAKES */
    u32         wakeCount;          /* +0x1f4 */
    char        wakePath[0x100];    /* +0x1f8 */
    s32         texPacketsUsed;     /* +0x2f8 packets31c used this frame */
    u8          pad2fc[4];
    GifTag      stripTag;           /* +0x300 */
    u8         *viewportPackets;    /* +0x310 20 x 0x50 */
    u8         *screenPacket;       /* +0x314 0x140 */
    u8         *packets318;         /* +0x318 2 x 0xf0 */
    u8         *packets31c;         /* +0x31c 4 x 0xa0: TEX0 (+0x20) set and sent */
    u8         *copyPackets[4];     /* +0x320 per layer: strips x 0x160 */
    DmaRenderItem *item330;         /* +0x330 */
    u32         shaderA[4];         /* +0x334 per layer, a shader's +0x5c */
    u32         shaderB[4];         /* +0x344 */
    u8          pad354[0xc];
} PSXWaterDisplacement;

/* the colour and viewport preset a signature wave of each mode is drawn
   with (PSXWaterDisplacement.cpp) */
extern const u32 *g_waveColors[6];               /* 0x00404f00 */
extern s32   g_waveViewports[6];                /* 0x00404ee0 */

PSXWaterDisplacement *PSXWaterDisplacement_ctor(PSXWaterDisplacement *self);   /* 0x0018e910 */
PSXWaterDisplacement *PSXWaterDisplacement_dtor(PSXWaterDisplacement *self,
                                                short flag);                   /* 0x0018ec80 */

extern char  g_dataDir[];                       /* 0x00408120 "tracks\<track>\" */

/* trigger actions (data: an emitter): on entering reset, started and
   activated; stopped and deactivated */
void  WaterAction_Show(void *other, void *trigger, void *data, int entering);      /* 0x0019a3c0 */
void  WaterAction_Hide(void *other, void *trigger, void *data, int entering);      /* 0x0019a420 */

#endif
