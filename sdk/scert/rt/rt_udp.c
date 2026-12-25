// cc: 2.96 -O2 -G0
/* RT library: messages over one UDP socket with up to 18 peers: queues, sequence numbers, windows of messages which the peer has not
   confirmed, time limits, and the question for our address as the outside sees it. */
#include "../inc/comm.h"
#include "../inc/libc.h"

/* externs */
extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */
extern int memFree(void *p); /* 0x0037cd98 */
extern int netInit(void); /* 0x0037d230 */
extern int netShutdown(void); /* 0x0037d290 */
extern int netOpen(NetSocket **out, char *address, u16 port, NetType *type); /* 0x0037d2d8 */
extern int netClose(NetSocket *handle); /* 0x0037d3c8 */
extern int netSendTo(NetSocket *handle, char *address, u16 port, void *buf, u16 size, u16 *sent); /* 0x0037d4d8 */
extern int netRecvFrom(NetSocket *handle, char *address, u16 *port, void *buf, u16 size, u16 *received); /* 0x0037d6f0 */
extern int netGetDevice(NetSocket *handle, int **device); /* 0x0037da58 */
extern int timeGetMs(u32 *ms); /* 0x0037ef78 */
extern int timeStart(NetTime *t); /* 0x0037f020 */
extern int timeNow(NetTime *t); /* 0x0037f038 */
extern int timeElapsed(NetTime *start, u32 *ms); /* 0x0037f050 */
extern int timeElapsedMs(NetTime *start, u32 *ms); /* 0x0037f0b8 */
extern u32 g_ackInterval; /* 0x0041d250 */
extern u32 g_peerTimeout; /* 0x0041d254 */
extern CommSequence *g_sequences[2]; /* 0x0041d258 */
extern u32 g_sequenceCount[2]; /* 0x0041d260 */
extern CommWindow *g_windows[2]; /* 0x0041d268 */
extern int g_windowCount[2]; /* 0x0041d270 */
extern u32 g_packetSize; /* 0x0041d278 */
extern u8 g_commOpen; /* 0x0041d27c */
u16 g_ackList[512]; /* 0x005097f8 */
u16 g_knownList[512]; /* 0x00509bf8 */
u16 g_heldList[512]; /* 0x00509ff8 */
u8 g_datagram[520]; /* 0x0050a3f8 */
u8 *g_sendStore; /* 0x0050a600 */
int g_sendUsed; /* 0x0050a604 */
u8 *g_receiveStore; /* 0x0050a608 */
int g_receiveUsed; /* 0x0050a60c */
NetSocket *g_commSocket; /* 0x0050a610 */
u16 g_commPort; /* 0x0050a614 */
u8 *g_txBuffer; /* 0x0050a618 */
u8 *g_txEnd; /* 0x0050a61c */
int g_txSize; /* 0x0050a620 */
CommPeerCallback g_onPeerTimeout; /* 0x0050a624 */
CommPeer g_peers[18]; /* 0x0050a628 */
u8 g_packet[520]; /* 0x0050a820 */
u8 *g_out; /* 0x0050aa28 */
u32 g_room; /* 0x0050aa2c */
CommLookupState g_probe; /* 0x0050aa30 */
NetTime g_statsTime; /* 0x0050aa70 */
NetStats g_stats[6]; /* 0x0050aa78 */
NetTime g_txTimer; /* 0x0050abc8 */
u8 g_txUrgent; /* 0x0050abd0 */
u32 g_txInterval; /* 0x0050abd4 */
u8 *g_rxBuffer; /* 0x0050abd8 */
u8 *g_rxEnd; /* 0x0050abdc */
u32 g_rxSize; /* 0x0050abe0 */


/* end externs */

/* 0x0038d888 (64 B) */
int ProbeInit(void)
{
    memset(&g_probe, 0, sizeof(g_probe));
    g_probe.state = 1;
    return 0;
}

/* 0x0038d8c8 (224 B) the answer: address and port, high byte first */
int ProbeAnswer(u8 *data, int size)
{
    u8 ip[4];
    u16 port;

    if (data == 0) return 1;
    if (size != 6) return 1;
    if (g_probe.state != -1) return 0;
    memcpy(ip, data, 4);
    memcpy(&port, data + 4, 2);
    sprintf(g_probe.result, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
    g_probe.known = 1;
    g_probe.resultPort = (port >> 8) | (port << 8);
    g_probe.state = 0;
    timeNow(&g_probe.timer);
    g_probe.done((int)g_commSocket, g_probe.result, g_probe.resultPort, g_probe.state);
    return 0;
}

/* 0x0038d9a8 (368 B) ask again after 800 ms, five times; later a sign of life every 5 s */
int ProbeUpdate(int socket)
{
    s8 packet[4];
    u16 sent, sentAlive;

    if (g_probe.ip[0] != 0) {
        u32 elapsed = 0;

        if (g_probe.state != 0) {
            if (g_probe.state == -1) {
                timeElapsed(&g_probe.timer, &elapsed);
                if (elapsed > 800) {
                    if (g_probe.tries < 5) {
                        packet[2] = -28;
                        if (netSendTo(g_commSocket, g_probe.ip, g_probe.port, packet, 4, &sent) != 0) g_probe.state = 2;
                        if (sent != 4) g_probe.state = 2;
                        timeNow(&g_probe.timer);
                        g_probe.tries++;
                    } else {
                        g_probe.state = 1;
                        g_probe.done(socket, g_probe.result, g_probe.resultPort, 1);
                    }
                }
            }
        } else {
            timeElapsed(&g_probe.timer, &elapsed);
            if (elapsed > 5000 && g_probe.known) {
                packet[3] = -44;
                netSendTo(g_commSocket, g_probe.ip, g_probe.port, packet, 4, &sentAlive);
                timeNow(&g_probe.timer);
            }
        }
    }
    return 0;
}

/* 0x0038db18 (328 B) take all packets from the socket */
void SocketDrain(void)
{
    CommReceived h;
    u8 *data;

    for (;;) {
        data = g_rxEnd + sizeof(h);
        memset(&h, 0, sizeof(h));
        if (g_rxBuffer + g_rxSize < g_rxEnd) return;
        if (g_rxSize - (g_rxEnd - g_rxBuffer) < 541) return;
        if (netRecvFrom(g_commSocket, h.ip, &h.port, data, 520, &h.length) != 0) return;
        if (h.length == 0) return;
        if (h.length > 520) return;
        if (strlen(h.ip) == 0) return;
        if (h.port == 0) return;
        memcpy(g_rxEnd, &h, sizeof(h));
        g_rxEnd += h.length + sizeof(h);
        PeerSeen(0, h.ip, h.port);
    }
}

/* 0x0038dc60 (352 B) throw away what came from one peer, or everything */
void CommDiscard(char *ip, int port)
{
    CommReceived h;
    u8 *p;

    if (ip == 0 && port == 0) {
        g_rxEnd = g_rxBuffer;
        return;
    }
    p = g_rxBuffer;
    while (p < g_rxEnd) {
        memcpy(&h, p, sizeof(h));
        if (strcmp(h.ip, ip) == 0 && h.port == port) {
            memmove(p, p + h.length + sizeof(h), g_rxEnd - g_rxBuffer - h.length + (g_rxBuffer - p) - sizeof(h));
            g_rxEnd = g_rxEnd - h.length - sizeof(h);
            if (g_rxEnd < g_rxBuffer) return;
        } else p += h.length + sizeof(h);
    }
}

/* 0x0038ddc0 (392 B) the next packet */
int CommRead(char *ip, u16 *port, u16 *length, u8 *data)
{
    CommReceived h;
    u8 *p = g_rxBuffer;

    if (ip == 0) return 3;
    if (port == 0) return 3;
    if (length == 0) return 3;
    if (data == 0) return 3;
    *length = 0;
    *port = 0;
    *ip = 0;
    *data = 0;
    if (g_rxEnd == p) return 0;
    if ((u32)(g_rxEnd - p) < sizeof(h)) {
        g_rxEnd = g_rxBuffer;
        return 5;
    }
    memcpy(&h, p, sizeof(h));
    p += sizeof(h);
    if (g_rxEnd - p < h.length) {
        g_rxEnd = g_rxBuffer;
        return 5;
    }
    memcpy(data, p, h.length);
    memcpy(ip, h.ip, 16);
    *port = h.port;
    *length = h.length;
    p += h.length;
    memmove(g_rxBuffer, p, g_rxEnd - p);
    g_rxEnd = g_rxEnd - h.length - sizeof(h);
    if (g_rxEnd < g_rxBuffer) return 7;
    return 0;
}

/* 0x0038df48 (40 B) */
int QueueRoom(int socket)
{
    return g_txBuffer + g_txSize - g_txEnd;
}

/* 0x0038df70 (704 B) add to a waiting packet for the same peer, or make a new one */
int QueueAdd(int socket, char *ip, int port, int flags, int size, void *data)
{
    u8 *p = g_txBuffer;

    if (ip == 0) return 0;
    if (port <= 0) return 0;
    if (size <= 0) return 0;
    if (data == 0) return 0;
    if (p == 0) return 0;
    if (g_txEnd < p) return 0;
    {
        CommQueued n;

        while (p < g_txEnd && QueueRoom(socket) >= size) {
            CommQueued h;
            u8 *next;

            memcpy(&h, p, sizeof(h));
            next = p + h.length + sizeof(h);
            if (h.length + size <= 512 && strcmp(ip, h.ip) == 0 && h.port == port && (h.flags & 0x80) == 0) {
                int rest = g_txEnd - next;

                if (rest != 0) memmove(next + size, next, rest);
                memcpy(next, data, size);
                h.length += size;
                h.flags |= flags;
                memcpy(p, &h, sizeof(h));
                g_txEnd += size;
                return 1;
            }
            p = next;
        }
        if (QueueRoom(socket) < size + (int)sizeof(n)) {
            QueueFlush(socket);
            if (QueueRoom(socket) < size + (int)sizeof(n)) return 0;
        }
        memcpy(n.ip, ip, 16);
        n.port = port;
        n.length = size;
        n.flags = flags;
        memcpy(g_txEnd, &n, sizeof(n));
        g_txEnd += sizeof(n);
        memcpy(g_txEnd, data, size);
        g_txEnd += size;
    }
    return 1;
}

/* 0x0038e230 (144 B) */
void QueueRemove(u8 *p, int size)
{
    int rest = g_txEnd - (p + size);

    if (rest < 0) return;
    if (p < g_txBuffer) return;
    if (g_txEnd < p) return;
    if (g_txEnd < p + size) return;
    if (rest > 0) memmove(p, p + size, rest);
    g_txEnd -= size;
}

/* 0x0038e2c0 (320 B) send until the socket takes no more */
void QueueFlush(int socket)
{
    CommQueued h;
    u16 sent;
    int full = 0;

    while (g_txEnd > g_txBuffer && !full) {
        u8 *p = g_txBuffer;

        if (p == 0) return;
        memcpy(&h, p, sizeof(h));
        netSendTo(g_commSocket, h.ip, h.port, p + sizeof(h), h.length, &sent);
        if (sent == h.length) {
            if (h.flags & 0x80) g_txUrgent--;
            QueueRemove(g_txBuffer, sent + sizeof(h));
            timeNow(&g_txTimer);
        } else full = 1;
    }
}

/* 0x0038e400 (160 B) */
void QueueSend(int socket, char *ip, int port, int flags, void *data, int size, u16 *sent)
{
    u32 elapsed;

    if (QueueAdd(socket, ip, port, flags, size, data) != 0) *sent = size;
    else *sent = 0;
    timeElapsed(&g_txTimer, &elapsed);
    if (g_txUrgent != 0 || elapsed > g_txInterval) QueueFlush(socket);
}

/* 0x0038e4a0 (120 B) */
void PacketAdd(void *data, int size)
{
    if (data == 0) return;
    if (size <= 0) return;
    if (g_packetSize + size > 520) return;
    memcpy(g_packet + g_packetSize, data, size);
    g_packetSize += size;
}

/* 0x0038e518 (80 B) */
u16 PacketSend(int socket, char *ip, int port, int flags)
{
    u16 sent = 0;

    if (g_packetSize != 0) {
        QueueSend(socket, ip, port, flags, g_packet, g_packetSize, &sent);
        g_packetSize = 0;
    }
    return sent;
}

/* 0x0038e568 (40 B) */
u16 SeqNext(u16 seq)
{
    if (seq > 0xfffd) return 0;
    return seq + 1;
}

/* 0x0038e590 (48 B) is a after b, when the numbers start again at 0? */
int SeqIsAfter(int a, int b)
{
    int d = a - b;

    if (d > 32767) return 0;
    if (d < -32767) return 1;
    if (d > 0) return 1;
    return 0;
}

/* 0x0038e5c0 (200 B) */
void IpParse(u8 *ip, char *text)
{
    char copy[16];
    char *p = copy;
    char *dot;
    int i;

    if (ip == 0) return;
    if (text == 0) return;
    if (strlen(text) == 0) return;
    memset(ip, 0, 4);
    strncpy(copy, text, 16);
    for (i = 0; i < 3; i++) {
        dot = strstr(p, ".");
        if (dot != 0) {
            *dot = 0;
            ip[i] = atoi(p);
            p = dot + 1;
        }
    }
    ip[3] = atoi(p);
}

/* 0x0038e688 (72 B) */
void IpFormat(char *text, u8 *ip)
{
    if (text == 0) return;
    if (ip == 0) return;
    sprintf(text, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

/* 0x0038e6d0 (352 B) when the library was built: 10.09.2002.13.04.43 */
int CommVersion(char *out, s16 size)
{
    char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec\0";
    char name[16];
    char text[32];
    const char *date;
    const char *time;
    int month;

    if (out == 0) return 3;
    if (size <= 0) return 3;
    date = "Oct  9 2002";
    time = "13:04:43";
    sprintf(name, "%.3s", date);
    month = (strstr(months, name) - months) / 3 + 1;
    sprintf(text, "%.2d.%.2d.%.4s.%.2s.%.2s.%.2s", month, atoi(date + 4), date + 7, time, time + 3, time + 6);
    strncpy(out, text, size);
    return 0;
}

/* 0x0038e830 (48 B) */
int CommInit(void)
{
    int rc;

    netInit();
    ProbeInit();
    rc = StatsReset();
    if (rc != 0) return rc;
    return 0;
}

/* 0x0038e860 (32 B) */
int CommShutdown(void)
{
    netShutdown();
    return 0;
}

/* 0x0038e880 (616 B) */
int CommOpen(int *socket, int port, u32 timeout, u32 txSize, u32 rxSize, u32 interval, CommPeerCallback onTimeout)
{
    NetType type;
    int rc;

    if (socket == 0) return 3;
    if (port <= 0) return 3;
    if (g_commOpen == 1) return 8;
    g_txInterval = interval;
    g_txUrgent = 0;
    timeNow(&g_txTimer);
    g_onPeerTimeout = onTimeout;
    g_peerTimeout = timeout != 0 ? timeout : 45000;
    memset(g_peers, 0, sizeof(g_peers));
    memset(&type, 0, sizeof(type));
    type.kind = 1;
    type.size = 520;
    if (netOpen(&g_commSocket, 0, port, &type) != 0) return 1;
    g_commPort = port;
    if (memAllocClear(&g_sequences[0], PEERS * sizeof(CommSequence)) != 0) return 1;
    if (memAllocClear(&g_sequences[1], PEERS * sizeof(CommSequence)) != 0) return 1;
    rc = SequencesClear();
    if (rc != 0) return rc;
    if (memAllocClear(&g_windows[0], PEERS * sizeof(CommWindow)) != 0) return 1;
    g_windowCount[0] = 0;
    if (memAllocClear(&g_windows[1], PEERS * sizeof(CommWindow)) != 0) return 1;
    g_windowCount[1] = 0;
    g_sendUsed = 0;
    if (memAllocClear(&g_sendStore, SEND_STORE) != 0) return 1;
    g_receiveUsed = 0;
    if (memAllocClear(&g_receiveStore, RECEIVE_STORE) != 0) return 1;
    g_rxSize = rxSize < 4096 ? 4096 : rxSize;
    if (memAllocClear(&g_rxBuffer, g_rxSize) != 0) return 1;
    g_rxEnd = g_rxBuffer;
    g_txSize = txSize < 16384 ? 16384 : txSize;
    if (memAllocClear(&g_txBuffer, g_txSize) != 0) return 1;
    g_txEnd = g_txBuffer;
    *socket = 0;
    g_commOpen = 1;
    return 0;
}

/* 0x0038eae8 (40 B) */
int CommSetInterval(int socket, u32 interval)
{
    if (g_commOpen == 0) return 9;
    g_txInterval = interval;
    return 0;
}

/* 0x0038eb10 (424 B) */
int CommClose(int socket)
{
    NetTime start;
    u32 elapsed;

    if (g_commOpen == 0) return 9;
    timeNow(&start);
    do {
        CommUpdate(socket);
        timeElapsed(&start, &elapsed);
    } while (elapsed < 500);
    if (g_sendStore != 0) {
        if (memFree(&g_sendStore) != 0) return 1;
    }
    if (g_receiveStore != 0) {
        if (memFree(&g_receiveStore) != 0) return 1;
    }
    if (g_txBuffer != 0) {
        if (memFree(&g_txBuffer) != 0) return 1;
    }
    if (g_rxBuffer != 0) {
        if (memFree(&g_rxBuffer) != 0) return 1;
    }
    if (g_windows[0] != 0) {
        if (memFree(&g_windows[0]) != 0) return 1;
        g_windows[0] = 0;
    }
    if (g_windows[1] != 0) {
        if (memFree(&g_windows[1]) != 0) return 1;
        g_windows[1] = 0;
    }
    if (g_sequences[0] != 0) {
        if (memFree(&g_sequences[0]) != 0) return 1;
        g_sequences[0] = 0;
    }
    if (g_sequences[1] != 0) {
        if (memFree(&g_sequences[1]) != 0) return 1;
        g_sequences[1] = 0;
    }
    netClose(g_commSocket);
    g_commOpen = 0;
    return 0;
}

/* 0x0038ecb8 (136 B) */
void ReceiveStoreRemove(u8 *p, int size)
{
    int rest;

    if (p == 0) return;
    if (size <= 0) return;
    if (p < g_receiveStore) return;
    if (g_receiveUsed < size) return;
    rest = g_receiveUsed - size - (p - g_receiveStore);
    if (rest > 0) memmove(p, p + size, rest);
    g_receiveUsed -= size;
}

/* 0x0038ed40 (24 B) */
int SendStoreRoom(int socket)
{
    return SEND_STORE - g_sendUsed;
}

/* 0x0038ed58 (160 B) */
void SendStoreRemove(u8 *p, int size)
{
    int rest;

    if (p == 0) return;
    if (size <= 0) return;
    if (p < g_sendStore) return;
    if (g_sendUsed < size) return;
    if (g_sendUsed > SEND_STORE) return;
    rest = g_sendUsed - size - (p - g_sendStore);
    if (rest > 0) memmove(p, p + size, rest);
    g_sendUsed -= size;
}

/* 0x0038edf8 (136 B) */
u8 *SendStoreAdd(int socket, void *data, int size)
{
    u8 *p = g_sendStore + g_sendUsed;

    if (size <= 0) return 0;
    if (data == 0) return 0;
    if (g_sendUsed + size > SEND_STORE) return 0;
    memcpy(p, data, size);
    g_sendUsed += size;
    return p;
}

/* 0x0038ee80 (128 B) */
u8 *ReceiveStoreAdd(int socket, void *data, int size)
{
    u8 *p = g_receiveStore + g_receiveUsed;

    if (size <= 0) return 0;
    if (data == 0) return 0;
    if (g_receiveUsed + size > RECEIVE_STORE) return 0;
    memcpy(p, data, size);
    g_receiveUsed += size;
    return p;
}

/* 0x0038ef00 (120 B) */
CommWindow *WindowFind(int socket, u32 which, void *ip, int port)
{
    CommWindow *w;
    int i;

    if (which >= 2) return 0;
    if (ip == 0) return 0;
    if (port <= 0) return 0;
    w = g_windows[which];
    for (i = 0; i < PEERS; i++, w++) {
        if (w->ip == *(u32 *)ip && w->port == port) return w;
    }
    return 0;
}

/* 0x0038ef78 (56 B) */
CommWindow *WindowAt(int socket, u32 which, u32 i)
{
    if (which >= 2) return 0;
    if (i >= PEERS) return 0;
    return &g_windows[which][i];
}

/* 0x0038efb0 (248 B) */
CommWindow *WindowNew(int socket, u32 which, void *ip, int port)
{
    u32 now;
    CommWindow *w;
    u32 n;
    int i;

    if (which >= 2) return 0;
    if (ip == 0) return 0;
    if (port <= 0) return 0;
    timeGetMs(&now);
    n = g_windowCount[which];
    g_windowCount[which] = n + 1;
    w = WindowAt(socket, which, n);
    if (w != 0) {
        w->lastAck = 0;
        w->sequence = 0;
        w->count = 0;
        w->next = 0;
        memcpy(&w->time, &now, sizeof(now));
        w->port = port;
        memcpy(&w->ip, ip, 4);
        for (i = 0; i < WINDOW; i++) w->data[i] = 0;
    }
    return w;
}

/* 0x0038f0a8 (128 B) */
CommWindow *WindowGet(int socket, u32 which, void *ip, int port)
{
    CommWindow *w;

    if (which >= 2) return 0;
    if (ip == 0) return 0;
    if (port <= 0) return 0;
    w = WindowFind(socket, which, ip, port);
    if (w == 0) w = WindowNew(socket, which, ip, port);
    return w;
}

/* 0x0038f128 (128 B) */
CommSequence *SequenceFind(int socket, u32 which, void *ip, int port)
{
    CommSequence *s;
    int i;

    if (which >= 2) return 0;
    if (ip == 0) return 0;
    if (port <= 0) return 0;
    for (i = 0; i < PEERS; i++) {
        s = &g_sequences[which][i];
        if (s->ip == *(u32 *)ip && s->port == port) return s;
    }
    return 0;
}

/* 0x0038f1a8 (136 B) */
int SequenceForget(int socket, void *ip, int port)
{
    CommSequence *s;
    int i;

    if (ip == 0) return 1;
    if (port <= 0) return 1;
    for (i = 0; i < 2; i++) {
        s = SequenceFind(socket, i, ip, port);
        if (s != 0) {
            s->ip = 0;
            s->port = 0;
            s->sequence = 0;
        }
    }
    return 0;
}

/* 0x0038f230 (96 B) */
int SequencesClear(void)
{
    u32 i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < PEERS; j++) {
            g_sequences[i][j].ip = 0;
            g_sequences[i][j].port = 0;
            g_sequences[i][j].sequence = 0;
        }
        g_sequenceCount[i] = 0;
    }
    return 0;
}

/* 0x0038f290 (56 B) */
CommSequence *SequenceAt(int socket, u32 which, u32 i)
{
    if (which >= 2) return 0;
    if (i >= PEERS) return 0;
    return &g_sequences[which][i];
}

/* 0x0038f2c8 (256 B) */
CommSequence *SequenceNew(int socket, u32 which, void *ip, int port)
{
    CommSequence *s = 0;
    int found = 0;
    u32 i;

    if (which >= 2) return 0;
    if (ip == 0) return 0;
    if (port <= 0) return 0;
    for (i = 0; i < g_sequenceCount[which]; i++) {
        s = &g_sequences[which][i];
        if (s->ip == 0) {
            found = 1;
            break;
        }
    }
    if (!found) {
        u32 n = g_sequenceCount[which];

        g_sequenceCount[which] = n + 1;
        s = SequenceAt(socket, which, n);
    }
    if (s != 0) {
        s->port = port;
        s->sequence = 0;
        memcpy(&s->ip, ip, 4);
    }
    return s;
}

/* 0x0038f3c8 (128 B) */
CommSequence *SequenceGet(int socket, u32 which, void *ip, int port)
{
    CommSequence *s;

    if (which >= 2) return 0;
    if (ip == 0) return 0;
    if (port <= 0) return 0;
    s = SequenceFind(socket, which, ip, port);
    if (s == 0) s = SequenceNew(socket, which, ip, port);
    return s;
}

/* 0x0038f448 (240 B) free the data of a received message: what lies behind it moves */
void WindowFreeReceived(CommWindow *w, u32 i)
{
    u8 *data;
    int size;
    int k, j;

    if (w == 0) return;
    if (i >= WINDOW) return;
    data = w->data[i];
    size = w->sizes[i];
    ReceiveStoreRemove(data, size);
    w->data[i] = 0;
    w->sizes[i] = 0;
    for (k = 0; k < g_windowCount[1]; k++) {
        w = WindowAt((int)g_commSocket, 1, k);
        for (j = 0; j < WINDOW; j++) {
            if (w->data[j] > data) w->data[j] -= size;
        }
    }
}

/* 0x0038f538 (224 B) the same for a sent message */
void WindowFreeSent(CommWindow *w, u32 i)
{
    u8 *data;
    int size;
    int k, j;

    if (w == 0) return;
    if (i >= WINDOW) return;
    data = w->data[i];
    size = w->sizes[i];
    SendStoreRemove(data, size);
    for (k = 0; k < g_windowCount[0]; k++) {
        CommWindow *x = WindowAt((int)g_commSocket, 0, k);

        for (j = 0; j < x->count; j++) {
            if (x->data[j] > data) x->data[j] -= size;
        }
    }
}

/* 0x0038f618 (224 B) */
void WindowRemove(CommWindow *w, u32 i)
{
    int rest;

    if (w == 0) return;
    if (i >= WINDOW) return;
    WindowFreeSent(w, i);
    rest = w->count - i - 1;
    if (rest > 0) {
        memmove(&w->data[i], &w->data[i + 1], rest * 4);
        memmove(&w->seqs[i], &w->seqs[i + 1], rest * 2);
        memmove(&w->times[i], &w->times[i + 1], rest * 4);
        memmove(&w->sizes[i], &w->sizes[i + 1], rest * 4);
        memmove(&w->flags[i], &w->flags[i + 1], rest);
    }
    w->count--;
}

/* 0x0038f6f8 (96 B) meant to find the message with the highest number, but -1 is compared without sign: always -1 */
void WindowLowest(int *index, CommWindow *w)
{
    u32 newest = -1;
    int i;

    if (w == 0) return;
    if (index == 0) return;
    *index = -1;
    for (i = 0; i < WINDOW; i++) {
        if (w->seqs[i] > newest && w->data[i] != 0) {
            *index = i;
            newest = w->seqs[i];
        }
    }
}

/* 0x0038f758 (104 B) */
void WindowOldest(int *index, CommWindow *w)
{
    u32 oldest;
    int i;

    if (w == 0) return;
    if (index == 0) return;
    oldest = w->times[0];
    *index = 0;
    for (i = 1; i < w->count; i++) {
        u32 time = w->times[i];

        if (time < oldest) {
            *index = i;
            oldest = time;
        }
    }
}

/* 0x0038f7c0 (288 B) returns the number of the message */
int WindowAdd(CommWindow *w, u8 *data, int size, int flags)
{
    int oldest;
    int seq;
    int n;
    int freed;

    if (w == 0) return -1;
    if (data == 0) return -1;
    if (size <= 0) return -1;
    n = w->count;
    seq = SeqNext(w->sequence);
    if (n >= WINDOW) {
        WindowOldest(&oldest, w);
        freed = w->sizes[oldest];
        WindowRemove(w, oldest);
        n = w->count;
        data -= freed;
    }
    w->seqs[n] = w->sequence = seq;
    w->data[n] = data;
    w->sizes[n] = size;
    w->flags[n] = flags;
    w->count++;
    timeGetMs(&w->times[n]);
    return seq;
}

/* 0x0038f8e0 (248 B) */
void WindowsOldest(CommWindow **window, int *index, int socket, u32 which)
{
    u32 oldest = 0;
    CommWindow *w;
    int i, j;

    if (window == 0) return;
    if (index == 0) return;
    if (which >= 2) return;
    *window = 0;
    *index = 0;
    for (i = 0; i < PEERS; i++) {
        w = WindowAt(socket, which, i);
        if (w != 0 && w->count != 0) {
            for (j = 0; j < w->count; j++) {
                if (oldest == 0 || w->times[j] < oldest) {
                    oldest = w->times[j];
                    *index = j;
                    *window = w;
                }
            }
        }
    }
}

/* 0x0038f9d8 (160 B) */
void WindowDeleteReceived(CommWindow *w)
{
    CommWindow *last;
    int i;

    if (w == 0) return;
    for (i = 0; i < WINDOW; i++) {
        if (w->data[i] != 0) WindowFreeReceived(w, i);
    }
    last = &g_windows[1][PEERS - 1];
    if (last == 0) return;
    memmove(w, w + 1, (u8 *)last - (u8 *)w - sizeof(CommWindow));
    g_windowCount[1]--;
}

/* 0x0038fa78 (136 B) */
void WindowDeleteSent(CommWindow *w)
{
    CommWindow *last;

    if (w == 0) return;
    while (w->count != 0) WindowRemove(w, 0);
    last = &g_windows[0][PEERS - 1];
    if (last == 0) return;
    memmove(w, w + 1, (u8 *)last - (u8 *)w - sizeof(CommWindow));
    g_windowCount[0]--;
}

static __inline__ s16 Same(s16 x)
{
    return x;
}

/* 0x0038fb00 (424 B) tell each peer which messages are still open */
void WindowsReport(int socket)
{
    char ip[16];
    CommList h;
    s16 seq;
    u32 now;
    CommWindow *w;
    int port;
    u32 i, j;

    timeGetMs(&now);
    for (i = 0; i < PEERS; i++) {
        w = WindowAt(socket, 0, i);
        if (w != 0 && w->count != 0) {
            ip[0] = 0;
            IpFormat(ip, (u8 *)&w->ip);
            port = w->port;
            if (strlen(ip) != 0 && now - w->lastAck > g_ackInterval) {
                h.kind = 2;
                h.count = w->count;
                PacketAdd(&h, 4);
                for (j = 0; j < w->count; j++) {
                    seq = ((s16 *)w->seqs)[j];
                    if (g_packetSize + 2 > 520) {
                        j = w->count;
                        break;
                    }
                    PacketAdd(&seq, 2);
                }
                if (g_packetSize != 0) {
                    PacketSend((int)g_commSocket, ip, port, 0);
                    w->lastAck = now;
                }
            }
        }
    }
}

/* 0x0038fca8 (208 B) */
int PeerFind(char *ip, int port)
{
    int i;

    if (ip == 0) return -1;
    if (strlen(ip) == 0) return -1;
    if (port == 0) return -1;
    for (i = 0; i < PEERS; i++) {
        if (g_peers[i].ip[0] != 0 && g_peers[i].port != 0 && strcmp(ip, g_peers[i].ip) == 0 && port == g_peers[i].port) return i;
    }
    return -1;
}

/* 0x0038fd78 (128 B) */
void PeerForget(char *ip, int port)
{
    u32 i;

    if (ip == 0) return;
    if (strlen(ip) == 0) return;
    if (port == 0) return;
    i = PeerFind(ip, port);
    if (i < PEERS) memset(&g_peers[i], 0, sizeof(CommPeer));
}

/* 0x0038fdf8 (224 B) */
void PeerAdd(int socket, char *ip, int port)
{
    int i;

    if (ip == 0) return;
    if (strlen(ip) == 0) return;
    if (port == 0) return;
    if (PeerFind(ip, port) != -1) return;
    for (i = 0; i < PEERS; i++) {
        if (g_peers[i].ip[0] == 0 && g_peers[i].port == 0) {
            strncpy(g_peers[i].ip, ip, 16);
            g_peers[i].port = port;
            timeNow(&g_peers[i].timer);
            return;
        }
    }
}

/* 0x0038fed8 (120 B) */
void PeerSeen(int socket, char *ip, u16 port)
{
    int i;

    if (ip == 0) return;
    if (strlen(ip) == 0) return;
    if (port == 0) return;
    i = PeerFind(ip, port);
    if (i >= 0 && i < PEERS) timeNow(&g_peers[i].timer);
}

/* 0x0038ff50 (232 B) */
void PeersCheck(int socket)
{
    u32 elapsed;
    int i;

    for (i = 0; i < PEERS; i++) {
        if (g_peers[i].ip[0] != 0 && g_peers[i].port != 0) {
            timeElapsed(&g_peers[i].timer, &elapsed);
            if (elapsed > g_peerTimeout) {
                timeNow(&g_peers[i].timer);
                if (g_onPeerTimeout != 0) g_onPeerTimeout(g_peers[i].ip, g_peers[i].port);
            }
        }
    }
}

/* 0x00390038 (168 B) to be called often */
int CommUpdate(int h)
{
    u32 elapsed;
    int rc;

    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    rc = StatsUpdate();
    if (rc) return rc;
    ProbeUpdate(h);
    timeElapsed(&g_txTimer, &elapsed);
    if (g_txUrgent || elapsed > g_txInterval) QueueFlush(h);
    WindowsReport(h);
    PeersCheck(h);
    SocketDrain();
    return 0;
}

/* 0x003900e0 (280 B) forget an address, unless keep */
int CommForget(int h, char *ip, int port, u8 keep)
{
    u32 address;
    CommWindow *p;
    int rc;

    if (!ip) return COMM_ERR_ARG;
    if (port <= 0) return COMM_ERR_ARG;
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    if (keep) return 0;
    IpParse((u8 *)&address, ip);
    p = WindowFind(h, OUT, &address, port);
    if (p) WindowDeleteSent(p);
    p = WindowFind(h, IN, &address, port);
    if (p) WindowDeleteReceived(p);
    rc = SequenceForget(h, &address, port);
    if (rc) return rc;
    if (g_windowCount[OUT] == 0 && g_windowCount[IN] == 0) CommDiscard(0, 0);
    else CommDiscard(ip, port);
    PeerForget(ip, port);
    return 0;
}

/* 0x003901f8 (432 B) */
int SendReliable(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent)
{
    CommMessage packet;
    u32 address;
    CommWindow *oldest;
    int index;
    CommWindow *peer;
    u8 *kept;

    if (!ip) return COMM_ERR_ARG;
    if (port <= 0) return COMM_ERR_ARG;
    if (!data) return COMM_ERR_ARG;
    if (!size) return COMM_ERR_ARG;
    if (!sent) return COMM_ERR_ARG;
    if (size + sizeof(CommMessage) > MAX_PACKET) return COMM_ERR_TOO_LONG;
    IpParse((u8 *)&address, ip);
    peer = WindowGet(h, OUT, &address, port);
    if (!peer) return COMM_ERR_MEMORY;
    packet.kind = 1;
    packet.flags = flags;
    packet.sequence = SeqNext(peer->sequence);
    packet.size = size;
    PacketAdd(&packet, sizeof(packet));
    PacketAdd(data, size);
    if (PacketSend((int)g_commSocket, ip, port, flags)) {
        for (;;) {
            if (SendStoreRoom(h) < size) {
                WindowsOldest(&oldest, &index, h, OUT);
                if (oldest) {
                    WindowRemove(oldest, index);
                    continue;
                }
            }
            break;
        }
        kept = SendStoreAdd(h, data, size);
        if (kept) {
            WindowAdd(peer, kept, size, flags);
            *sent = size;
            return 0;
        }
        *sent = 0;
        return COMM_ERR_SEND;
    }
    *sent = 0;
    return COMM_ERR_SEND;
}

/* 0x003903a8 (312 B) */
int SendSequenced(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent)
{
    CommMessage packet;
    u32 address;
    CommSequence *channel;

    if (!ip) return COMM_ERR_ARG;
    if (port <= 0) return COMM_ERR_ARG;
    if (!data) return COMM_ERR_ARG;
    if (!size) return COMM_ERR_ARG;
    if (!sent) return COMM_ERR_ARG;
    if (size + sizeof(CommMessage) > MAX_PACKET) return COMM_ERR_TOO_LONG;
    IpParse((u8 *)&address, ip);
    channel = SequenceGet(h, OUT, &address, port);
    if (!channel) return COMM_ERR_MEMORY;
    packet.kind = 1;
    packet.flags = flags;
    packet.sequence = SeqNext(channel->sequence);
    packet.size = size;
    channel->sequence = packet.sequence;
    PacketAdd(&packet, sizeof(packet));
    PacketAdd(data, size);
    if (!PacketSend((int)g_commSocket, ip, port, flags)) {
        *sent = 0;
        return COMM_ERR_SEND;
    }
    *sent = size;
    return 0;
}

/* 0x003904e0 (224 B) */
int SendPlain(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent)
{
    CommMessage packet;

    if (!ip) return COMM_ERR_ARG;
    if (port <= 0) return COMM_ERR_ARG;
    if (!data) return COMM_ERR_ARG;
    if (!size) return COMM_ERR_ARG;
    if (!sent) return COMM_ERR_ARG;
    if (size + sizeof(CommMessage) > MAX_PACKET) return COMM_ERR_TOO_LONG;
    packet.kind = 0;
    packet.size = size;
    PacketAdd(&packet, sizeof(packet));
    PacketAdd(data, size);
    if (!PacketSend((int)g_commSocket, ip, port, flags)) {
        *sent = 0;
        return COMM_ERR_SEND;
    }
    *sent = size;
    return 0;
}

/* 0x003905c0 (400 B) */
int CommSend(int h, int flags, char *ip, int port, void *data, u16 size, u16 *sent)
{
    int rc;

    if (!ip) return COMM_ERR_ARG;
    if (port <= 0) return COMM_ERR_ARG;
    if (!data) return COMM_ERR_ARG;
    if (!size) return COMM_ERR_ARG;
    if (!sent) return COMM_ERR_ARG;
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    rc = StatsAdd(flags, size, 0);
    if (rc) return rc;
    if (flags & FLAG_NOW) g_txUrgent++;
    if (flags & FLAG_RELIABLE) {
        PeerAdd(h, ip, port);
        rc = SendReliable(h, flags, ip, port, data, size, sent);
        if (rc) return rc;
    } else if (flags & FLAG_SEQUENCED) {
        PeerAdd(h, ip, port);
        rc = SendSequenced(h, flags, ip, port, data, size, sent);
        if (rc) return rc;
    } else {
        rc = SendPlain(h, flags, ip, port, data, size, sent);
        if (rc) return rc;
    }
    return 0;
}

/* 0x00390750 (288 B) hand out the messages which came too early and are now next */
void PeerDeliver(CommWindow *p)
{
    int i;
    u16 next;
    int found;

    if (!p) return;
    do {
        next = SeqNext(p->sequence);
        found = 0;
        for (i = 0; i < WINDOW; i++) {
            if (p->seqs[i] == next) {
                if (p->data[i]) {
                    if (p->sizes[i] < g_room) {
                        memcpy(g_out, p->data[i], p->sizes[i]);
                        g_out += p->sizes[i];
                        g_room -= p->sizes[i];
                        WindowFreeReceived(p, i);
                        p->sequence = next;
                        found = 1;
                    }
                } else {
                    p->sequence = next;
                    found = 1;
                }
                break;
            }
        }
    } while (found);
}

/* 0x00390870 (264 B) 1 when a peer had messages to hand out */
int PeersDeliver(int h, char *ip, u32 *port)
{
    u32 room = g_room;
    int i;
    CommWindow *p;

    if (!ip) return 0;
    if (!port) return 0;
    for (i = 0; i < g_windowCount[IN]; i++) {
        p = &g_windows[IN][i];
        if (p) {
            PeerDeliver(p);
            if (room != g_room) {
                IpFormat(ip, (u8 *)&p->ip);
                *port = p->port;
                return 1;
            }
        }
    }
    return 0;
}

/* 0x00390978 (280 B) */
int ReadPlain(u8 *data, u32 *pos, u16 length)
{
    CommMessage p;

    if (!data) return COMM_ERR_ARG;
    if (!pos) return COMM_ERR_ARG;
    if (!length) return COMM_ERR_ARG;
    if (*pos >= length || length - *pos <= sizeof(p)) {
        *pos = length;
        return 0;
    }
    p = *(CommMessage *)(data + *pos);
    *pos += sizeof(p);
    if (*pos >= length || length - *pos < p.size || g_room < p.size || p.size > MAX_DATA) {
        *pos = length;
        return 0;
    }
    memcpy(g_out, data + *pos, p.size);
    g_out += p.size;
    g_room -= p.size;
    *pos += p.size;
    return 0;
}

/* 0x00390a90 (440 B) */
int ReadNumbered(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port, CommWindow **peer, u8 *inOrder)
{
    CommMessage p;
    u32 address = 0;
    int rc;

    if (!data) return COMM_ERR_ARG;
    if (!pos) return COMM_ERR_ARG;
    if (!length) return COMM_ERR_ARG;
    if (!ip) return COMM_ERR_ARG;
    if (!port) return COMM_ERR_ARG;
    if (!peer) return COMM_ERR_ARG;
    if (!inOrder) return COMM_ERR_ARG;
    if (*pos >= length || length - *pos <= sizeof(p)) {
        *pos = length;
        return 0;
    }
    IpParse((u8 *)&address, ip);
    p = *(CommMessage *)(data + *pos);
    *pos += sizeof(p);
    if (*pos >= length || length - *pos < p.size || g_room < p.size || p.size > MAX_DATA) {
        *pos = length;
        return 0;
    }
    if (p.flags & FLAG_RELIABLE) {
        rc = ReadReliable(data, pos, length, h, address, port, peer, &p, inOrder);
        if (rc) return rc;
    } else {
        rc = ReadSequenced(data, pos, length, h, address, port, &p);
        if (rc) return rc;
    }
    *pos += p.size;
    return 0;
}

/* 0x00390c48 (648 B) */
int ReadReliable(u8 *data, u32 *pos, u16 length, int h, u32 ip, u16 port, CommWindow **peer, CommMessage *p, u8 *inOrder)
{
    int index;
    int known = 0;
    int isNext = 0;
    int slot;
    u32 i;
    int rc;

    if (!p) return COMM_ERR_ARG;
    *peer = WindowGet(h, IN, &ip, port);
    if (!*peer) return COMM_ERR_MEMORY;
    slot = p->sequence;
    for (i = 0; i < WINDOW; i++) {
        if ((*peer)->seqs[i] == slot) {
            known = 1;
            break;
        }
    }
    if ((u16)slot == SeqNext((*peer)->sequence)) {
        isNext = 1;
        (*peer)->sequence = slot;
        *inOrder = 1;
    }
    if (known) return 0;
    slot = (*peer)->next;
    (*peer)->next = slot + 1;
    if ((*peer)->data[slot]) {
        WindowLowest(&index, *peer);
        while (index != slot && index != -1) {
            WindowFreeReceived(*peer, index);
            WindowLowest(&index, *peer);
        }
        (*peer)->sequence = (*peer)->seqs[slot];
        WindowFreeReceived(*peer, slot);
    }
    if ((*peer)->next >= WINDOW) (*peer)->next = 0;
    (*peer)->seqs[slot] = p->sequence;
    if ((u32)(*peer)->count < WINDOW) (*peer)->count++;
    timeGetMs(&(*peer)->times[slot]);
    if ((p->flags & FLAG_SEQUENCED) && !isNext) {
        rc = KeepEarly(data, pos, length, slot, h, *peer, p);
        if (rc) return rc;
    } else {
        memcpy(g_out, data + *pos, p->size);
        g_out += p->size;
        g_room -= p->size;
    }
    return 0;
}

/* 0x00390ed0 (280 B) */
int KeepEarly(u8 *data, u32 *pos, u16 length, int slot, int h, CommWindow *peer, CommMessage *p)
{
    int index;
    u8 *kept;

    for (;;) {
        if (g_receiveUsed + p->size > 0x4000) {
            WindowLowest(&index, peer);
            if (index != -1) {
                peer->sequence = peer->seqs[index];
                WindowFreeReceived(peer, index);
                continue;
            }
        }
        break;
    }
    kept = ReceiveStoreAdd(h, data + *pos, p->size);
    if (!kept) return COMM_ERR_MEMORY;
    peer->data[slot] = kept;
    peer->sizes[slot] = p->size;
    return 0;
}

/* 0x00390fe8 (208 B) an older one than the last is lost */
int ReadSequenced(u8 *data, u32 *pos, u16 length, int h, u32 ip, u16 port, CommMessage *p)
{
    CommSequence *channel;

    if (!p) return COMM_ERR_ARG;
    channel = SequenceGet(h, IN, &ip, port);
    if (!channel) return COMM_ERR_MEMORY;
    if (SeqIsAfter(p->sequence, channel->sequence)) {
        memcpy(g_out, data + *pos, p->size);
        g_out += p->size;
        g_room -= p->size;
        channel->sequence = p->sequence;
    }
    return 0;
}

/* 0x003910b8 (424 B) what the other side has received */
int ReadReceived(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port)
{
    CommList list;
    u32 address;
    CommWindow *peer;
    int i;
    u32 j;

    if (!data) return COMM_ERR_ARG;
    if (!pos) return COMM_ERR_ARG;
    if (!length) return COMM_ERR_ARG;
    if (!ip) return COMM_ERR_ARG;
    if (!port) return COMM_ERR_ARG;
    if (*pos >= length) {
        *pos = length;
        return 0;
    }
    if (length - *pos <= sizeof(list)) {
        *pos = length;
        return 0;
    }
    IpParse((u8 *)&address, ip);
    list = *(CommList *)(data + *pos);
    *pos += sizeof(list);
    if (*pos >= length) {
        *pos = length;
        return 0;
    }
    if (length - *pos < list.count * 2) {
        *pos = length;
        return 0;
    }
    memcpy(g_ackList, data + *pos, list.count * 2);
    *pos += list.count * 2;
    peer = WindowFind(h, OUT, &address, port);
    if (peer) {
        timeGetMs(&peer->time);
        for (i = 0; i < list.count; i++) {
            for (j = 0; j < peer->count; j++) {
                if (peer->seqs[j] == g_ackList[i]) {
                    WindowRemove(peer, j);
                    break;
                }
            }
        }
    }
    return 0;
}

/* 0x00391260 (784 B) what the other side keeps: tell which of them came, ask for the others */
int ReadHeld(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port)
{
    CommList list;
    CommList known;
    CommRequest request;
    u32 address;
    CommWindow *peer;
    int n;
    int i;
    u32 j;
    int found;

    if (!data) return COMM_ERR_ARG;
    if (!pos) return COMM_ERR_ARG;
    if (!length) return COMM_ERR_ARG;
    if (!ip) return COMM_ERR_ARG;
    if (!port) return COMM_ERR_ARG;
    if (*pos >= length) {
        *pos = length;
        return 0;
    }
    if (length - *pos <= sizeof(list)) {
        *pos = length;
        return 0;
    }
    IpParse((u8 *)&address, ip);
    list = *(CommList *)(data + *pos);
    *pos += sizeof(list);
    if (*pos >= length) {
        *pos = length;
        return 0;
    }
    if (length - *pos < list.count * 2) {
        *pos = length;
        return 0;
    }
    peer = WindowGet(h, IN, &address, port);
    if (peer) {
        n = 0;
        memcpy(g_heldList, data + *pos, list.count * 2);
        *pos += list.count * 2;
        known.kind = 3;
        for (i = 0; i < list.count; i++) {
            for (j = 0; j < peer->count; j++) {
                if (peer->seqs[j] == g_heldList[i]) {
                    g_knownList[n] = g_heldList[i];
                    n++;
                    break;
                }
            }
        }
        if (n) {
            known.count = n;
            for (i = 0; i < n; i++) {
            }
            if (n * 2 + sizeof(known) > MAX_PACKET) return COMM_ERR_TOO_LONG;
            PacketAdd(&known, sizeof(known));
            PacketAdd(g_knownList, n * 2);
            PacketSend(h, ip, port, 0);
        }
        for (i = 0; i < list.count; i++) {
            found = 0;
            for (j = 0; j < peer->count; j++) {
                if (peer->seqs[j] == g_heldList[i]) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                request.kind = 4;
                request.sequence = g_heldList[i];
                PacketAdd(&request, sizeof(request));
                PacketSend(h, ip, port, 0);
            }
        }
    }
    return 0;
}

/* 0x00391570 (456 B) the other side asks for a message again */
int ReadRequest(u8 *data, u32 *pos, u16 length, int h, char *ip, u16 port)
{
    CommRequest request;
    CommMessage p;
    u32 address;
    CommWindow *peer;
    u32 i;
    u8 *kept;

    if (!data) return COMM_ERR_ARG;
    if (!pos) return COMM_ERR_ARG;
    if (!length) return COMM_ERR_ARG;
    if (!ip) return COMM_ERR_ARG;
    if (!port) return COMM_ERR_ARG;
    if (*pos >= length) {
        *pos = length;
        return 0;
    }
    if (length - *pos < sizeof(request)) {
        *pos = length;
        return 0;
    }
    IpParse((u8 *)&address, ip);
    request = *(CommRequest *)(data + *pos);
    *pos += sizeof(request);
    if (*pos > length) {
        *pos = length;
        return 0;
    }
    peer = WindowFind(h, OUT, &address, port);
    if (peer) {
        for (i = 0; i < peer->count; i++) {
            if (peer->seqs[i] == request.sequence) {
                kept = peer->data[i];
                p.kind = 1;
                p.flags = peer->flags[i];
                p.sequence = request.sequence;
                p.size = peer->sizes[i];
                if (p.size == 0 || p.size > MAX_PACKET) break;
                if (p.size >= MAX_DATA) {
                    *pos = length;
                    break;
                }
                PacketAdd(&p, sizeof(p));
                PacketAdd(kept, peer->sizes[i]);
                PacketSend(h, ip, port, 0);
                break;
            }
        }
    }
    return 0;
}

/* 0x00391738 (704 B) the next messages of one sender */
int CommReceive(int h, char *ip, u32 *from, void *buffer, u16 size, u16 *received)
{
    u16 port;
    u32 pos = 0;
    u16 length = 0;
    u8 inOrder = 0;
    CommWindow *peer = 0;
    int rc;

    if (!ip) return COMM_ERR_ARG;
    if (!from) return COMM_ERR_ARG;
    if (!buffer) return COMM_ERR_ARG;
    if (!size) return COMM_ERR_ARG;
    if (!received) return COMM_ERR_ARG;
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    g_out = buffer;
    g_room = size;
    *received = 0;
    *from = g_commPort;
    if (PeersDeliver(h, ip, (u32 *)&from)) {                /* `from` was meant: the sender's port is lost */
        *received = size - g_room;
        return 0;
    }
    rc = CommRead(ip, &port, &length, g_datagram);
    if (rc) return rc;
    if (length == 0) return 0;
    if (length == 6 && port == g_probe.port && strcmp(ip, g_probe.ip) == 0) {
        ProbeAnswer(g_datagram, length);
        return 0;
    }
    while (pos < length) {
        switch (g_datagram[pos]) {
        case 0:
            rc = ReadPlain(g_datagram, &pos, length);
            if (rc) return rc;
            break;
        case 1:
            PeerAdd(h, ip, port);
            rc = ReadNumbered(g_datagram, &pos, length, h, ip, port, &peer, &inOrder);
            if (rc) return rc;
            break;
        case 2:
            rc = ReadHeld(g_datagram, &pos, length, h, ip, port);
            if (rc) return rc;
            break;
        case 3:
            rc = ReadReceived(g_datagram, &pos, length, h, ip, port);
            if (rc) return rc;
            break;
        case 4:
            rc = ReadRequest(g_datagram, &pos, length, h, ip, port);
            if (rc) return rc;
            break;
        default:
            pos = length;
            break;
        }
    }
    if (inOrder && peer) PeerDeliver(peer);
    *received = size - g_room;
    *from = port;
    return 0;
}

/* 0x003919f8 (240 B) ask a server which address it sees for us */
int CommLookup(int h, char *ip, int port, CommLookupCallback callback)
{
    char packet[4];
    u16 sent;

    if (!ip) return COMM_ERR_ARG;
    if (port <= 0) return COMM_ERR_ARG;
    if (!callback) return COMM_ERR_ARG;
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    ProbeInit();
    strcpy(g_probe.ip, ip);
    g_probe.port = port;
    g_probe.state = -1;
    g_probe.done = callback;
    packet[2] = 0xe4;
    if (netSendTo(g_commSocket, g_probe.ip, g_probe.port, packet, sizeof(packet), &sent)) return COMM_ERR_SEND;
    if (sent != sizeof(packet)) return COMM_ERR_SEND;
    timeNow(&g_probe.timer);
    g_probe.tries++;
    return 0;
}

/* 0x00391ae8 (104 B) the answer of CommLookup, 1 when there is none yet */
int CommLookupResult(char *ip, u32 *port)
{
    if (!ip || !port) return COMM_ERR_ARG;
    if (g_probe.state == 0) {
        strcpy(ip, g_probe.result);
        *port = g_probe.resultPort;
        return 0;
    }
    return 1;
}

/* 0x00391b50 (40 B) */
int CommLookupStop(int h)
{
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    g_probe.known = 0;
    return 0;
}

/* 0x00391b78 (312 B) */
int CommStats(u32 kind, NetStats *out)
{
    int rc;

    if (!out) return COMM_ERR_ARG;
    if (kind >= 6) return COMM_ERR_ARG;
    rc = StatsUpdate();
    if (rc) return rc;
    *out = g_stats[kind];
    return 0;
}

/* 0x00391cb0 (160 B) */
int StatsReset(void)
{
    NetTime now;
    u32 i;

    if (timeStart(&now)) return COMM_ERR_TIMER;
    for (i = 0; i < 6; i++) {
        g_stats[i].sends.count = 0;
        g_stats[i].sentBytes.count = 0;
        g_stats[i].receives.count = 0;
        g_stats[i].receivedBytes.count = 0;
        g_stats[i].start = now;
        g_stats[i].sends.rate = 0;
        g_stats[i].sends.peak = 0;
        g_stats[i].sentBytes.rate = 0;
        g_stats[i].sentBytes.peak = 0;
        g_stats[i].receives.rate = 0;
        g_stats[i].receives.peak = 0;
        g_stats[i].receivedBytes.rate = 0;
        g_stats[i].receivedBytes.peak = 0;
    }
    g_statsTime = now;
    return 0;
}

/* 0x00391d50 (208 B) one packet, by its kind */
int StatsAdd(int flags, u32 sent, u32 received)
{
    int kind;
    int rc;

    if (flags & FLAG_RELIABLE) kind = (flags & FLAG_SEQUENCED) ? 5 : 4;
    else kind = (flags & FLAG_SEQUENCED) ? 2 : 1;
    if (sent) {
        g_stats[kind].sends.count++;
        g_stats[kind].sentBytes.count += sent;
    }
    if (received) {
        g_stats[kind].receives.count++;
        g_stats[kind].receivedBytes.count += received;
    }
    rc = StatsUpdate();
    if (rc) return rc;
    return 0;
}

/* 0x00391e20 (272 B) means and peaks, once a second */
int StatsUpdate(void)
{
    NetTime now;
    u32 elapsed;
    u32 i;
    int rc;

    if (timeElapsedMs(&g_stats[0].start, &elapsed)) return COMM_ERR_TIMER;
    if (elapsed > 1000) {
        if (timeStart(&now)) return COMM_ERR_TIMER;
        for (i = 0; i < 6; i++) {
            rc = MeterUpdate(&g_stats[i].sends, elapsed);
            if (rc) return rc;
            rc = MeterUpdate(&g_stats[i].sentBytes, elapsed);
            if (rc) return rc;
            rc = MeterUpdate(&g_stats[i].receives, elapsed);
            if (rc) return rc;
            rc = MeterUpdate(&g_stats[i].receivedBytes, elapsed);
            if (rc) return rc;
            g_stats[i].start = now;
        }
    }
    return 0;
}

/* 0x00391f30 (176 B) */
int MeterUpdate(NetRate *m, u32 ms)
{
    if (!m) return COMM_ERR_ARG;
    if (ms) m->rate = m->count / (ms / 1000.0f);
    else m->rate = 0;
    if (m->rate > m->peak) m->peak = m->rate;
    m->count = 0;
    return 0;
}

/* 0x00391fe0 (128 B) */
int CommSendUsage(int h, u32 *used, u32 *percent)
{
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    *used = g_txEnd - g_txBuffer;
    *percent = *used * 100 / g_txSize;
    if (*percent > 100) *percent = 100;
    return 0;
}

/* 0x00392060 (128 B) */
int CommReceiveUsage(int h, u32 *used, u32 *percent)
{
    if (!g_commOpen) return COMM_ERR_NOT_INIT;
    *used = g_rxEnd - g_rxBuffer;
    *percent = *used * 100 / g_rxSize;
    if (*percent > 100) *percent = 100;
    return 0;
}

/* 0x003920e0 (48 B) */
int CommAddress(void *out)
{
    return netGetDevice(g_commSocket, out) != 0;
}
