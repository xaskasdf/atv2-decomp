/* CollisionList.cpp - curated reconstruction of the TU of CollisionList
 * (0x33e2a0-0x33e87f, no asserts; our name): CollisionList
 * (curated/physics_object.h), the collision objects and vegetation near
 * an object, with their distances, gathered through the search nodes for
 * CollisionObject_CollideList and the quads. BuoyancyModel.cpp ends
 * before it; the cheat codes' TU (0x33e880-) follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/physics_object.h"
#include "curated/eco_system.h"         /* EcoInstance, g_ecoSystem */
#include "curated/search_node.h"        /* NodeSearch */
#include "curated/v4.h"

extern float sqrtf(float x);                                                    /* sqrt.s */

#define MAX_ENTRIES             0x100

/* the vector header (static initializer 0x00451520) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8500 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b8510 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b8520 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b8530 (not used) */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0033e2a0 (52 B) */
CollisionList *CollisionList_ctor(CollisionList *self, float minRange, float maxRange)
{
    (void)s_axisX;
    (void)s_axisY;
    (void)s_axisZ;
    Vec4_Default(&self->center);
    self->count = 0;
    self->center = s_origin;
    self->range = 0.0f;
    self->minRange = minRange;
    self->maxRange = maxRange;
    self->noVegetation = 0;
    self->valid = 0;
    return self;
}

/* 0x0033e2e0 (108 B) the gap between two circles on the ground (x, z):
   0 when they overlap */
static float CollisionList_GapXZ(float ra, const Vec4 *a, const Vec4 *b, float rb)
{
    float r = ra + rb;
    float dx = a->x - b->x;
    float dz = a->z - b->z;
    float d = SQRTF(dx * dx + dz * dz) - r;

    d = (d > 0.0f) ? d : 0.0f;
    return d;
}

/* a plant's position on the ground (y 0) */
static inline void Eco_GroundPos(Vec4 *v, const EcoInstance *eco)
{
    v->x = (float)eco->pos[0] * g_ecoSystem->posScale;
    v->y = 0.0f;
    v->z = (float)eco->pos[2] * g_ecoSystem->posScale;
}

/* 0x0033e350 (340 B) each entry's distance from p afresh */
static void CollisionList_Refresh(CollisionList *self, const Vec4 *p)
{
    CollisionObject *obj;
    Vec4 v;
    s32 i;

    Vec4_Default(&v);
    for (i = 0; i < self->count; i++) {
        obj = self->entries[i].obj;
        if (g_collisionObjectType == obj->search.field_2) {
            self->entries[i].dist = CollisionObject_SphereDistance(obj, p, 0.0f);
        } else {
            Eco_GroundPos(&v, (EcoInstance *)obj);
            {
                float zero = 0.0f;

                self->entries[i].dist = CollisionList_GapXZ(zero, p, &v, EcoInstance_Width((EcoInstance *)obj));
            }
        }
    }
}

/* a vector's length (inlined; its sqrt temporary goes above the caller's
   min/max ones) */
static inline float CollisionList_Len(const Vec4 *v)
{
    return SQRTF((v->x * v->x + v->y * v->y) + v->z * v->z);
}

/* 0x0033e4b0 (976 B) the objects near obj (the methods in mask; at most
   0x100): while obj has stayed inside the last search's range, those
   with their distances refreshed; else a search of minRange about its
   center: the collision objects it may collide with (each marked
   COLLF_TESTED; a static one only within range) and, unless
   noVegetation, the plants within range */
void CollisionList_Gather(CollisionList *self, CollisionObject *obj, u32 mask)
{
    Vec4 p, half;
    NodeSearch search;
    Vec4 lo, hi, v, d;
    CollisionObject *o;
    float moved, dist, r;
    s32 found;

    p = obj->center;
    VEC4_SET(&d, p.x - self->center.x, p.y - self->center.y, p.z - self->center.z, 1.0f);
    moved = CollisionList_Len(&d);
    if (self->valid != 0 && moved + obj->radius < self->range) {
        CollisionList_Refresh(self, &p);
        return;
    }
    VEC4_SET(&half, self->minRange, self->minRange, self->minRange, 1.0f);
    self->count = 0;
    NodeSearch_Init(&search);
    VU0_SET_DEFAULT(&lo);
    VU0_SET_DEFAULT(&hi);
    NodeSearch_Begin(&search, obj->placement, mask, &p, &half, &lo, &hi, 1);
    found = 0;
    self->center = p;
    {
        float x0, x1, z0, z1;

        x0 = p.x - lo.x;
        z0 = p.z - lo.z;
        x1 = hi.x - p.x;
        z1 = hi.z - p.z;
        self->range = FMAX(FMIN(FMIN(FMIN(FMIN(x0, z0), x1), z1), self->maxRange), self->minRange);
    }
    while ((o = (CollisionObject *)NodeSearch_Next(&search)) != NULL &&
           self->count < MAX_ENTRIES) {
        if (o->search.field_2 == g_collisionObjectType) {
            found++;
            BIT_OF(o->collFlags, 0, 4) = 1;
            dist = CollisionObject_SphereDistance(o, &p, 0.0f);
            if (CollisionObject_CanCollide(obj, o) &&
                (!BIT_OF(o->collFlags, 0, 3) || dist < self->range)) {
                self->entries[self->count].obj = o;
                self->entries[self->count].dist = dist;
                self->count++;
            }
        } else if (self->noVegetation == 0 && o->search.field_2 == g_vegetationType) {
            found++;
            VU0_SET_DEFAULT(&v);
            Eco_GroundPos(&v, (EcoInstance *)o);
            dist = CollisionList_GapXZ(0.0f, &p, &v, EcoInstance_Width((EcoInstance *)o));
            if (dist < self->range) {
                self->entries[self->count].obj = o;
                self->entries[self->count].dist = dist;
                self->count++;
            }
        }
    }
    (void)found;
    NodeSearch_End(&search);
    self->valid = 1;
}
