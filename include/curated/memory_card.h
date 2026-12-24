/* memory_card.h - PSXMemoryCard (TU PSXMemoryCard.cpp, 0x1a3850-0x1a4eaf)
 * and the save descriptor it writes from, for the curated TUs.
 *
 * A save is a directory on the memory card holding the game's data files
 * and the system's icon.sys with up to three icon files (copied there
 * from the disc). Every operation goes through libmc (sceMc*, each
 * followed by a blocking sceMcSync).
 */
#ifndef CURATED_MEMORY_CARD_H
#define CURATED_MEMORY_CARD_H

#include "curated/game_object.h"        /* types, NULL */

/* libmc's date (sceMcStDateTime, 8 B) */
typedef struct sceMcStDateTime {
    u8          resv2;              /* +0x0 */
    u8          sec;                /* +0x1 */
    u8          min;                /* +0x2 */
    u8          hour;               /* +0x3 */
    u8          day;                /* +0x4 */
    u8          month;              /* +0x5 */
    u16         year;               /* +0x6 */
} sceMcStDateTime;

/* libmc's directory entry (sceMcTblGetDir, 0x40 B) */
typedef struct sceMcTblGetDir {
    sceMcStDateTime create;         /* +0x00 */
    sceMcStDateTime modify;         /* +0x08 */
    u32         fileSizeByte;       /* +0x10 */
    u16         attrFile;           /* +0x14 */
    u16         reserve1;           /* +0x16 */
    u32         reserve2;           /* +0x18 */
    u32         pdaAplNo;           /* +0x1c */
    u8          entryName[32];      /* +0x20 */
} sceMcTblGetDir __attribute__((aligned(64)));   /* libmc.h declares it 64-aligned */

/* a save's icon.sys (sceMcIconSys, 0x3c4 B) */
typedef struct sceMcIconSys {
    char        head[4];            /* +0x000 "PS2D" */
    u16         reserv1;            /* +0x004 */
    u16         offsLF;             /* +0x006 the title's second line, in bytes */
    u32         reserv2;            /* +0x008 */
    u32         transRate;          /* +0x00c the background's opacity */
    s32         bgColor[4][4];      /* +0x010 the corners */
    float       lightDir[3][4];     /* +0x050 */
    float       lightColor[3][4];   /* +0x080 */
    float       ambient[4];         /* +0x0b0 */
    char        titleName[68];      /* +0x0c0 SJIS */
    char        fnameView[64];      /* +0x104 the icon files: list, */
    char        fnameCopy[64];      /* +0x144 copy, */
    char        fnameDel[64];       /* +0x184 delete */
    u8          reserve3[512];      /* +0x1c4 */
} sceMcIconSys;

/* what a save is (0x130 B): its directory, its icons (read from source)
   and the icon.sys title and background */
typedef struct MemoryCardSave {
    char        dir[0x20];          /* +0x000 30 characters */
    s32         iconCount;          /* +0x020 icon files to copy (1 .. 3) */
    char        source[0x1f];       /* +0x024 the path they are read from */
    char        icons[3][0x1f];     /* +0x043 list, copy and delete icon names */
    char        title[0x40];        /* +0x0a0 SJIS */
    s32         titleBreak;         /* +0x0e0 the second line's offset in bytes */
    u8          pade4[0xc];
    u8          bgColor[4][0x10];   /* +0x0f0 the background corners */
} MemoryCardSave;

/* PSXMemoryCard (MemoryCard, no vtable, 0x3d0 B) */
typedef struct PSXMemoryCard {
    s32         port;               /* +0x000 MC_NO_PORT: none chosen */
    s32         slot;               /* +0x004 */
    sceMcIconSys iconSys;           /* +0x008 the last written */
    s32         seen;               /* +0x3cc a formatted card was seen */
} PSXMemoryCard;

#define MC_NO_PORT              99

/* PSXMemoryCard_Status */
#define MC_STATUS_NONE          0       /* no card, or not a PS2 one */
#define MC_STATUS_OK            1
#define MC_STATUS_UNFORMATTED   (-1)
#define MC_STATUS_UNFORMATTED_ERROR (-2)

MemoryCardSave *MemoryCardSave_ctor(MemoryCardSave *self);                      /* 0x001a39c0 */
void  MemoryCardSave_SetDir(MemoryCardSave *self, const char *dir);             /* 0x001a3a20 */
void  MemoryCardSave_SetSource(MemoryCardSave *self, const char *source);       /* 0x001a3a50 */
void  MemoryCardSave_SetIcons(MemoryCardSave *self, s32 count, const char *list,
                              const char *copy, const char *del);               /* 0x001a3a80 */
void  MemoryCardSave_SetColors(MemoryCardSave *self, const void *c0, const void *c1,
                               const void *c2, const void *c3);                 /* 0x001a3b60 */
void  MemoryCardSave_SetTitle(MemoryCardSave *self, const char *ascii, s32 lineBreak); /* 0x001a3bf0 */

PSXMemoryCard *PSXMemoryCard_ctor(PSXMemoryCard *self);                         /* 0x001a3cc0 */
PSXMemoryCard *PSXMemoryCard_dtor(PSXMemoryCard *self, short flag);             /* 0x001a3d00 */
s32   PSXMemoryCard_Status(PSXMemoryCard *self, s32 port, s32 slot);            /* 0x001a3d70 */
s32   PSXMemoryCard_GetStatus(PSXMemoryCard *self);                            /* 0x001a3d60 */
s32   PSXMemoryCard_GetSpace(PSXMemoryCard *self, s32 *free, s32 *total, s32 *free2); /* 0x001a3ea0 */
s32   PSXMemoryCard_Select(PSXMemoryCard *self, s32 port, s32 slot, s32 *status); /* 0x001a3f60 */
s32   PSXMemoryCard_Format(PSXMemoryCard *self);                               /* 0x001a3fe0 */
s32   PSXMemoryCard_ListSave(PSXMemoryCard *self, MemoryCardSave *save);        /* 0x001a4060 */
s32   PSXMemoryCard_GetDir(PSXMemoryCard *self, MemoryCardSave *save, s32 maxent,
                           sceMcTblGetDir *table, s32 *count);                  /* 0x001a4090 */
s32   PSXMemoryCard_Exists(PSXMemoryCard *self, const char *dir, const char *name); /* 0x001a49e0 */
s32   PSXMemoryCard_Touch(PSXMemoryCard *self, const char *dir, const char *name); /* 0x001a4cb0 */
s32   PSXMemoryCard_Delete(PSXMemoryCard *self, const char *dir, const char *name); /* 0x001a4e20 */
s32   PSXMemoryCard_IsReady(PSXMemoryCard *self);                               /* 0x001a4c50 */
s32   PSXMemoryCard_Save(PSXMemoryCard *self, MemoryCardSave *save);            /* 0x001a4250 */
s32   PSXMemoryCard_WriteFile(PSXMemoryCard *self, const char *dir, const char *name,
                              const void *buf, s32 size, s32 appendSize);       /* 0x001a4870 */
s32   PSXMemoryCard_ReadFile(PSXMemoryCard *self, const char *dir, const char *name,
                             void *buf, s32 size, s32 checkSize);               /* 0x001a4aa0 */

#endif /* CURATED_MEMORY_CARD_H */
