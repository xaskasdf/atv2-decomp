// cc: 2.96 -O2 -G0
/* Medius DME library: the messages by which clients agree on their connection. Names are ours: the executable holds none for this file. */
#include "../scert/inc/dme.h"

enum { DME_ERR_TOO_MANY = 30 };
enum { PATH_OUTSIDE, PATH_LOCAL };      /* which address of a client is in use */

extern int g_master; /* 0x00511a38 */
extern u32 g_time; /* 0x00511a3c */
extern char g_senderIp[16]; /* 0x00511a48 */
extern u16 g_senderPort; /* 0x0051831e */
extern int g_msgRefused; /* 0x00525584 */
extern int g_msgWelcome; /* 0x005255ac */
extern int g_msgJoinOrder; /* 0x005255e8 */
extern int FindRange(ObjectRange **out, u32 conn, u32 index); /* 0x00395060 */
extern ObjectRange *CreateRange(u32 conn, u32 index); /* 0x003951a8 */
extern int StringToIp(u8 *out, char *text); /* 0x00396bc8 */
extern int IpToString(char *out, u8 *ip); /* 0x00396c88 */
extern int GetMaster(int *out, u32 conn); /* 0x00397438 */
extern int CountClients(int *out, u32 conn); /* 0x00397508 */
extern int SendToAddress(int flags, char *ip, u16 port, u32 msgClass, u32 msgType, u32 len, void *data); /* 0x003979c8 */
extern int SendDmeMessage(char flags, u32 conn, int target, u32 msgType, int len, void *data); /* 0x003984c8 */
extern int InitPeerParams(PeerParams *p); /* 0x0039ae38 */
extern int AddPeer(PeerParams *p, Result *result); /* 0x0039af68 */
extern void PingClient(u32 index); /* 0x0039bb68 */
extern void SetClientPath(u32 conn, u32 index, u8 path); /* 0x0039ef10 */
extern char *GetClientIp(u32 conn, u32 index, u8 path); /* 0x0039ef98 */
extern u16 GetClientPort(u32 conn, u32 index, u8 path); /* 0x0039f2e8 */
extern int GetConnection(u32 conn, Connection **out); /* 0x0039f480 */
extern int GetClient(u32 conn, u32 index, Client **out); /* 0x0039f5a0 */
extern int IsMaster(u8 *out); /* 0x0039ff78 */
extern int IsClientIndex(u32 index); /* 0x003a0f30 */
extern u8 ClientIndexByte(int index); /* 0x003a0f38 */
extern int ReserveObjects(int count); /* 0x003a0f68 */
extern int FindFreePoolItems(int count); /* 0x003a1060 */

int NextJoinTime(u32 conn, int *time);

/* 0x003a49d8 (496 B) gives a new client its objects and streams, and its time */
void ClientWelcome(u32 conn, int client, int numObjects, int numStreams)
{
    WelcomeMessage message;
    int master;
    Connection *c = 0;
    Client *cl = 0;
    ObjectRange *range;
    int time;

    if (conn >= MAX_CONNECTIONS) return;
    if (IsClientIndex(client) != 1) return;
    GetMaster(&master, conn);
    if (master == MAX_CLIENTS) return;
    if ((u32)master >= MAX_CLIENTS) return;
    if (GetConnection(conn, &c) != 0) return;
    if (c == 0) return;
    if (GetClient(conn, client, &cl) != 0) return;
    if (cl == 0) return;
    if (c->myIndex != master) return;
    range = 0;
    FindRange(&range, conn, client);
    if (range != 0) return;
    range = CreateRange(conn, client);
    if (range == 0) return;
    if (numObjects != 0) range->first = ReserveObjects(numObjects);
    if (numStreams != 0) range->firstStream = FindFreePoolItems(numStreams);
    message.time = g_time;
    message.first = range->first;
    message.firstStream = range->firstStream;
    SendDmeMessage(80, conn, client, g_msgWelcome, sizeof(message), &message);
    NextJoinTime(conn, &time);
    if (GetClient(conn, client, &cl) == 0 && cl != 0) cl->joinOrder = time;
    SendDmeMessage(80, conn, client, g_msgJoinOrder, sizeof(time), &time);
    PingClient(client);
    PingClient(client);
    PingClient(client);
}

/* 0x003a4bc8 (200 B) one more than the largest of the clients' times */
int NextJoinTime(u32 conn, int *time)
{
    Client *cl = 0;
    u32 i = 0;
    int err;

    if (time == 0) return DME_ERR_BAD_ARG;
    *time = 0;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    for (; i < MAX_CLIENTS; i++) {
        err = GetClient(conn, i, &cl);
        if (err != 0) return err;
        if (cl != 0 && *time < cl->joinOrder) *time = cl->joinOrder;
    }
    (*time)++;
    if (*time == 0 || *time == 0x0fffffff) *time = 1;
    return 0;
}

/* 0x003a4c90 (328 B) a message came directly from a client: the path to it is the one of its two addresses which sent it */
void SetPathOfSender(u32 conn, int client)
{
    if (conn >= MAX_CONNECTIONS) return;
    if (IsClientIndex(client) != 1) return;
    if (conn != 0) return;
    if (strcmp(g_senderIp, GetClientIp(0, client, PATH_LOCAL)) == 0 && g_senderPort == GetClientPort(0, client, PATH_LOCAL)) {
        SetClientPath(0, client, PATH_LOCAL);
        return;
    }
    if (strcmp(g_senderIp, GetClientIp(conn, client, PATH_OUTSIDE)) == 0 && g_senderPort == GetClientPort(conn, client, PATH_OUTSIDE)) {
        SetClientPath(conn, client, PATH_OUTSIDE);
        return;
    }
}

/* 0x003a4dd8 (296 B) the master adds the client which asks for it, or tells it that there is no room */
void ConnectBack(int local, int outside, u16 localPort, u16 outsidePort)
{
    u8 isMaster[16];
    PeerParams params;
    Result result;
    Connection *c;
    int count;
    int answer;

    isMaster[0] = 0;
    c = 0;
    if (IsMaster(isMaster) != 0) return;
    if (isMaster[0] != 1) return;
    if (GetConnection(0, &c) != 0) return;
    if (c == 0) return;
    CountClients(&count, 0);
    if (count >= c->maxClients) {
        answer = 4;
        SendToAddress(128, g_senderIp, g_senderPort, 0, g_msgRefused, sizeof(answer), &answer);
        return;
    }
    if (InitPeerParams(&params) != 0) return;
    params.address.a[0].kind = 1;
    params.address.a[1].kind = 2;
    IpToString(params.address.a[1].ip, (u8 *)&local);
    IpToString(params.address.a[0].ip, (u8 *)&outside);
    params.address.a[1].port = localPort;
    params.address.a[0].port = outsidePort;
    AddPeer(&params, &result);
}

/* 0x003a4f00 (296 B) */
int ClientGetFullAddress(ClientMessage *out, u32 conn, int client)
{
    Connection *c = 0;
    int err;

    if (out == 0) return DME_ERR_BAD_ARG;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (IsClientIndex(client) != 1) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err != 0) return err;
    if (c == 0) return 0;
    StringToIp((u8 *)&out->local, GetClientIp(conn, client, PATH_LOCAL));
    StringToIp((u8 *)&out->outside, GetClientIp(conn, client, PATH_OUTSIDE));
    out->localPort = GetClientPort(conn, client, PATH_LOCAL);
    out->outsidePort = GetClientPort(conn, client, PATH_OUTSIDE);
    out->conn = conn;
    out->index = ClientIndexByte(client);
    out->master = ClientIndexByte(g_master);
    if (c->maxClients >= 256) return DME_ERR_TOO_MANY;
    out->maxClients = c->maxClients;
    return 0;
}
