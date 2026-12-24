/* QuadzillaThrillCamera.cpp - curated reconstruction of the game's jump
 * camera's TU (0x31ac20-0x31b3cf, no asserts; our name):
 * QuadzillaThrillCamera (vtable 0x45ffb0 : SimpleThrillCamera; see
 * curated/quadzilla_camera.h), kept above the ground and the water and
 * placed for the quad's takeoff while it is airborne.
 * QuadzillaFollowCamera.cpp ends before it; QuadzillaCameraTV.cpp
 * follows.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/quadzilla_camera.h"
#include "curated/vtables.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/psx_render.h"         /* Mem_Delete */

extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern void  Water_GetHeight(struct Water *self, Vec4 *pos, s32 *physicsType, s32 force); /* 0x00199cd0 */
extern float fabsf(float x);                                                    /* abs.s */

#define QTC_VTABLE              (QuadzillaThrillCamera_vtable)
#define FLT_BIG                 3.4028235e38f
#define TIME_TO_TOP             0.0310559f      /* 1 / 32.2: a climb's seconds per ft/s */
#define MIN(a, b)               ((a) < (b) ? (a) : (b))     /* min.s */
#define MAX(a, b)               ((a) > (b) ? (a) : (b))     /* max.s */

/* the vector header (static initializer 0x004509f0; not used) */
#include "curated/v4.h"
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b7ee0 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004b7ef0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004b7f00 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004b7f10 */

static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x0031ac20 (88 B) */
QuadzillaThrillCamera *QuadzillaThrillCamera_ctor(QuadzillaThrillCamera *self)
{
    SimpleThrillCamera_ctor(&self->base);
    self->base.base.vptr = QTC_VTABLE;
    self->terrain = NULL;
    self->water = NULL;
    self->vehicle = NULL;
    self->field_68 = 0;
    self->minHeight = 3.0f;
    self->maxHeight = FLT_BIG;
    return self;
}

/* 0x0031ac80 (96 B) */
QuadzillaThrillCamera *QuadzillaThrillCamera_dtor(QuadzillaThrillCamera *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = QTC_VTABLE;
        SimpleThrillCamera_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0031ace0 (32 B) the zoom (fields of view at the distances) and the
   heights. 1 */
int QuadzillaThrillCamera_Init(QuadzillaThrillCamera *self, float nearFov, float farFov,
                               float farDist, float nearDist, float minHeight, float maxHeight)
{
    self->minHeight = minHeight;
    self->maxHeight = maxHeight;
    self->base.nearFov = nearFov;
    self->base.farFov = farFov;
    self->base.farDist = farDist;
    self->base.nearDist = nearDist;
    return 1;
}

/* 0x0031ad00 (292 B) p no higher than maxHeight, at least minHeight above
   the ground and water (in ground; 1 with neither) - raised when adjust,
   else 0 */
int QuadzillaThrillCamera_FitPoint(QuadzillaThrillCamera *self, Vec4 *p, s32 adjust, Vec4 *ground)
{
    Vec4 water;
    float above;

    water = *ground = *p;
    if (self->terrain != NULL) {
        Terrain_GetGround(self->terrain, ground, NULL, 0, NULL);
        if (self->water != NULL) {
            Water_GetHeight(self->water, &water, NULL, 0);
            if (ground->y < water.y)
                ground->y = water.y;
        }
    } else {
        if (self->water != NULL)
            Water_GetHeight(self->water, ground, NULL, 0);
        else
            return 1;
    }
    p->y = FMIN(p->y, self->maxHeight);
    above = p->y - ground->y;
    if (above < self->minHeight) {
        if (adjust) {
            p->y = ground->y + self->minHeight;
            return 1;
        }
        return 0;
    }
    return 1;
}

#include "curated/v4.h"

/* 0x0031ae30 (1440 B) SimpleThrillCamera vtable slot 7: beside the jump's
   landing - airborne, from the quad's takeoff: ahead of where it left by
   1.5 its climb's time (less 0.2), 0.45 to its side, over the ground or
   water there, at most 1 under the climb's top (by 0.19 of it over 10
   ft/s) and 1 above the ground and minHeight; else from the target and
   its velocity as SimpleThrillCamera's, held within 1 of the camera's
   fitted height and 15 of the ground's */
void QuadzillaThrillCamera_GetPosition(Vec4 *ret, QuadzillaThrillCamera *self,
                                       const Vec4 *target, const Vec4 *velocity)
{
    V4 tp(V4_UNSET), v(V4_UNSET);
    V4 land(V4_UNSET), flat(V4_UNSET), cam(V4_UNSET), from(V4_UNSET), tv(V4_UNSET);
    Vec4 water, ground;
    float up, t, y, drop;

    VEC4_COPY_CTOR2(&tp, target, &v, velocity);
    Vec4_Default(&land);
    Vec4_Default(&flat);
    Vec4_Default(&cam);
    if (self->vehicle->base.base.body->field_30 != 0) {
        from = *(const V4 *)&self->vehicle->takeoffPos;
        tv = *(const V4 *)&self->vehicle->takeoffVelocity;
        t = 1.5f * (TIME_TO_TOP * tv.y);
        cam = from + tv * t + tv * -0.2f + V4(tv.z, 0.0f, -tv.x, 1.0f) * 0.45f;
        if (self->terrain != NULL) {
            Terrain_GetGround(self->terrain, &cam, NULL, 0, NULL);
            if (self->water != NULL) {
                water = cam;
                Water_GetHeight(self->water, &water, NULL, 0);
                if (cam.y < water.y)
                    cam.y = water.y;
            }
        } else if (self->water != NULL) {
            Water_GetHeight(self->water, &cam, NULL, 0);
        }
        if (!(tv.y <= 10.0f))
            from.y = from.y + 0.19f * (tv.y * t);
        cam.y = FMAX(from.y - 1.0f, 1.0f + (cam.y + self->minHeight));
    } else {
        {
            float climb = 1.5f;

            up = TIME_TO_TOP * v.y;
            t = climb * up;
            flat = v;
            flat.y = 0.0f;
            land = tp + flat * (2.0f * up);
        }
        y = land.y;
        Vec4_Default(&ground);
        QuadzillaThrillCamera_FitPoint(self, &land, 1, &ground);
        drop = y - land.y;
        if (!(drop <= 1.0f))
            t = t + 0.5f * (drop / FABSF(v.y));
        cam = tp + v * t + v * -0.2f + V4(v.z, 0.0f, -v.x, 1.0f) * 0.45f;
        QuadzillaThrillCamera_FitPoint(self, &cam, 1, &ground);
        cam.y = FMIN(15.0f + (ground.y + self->minHeight), 1.0f + (cam.y + self->minHeight));
    }
    *ret = cam;
}
