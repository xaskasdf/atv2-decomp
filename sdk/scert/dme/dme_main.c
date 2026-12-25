// cc: 2.96 -O2 -G0 -nostdinc -Iinclude/gcc -Inewlib/include
/* "dme" library, main file: connections, clients, messages out, shared objects, streams. Names are ours, from what the code does.

   WHERE THE DECLARATIONS STAND AND WHICH HEADERS ARE INCLUDED WAS CHOSEN; it is not known to be the original's. The compiler (cc1 2.96)
   reads a field which it never cleared when it makes a local variable whose address is taken, so the code of some 20 functions here depends
   on what its collected memory held before: on the headers, on the order of the declarations, on the names of the files. The C library's
   headers are newlib's real ones; the code does not need all of them. Every declaration is real and every body is the same in any order.
   After ANY change above a function (a type, a name, a header, the order of the -I) count again. */
#include "../inc/clib.h"
#include <math.h>
#include <ctype.h>
#include <time.h>
#include <signal.h>
#include <locale.h>
#include <malloc.h>
#include <setjmp.h>
#include "../inc/inet.h"
#include "../inc/comm.h"
#include "../inc/dme.h"
#include "../inc/crypt.h"

#define SQUARE(x) ((x) * (x))

/* DME: which client owns which objects, who is the master, clients which come and go, and small services of the RT library. */

/* the objects and pool items which a client may use */

NatAnswer g_natAnswer; /* 0x0050c218 */
NatCallback g_natCallback; /* 0x0050c250 */
AddressPair g_localAddress; /* 0x00511a08 */
void NatResult(char *ip, u16 port, int error);
int CheckRtError(int err, int other);
void SetClientIp(u32 conn, u32 index, u8 path, char *ip);
void SetClientPort(u32 conn, u32 index, u8 path, u16 port);

/* 0x00395ec0 (360 B) the NAT server's answer: our address as seen from outside */
void NatResult(char *ip, u16 port, int error)
{
    Connection *c = 0;

    if (error == 0) {
        g_localAddress.a[0].port = port;
        strncpy(g_localAddress.a[0].ip, ip, 16);
        if (GetConnection(0, &c)) return;
        if (c && c->myIndex < MAX_CLIENTS) {
            SetClientIp(0, c->myIndex, 0, ip);
            SetClientPort(0, c->myIndex, 0, port);
        }
    }
    g_natAnswer.ok = 1;
    g_natAnswer.error = CheckRtError(error, 30);
    g_natAnswer.address = g_localAddress;
    g_natCallback(&g_natAnswer);
}

/* 0x00396028 (32 B) */
u16 GetConnectionHandle(int conn)
{
    if (conn < 5) return conn - 1;
    return conn;
}

u32 HandleToConnection(u16 handle);

/* 0x00396048 (16 B) */
u32 HandleToConnection(u16 handle)
{
    return handle < 5 ? handle + 1 : handle;
}

extern int g_sendBufferSize; /* 0x0041d314 */
extern int g_receiveBufferSize; /* 0x0041d318 */
int SetBufferSizes(int sendSize, int receiveSize);

/* 0x00396058 (24 B) */
int SetBufferSizes(int sendSize, int receiveSize)
{
    g_sendBufferSize = sendSize;
    g_receiveBufferSize = receiveSize;
    return 0;
}

extern u32 g_objectConnection; /* 0x0041d2e8 */
void FindSender(int *conn, int *index, char *ip, u16 port);

/* 0x00396070 (1064 B) the client with an address: first in the connection of the objects, then in the others */
void FindSender(int *conn, int *index, char *ip, u16 port)
{
    Connection *c = 0;
    int k;
    int i;
    u8 path;

    *index = 256;
    k = g_objectConnection;
    if (k < MAX_CONNECTIONS) {
        if (GetConnection(k, &c)) return;
        if (!c) return;
        for (i = 0; i < MAX_CLIENTS; i++) {
            path = GetClientPath(k, i);
            if (path == 3) continue;
            if (path == 2) {
                if (GetClientAddressKind(k, i, 1) && !strcmp(ip, GetClientIp(k, i, 1)) && port == GetClientPort(k, i, 1)) {
                    *conn = k;
                    *index = i;
                    return;
                }
                if (GetClientAddressKind(k, i, 0) && !strcmp(ip, GetClientIp(k, i, 0)) && port == GetClientPort(k, i, 0)) {
                    *conn = k;
                    *index = i;
                    return;
                }
            } else {
                if (GetClientAddressKind(k, i, path) && !strcmp(ip, GetClientIp(k, i, path)) &&
                    port == GetClientPort(k, i, path)) {
                    *conn = k;
                    *index = i;
                    return;
                }
                if (path == 1) path = 0;
                else if (path == 0) path = 1;
                if (GetClientAddressKind(k, i, path) && !strcmp(ip, GetClientIp(k, i, path)) &&
                    port == GetClientPort(k, i, path)) {
                    *conn = k;
                    *index = i;
                }
            }
        }
    }
    if (*index == 256) {
        for (k = 0; k < MAX_CONNECTIONS; k++) {
            if (GetConnection(k, &c)) return;
            if (!c) continue;
            if (k == g_objectConnection) continue;
            for (i = 0; i < MAX_CLIENTS; i++) {
                path = GetClientPath(k, i);
                if (path == 3) continue;
                if (path == 2) {
                    if (GetClientAddressKind(k, i, 1) && !strcmp(ip, GetClientIp(k, i, 1)) &&
                        port == GetClientPort(k, i, 1)) {
                        *conn = k;
                        *index = i;
                        return;
                    }
                    if (GetClientAddressKind(k, i, 0) && !strcmp(ip, GetClientIp(k, i, 0)) &&
                        port == GetClientPort(k, i, 0)) {
                        *conn = k;
                        *index = i;
                        return;
                    }
                } else {
                    if (GetClientAddressKind(k, i, path) && !strcmp(ip, GetClientIp(k, i, path)) &&
                        port == GetClientPort(k, i, path)) {
                        *conn = k;
                        *index = i;
                        return;
                    }
                    if (path == 1) path = 0;
                else if (path == 0) path = 1;
                    if (GetClientAddressKind(k, i, path) && !strcmp(ip, GetClientIp(k, i, path)) &&
                        port == GetClientPort(k, i, path)) {
                        *conn = k;
                        *index = i;
                    }
                }
            }
        }
    }
}

int GetMedianTime(u32 *out, u32 index);
int GetBlock(u32 index, TimeBlock **out);

/* 0x00396498 (216 B) the middle one of the last 100 times */
int GetMedianTime(u32 *out, u32 index)
{
    u32 a[100];
    TimeBlock *b = 0;
    int i, j;
    u32 t;
    int err;

    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    err = GetBlock(index, &b);
    if (err) return err;
    if (!b) return DME_ERR_NO_MEMORY;
    for (i = 0; i < 100; i++) a[i] = b->times[i];
    for (i = 99; i > 0; i--) {
        for (j = 0; j < i; j++) {
            if (a[j] > a[j + 1]) {
                t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
            }
        }
    }
    *out = a[50];
    return 0;
}

int GetShortTime(u32 *out, u32 index);

/* 0x00396570 (288 B) a time below which only one of 20 lies */
int GetShortTime(u32 *out, u32 index)
{
    u32 a[100];
    TimeBlock *b = 0;
    int i, j;
    u32 t;
    int k;
    int err;

    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    err = GetBlock(index, &b);
    if (err) return err;
    if (!b) return DME_ERR_NO_MEMORY;
    for (i = 0; i < 100; i++) a[i] = b->times[i];
    for (i = b->count - 1; i > 0; i--) {
        for (j = 0; j < i; j++) {
            if (a[j] > a[j + 1]) {
                t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
            }
        }
    }
    k = b->count / 20;
    if (k <= 0) k = 1;
    *out = a[k];
    return 0;
}

extern int RtGetUsage(u16 connection, u32 *send_used, u32 *recv_used, u32 *send_percent, u32 *recv_percent); /* 0x00386e20 */
extern int RtGetDirectUsage(u32 *send_used, u32 *recv_used, u32 *send_size, u32 *recv_size); /* 0x00386ef0 */
int GetUsage(int conn, int *a, int *b, int *c, int *d);

/* 0x00396690 (248 B) */
int GetUsage(int conn, int *a, int *b, int *c, int *d)
{
    int va, vb, vc, vd;
    int err;

    if (conn == 0xffff || conn == 0) {
        err = CheckRtError(RtGetDirectUsage(&va, &vb, &vc, &vd), 24);
        if (err) return err;
    } else {
        err = CheckRtError(RtGetUsage(GetConnectionHandle(conn), &va, &vb, &vc, &vd), 24);
        if (err) return err;
    }
    if (a) *a = va;
    if (b) *b = vb;
    if (c) *c = vc;
    if (b) *d = vd;                                         /* `d` was meant */
    return 0;
}

extern int RtSetFlushInterval(u16 connection, u32 ms); /* 0x00387350 */
extern int RtSetMode(u16 connection, int mode); /* 0x003873f0 */
extern int RtSetDirectInterval(int ms); /* 0x00387490 */
int SetSendMode(int conn, int interval, int mode);

/* 0x00396788 (200 B) */
int SetSendMode(int conn, int interval, int mode)
{
    int err;

    if (conn == 0xffff || conn == 0) {
        err = CheckRtError(RtSetDirectInterval(interval), 24);
        if (err) return err;
    } else {
        err = CheckRtError(RtSetFlushInterval(GetConnectionHandle(conn), interval), 24);
        if (err) return err;
        err = CheckRtError(RtSetMode(GetConnectionHandle(conn), mode), 24);
        if (err) return err;
    }
    return 0;
}

extern int RtGetStats(int which, NetStats *stats); /* 0x003872b0 */
int GetRates(Rates *out);

/* 0x00396850 (136 B) */
int GetRates(Rates *out)
{
    NetStats s;
    int err;

    if (!out) return DME_ERR_BAD_ARG;
    err = CheckRtError(RtGetStats(0, &s), 24);
    if (err) return err;
    out->v[2] = s.sentBytes.rate;
    out->v[3] = s.sentBytes.peak;
    out->v[0] = s.sends.rate;
    out->v[1] = s.sends.peak;
    out->v[6] = s.receivedBytes.rate;
    out->v[7] = s.receivedBytes.peak;
    out->v[4] = s.receives.rate;
    out->v[5] = s.receives.peak;
    return 0;
}

extern int g_msgStatus; /* 0x005255d4 */
void SendStatus(u32 conn, int target);
int SendToAllPeers(u8 toSelf, u8 force, char flags, u32 conn, u32 msgClass, u32 msgType, int len, void *data);
int GetClientStatus(u32 conn, u32 index, u8 *out);

/* 0x003968d8 (200 B) */
void SendStatus(u32 conn, int target)
{
    Connection *c = 0;
    u8 status[1];

    if (conn >= MAX_CONNECTIONS) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (GetClientStatus(conn, c->myIndex, status)) return;
    if (conn == 0 && target == -1) SendToAllPeers(0, 1, 80, 0, 0, g_msgStatus, 1, status);
    else SendDmeMessage(80, conn, target, g_msgStatus, 1, status);
}

extern int g_dmeInitialized; /* 0x0041d2f0 */
int GetMyIndex(int *out, u32 conn);

/* 0x003969a0 (120 B) */
int GetMyIndex(int *out, u32 conn)
{
    Connection *c = 0;
    int err;

    if (!g_dmeInitialized) return 17;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    *out = 256;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (c) *out = c->myIndex;
    return err;
}

int g_master; /* 0x00511a38 */
int GetCurrentMaster(int conn, int *out);

/* 0x00396a18 (136 B) */
int GetCurrentMaster(int conn, int *out)
{
    Connection *c = 0;
    int err;

    if (conn) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    *out = 256;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return err;
    if (c->state == 1 && c->myIndex < MAX_CLIENTS) *out = g_master;
    else return 1;
    return 0;
}

extern MasterCallback g_onNewMaster; /* 0x0041d304 */
int SetOnNewMaster(void *callback);

/* 0x00396aa0 (16 B) */
int SetOnNewMaster(void *callback)
{
    g_onNewMaster = callback;
    return 0;
}

int GetContext(void);

/* 0x00396ab0 (88 B) */
int GetContext(void)
{
    if (g_objectConnection < MAX_CONNECTIONS) {
        Connection *c = 0;

        if (GetConnection(g_objectConnection, &c)) return -1;
        if (c) return c->context;
    }
    return -1;
}

u32 g_time; /* 0x00511a3c */

/* 0x00396b08 (16 B) */
void SetTime(int value)
{
    g_time = value;
}

extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */

/* 0x00396b18 (64 B) */
void *RtMalloc(u32 size)
{
    void *p = 0;

    if (memAllocClear(&p, size)) printf("rt_memory_allocate failed \n");
    return p;
}

extern int memFree(void *p); /* 0x0037cd98 */

/* 0x00396b58 (72 B) */
void RtFree(void *pointer)
{
    if (*(void **)pointer) {
        if (memFree(pointer)) printf("rt_memory_free failed \n");
    }
}

extern int RtRandomStart(void); /* 0x0037cf40 */
int StartRandom(void);

/* 0x00396ba0 (40 B) */
int StartRandom(void)
{
    return RtRandomStart() ? DME_ERR_NO_MEMORY : 0;
}

/* 0x00396bc8 (192 B) */
int StringToIp(u8 *out, char *text)
{
    char buffer[16];
    char *p = buffer;
    char *dot;
    int i;

    if (text && out) {
        strncpy(buffer, text, 16);
        if (!strlen(buffer)) return DME_ERR_BAD_ARG;
        for (i = 0; i < 3; i++) {
            dot = strstr(p, ".");
            if (!dot) return 10;
            *dot = 0;
            out[i] = atoi(p);
            p = dot + 1;
        }
        out[3] = atoi(p);
        return 0;
    }
    return 10;
}

/* 0x00396c88 (72 B) */
int IpToString(char *out, u8 *ip)
{
    if (out && ip) {
        sprintf(out, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
        return 0;
    }
    return 10;
}

/* 0x00396cd0 (96 B) */
int GetOutsideIp(char *out)
{
    if (!out) return DME_ERR_BAD_ARG;
    memset(out, 0, 16);
    if (!g_dmeInitialized) return 17;
    strncpy(out, g_localAddress.a[0].ip, 16);
    return 0;
}

int GetIpOfClient(char *out, u32 conn, u32 index);

/* 0x00396d30 (296 B) */
int GetIpOfClient(char *out, u32 conn, u32 index)
{
    Connection *c = 0;
    Client *cl = 0;
    u8 path;
    char *ip;
    int err;

    if (!out) return DME_ERR_BAD_ARG;
    memset(out, 0, 16);
    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return 15;
    err = GetClient(conn, index, &cl);
    if (err) return err;
    if (!cl) return DME_ERR_NOT_READY;
    if (!cl->active) return DME_ERR_NOT_READY;
    path = GetClientPath(conn, index);
    if (path >= 2) return DME_ERR_NOT_READY;
    ip = GetClientIp(conn, index, path);
    if (!ip) return 0;
    if (!strlen(ip)) return 0;
    if (strlen(ip) >= 16) return 30;
    strncpy(out, ip, 16);
    return 0;
}

extern int timeStart(NetTime *t); /* 0x0037f020 */
extern int timeNow(NetTime *t); /* 0x0037f038 */
extern int cryptGetDefaultKey(int which, Key512 *key); /* 0x00384cb4 */
u16 g_dmePort; /* 0x00511a40 */
extern int g_msgKey; /* 0x005255c4 */
extern void SendState(u32 conn, int target); /* 0x00395c40 */
void SetClientAddressKind(u32 conn, u32 index, u8 path, u8 kind);

/* 0x00396e58 (784 B) a client is there: tell the game, send it our key and our state */
void ClientJoined(u32 conn, u32 index, char *ip)
{
    KeyMessage msg;
    Connection *c = 0;
    Client *cl = 0;
    int master = 256;
    TimeBlock *block;
    u8 path;
    char *text;

    if (index >= MAX_CLIENTS) return;
    if (conn >= MAX_CONNECTIONS) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (CreateClient(conn, index, &cl)) return;
    if (!cl) return;
    path = GetClientPath(conn, index);
    if (cl->active == 1) {
        SendState(conn, index);
        return;
    }
    if (!GetClientAddressKind(conn, index, 1) && !GetClientAddressKind(conn, index, 0)) {
        SetClientAddressKind(conn, index, 1, 2);
        SetClientAddressKind(conn, index, 0, 1);
        SetClientIp(conn, index, 1, ip);
        SetClientIp(conn, index, 0, ip);
        SetClientPort(conn, index, 1, g_dmePort);
        SetClientPort(conn, index, 0, g_dmePort);
        SetClientPath(conn, index, 1);
    }
    cl->active = 1;
    timeStart(&cl->lastTime);
    if (c->onJoin) {
        if (GetClient(conn, c->myIndex, &cl)) return;
        if (!cl) return;
        if (cl->active) c->onJoin(conn, index, GetClientIp(conn, index, path));
    }
    if (c->state != 1) return;
    msg.index = ClientIndexByte(c->myIndex);
    text = GetClientIp(conn, msg.index, path);
    if (text && strlen(text)) StringToIp(msg.ip, text);
    else memset(msg.ip, 0, 4);
    msg.conn = conn;
    cryptGetDefaultKey(0, (Key512 *)msg.key);
    SendDmeMessage(80, conn, index, g_msgKey, sizeof(msg), &msg);
    SendStatus(conn, index);
    SendState(conn, index);
    GetMaster(&master, conn);
    if (conn == 0 && c->myIndex == master) {
        block = 0;
        GetBlock(index, &block);
        if (block) timeNow(&block->timer);
    }
}

void ResetClient(u32 conn, u32 index);

/* 0x00397168 (160 B) clears a client's record and marks it new */
void ResetClient(u32 conn, u32 index)
{
    Connection *c = 0;
    Client *cl = 0;

    if (conn < MAX_CONNECTIONS && index < MAX_CLIENTS) {
        if (GetConnection(conn, &c) == 0 && c) {
            if (GetClient(conn, index, &cl) == 0 && cl) {
                memset(cl, 0, sizeof(Client));
                cl->isNew = 1;
            }
        }
    }
}

char g_senderIp[16]; /* 0x00511a48 */

/* 0x00397208 (48 B) address of the sender of the message being handled */
int GetSenderIp(void *out)
{
    if (!out) return DME_ERR_BAD_ARG;
    StringToIp(out, g_senderIp);
    return DME_OK;
}

MsgInfo *g_msgInfo[MAX_MSG_CLASSES][MAX_MSG_TYPES]; /* 0x00511a58 */

/* 0x00397238 (56 B) the registered description of a message, or 0 */
MsgInfo *GetMsgInfo(u32 msgClass, u32 msgType)
{
    if (msgClass >= MAX_MSG_CLASSES) return 0;
    if (msgType >= MAX_MSG_TYPES) return 0;
    return g_msgInfo[msgClass][msgType];
}

Object *g_objects[MAX_OBJECTS]; /* 0x00513258 */

/* 0x00397270 (72 B) object by index */
int GetObject(Object **out, u32 index)
{
    if (!out) return DME_ERR_BAD_ARG;
    if (index < MAX_OBJECTS) {
        *out = g_objects[index];
        return DME_OK;
    }
    *out = 0;
    return DME_ERR_NOT_READY;
}

/* 0x003972b8 (72 B) pool item by index, leaving *out alone when there is none */
int FindPoolItem(PoolItem **out, u32 index)
{
    int err;
    PoolItem *p = 0;

    err = GetPoolItem(index, &p);
    if (err) return err;
    if (p) *out = p;
    return DME_OK;
}

extern PoolItem *g_pool; /* 0x0041d348 */

/* 0x00397300 (208 B) pool item by index; the first call allocates the pool */
int GetPoolItem(u32 index, PoolItem **out)
{
    u32 i;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (index >= 2048) return DME_ERR_NOT_READY;
    if (!g_pool) {
        PoolItem *pool = RtMalloc(2048 * sizeof(PoolItem));

        g_pool = pool;
        if (!pool) return DME_ERR_NO_MEMORY;
        for (i = 0; i < 2048; i++) g_pool[i].used = 0;
    }
    *out = &g_pool[index];
    return DME_OK;
}

extern int timeGetMs(u32 *ms); /* 0x0037ef78 */

/* 0x003973d0 (64 B) */
int GetRtTime(int *out)
{
    int v;

    if (!out) return DME_ERR_BAD_ARG;
    timeGetMs(&v);
    *out = v;
    return DME_OK;
}

/* 0x00397410 (40 B) */
int GetTime(int *out)
{
    if (!out) return DME_ERR_BAD_ARG;
    *out = g_time;
    return DME_OK;
}

/* 0x00397438 (104 B) */
int GetMaster(int *out, u32 conn)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    *out = 256;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    *out = c->master;
    return DME_OK;
}

int GetConnection430(int *out, u32 conn);

/* 0x003974a0 (104 B) */
int GetConnection430(int *out, u32 conn)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    *out = 0xffffff;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    *out = c->state;
    return DME_OK;
}

/* 0x00397508 (160 B) number of active clients of a connection */
int CountClients(int *out, u32 conn)
{
    int err;
    u32 i = 0;
    Connection *c = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    for (; i < MAX_CLIENTS; i++)
        if (c->clients[i] && c->clients[i]->active == 1) ++*out;
    return DME_OK;
}

int GetBuildTime(char *out);

/* 0x003975a8 (304 B) text with the date and time of the build */
int GetBuildTime(char *out)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char name[4];
    const char *date, *time;
    int month;

    if (!out) return DME_ERR_BAD_ARG;
    date = "Oct 29 2002";
    time = "10:12:52";
    sprintf(name, "%.3s", date);
    month = (strstr(months, name) - months) / 3 + 1;
    sprintf(out, "Time of build: %.2d.%.2d.%.4s.%.2s.%.2s.%.2s", month, atoi(date + 4), date + 7, time, time + 3, time + 6);
    return DME_OK;
}

extern char g_version[]; /* 0x0041d320 */
extern char g_versionId[]; /* 0x0041d330 */
int GetVersion(char *out);

/* 0x003976d8 (72 B) */
int GetVersion(char *out)
{
    if (!out) return DME_ERR_BAD_ARG;
    strlen(g_versionId);
    strcpy(out, g_version);
    return DME_OK;
}

int GetConnectionName(char *out, u32 conn);

/* 0x00397720 (128 B) */
int GetConnectionName(char *out, u32 conn)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    memset(out, 0, 16);
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    strncpy(out, c->name, 16);
    return DME_OK;
}

void AddToSet(ClientSet *set, u32 index);

/* 0x003977a0 (96 B) */
void AddToSet(ClientSet *set, u32 index)
{
    if (set && index < MAX_CLIENTS) {
        if ((int)index < set->first) set->first = index;
        if (set->last < (int)index) set->last = index;
        set->bits[(int)index >> 3] |= 1 << (index & 7);
    }
}

extern int FindRange(ObjectRange **out, u32 conn, u32 index); /* 0x00395060 */
void BuildSet(ClientSet *set, u32 conn, int (*filter)(int me, int index));

/* 0x00397800 (296 B) the set of the other clients for which filter() is true */
void BuildSet(ClientSet *set, u32 conn, int (*filter)(int me, int index))
{
    int i, j, err;
    ObjectRange *cl;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return;
    if (!filter) return;
    if (!set) return;
    set->first = 256;
    set->last = -1;
    err = GetConnection(conn, &c);
    if (err) return;
    if (!c) return;
    set->first = c->maxClients;
    {
        char *p = &set->bits[32];
        for (j = 32; j >= 0; j--) *p-- = 0;
    }
    for (i = 0; i < c->maxClients; i++) {
        cl = 0;
        FindRange(&cl, conn, i);
        if (cl && i != c->myIndex && filter(i, c->myIndex)) AddToSet(set, i);
    }
}

extern int RtSendMessage(u16 connection, u16 target, int flags, void *data, u16 length); /* 0x00386ae0 */
int SendPacket(char flags, int conn, int target, u32 len, void *data);

/* 0x00397928 (160 B) sends through the server */
int SendPacket(char flags, int conn, int target, u32 len, void *data)
{
    u16 to = target;
    int err;

    if (target == CLIENT_ALL) to = 0xfffe;
    else if (target == CLIENT_SERVER) to = 0xffff;
    err = RtSendMessage(GetConnectionHandle(conn), to, flags, data, len);
    if (err) {
        printf("SendPacket error sending message, msg error code = %d\n", err);
        return DME_ERR_SEND;
    }
    return DME_OK;
}

extern int RtSendTo(char *ip, u16 port, int flags, void *data, u16 length); /* 0x00386ca0 */
u8 g_udpBuffer[512]; /* 0x0050abf0 */

/* 0x003979c8 (328 B) sends to an address, unless it is our own */
int SendToAddress(int flags, char *ip, u16 port, u32 msgClass, u32 msgType, u32 len, void *data)
{
    int err;

    if (!ip) return DME_ERR_BAD_ARG;
    if (!strlen(ip)) return DME_ERR_BAD_ARG;
    if (!port) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    if (!len) return DME_ERR_BAD_ARG;
    if (len > MAX_PAYLOAD) return DME_ERR_TOO_LONG;
    if (msgClass >= MAX_MSG_CLASSES) return DME_ERR_BAD_ARG;
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (!strcmp(ip, g_localAddress.a[1].ip) && port == g_localAddress.a[1].port) return DME_OK;
    if (!strcmp(ip, g_localAddress.a[0].ip) && port == g_localAddress.a[0].port) return DME_OK;
    g_udpBuffer[0] = msgClass;
    g_udpBuffer[1] = msgType;
    memcpy(g_udpBuffer + 2, data, len);
    err = RtSendTo(ip, port, flags, g_udpBuffer, len + 2);
    err = CheckRtError(err, 24);
    if (err) return err;
    return DME_OK;
}

/* 0x00397b10 (144 B) */
int SendToIp(char flags, void *ip, u32 msgClass, u32 msgType, int len, void *data)
{
    char text[16];

    if (!ip) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    IpToString(text, ip);
    return SendToAddress(flags, text, g_dmePort, msgClass, msgType, len, data);
}

/* 0x00397ba0 (424 B) sends to every client with an open direct path */
int SendToAllPeers(u8 toSelf, u8 force, char flags, u32 conn, u32 msgClass, u32 msgType, int len, void *data)
{
    int err, i = 0;
    u8 path;
    u8 status;
    Connection *c = 0;

    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    for (i = 0; i < c->maxClients; i++) {
        if (i != c->myIndex || toSelf == 1) {
            int r;

            path = GetClientPath(conn, i);
            r = GetClientStatus(conn, i, &status);
            if (r) return r;
            if (path < 2 && GetClientAddressKind(conn, i, path)) {
                int bits = status;

                if ((bits & 1) || force == 1) {
                    char *ip = GetClientIp(conn, i, path);

                    if (SendToAddress(flags, ip, GetClientPort(conn, i, path), msgClass, msgType, len, data)) err = DME_ERR_SEND;
                }
            }
        }
    }
    return err;
}

int SendDirect(char flags, u32 conn, int target, u32 msgClass, u32 msgType, int len, void *data);
char *GetConnectionIp(u32 conn);

/* 0x00397d48 (432 B) sends to a client by its direct path (-1: to all, 0xffff: to the connection's address) */
int SendDirect(char flags, u32 conn, int target, u32 msgClass, u32 msgType, int len, void *data)
{
    int err = DME_OK;
    u8 path;
    Connection *c = 0;

    if (target == CLIENT_ALL) {
        err = SendToAllPeers(0, 0, flags, conn, msgClass, msgType, len, data);
    } else if (target == CLIENT_SERVER) {
        if (SendToAddress(flags, GetConnectionIp(conn), g_dmePort, msgClass, msgType, len, data)) err = DME_ERR_SEND;
    } else {
        path = GetClientPath(conn, target);
        err = GetConnection(conn, &c);
        if (err) return err;
        if (!c) return DME_OK;
        if (path < 2 && GetClientAddressKind(conn, target, path) && target != c->myIndex) {
            char *ip = GetClientIp(conn, target, path);

            if (SendToAddress(flags, ip, GetClientPort(conn, target, path), msgClass, msgType, len, data)) err = DME_ERR_SEND;
        }
    }
    return err;
}

u8 g_tcpBuffer[512]; /* 0x0050adf0 */
int SendRelayed(char flags, u32 conn, int target, u32 msgClass, u32 msgType, int len, void *data);

/* 0x00397ef8 (280 B) sends to a client through the server */
int SendRelayed(char flags, u32 conn, int target, u32 msgClass, u32 msgType, int len, void *data)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (msgClass >= MAX_MSG_CLASSES) return DME_ERR_BAD_ARG;
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    if (len > MAX_PAYLOAD) return DME_ERR_TOO_LONG;
    if (!data) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (target == c->myIndex) return DME_OK;
    g_tcpBuffer[0] = msgClass;
    g_tcpBuffer[1] = msgType;
    memcpy(g_tcpBuffer + 2, data, len);
    return SendPacket(flags, conn, target, len + 2, g_tcpBuffer);
}

extern u8 NextSequence(void); /* 0x0038d1f8 */
extern int g_msgFragment; /* 0x00525590 */

/* 0x00398010 (560 B) sends a message, in fragments when it is long */
int SendMessage(char flags, u32 conn, int target, u32 msgClass, u32 msgType, int len, void *data)
{
    int i, n, err;
    int packetLen = 0;
    int offset = 0;
    u32 sendType;
    u32 sendClass;
    char sendFlags;
    FragmentHeader header;
    char packet[512];
    Connection *c = 0;

    if (msgClass >= MAX_MSG_CLASSES) return DME_ERR_BAD_ARG;
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (len > MAX_PAYLOAD) {
        sendFlags = flags | 0x50;
        sendClass = 0;
        sendType = g_msgFragment;
        n = (len + (MAX_PAYLOAD - sizeof(header)) - 1) / (MAX_PAYLOAD - sizeof(header));
        header.sequence = NextSequence();
    } else {
        packetLen = len;
        sendFlags = flags;
        sendClass = msgClass;
        sendType = msgType;
        offset = packetLen;
        n = 1;
        memcpy(packet, data, len);
    }
    for (i = 0; i < n; i++) {
        if (packetLen != len) {
            u32 size = len - offset;

            if (size > MAX_PAYLOAD - sizeof(header)) size = MAX_PAYLOAD - sizeof(header);
            header.msgClass = msgClass;
            header.msgType = msgType;
            header.index = i;
            header.total = len;
            header.count = n;
            header.size = size;
            header.offset = offset;
            memcpy(packet, &header, sizeof(header));
            memcpy(packet + sizeof(header), (char *)data + offset, size);
            packetLen = size + sizeof(header);
            offset += size;
        }
        if (conn == 0xffff || conn == 0) {
            err = SendDirect(sendFlags, conn, target, sendClass, sendType, packetLen, packet);
            if (err) return err;
        } else {
            err = SendRelayed(sendFlags, conn, target, sendClass, sendType, packetLen, packet);
            if (err) return err;
        }
    }
    return DME_OK;
}

int SendToSet(char flags, u32 conn, u32 msgClass, u32 msgType, int len, void *data, ClientSet *set);

/* 0x00398240 (376 B) sends to the clients of a set */
int SendToSet(char flags, u32 conn, u32 msgClass, u32 msgType, int len, void *data, ClientSet *set)
{
    int err, i;
    Connection *c = 0;
    ObjectRange *cl = 0;

    if (msgClass >= MAX_MSG_CLASSES) return DME_ERR_BAD_ARG;
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    if (!set) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (set->last >= 0) {
        for (i = set->first; i <= set->last; i++) {
            if (i != c->myIndex) {
                FindRange(&cl, conn, i);
                if (cl && ((set->bits[i >> 3] >> (i & 7)) & 1)) {
                    if (SendMessage(flags, conn, i, msgClass, msgType, len, data)) err = DME_ERR_SEND;
                }
            }
        }
    }
    return err;
}

int SendFiltered(char flags, u32 conn, u32 msgClass, u32 msgType, int len, void *data, int (*filter)(int, int));

/* 0x003983b8 (184 B) sends to the clients which filter() accepts */
int SendFiltered(char flags, u32 conn, u32 msgClass, u32 msgType, int len, void *data, int (*filter)(int, int))
{
    ClientSet set;

    if (msgClass >= MAX_MSG_CLASSES) return DME_ERR_BAD_ARG;
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    BuildSet(&set, conn, filter);
    return SendToSet(flags, conn, msgClass, msgType, len, data, &set);
}

int SendAppMessage(char flags, u32 conn, int target, u32 msgType, int len, void *data);

/* 0x00398470 (88 B) */
int SendAppMessage(char flags, u32 conn, int target, u32 msgType, int len, void *data)
{
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    return SendMessage(flags, conn, target, 2, msgType, len, data);
}

/* 0x003984c8 (88 B) */
int SendDmeMessage(char flags, u32 conn, int target, u32 msgType, int len, void *data)
{
    if (msgType >= MAX_MSG_TYPES) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    return SendMessage(flags, conn, target, 0, msgType, len, data);
}

ObjectCallback g_onCreate[16]; /* 0x00517258 */

/* 0x00398520 (120 B) tells the game that an object was created */
void CallCreate(u32 client, u32 object)
{
    Object *o;

    if (client < MAX_CLIENTS && object < MAX_OBJECTS) {
        GetObject(&o, object);
        if (o && g_onCreate[o->type]) g_onCreate[o->type](client, object);
    }
}

FieldCallback g_onUpdate[16]; /* 0x00517298 */

/* 0x00398598 (160 B) tells the game that a field changed (-1, -2: special ones) */
void CallUpdate(u32 client, u32 object, u32 field)
{
    Object *o;

    if (object < MAX_OBJECTS && (field < 64 || field == -2 || field == -1)) {
        GetObject(&o, object);
        if (o && g_onUpdate[o->type]) g_onUpdate[o->type](client, object, field);
    }
}

ObjectCallback g_onDelete[16]; /* 0x005172d8 */
void CallDelete(u32 client, u32 object);

/* 0x00398638 (120 B) tells the game that an object was deleted */
void CallDelete(u32 client, u32 object)
{
    Object *o;

    if (client < MAX_CLIENTS && object < MAX_OBJECTS) {
        GetObject(&o, object);
        if (o && g_onDelete[o->type]) g_onDelete[o->type](client, object);
    }
}

char g_objectState[MAX_OBJECTS]; /* 0x00517318 */

/* 0x003986b0 (328 B) deletes our copy of an object */
int RemoveObject(u32 index)
{
    Object *o;
    ObjectRange *range = 0;

    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    GetObject(&o, index);
    if (!o) return DME_ERR_NOT_READY;
    CallDelete(o->owner, index);
    GetObject(&o, index);
    if (o) {
        g_objectState[index] = 1;
        if ((int)g_objectConnection < MAX_CONNECTIONS) {
            FindRange(&range, g_objectConnection, o->owner);
            if (range) {
                if ((int)index < range->first) g_objectState[index] = 0;
                else if ((int)index >= range->first + range->count) g_objectState[index] = 0;
            }
        }
        if (o->fields) {
            RtFree(&o->fields);
            o->fields = 0;
        }
        if (o->data) {
            RtFree(&o->data);
            o->data = 0;
        }
        g_objects[index] = 0;
        RtFree(&o);
    }
    return DME_OK;
}

extern int g_msgDeleteObject; /* 0x005255b0 */
int DeleteOwnObject(u32 index);

/* 0x003987f8 (128 B) deletes an object of ours, here and at the others */
int DeleteOwnObject(u32 index)
{
    u16 message;

    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    RemoveObject(index);
    message = index;
    SendDmeMessage(0x40, g_objectConnection, CLIENT_ALL, g_msgDeleteObject, sizeof(message), &message);
    return DME_OK;
}

int DeleteObject(u32 index);

/* 0x00398878 (192 B) */
int DeleteObject(u32 index)
{
    int err;
    Object *o;
    Connection *c = 0;

    o = 0;
    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    GetObject(&o, index);
    if (!o) return DME_ERR_NOT_READY;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (o->owner == c->myIndex) DeleteOwnObject(index);
    else RemoveObject(index);
    return DME_OK;
}

/* 0x00398938 (272 B) index of a client's object by its name, or -1 */
int FindObjectByName(char *name, u32 conn, u32 client)
{
    int i, index;
    char *other;
    ObjectRange *range;
    Object *o;

    if (!name) return -1;
    if (conn >= MAX_CONNECTIONS) return -1;
    if (client >= MAX_CLIENTS) return -1;
    FindRange(&range, conn, client);
    if (range) {
        for (i = 0; i < range->count; i++) {
            index = i + range->first;
            if (g_objectState[index] == 2) {
                GetObject(&o, index);
                other = o->name;
                if (other && strcmp(other, name) == 0) return index;
            }
        }
    }
    return -1;
}

/* 0x00398a48 (216 B) index of a free object of ours, or -1 */
int FindFreeObject(void)
{
    int i, index, err;
    Connection *c = 0;
    ObjectRange *range = 0;

    if (g_objectConnection >= MAX_CONNECTIONS) return -1;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    FindRange(&range, g_objectConnection, c->myIndex);
    if (!range) return -1;
    for (i = 0; i < range->count; i++) {
        index = i + range->first;
        if (g_objectState[index] != 2) return index;
    }
    return -1;
}

extern u8 g_messageError; /* 0x0041d310 */
u8 g_messageBuffer[1536]; /* 0x0050aff0 */
u8 g_numMsgTypes[MAX_MSG_CLASSES]; /* 0x00518318 */
u16 g_senderPort; /* 0x0051831e */
void DispatchMessages(int context, int conn, u16 from, u8 *data, u16 len);

/* 0x00398b20 (416 B) handles the messages of a packet */
void DispatchMessages(int context, int conn, u16 from, u8 *data, u16 len)
{
    int pos;
    int index;

    if (!data) return;
    if (!len) return;
    for (pos = 0; pos < len;) {
        u8 msgClass = data[pos];
        u8 msgType = data[pos + 1];
        int (*handler)(int, int, int, void *);
        int master = g_master;
        int used;

        pos += 2;
        if (msgClass >= MAX_MSG_CLASSES || msgType >= g_numMsgTypes[msgClass]) {
            g_messageError = 1;
            return;
        }
        handler = g_msgInfo[msgClass][msgType]->handler;
        if (!handler) return;
        memcpy(g_messageBuffer, data + pos, len - pos);
        used = handler(conn, context, from, g_messageBuffer);
        if (used == -1) return;
        pos += used;
        if (pos > len) {
            g_messageError = 1;
            return;
        }
        if ((conn == 0xffff && from == 256) || master != g_master) {
            FindSender(&conn, &index, g_senderIp, g_senderPort);
            from = index;
        }
    }
}

void ReceiveDirect(char *ip, u16 port, void *data, u16 len);

/* 0x00398cc0 (352 B) a packet arrived directly from an address */
void ReceiveDirect(char *ip, u16 port, void *data, u16 len)
{
    int conn = 0xffff;
    int from = 256;
    Client *cl = 0;

    if (!ip) return;
    if (!strlen(ip)) return;
    if (!port) return;
    if (!data) return;
    if (!len) return;
    if (!strcmp(ip, g_localAddress.a[0].ip) && port == g_localAddress.a[0].port) return;
    if (!strcmp(ip, g_localAddress.a[1].ip) && port == g_localAddress.a[1].port) return;
    strcpy(g_senderIp, ip);
    g_senderPort = port;
    FindSender(&conn, &from, g_senderIp, g_senderPort);
    if (conn == 0) {
        if (from != 256) {
            if (GetClient(conn, from, &cl)) return;
            if (!cl) return;
            timeStart(&cl->lastTime);
        }
    }
    DispatchMessages(GetContext(), conn, from, data, len);
}

extern void SetClientState(int conn, int client, int numObjects, int numStreams); /* 0x003a3c00 */
extern u8 g_directActive; /* 0x0041d308 */
extern void FreeRange(u32 conn, u32 index); /* 0x00395810 */
int SendClientLeft(u32 conn, u32 index);
int ClientLeftWhileJoining(u32 conn, int index);

/* 0x00398e20 (784 B) a client is gone */
int ClientLeft(int conn, int index, char *ip, u8 tellOthers)
{
    int err, i, me;
    u8 path;
    Connection *c = 0;
    Client *cl = 0;
    ObjectRange *range = 0;

    if (index < 0 && conn >= 256) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    err = GetClient(conn, index, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    path = GetClientPath(conn, index);
    me = c->myIndex;
    if ((path < 2 || cl->active == 1) && GetClientAddressKind(conn, index, 1) && GetClientAddressKind(conn, index, 0)) {
        FindRange(&range, conn, index);
        if (range) FreeRange(conn, index);
        if (me != 256) {
            err = GetClient(conn, me, &cl);
            if (err) return err;
            if (!c) return DME_OK;
            if (c->onLeave && cl->active == 1) c->onLeave(conn, index, ip);
        }
        if (g_directActive == 1) ForgetClient(conn, index);
        if (tellOthers == 1 && conn == 0) SendClientLeft(0, index);
        ResetClient(conn, index);
        if (conn == 0) {
            err = ClientLeftWhileJoining(0, index);
            if (err) return err;
            if (g_master == index) {
                for (i = 0; i < c->maxClients; i++) {
                    err = GetClient(0, i, &cl);
                    if (err) return err;
                    if (cl && (GetClientPath(0, i) < 2 || cl->active == 1) && GetClientAddressKind(0, i, 1) &&
                        GetClientAddressKind(0, i, 0)) {
                        g_master = i;
                        if (g_onNewMaster) g_onNewMaster(0, i);
                        break;
                    }
                }
            }
        }
        err = GetClient(conn, me, &cl);
        if (err) return err;
        if (!cl) return DME_OK;
        if (cl->state == 2) SetClientState(conn, 0, 0, 0);
    }
    return DME_OK;
}

extern int g_msgClientLeft; /* 0x005255dc */

/* 0x00399130 (496 B) tells the other clients that one is gone */
int SendClientLeft(u32 conn, u32 index)
{
    int err;
    u8 path;
    char *ip;
    ClientLeftMessage message;
    Connection *c = 0;
    Client *cl = 0;
    int i;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (index == 256) return DME_ERR_BAD_ARG;
    message.conn = conn;
    message.index = ClientIndexByte(index);
    StringToIp(message.local, GetClientIp(conn, index, 1));
    StringToIp(message.outside, GetClientIp(conn, index, 0));
    message.localPort = GetClientPort(conn, index, 1);
    message.outsidePort = GetClientPort(conn, index, 0);
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    for (i = 0; i < 256; i++) {
        err = GetClient(conn, i, &cl);
        if (err) return err;
        if (cl) {
            path = GetClientPath(conn, i);
            if ((path < 2 || cl->active == 1) && GetClientAddressKind(conn, i, 1) && GetClientAddressKind(conn, i, 0) &&
                i != c->myIndex && i != index) {
                ip = GetClientIp(conn, i, path);
                SendToAddress(0x50, ip, GetClientPort(conn, i, path), 0, g_msgClientLeft, sizeof(message), &message);
            }
        }
    }
    return DME_OK;
}

void ServerClientEvent(u16 handle, u16 index, char *ip, u8 joined);

/* 0x00399320 (192 B) the server says that a client joined or left */
void ServerClientEvent(u16 handle, u16 index, char *ip, u8 joined)
{
    u32 conn;
    Connection *c = 0;

    conn = HandleToConnection(handle);
    if (conn >= MAX_CONNECTIONS) return;
    if (!ip) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (joined) {
        ClientJoined(conn, index, ip);
        if (c->numClients) c->numClients--;
    } else {
        ClientLeft(conn, index, ip, 0);
    }
}

extern int RtForgetAddress(char *ip, u16 port); /* 0x00387748 */
void DirectTimeout(char *ip, u16 port);
int CheckClientTimeout(int index, u32 limit, u8 tellOthers);

/* 0x003993e0 (176 B) an address does not answer any more */
void DirectTimeout(char *ip, u16 port)
{
    char text[16];
    int conn;
    int index = 256;

    if (!ip) return;
    if (!strlen(ip)) return;
    if (!port) return;
    strcpy(text, ip);
    FindSender(&conn, &index, text, port);
    if (index != 256 && conn == 0) CheckClientTimeout(index, 30000, 0);
    else RtForgetAddress(text, port);
}

extern int keysGetVersion(void); /* 0x0037cfa0 */

/* 0x00399490 (72 B) */
int InitInitParams(InitParams *p)
{
    int id;

    if (!p) return DME_ERR_BAD_ARG;
    id = keysGetVersion();
    p->version = 1;
    p->port = 0;
    p->keys = 0;
    p->appId = id;
    return DME_OK;
}

extern int dmeInit(void *keys); /* 0x003863e8 */
extern int RtGetLocalIp(char *ip); /* 0x00386fb0 */
extern void RegisterMessages(void); /* 0x003a3e80 */
extern int ReassemblyClear(void); /* 0x003a5410 */
extern int g_numObjects; /* 0x0041d2f8 */
extern u8 g_triesActive; /* 0x0041d347 */
Connection *g_connections[MAX_CONNECTIONS]; /* 0x0050bdf0 */
void *g_blocks[256]; /* 0x0050be00 */
Try g_tries[256]; /* 0x0050c278 */
int g_serverPort; /* 0x00518320 */
int g_appId; /* 0x00518324 */
PingEntry g_pings[127]; /* 0x00518328 */
int g_elementCount; /* 0x0051910c */
int g_structCount; /* 0x00519110 */
int g_callbackCount; /* 0x00519114 */
int g_numStreamKinds; /* 0x00519118 */
extern void InitRanges(void); /* 0x00395018 */

/* 0x003994d8 (792 B) starts the library */
int Init(InitParams *p, InitResult *result)
{
    int err, versionError, i, j, k;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 18;
    result->version = 1;
    versionError = GetVersion(result->text);
    if (versionError) {
        result->error = versionError;
        return versionError;
    }
    if (!p) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (p->version != 1) {
        result->error = 38;
        return DME_ERR_BAD_ARG;
    }
    if (g_dmeInitialized) {
        result->error = DME_OK;
        return DME_OK;
    }
    g_dmeInitialized = p->version;
    memset(g_connections, 0, sizeof(g_connections));
    memset(g_blocks, 0, sizeof(g_blocks));
    g_serverPort = 0;
    g_appId = p->appId;
    g_master = 256;
    SetTime(0);
    for (i = 0; i < MAX_MSG_CLASSES; i++) {
        g_numMsgTypes[i] = 0;
        for (j = MAX_MSG_TYPES - 1; j >= 0; j--) g_msgInfo[i][j] = 0;
    }
    for (i = 126; i >= 0; i--) g_pings[i].callback = 0;
    g_elementCount = 0;
    g_structCount = 0;
    g_numStreamKinds = 0;
    g_callbackCount = 1;
    g_numObjects = 0;
    RegisterMessages();
    for (k = 0; k < MAX_OBJECTS; k++) {
        g_objects[k] = 0;
        g_objectState[k] = 0;
    }
    for (i = 0; i < 16; i++) {
        g_onCreate[i] = 0;
        g_onUpdate[i] = 0;
        g_onDelete[i] = 0;
    }
    InitRanges();
    err = ReassemblyClear();
    if (err) return err;
    err = dmeInit(p->keys);
    if (err) {
        printf("msg client startup failed, msg error code = %d\n", err);
        result->error = 18;
        return 18;
    }
    err = RtGetLocalIp(g_localAddress.a[1].ip);
    if (err) printf("get local IP failed, msg error code = %d\n", err);
    strncpy(g_localAddress.a[0].ip, g_localAddress.a[1].ip, 16);
    g_dmePort = p->port ? p->port : 10075;
    g_localAddress.a[0].kind = 1;
    g_localAddress.a[1].port = g_dmePort;
    g_localAddress.a[1].kind = 2;
    g_localAddress.a[0].port = g_dmePort;
    result->error = DME_OK;
    memset(&g_natAnswer, 0, sizeof(g_natAnswer));
    memset(g_tries, 0, sizeof(g_tries));
    g_triesActive = 0;
    return DME_OK;
}

u8 g_serverIp[4]; /* 0x00519120 */
int SetServer(char *ip, int port);

/* 0x00399800 (104 B) */
int SetServer(char *ip, int port)
{
    if (!ip) return DME_ERR_BAD_ARG;
    if (!strlen(ip)) return DME_ERR_BAD_ARG;
    if (!port) return DME_ERR_BAD_ARG;
    StringToIp(g_serverIp, ip);
    g_serverPort = port;
    return DME_OK;
}

extern int RtStartDirect(RtDirectParams *param); /* 0x003865e0 */
extern int RtInitDirectParams(RtDirectParams *param); /* 0x003875b0 */
int StartDirect(int sendBufferSize, int receiveBufferSize);

/* 0x00399868 (192 B) opens the socket for direct packets */
int StartDirect(int sendBufferSize, int receiveBufferSize)
{
    int err;
    RtDirectParams params;

    if (!g_directActive) {
        err = CheckRtError(RtInitDirectParams(&params), 24);
        if (err) return err;
        params.port = g_dmePort;
        params.onReceive = ReceiveDirect;
        params.sendBufferSize = sendBufferSize;
        params.receiveBufferSize = receiveBufferSize;
        params.onTimeout = DirectTimeout;
        params.timeout = 45000;
        err = CheckRtError(RtStartDirect(&params), 24);
        if (err) return err;
        g_directActive = 1;
    }
    return DME_OK;
}

extern int RtGetGatewayIp(char *ip); /* 0x00387040 */
GatewayCallback g_gatewayCallback; /* 0x00519124 */
extern int g_msgGateway; /* 0x005255d0 */
int AskGateway(void *callback);

/* 0x00399928 (192 B) asks the gateway */
int AskGateway(void *callback)
{
    int err;
    char ip[16];
    int appId;

    if (!g_directActive) {
        err = StartDirect(g_sendBufferSize, g_receiveBufferSize);
        if (err) return err;
    }
    err = CheckRtError(RtGetGatewayIp(ip), 24);
    if (err) return err;
    g_gatewayCallback = callback;
    appId = g_appId;
    if (strncmp(ip, "0.0.0.0", 16) == 0) return 35;
    SendToAddress(0, ip, g_dmePort, 0, g_msgGateway, sizeof(appId), &appId);
    return DME_OK;
}

int RemoveAllObjects(void);

/* 0x003999e8 (112 B) */
int RemoveAllObjects(void)
{
    int i;

    for (i = 0; i < MAX_OBJECTS; i++) {
        if (g_objectState[i] == 2) RemoveObject(i);
        g_objectState[i] = 0;
    }
    return DME_OK;
}

void ReceiveFromServer(u16 handle, u16 from, u8 *data, u16 len);

/* 0x00399a58 (160 B) a packet arrived through the server */
void ReceiveFromServer(u16 handle, u16 from, u8 *data, u16 len)
{
    u32 conn = HandleToConnection(handle);

    if (conn >= MAX_CONNECTIONS) return;
    if (!data) return;
    if (!len) return;
    DispatchMessages(GetContext(), conn, from, data, len);
}

int ConvertConnectEvent(ConnectEvent *out, u32 code);

/* 0x00399af8 (224 B) */
int ConvertConnectEvent(ConnectEvent *out, u32 code)
{
    if (!out) return DME_ERR_BAD_ARG;
    switch (code) {
    case 0: *out = 0; break;
    case 2: *out = 2; break;
    case 3: *out = 3; break;
    case 4: *out = 4; break;
    case 5: *out = 5; break;
    case 6: *out = 6; break;
    case 7: *out = 7; break;
    case 8: *out = 8; break;
    case 9: *out = 9; break;
    case 1: *out = 1; break;
    default: return DME_ERR_BAD_ARG;
    }
    return DME_OK;
}

extern void cryptSetSelf(int id, int self); /* 0x00384878 */
extern ConnectCallback g_onConnect; /* 0x0041d2fc */
extern u8 g_joined; /* 0x0041d312 */

/* 0x00399bd8 (376 B) the end of a peer to peer connect */
void ConnectDone(u32 conn, int index, u8 ok, ConnectEvent event)
{
    int one, err;
    Connection *c = 0;
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return;
    one = IsClientIndex(index);
    if (one != 1) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (c->state == 1) return;
    err = GetClient(conn, index, &cl);
    if (err) return;
    if (!cl) return;
    if (ok) {
        cl->state = one;
        c->state = one;
        c->myIndex = index;
        cl->numObjects = 0;
        cl->numStreams = 0;
        cryptSetSelf(-1, index);
        SetClientPath(conn, index, 1);
        cl->active = one;
        timeStart(&cl->lastTime);
    } else {
        c->myIndex = 256;
        c->state = err = 3;
        g_master = 256;
    }
    if (g_onConnect) {
        g_onConnect(conn, c->state, event, err);
        g_joined = 1;
        g_onConnect = 0;
    }
}

extern int RtGetServerIp(u16 connection, char *ip); /* 0x00387170 */
void ServerConnectDone(u16 handle, u8 result, u16 index, u16 numClients, u32 code);
extern ConnectCallback g_onEvent; /* 0x0041d300 */
ObjectType g_objectTypes[16]; /* 0x00519138 */
extern int ringGetUsed(Ring *r, u32 *n); /* 0x00384040 */
int CheckJoin(void);

/* 0x00399d50 (632 B) the end of a connect to a server */
void ServerConnectDone(u16 handle, u8 result, u16 index, u16 numClients, u32 code)
{
    int one, err;
    int conn;
    NetState state;
    Connection *c = 0;
    Client *cl = 0;
    ConnectEvent event = 0;

    conn = HandleToConnection(handle);
    if (conn < 0 || conn >= MAX_CONNECTIONS) return;
    one = IsClientIndex(index);
    if (one != 1) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    err = CreateClient(conn, index, &cl);
    if (err) return;
    if (!cl) return;
    if (result == one) {
        if (conn < MAX_CONNECTIONS && index < c->maxClients) {
            if (!c) return;
            c->myIndex = index;
            c->numClients = numClients - 1;
            c->state = result;
            cl->state = result;
            cl->numObjects = 0;
            cl->numStreams = 0;
            event = 0;
            if (strncmp(g_localAddress.a[0].ip, g_localAddress.a[1].ip, 16) == 0)
                RtGetServerIp(handle, g_localAddress.a[0].ip);
            memcpy(&cl->address, &g_localAddress, sizeof(cl->address));
            cl->active = result;
        } else {
            if (conn < MAX_CONNECTIONS && c) {
                c->state = 3;
                c->myIndex = 256;
            }
            event = 1;
            err = index >= c->maxClients ? 28 : 3;
        }
    } else {
        if (conn < MAX_CONNECTIONS && c) c->state = 3;
        err = 3;
        if (ConvertConnectEvent(&event, code)) event = 1;
    }
    if (g_onConnect) {
        state = 3;
        if (conn < MAX_CONNECTIONS && c) state = c->state;
        g_onConnect(conn, state, event, err);
        g_onConnect = 0;
    }
}

void ServerDisconnected(u16 handle, int mode);

/* 0x00399fc8 (120 B) */
void ServerDisconnected(u16 handle, int mode)
{
    u32 conn;
    Connection *c = 0;

    conn = HandleToConnection(handle);
    if (conn >= MAX_CONNECTIONS) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (g_onEvent) g_onEvent(conn, c->state, 1, 0);
}

/* 0x0039a040 (96 B) */
int InitConnectParams(ConnectParams *p)
{
    if (!p) return DME_ERR_BAD_ARG;
    memset(p, 0, sizeof(ConnectParams));
    p->maxClients = 256;
    p->info.kind = 0;
    p->onConnect = 0;
    p->onEvent = 0;
    p->onJoin = 0;
    p->onLeave = 0;
    p->version = 1;
    return DME_OK;
}

int ConnectToServer(ConnectParams *p, ConnectInfo *info, Result *result);
int ConnectToPeers(ConnectParams *p, PeerInfo *info, Result *result);
int CloseFailedConnections(void);

/* 0x0039a0a0 (240 B) connects, by the kind asked for */
int Connect(ConnectParams *p, Result *result)
{
    int err;
    ConnectInfo *info;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 3;
    result->version = 1;
    err = CloseFailedConnections();
    if (err) return err;
    if (!p) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    info = &p->info;
    if (info->kind == 1 || info->kind == 3) result->error = ConnectToServer(p, info, result);
    else if (info->kind == 2) result->error = ConnectToPeers(p, (PeerInfo *)info, result);
    else result->error = DME_ERR_BAD_ARG;
    return result->error;
}

extern int timeElapsed(NetTime *start, u32 *ms); /* 0x0037f050 */
extern int RtConnect(u16 *connection, RtConnectParams *param); /* 0x00386700 */
extern int RtDisconnect(u16 connection); /* 0x003867a0 */
extern int RtUpdateConnection(u16 connection, u8 wait); /* 0x003868a8 */
extern int RtInitConnectParams(RtConnectParams *param); /* 0x00387520 */
int SetNatServer(NatServer *server);
int CreateConnection(u32 conn, Connection **out);
int SetConnectionIp(u32 conn, char *ip);

/* 0x0039a190 (1088 B) connects to a server */
int ConnectToServer(ConnectParams *p, ConnectInfo *info, Result *result)
{
    int err = 1;
    int conn, failed, ipError;
    char *loginData = 0;
    u16 loginSize = 0;
    RtConnectParams params;
    NetTime timer;
    char login[256];
    u16 handle;
    u32 elapsed = 0;
    Connection *c = 0;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 3;
    result->conn = -1;
    result->version = 1;
    if (!p || !info) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    if (info->kind != 1 && info->kind != 3) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (info->nat.kind == 3) SetNatServer(&info->nat);
    g_onConnect = p->onConnect;
    g_onEvent = p->onEvent;
    if (strlen(info->user) && strlen(info->password)) {
        memset(login, 0, sizeof(login));
        strncpy(login, info->user, 17);
        strncpy(login + 17, info->password, 17);
        loginData = login + 34;
        loginSize = loginData - login;
        loginData = login;
    }
    failed = CheckRtError(RtInitConnectParams(&params), 24);
    if (failed) return failed;
    if (info->kind == 1) {
        params.type = 0;
    } else if (info->kind == 3) {
        params.type = 1;
        params.localPort = g_dmePort;
    } else {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    strcpy(params.ip, info->ip);
    params.port = info->port;
    params.context = info->context;
    params.key = info->key;
    params.timeout = 15000;
    params.sendBufferSize = g_sendBufferSize;
    params.receiveBufferSize = g_receiveBufferSize;
    params.loginData = loginData;
    params.loginSize = loginSize;
    params.onConnect = ServerConnectDone;
    params.onDisconnect = ServerDisconnected;
    params.onClientEvent = ServerClientEvent;
    params.onReceive = ReceiveFromServer;
    err = RtConnect(&handle, &params);
    if (err) {
        RtDisconnect(handle);
        if (g_onConnect) g_onConnect(-1, 3, 1, 3);
        result->error = CheckRtError(err, 3);
        return result->error;
    }
    conn = HandleToConnection(handle);
    result->conn = conn;
    result->error = CreateConnection(conn, &c);
    if (result->error || !c) {
        RtDisconnect(handle);
        if (g_onConnect) g_onConnect(-1, 3, 1, 3);
        return result->error;
    }
    SetMaster(conn, 256);
    c->onJoin = p->onJoin;
    c->onLeave = p->onLeave;
    c->state = 2;
    c->context = info->context;
    c->maxClients = p->maxClients;
    ipError = SetConnectionIp(conn, info->ip);
    result->error = ipError;
    if (ipError) {
        c->state = 3;
        return ipError;
    }
    if (!g_onConnect) {
        timeStart(&timer);
        while (c->state == 2) {
            failed = RtUpdateConnection(handle, 1);
            if (failed) {
                c->state = 3;
                result->error = CheckRtError(failed, 3);
                return result->error;
            }
            timeElapsed(&timer, &elapsed);
            if (elapsed > 30000) {
                result->error = 3;
                c->state = 3;
                return 3;
            }
        }
        if (c->state != 1) {
            c->state = 3;
            result->error = 3;
            return 3;
        }
    }
    result->error = DME_OK;
    return DME_OK;
}

extern u8 g_connecting; /* 0x0041d311 */
NetTime g_keepAliveTimer; /* 0x0050c258 */

/* 0x0039a5d0 (920 B) connects to a peer to peer session */
int ConnectToPeers(ConnectParams *p, PeerInfo *info, Result *result)
{
    int err, startError = DME_OK;
    u32 limit;
    PeerParams peer;
    Result peerResult;
    Connection *c = 0;
    u32 now;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 3;
    result->version = 1;
    if (!p || !info) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    if (info->kind != 2) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    err = CreateConnection(0, &c);
    result->error = err;
    if (err) return err;
    if (!c) return DME_OK;
    SetMaster(0, 256);
    c->context = 1;
    c->maxClients = p->maxClients;
    g_master = 0;
    c->myIndex = 256;
    g_onConnect = p->onConnect;
    g_onEvent = p->onEvent;
    result->conn = 0;
    c->onJoin = p->onJoin;
    c->onLeave = p->onLeave;
    if (!g_directActive) startError = StartDirect(g_sendBufferSize, g_receiveBufferSize);
    if (startError) {
        c->state = 3;
        if (g_onConnect) g_onConnect(0, 3, 1, startError);
        result->error = startError;
        return startError;
    }
    c->state = 2;
    err = InitPeerParams(&peer);
    result->error = err;
    if (err) return err;
    peer.address = info->address;
    if (peer.address.a[1].kind == 0) {
        peer.address.a[1] = peer.address.a[0];
        if (peer.address.a[0].kind == 1) peer.address.a[1].kind = 2;
        else if (peer.address.a[0].kind == 2) peer.address.a[1].kind = 1;
    }
    if (peer.address.a[1].port == 0) peer.address.a[1].port = g_dmePort;
    if (peer.address.a[0].port == 0) peer.address.a[0].port = g_dmePort;
    err = AddPeer(&peer, &peerResult);
    result->error = err;
    if (err) return err;
    if (peerResult.version != 1) {
        result->error = 30;
        return 30;
    }
    GetRtTime(&now);
    limit = now + 30000;
    if (!p->onConnect) {
        g_connecting = 1;
        while (c->state != 1) {
            GetRtTime(&now);
            if (now > limit) {
                result->error = 14;
                c->state = 0;
                g_connecting = 0;
                return result->error;
            }
            UpdateNetwork();
        }
        g_joined = 1;
        g_connecting = 0;
    }
    timeStart(&g_keepAliveTimer);
    result->error = DME_OK;
    return DME_OK;
}

int InitHostParams(HostParams *p);

/* 0x0039a968 (88 B) */
int InitHostParams(HostParams *p)
{
    if (!p) return DME_ERR_BAD_ARG;
    memset(p, 0, sizeof(HostParams));
    p->onConnect = 0;
    p->maxClients = 8;
    p->onJoin = 0;
    p->onLeave = 0;
    p->version = 1;
    return DME_OK;
}

int Host(HostParams *p, Result *result);

/* 0x0039a9c0 (696 B) starts a peer to peer session of our own */
int Host(HostParams *p, Result *result)
{
    int err = DME_OK, startError = DME_OK;
    Connection *c = 0;
    Client *cl = 0;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 29;
    result->version = 1;
    err = CloseFailedConnections();
    if (err) return err;
    if (!p) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    err = CreateConnection(0, &c);
    result->error = err;
    if (err) return err;
    if (!c) return DME_OK;
    err = CreateClient(0, 0, &cl);
    result->error = err;
    if (err) return err;
    if (!cl) return DME_OK;
    SetMaster(0, 256);
    c->context = 1;
    c->maxClients = p->maxClients;
    g_onConnect = p->onConnect;
    c->onJoin = p->onJoin;
    result->conn = 0;
    c->onLeave = p->onLeave;
    c->state = 2;
    g_master = 256;
    c->myIndex = 256;
    if (!g_directActive) startError = StartDirect(g_sendBufferSize, g_receiveBufferSize);
    if (startError) {
        c->state = 3;
        if (g_onConnect) g_onConnect(0, 3, 1, startError);
        result->error = startError;
        return startError;
    }
    if (g_localAddress.a[1].kind && g_localAddress.a[0].kind) {
        cl->address = g_localAddress;
        c->myIndex = 0;
        g_master = c->myIndex;
        SetClientPath(0, g_master, 1);
        ConnectDone(0, c->myIndex, 1, 0);
        result->error = DME_OK;
    } else {
        ConnectDone(0, c->myIndex, 0, 1);
        result->error = 3;
    }
    timeStart(&g_keepAliveTimer);
    return result->error;
}

NatServer g_natServer; /* 0x0050c200 */

/* 0x0039ac78 (80 B) */
int SetNatServer(NatServer *server)
{
    if (!server) return DME_ERR_BAD_ARG;
    g_natServer = *server;
    return DME_OK;
}

/* 0x0039acc8 (64 B) */
int InitNatParams(NatParams *p)
{
    if (!p) return DME_ERR_BAD_ARG;
    memset(p, 0, sizeof(NatParams));
    p->version = 1;
    return DME_OK;
}

extern int RtRequestNat(char *ip, u16 port, void *callback); /* 0x003877e8 */

/* 0x0039ad08 (304 B) asks the NAT server for our outside address */
int RequestNat(NatParams *p, Result *result)
{
    int err;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 30;
    result->version = 1;
    if (!p) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (g_dmeInitialized != 1) {
        result->error = 17;
        return 17;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    if (!p->callback) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (!g_directActive) {
        err = StartDirect(g_sendBufferSize, g_receiveBufferSize);
        result->error = err;
        if (err) return err;
    }
    if (p->server.kind == 3) SetNatServer(&p->server);
    if (g_natServer.kind != 3) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    g_natCallback = p->callback;
    err = CheckRtError(RtRequestNat(g_natServer.ip, g_natServer.port, NatResult), 24);
    if (err) return err;
    result->error = DME_OK;
    return DME_OK;
}

int CheckPingTimeouts(void);

/* 0x0039ae38 (64 B) */
int InitPeerParams(PeerParams *p)
{
    if (!p) return DME_ERR_BAD_ARG;
    memset(p, 0, sizeof(PeerParams));
    p->version = 1;
    return DME_OK;
}

/* 0x0039ae78 (240 B) lets a peer in: only the master may */
int AcceptPeer(PeerParams *p, Result *result)
{
    int err;
    u8 master = 0;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 30;
    result->version = 1;
    if (!p) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (g_dmeInitialized != 1) {
        result->error = 17;
        return 17;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    if (g_directActive != 1) {
        result->error = 26;
        return 26;
    }
    err = IsMaster(&master);
    result->error = err;
    if (err == 0 && master == 1) AddPeer(p, result);
    return result->error;
}

extern int ringIsWrapped(Ring *r, u8 *wrapped); /* 0x00384220 */

/* 0x0039af68 (896 B) gives a peer a client number, dropping a client with the same address */
int AddPeer(PeerParams *p, Result *result)
{
    int err;
    char *local = 0;
    char *outside = 0;
    int slot = 0;
    int found = 0;
    u16 localPort = 0;
    u16 outsidePort = 0;
    u32 i, j;
    Client *cl = 0;

    if (!result) return DME_ERR_BAD_ARG;
    result->error = 30;
    result->version = 1;
    if (!p) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    if (g_dmeInitialized != 1) {
        result->error = 17;
        return 17;
    }
    if (p->version != 1) {
        result->error = 38;
        return 38;
    }
    if (g_directActive != 1) {
        result->error = 26;
        return 26;
    }
    for (j = 0; j < 2; j++) {
        if (p->address.a[j].kind == 2) {
            local = p->address.a[j].ip;
            localPort = p->address.a[j].port;
        } else if (p->address.a[j].kind == 1) {
            outside = p->address.a[j].ip;
            outsidePort = p->address.a[j].port;
        }
    }
    if (!outside || !local) {
        result->error = DME_ERR_BAD_ARG;
        return DME_ERR_BAD_ARG;
    }
    for (i = 0; i < 256; i++) {
        if (!GetClientAddressKind(0, i, 0) && !GetClientAddressKind(0, i, 1)) {
            if (!found) {
                found = 1;
                slot = i;
            }
        } else {
            cl = 0;
            if (GetClient(0, i, &cl) == 0 && cl && cl->address.a[1].port == localPort &&
                cl->address.a[0].port == outsidePort && strncmp(cl->address.a[1].ip, local, 16) == 0 &&
                strncmp(cl->address.a[0].ip, outside, 16) == 0) {
                found = 1;
                ClientLeft(0, i, GetClientIp(0, i, 0), 0);
                slot = i;
            }
        }
    }
    if (found == 1) {
        err = CreateClient(0, slot, &cl);
        result->error = err;
        if (err) return err;
        if (!cl) return DME_OK;
        if (local) {
            SetClientAddressKind(0, slot, 1, 2);
            SetClientIp(0, slot, 1, local);
            SetClientPort(0, slot, 1, localPort);
        }
        if (outside) {
            SetClientAddressKind(0, slot, 0, 1);
            SetClientIp(0, slot, 0, outside);
            SetClientPort(0, slot, 0, outsidePort);
        }
        err = GetClient(0, slot, &cl);
        result->error = err;
        if (err) return err;
        if (!cl) return DME_OK;
        cl->path = 2;
        cl->f4c = 0;
        timeNow(&cl->timer);
        err = ForgetClient(0, slot);
        result->error = err;
        if (err) return err;
    } else {
        result->error = DME_ERR_NO_MEMORY;
        return DME_ERR_NO_MEMORY;
    }
    result->error = DME_OK;
    return DME_OK;
}

extern int RtSetReady(u16 connection, u8 ready); /* 0x00387210 */

/* 0x0039b2e8 (312 B) tells the others whether we are ready */
int SetReady(u32 conn, int ready)
{
    int err;
    Connection *c = 0;
    u8 status = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (ready) {
        err = GetClientStatus(conn, c->myIndex, &status);
        if (err) return err;
        status |= 1;
        err = SetClientStatus(conn, c->myIndex, status);
        if (err) return err;
    } else {
        err = GetClientStatus(conn, c->myIndex, &status);
        if (err) return err;
        status &= 0xfe;
        err = SetClientStatus(conn, c->myIndex, status);
        if (err) return err;
    }
    SendStatus(conn, -1);
    if (conn != 0 && conn != 0xffff) {
        err = CheckRtError(RtSetReady(GetConnectionHandle(conn), ready), 24);
        if (err) return err;
    }
    return DME_OK;
}

extern u8 g_objectsReady; /* 0x0041d2e0 */
extern u8 g_objectsJoined; /* 0x0041d2ec */
extern u32 g_pingTime; /* 0x0041d2f4 */
JoinedCallback g_onRange; /* 0x00519128 */
JoinedCallback g_onRangeFree; /* 0x0051912c */
int g_joinState; /* 0x00519130 */
ReadyCallback g_onObjectsReady; /* 0x00519134 */
extern int g_msgJoin; /* 0x005255e0 */
extern ObjectRange *CreateRange(u32 conn, u32 index); /* 0x003951a8 */
extern void StartRange(u32 conn, u32 index); /* 0x003955c0 */
int JoinObjects(u32 conn, char *name, u32 numObjects, u32 numStreams, int a4, void *onReady, JoinedCallback onRange, JoinedCallback onRangeFree);

/* 0x0039b420 (1056 B) joins the object part of a session; waits for the others when there is no callback */
int JoinObjects(u32 conn, char *name, u32 numObjects, u32 numStreams, int a4, void *onReady, JoinedCallback onRange, JoinedCallback onRangeFree)
{
    int err, failed, error, i, k, me;
    int sent, pending;
    JoinMessage message;
    Connection *c = 0;
    Client *cl = 0;
    u32 end, now;
    ObjectRange *range;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (numObjects >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    if (numStreams >= 2048) return DME_ERR_BAD_ARG;
    if (!name) return DME_ERR_BAD_ARG;
    failed = GetConnection(conn, &c);
    if (failed) return failed;
    if (!c) return DME_OK;
    if (c->state != 1) return DME_ERR_BAD_ARG;
    g_onRange = onRange;
    g_onRangeFree = onRangeFree;
    g_onObjectsReady = (ReadyCallback)onReady;
    g_numObjects = 0;
    g_objectConnection = conn;
    g_joinState = a4;
    g_pingTime = 0;
    range = CreateRange(conn, c->myIndex);
    if (!range) return DME_ERR_NO_MEMORY;
    me = c->myIndex;
    if ((u32)me >= MAX_CLIENTS) return DME_ERR_NOT_READY;
    error = GetClient(conn, me, &cl);
    if (error) return error;
    if (!cl) return DME_OK;
    cl->state = 2;
    for (i = 0; i < c->maxClients; i++) {
        err = GetClient(conn, i, &cl);
        if (err) return err;
        if (cl && cl->active == 1 && i != me) cl->state = 0;
    }
    range->first = MAX_OBJECTS;
    range->firstStream = 2048;
    range->count = numObjects;
    range->numStreams = numStreams;
    strncpy(range->name, name, 11);
    range->name[11] = 0;
    error = GetClient(conn, me, &cl);
    if (error) return error;
    if (!cl) return DME_OK;
    cl->numObjects = numObjects;
    cl->numStreams = numStreams;
    message.kind = 2;
    message.index = ClientIndexByte(c->myIndex);
    message.numObjects = numObjects;
    message.numStreams = numStreams;
    sent = 0;
    pending = 0;
    for (k = 0; k < c->maxClients; k++) {
        err = GetClient(conn, k, &cl);
        if (err) return err;
        if (cl) {
            if (GetClientPath(conn, k) == 2) pending++;
            if (cl->active == 1 && k != me) {
                SendDmeMessage(80, conn, k, g_msgJoin, sizeof(message), &message);
                sent++;
            }
        }
    }
    err = GetClient(conn, me, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    if (sent == 0 && pending == 0 && c->numClients == 0) {
        cl->state = 3;
        cl->joinOrder = 1;
        err = SetMaster(conn, me);
        if (err) return err;
        range->first = 0;
        range->firstStream = 0;
        g_objectsJoined = 1;
        StartRange(conn, me);
        SetReady(conn, 1);
    }
    if (!g_onObjectsReady) {
        GetRtTime(&end);
        end += 30000;
        while (!g_objectsReady) {
            UpdateNetwork();
            GetRtTime(&now);
            if (now > end) {
                cl->state = 1;
                SendState(conn, -1);
                LeaveObjects(conn);
                return 14;
            }
        }
        return g_objectsReady ? DME_OK : 7;
    }
    return DME_OK;
}

extern int g_msgLeave; /* 0x005255cc */
extern void DeleteRanges(u32 conn); /* 0x003952c0 */
int FreePool(void);

/* 0x0039b840 (336 B) */
int LeaveObjects(u32 conn)
{
    int err, i;
    CloseStreamMessage message;
    Connection *c = 0;
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    SetReady(conn, 0);
    message.index = ClientIndexByte(c->myIndex);
    SendMessage(64, conn, -1, 0, g_msgLeave, sizeof(message), &message);
    FreePool();
    RemoveAllObjects();
    DeleteRanges(conn);
    g_objectConnection = MAX_CONNECTIONS;
    g_objectsJoined = 0;
    g_objectsReady = 0;
    err = GetClient(conn, c->myIndex, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    cl->state = 1;
    cl->numObjects = 0;
    cl->numStreams = 0;
    SendState(conn, -1);
    for (i = 0; i < MAX_CONNECTIONS; i++) {
        if (GetConnection(i, &c) == 0 && c) SetMaster(i, 256);
    }
    g_numObjects = 0;
    return DME_OK;
}

int FindFreePing(void);

/* 0x0039b990 (72 B) index of a free ping entry, or 127 */
int FindFreePing(void)
{
    int i;

    for (i = 0; i < 127; i++) {
        if (!g_pings[i].callback) return i;
    }
    return 127;
}

void PingAnswer(int error, char *ip, u32 time, u32 clock, int conn, int index);

/* 0x0039b9d8 (400 B) a client answered our ping: keeps the time, and the clock when it is the master */
void PingAnswer(int error, char *ip, u32 time, u32 clock, int conn, int index)
{
    int i;
    Connection *c = 0;
    TimeBlock *b;
    int master, now, average;

    if (conn == MAX_CONNECTIONS || index == 256) FindSender(&conn, &index, g_senderIp, g_senderPort);
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (conn != g_objectConnection) return;
    if (index >= c->maxClients) return;
    if (error) return;
    master = 256;
    b = 0;
    GetBlock(index, &b);
    if (!b) return;
    time >>= 1;
    i = b->next;
    b->times[i] = time;
    i++;
    if (b->count < 100) b->count++;
    GetMaster(&master, conn);
    if (conn == g_objectConnection && index == master) {
        if (clock) {
            GetTime(&now);
            GetShortTime(&average, index);
            if (average >= (int)time) SetTime(clock + time);
        }
    }
    if (i >= 100) i = 0;
    b->next = i;
    timeNow(&b->timer);
}

extern int g_msgPing; /* 0x0052557c */

/* 0x0039bb68 (360 B) */
void PingClient(u32 index)
{
    PingMessage message;
    u8 path;

    if (index >= MAX_CLIENTS) return;
    message.request = 1;
    message.slot = FindFreePing();
    if ((char)message.slot == 127) return;
    path = GetClientPath(g_objectConnection, index);
    if (path >= 2) return;
    message.time = g_time;
    SendMessage(-128, g_objectConnection, index, 0, g_msgPing, sizeof(message), &message);
    GetRtTime((u32 *)&g_pings[message.slot].time);
    StringToIp(g_pings[message.slot].ip, GetClientIp(g_objectConnection, index, path));
    g_pings[message.slot].port = GetClientPort(g_objectConnection, index, path);
    g_pings[message.slot].callback = (void *)PingAnswer;
    g_pings[message.slot].kind = 1;
    g_pings[message.slot].conn = g_objectConnection;
    g_pings[message.slot].index = index;
}

int Ping(u32 conn, u32 index, void *callback);

/* 0x0039bcd0 (504 B) asks a client (0xffff: the server) for an answer */
int Ping(u32 conn, u32 index, void *callback)
{
    int err, slot;
    u8 path;
    PingMessage message;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (index >= MAX_CLIENTS && index != 0xffff) return DME_ERR_BAD_ARG;
    if (!callback) return DME_ERR_BAD_ARG;
    if (index == -1) return DME_ERR_NOT_READY;
    slot = FindFreePing();
    if (slot == 127) return 25;
    message.request = 1;
    message.time = 0;
    message.slot = slot;
    SendMessage(-128, conn, index, 0, g_msgPing, sizeof(message), &message);
    if (index == 0xffff) {
        err = StringToIp(g_pings[slot].ip, GetConnectionIp(conn));
        if (err) return err;
        g_pings[slot].port = g_dmePort;
        g_pings[slot].conn = MAX_CONNECTIONS;
        g_pings[slot].index = 256;
    } else {
        path = GetClientPath(conn, index);
        err = StringToIp(g_pings[slot].ip, GetClientIp(conn, index, path));
        if (err) return err;
        g_pings[slot].port = GetClientPort(conn, index, path);
        g_pings[slot].conn = conn;
        g_pings[slot].index = index;
    }
    g_pings[slot].callback = callback;
    g_pings[slot].kind = 0;
    GetRtTime((u32 *)&g_pings[slot].time);
    return DME_OK;
}

extern int RtSetTryCallback(void *param); /* 0x00386670 */
extern int RtTryAddress(u8 *sent, char *ip, u16 port); /* 0x00386d70 */
extern int RtInitTryParams(void *param); /* 0x00387640 */
int TryAddress(char *ip, void *callback);
void DirectAnswer(char *ip, u16 port);
int FindFreeTry(char *ip, u32 *index, u16 *port);
int StopTries(void);

/* 0x0039bec8 (448 B) looks whether an address answers directly; without address, stops all tries */
int TryAddress(char *ip, void *callback)
{
    int err;
    u32 index;
    u16 port;
    u8 done;
    void *params;

    if (!ip || !strlen(ip)) {
        err = StopTries();
        return err;
    }
    if (!strlen(ip)) return DME_ERR_BAD_ARG;
    if (!callback) return DME_ERR_BAD_ARG;
    if (g_triesActive != 1) {
        err = CheckRtError(RtInitTryParams(&params), 24);
        if (err) return err;
        params = DirectAnswer;
        err = CheckRtError(RtSetTryCallback(&params), 24);
        if (err) return err;
        memset(g_tries, 0, sizeof(g_tries));
        g_triesActive = 1;
    }
    err = FindFreeTry(ip, &index, &port);
    if (err) return err;
    g_tries[index].state = 1;
    g_tries[index].port = port;
    g_tries[index].callback = callback;
    strncpy(g_tries[index].ip, ip, 16);
    err = CheckRtError(RtTryAddress(&done, g_tries[index].ip, g_tries[index].port), 24);
    if (err) return err;
    if (done == 1) {
        g_tries[index].state = 2;
        timeNow(&g_tries[index].timer);
    }
    return DME_OK;
}

u8 g_createBuffer[512]; /* 0x0050b5f0 */
extern int g_msgCreateObject; /* 0x00525598 */
int CreateRemoteObject(int *out, int unused, int flag2, int a3, int filter, int a5, int flag3, char *data, char *name, u32 type, u32 client);

/* 0x0039c088 (512 B) asks a client to create an object in its range */
int CreateRemoteObject(int *out, int unused, int flag2, int a3, int filter, int a5, int flag3, char *data, char *name,
                       u32 type, u32 client)
{
    int i, index, pos, size;
    CreateMessage message;
    char unused2[512];
    ObjectType *t;

    if (!out) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    if (!name) return DME_ERR_BAD_ARG;
    if (type >= 16) return DME_ERR_BAD_ARG;
    if (client >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    index = FindObjectByName(name, g_objectConnection, client);
    *out = index;
    if (index != -1) return DME_OK;
    t = &g_objectTypes[type];
    strcpy(message.name, name);
    message.holder = index;
    message.owner = ClientIndexByte(client);
    message.type = type;
    message.filter = filter;
    message.flag2 = flag2;
    message.flag3 = flag3;
    message.index = 0;
    memcpy(g_createBuffer, &message, sizeof(message));
    pos = sizeof(message);
    for (i = 0; i < t->numFields; i++) {
        size = t->fields[i]->size * t->fields[i]->count;
        memcpy(g_createBuffer + pos, data + t->offsets[i], size);
        pos += size;
    }
    SendDmeMessage(64, g_objectConnection, client, g_msgCreateObject, pos, g_createBuffer);
    return DME_OK;
}

int CreateObject(int *out, int holder, int flag2, int life, int filter, int interval, int flag3, void *data, char *name, u32 type);

/* 0x0039c288 (904 B) creates an object of ours */
int CreateObject(int *out, int holder, int flag2, int life, int filter, int interval, int flag3, void *data, char *name,
                 u32 type)
{
    int err, i, j, size, first;
    u32 index;
    Object *o = 0;
    ObjectRange *range = 0;
    Connection *c = 0;
    int numObjects;
    char state;

    if (!out) return DME_ERR_BAD_ARG;
    *out = -1;
    if (!name) return DME_ERR_BAD_ARG;
    if (type >= 16) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return 15;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->myIndex < 0 || c->myIndex >= c->maxClients) return 21;
    FindRange(&range, g_objectConnection, c->myIndex);
    if (!range) return 21;
    if (range->count == 0) return 19;
    for (i = 0; i < range->count; i++) {
        index = i + range->first;
        if (index < MAX_OBJECTS && g_objectState[index] != 2) {
            size = g_objectTypes[type].size;
            state = g_objectState[index];
            numObjects = g_numObjects;
            o = RtMalloc(sizeof(Object));
            if (!o) return DME_ERR_NO_MEMORY;
            g_objects[index] = o;
            g_objectState[index] = 2;
            if (g_numObjects < (int)(index + 1)) g_numObjects = index + 1;
            if (holder == 2) o->holder = -1;
            else o->holder = c->myIndex;
            o->owner = c->myIndex;
            o->flag2 = flag2;
            o->flag3 = flag3;
            o->filter = filter;
            o->expires = g_time + life;
            o->data = RtMalloc(size);
            o->fields = RtMalloc(size);
            if (!o->data || !o->fields) {
                if (o->data) {
                    RtFree(&o->data);
                    o->data = 0;
                }
                if (o->fields) {
                    RtFree(&o->fields);
                    o->fields = 0;
                }
                RtFree(&o);
                g_numObjects = numObjects;
                g_objectState[index] = state;
                g_objects[index] = 0;
                return DME_ERR_NO_MEMORY;
            }
            for (j = 0; j < c->maxClients; j++) o->times[j] = 0;
            strncpy(o->name, name, 15);
            o->name[15] = 0;
            o->type = type;
            o->sentTime = 0;
            o->interval = interval;
            if (data) memcpy(o->data, data, size);
            *out = index;
            return DME_OK;
        }
    }
    return 19;
}

extern int ringInit(Ring *r, u32 size, void *scratch); /* 0x00383ad0 */
int OpenStream(int *out, int size, int rate, int kind, int flag2, int target, int filter, u16 a7, u16 minSize);
int CloseStream(u32 index);

/* 0x0039c610 (712 B) opens a stream to other clients */
int OpenStream(int *out, int size, int rate, int kind, int flag2, int target, int filter, u16 a7, u16 minSize)
{
    int err, i, index;
    ObjectRange *range = 0;
    Connection *c = 0;
    PoolItem *p = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = -1;
    if (size < 0) return DME_ERR_BAD_ARG;
    if (rate < 0) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return 15;
    if (kind < 0 || kind >= g_numStreamKinds) return DME_ERR_BAD_ARG;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->myIndex < 0 || c->myIndex >= c->maxClients) return 21;
    if (FindRange(&range, g_objectConnection, c->myIndex) || !range) return 21;
    if (range->numStreams == 0) return 20;
    for (i = 0; i < range->numStreams; i++) {
        index = i + range->firstStream;
        if (GetPoolItem(index, &p)) return 20;
        if (!p) return 20;
        if (p->used != 2) {
            p->data = RtMalloc(size);
            if (!p->data) {
                p->used = 0;
                return DME_ERR_NO_MEMORY;
            }
            if (ringInit(&p->buffer, size, p->data)) {
                RtFree(&p->data);
                p->data = 0;
                return 20;
            }
            p->used = 2;
            p->from = c->myIndex;
            p->rate = rate;
            p->kind = kind;
            p->flag2 = flag2;
            p->target = target;
            p->closing = 0;
            p->f24 = a7;
            p->minSize = minSize;
            p->sentTime = 0;
            p->end = p->data + size;
            p->position = p->data;
            p->f1c = 0;
            p->filter = filter;
            if (target == -1) p->toAll = 1;
            else p->toAll = 0;
            *out = index;
            return DME_OK;
        }
    }
    return 20;
}

/* 0x0039c8d8 (160 B) closes a stream of ours once it is empty */
int CloseStream(u32 index)
{
    int err;
    PoolItem *p = 0;
    Connection *c = 0;

    if (index >= 2048) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return 9;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (FindPoolItem(&p, index)) return 9;
    if (!p || p->from != c->myIndex) return 9;
    p->closing = 1;
    return DME_OK;
}

extern int g_msgObjectOwner; /* 0x00525580 */
extern int g_msgAskOwner; /* 0x005255b4 */
int TakeObject(u32 index);

/* 0x0039c978 (296 B) takes an object: at once when it is ours, else asks its owner */
int TakeObject(u32 index)
{
    int err;
    Object *o = 0;
    Connection *c = 0;
    ObjectMessage ask;
    OwnerMessage message;

    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    GetObject(&o, index);
    if (!o) return DME_ERR_NOT_READY;
    if (o->owner != c->myIndex) {
        if (o->holder == -1) {
            ask.index = index;
            SendDmeMessage(64, g_objectConnection, o->owner, g_msgAskOwner, sizeof(ask), &ask);
        } else {
            return 11;
        }
    } else {
        if (o->holder == -1) {
            o->holder = o->owner;
            CallUpdate(o->holder, index, -2);
            message.index = index;
            message.client = ClientIndexByte(o->holder);
            SendDmeMessage(64, g_objectConnection, -1, g_msgObjectOwner, sizeof(message), &message);
        } else {
            return 11;
        }
    }
    return DME_OK;
}

extern int g_msgFreeOwner; /* 0x005255b8 */
int ReleaseObject(u32 index);
u8 PackFields(Object *o, u8 *flags, u8 *out, int *size);
u8 g_updateBuffer[512]; /* 0x0050b7f0 */
u8 g_objectBuffer[512]; /* 0x0050b9f0 */
extern int ringPut(Ring *r, const u8 *src, u32 n); /* 0x00383d30 */

/* 0x0039caa0 (224 B) lets go of an object */
int ReleaseObject(u32 index)
{
    int err;
    Object *o = 0;
    Connection *c = 0;
    ObjectMessage message;

    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    GetObject(&o, index);
    if (!o) return DME_ERR_NOT_READY;
    if (o->holder == c->myIndex) {
        o->holder = -1;
        CallUpdate(o->holder, index, -2);
        message.index = index;
        SendDmeMessage(64, g_objectConnection, -1, g_msgFreeOwner, sizeof(message), &message);
    } else {
        return DME_ERR_NOT_READY;
    }
    return DME_OK;
}

ObjectFilter g_objectFilters[64]; /* 0x0051b3b8 */
void FilterClients(ClientSet *set, u32 index);
extern int g_msgCloseStream; /* 0x0052559c */
void SendStreamClosed(int target, u32 index);
int ActivateClients(void);

/* 0x0039cb80 (352 B) the clients which the object's filter accepts */
void FilterClients(ClientSet *set, u32 index)
{
    int i, j;
    int (*filter)(int, int);
    Object *o = 0;
    Connection *c = 0;
    ObjectRange *range;

    if (!set) return;
    if (index >= MAX_OBJECTS) return;
    if (g_objectConnection >= MAX_CONNECTIONS) return;
    if (GetConnection(g_objectConnection, &c)) return;
    if (!c) return;
    GetObject(&o, index);
    if (!o) return;
    filter = g_objectFilters[o->filter];
    set->first = c->maxClients;
    set->last = -1;
    {
        char *p;

        j = 32;
        p = &set->bits[32];
        for (; j >= 0; j--) *p-- = 0;
    }
    for (i = 0; i < c->maxClients; i++) {
        range = 0;
        FindRange(&range, g_objectConnection, i);
        if (range && i != c->myIndex && filter(i, index)) AddToSet(set, i);
    }
}

int FieldChanged(Object *o, u8 field);

/* 0x0039cce0 (536 B) writes the fields which changed; returns how many */
u8 PackFields(Object *o, u8 *flags, u8 *out, int *size)
{
    u8 i;
    u8 count = 0;
    ObjectType *t;
    Field *f;
    char *data, *old;

    if (!out) return 0;
    if (!size) return 0;
    if (!o) return 0;
    if (o->type >= 16) return 0;
    t = &g_objectTypes[o->type];
    if (!t) return 0;
    for (i = 0; i < t->numFields; i++) {
        if ((u32)*size < 511) {
            f = t->fields[i];
            if (f && f->mode && o->fieldTimes[i] + f->interval < g_time) {
                data = (char *)o->data + t->offsets[i];
                old = (char *)o->fields + t->offsets[i];
                if (FieldChanged(o, i)) {
                    *out++ = i;
                    (*size)++;
                    memcpy(out, data, f->size * f->count);
                    out += f->size * f->count;
                    *size += f->size * f->count;
                    count++;
                    *flags |= f->flags;
                    memcpy(old, data, f->size * f->count);
                    o->fieldTimes[i] = g_time;
                }
            }
        }
    }
    return count;
}

extern int g_msgUpdateObject; /* 0x00525594 */
int SendFields(u32 index);

/* 0x0039cef8 (288 B) sends the changed fields of an object */
int SendFields(u32 index)
{
    int err;
    u8 message[4]; /* 0, number of fields, u16 object */
    ClientSet set;
    u8 *buffer;
    Object *o = 0;
    int size = 0;
    char flags = 0;

    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    err = GetObject(&o, index);
    if (err) return err;
    if (!o) return DME_OK;
    if (o->filter) FilterClients(&set, index);
    buffer = g_updateBuffer;
    size = sizeof(message);
    memset(message, 0, sizeof(message));
    *(u16 *)&message[2] = index;
    message[1] = PackFields(o, &flags, buffer + sizeof(message), &size);
    *(int *)buffer = *(int *)message;
    if (message[1] == 0) return DME_OK;
    if (o->filter) SendToSet(flags, g_objectConnection, 0, g_msgUpdateObject, size, buffer, &set);
    else SendDmeMessage(flags, g_objectConnection, -1, g_msgUpdateObject, size, buffer);
    return DME_OK;
}

int SendObject(int client, u32 index);
extern int ringAlign(Ring *r, u8 move); /* 0x00383f20 */
int WriteStream(u32 index, void *data, int len);
int GetStreamSpace(int *out, u32 index);
int FieldExceeds(Field *f, void *a, void *b);
extern int ringGetReadPointer(Ring *r, u8 **p); /* 0x00384140 */
int PackStream(u8 *out, u32 index, int len);
void *g_streamKinds[16]; /* 0x0051b4b8 */
extern int ringGetFree(Ring *r, u32 *n); /* 0x003840c0 */
extern int ringFree(Ring *r); /* 0x00383b70 */
extern int ringSkip(Ring *r, u32 n); /* 0x00383be0 */
u8 g_streamBuffer[512]; /* 0x0050bbf0 */
extern int g_msgStream; /* 0x005255bc */
void UpdateStreams(void);
void UpdateObjects(void);
int Receive(void);
extern int RtStopTries(void); /* 0x00386568 */

/* 0x0039d018 (896 B) sends a whole object to a client (-1: to all) */
int SendObject(int client, u32 index)
{
    int err, i, j, pos, size;
    CreateMessage message;
    ClientSet set;
    Object *o = 0;
    Connection *c = 0;
    ObjectRange *range;
    ObjectType *t;
    Field *f;

    if (index >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    GetObject(&o, index);
    if (!o) return 10;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (o->filter) {
        if (client == -1) FilterClients(&set, index);
        else if (!g_objectFilters[o->filter](client, index)) return DME_OK;
    }
    t = &g_objectTypes[o->type];
    if (!t) return 10;
    if (o->holder != -1 && o->holder != c->myIndex) return DME_ERR_NOT_READY;
    message.owner = ClientIndexByte(o->owner);
    message.index = index;
    message.holder = o->holder;
    message.type = o->type;
    message.filter = o->filter;
    message.flag2 = o->flag2;
    message.flag3 = o->flag3;
    strcpy(message.name, o->name);
    memcpy(g_objectBuffer, &message, sizeof(message));
    pos = sizeof(message);
    for (i = 0; i < t->numFields; i++) {
        f = t->fields[i];
        if (!f) return 10;
        size = f->size * f->count;
        memcpy(g_objectBuffer + pos, (char *)o->data + t->offsets[i], size);
        pos += size;
        o->fieldTimes[i] = g_time;
    }
    o->sentTime = g_time;
    if (client == -1) {
        memcpy(o->fields, o->data, t->size);
        for (j = 0; j < c->maxClients; j++) {
            FindRange(&range, g_objectConnection, j);
            if (range) o->times[j] = g_time;
        }
    } else {
        o->times[client] = g_time;
    }
    if (o->filter && client == -1) {
        SendToSet(64, g_objectConnection, 0, g_msgCreateObject, pos, g_objectBuffer, &set);
        return DME_OK;
    }
    SendDmeMessage(64, g_objectConnection, client, g_msgCreateObject, pos, g_objectBuffer);
    return DME_OK;
}

/* 0x0039d398 (280 B) */
int WriteStream(u32 index, void *data, int len)
{
    int err;
    Connection *c = 0;
    PoolItem *p = 0;
    int space = 0;

    if (index >= 2048) return DME_ERR_BAD_ARG;
    if (!data) return DME_ERR_BAD_ARG;
    if (len <= 0) return DME_ERR_BAD_ARG;
    err = GetStreamSpace(&space, index);
    if (err) return err;
    if (space < len) return DME_ERR_TOO_LONG;
    err = GetPoolItem(index, &p);
    if (err) return err;
    if (!p) return DME_OK;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->myIndex != p->from) return 9;
    if (ringPut(&p->buffer, data, len)) return DME_ERR_TOO_LONG;
    ringAlign(&p->buffer, 1);
    memcpy(p->data, p->buffer.data, p->buffer.size);
    return DME_OK;
}

int SendAddresses(void);

/* 0x0039d4b0 (1272 B) is the difference of two values big enough to be sent? */
int FieldExceeds(Field *f, void *a, void *b)
{
    double difference = 0;
    double distance;
    double x, y;

    if (!f) return 0;
    if (!a) return 0;
    if (!b) return 0;
    switch (f->type) {
    case 0:
        x = (double)*(char *)a;
        y = (double)*(char *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 1:
        x = (double)*(u8 *)a;
        y = (double)*(u8 *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 2:
        x = (double)*(short *)a;
        y = (double)*(short *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 3:
        x = (double)*(u16 *)a;
        y = (double)*(u16 *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 4:
        x = (double)*(int *)a;
        y = (double)*(int *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 5:
        x = (double)*(u32 *)a;
        y = (double)*(u32 *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 6:
        x = (double)*(float *)a;
        y = (double)*(float *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 7:
        x = (double)*(double *)a;
        y = (double)*(double *)b;
        difference = x - y;
        if (difference < 0) difference = -difference;
        break;
    case 8:
        distance = SQUARE(((short *)a)[0] - ((short *)b)[0]) + SQUARE(((short *)a)[1] - ((short *)b)[1]);
        return !(distance <= f->limit * f->limit);
    case 9:
        distance = SQUARE(((short *)a)[0] - ((short *)b)[0]) + SQUARE(((short *)a)[1] - ((short *)b)[1]) + SQUARE(((short *)a)[2] - ((short *)b)[2]);
        return !(distance <= f->limit * f->limit);
    case 10:
        distance = SQUARE(((int *)a)[0] - ((int *)b)[0]) + SQUARE(((int *)a)[1] - ((int *)b)[1]);
        return !(distance <= f->limit * f->limit);
    case 11:
        distance = SQUARE(((int *)a)[0] - ((int *)b)[0]) + SQUARE(((int *)a)[1] - ((int *)b)[1]) + SQUARE(((int *)a)[2] - ((int *)b)[2]);
        return !(distance <= f->limit * f->limit);
    case 12:
        distance = SQUARE(((float *)a)[0] - ((float *)b)[0]) + SQUARE(((float *)a)[1] - ((float *)b)[1]);
        return !(distance <= f->limit * f->limit);
    case 13:
        distance = SQUARE(((float *)a)[0] - ((float *)b)[0]) + SQUARE(((float *)a)[1] - ((float *)b)[1]) + SQUARE(((float *)a)[2] - ((float *)b)[2]);
        return !(distance <= f->limit * f->limit);
    case 14:
        distance = SQUARE(((double *)a)[0] - ((double *)b)[0]) + SQUARE(((double *)a)[1] - ((double *)b)[1]);
        return !(distance <= f->limit * f->limit);
    case 15:
        distance = SQUARE(((double *)a)[0] - ((double *)b)[0]) + SQUARE(((double *)a)[1] - ((double *)b)[1]) + SQUARE(((double *)a)[2] - ((double *)b)[2]);
        return !(distance <= f->limit * f->limit);
    }
    if (f->mode == 1) return difference != 0;
    return difference > f->limit;
}

/* 0x0039d9a8 (256 B) */
int FieldChanged(Object *o, u8 field)
{
    int i;
    ObjectType *t;
    Field *f;
    char *data, *old;

    if (!o) return 0;
    t = &g_objectTypes[o->type];
    if (!t) return 0;
    f = t->fields[field];
    if (!f) return 0;
    data = (char *)o->data + t->offsets[field];
    if (!data) return 0;
    old = (char *)o->fields + t->offsets[field];
    if (!old) return 0;
    for (i = 0; i < f->count; i++) {
        if (FieldExceeds(f, data, old)) return 1;
        data += f->size;
        old += f->size;
    }
    return 0;
}

extern void DeleteAllRanges(void); /* 0x00395328 */

/* 0x0039daa8 (344 B) writes a packet of a stream; returns its length */
int PackStream(u8 *out, u32 index, int len)
{
    StreamMessage message;
    PoolItem *p = 0;
    u8 *data = 0;
    u8 wraps = 0;

    if (!out) return 0;
    if (len <= 0) return 0;
    if (index >= 2048) return 0;
    if (GetPoolItem(index, &p) || !p) return 0;
    message.index = index;
    message.toAll = p->toAll;
    message.kind = p->kind;
    message.filter = p->filter;
    message.flag2 = p->flag2;
    message.length = len;
    message.size = p->end - p->data;
    message.position = p->position - p->data;
    memcpy(out, &message, sizeof(message));
    if (ringIsWrapped(&p->buffer, &wraps)) return 0;
    if (wraps) {
        if (ringAlign(&p->buffer, 1)) return 0;
        memcpy(p->data, p->buffer.data, p->buffer.size);
    }
    if (ringGetReadPointer(&p->buffer, &data)) return 0;
    memcpy(out + sizeof(message), data, len);
    return len + sizeof(message);
}

extern int g_msgAddress; /* 0x005255d8 */
extern int RtUpdateDirect(u8 wait); /* 0x00386948 */

/* 0x0039dc00 (280 B) tells that a stream is closed */
void SendStreamClosed(int target, u32 index)
{
    PoolItem *p = 0;
    Connection *c = 0;
    int master;
    CloseStreamMessage message;

    if (index >= MAX_OBJECTS) return;
    if (g_objectConnection >= MAX_CONNECTIONS) return;
    if (GetConnection(g_objectConnection, &c)) return;
    if (!c) return;
    if (FindPoolItem(&p, index)) return;
    if (!c) return;
    if (GetMaster(&master, g_objectConnection)) return;
    if (master < 0) return;
    if (master >= MAX_CLIENTS) return;
    if (g_streamKinds[p->kind] && c->myIndex != master && target == -1) target = master;
    message.index = index;
    SendDmeMessage(64, g_objectConnection, target, g_msgCloseStream, sizeof(message), &message);
}

LinkStatus g_linkStatus; /* 0x0050c260 */

/* 0x0039dd18 (152 B) room left in a stream */
int GetStreamSpace(int *out, u32 index)
{
    int err;
    PoolItem *p = 0;
    int space = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (index >= 2048) return DME_ERR_BAD_ARG;
    err = GetPoolItem(index, &p);
    if (err) return err;
    if (!p) return DME_OK;
    if (p->used != 2) return 9;
    if (p->closing) return 9;
    if (!&p->buffer) return 9;
    if (ringGetFree(&p->buffer, &space) == 0) {
        *out = space;
        return DME_OK;
    }
    return 9;
}

/* 0x0039ddb0 (824 B) sends what our streams hold, within their rates */
void UpdateStreams(void)
{
    u32 i;
    int index, target, len;
    int master = 256;
    PoolItem *p = 0;
    ObjectRange *range = 0;
    Connection *c = 0;
    u32 count, size, elapsed;

    if (g_objectConnection >= MAX_CONNECTIONS) return;
    if (GetConnection(g_objectConnection, &c)) return;
    if (!c) return;
    if (FindRange(&range, g_objectConnection, c->myIndex)) return;
    if (!range) return;
    if (range->firstStream >= 2048) return;
    if (GetMaster(&master, g_objectConnection)) return;
    if (master < 0) return;
    if (master >= MAX_CLIENTS) return;
    for (i = 0; i < range->numStreams; i++) {
        index = i + range->firstStream;
        if (GetPoolItem(index, &p)) continue;
        if (!p) continue;
        if (p->used != 2) continue;
        target = p->target;
        if (g_streamKinds[p->kind] && c->myIndex != master && p->toAll) target = master;
        if (!&p->buffer) continue;
        count = 0;
        if (ringGetUsed(&p->buffer, &count)) continue;
        if (count) {
            elapsed = g_time - p->sentTime;
            size = p->minSize < count ? p->minSize : count;
            count = size < 256 ? size : 255;
            if ((double)(count * 1000) < (double)(int)(p->rate * elapsed) * 1.02) {
                len = PackStream(g_streamBuffer, index, count);
                if (SendDmeMessage(80, g_objectConnection, target, g_msgStream, len, g_streamBuffer)) continue;
                p->sentTime = g_time;
                ringSkip(&p->buffer, count);
                ringAlign(&p->buffer, 1);
                memcpy(p->data, p->buffer.data, p->buffer.size);
            }
        } else if (p->closing) {
            RtFree(&p->data);
            ringFree(&p->buffer);
            p->data = 0;
            p->used = 1;
            SendStreamClosed(target, index);
        }
    }
}

int UpdateTries(u8 last);
extern void FreeRangeTable(void); /* 0x00395378 */
int FreeBlocks(void);
extern int RtUpdateTries(void); /* 0x003869d8 */

/* 0x0039e0e8 (568 B) sends the objects which we hold */
void UpdateObjects(void)
{
    int i, j, me;
    Object *o = 0;
    Connection *c = 0;
    ObjectRange *range;
    Client *cl = 0;

    if (g_objectConnection >= MAX_CONNECTIONS) return;
    if (GetConnection(g_objectConnection, &c)) return;
    if (!c) return;
    me = c->myIndex;
    if ((u32)me >= MAX_CLIENTS) return;
    for (i = 0; i < g_numObjects; i++) {
        if (g_objectState[i] == 2 && GetObject(&o, i) == 0 && o &&
            (me == o->holder || (o->holder == -1 && me == o->owner))) {
            if (o->sentTime == 0 || (o->interval && o->sentTime + o->interval < g_time)) {
                SendObject(-1, i);
            } else {
                for (j = 0; j < MAX_CLIENTS; j++) {
                    range = 0;
                    FindRange(&range, g_objectConnection, j);
                    GetClient(g_objectConnection, j, &cl);
                    if (range && cl && j != me && (u8)cl->f65 == 1) SendObject(j, i);
                }
                SendFields(i);
            }
        }
    }
    for (j = 0; j < MAX_CLIENTS; j++) {
        GetClient(g_objectConnection, j, &cl);
        if (cl && j != me && (u8)cl->f65 == 1) cl->f65 = 0;
    }
}

int UpdateLinks(u8 wait);
extern int ReassemblyUpdate(void); /* 0x003a5320 */
int CheckPreviousClient(void);
extern int dmeShutdown(void); /* 0x003864b8 */
int GetNatServer(NatServer **out);

/* 0x0039e320 (648 B) sends our addresses to the clients whose path is not known yet */
int SendAddresses(void)
{
    int err;
    int i;
    AddressMessage message;
    Connection *c = 0;
    Client *cl = 0;
    u32 elapsed;
    char *ip;

    if (!g_directActive) return DME_OK;
    err = GetConnection(0, &c);
    if (!c) return DME_OK;
    if (err) return err;
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (c->myIndex != 256 && i == c->myIndex) continue;
        err = GetClient(0, i, &cl);
        if (err) return err;
        if (!cl) continue;
        if (GetClientPath(0, i) != 2 && cl->active) continue;
        if (!GetClientAddressKind(0, i, 1)) continue;
        if (!GetClientAddressKind(0, i, 0)) continue;
        timeElapsed(&cl->timer, &elapsed);
        if (elapsed <= 300) continue;
        StringToIp((u8 *)&message.local, g_localAddress.a[1].ip);
        StringToIp((u8 *)&message.outside, g_localAddress.a[0].ip);
        message.localPort = g_localAddress.a[1].port;
        message.outsidePort = g_localAddress.a[0].port;
        ip = GetClientIp(0, i, 1);
        SendToAddress(128, ip, GetClientPort(0, i, 1), 0, g_msgAddress, sizeof(message), &message);
        ip = GetClientIp(0, i, 0);
        SendToAddress(128, ip, GetClientPort(0, i, 0), 0, g_msgAddress, sizeof(message), &message);
        timeNow(&cl->timer);
        if ((u32)++cl->f4c >= 85) {
            cl->path = 3;
            err = ForgetClient(0, i);
            if (err) return err;
            memset(cl, 0, sizeof(AddressPair));
            err = GetClient(0, c->myIndex, &cl);
            if (err) return err;
            if (!cl) return DME_OK;
            if (cl->state == 2) SetClientState(0, 0, 0, 0);
        }
    }
    return DME_OK;
}

/* 0x0039e5a8 (416 B) receives on every connection, and keeps their errors */
int UpdateLinks(u8 wait)
{
    int err, result = DME_OK;
    u8 i;
    Connection *c = 0;

    memset(&g_linkStatus, 0, sizeof(g_linkStatus));
    g_linkStatus.size = sizeof(g_linkStatus);
    for (i = 0; i < MAX_CONNECTIONS; i++) {
        err = GetConnection(i, &c);
        if (err) {
            g_linkStatus.errors[i] = err;
            result = err;
        } else if (!c) {
            g_linkStatus.errors[i] = 0;
        } else if (i != 0 && (c->state == 1 || c->state == 2)) {
            err = CheckRtError(RtUpdateConnection(GetConnectionHandle(i), wait), 24);
            if (err) {
                g_linkStatus.errors[i] = err;
                result = err;
            }
        }
    }
    if (g_directActive == 1) {
        err = CheckRtError(RtUpdateDirect(wait), 24);
        if (err) {
            g_linkStatus.direct = err;
            return err;
        }
        err = GetConnection(0, &c);
        if (!c) return result;
        if (!err && (c->state == 1 || c->state == 2)) g_linkStatus.errors[0] = g_linkStatus.direct;
    }
    return result;
}

/* 0x0039e748 (48 B) */
int Receive(void)
{
    int err;

    err = UpdateLinks(0);
    if (err) return err;
    err = UpdateTries(0);
    if (err) return err;
    return DME_OK;
}

extern u32 g_lastTime; /* 0x0041d30c */
int SendKeepAlives(void);
int CheckObjectsReady(void);

/* 0x0039e778 (600 B) does all the periodic work */
int UpdateNetwork(void)
{
    int err, error, i;
    u32 start, now;

    if (!g_dmeInitialized) return 17;
    timeGetMs(&start);
    err = CloseFailedConnections();
    if (err) return err;
    g_messageError = 0;
    err = UpdateLinks(1);
    if (err) return err;
    if (g_messageError == 1) return 12;
    timeGetMs(&now);
    g_time += now - g_lastTime;
    g_lastTime = now;
    SendAddresses();
    if ((int)g_objectConnection < MAX_CONNECTIONS) {
        Connection *c = 0;
        Client *cl = 0;
        int failed = GetConnection(g_objectConnection, &c);

        if (failed) return failed;
        if (!c) return DME_OK;
        if (g_pingTime + 3000 < g_time && c->state == 1 && c->myIndex < c->maxClients) {
            for (i = 0; i < c->maxClients; i++) {
                error = GetClient(g_objectConnection, i, &cl);
                if (error) return error;
                if (cl && i != c->myIndex && cl->active == 1) PingClient(i);
            }
            g_pingTime = g_time;
        }
        if (c->state == 1 && c->myIndex < c->maxClients && g_objectsJoined == 1) {
            UpdateObjects();
            UpdateStreams();
        }
    }
    error = CheckPingTimeouts();
    if (error) return error;
    error = CheckPreviousClient();
    if (error) return error;
    error = SendKeepAlives();
    if (error) return error;
    error = UpdateTries(1);
    if (error) return error;
    error = CheckJoin();
    if (error) return error;
    error = ActivateClients();
    if (error) return error;
    error = CheckObjectsReady();
    if (error) return error;
    error = ReassemblyUpdate();
    if (error) return error;
    return DME_OK;
}

int GetLinkStatus(LinkStatus *out);

/* 0x0039e9d0 (96 B) */
int GetLinkStatus(LinkStatus *out)
{
    if (!out) return 10;
    if (out->size != sizeof(LinkStatus)) return 39;
    *out = g_linkStatus;
    return DME_OK;
}

extern int RtFlush(u8 wait); /* 0x00386a50 */
extern int g_msgDisconnect; /* 0x005255c8 */

/* 0x0039ea30 (528 B) */
int Disconnect(u32 conn)
{
    int err, i;
    NetTime timer;
    LeaveMessage message;
    Connection *c = 0;
    u32 elapsed;
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->state == 1 || c->state == 2 || c->state == 3) {
        if (conn == 0) {
            message.conn = 0;
            message.index = ClientIndexByte(c->myIndex);
            SendToAllPeers(0, 1, 80, 0, 0, g_msgDisconnect, sizeof(message), &message);
            timeStart(&timer);
            do {
                err = CheckRtError(RtFlush(0), 24);
                if (err) return err;
                timeElapsed(&timer, &elapsed);
            } while (elapsed < 500);
            SetMaster(conn, 256);
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (i != c->myIndex) ForgetClient(conn, i);
            }
            g_master = 256;
        } else {
            if (g_directActive) {
                for (i = 0; i < MAX_CLIENTS; i++) {
                    if (i != c->myIndex) ForgetClient(conn, i);
                }
            }
            RtDisconnect(GetConnectionHandle(conn));
        }
    }
    for (i = 0; i < MAX_CLIENTS; i++) {
        GetClient(conn, i, &cl);
        if (cl) memset(cl, 0, sizeof(Client));
    }
    c->state = 0;
    c->myIndex = 256;
    c->master = 256;
    c->onJoin = 0;
    c->onLeave = 0;
    c->numClients = 0;
    c->context = -1;
    return DME_OK;
}

int FreeConnection(u32 conn);
int FreeClient(u32 conn, u32 index);

/* 0x0039ec40 (400 B) stops the library */
int Shutdown(void)
{
    int err, i, j, k;
    Connection *c = 0;

    if (g_dmeInitialized != 1) return 17;
    StopTries();
    for (k = 0; k < MAX_CONNECTIONS; k++) {
        err = GetConnection(k, &c);
        if (err) return err;
        if (c && c->state == 1) Disconnect(k);
    }
    RemoveAllObjects();
    DeleteAllRanges();
    FreeRangeTable();
    for (i = 0; i < MAX_MSG_CLASSES; i++) {
        for (j = 0; j < MAX_MSG_TYPES; j++) {
            if (g_msgInfo[i][j]) RtFree(&g_msgInfo[i][j]);
        }
    }
    g_directActive = 0;
    if (g_pool) {
        FreePool();
        RtFree(&g_pool);
        g_pool = 0;
    }
    for (i = 0; i < MAX_CONNECTIONS; i++) {
        for (j = 0; j < MAX_CLIENTS; j++) FreeClient(i, j);
        FreeConnection(i);
    }
    FreeBlocks();
    g_dmeInitialized = 0;
    err = CheckRtError(dmeShutdown(), 24);
    return err;
}

/* 0x0039edd0 (192 B) error of the transport library as an error of ours; `other` for the unknown ones */
int CheckRtError(int err, int other)
{
    int r = other;

    switch (err) {
    case 0: r = DME_OK; break;
    case 2: r = 23; break;
    case 8: r = 22; break;
    case 25: r = 2; break;
    case 3: r = 33; break;
    case 5: r = 18; break;
    case 6: r = 35; break;
    case 9: r = 10; break;
    case 11: r = 15; break;
    case 12: r = 3; break;
    case 13: r = 14; break;
    case 14:
    case 15:
    case 19: r = 13; break;
    case 16: r = 34; break;
    case 17: r = 26; break;
    case 20:
    case 21: r = 36; break;
    case 18:
    case 22: r = 37; break;
    case 23: r = 16; break;
    case 27:
    case 28: r = 32; break;
    }
    return r;
}

/* 0x0039ee90 (128 B) which address of a client is in use: 0, 1; 2 = none yet, 3 = unknown client */
u8 GetClientPath(u32 conn, u32 index)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return 3;
    if (IsClientIndex(index) != 1) return 3;
    if (GetClient(conn, index, &cl)) return 3;
    if (!cl) return 3;
    return cl->path;
}

/* 0x0039ef10 (136 B) */
void SetClientPath(u32 conn, u32 index, u8 path)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return;
    if (IsClientIndex(index) != 1) return;
    if (path >= 2) return;
    if (GetClient(conn, index, &cl)) return;
    if (cl) cl->path = path;
}

/* 0x0039ef98 (168 B) */
char *GetClientIp(u32 conn, u32 index, u8 path)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return 0;
    if (IsClientIndex(index) != 1) return 0;
    if (path >= 2) return 0;
    if (GetClient(conn, index, &cl)) return 0;
    if (!cl) return 0;
    return cl->address.a[path].ip;
}

/* 0x0039f040 (184 B) */
void SetClientIp(u32 conn, u32 index, u8 path, char *ip)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return;
    if (IsClientIndex(index) != 1) return;
    if (path >= 2) return;
    if (!ip) return;
    if (GetClient(conn, index, &cl)) return;
    if (cl) strncpy(cl->address.a[path].ip, ip, 16);
}

/* 0x0039f0f8 (160 B) kind of an address of a client, 0 when it has none */
u8 GetClientAddressKind(u32 conn, u32 index, u8 path)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return 0;
    if (IsClientIndex(index) != 1) return 0;
    if (path >= 2) return 0;
    if (GetClient(conn, index, &cl)) return 0;
    if (!cl) return 0;
    return cl->address.a[path].kind;
}

void KeepAliveCallback(int unused, char *answer);

/* 0x0039f198 (168 B) */
void SetClientAddressKind(u32 conn, u32 index, u8 path, u8 kind)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return;
    if (IsClientIndex(index) != 1) return;
    if (path >= 2) return;
    if (GetClient(conn, index, &cl)) return;
    if (cl) cl->address.a[path].kind = kind;
}

/* 0x0039f240 (168 B) */
void SetClientPort(u32 conn, u32 index, u8 path, u16 port)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return;
    if (IsClientIndex(index) != 1) return;
    if (path >= 2) return;
    if (GetClient(conn, index, &cl)) return;
    if (cl) cl->address.a[path].port = port;
}

/* 0x0039f2e8 (168 B) */
u16 GetClientPort(u32 conn, u32 index, u8 path)
{
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return 0;
    if (IsClientIndex(index) != 1) return 0;
    if (path >= 2) return 0;
    if (GetClient(conn, index, &cl) || !cl) return 0;
    return cl->address.a[path].port;
}

/* 0x0039f390 (144 B) block of 416 bytes by index, allocated on its first use */
int GetBlock(u32 index, TimeBlock **out)
{
    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (index >= 256) return DME_ERR_BAD_ARG;
    if (!g_blocks[index]) {
        g_blocks[index] = RtMalloc(416);
        if (!g_blocks[index]) return DME_ERR_NO_MEMORY;
    }
    *out = g_blocks[index];
    return DME_OK;
}

/* 0x0039f420 (96 B) */
int FreeBlocks(void)
{
    u32 i;

    for (i = 0; i < 256; i++) {
        if (g_blocks[i]) {
            RtFree(&g_blocks[i]);
            g_blocks[i] = 0;
        }
    }
    return DME_OK;
}

/* 0x0039f480 (56 B) */
int GetConnection(u32 conn, Connection **out)
{
    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (conn >= MAX_CONNECTIONS) return 15;
    *out = g_connections[conn];
    return DME_OK;
}

/* 0x0039f4b8 (144 B) */
int CreateConnection(u32 conn, Connection **out)
{
    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (!g_connections[conn]) {
        g_connections[conn] = RtMalloc(sizeof(Connection));
        if (!g_connections[conn]) return DME_ERR_NO_MEMORY;
    }
    *out = g_connections[conn];
    return DME_OK;
}

/* 0x0039f548 (88 B) */
int FreeConnection(u32 conn)
{
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (g_connections[conn]) RtFree(&g_connections[conn]);
    g_connections[conn] = 0;
    return DME_OK;
}

/* 0x0039f5a0 (136 B) */
int GetClient(u32 conn, u32 index, Client **out)
{
    int err;
    Connection *c = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return 10;
    *out = c->clients[index];
    return DME_OK;
}

int GetPreviousClient(int *out);

/* 0x0039f628 (192 B) */
int CreateClient(u32 conn, u32 index, Client **out)
{
    int err;
    Connection *c = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return 10;
    if (!c->clients[index]) {
        c->clients[index] = RtMalloc(sizeof(Client));
        if (!c->clients[index]) return DME_ERR_NO_MEMORY;
    }
    *out = c->clients[index];
    return DME_OK;
}

/* 0x0039f6e8 (128 B) */
int FreeClient(u32 conn, u32 index)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (c) {
        if (c->clients[index]) RtFree(&c->clients[index]);
        c->clients[index] = 0;
    }
    return DME_OK;
}

/* 0x0039f768 (72 B) */
char *GetConnectionIp(u32 conn)
{
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return 0;
    if (GetConnection(conn, &c) == 0 && c) return c->ip;
    return 0;
}

/* 0x0039f7b0 (104 B) */
int SetConnectionIp(u32 conn, char *ip)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    if (!ip) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_OK;
    strncpy(c->ip, ip, 16);
    return DME_OK;
}

/* 0x0039f818 (160 B) */
int GetClientStatus(u32 conn, u32 index, u8 *out)
{
    int err;
    Client *cl = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    if (IsClientIndex(index) != 1) return DME_ERR_NOT_READY;
    err = GetClient(conn, index, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    *out = cl->status;
    return DME_OK;
}

/* 0x0039f8b8 (152 B) */
int SetClientStatus(u32 conn, u32 index, char status)
{
    int err;
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    if (IsClientIndex(index) != 1) return DME_ERR_NOT_READY;
    err = GetClient(conn, index, &cl);
    if (err) return err;
    if (cl) cl->status = status;
    return DME_OK;
}

/* 0x0039f950 (80 B) */
int SetMaster(u32 conn, int value)
{
    int err;
    Connection *c = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (c) c->master = value;
    return DME_OK;
}

/* 0x0039f9a0 (160 B) drops the client before us in the ring when it is silent for 30 s */
int CheckPreviousClient(void)
{
    int err;
    int previous;
    Connection *c = 0;

    err = GetConnection(0, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->state == 1 && c->myIndex != 256) {
        err = GetPreviousClient(&previous);
        if (err) return err;
        if (previous != 256 && previous != c->myIndex) {
            err = CheckClientTimeout(previous, 30000, 1);
            if (err) return err;
        }
    }
    return DME_OK;
}

/* 0x0039fa40 (296 B) index of the active client before us in the ring, 256 for none */
int GetPreviousClient(int *out)
{
    int err, i, me;
    Connection *c = 0;
    Client *cl = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 256;
    err = GetConnection(0, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->state == 1) {
        me = c->myIndex;
        if (me != 256) {
            for (i = me - 1; i >= 0; i--) {
                err = GetClient(0, i, &cl);
                if (err) return err;
                if (cl && cl->active == 1) {
                    *out = i;
                    break;
                }
            }
            if (*out == 256) {
                for (i = 255; i >= 0; i--) {
                    if (i == me) break;
                    err = GetClient(0, i, &cl);
                    if (err) return err;
                    if (cl && cl->active == 1) {
                        *out = i;
                        break;
                    }
                }
            }
        }
    }
    return DME_OK;
}

/* 0x0039fb68 (216 B) drops a client which is silent for more than `limit` ms */
int CheckClientTimeout(int index, u32 limit, u8 tellOthers)
{
    int err;
    char *ip;
    Client *cl = 0;
    u32 elapsed = 0;

    if (index == 256) return DME_ERR_BAD_ARG;
    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    err = GetClient(0, index, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    timeElapsed(&cl->lastTime, &elapsed);
    if (elapsed > limit) {
        ip = GetClientIp(0, index, GetClientPath(0, index));
        if (ip) {
            err = ClientLeft(0, index, ip, tellOthers);
            if (err) return err;
        }
    }
    return DME_OK;
}

/* 0x0039fc40 (304 B) ends the pings which got no answer in 30 s */
int CheckPingTimeouts(void)
{
    u32 i;
    u32 now;
    char ip[16];

    timeGetMs(&now);
    for (i = 0; i < 127; i++) {
        if (g_pings[i].callback) {
            if ((int)(now - g_pings[i].time - 30000) > 0) {
                IpToString(ip, g_pings[i].ip);
                IpToString(g_senderIp, g_pings[i].ip);
                g_senderPort = g_pings[i].port;
                if (g_pings[i].kind == 1) {
                    g_pings[i].callback(14, ip, 0, 0, g_pings[i].conn, g_pings[i].index);
                } else {
                    ((void (*)(int, char *, int, int))g_pings[i].callback)(14, ip, 0, 0); /* a plain Ping(): four arguments */
                }
                g_pings[i].callback = 0;
            }
        }
    }
    return DME_OK;
}

/* 0x0039fd70 (16 B) answer to a keep-alive: nothing to do */
void KeepAliveCallback(int unused, char *answer)
{
    if (answer) *answer = 0;
}

/* 0x0039fd80 (504 B) every 4 s, a ping to the active clients */
int SendKeepAlives(void)
{
    int i, j, r;
    u32 elapsed;
    u8 status;
    Connection *c = 0;
    Client *cl = 0;

    r = GetConnection(0, &c);
    if (r) return r;
    if (!c) return DME_OK;
    if (c->myIndex != 256 && c->state == 1) {
        elapsed = 0;
        timeElapsed(&g_keepAliveTimer, &elapsed);
        if (elapsed < 4000) return DME_OK;
        {
            if ((int)g_objectConnection < MAX_CONNECTIONS) {
                status = 0;
                for (i = 0; i < c->maxClients; i++) {
                    r = GetClient(0, i, &cl);
                    if (r) return r;
                    if (cl && GetClientStatus(0, i, &status) == 0 && cl->active == 1 && i != c->myIndex) {
                    int bits = status;

                    if (bits & 1) continue;
                        r = Ping(0, i, KeepAliveCallback);
                        if (r) return r;
                    }
                }
            } else {
                for (j = 0; j < c->maxClients; j++) {
                    r = GetClient(0, j, &cl);
                    if (r) return r;
                    if (cl && cl->active == 1 && j != c->myIndex) {
                        r = Ping(0, j, KeepAliveCallback);
                        if (r) return r;
                    }
                }
            }
            timeStart(&g_keepAliveTimer);
        }
    }
    return DME_OK;
}

/* 0x0039ff78 (144 B) *out = 1 when we are the session's master */
int IsMaster(u8 *out)
{
    int err;
    Connection *c = 0;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    err = GetConnection(0, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->state == 1 || c->state == 2) {
        if (c->myIndex != 256 && g_master == c->myIndex) *out = 1;
    }
    return DME_OK;
}

/* 0x003a0008 (240 B) an answer came from an address which we try to reach */
void DirectAnswer(char *ip, u16 port)
{
    u32 i;

    if (ip && *ip) {
        for (i = 0; i < 256; i++) {
            if (strncmp(ip, g_tries[i].ip, 16) == 0 && g_tries[i].state == 2 && port == g_tries[i].port) {
                timeElapsed(&g_tries[i].timer, &g_tries[i].elapsed);
                g_tries[i].state = 3;
                return;
            }
        }
    }
}

/* 0x003a00f8 (584 B) advances the tries to reach addresses directly; last = 1: reports the results */
int UpdateTries(u8 last)
{
    int err;
    u32 i;
    u8 sent;
    u32 elapsed;

    if (g_triesActive != 1) return DME_OK;
    err = CheckRtError(RtUpdateTries(), 24);
    if (err) return err;
    for (i = 0; i < 256; i++) {
        switch (g_tries[i].state) {
        case 1:
            sent = 0;
            if (RtTryAddress(&sent, g_tries[i].ip, g_tries[i].port) == 0 && sent == 1) {
                timeNow(&g_tries[i].timer);
                g_tries[i].state = 2;
            }
            break;
        case 2:
            timeElapsed(&g_tries[i].timer, &elapsed);
            if (elapsed > 10000) {
                g_tries[i].state = 4;
                if (last == 1) {
                    if (g_tries[i].callback) {
                        g_tries[i].callback(14, g_tries[i].ip, 0);
                        g_tries[i].callback = 0;
                    }
                    g_tries[i].state = 0;
                }
            }
            break;
        case 4:
            if (last == 1) {
                if (g_tries[i].callback) {
                    g_tries[i].callback(14, g_tries[i].ip, 0);
                    g_tries[i].callback = 0;
                }
                g_tries[i].state = 0;
            }
            break;
        case 3:
            if (last == 1) {
                if (g_tries[i].callback) {
                    g_tries[i].callback(0, g_tries[i].ip, g_tries[i].elapsed);
                    g_tries[i].callback = 0;
                }
                g_tries[i].state = 0;
            }
            break;
        case 0:
            break;
        default:
            g_tries[i].state = 0;
            break;
        }
    }
    return DME_OK;
}

/* 0x003a0340 (256 B) a free entry for an address, and the next port to try there */
int FindFreeTry(char *ip, u32 *index, u16 *port)
{
    u32 i;
    int found = 0;

    if (!ip) return DME_ERR_BAD_ARG;
    if (!index) return DME_ERR_BAD_ARG;
    if (!port) return DME_ERR_BAD_ARG;
    if (!*(u8 *)ip) return DME_ERR_BAD_ARG;
    *index = 0;
    *port = 0;
    for (i = 0; i < 256; i++) {
        if (g_tries[i].state == 0) {
            *index = i;
            found = 1;
        }
        if (strncmp(ip, g_tries[i].ip, 16) == 0 && g_tries[i].port >= *port) *port = g_tries[i].port + 1;
    }
    if (found) return DME_OK;
    return DME_ERR_NOT_READY;
}

/* 0x003a0440 (280 B) ends every try */
int StopTries(void)
{
    int err;
    u32 i;

    for (i = 0; i < 256; i++) {
        if (g_tries[i].state == 1 || g_tries[i].state == 2) g_tries[i].state = 4;
        if (g_tries[i].state == 4) {
            if (g_tries[i].callback) {
                g_tries[i].callback(14, g_tries[i].ip, 0);
                g_tries[i].callback = 0;
            }
            g_tries[i].state = 0;
        }
    }
    if (g_triesActive == 1) {
        err = CheckRtError(RtStopTries(), 24);
        if (err) return err;
        g_triesActive = 0;
    }
    memset(g_tries, 0, sizeof(g_tries));
    return DME_OK;
}

/* 0x003a0558 (376 B) while we join: done when every client has answered, failed when one can not be reached */
int CheckJoin(void)
{
    int err, i, waiting;
    Connection *c = 0;
    Client *cl = 0;

    err = GetConnection(0, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->myIndex == 256) return DME_OK;
    err = GetClient(0, c->myIndex, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    if (cl->active == 0) {
        waiting = 0;
        for (i = 0; i < 256; i++) {
            err = GetClient(0, i, &cl);
            if (err) return err;
            if (cl && c->myIndex != i) {
                if (GetClientPath(0, i) == 3) {
                    ConnectDone(0, 0, 0, 1);
                    Disconnect(0);
                    return DME_OK;
                }
                if (GetClientAddressKind(0, i, 1) && GetClientAddressKind(0, i, 0) && GetClientPath(0, i) == 2) waiting++;
            }
        }
        if (waiting == 0) ConnectDone(0, c->myIndex, 1, 0);
    }
    return DME_OK;
}

/* 0x003a06d0 (360 B) once we are in: announces the clients whose address answered */
int ActivateClients(void)
{
    int err, i;
    u8 path;
    Connection *c = 0;
    Client *cl = 0;

    err = GetConnection(0, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->myIndex == 256) return DME_OK;
    err = GetClient(0, c->myIndex, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    if (g_connecting == 0 && g_joined) {
        for (i = 0; i < 256; i++) {
            err = GetClient(0, i, &cl);
            if (err) return err;
            if (cl && c->myIndex != i) {
                if (cl->active) cl->active = 0;
                path = GetClientPath(0, i);
                if (path < 2 && cl->active == 0 && GetClientAddressKind(0, i, 1) && GetClientAddressKind(0, i, 0))
                    ClientJoined(0, i, GetClientIp(0, i, path));
            }
        }
        g_joined = 0;
    }
    return DME_OK;
}

int GetClientState(u32 conn, u32 index, int *out);

/* 0x003a0838 (264 B) a client left: ends our own join when it was with the master */
int ClientLeftWhileJoining(u32 conn, int index)
{
    int err;
    Connection *c = 0;
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (IsClientIndex(index) != 1) return DME_ERR_BAD_ARG;
    if (conn != 0) return DME_ERR_BAD_ARG;
    err = GetConnection(0, &c);
    if (err) return err;
    if (!c) return DME_OK;
    if (c->myIndex == 256) {
        ConnectDone(0, 0, 0, 1);
        Disconnect(0);
        return DME_OK;
    }
    err = GetClient(0, c->myIndex, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    if (cl->active == 0 && g_master == index) {
        ConnectDone(0, 0, 0, 1);
        Disconnect(0);
    }
    return DME_OK;
}

/* 0x003a0940 (404 B) state of a client: 0 waiting, 1 connected, 2 connecting, 3 unreachable */
int GetClientState(u32 conn, u32 index, int *out)
{
    int err, path, kind0, kind1;
    Client *cl = 0;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (IsClientIndex(index) != 1) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    *out = 0xffffff;
    err = GetClient(conn, index, &cl);
    if (err) return err;
    if (!cl) return DME_OK;
    path = GetClientPath(conn, index);
    kind1 = GetClientAddressKind(conn, index, 1);
    kind0 = GetClientAddressKind(conn, index, 0);
    if (!kind1 && !kind0 && path == 1 && !cl->active) {
        *out = 0;
        return DME_OK;
    }
    if (!kind1 && !kind0 && path == 3 && !cl->active) {
        *out = 3;
        return DME_OK;
    }
    if (kind1 && kind0 && path != 3 && !cl->active) {
        *out = 2;
        return DME_OK;
    }
    if (kind1 && kind0 && path != 3 && path != 2 && cl->active) {
        *out = 1;
        return DME_OK;
    }
    return 30;
}

/* 0x003a0ae0 (480 B) forgets a client's addresses in the transport library, unless another one shares them */
int ForgetClient(u32 conn, u32 index)
{
    int i, same = 0;
    char *ip;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (IsClientIndex(index) != 1) return DME_ERR_BAD_ARG;
    if (g_directActive == 1) {
        if (GetClientAddressKind(conn, index, 0)) {
            ip = GetClientIp(conn, index, 0);
            RtForgetAddress(ip, GetClientPort(conn, index, 0));
        }
        for (i = 0; i < 256; i++) {
            if (index != i) {
                char *mine = GetClientIp(conn, index, 1);
                char *other = GetClientIp(conn, i, 1);

                if (mine && other && GetClientAddressKind(conn, i, 1)) {
                    mine = GetClientIp(conn, index, 1);
                    if (strncmp(mine, GetClientIp(conn, i, 1), 16) == 0) {
                        u16 port = GetClientPort(conn, index, 1);

                        if (port == GetClientPort(conn, i, 1)) same++;
                    }
                }
            }
        }
        if (GetClientAddressKind(conn, index, 1) && same == 0) {
            ip = GetClientIp(conn, index, 1);
            RtForgetAddress(ip, GetClientPort(conn, index, 1));
        }
    }
    return DME_OK;
}

/* 0x003a0cc0 (336 B) tells the game once that every client's objects have arrived */
int CheckObjectsReady(void)
{
    int err, i = 0;
    Connection *c = 0;
    Client *cl = 0;

    if ((int)g_objectConnection < 0) return DME_ERR_NOT_READY;
    if ((int)g_objectConnection < MAX_CONNECTIONS && !g_objectsReady) {
        err = GetConnection(g_objectConnection, &c);
        if (err) return err;
        if (!c) return DME_OK;
        if ((u32)c->myIndex >= 256) return DME_ERR_NOT_READY;
        err = GetClient(g_objectConnection, c->myIndex, &cl);
        if (err) return err;
        if (!cl) return DME_OK;
        if (cl->state != 3 && cl->state != 4) return DME_OK;
        for (; i < 256; i++) {
            if (i != c->myIndex) {
                err = GetClient(g_objectConnection, i, &cl);
                if (err) return err;
                if (cl && cl->active == 1 && cl->state == 0) return DME_OK;
            }
        }
        g_objectsReady = 1;
        if (g_onObjectsReady) g_onObjectsReady(0);
    }
    return DME_OK;
}

/* 0x003a0e10 (168 B) */
int FreePool(void)
{
    u32 i;

    if (!g_pool) return DME_OK;
    for (i = 0; i < 2048; i++) {
        if (g_pool[i].data) RtFree(&g_pool[i].data);
        if (&g_pool[i].buffer) ringFree(&g_pool[i].buffer);
    }
    return DME_OK;
}

/* 0x003a0eb8 (120 B) closes the connections which failed */
int CloseFailedConnections(void)
{
    u32 i;
    Connection *c = 0;

    for (i = 0; i < MAX_CONNECTIONS; i++) {
        if (GetConnection(i, &c) == 0 && c && c->state == 3) Disconnect(i);
    }
    return DME_OK;
}

/* 0x003a0f30 (8 B) */
int IsClientIndex(u32 index)
{
    return index < MAX_CLIENTS;
}

/* 0x003a0f38 (8 B) */
u8 ClientIndexByte(int index)
{
    return index;
}

int IsConnectionIndex(u32 conn);

/* 0x003a0f40 (8 B) */
int IsConnectionIndex(u32 conn)
{
    return conn < MAX_CONNECTIONS;
}

/* 0x003a0f48 (32 B) */
int GetNatServer(NatServer **out)
{
    if (!out) return DME_ERR_BAD_ARG;
    *out = &g_natServer;
    return DME_OK;
}

/* 0x003a0f68 (248 B) reserves a run of `count` free objects: its first index, or -1 */
int ReserveObjects(int count)
{
    int i, j, k, isFree;

    if (count < 0 || count >= MAX_OBJECTS) return 256;
    for (i = 0; i < MAX_OBJECTS - count; i++) {
        if (g_objectState[i] == 0) {
            isFree = 1;
            for (j = i + 1; j < i + count; j++) {
                if (g_objectState[j] != 0) {
                    isFree = 0;
                    break;
                }
            }
            if (isFree) {
                for (k = i; k < i + count; k++) g_objectState[k] = 1;
                return i;
            }
        }
    }
    return -1;
}
