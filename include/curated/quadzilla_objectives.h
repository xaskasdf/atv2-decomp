/* quadzilla_objectives.h - the objective event's goals (TU
 * QuadzillaObjectives.cpp, 0x2fa0d0-0x2fc6bf), for the curated TUs:
 * QuadzillaObjective, a goal read from an .obj file's "Objective<n>"
 * section, and its kinds - CherryPick (hit the targets: points and time
 * each), Stunt (reach the track's point levels) and ComboMambo (land a
 * number of different combos).
 */
#ifndef CURATED_QUADZILLA_OBJECTIVES_H
#define CURATED_QUADZILLA_OBJECTIVES_H

#include "curated/quadzilla_event.h"

struct QuadzillaObjectiveEvent;
struct TriggerObject;

/* QuadzillaObjective.kind */
#define OBJKIND_BASE            (-1)
#define OBJKIND_CHERRY_PICK     0
#define OBJKIND_STUNT           1
#define OBJKIND_COMBO_MAMBO     2

/* QuadzillaObjective.result */
#define OBJRES_WINNER           0       /* one racer won */
#define OBJRES_TIE              1
#define OBJRES_NONE             2

/* QuadzillaObjective (vtable 0x45f5f0 : GameObject, 0xa8 B) */
typedef struct QuadzillaObjective {
    GameObject  base;               /* +0x00 */
    s32         kind;               /* +0x30 OBJKIND_* */
    struct QuadzillaObjectiveEvent *event; /* +0x34 */
    QuadzillaPlayerStart *start;    /* +0x38 its own starts ("DefaultStartPosition", ...;
                                       NULL: the scene's) */
    s32         won[4];             /* +0x3c a racer reached it */
    s32         winner[4];          /* +0x4c a racer won it */
    s32         done;               /* +0x5c decided */
    char        description[0x40];  /* +0x60 "Description" ("No Description") */
    s32         completed;          /* +0xa0 the one player completed it (a profile's) */
    s32         result;             /* +0xa4 OBJRES_* */
} QuadzillaObjective;

/* QuadzillaObjective's own vtable slots (byte offsets) */
#define OBJ_SLOT_ON_STUNTS_END  0x74    /* 27 (float mult, rec, landed) */
#define OBJ_SLOT_ON_SCORE       0x78    /* 28 (rec): the racer's points changed */
#define OBJ_SLOT_ON_TARGET      0x7c    /* 29 (s32 racer, s32 tricking, TriggerObject *) */
#define OBJ_SLOT_ACTIVATE       0x80    /* 30 */
#define OBJ_SLOT_DEACTIVATE     0x84    /* 31 */
#define OBJ_SLOT_RESET          0x88    /* 32 */
#define OBJ_SLOT_READ           0x8c    /* 33 (ParameterBlock *, QuadzillaScene *) */
#define OBJ_SLOT_34             0x90    /* 34 */
#define OBJ_SLOT_ON_FINISH      0x94    /* 35 (RaceStatus *, rec): a racer finished */
#define OBJ_SLOT_DECIDE         0x98    /* 36 the time's up: the winners */
#define OBJ_SLOT_RANK           0x9c    /* 37 the racers' order */

/* CherryPickObjective (vtable 0x45f550, 0xe4 B; 0xe8 made): hit
   "NumberOfTargets" of the toy file's targets */
typedef struct CherryPickObjective {
    QuadzillaObjective base;        /* +0x00 */
    s32         targets;            /* +0xa8 "NumberOfTargets" */
    s32         hits[4];            /* +0xac a racer's */
    s32         best;               /* +0xbc the most hits */
    s32         left;               /* +0xc0 the targets not hit */
    s32         bonusPoints;        /* +0xc4 "BonusPointsPerTarget" (1000) */
    s32         bonusTime;          /* +0xc8 "BonusTimePerTargetInSec" (2) */
    s32         firstModel;         /* +0xcc its targets' first in the scene's dynamic models */
    s32         firstTrigger;       /* +0xd0 and triggers */
    s32         field_d4;           /* +0xd4 */
    ToyList    *models;             /* +0xd8 the scene's dynamic models */
    ToyList    *triggers;           /* +0xdc the scene's triggers */
    s32         rcp;                /* +0xe0 the toy file is an "RCP" one */
} CherryPickObjective;

/* StuntObjective (vtable 0x45f4b0, 0xb8 B): reach the track's point
   levels ("pointObjective<n>") */
typedef struct StuntObjective {
    QuadzillaObjective base;        /* +0x00 */
    float      *levels;             /* +0xa8 [levelCount] */
    s32         levelCount;         /* +0xac */
    s32         reached;            /* +0xb0 the levels passed */
    s32         savedReached;       /* +0xb4 at the activation (a restart's) */
} StuntObjective;

/* a racer's combos (0x6c B) */
typedef struct ComboRecord {
    s32         count;              /* +0x00 the combos landed */
    s32        *tricks[25];         /* +0x04 [k][n]: combo n's k-th trick */
    s32        *lengths;            /* +0x68 [n] combo n's tricks */
} ComboRecord;

/* ComboMamboObjective (vtable 0x45f410, 0x260 B): land "CombosToWin"
   different combos */
typedef struct ComboMamboObjective {
    QuadzillaObjective base;        /* +0x000 */
    ComboRecord racers[4];          /* +0x0a8 */
    s32         combosToWin;        /* +0x258 "CombosToWin" (10) */
    s32         best;               /* +0x25c the most combos */
} ComboMamboObjective;

int   CherryPick_CompareHits(const void *a, const void *b);                     /* 0x002fa0d0 */
int   Objectives_ComparePoints(const void *a, const void *b);                   /* 0x002fa120 */
int   ComboMambo_CompareCount(const void *a, const void *b);                    /* 0x002fa190 */
int   Objectives_CompareIndex(const void *a, const void *b);                    /* 0x002fa200 */
QuadzillaObjective *QuadzillaObjective_ctor(QuadzillaObjective *self, int active); /* 0x002fa220 */
QuadzillaObjective *QuadzillaObjective_dtor(QuadzillaObjective *self, short flag); /* 0x002fa2e0 */
int   QuadzillaObjective_Load(QuadzillaObjective *self, ParameterBlock *pb, QuadzillaScene *scene,
                              struct QuadzillaObjectiveEvent *event);           /* 0x002fa360 */
void  QuadzillaObjective_ReadStart(QuadzillaObjective *self, ParameterBlock *pb); /* 0x002fa3c0 */
void  QuadzillaObjective_Read(QuadzillaObjective *self, ParameterBlock *pb,
                              QuadzillaScene *scene);                           /* 0x002fa5a0 */
int   QuadzillaObjective_OnFinish(QuadzillaObjective *self, struct RaceStatus *status,
                                  RaceRecord *rec);                             /* 0x002fa640 */
void  QuadzillaObjective_OnStuntsEnd(QuadzillaObjective *self, RaceRecord *rec, s32 landed,
                                     float multiplier);                               /* 0x002fa650 */
void  QuadzillaObjective_OnScore(QuadzillaObjective *self, RaceRecord *rec);    /* 0x002fa660 */
void  QuadzillaObjective_OnTarget(QuadzillaObjective *self, s32 racer, s32 tricking,
                                  struct TriggerObject *target);                /* 0x002fa670 */
void  QuadzillaObjective_Activate(QuadzillaObjective *self);                    /* 0x002fa680 */
void  QuadzillaObjective_Deactivate(QuadzillaObjective *self);                  /* 0x002fa6b0 */
void  QuadzillaObjective_Reset(QuadzillaObjective *self);                       /* 0x002fa6c0 */
void  QuadzillaObjective_Slot34(QuadzillaObjective *self);                      /* 0x002fa6e0 */
void  QuadzillaObjective_Rank(QuadzillaObjective *self);                        /* 0x002fa6f0 */
CherryPickObjective *CherryPickObjective_ctor(CherryPickObjective *self, int active); /* 0x002fa760 */
CherryPickObjective *CherryPickObjective_dtor(CherryPickObjective *self, short flag); /* 0x002fa7e0 */
int   CherryPickObjective_Load(CherryPickObjective *self, ParameterBlock *pb,
                               QuadzillaScene *scene,
                               struct QuadzillaObjectiveEvent *event);          /* 0x002fa840 */
void  CherryPickObjective_Activate(CherryPickObjective *self);                  /* 0x002fa9c0 */
void  CherryPickObjective_Deactivate(CherryPickObjective *self);                /* 0x002faa10 */
void  CherryPickObjective_OnTarget(CherryPickObjective *self, s32 racer, s32 tricking,
                                   struct TriggerObject *target);               /* 0x002fab40 */
void  CherryPickObjective_Reset(CherryPickObjective *self);                     /* 0x002fae60 */
int   CherryPickObjective_OnFinish(CherryPickObjective *self, struct RaceStatus *status,
                                   RaceRecord *rec);                            /* 0x002fb0a0 */
void  CherryPickObjective_Decide(CherryPickObjective *self);                    /* 0x002fb230 */
void  CherryPickObjective_Rank(CherryPickObjective *self);                      /* 0x002fb380 */
StuntObjective *StuntObjective_ctor(StuntObjective *self, int active);          /* 0x002fb510 */
StuntObjective *StuntObjective_dtor(StuntObjective *self, short flag);          /* 0x002fb560 */
int   StuntObjective_Load(StuntObjective *self, ParameterBlock *pb, QuadzillaScene *scene,
                          struct QuadzillaObjectiveEvent *event);               /* 0x002fb5e0 */
void  StuntObjective_OnScore(StuntObjective *self, RaceRecord *rec);            /* 0x002fb720 */
void  StuntObjective_Activate(StuntObjective *self);                            /* 0x002fb950 */
void  StuntObjective_Decide(StuntObjective *self);                              /* 0x002fb960 */
void  StuntObjective_Rank(StuntObjective *self);                                /* 0x002fbbb0 */
void  StuntObjective_Reset(StuntObjective *self);                               /* 0x002fbc60 */
ComboMamboObjective *ComboMamboObjective_ctor(ComboMamboObjective *self, int active); /* 0x002fbc70 */
ComboMamboObjective *ComboMamboObjective_dtor(ComboMamboObjective *self, short flag); /* 0x002fbd40 */
int   ComboMamboObjective_Load(ComboMamboObjective *self, ParameterBlock *pb,
                               QuadzillaScene *scene,
                               struct QuadzillaObjectiveEvent *event);          /* 0x002fbe30 */
int   ComboMamboObjective_IsNew(ComboMamboObjective *self, RaceRecord *rec);    /* 0x002fbf80 */
void  ComboMamboObjective_OnStuntsEnd(ComboMamboObjective *self, float multiplier,
                                      RaceRecord *rec, s32 landed);             /* 0x002fc050 */
void  ComboMamboObjective_Activate(ComboMamboObjective *self);                  /* 0x002fc270 */
void  ComboMamboObjective_Reset(ComboMamboObjective *self);                     /* 0x002fc280 */
void  ComboMamboObjective_Decide(ComboMamboObjective *self);                    /* 0x002fc2e0 */
void  ComboMamboObjective_Rank(ComboMamboObjective *self);                      /* 0x002fc450 */
void  CherryPick_TargetAction(CollisionObject *other, struct TriggerObject *trigger, void *data,
                              int entering);                                    /* 0x002fc610 */

#endif /* CURATED_QUADZILLA_OBJECTIVES_H */
