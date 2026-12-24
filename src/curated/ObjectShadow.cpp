/* ObjectShadow.cpp - curated reconstruction of TU "ObjectShadow.cpp"
 * (0x253d00-0x254a4f, its name at 0x42fdb0): ObjectShadow (vtable 0x459600
 * : ShadowReceiver; curated/object_shadow.h), the projected shadow cast on
 * models. Update gathers the rigid models (nearer the camera than reach,
 * within range of the shadow, in the shadow camera's view) from the
 * camera's search node and, with g_objectShadowPortals, the nodes its
 * portals show; Render3D draws each again with the shadow's material after
 * the frame's constants (the camera, the light, the shadow's strength by
 * the scene's lights). TerrainShadow.cpp is its sibling.
 * VehicleAI.cpp ends before it; QuadzillaUIGlobalManager.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/object_shadow.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/search_node.h"        /* SearchNode, SearchMethod, Portal_Project, Quad_Clip */
#include "curated/light.h"              /* LightManager_FindByType, g_lightManager */
#include "curated/camera.h"             /* Camera */
#include "curated/vec4_make.h"
#include "curated/v4.h"                 /* V4: the vector class */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7c30 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7c40 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a7c50 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a7c60 (not used) */

extern int   Culler_TestBox(void *self, const void *planes, const Vec4 *center, const Vec4 *half,
                            s32 *partial);                                      /* 0x0016f030 */
extern void *g_culler;                                                          /* 0x00404dd8 */
extern GameObject *ContainerList_GameObject_Get(ContainerList *self, s32 i);    /* 0x001a2530 */
extern PSXSurfaceGeometry *PSXSurfaceGeometry_ctor(PSXSurfaceGeometry *self);   /* 0x001bd0f0 */
extern void  SurfaceMaterial_ClampLod(PSXSurfaceMaterial *self);                /* 0x001c02d0 */
extern void  PSXSurfaceShaderList_Queue(PSXSurfaceShaderInstance *inst, PSXSurfaceGeometry *geom,
                                        DmaTag *extraPacket, DmaTag *vertexAnimPacket,
                                        DmaTag *pixelAnimPacket, DmaTag *tex1Packet); /* 0x001baed0 */
extern int   PSXRenderableObject_UpdatePackets(PSXRenderableObject *self);      /* 0x001b1f10 */
extern u32   g_dat_00408360;                    /* the data the tables' entries take */
extern s32   g_shadowFlagA;                     /* 0x00408620: 1 */
extern s32   g_shadowFlagB;                     /* 0x00408628: 1 */
extern float g_shadowReach;                     /* 0x00408630: 100 (with s_fixedReach) */
extern float g_shadowFade;                      /* 0x00408638: 800.0f */

static const char kFile[] = "ObjectShadow.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_objectShadows = 1;                            /* 0x00408610 */
s32 g_objectShadowPortals = 1;                      /* 0x00408618 */
s32 g_shadowFlagA = 1;                              /* 0x00408620 */
s32 g_shadowFlagB = 1;                              /* 0x00408628 */
float g_shadowReach = 100.0f;                       /* 0x00408630 */
float g_shadowFade = 800.0f;                        /* 0x00408638 */

static s32 s_fixedReach;                        /* 0x004a7c70 never set: the reach fixed */
static s32 s_noCull;                            /* 0x004a7c78 never set: no view test */

#define SHADOW_RECEIVER_VTABLE  (ShadowReceiver_vtable)
#define GEOM_LOAD(g, name, data) \
    (VIRTUAL_CALL((g), vptr, 0xc, void (*)(PSXSurfaceGeometry *, const char *, u32))((g), (name), (data)))
#define GEOM_DELETE(g)          (VIRTUAL_CALL((g), vptr, 0x8, void (*)(PSXSurfaceGeometry *, int))((g), 1))
#define RO_CALL(o, slot)        VIRTUAL_CALL_AT(0x168, (slot), int (*)(RenderableObject *))(o)
#define RO_SLOT_IS_VISIBLE      0xbc    /* the subtree's box in view */
#define RO_SLOT_IS_SKINNED      0xc0
#define RO_SHADOWED             0x08    /* flags173: takes the object shadows */

/* r = a x b, row vectors (VU0; inlined) */
static inline void Mat4_Mul(Vec4 *r, const Vec4 *a, const Vec4 *b)
{
    VU0_MATMUL(r, a, b);
}

/* the larger of a light's three components (inlined) */
static inline float Max3(const float *c)
{
    float m = c[0];

    m = FMAX(m, c[1]);
    m = FMAX(m, c[2]);
    return m;
}

/* 0x00253d00 (104 B) */
ObjectShadow *ObjectShadow_ctor(ObjectShadow *self, int active)
{
    GameObject_ctor(&self->base.base, active);
    self->base.base.vptr = SHADOW_RECEIVER_VTABLE;
    self->base.base.vptr = OBJECTSHADOW_VTABLE;
    self->count = 0;
    self->shaderInstance = NULL;
    self->geom = NULL;
    self->reach = 500.0f;
    self->range2 = 400.0f;
    self->packet = NULL;
    self->strength = 55.0f;
    return self;
}

/* 0x00253d70 (180 B) vtable slot 0: the packet and the geometry */
ObjectShadow *ObjectShadow_dtor(ObjectShadow *self, short flag)
{
    PSXSurfaceGeometry *g;

    if (self != NULL) {
        self->base.base.vptr = OBJECTSHADOW_VTABLE;
        if (self->packet != NULL)
            Mem_Free(self->packet, kFile, 83);
        g = self->geom;
        if (g != NULL && g != NULL)                         /* delete (virtual) */
            GEOM_DELETE(g);
        if (self != NULL) {                                 /* ~ShadowReceiver (inlined) */
            self->base.base.vptr = SHADOW_RECEIVER_VTABLE;
            GameObject_dtor(&self->base.base, 0);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00253e30 (196 B) the material's geometry ("name"); a receiver of
   caster, with its frame packet. NULL without caster */
ObjectShadow *ObjectShadow_Init(ObjectShadow *self, ProjectedShadow *caster, const char *name)
{
    void *p;

    p = Mem_New(0x2c, kFile, 101);
    if (p != NULL)
        p = (__typeof__(p))PSXSurfaceGeometry_ctor((PSXSurfaceGeometry *)p);
    self->geom = (__typeof__(self->geom))p;
    GEOM_LOAD(self->geom, name, g_dat_00408360);
    self->materialId = self->geom->materialId;
    if (caster != NULL) {
        GameObject_Self(&self->base.base);
        if (self != NULL) {
            self->shadow = caster;
            ProjectedShadow_AddReceiver(self->shadow, &self->base);
            self->packet = ObjectShadow_BuildPacket(self);
            return self;
        }
    }
    return NULL;
}

/* 0x00253f00 (176 B) the frame's packet (0xc0 B, 64-aligned): a REF to VIF
   code unpacking the shadow's matrix (4 qw at 0x1c) and the light block
   (3 qw at 0x2f) */
DmaTag *ObjectShadow_BuildPacket(ObjectShadow *self)
{
    u8 *p = (u8 *)Mem_AllocAligned(0x40, 0xc0, kFile, 133);

    (void)self;
    memset(p, 0, 0xc0);
    ((u32 *)p)[0x4] = VIF_FLUSH;
    ((u32 *)p)[0x5] = VIF_BASE(0);
    ((u32 *)p)[0x6] = VIF_OFFSET(0);
    ((u32 *)p)[0x7] = 0x6c04001c;                        /* UNPACK V4-32, 4 at 0x1c */
    ((u32 *)p)[0x1b] = 0x6c03002f;                        /* UNPACK V4-32, 3 at 0x2f */
    ((u32 *)p)[0x28] = 0;
    ((u32 *)p)[0x29] = 0;
    ((u32 *)p)[0x2a] = 0;
    ((u32 *)p)[0x2b] = 0;
    INIT_REF_TAG((DmaTag *)p, 11);
    return (DmaTag *)p;
}

/* a's x, y and z times k, in place (inlined) */
static inline void V4_Scale3(V4 &a, float k)
{
    float x = a.x * k;
    float y = a.y * k;
    float z = a.z * k;

    a.x = x;
    a.y = y;
    a.z = z;
}

/* member by member (inlined) */
static inline V4 operator*(const V4 &a, const V4 &b)
{
    return V4(a.x * b.x, a.y * b.y, a.z * b.z, 1.0f);
}

/* a vector's x, y and z and 1 into a packet (inlined) */
static inline void Packet_PutVec3(u8 *out, const V4 &v)
{
    ((Vec4 *)out)->x = v.x;
    ((Vec4 *)out)->y = v.y;
    ((Vec4 *)out)->z = v.z;
    ((Vec4 *)out)->w = 1.0f;
}

/* 0x00253fb0 (808 B) the frame's packet filled: the shadow's matrix, the
   light's way (back along the shadow camera's), the reach (the squared
   distance from 8000 back along it to the shadow's center, less its size
   squared), the strength by the scene's lights, the shadow's center */
void ObjectShadow_SetFrame(ObjectShadow *self, DmaTag *pkt)
{
    u8 *out = (u8 *)pkt + 0x20;
    static s32 s_unused = 0;                    /* 0x004a7c80, guarded */
    LightEmitter *lt;
    float k;
    float reach;
    float m;

    (void)s_unused;
    Mat44_CopyQ(out, self->shadow->matrix);
    out += 0x40;
    out += 0x10;
    V4 dir = -*(V4 *)&self->shadow->camera->base.base.dir;
    Packet_PutVec3(out, dir);
    out += 0x10;
    V4_Scale3(dir, 8000.0f);
    V4 d;
    d = dir - *(V4 *)&self->shadow->pos;
    d = d * d;
    reach = (d.z + (d.x + d.y)) - self->shadow->size * self->shadow->size;
    if (s_fixedReach != 0)
        reach = g_shadowReach;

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
    *(u32 *)out = (g_shadowFlagB << 1) | g_shadowFlagA;
    *(float *)(out + 4) = g_shadowFade;
    *(float *)(out + 8) = reach;
    *(float *)(out + 0xc) = self->strength * k;
    out += 0x10;
    V4 p = *(V4 *)&self->shadow->pos;
    Packet_PutVec3(out, p);
}

/* 0x002542e0 (16 B) vtable slot 14 */
int ObjectShadow_PrepareGeom(ObjectShadow *self)
{
    (void)self;
    return 1;
}

/* a node already walked this pass (inlined) */
static inline u8 SearchNode_Walked(SearchNode *node)
{
    return g_drawStamp == node->drawStamp;
}

/* 0x002542f0 (336 B) node, once a frame: its first method's models
   gathered (unless from hides it), then each portal it shows inside clip,
   recursively. 1 when node was new this frame */
int ObjectShadow_WalkPortals(ObjectShadow *self, SearchNode *from, SearchNode *node,
                             const Vec2 *clip)
{
    Vec2 quad[8];
    Vec2 cut[8];
    SearchPortal *link = node->portals;
    Vec2 *p;

    p = quad;
    do {
        Vec2_ctor(p);
        p++;
    } while (p < quad + 4);
    p = cut;
    do {
        Vec2_ctor(p);
        p++;
    } while (p < cut + 4);
    if (SearchNode_Walked(node))
        return 0;
    node->drawStamp = g_drawStamp;
    if (node->method1 != NULL && !SearchNode_Hides(from, node->id))
        ObjectShadow_GatherMethod(self, node->method1);
    for (; link != NULL; link = link->next) {
        if (Portal_Project(link->portal, quad, &self->shadow->camera->base.base) &&
            Quad_Clip(clip, quad, cut))
            ObjectShadow_WalkPortals(self, from, link->target, cut);
    }
    return 1;
}

/* 0x00254440 (676 B) the method's models that take the shadow: rigid,
   nearer the camera than reach (less their radius), within range of the
   shadow's center, in the shadow camera's view; 200 at most. 1 */
int ObjectShadow_GatherMethod(ObjectShadow *self, SearchMethod *method)
{
    s32 i;
    RenderableObject *r;
    GameObject *o;
    Vec4 light;
    Vec4 center;
    Vec4 d;
    Vec4 m[4];
    Vec4 half;
    float radius, len2;

    light = self->shadow->pos;
    for (i = 0; i < method->drawList.count; i++) {
        o = ContainerList_GameObject_Get(&method->drawList, i);
        if (o->field_28 != method->soultreeType)
            continue;
        r = (RenderableObject *)DOWNCASTV(8, o);
        if (!BIT_OF(r->flags173, 0, 3))
            continue;
        radius = (r->node.nodeCount == 1) ? r->node.radius : r->node.boundsRadius;
        if (!(r->distance - radius < self->reach) || RO_CALL(r, RO_SLOT_IS_SKINNED))
            continue;
        center = r->node.boundsCenter;
        center.x = center.x + r->node.world[3].x;
        center.y = center.y + r->node.world[3].y;
        center.z = center.z + r->node.world[3].z;
        d = Vec4Make(center.x - light.x, center.y - light.y, center.z - light.z, 1.0f);
        VU0_LENSQ_TO(len2, &d);
        if (!(len2 - radius * radius < self->range2))
            continue;
        half = r->node.boundsHalf;
        center = r->node.boundsCenter;
        Mat4_Mul(m, r->node.world, self->shadow->camera->base.base.viewProj);
        if (s_noCull != 0 || Culler_TestBox(g_culler, m, &center, &half, NULL)) {
            self->objects[self->count++] = r;
            if (OS_MAX_OBJECTS - 1 < self->count)
                break;
        }
    }
    return 1;
}

/* 0x002546f0 (352 B) vtable slot 27: the models gathered from the
   camera's search node (both its methods) and, with
   g_objectShadowPortals, through its portals in view (the draw stamp
   moved on). Whether any */
int ObjectShadow_Update(ObjectShadow *self)
{
    SearchNode *node;
    SearchPortal *link;
    __typeof__(g_renderer->camera) camera;
    Vec2 quad[8];
    Vec2 cut[8];
    Vec2 *p;

    camera = g_renderer->camera;
    self->count = 0;
    if (self->shadow->casterCount > 0 && self->shadow->field_150 == 0 &&
        (node = (SearchNode *)camera->node) != NULL) {
        if (node->method1 != NULL)
            ObjectShadow_GatherMethod(self, node->method1);
        if (node->method2 != NULL)
            ObjectShadow_GatherMethod(self, node->method2);
        if (g_objectShadowPortals != 0) {
            g_drawStamp++;
            node->drawStamp = g_drawStamp;
            p = quad;
            do {
                Vec2_ctor(p);
                p++;
            } while (p < quad + 4);
            p = cut;
            do {
                Vec2_ctor(p);
                p++;
            } while (p < cut + 4);
            for (link = node->portals; link != NULL; link = link->next) {
                if (Portal_Project(link->portal, quad, &self->shadow->camera->base.base) &&
                    Quad_Clip(g_screenQuad, quad, cut))
                    ObjectShadow_WalkPortals(self, node, link->target, cut);
            }
        }
    }
    return self->count > 0;
}

/* 0x00254850 (8 B) vtable slot 29 */
int ObjectShadow_Collect(ObjectShadow *self)
{
    (void)self;
    return 1;
}

/* 0x00254860 (8 B) vtable slot 28 */
int ObjectShadow_Slot28(ObjectShadow *self)
{
    (void)self;
    return 1;
}

/* 0x00254870 (480 B) vtable slot 16 (Render3D): with g_projectedShadows,
   when the shadow casts (and g_objectShadows), each gathered model's
   parts queued with the shadow's material and the model's packets (the
   frame's constants before the first); the list emptied. 1 */
int ObjectShadow_Render3D(ObjectShadow *self)
{
    s32 i;
    PSXSurfaceMaterial *mat;
    LodLevel *level;
    PSXSurfaceGeometry *g;
    s32 first;
    s32 k;
    RenderableObject *r;
    DmaTag *pk;

    if (g_projectedShadows == 0)
        return 1;
    if (self->shadow->casterCount == 0 || self->shadow->field_150 != 0 || g_objectShadows == 0) {
        self->count = 0;
        return 1;
    }
    mat = (PSXSurfaceMaterial *)g_materialTable->entries[self->materialId].object;
    SurfaceMaterial_ClampLod(mat);
    self->shaderInstance = g_surfaceShaderList->instances[mat->shaderIndex[0]];
    ObjectShadow_SetFrame(self, self->packet);
    first = 1;
    for (i = 0; i < self->count; i++) {
        if (self->shaderInstance == NULL || (r = self->objects[i]) == NULL)
            continue;
        level = &r->data->levels[r->lod];
        RO_CALL(r, RO_SLOT_IS_VISIBLE);
        PSXRenderableObject_UpdatePackets((PSXRenderableObject *)r);
        for (k = 0; k < level->partCount; k++) {
            g = (PSXSurfaceGeometry *)((u8 *)level->parts + k * 0x2c);
            if (g == NULL)
                continue;
            pk = (DmaTag *)((PSXRenderableObject *)r)->packets;
            if (first) {
                PSXSurfaceShaderList_Queue((PSXSurfaceShaderInstance *)self->shaderInstance, g, pk,
                                           self->packet, NULL, NULL);
                first = 0;
            } else {
                PSXSurfaceShaderList_Queue((PSXSurfaceShaderInstance *)self->shaderInstance, g, pk,
                                           NULL, NULL, NULL);
            }
        }
    }
    self->count = 0;
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042fde8 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042fe00 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042fe10 */
static const void *ShadowReceiver_typeinfo_bases[] = {       /* 0x0042fe30 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *ShadowReceiver_typeinfo[2] = { "ShadowReceiver", ShadowReceiver_typeinfo_bases };      /* 0x0042fe48 */
static const void *ObjectShadow_typeinfo_bases[] = {         /* 0x0042fe50 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)ShadowReceiver_typeinfo, 0, 0, 0,
};
static const void *ObjectShadow_typeinfo[2] = { "ObjectShadow", ObjectShadow_typeinfo_bases };        /* 0x0042fe70 */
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
void ShadowReceiver_Slot30(struct ShadowReceiver *);
TerrainShadow * TerrainShadow_Self(struct TerrainShadow *);
void *ObjectShadow_vtable[] = {               /* 0x00459600 */
    (void *)ObjectShadow_typeinfo, 0, (void *)ObjectShadow_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TerrainShadow_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)ObjectShadow_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)ObjectShadow_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy, (void *)ObjectShadow_Update, (void *)ObjectShadow_Slot28,
    (void *)ObjectShadow_Collect, (void *)ShadowReceiver_Slot30,
};
