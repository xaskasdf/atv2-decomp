// cc: 2.96 -O2 -G0
/* libezctl.c (the file name is in the executable): starts and stops the network through the IOP module eznetctl */
#include "eznet.h"

typedef struct {
    int state;
    char text[268];
} NetCtlStatus;

typedef struct {
    char data[4928];
} NetCtlProperties;

#define EZNETCTL_ID 0x75488909
enum { CTL_GET_PROPERTIES_ADDRESS, CTL_SET_PROPERTIES, CTL_SET_COMBINATION, CTL_GET_STATUS, CTL_COMMAND4, CTL_COMMAND5, CTL_COMMAND6 };

unsigned int SendToIop(void *data, void *address, unsigned int size, int async);

#define CHECK_SERVER(size) \
    if (g_netctlReady == 0) { \
        printf("**** eznetctl RPC server not currently running\n"); \
        return -1; \
    } \
    if ((size) > sizeof(g_netctlBuffer)) { \
        printf("**** eznetctl RPC data size 0x%x exceeds buffer size 0x%x\n", size, sizeof(g_netctlBuffer)); \
        return -1; \
    }

extern int g_netctlReady; /* 0x0041d510 */
__attribute__((aligned(64))) struct ClientData g_netctlClient; /* 0x00511880 */
__attribute__((aligned(64))) char g_netctlBuffer[320]; /* 0x005118c0 */

/* 0x003b2538 (200 B) */
int ezNetCtlInit(void)
{
    int id;
    int i;

    id = sceSifSearchModuleByName("eznetctl");
    if (id < 0) printf("\"%s\" module not found (%d)\n", "eznetctl", id);
    while (1) {
        i = 0x10000;
        if (sceSifBindRpc(&g_netctlClient, EZNETCTL_ID, 0) < 0) printf("could not bind to eznetctl service\n");
        if (g_netctlClient.serve != 0) break;
        while (i--) ;
    }
    g_netctlReady = 1;
    return 1;
}

/* 0x003b2600 (136 B) */
int ezNetCtlEnd(void)
{
    int id;
    int result;

    if (g_netctlReady == 1) {
        id = sceSifSearchModuleByName("eznetctl");
        if (id >= 0) {
            if (sceSifStopModule(id, 0, 0, &result) >= 0) {
                if (sceSifUnloadModule(id) >= 0) g_netctlReady = 0;
            }
        }
    }
    return g_netctlReady;
}

/* 0x003b2688 (288 B) copies the properties where the module wants them, then tells it */
int ezNetCtlSetProperties(NetCtlProperties *properties)
{
    EznetPacket *packet = (EznetPacket *)g_netctlBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    sceSifCallRpc(&g_netctlClient, CTL_GET_PROPERTIES_ADDRESS, 0, packet, 4, packet, 4, 0, 0);
    if (packet->value == 0) {
        printf("%s> ", "libezctl.c");
        printf("eCtlGetPropertiesAddress returned 0\n");
        packet->value = -2;
    } else {
        SendToIop(properties, (void *)packet->value, sizeof(NetCtlProperties), 0);
        sceSifCallRpc(&g_netctlClient, CTL_SET_PROPERTIES, 0, packet, 4, packet, 4, 0, 0);
        printf("%s> ", "libezctl.c");
        printf("ezNetCtlSetProperties returned %d\n", packet->value);
    }
    return packet->value;
}

/* 0x003b27a8 (200 B) */
int ezNetCtlSetCombination(char *file, char *name)
{
    EznetPacket *packet = (EznetPacket *)g_netctlBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    strcpy(packet->file, file);
    strcpy(packet->name, name);
    sceSifCallRpc(&g_netctlClient, CTL_SET_COMBINATION, 0, packet, sizeof(EznetPacket), packet, sizeof(EznetPacket), 0, 0);
    printf("%s> ", "libezctl.c");
    printf("ezNetCtlSetCombination returned %d\n", packet->value);
    return packet->value;
}

/* 0x003b2870 (160 B) */
int ezNetCtlGetStatus(NetCtlStatus *status)
{
    CHECK_SERVER(sizeof(EznetPacket));
    sceSifCallRpc(&g_netctlClient, CTL_GET_STATUS, 0, status, sizeof(NetCtlStatus), status, sizeof(NetCtlStatus), 0, 0);
    if (status->state != 0) {
        printf("%s> ", "libezctl.c");
        printf("ezNetCtlGetStatus returned %d\n", status->state);
    }
    return status->state;
}

/* 0x003b2910 (120 B) the name of this command and of the next two is not in the executable */
int ezNetCtlCommand4(int value)
{
    EznetPacket *packet = (EznetPacket *)g_netctlBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    packet->value = value;
    sceSifCallRpc(&g_netctlClient, CTL_COMMAND4, 0, packet, 4, packet, 4, 0, 0);
    return 0;
}

/* 0x003b2988 (120 B) */
int ezNetCtlCommand5(int value)
{
    EznetPacket *packet = (EznetPacket *)g_netctlBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    packet->value = value;
    sceSifCallRpc(&g_netctlClient, CTL_COMMAND5, 0, packet, 4, packet, 4, 0, 0);
    return 0;
}

/* 0x003b2a00 (120 B) */
int ezNetCtlCommand6(int value)
{
    EznetPacket *packet = (EznetPacket *)g_netctlBuffer;

    CHECK_SERVER(sizeof(EznetPacket));
    packet->value = value;
    sceSifCallRpc(&g_netctlClient, CTL_COMMAND6, 0, packet, 4, packet, 4, 0, 0);
    return 0;
}

/* 0x003b2a78 (176 B) */
unsigned int SendToIop(void *data, void *address, unsigned int size, int async)
{
    struct SifDma dma;
    unsigned int id;

    dma.data = (unsigned int)data;
    dma.addr = (unsigned int)address;
    dma.size = (size + 15) & ~15;
    dma.mode = 0;
    if (size & 15) {
        printf("%s> ", "libezctl.c");
        printf("warning: SIF DMA transfer size %d padded to %d\n", size, dma.size);
    }
    while ((id = sceSifSetDma(&dma, 1)) == 0) ;
    if (async == 0) {
        while (sceSifDmaStat(id) >= 0) ;
    }
    return id;
}
