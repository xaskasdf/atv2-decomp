/* object_shadow.h - ObjectShadow (TU ObjectShadow.cpp, 0x253d00-0x254a4f),
 * for the curated TUs: a ShadowReceiver (terrain_shadow.h) that casts its
 * ProjectedShadow on the rigid models near it - each frame it gathers
 * them from the camera's search node (and the nodes seen through its
 * portals) and draws them again with the shadow's material.
 */
#ifndef CURATED_OBJECT_SHADOW_H
#define CURATED_OBJECT_SHADOW_H

#include "curated/terrain_shadow.h"     /* ShadowReceiver, ProjectedShadow */
#include "curated/vtables.h"
#include "curated/renderable_object.h"  /* RenderableObject */

struct SearchNode;
struct SearchMethod;
struct Vec2;

#define OS_MAX_OBJECTS          200

/* ObjectShadow (vtable 0x459600 : ShadowReceiver, 0x378 B) */
typedef struct ObjectShadow {
    ShadowReceiver base;            /* +0x000 */
    float       strength;           /* +0x030 55 */
    u8          pad34[4];
    ProjectedShadow *shadow;        /* +0x038 Init's */
    void       *shaderInstance;     /* +0x03c its material's (Render3D) */
    RenderableObject *objects[OS_MAX_OBJECTS]; /* +0x040 Update's */
    PSXSurfaceGeometry *geom;       /* +0x360 Init's ("name") */
    s32         count;              /* +0x364 */
    s32         materialId;         /* +0x368 the geometry's */
    float       reach;              /* +0x36c models nearer the camera less their radius (500) */
    float       range2;             /* +0x370 squared, from the shadow's center (400) */
    DmaTag     *packet;             /* +0x374 the frame's constants (0xc0 B) */
} ObjectShadow;

#define OBJECTSHADOW_VTABLE     (ObjectShadow_vtable)

extern s32   g_objectShadows;       /* 0x00408610: the models receive shadows */
extern s32   g_objectShadowPortals; /* 0x00408618: through the portals too */

ObjectShadow *ObjectShadow_ctor(ObjectShadow *self, int active);                /* 0x00253d00 */
ObjectShadow *ObjectShadow_dtor(ObjectShadow *self, short flag);                /* 0x00253d70 */
ObjectShadow *ObjectShadow_Init(ObjectShadow *self, ProjectedShadow *caster,
                                const char *name);                              /* 0x00253e30 */
DmaTag *ObjectShadow_BuildPacket(ObjectShadow *self);                           /* 0x00253f00 */
void  ObjectShadow_SetFrame(ObjectShadow *self, DmaTag *pkt);                   /* 0x00253fb0 */
int   ObjectShadow_PrepareGeom(ObjectShadow *self);                             /* 0x002542e0 */
int   ObjectShadow_WalkPortals(ObjectShadow *self, struct SearchNode *from,
                               struct SearchNode *node, const struct Vec2 *clip); /* 0x002542f0 */
int   ObjectShadow_GatherMethod(ObjectShadow *self, struct SearchMethod *method); /* 0x00254440 */
int   ObjectShadow_Update(ObjectShadow *self);                                  /* 0x002546f0 */
int   ObjectShadow_Collect(ObjectShadow *self);                                 /* 0x00254850 */
int   ObjectShadow_Slot28(ObjectShadow *self);                                  /* 0x00254860 */
int   ObjectShadow_Render3D(ObjectShadow *self);                                /* 0x00254870 */

#endif /* CURATED_OBJECT_SHADOW_H */
