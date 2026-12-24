/* Water.cpp - curated reconstruction of TU "Water.cpp" (0x198170-0x19a46f,
 * asserts at 0x4210e0): Water (vtable 0x4539b0 : SearchableGameObject,
 * 0x250 B; see curated/water.h), the base of PSXWater. PSXSignatureWave.cpp
 * ends before it; the ParticleEmitter TU follows at 0x19a470.
 *
 * The water of a track: layers of simulated waves (PSXWater steps and
 * draws them), signature waves and pools, a base displacement texture and
 * the zones that see it, all read from the track's water file (Load). The
 * height at a point (GetHeight) sums the layers' waves, the base texture
 * and the WaterDisplacement's animations.
 *
 * Part 1: everything but Init (0x1985d0) and Load (0x198ca0). Part 2: Init.
 * Part 3: Load.
 *
 * Checked against the disassembly.
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/water.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/quadtree.h"                  /* g_visibilityQuadTree */
#include "curated/physics_object.h"            /* SoultreeNode, MODEL_VPTR2 */
#include "curated/psx_file_io.h"       /* SplitPath */
#include "curated/vec4_make.h"
#include "curated/v4.h"

extern GameObject *SearchableGameObject_ctor(GameObject *self, int active);     /* FUN_001c7760 */
extern s32   NamedTable_Find(NamedTable *t, const char *name, s32 flag);        /* FUN_001ae660 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern int   GameObject_PrepareGeom(GameObject *self);                          /* 0x00106240 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern s32   Tex_LayoutBits(s32 layout);                                        /* 0x0016bdc0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_dtor(PSXSurfaceGeometry *self, short flag); /* 0x001bd180 */

extern char  g_trackName[];                     /* 0x00408230 */
extern float g_waterBaseHeight;                 /* 0x00497630 (PSXWater.cpp) */
extern PSXWater *g_water;                       /* below */
extern float g_wakeScale;
extern float g_waterHeightRange;
extern float g_poolDepth;
extern float g_waterWorldSize;
extern s32   g_renderInfinitePlane;             /* 0x00404ec0 "RenderInfinitePlane" (1) */

/* the switches and wake settings (the file's "Wake Froth" section sets
   the last two) */
s32   g_waterRenderEnabled = 1;                 /* 0x00404f28 */
s32   g_waterSimEnabled = 1;                    /* 0x00404f30 */
static float s_disturbScale = 2000.0f;          /* 0x00404f38 */
float g_wakeTexCoordScale = 0.1f;               /* 0x00404f40 "TexCoordScale" */
float g_wakeMinSpeed = 0.005f;                  /* 0x00404f48 "MinForce" (0.25) */

static const char kFile[] = "Water.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
float g_waterTime;                                  /* 0x00497b08 */

#define TEX_RELEASE(t)          PSXTEXMAP_CALL(t, 0x10, void (*)(PSXTexMap *))(t)
#define GO_CALL(o, slot)        VIRTUAL_CALL((o), vptr, (slot), void (*)(GameObject *))(o)
#define CAM_ZONE(cam)           (*(s32 *)(*(u8 **)((u8 *)(cam) + 0x38) + 0x48))
#define GET_PIXELS(t, pitch, a3) \
    PSXTEXMAP_CALL(t, PSXTEXMAP_SLOT_GET_PIXELS, void *(*)(PSXTexMap *, s32, s64 *, s32))(t, 0, \
                                                                                   (pitch), (a3))
#define UNLOCK(t)               PSXTEXMAP_CALL(t, PSXTEXMAP_SLOT_UNLOCK, int (*)(PSXTexMap *, s32))(t, 0)
#define DISP_SAMPLE(d, type, x, z)  VIRTUAL_CALL_AT(8, 0x7c, float (*)(void *, s32 *, float, float))((d), (type),  (x), (z))

/* the vector default constructor: VU0 vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x00198170 (416 B) the data directory set to "tracks\<track>" */
Water *Water_ctor(Water *volatile self, int active)
{
    s32 i;

    SearchableGameObject_ctor(&self->base, active);
    self->base.vptr = Water_vtable;
    Vec4_Default(&self->field_f0);
    Vec4_Default(&self->field_100);
    Vec4_Default(&self->field_110);
    BIT_OF(self->search[3], 0, 0) = 1;
    BIT_OF(self->search[3], 0, 1) = 1;
    self->layers = NULL;
    self->firstLayer = NULL;
    self->lastLayer = NULL;
    self->basePixels = NULL;
    self->field_4c = NULL;
    self->waves = NULL;
    self->geometry = NULL;
    self->zoneSees = NULL;
    self->layerCount = 0;
    self->pools = NULL;
    for (i = 0; i < 2; i++) {
        self->poolMats[i] = -1;
        self->poolMats2[i] = -1;
    }
    for (i = 0; i < 6; i++) {
        self->modeCount[i] = 0;
        self->modeLayers[i] = 0;
    }
    self->waveCount = 0;
    self->baseBits = 0;
    self->scale = 1.0f;
    self->scale2 = 1.0f;
    snprintf(g_dataDir, 0x104, "%s%s", "tracks\\", g_trackName);
    return self;
}

/* 0x00198310 (692 B) vtable slot 0: the layers (their two maps given back
   to the texture table, their buffers), the waves, the pools, the pool
   materials and the zones' geometry; g_water cleared */
Water *Water_dtor(Water *self, short flag)
{
    WaterLayer *l;
    u8        **p;
    s32         i;

    if (self != NULL) {
        self->base.vptr = Water_vtable;
        if (self->layers != NULL) {
            for (i = 0; i < self->layerCount; i++) {
                l = &self->layers[i];
                TextureTable_Release(g_textureTable,
                                     NamedTable_Find(g_textureTable, l->tex2->name, 1));
                TextureTable_Release(g_textureTable,
                                     NamedTable_Find(g_textureTable, self->layers[i].normals->name, 1));
                if (self->layers[i].buf[0] != NULL)
                    Mem_Free(self->layers[i].buf[0], kFile, 154);
                if (self->layers[i].buf[1] != NULL)
                    Mem_Free(self->layers[i].buf[1], kFile, 157);
            }
            if (self->layers != NULL)
                Mem_FreeUntagged((u8 *)self->layers - 0x10);    /* delete[] */
            self->layers = NULL;
        }
        if (self->field_4c != NULL)
            TEX_RELEASE(self->field_4c);
        if (self->waves != NULL) {
            s32 j;

            for (j = 0; j < self->waveCount; j++) {
                GO_CALL(&self->waves[j]->base, 0x10);           /* slot 2: released */
                self->waves[j] = NULL;
            }
            Mem_FreeUntagged(self->waves);
            self->waves = NULL;
        }
        p = self->pools;
        if (p != NULL) {
            /* the pool's GameObject sits 8 bytes into its model */
            while (*(void **)p != NULL) {
                GameObject *g = (GameObject *)(*p++ + 8);

                GO_CALL(g, 0x10);
            }
            Mem_FreeUntagged(self->pools);
            self->pools = NULL;
        }
        for (i = 0; i < 2; i++) {
            if (self->poolMats[i] != -1)
                NamedTable_Release(g_materialTable, self->poolMats[i]);
            if (self->poolMats2[i] != -1)
                NamedTable_Release(g_materialTable, self->poolMats2[i]);
        }
        if (self->zoneSees != NULL)
            Mem_FreeUntagged(self->zoneSees);
        if (self->geometry != NULL)
            __destroy_new_array(self->geometry, (void *)PSXSurfaceGeometry_dtor);
        g_water = NULL;
        if (self != NULL) {                                     /* SearchableGameObject's */
            self->base.vptr = SearchableGameObject_vtable;
            GameObject_dtor(&self->base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00198c80 (32 B) */
WaterLayer *WaterLayer_ctor(WaterLayer *self)
{
    Vec4_Default(&self->pos);
    Vec4_Default(&self->target);
    return self;
}

/* 0x00199bf0 (220 B) vtable slot 14: whether the camera's zone sees the
   water, and the zone's shader (its material's LOD clamped) */
int Water_PrepareGeom(Water *self)
{
    static u32 s_unused = 0xffffffff;                       /* 0x00497b40, guarded */
    PSXSurfaceMaterial *mat;
    s32 zone;

    (void)s_unused;
    zone = CAM_ZONE(g_renderer->camera);
    if (self->zoneSees[zone] == 0)
        {
        self->visible = 0;
    }
    else
        {
        self->visible = 1;
        mat = (PSXSurfaceMaterial *)g_materialTable->entries[self->geometry[zone].materialId].object;
        SurfaceMaterial_ClampLod(mat);
        self->shader = ((PSXSurfaceShaderInstance **)((u8 *)g_surfaceShaderList +
                                                      0xc))[*(s32 *)((u8 *)mat + 0xdc)];
    }
    return GameObject_PrepareGeom(&self->base);
}

/* 0x00199cd0 (676 B) pos->y set to the water's height at pos: the layers'
   waves (with the simulation on), the base texture and the
   displacement's animations (physicsType: theirs), over the base height (the
   level without a base texture). Off the base texture and not
   RenderInfinitePlane: 0. With force, or more than PoolDepth above pos,
   the level. */
void Water_GetHeight(Water *self, Vec4 *pos, s32 *physicsType, s32 force)
{
    float       x = pos->x, z = pos->z, wave = 0.0f, base, h;
    s32 u;
    s32 v;
    s32 i;
    WaterLayer *l;
    s32 c;
    s32 hx;
    s32 hz;

    if (g_waterSimEnabled) {
        for (i = 0; i < self->layerCount; i++) {
            l = &self->layers[i];
            u = (s32)(l->invScale * (x - l->pos.x));
            v = (s32)(l->invScale * (z - l->pos.z));
            if (u >= 0 && u < self->size && v >= 0 && v < self->size) {
                c = u >> 3;
                wave = wave + g_wakeScale *
                                  (float)l->buf[l->index][v * self->cells + c].h[u - c * 8];
            }
        }
    }
    if (self->basePixels != NULL) {
        hx = (s32)(x * self->baseScale) % self->baseRes;
        hz = (s32)(z * self->baseScale) % self->baseRes;
        base = g_waterHeightRange *
               (float)self->basePixels[self->baseBits * (hx + hz * self->baseRes) >> 3];
    } else {
        base = 0.0f;
    }
    if (!g_renderInfinitePlane && base == 0.0f) {
        pos->y = 0.0f;
        return;
    }
    h = DISP_SAMPLE(self->field_e0, physicsType, x, z);
    h = 0.00024414062f * (h + (wave + base));
    if (base == 0.0f)
        h = h + self->level;
    else
        h = h + g_waterBaseHeight;
    if (force != 0 || !(h - pos->y <= g_poolDepth))
        pos->y = self->level;
    else
        pos->y = h;
}

/* 0x00199f80 (696 B) a push of amount (-1 .. 1, times 2000) into every
   layer's wave speeds at pos, shared out over the four points around it
   (inside a margin of the grid) */
void Water_Disturb(Water *self, const Vec4 *pos, float amount)
{
    WaterLayer *l;
    s32         i;
    s32         j;
    WaterCell  *c;
    Vec4 p, g, o;
    VEC4_COPY_CTOR(&p, pos);
    float       a, cc, b, d, k, gx, gz, fx, fz;
    s32         u, v, q;

    Vec4_Default(&g);
    Vec4_Default(&o);
    i = 0;
    do {
        l = &self->layers[i];
        o = l->pos;
        g = Vec4Scaled(Vec4Diff(p, o), l->invScale);
        u = (s32)g.x;
        v = (s32)g.z;
        if (u >= 8 && u < self->size - 10 && v >= 9 && v < self->size - 10) {
            fx = g.x - (float)u;
            fz = g.z - (float)v;
            a = fx * fz;
            gx = 1.0f - fx;
            gz = 1.0f - fz;
            b = fx * gz;
            cc = gx * fz;
            d = gx * gz;
            k = s_disturbScale * FMIN(1.0f, FMAX(amount, -1.0f));
            q = u >> 3;
            j = u - (q << 3);
            c = (WaterCell *)((u32)l->buf[l->index] + v * self->cells * 64) + q;
            { s64 dv = (s32)(a * k) << 3; c->vel[j] += dv; }
            if (j < 7) {
                { s64 dv = (s32)(cc * k) << 3; c->vel[j + 1] += dv; }
                c += self->cells;
                { s64 dv = (s32)(b * k) << 3; c->vel[j] += dv; }
                { s64 dv = (s32)(d * k) << 3; c->vel[j + 1] += dv; }
            } else {
                c++;
                { s64 dv = (s32)(cc * k) << 3; c->vel[0] += dv; }
                c += self->cells;
                { s64 dv = (s32)(d * k) << 3; c->vel[0] += dv; }
                c--;
                { s64 dv = (s32)(b * k) << 3; c->vel[7] += dv; }
            }
        }
        i++;
    } while (l < self->lastLayer);
}

/* 0x0019a240 (180 B) the WaterDisplacement; its base texture's texels
   (locked, its pitch) give the base heights */
void Water_SetDisplacement(Water *self, WaterDisplacement *disp)
{
    PSXTexMap *t;
    s64        pitch;

    self->field_e0 = (u8 *)disp;
    t = (PSXTexMap *)disp->field_34;
    if (t == NULL)
        return;
    self->basePixels = (u8 *)GET_PIXELS(t, &pitch, 0x10);
    self->baseBits = Tex_LayoutBits(((PSXTexMap *)disp->field_34)->format);
    self->baseRes = ((s32)pitch << 3) / self->baseBits;
    self->baseScale = (float)self->baseRes / g_waterWorldSize;
    UNLOCK((PSXTexMap *)disp->field_34);
}

/* 0x0019a300 (76 B) vtable slot 12: nothing while paused or simulating
   (PSXWater steps it); else the base's. 1 */
int Water_Tick(Water *self, float dt)
{
    if (GAMECFG_S32(CFG_PAUSED))
        return 1;
    if (g_waterSimEnabled)
        return 1;
    return GameObject_Tick(&self->base, dt);
}

/* 0x0019a350 (8 B) vtable slot 23: the base's (a tail call) */
int Water_KeyDown(Water *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x0019a360 (8 B) MemoryCard's (PSXMemoryCard's base, no members) empty
   constructor */
void *MemoryCard_ctor(void *self)
{
    return self;
}

/* 0x0019a370 (68 B) its destructor */
void *MemoryCard_dtor(void *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* 0x0019a3c0 (84 B) a trigger action (in the tables at 0x23f500): on
   entering, obj's slots 0x88, 0x80 and Activate */
void WaterAction_Show(void *other, void *trigger, void *data, int entering)
{
    (void)other;
    (void)trigger;
    if (entering != 0) {
        GameObject *obj = (GameObject *)data;

        GO_CALL(obj, 0x88);
        GO_CALL(obj, 0x80);
        GO_CALL(obj, 0x20);
    }
}

/* 0x0019a420 (68 B) on entering, obj's slot 0x84 and Deactivate */
void WaterAction_Hide(void *other, void *trigger, void *data, int entering)
{
    (void)other;
    (void)trigger;
    if (entering != 0) {
        GameObject *obj = (GameObject *)data;

        GO_CALL(obj, 0x84);
        GO_CALL(obj, 0x18);
    }
}

/* --------------------------------------------------------------- part 2 */

extern PSXTexMap *PSXTexMap_ctor(PSXTexMap *self, s32 add);                     /* 0x00159910 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */

int Water_Load(Water *self, const char *path);

/* the vector header's origin (static initializer 0x0044da70; its X, Y and
   Z axes follow, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497a90 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00497aa0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00497ab0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00497ac0 (not used) */

/* Water slot 28 (PSXWater's): a layer set up */
#define WATER_SLOT_INIT_LAYER   0x78
/* VisibilityQuadTree slots: the node holding a box, and an object placed
   in it */
#define VQT_SLOT_FIND           0x20
#define VQT_SLOT_INSERT         0x24

/* a layer's map: a 128 x 128 8888 texture "<dataDir>Sigs\<fmt><n>" given
   to the texture table, its LODs kept at 9 (written out twice, the
   layer's field reread at each use) */
#define WATER_MAKE_MAP(dst, fmt, n, line, tf) \
    do { \
        void *mem; \
        s32   id; \
        PSXTexMap *t; \
        mem = Mem_New(0x280, kFile, line); \
        if (mem != NULL) \
            mem = (void *)PSXTexMap_ctor((PSXTexMap *)mem, 1); \
        (dst) = (PSXTexMap *)mem; \
        ((VCall9<OFFSET_OF(PSXTexMap, vtbl), (PSXTEXMAP_SLOT_CREATE - 8) / 4, int, void *, s32, s32, s32, s32, s32, s32, u32, void *> *)(dst))->call(NULL, 0x80, 0x80, 0x80, 0x80, (tf), (tf), 0, NULL); \
        snprintf((dst)->name, 0x80, fmt, g_dataDir, n); \
        id = NAMEDTABLE_LOAD(g_textureTable, (dst)->name, (dst)); \
        NAMEDTABLE_ACQUIRE(g_textureTable, id, (dst)->flags); \
        t = (dst); \
        if (!(9.0f <= t->lodMin)) \
            t->lodMin = 9.0f; \
        if (9.0f < t->lodMax || !(t->lodMax <= t->lodMin)) \
            t->lodMax = 9.0f; \
    } while (0)

/* 0x001985d0 (1712 B) vtable slot 27: layers layers (size points a side,
   rounded down to whole cells) after the file at path (Load; NULL when it
   fails): each with its two wave buffers, height and froth maps and the
   subclass's set-up (slot 28: the origin, layerArg); the textures and materials of
   the file's "Sigs" directory loaded; g_water set; placed in the
   visibility quadtree over the world's middle */
Water *Water_Init(Water *self, const char *path, void *arg2, s32 layers, s32 size, s32 arg5,
                  float layerArg, float scale)
{
    char       dir[0x110], saved[0x110];
    Vec4       lo, hi;
    s64        pitch;
    void      *node;
    s32        i, fmt, cells, n;
    float      depth;

    (void)arg2;
    (void)arg5;
    self->scale = scale;
    self->scale2 = scale;
    self->layerCount = layers;
    self->layers = (WaterLayer *)__construct_new_array(Mem_Alloc(layers * 0x50 + 0x10, kFile, 233),
                                                       (void *)WaterLayer_ctor, NULL, 0x50,
                                                       layers);
    GameObject_Self(&self->base);
    if (!Water_Load(self, path))
        return NULL;
    fmt = TEXFMT_8888;
    self->cells = size / 8;
    self->size = self->cells * 8;
    cells = self->cells;
    self->halfSize = 0.5f * (float)self->size;
    if (self->layers == NULL)
        return NULL;
    for (i = 0; i < layers; i++) {
        n = cells * self->size;
        self->layers[i].buf[0] = (WaterCell *)Mem_AllocTemp(n * 0x40, kFile, 286);
        if (self->layers[i].buf[0] == NULL)
            return NULL;
        self->layers[i].buf[1] = (WaterCell *)Mem_AllocTemp(n * 0x40, kFile, 293);
        if (self->layers[i].buf[1] == NULL)
            return NULL;
        WATER_MAKE_MAP(self->layers[i].normals, "%sSigs\\heightMap%02d", i + 1, 302, fmt);
        WATER_MAKE_MAP(self->layers[i].tex2, "%sSigs\\frothMap%02d", i + 1, 317, fmt);
        VIRTUAL_CALL(self, base.vptr, WATER_SLOT_INIT_LAYER, void (*)(Water *, WaterLayer *, const Vec4 *, float))(self, &self->layers[i], &s_origin, layerArg);
    }
    self->firstLayer = self->layers;
    self->lastLayer = &self->layers[layers - 1];
    self->heightPixels = (u8 *)GET_PIXELS(self->layers[0].normals, &pitch, 0);
    self->rowWords = (s32)pitch / 4;
    UNLOCK(self->layers[0].normals);

    /* the signature waves' textures and materials */
    SplitPath(path, NULL, dir, NULL, NULL);
    strcpy(saved, g_texturePath);
    snprintf(g_texturePath, 0x104, "%sSigs\\", dir);
    MaterialTable_LoadPending(g_materialTable);
    TextureTable_LoadPending(g_textureTable);
    strcpy(g_texturePath, saved);
    g_water = (PSXWater *)self;

    Vec4_Default(&lo);
    Vec4_Default(&hi);
    lo.x = g_visibilityQuadTree->base.sizeX / 2.0f;
    lo.y = 0.0f;
    lo.z = (depth = g_visibilityQuadTree->base.sizeZ) / 2.0f;
    hi.y = 1000.0f;
    hi.x = lo.x;
    hi.z = lo.z;
    node = VIRTUAL_CALL_AT(8, VQT_SLOT_FIND, void *(*)(void *, Vec4 *, Vec4 *, s32))(g_visibilityQuadTree, &lo, &hi, 0);
    VIRTUAL_CALL_AT(8, VQT_SLOT_INSERT, void (*)(void *, void *, void *, Vec4 *, Vec4 *))(
        g_visibilityQuadTree, UPCASTV(0x30, self), node, &lo, &hi);
    return self;
}

/* --------------------------------------------------------------- part 3 */

typedef struct ParameterBlock { u8 opaque[0x440]; } ParameterBlock;
extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* Parameterblocks_internal_00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* Parameterblocks_internal_00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                      /* FUN_00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def, float *out); /* FUN_00142200 */
extern PSXSignatureWave *PSXSignatureWave_ctor(PSXSignatureWave *self, const Vec4 *pos, const Vec4 *v, float sizeX, float sizeZ, float speedX, float speedZ, float rotation, float tileX, float tileZ, float amplitude, u32 frames, s32 unbounded, s32 mode, s32 physicsType, s32 additive, float rate, s32 lodK, float lodBias);                  /* 0x00196eb0 */
extern int   PSXSignatureWave_Load(PSXSignatureWave *self, const char *base, const char *ext); /* 0x00197410 */
extern void  SignatureWave_SetWeights(SignatureWave *self, float weight, float weight2); /* 0x0030aca0 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void *WaterObject_ctor(void *self, int active);                          /* 0x001ad290 (WaterObject.cpp) */
extern void  SoultreeObject_SetPositionXYZ(SoultreeNode *self, float x, float y, float z); /* 0x001657b0 */
struct RenderableObject;
extern s32   RenderableObject_ReplaceMaterial(RenderableObject *self, s32 oldId,
                                              s32 newId);                       /* 0x001b3d20 */
extern float g_waterSwellHeight;                /* 0x00497620 (PSXWater.cpp) */
extern float g_waterSwellPeriod;                /* 0x00497628 (PSXWater.cpp) */
extern float g_waterAdditionalFov;              /* 0x00404eb8 (WaterDisplacement.cpp) */
extern u32   g_dat_00408360;                    /* the data the tables' entries take */

/* the water file's settings (Load) and the colours PSXWater sends: "Env"
   red, green, blue, its alpha, then "Froth"'s (static initializer 0x44da70) */
PSXWater *g_water;                              /* 0x00497ad0 */
float g_wakeScale;                              /* 0x00497ad8 "WakeScale" (10) x 16 */
float g_waterHeightRange;                       /* 0x00497ae0 "WaterHeightRange" (40) x 16 */
float g_poolDepth;                              /* 0x00497ae8 "PoolDepth" (100) */
float g_wakeAlphaRef;                           /* 0x00497af0 "AlphaReference" (40) */
float g_wakeSizeScale;                          /* 0x00497af8 "FrothScale" (0.0003) */
float g_wakeSizeBase;                           /* 0x00497b00 "FrothStartSize" (2) */
/* (1, 0, 1, 1), not used: the static initializer builds it between the settings and the colours */
static V4 s_unusedColor = V4(1.0f, 0.0f, 1.0f, 1.0f);  /* 0x00497b10 */
/* the colours are an object built in place by the static initializer (its stores, not .data) */
struct WaterColors {
    s32 c[8];
    WaterColors(s32 r, s32 g, s32 b, s32 a, s32 fr, s32 fg, s32 fb, s32 fa)
    {
        c[0] = r; c[1] = g; c[2] = b; c[3] = a; c[4] = fr; c[5] = fg; c[6] = fb; c[7] = fa;
    }
};
WaterColors g_waterColors(0x21, 0x2c, 0x37, 0x40, 0x7f, 0x7f, 0x7f, 0x40);   /* 0x00497b20 */
float g_waterWorldSize;                         /* 0x00497650 "WorldWidthHeightInFeet" (2304) */

/* the six waves a "PhysicsType"-less signature wave entry makes, the file's
   name ending, mode and whether it adds */

/* 0x00198ca0 (3908 B) the water file at path ("General Information",
   "Wake Froth", "Signature Wave <n>", "Pool <n>", "Zone <n>"): the
   settings, the signature waves (a channel 0 entry makes the six height
   and slope waves of its file, the first two left out with BumpOnly;
   another channel makes one wave of mode channel + 2), the pools'
   materials and models, and each zone's shader and whether it sees the
   water. 0 when the file does not open. */
int Water_Load(Water *self, const char *path)
{
    char   zoneShader[0x100], shader[0x100];
    ParameterBlock pb;
    char   section[0x80], file[0x90];
    Vec4   pos, half;
    float  widthX, widthZ, tileX, tileZ, scale, fps, velX, velZ, rotation, bumpScale;
    s32    numFrames, channel, physicsType, bumpOnly;
    float  lodBias;
    s32    mipK, tile;
    float  px, py, pz;
    float  amp;
    s32    waves, idx, i, j, k;
    SignatureWave *w;
    void  *mem, *model;
    void  *r;

    strcpy(self->path, path);
    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    ParameterBlock_SelectSection(&pb, "General Information");
    ParameterBlock_GetFloat(&pb, "WaterBaseHeight", 20.0f, &self->level);
    g_waterBaseHeight = self->level;
    ParameterBlock_GetFloat(&pb, "WorldWidthHeightInFeet", 2304.0f, &g_waterWorldSize);
    ParameterBlock_GetFloat(&pb, "WaterHeightRange", 40.0f, &g_waterHeightRange);
    ParameterBlock_GetFloat(&pb, "BaseOpacity", 32.0f, &self->baseOpacity);
    ParameterBlock_GetFloat(&pb, "MaxOpacity", 64.0f, &self->maxOpacity);
    ParameterBlock_GetFloat(&pb, "WakeScale", 10.0f, &g_wakeScale);
    ParameterBlock_GetInt(&pb, "EnvColorRed", 0x50, &g_waterColors.c[0]);
    ParameterBlock_GetInt(&pb, "EnvColorGreen", 0x50, &g_waterColors.c[1]);
    ParameterBlock_GetInt(&pb, "EnvColorBlue", 0x50, &g_waterColors.c[2]);
    ParameterBlock_GetInt(&pb, "FrothColorRed", 0x50, &g_waterColors.c[4]);
    ParameterBlock_GetInt(&pb, "FrothColorGreen", 0x50, &g_waterColors.c[5]);
    ParameterBlock_GetInt(&pb, "FrothColorBlue", 0x50, &g_waterColors.c[6]);
    ParameterBlock_GetFloat(&pb, "AdditionalFov", 4.0f, &g_waterAdditionalFov);
    ParameterBlock_GetFloat(&pb, "PoolDepth", 100.0f, &g_poolDepth);
    ParameterBlock_GetFloat(&pb, "WaterBaseSwellHeight", 0.0f, &g_waterSwellHeight);
    ParameterBlock_GetFloat(&pb, "WaterBaseSwellPeriod", 5.0f, &g_waterSwellPeriod);
    ParameterBlock_GetInt(&pb, "RenderInfinitePlane", 1, &g_renderInfinitePlane);
    ParameterBlock_GetInt(&pb, "EnableBaseDisplacement", 1, &self->baseDisplacement);
    ParameterBlock_GetInt(&pb, "NumSignatureWaves", 0, &self->waveCount);
    ParameterBlock_GetInt(&pb, "NumPools", 0, &self->poolCount);
    ParameterBlock_GetString(&pb, "ShaderName", "WaterDefault", shader, -1);
    ParameterBlock_GetInt(&pb, "NumZones", 0x10, &self->zoneCount);
    ParameterBlock_SelectSection(&pb, "Wake Froth");
    ParameterBlock_GetFloat(&pb, "MinForce", 0.25f, &g_wakeMinSpeed);
    ParameterBlock_GetFloat(&pb, "AlphaReference", 40.0f, &g_wakeAlphaRef);
    ParameterBlock_GetFloat(&pb, "TexCoordScale", 0.1f, &g_wakeTexCoordScale);
    ParameterBlock_GetFloat(&pb, "FrothScale", 0.0003f, &g_wakeSizeScale);
    ParameterBlock_GetFloat(&pb, "FrothStartSize", 2.0f, &g_wakeSizeBase);
    g_wakeScale *= 16.0f;
    g_waterHeightRange *= 16.0f;

    /* the signature waves */
    waves = 0;
    if (self->waveCount != 0) {
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        half.x = 0.0f;
        pos.w = 1.0f;
        half.y = 0.0f;
        half.z = 1.0f;
        half.w = 1.0f;
        self->waves = (SignatureWave **)Mem_Alloc((self->waveCount * 6 + 1) * 4, kFile, 503);
        idx = 0;
        self->modeCount[0] = 1;
        g_waveAmplitudeMax = g_wakeScale;
        for (k = 0; k < self->waveCount; k++) {
            snprintf(section, sizeof(section), "Signature Wave %d", k + 1);
            ParameterBlock_SelectSection(&pb, section);
            ParameterBlock_GetString(&pb, "filename", "", file, -1);
            ParameterBlock_GetFloat(&pb, "positionX", 0.0f, &pos.x);
            ParameterBlock_GetFloat(&pb, "positionY", 0.0f, &pos.y);
            ParameterBlock_GetFloat(&pb, "positionZ", 0.0f, &pos.z);
            ParameterBlock_GetFloat(&pb, "widthX", 0.0f, &widthX);
            ParameterBlock_GetFloat(&pb, "widthZ", 0.0f, &widthZ);
            ParameterBlock_GetInt(&pb, "numFrames", 0, &numFrames);
            ParameterBlock_GetFloat(&pb, "velocityX", 0.0f, &velX);
            ParameterBlock_GetFloat(&pb, "velocityZ", 0.0f, &velZ);
            ParameterBlock_GetFloat(&pb, "rotation", 0.0f, &rotation);
            ParameterBlock_GetFloat(&pb, "tileX", 1.0f, &tileX);
            ParameterBlock_GetFloat(&pb, "tileZ", 1.0f, &tileZ);
            ParameterBlock_GetInt(&pb, "tile", 1, &tile);
            ParameterBlock_GetInt(&pb, "channel", 0, &channel);
            ParameterBlock_GetInt(&pb, "PhysicsType", 0, &physicsType);
            ParameterBlock_GetFloat(&pb, "scale", 0.0f, &scale);
            ParameterBlock_GetFloat(&pb, "fps", 0.0f, &fps);
            ParameterBlock_GetInt(&pb, "BumpOnly", 0, &bumpOnly);
            ParameterBlock_GetFloat(&pb, "BumpScale", 1.0f, &bumpScale);
            ParameterBlock_GetFloat(&pb, "LodBias", 0.0f, &lodBias);
            ParameterBlock_GetInt(&pb, "LodBias", -75, &mipK);
            ParameterBlock_GetInt(&pb, "MipMapK", -75, &mipK);
            half.x = 0.5f * widthX;
            half.z = 0.5f * widthZ;
            if (channel == 0) {
                /* height and slope waves: six (four with BumpOnly) */
                if (fps == 0.0f) {
                    self->modeLayers[0]++;
                    self->modeLayers[1]++;
                    self->modeLayers[2]++;
                } else {
                    self->modeLayers[0] += 2;
                    self->modeLayers[1] += 2;
                    self->modeLayers[2] += 2;
                }
                self->modeCount[channel]++;
                const char *ends[6] = { "HeightNeg", "HeightPos", "DxPos", "DxNeg", "DzPos", "DzNeg" };   /* (0x00404f50) */
                s32 modes[6] = { 0, 0, 1, 1, 2, 2 };
                s32 adds[6] = { 0, 1, 0, 1, 0, 1 };
                char sigPath[0x100];

                for (j = bumpOnly ? 2 : 0; j < 6; j++) {
                    waves++;
                    amp = (modes[j] == 0) ? 16.0f * scale : bumpScale;
                    mem = Mem_New(0x110, kFile, 587);
                    if (mem != NULL)
                        mem = (__typeof__(mem))&PSXSignatureWave_ctor((PSXSignatureWave *)mem, &pos, &half, widthX, widthZ, velX, velZ, rotation, tileX, tileZ, amp, numFrames, tile, modes[j], physicsType, adds[j], fps, mipK, lodBias)->base;
                    w = (__typeof__(w))mem;
                    self->waves[idx] = w;
                    snprintf(sigPath, sizeof(sigPath), "%sSigs\\%s", g_dataDir, file);
                    PSXSignatureWave_Load((PSXSignatureWave *)self->waves[idx], sigPath, ends[j]);
                    idx++;
                }
            } else {
                /* one wave of mode channel + 2 */
                char sigPath2[0x100];

                channel += 2;
                waves++;
                if (fps == 0.0f)
                    self->modeLayers[channel]++;
                else
                    self->modeLayers[channel] += 2;
                self->modeCount[channel]++;
                mem = Mem_New(0x110, kFile, 630);
                if (mem != NULL)
                    mem = (__typeof__(mem))&PSXSignatureWave_ctor((PSXSignatureWave *)mem, &pos, &half, widthX, widthZ, velX, velZ, rotation, tileX, tileZ, scale, numFrames, tile, channel, physicsType, 1, fps, mipK, lodBias)->base;
                w = (__typeof__(w))mem;
                self->waves[idx] = w;
                snprintf(sigPath2, sizeof(sigPath2), "%sSigs\\%s", g_dataDir, file);
                PSXSignatureWave_Load((PSXSignatureWave *)self->waves[idx], sigPath2, "");
                idx++;
            }
        }
        self->waves[idx] = NULL;
        for (i = 0; i < idx; i++) {
            w = self->waves[i];
            SignatureWave_SetWeights(w, 1.0f / (float)self->modeCount[w->mode],
                                     1.0f / (float)self->modeLayers[w->mode]);
        }
    }
    self->waveCount = waves;

    /* the pools: their materials ("WaterObjectRender<n>" in the file's
       directory) and models */
    if (self->poolCount != 0) {
        char dir[0x110], saved[0x110], name[0x110], poolPath[0x110];

        SplitPath(path, NULL, dir, NULL, NULL);
        strcpy(saved, g_texturePath);
        snprintf(g_texturePath, 0x104, "%sSigs\\", dir);
        for (i = 0; i < self->layerCount; i++) {
            k = i * 2;
            snprintf(name, 0x104, "%sWaterObjectRender%d", g_texturePath, k);
            self->poolMats[i] = NamedTable_FindIndex(g_materialTable, name, 1);
            NAMEDTABLE_ACQUIRE(g_materialTable, self->poolMats[i], g_dat_00408360);
            snprintf(name, 0x104, "%sWaterObjectRender%d", g_texturePath, k + 1);
            self->poolMats2[i] = NamedTable_FindIndex(g_materialTable, name, 1);
            NAMEDTABLE_ACQUIRE(g_materialTable, self->poolMats2[i], g_dat_00408360);
        }
        self->pools = (u8 **)Mem_Alloc((self->poolCount + 1) * 4, kFile, 693);
        for (i = 0; i < self->poolCount; i++) {
            snprintf(section, sizeof(section), "Pool %d", i + 1);
            ParameterBlock_SelectSection(&pb, section);
            ParameterBlock_GetString(&pb, "filename", "", file, -1);
            ParameterBlock_GetFloat(&pb, "positionX", 0.0f, &px);
            ParameterBlock_GetFloat(&pb, "positionY", 0.0f, &py);
            ParameterBlock_GetFloat(&pb, "positionZ", 0.0f, &pz);
            snprintf(poolPath, 0x104, "%s%s", g_dataDir, file, i + 4);
            mem = Mem_New(0x1e0, kFile, 706);
            if (mem != NULL)
                mem = (__typeof__(mem))WaterObject_ctor(mem, 1);
            model = (__typeof__(model))mem;
            r = VIRTUAL_CALL_AT(0x168, MODEL_SLOT2_LOAD, void *(*)(void *, const char *, s32, s32))(
                model, poolPath, 1, 1);
            self->pools[i] = (r != NULL) ? (u8 *)r - 8 : (u8 *)r;
            SoultreeObject_SetPositionXYZ((SoultreeNode *)self->pools[i], px, py, pz);
            RenderableObject_ReplaceMaterial((RenderableObject *)self->pools[i],
                                             **(s32 **)(self->pools[i] + 0x188),
                                             self->poolMats[0]);
        }
        self->pools[i] = NULL;
        strcpy(g_texturePath, saved);
    }

    /* the zones: their shaders and whether they see the water */
    self->geometry = (PSXSurfaceGeometry *)__construct_new_array(
        Mem_Alloc(self->zoneCount * sizeof(PSXSurfaceGeometry) + 0x10, kFile, 723),
        (void *)PSXSurfaceGeometry_ctor, (void *)PSXSurfaceGeometry_dtor, sizeof(PSXSurfaceGeometry),
        self->zoneCount);
    self->zoneSees = (s32 *)Mem_Alloc(self->zoneCount * 4, kFile, 724);
    {
        s32 z;

        for (z = 0; z < self->zoneCount; z++) {
            snprintf(section, sizeof(section), "Zone %d", z + 1);
            if (!(!ParameterBlock_SelectSection(&pb, section))) {
                ParameterBlock_GetString(&pb, "ShaderName", shader, zoneShader, -1);
                ParameterBlock_GetInt(&pb, "SeesWater", 1, &self->zoneSees[z]);
                VIRTUAL_CALL(&self->geometry[z], vptr, 0xc, void (*)(PSXSurfaceGeometry *, const char *, u32))(
                    &self->geometry[z], zoneShader, g_dat_00408360);
            } else {
                self->zoneSees[z] = 1;
                VIRTUAL_CALL(&self->geometry[z], vptr, 0xc, void (*)(PSXSurfaceGeometry *, const char *, u32))(
                    &self->geometry[z], shader, g_dat_00408360);
            }
            VIRTUAL_CALL(self, base.vptr, 0x7c, void (*)(Water *, PSXSurfaceGeometry *))(self,
                                                                             &self->geometry[z]);
        }
    }
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *SearchableObject_typeinfo[2] = { "SearchableObject", 0 };    /* 0x00421558 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00421570 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00421588 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00421598 */
static const void *SearchableGameObject_typeinfo_bases[] = { /* 0x004215c0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchableGameObject_typeinfo[2] = { "SearchableGameObject", SearchableGameObject_typeinfo_bases }; /* 0x004215e0 */
static const void *Water_typeinfo_bases[] = {                /* 0x004215f0 */
    (void *)SearchableObject_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)SearchableGameObject_typeinfo, 0, 0, 0,
};
static const void *Water_typeinfo[2] = { "Water", Water_typeinfo_bases };               /* 0x00421618 */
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
void *Water_vtable[] = {                      /* 0x004539b0 */
    (void *)Water_typeinfo, 0, (void *)Water_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)Water_Tick, (void *)GameObject_Slot13, (void *)Water_PrepareGeom, (void *)GameObject_RenderPre3D,
    (void *)GameObject_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)Water_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)Water_Init,
};
