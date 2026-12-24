/* ParticleVUPhysics.cpp - curated reconstruction of TU
 * "ParticleVUPhysics.cpp" (0x1d0910-0x1d257f, asserts at 0x425e70):
 * ParticleVUPhysics (vtable 0x455320 : BaseObject, see
 * curated/particle_emitter.h), particles a VU1 microprogram moves and
 * draws as sprites. ManagedTextureGroup ends before it; Localization.cpp
 * follows at 0x1d2580.
 *
 * Init loads the "<texture>_gpu" material (else "Particle\particle_gpu")
 * and builds one DMA list per slot: an UNPACK of 16 constants and a
 * position (with its age) per particle, then the velocities and the
 * size, life and mirror bits as shorts, then MSCNT. Render fills a batch
 * of particles into the next slot (or the next one whose particles are
 * dead), Draw queues the live slots behind a header of the frame's
 * constants and an identity matrix. Update keeps the clock and the mean
 * frame time from the EE timer.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/particle_emitter.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_video_card.h"     /* frameCount */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2450 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a2460 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a2470 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a2480 (not used) */


extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern int   PSXRenderTarget_IsIdle(Renderer *self);                            /* 0x00157b70 */
extern Vec4 *Vec4_ctor(Vec4 *self);                                             /* 0x0011a3d0 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
extern int   DIntr(void);                                                       /* 0x00362de0 */
extern int   EIntr(void);                                                       /* 0x00362e28 */

extern u32   g_dat_00408360;                    /* the data the tables' entries take */
extern s32   g_dat_00408390;                    /* the particles are drawn */
extern s32   g_terrainSync;                     /* 0x00489030: sync the frame around the draw */
extern s32   g_stringTableMiss;                 /* 0x004a2520: set when a name is not found */
extern volatile u32 g_timer0Overflows;          /* 0x00488f38 */
extern char  g_texturePath[260];                   /* 0x00406ad0 "textures\" */

#define T0_COUNT                (*(volatile u32 *)0x10000000)

static const char kFile[] = "ParticleVUPhysics.cpp";

#define PVU_VTABLE              (ParticleVUPhysics_vtable)
#define GEOM_SLOT_DTOR          0x08
#define GEOM_SLOT_SET_MATERIAL  0x0c
#define GEOM_CALL(g, slot, T)   VIRTUAL_CALL((g), vptr, (slot), T)
#define RENDERER_CALL(slot, T)  VIRTUAL_CALL(g_renderer, vtbl50, (slot), T)

/* min.s (inlined) */
static inline float FMin(float a, float b)
{
    return (a < b) ? a : b;
}

/* the last '.' of path, NULL with none (inlined) */
static inline char *Path_FindExtension(char *path)
{
    return strrchr(path, '.');
}

void  ParticleVUPhysics_SetScale(ParticleVUPhysics *self, float x, float y, float z);
void  ParticleVUPhysics_SetAlpha(ParticleVUPhysics *self, float lo, float hi);
void  ParticleVUPhysics_InitItem(ParticleVUPhysics *self, DmaRenderItem *item);
VUParticle *VUParticle_ctor(VUParticle *self);

/* 0x001d0910 (576 B, built without optimization; the members' Vec4 ctors
   set them to (0, 0, 0, 1) first) */
/* the float groups the original declares as vectors (each constructed) */
#define PVU_V4(f) ((Vec4 *)&self->f)
ParticleVUPhysics *ParticleVUPhysics_ctor(ParticleVUPhysics *volatile self)
{
    BaseObject_ctor(self);
    self->vptr = PVU_VTABLE;
    VU0_SET_DEFAULT(PVU_V4(gravityX));
    VU0_SET_DEFAULT(&self->color);
    {
        Vec4 *p = PVU_V4(u0);
        Vec4 *end;

        do {
            VU0_SET_DEFAULT(p);
            p++;
        } while (p < (end = PVU_V4(u0) + 2));
        __asm__ __volatile__("sqc2 $vf0, 0(%0)" : : "r"(end) : "memory");   /* scale, right after the array */
    }
    VU0_SET_DEFAULT(PVU_V4(groundX));
    DmaRenderItem_ctor(&self->header);
    self->active = 0;
    self->curSlot = 0;
    self->count = 0;
    self->frameTime = 0.0183f;
    self->frames = 0.0f;
    {
        Vec4 t;

        VEC4_SET(&t, 0.0f, -20.0f, 0.0f, 1.0f);
        *PVU_V4(gravityX) = t;
    }
    {
        Vec4 t;

        VEC4_SET(&t, 128.0f, 128.0f, 128.0f, 128.0f);
        self->color = t;
    }
    self->drawn = 0;
    self->lastSlot = 0;
    {
        Vec4 t;

        VEC4_SET(&t, 0.0f, 0.0f, 0.0f, 1.0f);
        PVU_V4(u0)[0] = t;
    }
    {
        Vec4 t;

        VEC4_SET(&t, 1.0f, 1.0f, 0.0f, 1.0f);
        PVU_V4(u0)[1] = t;
    }
    self->particles = NULL;
    self->items = NULL;
    self->slotTime = NULL;
    self->slotField = NULL;
    self->slotGround = NULL;
    self->field_a0 = NULL;
    self->field_a4 = 0;
    {
        Vec4 t;

        VEC4_SET(&t, -100000.0f, -100000.0f, -100000.0f, 1.0f);
        *PVU_V4(groundX) = t;
    }
    ParticleVUPhysics_SetScale(self, 90.0f, 35.0f, 90.0f);
    ParticleVUPhysics_SetAlpha(self, 0.0f, 190.0f);
    self->time = 0.0f;
    self->slotCount = 0;
    self->geom = NULL;
    self->field_a8 = 0;
    self->batch = 12;
    self->slotCount = 0;
    self->deferRender = 0;
    self->field_b0 = 1;
    self->queued = 0;
    self->field_b4 = 3400.0f;
    self->field_b8 = 10.0f;
    return self;
}
#undef PVU_V4

/* 0x001d0b50 (312 B) vtable slot 0 */
ParticleVUPhysics *ParticleVUPhysics_dtor(ParticleVUPhysics *self, short flag)
{
    if (self != NULL) {
        self->vptr = PVU_VTABLE;
        if (self->particles != NULL)                            /* (delete[]: no dtor) */
            if (self->particles != NULL)                 /* delete: its own test */
                Mem_FreeUntagged((u8 *)self->particles - 0x10);
        if (self->items != NULL)
            __destroy_new_array(self->items, (void *)DmaRenderItem_dtor);
        if (self->slotTime != NULL)
            Mem_FreeUntagged(self->slotTime);
        if (self->slotGround != NULL)
            Mem_FreeUntagged(self->slotGround);
        if (self->slotField != NULL)
            Mem_FreeUntagged(self->slotField);
        if (self->field_a0 != NULL)
            if (self->field_a0 != NULL)                 /* delete: its own test */
                Mem_FreeUntagged((u8 *)self->field_a0 - 0x10);
        if (self->geom != NULL) {
            if (self->geom->packets != NULL)
                Mem_FreeUntagged(self->geom->packets);
            if (self->geom != NULL)
                GEOM_CALL(self->geom, GEOM_SLOT_DTOR, void (*)(PSXSurfaceGeometry *, int))(self->geom,
                                                                                          1);
            self->geom = NULL;
        }
        DmaRenderItem_dtor(&self->header, -1);
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001d0c90 (1800 B) the material and the buffers: slotCount DMA lists of
   batch particles, capacity particles. The material is "<texName>_gpu"
   (no extension) when the material table has it, else
   "Particle\particle_gpu" (the texture path cleared for good, as the
   original). 0 when neither is there or a count is 0. */
int ParticleVUPhysics_Init(ParticleVUPhysics *self, const char *texName, s32 slotCount,
                           s32 batch, s32 capacity)
{
    char fallback[260];
    char path[260];
    PSXSurfaceGeometry *g;
    char *ext;
    s32 saved, i;

    g = (PSXSurfaceGeometry *)Mem_New(0x2c, kFile, 131);
    self->geom = (g != NULL) ? PSXSurfaceGeometry_ctor(g) : g;
    saved = g_stringTableMiss;
    self->field_a8 = 0;
    if (g_texturePath[0] != '\0') {
        strcpy(path, g_texturePath);
        strcpy(fallback, g_texturePath);
        if (g_texturePath[strlen(g_texturePath) - 1] != '\\') {
            strcat(path, "\\");
            strcat(fallback, "\\");
        }
        strcat(path, texName);
        strcat(fallback, "particle_gpu");
    } else {
        strcpy(path, texName);
        strcpy(fallback, "Particle\\particle_gpu");
    }
    ext = Path_FindExtension(path);
    if (ext != NULL)
        memset(ext, 0, strlen(ext));
    strcat(path, "_gpu");
    if (NamedTable_FindIndex(g_materialTable, path, 0) <= 0) {
        strcpy(g_texturePath, "");
        if (NamedTable_FindIndex(g_materialTable, fallback, 0) >= 0) {
            GEOM_CALL(self->geom, GEOM_SLOT_SET_MATERIAL, int (*)(PSXSurfaceGeometry *, const char *,
                                                                  u32))(self->geom,
                                                                        "Particle\\particle_gpu",
                                                                        g_dat_00408360);
            strcpy(path, "Particle\\particle_gpu");
        } else {
            g_stringTableMiss = saved;
            return 0;
        }
    } else {
        strcpy(path, texName);
        ext = Path_FindExtension(path);
        if (ext != NULL)
            memset(ext, 0, strlen(ext));
        strcat(path, "_gpu");
        GEOM_CALL(self->geom, GEOM_SLOT_SET_MATERIAL, int (*)(PSXSurfaceGeometry *, const char *,
                                                              u32))(self->geom, path,
                                                                    g_dat_00408360);
    }
    self->slotCount = slotCount;
    self->batch = batch;
    self->capacity = capacity;
    g_stringTableMiss = saved;
    if (self->slotCount == 0 || batch == 0)
        return 0;
    self->field_a8 = 1;

    memset(&self->gifTag, 0, 16);
    self->gifTag.EOP = 1;
    self->gifTag.PRE = 1;
    self->gifTag.PRIM = 0x7e;               /* a sprite, Gouraud, textured, fogged, blended */
    self->gifTag.FLG = GIF_PACKED;
    self->gifTag.NREG = 5;
    self->gifTag.REGS0 = GIF_REG_RGBAQ;
    self->gifTag.REGS1 = GIF_REG_ST;
    self->gifTag.REGS2 = GIF_REG_XYZF2;
    self->gifTag.REGS3 = GIF_REG_ST;
    self->gifTag.REGS4 = GIF_REG_XYZF2;
    self->gifTag.NLOOP = self->batch;

    self->particles = (VUParticle *)__construct_new_array(
        Mem_Alloc(self->capacity * sizeof(VUParticle) + 0x10, kFile, 217),
        (void *)VUParticle_ctor, NULL, sizeof(VUParticle), self->capacity);
    self->slotTime = (s32 *)Mem_Alloc(self->slotCount * 4, kFile, 218);
    self->slotField = (s32 *)Mem_Alloc(self->slotCount * 4, kFile, 219);
    self->slotGround = (float *)Mem_Alloc(self->slotCount * 4, kFile, 220);
    self->field_a0 = (Vec4 *)__construct_new_array(Mem_Alloc(0x90, kFile, 221),
                                                   (void *)Vec4_ctor, NULL, sizeof(Vec4), 8);
    for (i = 0; i < self->capacity; i++) {
        (&self->particles[i])->life = 0.0f;
        (&self->particles[i])->invLife = 1e10f;
        {
            Vec4 t_;
            VEC4_SET(&t_, 0.0f, 0.0f, 0.0f, 1.0f);
            (&self->particles[i])->pos = t_;
        }
        {
            Vec4 t_;
            VEC4_SET(&t_, 0.0f, 0.0f, 0.0f, 1.0f);
            (&self->particles[i])->vel = t_;
        }
        (&self->particles[i])->size = 0.0f;
        (&self->particles[i])->growth = 0.0f;
        (&self->particles[i])->mirror = 0;
    }
    BIT_OF(self->geom->flags, 0, 0) = 0;                /* the packets are not the geometry's */
    self->geom->packetCount = 0;
    self->geom->packets = (DmaTag **)Mem_Alloc(self->slotCount * 4, kFile, 234);
    self->items = (DmaRenderItem *)__construct_new_array(
        Mem_Alloc(self->slotCount * sizeof(DmaRenderItem) + 0x10, kFile, 235),
        (void *)DmaRenderItem_ctor, (void *)DmaRenderItem_dtor, sizeof(DmaRenderItem),
        self->slotCount);
    for (i = 0; i < self->slotCount; i++) {
        self->slotTime[i] = 0;
        self->slotGround[i] = 100000.0f;
        self->slotField[i] = 0;
        ParticleVUPhysics_InitItem(self, &self->items[i]);
    }
    return 1;
}

/* 0x001d13a0 (20 B) */
VUParticle *VUParticle_ctor(VUParticle *self)
{
    VU0_SET_DEFAULT(&self->pos);   /* (two Vec4 ctors: sqc2 vf0) */
    VU0_SET_DEFAULT(&self->vel);
    return self;
}

/* 0x001d13c0 (788 B) vtable slot 4: the clock advanced; once a second the
   frame rate from the EE timer (576 ticks a millisecond) and the video
   card's flips, its frame time (0.5 / fps, 15..70 fps only) averaged over
   up to 20 seconds */
int ParticleVUPhysics_Update(ParticleVUPhysics *self, float dt)
{
    u32 ticks, overflows, ms, elapsed;
    s32 frame;

    if (self->active == 0)
        return 1;
    if (GAMECFG_S32(CFG_PAUSED) != 0)
        return 1;
    {
        self->time += 1000.0f * dt;
        static u32 s_lastMs = 0;                    /* 0x004a2490, guarded */
        static s32 s_lastFrame = 0;                 /* 0x004a2498, guarded */
        static float s_fps = 0.0f;                  /* 0x004a24a0, guarded */
        static float s_sum = 0.0f;                  /* 0x004a24a8, guarded */
        static s32 s_samples = 0;                   /* 0x004a24b0, guarded */
        DIntr();
        overflows = g_timer0Overflows;
        ticks = T0_COUNT;
        EIntr();
        ms = (u32)((1.0f / 576.0f) * (float)(ticks + overflows * 57600));
        elapsed = ms - s_lastMs;
        if (elapsed > 1000) {
            frame = g_videoCard->frameCount;
            s_fps = 1000.0f * (float)(u32)(frame - s_lastFrame) / (float)elapsed;
            s_lastMs = ms;
            s_lastFrame = frame;
            if (s_fps < 70.0f && !(s_fps <= 15.0f)) {
                s_sum = s_sum + 0.5f / s_fps;
                s_samples++;
                self->frameTime = s_sum / (float)s_samples;
                if (!(s_samples <= 20)) {
                    s_samples = 0;
                    s_sum = 0.0f;
                }
            }
        }
        self->frames += 1.0f;
    }
    return 1;
}

/* 0x001d16e0 (52 B) drawing started with the texture, once Init has run
   (a, b, c unused) */
void ParticleVUPhysics_Activate(ParticleVUPhysics *self, void *texture, s32 a, s32 b, s32 c)
{
    if (self->active != 0 || self->field_a8 == 0)
        return;
    self->texture = texture;
    self->active = 1;
}

/* 0x001d1720 (96 B) every slot free again */
void ParticleVUPhysics_ClearSlots(ParticleVUPhysics *self)
{
    s32 i;

    if (self->active != 0) {
        for (i = 0; i < self->slotCount; i++) {
            self->slotTime[i] = 0;
            self->slotGround[i] = 100000.0f;
            self->slotField[i] = 0;
        }
    }
}

/* 0x001d1780 (48 B) the velocity range stored as shorts */
void ParticleVUPhysics_SetScale(ParticleVUPhysics *self, float x, float y, float z)
{
    self->scale[0] = 32767.0f / x;
    self->scale[1] = 32767.0f / y;
    self->scale[2] = 32767.0f / z;
}

/* 0x001d17b0 (12 B) */
void ParticleVUPhysics_SetAlpha(ParticleVUPhysics *self, float lo, float hi)
{
    self->minAlpha = lo;
    self->maxAlpha = hi;
}

/* 0x001d17c0 (332 B) a slot's DMA list laid out: UNPACKs (V4-32 at 0 for
   the constants and positions, V4-16 at batch + 4 and 2 * batch + 4,
   unsigned, for the rest) with their room left to fill, then MSCNT */
void ParticleVUPhysics_InitItem(ParticleVUPhysics *self, DmaRenderItem *item)
{
    s32 n = self->batch;

    DmaRenderItem_Init(item, 1, n * 2 + (n * 2 + (n + 5) * 4));
    DmaRenderItem_BeginBlock(item, 0, 0xc);
    g_dmaUnpackCount = (self->batch + 4) * 4;
    item->used += (self->batch + 4) * 4;
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_BeginBlock(item, self->batch + 4, 0xd);
    g_dmaUnpackCount = self->batch * 4;
    item->used += self->batch * 2;
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_BeginBlock(item, self->batch + self->batch + 4, 0xd);
    g_dmaUnpackCount = self->batch * 4;
    item->used += self->batch * 2;
    DmaRenderItem_EndBlock(item);
    ((u32 *)item->data)[g_dmaUnpackTag] |= 0x4000;         /* USN */
    DmaRenderItem_AddWord(item, 0x17000000);                /* MSCNT */
    DmaRenderItem_Close(item);
}

/* 0x001d1910 (720 B) a slot's list filled from particle first: the
   constants (mode the microprogram's), each position with its age (0
   past count), each velocity and growth, each size, life and mirror bits.
   The slot's ground is the lower of its own and the system's while its
   last particles live. */
void ParticleVUPhysics_Fill(ParticleVUPhysics *self, s32 slot, DmaRenderItem *item, s32 first,
                            s32 count, s32 mode)
{
    float *h;
    s16 *a, *b;
    VUParticle *q, *r;
    s32 i;
    VUParticle *p = &self->particles[first];
    s32 n;

    n = 1;
    h = (float *)((u32 *)item->data + n);
    h[0] = 1.0f / self->scale[0];
    ((s32 *)h)[1] = mode;
    h[2] = self->minAlpha;
    h[3] = 1.0f / self->scale[1];
    if (!((float)self->slotTime[self->curSlot] <= self->time))
        self->slotGround[slot] = FMIN(self->slotGround[slot], self->groundLevel);
    else
        self->slotGround[slot] = self->groundLevel;
    h[4] = self->color.x;
    h[5] = self->slotGround[slot];
    h[6] = self->color.y;
    h[7] = self->maxAlpha - self->minAlpha;
    h[8] = self->u0;
    h[9] = self->v0;
    h[10] = self->u1;
    h[11] = self->v1;
    h[12] = 0.5f * self->gravityX;
    h[13] = 0.5f * self->gravity;
    h[14] = 0.5f * self->gravityZ;
    h[15] = self->color.z;

    n += (self->batch + 4) * 4 + 1;
    a = (s16 *)((u32 *)item->data + n);
    q = &self->particles[first];
    n += self->batch * 2 + 1;
    b = (s16 *)((u32 *)item->data + n);
    r = q;
    for (i = 0; i < self->batch; p++, i++, q++, r++) {
        h[16 + i * 4] = p->pos.x;
        h[16 + i * 4 + 1] = p->pos.y;
        h[16 + i * 4 + 2] = p->pos.z;
        if (!(i < count))
            ((s32 *)h)[16 + i * 4 + 3] = 0;
        else
            h[16 + i * 4 + 3] = self->time - p->age;
        *a++ = (s16)(s32)(q->vel.x * self->scale[0]);
        *a++ = (s16)(s32)(q->vel.y * self->scale[1]);
        *a++ = (s16)(s32)(q->vel.z * self->scale[2]);
        *a++ = (s16)(s32)q->growth;
        *b++ = (s16)(s32)(655.34f * r->size);
        *b++ = (s16)(s32)r->life;
        *b++ = (s16)r->mirror;
        *b++ = 0;
    }
}

/* count particles from first drawn batch by batch: each batch's slot
   advanced to the time, its longest life kept (inlined) */
static inline void ParticleVUPhysics_Batches(ParticleVUPhysics *self, s32 first, s32 count, s32 mode)
{
    float lead, maxLife;
    s32 batches, n, k, i;

    self->drawn += count;
    batches = count / self->batch + 1;
    for (n = 0; n < batches; n++) {
        k = 0;
        if (self->field_b0 == 0) {
            lead = self->field_b4;
            for (; k < self->slotCount && !((float)self->slotTime[self->curSlot] - lead <= self->time);) {
                self->curSlot++;
                k++;
                if (!(self->curSlot < self->slotCount))
                    self->curSlot = 0;
                lead += self->field_b8;
            }
        }
        {
            s32 slot = self->curSlot;
            DmaRenderItem *item = &self->items[slot];

            maxLife = 0.0f;
            for (i = first; i < first + self->batch; i++) {
                if (!(self->particles[i].life <= maxLife))
                    maxLife = self->particles[i].life;
            }
            ParticleVUPhysics_Fill(self, slot, item, first, count, mode);
        }
        self->slotTime[self->curSlot] = (s32)(self->time + maxLife);
        first += self->batch;
        count -= self->batch;
        self->curSlot++;
        if (!(self->curSlot < self->slotCount))
            self->curSlot = 0;
    }
}

/* 0x001d1be0 (628 B) count particles from first drawn, batch by batch
   into slots (unless drawing is deferred and not forced) */
void ParticleVUPhysics_Render(ParticleVUPhysics *self, s32 first, s32 count, s32 mode, s32 force)
{
    static s32 s_unusedA = -1;                  /* 0x004a24b8, guarded */

    (void)s_unusedA;
    if (self->active == 0 || GAMECFG_S32(CFG_PAUSED) != 0)
        return;
    if (self->deferRender != 0) {
        switch (force) {
        case 0:
            return;
            break;
        }
    }
    if (count <= 0)
        return;
    {
        static s32 s_unusedB = -1;              /* 0x004a24c0, guarded */

        (void)s_unusedB;
    }
    ParticleVUPhysics_Batches(self, first, count, mode);
    self->count = 0;
}

/* 0x001d1e60 (436 B) a matrix (VU 0..3) and a flag (VU 0x29) sent and the
   microprogram called, double buffering set up after it */
void ParticleVUPhysics_AddMatrix(DmaRenderItem *item, const float *m, int flag)
{
    float *w;
    u32 *f;
    s32 i;

    DmaRenderItem_AddWord(item, 0x11000000);                /* FLUSH */
    DmaRenderItem_AddWord(item, VIF_BASE(0));
    DmaRenderItem_AddWord(item, VIF_OFFSET(0));
    DmaRenderItem_BeginBlock(item, 0, 0xc);
    w = (float *)item->data + item->used;
    w[0] = m[0];
    w[1] = m[1];
    w[2] = m[2];
    w[3] = m[3];
    w[4] = m[4];
    w[5] = m[5];
    w[6] = m[6];
    w[7] = m[7];
    w[8] = m[8];
    w[9] = m[9];
    w[10] = m[10];
    w[11] = m[11];
    w[12] = m[12];
    w[13] = m[13];
    w[14] = m[14];
    w[15] = m[15];
    g_dmaUnpackCount += 16;
    item->used += 16;
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_BeginBlock(item, 0x29, 0xc);
    f = (u32 *)item->data + item->used;
    f[0] = (flag != 0) ? 1 : 0;
    f[1] = 0;
    f[2] = 0;
    f[3] = 0;
    g_dmaUnpackCount += 4;
    item->used += 4;
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_AddMscal(item);
    DmaRenderItem_AddWord(item, 0x10000000);                /* FLUSHE */
    DmaRenderItem_AddWord(item, VIF_BASE(0x99));
    DmaRenderItem_AddWord(item, VIF_OFFSET(0x1b3));
}

/* a qword of the open block written (inlined) */
#define Header_Put(item, x, y, z, w) \
    do { \
        q = (float *)(item)->data + (item)->used; \
        q[0] = (x); \
        q[1] = (y); \
        q[2] = (z); \
        q[3] = (w); \
        g_dmaUnpackCount += 4; \
        (item)->used += 4; \
    } while (0)

/* 0x001d2020 (604 B) the header list: the update count (VU 0x2e), the
   colour and clock, the scales, the texture rectangle, the GIF tag, the
   ground and the camera's +0x1e8 (VU 0x2f..), then an identity matrix
   (built with VU0 ops) */
void ParticleVUPhysics_BuildHeader(ParticleVUPhysics *self)
{
    Vec4 m[4];
    DmaRenderItem *item = &self->header;
    float *q;
    s32 size = 0x50;                                        /* qwords */

    DmaRenderItem_Init(item, 1, size);
    DmaRenderItem_BeginBlock(item, 0x2e, 0xc);
    Header_Put(item, 0.0f, 0.0f, 0.0f, self->frames);
    DmaRenderItem_EndBlock(item);
    DmaRenderItem_BeginBlock(item, 0x2f, 0xc);
    Header_Put(item, self->color.x, self->color.y, self->color.z, self->time);
    Header_Put(item, 1.0f / self->scale[0], 0.00152592536f, 3.05185094e-05f,
               1.0f / self->scale[1]);                  /* about 1 / 655.34, 1 / 32767 */
    Header_Put(item, self->u0, self->v0, self->u1, self->v1);
    DmaRenderItem_AddQword(item, &self->gifTag);
    Header_Put(item, self->groundX, self->groundLevel, self->groundZ,
               CAM_F32(g_renderer->camera, 0x1e8));
    DmaRenderItem_EndBlock(item);
    VU0_IDENTITY(m);
    ParticleVUPhysics_AddMatrix(item, (const float *)m, 0);
    DmaRenderItem_Close(item);
}

/* 0x001d2280 (764 B) the slots whose particles live queued behind the
   header on the material's first pass (deferred particles rendered
   first), the frame synced while g_terrainSync is set */
int ParticleVUPhysics_Draw(ParticleVUPhysics *self)
{
    static s32 s_unusedA = 0;                   /* 0x004a24c8, guarded */
    PSXSurfaceMaterial *mat;
    s32 i, n;
    int first;

    (void)s_unusedA;
    if (self->active == 0)
        return 1;
    if (g_terrainSync != 0) {
        RENDERER_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RENDERER_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
    }
    {
        static s32 s_unusedB = -1;              /* 0x004a24d0, guarded */

        (void)s_unusedB;
    }
    if (self->deferRender != 0)
        ParticleVUPhysics_Render(self, 0,
                                 (self->count > self->capacity) ? self->capacity : self->count, 2,
                                 1);
    mat = (PSXSurfaceMaterial *)g_materialTable->entries[self->geom->materialId].object;
    SurfaceMaterial_ClampLod(mat);
    self->shader = g_surfaceShaderList->instances[mat->shaderIndex[0]];
    self->queued = 0;
    if (g_dat_00408390 != 0) {
        first = 1;
        n = 0;
        for (i = 0; i < self->slotCount; i++) {
            if (self->time < (float)self->slotTime[i]) {
                if (first) {
                    ParticleVUPhysics_BuildHeader(self);
                    self->geom->packets[n++] = (DmaTag *)&self->items[i];
                    first = 0;
                } else {
                    self->geom->packets[n++] = (DmaTag *)&self->items[i];
                }
                self->queued++;
            }
        }
        if (n > 0) {
            self->geom->packetCount = n;
            self->geom->packet = self->geom->packets[0];
            PSXSurfaceShaderList_Queue(self->shader, self->geom, (DmaTag *)&self->header, NULL,
                                       NULL, NULL);
        }
    }
    self->lastSlot = self->curSlot;
    if (g_terrainSync != 0) {
        static s32 s_unusedC = -1;              /* 0x004a24d8, guarded */

        (void)s_unusedC;
        RENDERER_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 1);
        RENDERER_CALL(RT_SLOT_WAIT_DMA, void (*)(Renderer *))(g_renderer);
        self->drawn = 0;
    } else {
        if (PSXRenderTarget_IsIdle(g_renderer) == 1)
            RENDERER_CALL(RT_SLOT_SYNC, void (*)(Renderer *, int))(g_renderer, 0);
        self->drawn = 0;
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00425ef8 */
static const void *ParticleVUPhysics_typeinfo_bases[] = {    /* 0x00425f00 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *ParticleVUPhysics_typeinfo[2] = { "ParticleVUPhysics", ParticleVUPhysics_typeinfo_bases };   /* 0x00425f10 */
s64 BaseObject_RefCount(struct BaseObject *);
void *ParticleVUPhysics_vtable[] = {          /* 0x00455320 */
    (void *)ParticleVUPhysics_typeinfo, 0, (void *)ParticleVUPhysics_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)ParticleVUPhysics_Update,
};
