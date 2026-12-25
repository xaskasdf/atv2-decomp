/* The RPC client of the IOP modules eznetcnf and eznetctl: what the two files share. */
#ifndef SDK_LIBEZNET_EZNET_H
#define SDK_LIBEZNET_EZNET_H
#include "../include/kernel.h"

typedef struct {                /* argument and answer of the calls */
    int value;
    char file[256];
    char name[32];
} EznetPacket;

int printf(const char *, ...);
char *strcpy(char *, const char *);
int sceSifSearchModuleByName(const char *);
int sceSifStopModule(int, int, const char *, int *);
int sceSifUnloadModule(int);
#endif
