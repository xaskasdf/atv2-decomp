// cc: 2.96 -O2 -G0
/* libnet: the EE side of inet.irx. A command's arguments and results share one buffer of words given by the caller;
   word 0 of the answer is the result. The names of the functions are ours where the executable has none. */
#include "../../include/kernel.h"

typedef unsigned int u32;

extern u32 strlen(const char *);
extern char *strcpy(char *, const char *);
extern void *memcpy(void *, const void *, u32);

#define ERR_RPC  (-542)
#define ERR_SIZE (-543)

/* 0x0037a268 (128 B) */
static int CallRpc(struct MClient *c, int func, int *buf, int send, int recv)
{
    int max = c->bufferSize;
    send = (send + 15) & ~15;
    recv = (recv + 15) & ~15;
    if (max < send || max < recv) {
        scePrintf("CallRpc() in Libnet send:%d, recv:%d, max:%d\n", send, recv, max);
        return ERR_SIZE;
    }
    return sceSifMCallRpc(c, func, 0, buf, send, buf, recv, 0, 0);
}

/* 0x0037a2e8 (88 B) data to word `at` of the buffer */
static int PutData(struct MClient *c, int *buf, int at, const void *data, int size)
{
    int room = c->bufferSize - at * 4;
    if (!data) return 0;
    if (size < 0 || room < size) return ERR_SIZE;
    memcpy(buf + at, data, size);
    return 0;
}

/* 0x0037a340 (88 B) */
static int GetData(struct MClient *c, void *data, int *buf, int at, int size)
{
    int room = c->bufferSize - at * 4;
    if (!data) return 0;
    if (size < 0 || room < size) return ERR_SIZE;
    memcpy(data, buf + at, size);
    return 0;
}

/* 0x0037a398 (144 B) */
static int PutString(struct MClient *c, int *buf, int at, const char *str)
{
    int room = c->bufferSize - at * 4, size;
    if (!str) return 0;
    size = strlen(str) + 1;
    if (size < 0) return ERR_SIZE;
    if (room < size) return ERR_SIZE;
    strcpy((char *)(buf + at), str);
    return size;
}

/* 0x0037a428 (56 B) copy a string out of the reply; at: its place in words */
static int GetString(struct MClient *c, char *str, int *buf, int at)
{
    int offset = at * 4;
    if (!str) return 0;
    strcpy(str, (char *)buf + offset);
    return 0;
}

/* 0x0037a460 (168 B) */
int sceInetName2Address(struct MClient *c, int *buf, int flags, void *addr, const char *name, int ms, int retries)
{
    int r;
    buf[0] = flags;
    buf[1] = ms;
    buf[2] = retries;
    r = PutString(c, buf, 5, name);
    if (r < 0) return r;
    buf[4] = r;
    if (CallRpc(c, 6, buf, r + 20, 20) < 0) return ERR_RPC;
    r = GetData(c, addr, buf, 1, 16);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037a508 (168 B) */
int sceInetAddress2String(struct MClient *c, int *buf, char *str, int size, const void *addr)
{
    int r;
    buf[0] = size;
    r = PutData(c, buf, 1, addr, 16);
    if (r < 0) return r;
    if (CallRpc(c, 7, buf, 20, size + 20) < 0) return ERR_RPC;
    r = GetString(c, str, buf, 5);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037a5b0 (176 B) */
int sceInetAddress2Name(struct MClient *c, int *buf, int flags, char *name, int size, const void *addr, int ms, int retries)
{
    int r;
    buf[0] = flags;
    buf[1] = size;
    buf[2] = ms;
    buf[3] = retries;
    r = PutData(c, buf, 4, addr, 16);
    if (r < 0) return r;
    if (CallRpc(c, 18, buf, 32, size + 32) < 0) return ERR_RPC;
    r = GetString(c, name, buf, 8);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037a660 (120 B) */
int sceInetCreate(struct MClient *c, int *buf, const void *param)
{
    int r = PutData(c, buf, 1, param, 64);
    if (r < 0) return r;
    if (CallRpc(c, 1, buf, 68, 4) < 0) return ERR_RPC;
    return buf[0] ? buf[0] : -540;
}

/* 0x0037a6d8 (72 B) */
int sceInetOpen(struct MClient *c, int *buf, int connection, int ms)
{
    buf[0] = connection;
    buf[1] = ms;
    if (CallRpc(c, 2, buf, 8, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037a720 (72 B) */
int sceInetClose(struct MClient *c, int *buf, int connection, int ms)
{
    buf[0] = connection;
    buf[1] = ms;
    if (CallRpc(c, 3, buf, 8, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037a768 (200 B) */
int sceInetRecv(struct MClient *c, int *buf, int connection, void *data, int size, int *flags, int ms)
{
    int r;
    buf[0] = connection;
    if (flags) buf[1] = *flags;
    else buf[1] = 0;
    buf[2] = size;
    buf[3] = ms;
    if (CallRpc(c, 4, buf, 16, size + 8) < 0) return ERR_RPC;
    if (buf[0] < 0) return buf[0];
    if (flags) *flags = buf[1];
    r = GetData(c, data, buf, 2, buf[0]);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037a830 (272 B) */
int sceInetRecvFrom(struct MClient *c, int *buf, int connection, void *data, int size, int *flags, void *addr, int *port, int ms)
{
    int r;
    buf[0] = connection;
    if (flags) buf[1] = *flags;
    else buf[1] = 0;
    buf[2] = size;
    buf[3] = ms;
    if (CallRpc(c, 13, buf, 16, size + 28) < 0) return ERR_RPC;
    if (buf[0] < 0) return buf[0];
    if (flags) *flags = buf[1];
    r = GetData(c, addr, buf, 2, 16);
    if (r < 0) return r;
    if (port) *port = buf[6];
    r = GetData(c, data, buf, 7, buf[0]);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037a940 (168 B) */
int sceInetSend(struct MClient *c, int *buf, int connection, const void *data, int size, int *flags, int ms)
{
    int r;
    buf[0] = connection;
    if (flags) buf[1] = *flags;
    else buf[1] = 0;
    buf[2] = size;
    buf[3] = ms;
    r = PutData(c, buf, 4, data, size);
    if (r < 0) return r;
    if (CallRpc(c, 5, buf, size + 16, 8) < 0) return ERR_RPC;
    if (flags) *flags = buf[1];
    return buf[0];
}

/* 0x0037a9e8 (232 B) */
int sceInetSendTo(struct MClient *c, int *buf, int connection, const void *data, int size, int *flags, const void *addr, int port, int ms)
{
    int r;
    buf[0] = connection;
    if (flags) buf[1] = *flags;
    else buf[1] = 0;
    buf[2] = size;
    buf[3] = ms;
    buf[4] = port;
    r = PutData(c, buf, 5, addr, 16);
    if (r < 0) return r;
    r = PutData(c, buf, 9, data, size);
    if (r < 0) return r;
    if (CallRpc(c, 14, buf, size + 36, 8) < 0) return ERR_RPC;
    if (flags) *flags = buf[1];
    return buf[0];
}

/* 0x0037aad0 (72 B) */
int sceInetAbort(struct MClient *c, int *buf, int connection, int flags)
{
    buf[0] = connection;
    buf[1] = flags;
    if (CallRpc(c, 15, buf, 8, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037ab18 (176 B) */
int sceInetControl(struct MClient *c, int *buf, int id, int code, void *data, int size)
{
    int r;
    buf[0] = id;
    buf[1] = code;
    buf[2] = size;
    r = PutData(c, buf, 3, data, size);
    if (r < 0) return r;
    if (CallRpc(c, 19, buf, size + 12, size + 12) < 0) return ERR_RPC;
    r = GetData(c, data, buf, 3, size);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037abc8 (144 B) */
int sceInetGetInterfaceList(struct MClient *c, int *buf, void *list, int count)
{
    int r;
    buf[0] = count;
    if (CallRpc(c, 8, buf, 4, count * 4 + 4) < 0) return ERR_RPC;
    if (buf[0] < 0) return buf[0];
    r = GetData(c, list, buf, 1, buf[0] * 4);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037ac58 (176 B) */
int sceInetInterfaceControl(struct MClient *c, int *buf, int id, int code, void *data, int size)
{
    int r;
    buf[0] = id;
    buf[1] = code;
    buf[2] = size;
    r = PutData(c, buf, 3, data, size);
    if (r < 0) return r;
    if (CallRpc(c, 9, buf, size + 12, size + 12) < 0) return ERR_RPC;
    r = GetData(c, data, buf, 3, size);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037ad08 (160 B) */
int sceInetGetRoutingTable(struct MClient *c, int *buf, void *list, int count)
{
    int r;
    buf[0] = count;
    if (CallRpc(c, 10, buf, 4, count * 72 + 4) < 0) return ERR_RPC;
    if (buf[0] < 0) return buf[0];
    r = GetData(c, list, buf, 1, buf[0] * 72);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037ada8 (144 B) */
int sceInetGetNameServers(struct MClient *c, int *buf, void *list, int count)
{
    int r;
    buf[0] = count;
    if (CallRpc(c, 11, buf, 4, count * 16 + 4) < 0) return ERR_RPC;
    if (buf[0] < 0) return buf[0];
    r = GetData(c, list, buf, 1, buf[0] * 16);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037ae38 (72 B) */
int sceInetCommand12(struct MClient *c, int *buf, int id)
{
    buf[0] = id;
    if (CallRpc(c, 12, buf, 4, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037ae80 (152 B) */
int sceInetGetLog(struct MClient *c, int *buf, void *data, int size, int ms)
{
    int r;
    buf[0] = size;
    buf[1] = ms;
    if (CallRpc(c, 17, buf, 8, size + 4) < 0) return ERR_RPC;
    r = GetData(c, data, buf, 1, size);
    if (r < 0) return r;
    return buf[0];
}

/* 0x0037af18 (64 B) */
int sceInetCommand16(struct MClient *c, int *buf)
{
    if (CallRpc(c, 16, buf, 0, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037af58 (72 B) */
int sceInetCommand50(struct MClient *c, int *buf, int id)
{
    buf[0] = id;
    if (CallRpc(c, 50, buf, 4, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037afa0 (72 B) */
int sceInetCommand51(struct MClient *c, int *buf, int id)
{
    buf[0] = id;
    if (CallRpc(c, 51, buf, 4, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037afe8 (72 B) */
int sceInetCommand52(struct MClient *c, int *buf, int id)
{
    buf[0] = id;
    if (CallRpc(c, 52, buf, 4, 4) < 0) return ERR_RPC;
    return buf[0];
}

#define DELAY() { int i = 0x10000; while (i--) ; }

/* 0x0037b030 (192 B) */
int sceLibnetInitialize(struct MClient *c, u32 size, int stackSize, int priority)
{
    if (size < 128) return ERR_SIZE;
    for (;;) {
        if (sceSifMBindRpcParam(c, 0x80001201, 0, size, stackSize, priority) < 0) return -540;
        if (c->serve) break;
        DELAY();
        sceSifMUnBindRpc(c, 0);
    }
    return 0;
}

/* 0x0037b0f0 (128 B) */
int sceLibnetTerminate(struct MClient *c)
{
    int r;
    for (;;) {
        r = sceSifMUnBindRpc(c, 0);
        if (r < 0) return -540;
        if (r == 1) break;
        DELAY();
    }
    return 0;
}

/* 0x0037b170 (64 B) */
int sceInetRegisterNetBuf(struct MClient *c, int *buf)
{
    if (CallRpc(c, 30, buf, 0, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037b1b0 (64 B) */
int sceInetUnregisterNetBuf(struct MClient *c, int *buf)
{
    if (CallRpc(c, 31, buf, 0, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037b1f0 (72 B) */
int sceInetCommand32(struct MClient *c, int *buf, int id)
{
    buf[0] = id;
    if (CallRpc(c, 32, buf, 4, 4) < 0) return ERR_RPC;
    return buf[0];
}

/* 0x0037b238 (136 B) */
static int CallForWords(struct MClient *c, int *buf, int *words, int count, int func)
{
    int i;
    if (CallRpc(c, func, buf, 0, count * 4 + 4) < 0) return ERR_RPC;
    for (i = 0; i < count; i++) words[i] = buf[i + 1];
    return buf[0];
}

/* 0x0037b2c0 (24 B) */
int sceInetWaitInterface33(struct MClient *c, int *buf, int *ids, int count) { return CallForWords(c, buf, ids, count, 33); }

/* 0x0037b2d8 (24 B) */
int sceInetWaitInterface34(struct MClient *c, int *buf, int *ids, int count) { return CallForWords(c, buf, ids, count, 34); }

/* 0x0037b2f0 (224 B) the first interface which is up: -1 = error, -2 = none */
static int FindInterface(struct MClient *c, int *buf, int *id)
{
    int ids[256], flags, count, i;
    count = sceInetGetInterfaceList(c, buf, ids, 256);
    if (count < 0) return -1;
    if (count == 0) return -2;
    for (i = 0; i < count; i++) {
        if (sceInetInterfaceControl(c, buf, ids[i], 8, &flags, 4) < 0) return -1;
        if (flags & 2) break;
    }
    if (i == count) return -2;
    *id = ids[i];
    return 0;
}

/* 0x0037b3d0 (32 B) */
static int GetAddress(struct MClient *c, int *buf, int id, void *addr) { return sceInetInterfaceControl(c, buf, id, 9, addr, 16); }

/* 0x0037b3f0 (152 B) */
static int WaitGetAddressUp(struct MClient *c, int *buf, int *id, int count, void *addr)
{
    int r = FindInterface(c, buf, id);
    if (r < 0) {
        r = sceInetWaitInterface34(c, buf, id, count);
        if (r < 0) return r;
    }
    r = GetAddress(c, buf, *id, addr);
    if (r < 0) return r;
    return 0;
}

/* 0x0037b488 (104 B) */
static int WaitGetAddress(struct MClient *c, int *buf, int *id, int count, void *addr)
{
    int r = sceInetWaitInterface34(c, buf, id, count);
    if (r < 0) return r;
    r = GetAddress(c, buf, *id, addr);
    if (r < 0) return r;
    return 0;
}

/* 0x0037b4f0 (128 B) */
int sceLibnetWaitInterface(struct MClient *c, int *buf, int *id, int count)
{
    int r;
    if (!id) return -540;
    r = FindInterface(c, buf, id);
    if (r < 0) {
        r = sceInetWaitInterface33(c, buf, id, count);
        if (r < 0) return r;
    }
    return 0;
}

/* 0x0037b570 (56 B) */
int sceLibnetWaitGetAddress(struct MClient *c, int *buf, int *id, int count, void *addr, int flags)
{
    int r;
    if (flags & 2) r = WaitGetAddressUp(c, buf, id, count, addr);
    else r = WaitGetAddress(c, buf, id, count, addr);
    return r;
}
