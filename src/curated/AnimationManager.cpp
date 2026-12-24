/* AnimationManager.cpp - curated reconstruction of the animation
 * manager's TU (0x20c910-0x20d9cf; no asserts, the name is ours):
 * AnimationManager (vtable 0x4572d0 : GameObject; g_animationManager),
 * which plays the toys' animations: a keyframed toy's sequences of
 * motions (each step chosen by its probability, blended or not, looping
 * or not) and a procedural toy's path; and the trigger actions that
 * start, change, hide and reset them. QuadzillaScene.cpp ends before it;
 * sunflare.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/toy.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/motion.h"             /* Motion */
#include "curated/search_node.h"
#include "curated/game.h"               /* Game.paused */
#include "curated/game_random.h"        /* Random_Range */
#include "curated/psx_audio.h"          /* SOUND_SLOT_* */
#include "curated/psx_render.h"
#include "curated/vu0.h"
#include "curated/v4.h"

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern void  Character_BlendTo(Character *self, CharacterMotion *e, int keepPhase); /* 0x0013ec10 */

#define ANIMATION_MANAGER_VTABLE    (AnimationManager_vtable)
#define VCALL(o, vp, slot, T)   VIRTUAL_CALL((o), vp, (slot), T)

AnimationManager *g_animationManager;           /* 0x004a74d0 */

/* the vector header (static initializer 0x44f254, not yet curated; not
   used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a7490 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a74a0 */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a74b0 */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a74c0 */

/* ---- the trigger actions ---- */

/* 0x0020c910 (48 B) a trigger action (data: the toy): its first sequence
   played on entering */
void AnimationManager_PlayAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                 int entering)
{
    if (entering != 0)
        AnimationManager_Play(g_animationManager, (KeyFramedModel *)data, 0, 0);
}

/* 0x0020c940 (76 B) a trigger action (data: the action): the toy's
   sequence stopped and its new one started now */
void AnimationManager_SequenceAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                     int entering)
{
    if (entering != 0) {
        AnimationSequenceChangeTriggerAction *a = (AnimationSequenceChangeTriggerAction *)data;

        AnimationManager_StopCurrent(g_animationManager, a->base.toy);
        AnimationManager_ChangeSequence(g_animationManager, a->base.toy, a->newSequence, 1);
    }
}

/* 0x0020c990 (48 B) a trigger action (data: the toy): hidden on
   entering */
void AnimationManager_HideAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                 int entering)
{
    GameObject *o;

    if (entering != 0) {
        o = ((KeyFramedModel *)data)->character->vbase;
        VCALL(o, vptr, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(o);
    }
}

/* 0x0020c9c0 (376 B) a trigger action (data: the action): the toy named
   back to its start, and the trigger named able to fire again */
void AnimationManager_ResetAction(CollisionObject *other, TriggerObject *trigger, void *data,
                                  int entering)
{
    ResetAnimationTriggerAction *a;
    ToyList *models;
    BasicTrigger *t;
    s32 toy, i, j;
    int found;

    if (entering != 0) {
        if (g_animationManager->models == NULL || g_animationManager->models->count == 0)
            return;
        a = (ResetAnimationTriggerAction *)data;
        for (toy = -1, i = 0; (models = g_animationManager->models, i < models->count) && toy == -1; i++)
            if (strcmp(a->animName, ((KeyFramedModel *)models->items[i])->refName) == 0)
                toy = i;
        AnimationManager_ResetModel(g_animationManager, 0.0f, (BasicDynamicModel *)models->items[toy],
                                    1, 1);
        for (found = 0, j = 0; j < a->triggers->count && !found; j++) {
            if (strcmp(a->triggerName, ((BasicTrigger *)a->triggers->items[j])->name) == 0) {
                t = (BasicTrigger *)a->triggers->items[j];
                BIT_OF(t->object->flags, 0, 4) = 0;
                found = 1;
            }
        }
    }
}

/* ---- AnimationManager ---- */

/* 0x0020cb40 (76 B) the manager (g_animationManager), at speed 1 */
AnimationManager *AnimationManager_ctor(AnimationManager *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = ANIMATION_MANAGER_VTABLE;
    self->dt = 0.0f;
    self->speed = 1.0f;
    self->models = NULL;
    g_animationManager = self;
    return self;
}

/* 0x0020cb90 (12 B) */
AnimationManager *AnimationManager_SetModels(AnimationManager *self, ToyList *models)
{
    self->models = models;
    return self;
}

/* 0x0020cba0 (1256 B) a keyframed toy a frame on: its next step chosen
   when there is none (the next active sequence when this one is not; a
   step whose probability is 100 or above roll; a sequence that does not
   loop ends), taken when the motion ended or, blending into a different
   motion, its transition is due; the character advanced (moved to its
   zone's space when the motion wraps) and the sounds due played */
void AnimationManager_UpdateKeyFramed(AnimationManager *self, KeyFramedModel *m, s32 roll)
{
    CollisionCharacter *c = m->character;
    Character *ch = (Character *)c;
    Motion *motion;
    s32 played;
    s32 ended;
    TriggeredAnimObjectSound *s;
    int due, done;
    u16 wrapped;
    s32 i, start, p;

    motion = ch->current->motion;
    due = 0;
    if (motion != NULL) {
        due = (motion->duration - m->elapsed < motion->transitionTime) ? 1 : 0;
        if (m->step == m->sequenceLengths[m->sequence] - 1 && m->loop[m->sequence] == 0)
            due = 0;
    }
    if (m->nextSequence == -1) {
        m->nextSequence = m->sequence;
        start = m->sequence;
        i = start;
        if (m->active[start] == 0) {
            while (m->active[i] == 0) {
                i++;
                if (i >= m->sequenceCount)
                    i = 0;
                if (i == start)
                    break;
            }
            if (m->active[i] == 1) {
                m->nextSequence = i;
                m->nextStep = -1;
            }
        }
        if (m->active[m->nextSequence] == 1) {
            done = 0;
            do {
                m->nextStep++;
                if (m->nextStep >= m->sequenceLengths[m->sequence]) {
                    if (m->loop[m->nextSequence] == 0) {
                        done = 1;
                        m->active[m->nextSequence] = 0;
                        m->nextStep--;
                        m->nextSequence = -1;
                    } else {
                        m->nextStep = 0;
                    }
                }
                if (!done) {
                    p = m->probabilities[m->nextSequence][m->nextStep];
                    if (p == 100)
                        done = 1;
                    else if (roll < p)
                        done = 1;
                }
            } while (!done);
            if (m->active[m->nextSequence] == 1)            /* (-1 read past, as the original) */
                if (KeyFramedModel_NextMotion(m) == KeyFramedModel_CurrentMotion(m))
                    m->changeMotion = 0;
                else
                    m->changeMotion = 1;
        } else {
            m->nextSequence = -1;
            m->nextStep = -1;
        }
    }
    if ((c->vbase->flags & GOFLAG_ACTIVE) && (ch->field_10 != 0 || (due && m->changeMotion != 0))
        && m->active[m->nextSequence] == 1) {
        m->step = m->nextStep;
        m->sequence = m->nextSequence;
        m->nextSequence = -1;
        m->elapsed = 0.0f;
        if (m->changeMotion != 0 && m->blend[m->sequence] != 0)
            Character_BlendTo(ch, KeyFramedModel_CurrentMotion(m), 0);
        else
            Character_SetMotion(ch, KeyFramedModel_CurrentMotion(m));
    }
    if ((c->vbase->flags & GOFLAG_ACTIVE) && ch->field_10 == 0) {
        wrapped = Motion_IsPast(ch->current->motion, ch->time + self->dt) && ch->current->motion->looping;
        m->elapsed += self->dt;
        Character_Update(ch, self->dt, 0, NULL);
        if (wrapped && c->model->placement->node != m->base.visSpace) {
            CollisionCharacter_RemoveFromSpace(c);
            CollisionCharacter_InsertInSpace(c, m->base.visSpace, m->base.collSpace, 2);
        } else {
            CollisionCharacter_UpdateSearch(c);
        }
        for (i = 0; i < m->base.soundCount; i++) {
            s = m->base.sounds[i];
            ended = ch->field_10;
            played = s->played;
            if ((ch->time > s->timeStart || ended != 0) && played == 0) {
                VCALL(s->voice, vptr, SOUND_SLOT_SET_POSITION, void (*)(PSXSound *, const Vec4 *))(
                    s->voice, &c->field_240);
                VCALL(m->base.sounds[i], vptr, 0x08, int (*)(TriggeredAnimObjectSound *))(
                    m->base.sounds[i]);
                m->base.sounds[i]->played = 1;
            }
        }
    }
}

/* 0x0020d090 (28 B) a procedural toy a frame on */
void AnimationManager_UpdateProcedural(AnimationManager *self, ProceduralModel *m)
{
    VCALL(m->car, base.vptr, GO_SLOT_TICK, int (*)(CarProcedural *, float))(m->car,
                                                                           self->dt);
}

/* 0x0020d0b0 (428 B) vtable slot 12: unless the game is paused, every toy
   a frame on at the manager's speed (one roll, 0-100, for them all) */
int AnimationManager_Tick(AnimationManager *self, float dt)
{
    BasicDynamicModel *t;
    s32 roll, i;

    if (((Game *)g_gameConfig)->paused != 0)
        return 1;
    roll = Random_Range(0, 100);
    self->dt = self->speed * dt;
    for (i = 0; i < self->models->count; i++) {
        t = (BasicDynamicModel *)self->models->items[i];
        if (t->kind == TOY_KEYFRAMED)
            AnimationManager_UpdateKeyFramed(self, (KeyFramedModel *)t, roll);
        else if (t->kind == TOY_PROCEDURAL)
            AnimationManager_UpdateProcedural(self, (ProceduralModel *)t);
    }
    return GameObject_Tick(&self->base, dt);
}

/* the sequence started (now, or when the character stands): from its
   first step, blended when the sequence blends; a one-step sequence that
   does not loop leaves the active ones (inlined twice) */
static inline void Toy_StartSequence(KeyFramedModel *m, s32 seq, s32 now)
{
    CollisionCharacter *c = m->character;
    Character *ch = (Character *)c;

    m->active[seq] = 1;
    m->nextSequence = -1;
    m->nextStep = -1;
    if (now == 0 && ch->field_10 == 0)
        return;
    ch->field_10 = 1;
    m->step = 0;
    m->sequence = seq;
    if (m->blend[m->sequence] != 0)
        Character_BlendTo(ch, KeyFramedModel_CurrentMotion(m), 0);
    else
        Character_SetMotion(ch, KeyFramedModel_CurrentMotion(m));
    ch->time = 0.0f;
    m->elapsed = 0.0f;
    Character_Update(ch, 0.0f, 0, NULL);
    CollisionCharacter_UpdateSearch(c);
    if (m->loop[m->sequence] == 0 && m->step == m->sequenceLengths[m->sequence] - 1)
        m->active[m->sequence] = 0;
}

/* 0x0020d260 (292 B) the toy's sequence seq started */
void AnimationManager_Play(AnimationManager *self, KeyFramedModel *m, s32 seq, s32 now)
{
    Toy_StartSequence(m, seq, now);
}

/* the toy index means (inlined three times) */
static inline KeyFramedModel *Manager_Toy(AnimationManager *self, s32 toy)
{
    ToyList *l = self->models;

    if ((l != NULL ? toy < l->count : 0) && 0 <= toy)
        return (KeyFramedModel *)l->items[toy];
    return NULL;
}

static inline u8 Manager_ToyValid(ToyList *l, s32 toy)
{
    return l != NULL && toy < l->count && toy >= 0;
}

/* 0x0020d390 (104 B) toy's sequence seq no longer active */
void AnimationManager_Stop(AnimationManager *self, s32 toy, s32 seq)
{
    ToyList *l = self->models;

    u8 ok = Manager_ToyValid(l, toy);

    if (ok) {
        KeyFramedModel *m = (KeyFramedModel *)l->items[toy];

        m->active[seq] = 0;
        m->nextSequence = -1;
        m->nextStep = -1;
    }
}

/* 0x0020d400 (376 B) toy's sequence named name started */
void AnimationManager_ChangeSequence(AnimationManager *self, s32 toy, const char *name, s32 now)
{
    ToyList *l = self->models;

    u8 ok = Manager_ToyValid(l, toy);

    if (ok) {
        KeyFramedModel *m = (KeyFramedModel *)l->items[toy];

        Toy_StartSequence(m, KeyFramedModel_FindSequence(m, name), now);
    }
}

/* 0x0020d580 (108 B) toy's playing sequence no longer active */
void AnimationManager_StopCurrent(AnimationManager *self, s32 toy)
{
    ToyList *l = self->models;

    u8 ok = Manager_ToyValid(l, toy);

    if (ok) {
        KeyFramedModel *m = (KeyFramedModel *)l->items[toy];

        m->active[m->sequence] = 0;
        m->nextSequence = -1;
        m->nextStep = -1;
    }
}

/* 0x0020d5f0 (120 B) every toy restarted at time t */
void AnimationManager_RestartAll(AnimationManager *self, float t)
{
    s32 i;

    if (self->models != NULL)
        for (i = 0; i < self->models->count; i++)
            AnimationManager_ResetToy(self, t, i, 1, 0);
}

/* 0x0020d670 (108 B) every toy back to its start */
void AnimationManager_Reset(AnimationManager *self)
{
    s32 i;

    if (self->models != NULL)
        for (i = 0; i < self->models->count; i++)
            AnimationManager_ResetToy(self, 0.0f, i, 1, 1);
}

/* 0x0020d6e0 (64 B) toy reset (ResetModel). 0 */
int AnimationManager_ResetToy(AnimationManager *self, float t, s32 toy, s32 restart, s32 full)
{
    if (self->models != NULL)
        return AnimationManager_ResetModel(self, t, (BasicDynamicModel *)self->models->items[toy],
                                           restart, full);
    return 0;
}

/* 0x0020d720 (580 B) a toy at time t (at least 0.0001): a car along its
   path; a character, when stopped or asked to, back to its sequence's
   first step (full: to the sequences it started with), moved to its zone
   and stopped again when that sequence does not go on; its sounds
   re-armed. 0 */
int AnimationManager_ResetModel(AnimationManager *self, float t, BasicDynamicModel *toy,
                                s32 restart, s32 full)
{
    KeyFramedModel *m = (KeyFramedModel *)toy;
    ProceduralModel *pm = (ProceduralModel *)toy;
    CollisionCharacter *c;
    Character *ch;
    int timed;
    s32 i;

    if (toy == NULL)
        return 0;
    timed = 1;
    if (t < 0.0001f) {
        t = 0.0001f;
        timed = 0;
    }
    if (toy->kind == TOY_KEYFRAMED) {
        c = m->character;
        ch = (Character *)c;
        if (ch->field_10 != 0 || restart != 0) {
            if (full != 0) {
                m->step = 0;
                m->sequence = m->startSequence;
                memcpy(m->active, m->startActive, m->sequenceCount << 2);
            } else {
                m->step = 0;
            }
            m->nextSequence = -1;
            m->nextStep = 0;
            Character_SetMotion(ch, KeyFramedModel_CurrentMotion(m));
            ch->time = 0.0f;
            m->elapsed = t;
            Character_Update(ch, t, 0, NULL);
            if (!(c->model->placement->node != m->base.visSpace)) {
                CollisionCharacter_UpdateSearch(c);
            } else {
                CollisionCharacter_RemoveFromSpace(c);
                CollisionCharacter_InsertInSpace(c, m->base.visSpace, m->base.collSpace, 2);
            }
        }
        if ((m->loop[m->sequence] == 0 || m->active[m->sequence] == 0) && full == 0) {
            ch->field_10 = 1;
            m->active[m->sequence] = 0;
        }
        if (m->active[m->sequence] == 0 && full != 0)
            ch->field_10 = 1;
    } else {
        VCALL(pm->car, base.vptr, CP_SLOT_SET_TIME,
              void (*)(CarProcedural *, float, s32))(pm->car, t, timed);
        if (timed)
            VCALL(pm->car, base.vptr, GO_SLOT_TICK,
                  int (*)(CarProcedural *, float))(pm->car, 0.0001f);
    }
    for (i = 0; i < toy->soundCount; i++)
        toy->sounds[i]->played = 0;
    return 0;
}

/* 0x0020d970 (96 B) vtable slot 0 */
AnimationManager *AnimationManager_dtor(AnimationManager *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = ANIMATION_MANAGER_VTABLE;
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0042b458 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0042b470 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0042b480 */
static const void *AnimationManager_typeinfo_bases[] = {     /* 0x0042b490 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *AnimationManager_typeinfo[2] = { "AnimationManager", AnimationManager_typeinfo_bases };    /* 0x0042b4a8 */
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
void *AnimationManager_vtable[] = {           /* 0x004572d0 */
    (void *)AnimationManager_typeinfo, 0, (void *)AnimationManager_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)AnimationManager_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
