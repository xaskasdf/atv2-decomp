/* NetRpc.cpp - curated reconstruction of the TU at 0x1cbe10-0x1cc83f (no
 * asserts; the name is ours): the EE side of the IOP network stack's
 * sockets, used by PSXNetwork.cpp. Each call has its own SIF RPC server
 * (ids 0x80000b84-0x80000bc1, the id also the function number) and its
 * own 64-byte aligned buffer, sent and answered in place: the first word
 * back is the result. QuatCompress ends before it; ScreenTextFontManager
 * follows at 0x1cc840.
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

extern int  sceSifBindRpc(sceSifClientData *cd, u32 id, int mode);              /* 0x0035d058 */
extern int  sceSifCallRpc(sceSifClientData *cd, u32 fno, u32 mode, void *send, int ssize,
                          void *recv, int rsize, void *endFunc, void *endParam); /* 0x0035d228 */
extern int  sceSifCheckStatRpc(sceSifClientData *cd);                          /* 0x0035d418 */
extern void SyncDCache(void *start, void *end);                                 /* 0x0035aa98 */
extern "C" void *memcpy(void *dst, const void *src, u32 n);                         /* FUN_0036c968 */

#define SIF_RPC_M_NOWAIT        0x01
#define SIF_ALIGNED             __attribute__((aligned(64)))

#define NET_RPC_INIT            0x80000b84
#define NET_RPC_EXIT            0x80000b85
#define NET_RPC_SOCKET          0x80000b88
#define NET_RPC_CLOSE           0x80000b89
#define NET_RPC_BIND            0x80000b8a
#define NET_RPC_CONNECT         0x80000b8b
#define NET_RPC_SEND            0x80000b8c
#define NET_RPC_RECV            0x80000b8e
#define NET_RPC_INFO            0x80000bc0
#define NET_RPC_STATUS          0x80000bc1

#define NET_ERR_SIZE            (-2007)         /* a length out of range */

static sceSifClientData s_initClient;           /* 0x004a1a40 */
static sceSifClientData s_exitClient;           /* 0x004a1a68 */
static sceSifClientData s_socketClient;         /* 0x004a1a90 */
static sceSifClientData s_closeClient;          /* 0x004a1ab8 */
static sceSifClientData s_bindClient;           /* 0x004a1ae0 */
static sceSifClientData s_connectClient;        /* 0x004a1b08 */
static sceSifClientData s_sendClient;           /* 0x004a1b30 */
static sceSifClientData s_recvClient;           /* 0x004a1b58 */
static sceSifClientData s_infoClient;           /* 0x004a1b80 */
static sceSifClientData s_statusClient;         /* 0x004a1ba8 (one more, never bound, follows) */
static s32 s_initialized;                       /* 0x004a1bf8 */

static u32 s_initBuf[4] SIF_ALIGNED;            /* 0x004a1c00 */
static u32 s_statusBuf[4] SIF_ALIGNED;          /* 0x004a1c40 the status flags */
static u32 s_socketBuf[4] SIF_ALIGNED;          /* 0x004a1c80 */
static u32 s_closeBuf[4] SIF_ALIGNED;           /* 0x004a1cc0 */
static u32 s_bindBuf[8] SIF_ALIGNED;            /* 0x004a1d00 socket, length, address */
static u32 s_connectBuf[8] SIF_ALIGNED;         /* 0x004a1d40 */
static u32 s_sendBuf[128] SIF_ALIGNED;          /* 0x004a1d80 socket, -, size, packet */
static u32 s_sendAsyncBuf[128] SIF_ALIGNED;     /* 0x004a1f80 */
static u32 s_recvBuf[128] SIF_ALIGNED;          /* 0x004a2180 socket, max; back: count, bytes */
static u32 s_infoBuf[4] SIF_ALIGNED;            /* 0x004a2380 */

/* bound to server id, retrying until it is there (inlined) */
static inline void NetRpc_Bind(sceSifClientData *cd, u32 id)
{
    s32 n;

    for (;;) {
        sceSifBindRpc(cd, id, 0);
        if (cd->serve != NULL)
            break;
        n = 0x10000;
        while (n-- != 0)
            ;
    }
}

int NetRpc_StatusFlags(void);

/* 0x001cbe10 (888 B) every server bound, then the stack started with two
   words (3, 0x102 from PSXNetwork): its answer, 0 when already started */
int NetRpc_Init(s32 arg0, s32 arg1)
{
    s32 r;

    if (s_initialized != 0)
        return 0;
    NetRpc_Bind(&s_initClient, NET_RPC_INIT);
    NetRpc_Bind(&s_exitClient, NET_RPC_EXIT);
    NetRpc_Bind(&s_socketClient, NET_RPC_SOCKET);
    NetRpc_Bind(&s_closeClient, NET_RPC_CLOSE);
    NetRpc_Bind(&s_bindClient, NET_RPC_BIND);
    NetRpc_Bind(&s_connectClient, NET_RPC_CONNECT);
    NetRpc_Bind(&s_sendClient, NET_RPC_SEND);
    NetRpc_Bind(&s_recvClient, NET_RPC_RECV);
    NetRpc_Bind(&s_infoClient, NET_RPC_INFO);
    NetRpc_Bind(&s_statusClient, NET_RPC_STATUS);
    s_initBuf[0] = arg0;
    s_initBuf[1] = arg1;
    r = sceSifCallRpc(&s_initClient, NET_RPC_INIT, 0, s_initBuf, 0x10, s_initBuf, 0x10, NULL, NULL);
    if (r < 0)
        return r;
    s_initialized = 1;
    return s_initBuf[0];
}

/* 0x001cc190 (136 B) the status asked for without waiting, once the last
   ask is answered (or after a million polls) */
int NetRpc_PollStatus(void)
{
    u8 none[4];
    s32 n = 1000000;

    none[0] = 0;
    while (n-- > 0 && sceSifCheckStatRpc(&s_statusClient) == 1)
        ;
    sceSifCallRpc(&s_statusClient, NET_RPC_STATUS, SIF_RPC_M_NOWAIT, none, 0, s_statusBuf, 0x10,
                  NULL, NULL);
    return 0;
}

/* 0x001cc220 (16 B) the status's flags (as last answered) */
int NetRpc_StatusFlags(void)
{
    return s_statusBuf[0] & 0x3f;
}

/* 0x001cc230 (80 B) the stack stopped */
void NetRpc_Exit(void)
{
    u8 none[4];

    none[0] = 0;

    sceSifCallRpc(&s_exitClient, NET_RPC_EXIT, 0, none, 0, none, 0, NULL, NULL);
    s_initialized = 0;
}

/* 0x001cc280 (120 B) a socket: its handle, < 0 for an error */
int NetRpc_Socket(s32 domain, s32 type, s32 protocol)
{
    s32 r;

    s_socketBuf[0] = domain;
    s_socketBuf[1] = type;
    s_socketBuf[2] = protocol;
    r = sceSifCallRpc(&s_socketClient, NET_RPC_SOCKET, 0, s_socketBuf, 0x10, s_socketBuf, 0x10, NULL,
                      NULL);
    if (r < 0)
        return r;
    return s_socketBuf[0];
}

/* 0x001cc300 (104 B) */
int NetRpc_Close(s32 s)
{
    s32 r;

    s_closeBuf[0] = s;
    r = sceSifCallRpc(&s_closeClient, NET_RPC_CLOSE, 0, s_closeBuf, 0x10, s_closeBuf, 0x10, NULL,
                      NULL);
    if (r < 0)
        return r;
    return s_closeBuf[0];
}

/* 0x001cc370 (140 B) s bound to an address of exactly 16 bytes */
int NetRpc_BindSocket(s32 s, const void *addr, s32 len)
{
    s32 r;

    if (len != 16)
        return NET_ERR_SIZE;
    s_bindBuf[0] = s;
    s_bindBuf[1] = len;
    memcpy(&s_bindBuf[2], addr, len);
    r = sceSifCallRpc(&s_bindClient, NET_RPC_BIND, 0, s_bindBuf, 0x20, s_bindBuf, 0x10, NULL, NULL);
    if (r < 0)
        return r;
    return s_bindBuf[0];
}

/* 0x001cc400 (140 B) s connected to an address of at most 16 bytes */
int NetRpc_Connect(s32 s, const void *addr, s32 len)
{
    s32 r;

    if (!(len <= 16))
        return NET_ERR_SIZE;
    s_connectBuf[0] = s;
    s_connectBuf[1] = len;
    memcpy(&s_connectBuf[2], addr, len);
    r = sceSifCallRpc(&s_connectClient, NET_RPC_CONNECT, 0, s_connectBuf, 0x20, s_connectBuf, 0x10,
                      NULL, NULL);
    if (r < 0)
        return r;
    return s_connectBuf[0];
}

/* 0x001cc490 (252 B) at most 250 bytes sent on s, waiting for the
   answer: a packet of the length, the status flags and the bytes (the
   last send's state polled and not used) */
int NetRpc_Send(s32 s, const void *data, s32 len, s32 flags)
{
    u8 packet[0x118];
    s32 head[2];
    s32 r;

    if (!(len <= 250))
        return NET_ERR_SIZE;
    sceSifCheckStatRpc(&s_sendClient);
    head[0] = len;
    head[1] = NetRpc_StatusFlags();
    memcpy(packet, head, 8);
    memcpy(packet + 8, data, len);
    s_sendBuf[0] = s;
    s_sendBuf[2] = len + 8;
    memcpy(&s_sendBuf[3], packet, len + 8);
    r = sceSifCallRpc(&s_sendClient, NET_RPC_SEND, 0, s_sendBuf, (len + 0x23) & 0xffff0,
                      s_sendBuf, 0x10, NULL, NULL);
    if (r < 0)
        return r;
    return s_sendBuf[0];
}

/* 0x001cc590 (292 B) as Send without waiting, once the last send is
   answered (or after a million polls) */
int NetRpc_SendAsync(s32 s, const void *data, s32 len, s32 flags)
{
    u8 packet[0x118];
    s32 head[2];
    s32 n = 1000000;
    s32 r;

    if (!(len <= 250))
        return NET_ERR_SIZE;
    while (n-- > 0 && sceSifCheckStatRpc(&s_sendClient) == 1)
        ;
    head[0] = len;
    head[1] = NetRpc_StatusFlags();
    memcpy(packet, head, 8);
    memcpy(packet + 8, data, len);
    s_sendAsyncBuf[0] = s;
    s_sendAsyncBuf[2] = len + 8;
    memcpy(&s_sendAsyncBuf[3], packet, len + 8);
    r = sceSifCallRpc(&s_sendClient, NET_RPC_SEND, SIF_RPC_M_NOWAIT, s_sendAsyncBuf,
                      (len + 0x23) & 0xffff0, s_sendAsyncBuf, 0x10, NULL, NULL);
    if (r < 0)
        return r;
    return s_sendAsyncBuf[0];
}

/* 0x001cc6c0 (252 B) at most 488 bytes received from s into buf (the
   cache synced over max words, as the original): the count, copied when
   it fits */
int NetRpc_Recv(s32 s, void *buf, s32 max, s32 flags)
{
    s32 r, n;

    if (max > 488)
        return NET_ERR_SIZE;
    sceSifCheckStatRpc(&s_recvClient);
    s_recvBuf[0] = s;
    s_recvBuf[1] = max;
    SyncDCache(s_recvBuf, s_recvBuf + max + 3);
    r = sceSifCallRpc(&s_recvClient, NET_RPC_RECV, 0, s_recvBuf, 0x10, s_recvBuf,
                      (max + 0x13) & 0xffff0, NULL, NULL);
    if (r < 0)
        return r;
    n = s_recvBuf[0];
    if (0 < n && !(n > max))
        memcpy(buf, &s_recvBuf[1], n);
    return n;
}

/* 0x001cc7c0 (128 B) the stack's 8 bytes of information (an address?)
   into out: the result */
int NetRpc_GetInfo(void *out)
{
    s32 r;

    r = sceSifCallRpc(&s_infoClient, NET_RPC_INFO, 0, s_infoBuf, 0x10, s_infoBuf, 0x10, NULL, NULL);
    if (r < 0)
        return r;
    memcpy(out, &s_infoBuf[1], 8);
    return s_infoBuf[0];
}
