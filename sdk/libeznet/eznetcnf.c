// cc: 2.96 -O2 -G0
/* libezcnf.c (the file name is in the executable): reads the network configurations of a memory card through the IOP module eznetcnf */
#include "eznet.h"

typedef struct {
    char name[104];
} Combination;

typedef struct {
    int listLength;
    unsigned int defaultNumber;
    int f8[10];
    Combination combination[10];
} CombinationList;

#define EZNETCNF_ID 0x75499128
enum { CNF_GET_COUNT, CNF_GET_LIST, CNF_GET_DATA, CNF_SET_DEFAULT };

#define CHECK_SERVER(size) \
    if (g_netcnfReady == 0) { \
        printf("**** eznetcnf RPC server not currently running\n"); \
        return -1; \
    } \
    if ((size) > sizeof(g_netcnfBuffer)) { \
        printf("**** eznetcnf RPC data size 0x%x exceeds buffer size 0x%x\n", size, sizeof(g_netcnfBuffer)); \
        return -1; \
    }

extern int g_netcnfReady; /* 0x0041d508 */
__attribute__((aligned(64))) struct ClientData g_netcnfClient; /* 0x00511700 */
__attribute__((aligned(64))) char g_netcnfBuffer[320]; /* 0x00511740 */

/* 0x003b1fc8 (200 B) */
int ezNetCnfInit(void)
{
    int id;
    int i;

    id = sceSifSearchModuleByName("eznetcnf");
    if (id < 0) printf("\"%s\" module not found (%d)\n", "eznetcnf", id);
    while (1) {
        i = 0x10000;
        if (sceSifBindRpc(&g_netcnfClient, EZNETCNF_ID, 0) < 0) printf("could not bind to eznetcnf service\n");
        if (g_netcnfClient.serve != 0) break;
        while (i--) ;
    }
    g_netcnfReady = 1;
    return 1;
}

/* 0x003b2090 (136 B) */
int ezNetCnfEnd(void)
{
    int id;
    int result;

    if (g_netcnfReady == 1) {
        id = sceSifSearchModuleByName("eznetcnf");
        if (id >= 0) {
            if (sceSifStopModule(id, 0, 0, &result) >= 0) {
                if (sceSifUnloadModule(id) >= 0) g_netcnfReady = 0;
            }
        }
    }
    return g_netcnfReady;
}

/* 0x003b2118 (192 B) */
int ezNetCnfGetCount(char *file, int value)
{
    EznetPacket *packet = (EznetPacket *)g_netcnfBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    strcpy(packet->file, file);
    packet->value = value;
    sceSifCallRpc(&g_netcnfClient, CNF_GET_COUNT, 0, packet, sizeof(EznetPacket), packet, sizeof(EznetPacket), 0, 0);
    printf("%s> ", "libezcnf.c");
    printf("ezNetCnfGetCount returned %d\n", packet->value);
    return packet->value;
}

/* 0x003b21d8 (192 B) */
int ezNetCnfGetCombinationList(char *file, CombinationList *list)
{
    EznetPacket *packet = (EznetPacket *)g_netcnfBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    strcpy(packet->file, file);
    packet->value = (int)list;
    sceSifCallRpc(&g_netcnfClient, CNF_GET_LIST, 0, packet, sizeof(EznetPacket), packet, sizeof(EznetPacket), 0, 0);
    printf("%s> ", "libezcnf.c");
    printf("ezNetCnfGetCombinationList returned %d\n", packet->value);
    return packet->value;
}

/* 0x003b2298 (128 B) number is from 1 */
Combination *ezNetCnfGetCombination(CombinationList *list, int number)
{
    if (list == 0 || list->listLength == 0) {
        printf("ezNetCnfGetCombination: pList is empty\n");
        return 0;
    }
    if (number <= 0 || number > list->listLength) {
        printf("ezNetCnfGetCombination: invalid Combination number (%d)\n", number);
        return 0;
    }
    return &list->combination[number - 1];
}

/* 0x003b2318 (128 B) */
Combination *ezNetCnfGetDefault(CombinationList *list)
{
    if (list == 0 || list->listLength == 0) {
        printf("ezNetCnfGetDefault: pList is empty\n");
        return 0;
    }
    if (list->defaultNumber > list->listLength) {
        printf("ezNetCnfGetDefault: defaultNumber exceeds listLength (%d)\n", list->defaultNumber);
        return 0;
    }
    return &list->combination[list->defaultNumber - 1];
}

/* 0x003b2398 (200 B) */
int ezNetCnfSetDefault(char *file, char *name)
{
    EznetPacket *packet = (EznetPacket *)g_netcnfBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    strcpy(packet->file, file);
    strcpy(packet->name, name);
    sceSifCallRpc(&g_netcnfClient, CNF_SET_DEFAULT, 0, packet, sizeof(EznetPacket), packet, sizeof(EznetPacket), 0, 0);
    printf("%s> ", "libezcnf.c");
    printf("ezNetCnfSetDefault returned %d\n", packet->value);
    return packet->value;
}

/* 0x003b2460 (216 B) */
int ezNetCnfGetNetcnfifData(char *file, char *name, void *data)
{
    EznetPacket *packet = (EznetPacket *)g_netcnfBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    strcpy(packet->file, file);
    strcpy(packet->name, name);
    packet->value = (int)data;
    sceSifCallRpc(&g_netcnfClient, CNF_GET_DATA, 0, packet, sizeof(EznetPacket), packet, sizeof(EznetPacket), 0, 0);
    printf("%s> ", "libezcnf.c");
    printf("ezNetCnfGetNetcnfifData returned %d\n", packet->value);
    return packet->value;
}
