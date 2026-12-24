/* TerrainShadow.cpp - curated reconstruction of TU "TerrainShadow.cpp"
 * (0x1a6910-0x1a8c1f, asserts at 0x422160): ShadowReceiver (vtable
 * 0x454250 : GameObject) and TerrainShadow (vtable 0x4541c0 :
 * ShadowReceiver, 0x260 B; see curated/terrain_shadow.h), then the
 * NodeSearch inlines it emitted (search_node.h; many TUs call this copy).
 * Portal.cpp ends before it.
 *
 * Update finds the terrain cells under the projector: for a frustum, the
 * cells the light's rays reach through its four far corners (dropped when
 * it is off screen or tiny); for a box, the cells along its edges (four
 * when the first cell's patch is close enough). Collect gathers those
 * cells' patches (40 at most); Render3D draws each again with the shadow,
 * through a VU1 packet of its own (40 in rotation) after the frame's
 * constants.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/terrain_shadow.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/search_node.h"                /* NodeSearch */
#include "curated/light.h"                      /* LightManager_FindByType */
#include "curated/grid_node.h"                  /* GridNode_Find */
#include "curated/vec4_make.h"                  /* the vector temporaries */
#include "curated/v4.h"                        /* V4: the vector class */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498680 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498690 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004986a0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004986b0 (not used) */

extern int   Terrain_Collect(Terrain *self, const Vec4 *from, const Vec4 *to, void *out,
                             s32 *count);                                       /* 0x00169c40 */
extern int   Culler_Project(void *self, void *camera, const Vec4 *m, const Vec4 *p, Vec4 *out,
                            u32 *clip);                                         /* 0x0016eea0 */
extern void *g_culler;                                                          /* 0x00404dd8 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern u32   g_dat_00408360;                                                    /* the data the tables'
                                                                                   entries take */
extern s32   g_shadowFlagA;                                                     /* 0x00408620: 1 */
extern s32   g_shadowFlagB;                                                     /* 0x00408628: 1 */
extern float g_shadowFade;                                                      /* 0x00408638: 800.0f */
extern float sqrtf(float x);                                                    /* sqrt.s */

static const char kFile[] = "TerrainShadow.cpp";

/* initialized data */
static s32   s_maxPatches = 1000;               /* 0x004050a0 (40 is the array's limit) */
static s32   s_patchFlags = 1;                  /* 0x004050a8 or'ed with 6 into each patch packet */
static s32   s_enabled = 1;                     /* 0x004050b0 */
static float s_pullBack = 40.0f;                /* 0x004050b8 the projector's eye, behind it */

#define GEOM_LOAD(g, name, data) \
    (VIRTUAL_CALL((g), vptr, 0xc, void (*)(PSXSurfaceGeometry *, const char *, u32))((g), (name), (data)))

/* a x b, w 0 (VU0 OPMULA, OPMSUB) (inlined) */
static inline void Vec4_Cross(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
#ifdef __MWERKS__
    VU0_CROSS(r, a, b);
#else
    float x = a->y * b->z - b->y * a->z;
    float y = a->z * b->x - b->z * a->x;
    float z = a->x * b->y - b->x * a->y;

    r->x = x;
    r->y = y;
    r->z = z;
    r->w = 0.0f;
#endif
}

/* the cells' range grows to hold (x, z) (inlined) */
#define TerrainShadow_Hold(self, x, z) \
    do { \
    (self)->minX = ((self)->minX < (x)) ? (self)->minX : (x); \
    (self)->maxX = ((x) < (self)->maxX) ? (self)->maxX : (x); \
    (self)->minZ = ((self)->minZ < (z)) ? (self)->minZ : (z); \
    (self)->maxZ = ((z) < (self)->maxZ) ? (self)->maxZ : (z); \
    } while (0)

DmaTag *TerrainShadow_BuildPacket(TerrainShadow *self);
DmaTag *TerrainShadow_AllocPatchPacket(TerrainShadow *self);
void  TerrainShadow_SetFrame(TerrainShadow *self, DmaTag *pkt);
void  TerrainShadow_FillPatchPacket(TerrainShadow *self, DmaTag *pkt, TerrainPatch *patch);

/* 0x001a6910 (156 B) */
TerrainShadow *TerrainShadow_ctor(TerrainShadow *self, int active)
{
    GameObject_ctor(&self->base.base, active);
    self->base.base.vptr = ShadowReceiver_vtable;             /* ShadowReceiver */
    self->base.base.vptr = TerrainShadow_vtable;
    self->terrain = NULL;
    self->patchCount = 0;
    self->field_258 = 0.0078125f;
    self->minX = 0x7fffffff;
    self->maxX = (s32)0x80000000;
    self->minZ = 0x7fffffff;
    self->maxZ = (s32)0x80000000;
    self->minSX = 3.4028235e38f;
    self->maxSX = -3.4028235e38f;
    self->minSY = 3.4028235e38f;
    self->maxSY = -3.4028235e38f;
    self->field_190 = 0;
    self->next = 0;
    self->strength = 55.0f;
    return self;
}

/* 0x001a69b0 (96 B) ShadowReceiver vtable slot 0 */
ShadowReceiver *ShadowReceiver_dtor(ShadowReceiver *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = ShadowReceiver_vtable;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a6a10 (260 B) vtable slot 0: the packets and geometries */
TerrainShadow *TerrainShadow_dtor(TerrainShadow *self, short flag)
{
    PSXSurfaceGeometry *g;
    s32 i;

    if (self != NULL) {
        self->base.base.vptr = TerrainShadow_vtable;
        for (i = 0; i < TS_MAX_PATCHES; i++) {
            if (self->patchPackets[i] != NULL)
                Mem_Free(self->patchPackets[i], kFile, 70);
            g = self->geoms[i];
            if (g != NULL && g != NULL)                         /* delete (virtual) */
                VIRTUAL_CALL(g, vptr, 0x8, void (*)(PSXSurfaceGeometry *, int))(g, 1);
        }
        if (self->packet != NULL)
            Mem_Free(self->packet, kFile, 76);
        if (self != NULL) {                                     /* ~ShadowReceiver (inlined) */
            self->base.base.vptr = ShadowReceiver_vtable;
            GameObject_dtor(&self->base.base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a6b20 (272 B) on terrain, receiving shadow; the 40 patch packets
   and geometries (loaded from geometry) made. NULL without a shadow. */
TerrainShadow *TerrainShadow_Init(TerrainShadow *self, Terrain *terrain, ProjectedShadow *shadow,
                                  const char *geometry)
{
    void *mem;
    s32 i;

    if (shadow != NULL) {
        GameObject_Self(&self->base.base);
        if (self != NULL) {
            self->terrain = terrain;
            self->shadow = shadow;
            ProjectedShadow_AddReceiver(self->shadow, &self->base);
            self->packet = TerrainShadow_BuildPacket(self);
            for (i = 0; i < TS_MAX_PATCHES; i++) {
                self->patchPackets[i] = TerrainShadow_AllocPatchPacket(self);
                mem = Mem_New(0x2c, kFile, 95);
                if (mem != NULL)
                    mem = (__typeof__(mem))PSXSurfaceGeometry_ctor((PSXSurfaceGeometry *)mem);
                self->geoms[i] = (__typeof__(self->geoms[i]))mem;
                GEOM_LOAD(self->geoms[i], geometry, g_dat_00408360);
                self->materialId = self->geoms[i]->materialId;
            }
            return self;
        }
    }
    return NULL;
}

/* a += b, x, y and z (inlined) */
static inline V4 &operator+=(V4 &a, const V4 &b)
{
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}

/* the projector's camera, read through the shadow each time */
#define TS_CAM(self)            ((u8 *)(self)->shadow->camera)
#define TS_CAMPOS(self)         (*(V4 *)(TS_CAM(self) + 0x180))
#define TS_CAMDIR(self)         (*(V4 *)(TS_CAM(self) + 0x190))
#define TS_CAMUP(self)          (*(V4 *)(TS_CAM(self) + 0x1a0))
#define TS_CAMFAR(self)         (((float *)TS_CAM(self))[0x7a])

/* 0x001a6c30 (2904 B) vtable slot 27: the cells under the projector. 0
   (and nothing collected) when a frustum's corners are all off one side
   of the screen or span too little of it. The screen bounds come from the
   projected origin (as the original), not from the corners. */
s32 TerrainShadow_Update(TerrainShadow *self)
{
    TerrainPatch *cell, *p;
    s32 i, j, n;
    u32 clip, clipAnd;
    float k;

    self->minX = 0x7fffffff;
    self->maxX = (s32)0x80000000;
    self->minZ = 0x7fffffff;
    self->maxZ = (s32)0x80000000;
    self->minSX = 3.4028235e38f;
    self->maxSX = -3.4028235e38f;
    self->minSY = 3.4028235e38f;
    self->maxSY = -3.4028235e38f;
    V4 origin;                                  /* (vf0) */
    V4 nearC[4];
    V4 farC[4];
    V4 out;
    clipAnd = 0xffffffff;
    V4 base;

    /* the eye: pulled back from the projector along its direction */
    base = (V4 &)self->shadow->pos - TS_CAMDIR(self) * s_pullBack;
    V4 far = base;
    V4 r, u, right;

    if (self->shadow->lightType == PS_LIGHT_POINT) {
        /* the far rectangle's corners */
        far += TS_CAMDIR(self) * TS_CAMFAR(self);
        right.SetCross(TS_CAMDIR(self), TS_CAMUP(self));
        k = (float)self->shadow->texSize / 2.0f;
        r = right * k;
        u = TS_CAMUP(self) * k;
        farC[0] = far - r - u;
        farC[1] = far + r + u;
        farC[2] = far + r - u;
        farC[3] = far - r + u;

        for (i = 0; i < 4; i++) {
            s32 count = 1;

            if (!Terrain_Collect(self->terrain, &TS_CAMPOS(self), &farC[i], &cell, &count))
                continue;
            TerrainShadow_Hold(self, cell->cellX, cell->cellZ);
            Culler_Project(g_culler, g_renderer->camera,
                           (const Vec4 *)((u8 *)g_renderer->camera + 0x100), &origin, &out, &clip);
            self->minSX = FMIN(self->minSX, out.x);
            self->maxSX = FMAX(self->maxSX, out.x);
            self->minSY = FMIN(self->minSY, out.y);
            self->maxSY = FMAX(self->maxSY, out.y);
            clipAnd &= clip;
        }
        if (clipAnd != 0 || self->maxSX - self->minSX <= 10.0f ||
            self->maxSY - self->minSY <= 5.0f)
            goto none;
        return 1;
    }

    /* a box: its near and far rectangles */
    far += TS_CAMDIR(self) * 10000.0f;
    k = self->shadow->size;
    right.SetCross(TS_CAMDIR(self), TS_CAMUP(self));
    n = 2;
    r = right * k;
    u = TS_CAMUP(self) * k;
    nearC[0] = base - r - u;
    nearC[1] = base + r + u;
    nearC[2] = base + r - u;
    nearC[3] = base - r + u;
    farC[0] = far - r - u;
    farC[1] = far + r + u;
    farC[2] = far + r - u;
    farC[3] = far - r + u;

    for (i = 0; i < n; i++) {
        TerrainPatch *cells[16];
        s32 count = 16;
        static u32 s_unused = 0xffffffff;                   /* 0x004986c0, guarded */

        (void)s_unused;
        Terrain_Collect(self->terrain, &nearC[i], &farC[i], cells, &count);
        for (j = 0; j < count; j++)
            TerrainShadow_Hold(self, cells[j]->cellX, cells[j]->cellZ);
        if (i == 0) {
            p = (TerrainPatch *)GridNode_Find((GridNode *)self->terrain->tree, self->minX,
                                              self->minZ);
            if (p != NULL) {
                V4 d = (V4 &)p->center - (V4 &)self->shadow->pos;
                float dist = d.x * d.x + d.y * d.y + d.z * d.z;
                float s2 = self->shadow->size;
                float rr = p->radius * p->radius;

                /* (MWCC miscompiles this: its accumulator peephole turns `dist + s2`
                   into a multiply-add of the square's operands, read AFTER the
                   square was stored in place, so the shipped code adds size^4.
                   Another compiler needs it written out to behave the same) */
#ifdef __MWERKS__
                s2 = s2 * s2;
#else
                s2 = (s2 * s2) * (s2 * s2);
#endif
                if (!(dist + s2 < rr))
                    n = 4;
            }
        }
    }
    return 1;

none:
    /* nothing on screen */
    self->patchCount = 0;
    self->field_190 = 0;
    return 0;
}

/* 0x001a7790 (8 B) vtable slot 28 */
s32 TerrainShadow_Slot28(TerrainShadow *self)
{
    (void)self;
    return 0;
}

/* 0x001a77a0 (368 B) vtable slot 29: the patches of the cells in range
   (a lower level's own patch when the terrain is "TRN" and the cell has
   none), each once, marked shadowed; past 40 nothing is drawn. Nonzero
   when there are some. */
s32 TerrainShadow_Collect(TerrainShadow *self)
{
    TerrainPatch *p, *obj;
    s32 z, x, i;

    self->patchCount = 0;
    for (z = self->minZ; !(self->maxZ < z); z += 16) {
        for (x = self->minX; !(self->maxX < x); x += 16) {
            p = (TerrainPatch *)GridNode_Find((GridNode *)self->terrain->tree, x, z);
            if (p == NULL)
                continue;
            if (p->level != self->terrain->field_d60)
                continue;
            obj = p;
            if (self->terrain->format == 0 && *(s16 *)((u8 *)p->field_64 + 0x13c) == 0)
                obj = *(TerrainPatch **)((u8 *)p + 4);
            for (i = 0; i < self->patchCount; i++)
                if (self->patches[i] == obj)
                    break;
            if (i == self->patchCount) {
                self->patches[self->patchCount++] = obj;
                obj->shadowed = 1;
            }
            if (!(self->patchCount < s_maxPatches))
                return 1;
            if (self->patchCount == TS_MAX_PATCHES) {
                self->patchCount = 0;
                self->field_190 = 0;
                return 0;
            }
        }
    }
    return self->patchCount > 0;
}

/* 0x001a7910 (8 B) vtable slot 30: nothing */
void TerrainShadow_Slot30(TerrainShadow *self)
{
    (void)self;
}

/* 0x001a7920 (428 B) vtable slot 16 (Render3D): when the shadow casts,
   each patch queued with its packet (the frame's constants before the
   first) */
s32 TerrainShadow_Render3D(TerrainShadow *self)
{
    PSXSurfaceMaterial *mat;
    s32 i, first;

    if (s_enabled == 0)
        return 0;
    if (self->shadow->field_150 != 0 || self->shadow->casterCount == 0)
        return 1;
    mat = (PSXSurfaceMaterial *)g_materialTable->entries[self->materialId].object;
    SurfaceMaterial_ClampLod(mat);
    self->shaderInstance = g_surfaceShaderList->instances[mat->shaderIndex[0]];
    TerrainShadow_SetFrame(self, self->packet);
    first = 1;
    for (i = 0; i < self->patchCount; i++) {
        TerrainShadow_FillPatchPacket(self, self->patchPackets[self->next], self->patches[i]);
        self->geoms[i]->packet = (DmaTag *)((u8 *)self->patches[i]->texels + 0x490);
        if (first) {
            PSXSurfaceShaderList_Queue((PSXSurfaceShaderInstance *)self->shaderInstance,
                                       self->geoms[i], self->patchPackets[self->next],
                                       self->packet, NULL, NULL);
            first = 0;
        } else {
            PSXSurfaceShaderList_Queue((PSXSurfaceShaderInstance *)self->shaderInstance,
                                       self->geoms[i], self->patchPackets[self->next], NULL,
                                       NULL, NULL);
        }
        self->next++;
        if (!(self->next < TS_MAX_PATCHES))
            self->next = 0;
    }
    return 1;
}

/* 0x001a7ad0 (484 B) the frame's packet (0x100 B, 64-aligned): a REF to
   VIF code unpacking the view (4 qw at 0x14) and the light block (8 qw at
   0x33: a TRISTRIP GIF tag and the shadow's constants, then TEST_2 twice
   through A+D) */
DmaTag *TerrainShadow_BuildPacket(TerrainShadow *self)
{
    u8 *p = (u8 *)Mem_AllocAligned(0x40, 0x100, kFile, 706);
    GifTag *g;

    (void)self;
    memset(p, 0, 0x100);
    ((u32 *)p)[0x4] = VIF_FLUSH;
    ((u32 *)p)[0x5] = VIF_BASE(0);
    ((u32 *)p)[0x6] = VIF_OFFSET(0);
    ((u32 *)p)[0x7] = 0x6c040014;                        /* UNPACK V4-32, 4 at 0x14 */
    ((u32 *)p)[0x1b] = 0x6c080033;                        /* UNPACK V4-32, 8 at 0x33 */
    g = (GifTag *)(p + 0xb0);
    *(VU0Qword *)(g) = 0;
    g->FLG = 0;
    g->EOP = 1;
    g->NREG = 1;
    g->NLOOP = 1;
    g->REGS0 = 0xe;                                         /* A+D */
    ((u64 *)p)[0x18] = 0x3101c;                           /* TEST_2 */
    ((u64 *)p)[0x19] = 0x47;
    g = (GifTag *)(p + 0xd0);
    *(VU0Qword *)(g) = 0;
    g->FLG = 0;
    g->EOP = 1;
    g->PRE = 0;
    g->NREG = 1;
    g->NLOOP = 1;
    g->REGS0 = 0xe;
    ((u64 *)p)[0x1c] = 0x5101c;                           /* TEST_2 */
    ((u64 *)p)[0x1d] = 0x47;
    ((u32 *)p)[0x3c] = 0;
    ((u32 *)p)[0x3d] = 0;
    ((u32 *)p)[0x3e] = 0;
    ((u32 *)p)[0x3f] = 0;
    INIT_REF_TAG((DmaTag *)p, 15);
    return (DmaTag *)p;
}

/* a * b (x, y, z), w 1, as a temporary */
struct Vec4Mul : Vec4 {
    Vec4Mul(const Vec4 &a, const Vec4 &b) { VEC4_SET(this, a.x * b.x, a.y * b.y, a.z * b.z, 1.0f); }
};

/* 0x001a7cc0 (1760 B) the frame's packet filled: the camera's
   view-projection, the strips' GIF tag, the light's point (2000 back
   along its direction), the light's reach (past the caster's box corner
   nearest it), the shadow's strength by the scene's lights, and the
   projector's position */
void TerrainShadow_SetFrame(TerrainShadow *self, DmaTag *pkt)
{
    Vec4 unused0;
    u32 *p;
    GifTag *g;
    u8 *cam;
    float best, dist, k, m;
    LightEmitter *lt;
    s32 i, j, c;
    VU0_SET_DEFAULT(&unused0);
    p = (u32 *)pkt + 8;
    static s32 s_unused = 0;                                /* 0x004986c8, guarded */

    (void)s_unused;
    Mat44_CopyQ(p, (u8 *)g_renderer->camera + 0x100);
    p += 16;
    p += 4;
    g = (GifTag *)p;
    *(VU0Qword *)(g) = 0;
    g->NLOOP = (self->terrain->coarse != 0) ? 0x12 : 0x22;
    g->EOP = 1;
    g->PRE = 1;
    g->PRIM = 0x5c;                                         /* TRISTRIP, IIP, TME, ABE */
    g->FLG = 0;
    g->NREG = 3;
    g->REGS0 = 2;                                           /* ST */
    g->REGS1 = 1;                                           /* RGBAQ */
    g->REGS2 = 4;                                           /* XYZF2 */
    p += 4;

    cam = (u8 *)self->shadow->camera;
    Vec4 light;

    light = Vec4Scaled(Vec4Make(-((Vec4 *)(cam + 0x190))->x, -((Vec4 *)(cam + 0x190))->y,
                                -((Vec4 *)(cam + 0x190))->z, 1.0f), 2000.0f);
    ((Vec4 *)p)->x = light.x;
    ((Vec4 *)p)->y = light.y;
    ((Vec4 *)p)->z = light.z;
    ((Vec4 *)p)->w = 1.0f;
    p += 4;

    /* the caster's box: its bottom corners; the one nearest the light */
    Vec4 corners[4], unused[4], bmin, bmax;

    VU0_SET_DEFAULT(&corners[0]);
    VU0_SET_DEFAULT(&corners[1]);
    VU0_SET_DEFAULT(&corners[2]);
    VU0_SET_DEFAULT(&corners[3]);
    VU0_SET_DEFAULT(&unused[0]);
    VU0_SET_DEFAULT(&unused[1]);
    VU0_SET_DEFAULT(&unused[2]);
    VU0_SET_DEFAULT(&unused[3]);
    VU0_SET_DEFAULT(&bmin);
    VU0_SET_DEFAULT(&bmax);
    bmin = self->shadow->boxMin;
    bmax = self->shadow->boxMax;
    c = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            corners[c].x = (j == 0) ? bmin.x : bmax.x;
            corners[c].y = bmin.y;
            corners[c].z = (i == 0) ? bmin.z : bmax.z;
            c++;
        }
    }
    best = 1e10f;
    Vec4 t, nearest;

    VU0_SET_DEFAULT(&t);
    VU0_SET_DEFAULT(&nearest);
    for (i = 0; i < 4; i++) {
        t = corners[i];
        t = Vec4Diff(light, t);
        t = Vec4Mul(t, t);
        dist = t.x + t.y + t.z;
        if (dist < best) {
            nearest = corners[i];
            best = dist;
        }
    }
    Vec4 dir;

    VU0_SET_DEFAULT(&dir);
    dir = Vec4Diff(nearest, self->shadow->pos);
    VU0_NORMALIZE(&dir, &dir);
    t = Vec4Sum(nearest, Vec4Scaled(dir, 0.7f));
    t = Vec4Diff(light, t);
    t = Vec4Mul(t, t);
    best = t.x + t.y + t.z;
    best *= 0.96f;

    /* the shadow's strength: up with the scene's lights of types 2 and 4 */
    k = 1.0f;
    lt = LightManager_FindByType(g_lightManager, LIGHT_TYPE_DIRECTIONAL);
    if (lt != NULL) {
        k = FMAX(lt->desc.diffuse[0], lt->desc.diffuse[1]);
        k = FMAX(k, lt->desc.diffuse[2]);
        k *= 0.0078125f;
        k = FMIN(k, 1.0f);
    }
    lt = LightManager_FindByType(g_lightManager, LIGHT_TYPE_AMBIENT);
    if (lt != NULL) {
        m = FMAX(lt->desc.ambient[0], lt->desc.ambient[1]);
        m = FMAX(m, lt->desc.ambient[2]);
        m *= 0.00234375f;
        k = k + m;
        k = FMIN(k, 1.0f);
    }
    p[0] = (g_shadowFlagB << 1) | g_shadowFlagA;
    ((float *)p)[1] = g_shadowFade;
    ((float *)p)[2] = best;
    ((float *)p)[3] = self->strength * k;
    p += 4;
    Vec4 pos;

    pos = self->shadow->pos;
    ((Vec4 *)p)->x = pos.x;
    ((Vec4 *)p)->y = pos.y;
    ((Vec4 *)p)->z = pos.z;
    ((Vec4 *)p)->w = 1.0f;
}

/* 0x001a83a0 (208 B) a patch's packet (0x140 B, 64-aligned): a REF to VIF
   code unpacking its blocks and calling the shadow microprogram (0x10) */
DmaTag *TerrainShadow_AllocPatchPacket(TerrainShadow *self)
{
    u8 *p = (u8 *)Mem_AllocAligned(0x40, 0x140, kFile, 912);

    (void)self;
    memset(p, 0, 0x140);
    ((u32 *)p)[0x4] = VIF_FLUSH;
    ((u32 *)p)[0x5] = VIF_BASE(0);
    ((u32 *)p)[0x6] = VIF_OFFSET(0);
    ((u32 *)p)[0x7] = 0x6c040000;                        /* UNPACK V4-32, 4 at 0 */
    ((u32 *)p)[0x1b] = 0x6c04001c;                        /* 4 at 0x1c */
    ((u32 *)p)[0x2f] = 0x6c020029;                        /* 2 at 0x29 */
    ((u32 *)p)[0x3b] = 0x6c04002f;                        /* 4 at 0x2f */
    ((u32 *)p)[0x48] = VIF_MSCAL(0x10);
    ((u32 *)p)[0x49] = VIF_FLUSHE;
    ((u32 *)p)[0x4a] = VIF_BASE(0x99);
    ((u32 *)p)[0x4b] = VIF_OFFSET(0x1b3);
    INIT_REF_TAG((DmaTag *)p, 0x13);
    return (DmaTag *)p;
}

/* 0x001a8470 (720 B) a patch's packet filled: the terrain's scale, it
   times the shadow's texture matrix, the flags, and the patch's texture
   placement and size */
void TerrainShadow_FillPatchPacket(TerrainShadow *self, DmaTag *pkt, TerrainPatch *patch)
{
    Vec4 unused, sc[4], m[4];
    u32 *p;
    float s;
    float span, texel;
    float u, v;
    VU0_SET_DEFAULT(&unused);
    p = (u32 *)pkt + 8;
    static s32 s_unused = 0;                    /* 0x004986d0, guarded */

    (void)s_unused;
    s = self->terrain->scale;
    VU0_IDENTITY(sc);                           /* diag(s, s, s, 1) */
    sc[2].z = s;
    sc[1].y = s;
    sc[0].x = s;
    Mat44_CopyQ(p, sc);
    p += 16;
    p += 4;
    VU0_MATMUL(m, sc, self->shadow->matrix);
    Mat44_CopyQ(p, m);
    p += 16;
    p += 4;
    p[0] = s_patchFlags | 6;
    p[3] = 0;
    p[2] = 0;
    p[1] = 0;
    p += 4;
    ((float *)p)[0] = 1.0f;
    ((float *)p)[1] = 1.0f;
    ((float *)p)[2] = 1.0f;
    ((float *)p)[3] = 1.0f;
    p += 4;
    p += 4;
    texel = 0.015625f;
    {
        float w = 24.0f;

        span = 0.9375f;
        ((float *)p)[0] = span * texel;
        ((float *)p)[1] = span * texel;
        ((float *)p)[2] = w;
    }
    ((float *)p)[3] = 1.0f;
    p += 4;
    u = 0.03125f + (30.0f * patch->u0) / 32.0f;
    v = 0.03125f + (30.0f * patch->v0) / 32.0f;
    ((float *)p)[0] = u;
    ((float *)p)[1] = v;
    ((float *)p)[2] = 1.0f;
    ((float *)p)[3] = (float)*patch->texels;
    p += 4;
    ((float *)p)[0] = (float)patch->cellX;
    ((float *)p)[1] = (float)*patch->texels * patch->field_10;
    ((float *)p)[2] = (float)patch->cellZ;
    ((float *)p)[3] = patch->field_c * patch->field_10;
    p += 4;
    p[3] = 0;
    p[2] = 0;
    p[1] = 0;
    p[0] = 0;
    p += 4;
    p[0] = VIF_MSCAL(0x10);
    p[1] = VIF_FLUSHE;
    p[2] = VIF_BASE(0x99);
    p[3] = VIF_OFFSET(0x1b3);
}

/* 0x001a8740 (40 B) vtable slot 10 (both classes): the base's, and self */
TerrainShadow *TerrainShadow_Self(TerrainShadow *self)
{
    GameObject_Self(&self->base.base);
    return self;
}

/* ShadowReceiver's stub slots */

/* 0x001a8770 (8 B) slot 27 */
s32 ShadowReceiver_Update(ShadowReceiver *self)
{
    (void)self;
    return 1;
}

/* 0x001a8780 (8 B) slot 28 */
s32 ShadowReceiver_Slot28(ShadowReceiver *self)
{
    (void)self;
    return 0;
}

/* 0x001a8790 (8 B) slot 29 */
s32 ShadowReceiver_Collect(ShadowReceiver *self)
{
    (void)self;
    return 1;
}

/* 0x001a87a0 (8 B) slot 30 */
void ShadowReceiver_Slot30(ShadowReceiver *self)
{
    (void)self;
}

/* 0x001a87b0 (8 B) slot 16 (Render3D) */
s32 ShadowReceiver_Render3D(ShadowReceiver *self)
{
    (void)self;
    return 1;
}

/* ============================================ NodeSearch (search_node.h) */

#define SM_BEGIN_AREA(m, c, h, lo, hi) \
    VIRTUAL_CALL((m), vptr, 0x30, int (*)(SearchMethod *, const Vec4 *, const Vec4 *, Vec4 *, Vec4 *))( \
        (m), (c), (h), (lo), (hi))
#define SM_NEXT_OBJECT(m) VIRTUAL_CALL((m), vptr, 0x38, void *(*)(SearchMethod *))(m)

/* the node's first method of mask (inlined) */
static inline SearchMethod *NodeSearch_FirstMethod(NodeSearch *self)
{
    self->method = NULL;
    if (self->mask & 1)
        self->method = self->node->method1;
    if (self->method == NULL && (self->mask & 2))
        self->method = self->node->method2;
    return self->method;
}

/* NodeSearch_FirstMethod with no method yet (inlined twice) */
static inline void NodeSearch_PickMethod(NodeSearch *self)
{
    if (self->mask & 1)
        self->method = self->node->method1;
    if (self->method == NULL && (self->mask & 2))
        self->method = self->node->method2;
}

/* 0x001a87c0 (108 B) an empty box, nothing searched */
NodeSearch *NodeSearch_Init(NodeSearch *self)
{
    VU0_SET_DEFAULT(&self->center);
    VU0_SET_DEFAULT(&self->half);
    {
        Vec4 t;

        t.x = -3.4028235e38f;
        t.y = -3.4028235e38f;
        t.z = -3.4028235e38f;
        t.w = 1.0f;
        self->center = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->half = t;
    }
    self->mask = 0;
    self->node = NULL;
    self->method = NULL;
    self->outMin = NULL;
    self->outMax = NULL;
    return self;
}

/* 0x001a8830 (184 B) the box (center, half) searched from from's node
   (g_defaultPlacement's without one): its first method begins (a tail
   call) */
int NodeSearch_Begin(NodeSearch *self, SearchPlacement *from, u32 mask, const Vec4 *center,
                     const Vec4 *half, Vec4 *outMin, Vec4 *outMax, s32 useOutside)
{
    self->useOutside = useOutside;
    if (from == NULL)
        from = g_defaultPlacement;
    self->start = from;
    self->cur = (SearchExtra *)self->start;
    self->center = *center;
    self->half = *half;
    self->outMin = outMin;
    self->outMax = outMax;
    self->mask = mask;
    self->node = self->cur->node;
    NodeSearch_FirstMethod(self);
    return SM_BEGIN_AREA(self->method, &self->center, &self->half, self->outMin, self->outMax);
}

/* 0x001a88f0 (696 B) the next object found; when a method is done, the
   node's other one, then the next node (the extras', then the outside);
   each new method's area joins outMin/outMax. NULL at the end. */
void *NodeSearch_Next(NodeSearch *self)
{
    Vec4 lo, hi;
    void *obj;

    obj = SM_NEXT_OBJECT(self->method);
    if (obj != NULL)
        return obj;
    if (self->method == self->node->method1) {
        self->method = NULL;
        if ((self->mask & 2) && self->node->method2 != self->node->method1)
            self->method = self->node->method2;
    } else {
        self->method = NULL;
    }
    if (self->method == NULL) {
        if (self->cur != NULL) {
            self->cur = self->cur->next;
            if (self->cur != NULL) {
                self->node = self->cur->node;
                NodeSearch_PickMethod(self);
            }
        }
        if (self->method == NULL) {
            if (self->useOutside != 0 && g_outsideNode != NULL && self->node != g_outsideNode) {
                self->node = g_outsideNode;
                NodeSearch_PickMethod(self);
            }
            if (self->method == NULL)
                return NULL;
        }
    }
    if (self->outMin != NULL) {
        VU0_SET_DEFAULT(&lo);   /* (vf0) */
        VU0_SET_DEFAULT(&hi);   /* (vf0: constructed, not copied) */
        SM_BEGIN_AREA(self->method, &self->center, &self->half, &lo, &hi);
        if (lo.x < self->outMin->x)
            self->outMin->x = lo.x;
        if (lo.y < self->outMin->y)
            self->outMin->y = lo.y;
        if (lo.z < self->outMin->z)
            self->outMin->z = lo.z;
        if (!(hi.x <= self->outMax->x))
            self->outMax->x = hi.x;
        if (!(hi.y <= self->outMax->y))
            self->outMax->y = hi.y;
        if (!(hi.z <= self->outMax->z))
            self->outMax->z = hi.z;
    } else {
        SM_BEGIN_AREA(self->method, &self->center, &self->half, NULL, NULL);
    }
    return SM_NEXT_OBJECT(self->method);
}

/* 0x001a8bb0 (108 B) the node's methods drop their held searches */
void NodeSearch_End(NodeSearch *self)
{
    SearchMethod *m1 = self->node->method1, *m2;

    if (m1 != NULL)
        VIRTUAL_CALL(m1, vptr, SM_SLOT_END_SEARCH, void (*)(SearchMethod *))(m1);
    m2 = self->node->method2;
    if (m2 != NULL && m2 != self->node->method1)
        VIRTUAL_CALL(m2, vptr, SM_SLOT_END_SEARCH, void (*)(SearchMethod *))(m2);
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422198 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004221b0 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004221c0 */
static const void *ShadowReceiver_typeinfo_bases[] = {       /* 0x004221e0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ShadowReceiver_typeinfo[2] = { "ShadowReceiver", ShadowReceiver_typeinfo_bases };      /* 0x004221f8 */
static const void *TerrainShadow_typeinfo_bases[] = {        /* 0x00422200 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ShadowReceiver_typeinfo, 0, 0, 0,
};
static const void *TerrainShadow_typeinfo[2] = { "TerrainShadow", TerrainShadow_typeinfo_bases };       /* 0x00422220 */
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
void *TerrainShadow_vtable[] = {              /* 0x004541c0 */
    (void *)TerrainShadow_typeinfo, 0, (void *)TerrainShadow_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TerrainShadow_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)TerrainShadow_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)TerrainShadow_Update, (void *)TerrainShadow_Slot28,
    (void *)TerrainShadow_Collect, (void *)TerrainShadow_Slot30,
};
void *ShadowReceiver_vtable[] = {             /* 0x00454250 */
    (void *)ShadowReceiver_typeinfo, 0, (void *)ShadowReceiver_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TerrainShadow_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ShadowReceiver_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ShadowReceiver_Update, (void *)ShadowReceiver_Slot28,
    (void *)ShadowReceiver_Collect, (void *)ShadowReceiver_Slot30,
};
