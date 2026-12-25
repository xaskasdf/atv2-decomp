// cc: 2.96 -O2 -G0
/* "dme" library: what is done with each message that arrives from the other clients. A handler gets the connection, the sender and
   the message, and returns how many bytes the message took (-1: bad). Names are ours, from what the code does. */
#include "../inc/dme.h"
#include "../inc/crypt.h"






























extern int timeGetMs(u32 *ms); /* 0x0037ef78 */
extern int timeNow(NetTime *t); /* 0x0037f038 */
extern int ringInit(Ring *r, u32 size, void *scratch); /* 0x00383ad0 */
extern int ringFree(Ring *r); /* 0x00383b70 */
extern int ringSkip(Ring *r, u32 n); /* 0x00383be0 */
extern int ringPut(Ring *r, const u8 *src, u32 n); /* 0x00383d30 */
extern int ringAlign(Ring *r, u8 move); /* 0x00383f20 */
extern int ringGetFree(Ring *r, u32 *n); /* 0x003840c0 */
extern int cryptSetPeerKey(int id, u32 peer, const u8 *key); /* 0x003848a4 */
extern int FindRange(ObjectRange **out, u32 conn, u32 index); /* 0x00395060 */
extern ObjectRange *CreateRange(u32 conn, u32 index); /* 0x003951a8 */
extern int SendRange(u32 conn, int target); /* 0x00395488 */
extern void StartRange(u32 conn, u32 index); /* 0x003955c0 */
extern void ReceiveRange(u32 conn, u32 index); /* 0x00395658 */
extern void FreeRange(u32 conn, u32 index); /* 0x00395810 */
extern void SendState(u32 conn, int target); /* 0x00395c40 */
extern u16 GetConnectionHandle(int conn); /* 0x00396028 */
extern void SetTime(int value); /* 0x00396b08 */
extern void *RtMalloc(u32 size); /* 0x00396b18 */
extern void RtFree(void *pointer); /* 0x00396b58 */
extern int StringToIp(u8 *out, char *text); /* 0x00396bc8 */
extern int IpToString(char *out, u8 *ip); /* 0x00396c88 */
extern void ClientJoined(u32 conn, u32 index, char *ip); /* 0x00396e58 */
extern int GetSenderIp(void *out); /* 0x00397208 */
extern MsgInfo *GetMsgInfo(u32 msgClass, u32 msgType); /* 0x00397238 */
extern int GetObject(Object **out, u32 index); /* 0x00397270 */
extern int FindPoolItem(PoolItem **out, u32 index); /* 0x003972b8 */
extern int GetPoolItem(u32 index, PoolItem **out); /* 0x00397300 */
extern int GetRtTime(int *out); /* 0x003973d0 */
extern int GetTime(int *out); /* 0x00397410 */
extern int GetMaster(int *out, u32 conn); /* 0x00397438 */
extern int SendToAddress(int flags, char *ip, u16 port, u32 msgClass, u32 msgType, u32 len, void *data); /* 0x003979c8 */
extern int SendToIp(char flags, void *ip, u32 msgClass, u32 msgType, int len, void *data); /* 0x00397b10 */
extern int SendMessage(char flags, u32 conn, int target, u32 msgClass, u32 msgType, int len, void *data); /* 0x00398010 */
extern int SendDmeMessage(char flags, u32 conn, int target, u32 msgType, int len, void *data); /* 0x003984c8 */
extern void CallCreate(u32 client, u32 object); /* 0x00398520 */
extern void CallUpdate(u32 client, u32 object, u32 field); /* 0x00398598 */
extern int RemoveObject(u32 index); /* 0x003986b0 */
extern int FindObjectByName(char *name, u32 conn, u32 client); /* 0x00398938 */
extern int FindFreeObject(void); /* 0x00398a48 */
extern int ClientLeft(int conn, int index, char *ip, u8 tellOthers); /* 0x00398e20 */
extern void ConnectDone(u32 conn, int index, u8 ok, ConnectEvent event); /* 0x00399bd8 */
extern int SetReady(u32 conn, int ready); /* 0x0039b2e8 */
extern int LeaveObjects(u32 conn); /* 0x0039b840 */
extern int Disconnect(u32 conn); /* 0x0039ea30 */
extern u8 GetClientPath(u32 conn, u32 index); /* 0x0039ee90 */
extern char *GetClientIp(u32 conn, u32 index, u8 path); /* 0x0039ef98 */
extern u8 GetClientAddressKind(u32 conn, u32 index, u8 path); /* 0x0039f0f8 */
extern u16 GetClientPort(u32 conn, u32 index, u8 path); /* 0x0039f2e8 */
extern int GetConnection(u32 conn, Connection **out); /* 0x0039f480 */
extern int GetClient(u32 conn, u32 index, Client **out); /* 0x0039f5a0 */
extern int CreateClient(u32 conn, u32 index, Client **out); /* 0x0039f628 */
extern int SetClientStatus(u32 conn, u32 index, char status); /* 0x0039f8b8 */
extern int SetMaster(u32 conn, int value); /* 0x0039f950 */
extern int IsMaster(u8 *out); /* 0x0039ff78 */
extern int ForgetClient(u32 conn, u32 index); /* 0x003a0ae0 */
extern u8 ClientIndexByte(int index); /* 0x003a0f38 */
extern void ClientWelcome(u32 conn, int client, int numObjects, int numStreams); /* 0x003a49d8 */
extern void SetPathOfSender(u32 conn, int client); /* 0x003a4c90 */
extern void ConnectBack(int local, int outside, u16 localPort, u16 outsidePort); /* 0x003a4dd8 */
extern int ClientGetFullAddress(ClientMessage *out, u32 conn, int client); /* 0x003a4f00 */
extern int ReassemblyFind(int conn, int client, FragmentHeader *header, Reassembly **out); /* 0x003a5028 */
extern int MsgTypeBegin(void); /* 0x003a5440 */
extern int MsgTypeAddField(void *base, void *field, int size, int count); /* 0x003a5468 */
extern int MsgTypeEnd(int *type, int msgClass, void *handler); /* 0x003a5998 */

extern u32 g_objectConnection; /* 0x0041d2e8 */
extern u8 g_objectsJoined; /* 0x0041d2ec */
extern int g_numObjects; /* 0x0041d2f8 */
extern AddressPair g_localAddress; /* 0x00511a08 */
extern int g_master; /* 0x00511a38 */
extern u32 g_time; /* 0x00511a3c */
extern u16 g_dmePort; /* 0x00511a40 */
extern char g_senderIp[16]; /* 0x00511a48 */
extern Object *g_objects[MAX_OBJECTS]; /* 0x00513258 */
extern char g_objectState[MAX_OBJECTS]; /* 0x00517318 */
extern u16 g_senderPort; /* 0x0051831e */
extern int g_serverPort; /* 0x00518320 */
extern int g_appId; /* 0x00518324 */
extern PingEntry g_pings[127]; /* 0x00518328 */
extern u8 g_serverIp[4]; /* 0x00519120 */
extern GatewayCallback g_gatewayCallback; /* 0x00519124 */
extern int g_joinState; /* 0x00519130 */
extern ReadyCallback g_onObjectsReady; /* 0x00519134 */
extern ObjectType g_objectTypes[16]; /* 0x00519138 */
extern void *g_streamKinds[16]; /* 0x0051b4b8 */
StreamCallback g_onStreamData[16]; /* 0x005254f8 */
StreamClosedCallback g_onStreamClosed[16]; /* 0x00525538 */
int g_msgGatewayAnswer; /* 0x00525578 */
int g_msgPing; /* 0x0052557c */
int g_msgObjectOwner; /* 0x00525580 */
int g_msgRefused; /* 0x00525584 */
int g_msgClientAddress; /* 0x00525588 */
int g_msgName; /* 0x0052558c */
int g_msgFragment; /* 0x00525590 */
int g_msgUpdateObject; /* 0x00525594 */
int g_msgCreateObject; /* 0x00525598 */
int g_msgCloseStream; /* 0x0052559c */
int g_msgTime; /* 0x005255a0 */
int g_msgAskJoin; /* 0x005255a4 */
int g_msgServerKey; /* 0x005255a8 */
int g_msgWelcome; /* 0x005255ac */
int g_msgDeleteObject; /* 0x005255b0 */
int g_msgAskOwner; /* 0x005255b4 */
int g_msgFreeOwner; /* 0x005255b8 */
int g_msgStream; /* 0x005255bc */
int g_msgRange; /* 0x005255c0 */
int g_msgKey; /* 0x005255c4 */
int g_msgDisconnect; /* 0x005255c8 */
int g_msgLeave; /* 0x005255cc */
int g_msgGateway; /* 0x005255d0 */
int g_msgStatus; /* 0x005255d4 */
int g_msgAddress; /* 0x005255d8 */
int g_msgClientLeft; /* 0x005255dc */
int g_msgJoin; /* 0x005255e0 */
int g_msgState; /* 0x005255e4 */
int g_msgJoinOrder; /* 0x005255e8 */

/* 0x003a1060 (236 B) first of a run of free streams, or -1 */
int FindFreePoolItems(int count)
{
    int i, j, isFree;
    PoolItem *p;

    if (count < 0 || count >= 2048) return -1;
    for (i = 0; i < 2048 - count; i++) {
        FindPoolItem(&p, i);
        if (p->used == 0) {
            isFree = 1;
            for (j = i + 1; j < i + count; j++) {
                FindPoolItem(&p, j);
                if (p->used != 0) {
                    isFree = 0;
                    break;
                }
            }
            if (isFree) return i;
        }
    }
    return -1;
}

/* 0x003a1150 (188 B) */
int OnStatus(int conn, int context, int from, StatusMessage *m)
{
    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return sizeof(StatusMessage);
    if (from < 0 || from >= MAX_CLIENTS) return sizeof(StatusMessage);
    if (conn < MAX_CONNECTIONS && from < MAX_CLIENTS) {
        if (SetClientStatus(conn, from, m->status)) return sizeof(StatusMessage);
        if (conn == 0 && (m->status & 1) && g_objectsJoined == 1) SendRange(0, from);
    }
    return sizeof(StatusMessage);
}

/* 0x003a1210 (320 B) the key with which a client encrypts */
int OnKey(int conn, int context, int from, KeyMessage *m)
{
    char ip[16];
    Connection *c = 0;
    int joined = conn;

    if (!m) return -1;
    if (GetConnection(conn, &c) || !c) return -1;
    IpToString(ip, m->ip);
    if (m->conn == 0) joined = 0;
    if (strcmp(ip, g_localAddress.a[0].ip) != 0 || m->index != c->myIndex) {
        if (conn == 0xffff) cryptSetPeerKey(-1, m->index, (u8 *)m->key);
        else if (conn == 0) cryptSetPeerKey(0, m->index, (u8 *)m->key);
        else cryptSetPeerKey(GetConnectionHandle(conn), m->index, (u8 *)m->key);
    }
    if (GetClientPath(m->conn, m->index) == PATH_NONE && m->conn == 0) {
        SetPathOfSender(0, m->index);
        if (GetClientPath(m->conn, m->index) >= PATH_NONE) return sizeof(KeyMessage);
    }
    ClientJoined(joined, m->index, ip);
    return sizeof(KeyMessage);
}

/* 0x003a1350 (280 B) */
int OnDisconnect(int conn, int context, int from, LeaveMessage *m)
{
    u8 path;
    Connection *c = 0;
    Client *cl = 0;

    if (!m) return -1;
    if (m->conn < 0 || m->conn >= MAX_CONNECTIONS) return sizeof(LeaveMessage);
    path = GetClientPath(m->conn, m->index);
    if (GetClient(m->conn, m->index, &cl) == 0 && cl && GetConnection(m->conn, &c) == 0 && c && (path < PATH_NONE || cl->active == 1) &&
        conn == 0 && c->myIndex != m->index) {
        if (from != m->index) return sizeof(LeaveMessage);
        ClientLeft(m->conn, m->index, GetClientIp(m->conn, from, path), 1);
    }
    return sizeof(LeaveMessage);
}

/* 0x003a1468 (112 B) */
int OnName(int conn, int context, int from, char *name)
{
    Connection *c = 0;

    if (!name) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return 16;
    if (GetConnection(conn, &c) || !c) return -1;
    strncpy(c->name, name, 16);
    return 16;
}

/* 0x003a14d8 (72 B) a client no longer shares objects */
int OnLeave(int conn, int context, int from, LeaveObjectsMessage *m)
{
    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return sizeof(LeaveObjectsMessage);
    if (from < 0 || from >= MAX_CLIENTS) return sizeof(LeaveObjectsMessage);
    FreeRange(conn, from);
    return sizeof(LeaveObjectsMessage);
}

/* 0x003a1520 (336 B) */
int OnRange(int conn, int context, int from, RangeMessage *m)
{
    int index;
    ObjectRange *range = 0;
    Connection *c = 0;
    Client *cl = 0;

    if (!m) return -1;
    if (GetConnection(conn, &c) || !c) return sizeof(RangeMessage);
    if (GetClient(conn, c->myIndex, &cl) || !cl || (cl->state != 3 && cl->state != 4)) return sizeof(RangeMessage);
    index = m->index;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return sizeof(RangeMessage);
    if (index < 0 || index >= MAX_CLIENTS) return sizeof(RangeMessage);
    FindRange(&range, conn, index);
    if (!range) {
        range = CreateRange(conn, index);
        if (!range) return sizeof(RangeMessage);
    }
    range->next = m->next;
    range->first = m->first;
    range->count = m->count;
    range->firstStream = m->firstStream;
    range->numStreams = m->numStreams;
    strcpy(range->name, m->name);
    if (range->time == 0) ReceiveRange(conn, index);
    return sizeof(RangeMessage);
}

/* 0x003a1670 (104 B) the sender leads the shared objects: takes its time */
int OnTime(int conn, int context, int from, TimeMessage *m)
{
    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return sizeof(TimeMessage);
    if (from < 0 || from >= MAX_CLIENTS) return sizeof(TimeMessage);
    if (SetMaster(conn, from)) return sizeof(TimeMessage);
    SetTime(m->time);
    return sizeof(TimeMessage);
}

/* 0x003a16d8 (408 B) someone looks for the server of the game */
int OnGateway(int conn, int context, int from, GatewayMessage *m)
{
    char ip[16];
    char sender[16];
    Client *cl = 0;
    u8 isMaster = 0;

    if (!m) return -1;
    if (IsMaster(&isMaster)) return sizeof(GatewayMessage);
    GetSenderIp(sender);
    IpToString(ip, sender);
    if (g_serverPort != 0 || isMaster) {
        GatewayAnswer answer;

        if (m->appId != g_appId) return sizeof(GatewayMessage);
        if (from != NO_CLIENT) {
            if (GetClient(conn, from, &cl) == 0 && cl) {
                if (GetClientPath(conn, from) < PATH_NONE || cl->active == 1) ClientLeft(conn, from, ip, 1);
            }
        }
        if (g_serverPort) memcpy(answer.ip, g_serverIp, 4);
        else StringToIp(answer.ip, g_localAddress.a[1].ip);
        if (isMaster == 1) answer.port = g_dmePort;
        else answer.port = g_serverPort;
        SendToIp(0, sender, 0, g_msgGatewayAnswer, sizeof(answer), &answer);
    }
    return sizeof(GatewayMessage);
}

/* 0x003a1870 (100 B) */
int OnGatewayAnswer(int conn, int context, int from, GatewayAnswer *m)
{
    char ip[16];

    if (!m) return -1;
    if (g_gatewayCallback) {
        IpToString(ip, m->ip);
        g_gatewayCallback(ip, m->port);
    }
    return sizeof(GatewayAnswer);
}

/* 0x003a18d8 (8 B) */
int OnServerKey(int conn, int context, int from, ServerKeyMessage *m)
{
    return sizeof(ServerKeyMessage);
}

/* 0x003a18e0 (52 B) */
int OnAskJoin(int conn, int context, int from, AskJoinMessage *m)
{
    if (!m) return -1;
    ClientWelcome(conn, m->index, m->numObjects, m->numStreams);
    return sizeof(AskJoinMessage);
}

/* 0x003a1918 (436 B) we may share objects: our range */
int OnWelcome(int conn, int context, int from, WelcomeMessage *m)
{
    int me;
    ObjectRange *range = 0;
    Connection *c = 0;
    Client *cl = 0;

    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return -1;
    if (from < 0 || from >= MAX_CLIENTS) return -1;
    if (g_objectsJoined == 1) return sizeof(WelcomeMessage);
    if (GetConnection(conn, &c)) return -1;
    if (!c) return -1;
    me = c->myIndex;
    if (me < 0 || me >= MAX_CLIENTS) return -1;
    FindRange(&range, conn, me);
    if (!range) return -1;
    if (g_joinState == 1) {
        LeaveObjects(conn);
        if (g_onObjectsReady) g_onObjectsReady(7);
        return sizeof(WelcomeMessage);
    }
    if (GetClient(conn, me, &cl) || !cl) return -1;
    cl->state = 4;
    SendState(conn, -1);
    SetMaster(conn, from);
    g_objectsJoined = 1;
    SetTime(m->time);
    range->time = g_time;
    range->first = m->first;
    range->firstStream = m->firstStream;
    SendRange(conn, -1);
    StartRange(conn, me);
    SetReady(conn, 1);
    return sizeof(WelcomeMessage);
}

/* 0x003a1ad0 (532 B) a ping, or the answer to one of ours */
int OnPing(int conn, int context, int from, PingMessage *m)
{
    PingMessage answer;
    char ip[16];
    Client *cl;
    int now, elapsed;
    void (*callback)();

    if (!m) return -1;
    if (m->request) {
        if (conn >= 0 && conn < MAX_CONNECTIONS && from != NO_CLIENT) {
            cl = 0;
            if (GetClient(conn, from, &cl) || !cl) return -1;
            if (cl->active == 1) {
                GetTime(&answer.time);
                answer.slot = m->slot;
                answer.request = 0;
                SendMessage(128, conn, from, 0, g_msgPing, sizeof(answer), &answer);
            }
        }
    } else {
        GetRtTime(&now);
        callback = g_pings[m->slot].callback;
        if (callback) {
            GetRtTime(&now);
            elapsed = now - g_pings[m->slot].time;
            IpToString(ip, g_pings[m->slot].ip);
            IpToString(g_senderIp, g_pings[m->slot].ip);
            g_senderPort = g_pings[m->slot].port;
            if (g_pings[m->slot].kind == 1) callback(0, ip, elapsed, m->time, g_pings[m->slot].conn, g_pings[m->slot].index);
            else callback(0, ip, elapsed);
            g_pings[m->slot].callback = 0;
        }
    }
    return sizeof(PingMessage);
}

/* 0x003a1ce8 (400 B) a piece of a long message; handles the message once all are here */
int OnFragment(int conn, int context, int from, FragmentHeader *m)
{
    u32 i;
    int complete = 1;
    Reassembly *e = 0;

    if (!m) return -1;
    if (ReassemblyFind(conn, from, m, &e)) return m->size + sizeof(FragmentHeader);
    if (e) {
        memcpy(e->data + m->offset, m + 1, m->size);
        e->received += m->size;
        timeGetMs(&e->time);
        e->map[m->index] = 1;
        for (i = 0; i < e->count; i++) {
            if (e->map[i] == 0) {
                complete = 0;
                break;
            }
        }
        if (complete) {
            GetMsgInfo(m->msgClass, m->msgType)->handler(conn, context, from, e->data);
            if (e->data) {
                RtFree(&e->data);
                e->data = 0;
            }
            if (e->map) {
                RtFree(&e->map);
                e->map = 0;
            }
            e->state = 0;
        }
    }
    return m->size + sizeof(FragmentHeader);
}

/* 0x003a1e78 (40 B) */
int OnDeleteObject(int conn, int context, int from, ObjectMessage *m)
{
    if (!m) return -1;
    RemoveObject(m->index);
    return sizeof(ObjectMessage);
}

/* 0x003a1ea0 (288 B) a client wants to change an object of ours */
int OnAskOwner(int conn, int context, int from, ObjectMessage *m)
{
    OwnerMessage answer;
    int index;
    Connection *c = 0;
    Object *o = 0;

    if (!m) return -1;
    if (g_objectConnection >= MAX_CONNECTIONS) return -1;
    index = m->index;
    if (index < 0 || index >= MAX_OBJECTS) return -1;
    GetObject(&o, index);
    if (!o) return -1;
    if (GetConnection(g_objectConnection, &c) || !c) return -1;
    if (o->owner == c->myIndex && o->holder == -1) {
        o->holder = from;
        CallUpdate(o->holder, index, -2);
        answer.client = ClientIndexByte(from);
        answer.index = index;
        SendDmeMessage(64, conn, -1, g_msgObjectOwner, sizeof(answer), &answer);
    }
    return sizeof(ObjectMessage);
}

/* 0x003a1fc0 (100 B) */
int OnObjectOwner(int conn, int context, int from, OwnerMessage *m)
{
    Object *o;
    int client;

    if (!m) return -1;
    client = m->client;
    GetObject(&o, m->index);
    if (o) {
        o->holder = client;
        CallUpdate(o->holder, m->index, -2);
    }
    return sizeof(OwnerMessage);
}

/* 0x003a2028 (96 B) */
int OnFreeOwner(int conn, int context, int from, ObjectMessage *m)
{
    Object *o;

    if (!m) return -1;
    GetObject(&o, m->index);
    if (!o) return sizeof(ObjectMessage);
    o->holder = -1;
    CallUpdate(o->holder, m->index, -2);
    return sizeof(ObjectMessage);
}

/* 0x003a2088 (1060 B) a whole object: makes it if we do not have it */
int OnCreateObject(int conn, int context, int from, CreateMessage *m)
{
    int i, j, index, size, found, length, numObjects;
    char state;
    char *data;
    ObjectType *t;
    Field *f;
    Object *o = 0;
    Connection *c = 0;
    int isNew = 0;

    if (!m) return -1;
    if (g_objectConnection >= MAX_CONNECTIONS) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return -1;
    if (from < 0 || from >= MAX_CLIENTS) return -1;
    if (GetConnection(g_objectConnection, &c) || !c) return -1;
    index = m->index;
    t = &g_objectTypes[m->type];
    if (m->owner == c->myIndex && g_objectState[index] != 2) {
        o = 0;
        found = FindObjectByName(m->name, conn, m->owner);
        if (found < 0) {
            index = FindFreeObject();
            if (index >= 0) GetObject(&o, index);
        } else {
            size = sizeof(CreateMessage);
            for (i = 0; i < t->numFields; i++) {
                f = t->fields[i];
                size += f->size * f->count;
            }
            return size;
        }
    }
    if (g_objectState[index] != 2) {
        state = g_objectState[index];
        numObjects = g_numObjects;
        o = RtMalloc(sizeof(Object));
        if (!o) return sizeof(CreateMessage);
        g_objects[index] = o;
        g_objectState[index] = 2;
        if (g_numObjects < index + 1) g_numObjects = index + 1;
        o->owner = m->owner;
        o->expires = 0;
        o->interval = 0;
        o->sentTime = 0;
        o->data = RtMalloc(t->size);
        o->fields = RtMalloc(t->size);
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
            return sizeof(CreateMessage);
        }
        for (j = 0; j < c->maxClients; j++) o->times[j] = 0;
        isNew = 1;
    } else {
        GetObject(&o, index);
    }
    if (!o) return sizeof(CreateMessage);
    o->holder = m->holder;
    o->type = m->type;
    strcpy(o->name, m->name);
    o->filter = m->filter;
    o->flag2 = m->flag2;
    o->flag3 = m->flag3;
    size = sizeof(CreateMessage);
    data = (char *)m + size;
    for (i = 0; i < t->numFields; i++) {
        f = t->fields[i];
        length = f->size * f->count;
        if (o) memcpy((char *)o->data + t->offsets[i], data, length);
        o->fieldTimes[i] = g_time;
        data += length;
        size += length;
    }
    memcpy(o->fields, o->data, t->size);
    o->sentTime = g_time;
    if (isNew) CallCreate(o->owner, index);
    else CallUpdate(o->owner, index, -1);
    return size;
}

/* 0x003a24b0 (480 B) the changed fields of an object */
int OnUpdateObject(int conn, int context, int from, UpdateMessage *m)
{
    int err, field, size;
    u32 i = 0;
    u8 *data;
    char *value, *old;
    ObjectType *t;
    Field *f;
    Object *o = 0;

    if (!m) return -1;
    if (from < 0 || from >= MAX_CLIENTS) return -1;
    if (m->index >= MAX_OBJECTS) return -1;
    size = sizeof(UpdateMessage);
    data = (u8 *)(m + 1);
    if (g_objectState[m->index] != 2) return -1;
    err = GetObject(&o, m->index);
    if (!o || err) return -1;
    t = &g_objectTypes[o->type];
    if (!t) return -1;
    for (; i < m->count; i++) {
        field = *data++;
        if (field >= t->numFields) return -1;
        size++;
        f = t->fields[field];
        if (!f) return -1;
        value = (char *)o->data + t->offsets[field];
        old = (char *)o->fields + t->offsets[field];
        memcpy(value, data, f->size * f->count);
        memcpy(old, data, f->size * f->count);
        data += f->size * f->count;
        size += f->size * f->count;
        o->fieldTimes[field] = g_time;
        CallUpdate(o->holder, m->index, field);
    }
    return size;
}

/* 0x003a2690 (772 B) a packet of a stream */
int OnStream(int conn, int context, int from, StreamMessage *m)
{
    int i;
    char *data;
    PoolItem *p = 0;
    int master = NO_CLIENT;
    ObjectRange *range = 0;
    u32 space;

    if (!m) return -1;
    if (GetPoolItem(m->index, &p) || !p) return m->length + sizeof(StreamMessage);
    if (p->used != 2) {
        if (m->flag2) {
            p->data = RtMalloc(m->size);
            if (!p->data) {
                p->used = 0;
                return m->length + sizeof(StreamMessage);
            }
            if (ringInit(&p->buffer, m->size, p->data)) {
                RtFree(&p->data);
                p->data = 0;
                return m->length + sizeof(StreamMessage);
            }
            p->end = p->data + m->size;
            p->kind = m->kind;
            p->toAll = m->toAll;
            p->position = p->data;
            p->f1c = 0;
            p->filter = m->filter;
            p->flag2 = m->flag2;
            p->closing = 0;
            p->rate = 90000;
            p->sentTime = 0;
        }
        p->used = 2;
        GetMaster(&master, conn);
        if (from != master) {
            p->from = from;
        } else {
            for (i = 0; i < MAX_CLIENTS; i++) {
                if (FindRange(&range, conn, i) == 0 && range && m->index - range->firstStream < range->numStreams) {
                    p->from = i;
                    break;
                }
            }
        }
    }
    data = (char *)(m + 1);
    if (m->flag2) {
        space = 0;
        if (ringGetFree(&p->buffer, &space) == 0) {
            if (m->filter) {
                if (ringSkip(&p->buffer, m->length - space) == 0) {
                    ringPut(&p->buffer, data, m->length);
                    ringAlign(&p->buffer, 1);
                    memcpy(p->data, p->buffer.data, p->buffer.size);
                }
            } else if (space) {
                space = m->length < space ? m->length : space;
                ringPut(&p->buffer, data, space);
                memcpy(p->data, p->buffer.data, p->buffer.size);
            }
        }
    }
    if (g_onStreamData[m->kind]) g_onStreamData[m->kind](from, m->index, data, m->length);
    p->sentTime = g_time;
    return m->length + sizeof(StreamMessage);
}

/* 0x003a2998 (344 B) */
int OnCloseStream(int conn, int context, int from, CloseStreamMessage *m)
{
    int master = NO_CLIENT;
    PoolItem *p = 0;
    Connection *c = 0;

    if (!m) return -1;
    if (GetPoolItem(m->index, &p) == 0 && p && p->used == 2) {
        if (g_onStreamClosed[p->kind]) g_onStreamClosed[p->kind](from, m->index);
        if (GetConnection(g_objectConnection, &c) == 0 && c) {
            GetMaster(&master, conn);
            if (c->myIndex == master && p->toAll && g_streamKinds[p->kind]) {
                p->closing = 1;
            } else {
                p->used = 1;
                if (p->flag2) {
                    RtFree(&p->data);
                    ringFree(&p->buffer);
                    p->data = 0;
                    p->end = 0;
                }
            }
        }
    }
    return sizeof(CloseStreamMessage);
}

static inline void RestartTimer(Client *cl)
{
    cl->f4c = 0;
    timeNow(&cl->timer);
}

/* 0x003a2af0 (1512 B) the server of the group tells where a client is (or which client we are) */
int OnClientAddress(int conn, int context, int from, ClientMessage *m)
{
    AddressPair address;
    int err, path;
    Connection *c = 0;
    Client *cl = 0;
    Client *old;

    if (!m) return -1;
    if (conn != 0 || g_master != from) return sizeof(ClientMessage);
    if (GetClientPath(conn, from) != 1) SetPathOfSender(conn, from);
    if (CreateClient(m->conn, m->index, &cl) || !cl) return sizeof(ClientMessage);
    if (cl->active == 1 && g_master != m->index) {
        if (GetConnection(0, &c) || !c) return sizeof(ClientMessage);
        if (m->index != c->myIndex) {
            path = GetClientPath(m->conn, m->index);
            if (path == 0 || path == 1) ClientLeft(m->conn, m->index, GetClientIp(m->conn, m->index, path), 0);
        }
    }
    IpToString(address.a[1].ip, (u8 *)&m->local);
    address.a[1].port = m->localPort;
    address.a[1].kind = 2;
    IpToString(address.a[0].ip, (u8 *)&m->outside);
    address.a[0].port = m->outsidePort;
    address.a[0].kind = 1;
    if (GetConnection(m->conn, &c) || !c) return sizeof(ClientMessage);
    if (GetClient(m->conn, m->index, &cl) || !cl) return sizeof(ClientMessage);
    c->maxClients = m->maxClients;
    if (strncmp(g_localAddress.a[0].ip, address.a[0].ip, 16) == 0 && strncmp(g_localAddress.a[1].ip, address.a[1].ip, 16) == 0 &&
        g_localAddress.a[0].port == address.a[0].port && g_localAddress.a[1].port == address.a[1].port) {
        if (c->myIndex == NO_CLIENT) {
            cl->address = address;
            cl->path = 1;
            c->myIndex = m->index;
        } else {
            ConnectDone(0, 0, 0, 1);
            Disconnect(0);
        }
    } else if (g_master != m->master) {
        char *ip1, *ip0;
        u16 port1, port0;

        ip1 = GetClientIp(0, g_master, 1);
        ip0 = GetClientIp(0, g_master, 0);
        port1 = GetClientPort(0, g_master, 1);
        port0 = GetClientPort(0, g_master, 0);
        if (ip1 && ip0 &&
            ((strncmp(ip1, ip0, 16) == 0 && port1 == port0) ||
             (strncmp(ip1, address.a[1].ip, 16) == 0 && strncmp(ip0, address.a[0].ip, 16) == 0 && port1 == address.a[1].port &&
              port0 == address.a[0].port))) {
            old = 0;
            if (GetClient(m->conn, g_master, &old)) return sizeof(ClientMessage);
            if (!cl) return sizeof(ClientMessage);
            g_master = m->master;
            cl->address = address;
            cl->path = old->path;
            memset(old, 0, sizeof(Client));
        }
    } else if (g_master == m->index) {
        char *ip1, *ip0;
        u16 port1, port0;

        ip1 = GetClientIp(0, g_master, 1);
        ip0 = GetClientIp(0, g_master, 0);
        port1 = GetClientPort(0, g_master, 1);
        port0 = GetClientPort(0, g_master, 0);
        if (ip1 && ip0 && strncmp(ip1, ip0, 16) == 0 && port1 == port0) cl->address = address;
    } else {
        cl->address = address;
        cl->path = PATH_NONE;
        RestartTimer(cl);
        err = ForgetClient(m->conn, m->index);
        if (err) return err;
    }
    return sizeof(ClientMessage);
}

/* 0x003a30d8 (1184 B) a client tells its addresses: we tell them to the others, and the others' to it */
int OnAddress(int conn, int context, int from, AddressMessage *m)
{
    AddressPair address;
    ClientMessage message, sender;
    u32 i;
    Connection *c;
    Client *cl;
    int reason;

    if (!m) return -1;
    if (conn == 0 && from != NO_CLIENT) {
        if (GetClientPath(conn, from) == PATH_NONE) {
            c = 0;
            if (from == g_master) {
                char *ip1, *ip0;
                u16 port1, port0;

                IpToString(address.a[1].ip, (u8 *)&m->local);
                address.a[1].port = m->localPort;
                address.a[1].kind = 2;
                IpToString(address.a[0].ip, (u8 *)&m->outside);
                address.a[0].port = m->outsidePort;
                address.a[0].kind = 1;
                ip1 = GetClientIp(0, g_master, 1);
                ip0 = GetClientIp(0, g_master, 0);
                port1 = GetClientPort(0, g_master, 1);
                port0 = GetClientPort(0, g_master, 0);
                if (ip1 && ip0 && strncmp(ip1, ip0, 16) != 0) {
                    if (strncmp(ip1, address.a[1].ip, 16) != 0 || strncmp(ip0, address.a[0].ip, 16) != 0 || port1 != address.a[1].port ||
                        port0 != address.a[0].port)
                        return sizeof(AddressMessage);
                }
            }
            SetPathOfSender(conn, from);
            if (GetClientPath(conn, from) >= PATH_NONE) return sizeof(AddressMessage);
            if (GetConnection(conn, &c)) return -1;
            if (!c) return -1;
            if (c->myIndex == g_master) {
                if (from >= c->maxClients) {
                    cl = 0;
                    if (GetClient(conn, from, &cl) || !cl) return -1;
                    reason = 4;
                    SendToAddress(128, g_senderIp, g_senderPort, 0, g_msgRefused, sizeof(reason), &reason);
                    memset(cl, 0, sizeof(Client));
                    return sizeof(AddressMessage);
                }
                ClientGetFullAddress(&message, conn, c->myIndex);
                SendToAddress(80, GetClientIp(conn, from, GetClientPath(conn, from)), GetClientPort(conn, from, GetClientPath(conn, from)), 0,
                              g_msgClientAddress, sizeof(message), &message);
                ClientGetFullAddress(&sender, conn, from);
                for (i = 0; i < MAX_CLIENTS; i++) {
                    u8 path = GetClientPath(conn, i);

                    if (path < PATH_NONE && GetClientAddressKind(conn, i, path) && from != i && c->myIndex != i) {
                        ClientGetFullAddress(&message, conn, i);
                        SendToAddress(80, GetClientIp(conn, from, GetClientPath(conn, from)), GetClientPort(conn, from, GetClientPath(conn, from)), 0,
                                      g_msgClientAddress, sizeof(message), &message);
                        SendToAddress(80, GetClientIp(conn, i, path), GetClientPort(conn, i, path), 0, g_msgClientAddress, sizeof(sender), &sender);
                    }
                }
                SendToAddress(80, GetClientIp(conn, from, GetClientPath(conn, from)), GetClientPort(conn, from, GetClientPath(conn, from)), 0,
                              g_msgClientAddress, sizeof(sender), &sender);
            }
        }
    } else if (from == NO_CLIENT) {
        ConnectBack(m->local, m->outside, m->localPort, m->outsidePort);
    }
    return sizeof(AddressMessage);
}

/* 0x003a3578 (376 B) the server of the group does not take us */
int OnRefused(int conn, int context, int from, RefusedMessage *m)
{
    Connection *c = 0;

    if (!m) return -1;
    if (g_master == NO_CLIENT) return sizeof(RefusedMessage);
    if (GetConnection(0, &c) || !c) return sizeof(RefusedMessage);
    if (GetClientAddressKind(0, g_master, 1) && strcmp(g_senderIp, GetClientIp(0, g_master, 1)) == 0 &&
        g_senderPort == GetClientPort(0, g_master, 1)) {
        ConnectDone(0, 0, 0, m->reason);
        Disconnect(0);
    }
    if (GetClientAddressKind(0, g_master, 0) && strcmp(g_senderIp, GetClientIp(0, g_master, 0)) == 0 &&
        g_senderPort == GetClientPort(0, g_master, 0)) {
        ConnectDone(0, 0, 0, m->reason);
        Disconnect(0);
    }
    return sizeof(RefusedMessage);
}

/* 0x003a36f0 (392 B) */
int OnClientLeft(int conn, int context, int from, ClientLeftMessage *m)
{
    AddressPair address;
    Client *cl = 0;

    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return -1;
    if (from < 0 || from >= MAX_CLIENTS) return -1;
    if (conn != 0) return -1;
    if (m->conn != 0) return -1;
    if (GetClient(m->conn, m->index, &cl) || !cl) return -1;
    if (cl->active == 1) {
        IpToString(address.a[0].ip, m->outside);
        IpToString(address.a[1].ip, m->local);
        address.a[0].port = m->outsidePort;
        address.a[1].port = m->localPort;
        if (strcmp(address.a[0].ip, GetClientIp(m->conn, m->index, 0)) == 0 && strcmp(address.a[1].ip, GetClientIp(m->conn, m->index, 1)) == 0 &&
            address.a[0].port == GetClientPort(m->conn, m->index, 0) && address.a[1].port == GetClientPort(m->conn, m->index, 1))
            ClientLeft(m->conn, m->index, GetClientIp(m->conn, m->index, GetClientPath(m->conn, m->index)), 0);
    }
    return sizeof(ClientLeftMessage);
}

/* 0x003a3878 (264 B) a client wants to share objects */
int OnJoin(int conn, int context, int from, JoinMessage *m)
{
    int me;
    Connection *c = 0;
    Client *cl = 0;

    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return -1;
    if (from < 0 || from >= MAX_CLIENTS) return -1;
    if (GetConnection(conn, &c) || !c || GetClient(conn, m->index, &cl) || !cl) return -1;
    if (cl->active != 1) return -1;
    me = c->myIndex;
    if (me < 0 || me >= MAX_CLIENTS) return -1;
    SendState(conn, m->index);
    if (c->clients[me]->state == 3) ClientWelcome(conn, m->index, m->numObjects, m->numStreams);
    return sizeof(JoinMessage);
}

/* 0x003a3980 (400 B) how far a client is in sharing its objects */
int OnState(int conn, int context, int from, StateMessage *m)
{
    Connection *c = 0;
    Client *cl = 0;
    Client *mine = 0;

    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return sizeof(StateMessage);
    if (from < 0 || from >= MAX_CLIENTS) return sizeof(StateMessage);
    if (GetConnection(conn, &c) || !c || GetClient(conn, m->index, &cl) || !cl) return -1;
    if (cl->active != 1) return sizeof(StateMessage);
    if (c->myIndex < 0 || c->myIndex >= MAX_CLIENTS) return sizeof(StateMessage);
    if (GetClient(conn, c->myIndex, &mine)) return sizeof(StateMessage);
    if (!cl) return sizeof(StateMessage);
    cl->state = m->state;
    cl->numObjects = m->numObjects;
    cl->numStreams = m->numStreams;
    cl->f3c = m->f4;
    if (m->joinOrder) cl->joinOrder = m->joinOrder;
    switch (mine->state) {
    case 0:
    case 1:
        break;
    case 2:
        SetClientState(conn, m->index, m->numObjects, m->numStreams);
        break;
    case 3:
        if (m->state == 2) ClientWelcome(conn, m->index, m->numObjects, m->numStreams);
        break;
    case 4:
        break;
    }
    return sizeof(StateMessage);
}

/* 0x003a3b10 (240 B) */
int OnJoinOrder(int conn, int context, int from, JoinOrderMessage *m)
{
    Connection *c = 0;
    Client *cl = 0;
    int master = NO_CLIENT;

    if (!m) return -1;
    if (conn < 0 || conn >= MAX_CONNECTIONS) return sizeof(JoinOrderMessage);
    if (from < 0 || from >= MAX_CLIENTS) return sizeof(JoinOrderMessage);
    if (g_objectConnection >= MAX_CONNECTIONS) return sizeof(JoinOrderMessage);
    if (GetConnection(g_objectConnection, &c) || !c || GetClient(g_objectConnection, c->myIndex, &cl) || !cl) return sizeof(JoinOrderMessage);
    if (GetMaster(&master, g_objectConnection) || master == NO_CLIENT) return sizeof(JoinOrderMessage);
    cl->joinOrder = m->joinOrder;
    SendState(g_objectConnection, -1);
    return sizeof(JoinOrderMessage);
}

/* 0x003a3c00 (640 B) once all want to share objects, the first of them leads: if that is us, welcomes the others */
void SetClientState(int conn, int client, int numObjects, int numStreams)
{
    u32 i;
    int first = NO_CLIENT;
    Connection *c = 0;
    Client *cl = 0;
    ObjectRange *range;

    if (conn < 0 || conn >= MAX_CONNECTIONS) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    if (c->numClients != 0) return;
    if (g_joinState != 1 && g_joinState != 2) return;
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (GetClient(conn, i, &cl)) return;
        if (cl && cl->active == 1) {
            if (cl->state == 0) return;
            if (cl->state == 3) return;
            if (cl->state == 2 && first == NO_CLIENT) first = i;
        }
    }
    if (first != c->myIndex) return;
    FindRange(&range, conn, first);
    if (!range) {
        c->clients[first]->state = 1;
        SendState(conn, -1);
        if (g_onObjectsReady) {
            g_onObjectsReady(22);
            g_onObjectsReady = 0;
            return;
        }
    }
    c->clients[first]->state = 3;
    c->clients[first]->joinOrder = 1;
    SetMaster(conn, first);
    SendState(conn, -1);
    range->first = 0;
    range->firstStream = 0;
    g_objectsJoined = 1;
    StartRange(conn, first);
    SetReady(conn, 1);
    if (g_onObjectsReady) g_onObjectsReady(0);
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (GetClient(conn, i, &cl) == 0 && cl && cl->active == 1 && cl->state == 2 && first != i)
            ClientWelcome(conn, i, cl->numObjects, cl->numStreams);
    }
}

/* 0x003a3e80 (2904 B) describes every message of the library: its fields (for the byte order) and its handler */
void RegisterMessages(void)
{
    FragmentHeader fragment;
    UpdateMessage update;
    CreateMessage create;
    ServerKeyMessage serverKey;
    AskJoinMessage askJoin;
    WelcomeMessage welcome;
    OwnerMessage owner;
    StreamMessage stream;
    RangeMessage range;
    PingMessage ping;
    KeyMessage key;
    LeaveMessage disconnect;
    char name[16];
    GatewayAnswer gatewayAnswer;
    ClientMessage client;
    AddressMessage address;
    ClientLeftMessage clientLeft;
    JoinMessage join;
    StateMessage state;
    CloseStreamMessage closeStream;
    TimeMessage time;
    ObjectMessage deleteObject, askOwner, freeOwner;
    LeaveObjectsMessage leave;
    GatewayMessage gateway;
    StatusMessage status;
    RefusedMessage refused;
    JoinOrderMessage joinOrder;

    MsgTypeBegin();
    MsgTypeAddField(name, name, 1, 16);
    MsgTypeEnd(&g_msgName, 0, OnName);

    MsgTypeBegin();
    MsgTypeAddField(&ping, &ping.time, 4, 1);
    MsgTypeAddField(&ping, &ping.slot, 1, 1);
    MsgTypeAddField(&ping, &ping.request, 1, 1);
    MsgTypeEnd(&g_msgPing, 0, OnPing);

    MsgTypeBegin();
    MsgTypeAddField(&fragment, &fragment.sequence, 1, 1);
    MsgTypeAddField(&fragment, &fragment.offset, 4, 1);
    MsgTypeAddField(&fragment, &fragment.total, 4, 1);
    MsgTypeAddField(&fragment, &fragment.count, 2, 1);
    MsgTypeAddField(&fragment, &fragment.index, 2, 1);
    MsgTypeAddField(&fragment, &fragment.size, 2, 1);
    MsgTypeEnd(&g_msgFragment, 0, OnFragment);

    MsgTypeBegin();
    MsgTypeAddField(&update, &update.count, 1, 1);
    MsgTypeAddField(&update, &update.index, 2, 1);
    MsgTypeAddField(&update, &update.f0, 1, 1);
    MsgTypeEnd(&g_msgUpdateObject, 0, OnUpdateObject);

    MsgTypeBegin();
    MsgTypeAddField(&create, &create.owner, 1, 1);
    MsgTypeAddField(&create, &create.filter, 1, 1);
    MsgTypeAddField(&create, &create.flag3, 1, 1);
    MsgTypeAddField(&create, &create.flag2, 1, 1);
    MsgTypeAddField(&create, create.name, 1, 16);
    MsgTypeAddField(&create, &create.index, 2, 1);
    MsgTypeAddField(&create, &create.holder, 2, 1);
    MsgTypeAddField(&create, &create.type, 1, 1);
    MsgTypeEnd(&g_msgCreateObject, 0, OnCreateObject);

    MsgTypeBegin();
    MsgTypeAddField(&closeStream, &closeStream.index, 1, 1);
    MsgTypeEnd(&g_msgCloseStream, 0, OnCloseStream);

    MsgTypeBegin();
    MsgTypeAddField(&time, &time.time, 4, 1);
    MsgTypeEnd(&g_msgTime, 0, OnTime);

    MsgTypeBegin();
    MsgTypeAddField(&askJoin, &askJoin.index, 1, 1);
    MsgTypeAddField(&askJoin, &askJoin.numObjects, 2, 1);
    MsgTypeAddField(&askJoin, &askJoin.numStreams, 2, 1);
    MsgTypeEnd(&g_msgAskJoin, 0, OnAskJoin);

    MsgTypeBegin();
    MsgTypeAddField(&serverKey, serverKey.ip, 1, 4);
    MsgTypeAddField(&serverKey, serverKey.key, 64, 1);
    MsgTypeEnd(&g_msgServerKey, 0, OnServerKey);

    MsgTypeBegin();
    MsgTypeAddField(&welcome, &welcome.time, 4, 1);
    MsgTypeAddField(&welcome, &welcome.first, 2, 1);
    MsgTypeAddField(&welcome, &welcome.firstStream, 2, 1);
    MsgTypeEnd(&g_msgWelcome, 0, OnWelcome);

    MsgTypeBegin();
    MsgTypeAddField(&deleteObject, &deleteObject.index, 2, 1);
    MsgTypeEnd(&g_msgDeleteObject, 0, OnDeleteObject);

    MsgTypeBegin();
    MsgTypeAddField(&askOwner, &askOwner.index, 2, 1);
    MsgTypeEnd(&g_msgAskOwner, 0, OnAskOwner);

    MsgTypeBegin();
    MsgTypeAddField(&owner, &owner.client, 1, 1);
    MsgTypeAddField(&owner, &owner.index, 2, 1);
    MsgTypeEnd(&g_msgObjectOwner, 0, OnObjectOwner);

    MsgTypeBegin();
    MsgTypeAddField(&freeOwner, &freeOwner.index, 2, 1);
    MsgTypeEnd(&g_msgFreeOwner, 0, OnFreeOwner);

    MsgTypeBegin();
    MsgTypeAddField(&stream, &stream.size, 2, 1);
    MsgTypeAddField(&stream, &stream.length, 2, 1);
    MsgTypeAddField(&stream, &stream.index, 1, 1);
    MsgTypeAddField(&stream, &stream.filter, 1, 1);
    MsgTypeAddField(&stream, &stream.flag2, 1, 1);
    MsgTypeAddField(&stream, &stream.toAll, 1, 1);
    MsgTypeAddField(&stream, &stream.kind, 1, 1);
    MsgTypeAddField(&stream, &stream.position, 2, 1);
    MsgTypeEnd(&g_msgStream, 0, OnStream);

    MsgTypeBegin();
    MsgTypeAddField(&range, &range.index, 1, 1);
    MsgTypeAddField(&range, &range.f1, 1, 1);
    MsgTypeAddField(&range, &range.time, 4, 1);
    MsgTypeAddField(&range, &range.next, 2, 1);
    MsgTypeAddField(&range, &range.first, 2, 1);
    MsgTypeAddField(&range, &range.count, 2, 1);
    MsgTypeAddField(&range, &range.firstStream, 2, 1);
    MsgTypeAddField(&range, &range.numStreams, 2, 1);
    MsgTypeAddField(&range, range.name, 1, 12);
    MsgTypeEnd(&g_msgRange, 0, OnRange);

    MsgTypeBegin();
    MsgTypeAddField(&key, &key.conn, 1, 1);
    MsgTypeAddField(&key, &key.index, 1, 1);
    MsgTypeAddField(&key, key.ip, 1, 4);
    MsgTypeAddField(&key, key.key, 64, 1);
    MsgTypeEnd(&g_msgKey, 0, OnKey);

    MsgTypeBegin();
    MsgTypeAddField(&disconnect, &disconnect.conn, 1, 1);
    MsgTypeAddField(&disconnect, &disconnect.index, 1, 1);
    MsgTypeEnd(&g_msgDisconnect, 0, OnDisconnect);

    MsgTypeBegin();
    MsgTypeAddField(&leave, &leave.index, 1, 1);
    MsgTypeEnd(&g_msgLeave, 0, OnLeave);

    MsgTypeBegin();
    MsgTypeAddField(&gateway, &gateway.appId, 4, 1);
    MsgTypeEnd(&g_msgGateway, 0, OnGateway);

    MsgTypeBegin();
    MsgTypeAddField(&gatewayAnswer, gatewayAnswer.ip, 1, 4);
    MsgTypeAddField(&gatewayAnswer, &gatewayAnswer.port, 4, 1);
    MsgTypeEnd(&g_msgGatewayAnswer, 0, OnGatewayAnswer);

    MsgTypeBegin();
    MsgTypeAddField(&status, &status.status, 1, 1);
    MsgTypeEnd(&g_msgStatus, 0, OnStatus);

    MsgTypeBegin();
    MsgTypeAddField(&client, &client.local, 4, 1);
    MsgTypeAddField(&client, &client.outside, 4, 1);
    MsgTypeAddField(&client, &client.localPort, 2, 1);
    MsgTypeAddField(&client, &client.outsidePort, 2, 1);
    MsgTypeAddField(&client, &client.conn, 1, 1);
    MsgTypeAddField(&client, &client.index, 1, 1);
    MsgTypeAddField(&client, &client.master, 1, 1);
    MsgTypeAddField(&client, &client.maxClients, 1, 1);
    MsgTypeEnd(&g_msgClientAddress, 0, OnClientAddress);

    MsgTypeBegin();
    MsgTypeAddField(&address, &address.local, 4, 1);
    MsgTypeAddField(&address, &address.outside, 4, 1);
    MsgTypeAddField(&address, &address.localPort, 2, 1);
    MsgTypeAddField(&address, &address.outsidePort, 2, 1);
    MsgTypeEnd(&g_msgAddress, 0, OnAddress);

    MsgTypeBegin();
    MsgTypeAddField(&refused, &refused.reason, 4, 1);
    MsgTypeEnd(&g_msgRefused, 0, OnRefused);

    MsgTypeBegin();
    MsgTypeAddField(&clientLeft, &clientLeft.conn, 1, 1);
    MsgTypeAddField(&clientLeft, &clientLeft.index, 1, 1);
    MsgTypeAddField(&clientLeft, clientLeft.local, 4, 1);
    MsgTypeAddField(&clientLeft, clientLeft.outside, 4, 1);
    MsgTypeAddField(&clientLeft, &clientLeft.localPort, 2, 1);
    MsgTypeAddField(&clientLeft, &clientLeft.outsidePort, 2, 1);
    MsgTypeEnd(&g_msgClientLeft, 0, OnClientLeft);

    MsgTypeBegin();
    MsgTypeAddField(&join, &join.kind, 1, 1);
    MsgTypeAddField(&join, &join.index, 1, 1);
    MsgTypeAddField(&join, &join.numObjects, 1, 1);
    MsgTypeAddField(&join, &join.numStreams, 1, 1);
    MsgTypeEnd(&g_msgJoin, 0, OnJoin);

    MsgTypeBegin();
    MsgTypeAddField(&state, &state.state, 1, 1);
    MsgTypeAddField(&state, &state.index, 1, 1);
    MsgTypeAddField(&state, &state.numObjects, 1, 1);
    MsgTypeAddField(&state, &state.numStreams, 1, 1);
    MsgTypeAddField(&state, &state.f4, 2, 1);
    MsgTypeAddField(&state, &state.joinOrder, 4, 1);
    MsgTypeEnd(&g_msgState, 0, OnState);

    MsgTypeBegin();
    MsgTypeAddField(&joinOrder, &joinOrder.joinOrder, 4, 1);
    MsgTypeEnd(&g_msgJoinOrder, 0, OnJoinOrder);
}
