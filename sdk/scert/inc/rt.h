/* Types of the RT library: connections to a server over one or two streams, and the session (messages over UDP between peers).
   Names are ours, from what the code does. */
#ifndef RT_H
#define RT_H
#include "net.h"

enum {
    NET_OK = 0, NET_ERR_SHORT = 1, NET_ERR_ARG = 2, NET_ERR_STATE = 3, NET_ERR_NOT_INIT = 5, NET_ERR_PACK = 7,
    NET_ERR_MEMORY = 8, NET_ERR_NULL = 9, NET_ERR_CONNECTION = 11, NET_ERR_WOULDBLOCK = 14, NET_ERR_VERSION = 16,
    NET_ERR_NO_SESSION = 17, NET_ERR_PARTIAL = 19, NET_ERR_FULL = 20, NET_ERR_BUFFER = 21, NET_ERR_COMM = 22,
    NET_ERR_NOT_CONNECTED = 23, NET_ERR_TIMER = 24, NET_ERR_TIMEOUT = 25, NET_ERR_LOCK = 26, NET_ERR_CRYPT = 27, NET_ERR_NO_KEY = 28
};
enum { PEER_ALL = 0xffff, PEER_SERVER = 0xfffe };
enum { CONN_FREE = 1, CONN_CONNECTING = 6, CONN_READY = 7, CONN_CONNECTED = 8, CONN_CLOSING = 9, CONN_CLOSED = 10, CONN_LOST = 11 };

typedef struct RtHeader { u8 kind; u16 length; } RtHeader;  /* in front of every message */

/* messages waiting to be sent in one packet */
typedef struct RtBatch {
    int type;
    u16 peer;
    u16 length;
    u16 count;
    u8 data[586];
} RtBatch;

typedef struct RtStream {
    int kind;                                               /* 0x00: 0 = main, 1 = second */
    u8 allocated;                                           /* 0x04 */
    u8 active;                                              /* 0x05 */
    u16 connection;                                         /* 0x06 */
    char ip[16];                                            /* 0x08: of the second stream */
    u16 port;                                               /* 0x18 */
    NetSocket *socket;                                      /* 0x1c */
    NetTime lastSend;                                       /* 0x20 */
    NetTime lastReceive;                                    /* 0x28 */
    u32 pingInterval;                                       /* 0x30 */
    NetTime lastPing;                                       /* 0x34 */
    s16 pingsPending;                                       /* 0x3c */
    u32 flushInterval;                                      /* 0x40 */
    u8 flushNow;                                            /* 0x44 */
    u16 flushPeer;                                          /* 0x46 */
    u32 rxSize;                                             /* 0x48 */
    u32 txSize;                                             /* 0x4c */
    Ring rx;                                                /* 0x50 */
    Ring tx;                                                /* 0x68 */
    RtBatch batch;                                          /* 0x80 */
} RtStream;                                                 /* 724 B */

typedef void (*RtConnectCallback)(u16 connection, u8 connected, u16 index, u16 count, u32 reason);
typedef void (*RtClientEventCallback)(u16 connection, u16 peer, char *ip, u8 joined);
typedef void (*RtReceiveCallback)(u16 connection, u16 from, u8 *data, u16 length);
typedef void (*RtDisconnectCallback)(u16 connection, int mode);

typedef struct RtConnectParams {                            /* 72 B */
    int type;                                               /* 0x00: 0 = one stream, 1 = a second one for datagrams */
    char ip[16];                                            /* 0x04 */
    u16 port;                                               /* 0x14 */
    u16 context;                                            /* 0x16 */
    u16 localPort;                                          /* 0x18 */
    void *key;                                              /* 0x1c */
    u32 timeout;                                            /* 0x20: silence before a ping */
    u32 flushInterval;                                      /* 0x24 */
    u32 sendBufferSize;                                     /* 0x28 */
    u32 receiveBufferSize;                                  /* 0x2c */
    void *loginData;                                        /* 0x30 */
    u16 loginSize;                                          /* 0x34 */
    RtConnectCallback onConnect;                            /* 0x38 */
    RtClientEventCallback onClientEvent;                           /* 0x3c */
    RtReceiveCallback onReceive;                            /* 0x40 */
    RtDisconnectCallback onDisconnect;                            /* 0x44 */
} RtConnectParams;

typedef struct RtConnection {
    u16 index;                                              /* 0x00 */
    int type;                                               /* 0x04 */
    int state;                                              /* 0x08 */
    RtConnectParams params;                                 /* 0x0c */
    u16 clientIndex;                                        /* 0x54 */
    u16 clientCount;                                        /* 0x56 */
    char ip[16];                                            /* 0x58: ours as the server sees it */
    u16 port;                                               /* 0x68 */
    NetTime lastTime;                                       /* 0x6c */
    RtStream *streams[2];                                   /* 0x74 */
    RtStream *main;                                         /* 0x7c */
    RtConnectCallback onConnect;                            /* 0x80 */
    RtReceiveCallback onReceive;                            /* 0x84 */
    RtClientEventCallback onClientEvent;                           /* 0x88 */
    RtDisconnectCallback onDisconnect;                            /* 0x8c */
} RtConnection;                                             /* 144 B */

/* messages over UDP: from which address, with what */
typedef void (*RtDirectCallback)(char *ip, u16 port, void *data, u16 length);
typedef void (*RtTimeoutCallback)(char *ip, u16 port);
typedef void (*RtLookupCallback)(char *ip, u16 port, int error);

typedef struct RtDirectParams {                             /* 28 B */
    u16 port;
    RtDirectCallback onReceive;                             /* 0x04 */
    u32 sendBufferSize;                                     /* 0x08 */
    u32 receiveBufferSize;                                  /* 0x0c */
    u32 flushInterval;                                      /* 0x10 */
    u32 timeout;                                            /* 0x14 */
    RtTimeoutCallback onTimeout;                            /* 0x18 */
} RtDirectParams;

typedef struct RtSession {                                  /* 40 B */
    u8 open;
    int handle;                                             /* 0x04 */
    u16 port;                                               /* 0x08 */
    u32 flushInterval;                                      /* 0x0c */
    u32 sendBufferSize;                                     /* 0x10 */
    u32 receiveBufferSize;                                  /* 0x14 */
    RtDirectCallback onReceive;                             /* 0x18 */
    u32 timeout;                                            /* 0x1c */
    RtTimeoutCallback onTimeout;                            /* 0x20 */
    RtLookupCallback onLookup;                              /* 0x24 */
} RtSession;

/* the broadcast socket */
typedef void (*RtTryCallback)(void *data, u16 length);
typedef struct RtBroadcast {
    u8 open;
    NetSocket *socket;
    RtTryCallback onReceive;
} RtBroadcast;

/* functions */
extern int dmeGetCryptMode(void); /* 0x00386190 */
extern char *dmeGetVersionText(void); /* 0x003861e8 */
extern int dmeGetVersion(char *out, short size); /* 0x003861f8 */
extern int addressParse(u8 *out, const char *text); /* 0x00386350 */
extern int dmeInit(void *keys); /* 0x003863e8 */
extern int dmeShutdown(void); /* 0x003864b8 */
extern int RtStopTries(void); /* 0x00386568 */
extern int RtStartDirect(RtDirectParams *param); /* 0x003865e0 */
extern int RtSetTryCallback(void *param); /* 0x00386670 */
extern int RtConnect(u16 *connection, RtConnectParams *param); /* 0x00386700 */
extern int RtDisconnect(u16 connection); /* 0x003867a0 */
extern int RtDisconnectAll(void); /* 0x00386830 */
extern int RtUpdateConnection(u16 connection, u8 wait); /* 0x003868a8 */
extern int RtUpdateDirect(u8 wait); /* 0x00386948 */
extern int RtUpdateTries(void); /* 0x003869d8 */
extern int RtFlush(u8 wait); /* 0x00386a50 */
extern int RtSendMessage(u16 connection, u16 target, int flags, void *data, u16 length); /* 0x00386ae0 */
extern int RtUnsupported(u16 a, u16 b, u16 c, void *d, void *e, void *f, u16 g); /* 0x00386bb0 */
extern int RtSendTo(char *ip, u16 port, int flags, void *data, u16 length); /* 0x00386ca0 */
extern int RtTryAddress(u8 *sent, char *ip, u16 port); /* 0x00386d70 */
extern int RtGetUsage(u16 connection, u32 *send_used, u32 *recv_used, u32 *send_percent, u32 *recv_percent); /* 0x00386e20 */
extern int RtGetDirectUsage(u32 *send_used, u32 *recv_used, u32 *send_size, u32 *recv_size); /* 0x00386ef0 */
extern int RtGetLocalIp(char *ip); /* 0x00386fb0 */
extern int RtGetGatewayIp(char *ip); /* 0x00387040 */
extern int RtResolve(char *name, char *ip); /* 0x003870d0 */
extern int RtGetServerIp(u16 connection, char *ip); /* 0x00387170 */
extern int RtSetReady(u16 connection, u8 ready); /* 0x00387210 */
extern int RtGetStats(int which, NetStats *stats); /* 0x003872b0 */
extern int RtSetFlushInterval(u16 connection, u32 ms); /* 0x00387350 */
extern int RtSetMode(u16 connection, int mode); /* 0x003873f0 */
extern int RtSetDirectInterval(int ms); /* 0x00387490 */
extern int RtInitConnectParams(RtConnectParams *param); /* 0x00387520 */
extern int RtInitDirectParams(RtDirectParams *param); /* 0x003875b0 */
extern int RtInitTryParams(void *param); /* 0x00387640 */
extern int RtResetStats(void); /* 0x003876d0 */
extern int RtForgetAddress(char *ip, u16 port); /* 0x00387748 */
extern int RtRequestNat(char *ip, u16 port, void *callback); /* 0x003877e8 */
extern int RtResolveNat(char *name, void *out); /* 0x00387898 */
extern int RtCancelNat(void); /* 0x00387938 */
extern int RtGetSocketAddress(u16 connection, void *address); /* 0x003879b0 */
extern int RtResetDirect(void *out); /* 0x00387a50 */
extern int dmeFinish(void); /* 0x00387ae0 */
extern int dmeCloseBroadcast(void); /* 0x00387c80 */
extern int dmeOpenSession(RtDirectParams *p); /* 0x00387cc8 */
extern int dmeOpenBroadcast(RtTryCallback *callback); /* 0x00387e90 */
extern int dmeConnect(u16 *out, RtConnectParams *p); /* 0x00387f30 */
extern int NetDisconnect(u16 connection); /* 0x003883f8 */
extern int NetDisconnectAll(void); /* 0x00388558 */
extern int NetUpdateConnection(u16 connection, u8 what); /* 0x003885f8 */
extern int NetUpdate(u8 what); /* 0x00388618 */
extern int NetSend(u16 connection, u16 peer, int flags, void *data, u16 length); /* 0x00388710 */
extern int NetUnsupported(u16 a, u16 b, u16 c, void *d, void *e, void *f, u16 g); /* 0x00388810 */
extern int NetSessionSend(char *ip, u16 port, int flags, void *data, u16 length); /* 0x00388818 */
extern int NetBroadcastSend(u8 *data, char *ip, u16 port); /* 0x00388910 */
extern int NetGetUsage(u16 connection, u32 *sendUsed, u32 *receiveUsed, u32 *sendPercent, u32 *receivePercent); /* 0x003889c0 */
extern int NetSessionUsage(u32 *sendUsed, u32 *receiveUsed, u32 *sendSize, u32 *receiveSize); /* 0x00388ba0 */
extern int NetGetHost(void *out); /* 0x00388c88 */
extern int NetGetAddress(void *out); /* 0x00388cd0 */
extern int NetResolve(char *name, char *ip); /* 0x00388d18 */
extern int NetGetExternalAddress(u16 connection, char *ip); /* 0x00388d68 */
extern int NetSetReceive(u16 connection, u8 on); /* 0x00388de0 */
extern int NetGetStats(int session, NetStats *out); /* 0x00388e88 */
extern int NetSetFlushInterval(u16 connection, u32 ms); /* 0x00388f58 */
extern int NetSendMode(u16 connection, int mode); /* 0x00388fe0 */
extern int NetSessionSetEvent(u32 ms); /* 0x00389070 */
extern int NetConnectDefaults(RtConnectParams *p); /* 0x003890b0 */
extern int NetSessionDefaults(RtDirectParams *p); /* 0x00389128 */
extern int NetBroadcastDefaults(int *p); /* 0x00389190 */
extern int NetResetStats(void); /* 0x003891a8 */
extern int NetSessionConnect(char *ip, u16 port); /* 0x003891e0 */
extern int NetSessionLookup(char *name, u16 port, RtLookupCallback cb); /* 0x00389278 */
extern int NetSessionResolve(char *name, void *out); /* 0x00389338 */
extern int NetSessionCancel(void); /* 0x003893a0 */
extern int NetGetSocketAddress(u16 connection, void *out); /* 0x003893f0 */
extern int NetSessionReset(void *out); /* 0x00389450 */
extern void NetSessionState(char *ip, int port); /* 0x00389480 */
extern int NetSessionClose(void); /* 0x003894b0 */
extern int NetPumpConnection(u16 connection, u8 what); /* 0x00389530 */
extern int ConnUpdate(RtConnection *c, u8 what); /* 0x00389600 */
extern int ConnReceive(RtConnection *c, RtStream *s); /* 0x00389750 */
extern int ConnDispatch(RtConnection *c, RtStream *s, u8 what); /* 0x003899f0 */
extern int SessionUpdate(u8 what); /* 0x00389ac8 */
extern int BroadcastUpdate(void); /* 0x00389bb8 */
extern int ConnAlloc(u16 *out, u32 type, u32 rxSize, u32 txSize); /* 0x00389c90 */
extern int ConnFree(u16 connection); /* 0x00389fd8 */
extern int ConnIsValid(RtConnection *c); /* 0x0038a150 */
extern int NetIsValid(u16 connection); /* 0x0038a1f0 */
extern int NetFind(u16 connection, RtConnection **out); /* 0x0038a240 */
extern int NetGet(u16 connection, RtConnection **out); /* 0x0038a290 */
extern int StreamIsValid(RtStream *s); /* 0x0038a2e0 */
extern int StreamSendKey(RtStream *s, u16 context); /* 0x0038a308 */
extern int StreamSendConnect(u32 type, RtStream *s, u16 a, void *data, u16 length); /* 0x0038a388 */
extern int BuildConnect(u8 *out, u16 size, int type, u16 connection, u16 a, void *data, u16 length); /* 0x0038a4b8 */
extern int ConnectSize(u16 length, u16 *size); /* 0x0038a698 */
extern int ClockSize(u16 *size); /* 0x0038a6b8 */
extern int StreamBye(RtStream *s); /* 0x0038a6d8 */
extern int StreamSendPeer(RtStream *s, u16 peer); /* 0x0038a760 */
extern int StreamSendClock(RtConnection *c, RtStream *s); /* 0x0038a828 */
extern int StreamSend(RtStream *s, int type, u16 peer, void *data, u16 length, u8 flush); /* 0x0038aa08 */
extern int StreamReserve(RtStream *s, u32 size); /* 0x0038abd0 */
extern int StreamParse(RtConnection *c, RtStream *s); /* 0x0038acb8 */
extern int ConnHandle(RtConnection *c, RtStream *s, int kind, u8 *data, u32 length); /* 0x0038ae88 */
extern int OnConnectReply(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038b1b8 */
extern int OnSecondReply(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038b4f0 */
extern int OnReady(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038b718 */
extern int OnPeer(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038b828 */
extern int OnData(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038ba10 */
extern int OnMode(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038bb10 */
extern int ConnSendKey(RtConnection *c, u16 peer); /* 0x0038bbf0 */
extern int NetOnKey(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038bc58 */
extern int OnSecondStream(RtConnection *c, int kind, u8 *data, u32 length); /* 0x0038bd40 */
extern int WriteHeader(u8 *out, RtHeader *h, u16 *size); /* 0x0038be60 */
extern int ReadHeader(u8 *in, RtHeader *h, u16 *size); /* 0x0038bef0 */
extern int StreamFlush(RtStream *s, u8 *data, u32 n, u32 timeout); /* 0x0038bf80 */
extern int StreamTransmit(RtStream *s); /* 0x0038c070 */
extern int StreamReceive(RtStream *s); /* 0x0038c200 */
extern int CheckMessageType(int type); /* 0x0038c418 */
extern int ConnSetState(RtConnection *c, u32 state); /* 0x0038c4c8 */
extern int StateIsOpen(int state); /* 0x0038c4f0 */
extern int InetError(int rc); /* 0x0038c558 */
extern int ReasonOf(int *reason, u8 code); /* 0x0038c568 */
extern int ModeOf(int *mode, u8 code); /* 0x0038c620 */
extern int ScratchReserve(u32 size); /* 0x0038c6b0 */
extern int NetGetSession(RtSession **out); /* 0x0038c740 */
extern int StreamSendBatch(RtStream *s); /* 0x0038c760 */
extern int PacketFit(u8 *data, u32 size, u32 max, u32 *fit); /* 0x0038c9c8 */
extern int StreamWrite(RtStream *s, void *data, u32 n, u16 *sent); /* 0x0038cab8 */
extern int CryptKeyOf(u16 connection, u32 *key); /* 0x0038cbc0 */
extern int CryptTypeOf(u16 connection, u8 *type); /* 0x0038cc08 */
extern int CheckVersion(u32 type, u8 major, u8 minor, u8 patch, u8 *ok); /* 0x0038cc60 */
extern int VersionOf(u32 type, u8 *major, u8 *minor, u8 *patch); /* 0x0038ccc0 */
extern int VersionWaits(u8 major, u8 minor, u8 patch, u8 *waits); /* 0x0038cd20 */
#endif
