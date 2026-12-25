/* Types of the socket layer over the IOP module "inet" (EE side). */
#ifndef INET_H
#define INET_H
#include "net.h"

typedef struct InetAddress { int reserved; u8 data[12]; } InetAddress;      /* data[3..0] = a.b.c.d */
typedef struct InetParam { int type, localPort; InetAddress remote; int remotePort; int reserved[9]; } InetParam;
typedef struct OpenParam { long mode; InetParam param; } OpenParam;         /* 72 bytes */
typedef struct DmaData { void *src, *dst; int size; int attr; } DmaData;

/* header of a datagram inside the ring: 64 bytes, followed by the data */
typedef struct InetPacket {
    int full;                                               /* 0x00 */
    int skip;                                               /* 0x04: the rest of the ring is not used: go on at its start */
    int room;                                               /* 0x08: bytes after the header */
    int size;                                               /* 0x0c: bytes of data */
    InetAddress address;                                    /* 0x10 */
    int port;                                               /* 0x20 */
    int flags;                                              /* 0x24 */
    int error;                                              /* 0x28 */
    u8 *remote;                                             /* 0x2c: the same header on the other processor */
    int pad[3];                                             /* 0x30 */
    int valid;                                              /* 0x3c */
} InetPacket;

/* a buffer shared by the EE and the IOP: 64 bytes, followed by 4096 of data (a stream or a ring of packets) */
typedef struct InetBuffer {
    int count;                                              /* 0x00: bytes in it, or an error (< 0) */
    int flags;                                              /* 0x04 */
    int max;                                                /* 0x08: largest datagram */
    int pad0c;                                              /* 0x0c */
    int cid;                                                /* 0x10: connection of the inet module */
    int pad14;                                              /* 0x14 */
    u32 size;                                               /* 0x18 */
    u8 *data;                                               /* 0x1c */
    void *remote;                                           /* 0x20: this header on the other processor */
    int pos;                                                /* 0x24 */
    int pad28;                                              /* 0x28 */
    u8 *remoteData;                                         /* 0x2c */
    int pad30;                                              /* 0x30 */
    int type;                                               /* 0x34 */
    int port;                                               /* 0x38 */
    u32 offset;                                             /* 0x3c: where the next packet is */
    int pad40[4];
} InetBuffer;

typedef struct InetSocket {
    int type;                                               /* 0x00 */
    int port;                                               /* 0x04 */
    int cid;                                                /* 0x08 */
    int max;                                                /* 0x0c */
    AlignedMem receiveMemory;                               /* 0x10 */
    AlignedMem sendMemory;                                  /* 0x18 */
    InetBuffer *receive;                                    /* 0x20 */
    InetBuffer *send;                                       /* 0x24 */
} InetSocket;

/* functions */
extern const char *inetsockGetVersionText(void); /* 0x0037b5a8 */
extern int inetsockGetVersion(char *out, int size); /* 0x0037b5b8 */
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
extern int bufDma(void *src, void *dst, int size); /* 0x0037c038 */
extern int bufRecvPacket(InetSocket *s, void *buf, int size, int *flags, InetAddress *from, int *port, int *n, int *err); /* 0x0037c0d0 */
extern int bufRecvShort(InetSocket *s, u16 *value, InetAddress *from, int *done, int *err); /* 0x0037c2f8 */
extern int bufSendPacket(InetSocket *s, void *buf, int size, int flags, InetAddress *to, int port, int *n, int *err); /* 0x0037c388 */
extern int bufSendShort(InetSocket *s, u16 value, InetAddress *to, int *done, int *err); /* 0x0037c598 */
extern int sockAllocBuffers(InetSocket *s); /* 0x0037c618 */
extern int sockFreeBuffers(InetSocket *s); /* 0x0037c688 */
extern int bufRegisterRecv(void *cd, InetBuffer *b); /* 0x0037c6e0 */
extern int bufRegisterSend(void *cd, InetBuffer *b); /* 0x0037c788 */
extern int bufHasData(InetBuffer *b, u8 packets, u8 first, u8 *found); /* 0x0037c830 */
extern int bufInitRing(void *mem, u32 size); /* 0x0037c8e8 */
extern int bufCountFree(InetPacket *p, u32 size, u32 *out); /* 0x0037c928 */
extern int bufReserve(InetBuffer *b, int size, u32 *total, u8 *ok); /* 0x0037c9c8 */
extern int bufFindPacket(InetBuffer *b, InetPacket **out, u8 *found); /* 0x0037cbf0 */
extern int devSendTo(int device, char *address, u16 port, void *buf, u16 size, u16 *sent); /* 0x0037e010 */
extern int devRecvFrom(int device, char *address, u16 *port, void *buf, u16 size, u16 *received); /* 0x0037e060 */
extern int inetInit(void); /* 0x0037e120 */
extern int inetShutdown(void); /* 0x0037e1e8 */
extern int inetOpen(int *device, char *address, u16 port, NetType *type); /* 0x0037e268 */
extern int inetClose(int device); /* 0x0037e520 */
extern int inetSend(int device, void *buf, u16 size, u16 *sent); /* 0x0037e570 */
extern int inetSendTo(int device, char *address, u16 port, void *buf, u16 size, u16 *sent); /* 0x0037e608 */
extern int inetSendShort(int device, u8 *done, char *address, u16 value); /* 0x0037e6f8 */
extern int inetRecv(int device, void *buf, u16 size, u16 *received); /* 0x0037e7b8 */
extern int inetRecvFrom(int device, char *address, u16 *port, void *buf, u16 size, u16 *received); /* 0x0037e868 */
extern int inetRecvShort(int device, u8 *done, char *address, u16 *value); /* 0x0037e970 */
extern int inetPending(int device, u16 *size); /* 0x0037ea40 */
extern int inetGetLocalAddress(char *out); /* 0x0037ead8 */
extern int inetGetGateway(char *out); /* 0x0037eb20 */
extern int inetResolve(char *name, char *address); /* 0x0037eb68 */
extern int inetGetPeer(int device, char *address); /* 0x0037ec18 */
extern int inetReset(void); /* 0x0037ecc8 */
extern int inetWaitInterface(void); /* 0x0037ed00 */
extern int inetReadLocalAddress(char *out); /* 0x0037ee60 */
extern int inetReadGateway(char *out); /* 0x0037eee0 */
#endif
