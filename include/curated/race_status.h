/* race_status.h - RaceStatus (TU RaceStatus.cpp, 0x247570-0x24ebaf), for the
 * curated TUs: the race's bookkeeping - a record per racer (its place on
 * the track or at its gates, laps and times, position, the tricks of a
 * jump and their points, the jumps' distances, heights and air times),
 * the gates and triggers crossed, the countdown, the end; it reports to
 * the event (RaceStatusEventInterface, the event's +0x30) and to each
 * racer (RaceStatusVehicleInterface, the quad's +0x30).
 */
#ifndef CURATED_RACE_STATUS_H
#define CURATED_RACE_STATUS_H

#include "curated/track.h"              /* Track, TrackPos, GateClass, GameObject, Vec4 */
#include "curated/vtables.h"

struct RaceStatusEventInterface;
struct RaceRecord;

/* what the race status asks of a racer (0x10 B; a quad's +0x30, its vptr at
   +0xc: QuadzillaVehicle's "AI interface") */
typedef struct RaceStatusVehicleInterface {
    struct RaceRecord *record;      /* +0x0 AddRacer's */
    struct RaceStatus *status;      /* +0x4 */
    struct RaceRecord *linked;      /* +0x8 its ghost's record (AddLinked) */
    void      **vptr;               /* +0xc */
} RaceStatusVehicleInterface;

/* its slots (byte offsets; (iface, ...)) */
#define RSVI_SLOT_GET_STATE     0x08    /* 0 (rec): the record's position, velocity, heading */
#define RSVI_SLOT_LAP           0x0c    /* 1 (status, rec) */
#define RSVI_SLOT_BEST_LAP      0x10    /* 2 (status, rec) */
#define RSVI_SLOT_GATE_DONE     0x14    /* 3 (status, rec): an enduro's gate behind */
#define RSVI_SLOT_FINISH        0x18    /* 4 (status, rec) */
#define RSVI_SLOT_RACE_OVER     0x1c    /* 5 */
#define RSVI_SLOT_TARGET        0x20    /* 6 (const Vec4 *pos, const Vec4 *dir): where a
                                           respawn puts it, the way on */
#define RSVI_SLOT_GATE          0x24    /* 7 (status, gate): crossed */
#define RSVI_SLOT_GATE_BACK     0x28    /* 8 (status, gate): crossed backwards */
#define RSVI_SLOT_TRIGGER       0x2c    /* 9 (status, trigger) */
#define RSVI_SLOT_TRIGGER_BACK  0x30    /* 10 (status, trigger) */
#define RSVI_SLOT_POSITION      0x34    /* 11 (status, rec, other, s32 up) */
#define RSVI_SLOT_LEAD          0x38    /* 12 (status, rec) */
#define RSVI_SLOT_TRICKS        0x3c    /* 13 (status, rec): the jump's points */
#define RSVI_SLOT_TRICKS_END    0x40    /* 14 (float mult, rec, s32 landed) */
#define RSVI_SLOT_TRICK_END     0x44    /* 15 (float mult, rec, s32 landed) */
#define RSVI_SLOT_GUIDES        0x48    /* 16 (status, rec): off the course or reset */
#define RSVI_SLOT_WRONG_WAY     0x4c    /* 17 (status, rec) */
#define RSVI_SLOT_RESPAWN       0x50    /* 18 (status, rec) */
#define RSVI_SLOT_OUT_OF_TIME   0x54    /* 19 (status, rec) */
#define RSVI_SLOT_GO            0x58    /* 20 (status, rec): the countdown over */
#define RSVI_SLOT_RESET         0x60    /* 22 (status, rec): a computer racer's record reset */
#define RSVI_SLOT_JUMP_DIST     0x64    /* 23 (status, rec): a farthest jump */
#define RSVI_SLOT_JUMP_HEIGHT   0x68    /* 24 (status, rec): a highest */
#define RSVI_SLOT_AIR_TIME      0x6c    /* 25 (status, rec): a longest */

/* RaceStatusEventInterface's slots (byte offsets from its vptr at +0x8;
   (iface, status, ...)) */
#define RSEI_SLOT_LAP           0x08    /* 0 (status, rec) */
#define RSEI_SLOT_BEST_LAP      0x0c    /* 1 (status, rec) */
#define RSEI_SLOT_GATE_DONE     0x10    /* 2 (status, rec) */
#define RSEI_SLOT_FINISH        0x14    /* 3 (status, rec) */
#define RSEI_SLOT_RACE_OVER     0x18    /* 4 */
#define RSEI_SLOT_GATE          0x1c    /* 5 (status, rec, gate) */
#define RSEI_SLOT_GATE_BACK     0x20    /* 6 (status, rec, gate) */
#define RSEI_SLOT_TRIGGER       0x24    /* 7 (status, rec, trigger) */
#define RSEI_SLOT_TRIGGER_BACK  0x28    /* 8 (status, rec, trigger) */
#define RSEI_SLOT_POSITION      0x2c    /* 9 (status, rec, other, s32 up) */
#define RSEI_SLOT_LEAD          0x30    /* 10 (status, rec) */
#define RSEI_SLOT_TRICKS        0x34    /* 11 (status, rec): the jump's points */
#define RSEI_SLOT_TRICKS_END    0x38    /* 12 (float mult, rec, s32 landed) */
#define RSEI_SLOT_TRICK_END     0x3c    /* 13 (float mult, rec, s32 landed) */
#define RSEI_SLOT_TURN          0x40    /* 14 (rec): the racer whose turn it is */
#define RSEI_SLOT_GHOST_START   0x44    /* 15 (status, rec) */
#define RSEI_SLOT_GHOST_STOP    0x48    /* 16 (status, rec) */
#define RSEI_SLOT_LAP_RECORD    0x4c    /* 17 (status, rec, ghost) */
#define RSEI_SLOT_COUNTDOWN     0x50    /* 18 (float total, float elapsed, float step) */
#define RSEI_SLOT_GUIDES        0x54    /* 19 (status, rec): off the course or reset */
#define RSEI_SLOT_WRONG_WAY     0x58    /* 20 (status, rec) */
#define RSEI_SLOT_RESPAWN       0x5c    /* 21 (status, rec) */
#define RSEI_SLOT_OUT_OF_TIME   0x60    /* 22 (status, rec) */
#define RSEI_SLOT_RACE_START    0x64    /* 23 (status) */
#define RSEI_SLOT_JUMP_DIST     0x68    /* 24 (status, rec) */
#define RSEI_SLOT_JUMP_HEIGHT   0x6c    /* 25 (status, rec) */
#define RSEI_SLOT_AIR_TIME      0x70    /* 26 (status, rec) */

/* a trick of a racer's jump (0x28 B; the status's pool of 100) */
typedef struct RaceTrick {
    u32         flags;              /* +0x00 RTRICK_* */
    s32         id;                 /* +0x04 */
    float       points;             /* +0x08 (base + held * rate) * multiplier */
    float       base;               /* +0x0c */
    float       rate;               /* +0x10 a second it is held */
    float       multiplier;         /* +0x14 */
    float       field_18;           /* +0x18 */
    float       held;               /* +0x1c s */
    float       step;               /* +0x20 the points a multiple of it (0: any) */
    struct RaceTrick *next;         /* +0x24 the jump's earlier */
} RaceTrick;

#define RTRICK_COUNTED          0x01    /* its points count (cleared by a fall) */
#define RTRICK_ROUND            0x02    /* to the nearest step */
#define RTRICK_FLOOR            0x04    /* down to the step */
#define RTRICK_TIMED            0x08    /* matched by its held time too (turns) */

/* a lap's split (0x18 B; the status's pool, splitCount a racer) */
typedef struct RaceSplit {
    float       lapTime;            /* +0x00 */
    float       lapStart;           /* +0x04 the race time at its start */
    float       speed;              /* +0x08 the quad's at the line */
    s32         lap;                /* +0x0c */
    s32         position;           /* +0x10 */
    struct RaceSplit *next;         /* +0x14 the earlier */
} RaceSplit;

/* a racer's record (0x1f0 B; QuadVehicle.driver points at it) */
typedef struct RaceRecord {
    s32         index;              /* +0x000 the racer's */
    RaceStatusVehicleInterface *link; /* +0x004 */
    s64         flags;              /* +0x008 RECF_* (signed: masks sign-extend) */
    float       lineDist;           /* +0x010 to the line from keptPlace (an enduro: from the
                                       last position to the next gate) */
    float       dist;               /* +0x014 to the line from place (to the next gate) */
    float       along;              /* +0x018 Track_Locate's way along from keptPlace */
    float       progress;           /* +0x01c the way covered */
    float       lapsDist;           /* +0x020 the laps' lengths done */
    float       lapLength;          /* +0x024 this lap's */
    s32         position;           /* +0x028 from 1 */
    s32         lap;                /* +0x02c */
    s32         runs;               /* +0x030 split screen: the laps run against the ghost */
    s32         gates;              /* +0x034 an enduro's gates crossed */
    s32         field_38;           /* +0x038 */
    s32         onTrack;            /* +0x03c Track_Locate's (0 off) */
    s32         turns;              /* +0x040 the turns had (turns) */
    float       lastLap;            /* +0x044 */
    float       lapStart;           /* +0x048 the race time the lap began */
    float       bestLap;            /* +0x04c (0 none) */
    s32         bestLapNo;          /* +0x050 (-1) */
    u8          pad54[0xc];
    Vec4        pos;                /* +0x060 GET_STATE's */
    Vec4        prevPos;            /* +0x070 the last tick's */
    u8          pad80[0x30];
    GateClass  *nextGate;           /* +0x0b0 */
    s32         gateIndex;          /* +0x0b4 */
    TrackPos    place;              /* +0x0b8 */
    TrackPos    keptPlace;          /* +0x0c4 the last on the track */
    TrackPos    aheadPlace;         /* +0x0d0 the way on's */
    u8          padDC[8];
    float       raceTime;           /* +0x0e4 */
    float       lapTime;            /* +0x0e8 */
    float       behind;             /* +0x0ec the time behind the leader */
    float       offTrackTime;       /* +0x0f0 */
    float       timeLeft;           /* +0x0f4 the status's timeLimit at the start */
    RaceTrick  *tricks;             /* +0x0f8 the jump's, the last first */
    s32         combo;              /* +0x0fc the jump's tricks */
    float       trickTime;          /* +0x100 the jump's */
    float       points;             /* +0x104 */
    float       trickPoints;        /* +0x108 the jump's */
    s32        *gatesPassed;        /* +0x10c [gateCount] (RSF_GATES) */
    s32         jumps;              /* +0x110 */
    float       jumpDist;           /* +0x114 the last jump's (takeoff to landing) */
    float       bestJumpDist;       /* +0x118 */
    float       jumpHeight;         /* +0x11c the jump's highest above the ground */
    float       bestJumpHeight;     /* +0x120 */
    float       airTime;            /* +0x124 the jump's */
    float       bestAirTime;        /* +0x128 */
    float       height;             /* +0x12c above the ground (GET_STATE) */
    float       speed;              /* +0x130 (GET_STATE) */
    u8          pad134[0xc];
    Vec4        velocity;           /* +0x140 (GET_STATE) */
    Vec4        heading;            /* +0x150 (GET_STATE) */
    Vec4        trackDir;           /* +0x160 the track's way at place */
    float       offCourseTime;      /* +0x170 */
    float       offCourseBlink;     /* +0x174 */
    u8          pad178[4];
    float       backTime;           /* +0x17c going the wrong way */
    float       backBlink;          /* +0x180 */
    float       holdTime;           /* +0x184 (RECF_HOLDING) */
    float       score;              /* +0x188 the hold game's ranking */
    float       bestHold;           /* +0x18c */
    float       field_190;          /* +0x190 */
    float       field_194;          /* +0x194 */
    float       targetDist;         /* +0x198 */
    u8          pad19c[4];
    Vec4        target;             /* +0x1a0 the way on (unit) */
    Vec4        takeoffPos;         /* +0x1b0 */
    Vec4        landPos;            /* +0x1c0 */
    float       groundTime;         /* +0x1d0 since the landing */
    s32         team;               /* +0x1d4 */
    s32         field_1d8;          /* +0x1d8 */
    RaceSplit  *splits;             /* +0x1dc the last first (RSF_SPLITS) */
    struct RaceRecord *next;        /* +0x1e0 by position */
    u8          pad1e4[0xc];
} RaceRecord;

/* RaceRecord.flags */
#define RECF_DONE               0x000001 /* finished (or out of the time) */
#define RECF_RACING             0x000002
#define RECF_PLAYER             0x000004 /* a local player's */
#define RECF_AI                 0x000008 /* the computer's */
#define RECF_OUT                0x000010 /* out of the race (the physics off) */
#define RECF_TRICKS             0x000020 /* a jump's tricks counted */
#define RECF_TRICK              0x000040 /* a trick on */
#define RECF_TRICK_HELD         0x000080 /* its points growing */
#define RECF_IT                 0x000100 /* the turn's racer (turns); relay's runner */
#define RECF_HOLDING            0x000200
#define RECF_ON_GROUND          0x000400
#define RECF_WAS_ON_GROUND      0x000800
#define RECF_OFF_COURSE         0x001000 /* blinking off the track */
#define RECF_WRONG_WAY          0x002000 /* blinking going back */
#define RECF_TIME_UP            0x004000
#define RECF_REMOTE             0x008000 /* a network player's */
#define RECF_START_BEHIND       0x010000 /* the first line crossing is the start, no lap */
#define RECF_PRACTICE           0x020000 /* the first lap is no best lap */
#define RECF_CLOCK_HELD         0x040000 /* its time left not counted down */
#define RECF_AIR                0x080000 /* its jumps measured */
#define RECF_JUMP               0x100000 /* a landing to measure */
#define RECF_KEEP_BEST          0x200000 /* the best lap kept by a reset (a replay's) */
#define RECF_ABSENT             0x400000 /* online, no one plays it */

/* RaceStatus (vtable 0x4594c0 : GameObject, 0xe8 B) */
typedef struct RaceStatus {
    GameObject  base;               /* +0x00 */
    struct RaceStatusEventInterface *event; /* +0x30 Init's */
    RaceRecord *records;            /* +0x34 by position */
    RaceRecord *dropped;            /* +0x38 the absent ones (DropAbsent) */
    s32         racerCount;         /* +0x3c */
    void       *field_40;           /* +0x40 a list (relay): next at +0x90, +0x88's +4 a
                                       record */
    RaceTrick  *trickPool;          /* +0x44 [100] */
    RaceTrick  *freeTricks;         /* +0x48 */
    s32         splitCount;         /* +0x4c the laps a racer keeps (10 in a race) */
    s32         splitsMade;         /* +0x50 the pool's count */
    RaceSplit  *splitPool;          /* +0x54 [splitCount x racerCount] */
    RaceSplit  *freeSplits;         /* +0x58 */
    u32         flags;              /* +0x5c RSF_* */
    s32         mode;               /* +0x60 1 race, 2 practice, 3 split screen (ghosts),
                                       4 relay */
    s32         kind;               /* +0x64 RSKIND_* */
    Track      *track;              /* +0x68 */
    GateClass  *gates;              /* +0x6c in order (next at +0x88) */
    GateClass **gateTail;           /* +0x70 */
    GateClass  *triggers;           /* +0x74 */
    GateClass **triggerTail;        /* +0x78 */
    s32         triggerCount;       /* +0x7c */
    s32         gateCount;          /* +0x80 */
    s32         field_84;           /* +0x84 */
    s32         field_88;           /* +0x88 */
    s32         laps;               /* +0x8c */
    float       overTime;           /* +0x90 since a player finished */
    float       overDelay;          /* +0x94 the race over that long after (-1; 30) */
    float       timeLimit;          /* +0x98 a racer's time (0 none) */
    RaceRecord *current;            /* +0x9c the first player's (the turn's) */
    s32         field_a0;           /* +0xa0 */
    float       pointsStep;         /* +0xa4 the jump's points a multiple of it (1) */
    float       maxTurns;           /* +0xa8 */
    float       trickTolerance;     /* +0xac a timed trick's held time match (0.2) */
    float       maxHeight;          /* +0xb0 over the track's middle (-1: any) */
    float       countdown;          /* +0xb4 s (4; -1 none) */
    float       countdownStep;      /* +0xb8 the event told each (1) */
    float       countdownTime;      /* +0xbc */
    float       countdownTick;      /* +0xc0 */
    float       offCourseDelay;     /* +0xc4 (-1) */
    float       offCourseBlink;     /* +0xc8 (-1) */
    float       respawnDelay;       /* +0xcc off the track that long: respawned (5) */
    float       wrongWayDelay;      /* +0xd0 (-1; 1) */
    float       wrongWayBlink;      /* +0xd4 (-1) */
    float       handOverTime;       /* +0xd8 relay (1) */
    float       nearDist;           /* +0xdc to the start for a hand-over (50) */
    s32         ghostRuns;          /* +0xe0 split screen: the laps before the ghost (1) */
    float       landedTime;         /* +0xe4 on the ground that long: a jump measured (0.5) */
} RaceStatus;

/* RaceStatus.flags */
#define RSF_RUNNING             0x0001  /* the race on */
#define RSF_OVER                0x0002  /* no player racing (the race over) */
#define RSF_PLAYER_DONE         0x0004  /* a player finished: overDelay counts */
#define RSF_MENU                0x0008  /* a menu up: no tick */
#define RSF_FINISHED            0x0010  /* the race's end reached */
#define RSF_DRAW                0x0020  /* the gates drawn (debug) */
#define RSF_GATES               0x0040  /* the gates checked (gatesPassed) */
#define RSF_COUNTDOWN           0x0080
#define RSF_RESPAWN             0x0100  /* off the track respawnDelay: respawned */
#define RSF_TRIGGERS            0x0200
#define RSF_SPLITS              0x0400
#define RSF_OFF_COURSE          0x0800
#define RSF_WRONG_WAY           0x1000
#define RSF_OVER_SENT           0x2000
#define RSF_RANKED              0x4000  /* the positions by the race (else the grid's) */
#define RSF_JUMP                0x100000 /* (cleared for the record's RECF_JUMP, as the
                                            original) */
#define RSF_RACE                0x1f00

/* RaceStatus.kind */
#define RSKIND_ENDURO           1       /* gates in order */
#define RSKIND_TRACK            2       /* laps of the track */
#define RSKIND_GAME             3       /* points */
#define RSKIND_TIME             4       /* the time left */
#define RSKIND_TURNS            5       /* one racer at a time */
#define RSKIND_HOLD             6

#define RACESTATUS_VTABLE       (RaceStatusClass_vtable)

RaceStatus *RaceStatus_ctor(RaceStatus *self, int active);                      /* 0x00247570 */
RaceStatus *RaceStatus_Init(RaceStatus *self, struct RaceStatusEventInterface *event); /* 0x002477d0 */
RaceStatus *RaceStatus_dtor(RaceStatus *self, short flag);                      /* 0x002477e0 */
int   RaceStatus_ResetRecord(RaceStatus *self, RaceRecord *rec);                /* 0x00247900 */
int   RaceStatus_Start(RaceStatus *self);                                       /* 0x00247e90 */
int   RaceStatus_Tick(RaceStatus *self, float dt);                              /* 0x00248020 */
RaceRecord *RaceStatus_AddRacer(RaceStatus *self, RaceStatusVehicleInterface *link, u32 flags,
                                s32 index);                                     /* 0x00248260 */
RaceRecord *RaceStatus_AddLinked(RaceStatus *self, RaceRecord *rec,
                                 RaceStatusVehicleInterface *link, u32 flags);  /* 0x00248460 */
RaceRecord *RaceStatus_Find(RaceStatus *self, s32 byPosition, s32 n);           /* 0x002484c0 */
int   RaceStatus_Begin(RaceStatus *self);                                       /* 0x00248530 */
GateClass *RaceStatus_AddGate(RaceStatus *self, float f70, float height, float f78, float range,
                              s32 kind, const Vec4 *pos, const Vec4 *dir,
                              const Vec4 *size);                                /* 0x00248600 */
int   RaceStatus_RemoveGate(RaceStatus *self, GateClass *gate);                 /* 0x00248720 */
GateClass *RaceStatus_AddTrigger(RaceStatus *self, float f70, float height, float f78,
                                 float range, s32 kind, const Vec4 *pos, const Vec4 *dir,
                                 const Vec4 *size);                             /* 0x002487c0 */
int   RaceStatus_AddSplit(RaceStatus *self, RaceRecord *rec);                   /* 0x002488b0 */
RaceRecord *RaceStatus_FindLink(RaceStatus *self, RaceStatusVehicleInterface *link); /* 0x002489c0 */
int   RaceStatus_DropAbsent(RaceStatus *self);                                  /* 0x00248a00 */
int   RaceStatus_FreeRecords(RaceStatus *self, RaceRecord **list);              /* 0x00248aa0 */
int   RaceStatus_TickTrack(RaceStatus *self, float dt);                         /* 0x00248b20 */
int   RaceStatus_TickEnduro(RaceStatus *self, float dt);                        /* 0x0024a490 */
int   RaceStatus_TickTime(RaceStatus *self, float dt);                          /* 0x0024ba00 */
u32   RaceStatus_CheckOver(RaceStatus *self);                                   /* 0x0024c2c0 */
int   RaceStatus_NextTurn(RaceStatus *self, s32 hold);                          /* 0x0024c350 */
int   RaceStatus_TickTurns(RaceStatus *self, float dt);                         /* 0x0024c4c0 */
int   RaceStatus_TickHold(RaceStatus *self, float dt);                          /* 0x0024c940 */
int   RaceStatus_TagPassed(RaceStatus *self, RaceRecord *a, RaceRecord *b);     /* 0x0024cff0 */
int   RaceStatus_NearStart(RaceStatus *self, RaceRecord *rec);                  /* 0x0024d290 */
int   RaceStatus_FindPlayer(RaceStatus *self);                                  /* 0x0024d420 */
int   RaceStatus_ActivateRecords(RaceStatus *self);                             /* 0x0024d470 */
int   RaceStatus_Render3D(RaceStatus *self);                                    /* 0x0024d4b0 */
int   RaceStatus_StartTricks(RaceStatus *self, RaceRecord *rec);                /* 0x0024d5c0 */
int   RaceStatus_ClearTricks(RaceStatus *self, RaceRecord *rec);                /* 0x0024d640 */
int   RaceStatus_EndTricks(RaceStatus *self, float multiplier, RaceRecord *rec,
                           s32 landed);                                         /* 0x0024d690 */
int   RaceStatus_AddTrick(float base, float f18, float rate, float multiplier, float step,
                          RaceStatus *self, RaceRecord *rec, s32 id, u32 flags); /* 0x0024da00 */
int   RaceStatus_EndTrick(RaceStatus *self, float multiplier, RaceRecord *rec,
                          s32 landed);                                          /* 0x0024db30 */
int   RaceStatus_HoldTrick(RaceStatus *self, RaceRecord *rec, s32 on);          /* 0x0024dcb0 */
int   RaceStatus_UpdateTricks(RaceStatus *self, float dt);                      /* 0x0024dd00 */
int   RaceStatus_SetTime(RaceStatus *self, float t, RaceRecord *rec, s32 how);  /* 0x0024df00 */
int   RaceStatus_UpdateAir(RaceStatus *self, float dt, RaceRecord *rec);        /* 0x0024df70 */
int   RaceStatus_CheckOffCourse(RaceStatus *self, float dt, RaceRecord *rec);   /* 0x0024e240 */
int   RaceStatus_CheckWrongWay(RaceStatus *self, float dt, RaceRecord *rec);    /* 0x0024e3c0 */
int   RaceStatus_TickGame(RaceStatus *self, float dt);                          /* 0x0024e5a0 */
void  RaceStatus_NumberPositions(RaceStatus *self);                             /* 0x0024eb30 */

#endif /* CURATED_RACE_STATUS_H */
