/* CollisionCharacter.cpp - curated reconstruction of TU
 * "CollisionCharacter.cpp" (0x11e030-0x11e6df, asserts at 0x41df20):
 * CollisionCharacter (see curated/character.h), a Character whose model
 * carries collision meshes - the ".col" named with its .mcf, one mesh or
 * the meshes of a hierarchy - each owned by the character and followed by
 * a PhysicsAnimatedBody. CarProcedural.cpp ends before it (with inline
 * setters other classes' vtables share); CollisionObject.cpp follows at
 * 0x11e6e0, after this TU's three GameObject thunks.
 *
 * It replaces the legacy CollisionCharacter.cpp stub (its entries outside
 * this TU went to CarProceduralStubs.cpp). Checked against the
 * disassembly.
 */
#include "curated/class_fields.h"
#include "curated/vu0.h"
#include "curated/character.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/bounding_box_tree.h"  /* SoultreeCollisionObject_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462870 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00462880 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00462890 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004628a0 (not used) */

extern void  SoultreeObject_InsertInSpace(SoultreeObject *self, void *space, s32 mode); /* 0x00168080 */
extern void  SoultreeObject_RemoveFromSpace(SoultreeObject *self);              /* 0x00168180 */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */
extern char  g_collisionDir[];                  /* 0x00405ae0 "geometry\" */

static const char kFile[] = "CollisionCharacter.cpp";

#define COLLISIONCHARACTER_VTABLE (CollisionCharacter_vtable)
#define COLLISIONCHARACTER_GO_VTABLE (CollisionCharacter_vtable_2b0) /* its GameObject's */
#define GO_SLOT_RELEASE         0x10    /* 2 */
#define MESH_NODE(c)            (*(SoultreeNode **)((u8 *)(c) + 0x1e0))  /* a mesh's node */

/* the vector header's origin and axes (0x00462870-0x004628a0) are set by
   this TU's static initializer (0x0044c470) and not used */

/* 0x0011e030 (240 B) (built without optimization) */
CollisionCharacter *CollisionCharacter_ctor(CollisionCharacter *volatile self, int inCharge, int active)
{
    if ((short)inCharge) {
        { CollisionCharacter * s_ = self; s_->vbase = &s_->go; }
        GameObject_ctor(&self->go, 1);
    }
    Character_ctor((Character *)self, 0, active);
    self->vptr = COLLISIONCHARACTER_VTABLE;
    self->vbase->vptr = COLLISIONCHARACTER_GO_VTABLE;
    { CollisionCharacter * s_ = self; GameObject *vb = s_->vbase; *(s32 *)((u8 *)vb + 0x30) = (s32)(((u8 *)s_ + 0x2b0) - (u8 *)vb); }
    VU0_SET_DEFAULT(&self->field_240);   /* (vf0) */
    VU0_SET_DEFAULT(&self->field_250);   /* (vf0: constructed, not copied) */
    VU0_SET_DEFAULT(&self->field_260);
    VU0_SET_DEFAULT(&self->field_270);
    VU0_SET_DEFAULT(&self->field_280);
    VU0_SET_DEFAULT(&self->field_290);
    self->colliders = NULL;
    self->colliderCount = 0;
    return self;
}

/* 0x0011e1d0 (672 B) the Character from "anim\<mcf>"; withCollision: the
   meshes from "anim\<colFile>" (not the collision folder), each a
   CHARACTER and PHYSICSBODY child owned by the character, with a
   PhysicsAnimatedBody child on its node (the mesh's field_7c) */
GameObject *CollisionCharacter_Load(CollisionCharacter *self, const char *mcf, const char *colFile,
                                    const char *modelFile, s32 a4, s32 a5, s32 withCollision,
                                    s32 modelArg)
{
    char path[0x110];
    char saved[0x110];
    char colPath[0x110];
    CollisionObject *obj, *c;
    s32 i;
    PhysicsRigidBody *body;

    snprintf(path, 0x104, "%s%s", g_animPath, mcf);
    Character_Load((Character *)self, path, modelFile, a4, a5, modelArg);
    self->body = self->model->firstChild;
    if (withCollision) {
        strcpy(saved, g_collisionDir);
        strcpy(g_collisionDir, "");
        snprintf(colPath, 0x104, "%s%s", g_animPath, colFile);
        obj = CollisionObject_Load(self->model, colPath, 5);
        strcpy(g_collisionDir, saved);
        if (obj->type == COLLTYPE_SOULTREE) {
            self->colliders = (CollisionObject **)Mem_AllocTemp(4, kFile, 0x51);
            self->colliders[0] = obj;
            self->colliderCount = 1;
            SoultreeCollisionObject_00330270(self->colliders[0]);
        } else if (obj->type == COLLTYPE_HIERARCHY) {
            self->colliders = SoultreeHierarchyCollisionObject_TakeMeshes(obj, &self->colliderCount);
            if (obj != NULL)
                VIRTUAL_CALL(&(obj)->node, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&obj->node);
        } else if (obj != NULL) {
            VIRTUAL_CALL(&(obj)->node, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(&obj->node);
        }
        for (i = 0; i < self->colliderCount; i++) {
            CollisionObject_SetOwner(self->colliders[i], self, g_collCharacter | g_collPhysicsBody);
            c = self->colliders[i];
            GameObject_AddChild(self->vbase, (c != NULL) ? &c->node : (GameObject *)c, 0xffffffff);
            body = (PhysicsRigidBody *)Mem_New(0x330, kFile, 100);
            if (body != NULL)
                body = PhysicsAnimatedBody_ctor(body, 1);
            GO_VCALL0(&body->base, GO_SLOT_SELF);
            VIRTUAL_CALL(body, base.vptr, RB_SLOT_SET_MODEL, void (*)(PhysicsRigidBody *, SoultreeNode *))(
                body, MESH_NODE(self->colliders[i]));
            GameObject_AddChild(self->vbase, &body->base, 0xffffffff);
            self->colliders[i]->field_7c = body;
        }
    }
    return GameObject_Self(self->vbase);
}

/* 0x0011e470 (160 B) vtable slot 1, GameObject slot 12 (thunk 0x11e6c0):
   the meshes follow the model */
int CollisionCharacter_Tick(CollisionCharacter *self, float dt)
{
    static s32 s_unused = -1;                   /* 0x004628b0, guarded */
    s32 i;

    (void)s_unused;
    for (i = 0; i < self->colliderCount; i++)
        CollisionObject_Update(self->colliders[i]);
    return GameObject_Tick(self->vbase, dt);
}

/* 0x0011e510 (8 B) vtable slot 2, GameObject slot 16 (thunk 0x11e6b0) */
int CollisionCharacter_Render3D(CollisionCharacter *self)
{
    return GameObject_Render3D(self->vbase);
}

/* 0x0011e520 (160 B) the model into space, the meshes into collSpace, by
   the method mode */
void CollisionCharacter_InsertInSpace(CollisionCharacter *self, void *space, void *collSpace,
                                      s32 mode)
{
    s32 i;

    SoultreeObject_InsertInSpace(self->model, space, mode);
    for (i = 0; i < self->colliderCount; i++) {
        CollisionObject_Update(self->colliders[i]);
        CollisionObject_Place(self->colliders[i], collSpace, mode);
    }
}

/* 0x0011e5c0 (128 B) moved to where the model and meshes are now */
void CollisionCharacter_UpdateSearch(CollisionCharacter *self)
{
    s32 i;

    SoultreeObject_UpdateSearch(self->model);
    for (i = 0; i < self->colliderCount; i++) {
        CollisionObject_Update(self->colliders[i]);
        CollisionObject_Replace(self->colliders[i]);
    }
}

/* 0x0011e640 (112 B) */
void CollisionCharacter_RemoveFromSpace(CollisionCharacter *self)
{
    s32 i;

    SoultreeObject_RemoveFromSpace(self->model);
    for (i = 0; i < self->colliderCount; i++)
        CollisionObject_Remove(self->colliders[i]);
}

/* ---- the class, for the compiler ---- */
#include "curated/classes.h"

class CollisionCharacter : public Character {
    u8 fields[0x78];                            /* +0x238 */
public:                                         /* +0x2b0 the GameObject */
    virtual ~CollisionCharacter();
    virtual int Tick(float dt);
    virtual int Render3D();
};

/* 0x0011e120 (176 B) vtable slot 0 (GameObject slot 0: thunk 0x11e6d0);
   the meshes' array freed (they are children) */
CollisionCharacter::~CollisionCharacter()
{
    CollisionCharacterFields *self = (CollisionCharacterFields *)this;

    if (self->colliders != NULL)
        Mem_Free(self->colliders, kFile, 0x1a);
}

/* made by the compiler from the class
   0x00451e20 __vt__18CollisionCharacter
   0x0011e6b0 (16 B) CollisionCharacter_Render3D_thunk688
   0x0011e6c0 (16 B) CollisionCharacter_Tick_thunk688
   0x0011e6d0 (16 B) CollisionCharacter_dtor_thunk688
*/
