/* QuadzillaUIProfile.cpp - curated reconstruction of TU
 * "QuadzillaUIProfile.cpp" (0x320d80-0x32576f, its name at 0x4452a0):
 * QuadzillaUIProfile (curated/quadzilla_ui_profile.h), a player's
 * profile - the totals and per-quad wins, each category's track records
 * and its amateur and pro championships (the racers' points, the rounds,
 * the quads, the medals and what they open), the gear, quads, events and
 * tracks opened (out of 201 things), the options, the points earned and
 * spent; its packing into a card save and back; the personal bests a race
 * or objective beat ("New Personal ..."). The ghosts' track/category code
 * and its records' ContainerList copy are here too.
 * TireTrack.cpp ends before it; Matrix.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/vcall.h"
#include "curated/hall_of_fame.h"
#include "curated/quadzilla_ui_profile.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_event.h"
#include "curated/quadzilla_overlay_manager.h" /* QuadzillaOverlayManager.infoText */
#include "curated/quadzilla_ui_info.h"  /* QuadInfo, RideInfo */
#include "curated/jukebox.h"            /* Jukebox, JukeboxSong */
#include "curated/ingame_menus.h"       /* GhostSlot */
#include "curated/psx_audio.h"          /* PSXSoundInterface */
#include "curated/sound_emitters.h"     /* AuralScape */
#include "curated/memory_pool.h"        /* Mem_Calloc */
#include "curated/psx_render.h"         /* Mem_*, memcpy, snprintf */
#include "curated/quadzilla_memory_card.h"
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8060 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004b8070 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004b8080 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004b8090 (not used) */

extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */
extern void  __destroy_arr(void *array, void *dtor, u32 size, u32 count);      /* 0x0034d060 */
/* the hall of fame's (QuadzillaUIHallOfFame.cpp) and the memory card's
   (QuadzillaMemoryCard.cpp); not yet curated */

static const char kFile[] = "QuadzillaUIProfile.cpp";

/* a category's medals' points: the amateur's gold, silver, bronze, the
   pro's */
s32 g_champPoints[PROFILE_CATEGORIES][6] = {    /* 0x0040ff70 */
    { 500, 250, 125, 1500, 750, 375 },
    { 1000, 500, 250, 2000, 1000, 500 },
    { 2000, 1000, 500, 2000, 1000, 500 },
    { 1000, 500, 250, 1000, 500, 250 },
    { 1000, 500, 250, 2000, 1000, 500 },
    { 500, 250, 125, 1500, 750, 375 },
    { 500, 250, 125, 1500, 750, 375 },
    { 1000, 500, 250, 2000, 1000, 500 },
};

/* a category's championship rounds: the amateur's, the pro's */
s32 g_champRounds[PROFILE_CATEGORIES][2] = {    /* 0x004100f0 */
    { 5, 6 }, { 5, 6 }, { 5, 5 }, { 6, 6 }, { 6, 7 }, { 5, 6 }, { 6, 7 }, { 6, 7 },
    { 3, 3 },
};


#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define EVENT()                 ((QuadzillaEvent *)GAME()->event)
#define INFO_TEXT()             ((GameObject *)((QuadzillaOverlayManager *)EVENT()->overlays)->infoText)
#define CLASS_INDEX(cls)        ((cls) == PROFILE_PRO ? 1 : 0)
#define NO_QUAD_A               0x15    /* the quads whose races don't count */
#define NO_QUAD_B               1
#define METRIC_SCALE            1.08f   /* settings->speedScale with the metric profile */
/* the sound interface's (vptr at +0x2c) and a sound group's slots */
#define AUDIO_SLOT_MODE         0x14    /* (s32 mode) */
#define GROUP_SLOT_VOLUME       0x80    /* (s32 volume) */

/* the races that don't count: a quad left out, split screen, online, the
   records off */
#define Profile_NoRecords(quad) ((quad) == NO_QUAD_A || (quad) == NO_QUAD_B || 1 < SETTINGS()->players || SETTINGS()->vegetation == 0 || SETTINGS()->network)

/* a new best announced to racer (1.5 s) */
static inline void Profile_Announce(const char *text, s32 racer)
{
    GameObject *info = INFO_TEXT();

    if (info != NULL)
        QuadzillaInfoText_Show(info, 1.5f, text, racer, 0, -1.0f, -1);
}

/* 0x00320d80 (16 B) a ghost's track and category in a byte */
u8 Ghost_Encode(s32 track, s32 category)
{
    return (u8)(track << 4 | category);
}

/* 0x00320d90 (24 B) */
void Ghost_Decode(s32 id, s32 *track, s32 *category)
{
    s32 b = id & 0xff;

    *category = b & 0xf;
    *track = b >> 4;
}

/* 0x00320db0 (3520 B) a new profile: nothing won, the options' defaults,
   the songs the jukebox starts with on; the gear, quads, events and
   tracks open as the game info says (each closed one counts toward the
   201 to open); each category's records and championships made */
QuadzillaUIProfile *QuadzillaUIProfile_ctor(QuadzillaUIProfile *self)
{
    QuadzillaSettings *s;
    RidePart *part;
    Jukebox *jb;
    s32 n;
    s32 i;
    s32 k;

    __construct_array(self->categories, (void *)ProfileCategory_ctor, (void *)ProfileCategory_dtor,
                      sizeof(ProfileCategory), PROFILE_CATEGORIES);
    self->saveName[0] = 0;
    self->name[0] = 0;
    self->racerNumber = 0;
    self->cardPort = 0;
    self->cardSlot = 0;
    self->saved = 0;
    self->unlockTotal = 0;
    self->unlocked = 0;
    self->rideVariant = 1;
    self->races = 0;
    self->wins = 0;
    self->bestAir = 0.0f;
    self->bestObjective = 0;
    self->bestCombo = 0;
    self->bestStunt = 0;
    for (i = 0; i < PROFILE_QUADS; i++) {
        self->winsByQuad[i] = 0;
        self->field_94[i] = 0;
        self->field_fc[i] = 0;
        self->field_164[i] = 0;
    }
    self->pointsEarned = 0;
    self->points = 0;
    self->cameraMode = 0;
    self->cameraPreset = 0;
    self->scheme = 1;
    self->cameraLock = 0;
    self->vibration = 1;
    self->field_6a2 = 1;
    self->music = 70;
    self->sfx = 90;
    self->soundMode = 1;
    self->feet = 1;
    self->vegetation = 1;
    self->songs = 0;
    for (i = 0; i < GAME()->jukebox->songCount; i++) {
        if (GAME()->jukebox->songs[i]->flags & 1)
            self->songs |= 1;
        if (i != GAME()->jukebox->songCount - 1)
            self->songs <<= 1;
    }
    self->quad = 0;
    for (i = 0; i < PROFILE_RIDE_PARTS; i++) {
        self->ride[i] = 0;
        part = &GAME()->rideInfo->parts[i];
        self->gear[i].count = (u8)part->count;
        self->gear[i].owned = (u8 *)Mem_Calloc(self->gear[i].count, 1, kFile, 136);
        for (k = 0; k < self->gear[i].count; k++) {
            if (GAME()->rideInfo->parts[i].items[k].access != 0) {
                self->gear[i].owned[k] = 1;
            } else {
                self->unlockTotal++;
                self->gear[i].owned[k] = 0;
            }
        }
    }
    self->quadCount = (u8)GAME()->quadInfo->count;
    self->quads = (u8 *)Mem_Calloc(self->quadCount, 1, kFile, 148);
    for (k = 0; k < self->quadCount; k++) {
        if (GAME()->quadInfo->entries[k].access != 0) {
            self->quads[k] = 1;
        } else {
            self->unlockTotal++;
            self->quads[k] = 0;
        }
    }
    for (i = 0; i < PROFILE_CATEGORIES; i++) {
        self->categories[i].points[0] = (u8 *)Mem_Calloc(PROFILE_RACERS, 1, kFile, 164);
        self->categories[i].points[1] = (u8 *)Mem_Calloc(PROFILE_RACERS, 1, kFile, 165);
        self->categories[i].points[0][0] = 0;
        self->categories[i].points[1][0] = 0;
        self->categories[i].quads[0][0] = 0xff;
        self->categories[i].quads[1][0] = 0xff;
        self->categories[i].points[0][1] = 0;
        self->categories[i].points[1][1] = 0;
        self->categories[i].quads[0][1] = 0xff;
        self->categories[i].quads[1][1] = 0xff;
        self->categories[i].points[0][2] = 0;
        self->categories[i].points[1][2] = 0;
        self->categories[i].quads[0][2] = 0xff;
        self->categories[i].quads[1][2] = 0xff;
        self->categories[i].points[0][3] = 0;
        self->categories[i].points[1][3] = 0;
        self->categories[i].quads[0][3] = 0xff;
        self->categories[i].quads[1][3] = 0xff;
        self->categories[i].points[0][4] = 0;
        self->categories[i].points[1][4] = 0;
        self->categories[i].quads[0][4] = 0xff;
        self->categories[i].quads[1][4] = 0xff;
        for (k = 0; k < 4; k++) {
            self->categories[i].field_22[k] = 1;
            self->categories[i].field_26[k] = 0xff;
            self->categories[i].field_2a[k] = 0xff;
        }
        self->categories[i].objectivesDone = 0;
        self->categories[i].round[1] = 0;
        self->categories[i].round[0] = 0;
        self->categories[i].medals[0] = 0;
        self->categories[i].medals[1] = 0;
        n = SETTINGS()->categories[i].trackCount;
        switch (i) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
            self->unlockTotal += 6;
            /* fall through */
        case 8:
            n <<= 1;
            if (n > 0)
                ContainerList_Record_Init(&self->categories[i].records, n, 16);
            for (k = 0; k < n; k++)
                Profile_AddRecord(self, i, k, 1);
            break;
        case 2:
        case 3:
            self->unlockTotal += 3;
            if (n > 0)
                ContainerList_Record_Init(&self->categories[i].records, n, 16);
            for (k = 0; k < n; k++)
                Profile_AddRecord(self, i, k, 2);
            break;
        }
        switch (i) {
        case 1:
        case 2:
        case 4:
        case 7:
            self->events[i].champOpen[0] = 0;
            self->events[i].champOpen[1] = 0;
            break;
        case 0:
        case 5:
        case 6:
            self->events[i].champOpen[0] = 1;
            self->events[i].champOpen[1] = 0;
            break;
        case 3:
            self->events[i].champOpen[0] = 1;
            self->events[i].champOpen[1] = 1;
            break;
        default:
            self->events[i].champOpen[0] = 0;
            self->events[i].champOpen[1] = 0;
            break;
        }
        s = SETTINGS();
        n = s->categories[i].trackCount;
        self->events[i].trackCount = (u8)n;
        self->events[i].tracks = (u8 *)Mem_Calloc(n, 1, kFile, 248);
        if (SETTINGS()->categories[i].enabled) {
            self->events[i].open = 1;
        } else {
            self->unlockTotal++;
            self->events[i].open = 0;
        }
        for (k = 0; k < n; k++) {
            if (SETTINGS()->categories[i].tracks[k].access != 0) {
                self->events[i].tracks[k] = 1;
            } else {
                self->unlockTotal++;
                self->events[i].tracks[k] = 0;
            }
        }
    }
    /* the user enduros open as the first category's tracks */
    n = SETTINGS()->categories[15].trackCount;
    for (k = 0; k < n; k++) {
        SETTINGS()->categories[15].tracks[k].access = SETTINGS()->categories[0].tracks[k].access;
        self->events[15].tracks[k] = self->events[0].tracks[k];
    }
    self->unlockTotal -= 8;
    self->unlockTotal -= 10;
    self->unlockTotal = 201;                    /* the count above overridden (as the original) */
    self->oldSave = 0;
    self->field_6c6 = 0;
    self->noOnline = 1;
    /* self lives in memory all through the original (read again after each store, kept where
       nothing is stored between), as in every constructor: its address was taken. Read through
       its address here to get that */
    return *(QuadzillaUIProfile *volatile *)&self;
}

/* 0x00321b70 (92 B) the records list's array freed (the list's dtor
   inlined) */
ProfileCategory *ProfileCategory_dtor(ProfileCategory *self, short flag)
{
    if (self != NULL) {
        if (self != NULL)
            Mem_FreeUntagged(self->records.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00321bd0 (40 B) */
ProfileCategory *ProfileCategory_ctor(ProfileCategory *self)
{
    ContainerList_Record_ctor(&self->records);
    return self;
}

/* 0x00321c00 (636 B) the championships' points, the race categories'
   records (not the others' - as the original), the tracks, gear and quads
   freed */
QuadzillaUIProfile *QuadzillaUIProfile_dtor(QuadzillaUIProfile *self, short flag)
{
    ProfileCategory *cat;
    s32 k;
    s32 n;
    s32 i;

    if (self != NULL) {
        for (i = 0; i < PROFILE_CATEGORIES; i++) {
            if (self->categories[i].points[0] != NULL) {
                Mem_Free(self->categories[i].points[0], kFile, 292);
                self->categories[i].points[0] = NULL;
            }
            if (self->categories[i].points[1] != NULL) {
                Mem_Free(self->categories[i].points[1], kFile, 296);
                self->categories[i].points[1] = NULL;
            }
            switch (i) {
            case 0:
            case 1:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                n = SETTINGS()->categories[i].trackCount;
                for (k = 0; k < n << 1; k++) {
                    if (ContainerList_Record_Get(&self->categories[i].records, k) != NULL)
                        Mem_Delete(ContainerList_Record_Get(&self->categories[i].records, k));
                }
                break;
            case 2:
            case 3:
                n = SETTINGS()->categories[i].trackCount;
                for (k = 0; k < n; k++) {
                    if (ContainerList_Record_Get(&self->categories[i].records, k) != NULL)
                        Mem_Delete(ContainerList_Record_Get(&self->categories[i].records, k));
                }
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
                break;
            }
            if (self->events[i].tracks != NULL) {
                Mem_Free(self->events[i].tracks, kFile, 330);
                self->events[i].tracks = NULL;
            }
        }
        for (i = 0; i < PROFILE_RIDE_PARTS; i++) {
            if (self->gear[i].owned != NULL) {
                Mem_Free(self->gear[i].owned, kFile, 336);
                self->gear[i].owned = NULL;
            }
        }
        if (self->quads != NULL) {
            Mem_Free(self->quads, kFile, 341);
            self->quads = NULL;
        }
        __destroy_arr(self->categories, (void *)ProfileCategory_dtor, sizeof(ProfileCategory),
                      PROFILE_CATEGORIES);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00321e80 (364 B) an empty record added to category's: a race's (kind
   1: no bests yet) or an objective's (2) */
void Profile_AddRecord(QuadzillaUIProfile *self, s32 category, s32 track, s32 kind)
{
    ProfileRaceRecord *race;
    ProfileObjectiveRecord *obj;
    s32 i;

    switch (kind) {
    case 2:
        obj = (ProfileObjectiveRecord *)Mem_New(sizeof(ProfileObjectiveRecord), kFile, 354);
        obj->done = 0;
        obj->bestAir = 0.0f;
        obj->quad = 0;
        obj->bestScores[0] = 0;
        obj->bestStunts[0] = 0;
        obj->bestScores[1] = 0;
        obj->bestStunts[1] = 0;
        obj->bestScores[2] = 0;
        obj->bestStunts[2] = 0;
        obj->bestCombo = 0;
        ContainerList_Record_Add(&self->categories[category].records, obj);
        break;
    case 1:
        race = (ProfileRaceRecord *)Mem_New(sizeof(ProfileRaceRecord), kFile, 366);
        race->races = 0;
        race->wins = 0;
        for (i = 0; i < PROFILE_QUADS; i++)
            race->byQuad[i] = 0;
        race->bestLaps[0] = 3.4028235e38f;
        race->bestRaces[0] = 3.4028235e38f;
        race->bestLaps[1] = 3.4028235e38f;
        race->bestRaces[1] = 3.4028235e38f;
        race->bestLaps[2] = 3.4028235e38f;
        race->bestRaces[2] = 3.4028235e38f;
        race->bestAir = 0.0f;
        race->bestCombo = 0;
        race->bestStunt = 0;
        ContainerList_Record_Add(&self->categories[category].records, race);
        break;
    }
}

/* 0x00321ff0 (132 B) category's track's record (the pro's after the
   amateur's, but in the freestyle categories); NULL for the user
   enduros */
s32 *Profile_FindRecord(QuadzillaUIProfile *self, s32 category, s32 track, s32 champClass)
{
    if (category == 15)
        return NULL;
    if (champClass == PROFILE_PRO && category != 2 && category != 3)
        track += SETTINGS()->categories[category].trackCount;
    return (s32 *)ContainerList_Record_Get(&self->categories[category].records, track);
}

/* 0x00322080 (512 B) the race's record (kind 1: a race's, 2: an
   objective's) kept for the track played - the totals and bests updated
   (not for the left-out quads, nor split screen) */
void Profile_SaveRecord(QuadzillaUIProfile *self, s32 kind, s32 won, s32 finished, s32 *record,
                        s32 quad)
{
    s32 *found;
    s32 i;

    if (quad == NO_QUAD_A || quad == NO_QUAD_B || 1 < SETTINGS()->players)
        return;
    switch (kind) {
    case 2:
        found = Profile_FindRecord(self, SETTINGS()->category, SETTINGS()->trackIndex, SETTINGS()->champClass);
        self->bestAir = FMAX(((ProfileObjectiveRecord *)record)->bestAir, self->bestAir);
        self->bestCombo = (u8)((self->bestCombo < ((ProfileObjectiveRecord *)record)->bestCombo) ? ((ProfileObjectiveRecord *)record)->bestCombo : self->bestCombo);
        self->bestStunt = (self->bestStunt < ((ProfileObjectiveRecord *)record)->bestStunts[0]) ? ((ProfileObjectiveRecord *)record)->bestStunts[0] : self->bestStunt;
        self->bestObjective = (self->bestObjective < ((ProfileObjectiveRecord *)record)->bestScores[0]) ? ((ProfileObjectiveRecord *)record)->bestScores[0] : self->bestObjective;
        ((ProfileObjectiveRecord *)record)->done |= ((ProfileObjectiveRecord *)found)->done;
        memcpy(found, record, sizeof(ProfileObjectiveRecord));
        break;
    case 1:
        found = Profile_FindRecord(self, SETTINGS()->category, SETTINGS()->trackIndex, SETTINGS()->champClass);
        if (finished)
            self->races++;
        if (won) {
            self->wins++;
            for (i = 0; i < PROFILE_QUADS; i++) {
                if (((s32 *)((ProfileRaceRecord *)record)->byQuad)[i] != 0) {
                    self->winsByQuad[i]++;
                    break;
                }
            }
        }
        self->bestAir = FMAX(((ProfileRaceRecord *)record)->bestAir, self->bestAir);
        self->bestCombo = (u8)((self->bestCombo < ((ProfileRaceRecord *)record)->bestCombo) ? ((ProfileRaceRecord *)record)->bestCombo : self->bestCombo);
        self->bestStunt = (self->bestStunt < ((ProfileRaceRecord *)record)->bestStunt) ? ((ProfileRaceRecord *)record)->bestStunt : self->bestStunt;
        memcpy(found, record, sizeof(ProfileRaceRecord));
        break;
    }
}

/* 0x00322290 (16 B) */
void Profile_SetRide(QuadzillaUIProfile *self, u8 part, u8 item)
{
    self->ride[part] = item;
}

/* 0x003222a0 (8 B) */
void Profile_SetQuad(QuadzillaUIProfile *self, u8 quad)
{
    self->quad = quad;
}

/* 0x003222b0 (392 B) a championship round's points (the racers' low
   bytes) added (not in the freestyle categories); the next round's track
   opened */
void Profile_AddChampPoints(QuadzillaUIProfile *self, s32 category, s32 champClass, s32 *points)
{
    s32 k;

    if ((u32)(category - 2) <= 1)
        return;
    if (champClass == 2) {
        for (k = 0; k < PROFILE_RACERS; k++)
            self->categories[category].points[1][k] += (u8)points[k];
        self->categories[category].round[1]++;
        if (self->categories[category].round[1] != (u32)g_champRounds[category][1])
            Profile_UnlockTrack(self, category, self->categories[category].round[1]);
    } else {
        for (k = 0; k < PROFILE_RACERS; k++)
            self->categories[category].points[0][k] += (u8)points[k];
        self->categories[category].round[0]++;
        if (self->categories[category].round[0] != (u32)g_champRounds[category][0])
            Profile_UnlockTrack(self, category, self->categories[category].round[0]);
    }
}

/* 0x00322440 (528 B) the medal a finished championship gives: the
   player's place on points (a tie counts for the player); the freestyle
   categories' by the objectives met (the first profile's - as the
   original). 0 while unfinished */
u8 Profile_ChampMedal(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    u8 *points;
    s32 place = 1;
    s32 medal = PROFILE_MEDAL_GOLD;
    s32 k;
    s32 done;
    s32 best;

    if (champClass == PROFILE_PRO) {
        if (self->categories[category].round[1] == (u32)g_champRounds[category][1]) {
            points = self->categories[category].points[1];
            best = points[0];
            for (k = 1; k < PROFILE_RACERS; k++) {
                if (best < points[k])
                    place++;
            }
            if (place < 4) {
                medal <<= place - 1;
                return medal;
            }
            return PROFILE_MEDAL_NONE;
        }
        return 0;
    }
    if (category == 3 || category == 2) {
        medal = PROFILE_MEDAL_NONE;
        if (category == 3) {
            done = SETTINGS()->profiles[0]->categories[category].objectivesDone;
            if (done == 0x18)
                medal = PROFILE_MEDAL_BRONZE;
            if (done == 0x1e)
                medal = PROFILE_MEDAL_SILVER;
            if (done == 0x24)
                medal = PROFILE_MEDAL_GOLD;
        } else {
            done = SETTINGS()->profiles[0]->categories[category].objectivesDone;
            if (done == 0x12)
                medal = PROFILE_MEDAL_BRONZE;
            if (done == 0x18)
                medal = PROFILE_MEDAL_SILVER;
            if (done == 0x1e)
                medal = PROFILE_MEDAL_GOLD;
        }
        return medal;
    }
    if (self->categories[category].round[0] == (u32)g_champRounds[category][0]) {
        points = self->categories[category].points[0];
        best = points[0];
        for (k = 1; k < PROFILE_RACERS; k++) {
            if (best < points[k])
                place++;
        }
        if (place < 4) {
            medal <<= place - 1;
            return medal;
        }
        return PROFILE_MEDAL_NONE;
    }
    return 0;
}

/* the unlocks a better medal than the best so far counts: gold 3 over
   none, 2 over bronze, 1 over silver; any other 1 (but over silver) */
#define Profile_CountMedal(self, best, medal) \
    do { \
    s32 had; \
 \
    if ((best) & 1) \
        had = 1; \
    else if ((best) & 2) \
        had = 2; \
    else if ((best) & 4) \
        had = 4; \
    else \
        had = 8; \
    switch (had) { \
    case 1: \
        break; \
    case 2: \
        if ((medal) == PROFILE_MEDAL_GOLD) \
            Profile_AddUnlocked((self), 1); \
        break; \
    case 4: \
        if ((medal) == PROFILE_MEDAL_GOLD) \
            Profile_AddUnlocked((self), 2); \
        else \
            Profile_AddUnlocked((self), 1); \
        break; \
    case 8: \
        if ((medal) == PROFILE_MEDAL_GOLD) \
            Profile_AddUnlocked((self), 3); \
        else if ((medal) == PROFILE_MEDAL_GOLD)       /* never (as the original) */ \
            Profile_AddUnlocked((self), 2); \
        else \
            Profile_AddUnlocked((self), 1); \
        break; \
    } \
    } while (0)

/* 0x00322650 (1420 B) a championship's medal kept: a new one counts its
   unlocks and its points; gold opens the class's last track; the
   amateur's medals open championships (gold its pro's) and the tracks */
#pragma opt_lifetimes off
void Profile_AwardMedal(QuadzillaUIProfile *self, s32 medal, s32 category, s32 champClass)
{
    ProfileCategory *cat;
    s32 award;
    u8 *best;
    int open;

    award = 0;
    switch (medal) {
    case PROFILE_MEDAL_GOLD:
        break;
    case PROFILE_MEDAL_SILVER:
        award = 1;
        break;
    case PROFILE_MEDAL_BRONZE:
        award = 2;
        break;
    case PROFILE_MEDAL_NONE:
        return;
    }
    if (champClass == PROFILE_PRO) {
        best = &((__typeof__(self->categories[0]) *)(category * sizeof(__typeof__(self->categories[0])) + (u8 *)self->categories))->medals[1];
        if (!(medal & *best)) {
            Profile_CountMedal(self, *best, medal);
            Profile_AddPoints(self, g_champPoints[category][3 + award], SETTINGS()->quads[0]);
        }
        *best |= (u8)medal;
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_UnlockTrack(self, category, g_champRounds[category][1]);
        return;
    }
    best = &((__typeof__(self->categories[0]) *)(category * sizeof(__typeof__(self->categories[0])) + (u8 *)self->categories))->medals[0];
    if (!(medal & *best)) {
        Profile_CountMedal(self, *best, medal);
        Profile_AddPoints(self, g_champPoints[category][award], SETTINGS()->quads[0]);
    }
    open = 1;
    *best |= (u8)medal;
    switch (category) {
    case 4:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_WinCup(self, 4, 2);
        break;
    case 1:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_WinCup(self, 1, 2);
        break;
    case 7:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_WinCup(self, 7, 2);
        break;
    case 0:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_WinCup(self, 0, 2);
        Profile_WinCup(self, 1, 1);
        break;
    case 3:
        Profile_WinCup(self, 2, 1);
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_UnlockTrack(self, category, g_champRounds[category][0]);
        open = 0;
        break;
    case 2:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_UnlockTrack(self, category, g_champRounds[category][0]);
        open = 0;
        break;
    case 5:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_WinCup(self, 5, 2);
        Profile_WinCup(self, 4, 1);
        break;
    case 6:
        if (medal == PROFILE_MEDAL_GOLD)
            Profile_WinCup(self, 6, 2);
        Profile_WinCup(self, 7, 1);
        break;
    }
    if (open && (medal == PROFILE_MEDAL_GOLD || medal == PROFILE_MEDAL_SILVER))
        Profile_UnlockTrack(self, category, g_champRounds[category][0]);
}
#pragma opt_lifetimes reset

/* 0x00322be0 (64 B) */
u8 Profile_ChampRound(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    if (champClass == 2)
        return self->categories[category].round[1];
    return self->categories[category].round[0];
}

/* 0x00322c20 (64 B) */
u8 Profile_ChampRounds(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    if (champClass == 2)
        return (u8)g_champRounds[category][1];
    return (u8)g_champRounds[category][0];
}

/* 0x00322c60 (224 B) whether the player goes on after a round won with
   points: the last round, the freestyle categories, or enough points */
u8 Profile_ChampResult(QuadzillaUIProfile *self, s32 category, s32 champClass, s32 *points)
{
    s32 add;
    s32 have;

    if (category == 3 || category == 2)
        return 1;
    add = *points;
    if (champClass == 2) {
        have = self->categories[category].points[1][0];
        if (self->categories[category].round[1] + 1 == g_champRounds[category][1])
            return 1;
    } else {
        have = self->categories[category].points[0][0];
        if (self->categories[category].round[0] + 1 == g_champRounds[category][0])
            return 1;
    }
    if (!((s32)(have + add) < Profile_ChampPointsTarget(self, category, champClass)))
        return 1;
    return 0;
}

/* 0x00322d40 (64 B) the class's five racers' points */
u8 *Profile_ChampPoints(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    if (champClass == 2)
        return self->categories[category].points[1];
    return self->categories[category].points[0];
}

/* 0x00322d80 (120 B) the place the next round needs: 5 (none needed) up to
   1 (5-7 points short); -1 when out of reach */
s32 Profile_ChampPlaceNeeded(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    s32 need = Profile_ChampPointsNeeded(self, category, champClass);

    if (need > 7)
        return -1;
    if (need > 4)
        return 1;
    if (need > 2)
        return 2;
    if (need > 1)
        return 3;
    if (!(need > 0))
        return 5;
    return 4;
}

/* 0x00322e00 (208 B) the points the player lacks for the next round's
   target (0 in the last round) */
s32 Profile_ChampPointsNeeded(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    s32 round;
    s32 need;

    if (champClass == 2) {
        round = self->categories[category].round[1];
        if (!(round + 1 < g_champRounds[category][1]))
            return 0;
        need = (round * 4 + 2) - self->categories[category].points[1][0];
    } else {
        round = self->categories[category].round[0];
        if (!(round + 1 < g_champRounds[category][0]))
            return 0;
        need = (round * 4 + 2) - self->categories[category].points[0][0];
    }
    need = (need >= 1) ? need : 0;
    return need;
}

/* 0x00322ed0 (156 B) the points to have after this round: 2, 6, 10, ...
   (0 when finished) */
s32 Profile_ChampPointsTarget(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    u32 round;
    s32 target;

    if (champClass == 2) {
        round = self->categories[category].round[1];
        if (round == (u32)g_champRounds[category][1])
            return 0;
    } else {
        round = self->categories[category].round[0];
        if (round == (u32)g_champRounds[category][0])
            return 0;
    }
    target = round * 4 + 2;
    target = (target > 0) ? target : 0;
    return target;
}

/* 0x00322f70 (148 B) the class's championship started over */
void Profile_ResetChamp(QuadzillaUIProfile *self, s32 category, s32 champClass)
{
    s32 k;

    if (champClass == 2) {
        for (k = 0; k < PROFILE_RACERS; k++)
            self->categories[category].points[1][k] = 0;
        self->categories[category].round[1] = 0;
    } else {
        for (k = 0; k < PROFILE_RACERS; k++)
            self->categories[category].points[0][k] = 0;
        self->categories[category].round[0] = 0;
    }
}

/* 0x00323010 (224 B) a freestyle category's objectives met forgotten
   (their count taken back) */
void Profile_ResetRounds(QuadzillaUIProfile *self, s32 category)
{
    s32 i;
    ProfileObjectiveRecord *rec;
    s32 n = SETTINGS()->categories[category].trackCount;
    u32 bit;
    s32 k;

    for (i = 0; i < n; i++) {
        bit = 1;
        rec = (ProfileObjectiveRecord *)Profile_FindRecord(self, category, i, PROFILE_AM);
        for (k = 0; k < 6; k++) {
            if (bit & rec->done)
                self->categories[category].objectivesDone--;
            bit <<= 1;
        }
        rec->done = 0;
    }
}

/* the freestyle medal's opening: the pro freestyle's tracks and
   championships (the amateur's) */
static inline void Profile_OpenProFreestyle(QuadzillaUIProfile *self, s32 category)
{
    s32 i;

    if (!(category != 3)) {
        for (i = 0; i < g_champRounds[2][0]; i++)
            Profile_UnlockTrack(self, 2, i);
        Profile_WinCup(self, 2, 1);
        Profile_WinCup(self, 2, 2);
    }
}

/* 0x003230f0 (848 B) an objective met on the track played (mask): counted
   once; the count reaching a medal's (18/24/30, the amateur freestyle's
   24/30/36) gives it - its unlock, its points, the pro freestyle opened -
   and answers it (4 bronze, 2 silver, 1 gold). 0 for none */
u8 Profile_ObjectiveMedal(QuadzillaUIProfile *self, s32 category, u32 mask)
{
    QuadzillaSettings *s = SETTINGS();
    ProfileObjectiveRecord *rec;
    s32 bronze;
    s32 silver;
    s32 gold;

    if (category == 3) {
        bronze = 0x18;
        silver = 0x1e;
        gold = 0x24;
    } else {
        bronze = 0x12;
        silver = 0x18;
        gold = 0x1e;
    }
    s = SETTINGS();
    rec = (ProfileObjectiveRecord *)Profile_FindRecord(self, s->category, s->trackIndex,
                                                       s->champClass);
    if (!(rec->done & mask)) {
        rec->done |= mask;
        self->categories[category].objectivesDone++;
        if (self->categories[category].objectivesDone == bronze) {
            if (!(self->categories[category].medals[0] & PROFILE_MEDAL_BRONZE))
                Profile_AddUnlocked(self, 1);
            Profile_OpenProFreestyle(self, category);
            self->categories[category].medals[0] |= PROFILE_MEDAL_BRONZE;
            Profile_AddPoints(self, g_champPoints[category][5], SETTINGS()->quads[0]);
            return PROFILE_MEDAL_BRONZE;
        }
        if (self->categories[category].objectivesDone == silver) {
            if (!(self->categories[category].medals[0] & PROFILE_MEDAL_SILVER))
                Profile_AddUnlocked(self, 1);
            Profile_OpenProFreestyle(self, category);
            self->categories[category].medals[0] |= PROFILE_MEDAL_SILVER;
            Profile_AddPoints(self, g_champPoints[category][4], SETTINGS()->quads[0]);
            return PROFILE_MEDAL_SILVER;
        }
        if (self->categories[category].objectivesDone == gold) {
            if (!(self->categories[category].medals[0] & PROFILE_MEDAL_GOLD))
                Profile_AddUnlocked(self, 1);
            if (category == 3) {
                Profile_OpenProFreestyle(self, 3);
                Profile_UnlockTrack(self, 3, g_champRounds[3][0]);
            } else {
                Profile_UnlockTrack(self, 2, g_champRounds[2][0]);
            }
            self->categories[category].medals[0] |= PROFILE_MEDAL_GOLD;
            Profile_AddPoints(self, g_champPoints[category][3], SETTINGS()->quads[0]);
            return PROFILE_MEDAL_GOLD;
        }
    }
    return 0;
}

/* 0x00323440 (64 B) points earned (not on the left-out quads) */
void Profile_AddPoints(QuadzillaUIProfile *self, s32 points, s32 quad)
{
    if (quad == NO_QUAD_A || quad == NO_QUAD_B)
        return;
    self->pointsEarned += points;
    self->points += points;
}

/* 0x00323480 (40 B) points spent: 0 when too few */
int Profile_SpendPoints(QuadzillaUIProfile *self, s32 points)
{
    s32 left = self->points - points;

    if (left >= 0) {
        self->points = left;
        return 1;
    }
    return 0;
}

/* 0x003234b0 (116 B) a championship racer's quad kept: 1 when it
   changed */
int Profile_SetChampQuad(QuadzillaUIProfile *self, s32 category, s32 champClass, s32 racer,
                         s32 quad)
{
    if (champClass == 2) {
        if (self->categories[category].quads[1][racer] != (u32)quad) {
            self->categories[category].quads[1][racer] = (u8)quad;
            return 1;
        }
    } else {
        if (self->categories[category].quads[0][racer] != (u32)quad) {
            self->categories[category].quads[0][racer] = (u8)quad;
            return 1;
        }
    }
    return 0;
}

/* 0x00323530 (72 B) */
u32 Profile_GetChampQuad(QuadzillaUIProfile *self, s32 category, s32 champClass, s32 racer)
{
    if (champClass == 2)
        return self->categories[category].quads[1][racer];
    return self->categories[category].quads[0][racer];
}

/* 0x00323580 (92 B) a ride part's item opened (an unlock the first
   time) */
void Profile_UnlockGear(QuadzillaUIProfile *self, s32 part, s32 item)
{

    if (self->gear[part].owned[item] == 0) {
        Profile_AddUnlocked(self, 1);
        self->gear[part].owned[item] = 1;
    }
}

/* 0x003235e0 (84 B) */
void Profile_UnlockQuad(QuadzillaUIProfile *self, s32 quad)
{
    if (self->quads[quad] == 0) {
        Profile_AddUnlocked(self, 1);
        self->quads[quad] = 1;
    }
}

/* 0x00323640 (524 B) event's track opened - in the enduros and
   nationals the same track of the user enduros and of categories 14, 9,
   10 and 12 (but the last track); the pro freestyle's 7 further; the
   supercross' first and middle open 3 and 5. An unlock unless the last */
void Profile_UnlockTrack(QuadzillaUIProfile *self, s32 event, s32 track)
{
    switch (event) {
    case 0:
    case 1:
    case 3:
    case 5:
        if (track == SETTINGS()->categories[event].trackCount - 1)
            break;
        Profile_UnlockTrack(self, 15, track);
        Profile_UnlockTrack(self, 14, track);
        Profile_UnlockTrack(self, 9, track);
        Profile_UnlockTrack(self, 10, track);
        Profile_UnlockTrack(self, 12, track);
        break;
    case 2:
        Profile_UnlockTrack(self, 9, track + 7);
        Profile_UnlockTrack(self, 10, track + 7);
        Profile_UnlockTrack(self, 12, track + 7);
        break;
    case 8:
        if (track != SETTINGS()->categories[event].trackCount - 1) {
            if (track == 0) {
                Profile_UnlockTrack(self, 9, 3);
                Profile_UnlockTrack(self, 10, 3);
                Profile_UnlockTrack(self, 12, 3);
            } else {
                Profile_UnlockTrack(self, 9, 5);
                Profile_UnlockTrack(self, 10, 5);
                Profile_UnlockTrack(self, 12, 5);
            }
        }
        break;
    }
    if (self->events[event].tracks[track] == 0) {
        if (track != SETTINGS()->categories[event].trackCount - 1)
            Profile_AddUnlocked(self, 1);
        self->events[event].tracks[track] = 1;
    }
}

/* 0x00323850 (76 B) */
void Profile_UnlockEvent(QuadzillaUIProfile *self, s32 event)
{

    if (self->events[event].open == 0) {
        Profile_AddUnlocked(self, 1);
        self->events[event].open = 1;
    }
}

/* 0x003238a0 (68 B) event's championship (cup 2: the pro's) opened */
void Profile_WinCup(QuadzillaUIProfile *self, s32 event, s32 cup)
{
    if (cup == 2)
        self->events[event].champOpen[1] = 1;
    else
        self->events[event].champOpen[0] = 1;
}

/* an owned flag set (inlined) */
#define Profile_Own(owned) \
    do { \
    if (*(owned) == 0) \
        *(owned) = 1; \
    } while (0)

/* 0x003238f0 (264 B) an ATV Offroad Fury save on the card: each ride
   part's last item and the last quad owned (no unlocks counted) */
void QuadzillaUIProfile_OldSaveFound(QuadzillaUIProfile *self)
{
    Profile_Own(self->gear[3].owned + self->gear[3].count - 1);
    Profile_Own(self->gear[0].owned + self->gear[0].count - 1);
    Profile_Own(self->gear[1].owned + self->gear[1].count - 1);
    Profile_Own(self->gear[6].owned + self->gear[6].count - 1);
    Profile_Own(self->gear[5].owned + self->gear[5].count - 1);
    Profile_Own(self->gear[4].owned + self->gear[4].count - 1);
    Profile_Own(self->gear[2].owned + self->gear[2].count - 1);
    Profile_Own(self->quads + self->quadCount - 1);
}

/* 0x00323a00 (20 B) */
void Profile_AddUnlocked(QuadzillaUIProfile *self, s8 n)
{
    self->unlocked += n;
}

/* 0x00323a20 (124 B) the share opened, 0 .. 1 */
float Profile_Completion(QuadzillaUIProfile *self)
{
    return (float)self->unlocked / (float)self->unlockTotal;
}

/* 0x00323aa0 (20 B) the last quad owned (the old save's bonus) */
int QuadzillaUIProfile_HasBonusQuad(QuadzillaUIProfile *self)
{
    return self->quads[self->quadCount - 1];
}

/* 0x00323ac0 (32 B) the bonus category's (8) last track open */
u8 Profile_BonusTrackOpen(QuadzillaUIProfile *self)
{
    return self->events[8].tracks[SETTINGS()->categories[8].trackCount - 1];
}

/* a field packed (memcpy'd) and the cursor moved (inlined) */
#define PUT(p, src, n)          (memcpy((p), (src), (n)), (p) += (n))
#define GET(dst, p, n)          (memcpy((dst), (p), (n)), (p) += (n))

/* 0x00323ae0 (1612 B) the profile packed into a card save (the name
   first); its size. Marked as saved */
void Profile_Write(QuadzillaUIProfile *self, u8 *out, s32 a2, s32 *size)
{
    ProfileCategory *cat;
    u8 *p = out;
    s32 n;
    s32 i;
    s32 k;

    PUT(p, self->name, 9);
    PUT(p, self->saveName, 9);
    PUT(p, &self->racerNumber, 1);
    PUT(p, &self->rideVariant, 1);
    PUT(p, &self->races, 4);
    PUT(p, &self->wins, 4);
    PUT(p, &self->bestAir, 4);
    PUT(p, &self->bestObjective, 4);
    PUT(p, &self->bestCombo, 1);
    PUT(p, &self->bestStunt, 4);
    for (i = 0; i < PROFILE_QUADS; i++) {
        PUT(p, &self->winsByQuad[i], 4);
        PUT(p, &self->field_94[i], 4);
        PUT(p, &self->field_fc[i], 4);
        PUT(p, &self->field_164[i], 4);
    }
    for (i = 0; i < PROFILE_RIDE_PARTS; i++) {
        PUT(p, &self->gear[i].count, 1);
        for (k = 0; k < self->gear[i].count; k++)
            PUT(p, &self->gear[i].owned[k], 1);
    }
    PUT(p, &self->quadCount, 1);
    for (k = 0; k < self->quadCount; k++)
        PUT(p, &self->quads[k], 1);
    for (i = 0; i < PROFILE_RIDE_PARTS; i++)
        PUT(p, &self->ride[i], 1);
    PUT(p, &self->quad, 1);
    PUT(p, &self->pointsEarned, 4);
    PUT(p, &self->points, 4);
    PUT(p, &self->unlocked, 1);
    PUT(p, &self->scheme, 4);
    PUT(p, &self->cameraMode, 4);
    PUT(p, &self->cameraPreset, 4);
    PUT(p, &self->cameraLock, 1);
    PUT(p, &self->vibration, 1);
    PUT(p, &self->field_6a2, 1);
    PUT(p, &self->soundMode, 4);
    PUT(p, &self->music, 4);
    PUT(p, &self->sfx, 4);
    PUT(p, &self->feet, 1);
    PUT(p, &self->songs, 4);
    PUT(p, &SETTINGS()->field_1a15, 1);
    PUT(p, &self->oldSave, 1);
    PUT(p, &self->field_6c6, 1);
    PUT(p, &self->vegetation, 1);
    for (i = 0; i < PROFILE_CATEGORIES; i++) {
        PUT(p, &self->categories[i].objectivesDone, 1);
        for (k = 0; k < PROFILE_RACERS; k++) {
            PUT(p, &self->categories[i].points[0][k], 1);
            PUT(p, &self->categories[i].points[1][k], 1);
            PUT(p, &self->categories[i].quads[0][k], 1);
            PUT(p, &self->categories[i].quads[1][k], 1);
        }
        PUT(p, &self->categories[i].round[0], 1);
        PUT(p, &self->categories[i].round[1], 1);
        for (k = 0; k < 4; k++) {
            PUT(p, &self->categories[i].field_22[k], 1);
            PUT(p, &self->categories[i].field_26[k], 1);
            PUT(p, &self->categories[i].field_2a[k], 1);
        }
        PUT(p, &self->categories[i].medals[0], 1);
        PUT(p, &self->categories[i].medals[1], 1);
        n = SETTINGS()->categories[i].trackCount;
        switch (i) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            for (k = 0; k < n << 1; k++)
                PUT(p, Profile_FindRecord(self, i, k, 0), sizeof(ProfileRaceRecord));
            break;
        case 2:
        case 3:
            for (k = 0; k < n; k++)
                PUT(p, Profile_FindRecord(self, i, k, 0), sizeof(ProfileObjectiveRecord));
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            break;
        }
        PUT(p, &self->events[i].trackCount, 1);
        PUT(p, &self->events[i].open, 1);
        PUT(p, &self->events[i].champOpen[0], 1);
        PUT(p, &self->events[i].champOpen[1], 1);
        for (k = 0; k < self->events[i].trackCount; k++)
            PUT(p, &self->events[i].tracks[k], 1);
    }
    self->noOnline = 0;
    *size = p - out;
}

/* 0x00324130 (1836 B) the profile unpacked from a card save; the first
   profile's options applied (the controls, the cameras, the vibration,
   the sound mode and volumes, the songs, the metric, the records).
   Marked as loaded */
void Profile_Read(QuadzillaUIProfile *self, const u8 *in, s32 size)
{
    QuadzillaSettings *s;
    ProfileCategory *cat;
    const u8 *p = in;
    PSXSoundInterface *audio;
    u8 field_1a15;
    s32 n;
    s32 i;
    s32 k;

    GET(self->name, p, 9);
    GET(self->saveName, p, 9);
    GET(&self->racerNumber, p, 1);
    GET(&self->rideVariant, p, 1);
    GET(&self->races, p, 4);
    GET(&self->wins, p, 4);
    GET(&self->bestAir, p, 4);
    GET(&self->bestObjective, p, 4);
    GET(&self->bestCombo, p, 1);
    GET(&self->bestStunt, p, 4);
    for (i = 0; i < PROFILE_QUADS; i++) {
        GET(&self->winsByQuad[i], p, 4);
        GET(&self->field_94[i], p, 4);
        GET(&self->field_fc[i], p, 4);
        GET(&self->field_164[i], p, 4);
    }
    for (i = 0; i < PROFILE_RIDE_PARTS; i++) {
        GET(&self->gear[i].count, p, 1);
        for (k = 0; k < self->gear[i].count; k++)
            GET(&self->gear[i].owned[k], p, 1);
    }
    GET(&self->quadCount, p, 1);
    for (k = 0; k < self->quadCount; k++)
        GET(&self->quads[k], p, 1);
    for (i = 0; i < PROFILE_RIDE_PARTS; i++)
        GET(&self->ride[i], p, 1);
    GET(&self->quad, p, 1);
    GET(&self->pointsEarned, p, 4);
    GET(&self->points, p, 4);
    GET(&self->unlocked, p, 1);
    GET(&self->scheme, p, 4);
    GET(&self->cameraMode, p, 4);
    GET(&self->cameraPreset, p, 4);
    GET(&self->cameraLock, p, 1);
    GET(&self->vibration, p, 1);
    GET(&self->field_6a2, p, 1);
    GET(&self->soundMode, p, 4);
    GET(&self->music, p, 4);
    GET(&self->sfx, p, 4);
    GET(&self->feet, p, 1);
    GET(&self->songs, p, 4);
    GET(&field_1a15, p, 1);
    GET(&self->oldSave, p, 1);
    GET(&self->field_6c6, p, 1);
    GET(&self->vegetation, p, 1);
    s = SETTINGS();
    if (self == s->profiles[0]) {
        s->controlScheme[0] = self->scheme;
        QuadzillaSettings_ApplyControls(SETTINGS(), 0, self->scheme);
        SETTINGS()->cameraModes[0] = self->cameraMode;
        SETTINGS()->cameraPresets[0] = self->cameraPreset;
        SETTINGS()->field_650[0] = self->cameraLock;
        SETTINGS()->vibration[0] = self->vibration;
        audio = GAME()->base.base.sound->audio;
        VIRTUAL_CALL_AT(0x2c, AUDIO_SLOT_MODE, void (*)(PSXSoundInterface *, s32))(
            audio, self->soundMode);
        VIRTUAL_CALL(((GameObject *)GAME()->musicGroup), vptr, GROUP_SLOT_VOLUME, void (*)(struct PSXSoundGroup *, s32))(GAME()->musicGroup, self->music);
        VIRTUAL_CALL(((GameObject *)GAME()->sfxGroup), vptr, GROUP_SLOT_VOLUME, void (*)(struct PSXSoundGroup *, s32))(GAME()->sfxGroup, self->sfx);
        QuadzillaSettings_SetSongs(SETTINGS(), self->songs);
        SETTINGS()->field_1a15 = field_1a15;
        SETTINGS()->vegetation = self->vegetation;
    }
    for (i = 0; i < PROFILE_CATEGORIES; i++) {
        GET(&self->categories[i].objectivesDone, p, 1);
        for (k = 0; k < PROFILE_RACERS; k++) {
            GET(&self->categories[i].points[0][k], p, 1);
            GET(&self->categories[i].points[1][k], p, 1);
            GET(&self->categories[i].quads[0][k], p, 1);
            GET(&self->categories[i].quads[1][k], p, 1);
        }
        GET(&self->categories[i].round[0], p, 1);
        GET(&self->categories[i].round[1], p, 1);
        for (k = 0; k < 4; k++) {
            GET(&self->categories[i].field_22[k], p, 1);
            GET(&self->categories[i].field_26[k], p, 1);
            GET(&self->categories[i].field_2a[k], p, 1);
        }
        GET(&self->categories[i].medals[0], p, 1);
        GET(&self->categories[i].medals[1], p, 1);
        switch (i) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            n = SETTINGS()->categories[i].trackCount;
            for (k = 0; k < n << 1; k++)
                GET(Profile_FindRecord(self, i, k, 0), p, sizeof(ProfileRaceRecord));
            break;
        case 2:
        case 3:
            n = SETTINGS()->categories[i].trackCount;
            for (k = 0; k < n; k++)
                GET(Profile_FindRecord(self, i, k, 0), p, sizeof(ProfileObjectiveRecord));
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            break;
        }
        GET(&self->events[i].trackCount, p, 1);
        GET(&self->events[i].open, p, 1);
        GET(&self->events[i].champOpen[0], p, 1);
        GET(&self->events[i].champOpen[1], p, 1);
        for (k = 0; k < self->events[i].trackCount; k++)
            GET(&self->events[i].tracks[k], p, 1);
    }
    self->noOnline = 0;
}

#undef PUT
#undef GET

/* 0x00324860 (268 B) the card's three ghosts read (an unreadable one
   empty: id -1, time -1); 1 if one is for the track played */
int Profile_GetGhosts(QuadzillaUIProfile *self, GhostSlot *out)
{
    QuadzillaSettings *s = SETTINGS();
    s32 slot;
    int found;
    s32 i;
    u8 id;
    GhostSlot *g;

    id = Ghost_Encode(s->trackIndex, s->category);
    found = 0;
    for (i = 0; i < 3; i++) {
        QuadzillaMemoryCard_Slot(SETTINGS()->memoryCard, self->cardPort, &slot);
        if (QuadzillaMemoryCard_ReadGhost(SETTINGS()->memoryCard, slot, self->cardPort,
                                          self->cardSlot, i, &out[i]) == 0) {
            if (id == out[i].id)
                found = 1;
        } else {
            out[i].id = -1;
            out[i].time = -1.0f;
        }
    }
    return found;
}

/* 0x00324970 (72 B) the quad won on most, from 1 */
s32 Profile_FavoriteQuad(QuadzillaUIProfile *self)
{
    s32 i;
    s32 best = self->winsByQuad[0];
    s32 at = 0;

    for (i = 0; i < PROFILE_QUADS; i++) {
        if (best < self->winsByQuad[i]) {
            best = self->winsByQuad[i];
            at = i;
        }
    }
    return at + 1;
}

/* 0x003249c0 (384 B) a lap among the track's three best: its place,
   announced ("New Personal [2nd ]Fastest Lap Time!"). 0 when not */
int Profile_CheckLap(QuadzillaUIProfile *self, float time, s32 *record, s32 quad, s32 announce,
                     s32 racer)
{
    char text[0x40];
    s32 i;
    s32 place;
    s32 j;

    if (Profile_NoRecords(quad))
        return 0;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (time < ((ProfileRaceRecord *)record)->bestLaps[i]) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New Personal %sFastest Lap Time!", HallOfFame_PlaceText(place));
            Profile_Announce(text, racer);
        }
        for (j = 1; i <= j; j--)
            ((ProfileRaceRecord *)record)->bestLaps[j + 1] = ((ProfileRaceRecord *)record)->bestLaps[j];
        {
            ProfileRaceRecord *r = (ProfileRaceRecord *)record;

            r->bestLaps[i] = time;
        }
    }
    return place;
}

/* 0x00324b40 (384 B) a race time among the track's three best */
int Profile_CheckRace(QuadzillaUIProfile *self, float time, s32 *record, s32 quad, s32 announce,
                      s32 racer)
{
    char text[0x40];
    s32 i;
    s32 place;
    s32 j;

    if (Profile_NoRecords(quad))
        return 0;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (time < ((ProfileRaceRecord *)record)->bestRaces[i]) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New Personal %sFastest 5 Lap Race Time!",
                     HallOfFame_PlaceText(place));
            Profile_Announce(text, racer);
        }
        for (j = 1; i <= j; j--)
            ((ProfileRaceRecord *)record)->bestRaces[j + 1] = ((ProfileRaceRecord *)record)->bestRaces[j];
        {
            ProfileRaceRecord *r = (ProfileRaceRecord *)record;

            r->bestRaces[i] = time;
        }
    }
    return place;
}

/* "%d Feet" or "%d Meters" (the metric profile) */
static inline void Profile_AnnounceJump(float air, int metric, s32 racer)
{
    char text[0x40];
    s32  shown;

    if (metric)
        shown = FTOI_N(air * 0.3048f);
    else
        shown = FTOI_N(air);
    snprintf(text, 0x40, "New Personal Longest Jump %d %s!", shown, metric ? "Meters" : "Feet");
    Profile_Announce(text, racer);
}

/* 0x00324cc0 (412 B) a jump over 40 ft the track's longest. 1 when */
int Profile_CheckAir(QuadzillaUIProfile *self, float air, s32 *record, s32 quad, s32 announce,
                     s32 racer)
{
    s32 metric;
    s32 ret;

    if (Profile_NoRecords(quad))
        return 0;
    ret = 0;
    metric = (SETTINGS()->speedScale == METRIC_SCALE) ? 1 : 0;
    if (air > 40.0f && air > ((ProfileRaceRecord *)record)->bestAir) {
        ret = 1;
        if (announce)
            Profile_AnnounceJump(air, metric, racer);
        *(float *)((u8 *)record + 0x88) = air;
    }
    return ret;
}

/* 0x00324e60 (228 B) the track's most combos (a single one doesn't
   count) */
int Profile_CheckCombo(QuadzillaUIProfile *self, ProfileRaceRecord *rec, s32 combo, s32 quad, s32 announce,
                       s32 racer)
{
    if (combo == 1 || Profile_NoRecords(quad))
        return 0;
    s32 ret_ = 0;

    if (rec->bestCombo < combo) {
        ret_ = 1;
        if (announce)
            Profile_Announce("New Personal Most Combos!", racer);
        rec->bestCombo = combo;
    }
    return ret_;
}

/* 0x00324f50 (224 B) the track's best stunt score */
int Profile_CheckStunt(QuadzillaUIProfile *self, ProfileRaceRecord *rec, s32 points, s32 quad, s32 announce,
                       s32 racer)
{
    if (Profile_NoRecords(quad))
        return 0;
    s32 ret_ = 0;

    if (rec->bestStunt < points) {
        ret_ = 1;
        if (announce)
            Profile_Announce("New Personal Highest Stunt Score!", racer);
        rec->bestStunt = points;
    }
    return ret_;
}

/* the objectives' records: kept also with the records off (not the left
   quads, split screen, online) */
#define Profile_NoObjRecords(quad) ((quad) == NO_QUAD_A || (quad) == NO_QUAD_B || 1 < (SETTINGS())->players || (SETTINGS())->network)

/* 0x00325030 (376 B) an objective score among the track's three best (the
   best's quad kept): its place */
int Profile_CheckObjPoints(QuadzillaUIProfile *self, ProfileObjectiveRecord *rec, s32 points, s32 quad,
                           u8 announce, s32 racer)
{
    char text[0x40];
    s32 i;
    s32 place;
    s32 j;

    if (Profile_NoObjRecords(quad))
        return 0;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (rec->bestScores[i] < points) {
            if (i == 0)
                rec->quad = quad;
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New Personal %sHighest Objective Score!",
                     HallOfFame_PlaceText(place));
            Profile_Announce(text, racer);
        }
        for (j = 1; i <= j; j--)
            rec->bestScores[j + 1] = rec->bestScores[j];
        rec->bestScores[i] = points;
    }
    return place;
}

/* 0x003251b0 (372 B) the objective track's longest jump (any length) */
int Profile_CheckObjAir(QuadzillaUIProfile *self, float air, s32 *record, s32 quad, s32 announce,
                        s32 racer)
{
    s32 metric;
    s32 ret;

    if (Profile_NoObjRecords(quad))
        return 0;
    ret = 0;
    metric = (SETTINGS()->speedScale == METRIC_SCALE) ? 1 : 0;
    if (air > ((ProfileObjectiveRecord *)record)->bestAir) {
        ret = 1;
        if (announce)
            Profile_AnnounceJump(air, metric, racer);
        *(float *)((u8 *)record + 0x04) = air;
    }
    return ret;
}

/* 0x00325330 (216 B) */
int Profile_CheckObjCombo(QuadzillaUIProfile *self, ProfileObjectiveRecord *rec, s32 combo, s32 quad,
                          s32 announce, s32 racer)
{
    if (combo == 1 || Profile_NoObjRecords(quad))
        return 0;
    s32 ret_ = 0;

    if (rec->bestCombo < combo) {
        ret_ = 1;
        if (announce)
            Profile_Announce("New Personal Most Combos!", racer);
        rec->bestCombo = combo;
    }
    return ret_;
}

/* 0x00325410 (368 B) a stunt score among the objective track's three
   best */
int Profile_CheckObjStunt(QuadzillaUIProfile *self, ProfileObjectiveRecord *rec, s32 points, s32 quad,
                          s32 announce, s32 racer)
{
    char text[0x40];
    s32 i;
    s32 place;
    s32 j;

    if (Profile_NoObjRecords(quad))
        return 0;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (rec->bestStunts[i] < points) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New Personal %sHighest Stunt Score!", HallOfFame_PlaceText(place));
            Profile_Announce(text, racer);
        }
        for (j = 1; i <= j; j--)
            rec->bestStunts[j + 1] = rec->bestStunts[j];
        rec->bestStunts[i] = points;
    }
    return place;
}

/* ---- ContainerList<record *> (ContainerList.h) ---- */

/* 0x00325580 (48 B) */
ContainerList *ContainerList_Record_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    BIT_OF(self->flags, 0, 0) = 0;
    return self;
}

/* 0x003255b0 (124 B) */
int ContainerList_Record_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity << 2, "ContainerList.h", 0x41);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00325630 (124 B) */
int ContainerList_Record_Add(ContainerList *self, void *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_Record_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x003256b0 (20 B) */
void *ContainerList_Record_Get(ContainerList *self, s32 i)
{
    return self->items[i];
}

/* 0x003256d0 (152 B) */
int ContainerList_Record_Grow(ContainerList *self, s32 capacity)
{
    void **items;
    void **old;

    if (!(capacity > self->capacity))
        return 0;
    items = (void **)Mem_Alloc(capacity << 2, "ContainerList.h", 0x4d);
    if (items == NULL)
        return 0;
    memcpy(items, self->items, self->capacity << 2);
    old = self->items;
    self->items = items;
    Mem_FreeUntagged(old);
    self->capacity = capacity;
    return 1;
}
