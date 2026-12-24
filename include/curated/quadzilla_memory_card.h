/* quadzilla_memory_card.h - the game's saves (TU QuadzillaMemoryCard.cpp,
 * 0x338f60-0x33b4ef), for the curated TUs: QuadzillaMemoryCard, the four
 * cards (PSXMemoryCard, curated/memory_card.h) and the game's files on
 * them - the profiles ("BASCUS-97211ATVFury2": "P<n>", the user enduros
 * "W<n>"), the hall of fame ("BASCUS-97211ATVORFH2") and the lap ghosts
 * ("BASCUS-97211ATVORFG2": "G<profile><n>"); ATV Offroad Fury's save
 * ("BASCUS-97104ATVFury") is looked for too.
 */
#ifndef CURATED_QUADZILLA_MEMORY_CARD_H
#define CURATED_QUADZILLA_MEMORY_CARD_H

#include "curated/memory_card.h"        /* PSXMemoryCard, MemoryCardSave */

struct GhostSlot;

/* QuadzillaMemoryCard (no vtable, 0xf44 B; the settings' +0x540) */
typedef struct QuadzillaMemoryCard {
    s32         saveSize;           /* +0x000 KB the last ComputeSize found missing */
    PSXMemoryCard cards[4];         /* +0x004 a pad slot's (multitap: port 0's four;
                                       else port 0, then port 1's) */
} QuadzillaMemoryCard;

/* the operations' results (the "status" they take is Slot's) */
#define QMC_OK                  0
#define QMC_NO_CARD             1       /* status 0 */
#define QMC_UNFORMATTED         2
#define QMC_CARD_ERROR          3       /* status MC_STATUS_UNFORMATTED_ERROR */
#define QMC_FULL                4
#define QMC_NOT_FOUND           5
#define QMC_DELETE_FAILED       6
#define QMC_READ_ERROR          7       /* the read failed (-1) */
#define QMC_NO_SAVE             8       /* the save's directory missing */
#define QMC_BAD_FILE            10      /* the read came short */
#define QMC_WRITE_FAILED        11
#define QMC_STATUS_2            12      /* status 2 */

#define QMC_PROFILE_SIZE        0x55f4  /* "P<n>": a 4-byte size and Profile_Write's */
#define QMC_ENDUROS_SIZE        0x4da0  /* "W<n>": 24 user enduros (8 x 3) of 0x33c */
#define QMC_HOF_SIZE            0x4e24  /* the hall of fame: a size and HallOfFame_Write's */
#define QMC_GHOST_SIZE          0x5001c /* "G<p><n>" */

QuadzillaMemoryCard *QuadzillaMemoryCard_ctor(QuadzillaMemoryCard *self);       /* 0x00338f60 */
s32   QuadzillaMemoryCard_SaveSize(QuadzillaMemoryCard *self);                  /* 0x00338fb0 */
void  QuadzillaMemoryCard_ComputeSize(QuadzillaMemoryCard *self, s32 port, s32 index); /* 0x00338fc0 */
int   QuadzillaMemoryCard_FindProfile(QuadzillaMemoryCard *self, s32 *port, s32 *index); /* 0x00339100 */
int   QuadzillaMemoryCard_Slot(QuadzillaMemoryCard *self, s32 port, s32 *status); /* 0x00339330 */
int   QuadzillaMemoryCard_AnyCard(QuadzillaMemoryCard *self, s32 size, s32 *room,
                                  s32 *other);                                  /* 0x003393d0 */
int   QuadzillaMemoryCard_IsFormatted(QuadzillaMemoryCard *self, s32 port, s32 *freeKB); /* 0x00339550 */
s32   QuadzillaMemoryCard_Format(QuadzillaMemoryCard *self, s32 port);          /* 0x003395e0 */
int   QuadzillaMemoryCard_HasOldSave(QuadzillaMemoryCard *self, s32 port);      /* 0x00339650 */
int   QuadzillaMemoryCard_MakeProfileDir(QuadzillaMemoryCard *self, s32 port, int create); /* 0x003396c0 */
int   QuadzillaMemoryCard_MakeHofDir(QuadzillaMemoryCard *self, s32 port, int create); /* 0x003397f0 */
s32   QuadzillaMemoryCard_HasProfile(QuadzillaMemoryCard *self, s32 port, s32 index); /* 0x00339920 */
int   QuadzillaMemoryCard_AnySave(QuadzillaMemoryCard *self);                   /* 0x003399a0 */
int   QuadzillaMemoryCard_MakeGhostDir(QuadzillaMemoryCard *self, s32 port, s32 index, s32 i,
                                       int create);                             /* 0x00339a80 */
int   QuadzillaMemoryCard_HasEnduros(QuadzillaMemoryCard *self, s32 port, s32 index); /* 0x00339bb0 */
s32   QuadzillaMemoryCard_Delete(QuadzillaMemoryCard *self, s32 status, s32 port,
                                 s32 index);                                    /* 0x00339c30 */
s32   QuadzillaMemoryCard_WriteProfile(QuadzillaMemoryCard *self, s32 status, s32 port,
                                       s32 index, const void *data);            /* 0x00339d90 */
s32   QuadzillaMemoryCard_SaveProfile(QuadzillaMemoryCard *self, s32 status, s32 port,
                                      s32 index);                               /* 0x00339f10 */
s32   QuadzillaMemoryCard_ReadProfile(QuadzillaMemoryCard *self, s32 status, s32 port,
                                      s32 index, void *out);                    /* 0x00339f90 */
s32   QuadzillaMemoryCard_LoadProfile(QuadzillaMemoryCard *self, s32 status, s32 port,
                                      s32 index);                               /* 0x0033a0b0 */
s32   QuadzillaMemoryCard_LoadPadProfile(QuadzillaMemoryCard *self, s32 status, s32 port,
                                         s32 index, s32 pad);                   /* 0x0033a160 */
s32   QuadzillaMemoryCard_ReadProfileName(QuadzillaMemoryCard *self, s32 status, s32 port,
                                          s32 index, void *out);                /* 0x0033a710 */
s32   QuadzillaMemoryCard_Copy(QuadzillaMemoryCard *self, s32 statusA, s32 statusB, s32 portA,
                               s32 indexA, s32 portB, s32 indexB);              /* 0x0033a810 */
s32   QuadzillaMemoryCard_WriteEnduros(QuadzillaMemoryCard *self, s32 status, s32 port,
                                       s32 index, const void *data);            /* 0x0033a920 */
s32   QuadzillaMemoryCard_SaveEnduros(QuadzillaMemoryCard *self, s32 status, s32 port,
                                      s32 index, s32 addCurrent, s32 fresh);    /* 0x0033aaa0 */
s32   QuadzillaMemoryCard_ReadEnduros(QuadzillaMemoryCard *self, s32 status, s32 port,
                                      s32 index, void *out);                    /* 0x0033acd0 */
s32   QuadzillaMemoryCard_LoadEnduros(QuadzillaMemoryCard *self, s32 status, s32 port,
                                      s32 index);                               /* 0x0033add0 */
s32   QuadzillaMemoryCard_SaveHallOfFame(QuadzillaMemoryCard *self, s32 status, s32 port,
                                         s32 index);                            /* 0x0033ae20 */
s32   QuadzillaMemoryCard_LoadHallOfFame(QuadzillaMemoryCard *self, s32 status, s32 port); /* 0x0033afa0 */
s32   QuadzillaMemoryCard_SaveGhost(QuadzillaMemoryCard *self, s32 status, s32 port,
                                    s32 index, s32 i, const void *data);        /* 0x0033b0b0 */
s32   QuadzillaMemoryCard_LoadGhost(QuadzillaMemoryCard *self, s32 status, s32 port,
                                    s32 index, s32 i, void *out);               /* 0x0033b2e0 */
s32   QuadzillaMemoryCard_ReadGhost(QuadzillaMemoryCard *self, s32 status, s32 port,
                                    s32 index, s32 i, struct GhostSlot *out);   /* 0x0033b3f0 */

#endif /* CURATED_QUADZILLA_MEMORY_CARD_H */
