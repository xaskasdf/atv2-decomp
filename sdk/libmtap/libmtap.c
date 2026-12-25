// cc: 2.9+2.96 -O2 -G0
/* libmtap: the multitap, by RPC to mtapman.irx (one server a call) */
#include "../include/kernel.h"

typedef unsigned int u32;

struct ClientData g_openClient;       /* 0x00503dc0 */
struct ClientData g_closeClient;      /* 0x00503de8 */
struct ClientData g_connectionClient; /* 0x00503e10 */
struct ClientData g_priorityClient;   /* 0x00503e38 */
struct ClientData g_versionClient;    /* 0x00503e60 */
int g_mtapRpc[32];                /* 0x00503ec0 */

extern void exit(int) __attribute__((noreturn));

int sceMtapGetModVersion(void);

/* 0x003785a0 (40 B) the messages for debugging, switched off */
void mtap_printf(const char *format, ...)
{
}

#define BIND(client, id) \
    for (;;) { \
        if (sceSifBindRpc(&client, id, 0) < 0) { mtap_printf("libmtap: bind failed\n"); exit(-1); } \
        if (client.serve) break; \
        { int i = 0x10000; while (i--) ; } \
    }

/* 0x003785c8 (640 B) */
int sceMtapInit(void)
{
    int version;
    sceSifInitRpc(0);
    BIND(g_openClient, 0x80000901);
    BIND(g_closeClient, 0x80000902);
    BIND(g_connectionClient, 0x80000903);
    BIND(g_priorityClient, 0x80000904);
    BIND(g_versionClient, 0x80000905);
    version = sceMtapGetModVersion();
    if (version >> 8 != 3) {
        scePrintf("libmtap: Module version mismatch ");
        scePrintf("[libmtap.a = %d.%d, mtapman.irx = %d.%d]\n", 3, 0, version >> 8, version & 0xff);
        return 0;
    }
    return 1;
}

/* 0x00378848 (112 B) */
int sceMtapPortOpen(int port)
{
    g_mtapRpc[0] = port;
    if (sceSifCallRpc(&g_openClient, 1, 0, g_mtapRpc, 128, g_mtapRpc, 128, 0, 0) < 0) { mtap_printf("sceMtapPortOpen: rpc error\n"); return 0; }
    return g_mtapRpc[1];
}

/* 0x003788b8 (112 B) */
int sceMtapPortClose(int port)
{
    g_mtapRpc[0] = port;
    if (sceSifCallRpc(&g_closeClient, 1, 0, g_mtapRpc, 128, g_mtapRpc, 128, 0, 0) < 0) { mtap_printf("sceMtapPortClose: rpc error\n"); return 0; }
    return g_mtapRpc[1];
}

/* 0x00378928 (112 B) */
int sceMtapGetConnection(int port)
{
    g_mtapRpc[0] = port;
    if (sceSifCallRpc(&g_connectionClient, 1, 0, g_mtapRpc, 128, g_mtapRpc, 128, 0, 0) < 0) { mtap_printf("sceMtapGetConnection: rpc error\n"); return 0; }
    return g_mtapRpc[1];
}

/* 0x00378998 (112 B) */
int sceMtapChangeThreadPriority(int high, int low)
{
    g_mtapRpc[0] = high;
    g_mtapRpc[1] = low;
    if (sceSifCallRpc(&g_priorityClient, 1, 0, g_mtapRpc, 128, g_mtapRpc, 128, 0, 0) < 0) { mtap_printf("sceMtapChangeThreadPriority: rpc error\n"); return 0; }
    return g_mtapRpc[2];
}

/* 0x00378a08 (104 B) */
int sceMtapGetModVersion(void)
{
    if (sceSifCallRpc(&g_versionClient, 1, 0, g_mtapRpc, 128, g_mtapRpc, 128, 0, 0) < 0) { mtap_printf("sceMtapGetModVersion: rpc error\n"); return 0; }
    return g_mtapRpc[0];
}
