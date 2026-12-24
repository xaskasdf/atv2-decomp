/* IopRpcClient.cpp - curated reconstruction of the TU at 0x1a8c20-0x1a8e4f
 * (no asserts; the name is ours): an EE client of an IOP module's SIF RPC
 * server (id 0x80000211), used by the platform start-up code (0x155994).
 * TerrainShadow.cpp ends before it; CameraBehavior follows at 0x1a8e50.
 *
 * Each call sends a 32-byte block (its first word the argument) and
 * gets 32 bytes back, without waiting; Sync waits or polls.
 *
 * Checked against the disassembly.
 */
#include "curated/game_object.h"                /* types, NULL */

/* libsif's client (sceSifClientData, 0x28 B) */
typedef struct sceSifClientData {
    void       *pktAddr;            /* +0x00 the RPC header */
    u32         rpcId;              /* +0x04 */
    s32         semaId;             /* +0x08 */
    u32         mode;               /* +0x0c */
    u32         command;            /* +0x10 */
    void       *buff;               /* +0x14 */
    void       *cbuff;              /* +0x18 */
    void       *endFunction;        /* +0x1c */
    void       *endParam;           /* +0x20 */
    void       *serve;              /* +0x24 set once bound */
} sceSifClientData;

extern void sceSifInitRpc(int mode);                                            /* 0x0035c9e8 */
extern int  sceSifBindRpc(sceSifClientData *cd, u32 id, int mode);              /* 0x0035d058 */
extern int  sceSifCallRpc(sceSifClientData *cd, u32 fno, u32 mode, void *send, int ssize,
                          void *recv, int rsize, void *endFunc, void *endParam); /* 0x0035d228 */
extern int  sceSifCheckStatRpc(sceSifClientData *cd);                          /* 0x0035d418 */
extern int  printf(const char *fmt, ...);                                       /* 0x0036dd28 */

#define IOP_RPC_ID              0x80000211
#define SIF_RPC_M_NOWAIT        0x01

static sceSifClientData s_client;               /* 0x004986e0 */
static u32 s_send[8];                           /* 0x00498740 */

/* 0x001a8c20 (152 B) binds to the server, retrying until it is there; a
   failed bind hangs */
s32 IopRpc_Init(void)
{
    s32 n;

    sceSifInitRpc(0);
    for (;;) {
        if (sceSifBindRpc(&s_client, IOP_RPC_ID, 0) < 0) {
            printf("bind errr\n");
            for (;;)
                ;
        }
        if (s_client.serve != NULL)
            break;
        n = 0x10000;
        while (n-- != 0)
            ;
    }
    return 0;
}

/* 0x001a8cc0 (88 B) call 1: 32 bytes back into recv */
s32 IopRpc_Call1(void *recv)
{
    s32 r = sceSifCallRpc(&s_client, 1, SIF_RPC_M_NOWAIT, s_send, 0x20, recv, 0x20, NULL, NULL);

    if (!(r))
        return 0;
    return r;
}

/* 0x001a8d20 (96 B) call 2 with value */
s32 IopRpc_Call2(u32 value, void *recv)
{
    s32 r;

    s_send[0] = value;
    r = sceSifCallRpc(&s_client, 2, SIF_RPC_M_NOWAIT, s_send, 0x20, recv, 0x20, NULL, NULL);
    if (!(r))
        return 0;
    return r;
}

/* 0x001a8d80 (96 B) call 3 with value */
s32 IopRpc_Call3(u32 value, void *recv)
{
    s32 r;

    s_send[0] = value;
    r = sceSifCallRpc(&s_client, 3, SIF_RPC_M_NOWAIT, s_send, 0x20, recv, 0x20, NULL, NULL);
    if (!(r))
        return 0;
    return r;
}

/* 0x001a8de0 (112 B) mode 0: waits for the call; 1: whether it is still
   running; else -1 */
s32 IopRpc_Sync(s32 mode)
{
    switch (mode) {
    default:
        return -1;
    case 0:
        while (sceSifCheckStatRpc(&s_client) != 0) {
            continue;
        }
        return 0;
    case 1:
        return sceSifCheckStatRpc(&s_client);
    }
}
