/* QuadzillaEventHillKing.cpp - king of the hill (0x220150-0x22118f):
 * KingOfTheHillEvent, a QuadzillaEvent whose racers jump off the hills
 * (the scene's "Hill..." triggers, each a HilltopTriggerAction) and hold
 * a hill with the best stunt jumped off it; a racer scores the hills it
 * holds. The radar and the hill markers (QuadzillaOverlays) show them.
 */
#include "curated/vu0.h"
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"
#include "curated/camera.h"             /* Camera */
#include "curated/psx_render.h"         /* Mem_*, g_renderer */
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a76a0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a76b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004a76c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004a76d0 (not used) */

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern int   Objectives_ComparePoints(const void *a, const void *b);            /* 0x002fa120 the
                                                                                   records' points
                                                                                   (+0x104), the
                                                                                   higher first */
extern Vec4  RenderableObject_ExchangeVec190(RenderableObject *self, float x, float y, float z); /* 0x001b4280 */
extern void  Terrain_GetGround(struct Terrain *self, Vec4 *pos, Vec4 *normal, s32 unused,
                               u8 *material);                                   /* 0x0016ac10 */
extern int   Terrain_Intersect(struct Terrain *self, const Vec4 *from, const Vec4 *to,
                               Vec4 *hit, void *a4, void *a5, void *a6);        /* 0x00169b60 */
extern int   Culler_Project(void *self, void *camera, const Vec4 *m, const Vec4 *p, Vec4 *out,
                            u32 *clip);                                         /* 0x0016eea0 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                     /* 0x0036fd20 */
extern void *g_culler;                          /* 0x00404dd8 */

static const char kFile[] = "QuadzillaEventHillKing.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)

/* the overlay manager's per player overlays */
#define OVERLAYS_COMPASSES(o)   ((GameObject **)((QuadzillaOverlayManager *)((o)))->compasses)    /* the hills on it */
#define OVERLAYS_COMPASSES_AT(o, i)   ((GameObject *)((QuadzillaOverlayManager *)((o)))->compasses[i])
#define OVERLAYS_HILL_HUDS(o)   ((GameObject **)((QuadzillaOverlayManager *)((o)))->hillHuds)    /* the hill markers */
#define OVERLAYS_HILL_HUDS_AT(o, i)   ((GameObject *)((QuadzillaOverlayManager *)((o)))->hillHuds[i])
#define OVERLAYS_SCORES(o)      ((GameObject **)((QuadzillaOverlayManager *)((o)))->hillScoreTexts)
#define OVERLAYS_SCORES_AT(o, i)      ((GameObject *)((QuadzillaOverlayManager *)((o)))->hillScoreTexts[i])
#define OVERLAYS_MESSAGES(o)    ((GameObject **)((QuadzillaOverlayManager *)((o)))->signs)
#define OVERLAYS_MESSAGES_AT(o, i)    (((GameObject **)((QuadzillaOverlayManager *)((o)))->signs)[i])
#define OVERLAYS_HILL_NEWS(o)   ((GameObject **)((QuadzillaOverlayManager *)((o)))->hillCapturedTexts)   /* (s32 msg[2]: the racer
                                                                          from 1, the hill) */
#define OVERLAYS_INFO_TEXT(o)   OVERLAYS_FIELD(o, infoText)
/* a hill HUD's markers (+0x3c: their list, the items at +4) */
#define HUD_MARKER(h, i)        ((*(GameObject ***)(*(u8 **)((u8 *)(h) + 0x3c) + 4))[i])

/* the engine's vector default constructor stores VU0 vf0 = (0, 0, 0, 1) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* 0x00220150 (204 B) the hilltop triggers' action (QuadzillaScene.cpp's
   HilltopTriggerAction): a racer entering on the ground stands on the hill
   (-1); leaving it in the air it has jumped off it (the hill, its model
   kept for the stunt's claim); anything else, nothing pending */
void HillKing_HillAction(CollisionObject *other, TriggerObject *trigger, void *data,
                         int entering)
{
    s32 *launch;
    s32 hill = ((HilltopTriggerAction *)data)->hill;
    s32 i;
    QuadzillaVehicle *quad;
    KingOfTheHillEvent *event = (KingOfTheHillEvent *)GAME()->event;
    struct QuadzillaRacers *racers = event->base.racers;

    for (i = 0; i < RACERS_COUNT(racers); i++) {
        quad = RACERS_VEHICLES(racers)[i];
        if (quad->base.base.detection->coll != other)
            continue;
        launch = &((s32 *)((u8 *)event + 0x1e4))[i];
        if (*launch >= 0)
            break;
        if (entering) {
            if (quad->onGround != 0) {
                *launch = -1;
                break;
            }
            *launch = -2;
            break;
        }
        if (*launch == -1 && quad->onGround == 0) {
            *launch = hill;
            event->launchModel[i] = ((HilltopTriggerAction *)data)->model;
            break;
        }
        *launch = -2;
        break;
    }
}

/* 0x00220220 (272 B) the racers' colors red, blue, green, yellow; no
   hills yet, the scores 0 */
KingOfTheHillEvent *KingOfTheHillEvent_ctor(KingOfTheHillEvent *self, int active)
{
    s32 i;

    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = KINGOFTHEHILL_VTABLE;
    self->base.iface.vptr = KINGOFTHEHILL_VTABLE2;
    VU0_SET_DEFAULT_ARRAY(&self->colors[0], &self->colors[4]);
    self->hills = NULL;
    self->hillCount = 0;
    {
        Vec4 t;

        t.x = 1.0f;
        t.y = 0.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->colors[0] = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 0.0f;
        t.z = 1.0f;
        t.w = 1.0f;
        self->colors[1] = t;
    }
    {
        Vec4 t;

        t.x = 0.0f;
        t.y = 1.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->colors[2] = t;
    }
    {
        Vec4 t;

        t.x = 1.0f;
        t.y = 1.0f;
        t.z = 0.0f;
        t.w = 1.0f;
        self->colors[3] = t;
    }
    for (i = 0; i < 4; i++) {
        self->launchModel[i] = NULL;
        self->launchHill[i] = -2;
        self->scores[i] = 0;
    }
    self->scoresChanged = 1;
    self->order = NULL;
    self->hillsChanged = 1;
    return self;
}

/* 0x00220330 (160 B) */
KingOfTheHillEvent *KingOfTheHillEvent_dtor(KingOfTheHillEvent *self, short flag)
{
    if (self != NULL) {
        self->base.base.vptr = KINGOFTHEHILL_VTABLE;
        self->base.iface.vptr = KINGOFTHEHILL_VTABLE2;
        if (self->hills != NULL)
            Mem_Free(self->hills, kFile, 118);
        if (self->order != NULL)
            Mem_Free(self->order, kFile, 119);
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002203d0 (616 B) vtable slot 10: the event's and the tree's, then
   the radars' hills and the markers; each hill placed 12 above the ground
   under its trigger; the order the racers'. NULL on a failure */
GameObject *KingOfTheHillEvent_Initialize(KingOfTheHillEvent *self)
{
    ToyList *triggers;
    BasicTrigger *t;
    int failed;
    s32 i;
    HilltopTriggerAction *action;

    failed = 0;
    if (QuadzillaEvent_Initialize(&self->base) == NULL)
        failed = 1;
    if (!failed &&
        !GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(KingOfTheHillEvent *))(self))
        failed = 1;
    for (i = 0; i < self->base.players; i++) {
        if (OVERLAYS_COMPASSES_AT(self->base.overlays, i) != NULL) {
            QuadzillaCompass_AddHills((QuadzillaCompass *)OVERLAYS_COMPASSES_AT(self->base.overlays, i), self);
            QuadzillaCompass_ColorHills(OVERLAYS_COMPASSES_AT(self->base.overlays, i), self);
        }
    }
    if (self->hillCount != 0) {
        for (i = 0; i < self->base.players; i++) {
            if (OVERLAYS_HILL_HUDS_AT(self->base.overlays, i) != NULL)
                QuadzillaHillScoreHud_Init(OVERLAYS_HILL_HUDS_AT(self->base.overlays, i), self->hillCount,
                                  self->hills);
        }
    }
    for (i = 0; triggers = self->base.scene->base.triggers, i < triggers->count; i++) {
        if (strncasecmp(((BasicTrigger *)triggers->items[i])->name, "Hill", 4) != 0)
            continue;
        t = (BasicTrigger *)self->base.scene->base.triggers->items[i];
        action = (HilltopTriggerAction *)t->actions[0];
        self->hills[action->hill - 1].pos = t->object->position;
        Terrain_GetGround(self->base.scene->base.terrain, &self->hills[action->hill - 1].pos,
                          NULL, 0, NULL);
        self->hills[action->hill - 1].pos.y += 12.0f;
    }
    self->order = (s32 *)Mem_AllocTemp(self->base.players << 2, kFile, 166);
    for (i = 0; i < self->base.players; i++)
        self->order[i] = i;
    if (!(failed))
        return &self->base.base;
    return NULL;
}

/* 0x00220640 (272 B) vtable slot 59: "KingOfTheHill"'s "NumberOfHills",
   then the event's; the hills unheld */
int KingOfTheHillEvent_ReadEventInfo(KingOfTheHillEvent *self, ParameterBlock *pb)
{
    int ok;
    s32 i;

    if (ParameterBlock_SelectSection(pb, "KingOfTheHill"))
        ParameterBlock_GetInt(pb, "NumberOfHills", 0, &self->hillCount);
    ok = QuadzillaEvent_ReadEventInfo(&self->base, pb);
    if (self->hillCount != 0) {
        self->hills = (KingHill *)Mem_AllocTemp(self->hillCount << 5, kFile, 194);
        for (i = 0; i < self->hillCount; i++) {
            self->hills[i].owner = -1;
            self->hills[i].points = 0.0f;
            self->hills[i].model = NULL;
            self->hills[i].pos.x = 0.0f;
            self->hills[i].pos.y = 0.0f;
            self->hills[i].pos.z = 0.0f;
            self->hills[i].pos.w = 1.0f;
        }
    }
    return ok;
}

/* 0x00220750 (136 B) vtable slot 12: a racer back on the ground (not
   flagged 0x20) has nothing pending unless it stands on a hill; then the
   event's */
int KingOfTheHillEvent_Tick(KingOfTheHillEvent *self, float dt)
{
    s32 i;
    struct QuadzillaRacers *racers = EVENT()->racers;
    QuadzillaVehicle *quad;

    for (i = 0; i < RACERS_COUNT(racers); i++) {
        quad = RACERS_VEHICLES(racers)[i];
        if (quad->onGround != 0 && !(REC_FLAGS(quad->base.base.driver) & 0x20) &&
            self->launchHill[i] != -1)
            self->launchHill[i] = -2;
    }
    return QuadzillaEvent_Tick(&self->base, dt);
}

/* the rendering camera's viewport */
typedef struct HillViewport {
    u32         x;
    u32         y;
    u32         w;
    u32         h;
    float       minZ;
    float       maxZ;
} HillViewport;

/* the camera's viewport copied as one record */
typedef struct HillView6_ {
    s32 r[6];
} HillView6_;

/* 0x002207e0 (552 B) vtable slot 14: the view's hill markers placed on the
   screen, those the terrain hides (or off screen) hidden */
int KingOfTheHillEvent_PrepareGeom(KingOfTheHillEvent *self)
{
    Vec4 screen;
    Vec4 hit;
    HillViewport vp;
    u32 clip;
    GameObject *hud;
    Camera *camera;
    s32 view;
    s32 i;

    view = GAME()->base.base.curCamera;
    Vec4_Default(&screen);
    Vec4_Default(&hit);
    camera = g_renderer->camera;
    *(HillView6_ *)&vp = *(HillView6_ *)&camera->vpX;
    if (OVERLAYS_HILL_HUDS(self->base.overlays)[view] != NULL) {
        for (i = 0; i < self->hillCount; i++) {
            if (Culler_Project(g_culler, g_renderer->camera, g_renderer->camera->viewProj,
                               &self->hills[i].pos, &screen, &clip) &&
                !Terrain_Intersect(self->base.scene->base.terrain, &g_renderer->camera->pos,
                                   &self->hills[i].pos, &hit, NULL, NULL, NULL)) {
                hud = OVERLAYS_HILL_HUDS(self->base.overlays)[view];
                QuadzillaHillScoreHud_Show(hud, i, 1);
                QuadzillaHillScoreHud_SetPos(OVERLAYS_HILL_HUDS(self->base.overlays)[view], i,
                                    (s32)((float)vp.x + screen.x),
                                    (s32)((float)(vp.h + vp.y) - screen.y));
            } else {
                QuadzillaHillScoreHud_Show(OVERLAYS_HILL_HUDS(self->base.overlays)[view], i, 0);
            }
        }
    }
    return GameObject_PrepareGeom(&self->base.base);
}

/* 0x00220a10 (320 B) vtable slot 15: the scores' overlays and radars
   refreshed, the markers recolored, when they changed */
int KingOfTheHillEvent_RenderPre3D(KingOfTheHillEvent *self)
{
    GameObject *o;
    s32 i;
    s32 j;
    s32 k;

    if (self->scoresChanged) {
        for (i = 0; i < self->base.players; i++) {
            o = OVERLAYS_SCORES_AT(self->base.overlays, i);
            if (o != NULL)
                OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
            o = OVERLAYS_COMPASSES_AT(self->base.overlays, i);
            if (o != NULL)
                QuadzillaCompass_ColorHills(o, self);
        }
        self->scoresChanged = 0;
    }
    if (self->hillsChanged) {
        for (j = 0; j < 4; j++) {
            if (OVERLAYS_HILL_HUDS_AT(self->base.overlays, j) != NULL) {
                for (k = 0; k < self->hillCount; k++)
                    QuadzillaHillScoreHud_SetOwner(OVERLAYS_HILL_HUDS_AT(self->base.overlays, j), k,
                                          self->hills[k].owner);
            }
        }
        self->hillsChanged = 0;
    }
    return GameObject_RenderPre3D(&self->base.base);
}

/* 0x00220b50 (444 B) racer's stunt worth points, jumped off its hill: a
   better one takes the hill (its holder a point less, racer one more; the
   flag in racer's color), the ranks redone and the news shown */
void KingOfTheHillEvent_Claim(KingOfTheHillEvent *self, float points, s32 racer)
{
    s32 hill = self->launchHill[racer];
    GameObject *o;
    s32 msg[2];
    s32 i;

    if (!(self->base.ended != 0 || hill < 1)) {
    if (!(self->hills[hill - 1].points < points))
        return;
    if (self->hills[hill - 1].owner >= 0)
        self->scores[self->hills[hill - 1].owner]--;
    self->scores[racer]++;
    self->hills[hill - 1].owner = racer;
    self->hills[hill - 1].points = points;
    self->hills[hill - 1].model = self->launchModel[racer];
    RenderableObject_ExchangeVec190((RenderableObject *)self->hills[hill - 1].model,
                                    self->colors[racer].x, self->colors[racer].y,
                                    self->colors[racer].z);
    KingOfTheHillEvent_Rank(self);
    if (OVERLAYS_MESSAGES_AT(self->base.overlays, racer) != NULL) {
        if (OVERLAYS_HILL_NEWS(self->base.overlays)[racer] != NULL) {
            msg[0] = racer + 1;
            msg[1] = hill;
            o = OVERLAYS_HILL_NEWS(self->base.overlays)[racer];
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32 *))(o, msg);
        }
        QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)OVERLAYS_MESSAGES_AT(self->base.overlays, racer), 3, 3.0f);
    }
    for (i = 0; i < 4; i++) {
        if (OVERLAYS_HILL_HUDS_AT(self->base.overlays, i) != NULL) {
            o = HUD_MARKER(OVERLAYS_HILL_HUDS_AT(self->base.overlays, i), hill - 1);
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
            self->hillsChanged = 1;
        }
    }
    self->scoresChanged = 1;
    }
}

/* 0x00220d10 (348 B) vtable slot 68: no stunts pending, the scores 0, the
   hills unheld and their flags white; the info texts hidden, the racers
   back on; then the event's */
int KingOfTheHillEvent_Restart(KingOfTheHillEvent *self)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        self->launchModel[i] = NULL;
        self->launchHill[i] = -2;
        self->scores[i] = 0;
    }
    if (self->hillCount != 0) {
        for (i = 0; i < self->hillCount; i++) {
            self->hills[i].owner = -1;
            self->hills[i].points = 0.0f;
            if (self->hills[i].model != NULL)
                RenderableObject_ExchangeVec190((RenderableObject *)self->hills[i].model,
                                                255.0f, 255.0f, 255.0f);
        }
    }
    if (EVENT()->overlays != NULL && OVERLAYS_INFO_TEXT(EVENT()->overlays) != NULL) {
        for (i = 0; i < GAME()->settings->players; i++)
            QuadzillaInfoText_Hide(OVERLAYS_INFO_TEXT(EVENT()->overlays), i);
    }
    QuadzillaRacers_ActivateAll(self->base.racers);
    self->hillsChanged = 1;
    self->scoresChanged = 1;
    return QuadzillaEvent_Restart(&self->base);
}

/* 0x00220e70 (432 B) the racers ranked by the hills they hold (ties by
   their points); the timers' overlays updated */
void KingOfTheHillEvent_Rank(KingOfTheHillEvent *self)
{
    GameObject *o;
    s32 start;
    s32 score;
    s32 count;
    s32 i;

    qsort(self->order, GAME()->settings->players, 4, QuadzillaSettings_CompareScores);
    start = 0;
    score = self->scores[self->order[0]];
    for (i = 1; i < (count = GAME()->settings->players); i++) {
        if (self->scores[self->order[i]] != score) {
            qsort(self->order + start, i - start, 4, Objectives_ComparePoints);
            score = self->scores[self->order[i]];
            start = i;
        }
    }
    qsort(self->order + start, count - start, 4, Objectives_ComparePoints);
    for (i = 0; i < GAME()->settings->players; i++)
        REC_POSITION(RACERS_VEHICLES(self->base.racers)[self->order[i]]->base.base.driver) = i + 1;
    for (i = 0; i < 4; i++) {
        o = OVERLAY_TIMER(self->base.overlays, i);
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
}

/* 0x00221020 (180 B) vtable slot 95 (interface slot 12): a racer's stunts
   over - landed, their points (x multiplier) claim the hill it jumped off;
   else nothing pending */
int KingOfTheHillEvent_OnStuntsEnd(KingOfTheHillEvent *self, float multiplier, void *rec,
                                   s32 landed)
{
    u8 *stunt;
    float points;
    s32 idx = REC_INDEX(rec);

    if (landed != 0) {
        points = 0.0f;
        for (stunt = REC_STUNTS(rec); stunt != NULL; stunt = STUNT_NEXT(stunt))
            points = points + STUNT_POINTS(stunt);
        points = points * multiplier;
        KingOfTheHillEvent_Claim(self, points, idx);
    } else {
        self->launchHill[idx] = -2;
    }
    return QuadzillaEvent_OnStuntsEnd(&self->base, rec, landed, multiplier);
}

/* 0x002210e0 (76 B) vtable slot 87 (interface slot 4): the racers stopped
   and the menu shown; then the event's */
int KingOfTheHillEvent_OnRaceOver(KingOfTheHillEvent *self)
{
    GameObject *menu;

    QuadzillaRacers_DeactivateAll(self->base.racers);
    menu = OVERLAYS_FIELD(self->base.overlays, summary);
    GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, 0, -1);
    return QuadzillaEvent_OnRaceOver(&self->base);
}

/* 0x00221130 (60 B) vtable slot 82: re-ranked first */
void KingOfTheHillEvent_Scored(KingOfTheHillEvent *self, void *rec)
{
    KingOfTheHillEvent_Rank(self);
    QuadzillaEvent_Scored(&self->base, rec);
}

/* 0x00221170 (8 B) interface slot 12 */
int KingOfTheHillEvent_OnStuntsEndThunk(RaceStatusEventInterface *iface, float multiplier,
                                        void *rec, s32 landed)
{
    return KingOfTheHillEvent_OnStuntsEnd((KingOfTheHillEvent *)((u8 *)iface - 0x30),
                                          multiplier, rec,
                                          landed);
}

/* 0x00221180 (8 B) interface slot 4 */
int KingOfTheHillEvent_OnRaceOverThunk(RaceStatusEventInterface *iface)
{
    return KingOfTheHillEvent_OnRaceOver((KingOfTheHillEvent *)((u8 *)iface - 0x30));
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x0042cb10 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042cb28 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042cb40 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042cb50 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x0042cb70 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x0042cb90 */
static const void *KingOfTheHillEvent_typeinfo_bases[] = {   /* 0x0042cba0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *KingOfTheHillEvent_typeinfo[2] = { "KingOfTheHillEvent", KingOfTheHillEvent_typeinfo_bases };  /* 0x0042cbc8 */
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
int QuadzillaEvent_Iface10Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface11Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface13Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface14Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface2Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface5Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface6Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_Iface8Thunk(struct RaceStatusEventInterface *);
int QuadzillaEvent_OnCountdownThunk(struct RaceStatusEventInterface *, float, float, float);
int QuadzillaEvent_OnGhostStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnGhostStopThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnLapRecordThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnOutOfTimeThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnPositionsThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnRaceStartThunk(struct RaceStatusEventInterface *, struct RaceStatus *);
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *KingOfTheHillEvent_vtable[] = {         /* 0x004578b0 */
    (void *)KingOfTheHillEvent_typeinfo, 0, (void *)KingOfTheHillEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)KingOfTheHillEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)KingOfTheHillEvent_Tick, (void *)GameObject_Slot13,
    (void *)KingOfTheHillEvent_PrepareGeom, (void *)KingOfTheHillEvent_RenderPre3D,
    (void *)QuadzillaEvent_Render3D, (void *)GameObject_RenderPost3D, (void *)GameObject_Pause,
    (void *)GameObject_LostFocus, (void *)GameObject_Restore, (void *)GameObject_HandleEvent,
    (void *)GameObject_KeyUp, (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket,
    (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};
void *KingOfTheHillEvent_vtable_30[] = {      /* 0x00457924 */
    (void *)KingOfTheHillEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaEvent_OnFinishThunk, (void *)KingOfTheHillEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)KingOfTheHillEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)QuadzillaEvent_OnRaceStartThunk, (void *)QuadzillaEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)KingOfTheHillEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers,
    (void *)QuadzillaEvent_BuildScene, (void *)QuadzillaEvent_BuildEffects,
    (void *)QuadzillaEvent_LoadShadows, (void *)QuadzillaEvent_AttachTree,
    (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin, (void *)QuadzillaEvent_Start,
    (void *)KingOfTheHillEvent_Restart, (void *)QuadzillaEvent_ActivateRacers, (void *)QuadzillaEvent_Slot70,
    (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaEvent_Exit, (void *)QuadzillaEvent_ArenaCenter,
    (void *)QuadzillaEvent_CloseMenus, (void *)QuadzillaEvent_ShowPopup, (void *)QuadzillaEvent_Quit,
    (void *)QuadzillaEvent_Finish, (void *)QuadzillaEvent_End, (void *)QuadzillaEvent_Slot79,
    (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81, (void *)KingOfTheHillEvent_Scored,
    (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer, (void *)QuadzillaEvent_Iface2,
    (void *)QuadzillaEvent_OnFinish, (void *)KingOfTheHillEvent_OnRaceOver, (void *)QuadzillaEvent_Iface6,
    (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8, (void *)QuadzillaEvent_OnTrigger,
    (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10, (void *)QuadzillaEvent_Iface11,
    (void *)KingOfTheHillEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13, (void *)QuadzillaEvent_OnStunt,
    (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart, (void *)QuadzillaEvent_OnGhostStop,
    (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu, (void *)QuadzillaEvent_OnOutOfTime,
    (void *)QuadzillaEvent_OnCountdown, (void *)QuadzillaEvent_OnRaceStart, (void *)QuadzillaEvent_OnAirTime,
};
