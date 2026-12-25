// cc: 2.96 -O2 -G0
/* The device under the transport layer: the socket calls over the IOP module "inet" */
#include "net.h"

typedef struct InetInfo {     /* state of a connection, code 1 of sceInetControl */
    int cid, proto, recv_queue, send_queue, state, flags, localPort;
    int pad1c[2];
    InetAddress remote;  /* 24 */
    int remotePort;
    int pad38[5];
} InetInfo;                   /* 76 bytes */

extern void sceSifMInitRpc(int mode);
extern int sceLibnetInitialize(void *cd, u32 stack, u32 size, int priority); /* 0x0037b030 */
extern int sceLibnetTerminate(void *cd); /* 0x0037b0f0 */
extern int sceInetRegisterNetBuf(void *cd, void *buf); /* 0x0037b170 */
extern int sceInetUnregisterNetBuf(void *cd, void *buf); /* 0x0037b1b0 */
extern int sceInetName2Address(void *cd, void *buf, int flags, InetAddress *a, const char *name, int timeout, int retry); /* 0x0037a460 */
extern int sceInetAddress2String(void *cd, void *buf, char *text, int size, InetAddress *a); /* 0x0037a508 */
extern int sceInetGetInterfaceList(void *cd, void *buf, int *ids, int n); /* 0x0037abc8 */
extern int sceInetInterfaceControl(void *cd, void *buf, int id, int code, void *ptr, int size); /* 0x0037ac58 */
extern int sceLibnetWaitGetAddress(void *cd, void *buf, int *ids, int n, InetAddress *a, int flags);
extern int inetsockCreate(void *cd, void *netbuf, InetSocket **out, OpenParam *p); /* 0x0037b710 */
extern int inetsockOpen(void *cd, void *netbuf, InetSocket *s, int timeout); /* 0x0037b830 */
extern int inetsockClose(void *cd, void *netbuf, InetSocket *s, int timeout); /* 0x0037b948 */
extern int inetsockRecv(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, int timeout); /* 0x0037b9e0 */
extern int inetsockRecvFrom(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, InetAddress *from, int *port, int timeout); /* 0x0037baf8 */
extern int inetsockRecvShort(void *cd, void *netbuf, InetSocket *s, u16 *value, InetAddress *from); /* 0x0037bb88 */
extern int inetsockSend(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, int timeout); /* 0x0037bbf0 */
extern int inetsockSendTo(void *cd, void *netbuf, InetSocket *s, void *buf, int size, int *flags, InetAddress *to, int port, int timeout); /* 0x0037bd28 */
extern int inetsockSendShort(void *cd, void *netbuf, InetSocket *s, u16 value, InetAddress *to); /* 0x0037bdc0 */
extern int inetsockControl(void *cd, void *netbuf, InetSocket *s, int code, void *ptr, int len); /* 0x0037be28 */
extern int inetsockPoll(InetSocket *s, int *flags); /* 0x0037be58 */
extern int inetsockTextToAddress(InetAddress *a, const char *text); /* 0x0037bf00 */
extern int inetsockAddressToText(char *text, InetAddress *a); /* 0x0037bf98 */
extern int inetsockReset(void *cd); /* 0x0037bfe8 */
extern int timeStart(NetTime *t); /* 0x0037f020 */
extern int timeElapsed(NetTime *t, u32 *ms); /* 0x0037f050 */
extern int timeDelay(u32 ms); /* 0x0037f158 */
extern u8 g_dev_ready; /* 0x004144b8 */
extern char g_dev_local_address[24]; /* 0x004144c0 */
extern char g_dev_gateway[20]; /* 0x004144d8 */
extern int g_dev_interface; /* 0x004144ec */
int g_dev_interfaces[32]; /* 0x00505580 */
u8 g_dev_client[64]; /* 0x00505600 */
u8 g_dev_netbuf[0x4000]; /* 0x00505640 */

int inetInit(void);
int inetShutdown(void);
int inetOpen(int *device, char *address, u16 port, NetType *type);
int inetClose(int device);
int inetSend(int device, void *buf, u16 size, u16 *sent);
int inetSendTo(int device, char *address, u16 port, void *buf, u16 size, u16 *sent);
int inetSendShort(int device, u8 *done, char *address, u16 value);
int inetRecv(int device, void *buf, u16 size, u16 *received);
int inetRecvFrom(int device, char *address, u16 *port, void *buf, u16 size, u16 *received);
int inetRecvShort(int device, u8 *done, char *address, u16 *value);
int inetPending(int device, u16 *size);
int inetGetLocalAddress(char *out);
int inetGetGateway(char *out);
int inetResolve(char *name, char *address);
int inetGetPeer(int device, char *address);
int inetReset(void);
int inetWaitInterface(void);
int inetReadLocalAddress(char *out);
int inetReadGateway(char *out);

/* 0x0037df98 (24 B) dev...: a layer which only calls inet... */
int devInit(void) { return inetInit(); }

/* 0x0037dfb0 (24 B) */
int devShutdown(void) { return inetShutdown(); }

/* 0x0037dfc8 (24 B) */
int devOpen(int *device, char *address, u16 port, NetType *type) { return inetOpen(device, address, port, type); }

/* 0x0037dfe0 (24 B) */
int devClose(int device) { return inetClose(device); }

/* 0x0037dff8 (24 B) */
int devSend(int device, void *buf, u16 size, u16 *sent) { return inetSend(device, buf, size, sent); }

/* 0x0037e010 (32 B) */
int devSendTo(int device, char *address, u16 port, void *buf, u16 size, u16 *sent)
{
    return inetSendTo(device, address, port, buf, size, sent);
}

/* 0x0037e030 (24 B) */
int devSendShort(int device, u8 *done, char *address, u16 value) { return inetSendShort(device, done, address, value); }

/* 0x0037e048 (24 B) */
int devRecv(int device, void *buf, u16 size, u16 *received) { return inetRecv(device, buf, size, received); }

/* 0x0037e060 (24 B) */
int devRecvFrom(int device, char *address, u16 *port, void *buf, u16 size, u16 *received)
{
    return inetRecvFrom(device, address, port, buf, size, received);
}

/* 0x0037e078 (24 B) */
int devRecvShort(int device, u8 *done, char *address, u16 *value) { return inetRecvShort(device, done, address, value); }

/* 0x0037e090 (24 B) */
int devPending(int device, u16 *size) { return inetPending(device, size); }

/* 0x0037e0a8 (24 B) */
int devGetLocalAddress(char *out) { return inetGetLocalAddress(out); }

/* 0x0037e0c0 (24 B) */
int devGetGateway(char *out) { return inetGetGateway(out); }

/* 0x0037e0d8 (24 B) */
int devResolve(char *name, char *address) { return inetResolve(name, address); }

/* 0x0037e0f0 (24 B) */
int devGetPeer(int device, char *address) { return inetGetPeer(device, address); }

/* 0x0037e108 (24 B) */
int devReset(void) { return inetReset(); }

/* 0x0037e120 (200 B) starts the network and waits for an interface with an address */
int inetInit(void)
{
    int r;

    if (g_dev_ready) return SOCK_ERR_STATE;
    sceSifMInitRpc(0);
    sceLibnetInitialize(g_dev_client, 2048, 8192, 32);
    if (sceInetRegisterNetBuf(g_dev_client, g_dev_netbuf) < 0) return SOCK_ERR_FAILED;
    r = inetWaitInterface();
    if (r != 0) return r;
    if (g_dev_interface < 0) return SOCK_ERR_FAILED;
    r = inetReadLocalAddress(g_dev_local_address);
    if (r != 0) return r;
    r = inetReadGateway(g_dev_gateway);
    if (r != 0) return r;
    g_dev_ready = 1;
    return r;
}

/* 0x0037e1e8 (128 B) the opposite of inetInit */
int inetShutdown(void)
{
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (sceInetUnregisterNetBuf(g_dev_client, g_dev_netbuf) < 0) return SOCK_ERR_FAILED;
    sceLibnetTerminate(g_dev_client);
    g_dev_interface = -1;
    g_dev_ready = 0;
    return SOCK_OK;
}

/* 0x0037e268 (696 B) opens a socket of one of the four kinds; *device is the InetSocket */
int inetOpen(int *device, char *address, u16 port, NetType *type)
{
    OpenParam p;
    InetSocket *s = 0;
    int one;
    int r, timeout;

    if (device == 0) return SOCK_ERR_ARG;
    *device = 0;
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (type == 0) return SOCK_ERR_ARG;
    if (type->kind == SOCK_STREAM && address == 0) return SOCK_ERR_ARG;
    if (type->kind != SOCK_SHORT && port == 0) return SOCK_ERR_ARG;
    memset(&p, 0, sizeof(p));
    if (type->kind == SOCK_STREAM) {
        if (address == 0) return SOCK_ERR_ARG;
        p.param.localPort = -1;
        p.param.remotePort = port;
        p.param.type = 1;
        timeout = 10000;
        if (sceInetName2Address(g_dev_client, g_dev_netbuf, 0, &p.param.remote, address, 0, 0) < 0) return SOCK_ERR_FAILED;
    } else if (type->kind == SOCK_DATAGRAM) {
        if (address != 0) return SOCK_ERR_ARG;
        if (type->size <= 0) return SOCK_ERR_ARG;
        p.mode = type->size;
        p.param.localPort = port;
        p.param.remotePort = 0;
        p.param.type = 0;
        timeout = 10000;
    } else if (type->kind == SOCK_SHORT) {
        if (address != 0) return SOCK_ERR_ARG;
        p.param.localPort = 1;
        p.param.remotePort = 0;
        p.param.type = 3;
        timeout = 10000;
        if (sceInetName2Address(g_dev_client, g_dev_netbuf, 0, &p.param.remote, 0, 0, 0) < 0) return SOCK_ERR_FAILED;
    } else if (type->kind == SOCK_LISTEN) {
        if (address != 0) return SOCK_ERR_ARG;
        p.param.localPort = port;
        p.param.remotePort = 0;
        p.param.type = 2;
        timeout = 0;
        if (sceInetName2Address(g_dev_client, g_dev_netbuf, 0, &p.param.remote, 0, 0, 0) < 0) return SOCK_ERR_FAILED;
    } else {
        return SOCK_ERR_KIND;
    }
    if (inetsockCreate(g_dev_client, g_dev_netbuf, &s, &p) != 0) return SOCK_ERR_FAILED;
    r = inetsockOpen(g_dev_client, g_dev_netbuf, s, timeout);
    if (r != 0 && !(r == -500 && type->kind == SOCK_LISTEN)) {
        inetsockClose(g_dev_client, g_dev_netbuf, s, 500);
        return SOCK_ERR_FAILED;
    }
    if (type->kind == SOCK_STREAM || type->kind == SOCK_LISTEN) {
        one = 1;
        if (inetsockControl(g_dev_client, g_dev_netbuf, s, 3, &one, 4) != 0) return SOCK_ERR_FAILED;
    }
    *device = (int)s;
    return SOCK_OK;
}

/* 0x0037e520 (80 B) closes a socket, waits up to 500 ms */
int inetClose(int device)
{
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    return inetsockClose(g_dev_client, g_dev_netbuf, (InetSocket *)device, 500) != 0;
}

/* 0x0037e570 (152 B) sends to a stream; *sent can be 0 when the last block is still on its way */
int inetSend(int device, void *buf, u16 size, u16 *sent)
{
    int flags = 0;
    int r;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (buf == 0) return SOCK_ERR_ARG;
    if (sent == 0) return SOCK_ERR_ARG;
    r = inetsockSend(g_dev_client, g_dev_netbuf, (InetSocket *)device, buf, size, &flags, 0);
    if (r < 0) return SOCK_ERR_FAILED;
    *sent = r;
    return SOCK_OK;
}

/* 0x0037e608 (240 B) sends a datagram */
int inetSendTo(int device, char *address, u16 port, void *buf, u16 size, u16 *sent)
{
    InetAddress to;
    int flags = 0;
    int r;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (address == 0) return SOCK_ERR_ARG;
    if (port == 0) return SOCK_ERR_ARG;
    if (buf == 0) return SOCK_ERR_ARG;
    if (sent == 0) return SOCK_ERR_ARG;
    *sent = 0;
    if (inetsockTextToAddress(&to, address) < 0) return SOCK_ERR_FAILED;
    r = inetsockSendTo(g_dev_client, g_dev_netbuf, (InetSocket *)device, buf, size, &flags, &to, port, 0);
    if (r < 0) return SOCK_ERR_FAILED;
    *sent = r;
    return SOCK_OK;
}

/* 0x0037e6f8 (192 B) sends a message of two bytes */
int inetSendShort(int device, u8 *done, char *address, u16 value)
{
    InetAddress to;
    int r;

    if (done == 0) return SOCK_ERR_ARG;
    *done = 0;
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (address == 0) return SOCK_ERR_ARG;
    if (inetsockTextToAddress(&to, address) < 0) return SOCK_ERR_FAILED;
    r = inetsockSendShort(g_dev_client, g_dev_netbuf, (InetSocket *)device, value, &to);
    if (r < 0) return SOCK_ERR_FAILED;
    if (r > 0) *done = 1;
    return SOCK_OK;
}

/* 0x0037e7b8 (176 B) receives from a stream; *received is 0 when there is nothing */
int inetRecv(int device, void *buf, u16 size, u16 *received)
{
    int flags = 0;
    int r;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (buf == 0) return SOCK_ERR_ARG;
    if (size > DATA_SIZE) return SOCK_ERR_ARG;
    if (received == 0) return SOCK_ERR_ARG;
    r = inetsockRecv(g_dev_client, g_dev_netbuf, (InetSocket *)device, buf, size, &flags, 2);
    if (r < 0) return SOCK_ERR_FAILED;
    if (flags & 4) return SOCK_ERR_CLOSED;
    *received = r;
    return SOCK_OK;
}

/* 0x0037e868 (264 B) receives a datagram; *received is 0 when there is none */
int inetRecvFrom(int device, char *address, u16 *port, void *buf, u16 size, u16 *received)
{
    InetAddress from;
    int flags = 0;
    int from_port;
    int r, n;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (address == 0) return SOCK_ERR_ARG;
    if (port == 0) return SOCK_ERR_ARG;
    if (buf == 0) return SOCK_ERR_ARG;
    if (size > DATA_SIZE) return SOCK_ERR_ARG;
    if (received == 0) return SOCK_ERR_ARG;
    *received = 0;
    r = inetsockRecvFrom(g_dev_client, g_dev_netbuf, (InetSocket *)device, buf, size, &flags, &from, &from_port, 2);
    if (r < 0) {
        if (r != -500) return SOCK_ERR_FAILED;
        r = 0;
    }
    n = r;
    r = 0;                   /* no use: only so are r and n two registers, as in the original */
    if (n > 0) {
        *port = from_port;
        if (inetsockAddressToText(address, &from) != 0) return SOCK_ERR_FAILED;
    }
    *received = n;
    return SOCK_OK;
}

/* 0x0037e970 (208 B) receives a message of two bytes; *done is 0 when there is none */
int inetRecvShort(int device, u8 *done, char *address, u16 *value)
{
    InetAddress from;
    u16 v;
    int r;

    if (done == 0) return SOCK_ERR_ARG;
    *done = 0;
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (address == 0) return SOCK_ERR_ARG;
    r = inetsockRecvShort(g_dev_client, g_dev_netbuf, (InetSocket *)device, &v, &from);
    if (r < 0) {
        if (r != -500) return SOCK_ERR_FAILED;
        r = 0;
    }
    if (r > 0) {
        *done = 1;
        *value = v;
        if (inetsockAddressToText(address, &from) != 0) return SOCK_ERR_FAILED;
    }
    return SOCK_OK;
}

/* 0x0037ea40 (152 B) bytes which can be read now */
int inetPending(int device, u16 *size)
{
    int flags = 0;
    int r;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (size == 0) return SOCK_ERR_ARG;
    *size = 0;
    r = inetsockPoll((InetSocket *)device, &flags);
    if (r < 0) return r >= -510 && r <= -508 ? SOCK_ERR_CLOSED : SOCK_ERR_FAILED;
    if (flags & 4) return SOCK_ERR_CLOSED;
    *size = r;
    return SOCK_OK;
}

/* 0x0037ead8 (72 B) the address of this machine, as text */
int inetGetLocalAddress(char *out)
{
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (out == 0) return SOCK_ERR_ARG;
    strcpy(out, g_dev_local_address);
    return SOCK_OK;
}

/* 0x0037eb20 (72 B) the address of the gateway, as text */
int inetGetGateway(char *out)
{
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (out == 0) return SOCK_ERR_ARG;
    strcpy(out, g_dev_gateway);
    return SOCK_OK;
}

/* 0x0037eb68 (176 B) the address of a host name, as text */
int inetResolve(char *name, char *address)
{
    InetAddress a;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (name == 0) return SOCK_ERR_ARG;
    if (address == 0) return SOCK_ERR_ARG;
    if (sceInetName2Address(g_dev_client, g_dev_netbuf, 0, &a, name, 0, 0) < 0) return SOCK_ERR_FAILED;
    if (sceInetAddress2String(g_dev_client, g_dev_netbuf, address, 16, &a) < 0) return SOCK_ERR_FAILED;
    return SOCK_OK;
}

/* 0x0037ec18 (176 B) the address of the other side of a stream, as text */
int inetGetPeer(int device, char *address)
{
    InetInfo info;

    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    if (device < 0) return SOCK_ERR_ARG;
    if (address == 0) return SOCK_ERR_ARG;
    if (inetsockControl(g_dev_client, g_dev_netbuf, (InetSocket *)device, 1, &info, sizeof(info)) != 1) return SOCK_ERR_FAILED;
    return sceInetAddress2String(g_dev_client, g_dev_netbuf, address, 16, &info.remote) != 0;
}

/* 0x0037ecc8 (56 B) resets the inet module's side */
int inetReset(void)
{
    if (g_dev_ready != 1) return SOCK_ERR_NOT_INIT;
    return inetsockReset(g_dev_client) != 0;
}

/* 0x0037ed00 (352 B) waits up to 95 s for a network interface with an address */
int inetWaitInterface(void)
{
    NetTime start;
    int state;
    u32 ms = 0;
    int i, n, id;
    int found = 0;

    n = sceInetGetInterfaceList(g_dev_client, g_dev_netbuf, g_dev_interfaces, 32);
    if (n <= 0) return SOCK_ERR_FAILED;
    if (timeStart(&start) != 0) return SOCK_ERR_FAILED;
    do {
        for (i = 0; i < n; i++) {
            id = g_dev_interfaces[i];
            if (sceInetInterfaceControl(g_dev_client, g_dev_netbuf, id, 8, &state, 4) != 0) return SOCK_ERR_FAILED;
            if ((state & 3) == 3) {
                g_dev_interface = id;
                found = 1;
                break;
            }
        }
        if (found == 0) {
            if (timeElapsed(&start, &ms) != 0) return SOCK_ERR_FAILED;
            if (ms > 95000) return SOCK_ERR_FAILED;
            if (timeDelay(2) != 0) return SOCK_ERR_FAILED;
        }
    } while (found == 0);
    return SOCK_OK;
}

/* 0x0037ee60 (128 B) asks for the address of this machine */
int inetReadLocalAddress(char *out)
{
    InetAddress a;
    int id;

    if (out == 0) return SOCK_ERR_ARG;
    memset(&a, 0, sizeof(a));
    if (sceLibnetWaitGetAddress(g_dev_client, g_dev_netbuf, &id, 1, &a, 2) < 0) return SOCK_ERR_FAILED;
    return inetsockAddressToText(out, &a) != 0;
}

/* 0x0037eee0 (152 B) asks for the address of the gateway */
int inetReadGateway(char *out)
{
    InetAddress a;

    if (out == 0) return SOCK_ERR_ARG;
    if (g_dev_interface < 0) return SOCK_ERR_FAILED;
    memset(&a, 0, sizeof(a));
    if (sceInetInterfaceControl(g_dev_client, g_dev_netbuf, g_dev_interface, 11, &a, 16) != 0) return SOCK_ERR_FAILED;
    return inetsockAddressToText(out, &a) != 0;
}
