// cc: 2.96 -O2 -G0
/* Sockets of the network library (build of Oct  9 2002 13:04:05) */
#include "net.h"

#define TCP_HEADERS 40                  /* bytes of the IP and TCP headers of a packet */
#define UDP_HEADERS 28                  /* bytes of the IP and UDP headers */

#define BUILD_DATE "Oct  9 2002"
#define BUILD_TIME "13:04:05"

extern const char *g_net_version; /* 0x004144b0 */
extern int g_net_users; /* 0x004144b4 */
NetStats g_net_stats; /* 0x00505540 */
extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */
extern int memFree(void *p); /* 0x0037cd98 */
extern int statsStart(void); /* 0x0037dc08 */
extern int statsAdd(u32 sent, u32 received, u32 overhead); /* 0x0037dc90 */
extern int statsUpdate(void); /* 0x0037dd08 */
extern int devInit(void); /* 0x0037df98 */
extern int devShutdown(void); /* 0x0037dfb0 */
extern int devOpen(int *device, char *address, u16 port, NetType *type); /* 0x0037dfc8 */
extern int devClose(int device); /* 0x0037dfe0 */
extern int devSend(int device, void *buf, u16 size, u16 *sent); /* 0x0037dff8 */
extern int devSendTo(int device, char *address, u16 port, void *buf, u16 size, u16 *sent); /* 0x0037e010 */
extern int devSendShort(int device, u8 *done, char *address, u16 value); /* 0x0037e030 */
extern int devRecv(int device, void *buf, u16 size, u16 *received); /* 0x0037e048 */
extern int devRecvFrom(int device, char *address, u16 *port, void *buf, u16 size, u16 *received); /* 0x0037e060 */
extern int devRecvShort(int device, u8 *done, char *address, u16 *value); /* 0x0037e078 */
extern int devPending(int device, u16 *size); /* 0x0037e090 */
extern int devGetLocalAddress(char *out); /* 0x0037e0a8 */
extern int devGetGateway(char *out); /* 0x0037e0c0 */
extern int devResolve(char *name, char *address); /* 0x0037e0d8 */
extern int devGetPeer(int device, char *address); /* 0x0037e0f0 */
extern int devReset(void); /* 0x0037e108 */
int netAllocSocket(NetSocket **out);
int netFreeSocket(NetSocket *s);
int netFromHandle(NetSocket *handle, NetSocket **out);
int netGetSocket(NetSocket *handle, NetSocket **out);
int netIsOpen(NetSocket *s);
int netDefaultType(NetType *t);

/* 0x0037d0c8 (16 B) the text itself */
const char *netGetVersionText(void)
{
    return g_net_version;
}

/* 0x0037d0d8 (344 B) "MM.DD.YYYY.hh.mm.ss" of the library's build */
int netGetVersion(char *out, short size)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char month[16];
    char text[32];
    const char *date, *time;

    if (out == 0) return SOCK_ERR_ARG;
    date = BUILD_DATE;
    time = BUILD_TIME;
    sprintf(month, "%.3s", date);
    sprintf(text, "%.2d.%.2d.%.4s.%.2s.%.2s.%.2s", (strstr(months, month) - months) / 3 + 1, atoi(date + 4), date + 7, time,
             time + 3, time + 6);
    strncpy(out, text, size);
    return SOCK_OK;
}

/* 0x0037d230 (96 B) counts its users; the first starts the device */
int netInit(void)
{
    int r;

    if (g_net_users == 0) {
        r = devInit();
        if (r != 0) return r;
        r = statsStart();
        if (r != 0) return r;
    }
    g_net_users++;
    return SOCK_OK;
}

/* 0x0037d290 (72 B) the last user stops the device */
int netShutdown(void)
{
    int r;

    if (g_net_users <= 0) return SOCK_ERR_STATE;
    g_net_users--;
    if (g_net_users == 0) {
        r = devShutdown();
        if (r != 0) return r;
    }
    return SOCK_OK;
}

/* 0x0037d2d8 (240 B) type 0: a stream */
int netOpen(NetSocket **out, char *address, u16 port, NetType *type)
{
    NetSocket *handle;
    NetSocket *s = 0;
    int r;

    if (out == 0) return SOCK_ERR_ARG;
    *out = 0;
    r = netAllocSocket(&handle);
    if (r != 0) return r;
    r = netFromHandle(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (type != 0) {
        s->type = *type;
    } else {
        r = netDefaultType(&s->type);
        if (r != 0) return r;
    }
    r = devOpen(&s->device, address, port, &s->type);
    if (r != 0) return r;
    s->port = port;
    s->open = 1;
    *out = handle;
    return SOCK_OK;
}

/* 0x0037d3c8 (104 B) closes the socket and frees it */
int netClose(NetSocket *handle)
{
    NetSocket *s = 0;
    int r;

    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    r = devClose(s->device);
    if (r != 0) return r;
    s->open = 0;
    s->valid = 0;
    return netFreeSocket(handle);
}

/* 0x0037d430 (168 B) sends to a stream; counts 40 bytes of IP and TCP headers */
int netSend(NetSocket *handle, void *buf, u16 size, u16 *sent)
{
    NetSocket *s = 0;
    int r;

    if (sent == 0) return SOCK_ERR_ARG;
    *sent = 0;
    if (buf == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_STREAM && s->type.kind != SOCK_LISTEN) return SOCK_ERR_WRONG_KIND;
    r = devSend(s->device, buf, size, sent);
    if (r != 0) return r;
    return statsAdd(*sent, 0, TCP_HEADERS);
}

/* 0x0037d4d8 (200 B) sends a datagram; counts 28 bytes of IP and UDP headers */
int netSendTo(NetSocket *handle, char *address, u16 port, void *buf, u16 size, u16 *sent)
{
    NetSocket *s = 0;
    int r;

    if (address == 0) return SOCK_ERR_ARG;
    if (sent == 0) return SOCK_ERR_ARG;
    *sent = 0;
    if (buf == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_DATAGRAM) return SOCK_ERR_WRONG_KIND;
    r = devSendTo(s->device, address, port, buf, size, sent);
    if (r != 0) return r;
    return statsAdd(*sent, 0, UDP_HEADERS);
}

/* 0x0037d5a0 (168 B) sends a message of two bytes; counts 28 bytes */
int netSendShort(NetSocket *handle, u8 *done, char *address, u16 value)
{
    NetSocket *s = 0;
    int r;

    if (done == 0) return SOCK_ERR_ARG;
    *done = 0;
    if (address == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_SHORT) return SOCK_ERR_WRONG_KIND;
    r = devSendShort(s->device, done, address, value);
    if (r != 0) return r;
    return statsAdd(UDP_HEADERS, 0, 0);
}

/* 0x0037d648 (168 B) receives from a stream */
int netRecv(NetSocket *handle, void *buf, u16 size, u16 *received)
{
    NetSocket *s = 0;
    int r;

    if (received == 0) return SOCK_ERR_ARG;
    *received = 0;
    if (buf == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_STREAM && s->type.kind != SOCK_LISTEN) return SOCK_ERR_WRONG_KIND;
    r = devRecv(s->device, buf, size, received);
    if (r != 0) return r;
    return statsAdd(0, *received, TCP_HEADERS);
}

/* 0x0037d6f0 (200 B) receives a datagram */
int netRecvFrom(NetSocket *handle, char *address, u16 *port, void *buf, u16 size, u16 *received)
{
    NetSocket *s = 0;
    int r;

    if (address == 0) return SOCK_ERR_ARG;
    if (received == 0) return SOCK_ERR_ARG;
    *received = 0;
    if (buf == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_DATAGRAM) return SOCK_ERR_WRONG_KIND;
    r = devRecvFrom(s->device, address, port, buf, size, received);
    if (r != 0) return r;
    return statsAdd(0, *received, UDP_HEADERS);
}

/* 0x0037d7b8 (200 B) receives a message of two bytes; *done is 0 when there is none */
int netRecvShort(NetSocket *handle, u8 *done, char *address, u16 *value)
{
    NetSocket *s = 0;
    int r;

    if (done == 0) return SOCK_ERR_ARG;
    *done = 0;
    if (address == 0) return SOCK_ERR_ARG;
    if (value == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_SHORT) return SOCK_ERR_WRONG_KIND;
    r = devRecvShort(s->device, done, address, value);
    if (r != 0) return r;
    if (*done == 1) {
        r = statsAdd(0, UDP_HEADERS, 0);
        if (r != 0) return r;
    }
    return SOCK_OK;
}

/* 0x0037d880 (88 B) bytes which can be read now */
int netPending(NetSocket *handle, u16 *size)
{
    NetSocket *s = 0;
    int r;

    if (size == 0) return SOCK_ERR_ARG;
    *size = 0;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    return devPending(s->device, size);
}

/* 0x0037d8d8 (24 B) the address of this machine, as text */
int netGetLocalAddress(char *out)
{
    return devGetLocalAddress(out);
}

/* 0x0037d8f0 (24 B) the address of the gateway, as text */
int netGetGateway(char *out)
{
    return devGetGateway(out);
}

/* 0x0037d908 (24 B) the address of a host name, as text */
int netResolve(char *name, char *address)
{
    return devResolve(name, address);
}

/* 0x0037d920 (112 B) the address of the other side of a stream, as text */
int netGetPeer(NetSocket *handle, char *address)
{
    NetSocket *s = 0;
    int r;

    if (address == 0) return SOCK_ERR_ARG;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    if (s->type.kind != SOCK_STREAM && s->type.kind != SOCK_LISTEN) return SOCK_ERR_WRONG_KIND;
    return devGetPeer(s->device, address);
}

/* 0x0037d990 (176 B) the traffic up to now */
int netGetStats(NetStats *out)
{
    int r;

    if (out == 0) return SOCK_ERR_ARG;
    r = statsUpdate();
    if (r != 0) return r;
    *out = g_net_stats;
    return r;
}

/* 0x0037da40 (24 B) resets the device */
int netReset(void)
{
    return devReset();
}

/* 0x0037da58 (96 B) where the socket keeps its device */
int netGetDevice(NetSocket *handle, int **device)
{
    NetSocket *s = 0;
    int r;

    if (device == 0) return SOCK_ERR_ARG;
    *device = 0;
    r = netGetSocket(handle, &s);
    if (r != 0) return r;
    if (s == 0) return SOCK_ERR_NULL;
    *device = &s->device;
    return r;
}

/* 0x0037dab8 (112 B) a new socket, not open yet */
int netAllocSocket(NetSocket **out)
{
    NetSocket *s = 0;

    if (out == 0) return SOCK_ERR_ARG;
    *out = 0;
    if (memAllocClear(&s, sizeof(NetSocket)) != 0) return SOCK_ERR_MEMORY;
    if (s == 0) return SOCK_ERR_NULL;
    s->valid = 1;
    *out = s;
    return SOCK_OK;
}

/* 0x0037db28 (48 B) frees a socket */
int netFreeSocket(NetSocket *s)
{
    if (s == 0) return SOCK_ERR_ARG;
    return memFree(&s) != MEM_OK;
}

/* 0x0037db58 (24 B) a handle is the socket itself */
int netFromHandle(NetSocket *handle, NetSocket **out)
{
    if (out == 0) return SOCK_ERR_ARG;
    *out = handle;
    return SOCK_OK;
}

/* 0x0037db70 (80 B) the socket of a handle, when it is open */
int netGetSocket(NetSocket *handle, NetSocket **out)
{
    if (out == 0) return SOCK_ERR_ARG;
    if (netFromHandle(handle, out) != 0) return SOCK_ERR_NOT_OPEN;
    return netIsOpen(*out) ? SOCK_OK : SOCK_ERR_NOT_OPEN;
}

/* 0x0037dbc0 (48 B) yes or no */
int netIsOpen(NetSocket *s)
{
    if (s == 0) return 0;
    if (s->valid == 0) return 0;
    if (s->open == 0) return 0;
    return (u32)s->type.kind < 4;
}

/* 0x0037dbf0 (24 B) a stream */
int netDefaultType(NetType *t)
{
    if (t == 0) return SOCK_ERR_ARG;
    t->kind = SOCK_STREAM;
    return SOCK_OK;
}
