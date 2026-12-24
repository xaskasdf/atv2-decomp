/* QuadzillaEventTreasure.cpp - curated reconstruction of TU
 * "QuadzillaEventTreasure.cpp" (0x2d01c0-0x2d18df, its name at 0x439460):
 * the treasure hunt (curated/quadzilla_event.h) - TreasureEvent, a
 * QuadzillaEvent whose treasures (TreasureTargets: the scene's triggers
 * the event file's "TreasureGroup<n>" sections name, each with the toy its
 * first action hides) are shown a group at a time; a racer driving through
 * one finds it (Treasure_Action, the "Treasure" trigger action's). A group
 * cleared, the next one, picked at random among those not shown yet, comes
 * 6 s later; the hunt is over once "NumberOfTargets" are found. The
 * targets' ContainerList instantiation and the interface thunks close the
 * TU. PSXSprite.cpp ends before it; QuadzillaUIManagers.cpp follows at
 * 0x2d18e0.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_vehicle.h"
#include "curated/quadzilla_racers.h"   /* QuadzillaRacers_* */
#include "curated/quadzilla_camera.h"
#include "curated/psx_audio.h"          /* PSXSoundGroup_DestroySound, SOUND_SLOT_PLAY */
#include "curated/game_random.h"        /* rand */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, stricmp, memset, memcpy */
#include "curated/vu0.h"
#include "curated/v4.h"

extern "C" int   strcmp(const char *a, const char *b);                              /* 0x0036f8b8 */
extern void  qsort(void *base, u32 count, u32 size,
                   int (*compare)(const void *, const void *));                 /* FUN_0036dd98 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */
/* the overlays' (QuadzillaOverlays.cpp) and the objectives' comparison
   (QuadzillaObjectives.cpp; not yet curated) */
extern int   Objectives_ComparePoints(const void *a, const void *b);            /* 0x002fa120 the
                                                                                   records' points
                                                                                   (+0x104), the
                                                                                   higher first */

static const char kFile[] = "QuadzillaEventTreasure.cpp";
static const char kListFile[] = "ContainerList.h";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define TREASURE()              ((TreasureEvent *)GAME()->event)
#define GO_CALL(o, slot, T)     VIRTUAL_CALL(((GameObject *)(o)), vptr, (slot), T)
#define TREASURE_NEXT_GROUP     6.0f    /* s from a group cleared to the next */
#define MSG_ALL_FOUND           6       /* the messages' kinds */
#define MSG_NEXT_GROUP          0xf

/* the overlay manager's (QuadzillaOverlayManager, not yet curated) */
#define OVERLAYS_INFO_TEXT(o)   OVERLAYS_FIELD(o, infoText)
#define OVERLAYS_MESSAGES(o)    ((GameObject **)((QuadzillaOverlayManager *)((o)))->signs)
#define OVERLAYS_MESSAGES_AT(o, i)    ((GameObject *)((QuadzillaOverlayManager *)((o)))->signs[i])
#define OVERLAYS_COMPASSES(o)   ((GameObject **)((QuadzillaOverlayManager *)((o)))->compasses)
#define OVERLAYS_COMPASSES_AT(o, i)   ((GameObject *)((QuadzillaOverlayManager *)((o)))->compasses[i])
#define OVERLAYS_MENU(o)        OVERLAYS_FIELD(o, summary)
#define OVERLAYS_1B4(o)         ((GameObject **)((QuadzillaOverlayManager *)((o)))->foundTexts)   /* a racer's: updated
                                                                          after its find */
#define OVERLAYS_1C4(o)         ((GameObject **)((QuadzillaOverlayManager *)((o)))->leftTexts)   /* a player's: updated
                                                                          after any find */
#define OVERLAYS_1C4_AT(o, i)  ((GameObject *)((QuadzillaOverlayManager *)((o)))->leftTexts[i])
#define OVERLAYS_290(o)         ((GameObject **)((QuadzillaOverlayManager *)((o)))->nextGroupTexts)   /* updated while the next
                                                                          group comes */

/* the vector header (static initializer 0x0044ff70, not yet curated) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004a91b0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);      /* 0x004a91c0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);      /* 0x004a91d0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);      /* 0x004a91e0 (not used) */

/* 0x002d01c0 (68 B) qsort's: the racers (indices) by treasures found, the
   more first (never 0) */
int Treasure_CompareFound(const void *a, const void *b)
{
    TreasureEvent *e = TREASURE();

    if (e->found[*(const s32 *)a] > e->found[*(const s32 *)b])
        return -1;
    return 1;
}

/* 0x002d0210 (132 B) the "Treasure" trigger action's (QuadzillaScene.cpp's
   TreasureTriggerAction): a racer entering the trigger (its springs' body
   the one entering) finds its treasure */
void Treasure_Action(CollisionObject *other, TriggerObject *trigger, void *data, int entering)
{
    s32 i = 0;

    if (entering) {
        for (; i < RACERS_COUNT(TREASURE()->base.racers); i++) {
            if ((void *)RACERS_VEHICLES(TREASURE()->base.racers)[i]->base.base.springs->body == other->field_7c) {
                TreasureEvent_Found(TREASURE(), i, trigger);
                break;
            }
        }
    }
}

/* 0x002d02a0 (20 B) */
TreasureTarget *TreasureTarget_ctor(TreasureTarget *self)
{
    self->trigger = NULL;
    self->toy = NULL;
    self->group = 0;
    return self;
}

/* 0x002d02c0 (68 B) */
TreasureTarget *TreasureTarget_dtor(TreasureTarget *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* 0x002d0310 (252 B) no treasures yet; the lists made */
TreasureEvent *TreasureEvent_ctor(TreasureEvent *volatile self, int active)
{
    QuadzillaEvent_ctor(&self->base, active);
    self->base.base.vptr = TREASUREEVENT_VTABLE;
    self->base.iface.vptr = TREASUREEVENT_VTABLE2;
    ContainerList_Int_ctor(&self->groupsUsed);
    ContainerList_Target_ctor(&self->targets);
    self->found[0] = 0;
    self->found[1] = 0;
    self->found[2] = 0;
    self->found[3] = 0;
    self->remaining = 0;
    self->targetCount = 0;
    self->done = 0;
    self->state = TREASURE_WAITING;
    self->groupCount = 0;
    self->groupLeft = 0;
    self->group = 0;
    ContainerList_Int_Init(&self->groupsUsed, 1, 0x10);
    self->order = NULL;
    ContainerList_Target_Init(&self->targets, 1, 0x10);
    self->groups = NULL;
    self->sound = NULL;
    self->nextGroup = 0.0f;
    return self;
}

/* 0x002d0410 (84 B) ~ContainerList<TreasureTarget *> (the groups' array
   destroys them) */
ContainerList *ContainerList_Target_dtor(ContainerList *self, short flag)
{
    if (self != NULL) {
        Mem_FreeUntagged(self->items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002d0470 (284 B) vtable slot 0: the targets deleted, the groups, the
   order and the sound freed */
TreasureEvent *TreasureEvent_dtor(TreasureEvent *self, short flag)
{
    TreasureTarget *t;

    if (self != NULL) {
        self->base.base.vptr = TREASUREEVENT_VTABLE;
        self->base.iface.vptr = TREASUREEVENT_VTABLE2;
        while (self->targets.count != 0) {
            t = ContainerList_Target_Get(&self->targets, 0);
            ContainerList_Target_Remove(&self->targets, 0);
            TreasureTarget_dtor(t, 1);
        }
        if (self->groups != NULL)
            __destroy_new_array(self->groups, (void *)ContainerList_Target_dtor);
        if (self->order != NULL)
            Mem_Free(self->order, kFile, 0x69);
        if (self->sound != NULL)
            PSXSoundGroup_DestroySound(GAME()->sfxGroup, (PSXSound *)self->sound);
        if (&self->targets != NULL)
            Mem_FreeUntagged(self->targets.items);
        if (&self->groupsUsed != NULL)
            Mem_FreeUntagged(self->groupsUsed.items);
        QuadzillaEvent_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x002d0590 (260 B) vtable slot 10: the find's sound, the event's, then
   the treasures hidden but the first group's; the order the racers' */
GameObject *TreasureEvent_Initialize(TreasureEvent *self)
{
    s32 i;
    int failed = 0;

    QuadzillaAudio_LoopSound(&self->sound, "iconhit.vag", 1, GAME()->sfxGroup);
    if (QuadzillaEvent_Initialize(&self->base) == NULL)
        failed = 1;
    if (!failed && !GO_CALL(self, EVENT_SLOT_ATTACH_TREE, int (*)(TreasureEvent *))(self))
        failed = 1;
    TreasureEvent_HideAll(self);
    TreasureEvent_ShowGroup(self, 0);
    ContainerList_Int_Add(&self->groupsUsed, 0);
    self->order = (s32 *)Mem_AllocTemp(self->base.players << 2, kFile, 0x87);
    for (i = 0; i < self->base.players; i++)
        self->order[i] = i;
    if (!(failed))
        return &self->base.base;
    return NULL;
}

/* 0x002d06a0 (176 B) the groups' lists */
void TreasureEvent_MakeGroups(TreasureEvent *self)
{
    s32 n = self->groupCount;
    s32 i;

    self->groups = (ContainerList *)__construct_new_array(
        Mem_Alloc(n * 0x14 + 0x10, kFile, 0x99), (void *)ContainerList_Target_ctor,
        (void *)ContainerList_Target_dtor, 0x14, n);
    for (i = 0; i < self->groupCount; i++)
        ContainerList_Target_Init(&self->groups[i], 1, 0x10);
}

/* 0x002d0750 (720 B) vtable slot 59: "TreasureHunt"'s "NumberOfTargets",
   "NumberOfGroups"; each "TreasureGroup<n>"'s "NumberOfTriggers" and
   "Trigger<k>"s - the scene's trigger of the name (the first, any case)
   made a target of the group, with the keyframed toy its first action
   names; then the event's */
int TreasureEvent_ReadEventInfo(TreasureEvent *self, ParameterBlock *pb)
{
    s32 triggerCount;
    s32 k;
    char key[0x110];
    s32 m;
    s32 g;
    char section[0x110];
    BasicTrigger *trigger;
    char name[0x110];
    TreasureTarget *t;
    KeyFramedModel *toy;
    ToyList *list;
    s32 j;
    void *p;
    char toyName[0x10c];

    if (ParameterBlock_SelectSection(pb, "TreasureHunt"))
        ParameterBlock_GetInt(pb, "NumberOfTargets", 0, &self->targetCount);
    ParameterBlock_GetInt(pb, "NumberOfGroups", 1, &self->groupCount);
    TreasureEvent_MakeGroups(self);
    for (g = 1; g <= self->groupCount; g++) {
        snprintf(section, 0x104, "TreasureGroup%d", g);
        if (!ParameterBlock_SelectSection(pb, section))
            continue;
        ParameterBlock_GetInt(pb, "NumberOfTriggers", 0, &triggerCount);
        for (k = 1; k <= triggerCount; k++) {
            snprintf(key, 0x104, "Trigger%d", k);
            ParameterBlock_GetString(pb, key, "", name, -1);
            for (j = 0; list = self->base.scene->base.triggers, j < list->count; j++) {
                if (stricmp(name, ((BasicTrigger *)list->items[j])->name) != 0)
                    continue;
                t = (__typeof__(t))Mem_New(0xc, kFile, 0xbc);
                if (t != NULL)
                    t = (__typeof__(t))TreasureTarget_ctor((TreasureTarget *)t);
                t->group = g - 1;
                t->trigger = (BasicTrigger *)self->base.scene->base.triggers->items[j];
                trigger = (BasicTrigger *)self->base.scene->base.triggers->items[j];
                strcpy(toyName, ((HideAnimationTriggerAction *)trigger->actions[0])->animName);
                for (m = 0; list = self->base.scene->base.dynamicModels, m < list->count; m++) {
                    toy = (KeyFramedModel *)list->items[m];
                    if (toy->base.kind == TOY_KEYFRAMED && strcmp(toy->refName, toyName) == 0) {
                        t->toy = toy;
                        break;
                    }
                }
                ContainerList_Target_Add(&self->targets, t);
                ContainerList_Target_Add(&self->groups[g - 1], t);
                break;
            }
        }
    }
    self->remaining = self->targetCount;
    return QuadzillaEvent_ReadEventInfo(&self->base, pb);
}

/* 0x002d0a20 (848 B) vtable slot 12: all found, "All Treasures Collected"
   for 5 s and the end; a group cleared, a message held and the players'
   clocks held for 6 s, then a group not shown yet (from a random one on)
   shown; then the event's */
int TreasureEvent_Tick(TreasureEvent *self, float dt)
{
    GameObject *o;
    s32 i;

    if (self->remaining == 0 && self->done == 0) {
        for (i = 0; i < 4; i++) {
            o = OVERLAYS_MESSAGES_AT(self->base.overlays, i);
            if (o != NULL) {
                QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)o, MSG_ALL_FOUND, 5.0f);
                QuadzillaSignageOverlay_SetMessageText(OVERLAYS_MESSAGES_AT(self->base.overlays, i), 0,
                                                 "All Treasures Collected");
            }
        }
        self->done = 1;
        TreasureEvent_End(self);
    }
    if (self->groupLeft == 0 && self->done == 0) {
        if (self->nextGroup == 0.0f) {
            self->nextGroup = TREASURE_NEXT_GROUP;
            for (i = 0; i < 4; i++) {
                o = (GameObject *)((QuadzillaOverlayManager *)self->base.overlays)->nextGroupTexts[i];
                if (o != NULL)
                    OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
                o = OVERLAYS_MESSAGES_AT(self->base.overlays, i);
                if (o != NULL)
                    QuadzillaSignageOverlay_ShowMessage((QuadzillaSignageOverlay *)o, MSG_NEXT_GROUP, -1.0f);
                if (i < RACERS_COUNT(self->base.racers))
                    REC_FLAGS(RACERS_VEHICLES(self->base.racers)[i]->base.base.driver) |=
                        RECF_CLOCK_HELD;
            }
        } else {
            self->nextGroup -= dt;
            for (i = 0; i < 4; i++) {
                o = (GameObject *)((QuadzillaOverlayManager *)self->base.overlays)->nextGroupTexts[i];
                if (o != NULL)
                    OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
            }
            if (self->nextGroup <= 0.0f) {
                self->nextGroup = 0.0f;
                FTOI_STORE_S(i, (float)self->groupCount * (4.656613e-10f * (float)rand()));
                while (!ContainerList_Int_AddUnique(&self->groupsUsed, i)) {
                    i++;
                    i %= self->groupCount;
                }
                TreasureEvent_ShowGroup(self, i);
                for (i = 0; i < 4; i++) {
                    o = OVERLAYS_MESSAGES_AT(self->base.overlays, i);
                    if (o != NULL)
                        QuadzillaSignageOverlay_HideMessage(o, MSG_NEXT_GROUP);
                    if (i < RACERS_COUNT(self->base.racers))
                        REC_FLAGS(RACERS_VEHICLES(self->base.racers)[i]->base.base.driver) &=
                            ~RECF_CLOCK_HELD;
                }
            }
        }
    }
    return QuadzillaEvent_Tick(&self->base, dt);
}

/* 0x002d0d70 (432 B) racer found trigger's treasure (while hunting): its
   count up, the group's target taken out, the sound, the racers ranked,
   the radars and the players' overlays updated */
void TreasureEvent_Found(TreasureEvent *self, s32 racer, TriggerObject *trigger)
{
    GameObject *o;
    TreasureTarget *t;
    ContainerList *group;
    s32 i;

    if (self->state != TREASURE_HUNTING)
        return;
    self->found[racer]++;
    self->remaining--;
    self->groupLeft--;
    GO_CALL(self->sound, SOUND_SLOT_PLAY, void (*)(void *, s32))(self->sound, 0);
    for (i = 0; group = &self->groups[self->group], i < group->count; i++) {
        t = ContainerList_Target_Get(group, i);
        if (trigger == t->trigger->object) {
            ContainerList_Target_Remove(&self->groups[self->group], i);
            break;
        }
    }
    if (self->remaining < 0)
        self->remaining = 0;
    TreasureEvent_Rank(self);
    for (i = 0; i < self->base.players; i++) {
        o = OVERLAYS_1C4_AT(self->base.overlays, i);
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
        o = OVERLAYS_COMPASSES_AT(self->base.overlays, i);
        if (o != NULL)
            QuadzillaCompass_SetTargets((QuadzillaCompass *)o, &self->groups[self->group]);
    }
    o = OVERLAYS_1B4(self->base.overlays)[racer];
    if (o != NULL)
        OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
}

/* 0x002d0f20 (432 B) the racers ranked by treasures found (ties by their
   points), their positions set, the timers' overlays updated */
void TreasureEvent_Rank(TreasureEvent *self)
{
    GameObject *o;
    s32 start;
    s32 found;
    s32 count;
    s32 i;

    qsort(self->order, SETTINGS()->players, 4, Treasure_CompareFound);
    start = 0;
    found = self->found[self->order[0]];
    for (i = 1; i < (count = SETTINGS()->players); i++) {
        if (self->found[self->order[i]] != found) {
            qsort(self->order + start, i - start, 4, Objectives_ComparePoints);
            found = self->found[self->order[i]];
            start = i;
        }
    }
    qsort(self->order + start, count - start, 4, Objectives_ComparePoints);
    for (i = 0; i < SETTINGS()->players; i++)
        REC_POSITION(RACERS_VEHICLES(self->base.racers)[self->order[i]]->base.base.driver) = i + 1;
    for (i = 0; i < 4; i++) {
        o = OVERLAY_TIMER(self->base.overlays, i);
        if (o != NULL)
            OVERLAY_CALL(o, OVERLAY_SLOT_SHOW, void (*)(GameObject *, s32))(o, 0);
    }
}

/* 0x002d10d0 (272 B) the hunt over: the winners counted (not used), the
   racers held and off, the end menu */
void TreasureEvent_End(TreasureEvent *self)
{
    GameObject *menu;
    s32 winners[4];
    s32 i;
    s32 best = self->found[0];
    s32 n = 1;
    s32 k;
    s32 *w;

    self->state = TREASURE_OVER;
    *(w = winners) = 0;
    for (i = 1, k = 4; i < SETTINGS()->players; k += 4, i++) {
        s32 f = *(s32 *)((u8 *)self + k + 0x1c0);

        if (best < f) {
            *w = i;
            best = *(s32 *)((u8 *)self + k + 0x1c0);
            n = 1;
        } else if (f == best) {
            n++;
            winners[n - 1] = i;
        }
    }
    for (i = 0; i < SETTINGS()->players; i++)
        RACERS_VEHICLES(self->base.racers)[i]->inputBlocked = 1;
    QuadzillaRacers_DeactivateAll(self->base.racers);
    menu = OVERLAYS_MENU(self->base.overlays);
    GO_CALL(menu, MENU_SLOT_SHOW, void (*)(GameObject *, s32, s32))(menu, 0, -1);
}

/* 0x002d11e0 (148 B) every treasure hidden: its trigger fired (off), its
   toy deactivated; no group shown */
void TreasureEvent_HideAll(TreasureEvent *self)
{
    TreasureTarget *t;
    GameObject *o;
    s32 i;

    for (i = 0; i < self->targets.count; i++) {
        t = ContainerList_Target_Get(&self->targets, i);
        BIT_OF(t->trigger->object->flags, 0, 4) = 1;
        o = t->toy->character->vbase;
        GO_CALL(o, GO_SLOT_DEACTIVATE_TREE, void (*)(GameObject *))(o);
    }
    ContainerList_Int_Clear(&self->groupsUsed);
}

/* 0x002d1280 (276 B) group's treasures shown (their triggers armed, their
   toys active), on the radars */
void TreasureEvent_ShowGroup(TreasureEvent *self, s32 group)
{
    TreasureTarget *t;
    GameObject *o;
    s32 i;

    for (i = 0; i < self->groups[group].count; i++) {
        t = ContainerList_Target_Get(&self->groups[group], i);
        BIT_OF(t->trigger->object->flags, 0, 4) = 0;
        o = t->toy->character->vbase;
        GO_CALL(o, GO_SLOT_ACTIVATE_TREE, void (*)(GameObject *))(o);
    }
    self->group = group;
    self->groupLeft = self->groups[group].count;
    for (i = 0; i < self->base.players; i++) {
        o = OVERLAYS_COMPASSES_AT(self->base.overlays, i);
        if (o != NULL)
            QuadzillaCompass_SetTargets((QuadzillaCompass *)o, &self->groups[group]);
    }
}

/* 0x002d13a0 (168 B) the groups filled again with all their targets */
void TreasureEvent_Regroup(TreasureEvent *self)
{
    TreasureTarget *t;
    s32 i;

    for (i = 0; i < self->groupCount; i++)
        ContainerList_Target_Clear(&self->groups[i]);
    for (i = 0; i < self->targets.count; i++) {
        t = ContainerList_Target_Get(&self->targets, i);
        ContainerList_Target_Add(&self->groups[t->group], t);
    }
}

/* 0x002d1450 (248 B) vtable slot 68: the hunt reset (slot 70; 0 when it
   fails), the info texts away, the racers free and on; the event's */
int TreasureEvent_Restart(TreasureEvent *self)
{
    s32 i;

    if (!GO_CALL(self, EVENT_SLOT_70, int (*)(TreasureEvent *))(self))
        return 0;
    if (EVENT()->overlays != NULL && OVERLAYS_INFO_TEXT(EVENT()->overlays) != NULL) {
        for (i = 0; i < SETTINGS()->players; i++)
            QuadzillaInfoText_Hide(OVERLAYS_INFO_TEXT(EVENT()->overlays), i);
    }
    for (i = 0; i < SETTINGS()->players; i++)
        RACERS_VEHICLES(self->base.racers)[i]->inputBlocked = 0;
    QuadzillaRacers_ActivateAll(self->base.racers);
    return QuadzillaEvent_Restart(&self->base);
}

/* 0x002d1550 (108 B) vtable slot 70: every treasure back in its group, the
   first group shown, none found; the event's (1) */
int TreasureEvent_Reset(TreasureEvent *self)
{
    TreasureEvent_HideAll(self);
    TreasureEvent_Regroup(self);
    TreasureEvent_ShowGroup(self, 0);
    ContainerList_Int_Add(&self->groupsUsed, 0);
    self->found[0] = 0;
    self->found[1] = 0;
    self->found[2] = 0;
    self->found[3] = 0;
    self->remaining = self->targetCount;
    self->done = 0;
    self->state = TREASURE_WAITING;
    return QuadzillaEvent_Slot70(&self->base);
}

/* 0x002d15c0 (12 B) vtable slot 105 (interface slot 23): the hunt on; the
   event's */
int TreasureEvent_OnRaceStart(TreasureEvent *self, struct RaceStatus *status)
{
    self->state = TREASURE_HUNTING;
    return QuadzillaEvent_OnRaceStart(&self->base, status);
}

/* 0x002d15d0 (32 B) vtable slot 87 (interface slot 4): the race over is
   the hunt's end. 0 */
int TreasureEvent_OnRaceOver(TreasureEvent *self)
{
    TreasureEvent_End(self);
    return 0;
}

/* 0x002d15f0 (60 B) vtable slot 82: the racers ranked; the event's */
void TreasureEvent_Scored(TreasureEvent *self, void *rec)
{
    TreasureEvent_Rank(self);
    QuadzillaEvent_Scored(&self->base, rec);
}

/* ---- ContainerList<TreasureTarget *> (ContainerList.h) ---- */

/* 0x002d1630 (48 B) */
ContainerList *ContainerList_Target_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x002d1660 (124 B) allocates capacity slots */
int ContainerList_Target_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x002d16e0 (124 B) appends, growing by growBy */
int ContainerList_Target_Add(ContainerList *self, TreasureTarget *t)
{
    if (!(self->count < self->capacity ||
        ContainerList_Target_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    ((TreasureTarget **)self->items)[self->count] = t;
        self->count++;
        return 1;
}

/* 0x002d1760 (92 B) item i replaced by the last. Whether one was */
int ContainerList_Target_Remove(ContainerList *self, s32 i)
{
    if (!(self->count > 0 && self->items != NULL && i < self->count)) {
        return 0;
    }
    ((TreasureTarget *)self->items[i]) = ((TreasureTarget *)self->items[self->count - 1]);
        self->count--;
        return 1;
}

/* 0x002d17c0 (20 B) */
TreasureTarget *ContainerList_Target_Get(ContainerList *self, s32 i)
{
    return ((TreasureTarget **)self->items)[i];
}

/* 0x002d17e0 (56 B) empties */
void ContainerList_Target_Clear(ContainerList *self)
{
    memset(self->items, 0, self->count << 2);
    self->count = 0;
}

/* 0x002d1820 (152 B) the items moved to capacity slots (only to grow).
   Whether they were */
int ContainerList_Target_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void **old;

    if (capacity <= self->capacity)
        return 0;
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}

/* 0x002d18c0 (8 B) */
int TreasureEvent_OnRaceStartThunk(RaceStatusEventInterface *iface, struct RaceStatus *status)
{
    return TreasureEvent_OnRaceStart((TreasureEvent *)((u8 *)iface - 0x30), status);
}

/* 0x002d18d0 (8 B) */
int TreasureEvent_OnRaceOverThunk(RaceStatusEventInterface *iface)
{
    return TreasureEvent_OnRaceOver((TreasureEvent *)((u8 *)iface - 0x30));
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *RaceStatusEventInterface_typeinfo[2] = { "RaceStatusEventInterface", 0 }; /* 0x00439550 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00439568 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00439580 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00439590 */
static const void *QuadzillaEvent_typeinfo_bases[] = {       /* 0x004395b0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *QuadzillaEvent_typeinfo[2] = { "QuadzillaEvent", QuadzillaEvent_typeinfo_bases };      /* 0x004395d0 */
static const void *TreasureEvent_typeinfo_bases[] = {        /* 0x004395e0 */
    (void *)RaceStatusEventInterface_typeinfo, (void *)48, (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, (void *)QuadzillaEvent_typeinfo, 0, 0, 0,
};
static const void *TreasureEvent_typeinfo[2] = { "TreasureEvent", TreasureEvent_typeinfo_bases };       /* 0x00439608 */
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
int QuadzillaEvent_OnResetTimerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *);
int QuadzillaEvent_OnTriggerThunk(struct RaceStatusEventInterface *, struct RaceStatus *, void *, void *);
int RaceStatusEventInterface_Slot19(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot20(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot21(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot25(struct RaceStatusEventInterface *);
int RaceStatusEventInterface_Slot26(struct RaceStatusEventInterface *);
void *TreasureEvent_vtable[] = {              /* 0x0045e4e0 */
    (void *)TreasureEvent_typeinfo, 0, (void *)TreasureEvent_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)QuadzillaEvent_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)QuadzillaEvent_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)TreasureEvent_Initialize,
    (void *)GameObject_TickInactive, (void *)TreasureEvent_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)QuadzillaEvent_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)QuadzillaEvent_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};
void *TreasureEvent_vtable_30[] = {           /* 0x0045e554 */
    (void *)TreasureEvent_typeinfo, (void *)-48, (void *)QuadzillaEvent_OnLapThunk,
    (void *)QuadzillaEvent_OnResetTimerThunk, (void *)QuadzillaEvent_Iface2Thunk,
    (void *)QuadzillaEvent_OnFinishThunk, (void *)TreasureEvent_OnRaceOverThunk,
    (void *)QuadzillaEvent_Iface5Thunk, (void *)QuadzillaEvent_Iface6Thunk,
    (void *)QuadzillaEvent_OnTriggerThunk, (void *)QuadzillaEvent_Iface8Thunk,
    (void *)QuadzillaEvent_OnPositionsThunk, (void *)QuadzillaEvent_Iface10Thunk,
    (void *)QuadzillaEvent_Iface11Thunk, (void *)QuadzillaEvent_OnStuntsEndThunk,
    (void *)QuadzillaEvent_Iface13Thunk, (void *)QuadzillaEvent_Iface14Thunk,
    (void *)QuadzillaEvent_OnGhostStartThunk, (void *)QuadzillaEvent_OnGhostStopThunk,
    (void *)QuadzillaEvent_OnLapRecordThunk, (void *)QuadzillaEvent_OnCountdownThunk,
    (void *)RaceStatusEventInterface_Slot19, (void *)RaceStatusEventInterface_Slot20,
    (void *)RaceStatusEventInterface_Slot21, (void *)QuadzillaEvent_OnOutOfTimeThunk,
    (void *)TreasureEvent_OnRaceStartThunk, (void *)QuadzillaEvent_OnAirTimeThunk,
    (void *)RaceStatusEventInterface_Slot25, (void *)RaceStatusEventInterface_Slot26,
    (void *)QuadzillaEvent_SetLayout, (void *)QuadzillaEvent_LoadScene, (void *)QuadzillaEvent_ReadTrackInfo,
    (void *)TreasureEvent_ReadEventInfo, (void *)QuadzillaEvent_LoadRacers, (void *)QuadzillaEvent_BuildScene,
    (void *)QuadzillaEvent_BuildEffects, (void *)QuadzillaEvent_LoadShadows,
    (void *)QuadzillaEvent_AttachTree, (void *)QuadzillaEvent_CreateSounds, (void *)QuadzillaEvent_Begin,
    (void *)QuadzillaEvent_Start, (void *)TreasureEvent_Restart, (void *)QuadzillaEvent_ActivateRacers,
    (void *)TreasureEvent_Reset, (void *)QuadzillaEvent_ResetReplays, (void *)QuadzillaEvent_Exit,
    (void *)QuadzillaEvent_ArenaCenter, (void *)QuadzillaEvent_CloseMenus, (void *)QuadzillaEvent_ShowPopup,
    (void *)QuadzillaEvent_Quit, (void *)QuadzillaEvent_Finish, (void *)QuadzillaEvent_End,
    (void *)QuadzillaEvent_Slot79, (void *)QuadzillaEvent_PositionPoints, (void *)QuadzillaEvent_Slot81,
    (void *)TreasureEvent_Scored, (void *)QuadzillaEvent_OnLap, (void *)QuadzillaEvent_OnResetTimer,
    (void *)QuadzillaEvent_Iface2, (void *)QuadzillaEvent_OnFinish, (void *)TreasureEvent_OnRaceOver,
    (void *)QuadzillaEvent_Iface6, (void *)QuadzillaEvent_Iface5, (void *)QuadzillaEvent_Iface8,
    (void *)QuadzillaEvent_OnTrigger, (void *)QuadzillaEvent_OnPositions, (void *)QuadzillaEvent_Iface10,
    (void *)QuadzillaEvent_Iface11, (void *)QuadzillaEvent_OnStuntsEnd, (void *)QuadzillaEvent_Iface13,
    (void *)QuadzillaEvent_OnStunt, (void *)QuadzillaEvent_Iface14, (void *)QuadzillaEvent_OnGhostStart,
    (void *)QuadzillaEvent_OnGhostStop, (void *)QuadzillaEvent_OnLapRecord, (void *)QuadzillaEvent_ShowMenu,
    (void *)QuadzillaEvent_OnOutOfTime, (void *)QuadzillaEvent_OnCountdown, (void *)TreasureEvent_OnRaceStart,
    (void *)QuadzillaEvent_OnAirTime,
};
