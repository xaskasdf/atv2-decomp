/* hall_of_fame.h - the hall of fame (TU QuadzillaUIHallOfFame.cpp,
 * 0x3313b0-0x33383f), for the curated TUs: HallOfFame keeps, for each of
 * the sixteen event categories, a record per track (a race track's: the
 * three fastest laps and races, the longest jump, the most combos, the
 * highest stunt score; an objective track's: the three best objective and
 * stunt scores, the longest jump, the most combos) and the four best of
 * all. A new record is first named "@<racer>"; SetName puts the name the
 * racer types in its place. Saved with the memory card and read from
 * "HOF.bn" at start-up.
 */
#ifndef CURATED_HALL_OF_FAME_H
#define CURATED_HALL_OF_FAME_H

#include "curated/game_object.h"        /* ContainerList */

#define HOF_NAME_LEN            9       /* a name with its terminator */

/* one record (0x14 B) */
typedef struct HofEntry {
    union {
        float   f;                      /* a distance */
        s32     i;                      /* a count, a score */
    } value;                            /* +0x00 */
    char        name[HOF_NAME_LEN];     /* +0x04 */
    u8          pad0d[3];
    s32         quad;                   /* +0x10 */
} HofEntry;

/* a race track's records (0xa4 B; categories other than 2 and 3) */
typedef struct HofRaceRecord {
    float       lapTimes[3];            /* +0x00 the fastest laps (FLT_MAX none) */
    char        lapNames[3][HOF_NAME_LEN]; /* +0x0c */
    u8          pad27;
    s32         lapQuads[3];            /* +0x28 */
    float       raceTimes[3];           /* +0x34 the fastest races (3 laps in the enduros,
                                           else 5) */
    char        raceNames[3][HOF_NAME_LEN]; /* +0x40 */
    u8          pad5b;
    s32         raceQuads[3];           /* +0x5c */
    HofEntry    air;                    /* +0x68 the longest jump (value.f, feet) */
    HofEntry    combos;                 /* +0x7c the most combos */
    HofEntry    stunt;                  /* +0x90 the highest stunt score */
} HofRaceRecord;

/* an objective track's records (0x90 B; categories 2 and 3) */
typedef struct HofObjRecord {
    HofEntry    air;                    /* +0x00 the longest jump (value.f) */
    s32         points[3];              /* +0x14 the highest objective scores */
    char        pointNames[3][HOF_NAME_LEN]; /* +0x20 */
    u8          pad3b;
    s32         pointQuads[3];          /* +0x3c */
    HofEntry    combos;                 /* +0x48 the most combos */
    s32         stunts[3];              /* +0x5c the highest stunt scores */
    char        stuntNames[3][HOF_NAME_LEN]; /* +0x68 */
    u8          pad83;
    s32         stuntQuads[3];          /* +0x84 */
} HofObjRecord;

/* a category's records (0x18 B) */
typedef struct HofCategory {
    s32         category;               /* +0x00 its index */
    ContainerList records;              /* +0x04 HofRaceRecord * / HofObjRecord *: a
                                           race category's tracks twice (the
                                           championship's second class after) */
} HofCategory;

/* HallOfFame (0x1d4 B) */
typedef struct HallOfFame {
    HofEntry    best[4];                /* +0x000 of all: the longest jump, -, the most
                                           combos, the highest stunt score */
    HofCategory categories[16];         /* +0x050 */
    void       *current;                /* +0x1d0 the event's record (Prepare) */
} HallOfFame;

/* the kinds of records (HallOfFame_Kind) */
#define HOF_KIND_NONE           0       /* training, hockey: none kept */
#define HOF_KIND_RACE           1       /* HofRaceRecord */
#define HOF_KIND_OBJECTIVE      2       /* HofObjRecord */

/* the save's size (Write): the four best and the records, packed */
#define HOF_FILE_SIZE           0x4e24

s32   HallOfFame_Kind(void);                                                    /* 0x003313b0 */
HallOfFame *HallOfFame_ctor(HallOfFame *self);                                  /* 0x00331400 */
HofCategory *HofCategory_dtor(HofCategory *self, short flag);                   /* 0x00331630 */
HofCategory *HofCategory_ctor(HofCategory *self);                               /* 0x00331690 */
void  QuadzillaUIHallOfFame_Load(HallOfFame *self);                             /* 0x003316c0 */
void  HallOfFame_AddRecord(HallOfFame *self, s32 category, s32 index, s32 kind); /* 0x00331750 */
u8   *HallOfFame_Find(HallOfFame *self, s32 category, s32 track, s32 champClass); /* 0x00331970 */
void  HallOfFame_Prepare(HallOfFame *self, s32 category, s32 track, s32 champClass); /* 0x003319f0 */
void  HallOfFame_Write(HallOfFame *self, u8 *out, s32 unused, s32 *size);       /* 0x00331a20 */
void  HallOfFame_Read(HallOfFame *self, const u8 *in, s32 size);                /* 0x00331c90 */
void  HallOfFame_SetName(HallOfFame *self, s32 kind, const char *tag, const char *name); /* 0x00331f50 */
int   HallOfFame_IsRecord(HallOfFame *self, s32 kind, s32 racer);               /* 0x003321f0 */
int   HallOfFame_CheckLap(HallOfFame *self, float time, const char *name, s32 quad,
                          s32 announce, s32 racer);                             /* 0x003323d0 */
int   HallOfFame_CheckRace(HallOfFame *self, float time, const char *name, s32 quad,
                           s32 announce, s32 racer);                            /* 0x003325d0 */
int   HallOfFame_CheckAir(HallOfFame *self, float air, const char *name, s32 quad,
                          s32 announce, s32 racer);                             /* 0x00332810 */
int   HallOfFame_CheckCombo(HallOfFame *self, const char *name, s32 quad, s32 combo,
                            s32 announce, s32 racer);                           /* 0x003329e0 */
int   HallOfFame_CheckStunt(HallOfFame *self, const char *name, s32 quad, s32 points,
                            s32 announce, s32 racer);                           /* 0x00332b20 */
int   HallOfFame_CheckObjPoints(HallOfFame *self, const char *name, s32 quad, s32 points,
                                s32 announce, s32 racer);                       /* 0x00332c50 */
int   HallOfFame_CheckObjAir(HallOfFame *self, float air, const char *name, s32 quad,
                             s32 announce, s32 racer);                          /* 0x00332e30 */
int   HallOfFame_CheckObjCombo(HallOfFame *self, const char *name, s32 quad, s32 combo,
                               s32 announce, s32 racer);                        /* 0x00333000 */
int   HallOfFame_CheckObjStunt(HallOfFame *self, const char *name, s32 quad, s32 points,
                               s32 announce, s32 racer);                        /* 0x00333130 */
void  HallOfFame_GetLines(HallOfFame *self, s32 kind, s32 racer, ContainerList *out); /* 0x00333360 */
const char *HallOfFame_PlaceText(s32 place);                                    /* 0x003337a0 */
int   ContainerList_Record_Set(ContainerList *self, void *item, s32 i);         /* 0x003337f0 */

#endif /* CURATED_HALL_OF_FAME_H */
