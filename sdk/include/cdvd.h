/* libcdvd: the types of its two files (cdvd.c, cdstream.c), and what they share */
#ifndef SDK_INCLUDE_CDVD_H
#define SDK_INCLUDE_CDVD_H

#include "kernel.h"

typedef unsigned int u32;
typedef unsigned char u8;

typedef struct { u8 tryCount, spindle, dataPattern, pad; } CdRMode;
typedef struct { u32 lsn, size; char name[16]; u8 date[8]; u32 flag; } CdFile;
typedef struct { int size1, size2; void *dest1, *dest2; u8 data1[64], data2[64]; } ReadEnds;   /* the unaligned ends of a read */

/* the arguments of the N commands: one buffer */
typedef struct { int lbn, sectors; void *buf; CdRMode mode; ReadEnds *ends; int *pos; } ReadArg;
typedef struct { int lbn, sectors; void *buf; int cmd; CdRMode mode; } StreamArg;
typedef union { ReadArg read; StreamArg stream; int words[1024]; } NcmdArg;

int _sceCd_ncmd_prechk(int cmd);
void sceCdDelayThread(unsigned short ticks);
int sceCdInit(int mode);
int sceCdInitEeCB(int priority, void *stack, int stackSize);
void *sceCdCallback(void (*func)(int));
void *sceCdPOffCallback(void (*func)(void *), void *arg);
int sceCdSearchFile(CdFile *file, const char *name);
int sceCdLayerSearchFile(CdFile *file, const char *name, int layer);
int sceCdNcmdDiskReady(void);
int sceCdDiskReady(int mode);
int sceCdSync(int mode);
int sceCdSyncS(int mode);
int sceCdMmode(int media);
int sceCdGetReadPos(void);
int sceCdRead(int lbn, int sectors, void *buf, CdRMode *mode);
int sceCdGetDiskType(void);
int sceCdGetError(void);
int sceCdStatus(void);
int sceCdBreak(void);
int sceCdPowerOff(int *stat);
int sceCdReadClock(struct Clock *clock);

int sceCdStream(int lbn, int sectors, void *buf, int cmd, CdRMode *mode);
int sceCdStInit(int bufMax, int bankMax, void *iopBuf);
int sceCdStStart(int lbn, CdRMode *mode);
int sceCdStSeekF(int lbn);
int sceCdStSeek(int lbn);
int sceCdStStop(void);
int sceCdStRead(int sectors, char *buf, int block, u32 *err);
int sceCdStPause(void);
int sceCdStResume(void);
int sceCdStStat(void);

#endif
