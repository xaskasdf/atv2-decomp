/* psx_file_io.h - the file layer on the disc (TU PSXFileIO.cpp,
 * 0x33f3d0-0x33ff7f), for the curated TUs: a stdio look-alike over the
 * disc's table of files built into the program (g_discFiles). fopen
 * finds the name there; reads go through a 0x80-sector cache, or straight
 * into the caller's buffer by whole sectors; nothing is ever written
 * (fprintf, fwrite and fflush do nothing).
 */
#ifndef CURATED_PSX_FILE_IO_H
#define CURATED_PSX_FILE_IO_H

#include "curated/psx_render.h"         /* u8 .. s64 */

/* a file of the disc (0x28 B; the table is the program's) */
typedef struct DiscFile {
    const char *name;               /* +0x00 "\SYSTEM.CNF;1" ... */
    u8          pad4[4];
    u32         lsn;                /* +0x08 its first sector */
    u8          padc[4];
    u32         field_10;           /* +0x10 (the same) */
    u8          pad14[4];
    u32         sectors;            /* +0x18 */
    u8          pad1c[4];
    u32         size;               /* +0x20 in bytes */
    u8          pad24[4];
} DiscFile;

#define DISC_FILE_COUNT         0x2e6

extern DiscFile g_discFiles[DISC_FILE_COUNT];   /* 0x00408b80 */

/* an open file (0x34 B, Mem_New'd by fopen) */
typedef struct PSXFile {
    u32         cdLsn;              /* +0x00 a sceCdlFILE: the first sector */
    u32         cdSize;             /* +0x04 the sectors */
    char        cdName[16];         /* +0x08 the name without its path and version */
    u8          cdDate[8];          /* +0x18 (not set) */
    u8          pad20[4];
    u32         lsn;                /* +0x24 */
    u32         sectors;            /* +0x28 */
    s32         pos;                /* +0x2c the read position */
    u32         size;               /* +0x30 */
} PSXFile;

PSXFile *PSXFile_ctor(PSXFile *self, s32 index);                                /* 0x0033f3d0: -1
                                                                                   clears it */
void *fopen(const char *path, const char *mode);                                /* 0x0033f510 */
int   Cd_Read(u32 lsn, u32 sectors, void *buf, s32 wait, s32 blocking);         /* 0x0033f5c0 */
s32   File_ReadRaw(void *dst, u32 size, void *file);                            /* 0x0033f720 */
s32   File_ReadAsync(void *dst, s32 size, s32 room, PSXFile *file, s32 blocking,
                     s32 *error);                                             /* 0x0033fa60 */
int   Cd_Stop(void);                                                            /* 0x0033fba0 */
int   Cd_Poll(u32 *read, s32 *error, s32 wait);                                 /* 0x0033fbe0 */
int   File_AtEnd(void *file);                                                   /* 0x0033fc30 */
int   fflush(void *file);                                                       /* 0x0033fc60 */
int   fclose(void *file);                                                       /* 0x0033fc70 */
int   fprintf(void *file, const char *fmt, ...);                                /* 0x0033fca0 */
u32   fwrite(const void *buf, u32 size, u32 count, void *file);                 /* 0x0033fcd0 */
int   fseek(void *file, long offset, s32 whence);                                 /* 0x0033fce0 */
long  ftell(void *file);                                                        /* 0x0033fd30 */
void  SplitPath(const char *path, char *drive, char *dir, char *name, char *ext); /* 0x0033fd40 */

#endif /* CURATED_PSX_FILE_IO_H */
