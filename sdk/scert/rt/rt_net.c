// cc: 2.96 -O2 -G0
/* RT library ("rt_msg_client"): connections to a server, the session (messages over UDP) and the broadcast socket: the public calls,
   each under the lock, and what is behind them. */
#include "../inc/rt.h"
#include "../inc/comm.h"
#include "../inc/libc.h"
#include "../inc/crypt.h"

/* externs */
extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */
extern int memFree(void *p); /* 0x0037cd98 */
extern int keysGetVersion(void); /* 0x0037cfa0 */
extern int keysGetDefault(Key512 *modulus, Key512 *exponent); /* 0x0037cfac */
extern int netInit(void); /* 0x0037d230 */
extern int netShutdown(void); /* 0x0037d290 */
extern int netOpen(NetSocket **out, char *address, u16 port, NetType *type); /* 0x0037d2d8 */
extern int netClose(NetSocket *handle); /* 0x0037d3c8 */
extern int netSend(NetSocket *handle, void *buf, u16 size, u16 *sent); /* 0x0037d430 */
extern int netSendTo(NetSocket *handle, char *address, u16 port, void *buf, u16 size, u16 *sent); /* 0x0037d4d8 */
extern int netSendShort(NetSocket *handle, u8 *done, char *address, u16 value); /* 0x0037d5a0 */
extern int netRecv(NetSocket *handle, void *buf, u16 size, u16 *received); /* 0x0037d648 */
extern int netRecvFrom(NetSocket *handle, char *address, u16 *port, void *buf, u16 size, u16 *received); /* 0x0037d6f0 */
extern int netRecvShort(NetSocket *handle, u8 *done, char *address, u16 *value); /* 0x0037d7b8 */
extern int netGetLocalAddress(char *out); /* 0x0037d8d8 */
extern int netGetGateway(char *out); /* 0x0037d8f0 */
extern int netResolve(char *name, char *address); /* 0x0037d908 */
extern int netGetStats(NetStats *out); /* 0x0037d990 */
extern int netReset(void); /* 0x0037da40 */
extern int netGetDevice(NetSocket *handle, int **device); /* 0x0037da58 */
extern int timeStart(NetTime *t); /* 0x0037f020 */
extern int timeElapsed(NetTime *start, u32 *ms); /* 0x0037f050 */
extern int ringInit(Ring *r, u32 size, void *scratch); /* 0x00383ad0 */
extern int ringFree(Ring *r); /* 0x00383b70 */
extern int ringReset(Ring *r); /* 0x00383bc0 */
extern int ringSkip(Ring *r, u32 n); /* 0x00383be0 */
extern int ringAdvance(Ring *r, u32 n); /* 0x00383c88 */
extern int ringPeek(u8 *dst, Ring *r, u32 n); /* 0x00383e40 */
extern int ringAlignWith(Ring *r, u8 move, void *scratch); /* 0x00383f70 */
extern int ringGetUsed(Ring *r, u32 *n); /* 0x00384040 */
extern int ringGetUsedRun(Ring *r, u32 *n); /* 0x00384068 */
extern int ringGetFreeRun(Ring *r, u32 *n); /* 0x003840f0 */
extern int ringGetReadPointer(Ring *r, u8 **p); /* 0x00384140 */
extern int ringGetWritePointer(Ring *r, u8 **p); /* 0x003841b0 */
extern int ringIsWrapped(Ring *r, u8 *wrapped); /* 0x00384220 */
extern void cryptSetDefaultKeys(int which, const KeyPair *keys); /* 0x00384584 */
extern int cryptAdd(int id, int self, const u8 *key); /* 0x00384740 */
extern void cryptSetSelf(int id, int self); /* 0x00384878 */
extern int cryptSetPeerKey(int id, u32 peer, const u8 *key); /* 0x003848a4 */
extern int cryptGetDefaultKey(int which, Key512 *key); /* 0x00384cb4 */
extern int cryptSetSessionKey(int id, int session, const u8 *key); /* 0x00384e4c */
extern int cryptSetPeerSessionKey(int id, u32 peer, const u8 *key); /* 0x00385094 */
extern int cryptSignSession(int id, u32 peer, const u8 *modulus, const u8 *exponent, u8 *out); /* 0x00385484 */
extern void cryptRemove(int id); /* 0x003856b4 */
extern void cryptRemoveAll(int which); /* 0x003857e4 */
extern void cryptMakeSessionKey(u32 *key); /* 0x00385918 */
extern u32 cryptEncrypt(int id, u32 peer, u8 *data, u32 size); /* 0x0038596c */
extern int cryptDecrypt(int id, u32 peer, u32 tag, u8 *data, u32 size); /* 0x00385d20 */
extern int PackByte(void *p, u8 v); /* 0x0038cd98 */
extern int UnpackByte(void *p, u8 *v); /* 0x0038cdb8 */
extern int PackShort(void *p, u16 v); /* 0x0038ce40 */
extern int UnpackShort(void *p, u16 *v); /* 0x0038ce68 */
extern int PackInt(void *p, u32 v); /* 0x0038cf38 */
extern int UnpackInt(void *p, u32 *v); /* 0x0038cf70 */
extern int LockCreate(Lock *l); /* 0x0038d3d0 */
extern int LockDestroy(Lock *l); /* 0x0038d41c */
extern int LockEnter(Lock *l, int timeout); /* 0x0038d46c */
extern int LockLeave(Lock *l, int count); /* 0x0038d5e0 */
extern int CommInit(void); /* 0x0038e830 */
extern int CommShutdown(void); /* 0x0038e860 */
extern int CommOpen(int *socket, int port, u32 timeout, u32 txSize, u32 rxSize, u32 interval, CommPeerCallback onTimeout); /* 0x0038e880 */
extern int CommSetInterval(int socket, u32 interval); /* 0x0038eae8 */
extern int CommClose(int socket); /* 0x0038eb10 */
extern int CommUpdate(int h); /* 0x00390038 */
extern int CommForget(int h, char *ip, int port, u8 keep); /* 0x003900e0 */
extern int CommSend(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent); /* 0x003905c0 */
extern int CommReceive(int h, char *ip, u32 *from, void *buffer, u16 size, u16 *received); /* 0x00391738 */
extern int CommLookup(int h, char *ip, int port, CommLookupCallback callback); /* 0x003919f8 */
extern int CommLookupResult(char *ip, u32 *port); /* 0x00391ae8 */
extern int CommLookupStop(int h); /* 0x00391b50 */
extern int CommStats(u32 kind, NetStats *out); /* 0x00391b78 */
extern int CommSendUsage(int h, u32 *used, u32 *percent); /* 0x00391fe0 */
extern int CommReceiveUsage(int h, u32 *used, u32 *percent); /* 0x00392060 */
extern int CommAddress(void *out); /* 0x003920e0 */
extern u8 g_dme_init; /* 0x0041c86c */
extern short g_dme_users; /* 0x0041c86e */
extern u16 g_dme_max; /* 0x0041c870 */
extern RtConnection **g_dme_connections; /* 0x0041c874 */
extern void *g_dme_scratch; /* 0x0041c878 */
extern u32 g_dme_scratch_size; /* 0x0041c87c */
extern u8 g_dme_ready; /* 0x0041c880 */
extern int g_dme_crypt_mode; /* 0x0041c884 */
extern const u8 g_dme_version_byte; /* 0x0044aaf0 */
u8 g_clockPacket[32]; /* 0x00509788 */
RtSession g_session; /* 0x005097a8 */
RtBroadcast g_broadcast; /* 0x005097d0 */
Lock g_dme_lock; /* 0x005097e0 */

char *g_dme_version = "rt_msg_client version: 1.07.0005"; /* 0x0041c868 */
static void OnLookup(int session, char *ip, int port, int state);
/* end externs */

/* 0x00386190 (88 B) 1: there is a key, 2: there is none */
int dmeGetCryptMode(void)
{
    if (g_dme_crypt_mode == 0) {
        if (cryptGetDefaultKey(0, 0) == 0) g_dme_crypt_mode = 1;
        else g_dme_crypt_mode = 2;
    }
    return g_dme_crypt_mode;
}

/* 0x003861e8 (16 B) */
char *dmeGetVersionText(void)
{
    return g_dme_version;
}

/* 0x003861f8 (344 B) "MM.DD.YYYY.hh.mm.ss" of the library's build */
int dmeGetVersion(char *out, short size)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char month[16];
    char text[32];
    const char *date, *time;

    if (out == 0) return 2;
    date = "Oct  9 2002";
    time = "13:04:40";
    sprintf(month, "%.3s", date);
    sprintf(text, "%.2d.%.2d.%.4s.%.2s.%.2s.%.2s", (strstr(months, month) - months) / 3 + 1, atoi(date + 4), date + 7, time,
             time + 3, time + 6);
    strncpy(out, text, size);
    return 0;
}

/* 0x00386350 (152 B) "a.b.c.d" to four bytes, the last number first */
int addressParse(u8 *out, const char *text)
{
    char copy[16];
    char *s = copy;
    char *dot;
    int i;

    if (text != 0 && out != 0) {
        strcpy(copy, text);
        for (i = 3; i > 0; i--) {
            dot = strstr(s, ".");
            *dot = 0;
            out[i] = atoi(s);
            s = dot + 1;
        }
        out[0] = atoi(s);
        return 0;
    }
    return 1;
}

/* 0x003863e8 (208 B) */
int dmeInit(void *keys)
{
    int r;

    if (g_dme_users == 0) {
        if (LockCreate(&g_dme_lock) != 0) return 26;
        g_dme_ready = 1;
        r = InetError(netInit());
        if (r != 0) return r;
        g_dme_connections = 0;
        g_dme_max = 0;
        memset(&g_session, 0, sizeof(RtSession));
        memset(&g_broadcast, 0, sizeof(RtBroadcast));
        cryptSetDefaultKeys(0, keys);
        g_dme_init = 1;
    }
    g_dme_users++;
    return 0;
}

/* 0x003864b8 (176 B) */
int dmeShutdown(void)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = dmeFinish();
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    if (r == 0 && g_dme_users == 0) {
        if (LockDestroy(&g_dme_lock) != 0) return 26;
        g_dme_ready = 0;
    }
    return r;
}

/* 0x00386568 (120 B) stops asking servers for their address */
int RtStopTries(void)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = dmeCloseBroadcast();
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003865e0 (144 B) opens the socket where others can connect directly */
int RtStartDirect(RtDirectParams *param)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = dmeOpenSession(param);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386670 (144 B) starts asking servers for their address */
int RtSetTryCallback(void *param)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = dmeOpenBroadcast(param);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386700 (160 B) opens a connection to a server */
int RtConnect(u16 *connection, RtConnectParams *param)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = dmeConnect(connection, param);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003867a0 (144 B) */
int RtDisconnect(u16 connection)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetDisconnect(connection);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386830 (120 B) */
int RtDisconnectAll(void)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetDisconnectAll();
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003868a8 (160 B) receives and sends for one connection */
int RtUpdateConnection(u16 connection, u8 wait)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetUpdateConnection(connection, wait);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386948 (144 B) the same for the direct socket */
int RtUpdateDirect(u8 wait)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = SessionUpdate(wait);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003869d8 (120 B) reads the answers to RtTryAddress */
int RtUpdateTries(void)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = BroadcastUpdate();
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386a50 (144 B) receives and sends for everything */
int RtFlush(u8 wait)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetUpdate(wait);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386ae0 (208 B) */
int RtSendMessage(u16 connection, u16 target, int flags, void *data, u16 length)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSend(connection, target, flags, data, length);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386bb0 (240 B) only gives an error */
int RtUnsupported(u16 a, u16 b, u16 c, void *d, void *e, void *f, u16 g)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetUnsupported(a, b, c, d, e, f, g);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386ca0 (208 B) sends from the direct socket */
int RtSendTo(char *ip, u16 port, int flags, void *data, u16 length)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionSend(ip, port, flags, data, length);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386d70 (176 B) asks a server for its address */
int RtTryAddress(u8 *sent, char *ip, u16 port)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetBroadcastSend(sent, ip, port);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386e20 (208 B) how full the buffers of a connection are */
int RtGetUsage(u16 connection, u32 *send_used, u32 *recv_used, u32 *send_percent, u32 *recv_percent)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetGetUsage(connection, send_used, recv_used, send_percent, recv_percent);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386ef0 (192 B) the same for the direct socket */
int RtGetDirectUsage(u32 *send_used, u32 *recv_used, u32 *send_size, u32 *recv_size)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionUsage(send_used, recv_used, send_size, recv_size);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00386fb0 (144 B) */
int RtGetLocalIp(char *ip)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetGetHost(ip);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387040 (144 B) */
int RtGetGatewayIp(char *ip)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetGetAddress(ip);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003870d0 (160 B) the address of a host name */
int RtResolve(char *name, char *ip)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetResolve(name, ip);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387170 (160 B) */
int RtGetServerIp(u16 connection, char *ip)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetGetExternalAddress(connection, ip);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387210 (160 B) */
int RtSetReady(u16 connection, u8 ready)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSetReceive(connection, ready);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003872b0 (160 B) */
int RtGetStats(int which, NetStats *stats)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetGetStats(which, stats);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387350 (160 B) */
int RtSetFlushInterval(u16 connection, u32 ms)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSetFlushInterval(connection, ms);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003873f0 (160 B) */
int RtSetMode(u16 connection, int mode)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSendMode(connection, mode);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387490 (144 B) */
int RtSetDirectInterval(int ms)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionSetEvent(ms);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387520 (144 B) */
int RtInitConnectParams(RtConnectParams *param)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetConnectDefaults(param);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003875b0 (144 B) */
int RtInitDirectParams(RtDirectParams *param)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionDefaults(param);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387640 (144 B) */
int RtInitTryParams(void *param)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetBroadcastDefaults(param);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003876d0 (120 B) */
int RtResetStats(void)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetResetStats();
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387748 (160 B) */
int RtForgetAddress(char *ip, u16 port)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionConnect(ip, port);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003877e8 (176 B) */
int RtRequestNat(char *ip, u16 port, void *callback)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionLookup(ip, port, callback);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387898 (160 B) */
int RtResolveNat(char *name, void *out)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionResolve(name, out);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387938 (120 B) */
int RtCancelNat(void)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionCancel();
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x003879b0 (160 B) */
int RtGetSocketAddress(u16 connection, void *address)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetGetSocketAddress(connection, address);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387a50 (144 B) */
int RtResetDirect(void *out)
{
    int r = 1;

    if (g_dme_ready != 1) return 26;
    if (LockEnter(&g_dme_lock, 0) != 0) return 26;
    r = NetSessionReset(out);
    if (LockLeave(&g_dme_lock, 0) != 0) return 26;
    return r;
}

/* 0x00387ae0 (416 B) the last user closes everything */
int dmeFinish(void)
{
    u16 i = 0;
    int r;

    if (g_dme_users <= 0) return 5;
    if (g_dme_init != 1) return 5;
    if (g_dme_users == 1) {
        for (i = 0; i < g_dme_max; i++) {
            if (g_dme_connections[i] != 0) {
                if (NetIsValid(i) == 1) NetDisconnect(i);
                else ConnFree(i);
            }
        }
        if (g_session.open == 1) NetSessionClose();
        if (g_broadcast.open == 1) dmeCloseBroadcast();
        r = InetError(netShutdown());
        if (r != 0) return r;
        if (g_dme_connections != 0) memFree((void **)&g_dme_connections);
        g_dme_connections = 0;
        g_dme_max = 0;
        if (g_dme_scratch != 0) {
            memFree(&g_dme_scratch);
            g_dme_scratch_size = 0;
        }
        cryptRemoveAll(0);
        g_dme_init = 0;
    }
    g_dme_users--;
    return 0;
}

/* 0x00387c80 (72 B) */
int dmeCloseBroadcast(void)
{
    if (g_broadcast.open != 1) return 5;
    netClose(g_broadcast.socket);
    g_broadcast.open = 0;
    return 0;
}

/* 0x00387cc8 (456 B) the socket where others can connect; a second call must ask for the same */
int dmeOpenSession(RtDirectParams *p)
{
    u32 least;
    int r;

    if (g_dme_init != 1) return 5;
    if (p == 0) return 2;
    if (p->port == 0) return 2;
    if (g_session.open == 1) {
        if (g_session.port == p->port && g_session.onReceive == p->onReceive && g_session.receiveBufferSize == p->receiveBufferSize &&
            g_session.sendBufferSize == p->sendBufferSize && g_session.flushInterval == p->flushInterval && g_session.timeout == p->timeout &&
            g_session.onTimeout == p->onTimeout)
            return 0;
        return 2;
    }
    memset(&g_session, 0, sizeof(RtSession));
    g_session.receiveBufferSize = p->receiveBufferSize;
    g_session.sendBufferSize = p->sendBufferSize;
    least = 584;
    if (g_session.receiveBufferSize < least) g_session.receiveBufferSize = least;
    if (g_session.sendBufferSize < least) g_session.sendBufferSize = least;
    r = ScratchReserve(584);
    if (r != 0) return r;
    if (CommInit() != 0) return 22;
    if (CommOpen(&g_session.handle, p->port, p->timeout, g_session.sendBufferSize, g_session.receiveBufferSize,
                   g_session.flushInterval, NetSessionState) != 0)
        return 22;
    {
        char text[16];
        u32 address = 0;

        g_session.port = p->port;
        g_session.onReceive = p->onReceive;
        g_session.timeout = p->timeout;
        g_session.onTimeout = p->onTimeout;
        NetGetHost(text);
        addressParse((u8 *)&address, text);
        cryptAdd(-1, address & 0x1fffffff, 0);
    }
    g_session.open = 1;
    return 0;
}

/* 0x00387e90 (160 B) */
int dmeOpenBroadcast(RtTryCallback *callback)
{
    int r;

    if (g_dme_init != 1) return 5;
    if (callback == 0) return 2;
    if (g_broadcast.open != 0) return 1;
    {
        NetType type;

        memset(&type, 0, sizeof(type));
        type.kind = 3;
        r = InetError(netOpen(&g_broadcast.socket, 0, 0, &type));
        if (r != 0) return r;
    }
    g_broadcast.onReceive = *callback;
    g_broadcast.open = 1;
    return 0;
}

/* 0x00387f30 (1224 B) opens a connection to a server and asks to be let in */
int dmeConnect(u16 *out, RtConnectParams *p)
{
    NetType type;
    u16 id = 0;
    RtConnection *c = 0;
    u8 kind = 0;
    RtStream *s;
    int i;
    int r;

    if (g_dme_init != 1) return 5;
    if (out == 0) return 2;
    if (p == 0) return 2;
    if (p->port == 0) return 2;
    if (p->onConnect == 0) return 2;
    if ((u32)p->type >= 2) return 2;
    *out = g_dme_max + 1;
    r = ConnAlloc(&id, p->type, p->sendBufferSize, p->receiveBufferSize);
    if (r != 0) return r;
    *out = id;
    cryptRemove(id);
    cryptAdd(id, 0, p->key);
    r = NetFind(id, &c);
    if (r != 0) return r;
    if (c == 0) return 9;
    if (c->state != 1) return 23;
    r = ConnSetState(c, 0);
    if (r != 0) return r;
    c->params = *p;
    if (p->loginData != 0 && p->loginSize != 0) {
        if (memAllocClear(&c->params.loginData, p->loginSize) != 0) return 8;
        memcpy(c->params.loginData, p->loginData, p->loginSize);
        c->params.loginSize = p->loginSize;
    } else {
        c->params.loginData = 0;
        c->params.loginSize = 0;
    }
    strcpy(c->ip, "");
    c->onConnect = p->onConnect;
    c->onReceive = p->onReceive;
    c->onClientEvent = p->onClientEvent;
    c->onDisconnect = p->onDisconnect;
    for (i = 0; (u32)i < 2; i++) {
        s = c->streams[i];
        if (s != 0) {
            s->batch.length = 0;
            s->batch.count = 0;
            if (timeStart(&s->lastSend) != 0) return 24;
            if (timeStart(&s->lastReceive) != 0) return 24;
            s->pingInterval = p->timeout;
            s->pingsPending = 0;
            if (timeStart(&s->lastPing) != 0) return 24;
            s->flushInterval = p->flushInterval;
            s->flushNow = 0;
            if (ringReset(&s->rx) != 0) return 21;
            if (ringReset(&s->tx) != 0) return 21;
        }
    }
    r = ConnSetState(c, 2);
    if (r != 0) return r;
    if (c->type == 1) {
        s = c->streams[1];
        if (s == 0) return 9;
        memset(&type, 0, sizeof(type));
        type.kind = 1;
        type.size = 584;
        r = InetError(netOpen(&s->socket, 0, p->localPort, &type));
        if (r != 0) return r;
        s->active = 0;
    }
    if (c->type == 0 || c->type == 1) {
        s = c->streams[0];
        if (s == 0) return 9;
        strncpy(s->ip, p->ip, 15);
        s->ip[15] = 0;
        s->port = p->port;
        memset(&type, 0, sizeof(type));
        type.kind = 0;
        r = InetError(netOpen(&s->socket, p->ip, p->port, &type));
        if (r != 0) return r;
        s->active = 1;
        c->main = s;
    }
    if (c->main == 0) return 9;
    if (c->index != c->main->connection) return 1;
    r = CryptTypeOf(c->index, &kind);
    if (r != 0) return r;
    if (kind == 1) {
        r = StreamSendKey(c->main, c->params.context);
        if (r != 0) return r;
        r = ConnSetState(c, 3);
        if (r != 0) return r;
    } else {
        r = StreamSendConnect(c->type, c->main, c->params.context, c->params.loginData, c->params.loginSize);
        if (r != 0) return r;
        r = ConnSetState(c, 4);
        if (r != 0) return r;
    }
    return 0;
}

/* 0x003883f8 (352 B) say good-bye on every stream, close the sockets and free the connection */
int NetDisconnect(u16 connection)
{
    RtConnection *c = 0;
    u32 used = 0;
    RtStream *s;
    u32 i;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    rc = NetFind(connection, &c);
    if (rc != 0) return rc;
    if (c != 0) {
        if (c->state != CONN_FREE) {
            if (c->state == CONN_CONNECTED) {
                s = c->main;
                if (s != 0 && ringGetUsed(&s->tx, &used) == 0) {
                    if (used != 0) {
                        ScratchReserve(used);
                        if (ringPeek(g_dme_scratch, &s->tx, used) == 0) StreamFlush(s, g_dme_scratch, used, 10000);
                    }
                    ConnSetState(c, CONN_CLOSING);
                    StreamBye(s);
                }
            }
            ConnSetState(c, CONN_CLOSED);
            for (i = 0; i < 2; i++) {
                s = c->streams[i];
                if (s != 0) netClose(s->socket);
            }
            ConnSetState(c, CONN_FREE);
        }
        ConnFree(connection);
    }
    return 0;
}

/* 0x00388558 (160 B) */
int NetDisconnectAll(void)
{
    u32 i = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    for (; i < g_dme_max; i++) {
        if (NetIsValid(i) == 1) {
            rc = NetDisconnect(i);
            if (rc != 0) return rc;
        }
    }
    return 0;
}

/* 0x003885f8 (32 B) */
int NetUpdateConnection(u16 connection, u8 what)
{
    int rc;

    rc = NetPumpConnection(connection, what);
    if (rc != 0) return rc;
    return 0;
}

/* 0x00388618 (248 B) update every connection, the session and the broadcast socket */
int NetUpdate(u8 what)
{
    u32 i = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    for (; i < g_dme_max; i++) {
        if (NetIsValid(i) == 1) {
            rc = NetPumpConnection(i, what);
            if (rc != 0) return rc;
        }
    }
    if (g_session.open == 1) {
        rc = SessionUpdate(what);
        if (rc != 0) return rc;
    }
    if (g_broadcast.open == 1 && what == 1) {
        rc = BroadcastUpdate();
        if (rc != 0) return rc;
    }
    return 0;
}

/* 0x00388710 (256 B) queue a message for a peer, the server (0xfffe) or everybody (0xffff) */
int NetSend(u16 connection, u16 peer, int flags, void *data, u16 length)
{
    RtConnection *c = 0;
    RtStream *s;
    int type;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (data == 0) return NET_ERR_ARG;
    if (length > 512) return NET_ERR_ARG;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    if (c->state != CONN_CONNECTED) return NET_ERR_NOT_CONNECTED;
    s = c->main;
    if (c->type == 1 && c->streams[1] != 0 && c->streams[1]->active == 1 && !(flags & 0x50)) s = c->streams[1];
    type = 2;
    if (peer != PEER_SERVER) type = peer == PEER_ALL ? 11 : 3;
    rc = StreamSend(s, type, peer, data, length, (flags >> 7) & 1);
    if (rc != 0) return rc;
    return 0;
}

/* 0x00388810 (8 B) */
int NetUnsupported(u16 a, u16 b, u16 c, void *d, void *e, void *f, u16 g)
{
    return NET_ERR_STATE;
}

/* 0x00388818 (248 B) send a datagram through the session */
int NetSessionSend(char *ip, u16 port, int flags, void *data, u16 length)
{
    u16 sent = 0;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    if (ip == 0) return NET_ERR_ARG;
    if (strlen(ip) > 15) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (length == 0) return NET_ERR_ARG;
    if (length > 512) return NET_ERR_ARG;
    if (CommSend(g_session.handle, flags, ip, port, data, length, &sent) != 0) return NET_ERR_COMM;
    if (sent == 0) return NET_ERR_WOULDBLOCK;
    if (sent != length) return NET_ERR_PARTIAL;
    return 0;
}

/* 0x00388910 (176 B) send through the broadcast socket */
int NetBroadcastSend(u8 *data, char *ip, u16 port)
{
    int rc;

    if (data == 0) return NET_ERR_ARG;
    *data = 0;
    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_broadcast.open != 1) return NET_ERR_NOT_INIT;
    if (ip == 0) return NET_ERR_ARG;
    if (strlen(ip) > 15) return NET_ERR_ARG;
    rc = InetError(netSendShort(g_broadcast.socket, data, ip, port));
    if (rc != 0) return rc;
    return 0;
}

/* 0x003889c0 (480 B) bytes waiting and percentage of the buffers in use */

int NetGetUsage(u16 connection, u32 *sendUsed, u32 *receiveUsed, u32 *sendPercent, u32 *receivePercent)
{
    u32 tx = 0, rx = 0;
    u32 rxSize = 0, txSize = 0, rxUsed = 0, txUsed = 0;
    RtConnection *c = 0;
    RtStream *s;
    u32 i;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    for (i = 0; i < 2; i++) {
        s = c->streams[i];
        if (s != 0) {
            if (ringGetUsed(&s->tx, &tx) != 0) return NET_ERR_BUFFER;
            txUsed += tx;
            txSize += s->rxSize;
            if (ringGetUsed(&s->rx, &rx) != 0) return NET_ERR_BUFFER;
            rxUsed += rx;
            rxSize += s->txSize;
        }
    }
    if (sendUsed != 0) *sendUsed = txUsed;
    if (receiveUsed != 0) *receiveUsed = rxUsed;
    if (sendPercent != 0) {
        if (txSize == 0) return NET_ERR_SHORT;
        *sendPercent = txUsed * 100 / txSize;
        if (*sendPercent > 100) *sendPercent = 100;
    }
    if (receivePercent != 0) {
        if (rxSize != 0) {
            *receivePercent = rxUsed * 100 / rxSize;
            if (*receivePercent > 100) *receivePercent = 100;
        } else return NET_ERR_SHORT;
    }
    return 0;
}

/* 0x00388ba0 (232 B) the same for the session */
int NetSessionUsage(u32 *sendUsed, u32 *receiveUsed, u32 *sendSize, u32 *receiveSize)
{
    u32 a = 0, d = 0, b = 0, e = 0;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open == 1) {
        if (CommSendUsage(g_session.handle, &a, &b) != 0) return NET_ERR_COMM;
        if (CommReceiveUsage(g_session.handle, &d, &e) != 0) return NET_ERR_COMM;
    }
    if (sendUsed != 0) *sendUsed = a;
    if (receiveUsed != 0) *receiveUsed = d;
    if (sendSize != 0) *sendSize = b;
    if (receiveSize != 0) *receiveSize = e;
    return 0;
}

/* 0x00388c88 (72 B) */
int NetGetHost(void *out)
{
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (out == 0) return NET_ERR_ARG;
    rc = InetError(netGetLocalAddress(out));
    if (rc != 0) return rc;
    return 0;
}

/* 0x00388cd0 (72 B) */
int NetGetAddress(void *out)
{
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (out == 0) return NET_ERR_ARG;
    rc = InetError(netGetGateway(out));
    if (rc != 0) return rc;
    return 0;
}

/* 0x00388d18 (80 B) */
int NetResolve(char *name, char *ip)
{
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (name == 0) return NET_ERR_ARG;
    if (ip == 0) return NET_ERR_ARG;
    rc = InetError(netResolve(name, ip));
    if (rc != 0) return rc;
    return 0;
}

/* 0x00388d68 (120 B) our address as the server sees it */
int NetGetExternalAddress(u16 connection, char *ip)
{
    RtConnection *c = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ip == 0) return NET_ERR_ARG;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    if (c->state != CONN_CONNECTED) return NET_ERR_NOT_CONNECTED;
    strcpy(ip, c->ip);
    return 0;
}

/* 0x00388de0 (168 B) */
int NetSetReceive(u16 connection, u8 on)
{
    u8 message[2];
    RtConnection *c = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    if (PackByte(message, 2) != 0) return NET_ERR_PACK;
    if (PackByte(message + 1, on == 1) != 0) return NET_ERR_PACK;
    rc = StreamSend(c->main, 13, PEER_ALL, message, 2, 0);
    if (rc != 0) return rc;
    return 0;
}

/* 0x00388e88 (208 B) statistics of a session, or of every socket */
int NetGetStats(int session, NetStats *out)
{
    NetStats all;
    int rc;

    if (out == 0) return NET_ERR_ARG;
    if (session == 0) {
        rc = InetError(netGetStats(&all));
        if (rc != 0) return rc;
        out->start = all.start;
        out->sends.count = all.sends.count;
        out->sends.rate = all.sends.rate;
        out->sends.peak = all.sends.peak;
        out->sentBytes.count = all.sentBytes.count;
        out->sentBytes.rate = all.sentBytes.rate;
        out->sentBytes.peak = all.sentBytes.peak;
        out->receives.count = all.receives.count;
        out->receives.rate = all.receives.rate;
        out->receives.peak = all.receives.peak;
        out->receivedBytes.count = all.receivedBytes.count;
        out->receivedBytes.rate = all.receivedBytes.rate;
        out->receivedBytes.peak = all.receivedBytes.peak;
    } else if (CommStats(session, (NetStats *)&out) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x00388f58 (136 B) */
int NetSetFlushInterval(u16 connection, u32 ms)
{
    RtConnection *c = 0;
    RtConnection *connected;
    u32 i;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    connected = c;
    for (i = 0; i < 2; i++) {
        if (connected->streams[i] != 0) connected->streams[i]->flushInterval = ms;
    }
    return 0;
}

/* 0x00388fe0 (144 B) */
int NetSendMode(u16 connection, int mode)
{
    u8 message[2];
    RtConnection *c = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    if (PackShort(message, mode) != 0) return NET_ERR_PACK;
    rc = StreamSend(c->main, 14, PEER_ALL, message, 2, 0);
    if (rc != 0) return rc;
    return 0;
}

/* 0x00389070 (64 B) */
int NetSessionSetEvent(u32 ms)
{
    g_session.flushInterval = ms;
    if (CommSetInterval(g_session.handle, ms) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x003890b0 (120 B) */
int NetConnectDefaults(RtConnectParams *p)
{
    if (p == 0) return NET_ERR_ARG;
    memset(p, 0, sizeof *p);
    p->type = 0;
    p->loginSize = 0;
    p->onClientEvent = 0;
    p->onReceive = 0;
    p->onDisconnect = 0;
    p->receiveBufferSize = 0x8000;
    p->sendBufferSize = 0x8000;
    p->localPort = 10075;
    p->timeout = 15000;
    p->flushInterval = 30;
    p->loginData = 0;
    return 0;
}

/* 0x00389128 (104 B) */
int NetSessionDefaults(RtDirectParams *p)
{
    if (p == 0) return NET_ERR_ARG;
    memset(p, 0, sizeof *p);
    p->port = 10075;
    p->onReceive = 0;
    p->receiveBufferSize = 0x8000;
    p->sendBufferSize = 0x8000;
    p->flushInterval = 30;
    p->timeout = 45000;
    p->onTimeout = 0;
    return 0;
}

/* 0x00389190 (24 B) */
int NetBroadcastDefaults(int *p)
{
    if (p == 0) return NET_ERR_ARG;
    *p = 0;
    return 0;
}

/* 0x003891a8 (56 B) */
int NetResetStats(void)
{
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    rc = InetError(netReset());
    if (rc != 0) return rc;
    return 0;
}

/* 0x003891e0 (152 B) */
int NetSessionConnect(char *ip, u16 port)
{
    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    if (ip == 0) return NET_ERR_ARG;
    if (strlen(ip) > 15) return NET_ERR_ARG;
    if (CommForget(g_session.handle, ip, port, 0) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x00389278 (120 B) */
int NetSessionLookup(char *name, u16 port, RtLookupCallback cb)
{
    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    if (name == 0) return NET_ERR_ARG;
    if (cb == 0) return NET_ERR_ARG;
    g_session.onLookup = cb;
    if (CommLookup(g_session.handle, name, port, OnLookup) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x003892f0 (72 B) */
static void OnLookup(int session, char *ip, int port, int state)
{
    if (g_session.open == 1 && g_session.onLookup != 0) g_session.onLookup(ip, port, state ? NET_ERR_COMM : 0);
}

/* 0x00389338 (104 B) */
int NetSessionResolve(char *name, void *out)
{
    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    if (name == 0) return NET_ERR_ARG;
    if (out == 0) return NET_ERR_ARG;
    if (CommLookupResult(name, out) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x003893a0 (80 B) */
int NetSessionCancel(void)
{
    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    if (CommLookupStop(g_session.handle) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x003893f0 (96 B) */
int NetGetSocketAddress(u16 connection, void *out)
{
    RtConnection *c = 0;
    int rc;

    if (out == 0) return NET_ERR_ARG;
    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    rc = InetError(netGetDevice(c->main->socket, out));
    if (rc != 0) return rc;
    return 0;
}

/* 0x00389450 (48 B) */
int NetSessionReset(void *out)
{
    if (out == 0) return NET_ERR_ARG;
    if (CommAddress(out) != 0) return NET_ERR_COMM;
    return 0;
}

/* 0x00389480 (48 B) */
void NetSessionState(char *ip, int port)
{
    if (g_session.onTimeout != 0) g_session.onTimeout(ip, port);
}

/* 0x003894b0 (128 B) */
int NetSessionClose(void)
{
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    g_session.open = 0;
    if (CommClose(g_session.handle) != 0) return NET_ERR_COMM;
    memset(&g_session, 0, sizeof g_session);
    if (CommShutdown() != 0) return NET_ERR_COMM;
    cryptRemove(-1);
    return 0;
}

/* 0x00389530 (208 B) update one connection and tell its owner when it is lost */
int NetPumpConnection(u16 connection, u8 what)
{
    RtConnection *c = 0;
    u16 index;
    int rc;

    rc = NetGet(connection, &c);
    if (rc != 0) return rc;
    rc = ConnUpdate(c, what);
    if (rc != 0 && what == 1 && StateIsOpen(c->state) == 1) {
        if (c->onConnect != 0) {
            index = c->index;
            c->onConnect(connection, 0, 0, 0, 1);
            if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
        }
        ConnSetState(c, CONN_LOST);
    }
    return rc;
}

/* 0x00389600 (336 B) send, receive, and check that the server still answers */
int ConnUpdate(RtConnection *c, u8 what)
{
    u32 elapsed = 0;
    u32 i;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    for (i = 0; i < 2; i++) {
        if (c->streams[i] != 0 && c->streams[i]->active == 1) {
            rc = ConnReceive(c, c->streams[i]);
            if (rc != 0) return rc;
        }
    }
    for (i = 0; i < 2; i++) {
        if (c->streams[i] != 0 && c->streams[i]->active == 1) {
            rc = ConnDispatch(c, c->streams[i], what);
            if (rc != 0) return rc;
        }
    }
    if (c->state == CONN_CONNECTED && c->main->pingInterval != 0) {
        if (timeElapsed(&c->main->lastReceive, &elapsed) != 0) return NET_ERR_TIMER;
        if (elapsed > 30000) return NET_ERR_TIMEOUT;
    }
    return 0;
}

/* 0x00389750 (672 B) pings, clock and waiting messages of a stream: send what is due */
int ConnReceive(RtConnection *c, RtStream *s)
{
    u8 ping = 165;
    u32 used = 0, elapsed = 0;
    int force = 0, again = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (s->active != 1) return NET_ERR_ARG;
    if (c->index != s->connection) return NET_ERR_ARG;
    if (c->state == CONN_CONNECTED) {
        if (s->pingInterval != 0) {
            if (timeElapsed(&s->lastPing, &elapsed) != 0) return NET_ERR_TIMER;
            if (elapsed > s->pingInterval) {
                rc = StreamSend(s, 5, PEER_ALL, &ping, 1, 0);
                if (rc != 0) return rc;
                if (timeStart(&s->lastPing) != 0) return NET_ERR_TIMER;
                s->pingsPending++;
            }
        }
    } else if (c->state == CONN_CONNECTING && s->kind == 1) {
        if (timeElapsed(&c->lastTime, &elapsed) != 0) return NET_ERR_TIMER;
        if (elapsed > 200) {
            rc = StreamSendClock(c, s);
            if (rc != 0) return rc;
        }
    }
    if (s->flushNow == 1 && s->flushPeer != PEER_ALL) {
        rc = StreamSendPeer(s, s->flushPeer);
        if (rc != 0) return rc;
    }
    if (timeElapsed(&s->lastSend, &elapsed) != 0) return NET_ERR_TIMER;
    if (elapsed > s->flushInterval || s->flushInterval == 0 || s->flushNow == 1 || c->state != CONN_CONNECTED) {
        force = 1;
        if (StreamSendBatch(s) == 8) again = 1;
        else s->flushNow = 0;
    }
    if (ringGetUsed(&s->tx, &used) != 0) return NET_ERR_BUFFER;
    if (used != 0) {
        if (force == 1) {
            rc = StreamTransmit(s);
            if (rc != 0) return rc;
            if (ringAlignWith(&s->tx, 0, 0) != 0) return NET_ERR_BUFFER;
        }
        if (again) {
            if (StreamSendBatch(s) != 8) s->flushNow = 0;
        }
    }
    return 0;
}

/* 0x003899f0 (216 B) read a stream and, when asked, hand its messages out */
int ConnDispatch(RtConnection *c, RtStream *s, u8 what)
{
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (s->active != 1) return NET_ERR_ARG;
    if (c->index != s->connection) return NET_ERR_ARG;
    rc = StreamReceive(s);
    if (rc != 0) return rc;
    if (what == 1) {
        rc = StreamParse(c, s);
        if (rc != 0) return rc;
    }
    return 0;
}

/* 0x00389ac8 (240 B) */
int SessionUpdate(u8 what)
{
    u8 key[16];
    u16 length = 0;
    u32 from;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_session.open != 1) return NET_ERR_NO_SESSION;
    if (CommUpdate(g_session.handle) != 0) return NET_ERR_COMM;
    if (what == 1) {
        do {
            if (CommReceive(g_session.handle, key, &from, g_dme_scratch, 584, &length) != 0) return NET_ERR_COMM;
            if (length == 0) break;
            if (length > 584) return NET_ERR_COMM;
            if (g_session.onReceive != 0) g_session.onReceive(key, from, g_dme_scratch, length);
        } while (length != 0);
    }
    return 0;
}

/* 0x00389bb8 (216 B) */
int BroadcastUpdate(void)
{
    u8 from[16];
    u16 length = 0;
    u8 more = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (g_broadcast.open != 1) return NET_ERR_NOT_INIT;
    do {
        rc = InetError(netRecvShort(g_broadcast.socket, &more, from, &length));
        if (rc != 0) return rc;
        if (more != 1) break;
        if (g_broadcast.onReceive != 0) g_broadcast.onReceive(from, length);
    } while (more == 1);
    return 0;
}

/* 0x00389c90 (840 B) find a free slot (grow the table by ten) and make a connection with its streams */

int ConnAlloc(u16 *out, u32 type, u32 rxSize, u32 txSize)
{
    void *p = 0;
    RtStream *s = 0;
    u16 i = 0;
    u16 max;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (out == 0) return NET_ERR_ARG;
    if (type >= 2) return NET_ERR_ARG;
    if (rxSize == 0) return NET_ERR_ARG;
    if (txSize == 0) return NET_ERR_ARG;
    if (g_dme_max != 0) {
        for (i = 0; i < g_dme_max; i++) {
            if (g_dme_connections[i] == 0) break;
        }
    } else i = 0;
    if (i == g_dme_max) {
        max = g_dme_max + 10;
        p = 0;
        if (memAllocClear(&p, (u32)(max * 4)) != 0) return NET_ERR_MEMORY;
        if (g_dme_connections != 0) {
            memcpy(p, g_dme_connections, g_dme_max * 4);
            memFree(&g_dme_connections);
        }
        g_dme_connections = (RtConnection **)p;
        g_dme_max = max;
    }
    if (memAllocClear(&p, sizeof(RtConnection)) != 0) return NET_ERR_MEMORY;
    g_dme_connections[i] = (RtConnection *)p;
    g_dme_connections[i]->index = i;
    g_dme_connections[i]->type = type;
    rc = ConnSetState(g_dme_connections[i], 0);
    if (rc != 0) return rc;
    if (type == 1) {
        rxSize /= 2;
        txSize /= 2;
    }
    if (rxSize < 584) rxSize = 584;
    if (txSize < 584) txSize = 584;
    if (type < 2) {
        s = 0;
        if (memAllocClear(&s, sizeof(RtStream)) != 0) return NET_ERR_MEMORY;
        if (s == 0) return NET_ERR_NULL;
        s->allocated = 1;
        s->connection = i;
        s->kind = 0;
        if (ringInit(&s->tx, rxSize, 0) != 0) return NET_ERR_BUFFER;
        s->rxSize = rxSize;
        if (ringInit(&s->rx, txSize, 0) != 0) return NET_ERR_BUFFER;
        s->txSize = txSize;
        g_dme_connections[i]->streams[0] = s;
    }
    if (type == 1) {
        s = 0;
        if (memAllocClear(&s, sizeof(RtStream)) != 0) return NET_ERR_MEMORY;
        if (s == 0) return NET_ERR_NULL;
        s->allocated = 1;
        s->kind = 1;
        s->connection = i;
        if (ringInit(&s->tx, rxSize, 0) != 0) return NET_ERR_BUFFER;
        s->rxSize = rxSize;
        if (ringInit(&s->rx, txSize, 0) != 0) return NET_ERR_BUFFER;
        s->txSize = txSize;
        g_dme_connections[i]->streams[1] = s;
    }
    rc = ScratchReserve(rxSize);
    if (rc != 0) return rc;
    rc = ScratchReserve(txSize);
    if (rc != 0) return rc;
    rc = ConnSetState(g_dme_connections[i], CONN_FREE);
    if (rc != 0) return rc;
    *out = i;
    return 0;
}

/* 0x00389fd8 (376 B) */
int ConnFree(u16 connection)
{
    u32 i;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (connection >= g_dme_max) return NET_ERR_ARG;
    if (g_dme_connections[connection] != 0) {
        for (i = 0; i < 2; i++) {
            if (g_dme_connections[connection]->streams[i] != 0) {
                ringFree(&g_dme_connections[connection]->streams[i]->rx);
                ringFree(&g_dme_connections[connection]->streams[i]->tx);
                memFree(&g_dme_connections[connection]->streams[i]);
            }
        }
        if (g_dme_connections[connection]->params.loginData != 0) memFree(&g_dme_connections[connection]->params.loginData);
        memset(g_dme_connections[connection], 0, sizeof(RtConnection));
        memFree(&g_dme_connections[connection]);
        g_dme_connections[connection] = 0;
    }
    cryptRemove(connection);
    return 0;
}

/* 0x0038a150 (160 B) */
int ConnIsValid(RtConnection *c)
{
    u32 i;

    if (c == 0) return 0;
    if ((u32)c->state < 2) return 0;
    if (StreamIsValid(c->main) == 0) return 0;
    for (i = 0; i < 2; i++) {
        if (c->streams[i] != 0) {
            if (c->index != c->streams[i]->connection) return 0;
            if (StreamIsValid(c->streams[i]) == 0) return 0;
        }
    }
    return 1;
}

/* 0x0038a1f0 (80 B) */
int NetIsValid(u16 connection)
{
    int rc;

    if (g_dme_connections == 0) return 0;
    if (connection >= g_dme_max) return 0;
    rc = ConnIsValid(g_dme_connections[connection]);
    if (rc != 0) return rc;
    return 0;
}

/* 0x0038a240 (80 B) */
int NetFind(u16 connection, RtConnection **out)
{
    if (out == 0) return NET_ERR_ARG;
    if (g_dme_connections == 0) return NET_ERR_SHORT;
    if (g_dme_max == 0) return NET_ERR_SHORT;
    if (connection >= g_dme_max) return NET_ERR_ARG;
    *out = g_dme_connections[connection];
    return 0;
}

/* 0x0038a290 (80 B) */
int NetGet(u16 connection, RtConnection **out)
{
    if (out == 0) return NET_ERR_ARG;
    if (NetFind(connection, out) != 0) return NET_ERR_CONNECTION;
    if (ConnIsValid(*out) == 0) return NET_ERR_CONNECTION;
    return 0;
}

/* 0x0038a2e0 (40 B) */
int StreamIsValid(RtStream *s)
{
    if (s == 0) return 0;
    if (&s->rx == 0) return 0;
    return &s->tx != 0;
}

/* 0x0038a308 (128 B) */
int StreamSendKey(RtStream *s, u16 context)
{
    u8 key[64];
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    cryptGetDefaultKey(0, (Key512 *)key);
    rc = StreamSend(s, 18, PEER_ALL, key, 64, 1);
    if (rc != 0) return rc;
    return 0;
}

/* 0x0038a388 (304 B) ask for the connection */
int StreamSendConnect(u32 type, RtStream *s, u16 a, void *data, u16 length)
{
    void *message = 0;
    u16 size = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (data == 0 && length != 0) return NET_ERR_ARG;
    if (type >= 2) return NET_ERR_ARG;
    rc = ConnectSize(length, &size);
    if (rc != 0) return rc;
    if (memAllocClear(&message, size) != 0) return NET_ERR_MEMORY;
    rc = BuildConnect((u8 *)message, size, type, s->connection, a, data, length);
    if (rc == 0) rc = StreamSend(s, type == 0 ? 0 : 21, PEER_ALL, message, size, 1);
    if (message != 0) memFree(&message);
    return rc;
}

/* 0x0038a4b8 (480 B) */
int BuildConnect(u8 *out, u16 size, int type, u16 connection, u16 a, void *data, u16 length)
{
    u8 seed[64];
    u8 hash[64];
    u8 crypt = 0;
    u16 need = 0;
    u8 major, minor, patch;
    u8 *p;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (data == 0 && length != 0) return NET_ERR_ARG;
    if (out == 0) return NET_ERR_ARG;
    rc = ConnectSize(length, &need);
    if (rc != 0) return rc;
    if (size != need) return NET_ERR_ARG;
    p = out;
    rc = VersionOf(type, &major, &minor, &patch);
    if (rc != 0) return rc;
    if (PackByte(p, major) != 0) return NET_ERR_PACK;
    p++;
    if (PackByte(p, minor) != 0) return NET_ERR_PACK;
    p++;
    if (PackByte(p, patch) != 0) return NET_ERR_PACK;
    p++;
    if (PackShort(p, a) != 0) return NET_ERR_PACK;
    p += 2;
    PackInt(p, keysGetVersion());
    p += 4;
    rc = CryptTypeOf(connection, &crypt);
    if (rc != 0) return rc;
    if (crypt == 1) {
        keysGetDefault((Key512 *)seed, (Key512 *)hash);
        if (cryptSignSession(connection, 0xffff, seed, hash, p) != 0) return NET_ERR_CRYPT;
    } else memset(p, 0, 64);
    p += 64;
    if (data != 0 && length != 0) memcpy(p, data, length);
    return 0;
}

/* 0x0038a698 (32 B) */
int ConnectSize(u16 length, u16 *size)
{
    if (size == 0) return NET_ERR_ARG;
    *size = length + 73;
    return 0;
}

/* 0x0038a6b8 (32 B) */
int ClockSize(u16 *size)
{
    if (size == 0) return NET_ERR_ARG;
    *size = 29;
    return 0;
}

/* 0x0038a6d8 (136 B) */
int StreamBye(RtStream *s)
{
    u8 message[16];
    RtHeader header;
    u16 length = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    header.kind = 1;
    header.length = 0;
    rc = WriteHeader(message, &header, &length);
    if (rc != 0) return rc;
    rc = StreamFlush(s, message, length, 10000);
    if (rc != 0) return rc;
    return 0;
}

/* 0x0038a760 (200 B) */
int StreamSendPeer(RtStream *s, u16 peer)
{
    u8 message[2];
    u8 *data;
    u16 length = 0;
    int type;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (peer != PEER_ALL) {
        if (peer == PEER_SERVER) {
            type = 15;
            data = 0;
        } else {
            type = 16;
            if (PackShort(message, peer) != 0) return NET_ERR_PACK;
            data = message;
            length = 2;
        }
        rc = StreamSend(s, type, PEER_ALL, data, length, 0);
        if (rc != 0) return rc;
    }
    return 0;
}

/* 0x0038a828 (480 B) */
int StreamSendClock(RtConnection *c, RtStream *s)
{
    u16 size = 0;
    u8 major, minor, patch;
    u8 *p = g_clockPacket;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (s->active != 1) return NET_ERR_ARG;
    if (c->index != s->connection) return NET_ERR_ARG;
    rc = ClockSize(&size);
    if (rc != 0) return rc;
    if (size != 29) return NET_ERR_SHORT;
    rc = VersionOf(c->type, &major, &minor, &patch);
    if (rc != 0) return rc;
    if (PackByte(p, major) != 0) return NET_ERR_PACK;
    p++;
    if (PackByte(p, minor) != 0) return NET_ERR_PACK;
    p++;
    if (PackByte(p, patch) != 0) return NET_ERR_PACK;
    p++;
    if (PackShort(p, c->params.context) != 0) return NET_ERR_PACK;
    p += 2;
    PackInt(p, keysGetVersion());
    p += 4;
    memcpy(p, c->params.ip, 16);
    p += 16;
    if (PackShort(p, c->params.port) != 0) return NET_ERR_PACK;
    p += 2;
    if (PackShort(p, c->clientIndex) != 0) return NET_ERR_PACK;
    p += 2;
    rc = StreamSend(s, 22, PEER_ALL, p - 29, 29, 1);
    if (rc != 0) return rc;
    if (timeStart(&c->lastTime) != 0) return NET_ERR_TIMER;
    return 0;
}

static __inline__ int BatchFits(RtBatch *b, int type, u16 peer, u16 length)
{
    if (b->count != 0) {
        if ((type == 2 || type == 3) && b->type == type && b->peer == peer && b->length + length <= 512) return 1;
        return 0;
    }
    return 1;
}

/* 0x0038aa08 (456 B) add a message to the batch of the stream; send the batch when it cannot grow */
int StreamSend(RtStream *s, int type, u16 peer, void *data, u16 length, u8 flush)
{
    RtBatch *b;
    int rc;

    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (data == 0 && length != 0) return NET_ERR_ARG;
    if (CheckMessageType(type) != 1) return NET_ERR_ARG;
    if (length > 512) return NET_ERR_ARG;
    b = &s->batch;
    if (b == 0) return NET_ERR_NULL;
    if (!BatchFits(b, type, peer, length)) {
        rc = StreamSendBatch(s);
        if (rc != 0) return rc;
    }
    b->type = type;
    b->peer = peer;
    memcpy(b->data + b->length, data, length);
    b->length += length;
    b->count++;
    if (type != 2 && type != 3) StreamSendBatch(s);
    if (flush == 1) {
        if (s->flushNow == 1) {
            if (s->flushPeer == PEER_ALL) s->flushPeer = peer;
            else if (s->flushPeer != peer && peer != PEER_ALL) s->flushPeer = PEER_SERVER;
        } else s->flushPeer = peer;
        s->flushNow = 1;
    }
    return 0;
}
/* DME client: messages in both directions: ring buffers, packet headers, versions, and what the server's messages do. */

int StreamReserve(RtStream *s, u32 size);
int StreamParse(RtConnection *c, RtStream *s);
int ConnHandle(RtConnection *c, RtStream *s, int kind, u8 *data, u32 length);
int OnConnectReply(RtConnection *c, int kind, u8 *data, u32 length);
int OnSecondReply(RtConnection *c, int kind, u8 *data, u32 length);
int OnReady(RtConnection *c, int kind, u8 *data, u32 length);
int OnPeer(RtConnection *c, int kind, u8 *data, u32 length);
int OnData(RtConnection *c, int kind, u8 *data, u32 length);
int OnMode(RtConnection *c, int kind, u8 *data, u32 length);
int ConnSendKey(RtConnection *c, u16 peer);
int NetOnKey(RtConnection *c, int kind, u8 *data, u32 length);
int OnSecondStream(RtConnection *c, int kind, u8 *data, u32 length);
int WriteHeader(u8 *out, RtHeader *h, u16 *size);
int ReadHeader(u8 *in, RtHeader *h, u16 *size);
int StreamFlush(RtStream *s, u8 *data, u32 n, u32 timeout);
int StreamTransmit(RtStream *s);
int StreamReceive(RtStream *s);
int CheckMessageType(int type);
int ConnSetState(RtConnection *c, u32 state);
int StateIsOpen(int state);
int InetError(int rc);
int ReasonOf(int *reason, u8 code);
int ModeOf(int *mode, u8 code);
int ScratchReserve(u32 size);
int NetGetSession(RtSession **out);
int StreamSendBatch(RtStream *s);
int PacketFit(u8 *data, u32 size, u32 max, u32 *fit);
int StreamWrite(RtStream *s, void *data, u32 n, u16 *sent);
int CryptKeyOf(u16 connection, u32 *key);
int CryptTypeOf(u16 connection, u8 *type);
int CheckVersion(u32 type, u8 major, u8 minor, u8 patch, u8 *ok);
int VersionOf(u32 type, u8 *major, u8 *minor, u8 *patch);
int VersionWaits(u8 major, u8 minor, u8 patch, u8 *waits);

#define RING_OK(r) ((r) != 0)

/* 0x0038abd0 (232 B) make room for size bytes in the send buffer */
int StreamReserve(RtStream *s, u32 size)
{
    u32 room = 0;
    Ring *r;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    r = &s->tx;
    if (RING_OK(r) != 1) return NET_ERR_ARG;
    if (ringGetFreeRun(r, &room) != 0) return NET_ERR_BUFFER;
    if (room < size) {
        rc = StreamTransmit(s);
        if (rc != 0) return rc;
        if (ringAlignWith(r, 1, g_dme_scratch) != 0) return NET_ERR_BUFFER;
        if (ringGetFreeRun(r, &room) != 0) return NET_ERR_BUFFER;
        if (room < size) return NET_ERR_FULL;
    }
    return 0;
}

/* 0x0038acb8 (464 B) hand out every complete message of the receive buffer */
int StreamParse(RtConnection *c, RtStream *s)
{
    RtHeader h;
    u8 *p = 0;
    u32 used = 0;
    u16 headerSize = 0;
    u8 split;
    Ring *r;
    u32 size;
    int state;
    int rc;

    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (s->active != 1) return NET_ERR_ARG;
    if (c->index != s->connection) return NET_ERR_ARG;
    r = &s->rx;
    if (ringIsWrapped(r, &split) != 0) return NET_ERR_BUFFER;
    if (split == 1) {
        if (ringAlignWith(r, 1, g_dme_scratch) != 0) return NET_ERR_BUFFER;
    }
    if (ringGetUsedRun(r, &used) != 0) return NET_ERR_BUFFER;
    if (used >= 3) {
        state = c->state;
        for (;;) {
            if (ringGetReadPointer(r, &p) != 0) return NET_ERR_BUFFER;
            rc = ReadHeader(p, &h, &headerSize);
            if (rc != 0) return rc;
            size = headerSize + h.length;
            if (h.length != 0 && (h.kind & 0x80)) size += 4;
            if (used < size) break;
            p += headerSize;
            rc = ConnHandle(c, s, h.kind, p, h.length);
            if (rc != 0) return rc;
            if (ringSkip(r, size) != 0) return NET_ERR_BUFFER;
            if (ringGetUsedRun(r, &used) != 0) return NET_ERR_BUFFER;
            if (used < 3) break;
            if (state != c->state) break;
        }
    }
    return 0;
}

/* 0x0038ae88 (816 B) one message from the server */

int ConnHandle(RtConnection *c, RtStream *s, int kind, u8 *data, u32 length)
{
    int rc = 1;
    int crypted = (kind >> 7) & 1;
    u32 key = 0;
    u16 peer;
    u16 index;

    kind &= 0x7f;
    if (ConnIsValid(c) != 1 || StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (s->active != 1) return NET_ERR_ARG;
    if (c->index != s->connection) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (crypted && length != 0) {
        UnpackInt(data, &key);
        data += 4;
        if (dmeGetCryptMode() != 1) return NET_ERR_CRYPT;
        if (key == 0) return NET_ERR_NO_KEY;
        if (kind == 3 || kind == 27) {
            peer = 0;
            UnpackShort(data, &peer);
            peer = PEER_ALL;
            cryptDecrypt(c->index, PEER_ALL, key, data + 2, length - 2);
        } else cryptDecrypt(c->index, PEER_ALL, key, data, length);
    }
    switch (kind) {
    case 26:
        rc = OnReady(c, kind, data, length);
        break;
    case 6:
    case 7:
        rc = OnConnectReply(c, kind, data, length);
        if (rc == NET_ERR_VERSION) {
            rc = ConnSetState(c, CONN_LOST);
            if (rc != 0) return rc;
            if (c->onConnect != 0) {
                index = c->index;
                c->onConnect(index, 0, 0, 0, 3);
                if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
            }
            rc = 0;
        }
        break;
    case 24:
        rc = OnSecondStream(c, kind, data, length);
        break;
    case 25:
        if (c->state == CONN_CONNECTING) rc = OnSecondReply(c, kind, data, length);
        break;
    case 8:
    case 9:
        rc = OnPeer(c, kind, data, length);
        break;
    case 2:
    case 3:
    case 10:
        if (c->state == CONN_CONNECTED) rc = OnData(c, kind, data, length);
        else rc = 0;
        break;
    case 5:
        rc = 0;
        s->pingsPending--;
        break;
    case 17:
        rc = OnMode(c, kind, data, length);
        break;
    case 19:
    case 27:
        rc = NetOnKey(c, kind, data, length);
        break;
    case 20:
        cryptSetSessionKey(c->index, c->index, data);
        rc = 0;
        break;
    default:
        rc = NET_ERR_STATE;
        break;
    }
    return rc;
}

/* 0x0038b1b8 (824 B) the server accepts (7) or refuses (6) */
int OnConnectReply(RtConnection *c, int kind, u8 *data, u32 length)
{
    int reason = 0;
    u8 ok = 0;
    u8 major, minor, patch;
    u16 clientIndex;
    u8 code;
    u16 count;
    u8 waits;
    u16 index;
    u16 n = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &major) != 0) return NET_ERR_PACK;
    data++;
    n++;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &minor) != 0) return NET_ERR_PACK;
    data++;
    n++;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &patch) != 0) return NET_ERR_PACK;
    data++;
    n++;
    rc = CheckVersion(c->type, major, minor, patch, &ok);
    if (rc != 0) return rc;
    if (ok != 1) return NET_ERR_VERSION;
    if (kind == 7) {
        if (n + 1 >= length) return NET_ERR_SHORT;
        if (UnpackShort(data, &clientIndex) != 0) return NET_ERR_PACK;
        data += 2;
        n += 2;
    } else if (kind == 6) {
        if (n >= length) return NET_ERR_SHORT;
        if (UnpackByte(data, &code) != 0) return NET_ERR_PACK;
        rc = ReasonOf(&reason, code);
        if (rc != 0) return rc;
        data++;
        n++;
    } else return NET_ERR_SHORT;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(data, &count) != 0) return NET_ERR_PACK;
    data += 2;
    n += 2;
    if (n + 16 > length) return NET_ERR_SHORT;
    memcpy(c->ip, data, 16);
    if (kind == 7) {
        c->clientIndex = clientIndex;
        c->clientCount = count;
        cryptSetSelf(c->index, clientIndex);
        if (c->type == 0) {
            waits = 1;
            rc = VersionWaits(major, minor, patch, &waits);
            if (rc != 0) return rc;
            if (waits == 1) {
                rc = ConnSetState(c, CONN_READY);
                if (rc != 0) return rc;
            } else {
                rc = OnReady(c, 26, (u8 *)&count, 2);
                if (rc != 0) return rc;
            }
        } else if (c->type == 1) {
            rc = ConnSetState(c, 5);
            if (rc != 0) return rc;
        } else return NET_ERR_STATE;
    } else {
        rc = ConnSetState(c, CONN_LOST);
        if (rc != 0) return rc;
        if (c->onConnect != 0) {
            index = c->index;
            c->onConnect(index, 0, 0, count, reason);
            if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
        }
    }
    return 0;
}

/* 0x0038b4f0 (552 B) the server knows the second stream */
int OnSecondReply(RtConnection *c, int kind, u8 *data, u32 length)
{
    u8 ok = 0;
    u8 major, minor, patch;
    u16 clientIndex;
    u16 n = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (kind != 25) return NET_ERR_ARG;
    if (c->state != CONN_CONNECTING) return NET_ERR_SHORT;
    if (c->type != 1) return NET_ERR_SHORT;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &major) != 0) return NET_ERR_PACK;
    data++;
    n++;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &minor) != 0) return NET_ERR_PACK;
    data++;
    n++;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &patch) != 0) return NET_ERR_PACK;
    data++;
    n++;
    rc = CheckVersion(c->type, major, minor, patch, &ok);
    if (rc != 0) return rc;
    if (ok != 1) return NET_ERR_VERSION;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(data, &clientIndex) != 0) return NET_ERR_PACK;
    data += 2;
    n += 2;
    if (clientIndex != c->clientIndex) return NET_ERR_SHORT;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(data, &c->clientCount) != 0) return NET_ERR_PACK;
    data += 2;
    n += 2;
    if (n + 16 > length) return NET_ERR_SHORT;
    memcpy(c->ip, data, 16);
    data += 16;
    n += 16;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(data, &c->port) != 0) return NET_ERR_PACK;
    rc = StreamSend(c->main, 23, PEER_ALL, 0, 0, 1);
    if (rc != 0) return rc;
    rc = ConnSetState(c, CONN_READY);
    if (rc != 0) return rc;
    return 0;
}

/* 0x0038b718 (272 B) connected */
int OnReady(RtConnection *c, int kind, u8 *data, u32 length)
{
    u16 count;
    u16 index;
    u16 n = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (kind != 26) return NET_ERR_ARG;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(data, &count) != 0) return NET_ERR_PACK;
    c->clientCount = count;
    rc = ConnSetState(c, CONN_CONNECTED);
    if (rc != 0) return rc;
    if (c->onConnect != 0) {
        index = c->index;
        c->onConnect(index, 1, c->clientIndex, c->clientCount, 0);
        if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
    }
    return 0;
}

/* 0x0038b828 (488 B) another client came (8) or left (9) */
int OnPeer(RtConnection *c, int kind, u8 *data, u32 length)
{
    u8 ip[16];
    u8 key[64];
    u16 peer = 0;
    int joined = 0;
    u16 index;
    u16 n = 0;
    u8 *p = data;

    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (p == 0) return NET_ERR_ARG;
    if (kind == 8) joined = 1;
    else if (kind != 9) return NET_ERR_ARG;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(p, &peer) != 0) return NET_ERR_PACK;
    p += 2;
    n += 2;
    if (joined) {
        if (length - n != 80) return NET_ERR_SHORT;
    } else {
        if (length - n != 16) return NET_ERR_SHORT;
    }
    memcpy(ip, p, 16);
    p += 16;
    n += 16;
    if (joined) {
        memcpy(key, p, 64);
        cryptSetPeerKey(c->index, peer, key);
    }
    if (c->onClientEvent != 0) {
        index = c->index;
        c->onClientEvent(index, peer, ip, joined);
        if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
    }
    return 0;
}

/* 0x0038ba10 (256 B) data from another client (3), from the server (10) */
int OnData(RtConnection *c, int kind, u8 *data, u32 length)
{
    u16 from = 0;
    u16 n = 0;
    u16 index;

    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (kind != 2 && kind != 3 && kind != 10) return NET_ERR_ARG;
    if (kind == 10) from = PEER_ALL;
    else {
        if (n + 1 >= length) return NET_ERR_SHORT;
        if (UnpackShort(data, &from) != 0) return NET_ERR_PACK;
        data += 2;
        n += 2;
    }
    if (c->onReceive != 0) {
        index = c->index;
        c->onReceive(index, from, data, length - n);
        if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
    }
    return 0;
}

/* 0x0038bb10 (224 B) */
int OnMode(RtConnection *c, int kind, u8 *data, u32 length)
{
    int mode = 0;
    u8 code;
    u16 index;
    u16 n = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (n >= length) return NET_ERR_SHORT;
    if (UnpackByte(data, &code) != 0) return NET_ERR_PACK;
    rc = ModeOf(&mode, code);
    if (rc != 0) return rc;
    if (c->onDisconnect != 0) {
        index = c->index;
        c->onDisconnect(index, mode);
        if (NetIsValid(index) == 0) return NET_ERR_CONNECTION;
    }
    return 0;
}

/* 0x0038bbf0 (104 B) */
int ConnSendKey(RtConnection *c, u16 peer)
{
    u8 key[64];
    int rc;

    cryptMakeSessionKey((u32 *)key);
    rc = StreamSend(c->main, 27, peer, key, 64, 1);
    if (rc != 0) return rc;
    cryptSetPeerSessionKey(c->index, peer, key);
    return 0;
}

/* 0x0038bc58 (232 B) */

int NetOnKey(RtConnection *c, int kind, u8 *data, u32 length)
{
    u16 peer = PEER_ALL;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (c == 0) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (kind == 27) {
        UnpackShort(data, &peer);
        data += 2;
        length -= 2;
    }
    if (length != 64) return NET_ERR_ARG;
    cryptSetPeerSessionKey(c->index, peer, data);
    if (c->state == 3) {
        rc = StreamSendConnect(c->type, c->main, c->params.context, c->params.loginData, c->params.loginSize);
        if (rc != 0) return rc;
        rc = ConnSetState(c, 4);
        if (rc != 0) return rc;
    }
    return 0;
}

/* 0x0038bd40 (288 B) where the second stream goes */
int OnSecondStream(RtConnection *c, int kind, u8 *data, u32 length)
{
    RtStream *s;
    u16 n = 0;
    u8 *p;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (ConnIsValid(c) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (c->type != 1) return NET_ERR_SHORT;
    s = c->streams[1];
    if (s == 0) return NET_ERR_NULL;
    if (n + 16 > length) return NET_ERR_SHORT;
    memcpy(s->ip, data, 16);
    p = data + 16;
    n += 16;
    if (n + 1 >= length) return NET_ERR_SHORT;
    if (UnpackShort(p, &s->port) != 0) return NET_ERR_PACK;
    if (s->port == 0) return NET_ERR_SHORT;
    s->active = 1;
    rc = StreamSendClock(c, s);
    if (rc != 0) return rc;
    rc = ConnSetState(c, CONN_CONNECTING);
    if (rc != 0) return rc;
    return 0;
}

/* 0x0038be60 (144 B) */
int WriteHeader(u8 *out, RtHeader *h, u16 *size)
{
    if (out == 0) return NET_ERR_ARG;
    if (h == 0) return NET_ERR_ARG;
    if (size == 0) return NET_ERR_ARG;
    *size = 0;
    if (PackByte(out, h->kind) != 0) return NET_ERR_PACK;
    *size += 1;
    if (PackShort(out + 1, h->length) != 0) return NET_ERR_PACK;
    *size += 2;
    return 0;
}

/* 0x0038bef0 (144 B) */
int ReadHeader(u8 *in, RtHeader *h, u16 *size)
{
    if (in == 0) return NET_ERR_ARG;
    if (h == 0) return NET_ERR_ARG;
    if (size == 0) return NET_ERR_ARG;
    *size = 0;
    if (UnpackByte(in, &h->kind) != 0) return NET_ERR_PACK;
    *size += 1;
    if (UnpackShort(in + 1, &h->length) != 0) return NET_ERR_PACK;
    *size += 2;
    return 0;
}

/* 0x0038bf80 (240 B) send now, for at most timeout ms */
int StreamFlush(RtStream *s, u8 *data, u32 n, u32 timeout)
{
    NetTime start;
    u32 elapsed = 0;
    u16 sent = 0;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (timeStart(&start) != 0) return NET_ERR_TIMER;
    do {
        rc = StreamWrite(s, data, n, &sent);
        if (rc != 0) return rc;
        n -= sent;
        data += sent;
        if (timeElapsed(&start, &elapsed) != 0) return NET_ERR_TIMER;
        if (elapsed > timeout) return 13;
    } while (n != 0);
    return 0;
}

/* 0x0038c070 (400 B) send what the buffer holds, as far as the socket takes it */
int StreamTransmit(RtStream *s)
{
    u8 *p = 0;
    u32 used = 0;
    u16 sent = 0;
    u8 split;
    Ring *r;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    r = &s->tx;
    if (RING_OK(r) != 1) return NET_ERR_ARG;
    if (ringGetUsedRun(r, &used) != 0) return NET_ERR_BUFFER;
    if (used != 0) {
        if (s->kind == 1) {
            split = 1;
            if (ringIsWrapped(r, &split) != 0) return NET_ERR_BUFFER;
            if (split == 1) {
                if (ringAlignWith(r, 1, g_dme_scratch) != 0) return NET_ERR_BUFFER;
                if (ringGetUsedRun(r, &used) != 0) return NET_ERR_BUFFER;
            }
        }
        do {
            if (ringGetReadPointer(r, &p) != 0) return NET_ERR_BUFFER;
            sent = 0;
            rc = StreamWrite(s, p, used, &sent);
            if (rc != 0) return rc;
            if (sent != 0) {
                if (timeStart(&s->lastSend) != 0) return NET_ERR_TIMER;
            }
            if (ringSkip(r, sent) != 0) return NET_ERR_BUFFER;
            if (ringGetUsedRun(r, &used) != 0) return NET_ERR_BUFFER;
        } while (used != 0 && sent != 0);
    }
    return 0;
}

/* 0x0038c200 (536 B) read what the socket has */

int StreamReceive(RtStream *s)
{
    u8 *p = 0;
    u32 room = 0;
    u16 n = 0;
    u16 want;
    Ring *r;
    int more;
    int rc;

    if (g_dme_init != 1) return NET_ERR_NOT_INIT;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (s->active != 1) return NET_ERR_ARG;
    r = &s->rx;
    if (RING_OK(r) != 1) return NET_ERR_ARG;
    if (ringAlignWith(r, 0, 0) != 0) return NET_ERR_BUFFER;
    if (ringGetFreeRun(r, &room) != 0) return NET_ERR_BUFFER;
    if (room != 0) do {
        n = 0;
        more = 0;
        if (ringGetWritePointer(r, &p) != 0) return NET_ERR_BUFFER;
        if (s->kind == 0) {
            if (room > 4096) want = 4096;
            else want = room;
            rc = InetError(netRecv(s->socket, p, want, &n));
            if (rc != 0) return rc;
            if (n == want) more = 1;
        } else if (s->kind == 1) {
            char ip[16];
            u16 port;

            if (room >= 584) {
                rc = InetError(netRecvFrom(s->socket, ip, &port, p, 584, &n));
                if (rc != 0) return rc;
                if (n != 0) {
                    if (port != s->port || strcmp(ip, s->ip) != 0) n = 0;
                    more = 1;
                }
            }
        } else return NET_ERR_STATE;
        if (n != 0) {
            if (timeStart(&s->lastReceive) != 0) return NET_ERR_TIMER;
            if (ringAdvance(r, n) != 0) return NET_ERR_BUFFER;
        }
        if (ringGetFreeRun(r, &room) != 0) return NET_ERR_BUFFER;
    } while (room != 0 && more == 1);
    return 0;
}

/* 0x0038c418 (176 B) is it a message which a client may send? */
int CheckMessageType(int type)
{
    if (type == 2 || type == 11 || type == 5 || type == 14 || type == 15 || type == 16 || type == 0 || type == 21 || type == 22 ||
        type == 23 || type == 13 || type == 18 || type == 27 || type == 3) return 1;
    return 0;
}

/* 0x0038c4c8 (40 B) */
int ConnSetState(RtConnection *c, u32 state)
{
    if (c == 0) return NET_ERR_ARG;
    if (state >= 12) return NET_ERR_NOT_CONNECTED;
    c->state = state;
    return 0;
}

/* 0x0038c4f0 (104 B) */
int StateIsOpen(int state)
{
    if (state == 2 || state == 4 || state == 3 || state == 5 || state == 6 || state == 7 || state == 9 || state == 10) return 1;
    return 0;
}

/* 0x0038c558 (16 B) */
int InetError(int rc)
{
    return rc == 0 ? 0 : 6;
}

/* 0x0038c568 (184 B) why the server refused */
int ReasonOf(int *reason, u8 code)
{
    if (reason == 0) return NET_ERR_ARG;
    switch (code) {
    case 0: *reason = 2; break;
    case 1: *reason = 4; break;
    case 2: *reason = 5; break;
    case 3: *reason = 6; break;
    case 4: *reason = 7; break;
    case 5: *reason = 8; break;
    case 6: *reason = 9; break;
    default: return NET_ERR_SHORT;
    }
    return 0;
}

/* 0x0038c620 (144 B) */
int ModeOf(int *mode, u8 code)
{
    if (mode == 0) return NET_ERR_ARG;
    switch (code) {
    case 0: *mode = 0; break;
    case 1: *mode = 1; break;
    case 2: *mode = 2; break;
    case 3: *mode = 3; break;
    case 4: *mode = 4; break;
    default: return NET_ERR_SHORT;
    }
    return 0;
}

/* 0x0038c6b0 (144 B) let the scratch buffer have at least size bytes */
int ScratchReserve(u32 size)
{
    if (size == 0) return NET_ERR_ARG;
    if (g_dme_scratch_size < size) {
        if (g_dme_scratch != 0) memFree(&g_dme_scratch);
        if (memAllocClear(&g_dme_scratch, size) != 0) return NET_ERR_MEMORY;
        g_dme_scratch_size = size;
    }
    return 0;
}

/* 0x0038c740 (32 B) */
int NetGetSession(RtSession **out)
{
    if (out == 0) return NET_ERR_ARG;
    *out = &g_session;
    return 0;
}

/* 0x0038c760 (616 B) make a packet of the waiting messages, encrypted when there is a key */
int StreamSendBatch(RtStream *s)
{
    RtHeader h;
    u32 key = 0;
    u8 *start = 0;
    u16 headerSize;
    Ring *r;
    RtBatch *b;
    NetTime *time;
    u8 *p;
    u32 length, total, padded;
    int kind;
    int crypted;
    int rc;

    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    r = &s->tx;
    if (r == 0) return NET_ERR_NULL;
    b = &s->batch;
    if (b == 0) return NET_ERR_NULL;
    time = &s->lastSend;
    kind = b->type & 0x7f;
    length = b->length;
    if (time == 0) return NET_ERR_NULL;
    if (b->count == 0) return 0;
    if (length + 72 > 584) return NET_ERR_ARG;
    if (StreamReserve(s, length + 72) != 0) return NET_ERR_MEMORY;
    rc = CryptKeyOf(s->connection, &key);
    if (rc != 0) return rc;
    crypted = key != 0;
    if (crypted == 1) {
        if (dmeGetCryptMode() != 1) return NET_ERR_NO_KEY;
    }
    if (ringGetWritePointer(r, &start) != 0) return NET_ERR_BUFFER;
    p = start;
    total = 0;
    if (crypted && length != 0) p += 7;
    else p += 3;
    if (kind == 3 || kind == 27) {
        if (PackShort(p, b->peer) != 0) return NET_ERR_PACK;
        p += 2;
        total = 2;
    }
    if (length != 0) {
        memcpy(p, b->data, length);
        if (crypted == 1) {
            if ((key & 0xe0000000) == 0xe0000000) {
                padded = (length + 63) & 0xffc0;
                if (length < padded) {
                    memset(p + length, 0, padded - length);
                    length = padded;
                }
            }
            key = cryptEncrypt(s->connection, PEER_ALL, p, length);
        }
        p += length;
        total += length;
    }
    h.kind = kind;
    if (crypted) h.kind |= 0x80;
    h.length = total;
    rc = WriteHeader(start, &h, &headerSize);
    if (rc != 0) return rc;
    if (crypted == 1 && length != 0) PackInt(start + 3, key);
    if (ringAdvance(r, p - start) != 0) return NET_ERR_BUFFER;
    if ((u32)(p - start) > 584) return NET_ERR_ARG;
    b->length = 0;
    b->count = 0;
    return 0;
}

/* 0x0038c9c8 (240 B) how many whole messages fit in max bytes */
int PacketFit(u8 *data, u32 size, u32 max, u32 *fit)
{
    RtHeader h;
    u16 headerSize = 0;
    u16 n;
    u8 *end;
    int rc;

    if (fit == 0) return NET_ERR_ARG;
    *fit = 0;
    if (data == 0) return NET_ERR_ARG;
    if (size <= max) {
        *fit = size;
        return 0;
    }
    end = data + size;
    while (data < end) {
        rc = ReadHeader(data, &h, &headerSize);
        if (rc != 0) return rc;
        n = headerSize + h.length;
        if (h.length != 0 && (h.kind & 0x80)) n += 4;
        if (*fit + n > max) return 0;
        data += n;
        *fit += n;
    }
    return 0;
}

/* 0x0038cab8 (264 B) */
int StreamWrite(RtStream *s, void *data, u32 n, u16 *sent)
{
    u32 size = 0;
    int rc;

    if (sent == 0) return NET_ERR_ARG;
    *sent = 0;
    if (StreamIsValid(s) != 1) return NET_ERR_ARG;
    if (data == 0) return NET_ERR_ARG;
    if (s->kind == 0) {
        size = n;
        if (n > 4096) size = 4096;
        rc = InetError(netSend(s->socket, data, size, sent));
        if (rc != 0) return rc;
    } else if (s->kind == 1) {
        rc = PacketFit(data, n, 584, &size);
        if (rc != 0) return rc;
        if (size != 0) {
            rc = InetError(netSendTo(s->socket, s->ip, s->port, data, size, sent));
            if (rc != 0) return rc;
        }
    } else return NET_ERR_STATE;
    return 0;
}

/* 0x0038cbc0 (72 B) */
int CryptKeyOf(u16 connection, u32 *key)
{
    if (key == 0) return NET_ERR_ARG;
    *key = cryptEncrypt(connection, PEER_ALL, 0, 0);
    return 0;
}

/* 0x0038cc08 (88 B) */
int CryptTypeOf(u16 connection, u8 *type)
{
    u32 key = 0;
    int rc;

    if (type == 0) return NET_ERR_ARG;
    *type = 0;
    rc = CryptKeyOf(connection, &key);
    if (rc != 0) return rc;
    if (key != 0) *type = 1;
    return 0;
}

/* 0x0038cc60 (96 B) can we talk to a server of this version? */
int CheckVersion(u32 type, u8 major, u8 minor, u8 patch, u8 *ok)
{
    if (ok == 0) return NET_ERR_ARG;
    *ok = 0;
    if (type >= 2) return NET_ERR_ARG;
    if (type == 0) {
        if (major != 0 && minor >= 6) *ok = 1;
    } else {
        if (major != 0 && minor >= 7) *ok = 1;
    }
    return 0;
}

/* 0x0038ccc0 (96 B) */
int VersionOf(u32 type, u8 *major, u8 *minor, u8 *patch)
{
    if (type >= 2) return NET_ERR_ARG;
    if (major == 0) return NET_ERR_ARG;
    if (minor == 0) return NET_ERR_ARG;
    if (patch == 0) return NET_ERR_ARG;
    *major = 1;
    *minor = 7;
    *patch = 4;
    if (type == 0) {
        *minor = 6;
        *patch = 66;
    }
    return 0;
}

/* 0x0038cd20 (48 B) does the server send message 26 itself? */
int VersionWaits(u8 major, u8 minor, u8 patch, u8 *waits)
{
    if (waits == 0) return NET_ERR_ARG;
    *waits = 1;
    if (minor == 6) *waits = 0;
    return 0;
}
