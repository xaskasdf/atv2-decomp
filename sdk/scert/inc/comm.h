/* Types of the UDP transport of the RT library: messages plain, in order, or reliable (numbered, kept until the peer has them). */
#ifndef COMM_H
#define COMM_H
#include "net.h"

#define PEERS 18
#define WINDOW 245
#define SEND_STORE 65536
#define RECEIVE_STORE 16384

enum {
    COMM_OK = 0, COMM_ERR_TIMER = 1, COMM_ERR_SEND = 2, COMM_ERR_ARG = 3, COMM_ERR_MEMORY = 7, COMM_ERR_NOT_INIT = 9,
    COMM_ERR_TOO_LONG = 10
};
enum { MAX_DATA = 512, MAX_PACKET = 520 };
enum { FLAG_SEQUENCED = 0x10, FLAG_RELIABLE = 0x40, FLAG_NOW = 0x80 };
enum { OUT = 0, IN = 1 };

typedef void (*CommLookupCallback)(int session, char *ip, int port, int state);
typedef void (*CommPeerCallback)(char *ip, int port);

typedef struct CommReceived { char ip[16]; u16 port; u16 length; } CommReceived;             /* in front of each packet of the receive buffer */
typedef struct CommQueued { char ip[16]; s8 flags; u16 port; int length; } CommQueued;       /* in front of each packet of the send buffer */
typedef struct CommPeer { u8 ip[16]; int port; NetTime timer; } CommPeer;                    /* who has sent something lately */
typedef struct CommSequence { u32 ip; u16 port; u16 sequence; } CommSequence;                /* messages in order, without a second try */

typedef struct CommLookupState {                            /* 64 B: our address as the server sees it */
    char ip[16];                                            /* whom we ask */
    int port;                                               /* 0x10 */
    char result[16];                                        /* 0x14 */
    u16 resultPort;                                         /* 0x24 */
    int state;                                              /* 0x28: 0 known, 1 no answer, 2 error, -1 asking */
    NetTime timer;                                          /* 0x2c */
    u32 tries;                                              /* 0x34 */
    u8 known;                                               /* 0x38 */
    CommLookupCallback done;                                /* 0x3c */
} CommLookupState;

typedef struct CommWindow {                                 /* 3704 B: the last reliable messages of one direction */
    u32 ip;
    u16 port;                                               /* 0x04 */
    u16 sequence;                                           /* 0x06: the last one given */
    u32 lastAck;                                            /* 0x08 */
    u32 time;                                               /* 0x0c */
    int count;                                              /* 0x10 */
    u32 next;                                               /* 0x14 */
    u16 seqs[WINDOW];                                       /* 0x18 */
    u32 times[WINDOW];                                      /* 0x204 */
    u8 *data[WINDOW];                                       /* 0x5d8 */
    int sizes[WINDOW];                                      /* 0x9ac */
    s8 flags[WINDOW];                                       /* 0xd80 */
} CommWindow;

/* what a datagram holds, one after another; the first byte says which */
typedef struct CommMessage { u8 kind; u8 flags; u16 sequence; u32 size; } CommMessage;       /* 0: plain, 1: numbered */
typedef struct CommList { u8 kind; u16 count; } CommList;                                    /* 2: numbers held, 3: numbers received; u16s follow */
typedef struct CommRequest { u8 kind; u16 sequence; } CommRequest;                           /* 4: send this one again */

/* functions */
extern int ProbeInit(void); /* 0x0038d888 */
extern int ProbeAnswer(u8 *data, int size); /* 0x0038d8c8 */
extern int ProbeUpdate(int socket); /* 0x0038d9a8 */
extern void SocketDrain(void); /* 0x0038db18 */
extern void CommDiscard(char *ip, int port); /* 0x0038dc60 */
extern int CommRead(char *ip, u16 *port, u16 *length, u8 *data); /* 0x0038ddc0 */
extern int QueueRoom(int socket); /* 0x0038df48 */
extern int QueueAdd(int socket, char *ip, int port, int flags, int size, void *data); /* 0x0038df70 */
extern void QueueRemove(u8 *p, int size); /* 0x0038e230 */
extern void QueueFlush(int socket); /* 0x0038e2c0 */
extern void QueueSend(int socket, char *ip, int port, int flags, void *data, int size, u16 *sent); /* 0x0038e400 */
extern void PacketAdd(void *data, int size); /* 0x0038e4a0 */
extern u16 PacketSend(int socket, char *ip, int port, int flags); /* 0x0038e518 */
extern u16 SeqNext(u16 seq) __attribute__((const)); /* 0x0038e568 */
extern int SeqIsAfter(int a, int b); /* 0x0038e590 */
extern void IpParse(u8 *ip, char *text); /* 0x0038e5c0 */
extern void IpFormat(char *text, u8 *ip); /* 0x0038e688 */
extern int CommVersion(char *out, s16 size); /* 0x0038e6d0 */
extern int CommInit(void); /* 0x0038e830 */
extern int CommShutdown(void); /* 0x0038e860 */
extern int CommOpen(int *socket, int port, u32 timeout, u32 txSize, u32 rxSize, u32 interval, CommPeerCallback onTimeout); /* 0x0038e880 */
extern int CommSetInterval(int socket, u32 interval); /* 0x0038eae8 */
extern int CommClose(int socket); /* 0x0038eb10 */
extern void ReceiveStoreRemove(u8 *p, int size); /* 0x0038ecb8 */
extern int SendStoreRoom(int socket); /* 0x0038ed40 */
extern void SendStoreRemove(u8 *p, int size); /* 0x0038ed58 */
extern u8 *SendStoreAdd(int socket, void *data, int size); /* 0x0038edf8 */
extern u8 *ReceiveStoreAdd(int socket, void *data, int size); /* 0x0038ee80 */
extern CommWindow *WindowFind(int socket, u32 which, void *ip, int port); /* 0x0038ef00 */
extern CommWindow *WindowAt(int socket, u32 which, u32 i); /* 0x0038ef78 */
extern CommWindow *WindowNew(int socket, u32 which, void *ip, int port); /* 0x0038efb0 */
extern CommWindow *WindowGet(int socket, u32 which, void *ip, int port); /* 0x0038f0a8 */
extern CommSequence *SequenceFind(int socket, u32 which, void *ip, int port); /* 0x0038f128 */
extern int SequenceForget(int socket, void *ip, int port); /* 0x0038f1a8 */
extern int SequencesClear(void); /* 0x0038f230 */
extern CommSequence *SequenceAt(int socket, u32 which, u32 i); /* 0x0038f290 */
extern CommSequence *SequenceNew(int socket, u32 which, void *ip, int port); /* 0x0038f2c8 */
extern CommSequence *SequenceGet(int socket, u32 which, void *ip, int port); /* 0x0038f3c8 */
extern void WindowFreeReceived(CommWindow *w, u32 i); /* 0x0038f448 */
extern void WindowFreeSent(CommWindow *w, u32 i); /* 0x0038f538 */
extern void WindowRemove(CommWindow *w, u32 i); /* 0x0038f618 */
extern void WindowLowest(int *index, CommWindow *w); /* 0x0038f6f8 */
extern void WindowOldest(int *index, CommWindow *w); /* 0x0038f758 */
extern int WindowAdd(CommWindow *w, u8 *data, int size, int flags); /* 0x0038f7c0 */
extern void WindowsOldest(CommWindow **window, int *index, int socket, u32 which); /* 0x0038f8e0 */
extern void WindowDeleteReceived(CommWindow *w); /* 0x0038f9d8 */
extern void WindowDeleteSent(CommWindow *w); /* 0x0038fa78 */
extern void WindowsReport(int socket); /* 0x0038fb00 */
extern int PeerFind(char *ip, int port); /* 0x0038fca8 */
extern void PeerForget(char *ip, int port); /* 0x0038fd78 */
extern void PeerAdd(int socket, char *ip, int port); /* 0x0038fdf8 */
extern void PeerSeen(int socket, char *ip, u16 port); /* 0x0038fed8 */
extern void PeersCheck(int socket); /* 0x0038ff50 */
extern int CommUpdate(int h); /* 0x00390038 */
extern int CommForget(int h, char *ip, int port, u8 keep); /* 0x003900e0 */
extern int SendReliable(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent); /* 0x003901f8 */
extern int SendSequenced(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent); /* 0x003903a8 */
extern int SendPlain(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent); /* 0x003904e0 */
extern int CommSend(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent); /* 0x003905c0 */
extern void PeerDeliver(CommWindow *p); /* 0x00390750 */
extern int PeersDeliver(int h, char *ip, u32 *port); /* 0x00390870 */
extern int ReadPlain(u8 *data, u32 *pos, u16 length); /* 0x00390978 */
extern int ReadNumbered(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port, CommWindow **peer, u8 *inOrder); /* 0x00390a90 */
extern int ReadReliable(u8 *data, u32 *pos, u16 length, int h, u32 ip, u16 port, CommWindow **peer, CommMessage *p, u8 *inOrder); /* 0x00390c48 */
extern int KeepEarly(u8 *data, u32 *pos, u16 length, int slot, int h, CommWindow *peer, CommMessage *p); /* 0x00390ed0 */
extern int ReadSequenced(u8 *data, u32 *pos, u16 length, int h, u32 ip, u16 port, CommMessage *p); /* 0x00390fe8 */
extern int ReadReceived(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port); /* 0x003910b8 */
extern int ReadHeld(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port); /* 0x00391260 */
extern int ReadRequest(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port); /* 0x00391570 */
extern int CommReceive(int h, char *ip, u32 *from, void *buffer, u16 size, u16 *received); /* 0x00391738 */
extern int CommLookup(int h, char *ip, int port, CommLookupCallback callback); /* 0x003919f8 */
extern int CommLookupResult(char *ip, u32 *port); /* 0x00391ae8 */
extern int CommLookupStop(int h); /* 0x00391b50 */
extern int CommStats(u32 kind, NetStats *out); /* 0x00391b78 */
extern int StatsReset(void); /* 0x00391cb0 */
extern int StatsAdd(int flags, u32 sent, u32 received); /* 0x00391d50 */
extern int StatsUpdate(void); /* 0x00391e20 */
extern int MeterUpdate(NetRate *m, u32 ms); /* 0x00391f30 */
extern int CommSendUsage(int h, u32 *used, u32 *percent); /* 0x00391fe0 */
extern int CommReceiveUsage(int h, u32 *used, u32 *percent); /* 0x00392060 */
extern int CommAddress(void *out); /* 0x003920e0 */
#endif
