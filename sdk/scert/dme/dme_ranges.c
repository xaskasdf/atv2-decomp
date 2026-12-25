// cc: 2.96 -O2 -G0
#include "../inc/dme.h"
#include "../inc/crypt.h"


#define SQUARE(x) ((x) * (x))

/* externs */
extern u8 g_objectsReady; /* 0x0041d2e0 */
extern u32 g_objectConnection; /* 0x0041d2e8 */
extern int g_numObjects; /* 0x0041d2f8 */
ObjectRange **g_ranges; /* 0x0050abe8 */
extern u32 g_time; /* 0x00511a3c */
extern char g_objectState[MAX_OBJECTS]; /* 0x00517318 */
extern JoinedCallback g_onRange; /* 0x00519128 */
extern JoinedCallback g_onRangeFree; /* 0x0051912c */
extern int g_msgRange; /* 0x005255c0 */
extern int g_msgState; /* 0x005255e4 */
extern void *RtMalloc(u32 size); /* 0x00396b18 */
extern void RtFree(void *pointer); /* 0x00396b58 */
extern int GetObject(Object **out, u32 index); /* 0x00397270 */
extern int FindPoolItem(PoolItem **out, u32 index); /* 0x003972b8 */
extern int GetMaster(int *out, u32 conn); /* 0x00397438 */
extern int SendDmeMessage(char flags, u32 conn, int target, u32 msgType, int len, void *data); /* 0x003984c8 */
extern void CallUpdate(u32 client, u32 object, u32 field); /* 0x00398598 */
extern int RemoveObject(u32 index); /* 0x003986b0 */
extern int GetConnection(u32 conn, Connection **out); /* 0x0039f480 */
extern int GetClient(u32 conn, u32 index, Client **out); /* 0x0039f5a0 */
extern int SetMaster(u32 conn, int value); /* 0x0039f950 */
extern int IsClientIndex(u32 index); /* 0x003a0f30 */
extern u8 ClientIndexByte(int index); /* 0x003a0f38 */
/* end externs */


/* DME: which client owns which objects, who is the master, clients which come and go, and small services of the RT library. */

/* the objects and pool items which a client may use */







/* 0x00395018 (72 B) */
void InitRanges(void)
{
    g_ranges = RtMalloc(256 * sizeof(ObjectRange *));
    g_objectsReady = 0;
    memset(g_ranges, 0, 256 * sizeof(ObjectRange *));
}

/* 0x00395060 (104 B) */
int FindRange(ObjectRange **out, u32 conn, u32 index)
{
    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (index >= MAX_CLIENTS) return DME_ERR_BAD_ARG;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (conn != g_objectConnection) return 0;
    if (g_ranges) {
        *out = g_ranges[index];
        return 0;
    }
    return 21;
}

/* 0x003950c8 (224 B) *out: 0 = no such client, 1 = without objects, 2 = with */
int GetClientObjects(int *out, u32 conn, u32 index)
{
    Client *cl;
    ObjectRange *range;
    int err;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (IsClientIndex(index) != 1) return DME_ERR_BAD_ARG;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (index < MAX_CLIENTS) {
        cl = 0;
        err = GetClient(conn, index, &cl);
        if (cl && !err && cl->active == 1) {
            FindRange(&range, conn, index);
            if (range) *out = 2;
            else *out = 1;
        }
        return 0;
    }
    return DME_ERR_NOT_READY;
}

/* 0x003951a8 (176 B) */
ObjectRange *CreateRange(u32 conn, u32 index)
{
    ObjectRange *r = 0;

    if (IsClientIndex(index) != 1) return 0;
    if (conn >= MAX_CONNECTIONS) return 0;
    if (index < MAX_CLIENTS) {
        r = RtMalloc(sizeof(ObjectRange));
        g_ranges[index] = r;
        r->time = 0;
        r->next = 0;
        r->first = 0;
        r->count = 0;
        r->firstStream = 0;
        r->numStreams = 0;
        r->name[0] = 0;
    }
    return r;
}

/* 0x00395258 (104 B) */
void DeleteRange(u32 conn, u32 index)
{
    ObjectRange **r;

    if (IsClientIndex(index) != 1) return;
    if (conn >= MAX_CONNECTIONS) return;
    if (index < MAX_CLIENTS) {
        r = &g_ranges[index];
        RtFree(r);
    }
}

/* 0x003952c0 (104 B) */
void DeleteRanges(u32 conn)
{
    int i;

    if (conn < MAX_CONNECTIONS) {
        if (g_ranges) {
            for (i = 0; i < MAX_CLIENTS; i++) DeleteRange(conn, i);
        }
        g_objectsReady = 0;
    }
}

/* 0x00395328 (80 B) */
void DeleteAllRanges(void)
{
    int i;

    if (g_ranges) {
        for (i = 0; i < MAX_CONNECTIONS; i++) DeleteRanges(i);
    }
    g_objectsReady = 0;
}

/* 0x00395378 (48 B) */
void FreeRangeTable(void)
{
    if (g_ranges) RtFree(&g_ranges);
}

/* 0x003953a8 (224 B) */
void MarkRange(ObjectRange *r)
{
    PoolItem *item;
    int i;

    if (!r) return;
    if (r->first < MAX_OBJECTS) {
        for (i = 0; i < r->count; i++) {
            if (!g_objectState[i + r->first]) g_objectState[i + r->first] = 1;
        }
    }
    if (r->firstStream < 2048) {
        for (i = 0; i < r->numStreams; i++) {
            FindPoolItem(&item, i + r->firstStream);
            if (item) item->used = 1;
        }
    }
}

/* 0x00395488 (312 B) */
int SendRange(u32 conn, int target)
{
    RangeMessage msg;
    Connection *c = 0;
    Client *cl = 0;
    ObjectRange *range;
    int err;

    if ((u32)(target + 1) > MAX_CLIENTS) return DME_ERR_BAD_ARG;
    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    err = GetConnection(conn, &c);
    if (err) return err;
    if (!c) return DME_ERR_NOT_READY;
    err = GetClient(conn, c->myIndex, &cl);
    if (err) return err;
    if (!cl) return DME_ERR_NOT_READY;
    FindRange(&range, conn, c->myIndex);
    if (!range) return 21;
    if (cl->state == 3 || cl->state == 4) {
        msg.index = ClientIndexByte(c->myIndex);
        msg.next = range->next;
        msg.first = range->first;
        msg.count = range->count;
        msg.firstStream = range->firstStream;
        msg.numStreams = range->numStreams;
        strcpy(msg.name, range->name);
        SendDmeMessage(80, g_objectConnection, target, g_msgRange, sizeof(msg), &msg);
        return 0;
    }
    return 21;
}

/* 0x003955c0 (152 B) */
void StartRange(u32 conn, u32 index)
{
    ObjectRange *r;

    if (IsClientIndex(index) != 1) return;
    if (conn >= MAX_CONNECTIONS) return;
    FindRange(&r, conn, index);
    if (!r) r = CreateRange(conn, index);
    if (r) {
        r->next = MAX_OBJECTS;
        SendRange(conn, -1);
        MarkRange(r);
    }
}

/* 0x00395658 (240 B) */
void ReceiveRange(u32 conn, u32 index)
{
    Client *cl = 0;
    ObjectRange *r = 0;

    if (IsClientIndex(index) != 1) return;
    if (conn >= MAX_CONNECTIONS) return;
    FindRange(&r, conn, index);
    if (!r) r = CreateRange(conn, index);
    if (GetClient(conn, index, &cl)) return;
    if (!cl) return;
    r->time = g_time;
    cl->f65 = 1;
    MarkRange(r);
    if (g_onRange) g_onRange(conn, index);
    SendRange(conn, index);
}

/* 0x00395748 (200 B) */
int SetNextObject(u32 object)
{
    Connection *c = 0;
    ObjectRange *r;
    Object *o;
    int err;

    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    if (object >= MAX_OBJECTS) return DME_ERR_BAD_ARG;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    FindRange(&r, g_objectConnection, c->myIndex);
    if (!r) return 21;
    GetObject(&o, object);
    if (!o) return 30;
    if (o->holder != c->myIndex) return DME_ERR_NOT_READY;
    r->next = object;
    SendRange(g_objectConnection, -1);
    return 0;
}

/* 0x00395810 (760 B) a client is gone: its objects go too, or get the master as their owner */
void FreeRange(u32 conn, u32 index)
{
    int newMaster = 256;
    Client *cl = 0;
    ObjectRange *r;
    int master;
    Object *o;
    PoolItem *item;
    int i;

    if (conn >= MAX_CONNECTIONS) return;
    if (index >= MAX_CLIENTS) return;
    if (conn != g_objectConnection) return;
    if (GetClient(conn, index, &cl)) return;
    if (!cl) return;
    cl->state = 1;
    cl->numObjects = 0;
    cl->numStreams = 0;
    FindRange(&r, conn, index);
    if (!r) return;
    GetMaster(&master, conn);
    newMaster = master;
    if (index == master) {
        if (ChooseMaster(conn, index, &newMaster)) return;
        if (newMaster == 256) return;
    }
    if (g_onRangeFree) g_onRangeFree(conn, index);
    for (i = 0; i < g_numObjects; i++) {
        if (g_objectState[i] == 2) {
            GetObject(&o, i);
            if (o) {
                if (o->owner == index) {
                    if (o->flag2 == 3 || o->flag2 == 4) {
                        GetMaster(&o->owner, conn);
                        if (o->holder == index) {
                            o->holder = -1;
                            CallUpdate(o->holder, i, -2);
                        }
                    } else {
                        RemoveObject(i);
                        g_objectState[i] = 0;
                    }
                } else if (o->holder == index) {
                    o->holder = -1;
                    CallUpdate(o->holder, i, -2);
                }
            }
        }
    }
    for (i = r->first; i < r->first + r->count; i++) {
        if (g_objectState[i] == 1) g_objectState[i] = 0;
    }
    if (r->firstStream < 2048) {
        for (i = 0; i < r->numStreams; i++) {
            FindPoolItem(&item, i + r->firstStream);
            if (item) {
                if (item->used == 2 && item->flag2) RtFree(&item->data);
                item->used = 0;
            }
        }
    }
    DeleteRange(conn, index);
}

/* 0x00395b08 (312 B) the client with the lowest time becomes the master, except `index`; 256 = none */
int ChooseMaster(u32 conn, u32 index, int *out)
{
    Client *cl = 0;
    int best = 0x0fffffff;
    int i;
    int err;

    if (conn >= MAX_CONNECTIONS) return DME_ERR_BAD_ARG;
    if (IsClientIndex(index) != 1) return DME_ERR_BAD_ARG;
    if (!out) return DME_ERR_BAD_ARG;
    *out = 256;
    for (i = 0; i < MAX_CLIENTS; i++) {
        if (index != i) {
            err = GetClient(conn, i, &cl);
            if (err) return err;
            if (cl && cl->state == 4 && cl->joinOrder > 0 && cl->joinOrder < best) {
                best = cl->joinOrder;
                *out = i;
            }
        }
    }
    if (*out != 256) {
        err = GetClient(conn, *out, &cl);
        if (err) return err;
        if (!cl) return err;
        cl->state = 3;
        SetMaster(conn, *out);
    }
    return 0;
}

/* 0x00395c40 (392 B) our state, to one client or to all (-1) */
void SendState(u32 conn, int target)
{
    StateMessage msg;
    Connection *c = 0;
    Client *cl = 0;
    u32 me;
    u32 i;

    if (conn >= MAX_CONNECTIONS) return;
    if (GetConnection(conn, &c)) return;
    if (!c) return;
    me = c->myIndex;
    if (me >= MAX_CLIENTS) return;
    if (GetClient(conn, me, &cl)) return;
    if (!cl) return;
    msg.index = ClientIndexByte(me);
    msg.state = cl->state;
    msg.numObjects = cl->numObjects;
    msg.numStreams = cl->numStreams;
    msg.joinOrder = cl->joinOrder;
    if (CountObjects(&msg.f4)) return;
    if (target == -1) {
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (GetClient(conn, i, &cl)) return;
            if (cl && cl->active == 1 && i != me) SendDmeMessage(80, conn, i, g_msgState, sizeof(msg), &msg);
        }
    } else SendDmeMessage(80, conn, target, g_msgState, sizeof(msg), &msg);
}

/* 0x00395dc8 (248 B) how many lasting objects are ours */
int CountObjects(u16 *out)
{
    Connection *c = 0;
    Object *o = 0;
    u32 i = 0;
    int err;

    if (!out) return DME_ERR_BAD_ARG;
    *out = 0;
    if (g_objectConnection == 4) return 0;
    if (g_objectConnection >= MAX_CONNECTIONS) return DME_ERR_NOT_READY;
    err = GetConnection(g_objectConnection, &c);
    if (err) return err;
    if (!c) return err;
    if ((u32)c->myIndex >= MAX_CLIENTS) return DME_ERR_NOT_READY;
    for (; i < MAX_OBJECTS; i++) {
        err = GetObject(&o, i);
        if (err) return err;
        if (o && (o->flag2 == 3 || o->flag2 == 4) && c->myIndex == o->owner) (*out)++;
    }
    return 0;
}

