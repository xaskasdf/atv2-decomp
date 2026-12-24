/* QuadzillaUIHallOfFame.cpp - curated reconstruction of TU
 * "QuadzillaUIHallOfFame.cpp" (0x3313b0-0x33383f, its name at 0x445e20):
 * the hall of fame (curated/hall_of_fame.h) - each category's records a
 * track (race or objective records), the four best of all, the checks
 * that put a racer's result in them (announced on the info text, the
 * entry named "@<racer>" until SetName), the lines the record prompt
 * shows, the save's packing and "HOF.bn" read at start-up; a
 * ContainerList<record *> copy closes the TU.
 * SoultreeCollisionObject.cpp ends before it; ProjectedScreen.cpp follows.
 *
 * Checked against the disassembly.
 */
#include "curated/hall_of_fame.h"
#include "curated/quadzilla_game.h"
#include "curated/quadzilla_settings.h"
#include "curated/quadzilla_event.h"    /* QuadzillaEvent.overlays, ContainerList_String_Add */
#include "curated/quadzilla_overlay_manager.h" /* QuadzillaOverlayManager.infoText */
#include "curated/quadzilla_overlays.h" /* QuadzillaInfoText_Show */
#include "curated/quadzilla_ui_profile.h" /* ContainerList_Record_* */
#include "curated/data_access.h"        /* File_* */
#include "curated/psx_render.h"         /* Mem_*, snprintf, strcpy, memcpy, g_fileReader */

extern "C" int   strcmp(const char *a, const char *b);                              /* FUN_0036f8b8 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* FUN_00370160 */
extern void *__construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count); /* 0x0034d0d0 */

static const char kFile[] = "QuadzillaUIHallOfFame.cpp";

#define GAME()                  ((QuadzillaGame *)g_gameConfig)
#define SETTINGS()              (GAME()->settings)
#define HOF_QUAD_EXCLUDED(q)    ((q) == 0x15 || (q) == 1)      /* not on the record */
#define HOF_METRIC()            (SETTINGS()->speedScale == 1.08f)
#define FEET_TO_METERS          0.3048f
#define HOF_TAG(n, racer)       ((n)[0] == '@' && (s32)(n)[1] == (racer) + '0')

/* the race categories' tracks are kept twice (the championship's second
   class after); the objective categories once */
#define HOF_RACE_CATEGORY(c)    ((c) == 0 || (c) == 1 || ((c) >= 4 && (c) <= 8))
#define HOF_OBJ_CATEGORY(c)     ((c) == 2 || (c) == 3)

/* the event's info text, for the announcements */
static inline GameObject *HallOfFame_InfoText(void)
{
    QuadzillaOverlayManager *ov =
        (QuadzillaOverlayManager *)((QuadzillaEvent *)GAME()->event)->overlays;

    return (GameObject *)ov->infoText;
}

/* the announcement, when asked for */
static inline void HallOfFame_Announce(const char *text, s32 racer)
{
    GameObject *info = HallOfFame_InfoText();

    if (info != NULL)
        QuadzillaInfoText_Show(info, 1.5f, text, racer, 0, -1.0f, -1);
}

/* 0x003313b0 (80 B) the kind of records the settings' event keeps */
s32 HallOfFame_Kind(void)
{
    switch (SETTINGS()->eventType) {
    case EVENT_SHORT_ENDURO:
    case EVENT_LONG_ENDURO:
    case EVENT_NATIONAL:
    case EVENT_STADIUM:
    case EVENT_SUPERCROSS:
        return HOF_KIND_RACE;
    case EVENT_OBJECTIVE:
    case EVENT_KING_OF_THE_HILL:
    case EVENT_TAG:
    case EVENT_TREASURE_HUNT:
    case EVENT_FREE_RIDE:
        return HOF_KIND_OBJECTIVE;
    default:
        return HOF_KIND_NONE;
    }
}

/* 0x00331400 (560 B) the four best cleared; each category's records made
   empty, a track's (twice in a race category) */
HallOfFame *HallOfFame_ctor(HallOfFame *volatile self)
{
    s32 c;
    s32 i;
    s32 n;

    __construct_array(self->categories, (void *)HofCategory_ctor, (void *)HofCategory_dtor,
                      sizeof(HofCategory), 16);
    self->best[0].value.i = 0;
    strcpy(self->best[0].name, "");
    self->best[0].quad = 0;
    self->best[1].value.i = 0;
    strcpy(self->best[1].name, "");
    self->best[1].quad = 0;
    self->best[2].value.i = 0;
    strcpy(self->best[2].name, "");
    self->best[2].quad = 0;
    self->best[3].value.i = 0;
    strcpy(self->best[3].name, "");
    self->best[3].quad = 0;
    self->current = NULL;
    for (c = 0; c < 16; c++) {
        self->categories[c].category = c;
        switch (c) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            n = SETTINGS()->categories[c].trackCount;
            n <<= 1;
            if (n > 0)
                ContainerList_Record_Init(&self->categories[c].records, n, 16);
            for (i = 0; i < n; i++)
                HallOfFame_AddRecord(self, c, i, HOF_KIND_RACE);
            break;
        case 2:
        case 3:
            n = SETTINGS()->categories[c].trackCount;
            if (n > 0)
                ContainerList_Record_Init(&self->categories[c].records, n, 16);
            for (i = 0; i < n; i++)
                HallOfFame_AddRecord(self, c, i, HOF_KIND_OBJECTIVE);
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
    }
    return self;
}

/* 0x00331630 (96 B) the records' array freed (not the records) */
HofCategory *HofCategory_dtor(HofCategory *self, short flag)
{
    if (self != NULL) {
        if (&self->records != NULL)                     /* (as the original) */
            Mem_FreeUntagged(self->records.items);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00331690 (44 B) */
HofCategory *HofCategory_ctor(HofCategory *self)
{
    ContainerList_Record_ctor(&self->records);
    return self;
}

/* 0x003316c0 (136 B) "HOF.bn" read in at start-up, when there */
void QuadzillaUIHallOfFame_Load(HallOfFame *self)
{
    struct {
        s32 size;
        u8  data[20012];
    } buf;
    s64 file;

    file = File_Open(g_fileReader, "HOF.bn", "rb");
    if (file == -1)
        return;
    File_ReadBytes(g_fileReader, file, &buf, HOF_FILE_SIZE);
    HallOfFame_Read(self, buf.data, buf.size);
    File_Close(g_fileReader, file);
}

/* 0x00331750 (540 B) an empty record of kind for category's list (its
   times FLT_MAX) */
void HallOfFame_AddRecord(HallOfFame *self, s32 category, s32 index, s32 kind)
{
    s32 k;
    HofObjRecord *obj;
    HofRaceRecord *race;

    switch (kind) {
    case HOF_KIND_OBJECTIVE:
        obj = (HofObjRecord *)Mem_New(0x90, kFile, 311);
        for (k = 0; k < 3; k++) {
            obj->points[k] = 0;
            strcpy(obj->pointNames[k], "");
            obj->pointQuads[k] = 0;
            obj->stunts[k] = 0;
            strcpy(obj->stuntNames[k], "");
            obj->stuntQuads[k] = 0;
        }
        obj->air.value.i = 0;
        strcpy(obj->air.name, "");
        obj->air.quad = 0;
        obj->combos.value.i = 0;
        strcpy(obj->combos.name, "");
        obj->combos.quad = 0;
        ContainerList_Record_Add(&self->categories[category].records, obj);
        break;
    case HOF_KIND_RACE:
        race = (HofRaceRecord *)Mem_New(0xa4, kFile, 332);
        for (k = 0; k < 3; k++) {
            race->lapTimes[k] = 3.4028235e38f;
            strcpy(race->lapNames[k], "");
            race->lapQuads[k] = 0;
            race->raceTimes[k] = 3.4028235e38f;
            strcpy(race->raceNames[k], "");
            race->raceQuads[k] = 0;
        }
        race->air.value.i = 0;
        strcpy(race->air.name, "");
        race->air.quad = 0;
        race->combos.value.i = 0;
        strcpy(race->combos.name, "");
        race->combos.quad = 0;
        race->stunt.value.i = 0;
        strcpy(race->stunt.name, "");
        race->stunt.quad = 0;
        ContainerList_Record_Add(&self->categories[category].records, race);
        break;
    }
}

/* 0x00331970 (128 B) category's record of track (a race category's second
   class: its second half). NULL when the list was never made */
u8 *HallOfFame_Find(HallOfFame *self, s32 category, s32 track, s32 champClass)
{
    if (champClass == 2 && category != 2 && category != 3)
        track += SETTINGS()->categories[category].trackCount;
    if (self->categories[category].records.bits.allocated)
        return (u8 *)ContainerList_Record_Get(&self->categories[category].records, track);
    return NULL;
}

/* 0x003319f0 (40 B) the event's record picked */
void HallOfFame_Prepare(HallOfFame *self, s32 category, s32 track, s32 champClass)
{
    self->current = HallOfFame_Find(self, category, track, champClass);
}

/* 0x00331a20 (612 B) the save: the four best (each value, name, quad packed
   to 0x11 B), then each category's index and its records */
void HallOfFame_Write(HallOfFame *self, u8 *out, s32 unused, s32 *size)
{
    s32 c;
    u8 *p;
    u8 *rec;
    s32 n;
    s32 i;

    p = out;

    memcpy(out, &self->best[0].value, 4);
    memcpy(out + 4, self->best[0].name, 9);
    memcpy(out + 0xd, &self->best[0].quad, 4);
    memcpy(out + 0x11, &self->best[1].value, 4);
    memcpy(out + 0x15, self->best[1].name, 9);
    memcpy(out + 0x1e, &self->best[1].quad, 4);
    memcpy(out + 0x22, &self->best[2].value, 4);
    memcpy(out + 0x26, self->best[2].name, 9);
    memcpy(out + 0x2f, &self->best[2].quad, 4);
    memcpy(out + 0x33, &self->best[3].value, 4);
    memcpy(out + 0x37, self->best[3].name, 9);
    memcpy(out + 0x40, &self->best[3].quad, 4);
    p += 0x44;
    for (c = 0; c < 16; c++) {
        memcpy(p, &self->categories[c].category, 4);
        p += 4;
        switch (c) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
                n = SETTINGS()->categories[c].trackCount;
                for (i = 0; i < n << 1; i++) {
                    HallOfFame_Find(self, c, i, 0);         /* twice (as the original) */
                    rec = HallOfFame_Find(self, c, i, 0);
                    memcpy(p, rec, 0xa4);
                    p += 0xa4;
                }
            break;
        case 2:
        case 3:
                n = SETTINGS()->categories[c].trackCount;
                for (i = 0; i < n; i++) {
                    rec = HallOfFame_Find(self, c, i, 0);
                    memcpy(p, rec, 0x90);
                    p += 0x90;
                }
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
    }
    *size = p - out;
}

/* 0x00331c90 (700 B) Write's packing read back: each record replaced by a
   copy of the save's */
void HallOfFame_Read(HallOfFame *self, const u8 *in, s32 size)
{
    const u8 *p;
    s32 n;
    s32 c;
    s32 i;
    void *rec;

    memcpy(&self->best[0].value, in, 4);
    memcpy(self->best[0].name, in + 4, 9);
    memcpy(&self->best[0].quad, in + 0xd, 4);
    memcpy(&self->best[1].value, in + 0x11, 4);
    memcpy(self->best[1].name, in + 0x15, 9);
    memcpy(&self->best[1].quad, in + 0x1e, 4);
    memcpy(&self->best[2].value, in + 0x22, 4);
    memcpy(self->best[2].name, in + 0x26, 9);
    memcpy(&self->best[2].quad, in + 0x2f, 4);
    memcpy(&self->best[3].value, in + 0x33, 4);
    memcpy(self->best[3].name, in + 0x37, 9);
    memcpy(&self->best[3].quad, in + 0x40, 4);
    p = in + 0x44;
    for (c = 0; c < 16; c++) {
        memcpy((void *)p, &self->categories[c].category, 4);   /* into the buffer (as the original) */
        p += 4;
        switch (c) {
        case 0:
        case 1:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            n = SETTINGS()->categories[c].trackCount;
            for (i = 0; i < n << 1; i++) {
                rec = Mem_New(0xa4, kFile, 532);
                memcpy(rec, p, 0xa4);
                Mem_Delete(ContainerList_Record_Get(&self->categories[c].records, i));
                ContainerList_Record_Set(&self->categories[c].records, rec, i);
                p += 0xa4;
            }
            break;
        case 2:
        case 3: {
            void *rec;

            n = SETTINGS()->categories[c].trackCount;
            for (i = 0; i < n; i++) {
                rec = Mem_New(0x90, kFile, 544);
                memcpy(rec, p, 0x90);
                Mem_Delete(ContainerList_Record_Get(&self->categories[c].records, i));
                ContainerList_Record_Set(&self->categories[c].records, rec, i);
                p += 0x90;
            }
            break;
        }
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
            break;
        }
    }
}

/* name for tag if the entry has it (a new record's "@<racer>") */
static inline void HallOfFame_Rename(char *entry, const char *tag, const char *name)
{
    if (strcmp(entry, tag) == 0)
        strncpy(entry, name, HOF_NAME_LEN);
}

/* 0x00331f50 (664 B) the event's record and the four best: every entry
   named tag renamed name */
void HallOfFame_SetName(HallOfFame *self, s32 kind, const char *tag, const char *name)
{
    s32 k;
    HofObjRecord *obj;
    HofRaceRecord *race;

    switch (kind) {
    case HOF_KIND_OBJECTIVE:
        obj = (HofObjRecord *)self->current;
        for (k = 0; k < 3; k++) {
            HallOfFame_Rename(obj->pointNames[k], tag, name);
            HallOfFame_Rename(obj->stuntNames[k], tag, name);
        }
        HallOfFame_Rename(obj->combos.name, tag, name);
        HallOfFame_Rename(obj->air.name, tag, name);
        break;
    case HOF_KIND_RACE:
        race = (HofRaceRecord *)self->current;
        for (k = 0; k < 3; k++) {
            HallOfFame_Rename(race->lapNames[k], tag, name);
            HallOfFame_Rename(race->raceNames[k], tag, name);
        }
        HallOfFame_Rename(race->combos.name, tag, name);
        HallOfFame_Rename(race->air.name, tag, name);
        HallOfFame_Rename(race->stunt.name, tag, name);
        break;
    }
    HallOfFame_Rename(self->best[0].name, tag, name);
    HallOfFame_Rename(self->best[1].name, tag, name);
    HallOfFame_Rename(self->best[2].name, tag, name);
    HallOfFame_Rename(self->best[3].name, tag, name);
}

/* 0x003321f0 (480 B) whether racer set one of the event's records (not
   online) */
int HallOfFame_IsRecord(HallOfFame *self, s32 kind, s32 racer)
{
    HofRaceRecord *race;
    HofObjRecord *obj;
    s32 k;

    if (self->current == NULL)
        return 0;
    if (SETTINGS()->network)
        return 0;
    switch (kind) {
    case HOF_KIND_OBJECTIVE:
        obj = (HofObjRecord *)self->current;
        for (k = 0; k < 3; k++) {
            if (HOF_TAG(obj->pointNames[k], racer))
                return 1;
            if (HOF_TAG(obj->stuntNames[k], racer))
                return 1;
        }
        if (HOF_TAG(obj->combos.name, racer))
            return 1;
        if (HOF_TAG(obj->air.name, racer))
            return 1;
        break;
    case HOF_KIND_RACE:
        race = (HofRaceRecord *)self->current;
        for (k = 0; k < 3; k++) {
            if (HOF_TAG(race->lapNames[k], racer))
                return 1;
            if (HOF_TAG(race->raceNames[k], racer))
                return 1;
        }
        if (HOF_TAG(race->combos.name, racer))
            return 1;
        if (HOF_TAG(race->air.name, racer))
            return 1;
        if (HOF_TAG(race->stunt.name, racer))
            return 1;
    }
    return 0;
}

/* 0x003323d0 (504 B) a lap: its place among the three fastest (0 none;
   only with the vegetation on, not online, not quads 1 and 0x15) */
int HallOfFame_CheckLap(HallOfFame *self, float time, const char *name, s32 quad, s32 announce,
                        s32 racer)
{
    char text[0x40];
    s32 i;
    s32 j;
    HofRaceRecord *rec;
    s32 place;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->vegetation == 0 || SETTINGS()->network)
        return 0;
    rec = (HofRaceRecord *)self->current;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (time < rec->lapTimes[i]) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New %sFastest Lap Time!", HallOfFame_PlaceText(place));
            HallOfFame_Announce(text, racer);
        }
        for (j = 1; i <= j; j--) {
            rec->lapTimes[j + 1] = rec->lapTimes[j];
            strcpy(rec->lapNames[j + 1], rec->lapNames[j]);
            rec->lapQuads[j + 1] = rec->lapQuads[j];
        }
        rec->lapTimes[i] = time;
        strncpy(rec->lapNames[i], name, HOF_NAME_LEN);
        rec->lapQuads[i] = quad;
    }
    return place;
}

/* 0x003325d0 (568 B) a race's time (3 laps in the enduros, else 5): its
   place among the three fastest */
int HallOfFame_CheckRace(HallOfFame *self, float time, const char *name, s32 quad,
                         s32 announce, s32 racer)
{
    char text[0x40];
    s32 i;
    s32 j;
    HofRaceRecord *rec;
    s32 place;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->vegetation == 0 || SETTINGS()->network)
        return 0;
    rec = (HofRaceRecord *)self->current;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (time < rec->raceTimes[i]) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            if (SETTINGS()->eventType == EVENT_SHORT_ENDURO || SETTINGS()->eventType == EVENT_LONG_ENDURO)
                snprintf(text, 0x40, "New %sFastest 3 Lap Race Time!", HallOfFame_PlaceText(place));
            else
                snprintf(text, 0x40, "New %sFastest 5 Lap Race Time!", HallOfFame_PlaceText(place));
            HallOfFame_Announce(text, racer);
        }
        for (j = 1; i <= j; j--) {
            rec->raceTimes[j + 1] = rec->raceTimes[j];
            strcpy(rec->raceNames[j + 1], rec->raceNames[j]);
            rec->raceQuads[j + 1] = rec->raceQuads[j];
        }
        rec->raceTimes[i] = time;
        strncpy(rec->raceNames[i], name, HOF_NAME_LEN);
        rec->raceQuads[i] = quad;
    }
    return place;
}

/* a jump's announcement: in meters with the metric profile */
static inline void HallOfFame_AnnounceAir(float air, s32 metric, s32 racer)
{
    char text[0x40];
    s32  shown;

    if (metric)
        shown = FTOI_N(air * FEET_TO_METERS);
    else
        shown = FTOI_N(air);
    snprintf(text, 0x40, "New Longest Jump %d %s!", shown, metric ? "Meters" : "Feet");
    HallOfFame_Announce(text, racer);
}

/* entry set to value, name, quad */
static inline void HofEntry_Set(HofEntry *e, s32 value, const char *name, s32 quad)
{
    e->value.i = value;
    strncpy(e->name, name, HOF_NAME_LEN);
    e->quad = quad;
}

/* 0x00332810 (464 B) a jump: the track's longest (and of all). 1 if */
int HallOfFame_CheckAir(HallOfFame *self, float air, const char *name, s32 quad, s32 announce,
                        s32 racer)
{
    HofRaceRecord *rec;
    s32 metric;
    s32 ret;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->vegetation == 0 || SETTINGS()->network)
        return 0;
    rec = (HofRaceRecord *)self->current;
    ret = 0;
    metric = HOF_METRIC() ? 1 : 0;
    if (air > rec->air.value.f) {
        ret = 1;
        if (announce)
            HallOfFame_AnnounceAir(air, metric, racer);
        rec->air.value.f = air;
        strncpy(rec->air.name, name, HOF_NAME_LEN);
        rec->air.quad = quad;
        if (air > self->best[0].value.f) {
            self->best[0].value.f = air;
            strncpy(self->best[0].name, name, HOF_NAME_LEN);
            self->best[0].quad = quad;
        }
    }
    return ret;
}

/* 0x003329e0 (308 B) combos (more than one): the track's most (and of
   all). 1 if */
int HallOfFame_CheckCombo(HallOfFame *self, const char *name, s32 quad, s32 combo, s32 announce,
                          s32 racer)
{
    HofRaceRecord *rec;

    if (combo == 1 || HOF_QUAD_EXCLUDED(quad) || SETTINGS()->vegetation == 0 ||
        SETTINGS()->network)
        return 0;
    rec = (HofRaceRecord *)self->current;
    s32 ret_ = 0;

    if (rec->combos.value.i < combo) {
        ret_ = 1;
        if (announce)
            HallOfFame_Announce("New Most Combos!", racer);
        HofEntry_Set(&rec->combos, combo, name, quad);
        if (self->best[2].value.i < combo)
            HofEntry_Set(&self->best[2], combo, name, quad);
    }
    return ret_;
}

/* 0x00332b20 (304 B) a stunt score: the track's highest (and of all). 1
   if */
int HallOfFame_CheckStunt(HallOfFame *self, const char *name, s32 quad, s32 points, s32 announce,
                          s32 racer)
{
    HofRaceRecord *rec;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->vegetation == 0 || SETTINGS()->network)
        return 0;
    rec = (HofRaceRecord *)self->current;
    s32 ret_ = 0;

    if (rec->stunt.value.i < points) {
        ret_ = 1;
        if (announce)
            HallOfFame_Announce("New Highest Stunt Score!", racer);
        HofEntry_Set(&rec->stunt, points, name, quad);
        if (self->best[3].value.i < points)
            HofEntry_Set(&self->best[3], points, name, quad);
    }
    return ret_;
}

/* 0x00332c50 (480 B) an objective score: its place among the three
   highest (the objective checks don't ask for the vegetation) */
int HallOfFame_CheckObjPoints(HallOfFame *self, const char *name, s32 quad, s32 points,
                              s32 announce, s32 racer)
{
    char text[0x40];
    s32 place;
    s32 i;
    s32 j;
    HofObjRecord *rec;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->network)
        return 0;
    rec = (HofObjRecord *)self->current;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (rec->points[i] < points) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New %sHighest Objective Score!", HallOfFame_PlaceText(place));
            HallOfFame_Announce(text, racer);
        }
        for (j = 1; i <= j; j--) {
            rec->points[j + 1] = rec->points[j];
            strcpy(rec->pointNames[j + 1], rec->pointNames[j]);
            rec->pointQuads[j + 1] = rec->pointQuads[j];
        }
        rec->points[i] = points;
        strncpy(rec->pointNames[i], name, HOF_NAME_LEN);
        rec->pointQuads[i] = quad;
    }
    return place;
}

/* 0x00332e30 (456 B) an objective track's jump: its longest (and of all).
   1 if */
int HallOfFame_CheckObjAir(HallOfFame *self, float air, const char *name, s32 quad,
                           s32 announce, s32 racer)
{
    HofObjRecord *rec;
    s32 metric;
    s32 ret;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->network)
        return 0;
    rec = (HofObjRecord *)self->current;
    ret = 0;
    metric = HOF_METRIC() ? 1 : 0;
    if (air > rec->air.value.f) {
        if (announce)
            HallOfFame_AnnounceAir(air, metric, racer);
        ret = 1;
        rec->air.value.f = air;
        strncpy(rec->air.name, name, HOF_NAME_LEN);
        rec->air.quad = quad;
        if (air > self->best[0].value.f) {
            self->best[0].value.f = air;
            strncpy(self->best[0].name, name, HOF_NAME_LEN);
            self->best[0].quad = quad;
        }
    }
    return ret;
}

/* 0x00333000 (296 B) an objective track's combos: its most (and of all).
   1 if */
int HallOfFame_CheckObjCombo(HallOfFame *self, const char *name, s32 quad, s32 combo,
                             s32 announce, s32 racer)
{
    HofObjRecord *rec;

    if (combo == 1 || HOF_QUAD_EXCLUDED(quad) || SETTINGS()->network)
        return 0;
    rec = (HofObjRecord *)self->current;
    s32 ret_ = 0;

    if (rec->combos.value.i < combo) {
        ret_ = 1;
        if (announce)
            HallOfFame_Announce("New Most Combos!", racer);
        HofEntry_Set(&rec->combos, combo, name, quad);
        if (self->best[2].value.i < combo)
            HofEntry_Set(&self->best[2], combo, name, quad);
    }
    return ret_;
}

/* 0x00333130 (548 B) an objective track's stunt score: its place among
   the three highest (the highest of all too) */
int HallOfFame_CheckObjStunt(HallOfFame *self, const char *name, s32 quad, s32 points,
                             s32 announce, s32 racer)
{
    char text[0x40];
    s32 place;
    s32 i;
    s32 j;
    HofObjRecord *rec;

    if (HOF_QUAD_EXCLUDED(quad) || SETTINGS()->network)
        return 0;
    rec = (HofObjRecord *)self->current;
    place = 0;
    for (i = 0; i < 3; i++) {
        if (rec->stunts[i] < points) {
            place = i + 1;
            break;
        }
    }
    if (place != 0) {
        if (announce) {
            snprintf(text, 0x40, "New %sHighest Stunt Score!", HallOfFame_PlaceText(place));
            HallOfFame_Announce(text, racer);
        }
        for (j = 1; i <= j; j--) {
            rec->stunts[j + 1] = rec->stunts[j];
            strcpy(rec->stuntNames[j + 1], rec->stuntNames[j]);
            rec->stuntQuads[j + 1] = rec->stuntQuads[j];
        }
        rec->stunts[i] = points;
        strncpy(rec->stuntNames[i], name, HOF_NAME_LEN);
        rec->stuntQuads[i] = quad;
        if (self->best[3].value.i < points)
            HofEntry_Set(&self->best[3], points, name, quad);
    }
    return place;
}

/* line to out */
static inline void HallOfFame_Line(ContainerList *out, const char *line)
{
    ContainerList_String_Add(out, (char *)line);
}

/* 0x00333360 (1076 B) the record prompt's lines: the records racer set in
   the event's record (its first place in each list) */
void HallOfFame_GetLines(HallOfFame *self, s32 kind, s32 racer, ContainerList *out)
{
    HofRaceRecord *race;
    HofObjRecord *obj;
    s32 type;
    s32 k;

    switch (kind) {
    case HOF_KIND_OBJECTIVE:
        obj = (HofObjRecord *)self->current;
        for (k = 0; k < 3; k++) {
            if (HOF_TAG(obj->pointNames[k], racer)) {
                switch (k) {
                case 0:
                    HallOfFame_Line(out, "Highest Objective Score");
                    break;
                case 1:
                    HallOfFame_Line(out, "2nd Highest Objective Score");
                    break;
                case 2:
                    HallOfFame_Line(out, "3rd Highest Objective Score");
                    break;
                }
                break;
            }
        }
        for (k = 0; k < 3; k++) {
            if (HOF_TAG(obj->stuntNames[k], racer)) {
                switch (k) {
                case 0:
                    HallOfFame_Line(out, "Highest Stunt Score");
                    break;
                case 1:
                    HallOfFame_Line(out, "2nd Highest Stunt Score");
                    break;
                case 2:
                    HallOfFame_Line(out, "3rd Highest Stunt Score");
                    break;
                }
                break;
            }
        }
        if (HOF_TAG(obj->combos.name, racer))
            HallOfFame_Line(out, "Most Combos");
        if (HOF_TAG(obj->air.name, racer))
            HallOfFame_Line(out, "Longest Jump");
        break;
    case HOF_KIND_RACE:
        race = (HofRaceRecord *)self->current;
        for (k = 0; k < 3; k++) {
            if (HOF_TAG(race->lapNames[k], racer)) {
                switch (k) {
                case 0:
                    HallOfFame_Line(out, "Fastest Lap Time");
                    break;
                case 1:
                    HallOfFame_Line(out, "2nd Fastest Lap Time");
                    break;
                case 2:
                    HallOfFame_Line(out, "3rd Fastest Lap Time");
                    break;
                }
                break;
            }
        }
        for (k = 0; k < 3; k++) {
            if (HOF_TAG(race->raceNames[k], racer)) {
                type = SETTINGS()->eventType;
                if (type == EVENT_SHORT_ENDURO || type == EVENT_LONG_ENDURO) {
                    switch (k) {
                    case 0:
                        HallOfFame_Line(out, "Fastest 3 Lap Race Time");
                        break;
                    case 1:
                        HallOfFame_Line(out, "2nd Fastest 3 Lap Race Time");
                        break;
                    case 2:
                        HallOfFame_Line(out, "3rd Fastest 3 Lap Race Time");
                        break;
                    }
                } else {
                    switch (k) {
                    case 0:
                        HallOfFame_Line(out, "Fastest 5 Lap Race Time");
                        break;
                    case 1:
                        HallOfFame_Line(out, "2nd Fastest 5 Lap Race Time");
                        break;
                    case 2:
                        HallOfFame_Line(out, "3rd Fastest 5 Lap Race Time");
                        break;
                    }
                }
                break;
            }
        }
        if (HOF_TAG(race->combos.name, racer))
            HallOfFame_Line(out, "Most Combos");
        if (HOF_TAG(race->air.name, racer))
            HallOfFame_Line(out, "Longest Jump");
        if (HOF_TAG(race->stunt.name, racer))
            HallOfFame_Line(out, "Highest Stunt Score");
        break;
    }
}

/* 0x003337a0 (80 B) a place's prefix: "", "2nd ", "3rd " */
const char *HallOfFame_PlaceText(s32 place)
{
    static const char s_second[] = "2nd ";      /* 0x004461d0 */
    static const char s_third[] = "3rd ";       /* 0x004461d8 */

    switch (place) {
    case 1:
        return "";
    case 2:
        return s_second;
    case 3:
        return s_third;
    }
    return "";
}

/* 0x003337f0 (68 B) ContainerList<record *>: item at i (inside, with the
   array). 1 if set */
int ContainerList_Record_Set(ContainerList *self, void *item, s32 i)
{
    if (i < 0 || i >= self->count || self->items == NULL)
        return 0;
    self->items[i] = item;
    return 1;
}
