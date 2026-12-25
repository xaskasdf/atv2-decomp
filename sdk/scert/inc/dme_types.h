/* Shared types of the DME client (connections, streams, packets). Written from the executable. */
#ifndef SDK_SCERT_INC_DME_TYPES_H
#define SDK_SCERT_INC_DME_TYPES_H
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef short s16;
typedef int s32;
typedef unsigned int u32;

enum {
    NET_OK = 0, NET_ERR_SHORT = 1, NET_ERR_ARG = 2, NET_ERR_STATE = 3, NET_ERR_NOT_INIT = 5, NET_ERR_PACK = 7,
    NET_ERR_MEMORY = 8, NET_ERR_NULL = 9, NET_ERR_CONNECTION = 11, NET_ERR_WOULDBLOCK = 14, NET_ERR_VERSION = 16,
    NET_ERR_NO_SESSION = 17, NET_ERR_PARTIAL = 19, NET_ERR_FULL = 20, NET_ERR_BUFFER = 21, NET_ERR_COMM = 22,
    NET_ERR_NOT_CONNECTED = 23, NET_ERR_TIMER = 24, NET_ERR_TIMEOUT = 25, NET_ERR_CRYPT = 27, NET_ERR_NO_KEY = 28
};
enum { PEER_ALL = 0xffff, PEER_SERVER = 0xfffe };
enum { CONN_FREE = 1, CONN_CONNECTING = 6, CONN_READY = 7, CONN_CONNECTED = 8, CONN_CLOSING = 9, CONN_CLOSED = 10, CONN_LOST = 11 };

typedef struct { u32 lo, hi; } Clock;                       /* a time stamp */
typedef struct { u32 w[6]; } RingBuffer;                    /* 24 B */

typedef struct { u8 kind; u16 length; } Header;             /* in front of every message */

/* messages waiting to be sent in one packet */
typedef struct {
    int type;
    u16 peer;
    u16 length;
    u16 count;
    u8 data[586];
} Batch;

typedef struct Stream {
    int kind;                                               /* 0x00: 0 = main, 1 = second */
    u8 allocated;                                           /* 0x04 */
    u8 active;                                              /* 0x05 */
    u16 connection;                                         /* 0x06 */
    char ip[16];                                            /* 0x08: of the second stream */
    u16 port;                                               /* 0x18 */
    int socket;                                             /* 0x1c */
    Clock lastSend;                                         /* 0x20 */
    Clock lastReceive;                                      /* 0x28 */
    u32 pingInterval;                                       /* 0x30 */
    Clock lastPing;                                         /* 0x34 */
    s16 pingsPending;                                       /* 0x3c */
    u32 flushInterval;                                      /* 0x40 */
    u8 flushNow;                                            /* 0x44 */
    u16 flushPeer;                                          /* 0x46 */
    u32 rxSize;                                             /* 0x48 */
    u32 txSize;                                             /* 0x4c */
    RingBuffer rx;                                          /* 0x50 */
    RingBuffer tx;                                          /* 0x68 */
    Batch batch;                                            /* 0x80 */
} Stream;                                                   /* 724 B */

typedef void (*ConnectCallback)(u16 connection, int connected, u16 index, u16 count, int reason);

typedef struct Connection {
    u16 index;                                              /* 0x00 */
    int type;                                               /* 0x04 */
    int state;                                              /* 0x08 */
    int fc;
    u8 key[16];                                             /* 0x10 */
    u16 f32, f34;
    u8 f36[24];
    void *extra;                                            /* 0x3c */
    u16 extraLength;                                        /* 0x40 */
    u8 f66[18];
    u16 clientIndex;                                        /* 0x54 */
    u16 clientCount;                                        /* 0x56 */
    char ip[16];                                            /* 0x58 */
    u16 port;                                               /* 0x68 */
    Clock lastTime;                                         /* 0x6c */
    Stream *streams[2];                                     /* 0x74 */
    Stream *main;                                           /* 0x7c */
    ConnectCallback onConnect;                              /* 0x80 */
    void (*onData)(u16 connection, u16 from, void *data, u16 length);      /* 0x84 */
    void (*onPeer)(u16 connection, u16 peer, void *ip, int joined);        /* 0x88 */
    void (*onMode)(u16 connection, int mode);               /* 0x8c */
} Connection;                                               /* 144 B */

typedef void (*LookupCallback)(int, u16, int);

typedef struct { int count; float mean, peak; } Meter;
typedef struct { Clock time; Meter sent, received, sentPackets, receivedPackets; } NetStats;

typedef struct {
    int type;
    u32 f4[5];
    u16 port;
    u32 f28;
    u32 timeout;
    u32 retry;
    u32 sendBuffer, receiveBuffer;
    u32 f48;
    u16 f52;
    u32 f56;
    u32 f60, f64, f68;
} ConnectParams;

typedef struct {
    u16 port;
    u32 f4;
    u32 sendBuffer, receiveBuffer;
    u32 retry;
    u32 timeout;
    u32 f24;
} SessionParams;

/* the UDP session (rt_comm) */
typedef struct {
    u8 active;
    int handle;
    int f8;
    void *onEvent;
    int f16, f20;
    void (*onData)(void *data, u16 from, void *key, u16 length);   /* 0x18 */
    int f28;
    void (*onState)(int, u16);                              /* 0x20 */
    LookupCallback onLookup;                         /* 0x24 */
} Session;

/* the broadcast socket */
typedef struct {
    u8 active;
    int handle;
    void (*onData)(void *data, u16 length);
} Broadcast;
#endif
